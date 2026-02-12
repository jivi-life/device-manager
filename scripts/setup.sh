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

# sdbus-c++ 개발 패키지 검사
echo "🔍 Checking sdbus-c++ development package..."
if ! pkg-config --exists sdbus-c++; then
    if [[ "$OS" == "Darwin" ]]; then
        MISSING_CMDS+=("sdbus-c++")
    else
        MISSING_CMDS+=("libsdbus-c++-dev")
    fi
    echo "[❌] pkg-config: sdbus-c++ not found"
else
    echo "[✅] pkg-config: sdbus-c++ found"
fi

# systemd 개발 패키지 검사
echo "🔍 Checking systemd development package..."
if ! pkg-config --exists libsystemd; then
    if [[ "$OS" == "Darwin" ]]; then
        # macOS는 systemd가 없으므로 경고만 출력
        echo "[⚠️]  pkg-config: libsystemd not found (macOS doesn't have systemd)"
    else
        MISSING_CMDS+=("libsystemd-dev")
        echo "[❌] pkg-config: libsystemd not found"
    fi
else
    echo "[✅] pkg-config: libsystemd found"
fi

# OpenSSL 개발 패키지 검사 (paho-mqtt-cpp 빌드에 필요)
echo "🔍 Checking OpenSSL development package..."
if [ "$OS" = "Linux" ]; then
    # Linux에서는 pkg-config로 libssl 체크
    if ! pkg-config --exists libssl; then
        MISSING_CMDS+=("libssl-dev")
        echo "[❌] pkg-config: libssl not found"
    else
        echo "[✅] pkg-config: libssl found"
    fi
elif [ "$OS" = "Darwin" ]; then
    # macOS에서는 openssl 체크
    if ! brew list openssl@3 &>/dev/null && ! brew list openssl@1.1 &>/dev/null; then
        MISSING_CMDS+=("openssl")
        echo "[❌] OpenSSL not found"
    else
        echo "[✅] OpenSSL found"
    fi
fi

# 누락된 패키지가 있는 경우 자동 설치
if [ ${#MISSING_CMDS[@]} -gt 0 ]; then
    echo -e "\n📦 Missing dependencies found. Installing..."
    
    if [ "$OS" = "Linux" ]; then
        echo "Installing: ${MISSING_CMDS[*]}"
        sudo apt update
        sudo apt install -y ${MISSING_CMDS[*]}
        if [ $? -ne 0 ]; then
            echo "❌ Failed to install dependencies"
            exit 1
        fi
        echo "✅ Dependencies installed successfully"
    elif [ "$OS" = "Darwin" ]; then
        echo "Installing: ${MISSING_CMDS[*]}"
        brew install ${MISSING_CMDS[*]}
        if [ $? -ne 0 ]; then
            echo "❌ Failed to install dependencies"
            exit 1
        fi
        echo "✅ Dependencies installed successfully"
    fi
fi

echo "📦 Initializing submodules..."
git submodule update --init --recursive

# Check if paho-mqtt libraries are installed
if [ "$OS" = "Linux" ]; then
    if ! ldconfig -p 2>/dev/null | grep -q libpaho-mqtt3as || ! ldconfig -p 2>/dev/null | grep -q libpaho-mqttpp3; then
        echo "📡 Building and installing paho-mqtt-cpp..."
        if [ ! -d "$ROOT_DIR/third_party/paho.mqtt.cpp" ]; then
            echo "❌ paho.mqtt.cpp submodule not found. Please run: git submodule update --init --recursive"
            exit 1
        fi
        pushd "$ROOT_DIR/third_party/paho.mqtt.cpp" > /dev/null
        cmake -Bbuild -H. -DPAHO_WITH_MQTT_C=ON -DPAHO_BUILD_EXAMPLES=OFF -DPAHO_BUILD_STATIC=OFF -DPAHO_BUILD_SHARED=ON
        sudo cmake --build build/ --target install
        popd > /dev/null
        sudo ldconfig
        echo "✅ paho-mqtt-cpp installed successfully."
    else
        echo "✅ paho-mqtt libraries are already installed."
    fi
elif [ "$OS" = "Darwin" ]; then
    # macOS에서는 Homebrew로 설치된 라이브러리를 확인
    if ! brew list paho-mqtt-cpp &>/dev/null; then
        echo "📡 Installing paho-mqtt-cpp via Homebrew..."
        brew install paho-mqtt-cpp
        echo "✅ paho-mqtt-cpp installed successfully."
    else
        echo "✅ paho-mqtt-cpp is already installed."
    fi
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