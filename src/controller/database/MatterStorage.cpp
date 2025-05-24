#include "controller/database/MatterStorage.h"

MatterStorage::MatterStorage() {
}

CHIP_ERROR MatterStorage::Init() {
    if (!Database::GetInstance().getConnection()) {
        ERROR("Database connection is not available");
        return CHIP_ERROR_INTERNAL;
    }
    return CHIP_NO_ERROR;
}

MatterStorage::~MatterStorage() {
}

CHIP_ERROR MatterStorage::SyncSetKeyValue(const char* key, const void* value, uint16_t size) {
    return SyncSetKeyValueImpl(key, value, size);
}
CHIP_ERROR MatterStorage::SyncSetKeyValueImpl(const char* key, const void* value, uint16_t size) {
    if (!key || (!value && size > 0)) {
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return CHIP_ERROR_INTERNAL;
    }

    // key 문자열을 로컬 버퍼에 복사
    constexpr size_t MAX_KEY = chip::PersistentStorageDelegate::kKeyLengthMax;
    char keyCopy[MAX_KEY + 1] = {};
    strncpy(keyCopy, key, MAX_KEY);
    keyCopy[MAX_KEY] = '\0';  // 혹시 모를 null 종료 보장

    const char* sql = "INSERT OR REPLACE INTO MATTER_STORAGE (key, value) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return CHIP_ERROR_INTERNAL;
    }

    sqlite3_bind_text(stmt, 1, keyCopy, -1, SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 2, value, size, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        ERROR("Failed to set value: %s", sqlite3_errmsg(db));
        return CHIP_ERROR_INTERNAL;
    }

    LOG("MatterStorage::SyncSetKeyValue success. key: %s", keyCopy);
    return CHIP_NO_ERROR;
}

CHIP_ERROR MatterStorage::SyncGetKeyValue(const char* key, void* buffer, uint16_t& size) {
    if (!key || !buffer) {
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return CHIP_ERROR_INTERNAL;
    }

    const char* sql = "SELECT value FROM MATTER_STORAGE WHERE key = ?;";
    sqlite3_stmt* stmt = nullptr;
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return CHIP_ERROR_INTERNAL;
    }
    
    sqlite3_bind_text(stmt, 1, key, -1, SQLITE_TRANSIENT);
    
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        // BLOB 데이터 가져오기
        const void* data = sqlite3_column_blob(stmt, 0);
        int valueSize = sqlite3_column_bytes(stmt, 0);
        
        if (valueSize > size) {
            // 버퍼가 작더라도 가능한 만큼 복사
            memcpy(buffer, data, size);
            sqlite3_finalize(stmt);
            return CHIP_ERROR_BUFFER_TOO_SMALL;
        }
        
        memcpy(buffer, data, valueSize);
        size = static_cast<uint16_t>(valueSize);
        sqlite3_finalize(stmt);
        return CHIP_NO_ERROR;
    }
    
    sqlite3_finalize(stmt);
    return CHIP_ERROR_PERSISTED_STORAGE_VALUE_NOT_FOUND;
}

CHIP_ERROR MatterStorage::SyncDeleteKeyValue(const char* key) {
    if (!key) {
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return CHIP_ERROR_INTERNAL;
    }

    const char* sql = "DELETE FROM MATTER_STORAGE WHERE key = ?;";
    sqlite3_stmt* stmt = nullptr;
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return CHIP_ERROR_INTERNAL;
    }
    
    sqlite3_bind_text(stmt, 1, key, -1, SQLITE_TRANSIENT);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        ERROR("Failed to delete value: %s", sqlite3_errmsg(db));
        return CHIP_ERROR_INTERNAL;
    }
    
    return CHIP_NO_ERROR;
}

bool MatterStorage::SyncDoesKeyExist(const char* key) {
    if (!key) return false;

    sqlite3* db = Database::GetInstance().getConnection();
    if (!db) {
        ERROR("Database connection is not available");
        return false;
    }

    const char* sql = "SELECT 1 FROM MATTER_STORAGE WHERE key = ?;";
    sqlite3_stmt* stmt = nullptr;
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        ERROR("Failed to prepare statement: %s", sqlite3_errmsg(db));
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, key, -1, SQLITE_TRANSIENT);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_ROW);
}

uint16_t MatterStorage::GetListenPort() {
    const char listenPortKey[] = "ListenPort";
    uint16_t listenPort = 0;
    uint16_t size = sizeof(listenPort);
    SyncGetKeyValue(listenPortKey, &listenPort, size);
    // return listenPort;
    // TODO : 리눅스에서 0~1023번 포트는 root만 사용할 수 있음. 일단 5500을 사용하도록 설정 해둠. 참고 :5540이 Matter 기본 포트라고 함.
    return 5500;
}