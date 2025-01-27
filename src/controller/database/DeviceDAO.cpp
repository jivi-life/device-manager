#include "controller/database/DeviceDAO.h"

void DeviceDAO::insertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName) {
    try {
        auto& db = Database::getInstance().getConnection();

        SQLite::Statement query(db, 
            "INSERT INTO DM_DEVICE_ID_NAME (DEVICE_ID, DEVICE_NAME) "
            "VALUES (?, ?) "
            "ON CONFLICT(DEVICE_ID) DO UPDATE SET DEVICE_NAME = excluded.DEVICE_NAME");
        query.bind(1, deviceId);
        query.bind(2, deviceName);
        query.exec();

        LOG("Device inserted or updated: DEVICE_ID = %s, DEVICE_NAME = %s", deviceId.c_str(), deviceName.c_str());
    } catch (const std::exception& e) {
        ERROR("Failed to insert or update device: %s", e.what());
    }
}

std::map<std::string, std::string> DeviceDAO::readAllDevicesIdName() {
    std::map<std::string, std::string> devices;
    try {
        auto& db = Database::getInstance().getConnection();
        SQLite::Statement query(db, "SELECT DEVICE_ID, DEVICE_NAME FROM DM_DEVICE_ID_NAME");
        while (query.executeStep()) {
            devices[query.getColumn(0).getString()] = query.getColumn(1).getString();
        }
    } catch (const std::exception& e) {
        ERROR("Failed to fetch all devices: %s", e.what());
    }

    return devices;
}
