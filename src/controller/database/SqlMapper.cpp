#include "controller/database/SqlMapper.h"

SqlMapper::SqlMapper() {
}

SqlMapper::~SqlMapper() {
}   

void SqlMapper::setParamsIntoSql(std::string& sql, ...){
    va_list args;
    va_start(args, sql);

    size_t pos = 0;

    while ((pos = sql.find('?', pos)) != std::string::npos) {
        std::string replacement;
        
        // va_arg()로 다음 인자를 가져와서 문자열로 변환
        const char* arg = va_arg(args, const char*);
        if (arg) {
            replacement = arg;
        }
        
        sql.replace(pos, 1, replacement);
        pos += replacement.length();
    }

    va_end(args);
}

void SqlMapper::insertDevice(const Device& device) {
    std::string sql = "INSERT INTO device"
                     " (type, network_address, ieee_address, manufacturer_id)"
                     " VALUES"
                     " (?, ?, ?, NULL)";
                     
    setParamsIntoSql(sql,
                    static_cast<int>(device.getType()),
                    device.getNetworkAddress(), 
                    device.getIEEEAddress()
                    );
                                    
    Database::query(sql);
}

void SqlMapper::insertEndpoint(const Device& device, const EndPoint& endpoint) {
    std::string sql = "INSERT INTO endpoint (device_id, endpoint_id, group_id) VALUES (?, ?, NULL)";

   setParamsIntoSql(sql,
                    device.getID(),
                    endpoint.getEndpointID());
                                
    Database::query(sql);
}