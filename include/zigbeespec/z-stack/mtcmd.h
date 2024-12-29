#ifndef ZSTACK_MTCMD_H
#define ZSTACK_MTCMD_H
#include <cstdint>
#include <string>
#include <vector>
#include <stdexcept>
#include <map>
namespace zstack {
    /*
     * SOF LEN CMD0 CMD1 DATA... FCS 의 데이터로 구성.
     * SOF: Start of Frame, 1byte, 0xFE
     * LEN: Length, 1byte, DATA 길이
     * CMD0: 0-4bit: Type, 5-7bit: Subsystem
     * CMD1: Command ID
     * DATA: Command Data
     * FCS: Frame Check Sequence, 1byte, XOR of LEN, CMD0, CMD1, DATA
    */
    const uint8_t SOF = 0xFE;

    enum Type : uint8_t {
        POLL = 0x00,
        SREQ = 0x20,
        AREQ = 0x40,
        SRSP = 0x60,
    };

    enum Subsystem : uint8_t {
        SYS = 0x01,
        MAC = 0x02,
        NWK = 0x03,
        AF = 0x04,
        ZDO = 0x05,
        SAPI = 0x06,
        UTIL = 0x07,
        DEBUG = 0x08,
        APP = 0x09,
        APP_CNF = 0x0F,
        GREEN_POWER = 0x15,
        MAX_SUBSYSTEMS,
    };
    
    enum ParameterType {
        UINT8 = 0,
        UINT16 = 1,
        UINT32 = 2,
        IEEEADDR = 3,

        BUFFER = 4,
        BUFFER8 = 5,
        BUFFER16 = 6,
        BUFFER17 = 7,
        BUFFER18 = 8,
        BUFFER32 = 9,
        BUFFER42 = 10,
        BUFFER100 = 11,

        LIST_UINT8 = 12,
        LIST_UINT16 = 13,
        LIST_NETWORK = 14,

        /* NEIGHBOR_LQI
         * ExtendedPanID    8 bytes Extended PAN ID of the neighbor device
         * ExtendedAddress  8 bytes Network extended address
         * NetworkAddress   2 bytes Device short address
         * DeviceType/RxOnWhenIdle/Relationship 1 byte DeviceType: bits 1-0/RxOnWhenIdle: bits 3-2/Relationship: bits 6-4
         * PermitJoining    1 byte PermitJoining: bits 1-0
         * Depth            1 byte
         * LQI              1 byte
        */ 
        LIST_NEIGHBOR_LQI = 15, 

        /* ROUTING_TABLE
         * Destination Address  2 bytes Device short address
         * Status               1 byte Route status: bits 2-0
                                    0x00 Active
                                    0x01 Discovery Underway
                                    0x02 Discovery Failed
                                    0x03 Inactive
                                    0x04 – 0x07 Reserved
         * Next Hop             2 bytes
        */ 
        LIST_ROUTING_TABLE = 16,

        /* BIND_TABLE
         * SrcAddr      8 bytes Binding Entry’s source IEEE address
         * SrcEndpoint  1 byte Binding Entry’s source endpoint
         * ClusterId    1 byte Message Id in binding table
         * DstAddrMode  1 byte Address mode for binding entry’s destination address
         * DstAddr      8 bytes Binding Entry’s destination IEEE address
         * DstEndpoint  1 byte Binding Entry’s destination endpoint. For V1.1, this field is only present when the DestAddrMode is 64-bits extended address.
        */ 
        LIST_BIND_TABLE = 17,


        INT8 = 18,

        VECTOR_REVERSE = 19,

    };

    struct mtData {
        std::string name;
        ParameterType type;

        uint8_t size() const {
            switch(type) {
            case ParameterType::UINT8:
            case ParameterType::INT8:
                return 1;
            case ParameterType::UINT16:
                return 2;
            case ParameterType::UINT32:
                return 4;
            case ParameterType::IEEEADDR:
                return 8;
            case ParameterType::BUFFER8:
                return 8;
            case ParameterType::BUFFER16:
                return 16;
            case ParameterType::BUFFER17:
                return 17;
            case ParameterType::BUFFER18:
                return 18;
            case ParameterType::BUFFER32:
                return 32;
            case ParameterType::BUFFER42:
                return 42;
            case ParameterType::BUFFER100:
                return 100;
            case ParameterType::BUFFER:
            case ParameterType::LIST_UINT8:
            case ParameterType::LIST_UINT16:
            case ParameterType::LIST_NETWORK:
                return 0;
            default:
                throw std::invalid_argument("ERROR: Invalid parameter name: " + name);
        }
        }
    };

    struct mtCmd {
        std::string name;
        uint8_t id;
        Type type;
        std::vector<mtData> request;
        std::vector<mtData> response;
    };
    
