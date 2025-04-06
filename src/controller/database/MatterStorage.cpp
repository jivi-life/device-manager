#include "controller/database/MatterStorage.h"

MatterStorage::MatterStorage() {
    const char* dbPath = "jibi.db3";
    int rc = sqlite3_open(dbPath, &_matterDb);
    if (rc != SQLITE_OK) {
        ERROR("Failed to open %s: %s", dbPath, sqlite3_errmsg(_matterDb));
    }
}

MatterStorage::~MatterStorage() {
    if (_matterDb) {
        sqlite3_close(_matterDb);
        _matterDb = nullptr;
    }
}

// CHIP_ERROR MatterStorage::SyncSetKeyValue(const char* key, const void* value, uint16_t size) {
//     if (!key || (!value && size > 0)) {
//         return CHIP_ERROR_INVALID_ARGUMENT;
//     }

//     const char* sql = "INSERT OR REPLACE INTO MATTER_STORAGE (key, value) VALUES (?, ?);";
//     sqlite3_stmt* stmt = nullptr;
    
//     int rc = sqlite3_prepare_v2(_matterDb, sql, -1, &stmt, nullptr);
//     if (rc != SQLITE_OK) {
//         ERROR("Failed to prepare statement: %s", sqlite3_errmsg(_matterDb));
//         return CHIP_ERROR_INTERNAL;
//     }
    
//     // key는 TEXT로, value는 BLOB으로 바인딩
//     sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
//     sqlite3_bind_blob(stmt, 2, value, size, SQLITE_STATIC);
    
//     rc = sqlite3_step(stmt);
//     sqlite3_finalize(stmt);
    
//     if (rc != SQLITE_DONE) {
//         ERROR("Failed to set value: %s", sqlite3_errmsg(_matterDb));
//         return CHIP_ERROR_INTERNAL;
//     }
    
//     return CHIP_NO_ERROR;
// }

// CHIP_ERROR MatterStorage::SyncGetKeyValue(const char* key, void* buffer, uint16_t& size) {
//     if (!key || !buffer) {
//         return CHIP_ERROR_INVALID_ARGUMENT;
//     }

//     const char* sql = "SELECT value FROM MATTER_STORAGE WHERE key = ?;";
//     sqlite3_stmt* stmt = nullptr;
    
//     int rc = sqlite3_prepare_v2(_matterDb, sql, -1, &stmt, nullptr);
//     if (rc != SQLITE_OK) {
//         ERROR("Failed to prepare statement: %s", sqlite3_errmsg(_matterDb));
//         return CHIP_ERROR_INTERNAL;
//     }
    
//     sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
    
//     rc = sqlite3_step(stmt);
//     if (rc == SQLITE_ROW) {
//         // BLOB 데이터 가져오기
//         const void* data = sqlite3_column_blob(stmt, 0);
//         int valueSize = sqlite3_column_bytes(stmt, 0);
        
//         if (valueSize > size) {
//             // 버퍼가 작더라도 가능한 만큼 복사
//             memcpy(buffer, data, size);
//             sqlite3_finalize(stmt);
//             return CHIP_ERROR_BUFFER_TOO_SMALL;
//         }
        
//         memcpy(buffer, data, valueSize);
//         size = valueSize;
//         sqlite3_finalize(stmt);
//         return CHIP_NO_ERROR;
//     }
    
//     sqlite3_finalize(stmt);
//     return CHIP_ERROR_PERSISTED_STORAGE_VALUE_NOT_FOUND;
// }

// CHIP_ERROR MatterStorage::SyncDeleteKeyValue(const char* key) {
//     if (!key) {
//         return CHIP_ERROR_INVALID_ARGUMENT;
//     }

//     const char* sql = "DELETE FROM MATTER_STORAGE WHERE key = ?;";
//     sqlite3_stmt* stmt = nullptr;
    
//     int rc = sqlite3_prepare_v2(_matterDb, sql, -1, &stmt, nullptr);
//     if (rc != SQLITE_OK) {
//         ERROR("Failed to prepare statement: %s", sqlite3_errmsg(_matterDb));
//         return CHIP_ERROR_INTERNAL;
//     }
    
//     sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
    
//     rc = sqlite3_step(stmt);
//     sqlite3_finalize(stmt);
    
//     if (rc != SQLITE_DONE) {
//         ERROR("Failed to delete value: %s", sqlite3_errmsg(_matterDb));
//         return CHIP_ERROR_INTERNAL;
//     }
    
//     return CHIP_NO_ERROR;
// }

// bool MatterStorage::SyncDoesKeyExist(const char* key) {
//     if (!key) return false;

//     const char* sql = "SELECT 1 FROM MATTER_STORAGE WHERE key = ?;";
//     sqlite3_stmt* stmt = nullptr;
    
//     int rc = sqlite3_prepare_v2(_matterDb, sql, -1, &stmt, nullptr);
//     if (rc != SQLITE_OK) {
//         ERROR("Failed to prepare statement: %s", sqlite3_errmsg(_matterDb));
//         return false;
//     }
    
//     sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
    
//     rc = sqlite3_step(stmt);
//     sqlite3_finalize(stmt);
    
//     return (rc == SQLITE_ROW);
// }

