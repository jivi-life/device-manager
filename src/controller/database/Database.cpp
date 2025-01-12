#include "controller/database/Database.h"

// 정적 멤버 변수 정의
SQLite::Database Database::db("jibi.db3", SQLite::OPEN_READWRITE|SQLite::OPEN_CREATE);

Database::Database() {
}

Database::~Database() {
}

int Database::exec_cud(const std::string& sql, const std::vector<std::string>& args) {
    int nb = -1;
    try 
    { 
        LOG("Prepare to execute SQL: %s", sql.c_str());

        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};
        
        for (size_t i = 0; i < args.size(); i++) {
            query.bind(i + 1, args[i]);
        }

        LOG("Query param binded SQL: %s", sql.c_str());

        nb = query.exec();
        query.reset();
        
        transaction.commit();

        LOG("Affected rows: %d", nb);
    } catch (std::exception& e) {
        ERROR("Execute SQL end with error: %s", e.what());
    }

    return nb;
}

int Database::exec_read(const std::string& sql, const std::vector<std::string>& args) {
    int nb = -1;
    try {
        LOG("Prepare to execute SQL: %s", sql.c_str());

        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};

        for (size_t i = 0; i < args.size(); i++) {
            query.bind(i + 1, args[i]);
        }

        LOG("Query param binded SQL: %s", sql.c_str());

        while (query.executeStep())
        {
            LOG("row (%d, %s)", query.getColumn(0), query.getColumn(1));
        }

        query.reset();
        transaction.commit();

        LOG("Affected rows: %d", nb);
    } catch (std::exception& e) {
        ERROR("Execute SQL end with error: %s", e.what());
    }
    return nb;
}