    const std::vector<mtCmd> MT_SYS_Commands = {
        {
            "resetReq",
            0,
            Type::AREQ,
            {{"type", ParameterType::UINT8}},
        },
        {
            "ping",
            1,
            Type::SREQ,
            {},
            {{"capabilities", ParameterType::UINT16}},
        },
        {
            "version",
            2,
            Type::SREQ,
            {},
            {
                {"transportrev", ParameterType::UINT8},
                {"product", ParameterType::UINT8},
                {"majorrel", ParameterType::UINT8},
                {"minorrel", ParameterType::UINT8},
                {"maintrel", ParameterType::UINT8},
                {"revision", ParameterType::UINT32},
            },
        },
        {
            "setExtAddr",
            3,
            Type::SREQ,
            {{"extaddress", ParameterType::IEEEADDR}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "getExtAddr",
            4,
            Type::SREQ,
            {},
            {{"extaddress", ParameterType::IEEEADDR}},
        },
        {
            "ramRead",
            5,
            Type::SREQ,
            {
                {"address", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
            },
            {
                {"status", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
        },
        {
            "ramWrite",
            6,
            Type::SREQ,
            {
                {"address", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "osalNvItemInit",
            7,
            Type::SREQ,
            {
                {"id", ParameterType::UINT16},
                {"len", ParameterType::UINT16},
                {"initlen", ParameterType::UINT8},
                {"initvalue", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "osalNvRead",
            8,
            Type::SREQ,
            {
                {"id", ParameterType::UINT16},
                {"offset", ParameterType::UINT8},
            },
            {
                {"status", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
        },
        {
            "osalNvWrite",
            9,
            Type::SREQ,
            {
                {"id", ParameterType::UINT16},
                {"offset", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "osalStartTimer",
            10,
            Type::SREQ,
            {
                {"id", ParameterType::UINT8},
                {"timeout", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "osalStopTimer",
            11,
            Type::SREQ,
            {{"id", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "random",
            12,
            Type::SREQ,
            {},
            {{"value", ParameterType::UINT16}},
        },
        {
            "adcRead",
            13,
            Type::SREQ,
            {
                {"channel", ParameterType::UINT8},
                {"resolution", ParameterType::UINT8},
            },
            {{"value", ParameterType::UINT16}},
        },
        {
            "gpio",
            14,
            Type::SREQ,
            {
                {"operation", ParameterType::UINT8},
                {"value", ParameterType::UINT8},
            },
            {{"value", ParameterType::UINT8}},
        },
        {
            "stackTune",
            15,
            Type::SREQ,
            {
                {"operation", ParameterType::UINT8},
                {"value", ParameterType::INT8},
            },
            {{"value", ParameterType::UINT8}},
        },
        {
            "setTime",
            16,
            Type::SREQ,
            {
                {"utc", ParameterType::UINT32},
                {"hour", ParameterType::UINT8},
                {"minute", ParameterType::UINT8},
                {"second", ParameterType::UINT8},
                {"month", ParameterType::UINT8},
                {"day", ParameterType::UINT8},
                {"year", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "getTime",
            17,
            Type::SREQ,
            {},
            {
                {"utc", ParameterType::UINT32},
                {"hour", ParameterType::UINT8},
                {"minute", ParameterType::UINT8},
                {"second", ParameterType::UINT8},
                {"month", ParameterType::UINT8},
                {"day", ParameterType::UINT8},
                {"year", ParameterType::UINT16},
            },
        },
        {
            "osalNvDelete",
            18,
            Type::SREQ,
            {
                {"id", ParameterType::UINT16},
                {"len", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "osalNvLength",
            19,
            Type::SREQ,
            {{"id", ParameterType::UINT16}},
            {{"length", ParameterType::UINT16}},
        },
        {
            "setTxPower",
            20,
            Type::SREQ,
            {{"level", ParameterType::UINT8}},
            {{"txpower", ParameterType::UINT8}},
        },
        {
            "jammerParameters",
            21,
            Type::SREQ,
            {
                {"jmrcntievents", ParameterType::UINT16},
                {"jmrhinoiselvl", ParameterType::UINT8},
                {"jmrdetectperiod", ParameterType::UINT32},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "snifferParameters",
            22,
            Type::SREQ,
            {{"param", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "zdiagsInitStats",
            23,
            Type::SREQ,
            {},
            {{"status", ParameterType::UINT8}},
        },
        {
            "zdiagsClearStats",
            24,
            Type::SREQ,
            {{"clearnv", ParameterType::UINT8}},
            {{"sysclock", ParameterType::UINT32}},
        },
        {
            "zdiagsGetStats",
            25,
            Type::SREQ,
            {{"attributeid", ParameterType::UINT16}},
            {{"attributevalue", ParameterType::UINT32}},
        },
        {
            "zdiagsRestoreStatsNv",
            26,
            Type::SREQ,
            {},
            {{"status", ParameterType::UINT8}},
        },
        {
            "zdiagsSaveStatsToNv",
            27,
            Type::SREQ,
            {},
            {{"sysclock", ParameterType::UINT32}},
        },
        {
            "osalNvReadExt",
            28,
            Type::SREQ,
            {
                {"id", ParameterType::UINT16},
                {"offset", ParameterType::UINT16},
            },
            {
                {"status", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
        },
        {
            "osalNvWriteExt",
            29,
            Type::SREQ,
            {
                {"id", ParameterType::UINT16},
                {"offset", ParameterType::UINT16},
                {"len", ParameterType::UINT16},
                {"value", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nvCreate",
            48,
            Type::SREQ,
            {
                {"sysid", ParameterType::UINT8},
                {"itemid", ParameterType::UINT16},
                {"subid", ParameterType::UINT16},
                {"len", ParameterType::UINT32},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nvDelete",
            49,
            Type::SREQ,
            {
                {"sysid", ParameterType::UINT8},
                {"itemid", ParameterType::UINT16},
                {"subid", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nvLength",
            50,
            Type::SREQ,
            {
                {"sysid", ParameterType::UINT8},
                {"itemid", ParameterType::UINT16},
                {"subid", ParameterType::UINT16},
            },
            {{"len", ParameterType::UINT8}},
        },
        {
            "nvRead",
            51,
            Type::SREQ,
            {
                {"sysid", ParameterType::UINT8},
                {"itemid", ParameterType::UINT16},
                {"subid", ParameterType::UINT16},
                {"offset", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
            },
            {
                {"status", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
        },
        {
            "nvWrite",
            52,
            Type::SREQ,
            {
                {"sysid", ParameterType::UINT8},
                {"itemid", ParameterType::UINT16},
                {"subid", ParameterType::UINT16},
                {"offset", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nvUpdate",
            53,
            Type::SREQ,
            {
                {"sysid", ParameterType::UINT8},
                {"itemid", ParameterType::UINT16},
                {"subid", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nvCompact",
            54,
            Type::SREQ,
            {{"threshold", ParameterType::UINT16}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "resetInd",
            128,
            Type::AREQ,
            {
                {"reason", ParameterType::UINT8},
                {"transportrev", ParameterType::UINT8},
                {"productid", ParameterType::UINT8},
                {"majorrel", ParameterType::UINT8},
                {"minorrel", ParameterType::UINT8},
                {"hwrev", ParameterType::UINT8},
            },
        },
        {
            "osalTimerExpired",
            129,
            Type::AREQ,
            {{"id", ParameterType::UINT8}},
        },
        {
            "jammerInd",
            130,
            Type::AREQ,
            {{"jammerind", ParameterType::UINT8}},
        },
    };
    const std::vector<mtCmd> MT_MAC_Commands = {
        {
            "resetReq",
            1,
            Type::SREQ,
            {{"setdefault", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "init",
            2,
            Type::SREQ,
            {},
            {{"status", ParameterType::UINT8}},
        },
        {
            "startReq",
            3,
            Type::SREQ,
            {
                {"starttime", ParameterType::UINT32},
                {"panid", ParameterType::UINT16},
                {"logicalchannel", ParameterType::UINT8},
                {"channelpage", ParameterType::UINT8},
                {"beaconorder", ParameterType::UINT8},
                {"superframeorder", ParameterType::UINT8},
                {"pancoordinator", ParameterType::UINT8},
                {"batterylifeext", ParameterType::UINT8},
                {"coordrealignment", ParameterType::UINT8},
                {"realignkeysource", ParameterType::BUFFER8},
                {"realignsecuritylevel", ParameterType::UINT8},
                {"realignkeyidmode", ParameterType::UINT8},
                {"realignkeyindex", ParameterType::UINT8},
                {"beaconkeysource", ParameterType::BUFFER8},
                {"beaconsecuritylevel", ParameterType::UINT8},
                {"beaconkeyidmode", ParameterType::UINT8},
                {"beaconkeyindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "syncReq",
            4,
            Type::SREQ,
            {
                {"logicalchannel", ParameterType::UINT8},
                {"channelpage", ParameterType::UINT8},
                {"trackbeacon", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "dataReq",
            5,
            Type::SREQ,
            {
                {"destaddressmode", ParameterType::UINT8},
                {"destaddress", ParameterType::IEEEADDR},
                {"destpanid", ParameterType::UINT16},
                {"srcaddressmode", ParameterType::UINT8},
                {"handle", ParameterType::UINT8},
                {"txoption", ParameterType::UINT8},
                {"logicalchannel", ParameterType::UINT8},
                {"power", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
                {"msdulength", ParameterType::UINT8},
                {"msdu", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "associateReq",
            6,
            Type::SREQ,
            {
                {"logicalchannel", ParameterType::UINT8},
                {"channelpage", ParameterType::UINT8},
                {"coordaddressmode", ParameterType::UINT8},
                {"coordaddress", ParameterType::IEEEADDR},
                {"coordpanid", ParameterType::UINT16},
                {"capabilityinformation", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "disassociateReq",
            7,
            Type::SREQ,
            {
                {"deviceaddressmode", ParameterType::UINT8},
                {"deviceaddress", ParameterType::IEEEADDR},
                {"devicepanid", ParameterType::UINT16},
                {"disassociatereason", ParameterType::UINT8},
                {"txindirect", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "getReq",
            8,
            Type::SREQ,
            {{"attribute", ParameterType::UINT8}},
            {
                {"status", ParameterType::UINT8},
                {"data", ParameterType::BUFFER16},
            },
        },
        {
            "setReq",
            9,
            Type::SREQ,
            {
                {"attribute", ParameterType::UINT8},
                {"attributevalue", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "scanReq",
            12,
            Type::SREQ,
            {
                {"scanchannels", ParameterType::UINT32},
                {"scantype", ParameterType::UINT8},
                {"scanduration", ParameterType::UINT8},
                {"channelpage", ParameterType::UINT8},
                {"maxresults", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "pollReq",
            13,
            Type::SREQ,
            {
                {"coordaddressmode", ParameterType::UINT8},
                {"coordaddress", ParameterType::IEEEADDR},
                {"coordpanid", ParameterType::UINT16},
                {"keysource", ParameterType::BUFFER},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "purgeReq",
            14,
            Type::SREQ,
            {{"msduhandle", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "setRxGainReq",
            15,
            Type::SREQ,
            {{"mode", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "securityGetReq",
            48,
            Type::SREQ,
            {
                {"attribute", ParameterType::UINT8},
                {"index1", ParameterType::UINT8},
                {"index2", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "securitySetReq",
            49,
            Type::SREQ,
            {
                {"attribute", ParameterType::UINT8},
                {"attributevalue", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "associateRsp",
            80,
            Type::SREQ,
            {
                {"extaddr", ParameterType::IEEEADDR},
                {"assocshortaddress", ParameterType::UINT16},
                {"assocstatus", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "orphanRsp",
            81,
            Type::SREQ,
            {
                {"extaddr", ParameterType::IEEEADDR},
                {"assocshortaddress", ParameterType::UINT16},
                {"associatedmember", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "syncLossInd",
            128,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"panid", ParameterType::UINT16},
                {"logicalchannel", ParameterType::UINT8},
                {"channelpage", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
        },
        {
            "associateInd",
            129,
            Type::AREQ,
            {
                {"deviceextendedaddress", ParameterType::IEEEADDR},
                {"capabilities", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
        },
        {
            "associateCnf",
            130,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"deviceshortaddress", ParameterType::UINT16},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
        },
        {
            "beaconNotifyInd",
            131,
            Type::AREQ,
            {
                {"bsn", ParameterType::UINT8},
                {"timestamp", ParameterType::UINT32},
                {"coordinatoraddressmode", ParameterType::UINT8},
                {"coordinatorextendedaddress", ParameterType::IEEEADDR},
                {"panid", ParameterType::UINT16},
                {"superframespec", ParameterType::UINT16},
                {"logicalchannel", ParameterType::UINT8},
                {"gtspermit", ParameterType::UINT8},
                {"linkquality", ParameterType::UINT8},
                {"securityfailure", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
                {"pendingaddrspec", ParameterType::UINT8},
                {"addresslist", ParameterType::BUFFER32},
                {"sdulength", ParameterType::UINT8},
                {"nsdu", ParameterType::BUFFER},
            },
        },
        {
            "dataCnf",
            132,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"handle", ParameterType::UINT8},
                {"timestamp", ParameterType::UINT32},
                {"timestamp2", ParameterType::UINT16},
            },
        },
        {
            "dataInd",
            133,
            Type::AREQ,
            {
                {"srcaddrmode", ParameterType::UINT8},
                {"srcaddr", ParameterType::IEEEADDR},
                {"dstaddrmode", ParameterType::UINT8},
                {"dstaddr", ParameterType::IEEEADDR},
                {"timestamp", ParameterType::UINT32},
                {"timestamp2", ParameterType::UINT16},
                {"srcpanid", ParameterType::UINT16},
                {"dstpanid", ParameterType::UINT16},
                {"linkquality", ParameterType::UINT8},
                {"correlation", ParameterType::UINT8},
                {"rssi", ParameterType::UINT8},
                {"dsn", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
                {"length", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
        },
        {
            "disassociateInd",
            134,
            Type::AREQ,
            {
                {"extendedaddress", ParameterType::IEEEADDR},
                {"disassociatereason", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
        },
        {
            "disassociateCnf",
            135,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"deviceaddrmode", ParameterType::UINT8},
                {"deviceaddr", ParameterType::IEEEADDR},
                {"devicepanid", ParameterType::UINT16},
            },
        },
        {
            "orphanInd",
            138,
            Type::AREQ,
            {
                {"extendedaddr", ParameterType::IEEEADDR},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
        },
        {
            "pollCnf",
            139,
            Type::AREQ,
            {{"status", ParameterType::UINT8}},
        },
        {
            "scanCnf",
            140,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"ed", ParameterType::UINT8},
                {"scantype", ParameterType::UINT8},
                {"channelpage", ParameterType::UINT8},
                {"unscannedchannellist", ParameterType::UINT32},
                {"resultlistcount", ParameterType::UINT8},
                {"resultlistmaxlength", ParameterType::UINT8},
                {"resultlist", ParameterType::BUFFER},
            },
        },
        {
            "commStatusInd",
            141,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"srcaddrmode", ParameterType::UINT8},
                {"srcaddr", ParameterType::IEEEADDR},
                {"dstaddrmode", ParameterType::UINT8},
                {"dstaddr", ParameterType::IEEEADDR},
                {"devicepanid", ParameterType::UINT16},
                {"reason", ParameterType::UINT8},
                {"keysource", ParameterType::BUFFER8},
                {"securitylevel", ParameterType::UINT8},
                {"keyidmode", ParameterType::UINT8},
                {"keyindex", ParameterType::UINT8},
            },
        },
        {
            "startCnf",
            142,
            Type::AREQ,
            {{"status", ParameterType::UINT8}},
        },
        {
            "rxEnableCnf",
            143,
            Type::AREQ,
            {{"status", ParameterType::UINT8}},
        },
        {
            "purgeCnf",
            144,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"handle", ParameterType::UINT8},
            },
        },
    };
    const std::vector<mtCmd> MT_AF_Commands = {
        {
            "register",
            0,
            Type::SREQ,
            {
                {"endpoint", ParameterType::UINT8},
                {"appprofid", ParameterType::UINT16},
                {"appdeviceid", ParameterType::UINT16},
                {"appdevver", ParameterType::UINT8},
                {"latencyreq", ParameterType::UINT8},
                {"appnuminclusters", ParameterType::UINT8},
                {"appinclusterlist", ParameterType::LIST_UINT16},
                {"appnumoutclusters", ParameterType::UINT8},
                {"appoutclusterlist", ParameterType::LIST_UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "dataRequest",
            1,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"destendpoint", ParameterType::UINT8},
                {"srcendpoint", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"transid", ParameterType::UINT8},
                {"options", ParameterType::UINT8},
                {"radius", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "dataRequestExt",
            2,
            Type::SREQ,
            {
                {"dstaddrmode", ParameterType::UINT8},
                {"dstaddr", ParameterType::IEEEADDR},
                {"destendpoint", ParameterType::UINT8},
                {"dstpanid", ParameterType::UINT16},
                {"srcendpoint", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"transid", ParameterType::UINT8},
                {"options", ParameterType::UINT8},
                {"radius", ParameterType::UINT8},
                {"len", ParameterType::UINT16},
                {"data", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "dataRequestSrcRtg",
            3,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"destendpoint", ParameterType::UINT8},
                {"srcendpoint", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"transid", ParameterType::UINT8},
                {"options", ParameterType::UINT8},
                {"radius", ParameterType::UINT8},
                {"relaycount", ParameterType::UINT8},
                {"relaylist", ParameterType::LIST_UINT16},
                {"len", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "delete",
            4,
            Type::SREQ,
            {{"endpoint", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "interPanCtl",
            16,
            Type::SREQ,
            {
                {"cmd", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "dataStore",
            17,
            Type::SREQ,
            {
                {"index", ParameterType::UINT16},
                {"length", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "dataRetrieve",
            18,
            Type::SREQ,
            {
                {"timestamp", ParameterType::UINT32},
                {"index", ParameterType::UINT16},
                {"length", ParameterType::UINT8},
            },
            {
                {"status", ParameterType::UINT8},
                {"length", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
        },
        {
            "apsfConfigSet",
            19,
            Type::SREQ,
            {
                {"endpoint", ParameterType::UINT8},
                {"framedelay", ParameterType::UINT8},
                {"windowsize", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "apsfConfigGet",
            20,
            Type::SREQ,
            {{"endpoint", ParameterType::UINT8}},
            {
                {"framedelay", ParameterType::UINT8},
                {"windowsize", ParameterType::UINT8},
                {"nomean", ParameterType::UINT8},
            },
        },
        {
            "dataConfirm",
            128,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"endpoint", ParameterType::UINT8},
                {"transid", ParameterType::UINT8},
            },
        },
        {
            "incomingMsg",
            129,
            Type::AREQ,
            {
                {"groupid", ParameterType::UINT16},
                {"clusterid", ParameterType::UINT16},
                {"srcaddr", ParameterType::UINT16},
                {"srcendpoint", ParameterType::UINT8},
                {"dstendpoint", ParameterType::UINT8},
                {"wasbroadcast", ParameterType::UINT8},
                {"linkquality", ParameterType::UINT8},
                {"securityuse", ParameterType::UINT8},
                {"timestamp", ParameterType::UINT32},
                {"transseqnumber", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"data", ParameterType::BUFFER},
            },
        },
        {
            "incomingMsgExt",
            130,
            Type::AREQ,
            {
                {"groupid", ParameterType::UINT16},
                {"clusterid", ParameterType::UINT16},
                {"srcaddrmode", ParameterType::UINT8},
                {"srcaddr", ParameterType::IEEEADDR},
                {"srcendpoint", ParameterType::UINT8},
                {"srcpanid", ParameterType::UINT16},
                {"dstendpoint", ParameterType::UINT8},
                {"wasbroadcast", ParameterType::UINT8},
                {"linkquality", ParameterType::UINT8},
                {"securityuse", ParameterType::UINT8},
                {"timestamp", ParameterType::UINT32},
                {"transseqnumber", ParameterType::UINT8},
                {"len", ParameterType::UINT16},
                {"data", ParameterType::BUFFER},
            },
        },
        {
            "reflectError",
            131,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"endpoint", ParameterType::UINT8},
                {"transid", ParameterType::UINT8},
                {"dstaddrmode", ParameterType::UINT8},
                {"dstaddr", ParameterType::UINT16},
            },
        },
    };
    
    const std::vector<mtCmd> MT_ZDO_Commands = {
        {
            "nwkAddrReq",
            0,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.NETWORK_ADDRESS_REQUEST,
            {
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"reqtype", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            /**
             * @see ClusterId.IEEE_ADDRESS_REQUEST (herdsman)
             * Can be sent to target, or to another node that will send to target.
             * @param target NWK address for the request
             * @param reportKids True to request that the target list their children in the response. [request type = 0x01]
             * @param childStartIndex The index of the first child to list in the response. Ignored if reportKids is false.
             */
            "ieeeAddrReq",
            1,
            Type::SREQ,
            {
                {"shortaddr", ParameterType::UINT16},
                {"reqtype", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nodeDescReq",
            2,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.NODE_DESCRIPTOR_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "powerDescReq",
            3,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.POWER_DESCRIPTOR_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "simpleDescReq",
            4,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.SIMPLE_DESCRIPTOR_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
                {"endpoint", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "activeEpReq",
            5,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.ACTIVE_ENDPOINTS_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "matchDescReq",
            6,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.MATCH_DESCRIPTORS_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
                {"profileid", ParameterType::UINT16},
                {"numinclusters", ParameterType::UINT8},
                {"inclusterlist", ParameterType::LIST_UINT16},
                {"numoutclusters", ParameterType::UINT8},
                {"outclusterlist", ParameterType::LIST_UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "complexDescReq",
            7,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "userDescReq",
            8,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "endDeviceAnnce",
            10,
            Type::SREQ,
            {
                {"nwkaddr", ParameterType::UINT16},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"capability", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "userDescSet",
            11,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"nwkaddrofinterest", ParameterType::UINT16},
                {"descriptor_len", ParameterType::UINT8},
                {"userdescriptor", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "serverDiscReq",
            12,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.SYSTEM_SERVER_DISCOVERY_REQUEST,
            {{"servermask", ParameterType::UINT16}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "endDeviceBindReq",
            32,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"localcoord", ParameterType::UINT16},
                {"localieee", ParameterType::IEEEADDR},
                {"endpoint", ParameterType::UINT8},
                {"profileid", ParameterType::UINT16},
                {"numinclusters", ParameterType::UINT8},
                {"inclusterlist", ParameterType::LIST_UINT16},
                {"numoutclusters", ParameterType::UINT8},
                {"outclusterlist", ParameterType::LIST_UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "bindReq",
            33,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.BIND_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"srcaddr", ParameterType::IEEEADDR},
                {"srcendpoint", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"dstaddrmode", ParameterType::UINT8},
                {"dstaddress", ParameterType::IEEEADDR},
                {"dstendpoint", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "unbindReq",
            34,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.UNBIND_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"srcaddr", ParameterType::IEEEADDR},
                {"srcendpoint", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"dstaddrmode", ParameterType::UINT8},
                {"dstaddress", ParameterType::IEEEADDR},
                {"dstendpoint", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "setLinkKey",
            35,
            Type::SREQ,
            {
                {"shortaddr", ParameterType::UINT16},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"linkkey", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "removeLinkKey",
            36,
            Type::SREQ,
            {{"ieeeaddr", ParameterType::IEEEADDR}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "getLinkKey",
            37,
            Type::SREQ,
            {{"ieeeaddr", ParameterType::IEEEADDR}},
            {
                {"status", ParameterType::UINT8},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"linkkeydata", ParameterType::BUFFER16},
            },
        },
        {
            "nwkDiscoveryReq",
            38,
            Type::SREQ,
            {
                {"scanchannels", ParameterType::UINT32},
                {"scanduration", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "joinReq",
            39,
            Type::SREQ,
            {
                {"logicalchannel", ParameterType::UINT8},
                {"panid", ParameterType::UINT16},
                {"extendedpanid", ParameterType::IEEEADDR},
                {"chosenparent", ParameterType::UINT16},
                {"parentdepth", ParameterType::UINT8},
                {"stackprofile", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtNwkDiscReq",
            48,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"scanchannels", ParameterType::UINT32},
                {"scanduration", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtLqiReq",
            49,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.LQI_TABLE_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"startindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtRtgReq",
            50,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.ROUTING_TABLE_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"startindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtBindReq",
            51,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.BINDING_TABLE_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"startindex", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtLeaveReq",
            52,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.LEAVE_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"deviceaddress", ParameterType::IEEEADDR},
                {"removechildrenRejoin", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtDirectJoinReq",
            53,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"deviceaddr", ParameterType::IEEEADDR},
                {"capinfo", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtPermitJoinReq",
            54,
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.PERMIT_JOINING_REQUEST,
            {
                {"addrmode", ParameterType::UINT8},
                {"dstaddr", ParameterType::UINT16},
                {"duration", ParameterType::UINT8},
                {"tcsignificance", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "mgmtNwkUpdateReq",
            55, // TODO: 0x0038 => 56??
            Type::SREQ,
            // zdoClusterId: ZdoClusterId.NWK_UPDATE_REQUEST,
            {
                {"dstaddr", ParameterType::UINT16},
                {"dstaddrmode", ParameterType::UINT8},
                {"channelmask", ParameterType::UINT32},
                {"scanduration", ParameterType::UINT8},
                // TODO: below two have various combinations of present/not present depending on scanduration
                {"scancount", ParameterType::UINT8},
                {"nwkmanageraddr", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "msgCbRegister",
            62,
            Type::SREQ,
            {{"clusterid", ParameterType::UINT16}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "msgCbRemove",
            63,
            Type::SREQ,
            {{"clusterid", ParameterType::UINT16}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "startupFromApp",
            64,
            Type::SREQ,
            {{"startdelay", ParameterType::UINT16}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "autoFindDestination",
            65,
            Type::AREQ,
            {{"endpoint", ParameterType::UINT8}},
        },
        {
            "endDeviceTimeoutReq",
            13,
            Type::SREQ,
            {
                {"parentaddr", ParameterType::UINT16},
                {"reqrimeout", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "sendData",
            40,
            Type::SREQ,
            {
                {"shortaddr", ParameterType::UINT16},
                {"transseq", ParameterType::UINT8},
                {"cmd", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
                {"buf", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "nwkAddrOfInterestReq",
            41,
            Type::SREQ,
            {
                {"shortaddr", ParameterType::UINT16},
                {"nwkaddr", ParameterType::UINT16},
                {"cmd", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "secAddLinkKey",
            66,
            Type::SREQ,
            {
                {"shortaddr", ParameterType::UINT16},
                {"extaddr", ParameterType::IEEEADDR},
                {"linkkey", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "secEntryLookupExt",
            67,
            Type::SREQ,
            {{"extaddr", ParameterType::IEEEADDR}},
            {
                {"status", ParameterType::UINT8},
                {"ami", ParameterType::UINT16},
                {"keynvid", ParameterType::UINT16},
                {"authenticateoption", ParameterType::UINT8},
            },
        },
        {
            "secDeviceRemove",
            68,
            Type::SREQ,
            {{"extaddr", ParameterType::IEEEADDR}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "extRouteDisc",
            69,
            Type::SREQ,
            {
                {"dstAddr", ParameterType::UINT16},
                {"options", ParameterType::UINT8},
                {"radius", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extRouteCheck",
            70,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"rtstatus", ParameterType::UINT8},
                {"options", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extRemoveGroup",
            71,
            Type::SREQ,
            {
                {"endpoint", ParameterType::UINT8},
                {"groupid", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extRemoveAllGroup",
            72,
            Type::SREQ,
            {{"endpoint", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "extFindAllGroupsEndpoint",
            73,
            Type::SREQ,
            {{"endpoint", ParameterType::UINT8}},
            {
                {"groups", ParameterType::UINT8},
                {"grouplist", ParameterType::LIST_UINT16},
            },
        },
        {
            "extFindGroup",
            74,
            Type::SREQ,
            {
                {"endpoint", ParameterType::UINT8},
                {"groupid", ParameterType::UINT16},
            },
            {
                {"status", ParameterType::UINT8},
                {"groupid", ParameterType::UINT16},
                {"namelen", ParameterType::UINT8},
                {"groupname", ParameterType::BUFFER},
            },
        },
        {
            "extAddGroup",
            75,
            Type::SREQ,
            {
                {"endpoint", ParameterType::UINT8},
                {"groupid", ParameterType::UINT16},
                {"namelen", ParameterType::UINT8},
                {"groupname", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extCountAllGroups",
            76,
            Type::SREQ,
            {},
            {{"status", ParameterType::UINT8}},
        },
        {
            "extRxIdle",
            77,
            Type::SREQ,
            {
                {"setflag", ParameterType::UINT8},
                {"setvalue", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extUpdateNwkKey",
            78,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"keyseqnum", ParameterType::UINT8},
                {"key", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extSwitchNwkKey",
            79,
            Type::SREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"keyseqnum", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "extNwkInfo",
            80,
            Type::SREQ,
            {},
            {
                {"shortaddr", ParameterType::UINT16},
                {"devstate", ParameterType::UINT8},
                {"panid", ParameterType::UINT16},
                {"parentaddr", ParameterType::UINT16},
                {"extendedpanid", ParameterType::IEEEADDR},
                {"parentextaddr", ParameterType::IEEEADDR},
                {"channel", ParameterType::UINT8},
            },
        },
        {
            "extSecApsRemoveReq",
            81,
            Type::SREQ,
            {
                {"parentaddr", ParameterType::UINT16},
                {"nwkaddr", ParameterType::UINT16},
                {"extaddr", ParameterType::IEEEADDR},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "forceConcentratorChange",
            82,
            Type::SREQ,
            {},
            {},
        },
        {
            "extSetParams",
            83,
            Type::SREQ,
            {{"usemulticast", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },

        // Callback.
        {
            "nwkAddrRsp",
            128,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.NETWORK_ADDRESS_RESPONSE,
            {
                {"status", ParameterType::UINT8},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"nwkaddr", ParameterType::UINT16},
                {"startindex", ParameterType::UINT8},
                {"numassocdev", ParameterType::UINT8},
                {"assocdevlist", ParameterType::BUFFER},// {"assocdevlist", ParameterType::LIST_ASSOC_DEV},
            },
        },
        {
            "ieeeAddrRsp",
            129,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.IEEE_ADDRESS_RESPONSE,
            {
                {"status", ParameterType::UINT8},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"nwkaddr", ParameterType::UINT16},
                {"startindex", ParameterType::UINT8},
                {"numassocdev", ParameterType::UINT8},
                {"assocdevlist", ParameterType::BUFFER},// {"assocdevlist", ParameterType::LIST_ASSOC_DEV},
            },
        },
        {
            "nodeDescRsp",
            130,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.NODE_DESCRIPTOR_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"logicaltype_cmplxdescavai_userdescavai", ParameterType::UINT8},
                {"apsflags_freqband", ParameterType::UINT8},
                {"maccapflags", ParameterType::UINT8},
                {"manufacturercode", ParameterType::UINT16},
                {"maxbuffersize", ParameterType::UINT8},
                {"maxintransfersize", ParameterType::UINT16},
                {"servermask", ParameterType::UINT16},
                {"maxouttransfersize", ParameterType::UINT16},
                {"descriptorcap", ParameterType::UINT8},
            },
        },
        {
            "powerDescRsp",
            131,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.POWER_DESCRIPTOR_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"currentpowermode_avaipowersrc", ParameterType::UINT8},
                {"currentpowersrc_currentpowersrclevel", ParameterType::UINT8},
            },
        },
        {
            "simpleDescRsp",
            132,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.SIMPLE_DESCRIPTOR_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"len", ParameterType::UINT8},
                {"endpoint", ParameterType::UINT8},
                {"profileid", ParameterType::UINT16},
                {"deviceid", ParameterType::UINT16},
                {"deviceversion", ParameterType::UINT8},
                {"numinclusters", ParameterType::UINT8},
                {"inclusterlist", ParameterType::LIST_UINT16},
                {"numoutclusters", ParameterType::UINT8},
                {"outclusterlist", ParameterType::LIST_UINT16},
            },
        },
        {
            "activeEpRsp",
            133,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.ACTIVE_ENDPOINTS_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"activeepcount", ParameterType::UINT8},
                {"activeeplist", ParameterType::LIST_UINT8},
            },
        },
        {
            "matchDescRsp",
            134,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.MATCH_DESCRIPTORS_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"matchlength", ParameterType::UINT8},
                {"matchlist", ParameterType::BUFFER},
            },
        },
        {
            "complexDescRsp",
            135,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"complexlength", ParameterType::UINT8},
                {"complexdesclist", ParameterType::BUFFER},
            },
        },
        {
            "userDescRsp",
            136,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
                {"userlength", ParameterType::UINT8},
                {"userdescriptor", ParameterType::BUFFER},
            },
        },
        {
            "userDescConf",
            137,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"nwkaddr", ParameterType::UINT16},
            },
        },
        {
            "serverDiscRsp",
            138,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.SYSTEM_SERVER_DISCOVERY_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"servermask", ParameterType::UINT16},
            },
        },
        {
            // https://github.com/Koenkk/zigbee2mqtt/issues/3363
            "unknown",
            159,
            Type::AREQ,
            {},
        },
        {
            "endDeviceBindRsp",
            160,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "bindRsp",
            161,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.BIND_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "unbindRsp",
            162,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.UNBIND_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "mgmtNwkDiscRsp",
            176,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"networkcount", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
                {"networklistcount", ParameterType::UINT8},
                {"networklist", ParameterType::LIST_NETWORK},
            },
        },
        {
            "mgmtLqiRsp",
            177,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.LQI_TABLE_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"neighbortableentries", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
                {"neighborlqilistcount", ParameterType::UINT8},
                {"neighborlqilist", ParameterType::LIST_NEIGHBOR_LQI},
            },
        },
        {
            "mgmtRtgRsp",
            178,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.ROUTING_TABLE_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"routingtableentries", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
                {"routingtablelistcount", ParameterType::UINT8},
                {"routingtablelist", ParameterType::LIST_ROUTING_TABLE},
            },
        },
        {
            "mgmtBindRsp",
            179,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.BINDING_TABLE_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"bindingtableentries", ParameterType::UINT8},
                {"startindex", ParameterType::UINT8},
                {"bindingtablelistcount", ParameterType::UINT8},
                {"bindingtablelist", ParameterType::LIST_BIND_TABLE},
            },
        },
        {
            "mgmtLeaveRsp",
            180,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.LEAVE_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "mgmtDirectJoinRsp",
            181,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "mgmtPermitJoinRsp",
            182,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.PERMIT_JOINING_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            // TODO : 문서에서 못찾음. 확인 필요.
            "mgmtNwkUpdateNotify",
            184,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.NWK_UPDATE_RESPONSE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
                {"scannedchannels", ParameterType::UINT32},
                {"totaltrans", ParameterType::UINT16},
                {"transfails", ParameterType::UINT16},
                {"energylength", ParameterType::UINT8},
                {"energyvalues", ParameterType::LIST_UINT8},
            },
        },
        {
            "stateChangeInd",
            192,
            Type::AREQ,
            {{"state", ParameterType::UINT8}},
        },
        {
            "endDeviceAnnceInd",
            193,
            Type::AREQ,
            // zdoClusterId: ZdoClusterId.END_DEVICE_ANNOUNCE,
            {
                {"srcaddr", ParameterType::UINT16},
                {"nwkaddr", ParameterType::UINT16},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"capabilities", ParameterType::UINT8},
            },
        },
        {
            "matchDescRspSent",
            194,
            Type::AREQ,
            {
                {"nwkaddr", ParameterType::UINT16},
                {"numinclusters", ParameterType::UINT8},
                {"inclusterlist", ParameterType::LIST_UINT16},
                {"numoutclusters", ParameterType::UINT8},
                {"outclusterlist", ParameterType::LIST_UINT16},
            },
        },
        {
            "statusErrorRsp",
            195,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "srcRtgInd",
            196,
            Type::AREQ,
            {
                {"dstaddr", ParameterType::UINT16},
                {"relaycount", ParameterType::UINT8},
                {"relaylist", ParameterType::LIST_UINT16},
            },
        },
        {
            "beacon_notify_ind",
            197,
            Type::AREQ,
            {
                {"beaconcount", ParameterType::UINT8},
                {"beaconlist", ParameterType::BUFFER}, // FIXME
            },
        },
        {
            "joinCnf",
            198,
            Type::AREQ,
            {
                {"status", ParameterType::UINT8},
                {"deviceaddress", ParameterType::UINT16},
                {"parentaddress", ParameterType::UINT16},
            },
        },
        {
            "nwkDiscoveryCnf",
            199,
            Type::AREQ,
            {{"status", ParameterType::UINT8}},
        },
        {
            "concentratorIndCb",
            200,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"extaddr", ParameterType::IEEEADDR},
                {"pktCost", ParameterType::UINT8},
            },
        },
        {
            "leaveInd",
            201,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"extaddr", ParameterType::IEEEADDR},
                {"request", ParameterType::UINT8},
                {"removechildren", ParameterType::UINT8},
                {"rejoin", ParameterType::UINT8},
            },
        },
        {
            "setRejoinParametersReq",
            204,
            Type::SREQ,
            {
                {"backoffduration", ParameterType::UINT32},
                {"scanduration", ParameterType::UINT32},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "msgCbIncoming",
            255,
            Type::AREQ,
            {
                {"srcaddr", ParameterType::UINT16},
                {"wasbroadcast", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"securityuse", ParameterType::UINT8},
                {"seqnum", ParameterType::UINT8},
                {"macdstaddr", ParameterType::UINT16},
                {"msgdata", ParameterType::BUFFER}, // FIXME
            },
        },
        {
            "tcDeviceInd",
            202,
            Type::AREQ,
            {
                {"nwkaddr", ParameterType::UINT16},
                {"extaddr", ParameterType::IEEEADDR},
                {"parentaddr", ParameterType::UINT16},
            },
        },
        {
            "permitJoinInd",
            203,
            Type::AREQ,
            {{"duration", ParameterType::UINT8}},
        },
    };
    const std::vector<mtCmd> MT_SAPI_Commands = {
        {
            "systemReset",
            9,
            Type::AREQ,
            {},
        },
        {
            "startRequest",
            0,
            Type::SREQ,
            {},
            {},
        },
        {
            "bindDevice",
            1,
            Type::SREQ,
            {
                {"action", ParameterType::UINT8},
                {"commandid", ParameterType::UINT16},
                {"destination", ParameterType::IEEEADDR},
            },
            {},
        },
        {
            "allowBind",
            2,
            Type::SREQ,
            {{"timeout", ParameterType::UINT8}},
            {},
        },
        {
            "sendDataRequest",
            3,
            Type::SREQ,
            {
                {"destination", ParameterType::UINT16},
                {"commandid", ParameterType::UINT16},
                {"handle", ParameterType::UINT8},
                {"txoptions", ParameterType::UINT8},
                {"radius", ParameterType::UINT8},
                {"payloadlen", ParameterType::UINT8},
                {"payloadvalue", ParameterType::BUFFER},
            },
            {},
        },
        {
            "readConfiguration",
            4,
            Type::SREQ,
            {{"configid", ParameterType::UINT8}},
            {
                {"status", ParameterType::UINT8},
                {"configid", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
        },
        {
            "writeConfiguration",
            5,
            Type::SREQ,
            {
                {"configid", ParameterType::UINT8},
                {"len", ParameterType::UINT8},
                {"value", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "getDeviceInfo",
            6,
            Type::SREQ,
            {{"param", ParameterType::UINT8}},
            {
                {"param", ParameterType::UINT8},
                {"value", ParameterType::BUFFER8},
            },
        },
        {
            "findDeviceRequest",
            7,
            Type::SREQ,
            {{"searchKey", ParameterType::IEEEADDR}},
            {},
        },
        {
            "permitJoiningRequest",
            8,
            Type::SREQ,
            {
                {"destination", ParameterType::UINT16},
                {"timeout", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "startConfirm",
            128,
            Type::AREQ,
            {{"status", ParameterType::UINT8}},
        },
        {
            "bindConfirm",
            129,
            Type::AREQ,
            {
                {"commandid", ParameterType::UINT16},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "allowBindConfirm",
            130,
            Type::AREQ,
            {{"source", ParameterType::UINT16}},
        },
        {
            "sendDataConfirm",
            131,
            Type::AREQ,
            {
                {"handle", ParameterType::UINT8},
                {"status", ParameterType::UINT8},
            },
        },
        {
            "findDeviceConfirm",
            133,
            Type::AREQ,
            {
                {"searchtype", ParameterType::UINT8},
                {"searchkey", ParameterType::UINT16},
                {"result", ParameterType::IEEEADDR},
            },
        },
        {
            "receiveDataIndication",
            135,
            Type::AREQ,
            {
                {"source", ParameterType::UINT16},
                {"command", ParameterType::UINT16},
                {"len", ParameterType::UINT16},
                {"data", ParameterType::BUFFER},
            },
        },
    };
    const std::vector<mtCmd> MT_UTIL_Commands = {
        {
            "getDeviceInfo",
            0,
            Type::SREQ,
            {},
            {
                {"status", ParameterType::UINT8},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"shortaddr", ParameterType::UINT16},
                {"devicetype", ParameterType::UINT8},
                {"devicestate", ParameterType::UINT8},
                {"numassocdevices", ParameterType::UINT8},
                {"assocdeviceslist", ParameterType::LIST_UINT16},
            },
        },
        {
            "getNvInfo",
            1,
            Type::SREQ,
            {},
            {
                {"status", ParameterType::UINT8},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"scanchannels", ParameterType::UINT32},
                {"panid", ParameterType::UINT16},
                {"securitylevel", ParameterType::UINT8},
                {"preconfigkey", ParameterType::BUFFER16},
            },
        },
        {
            "setPanid",
            2,
            Type::SREQ,
            {{"panid", ParameterType::UINT16}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "setChannels",
            3,
            Type::SREQ,
            {{"channels", ParameterType::UINT32}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "setSeclevel",
            4,
            Type::SREQ,
            {{"securitylevel", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "setPrecfgkey",
            5,
            Type::SREQ,
            {{"preconfigkey", ParameterType::BUFFER}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "callbackSubCmd",
            6,
            Type::SREQ,
            {
                {"subsystemid", ParameterType::UINT16},
                {"action", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "keyEvent",
            7,
            Type::SREQ,
            {
                {"keys", ParameterType::UINT8},
                {"shift", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "timeAlive",
            9,
            Type::SREQ,
            {},
            {{"seconds", ParameterType::UINT32}},
        },
        {
            "ledControl",
            10,
            Type::SREQ,
            {
                {"ledid", ParameterType::UINT8},
                {"mode", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "testLoopback",
            16,
            Type::SREQ,
            {{"data", ParameterType::BUFFER}},
            {{"data", ParameterType::BUFFER}},
        },
        {
            "dataReq",
            17,
            Type::SREQ,
            {{"securityuse", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "srcMatchEnable",
            32,
            Type::SREQ,
            {},
            {{"status", ParameterType::UINT8}},
        },
        {
            "srcMatchAddEntry",
            33,
            Type::SREQ,
            {
                {"addressmode", ParameterType::UINT8},
                {"address", ParameterType::IEEEADDR},
                {"panid", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "srcMatchDelEntry",
            34,
            Type::SREQ,
            {
                {"addressmode", ParameterType::UINT8},
                {"address", ParameterType::IEEEADDR},
                {"panid", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "srcMatchCheckSrcAddr",
            35,
            Type::SREQ,
            {
                {"addressmode", ParameterType::UINT8},
                {"address", ParameterType::IEEEADDR},
                {"panid", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "srcMatchAckAllPending",
            36,
            Type::SREQ,
            {{"option", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "srcMatchCheckAllPending",
            37,
            Type::SREQ,
            {},
            {
                {"status", ParameterType::UINT8},
                {"value", ParameterType::UINT8},
            },
        },
        {
            "addrmgrExtAddrLookup",
            64,
            Type::SREQ,
            {{"extaddr", ParameterType::IEEEADDR}},
            {{"nwkaddr", ParameterType::UINT16}},
        },
        {
            "addrmgrNwkAddrLookup",
            65,
            Type::SREQ,
            {{"nwkaddr", ParameterType::UINT16}},
            {{"extaddr", ParameterType::IEEEADDR}},
        },
        {
            "apsmeLinkKeyDataGet",
            68,
            Type::SREQ,
            {{"extaddr", ParameterType::IEEEADDR}},
            {
                {"status", ParameterType::UINT8},
                {"seckey", ParameterType::BUFFER16},
                {"txfrmcntr", ParameterType::UINT32},
                {"rxfrmcntr", ParameterType::UINT32},
            },
        },
        {
            "apsmeLinkKeyNvIdGet",
            69,
            Type::SREQ,
            {{"extaddr", ParameterType::IEEEADDR}},
            {
                {"status", ParameterType::UINT8},
                {"linkkeynvid", ParameterType::UINT16},
            },
        },
        {
            "assocCount",
            72,
            Type::SREQ,
            {
                {"startrelation", ParameterType::UINT8},
                {"endrelation", ParameterType::UINT8},
            },
            {{"count", ParameterType::UINT16}},
        },
        {
            "assocFindDevice",
            73,
            Type::SREQ,
            {{"number", ParameterType::UINT8}},
            {{"device", ParameterType::BUFFER18}},
        },
        {
            "assocGetWithAddress",
            74,
            Type::SREQ,
            {
                {"extaddr", ParameterType::IEEEADDR},
                {"nwkaddr", ParameterType::UINT16},
            },
            {
                {"nwkaddr", ParameterType::UINT16},
                {"addridx", ParameterType::UINT16},
                {"noderelation", ParameterType::UINT8},
                // NOTE: this commmand returns more.
            },
        },
        {
            "apsmeRequestKeyCmd",
            75,
            Type::SREQ,
            {{"partneraddr", ParameterType::IEEEADDR}},
            {{"status", ParameterType::UINT8}},
        },
        {
            // Custom command
            "assocRemove",
            99,
            Type::SREQ,
            {{"ieeeadr", ParameterType::IEEEADDR}},
            {{"status", ParameterType::UINT8}},
        },
        {
            // Custom command
            "assocAdd",
            100,
            Type::SREQ,
            {
                {"ieeeadr", ParameterType::IEEEADDR},
                {"nwkaddr", ParameterType::UINT16},
                {"noderelation", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "zclKeyEstInitEst",
            128,
            Type::SREQ,
            {
                {"taskid", ParameterType::UINT8},
                {"seqnum", ParameterType::UINT8},
                {"endpoint", ParameterType::UINT8},
                {"addrmode", ParameterType::UINT8},
                {"extaddr", ParameterType::IEEEADDR},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "zclKeyEstSign",
            129,
            Type::SREQ,
            {
                {"inputlen", ParameterType::UINT8},
                {"input", ParameterType::BUFFER},
            },
            {
                {"status", ParameterType::UINT8},
                {"key", ParameterType::BUFFER42},
            },
        },
        {
            "syncReq",
            224,
            Type::AREQ,
            {},
        },
        {
            "zclKeyEstablishInd",
            225,
            Type::AREQ,
            {
                {"taskid", ParameterType::UINT8},
                {"event", ParameterType::UINT8},
                {"status", ParameterType::UINT8},
                {"waittime", ParameterType::UINT8},
                {"suite", ParameterType::UINT16},
            },
        },
        {
            "gpioSetDirection",
            20,
            Type::SREQ,
            {
                {"port", ParameterType::UINT8},
                {"bit", ParameterType::UINT8},
                {"direction", ParameterType::UINT8},
            },
            {
                {"oldp0dir", ParameterType::UINT8},
                {"oldp1dir", ParameterType::UINT8},
                {"oldp2dir", ParameterType::UINT8},
                {"p0dir", ParameterType::UINT8},
                {"p1dir", ParameterType::UINT8},
                {"p2dir", ParameterType::UINT8},
            },
        },
        {
            "gpioRead",
            21,
            Type::SREQ,
            {},
            {
                {"p0", ParameterType::UINT8},
                {"p1", ParameterType::UINT8},
                {"p2", ParameterType::UINT8},
                {"p0dir", ParameterType::UINT8},
                {"p1dir", ParameterType::UINT8},
                {"p2dir", ParameterType::UINT8},
            },
        },
        {
            "gpioWrite",
            22,
            Type::SREQ,
            {
                {"port", ParameterType::UINT8},
                {"bit", ParameterType::UINT8},
                {"value", ParameterType::UINT8},
            },
            {
                {"oldp0", ParameterType::UINT8},
                {"oldp1", ParameterType::UINT8},
                {"oldp2", ParameterType::UINT8},
                {"p0", ParameterType::UINT8},
                {"p1", ParameterType::UINT8},
                {"p2", ParameterType::UINT8},
                {"p0dir", ParameterType::UINT8},
                {"p1dir", ParameterType::UINT8},
                {"p2dir", ParameterType::UINT8},
            },
        },
        {
            "srngGen",
            76,
            Type::SREQ,
            {},
            {{"outrng", ParameterType::BUFFER100}},
        },
        {
            "bindAddEntry",
            77,
            Type::SREQ,
            {
                {"addrmode", ParameterType::UINT8},
                {"dstaddr", ParameterType::IEEEADDR},
                {"dstendpoint", ParameterType::UINT8},
                {"numclusterids", ParameterType::UINT8},
                {"clusterids", ParameterType::LIST_UINT16},
            },
            {
                {"srcep", ParameterType::UINT8},
                {"dstgroupmode", ParameterType::UINT8},
                {"dstidx", ParameterType::UINT16},
                {"dstep", ParameterType::UINT8},
                {"numclusterids", ParameterType::UINT8},
                {"clusterids", ParameterType::BUFFER8},
            },
        },
    };
    const std::vector<mtCmd> MT_DEBUG_Commands = {
        {
            "setThreshold",
            0,
            Type::SREQ,
            {
                {"componentid", ParameterType::UINT8},
                {"threshold", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "msg",
            128,
            Type::AREQ,
            {
                {"length", ParameterType::UINT8},
                {"string", ParameterType::BUFFER},
            },
        },
    };
    const std::vector<mtCmd> MT_APP_Commands = {
        {
            "msg",
            0,
            Type::SREQ,
            {
                {"appendpoint", ParameterType::UINT8},
                {"destaddress", ParameterType::UINT16},
                {"destendpoint", ParameterType::UINT8},
                {"clusterid", ParameterType::UINT16},
                {"msglen", ParameterType::UINT8},
                {"message", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "userTest",
            1,
            Type::SREQ,
            {
                {"srcep", ParameterType::UINT8},
                {"commandid", ParameterType::UINT16},
                {"param1", ParameterType::UINT16},
                {"param2", ParameterType::UINT16},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "zllTlInd",
            129,
            Type::AREQ,
            {
                {"nwkaddr", ParameterType::UINT16},
                {"endpoint", ParameterType::UINT8},
                {"profileid", ParameterType::UINT16},
                {"deviceid", ParameterType::UINT16},
                {"version", ParameterType::UINT8},
            },
        },
    };
    const std::vector<mtCmd> MT_APP_CNF_Commands = {
        {
            "bdbAddInstallCode",
            4,
            Type::SREQ,
            {
                {"installCodeFormat", ParameterType::UINT8},
                {"ieeeaddr", ParameterType::IEEEADDR},
                {"installCode", ParameterType::BUFFER},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "bdbStartCommissioning",
            5,
            Type::SREQ,
            {{"mode", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "bdbSetChannel",
            8,
            Type::SREQ,
            {
                {"isPrimary", ParameterType::UINT8},
                {"channel", ParameterType::UINT32},
            },
            {{"status", ParameterType::UINT8}},
        },
        {
            "bdbSetTcRequireKeyExchange",
            9,
            Type::SREQ,
            {{"value", ParameterType::UINT8}},
            {{"status", ParameterType::UINT8}},
        },
        {
            "bdbComissioningNotifcation",
            128,
            Type::AREQ,
            {{"status", ParameterType::UINT8}},
        },
        {
            "setNwkFrameCounter",
            255,
            Type::SREQ,
            {{"value", ParameterType::UINT32}},
            {{"status", ParameterType::UINT8}},
        },
    };
    const std::vector<mtCmd> MT_GREENPOWER_Commands = {
        {
            "secReq",
            3,
            Type::SREQ,
            {
                {"applicationID", ParameterType::UINT8},
                {"srcID", ParameterType::UINT32},
                {"gdpIeeeAddr", ParameterType::IEEEADDR},
                {"endpoint", ParameterType::UINT8},
                {"gpdfSecurityLevel", ParameterType::UINT8},
                {"gpdfSecurityFrameCounter", ParameterType::UINT8},
                {"dgpStubHandle", ParameterType::UINT8},
            },
            {{"status", ParameterType::UINT8}},
        },
    };
    const std::vector<mtCmd> MT_NWK_Commands = {};

    // MT_CMD Map 정의
    const std::map<Subsystem, std::vector<mtCmd>> MT_CMD = {
        {Subsystem::SYS, MT_SYS_Commands},      // 0x01: SYS
        {Subsystem::MAC, MT_MAC_Commands},      // 0x02: MAC
        {Subsystem::NWK, MT_NWK_Commands},      // 0x03: NWK
        {Subsystem::AF, MT_AF_Commands},          // 0x04: AF
        {Subsystem::ZDO, MT_ZDO_Commands},          // 0x05: ZDO
        {Subsystem::SAPI, MT_SAPI_Commands},          // 0x06: SAPI
        {Subsystem::UTIL, MT_UTIL_Commands},          // 0x07: UTIL
        {Subsystem::DEBUG, MT_DEBUG_Commands},          // 0x08: DEBUG
        {Subsystem::APP, MT_APP_Commands},          // 0x09: APP
        {Subsystem::APP_CNF, MT_APP_CNF_Commands},      // 0x0F: APP_CNF
        {Subsystem::GREEN_POWER, MT_GREENPOWER_Commands}, // 0x15: GREEN_POWER
    };
    
    // ZDO Callback map
    const std::map<std::string, std::string> ZDO_CALLBACK = {
        {"nwkAddrReq", "nwkAddrRsp"}, // 0, 128
        {"ieeeAddrReq", "ieeeAddrRsp"}, // 1, 129
        {"nodeDescReq", "nodeDescRsp"}, // 2, 130
        {"powerDescReq", "powerDescRsp"}, // 3, 131
        {"simpleDescReq", "simpleDescRsp"}, // 4, 132
        {"activeEpReq", "activeEpRsp"}, // 5, 133
        {"matchDescReq", "matchDescRsp"}, // 6, 134
        {"serverDiscReq", "serverDiscRsp"}, // 12, 138
        {"bindReq", "bindRsp"}, // 33, 161
        {"unbindReq", "unbindRsp"}, // 34, 162
        {"mgmtLqiReq", "mgmtLqiRsp"}, // 49, 177
        {"mgmtRtgReq", "mgmtRtgRsp"}, // 50, 178
        {"mgmtBindReq", "mgmtBindRsp"}, // 51, 179
        {"mgmtLeaveReq", "mgmtLeaveRsp"}, // 52, 180
        {"mgmtPermitJoinReq", "mgmtPermitJoinRsp"}, // 54, 182
        {"mgmtNwkUpdateReq", "mgmtNwkUpdateNotify"}, // 55, 184
        {"x1", "endDeviceAnnceInd"}, // x, 193 : 코디네이터가 하는 요청은 없고 디바이스로부터 오는 신호는 있음.
    };

}

#endif