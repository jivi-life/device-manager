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
        LOG("Prepare to execute SQL: %s", sql.c_str());

        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};
        
        va_list args;
        va_start(args, sql);
        int paramIndex = 1;
        while (true) {
            const void* arg = va_arg(args, const void*);
            if (!arg) break;

            // SQLite 바인딩 타입 추론
            if (typeid(arg) == typeid(int*)) {
                int value = *static_cast<const int*>(arg);
                query.bind(paramIndex, value);
                LOG("바인딩 파라미터 %d: %d (int)", paramIndex, value);
            }
            else if (typeid(arg) == typeid(int64_t*)) {
                int64_t value = *static_cast<const int64_t*>(arg);
                query.bind(paramIndex, value);
                LOG("바인딩 파라미터 %d: %lld (int64)", paramIndex, value);
            }
            else if (typeid(arg) == typeid(double*)) {
                double value = *static_cast<const double*>(arg);
                query.bind(paramIndex, value); 
                LOG("바인딩 파라미터 %d: %f (double)", paramIndex, value);
            }
            else if (typeid(arg) == typeid(const char*)) {
                const char* value = static_cast<const char*>(arg);
                query.bind(paramIndex, value);
                LOG("바인딩 파라미터 %d: %s (string)", paramIndex, value);
            }
            else if (typeid(arg) == typeid(bool*)) {
                bool value = *static_cast<const bool*>(arg);
                query.bind(paramIndex, value);
                LOG("바인딩 파라미터 %d: %d (bool)", paramIndex, value);
            }
            paramIndex++;
        }
        va_end(args);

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