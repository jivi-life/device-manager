#pragma once

#include <setup_payload/QRCodeSetupPayloadParser.h>
#include <setup_payload/ManualSetupPayloadParser.h>
#include <setup_payload/SetupPayload.h>
#include <lib/core/CHIPError.h>

class MatterSetupPayloadParser {
public:
    MatterSetupPayloadParser() = default;
    ~MatterSetupPayloadParser() = default;

    /**
     * @brief 설정 페이로드 문자열을 파싱합니다.
     * 
     * @param payload QR 코드 또는 수동 설정 코드 문자열
     * @param outSetupPayload 파싱된 결과를 저장할 SetupPayload 객체
     * @return CHIP_ERROR 파싱 결과 상태
     */
    CHIP_ERROR ParseSetupPayload(const std::string& payload, chip::SetupPayload& outSetupPayload);
    
    /**
     * @brief SetupPayload의 내용을 로그로 출력합니다.
     * 
     * @param setupPayload 출력할 SetupPayload 객체
     */
    void LogSetupPayload(const chip::SetupPayload& setupPayload);
    
private:
    bool IsQRCode(const std::string& payload);
    bool IsManualCode(const std::string& payload);
};
