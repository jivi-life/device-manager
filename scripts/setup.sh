#!/usr/bin/env bash
set -e
# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd $SCRIPT_DIR && cd .. && pwd)"

echo "🔧 Starting dependency setup..."

OS="$(uname)"
NEED_CMDS=("git" "cmake")
MISSING_CMDS=()

if [ "$OS" = "Linux" ]; then
    NEED_CMDS+=("sudo" "apt")
elif [ "$OS" = "Darwin" ]; then
    NEED_CMDS+=("brew")
else
    echo "❌ Unsupported OS: $OS"
    exit 1
fi

# 필수 명령어 검사
echo "🔍 Checking required commands..."
for cmd in "${NEED_CMDS[@]}"; do
    if ! command -v $cmd &>/dev/null; then
        MISSING_CMDS+=("$cmd")
        echo "[❌] $cmd not found"
    else
        echo "[✅] $cmd found"
    fi
done

# GLib 관련 라이브러리 검사
echo "🔍 Checking GLib dependencies..."
for pkg in glib-2.0; do
    if ! pkg-config --exists "$pkg"; then
        if [[ "$OS" == "Darwin" ]]; then
            MISSING_CMDS+=("glib")
        else
            MISSING_CMDS+=("libglib2.0-dev")
        fi
        
        echo "[❌] pkg-config: $pkg not found"
    else
        echo "[✅] pkg-config: $pkg found"
    fi
done

# jsoncpp 개발 패키지 검사
echo "🔍 Checking jsoncpp development package..."
if ! pkg-config --exists jsoncpp; then
    if [[ "$OS" == "Darwin" ]]; then
        MISSING_CMDS+=("jsoncpp")
    else
        MISSING_CMDS+=("libjsoncpp-dev")
    fi
    echo "[❌] pkg-config: jsoncpp not found"
else
    echo "[✅] pkg-config: jsoncpp found"
fi

# SSL 개발 패키지 검사
echo "🔍 Checking SSL development package..."
if ! pkg-config --exists libssl; then
    if [[ "$OS" == "Darwin" ]]; then
        MISSING_CMDS+=("openssl")
    else
        MISSING_CMDS+=("libssl-dev")
    fi
    echo "[❌] pkg-config: libssl not found"
else
    echo "[✅] pkg-config: libssl found"
fi

# 누락된 패키지가 있는 경우 설치 가이드 제공
if [ ${#MISSING_CMDS[@]} -gt 0 ]; then
    echo -e "\n❌ Missing dependencies found. Please install them using:"
    
    if [ "$OS" = "Linux" ]; then
        echo "sudo apt install ${MISSING_CMDS[*]}"
    elif [ "$OS" = "Darwin" ]; then
        echo "brew install ${MISSING_CMDS[*]}"
    fi
    exit 1
fi

echo "📦 Initializing submodules..."
git submodule update --init --recursive

# Check if paho-mqtt-cpp is installed
if ! ldconfig -p | grep -q libpaho-mqttpp3; then
    echo "📡 Building and installing paho-mqtt-cpp..."
    pushd "$ROOT_DIR/third_party/paho-mqtt-cpp" > /dev/null
    cmake -Bbuild -H. -DPAHO_WITH_MQTT_C=ON -DPAHO_BUILD_EXAMPLES=ON
    sudo cmake --build build/ --target install
    popd > /dev/null
    sudo ldconfig
else
    echo "✅ paho-mqtt-cpp is already installed."
fi

# Check if mosquitto is installed and running
echo "🔍 Checking mosquitto MQTT broker..."
if ! command -v mosquitto &>/dev/null; then
    echo "❌ Mosquitto is not installed"
    echo "Please install mosquitto using the following commands:"
    if [ "$OS" = "Linux" ]; then
        echo "sudo apt install -y mosquitto mosquitto-clients"
        echo "sudo systemctl enable mosquitto"
        echo "sudo systemctl start mosquitto"
    elif [ "$OS" = "Darwin" ]; then
        echo "brew install mosquitto"
        echo "brew services start mosquitto"
    fi
    exit 1
else
    echo "✅ Mosquitto is installed"
    if [ "$OS" = "Linux" ]; then
        if systemctl is-active --quiet mosquitto; then
            echo "✅ Mosquitto service is running"
        else
            echo "❌ Mosquitto service is not running"
            echo "Please start mosquitto service using:"
            echo "sudo systemctl start mosquitto"
            exit 1
        fi
    elif [ "$OS" = "Darwin" ]; then
        if brew services list | grep mosquitto | grep started > /dev/null; then
            echo "✅ Mosquitto service is running"
        else
            echo "❌ Mosquitto service is not running"
            echo "Please start mosquitto service using:"
            echo "brew services start mosquitto"
            exit 1
        fi
    fi
fi

echo "✅ All dependencies are set up successfully!"