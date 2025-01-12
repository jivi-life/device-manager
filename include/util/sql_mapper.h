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
#define select_all_devices() Util::SqlMapper::getInstance().selectAllDevices()
#define select_all_endpoints(deviceNetworkAddress) Util::SqlMapper::getInstance().selectAllEndpoints(deviceNetworkAddress)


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

            inline int insertDevice(const uint16_t& networkAddress, const uint64_t& ieeeAddr, const int& type, const bool& interviewCompleted) {
                return Database::exec_cud(
                    "INSERT INTO devices "
                    "   (network_addr, "
                    "    ieee_addr, "
                    "    type, "
                    "    interview_completed) "
                    "VALUES "
                    "   (?, ?, ?, ?)",
                    std::vector<std::string>{
                        std::to_string(networkAddress),
                        std::to_string(ieeeAddr),
                        std::to_string(type),
                        std::to_string(interviewCompleted)
                    }
                );
            }

            inline int insertEndpoint(const uint16_t& deviceNetworkAddress, const uint8_t& endpointId, const uint8_t& deviceDescriptionID) {
                return Database::exec_cud(
                    "INSERT INTO endpoints "
                    "   (device_network_addr, "
                    "    endpoint_id, "
                    "    device_id) "
                    "VALUES "
                    "   (?, ?, ?)",
                    std::vector<std::string>{
                        std::to_string(deviceNetworkAddress),
                        std::to_string(endpointId), 
                        std::to_string(deviceDescriptionID)
                    }
                );
            }

            inline std::vector<std::unique_ptr<Device>> selectAllDevices() {
                std::vector<std::vector<std::string>> result = Database::exec_read(
                    "SELECT network_addr, "
                    "       ieee_addr, "
                    "       type, "
                    "       interview_completed "
                    "FROM devices"
                );

                std::vector<std::unique_ptr<Device>> devices;
                for (const std::vector<std::string>& row : result) {
                    uint16_t networkAddress = std::stoul(row[0]);
                    uint64_t ieeeAddr = std::stoull(row[1]);
                    controller::DeviceType type = static_cast<controller::DeviceType>(std::stoi(row[2]));
                    bool interviewCompleted = std::stoi(row[3]);
                    
                    devices.push_back(std::make_unique<Device>(type, ieeeAddr, networkAddress, interviewCompleted));
                }
                return devices;
            }

            inline std::vector<std::unique_ptr<EndPoint>> selectAllEndpoints(const uint16_t& deviceNetworkAddress) { 
                std::vector<std::vector<std::string>> result = Database::exec_read(
                    "SELECT e.endpoint_id, "
                    "       e.device_network_addr, "
                    "       d.ieee_addr, "
                    "       d.manufacturer_id "
                    "FROM endpoints e "
                    "JOIN devices d ON e.device_network_addr = d.network_addr "
                    "WHERE e.device_network_addr = ?",
                    std::vector<std::string>{std::to_string(deviceNetworkAddress)}
                );

                std::vector<std::unique_ptr<EndPoint>> endpoints;
                for (const std::vector<std::string>& row : result) {
                    uint8_t endpointId = std::stoul(row[0]);
                    uint16_t deviceNetworkAddress = std::stoul(row[1]);
                    uint64_t deviceIeeeAddress = std::stoull(row[2]);
                    std::optional<uint16_t> manufacturerID = row[3].empty() ? std::nullopt : std::make_optional<uint16_t>(std::stoul(row[3]));
                    
                    endpoints.push_back(std::make_unique<EndPoint>(nullptr, endpointId, deviceNetworkAddress, deviceIeeeAddress, manufacturerID));
                }
                return endpoints;
            }
        private:
            SqlMapper() = default;
            ~SqlMapper() = default;
    };
} // namespace Util

#endif // SQL_MAPPER_H