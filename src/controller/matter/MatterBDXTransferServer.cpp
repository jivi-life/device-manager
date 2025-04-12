#include "controller/matter/MatterBDXTransferServer.h"
#include <string>
#include <unistd.h>

constexpr const char kTmpDir[] = "/tmp/";
constexpr uint8_t kMaxFileDesignatorLen = 32;
constexpr uint16_t kMaxFilePathLen = kMaxFileDesignatorLen + sizeof(kTmpDir) + 1;

CHIP_ERROR MatterBDXTransferServer::OnTransferBegin(chip::bdx::BDXTransferProxy* transfer) {
    auto fileDesignator = transfer->GetFileDesignator();
    LOG("BDX OnTransferBegin - FileDesignator: %.*s", static_cast<int>(fileDesignator.size()), fileDesignator.data());

    if (fileDesignator.size() == 0) {
        ERROR("BDX OnTransferBegin - Empty file designator");
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    char outputFilePath[kMaxFilePathLen] = { 0 };
    chip::MutableCharSpan outputFilePathSpan(outputFilePath);
    ReturnErrorOnFailure(GetFilePath(fileDesignator, outputFilePathSpan));

    // Ensure null-termination
    outputFilePath[outputFilePathSpan.size()] = '\0';

    // 파일이 이미 존재하는지 확인
    if (access(outputFilePath, F_OK) == 0) {
        ERROR("BDX OnTransferBegin - File already exists: %s", outputFilePath);
        return CHIP_ERROR_INCORRECT_STATE;
    }

    ReturnErrorOnFailure(CreateFile(outputFilePath));
    LOG("BDX OnTransferBegin - Created file: %s", outputFilePath);

    return transfer->Accept();
}

CHIP_ERROR MatterBDXTransferServer::OnTransferEnd(chip::bdx::BDXTransferProxy* transfer, CHIP_ERROR error) {
    auto fileDesignator = transfer->GetFileDesignator();
    LOG("BDX OnTransferEnd - FileDesignator: %.*s, Error: %s", 
        static_cast<int>(fileDesignator.size()), 
        fileDesignator.data(),
        chip::ErrorStr(error));

    return CHIP_NO_ERROR;
}

CHIP_ERROR MatterBDXTransferServer::OnTransferData(chip::bdx::BDXTransferProxy* transfer, const chip::ByteSpan& data) {
    auto fileDesignator = transfer->GetFileDesignator();
    LOG("BDX OnTransferData - FileDesignator: %.*s, DataSize: %zu", 
        static_cast<int>(fileDesignator.size()), 
        fileDesignator.data(),
        data.size());

    char outputFilePath[kMaxFilePathLen] = { 0 };
    chip::MutableCharSpan outputFilePathSpan(outputFilePath);
    ReturnErrorOnFailure(GetFilePath(fileDesignator, outputFilePathSpan));
    outputFilePath[outputFilePathSpan.size()] = '\0';

    // 파일이 존재하는지 확인
    if (access(outputFilePath, F_OK) != 0) {
        ERROR("BDX OnTransferData - File does not exist: %s", outputFilePath);
        return CHIP_ERROR_INCORRECT_STATE;
    }

    ReturnErrorOnFailure(AppendToFile(outputFilePath, data));
    return transfer->Continue();
}

CHIP_ERROR MatterBDXTransferServer::CreateFile(const char* filePath) {
    if (filePath == nullptr) {
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    FILE* fd = fopen(filePath, "w");
    if (fd == nullptr) {
        ERROR("BDX CreateFile - Failed to create file: %s", filePath);
        return CHIP_ERROR_WRITE_FAILED;
    }

    if (fclose(fd) != 0) {
        ERROR("BDX CreateFile - Failed to close file: %s", filePath);
        return CHIP_ERROR_INTERNAL;
    }

    return CHIP_NO_ERROR;
}

CHIP_ERROR MatterBDXTransferServer::AppendToFile(const char* filePath, const chip::ByteSpan& data) {
    if (filePath == nullptr) {
        return CHIP_ERROR_INVALID_ARGUMENT;
    }

    FILE* fd = fopen(filePath, "a");
    if (fd == nullptr) {
        ERROR("BDX AppendToFile - Failed to open file: %s", filePath);
        return CHIP_ERROR_WRITE_FAILED;
    }

    size_t written = fwrite(data.data(), 1, data.size(), fd);
    if (written != data.size()) {
        ERROR("BDX AppendToFile - Failed to write data");
        fclose(fd);
        return CHIP_ERROR_WRITE_FAILED;
    }

    if (fclose(fd) != 0) {
        ERROR("BDX AppendToFile - Failed to close file: %s", filePath);
        return CHIP_ERROR_INTERNAL;
    }

    return CHIP_NO_ERROR;
}

CHIP_ERROR MatterBDXTransferServer::GetFilePath(const chip::CharSpan& fileDesignator, chip::MutableCharSpan& outFilePath) {
    if (fileDesignator.size() > kMaxFileDesignatorLen) {
        ERROR("BDX GetFilePath - File designator too long");
        return CHIP_ERROR_INVALID_STRING_LENGTH;
    }

    if (outFilePath.size() < sizeof(kTmpDir) - 1 + fileDesignator.size()) {
        ERROR("BDX GetFilePath - Output buffer too small");
        return CHIP_ERROR_BUFFER_TOO_SMALL;
    }

    memcpy(outFilePath.data(), kTmpDir, sizeof(kTmpDir) - 1);
    memcpy(outFilePath.data() + sizeof(kTmpDir) - 1, fileDesignator.data(), fileDesignator.size());
    outFilePath.reduce_size(sizeof(kTmpDir) - 1 + fileDesignator.size());

    return CHIP_NO_ERROR;
}
