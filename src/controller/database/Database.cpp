#include "controller/database/Database.h"

sqlite3* Database::db = nullptr;

Database::Database() {
}

Database::~Database() {
    sqlite3_close(db);

    LOG("Database closed");
}

void Database::open() {
    sqlite3_open("jibi.db", &db);

    std::string sql = utils::getFileContentAsString("../include/query/initialize.sql");
    Database::multiQuery(sql);

    LOG("Database opened");
}

void Database::query(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        ERROR("SQL error: %s", errMsg);
        sqlite3_free(errMsg);
    }
}

void Database::multiQuery(const std::string& _sql) {
    std::string delimiter = ";";
    std::string sql = _sql;
    size_t pos = 0;
    std::string token;
    while ((pos = sql.find(delimiter)) != std::string::npos) {
        token = sql.substr(0, pos);
        if (!token.empty()) {
            Database::query(token);
        }
        sql.erase(0, pos + delimiter.length());
        LOG("SQL executed: %s", token.c_str());
    }
}
