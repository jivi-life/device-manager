#!/usr/bin/env bash
set -e

# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd "$SCRIPT_DIR" && cd .. && pwd)"

# 빌드 타입 (기본값: Debug)
BUILD_TYPE="${1:-Debug}"
BUILD_DIR="${ROOT_DIR}/build"

JIVI_CORE_SRC="${JIVI_CORE_SRC:-$(cd "$ROOT_DIR/../jivi-core" 2>/dev/null && pwd || true)}"
if [[ -z "${JIVI_CORE_SRC}" || ! -f "${JIVI_CORE_SRC}/cmake/JiviFlatBuffers2.cmake" ]]; then
    echo "❌ jivi-core not found. Set JIVI_CORE_SRC or place jivi-core next to device-manager."
    exit 1
fi
OBX_CPP="${JIVI_CORE_SRC}/build/generated/objectbox/devicemanager/DeviceManager.obx.cpp"
if [[ ! -f "${OBX_CPP}" ]]; then
    echo "⚠️  ObjectBox codegen missing. Build jivi-core first:"
    echo "    cd ${JIVI_CORE_SRC} && ./scripts/build.sh"
fi

echo "🏗️ Configuring CMake build (${BUILD_TYPE})..."
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DJIVI_CORE_SRC="${JIVI_CORE_SRC}"

echo "🔨 Building devicemanager..."
cmake --build "$BUILD_DIR" -j$(nproc)

echo "✅ Build completed!"
echo "Run with: ${BUILD_DIR}/devicemanager"
