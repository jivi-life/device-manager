#!/usr/bin/env python
"""실행 중인 서비스의 읽기 전용 tool 응답을 tests/logs/*.jsonl에 저장한다.

    uv run tests/read_tools.py
    uv run tests/read_tools.py --max-entities 5 --log-file /tmp/ha-read.jsonl

JSONL 한 줄은 요청/응답 한 건이다. 응답은 축약하지 않으며 호출 직후 flush한다.
"""

from __future__ import annotations

import argparse
import json
import sys
from datetime import UTC, datetime
from pathlib import Path
from time import monotonic
from typing import Any, TextIO

import httpx

VERSION = "2026-07-28"
DEFAULT_URL = "http://127.0.0.1:8087/api/v1/mcp"
READ_TOOLS = {
    "list_entities", "get_state", "get_capabilities", "resolve_name",
    "list_areas", "check_new_devices", "wait_for_device",
}


class Reader:
    def __init__(self, http: httpx.Client, url: str, log: TextIO) -> None:
        self.http = http
        self.url = url
        self.log = log
        self.calls = 0
        self.failures = 0
        self.allowed: set[str] = set()
        self.called: set[str] = set()

    def write(self, record: dict[str, Any]) -> None:
        record["timestamp"] = datetime.now(UTC).isoformat()
        self.log.write(json.dumps(record, ensure_ascii=False) + "\n")
        self.log.flush()

    def rpc(self, method: str, params: dict[str, Any] | None = None) -> Any:
        self.calls += 1
        body_params = dict(params or {})
        body_params["_meta"] = {"io.modelcontextprotocol/protocolVersion": VERSION}
        request = {
            "jsonrpc": "2.0", "id": self.calls, "method": method, "params": body_params,
        }
        headers = {"Mcp-Method": method}
        if method == "tools/call":
            headers["Mcp-Name"] = body_params["name"]
        record: dict[str, Any] = {"event": "rpc", "request": request}
        started = monotonic()
        result = None
        try:
            response = self.http.post(self.url, json=request, headers=headers)
            record["http_status"] = response.status_code
            record["response_body"] = response.text
            response.raise_for_status()
            payload = response.json()
            record["response"] = payload
            if "error" in payload:
                raise ValueError(f"JSON-RPC error: {payload['error']}")
            result = payload["result"]
            if result.get("resultType") != "complete":
                raise ValueError("resultType이 complete가 아니다")
            if result.get("isError"):
                raise ValueError(f"tool 실패: {result.get('structuredContent')}")
        except (httpx.HTTPError, ValueError, KeyError, TypeError, AttributeError) as exc:
            record["error"] = f"{type(exc).__name__}: {exc}"
            self.failures += 1
            result = None
        finally:
            record["elapsed_ms"] = round((monotonic() - started) * 1000, 2)
            record["ok"] = "error" not in record
            self.write(record)
        label = body_params.get("name", method)
        print(f"[{'OK' if record['ok'] else 'FAIL'}] {label}", flush=True)
        return result

    def call(self, name: str, arguments: dict[str, Any]) -> Any:
        if name not in self.allowed:
            return None
        self.called.add(name)
        result = self.rpc("tools/call", {"name": name, "arguments": arguments})
        return result.get("structuredContent") if result is not None else None

    def collect(self, max_entities: int) -> None:
        info = self.rpc("server/discover")
        if info is None:
            return
        if VERSION not in info.get("supportedVersions", []):
            self.failures += 1
            self.write({"event": "error", "message": "지원하지 않는 MCP 버전", "info": info})
            return
        catalog = self.rpc("tools/list")
        if catalog is None:
            return
        for tool in catalog["tools"]:
            name = tool["name"]
            if tool.get("annotations", {}).get("readOnlyHint") is not True:
                reason = "읽기 전용으로 표시되지 않은 tool"
            elif name not in READ_TOOLS:
                reason = "호출 인자를 정의하지 않은 tool"
            else:
                self.allowed.add(name)
                continue
            self.write({"event": "skip", "tool": name, "reason": reason})

        # runtime profile이 없거나 엔티티가 없어도 onboarding 조회는 수행한다.
        for name in ("list_areas", "check_new_devices"):
            self.call(name, {})
        self.call("wait_for_device", {"timeout_s": 1})
        self.call("list_entities", {})
        data = self.call("list_entities", {"include_diagnostic": True})
        entities = data["entities"] if data is not None else []
        selected = entities[:max_entities] if max_entities else entities
        self.write({"event": "selection", "total": len(entities), "selected": len(selected)})
        for entity in selected:
            args = {"entity_id": entity["entity_id"]}
            self.call("get_state", args)
            self.call("get_capabilities", args)
            if entity.get("name"):
                self.call("resolve_name", {"name": entity["name"]})
        for name in sorted(self.allowed - self.called):
            self.write({"event": "skip", "tool": name, "reason": "조회 대상 엔티티/이름 없음"})
        if not self.allowed:
            self.failures += 1
            self.write({"event": "error", "message": "호출 가능한 읽기 전용 tool이 없다"})


def nonnegative(value: str) -> int:
    number = int(value)
    if number < 0:
        raise argparse.ArgumentTypeError("0 이상의 정수를 지정하세요")
    return number


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default=DEFAULT_URL)
    parser.add_argument("--max-entities", type=nonnegative, default=0, help="0: 전체 (기본)")
    parser.add_argument("--log-file", type=Path, help="JSONL 경로 (기존 파일에는 추가 기록)")
    args = parser.parse_args()
    stamp = datetime.now(UTC).strftime("%Y%m%dT%H%M%S.%fZ")
    path = args.log_file or Path(__file__).parent / "logs" / f"read-tools-{stamp}.jsonl"
    path.parent.mkdir(parents=True, exist_ok=True)
    print(f"로그: {path.resolve()}", flush=True)
    with path.open("a", encoding="utf-8") as log, httpx.Client(timeout=30.0) as http:
        reader = Reader(http, args.url, log)
        reader.write({"event": "start", "url": args.url, "max_entities": args.max_entities})
        try:
            reader.collect(args.max_entities)
        except (KeyError, TypeError, ValueError, AttributeError) as exc:
            reader.failures += 1
            reader.write({"event": "error", "message": f"응답 형식 오류: {exc}"})
        except KeyboardInterrupt:
            reader.failures += 1
            reader.write({"event": "error", "message": "사용자가 실행을 중단했다"})
        finally:
            reader.write({"event": "summary", "calls": reader.calls, "failures": reader.failures})
        print(f"완료: 요청 {reader.calls}건, 실패 {reader.failures}건")
        return 1 if reader.failures else 0


if __name__ == "__main__":
    sys.exit(main())
