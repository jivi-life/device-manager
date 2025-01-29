#include "controller/database/Database.h"
#include "util/log.h"

Database::Database() {
    initialize("jibi.db3");
}

Database& Database::getInstance() {
    static Database instance;
    return instance;
}

void Database::initialize(const std::string& dbPath) {
    if (!_database) {
        _database = std::make_unique<SQLite::Database>(dbPath, SQLite::OPEN_READWRITE);
        LOG("Database initialized at path: %s", dbPath.c_str());
    }
}

SQLite::Database& Database::getConnection() {
    if (!_database) {
        ERROR("Database is not initialized!");
        throw std::runtime_error("Database is not initialized");
    }
    return *_database;
}
