#!/usr/bin/env bash
set -e

OUT_DIR="${1:-out/dev}"

echo "🏗️ Generating build config for $OUT_DIR"
gn gen "$OUT_DIR"

echo "🔨 Building devicemanager..."
ninja -C "$OUT_DIR"

echo "✅ Build completed. Run with:"
echo "./$OUT_DIR/obj/bin/devicemanager"