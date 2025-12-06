# DeviceManager v0.2
### 프로젝트 목적
DeviceManager는 Zigbee, Matter Device를 관리, 제어하는 프로그램입니다.
- Zigbee Device는 Zigbee2MQTT 오픈소스 프로젝트를 통해서 제어합니다.
- C++ 개발: Matter SDK가 C++을 기본으로 제공하기 때문에, C++로 구현하여 Matter와 Zigbee 통합에 유리한 구조를 마련합니다.

### v0.2 목표
1. Zigbee Device를 제어하는 기능을 구현합니다.
2. Matter Device를 제어하는 기능을 구현합니다.
3. Zigbee Device와 Matter Device를 통합하여 제어합니다.


## 사용 라이브러리
### Shared libraries
- gdbus (glib-2.0, gio-2.0, gobject-2.0)
- [paho-mqtt-cpp](https://github.com/eclipse-paho/paho.mqtt.cpp)
- ObjectBox (데이터베이스)
- jsoncpp

## build, 실행 방법
1) **setup**: 필요 패키지 확인, submodule 초기화
```
./scripts/setup.sh
```
2) **build**: CMake를 사용하여 빌드. 빌드 타입(Debug/Release) 지정 가능. 미지정시 Debug 사용.
```
./scripts/build.sh [Debug|Release]
```
3) **run**: devicemanager 실행
```
./scripts/run.sh
```

## 2025.01.29
- Zigbee 제어 DBus Interface 가이드
  - DBus info
    - Service: `com.jivi.DeviceManager`
    - Method Interface: `com.jivi.DeviceManager.Method`
    - Signal Interface: `com.jivi.DeviceManager.Signal`
    - Object: `/com/jivi/DeviceManager`
    - Method: `GetDeviceIdNameList`, `GetDeviceInfo`, `RequestSetDevice`, `RequestDeviceRemove`, `RequestSetDeviceName`, `RequestZigbeePermitJoin`, `RequestZigbeePermitJoinStop`, `RequestMatterPermitJoin`, `RequestMatterPermitJoinStop`
    - Signal: `DeviceAdded`, `DeviceInfoUpdated`, `DeviceRemoved`, `DeviceRenamed`, `DeviceStateNotify`, `DeviceStateChanged`, `ZigbeePermitJoinCountdown`, `MatterPairingCountdown`, `ZigbeeStateChanged`, `MatterStateChanged`
  - DBus 테스트 커멘드
    - Get Device ID and Name list
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.GetDeviceIdNameList`
    - Get Device info
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.GetDeviceInfo string:"0x70b3d52b600bd4fa"`
    - Request Set Device name
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestSetDeviceName string:"0x70b3d52b600bd4fa" string:"가습기 콘센트"`
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestSetDeviceName string:"0xa4c138adf3375fc3" string:"거실조명"`
    - Request Set Device
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestSetDevice string:"0x70b3d52b600bd4fa" string:'{"state":"ON"}'`
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestSetDevice string:"거실조명" string:'{"state":"ON", "brightness": 180}'`
    - Request Device remove
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestDeviceRemove string:"0x70b3d52b600bd4fa" boolean:false boolean:false`
    - Request Zigbee Permit join
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestZigbeePermitJoin int32:10`
    - Request Zigbee Permit join stop
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestZigbeePermitJoinStop`
    - Request Matter Pairing start
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestMatterPairing string:"MT:CKRU68QJ01F-HK5VD00"`
    - Request Matter Pairing stop
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.Method.RequestMatterPairingStop`
    