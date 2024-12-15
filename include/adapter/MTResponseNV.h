#ifndef MT_RESPONSE_NV_H
#define MT_RESPONSE_NV_H
#include "adapter/MTResponse.h"
#include "zigbeespec/zstack.h"
#include "util/utils.h"
/**
 * @brief MTResponse를 상속받아 NV 데이터 처리를 위한 특화된 클래스
 * @details NV(Non-Volatile) 데이터 읽기/쓰기 응답을 처리하기 위한 메소드들을 제공
 */
class MTResponseNV : public MTResponse {
public:
    MTResponseNV(const std::vector<uint8_t>& data);
    MTResponseNV(const MTResponse& response); // 복사 생성자 추가
    ~MTResponseNV() = default;

    uint8_t getLen() const;
    std::vector<uint8_t> getNVData() const;

    // nib(Network Information Base) 용 메소드
    bool isNIBValid() const;
    std::vector<uint8_t> getNIBData(std::string key) const;
    uint16_t getNIBDataInt(std::string key) const;

private:
    void nvResponseInit();
    void recheckValidity();
    uint8_t m_status;
    uint8_t m_len;
};

#endif // MT_RESPONSE_NV_H

