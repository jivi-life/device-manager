#include "Database.h"

Database::Database(const std::map<uint32_t, DatabaseEntry>& entries, uint32_t maxId, const std::string& path) {
    this->entries = entries;
    this->maxId = maxId;
    this->path = path;
}

Database* Database::open(const std::string& path) {
    std::map<uint32_t, DatabaseEntry> entries;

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
                        
                        DatabaseEntry entry;
                        entry.id = id;

                        std::string type = jsonObject.value("type", "");

                        if(type == "Coordinator") {
                            entry.entityType = controller::DeviceType::COORDINATOR;
                        } else if(type == "Router") {
                            entry.entityType = controller::DeviceType::ROUTER;
                        } else if(type == "EndDevice") {
                            entry.entityType = controller::DeviceType::ENDDEVICE;
                        } else if(type == "GreenPower") {
                            entry.entityType = controller::DeviceType::GREENPOWER;
                        } else if(type == "Group") {
                            entry.entityType = controller::DeviceType::GROUP;
                        }

                        for (const auto& [key, value] : jsonObject.items()) {
                            if (value.is_string()) {
                                entry[key] = value.get<std::string>();
                            } else if (value.is_number()) {
                                entry[key] = value.get<double>();
                            } else if (value.is_boolean()) {
                                entry[key] = value.get<bool>();
                            } else if (value.is_object() || value.is_array()) {
                                entry[key] = value;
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
    std::vector<std::map<std::string, std::string>> result;
    for(const auto& [id, entry] : this->entries) {
        auto typeIt = entry.find("type");
        if (typeIt == entry.end()) {
            continue;
        }

        if (types.empty() || 
            std::find(types.begin(), types.end(), typeIt->second) != types.end()) {
            result.push_back(entry);
        }
    }
    // FOR TEST
    // print result
    for(const auto& entry : result) {
        std::cout << nlohmann::json(entry).dump(2) << std::endl;
    }
    return result;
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
    std::string lines;

    std::ostringstream ss;
    for(const auto& [id, entry] : entries) {
        ss << nlohmann::json(entry).dump() << "\n";
    }
    lines = ss.str();

    std::string tmpPath = path + ".tmp";
    
    {
        std::ofstream file(tmpPath, std::ios::out | std::ios::binary);
        if (!file) {
            throw std::runtime_error("Failed to open temporary file for writing: " + tmpPath);
        }
        file << (lines.empty() ? "" : lines.substr(0, lines.size() - 1));
        file.flush();
        if (file.fail()) {
            throw std::runtime_error("Failed to write to temporary file: " + tmpPath);
        }
    }

    if (std::rename(tmpPath.c_str(), path.c_str()) != 0) {
        throw std::runtime_error("Failed to rename temporary file to target file");
    }
}