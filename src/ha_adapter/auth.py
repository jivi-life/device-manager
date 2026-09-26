"""인증 부트스트랩.

우선순위:
  1. env의 HA_TOKEN이 유효하면 그대로 쓴다.
  2. HA가 온보딩 전(user 단계 미완)이면 /api/onboarding/users로 헤드리스 계정을
     만들고 auth code를 받는다 (requires_auth = False로 열려 있는 공개 경로).
  3. 아니면 HA_USER/HA_PASS로 login_flow → auth code.
  4. auth code → 단기 access_token → WS auth/long_lived_access_token → LLAT.
발급한 LLAT은 env 파일의 HA_TOKEN 줄에 캐시한다 (chmod 600).
"""

from __future__ import annotations

import json
import logging
import os
import re
import secrets
from pathlib import Path
from urllib.parse import urlparse

import httpx
import websockets

from ha_adapter.result import ResultCode, ToolError

log = logging.getLogger(__name__)


async def token_is_valid(client: httpx.AsyncClient, base: str, token: str) -> bool:
    r = await client.get(f"{base}/api/", headers={"Authorization": f"Bearer {token}"})
    return r.status_code == 200


def _cache_token(env_file: Path, token: str) -> None:
    """env 파일의 HA_TOKEN 줄을 갱신(없으면 추가)하고 권한을 0600으로 좁힌다."""
    lines = env_file.read_text(encoding="utf-8").splitlines() if env_file.exists() else []
    for i, line in enumerate(lines):
        if re.match(r"\s*#?\s*HA_TOKEN\s*=", line):
            lines[i] = f"HA_TOKEN={token}"
            break
    else:
        lines.append(f"HA_TOKEN={token}")
    env_file.write_text("\n".join(lines) + "\n", encoding="utf-8")
    env_file.chmod(0o600)
    log.info("LLAT을 %s 에 캐시했다 (chmod 600)", env_file.name)


async def _onboarding_pending(client: httpx.AsyncClient, base: str) -> bool:
    """user 단계가 아직 안 끝난 신선한 HA인지 확인한다 (무인증 공개 경로)."""
    try:
        r = await client.get(f"{base}/api/onboarding")
    except httpx.HTTPError:
        return False
    if r.status_code != 200:
        return False
    steps = r.json()
    return any(s.get("step") == "user" and not s.get("done") for s in steps)


async def _create_onboarding_user(
    client: httpx.AsyncClient, base: str, user: str, password: str
) -> str:
    """헤드리스 계정 생성. 성공 시 auth code를 돌려준다."""
    client_id = f"{base}/"
    r = await client.post(
        f"{base}/api/onboarding/users",
        json={
            "client_id": client_id,
            "name": user,
            "username": user,
            "password": password,
            "language": "ko",
        },
    )
    r.raise_for_status()
    code = r.json().get("auth_code")
    if not code:
        raise ToolError(ResultCode.AUTHENTICATION_FAILED, f"온보딩 계정 생성 응답 이상: {r.text}")
    log.info("헤드리스 온보딩으로 owner 계정 생성: %s", user)
    return str(code)


async def _login_flow(client: httpx.AsyncClient, base: str, user: str, password: str) -> str:
    """login_flow로 auth code를 얻는다."""
    client_id = f"{base}/"
    r = await client.post(
        f"{base}/auth/login_flow",
        # 스키마가 strict하다 (extra keys not allowed) — 이 4개 키만 허용된다.
        json={
            "client_id": client_id,
            "handler": ["homeassistant", None],
            "redirect_uri": client_id,
            "type": "authorize",
        },
    )
    r.raise_for_status()
    flow_id = r.json()["flow_id"]

    r = await client.post(
        f"{base}/auth/login_flow/{flow_id}",
        json={"client_id": client_id, "username": user, "password": password},
    )
    r.raise_for_status()
    step = r.json()
    if step.get("type") != "create_entry":
        raise ToolError(ResultCode.AUTHENTICATION_FAILED, f"HA 로그인 실패: {step}")
    return str(step["result"])


async def _exchange_and_issue_llat(client: httpx.AsyncClient, base: str, auth_code: str) -> str:
    """auth code → 단기 access_token → websocket으로 LLAT 발급."""
    client_id = f"{base}/"
    r = await client.post(
        f"{base}/auth/token",
        data={"grant_type": "authorization_code", "code": auth_code, "client_id": client_id},
    )
    r.raise_for_status()
    access_token = r.json()["access_token"]

    # 같은 client_name으로 재발급하면 HA가 거부하므로 suffix를 붙인다.
    client_name = f"ha-tool-service-{secrets.token_hex(3)}"
    scheme = "wss" if urlparse(base).scheme == "https" else "ws"
    ws_url = f"{scheme}://{urlparse(base).netloc}/api/websocket"

    async with websockets.connect(ws_url) as ws:
        hello = json.loads(await ws.recv())
        if hello.get("type") != "auth_required":
            raise ToolError(ResultCode.AUTHENTICATION_FAILED, f"예상 밖 websocket 인사: {hello}")
        await ws.send(json.dumps({"type": "auth", "access_token": access_token}))
        ack = json.loads(await ws.recv())
        if ack.get("type") != "auth_ok":
            raise ToolError(ResultCode.AUTHENTICATION_FAILED, f"websocket 인증 실패: {ack}")
        await ws.send(
            json.dumps(
                {
                    "id": 1,
                    "type": "auth/long_lived_access_token",
                    "client_name": client_name,
                    "lifespan": 365,
                }
            )
        )
        while True:
            msg = json.loads(await ws.recv())
            if msg.get("id") == 1 and msg.get("type") == "result":
                if not msg.get("success"):
                    raise ToolError(
                        ResultCode.AUTHENTICATION_FAILED, f"LLAT 발급 실패: {msg.get('error')}"
                    )
                log.info("LLAT 발급 완료: client_name=%s (lifespan 365일)", client_name)
                return str(msg["result"])


async def ensure_token(client: httpx.AsyncClient, base: str, env_file: Path) -> str:
    token = os.getenv("HA_TOKEN", "").strip()
    if token:
        if await token_is_valid(client, base, token):
            log.info("token: env에서 재사용")
            return token
        log.warning("token: HA_TOKEN이 유효하지 않다 — 재발급한다")

    user, password = os.getenv("HA_USER", "").strip(), os.getenv("HA_PASS", "")
    if not user or not password:
        raise ToolError(
            ResultCode.AUTHENTICATION_FAILED,
            "HA_TOKEN이 없고 HA_USER/HA_PASS도 비어 있다. "
            f"{env_file}에 계정을 채워라 (.env.example 참고)",
        )

    if await _onboarding_pending(client, base):
        auth_code = await _create_onboarding_user(client, base, user, password)
    else:
        auth_code = await _login_flow(client, base, user, password)

    token = await _exchange_and_issue_llat(client, base, auth_code)
    _cache_token(env_file, token)
    os.environ["HA_TOKEN"] = token
    log.info("token: issued")
    return token
