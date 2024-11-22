#ifndef DBUSSENDER_H
#define DBUSSENDER_H

#include "dbus/Signal_adapter.h"

class DBusSender : public com::jibi::DeviceManager::Signal_adaptor {
public:
    DBusSender(sdbus::IObject& object);
    
    void EmitDeviceAdded(const std::string& deviceId);
    void EmitDeviceRemoved(const std::string& deviceId);

};

#endif // DBUSSENDER_H