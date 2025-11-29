#include "controller/device/ZigbeeExposesHandler.h"

ZigbeeExposesHandler::ZigbeeExposesHandler() {    
}

ZigbeeExposesHandler::~ZigbeeExposesHandler() {
}

void ZigbeeExposesHandler::setExposes(const Json::Value& exposes) {
    if(exposes.isNull() || exposes.empty()) LOG("exposes is empty");
    else _exposes = exposes;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkExposeKeyValue(const std::string& key, const Json::Value& value) {
    zigbee::expose::CheckResultCode result = zigbee::expose::CheckResultCode::INVALID_KEY;
    Json::Value expose = findExposeByProperty(_exposes, key);
    if(!expose.isNull() && !expose.empty()) {
        result = checkAvailableExposeValue(expose, value);
    }
    return result;
}

Json::Value ZigbeeExposesHandler::findExposeByProperty(const Json::Value& exposes, const std::string& property) {
    Json::Value result;
    try{
        for(const Json::Value& expose : exposes) {
            if(expose.isMember("property") && expose["property"].asString() == property) {
                result = expose;
                break;
            }else{
                if(expose.isMember("features")) {
                    Json::Value exposeInFeatures = findExposeByProperty(expose["features"], property);
                    if(!exposeInFeatures.isNull() && !exposeInFeatures.empty()) {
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

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkAvailableExposeValue(const Json::Value& expose, const Json::Value& value) {
    zigbee::expose::CheckResultCode result = zigbee::expose::CheckResultCode::INVALID_VALUE;
    try{
        // Check access has SET(bit0=STATE, bit1=SET, bit2=GET)
        int access = expose["access"].asInt();
        if((access & 0x02) != 0x02) {
            result = zigbee::expose::CheckResultCode::NO_ACCESS_SET;
        }else {
            // 각 Type별로 value가 유효한지 체크
            // Feature 인 6개 Type만 가능 [Binary, List, Numeric, Enum, Text, Composite]
            std::string exposeType = expose["type"].asString();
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

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkBinaryExposeValue(const Json::Value& expose, const Json::Value& value) {
    try {
        // 입력값을 소문자로 변환
        std::string lowerValue = value.asString();
        std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);

        // value_on과 value_off 확인
        std::string temp = expose["value_on"].asString();
        std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
        if (lowerValue == temp) {
            return zigbee::expose::CheckResultCode::OK;
        }

        temp = expose["value_off"].asString();
        std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
        if (lowerValue == temp) {
            return zigbee::expose::CheckResultCode::OK;
        }

        // value_toggle 확인
        if (expose.isMember("value_toggle")) {
            temp = expose["value_toggle"].asString();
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

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkListExposeValue(const Json::Value& expose, const Json::Value& value) {
    // TODO : List Type 이해가 안됨...
    (void)expose;
    (void)value;
    return zigbee::expose::CheckResultCode::OK;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkNumericExposeValue(const Json::Value& expose, const Json::Value& value) {
    try{
        if(!value.isNumeric()) {
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }

        int valueInt = value.asInt();
        if(expose.isMember("value_min")){
            int minValue = expose["value_min"].asInt();
            if(valueInt < minValue) {
                return zigbee::expose::CheckResultCode::INVALID_VALUE;
            }
        }
        if(expose.isMember("value_max")){
            int maxValue = expose["value_max"].asInt();
            if(valueInt > maxValue) {
                return zigbee::expose::CheckResultCode::INVALID_VALUE;
            }
        }
        if(expose.isMember("value_step")){
            int stepValue = expose["value_step"].asInt();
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

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkEnumExposeValue(const Json::Value& expose, const Json::Value& value) {
    try{
        if(!expose.isMember("values") || !expose["values"].isArray()) {
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }
        if(value.isNumeric()) {
            int numValue = value.asInt();
            for(const auto& v : expose["values"]) {
                if(!v.isNumeric()) {
                    continue;
                }
                if(v.asInt() == numValue) {
                    return zigbee::expose::CheckResultCode::OK;
                }
            }
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }else if(value.isString()) {
            std::string strValue = value.asString();
            for(const auto& v : expose["values"]) {
                if(!v.isString()) {
                    continue;
                }
                if(v.asString() == strValue) {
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

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkTextExposeValue(const Json::Value& expose, const Json::Value& value) {
    // Text는 SET 이 없을걸?
    (void)expose;
    (void)value;
    return zigbee::expose::CheckResultCode::OK;
}

zigbee::expose::CheckResultCode ZigbeeExposesHandler::checkCompositeExposeValue(const Json::Value& expose, const Json::Value& value) {
    // TODO
    (void)expose;
    (void)value;
    return zigbee::expose::CheckResultCode::OK;
}
