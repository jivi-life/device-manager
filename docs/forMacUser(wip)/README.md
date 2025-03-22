# 맥 개발환경 세팅 및 실행 방법 

# ⚠️ WIP : 아직 완료되지 않은 문서임 ⚠️

## 로컬에서
  - VS Code extension 설치
    - Remote Development
    - Docker
  - `cd docs/forMacUser && docker compose up -d` # 컨테이너 실행 시 패키지 설치 명령어가 수행되므로 시간이 오래 걸릴 수 있음 (약 2분)
  - 컨테이너 기동 후 Docker extension의 컨테이너 목록에 devicemanaget-dev 가 보이는 지 확인
  - 컨테이너 명을 우클릭하여 `Attach Visual Studio Code`를 선택하면 새 창이 열리며 컨테이너 내부로 연결됨
## 컨테이너 내부에서
  - /workspace 폴더 open
  ~~- `mkdir build && cd build && cmake .. && cmake --build . && ./DeviceManager`~~



