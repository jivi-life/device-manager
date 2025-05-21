#!/usr/bin/env bash
set -e
# 프로젝트 root 디렉토리 경로
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR="$(cd $SCRIPT_DIR && cd .. && pwd)"
JIVI_DATABASE_DIR="$ROOT_DIR/third_party/jivi-database/database"

OUT_DIR="${1:-out/dev}"

BIN_DIR="$ROOT_DIR/$OUT_DIR/obj/bin"
DB_FILE="devicemanager.db"

# devicemanager.db 파일이 없으면 복사
if [ ! -f "$BIN_DIR/$DB_FILE" ]; then
  if [ -f "$JIVI_DATABASE_DIR/$DB_FILE" ]; then
    echo "📂 Copying $DB_FILE to binary directory..."
    cp "$JIVI_DATABASE_DIR/$DB_FILE" "$BIN_DIR/"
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
