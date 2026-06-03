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
- [sdbus-c++](https://github.com/Kistler-Group/sdbus-c++) (DBus; libsystemd 연동)
- [paho-mqtt-cpp](https://github.com/eclipse/paho.paho.mqtt.cpp)
- ObjectBox (Device/Endpoint 메타데이터 저장, jivi-core 모델)
- FlatBuffers **2.x** (ObjectBox 생성 코드 컴파일용, jivi-core CMake가 제공)
- jsoncpp

### jivi-core 연동

ObjectBox 스키마·생성 코드·FlatBuffers 2.x 헤더는 [jivi-core](../jivi-core)에서 관리합니다.

1. jivi-core 1회 설정: `cd ../jivi-core && ./scripts/setup.sh`
2. jivi-core 빌드·설치: `./scripts/build.sh` (생성 코드: `jivi-core/build/generated/objectbox/devicemanager/`)
3. device-manager 빌드 (기본 `JIVI_CORE_SRC=../jivi-core`)

apt `libflatbuffers-dev`(1.12)는 **사용하지 마세요**. 시스템 헤더가 ObjectBox `.obx.cpp`보다 먼저 잡히면 컴파일이 실패합니다.

CMake 옵션: `JIVI_CORE_SRC`, `JIVI_CORE_BUILD`, `JIVI_PREFIX` (기본 `/opt/jivi`).

## build, 실행 방법
1) **setup**: 필요 패키지 확인, submodule 초기화
```
./scripts/setup.sh
```
2) **jivi-core** (최초 1회 및 스키마 변경 시): `../jivi-core`에서 `setup.sh` / `build.sh`
3) **build**: CMake를 사용하여 빌드. 빌드 타입(Debug/Release) 지정 가능. 미지정시 Debug 사용.
```
./scripts/build.sh [Debug|Release]
```
4) **run**: devicemanager 실행
```
./scripts/run.sh
```

## DBus Interface 가이드

- 인터페이스는 JSON이 아닌 DBus 네이티브 타입(struct, `a{sv}` 등)을 사용합니다.
- 상세 스키마는 jivi_core의 `dbus/devicemanager/*.xml` 및 해당 README를 참고하세요.

### DBus Service
- Service Name: `com.jivi.DeviceManager`

### DeviceManager Interface
- **Object Path**: `/com/jivi/DeviceManager`
- **Interface**: `com.jivi.DeviceManager`
- **Methods**:
  - `GetDeviceIdPathList`: 등록된 모든 Device의 ID와 DBus Object Path 목록 반환
    - 반환값: `a{ss}` (deviceId -> devicePath 매핑)
  - `RequestDeviceRemove`: Device 제거 요청
    - 입력: `deviceId` (string), `forceRemove` (boolean), `block` (boolean)
    - 반환값: `resultCode` (int32)
  - `RequestSetDeviceName`: Device 이름 변경 요청
    - 입력: `deviceId` (string), `deviceName` (string)
    - 반환값: `resultCode` (int32)
- **Signals**:
  - `DeviceAdded`: 새 Device 추가 시 발생
    - 파라미터: `deviceId` (string), `devicePath` (string)
  - `DeviceRemoved`: Device 제거 시 발생
    - 파라미터: `deviceId` (string), `devicePath` (string)

### Controller Interface (Zigbee/Matter)
- **Object Path**: 
  - `/com/jivi/DeviceManager/ZigbeeController` (Zigbee)
  - `/com/jivi/DeviceManager/MatterController` (Matter)
- **Interface**: `com.jivi.DeviceManager.Controller`
- **Methods**:
  - `StartPairing`: 페어링 시작 요청
    - 입력: `time` (int32, 초 단위 페어링 시간)
    - 반환값: `resultCode` (int32)
  - `StopPairing`: 페어링 중지 요청
    - 반환값: `resultCode` (int32)
- **Signals**:
  - `PairingCountdown`: 페어링 중일 때 남은 시간 알림
    - 파라미터: `pairingCountdownSec` (int32)
  - `ControllerStateChanged`: Controller 상태 변경 알림
    - 파라미터: `state` (boolean, false: 사용불가, true: 사용가능)

