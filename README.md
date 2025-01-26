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
- [paho-mqtt](https://github.com/eclipse/paho.mqtt.cpp)


## 2024.01.26
- Zigbee 제어 DBus Interface 구현.
  - DBus info
    - Service: `com.jibi.DeviceManager`
    - Interface: `com.jibi.DeviceManager.Method`
    - Object: `/com/jibi/DeviceManager`
    - Method: `GetDeviceList`, `GetDeviceInfo`, `SetDevice`, `RequestDeviceRemove`, `RequestSetDeviceName`, `RequestZigbeePermitJoin`, `RequestZigbeePermitJoinStop`, `RequestMatterPermitJoin`, `RequestMatterPermitJoinStop`
    - Signal: `NewDeviceAdded`, `DeviceRemoved`, `DeviceRenamed`, `DeviceState`, `DeviceStateChanged`, `ZigbeePermitjoinCountdown`, `MatterPermitjoinCountdown`, `ZigbeeState`, `MatterState`
  - DBus 테스트 커멘드
    - Get Device list
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.GetDeviceList`
    - Get Device info
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.GetDeviceInfo string:"0x70b3d52b600bd4fa"`
    - Set Device
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.SetDevice string:"0x70b3d52b600bd4fa" string:'{"state":"ON"}'`
    - Request Device remove
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestDeviceRemove string:"0x70b3d52b600bd4fa" boolean:false boolean:false`
    - Request Set Device name
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDeviceName string:"0x70b3d52b600bd4fa" string:"New Name"`
    - Request Zigbee Permit join
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestZigbeePermitJoin int32:10`
    - Request Zigbee Permit join stop
      - `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestZigbeePermitJoinStop`
    