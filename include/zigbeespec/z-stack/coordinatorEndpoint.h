#ifndef ZSTACK_ENDPOINTS_H
#define ZSTACK_ENDPOINTS_H
#include <vector>
#include <cstdint>
#include "zigbeespec/zstack.h"
#include "util/DataBuilder.h"
#include "zigbeespec/zcl.h"
namespace zstack {
    namespace endpoint {
        enum ProfId : uint16_t {
            INDUSTRIAL_PLANT_MONITORING = 0x0101, // 산업용 플랜트 모니터링 (Industrial Plant Monitoring)
            HOME_AUTOMATION = 0x0104, // 홈 오토메이션 (Home Automation)
            COMMERCIAL_BUILDING_AUTOMATION = 0x0105, // 상업용 빌딩 자동화 (Commercial Building Automation)
            TELECOM_APPLICATIONS = 0x0107, // 통신 애플리케이션 (Telecom Applications)
            PERSONAL_HOME_AND_HOSPITAL_CARE = 0x0108, // 개인 홈 및 병원 케어 (Personal Home and Hospital Care)
            ADVANCED_METERING_INITIATIVE = 0x0109, // 고급 계량 이니셔티브 (Advanced Metering Initiative)
        };
        enum DeviceDescriptionId : uint16_t {
            // Generic
            ON_OFF_SWITCH = 0x0000,
            LEVEL_CONTROL_SWITCH = 0x0001,
            ON_OFF_OUTPUT = 0x0002,
            LEVEL_CONTROLLABLE_OUTPUT = 0x0003,
            SCENE_SELECTOR = 0x0004,
            CONFIGURATION_TOOL = 0x0005,
            REMOTE_CONTROL = 0x0006,
            COMBINED_INTERFACE = 0x0007,
            RANGE_EXTENDER = 0x0008,
            MAINS_POWER_OUTLET = 0x0009,
            DOOR_LOCK = 0x000A,
            DOOR_LOCK_CONTROLLER = 0x000B,
            SIMPLE_SENSOR = 0x000C,

            // Lighting
            ON_OFF_LIGHT = 0x0100,
            DIMMABLE_LIGHT = 0x0101,
            COLOR_DIMMABLE_LIGHT = 0x0102,
            ON_OFF_LIGHT_SWITCH = 0x0103,
            DIMMER_SWITCH = 0x0104,
            COLOR_DIMMER_SWITCH = 0x0105,
            LIGHT_SENSOR = 0x0106,
            OCCUPANCY_SENSOR = 0x0107,

            // Closures
            SHADE = 0x0200,
            SHADE_CONTROLLER = 0x0201,
            WINDOW_COVERING_DEVICE = 0x0202,
            WINDOW_COVERING_CONTROLLER = 0x0203,

            // HVAC
            HEATING_COOLING_UNIT = 0x0300,
            THERMOSTAT = 0x0301,
            TEMPERATURE_SENSOR = 0x0302,
            PUMP = 0x0303,
            PUMP_CONTROLLER = 0x0304,
            PRESSURE_SENSOR = 0x0305,
            FLOW_SENSOR = 0x0306,

            // Intruder Alarm Systems
            IAS_CONTROL_AND_INDICATING_EQUIPMENT = 0x0400,
            IAS_ANCILLARY_CONTROL_EQUIPMENT = 0x0401,
            IAS_ZONE = 0x0402,
            IAS_WARNING_DEVICE = 0x0403,
        };
    }
    
    // 코디네이터 등록할 엔드포인트
    // {"endpoint", ParameterType::UINT8},
    // {"appprofid", ParameterType::UINT16},
    // {"appdeviceid", ParameterType::UINT16},
    // {"appdevver", ParameterType::UINT8},
    // {"latencyreq", ParameterType::UINT8},
    // {"appnuminclusters", ParameterType::UINT8},
    // {"appinclusterlist", ParameterType::LIST_UINT16},
    // {"appnumoutclusters", ParameterType::UINT8},
    // {"appoutclusterlist", ParameterType::LIST_UINT16},
    const std::vector<std::vector<uint8_t>> COORD_REGISTER_ENDPOINTS = {
        DataBuilder().add(1).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(2).add(endpoint::ProfId::INDUSTRIAL_PLANT_MONITORING)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        // Required for https://github.com/Koenkk/zigbee-herdsman-converters/commit/d0fb06c2429171f327950484ea3dec80864637cc
        DataBuilder().add(3).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(4).add(endpoint::ProfId::TELECOM_APPLICATIONS)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(5).add(endpoint::ProfId::PERSONAL_HOME_AND_HOSPITAL_CARE)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(6).add(endpoint::ProfId::ADVANCED_METERING_INITIATIVE)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(8).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(10).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        // genTime required for https://github.com/Koenkk/zigbee2mqtt/issues/10816
        DataBuilder().add(11).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(2).add(zcl::cluster::CLUSTERS.at("ssIasAce").ID).add(zcl::cluster::CLUSTERS.at("genTime").ID)
                     .add(2).add(zcl::cluster::CLUSTERS.at("ssIasZone").ID).add(zcl::cluster::CLUSTERS.at("ssIasWd").ID).build(),
        // TERNCY: https://github.com/Koenkk/zigbee-herdsman/issues/82
        DataBuilder().add(0x6e).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(12).add(0xc05e)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(13).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(1).add(zcl::cluster::CLUSTERS.at("genOta").ID).add(0).build(),
        // Insta/Jung/Gira: OTA fallback EP (since it's buggy in firmware 10023202 when it tries to find a matching EP for
        // OTA - it queries for ZLL profile, but then contacts with HA profile)
        DataBuilder().add(47).add(endpoint::ProfId::HOME_AUTOMATION)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
        DataBuilder().add(242).add(0xa1e0)
                     .add(endpoint::DeviceDescriptionId::CONFIGURATION_TOOL)
                     .add(0).add(0).add(0).add(0).build(),
    };
} // namespace zstack

#endif // ZSTACK_ENDPOINTS_H