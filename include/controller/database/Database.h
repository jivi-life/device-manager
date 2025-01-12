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
#include <SQLiteCpp/SQLiteCpp.h>

class Database {
   public:
        Database();
        ~Database();
        static void open();
        static int exec_cud(const std::string& sql, const std::vector<std::string>& args = {});
        static std::vector<std::vector<std::string>> exec_read(const std::string& sql, const std::vector<std::string>& args = {});
    private:
        static SQLite::Database db;
};

#endif // DATABASE_H