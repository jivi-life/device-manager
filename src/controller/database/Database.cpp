#include "Database.h"

Database::Database(const std::map<uint32_t, std::map<std::string, std::string>>& entries, uint32_t maxId, const std::string& path) {
    this->entries = entries;
    this->maxId = maxId;
    this->path = path;
}

Database* Database::open(const std::string& path) {
    std::map<uint32_t, std::map<std::string, std::string>> entries;

    try {
        std::ifstream file(path);
        std::string line;
        uint32_t maxId = 0;

        if (file.is_open()) {
            while (std::getline(file, line)) {
                if (line.empty()) {
                    continue;
                }

                try {
                    json jsonObject = json::parse(line);
                    
                    if (jsonObject.contains("id")) {
                        uint32_t id = jsonObject["id"];
                        maxId = std::max(maxId, id);
                        
                        std::map<std::string, std::string> entry;
                        for (const auto& [key, value] : jsonObject.items()) {
                            if (value.is_string()) {
                                entry[key] = value.get<std::string>();
                            } else {
                                entry[key] = value.dump();
                            }
                        }
                        
                        entries[id] = entry;
                    }
                } catch (const nlohmann::json::parse_error& e) {
                    std::cerr << "Corrupted database line, ignoring. " << e.what() << std::endl;
                }
            }
            file.close();
        }
    } catch (const std::exception& e) {
        std::cerr << "Error opening file: " << e.what() << std::endl;
    }

    return new Database(entries, maxId, path);
}

std::vector<std::map<std::string, std::string>> Database::getEntries(const std::vector<std::string>& types) {
    std::vector<std::map<std::string, std::string>> entries;
    for(const auto& [id, entry] : this->entries) {
        entries.push_back(entry);
    }
    return entries;
}

void Database::insert(const std::map<std::string, std::string>& entry) {
    uint32_t id = newID();
    entries[id] = entry;
    write();
}

void Database::update(const std::map<std::string, std::string>& entry) {
    auto idIter = entry.find("id");
    if(idIter == entry.end()) {
        throw std::runtime_error("Entry must have an 'id' field");
    }
    
    uint32_t id = std::stoul(idIter->second);
    if(!has(id)) {
        throw std::runtime_error("DatabaseEntry with ID '" + std::to_string(id) + "' does not exist");
    }

    entries[id] = entry;
    write();
}

void Database::remove(uint32_t id) {
    if(!has(id)) {
        throw std::runtime_error("DatabaseEntry with ID '" + std::to_string(id) + "' does not exist");
    }

    entries.erase(id);
    write();
}

bool Database::has(uint32_t id) {
    return entries.find(id) != entries.end();
}

uint32_t Database::newID() {
    maxId++;
    return maxId;
}

void Database::write() {
    LOG("Writing database to %s", path.c_str());
    std::string lines = "";

    for(const auto& [id, entry] : entries) {
        lines += nlohmann::json(entry).dump() + "\n";
    }

    std::string tmpPath = path + ".tmp";

    try {
        std::string dateTmpPath = tmpPath + "." + time::getCurrentTimeString();
        std::rename(tmpPath.c_str(), dateTmpPath.c_str());
        LOG("Found %s when writing database, indicating past write failure; renamed it to %s", 
            tmpPath.c_str(), dateTmpPath.c_str());
    } catch(const std::exception& e) {
        // Nothing to catch; if the renameSync fails, we ignore that exception
    }
    
    std::ofstream file(tmpPath);
    file << lines.substr(0, lines.size() - 1); 
    file.flush();
    std::rename(tmpPath.c_str(), path.c_str());
}