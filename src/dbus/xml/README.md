# DBus method, signal 작성, 적용 가이드.

### 1. XML 파일을 작성
- 가능한 객체 지향 구조에 맞도록 xml 파일을 생성
- ex) `DBus_DeviceManager.xml`, `DBus_DeviceManager_Controller.xml`, `DBus_DeviceManager_Device.xml` 파일을 xml 포멧에 맞게 작성 한다.

### 2. 스크립트 실행
- `create_xml2gdbus-codegen.sh` 을 실행.

### 3. 생성된 파일 확인
- `src/dbus/` 경로에 xml 파일명의 lower case로 .c .h 파일 생성

### 4. 생성된 파일을 import 해서 구현
- 생성된 파일은 dbus skeleton 으로 참조해서 구현

#### 참고.
- 이 폴더(src/dbus/xml/)는 실제 빌드 시 사용하지 않는 폴더임.
- .xml, .rst 파일은 다른 모듈들에서 참고할 수 있도록 문서화 하여 제공됨. (구현 필요)