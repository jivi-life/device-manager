#include "controller/database/Database.h"

// 정적 멤버 변수 정의
SQLite::Database Database::db("jibi.db3", SQLite::OPEN_READWRITE|SQLite::OPEN_CREATE);

Database::Database() {
}

Database::~Database() {
}

int Database::exec_cud(const std::string& sql, ...) {
    int nb = -1;
    try 
    { 
        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};
        
        va_list args;
        va_start(args, sql);
        
        int paramIndex = 1;
        int paramCount = std::count(sql.begin(), sql.end(), '?');
        const char* arg;
        
        while ((arg = va_arg(args, const char*)) != nullptr && paramIndex <= paramCount) {
            query.bind(paramIndex++, arg);
        }
        
        va_end(args);

        LOG("Executing SQL: %s", sql.c_str());

        nb = query.exec();
        query.reset();
        
        transaction.commit();

        LOG("Execute SQL end with %d rows affected", nb);
    } catch (std::exception& e) {
        ERROR("Execute SQL end with error: %s", e.what());
    }

    return nb;
}

int Database::exec_read(const std::string& sql, ...) {
    int nb = -1;
    try {
        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};

        va_list args;
        va_start(args, sql);
        int paramIndex = 1;
        while (true) {
            const char* arg = va_arg(args, const char*);
            if (!arg) break;
            query.bind(paramIndex++, arg);
        }
        va_end(args);

        LOG("Executing SQL: %s", sql.c_str());

        while (query.executeStep())
        {
            LOG("row (%d, %s)", query.getColumn(0), query.getColumn(1));
        }

        query.reset();
        transaction.commit();

        LOG("Execute SQL end with %d rows affected", nb);
    } catch (std::exception& e) {
        ERROR("Execute SQL end with error: %s", e.what());
    }
    return nb;
}