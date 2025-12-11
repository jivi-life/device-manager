#!/bin/bash

# 이 파일의 경로 확인
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

# 아키텍처 확인
ARCH=$(uname -m)

# 아키텍처에 따라 실행 파일 선택
if [ "$ARCH" = "x86_64" ]; then
    echo "x86_64"
elif [ "$ARCH" = "aarch64" ]; then
    echo "aarch64"
else
    echo "지원하지 않는 아키텍처입니다: $ARCH"
    exit 1
fi

if ! command -v gdbus-codegen >/dev/null 2>&1; then
    echo "Error: gdbus-codegen is not installed"
    echo "Please install glib2.0-dev package"
    echo "Ubuntu/Debian: sudo apt-get install libglib2.0-dev"
    echo "CentOS/RHEL: sudo yum install glib2-devel"
    exit 1
fi

# SCRIPT_DIR에 있는 모든 .xml 파일 처리
for xml_file in "$SCRIPT_DIR"/*.xml; do
    # 파일이 존재하는지 확인
    if [ ! -f "$xml_file" ]; then
        continue
    fi
    
    # 파일명에서 경로와 확장자 제거 후 소문자로 변환
    filename=$(basename "$xml_file" .xml)
    lowercase_name=$(echo "$filename" | tr '[:upper:]' '[:lower:]')
    
    echo "처리 중: $filename"
    
    # codegen 파일 처리
    gdbus-codegen \
        --generate-c-code "$lowercase_name" \
        --interface-prefix com. \
        --output-directory "$SCRIPT_DIR/.." \
        "$xml_file"
    
    # gdbus rst 생성
    gdbus-codegen \
        --generate-rst "$SCRIPT_DIR/rst-$lowercase_name" \
        --interface-prefix com. \
        "$xml_file"
done

echo "gdbus inferfase code 생성 완료"
