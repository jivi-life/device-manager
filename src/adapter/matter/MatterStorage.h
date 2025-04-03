#ifndef MATTER_STORAGE_H
#define MATTER_STORAGE_H

#include <sqlite3.h>
#include <string>
#include <cstring>
// #include "lib/core/CHIPPersistentStorageDelegate.h"
#include "util/log.h"

// class MatterStorage : public chip::PersistentStorageDelegate {
class MatterStorage {
public:
    static MatterStorage& GetInstance() {
        static MatterStorage _instance;
        return _instance;
    }
    
    // CHIP_ERROR SyncGetKeyValue(const char* key, void* buffer, uint16_t& size) override;
    // CHIP_ERROR SyncSetKeyValue(const char* key, const void* value, uint16_t size) override;
    // CHIP_ERROR SyncDeleteKeyValue(const char* key) override;
    // bool SyncDoesKeyExist(const char* key) override;
    
private:
    MatterStorage();
    ~MatterStorage();
    
    // 복사 및 할당 방지
    MatterStorage(const MatterStorage&) = delete;
    MatterStorage& operator=(const MatterStorage&) = delete;
    sqlite3* _matterDb;
    bool _initialized = false;
};

#endif
