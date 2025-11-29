#!/usr/bin/env bash
set -e

# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd "$SCRIPT_DIR" && cd .. && pwd)"

# 빌드 타입 (기본값: Debug)
BUILD_TYPE="${1:-Debug}"
BUILD_DIR="${ROOT_DIR}/build"

echo "🏗️ Configuring CMake build (${BUILD_TYPE})..."
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

echo "🔨 Building devicemanager..."
cmake --build "$BUILD_DIR" -j$(nproc)

echo "✅ Build completed!"
echo "Run with: ${BUILD_DIR}/devicemanager"