### Device Interface
- **Object Path**: `/com/jivi/DeviceManager/Device/{deviceId}` (각 Device마다 고유한 Object Path)
- **Interface**: `com.jivi.DeviceManager.Device`
- **Methods**:
  - `GetInfo`: Device 정보 조회
    - 반환값: `deviceInfo` struct `(ssssssssbbbas)` = protocolType, deviceId, name, type, description, model, vendor, powerSource, interviewCompleted, interviewing, supportsOta, endpointIds
  - `GetEndpointIdPathList`: Endpoint ID와 Path 목록 조회
    - 반환값: `a{ss}` (endpointId -> endpointPath 매핑)
  - `SetName`: Device 이름 변경 요청
    - 입력: `deviceName` (string)
    - 반환값: `resultCode` (int32)
  - `GetName`: Device 이름 조회
    - 반환값: `deviceName` (string), `resultCode` (int32)
- **Signals**:
  - `NameChanged`: Device 이름 변경 시 발생
    - 파라미터: `deviceName` (string)

### Endpoint Interface
- **Object Path**: `/com/jivi/DeviceManager/Device/{deviceId}/{endpointId}` (GetEndpointIdPathList로 얻은 path 사용. 예: `.../Device/0xa8.../_global`)
- **Interface**: `com.jivi.DeviceManager.Endpoint`
- **Methods**:
  - `GetInfo`: Endpoint 정보 조회
    - 반환값: `endpointInfo` struct `(ssssa(ssssia{sv}))` = protocolType, deviceId, endpointId, name, exposes[] (type, property, label, description, access, attributes)
  - `GetState`: Endpoint 상태 조회
    - 반환값: `endpointState` struct `(ssa{sv}uy)` = deviceId, endpointId, state `a{sv}`(속성→값), lastSeen, linkQuality
  - `SetState`: Endpoint 제어(set) 요청
    - 입력: `state` `a{sv}` (속성명→값 맵)
    - 반환값: `resultCode` (int32)
  - `SetName`: Endpoint 이름 변경 요청
    - 입력: `deviceName` (string)
    - 반환값: `resultCode` (int32)
  - `GetName`: Endpoint 이름 조회
    - 반환값: `deviceName` (string), `resultCode` (int32)
- **Signals**:
  - `StateNotify`: 상태 알림 (변경 없어도 주기적 발생 가능)
    - 파라미터: `state` `a{sv}` (속성→값 맵)
  - `NameChanged`: Endpoint 이름 변경 시 발생
    - 파라미터: `deviceName` (string)

## DBus 테스트 커멘드

### DeviceManager Interface
- **Get Device ID and Path list**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.GetDeviceIdPathList
  ```

- **Request Set Device name**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.RequestSetDeviceName string:"0xa81710b91fc00000" string:"테이블조명"
  ```

- **Request Device remove**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager com.jivi.DeviceManager.RequestDeviceRemove string:"0x70b3d52b600bd4fa" boolean:false boolean:false
  ```

### Controller Interface
- **Request Zigbee Permit join (Start Pairing)**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/ZigbeeController com.jivi.DeviceManager.Controller.StartPairing int32:10
  ```

- **Request Zigbee Permit join stop (Stop Pairing)**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/ZigbeeController com.jivi.DeviceManager.Controller.StopPairing
  ```

- **Request Matter Pairing start**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/MatterController com.jivi.DeviceManager.Controller.StartPairing int32:60
  ```

- **Request Matter Pairing stop**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/MatterController com.jivi.DeviceManager.Controller.StopPairing
  ```

### Device Interface
- **Get Device info** (반환: struct `(ssssssssbbbas)`)
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.GetInfo
  ```

- **Get Endpoint ID and Path list**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.GetEndpointIdPathList
  ```

- **Get Device name**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.GetName
  ```

- **Set Device name**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000 com.jivi.DeviceManager.Device.SetName string:"테이블조명"
  ```

### Endpoint Interface
- **Get Endpoint info** (반환: struct `(ssssa(ssssia{sv}))`)
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000/_global com.jivi.DeviceManager.Endpoint.GetInfo
  ```

- **Get Endpoint state** (반환: struct `(ssa{sv}uy)`)
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000/_global com.jivi.DeviceManager.Endpoint.GetState
  ```

- **Set Endpoint state** — 입력 타입이 `a{sv}`이므로 `dbus-send`로는 복합 인자 전달이 불편합니다. jivi_core의 EndpointClient 등 클라이언트 사용을 권장합니다.

- **Get Endpoint name**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000/_global com.jivi.DeviceManager.Endpoint.GetName
  ```

- **Set Endpoint name**
  ```bash
  dbus-send --session --print-reply --dest=com.jivi.DeviceManager /com/jivi/DeviceManager/Device/0xa81710b91fc00000/_global com.jivi.DeviceManager.Endpoint.SetName string:"조명"
  ```   
