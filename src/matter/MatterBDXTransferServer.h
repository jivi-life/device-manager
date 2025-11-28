#ifndef MATTER_BDX_TRANSFER_SERVER_H
#define MATTER_BDX_TRANSFER_SERVER_H

#include <protocols/bdx/BdxTransferServerDelegate.h>
#include <lib/core/CHIPError.h>
#include "common/util/log.h"

class MatterBDXTransferServer : public chip::bdx::BDXTransferServerDelegate {
public:
    static MatterBDXTransferServer& GetInstance() {
        static MatterBDXTransferServer instance;
        return instance;
    }

    /////////// BDXTransferServerDelegate Interface /////////
    CHIP_ERROR OnTransferBegin(chip::bdx::BDXTransferProxy* transfer) override;
    CHIP_ERROR OnTransferEnd(chip::bdx::BDXTransferProxy* transfer, CHIP_ERROR error) override;
    CHIP_ERROR OnTransferData(chip::bdx::BDXTransferProxy* transfer, const chip::ByteSpan& data) override;

private:
    MatterBDXTransferServer() = default;
    ~MatterBDXTransferServer() = default;

    MatterBDXTransferServer(const MatterBDXTransferServer&) = delete;
    MatterBDXTransferServer& operator=(const MatterBDXTransferServer&) = delete;

    CHIP_ERROR CreateFile(const char* filePath);
    CHIP_ERROR AppendToFile(const char* filePath, const chip::ByteSpan& data);
    CHIP_ERROR GetFilePath(const chip::CharSpan& fileDesignator, chip::MutableCharSpan& outFilePath);
};

#endif // MATTER_BDX_TRANSFER_SERVER_H
