#include "controller/device/ZigbeeDevice.h"

ZigbeeDevice::ZigbeeDevice(
    zigbee::device::Type type
    , std::string friendlyName
    , std::string ieeeAddr
    , uint16_t networkAddress
    , bool isSupported
    , bool disabled
    , json definition
    , json endpoints
    , bool interviewCompleted
    , bool interviewing
    , std::optional<std::string> dateCode
    , std::optional<std::string> modelId
    , std::optional<std::string> manufacturerName
    , std::optional<std::string> powerSource
)
    : _type(type)
    , _friendlyName(friendlyName)
    , _ieeeAddr(ieeeAddr)
    , _networkAddress(networkAddress)
    , _isSupported(isSupported)
    , _disabled(disabled)
    , _definition(definition)
    , _endpoints(endpoints)
    , _interviewCompleted(interviewCompleted)
    , _interviewing(interviewing)
    , _dateCode(dateCode)
    , _modelId(modelId)
    , _manufacturerName(manufacturerName)
    , _powerSource(powerSource)
{

}

ZigbeeDevice::~ZigbeeDevice() {

}

std::string ZigbeeDevice::getFriendlyName() {
    return _friendlyName;
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

void ZigbeeDevice::setNetworkAddress(uint16_t networkAddress) {
    if(_networkAddress != networkAddress) {
        _networkAddress = networkAddress;
        LOG("Network Address Updated: %d", _networkAddress);
    }
}

void ZigbeeDevice::setDisabled(bool disabled) {
    if(_disabled != disabled) {
        _disabled = disabled;
        LOG("Disabled Updated: %d", _disabled);
    }
}

void ZigbeeDevice::setInterviewCompleted(bool interviewCompleted) {
    if(_interviewCompleted != interviewCompleted) {
        _interviewCompleted = interviewCompleted;
        LOG("Interview Completed Updated: %d", _interviewCompleted);
    }
}

void ZigbeeDevice::setInterviewing(bool interviewing) {
    if(_interviewing != interviewing) {
        _interviewing = interviewing;
        LOG("Interviewing Updated: %d", _interviewing);
    }
}

std::string ZigbeeDevice::toString() {
    std::stringstream ss;
    ss << "ZigbeeDevice {"
       << "\n  type: " << static_cast<int>(_type)
       << "\n  friendlyName: " << _friendlyName
       << "\n  ieeeAddr: " << _ieeeAddr 
       << "\n  networkAddress: " << _networkAddress
       << "\n  isSupported: " << (_isSupported ? "true" : "false")
       << "\n  disabled: " << (_disabled ? "true" : "false")
       << "\n  definition: " << _definition.dump()
       << "\n  endpoints: " << _endpoints.dump()
       << "\n  interviewCompleted: " << (_interviewCompleted ? "true" : "false")
       << "\n  interviewing: " << (_interviewing ? "true" : "false")
       << "\n  dateCode: " << (_dateCode.has_value() ? *_dateCode : "null")
       << "\n  modelId: " << (_modelId.has_value() ? *_modelId : "null")
       << "\n  manufacturerName: " << (_manufacturerName.has_value() ? *_manufacturerName : "null")
       << "\n  powerSource: " << (_powerSource.has_value() ? *_powerSource : "null")
       << "\n}";
    return ss.str();
}