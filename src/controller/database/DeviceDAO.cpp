#include "controller/database/DeviceDAO.h"

void DeviceDAO::insertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName) {
    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return;
    }

    const char* sql = "INSERT INTO DM_DEVICE_ID_NAME (DEVICE_ID, DEVICE_NAME) "
                     "VALUES (?, ?) "
                     "ON CONFLICT(DEVICE_ID) DO UPDATE SET DEVICE_NAME = excluded.DEVICE_NAME";
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return;
    }

    sqlite3_bind_text(stmt, 1, deviceId.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, deviceName.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        ERROR("Failed to execute statement: %s", sqlite3_errmsg(db));
    }

    sqlite3_finalize(stmt);
}

std::map<std::string, std::string> DeviceDAO::readAllDevicesIdName() {
    std::map<std::string, std::string> devices;
    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return devices;
    }

    const char* sql = "SELECT DEVICE_ID, DEVICE_NAME FROM DM_DEVICE_ID_NAME";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return devices;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* deviceId = (const char*)sqlite3_column_text(stmt, 0);
        const char* deviceName = (const char*)sqlite3_column_text(stmt, 1);
        if (deviceId && deviceName) {
            devices[deviceId] = deviceName;
        }
    }

    sqlite3_finalize(stmt);
    return devices;
}

void DeviceDAO::deleteDevice(const std::string& deviceId) {
    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return;
    }

    const char* sql = "DELETE FROM DM_DEVICE_ID_NAME WHERE DEVICE_ID = ?";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return;
    }

    sqlite3_bind_text(stmt, 1, deviceId.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        ERROR("Failed to execute statement: %s", sqlite3_errmsg(db));
    }

    sqlite3_finalize(stmt);
}