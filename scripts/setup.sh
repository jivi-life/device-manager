#!/usr/bin/env bash
set -e
# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd $SCRIPT_DIR && cd .. && pwd)"

echo "🔧 Starting dependency setup..."

OS="$(uname)"
NEED_CMDS=("git" "cmake")

if [ "$OS" = "Linux" ]; then
    NEED_CMDS+=("gn" "ninja" "sudo" "apt")
elif [ "$OS" = "Darwin" ]; then
    NEED_CMDS+=("brew" "gn" "ninja")
else
    echo "❌ Unsupported OS: $OS"
    exit 1
fi

for cmd in "${NEED_CMDS[@]}"; do
    if ! command -v $cmd &>/dev/null; then
        echo "❌ Required command '$cmd' not found."
        if [ "$OS" = "Linux" ]; then
            echo "🔎 Please install it using: sudo apt install $cmd"
        elif [ "$OS" = "Darwin" ]; then
            echo "🔎 Please install it using: brew install $cmd"
        fi
        exit 1
    fi
done

echo "📦 Initializing submodules..."
git submodule update --init --recursive

# 기존 glib 관련 라이브러리 확인
echo "🔍 Checking GLib dependencies..."
for pkg in glib-2.0 gio-2.0 gobject-2.0; do
    if pkg-config --exists "$pkg"; then
        echo "[✅] pkg-config: $pkg found"
    else
        echo "[❌] pkg-config: $pkg not found"
        echo "    💡 Please install development package:"
        if [[ "$OS" == "Darwin" ]]; then
            echo "    → brew install glib"
        else
            echo "    → sudo apt install libglib2.0-dev"
        fi
        exit 1
    fi
done

# sqlite3 개발 패키지 확인
echo "🔍 Checking SQLite3 development package..."
if pkg-config --exists sqlite3; then
    echo "[✅] pkg-config: sqlite3 found"
else
    echo "[❌] pkg-config: sqlite3 not found"
    echo "    💡 Please install development package:"
    if [[ "$OS" == "Darwin" ]]; then
        echo "    → brew install sqlite3"
    else
        echo "    → sudo apt install libsqlite3-dev"
    fi
    exit 1
fi

# Check if paho-mqtt-cpp is installed
if ! ldconfig -p | grep -q libpaho-mqttpp3; then
    echo "📡 Building and installing paho-mqtt-cpp..."
    pushd "$ROOT_DIR/third_party/paho-mqtt-cpp" > /dev/null
    cmake -Bbuild -H. -DPAHO_WITH_MQTT_C=ON -DPAHO_BUILD_EXAMPLES=ON
    sudo cmake --build build/ --target install
    popd > /dev/null
else
    echo "✅ paho-mqtt-cpp is already installed."
fi

echo "✅ All dependencies are set up successfully!"