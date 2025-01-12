// DeviceController : 디바이스 Class 관리, Device 정보의 백업 데이터 관리.

#include "controller/DeviceController.h"

DeviceController::DeviceController() {
    // TODO [backup] : device 백업 데이터 로드 컬럼 보완
    //                 아래 메소드에서는 db 읽기-쓰기 검증을 위해 NOT NULL 컬럼만 로드함
    // loadDeviceAndEndpoints();
}

DeviceController::~DeviceController() {
    // TODO [backup] : device 백업 데이터 저장 컬럼 보완
    //                 아래 메소드에서는 db 읽기-쓰기 검증을 위해 NOT NULL 컬럼만 저장함
    // backupDeviceAndEndpoints();
}

void DeviceController::setAdapter(ZigbeeAdapter* adapter) {
    this->adapter = adapter;
    for (auto& devicePair : devices) {
        devicePair.second->setAdapter(adapter);
    }
}

Device* DeviceController::addDevice(const controller::DeviceType& type, const uint64_t& ieeeAddr, const uint16_t& networkAddress, const bool& interviewCompleted) {
    devices.insert(std::make_pair(ieeeAddr, std::make_unique<Device>(type, ieeeAddr, networkAddress, interviewCompleted)));
    if(adapter != nullptr) devices.at(ieeeAddr)->setAdapter(adapter);
    devices.at(ieeeAddr)->setCoordinator(getCoordinator());
    return devices.at(ieeeAddr).get();
}

bool DeviceController::removeDevice(const uint16_t& networkAddress) {
    Device* rmDevice = getDevice(networkAddress);
    if(rmDevice == nullptr) {
        LOG("No device found to remove.(Network Address) %d", networkAddress);
        return true;
    }

    return removeDeviceInternal(networkAddress, rmDevice->getIEEEAddress());
}

bool DeviceController::removeDevice(const uint64_t& ieeeAddr) {
    Device* rmDevice = getDevice(ieeeAddr);
    if(rmDevice == nullptr) {
        LOG("No device found to remove.(IEEE Address) %llx", ieeeAddr);
        return true;
    }
    return removeDeviceInternal(rmDevice->getNetworkAddress(), ieeeAddr);
}

bool DeviceController::removeDeviceInternal(uint16_t networkAddress, uint64_t ieeeAddr) {
    // "mgmtLeaveReq"는 "mgmtLeaveRsp"응답을 받는다.
    MTResponse removeResponse = adapter->requestZDO("mgmtLeaveReq", DataBuilder().add(networkAddress).add(ieeeAddr).add(0x00).build());
    
    bool rtn = false;
    if(removeResponse.getDataInt8("status") == zstack::zdo::Status::SUCCESS){
        // TODO [dbus]: 디바이스 삭제 후 다른 프로그램에 알림 필요.(DBus send)
        devices.erase(ieeeAddr);
        return true;
    }else{
        LOG("remove device failed. status: %d", removeResponse.getDataInt8("status"));
        return false;
    }

    // TODO [GreenPower] : GreenPower 인 경우. 아래 herdsman code 참고해서 구현 필요.
    // if (this._type === 'GreenPower') {
    //     const payload = {
    //         options: 0x002550,
    //         srcID: Number(this.ieeeAddr),
    //     };
    //     const frame = Zcl.Frame.create(
    //         Zcl.FrameType.SPECIFIC,
    //         Zcl.Direction.SERVER_TO_CLIENT,
    //         true,
    //         undefined,
    //         ZclTransactionSequenceNumber.next(),
    //         'pairing',
    //         33,
    //         payload,
    //         this.customClusters,
    //     );
    //     await Entity.adapter!.sendZclFrameToAll(242, frame, 242, BroadcastAddress.RX_ON_WHEN_IDLE);
    // }
}

Device* DeviceController::getCoordinator() {
    for(auto& devicePair : devices){
        if(devicePair.second->getType() == controller::DeviceType::COORDINATOR) return devicePair.second.get();
    }
    return nullptr;
}

Device* DeviceController::getDevice(const uint64_t& ieeeAddr) {
    if(hasDevice(ieeeAddr)) return devices.at(ieeeAddr).get();
    return nullptr;
}

Device* DeviceController::getDevice(const uint16_t& networkAddress) {
    for(auto& devicePair : devices){
        if(devicePair.second->getNetworkAddress() == networkAddress) return devicePair.second.get();
    }
    return nullptr;
}

bool DeviceController::hasDevice(const uint16_t& networkAddress) {
    for(const auto& [ieeeAddr, device] : devices){
        if(device->getNetworkAddress() == networkAddress) return true;
    }
    return false;
}
bool DeviceController::hasDevice(const uint64_t& ieeeAddr) {
    return devices.find(ieeeAddr) != devices.end();
}

void DeviceController::updateDeviceNetworkAddress(const uint64_t& ieeeAddr, const uint16_t& networkAddress) {
    if(hasDevice(ieeeAddr)) devices.at(ieeeAddr)->setNetworkAddress(networkAddress);
}

void DeviceController::backupDeviceAndEndpoints() {
    delete_all_devices();
    delete_all_endpoints();

    for(auto& devicePair : devices){
        Device* device = devicePair.second.get();
        insert_device(device->getNetworkAddress(), device->getIEEEAddress(), device->getType(), device->getInterviewCompleted());
        for(auto& endpointId : device->getEndpointIds()){
            insert_endpoint(device->getNetworkAddress(), endpointId, device->getEndpoint(endpointId)->getDeviceDescriptionID());
        }
    }
}

void DeviceController::loadDeviceAndEndpoints() {
    auto loadedDevices = select_all_devices();
    for(auto& device : loadedDevices) {
        uint64_t ieeeAddr = device->getIEEEAddress();
        auto loadedEndpoints = select_all_endpoints(device->getNetworkAddress());
        for(auto& endpoint : loadedEndpoints) {
            device->createEndpoint(endpoint->getEndpointID());
        }
        devices[ieeeAddr] = std::move(device);
    }
}