# README for beginner
## 필수 패키지 설치
- git
- build-essential
- software-properties-common
- gcc
- g++
- cmake
- pkg-config
- libsystemd-dev

## jivi-core / FlatBuffers

DeviceManager는 jivi-core의 ObjectBox 생성 코드를 컴파일합니다. FlatBuffers는 **2.x**(CMake FetchContent)를 쓰며, apt `libflatbuffers-dev`(1.12)와 혼용하면 안 됩니다.

```bash
cd ../../jivi-core
./scripts/setup.sh
./scripts/build.sh
cd ../device-manager
./scripts/build.sh
```

## 문제 해결
- ObjectBox / `AddElement` 컴파일 오류: jivi-core를 먼저 빌드했는지, `jivi_core::flatbuffers`가 링크되는지 확인. `/usr/include/flatbuffers`(1.12)만 쓰고 있지 않은지 확인.
- DeviceManager 빌드 시 sdbus-cpp 가 없다고 할 때 
  - `ldconfig` 명령어를 통해 명시적으로 라이브러리를 링크하도록 함
- DeviceManager 실행 시 시리얼포트 연결 권한이 없다고 할 때 
  - `sudo usermod -a -G dialout $USER`
  - 시스템을 재시작 후 `id -Gn` 명령으로 현재 사용자가 속한 그룹을 확인
- ~~DeviceManager 실행 시 ping 에 실패할 때~~
  