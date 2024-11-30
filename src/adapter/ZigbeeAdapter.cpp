#include "adapter/ZigbeeAdapter.h"

ZigbeeAdapter::ZigbeeAdapter() {
    // Constructor implementation
    serialPort = new SerialPort("/dev/ttyACM0", 115200);
    znp = new ZigbeeNetworkProcessor(serialPort);
    nvAdapter = new ZigbeeNVAdapter(znp);
}

ZigbeeAdapter::~ZigbeeAdapter() {
    LOG("Destroying Zigbee Adapter");
    delete serialPort;
    delete znp;
    delete nvAdapter;
}

bool ZigbeeAdapter::start() {
    LOG("Starting Zigbee Adapter");
    if(znp->init() == false) {
        LOG("Failed to init Zigbee Network Processor");
        return false;
    }

    // Send ping
    try{
        MTResponse responsePing = znp->requestRetryWithReply(zstack::Subsystem::SYS, "ping", {});
    }catch(const std::exception& e){
        LOG("Error sending ping: %s", e.what());
        return false;
    }
    
    // version
    LOG("Request version");
    MTResponse responseVer = znp->requestWithReply(zstack::Subsystem::SYS,"version",{});
    if(responseVer.isValid()) {
        LOG("transportrev: %d", responseVer.getDataUint8("transportrev"));
        LOG("product: %d", responseVer.getDataUint8("product"));
        LOG("majorrel: %d", responseVer.getDataUint8("majorrel"));
        LOG("minorrel: %d", responseVer.getDataUint8("minorrel"));
        LOG("maintrel: %d", responseVer.getDataUint8("maintrel"));
        LOG("revision: %d", responseVer.getDataUint32("revision"));
    }

    nvAdapter->init();

    if(nvAdapter->checkConfigured()){
        // BeingStartUp
        LOG("BeingStartUp");
        beginStartup();
    }else{
        LOG("Not BeingStartUp");
        // TODO : 처음 시작, Restore 시작 인지 판단 로직 추가.
        StartCommissioning();
    }

    return true;
}

// FOR TEST
void ZigbeeAdapter::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    znp->request(static_cast<zstack::Subsystem>(subsystem), command, std::vector<uint8_t>(request.begin(), request.end()));
}

void ZigbeeAdapter::StartCommissioning() {
    /* clear and reset the adapter */
    nvAdapter->deleteNV(zstack::nv::ItemId::NIB);
    ClearAdapter();
    
    /* commission the network as per parameters */
    nvAdapter->updateCommissioningNV();
    LOG("beginning network commissioning");
    /* configure channel */
    // nv 메모리에 channellist write 해서 굳이 안해도 됨.
    // await this.znp.request(Subsystem.APP_CNF, 'bdbSetChannel', {isPrimary: 0x1, channel: Utils.packChannelList(nwkOptions.channelList)});
    // await this.znp.request(Subsystem.APP_CNF, 'bdbSetChannel', {isPrimary: 0x0, channel: 0x0});

    std::future<std::vector<uint8_t>> futureRes = znp->beginSyncRead(zstack::Subsystem::ZDO, "stateChangeInd", 60);
    znp->requestWithReply(zstack::Subsystem::APP_CNF, "bdbStartCommissioning", {0x04});
    try {
         MTResponse response(futureRes.get());
         if(response.getDataInt8("status") == 0x00){
            LOG("network commissioning success");
         }else{
            throw std::runtime_error("network commissioning failed");
         }
    } catch (const std::exception& e) {
        throw std::runtime_error("network commissioning timed out - most likely network with the same panId or extendedPanId already exists nearby");
    }

    /* wait for NIB to settle (takes different amount of time of different platforms */
    LOG("waiting for NIB to settle");
    uint8_t retryCnt = 0;
    while(retryCnt < 10){
        std::this_thread::sleep_for(std::chrono::seconds(3));
        MTResponseNV responseNIB = nvAdapter->readNV(zstack::nv::ItemId::NIB);
        if(responseNIB.isNIBValid()){
            LOG("NIB settled");
            break;
        }
        retryCnt++;
        if(retryCnt == 10){
            throw std::runtime_error("network commissioning failed - timed out waiting for nib to settle");
        }
    }

    /* validate provisioned PAN ID */
    MTResponse responseNwkInfo = znp->requestWithReply(zstack::Subsystem::ZDO, "extNwkInfo", {});
    if(responseNwkInfo.isValid()){
        LOG("panid: %d", responseNwkInfo.getDataUint16("panid"));
        // TODO : 설정된 panid와 백업파일의 panid 체크 로직 추가
    }

    LOG("network commissioned");
    // /* write configuration flag */
    nvAdapter->writeConfigurationFlag();
}

void ZigbeeAdapter::ClearAdapter() {
    LOG("Clearing adapter using startup option 3");
    nvAdapter->writeNV(zstack::nv::ItemId::STARTUP_OPTION, {0x03});
    ResetAdapter();
    nvAdapter->writeNV(zstack::nv::ItemId::STARTUP_OPTION, {0x00});
}

void ZigbeeAdapter::ResetAdapter() {
    LOG("adapter reset requested");
    znp->requestWithReply(zstack::Subsystem::SYS, "resetReq", {static_cast<uint8_t>(zstack::ResetType::SOFT)});
    LOG("adapter reset successful");
}

void ZigbeeAdapter::beginStartup() {
    LOG("beginStartup");
    MTResponse responseDeviceInfo = znp->requestWithReply(zstack::Subsystem::UTIL, "getDeviceInfo", {});
    if(responseDeviceInfo.isValid()){
        LOG("deviceInfo: %d", responseDeviceInfo.getDataUint8("devicestate"));
        if(responseDeviceInfo.getDataUint8("devicestate") != zstack::DeviceStates::ZB_COORD){
            LOG("starting adapter as coordinator");
            std::future<std::vector<uint8_t>> futureRes = znp->beginSyncRead(zstack::Subsystem::ZDO, "stateChangeInd", 60);
            znp->request(zstack::Subsystem::ZDO, "startupFromApp", {100});
            MTResponse responseStartup = futureRes.get();
            LOG("adapter successfully started in coordinator mode. (%d)", responseStartup.getDataUint8("state"));
        }else{
            LOG("adapter is already running in coordinator mode");
        }
    }
}