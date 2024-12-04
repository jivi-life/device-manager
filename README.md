DeviceManager 재구성 v0.1
- 재구성, 재구현하는 이유.

  - 기존 Zigbee2MQTT를 사용하는 방식에서 TI 칩셋(일단은 CC2652P)에서 제공하는 z-stack, znp(zigbee network protocol)를 사용하여 직접 구현.
  - Go를 사용하지 않는다. C++을 사용하여 구현한다. Matter SDK가 C++로 기본 제공되고 있기 때문(Python도 있으나 C++을 포기할 이유는 없음)
  - Zigbee에서 사용하는 Device를 Cluster 단위로 구분하여 제어, 관리하는 개념이 Matter에서도 이어지기 때문에 Zigbee를 직접 구현하여 Cluster를 다루게되면 Matter Device와 Zigbee Device의 통합이 수월 할 것으로 예상됨.

- v0.1 의 목표
  - Zigbee Coordinator 기능 구현.