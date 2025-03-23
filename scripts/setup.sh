#!/usr/bin/env bash
set -e
# 프로젝트 root 디렉토리 경로
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && cd .. && pwd)"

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

# Check if sdbus-cpp is installed
if ! pkg-config --exists sdbus-c++; then
    echo "🚀 Building and installing sdbus-cpp..."
    pushd "$ROOT_DIR/third_party/sdbus-cpp" > /dev/null
    mkdir -p build && cd build
    cmake .. -DCMAKE_BUILD_TYPE=Release
    cmake --build .
    sudo cmake --build . --target install
    popd > /dev/null
else
    echo "✅ sdbus-cpp is already installed."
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
