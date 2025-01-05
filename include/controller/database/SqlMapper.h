#ifndef SQLMAPPER_H
#define SQLMAPPER_H

#include "controller/device/Device.h"
#include "controller/device/EndPoint.h"
#include "controller/database/Database.h"

class SqlMapper {
public:
    SqlMapper();
    ~SqlMapper();
    static void setParamsIntoSql(std::string& sql, ...);

    static void insertDevice(const Device& device);
    static void insertEndpoint(const Device& device, const EndPoint& endpoint);
};

#endif // SQLMAPPER_H