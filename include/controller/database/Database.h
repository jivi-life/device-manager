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
#include "util/json.h"
#include "util/log.h"
#include "util/time.h"

class Database {
   public:
       Database(const std::map<uint32_t, std::map<std::string, std::string>> &entries, uint32_t maxId, const std::string &path);
       static Database *open(const std::string &path);
       std::vector<std::map<std::string, std::string>> getEntries(const std::vector<std::string> &types);
       void insert(const std::map<std::string, std::string> &entry);
       void update(const std::map<std::string, std::string> &entry);
       void remove(uint32_t id);
       bool has(uint32_t id);
       uint32_t newID();
       void write();

   private:
       static std::map<uint32_t, std::map<std::string, std::string>> entries;
       static std::string path;
       static uint32_t maxId;

       Database(const std::map<uint32_t, std::map<std::string, std::string>> &entries, const std::string &path);
};

#endif // DATABASE_H