// DeviceController : 디바이스 Class 관리, Device 정보의 백업 데이터 관리.

#include "controller/DeviceController.h"

DeviceController::DeviceController() {
    // TODO [backup] : device 백업 데이터 로드
}

DeviceController::~DeviceController() {
    // TODO [backup] : device 백업 데이터 저장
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
    return devices.at(ieeeAddr).get();
}

bool DeviceController::removeDevice(const uint32_t& deviceId) {
    Device* rmDevice = getDeviceByID(deviceId);
    if(rmDevice == nullptr) {
        LOG("No device found to remove.(Device ID) %d", deviceId);
        return true;
    }

    return removeDevice(rmDevice->getIEEEAddress());
}

bool DeviceController::removeDevice(const uint64_t& ieeeAddr) {
    Device* rmDevice = getDeviceByIEEEAddr(ieeeAddr);
    if(rmDevice == nullptr) {
        LOG("No device found to remove.(IEEE Address) %llx", ieeeAddr);
        return true;
    }

    // "mgmtLeaveReq"는 "mgmtLeaveRsp"응답을 받는다.
    MTResponse removeResponse = adapter->requestZDO("mgmtLeaveReq", DataBuilder().add(rmDevice->getNetworkAddress()).add(ieeeAddr).add(0x00).build());
    
    bool rtn = false;
    if(removeResponse.getDataInt8("status") == 0) rtn = true;
    LOG("removeDevice Response: %s", rtn ? "success" : "failed");
    if(rtn) {
        // TODO [dbus]: 디바이스 삭제 후 다른 프로그램에 알림 필요.(DBus send)
        devices.erase(ieeeAddr);
    }
    return rtn;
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

Device* DeviceController::getDeviceByIEEEAddr(const uint64_t& ieeeAddr) {
    if(isDeviceExist(ieeeAddr)) return devices.at(ieeeAddr).get();
    return nullptr;
}

Device* DeviceController::getDeviceByNwkAddr(const uint16_t& networkAddress) {
    for(auto& devicePair : devices){
        if(devicePair.second->getNetworkAddress() == networkAddress) return devicePair.second.get();
    }
    return nullptr;
}

bool DeviceController::isDeviceExist(const uint64_t& ieeeAddr) {
    return devices.find(ieeeAddr) != devices.end();
}

Device* DeviceController::getDeviceByID(const uint32_t& deviceId) {
    for (auto& devicePair : devices) {
        if (devicePair.second->getID() == deviceId) {
            return devicePair.second.get();
        }
    }
    return nullptr;
}

void DeviceController::updateDeviceNetworkAddress(const uint64_t& ieeeAddr, const uint16_t& networkAddress) {
    if(isDeviceExist(ieeeAddr)) devices.at(ieeeAddr)->setNetworkAddress(networkAddress);
}