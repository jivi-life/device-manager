#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <map>
#include <vector>
#include <SQLiteCpp/SQLiteCpp.h>
#include "util/log.h"

class Database {
   public:
        static Database& getInstance();
        SQLite::Database& getConnection();
        
    private:
        Database();
        ~Database() = default;

        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;

        void initialize(const std::string& dbPath);

        std::unique_ptr<SQLite::Database> _database;
};

#endif // DATABASE_H