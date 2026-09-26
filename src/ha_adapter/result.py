"""jivi core::ResultCode 미러 + tool 오류 예외.

MCP tools/call 실패 시 structuredContent에 {result_code, message}로 실린다
(jivi 공통 MCP 계약 — 서버·클라이언트가 이 모양을 공유한다).
값은 jivi-core/jivi_core/common/result_code.h 와 일치해야 한다.
"""

from __future__ import annotations

from enum import IntEnum


class ResultCode(IntEnum):
    # 일반 성공/실패
    FAILED = 0
    SUCCESS = 1
    RECEIVED = 2
    SUCCESS_WITH_PARTIAL_FAILURE = 3

    # 클라이언트 요청 오류 (100 ~ 199)
    INVALID_REQUEST = 100
    INVALID_ARGUMENT = 101
    INVALID_KEY = 102
    INVALID_VALUE = 103
    MISSING_ARGUMENT = 104
    UNSUPPORTED_OPERATION = 105

    # 권한 및 인증 오류 (200 ~ 299)
    NO_ACCESS = 200
    PERMISSION_DENIED = 201
    AUTHENTICATION_FAILED = 202

    # 자원 관련 오류 (300 ~ 399)
    NOT_FOUND = 300
    ID_NOT_FOUND = 301
    DEVICE_NOT_FOUND = 302
    ENTITY_NOT_FOUND = 303
    ALREADY_EXISTS = 304

    # 통신 관련 오류 (400 ~ 499)
    RESPONSE_TIMEOUT = 400
    CONNECTION_FAILED = 401
    BUSY = 402
    TRY_AGAIN = 403

    # 상태 오류 (500 ~ 599)
    ALREADY_RUNNING = 500
    NOT_RUNNING = 501
    INVALID_STATE = 502

    # 내부/시스템 오류 (600 ~ 699)
    INTERNAL_ERROR = 600
    SYSTEM_ERROR = 601
    RESOURCE_EXHAUSTED = 602
    NOT_IMPLEMENTED = 603

    # 기타 및 미정의 (900 ~ 999)
    UNKNOWN_ERROR = 999


class ToolError(Exception):
    """tool 실행 실패. message는 그대로 LLM에게 전달되어 다음 행동의 단서가 된다."""

    def __init__(self, code: ResultCode, message: str) -> None:
        super().__init__(message)
        self.code = code
        self.message = message
