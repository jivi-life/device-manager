#ifndef DATA_BUILDER_H
#define DATA_BUILDER_H

#include <vector>
#include <cstdint>
#include <stdexcept>
class DataBuilder {
    // LE 적용되지 않은 uint8 vector 만들기.
private:
    std::vector<uint8_t> data;

public:
    // LE 적용되지 않은 uint8 vector 만들기.
    DataBuilder() = default;
    
    // 체이닝을 위해 참조 반환
    DataBuilder& add(bool value) {
        data.push_back(value ? 1 : 0);
        return *this;
    }
    DataBuilder& add(uint8_t value) {
        data.push_back(value);
        return *this;
    }
    
    DataBuilder& add(uint16_t value) {
        data.push_back((value >> 8) & 0xFF);
        data.push_back(value & 0xFF);
        return *this;
    }
    
    DataBuilder& add(uint32_t value) {
        data.push_back((value >> 24) & 0xFF);
        data.push_back((value >> 16) & 0xFF);
        data.push_back((value >> 8) & 0xFF);
        data.push_back(value & 0xFF);
        return *this;
    }

    DataBuilder& add(uint64_t value) {
        data.push_back((value >> 56) & 0xFF);
        data.push_back((value >> 48) & 0xFF);
        data.push_back((value >> 40) & 0xFF);
        data.push_back((value >> 32) & 0xFF);
        data.push_back((value >> 24) & 0xFF);
        data.push_back((value >> 16) & 0xFF);
        data.push_back((value >> 8) & 0xFF);
        data.push_back(value & 0xFF);
        return *this;
    }

    // TODO : int8 ~ int64 용 함수도 추가 필요. 아래의 'int value' 입력 받아 길이 확인 후 잘라서 넣는 함수는 따로 빼야 됨. addSmart(int value)? 같이?(사용하기 불편해질듯)
    DataBuilder& add(int value) {
        if(value < 0) {
            throw std::runtime_error("Negative value is not allowed.");
        }
        
        if(value <= 0xFF) {
            add(static_cast<uint8_t>(value));
        }else if(value <= 0xFFFF) {
            add(static_cast<uint16_t>(value));
        }else{
            add(static_cast<uint32_t>(value));
        }
        return *this;
    }

    DataBuilder& add(const std::vector<uint8_t>& value) {
        data.insert(data.end(), value.begin(), value.end());
        return *this;
    }
    
    // 결과 벡터 반환
    std::vector<uint8_t> build() const {
        return data;
    }
    
    // 데이터 초기화
    void clear() {
        data.clear();
    }
};
#endif