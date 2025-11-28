#ifndef MATTER_STORAGE_H
#define MATTER_STORAGE_H

#include <string>
#include <cstring>
#include "lib/core/CHIPPersistentStorageDelegate.h"
#include "controller/database/Database.h"
#include "common/util/log.h"

class MatterStorage : public chip::PersistentStorageDelegate {
public:
    MatterStorage();
    ~MatterStorage();
    
    CHIP_ERROR Init();
    CHIP_ERROR SyncGetKeyValue(const char* key, void* buffer, uint16_t& size) override;
    CHIP_ERROR SyncSetKeyValue(const char* key, const void* value, uint16_t size) override;
    CHIP_ERROR SyncDeleteKeyValue(const char* key) override;
    bool SyncDoesKeyExist(const char* key) override;

    uint16_t GetListenPort();

private:
    CHIP_ERROR SyncSetKeyValueImpl(const char* key, const void* value, uint16_t size);
};

#endif
