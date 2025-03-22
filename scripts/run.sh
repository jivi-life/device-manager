#!/usr/bin/env bash
set -e

OUT_DIR="${1:-out/dev}"

# 프로젝트 root 디렉토리 경로
ROOT_DIR="$(cd "$(dirname "$(dirname "${BASH_SOURCE[0]}")")" && pwd)"
BIN_DIR="$ROOT_DIR/$OUT_DIR/obj/bin"
DB_FILE="jibi.db3"

# jibi.db3 파일이 없으면 복사
if [ ! -f "$BIN_DIR/$DB_FILE" ]; then
  if [ -f "$ROOT_DIR/$DB_FILE" ]; then
    echo "📂 Copying $DB_FILE to binary directory..."
    cp "$ROOT_DIR/$DB_FILE" "$BIN_DIR/"
  else
    echo "❌ $DB_FILE not found in project root."
    exit 1
  fi
else
  echo "✅ $DB_FILE already exists in binary directory. Skipping copy."
fi

# devicemanager 실행
echo "🚀 Running devicemanager..."
cd "$BIN_DIR"
./devicemanager
