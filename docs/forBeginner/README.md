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
- sdbus-cpp from https://github.com/Kistler-Group/sdbus-cpp.git
- sqlite3
- libsqlite3-dev
- sqlitecpp from https://github.com/SRombauts/SQLiteCpp.git
  - `git clone https://github.com/SRombauts/SQLiteCpp.git`
  - `mkdir build && cd build && cmake .. && make`
  - `sudo make install`

## 부가 패키지 설치


## 프로젝트 빌드 및 실행 방법
- `mkdir build && cd build && cmake .. && make`
- `./DeviceManager`

## 문제 해결
- DeviceManager 빌드 시 sdbus-cpp 가 없다고 할 때 
  - `ldconfig` 명령어를 통해 명시적으로 라이브러리를 링크하도록 함
- DeviceManager 실행 시 시리얼포트 연결 권한이 없다고 할 때 
  - `sudo usermod -a -G dialout $USER`
  - 시스템을 재시작 후 `id -Gn` 명령으로 현재 사용자가 속한 그룹을 확인
- ~~DeviceManager 실행 시 ping 에 실패할 때~~
  