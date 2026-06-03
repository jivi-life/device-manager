#!/usr/bin/env bash
set -e
# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd $SCRIPT_DIR && cd .. && pwd)"

BUILD_DIR="${ROOT_DIR}/build"
BIN_PATH="${BUILD_DIR}/devicemanager"

# 빌드 파일 확인
if [ ! -f "$BIN_PATH" ]; then
  echo "❌ devicemanager not found. Please build first: ./scripts/build.sh"
  exit 1
fi

# devicemanager 실행
echo "🚀 Running devicemanager..."
exec "$BIN_PATH"
