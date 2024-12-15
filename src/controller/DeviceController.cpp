// DeviceController : 디바이스 Class 관리, Device 정보의 백업 데이터 관리.

#include "controller/DeviceController.h"

DeviceController::DeviceController() {
    // TODO : device 백업 데이터 로드
}

DeviceController::~DeviceController() {
    // TODO : device 백업 데이터 저장
}

void DeviceController::setAdapter(ZigbeeAdapter* adapter) {
    this->adapter = adapter;
    for (auto& devicePair : devices) {
        devicePair.second.setAdapter(adapter);
    }
}

Device* DeviceController::addDevice(const device::DeviceType& type, const uint64_t& ieeeAddr, const uint16_t& networkAddress, const bool& interviewCompleted) {
    Device* device = new Device(type, ieeeAddr, networkAddress, interviewCompleted);
    devices.insert(std::make_pair(ieeeAddr, *device));
    if(adapter != nullptr) device->setAdapter(adapter);
    return device;
}

void DeviceController::removeDevice(const uint64_t& ieeeAddr) {
    MTResponse response = adapter->requestZDO("mgmtLeaveReq", DataBuilder().add(getDevice(ieeeAddr)->getNetworkAddress()).add(ieeeAddr).add(0x00).build());
    LOG("removeDevice Response: %d", response.getDataInt8("status"));
    
    // TODO : GreenPower 인 경우. 아래 herdsman code 참고해서 구현 필요.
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

Device* DeviceController::getDevice(const uint64_t& ieeeAddr) {
    return &devices.at(ieeeAddr);
}

bool DeviceController::isDeviceExist(const uint64_t& ieeeAddr) {
    return devices.find(ieeeAddr) != devices.end();
}