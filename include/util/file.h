#ifndef FILE_H
#define FILE_H

#include <fstream>
#include <sstream>
#include <string>
#include "util/log.h"
namespace utils {

    inline std::string getFileContentAsString(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("Can not open file: " + filename);
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();
        
        return buffer.str();
    }
} // namespace utils

#endif // FILE_H