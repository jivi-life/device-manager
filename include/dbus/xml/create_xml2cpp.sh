#!/bin/bash

# 아키텍처 확인
ARCH=$(uname -m)

# 아키텍처에 따라 실행 파일 선택
if [ "$ARCH" = "x86_64" ]; then
    XML2CPP="./sdbus-c++-xml2cpp_amd"
elif [ "$ARCH" = "aarch64" ]; then
    XML2CPP="./sdbus-c++-xml2cpp_arm" 
else
    echo "지원하지 않는 아키텍처입니다: $ARCH"
    exit 1
fi

# 실행 파일이 존재하는지 확인
if [ ! -f "$XML2CPP" ]; then
    echo "실행 파일을 찾을 수 없습니다: $XML2CPP"
    exit 1
fi

# 실행 권한 부여
chmod +x $XML2CPP

# XML 파일들이 존재하는지 확인
for xml_file in "DeviceManager_DBus_Method.xml" "DeviceManager_DBus_Signal.xml"; do
    if [ ! -f "$xml_file" ]; then
        echo "XML 파일을 찾을 수 없습니다: $xml_file"
        exit 1
    fi
done

# XML 파일 처리
$XML2CPP --adapter=DBus_Method_adapter.h DeviceManager_DBus_Method.xml
$XML2CPP --adapter=DBus_Signal_adapter.h DeviceManager_DBus_Signal.xml

# $XML2CPP --proxy=DBusReceiver_client.h DeviceManager.xml
# $XML2CPP --proxy=DBusSender_client.h DeviceManager.Signal.xml

echo "헤더 및 CPP 파일 생성 완료"
