# DeviceManager v0.2
### 프로젝트 목적
DeviceManager는 Zigbee, Matter Device를 관리, 제어하는 프로그램입니다.
- Zigbee Device는 Zigbee2MQTT 오픈소스 프로젝트를 통해서 제어합니다.
- C++ 개발: Matter SDK가 C++을 기본으로 제공하기 때문에, C++로 구현하여 Matter와 Zigbee 통합에 유리한 구조를 마련합니다.

### v0.2 목표
1. Zigbee Device를 제어하는 기능을 구현합니다.
2. Matter Device를 제어하는 기능을 구현합니다.
3. Zigbee Device와 Matter Device를 통합하여 제어합니다.


## 설치 필요 외부 동적 라이브러리
- [sdbus](https://github.com/Kistler-Group/sdbus-cpp)
- [paho-mqtt_1.3.x](https://github.com/eclipse-paho/paho.mqtt.cpp/tree/v1.3.x)

## 설치 불필요 내부 정적 라이브러리 또는 파일
- [SQLiteCpp](https://github.com/SRombauts/SQLiteCpp) : Submodule로 포함되어 있습니다. sqlite3도 포함되어 있습니다.
- [nlohmann/json](https://github.com/nlohmann/json) : 헤더파일 자체로 포함되어 있습니다.

## 프로그램 구동 시 주의사항
- `jibi.db3` 파일을 실행할 `DeviceManager` 프로그램과 같은 디렉토리에 위치해야 합니다.
- 최초 clone 후 Submodule로 포함되어있는 SQLiteCpp 소스를 가져오기 위해 `git submodule update --init --recursive` 명령어를 수행해야 합니다.

## build 방법
```
$ mkdir build && sudo cp jibi.db3 /build   // build 폴더 생성, db 파일 복사
$ cd build  // build 안으로 이동
$ cmake ..  // 상위폴더의 CMakeLists.txt를 읽어 makefile 생성
$ make      // 컴파일하여 실행가능파일 생성
$ make install  // 실행파일 설치
```

## 2024.01.29
- Zigbee 제어 DBus Interface 가이드
  - DBus info
    - Service: `com.jibi.DeviceManager`
    - Method Interface: `com.jibi.DeviceManager.Method`
    - Signal Interface: `com.jibi.DeviceManager.Signal`
    - Object: `/com/jibi/DeviceManager`
    - Method: `GetDeviceIdNameList`, `GetDeviceInfo`, `RequestSetDevice`, `RequestDeviceRemove`, `RequestSetDeviceName`, `RequestZigbeePermitJoin`, `RequestZigbeePermitJoinStop`, `RequestMatterPermitJoin`, `RequestMatterPermitJoinStop`
    - Signal: `DeviceAdded`, `DeviceInfoUpdated`, `DeviceRemoved`, `DeviceRenamed`, `DeviceStateNotify`, `DeviceStateChanged`, `ZigbeePermitJoinCountdown`, `MatterPermitJoinCountdown`, `ZigbeeStateChanged`, `MatterStateChanged`
  - DBus 테스트 커멘드
    - Get Device ID and Name list
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.GetDeviceIdNameList`
    - Get Device info
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.GetDeviceInfo string:"0x70b3d52b600bd4fa"`
    - Request Set Device name
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDeviceName string:"0x70b3d52b600bd4fa" string:"가습기 콘센트"`
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDeviceName string:"0xa4c138adf3375fc3" string:"거실조명"`
    - Request Set Device
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:"0x70b3d52b600bd4fa" string:'{"state":"ON"}'`
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:"거실조명" string:'{"state":"ON", "brightness": 180}'`
    - Request Device remove
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestDeviceRemove string:"0x70b3d52b600bd4fa" boolean:false boolean:false`
    - Request Zigbee Permit join
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestZigbeePermitJoin int32:10`
    - Request Zigbee Permit join stop
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestZigbeePermitJoinStop`
    - Request Matter Permit join
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestMatterPermitJoin int32:10`
    - Request Matter Permit join stop
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestMatterPermitJoinStop`
    