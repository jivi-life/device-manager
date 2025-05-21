#include "controller/database/Database.h"
#include "util/log.h"

Database::Database() : _database(nullptr) {
    initialize("devicemanager.db");
}

Database::~Database() {
    if (_database) {
        sqlite3_close(_database);
        _database = nullptr;
    }
}

Database::~Database() {
    if (_database) {
        sqlite3_close(_database);
        _database = nullptr;
    }
}

Database& Database::getInstance() {
    static Database instance;
    return instance;
}

void Database::initialize(const std::string& dbPath) {
    if (!_database) {
        int rc = sqlite3_open(dbPath.c_str(), &_database);
        if (rc != SQLITE_OK) {
            ERROR("Failed to open database: %s", sqlite3_errmsg(_database));
            sqlite3_close(_database);
            _database = nullptr;
            return;
        }
        LOG("Database initialized at path: %s", dbPath.c_str());
    }
}

sqlite3* Database::getConnection() {
    if (!_database) {
        ERROR("Database is not initialized!");
        return nullptr;
    }
    return _database;
}
