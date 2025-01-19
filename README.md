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


## 2024.01.19
- 기본적인 Mqtt 통신 구현.
- DBus 로 Zigbee Device permit join, Set request 가능.
  - Start permitjoin: `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.StartZigbeePermitJoin int32:10`
  - Stop permitjoin: `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.StopZigbeePermitJoin`
  - Get Device list: `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.GetDeviceIdList`
  - Set Device: `dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.SetDevice string:"0x70b3d52b600bd4fa" string:"{\"state\":\"ON\"}"`
