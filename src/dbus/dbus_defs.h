#pragma once
#include <variant>

namespace dbus {
    enum ResultCode : int {
        // 일반 성공/실패
        FAILED = 0,
        SUCCESS = 1,
        RECEIVED = 2, // 수신 성공, 처리 완료는 아님
        SUCCESS_WITH_PARTIAL_FAILURE = 3,

        // 클라이언트 요청 오류 (100 ~ 199)
        INVALID_REQUEST = 100,
        INVALID_ARGUMENT = 101,
        INVALID_KEY = 102,
        INVALID_VALUE = 103,
        MISSING_ARGUMENT = 104,
        UNSUPPORTED_OPERATION = 105,

        // 권한 및 인증 오류 (200 ~ 299)
        NO_ACCESS = 200,
        PERMISSION_DENIED = 201,
        AUTHENTICATION_FAILED = 202,

        // 자원 관련 오류 (300 ~ 399)
        NOT_FOUND = 300,
        DEVICE_NOT_FOUND = 301,
        ENTITY_NOT_FOUND = 302,
        ALREADY_EXISTS = 303,

        // 통신 관련 오류 (400 ~ 499)
        RESPONSE_TIMEOUT = 400,
        CONNECTION_FAILED = 401,
        BUSY = 402,
        TRY_AGAIN = 403,

        // 상태 오류 (500 ~ 599)
        ALREADY_RUNNING = 500,
        NOT_RUNNING = 501,
        INVALID_STATE = 502,

        // 내부/시스템 오류 (600 ~ 699)
        INTERNAL_ERROR = 600,
        SYSTEM_ERROR = 601,
        RESOURCE_EXHAUSTED = 602,
        NOT_IMPLEMENTED = 603,

        // 기타 및 미정의 (900 ~ 999)
        UNKNOWN_ERROR = 999
    };

    inline std::string GetResultCodeString(const ResultCode& resultCode) {
        switch (resultCode) {
            case FAILED: return "FAILED";
            case SUCCESS: return "SUCCESS";
            case RECEIVED: return "RECEIVED";
            case SUCCESS_WITH_PARTIAL_FAILURE: return "SUCCESS_WITH_PARTIAL_FAILURE";

            case INVALID_REQUEST: return "INVALID_REQUEST";
            case INVALID_ARGUMENT: return "INVALID_ARGUMENT";
            case INVALID_KEY: return "INVALID_KEY";
            case INVALID_VALUE: return "INVALID_VALUE";
            case MISSING_ARGUMENT: return "MISSING_ARGUMENT";
            case UNSUPPORTED_OPERATION: return "UNSUPPORTED_OPERATION";

            case NO_ACCESS: return "NO_ACCESS";
            case PERMISSION_DENIED: return "PERMISSION_DENIED";
            case AUTHENTICATION_FAILED: return "AUTHENTICATION_FAILED";

            case NOT_FOUND: return "NOT_FOUND";
            case DEVICE_NOT_FOUND: return "DEVICE_NOT_FOUND";
            case ENTITY_NOT_FOUND: return "ENTITY_NOT_FOUND";
            case ALREADY_EXISTS: return "ALREADY_EXISTS";

            case RESPONSE_TIMEOUT: return "RESPONSE_TIMEOUT";
            case CONNECTION_FAILED: return "CONNECTION_FAILED";
            case BUSY: return "BUSY";
            case TRY_AGAIN: return "TRY_AGAIN";

            case ALREADY_RUNNING: return "ALREADY_RUNNING";
            case NOT_RUNNING: return "NOT_RUNNING";
            case INVALID_STATE: return "INVALID_STATE";

            case INTERNAL_ERROR: return "INTERNAL_ERROR";
            case SYSTEM_ERROR: return "SYSTEM_ERROR";
            case RESOURCE_EXHAUSTED: return "RESOURCE_EXHAUSTED";
            case NOT_IMPLEMENTED: return "NOT_IMPLEMENTED";

            case UNKNOWN_ERROR: return "UNKNOWN_ERROR";
            default: return "UNDEFINED_ERROR";
        }
    };

    // 컨트롤러 작업 타입. 필요시 추가하면서 관리하면 됨.
    enum class ControllerTaskType {
        PermitJoin, // Zigbee
        PermitJoinStop, // Zigbee
        PairDevice, // Matter
        PairDeviceStop, // Matter
        RemoveDevice, // Zigbee, Matter
        SetDevice, // Zigbee, Matter
    };
    struct PermitJoinInput {
        int time;
    };
    struct PairDeviceInput {
        std::string setupPayload;
    };
    struct RemoveDeviceInput {
        std::string deviceId;
        bool forceRemove;
        bool block;
    };
    struct SetDeviceInput {
        std::string deviceId;
        std::string setCommandJson;
    };
    using ControllerTaskData = std::variant<
        std::monostate,          // 기본값
        PermitJoinInput,
        PairDeviceInput,
        RemoveDeviceInput,
        SetDeviceInput
    >;
    struct ControllerTask {
        ControllerTaskType type;
        ControllerTaskData data;
    };
};