#pragma once

#include <string>
#include <utility>
#include <nlohmann/json.hpp>
#include "device/expose/zigbee_expose_defs.h"
#include "jivi_core/common/model/devicemanager/Device.h"

// z2m expose는 6개의 leaf 타입(numeric/binary/enum/composite/list/text)으로 고정되어 있다.
// 컨테이너 타입(switch/light/cover/fan/climate/lock)은 features[]로만 존재하므로
// 호출자가 재귀적으로 펼친 뒤 leaf만 이 파서로 넘긴다.
namespace zigbee::expose {

// z2m leaf expose JSON을 jivi::model::Expose로 충실 변환한다.
// type/property/label/description/access만 typed 필드로 추출하고, 나머지 모든 키
// (value_min/max/step, value_on/off/toggle, values, features, unit, category, endpoint, presets ...)는
// attributes에 verbatim 복사한다(타입 손실/coercion 없음). role은 호출자가 별도로 설정한다.
jivi::model::Expose ParseExpose(const nlohmann::json& leafJson);

// set 요청값을 검증하고 MQTT publish용 {property: value} 를 산출한다.
// 6개 leaf 타입에 대한 단일 switch. attributes는 ParseExpose가 보존한 원본 속성 맵.
std::pair<CheckResultCode, nlohmann::json>
validateSetValue(const std::string& type,
                 const std::string& property,
                 const nlohmann::json& attributes,
                 const nlohmann::json& value);

} // namespace zigbee::expose
