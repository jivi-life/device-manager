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
        LOG("SQL Prepare:\t%s", sql.c_str());

        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};
        
        for (size_t i = 0; i < args.size(); i++) {
            query.bind(i + 1, args[i]);
        }

        LOG("SQL Execute:\t%s", sql.c_str());

        nb = query.exec();
        query.reset();
        
        transaction.commit();

        LOG("SQL Result:\t%d row affected", nb);
    } catch (std::exception& e) {
        ERROR("SQL error:\t%s", e.what());
    }

    return nb;
}

std::vector<std::vector<std::string>> Database::exec_read(const std::string& sql, const std::vector<std::string>& args) {
    std::vector<std::vector<std::string>> result;
    try {
        LOG("SQL Prepare:\t%s", sql.c_str());

        SQLite::Transaction transaction(db);
        SQLite::Statement query {db, sql};

        for (size_t i = 0; i < args.size(); i++) {
            query.bind(i + 1, args[i]);
        }

        LOG("SQL Execute:\t%s", sql.c_str());

        while (query.executeStep())
        {
            std::vector<std::string> row;
            for(int i = 0; i < query.getColumnCount(); i++){
                row.push_back(query.getColumn(i));
            }
            result.push_back(row);

            std::string rowStr;
            for(const std::string& col : row) {
                rowStr += col + ((&col != &row.back()) ? "," : "");
            }
            
            LOG("SQL Result:\t%d\t%s", result.size(), rowStr.c_str());
        }

        query.reset();
        transaction.commit();

    } catch (std::exception& e) {
        ERROR("SQL error:\t%s", e.what());
    }
    return result;
}