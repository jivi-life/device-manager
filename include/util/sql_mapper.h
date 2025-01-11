#ifndef SQL_MAPPER_H
#define SQL_MAPPER_H

#include <fstream>
#include <sstream>
#include <string>
#include "controller/device/Device.h"
#include "controller/device/Endpoint.h"
#include "controller/database/Database.h"

namespace Util {

    class SqlMapper {
        public:
            SqlMapper();
            inline int insertDevice(const Device* device) {
                Database::exec_cud(
                    "INSERT INTO devices (network_addr, name, description) VALUES (?, ?, ?)",
                    device->getNetworkAddr(), device->getName(), device->getDescription()
                );
                device->
            }

            inline int insertEndpoint(const Device* device, const Endpoint* endpoint) {
                Database::exec_cud(
                    "INSERT INTO endpoints (device_network_addr, endpoint_id, name, description) VALUES (?, ?, ?, ?)",
                    device->getNetworkAddr(), endpoint->getEndpointId(), endpoint->getName(), endpoint->getDescription()
                );
            }
    };
} // namespace Util

#endif // SQL_MAPPER_H