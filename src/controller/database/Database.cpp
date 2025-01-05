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

void Database::query(const std::string& _sql, ...) {
    std::string sql = _sql;

    va_list args;
    va_start(args, _sql);
    setParamsIntoSql(sql, args);
    va_end(args);

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        ERROR("SQL error: %s", errMsg);
        sqlite3_free(errMsg);
    }else {
        LOG("SQL executed: %s", sql.c_str());
    }
}

void Database::multiQuery(const std::string& _sql, ...) {
    std::string delimiter = ";";
    std::string sql = _sql;
    size_t pos = 0;
    std::string token;

    va_list args;
    va_start(args, _sql);
    setParamsIntoSql(sql, args);
    va_end(args);

    while ((pos = sql.find(delimiter)) != std::string::npos) {
        token = sql.substr(0, pos);
        if (!token.empty()) {
            Database::query(token);
        }
        sql.erase(0, pos + delimiter.length());
    }
}

void Database::setParamsIntoSql(std::string& sql, ...) {
    va_list args;
    va_start(args, sql);

    size_t pos = 0;

    while ((pos = sql.find('?', pos)) != std::string::npos) {
        std::string replacement;
        
        // va_arg()로 다음 인자를 가져와서 문자열로 변환
        const char* arg = va_arg(args, const char*);
        if (arg) {
            replacement = arg;
        }
        
        sql.replace(pos, 1, replacement);
        pos += replacement.length();
    }

    va_end(args);
}