# HA MCP read-only data collection

통합 device-manager MCP에 연결해 읽기 전용 tool을 호출하고 전체 응답을 저장한다.

```bash
uv run tests/ha_mcp/read_tools.py
uv run tests/ha_mcp/read_tools.py --url http://127.0.0.1:8087/api/v1/mcp --max-entities 5
uv run tests/ha_mcp/read_tools.py --log-file /tmp/ha-read.jsonl
```

기본 로그 위치는 `tests/logs/read-tools-<UTC 시각>.jsonl`이다. 지정한 파일이 이미
있으면 뒤에 추가한다. 각 줄은 독립된 JSON이고 한글과 전체 응답 데이터를 보존한다.
`rpc` 기록에는 요청 인자, HTTP 상태, 응답 원문(`response_body`), 파싱한 응답
(`response`), 소요 시간, 성공 여부와 오류가 들어간다. 실제 데이터는
`response.result.structuredContent`에서 확인한다. 호출마다 파일을 flush하므로
실행 도중에도 읽을 수 있다. 마지막 `summary`에는 요청 수와 실패 수를 남긴다.

현재 노출된 tool 중 `readOnlyHint: true`이며 호출 방법이 정의된 tool만 실행한다.
영역 목록, 새 기기 목록, 1초 대기 조회, 기본/진단 포함 엔티티 목록을 수집하고,
진단 포함 목록의 각 엔티티에 대해 상태·기능·이름 해석을 조회한다.
`--max-entities` 기본값 0은 전체 조회이며, 양수로 상세 조회 개수를 제한할 수 있다.
서비스가 숨김/비활성 엔티티를 목록에서 제외하므로 이 엔티티들은 수집되지 않는다.
페어링 시작 없이 현재 감지 내역만 조회하므로 새 기기 목록은 비어 있을 수 있다.

실패한 호출도 로그에 남기고 다음 호출을 계속한다. 실패가 있으면 종료 코드는 1이다.
프로필에 없는 tool은 호출하지 않으며, 쓰기 tool과 대상이 없는 조회는 `skip`으로
기록한다. 생성된 로그 디렉터리는 Git에서 제외한다.
