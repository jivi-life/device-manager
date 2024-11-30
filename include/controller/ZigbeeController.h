#ifndef ZIGBEE_CONTROLLER_H
#define ZIGBEE_CONTROLLER_H

#include "adapter/ZigbeeAdapter.h"
#include "dbus/DBusSender.h"

class ZigbeeController {
public:
    ZigbeeController(DBusSender& dbusSender);
    ~ZigbeeController();
    void start();
    void StartPermitJoin();
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request);

private:
    ZigbeeAdapter* adapter;
    DBusSender& dbusSender;

};

#endif // ZIGBEE_CONTROLLER_H