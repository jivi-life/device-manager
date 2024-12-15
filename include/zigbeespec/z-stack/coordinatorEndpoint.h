#ifndef ZSTACK_ENDPOINTS_H
#define ZSTACK_ENDPOINTS_H
#include <vector>
#include <cstdint>
#include "zigbeespec/zstack.h"
#include "util/DataBuilder.h"
#include "zigbeespec/zcl.h"
namespace zstack {
    
    // 코디네이터 등록할 엔드포인트
    // {"endpoint", ParameterType::UINT8},
    /* {"appprofid", ParameterType::UINT16},
            * 0x0101 : 산업용 플랜트 모니터링 (Industrial Plant Monitoring)
            * 0x0104 : 홈 오토메이션 (Home Automation)
            * 0x0105 : 상업용 빌딩 자동화 (Commercial Building Automation)
            * 0x0107 : 통신 애플리케이션 (Telecom Applications)
            * 0x0108 : 개인 홈 및 병원 케어 (Personal Home and Hospital Care)
            * 0x0109 : 고급 계량 이니셔티브 (Advanced Metering Initiative)
        */
    /* {"appdeviceid", ParameterType::UINT16},
        * Generic
        * On/Off Switch                  : 0x0000
        * Level Control Switch           : 0x0001
        * On/Off Output                  : 0x0002
        * Level Controllable Output      : 0x0003
        * Scene Selector                 : 0x0004
        * Configuration Tool             : 0x0005
        * Remote Control                 : 0x0006
        * Combined Interface             : 0x0007
        * Range Extender                 : 0x0008
        * Mains Power Outlet             : 0x0009
        * Door Lock                      : 0x000A
        * Door Lock Controller           : 0x000B
        * Simple Sensor                  : 0x000C
        * Reserved                       : 0x000C—0x00FF
        * 
        * Lighting
        * On/Off Light                   : 0x0100
        * Dimmable Light                 : 0x0101
        * Color Dimmable Light           : 0x0102
        * On/Off Light Switch            : 0x0103
        * Dimmer Switch                  : 0x0104
        * Color Dimmer Switch            : 0x0105
        * Light Sensor                   : 0x0106
        * Occupancy Sensor               : 0x0107
        * Reserved                       : 0x0108—0x01FF
        * 
        * Closures
        * Shade                          : 0x0200
        * Shade Controller               : 0x0201
        * Window Covering Device         : 0x0202
        * Window Covering Controller     : 0x0203
        * Reserved                       : 0x0204—0x02FF
        * 
        * HVAC
        * Heating/Cooling Unit           : 0x0300
        * Thermostat                     : 0x0301
        * Temperature Sensor             : 0x0302
        * Pump                           : 0x0303
        * Pump Controller                : 0x0304
        * Pressure Sensor                : 0x0305
        * Flow Sensor                    : 0x0306
        * Reserved                       : 0x0307—0x3FF
        * 
        * Intruder Alarm Systems
        * IAS Control and Indicating Equipment    : 0x0400
        * IAS Ancillary Control Equipment        : 0x0401
        * IAS Zone                               : 0x0402
        * IAS Warning Device                     : 0x0403
        * Reserved                               : 0x0404—0xFFFF
        */
    // {"appdevver", ParameterType::UINT8},
    // {"latencyreq", ParameterType::UINT8},
    // {"appnuminclusters", ParameterType::UINT8},
    // {"appinclusterlist", ParameterType::LIST_UINT16},
    // {"appnumoutclusters", ParameterType::UINT8},
    // {"appoutclusterlist", ParameterType::LIST_UINT16},
    const std::vector<std::vector<uint8_t>> COORD_REGISTER_ENDPOINTS = {
        DataBuilder().add(1).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(2).add(0x0101).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        // Required for https://github.com/Koenkk/zigbee-herdsman-converters/commit/d0fb06c2429171f327950484ea3dec80864637cc
        DataBuilder().add(3).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(4).add(0x0107).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(5).add(0x0108).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(6).add(0x0109).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(8).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(10).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        // genTime required for https://github.com/Koenkk/zigbee2mqtt/issues/10816
        DataBuilder().add(11).add(0x0104).add(0x0400).add(0).add(0).add(2).add(zcl::cluster::CLUSTERS.at("ssIasAce").ID).add(zcl::cluster::CLUSTERS.at("genTime").ID)
                                                                   .add(2).add(zcl::cluster::CLUSTERS.at("ssIasZone").ID).add(zcl::cluster::CLUSTERS.at("ssIasWd").ID).build(),
        // TERNCY: https://github.com/Koenkk/zigbee-herdsman/issues/82
        DataBuilder().add(0x6e).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(12).add(0xc05e).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(13).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(1).add(zcl::cluster::CLUSTERS.at("genOta").ID).add(0).build(),
        // Insta/Jung/Gira: OTA fallback EP (since it's buggy in firmware 10023202 when it tries to find a matching EP for
        // OTA - it queries for ZLL profile, but then contacts with HA profile)
        DataBuilder().add(47).add(0x0104).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(242).add(0xa1e0).add(0x00).add(0x05).add(0).add(0).add(0).add(0).build(),
    };
} // namespace zstack

#endif // ZSTACK_ENDPOINTS_H