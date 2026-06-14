#!/usr/bin/env bash
set -e

# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd "$SCRIPT_DIR" && cd .. && pwd)"

# 빌드 타입 (기본값: Debug)
BUILD_TYPE="${1:-Debug}"
BUILD_DIR="${ROOT_DIR}/build"

# jivi-core 설치(배포) 경로: 2번째 인자 > JIVI_PREFIX 환경변수 > 기본값(/opt/jivi)
# 빌드는 이 설치본만 참조한다. 존재/완전성 검증은 CMake 가 수행한다.
JIVI_PREFIX="${2:-${JIVI_PREFIX:-/opt/jivi}}"

# C++23 지원 g++ 자동 선택 (CXX 미지정 시). 최신 버전 우선.
JIVI_MIN_GXX=13
select_cxx() {
    local cand ver cached
    if [[ -z "${CXX:-}" ]]; then   # 사용자가 직접 지정했으면 존중
        for cand in g++-15 g++-14 g++-13 g++; do
            command -v "$cand" >/dev/null 2>&1 || continue
            ver="$("$cand" -dumpversion | cut -d. -f1)"
            if [[ "$ver" -ge "$JIVI_MIN_GXX" ]]; then
                export CXX="$cand"
                if command -v "${cand/g++/gcc}" >/dev/null 2>&1; then
                    export CC="${cand/g++/gcc}"
                fi
                echo "🔧 Using compiler: $CXX (gcc $ver)"
                break
            fi
        done
        if [[ -z "${CXX:-}" ]]; then
            echo "❌ C++23 지원 g++(>= ${JIVI_MIN_GXX})를 찾지 못했습니다."
            echo "   설치: sudo apt install g++-13   (또는 그 이상)"
            exit 1
        fi
    fi
    cached="${BUILD_DIR}/CMakeCache.txt"
    if [[ -f "$cached" ]] && ! grep -q "CMAKE_CXX_COMPILER:.*$(command -v "$CXX")" "$cached" 2>/dev/null; then
        echo "⚠️  기존 ${BUILD_DIR} 가 다른 컴파일러로 구성돼 있을 수 있습니다. 바꾸려면 해당 디렉토리를 지우세요."
    fi
}
select_cxx

echo "🏗️ Configuring CMake build (${BUILD_TYPE})..."
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DJIVI_PREFIX="${JIVI_PREFIX}"

echo "🔨 Building devicemanager..."
cmake --build "$BUILD_DIR" -j$(nproc)

echo "✅ Build completed!"
echo "Run with: ${BUILD_DIR}/devicemanager"
