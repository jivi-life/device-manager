#pragma once

#include <string>
#include <memory>
#include "common/util/log.h"
#include "common/objectbox-c/include/objectbox.hpp"
#include "controller/database/objectbox-model.h"

class Database {
public:
    static Database& GetInstance();
    obx::Store& GetStore();
    bool IsInitialized() const;
    
private:
    Database();
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void Initialize(const std::string& dbPath);

    std::unique_ptr<obx::Store> _store;
};
