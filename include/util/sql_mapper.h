#ifndef SQL_MAPPER_H
#define SQL_MAPPER_H

#include <fstream>
#include <sstream>
#include <string>
#include "controller/device/Device.h"
#include "controller/device/EndPoint.h"
#include "controller/database/Database.h"

#define delete_all_devices() Util::SqlMapper::getInstance().deleteAllDevices()
#define delete_all_endpoints() Util::SqlMapper::getInstance().deleteAllEndpoints()
#define insert_device(networkAddress, ieeeAddr, type, interviewCompleted) Util::SqlMapper::getInstance().insertDevice(networkAddress, ieeeAddr, type, interviewCompleted)
#define insert_endpoint(deviceNetworkAddress, endpointId, deviceDescriptionID) Util::SqlMapper::getInstance().insertEndpoint(deviceNetworkAddress, endpointId, deviceDescriptionID)

namespace Util {
    class SqlMapper {
        public:
            static SqlMapper& getInstance() {
                static SqlMapper instance;
                return instance;
            }

            inline int deleteAllDevices() {
                return Database::exec_cud("DELETE FROM devices");
            }

            inline int deleteAllEndpoints() {
                return Database::exec_cud("DELETE FROM endpoints");
            }

            inline int insertDevice(const uint16_t& networkAddress, const uint64_t& ieeeAddr, const controller::DeviceType& type, const bool& interviewCompleted) {
                return Database::exec_cud(
                    "INSERT INTO devices (network_addr, ieee_addr, type, interview_completed) VALUES (?, ?, ?, ?)",
                    std::vector<std::string>{std::to_string(networkAddress), std::to_string(ieeeAddr), std::to_string(static_cast<int>(type)), std::to_string(interviewCompleted)}
                );
            }

            inline int insertEndpoint(const uint16_t& deviceNetworkAddress, const uint8_t& endpointId, const uint8_t& deviceDescriptionID) {
                return Database::exec_cud(
                    "INSERT INTO endpoints (device_network_addr, endpoint_id, device_id) VALUES (?, ?, ?)",
                    std::vector<std::string>{std::to_string(deviceNetworkAddress), std::to_string(endpointId), std::to_string(deviceDescriptionID)}
                );
            }
        private:
            SqlMapper() = default;
            ~SqlMapper() = default;
    };
} // namespace Util

#endif // SQL_MAPPER_H