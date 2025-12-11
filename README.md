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

## 2025.12.11
- Zigbee 제어 DBus Interface 가이드
  - DBus Service: `com.jivi.DeviceManager`
  
  ### DeviceManager Interface
  - Object: `/com/jivi/DeviceManager`
  - Interface: `com.jivi.DeviceManager`
  - Methods:
    - `GetDeviceIdPathList`: 등록된 모든 Device의 ID와 DBus Object Path 목록 반환 (반환값: `a{ss}`)
    - `RequestDeviceRemove`: Device 제거 요청
    - `RequestSetDeviceName`: Device 이름 변경 요청
  - Signals:
    - `DeviceAdded`: 새 Device 추가 시 발생 (deviceId, devicePath)
    - `DeviceRemoved`: Device 제거 시 발생 (deviceId, devicePath)
    - `DeviceRenamed`: Device 이름 변경 시 발생 (deviceId, deviceName)
  
  ### Controller Interface (Zigbee/Matter)
  - Object: 
    - `/com/jivi/DeviceManager/ZigbeeController` (Zigbee)
    - `/com/jivi/DeviceManager/MatterController` (Matter)
  - Interface: `com.jivi.DeviceManager.Controller`
  - Methods:
    - `StartPairing`: 페어링 시작 (time: 초 단위 페어링 시간)
    - `StopPairing`: 페어링 중지
  - Signals:
    - `PairingCountdown`: 페어링 카운트다운 (pairingCountdownSec)
    - `ControllerStateChanged`: Controller 상태 변경 (state: boolean)
  
  ### Device Interface
  - Object: `/com/jivi/DeviceManager/Device/{deviceId}` (각 Device마다 고유한 Object Path)
  - Interface: `com.jivi.DeviceManager.Device`
  - Methods:
    - `GetInfo`: Device 정보 조회 (반환값: JSON 문자열)
    - `GetState`: Device 상태 조회 (반환값: JSON 문자열)
    - `SetState`: Device 제어 요청 (stateJson: JSON 문자열, 반환값: resultCode)
  - Signals:
    - `StateNotify`: Device 상태 정보 수신 시 발생 (상태 변경 여부와 관계없이 발생)
    - `StateChanged`: Device 상태 변경 시 발생 (상태가 실제로 변경된 경우만 발생)
    - `InfoUpdated`: Device 정보 업데이트 시 발생 (infoJson)
  
  - DBus 테스트 커멘드
    - Get Device ID and Path list (DeviceManager)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.GetDeviceIdPathList`
    - Request Set Device name (DeviceManager)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.RequestSetDeviceName string:"0xa81710b91fc00000" string:"테이블조명"`
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.RequestSetDeviceName string:"0xa4c1388850daec6e" string:"테이블블조명스위치"`
    - Request Device remove (DeviceManager)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.RequestDeviceRemove string:"0x70b3d52b600bd4fa" boolean:false boolean:false`
    - Request Zigbee Permit join (ZigbeeController)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/ZigbeeController com.jivi.DeviceManager.Controller.StartPairing int32:10`
    - Request Zigbee Permit join stop (ZigbeeController)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/ZigbeeController com.jivi.DeviceManager.Controller.StopPairing`
    - Request Matter Pairing start (MatterController)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/MatterController com.jivi.DeviceManager.Controller.StartPairing int32:60`
    - Request Matter Pairing stop (MatterController)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/MatterController com.jivi.DeviceManager.Controller.StopPairing`
    - Get Device info (Device)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.GetInfo`
    - Get Device state (Device)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.GetState`
    - Request Set Device state (Device)
      - `dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.SetState string:'{"state":"ON"}'`   
