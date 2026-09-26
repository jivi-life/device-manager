#!/usr/bin/env python
"""device-manager가 제공하는 HA MCP를 사용해보는 클라이언트 프로그램.

pytest가 아니라 그냥 실행한다. jivi-agent가 있을 자리에서 이 서비스를
소비자로서 써보는 별개의 프로그램이다 — 떠 있는 서비스에 붙어서
에이전트가 하는 순서대로 진행한다: 버전 협상 → tool 목록 → tool 사용.

    uv run jivi-device-service                 # 다른 터미널에서 통합 서비스를 띄운다
    uv run tests/ha_mcp/run.py          # 그리고 이걸 실행한다

읽기 전용 tool만 쓴다 — 상태를 바꾸지 않으므로 몇 번 돌려도 안전하다.
"""

from __future__ import annotations

import argparse
import json
import sys
from typing import Any

import httpx

VERSION = "2026-07-28"
DEFAULT_URL = "http://127.0.0.1:8087/api/v1/mcp"

_next_id = 0


def rpc(http: httpx.Client, url: str, method: str, params: dict[str, Any] | None = None) -> Any:
    """MCP 요청 1건. 헤더와 _meta 프레이밍은 jivi-agent와 같다."""
    global _next_id
    _next_id += 1
    body_params = dict(params or {})
    body_params["_meta"] = {"io.modelcontextprotocol/protocolVersion": VERSION}

    headers = {"Mcp-Method": method}
    if method == "tools/call":
        headers["Mcp-Name"] = str(body_params["name"])

    r = http.post(
        url,
        json={"jsonrpc": "2.0", "id": _next_id, "method": method, "params": body_params},
        headers=headers,
    )
    r.raise_for_status()
    resp = r.json()
    assert "error" not in resp, f"{method} 실패: {resp['error']}"
    result = resp["result"]
    assert result["resultType"] == "complete", result
    return result


def call_tool(http: httpx.Client, url: str, name: str, args: dict[str, Any]) -> Any:
    """tool을 호출한다. 실행 실패는 isError로 오므로 그대로 돌려준다."""
    return rpc(http, url, "tools/call", {"name": name, "arguments": args})


def main() -> int:
    ap = argparse.ArgumentParser(description="통합 device-manager의 HA MCP를 사용해본다.")
    ap.add_argument("--url", default=DEFAULT_URL)
    args = ap.parse_args()
    url = args.url

    with httpx.Client(timeout=30.0) as http:
        # 1) 버전 협상 — 핸드셰이크는 없고 discover가 진입점이다.
        info = rpc(http, url, "server/discover")
        assert info["supportedVersions"] == [VERSION], info
        server = info["_meta"]["io.modelcontextprotocol/serverInfo"]
        print(f"서버: {server['name']} {server['version']} (MCP {VERSION})")

        # 2) 무엇을 쓸 수 있는지 인지한다.
        tools = rpc(http, url, "tools/list")["tools"]
        print(f"\ntool {len(tools)}개:")
        for t in tools:
            ann = t["annotations"]
            flags = "".join(
                ch for ch, on in zip("RDI", (ann["readOnlyHint"], ann["destructiveHint"],
                                             ann["idempotentHint"]), strict=True) if on
            )
            print(f"  {t['name']:20s} [{flags or '-':3s}] {t['description'][:50]}")
        names = {t["name"] for t in tools}

        # 3) 기기 목록을 받아본다.
        if "list_entities" not in names:
            print("\nruntime profile이 아니라 여기서 멈춘다.")
            return 0

        result = call_tool(http, url, "list_entities", {})
        entities = result["structuredContent"]["entities"]
        print(f"\n엔티티 {result['structuredContent']['count']}개:")
        for e in entities[:5]:
            print(f"  {e['entity_id']} ({e['name']}) state={e['state']} area={e['area']}")
        if not entities:
            print("HA에 엔티티가 없어 여기서 멈춘다.")
            return 0

        # 4) 하나를 골라 상태와 기능을 읽는다 (제어 가능한 기기를 우선 고른다).
        target = next(
            (e for e in entities if e["domain"] in ("light", "switch", "fan", "cover")),
            entities[0],
        )
        entity_id = target["entity_id"]
        state = call_tool(http, url, "get_state", {"entity_id": entity_id})["structuredContent"]
        print(f"\nget_state({entity_id}): state={state['state']}")
        print(f"  attributes: {json.dumps(state['attributes'], ensure_ascii=False)[:160]}")

        caps = call_tool(http, url, "get_capabilities", {"entity_id": entity_id})
        services = caps["structuredContent"]["services"]
        print(f"  호출 가능한 서비스: {', '.join(list(services)[:8])}")

        # 5) 발화 이름을 entity_id로 바꿔본다 (음성 경로의 입구).
        name = target["name"]
        if name:
            resolved = call_tool(http, url, "resolve_name", {"name": name})["structuredContent"]
            found = [c["entity_id"] for c in resolved["candidates"]]
            print(f"\nresolve_name({name!r}): {resolved['status']} → {found}")

        # 6) 영역 목록 (onboarding profile).
        if "list_areas" in names:
            areas = call_tool(http, url, "list_areas", {})["structuredContent"]["areas"]
            print(f"\n영역 {len(areas)}개: {', '.join(a['name'] for a in areas)}")

        # 7) 오류가 어떻게 오는지 — JSON-RPC error가 아니라 isError + result_code다.
        failed = call_tool(http, url, "get_state", {"entity_id": "light.__없는거__"})
        assert failed["isError"] is True, failed
        print(f"\n없는 엔티티 조회: {failed['structuredContent']}")

    print("\n전부 정상 동작했다.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
