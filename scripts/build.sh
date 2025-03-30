#!/usr/bin/env bash
set -e
# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd $SCRIPT_DIR && cd .. && pwd)"

OUT_DIR="${1:-out/dev}"

# connectedhomeip activate.sh
source $ROOT_DIR/third_party/connectedhomeip/scripts/activate.sh

echo "🏗️ Generating build config for $OUT_DIR"
gn gen "$ROOT_DIR/$OUT_DIR"

echo "🔨 Building devicemanager..."
ninja -C "$ROOT_DIR/$OUT_DIR"

echo "✅ Build completed. Run with:"
echo "$ROOT_DIR/$OUT_DIR/obj/bin/devicemanager"