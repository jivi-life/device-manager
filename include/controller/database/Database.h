#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>   
#include <chrono>
#include <iomanip>
#include <sqlite3.h>
#include "util/json.h"
#include "util/log.h"
#include "util/time.h"
#include "util/file.h"
#include "controller/types.h"

class Database {
   public:
        Database();
        ~Database();
        static void open();
        static void query(const std::string& sql, ...);
        static void multiQuery(const std::string& sql, ...);
    private:
        static sqlite3* db;
        static void setParamsIntoSql(std::string& sql, ...);
};

#endif // DATABASE_H