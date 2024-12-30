# DeviceManager v0.1
### 프로젝트 목적
DeviceManager는 기존의 Zigbee2MQTT 방식을 대체하여 TI CC2652P 칩셋에서 제공하는 Z-Stack 및 ZNP(Zigbee Network Protocol)를 활용해 Zigbee 네트워크를 직접 구현합니다. 이는 다음과 같은 이유에서 중요한 의미를 가집니다.

- C++ 활용: Matter SDK가 C++을 기본으로 제공하기 때문에, Python 대신 C++로 구현하여 Matter와 Zigbee 통합에 유리한 구조를 마련합니다.
- 클러스터 기반 관리: Zigbee와 Matter 모두 클러스터 기반으로 디바이스를 제어 및 관리합니다. Zigbee 클러스터의 직접 구현 경험은 Matter 디바이스와의 통합에 핵심적인 역할을 할 것으로 예상됩니다.

### v0.1 목표
첫 번째 버전(v0.1)은 기본적인 Zigbee 코디네이터 기능을 구현하는 데 초점을 맞춥니다.
#### 주요 목표
1. Zigbee 코디네이터 구현
    - 네트워크 형성 및 디바이스 관리.
    - 메시지 송수신을 포함한 기본적인 Zigbee 기능.
2. 참고 소스 활용
    - [zigbee-herdsman](https://github.com/Koenkk/zigbee-herdsman) 오픈소스를 참고하여 효율적인 구현 방향 설정.
3. 기본 기능 구현
    - 모든 기능을 한 번에 구현하기보다, 안정적인 워크플로우를 우선적으로 구축하고 이를 기반으로 확장 및 고도화.
    - 초기 단계에서는 기본적인 동작과 안정성을 검증하는 데 초점을 맞춤.

---

### 2024.12.21

Device 의 join 과 leave, join된 device 가 보내는 데이터 확인 가능.
- Device join.
  - join 시 interview 가 완벽하게 실행되지는 않음.(미구현 있음)
  - join 동작을 위해서는 devicemanager에게 dbus 요청을 보내주어야 함.(30초동안 Device join 가능)  
`dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.StartZigbeePermitJoin`
- Device leave
  - Device를 pairing 모드로 가면 leave 동작 함.
