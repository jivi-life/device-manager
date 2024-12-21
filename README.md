DeviceManager 재구성 v0.1
- 재구성, 재구현하는 이유.
  - 기존 Zigbee2MQTT를 사용하는 방식에서 TI 칩셋(일단은 CC2652P)에서 제공하는 z-stack, znp(zigbee network protocol)를 사용하여 직접 구현.
  - Go를 사용하지 않는다. C++을 사용하여 구현한다. Matter SDK가 C++로 기본 제공되고 있기 때문(Python도 있으나 C++을 포기할 이유는 없음)
  - Zigbee에서 사용하는 Device를 Cluster 단위로 구분하여 제어, 관리하는 개념이 Matter에서도 이어지기 때문에 Zigbee를 직접 구현하여 Cluster를 다루게되면 Matter Device와 Zigbee Device의 통합이 수월 할 것으로 예상됨.

- v0.1 의 목표
  - Zigbee Coordinator 기능 구현.

---

### 2024.12.21

Device 의 join 과 leave, join된 device 가 보내는 데이터 확인 가능.
- Device join.
  - join 시 interview 가 완벽하게 실행되지는 않음.(미구현 있음)
  - join 동작을 위해서는 devicemanager에게 dbus 요청을 보내주어야 함.(30초동안 Device join 가능)  
`dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.StartZigbeePermitJoin`
- Device leave
  - Device를 pairing 모드로 가면 leave 동작 함.
