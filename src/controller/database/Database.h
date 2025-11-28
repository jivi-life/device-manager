#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <map>
#include <sqlite3.h>
#include "common/util/log.h"

class Database {
   public:
        static Database& GetInstance();
        sqlite3* getConnection();
        
    private:
        Database();
        ~Database();

        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;

        void initialize(const std::string& dbPath);

        sqlite3* _database;
};

#endif // DATABASE_H