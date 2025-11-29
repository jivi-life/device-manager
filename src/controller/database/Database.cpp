// OBX_CPP_FILE은 정확히 하나의 .cpp 파일에서만 정의해야 함
#define OBX_CPP_FILE
#include "controller/database/Database.h"
#include "common/util/log.h"

Database::Database() : _store(nullptr) {
    Initialize("build/devicemanager-obx");
}

Database::~Database() {
    // Store는 소멸자에서 자동으로 정리됨
    _store.reset();
}

Database& Database::GetInstance() {
    static Database instance;
    return instance;
}

void Database::Initialize(const std::string& dbPath) {
    if (_store) {
        return; // 이미 초기화됨
    }
    
    OBX_model* model = nullptr;
    try {
        model = create_obx_model();
        if (!model) {
            ERROR("Failed to create ObjectBox model");
            return;
        }
        
        // 모델 에러 체크
        obx_err errorCode = obx_model_error_code(model);
        if (errorCode != OBX_SUCCESS) {
            const char* errorMsg = obx_model_error_message(model);
            ERROR("ObjectBox model error: %s (code: %d)", errorMsg ? errorMsg : "unknown", errorCode);
            obx_model_free(model);
            return;
        }
        
        obx::Options options;
        options.model(model); // Store가 모델의 소유권을 가져감
        options.directory(dbPath);
        
        _store = std::make_unique<obx::Store>(options);
        LOG("ObjectBox database initialized at path: %s", dbPath.c_str());
    } catch (const obx::Exception& e) {
        ERROR("Failed to open ObjectBox database: %s", e.what());
        // 예외 발생 시 모델이 Store에 전달되지 않았으면 수동으로 해제
        if (model) {
            obx_model_free(model);
        }
        _store.reset();
        throw;
    } catch (const std::exception& e) {
        ERROR("Unexpected error during database initialization: %s", e.what());
        if (model) {
            obx_model_free(model);
        }
        _store.reset();
        throw;
    }
}

obx::Store& Database::GetStore() {
    if (!_store) {
        ERROR("ObjectBox store is not initialized!");
        throw std::runtime_error("ObjectBox store is not initialized");
    }
    return *_store;
}

bool Database::IsInitialized() const {
    return _store != nullptr;
}
