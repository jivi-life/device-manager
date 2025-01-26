#include "controller/device/ZigbeeExposesHandler.h"

ZigbeeExposesHandler::ZigbeeExposesHandler() {    
}

ZigbeeExposesHandler::~ZigbeeExposesHandler() {
}

void ZigbeeExposesHandler::setExposes(const json& exposes) {
    if(exposes.empty()) LOG("exposes is empty");
    else _exposes = exposes;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkExposeKeyValue(const std::string& key, const json& value) {
    zigbee::expose::CheckResultCode result = zigbee::expose::CheckResultCode::INVALID_KEY;
    json expose = findExposeByProperty(_exposes, key);
    if(!expose.empty()) {
        result = checkAvailableExposeValue(expose, value);
    }
    return result;
}

json ZigbeeExposesHandler::findExposeByProperty(const json& exposes, const std::string& property) {
    json result;
    try{
        for(const json& expose : exposes) {
            if(expose.contains("property") && expose["property"] == property) {
                result = expose;
                break;
            }else{
                if(expose.contains("features")) {
                    json exposeInFeatures = findExposeByProperty(expose["features"], property);
                    if(!exposeInFeatures.empty()) {
                        result = exposeInFeatures;
                        break;
                    }
                }
            }
        }
    }catch(const std::exception& e) {
        WARN("error: %s", e.what());
    }
    return result;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkAvailableExposeValue(const json& expose, const json& value) {
    zigbee::expose::CheckResultCode result = zigbee::expose::CheckResultCode::INVALID_VALUE;
    try{
        // Check access has SET(bit0=STATE, bit1=SET, bit2=GET)
        int access = expose["access"].get<int>();
        if((access & 0x02) != 0x02) {
            result = zigbee::expose::CheckResultCode::NO_ACCESS_SET;
        }else {
            // 각 Type별로 value가 유효한지 체크
            // Feature 인 6개 Type만 가능 [Binary, List, Numeric, Enum, Text, Composite]
            std::string exposeType = expose["type"].get<std::string>();
            if(exposeType == "binary") {
                result = checkBinaryExposeValue(expose, value);
            }else if(exposeType == "list") {
                result = checkListExposeValue(expose, value);
            }else if(exposeType == "numeric") {
                result = checkNumericExposeValue(expose, value);
            }else if(exposeType == "enum") {
                result = checkEnumExposeValue(expose, value);
            }else if(exposeType == "text") {
                result = checkTextExposeValue(expose, value);
            }else if(exposeType == "composite") {
                result = checkCompositeExposeValue(expose, value);
            }else{
                result = zigbee::expose::CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE;
            }
        }
    }catch(const std::exception& e) {
        WARN("error: %s", e.what());
    }

    return result;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkBinaryExposeValue(const json& expose, const json& value) {
    try {
        // 입력값을 소문자로 변환
        std::string lowerValue = value.get<std::string>();
        std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);

        // value_on과 value_off 확인
        std::string temp = expose["value_on"].get<std::string>();
        std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
        if (lowerValue == temp) {
            return zigbee::expose::CheckResultCode::OK;
        }

        temp = expose["value_off"].get<std::string>();
        std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
        if (lowerValue == temp) {
            return zigbee::expose::CheckResultCode::OK;
        }

        // value_toggle 확인
        if (expose.contains("value_toggle")) {
            temp = expose["value_toggle"].get<std::string>();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                return zigbee::expose::CheckResultCode::OK;
            }
        }
        return zigbee::expose::CheckResultCode::INVALID_VALUE;
    } catch(const std::exception& e) {
        WARN("error: %s", e.what());
        return zigbee::expose::CheckResultCode::CODE_ERROR;
    }
}   

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkListExposeValue(const json& expose, const json& value) {
    // TODO : List Type 이해가 안됨...
    return zigbee::expose::CheckResultCode::OK;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkNumericExposeValue(const json& expose, const json& value) {
    try{
        if(!value.is_number()) {
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }

        int valueInt = value.get<int>();
        if(expose.contains("value_min")){
            int minValue = expose["value_min"].get<int>();
            if(valueInt < minValue) {
                return zigbee::expose::CheckResultCode::INVALID_VALUE;
            }
        }
        if(expose.contains("value_max")){
            int maxValue = expose["value_max"].get<int>();
            if(valueInt > maxValue) {
                return zigbee::expose::CheckResultCode::INVALID_VALUE;
            }
        }
        if(expose.contains("value_step")){
            int stepValue = expose["value_step"].get<int>();
            if(valueInt % stepValue != 0) {
                return zigbee::expose::CheckResultCode::INVALID_VALUE;
            }
        }
        return zigbee::expose::CheckResultCode::OK;
    }catch(const std::exception& e) {
        WARN("error: %s", e.what());
        return zigbee::expose::CheckResultCode::CODE_ERROR;
    }
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkEnumExposeValue(const json& expose, const json& value) {
    try{
        if(!expose.contains("values") || !expose["values"].is_array()) {
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }
        if(value.is_number()) {
            int numValue = value.get<int>();
            for(const auto& v : expose["values"]) {
                if(!v.is_number()) {
                    continue;
                }
                if(v.get<int>() == numValue) {
                    return zigbee::expose::CheckResultCode::OK;
                }
            }
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }else if(value.is_string()) {
            std::string strValue = value.get<std::string>();
            for(const auto& v : expose["values"]) {
                if(!v.is_string()) {
                    continue;
                }
                if(v.get<std::string>() == strValue) {
                    return zigbee::expose::CheckResultCode::OK;
                }
            }
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }
        return zigbee::expose::CheckResultCode::INVALID_VALUE;
    }catch(const std::exception& e) {
        WARN("error: %s", e.what());
        return zigbee::expose::CheckResultCode::CODE_ERROR;
    }
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkTextExposeValue(const json& expose, const json& value) {
    // Text는 SET 이 없을걸?
    return zigbee::expose::CheckResultCode::OK;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkCompositeExposeValue(const json& expose, const json& value) {
    // TODO
    return zigbee::expose::CheckResultCode::OK;
}

