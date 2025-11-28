#include "MatterSetupPayloadParser.h"
#include "common/util/log.h"

bool MatterSetupPayloadParser::IsQRCode(const std::string& payload) {
    // QR 코드는 "MT:" 접두사로 시작
    return payload.find("MT:") == 0;
}

bool MatterSetupPayloadParser::IsManualCode(const std::string& payload) {
    // 수동 코드는 숫자와 '-'로만 구성
    for (char c : payload) {
        if (!isdigit(c) && c != '-') {
            return false;
        }
    }
    return true;
}

CHIP_ERROR MatterSetupPayloadParser::ParseSetupPayload(const std::string& payload, chip::SetupPayload& outSetupPayload) {
    if (payload.empty()) {
        ERROR("Setup payload is empty");
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    CHIP_ERROR err;
    if (IsQRCode(payload)) {
        LOG("Parsing QR code payload");
        chip::QRCodeSetupPayloadParser parser(payload);
        err = parser.populatePayload(outSetupPayload);
    }
    else if (IsManualCode(payload)) {
        LOG("Parsing manual code payload");
        chip::ManualSetupPayloadParser parser(payload);
        err = parser.populatePayload(outSetupPayload);
    }
    else {
        ERROR("Invalid setup payload format");
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    if (err != CHIP_NO_ERROR) {
        ERROR("Failed to parse setup payload: %s", chip::ErrorStr(err));
    }
    return err;
}

void MatterSetupPayloadParser::LogSetupPayload(const chip::SetupPayload& setupPayload) {
    LOG("SetupPayload 내용:");
    LOG("  version: %d", setupPayload.version);
    LOG("  vendorID: %d", setupPayload.vendorID);
    LOG("  productID: %d", setupPayload.productID);
    LOG("  commissioningFlow: %d", setupPayload.commissioningFlow);
    if (!setupPayload.rendezvousInformation.HasValue())
    {
        LOG("  Discovery Bitmask: UNKNOWN");
    }
    else
    {
        std::string humanFlags;
        if (setupPayload.rendezvousInformation.Value().HasAny())
        {
            if (setupPayload.rendezvousInformation.Value().Has(chip::RendezvousInformationFlag::kSoftAP))
            {
                humanFlags.append("Soft-AP");
            }
            if (setupPayload.rendezvousInformation.Value().Has(chip::RendezvousInformationFlag::kBLE))
            {
                if (!humanFlags.empty())
                {
                    humanFlags.append(", ");
                }
                humanFlags.append("BLE");
            }
            if (setupPayload.rendezvousInformation.Value().Has(chip::RendezvousInformationFlag::kOnNetwork))
            {
                if (!humanFlags.empty())
                {
                    humanFlags.append(", ");
                }
                humanFlags.append("On IP network");
            }
            if (setupPayload.rendezvousInformation.Value().Has(chip::RendezvousInformationFlag::kWiFiPAF))
            {
                if (!humanFlags.empty())
                {
                    humanFlags.append(", ");
                }
                humanFlags.append("Wi-Fi PAF");
            }
        }
        else
        {
            humanFlags.append("NONE");
        }
        LOG("  Discovery Bitmask: 0x%02X (%s)", setupPayload.rendezvousInformation.Value().Raw(), humanFlags.c_str());
    }
    if(setupPayload.discriminator.IsShortDiscriminator()) LOG("  discriminator(short): %d", setupPayload.discriminator.GetShortValue());
    else LOG("  discriminator(long): %d", setupPayload.discriminator.GetLongValue());
    LOG("  setUpPINCode: %d", setupPayload.setUpPINCode);
}
