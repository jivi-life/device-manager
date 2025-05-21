#pragma once

// 최대 Fabric 수 설정 (Matter 네트워크에서 허용되는 최대 Fabric 개수)
// Fabric = 하나의 관리 주체(예: 스마트폰 앱 등)
#define CHIP_CONFIG_MAX_FABRICS 10

// Event Logging 시스템에서 외부 콜백 함수 개수
// 로그 소비자를 두 개까지 등록 가능 (예: 디버깅 툴, 외부 로그 서버 등)
#define CHIP_CONFIG_EVENT_LOGGING_NUM_EXTERNAL_CALLBACKS 2

// 테스트용 PIN 코드 설정 (디바이스에 PIN이 저장되지 않았을 경우 기본값으로 사용됨)
// 테스트용 Discriminator 설정 (디스커버리 시 사용됨)
// 제품화 시 반드시 제거 필요
// #define CHIP_DEVICE_CONFIG_USE_TEST_SETUP_PIN_CODE 20202021
// #define CHIP_DEVICE_CONFIG_USE_TEST_SETUP_DISCRIMINATOR 0xF00

// 난수 시드(seed)를 /dev/urandom 또는 /dev/random 에서 읽어오도록 설정
// 테스트 환경에서는 DRBG 초기화를 위해 필요
// #define CHIP_CONFIG_DEV_RANDOM_DRBG_SEED 1

// Matter 보안 기능 무력화 모드 (보안 메시지 암호화/인증 생략)
// 절대 제품에서는 사용 금지. 테스트 전용
// #define CHIP_CONFIG_SECURITY_TEST_MODE 0

// OTA 등 업데이트 관련 기능 활성화
#define CHIP_CONFIG_ENABLE_UPDATE 1

// PacketBuffer 풀 사용 비활성화 (풀 대신 동적 heap 할당 사용)
// 리소스가 충분한 테스트 환경에서는 heap 기반이 더 유연
#define CHIP_SYSTEM_CONFIG_PACKETBUFFER_POOL_SIZE 0

// 이 디바이스가 Commissioner로 discovery 되도록 광고(mDNS) 활성화
// 다른 디바이스가 자동으로 이 컨트롤러를 찾을 수 있게 함
#define CHIP_DEVICE_CONFIG_ENABLE_COMMISSIONER_DISCOVERY 1

// 호스트 기반 유닛 테스트 실행을 위한 설정
// 테스트용 API나 비정상 플로우 테스트를 위한 코드 활성화
#define CONFIG_BUILD_FOR_HOST_UNIT_TEST 1

// 유효하지 않은 enum 값(sentinel value)을 인코딩 허용
// 디코딩 측 에러 처리 테스트용. 제품에서는 반드시 꺼야 함
// #define CHIP_CONFIG_IM_ENABLE_ENCODING_SENTINEL_ENUM_VALUES 1

/*
 * (옵션) 터널 인터페이스의 MTU 설정을 늘려 Jumbo Frame 테스트를 할 수 있음
 * 주석 해제 시 실제 MTU를 9000으로 설정
 * #define CHIP_CONFIG_TUNNEL_INTERFACE_MTU (9000)
 */

