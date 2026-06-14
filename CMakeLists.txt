cmake_minimum_required(VERSION 3.16)
project(devicemanager VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)  # std::expected 기반 no-exception 구조(core::Result)에 필요
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- 컴파일러 버전 가드 (C++23 / std::expected 는 GCC >= 13, Clang >= 16 필요) ---
set(JIVI_MIN_GNU 13)
set(JIVI_MIN_CLANG 16)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
   AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS JIVI_MIN_GNU)
  message(FATAL_ERROR
    "g++ ${CMAKE_CXX_COMPILER_VERSION} 는 이 프로젝트(C++23, std::expected)에 너무 낮습니다. "
    "GCC ${JIVI_MIN_GNU} 이상이 필요합니다.\n"
    "  해결: sudo apt install g++-13   (또는 그 이상)\n"
    "  그 후 scripts/build.sh 재실행(자동 감지) 또는 직접 지정:\n"
    "    cmake -DCMAKE_CXX_COMPILER=g++-13 ...\n"
    "  (이미 build/ 가 구성돼 있으면 build/ 를 지우고 다시 설정하세요.)")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang"
       AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS JIVI_MIN_CLANG)
  message(FATAL_ERROR
    "clang++ ${CMAKE_CXX_COMPILER_VERSION} 는 C++23(std::expected)에 너무 낮습니다. "
    "Clang ${JIVI_MIN_CLANG}+ 와 libc++ 가 필요합니다.")
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2")

find_package(PkgConfig REQUIRED)
pkg_check_modules(SYSTEMD REQUIRED libsystemd)

find_library(PAHO_MQTT3AS paho-mqtt3as REQUIRED)
find_library(PAHO_MQTTPP3 paho-mqttpp3 REQUIRED)

set(JIVI_PREFIX "/opt/jivi" CACHE PATH "jivi install prefix (ObjectBox runtime, optional headers)")

get_filename_component(_default_jivi_core_src "${CMAKE_CURRENT_SOURCE_DIR}/../jivi-core" ABSOLUTE)
set(JIVI_CORE_SRC "${_default_jivi_core_src}" CACHE PATH "jivi-core source tree")
set(JIVI_CORE_BUILD "${JIVI_CORE_SRC}/build" CACHE PATH "jivi-core CMake build directory")

if(NOT EXISTS "${JIVI_CORE_SRC}/cmake/JiviFlatBuffers2.cmake")
    message(FATAL_ERROR "jivi-core not found at JIVI_CORE_SRC=${JIVI_CORE_SRC}")
endif()

# Prefer headers installed with jivi-core; otherwise FetchContent (same as jivi-core build).
if(EXISTS "${JIVI_PREFIX}/include/flatbuffers/flatbuffers.h")
    set(JIVI_FLATBUFFERS_ROOT "${JIVI_PREFIX}" CACHE PATH "" FORCE)
endif()
include("${JIVI_CORE_SRC}/cmake/JiviFlatBuffers2.cmake")

set(OBX_DEVICEMANAGER_DIR "${JIVI_CORE_BUILD}/generated/objectbox/devicemanager")
if(NOT EXISTS "${OBX_DEVICEMANAGER_DIR}/DeviceManager.obx.cpp")
    set(OBX_DEVICEMANAGER_DIR "${JIVI_PREFIX}/include/jivi_core/objectbox/devicemanager")
    if(NOT EXISTS "${OBX_DEVICEMANAGER_DIR}/DeviceManager.obx.cpp")
        message(FATAL_ERROR
            "ObjectBox generated code not found. Build jivi-core first:\n"
            "  cd ${JIVI_CORE_SRC} && ./scripts/build.sh")
    endif()
    message(STATUS "ObjectBox codegen: ${OBX_DEVICEMANAGER_DIR} (installed)")
else()
    message(STATUS "ObjectBox codegen: ${OBX_DEVICEMANAGER_DIR} (jivi-core build)")
endif()

set(SOURCES
    src/main.cpp
    src/DeviceManager.cpp

    src/mqtt/MqttAdapter.cpp

    src/controller/ControllerBase.cpp
    src/controller/ZigbeeController.cpp
    src/controller/MatterController.cpp

    src/device/DeviceBase.cpp
    src/device/DeviceEndpoint.cpp
    src/device/ZigbeeDevice.cpp

    src/device/expose/ExposeParser.cpp

    src/database/DeviceDAO.cpp
    ${OBX_DEVICEMANAGER_DIR}/DeviceManager.obx.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${SYSTEMD_INCLUDE_DIRS}
    ${JIVI_CORE_BUILD}/include
    ${JIVI_CORE_SRC}
    ${JIVI_CORE_SRC}/third_party/nlohmann_json
    ${JIVI_CORE_SRC}/third_party/cpp-httplib
    ${JIVI_PREFIX}/include/jivi_core
    ${JIVI_PREFIX}/include
    ${OBX_DEVICEMANAGER_DIR}
)

target_link_directories(${PROJECT_NAME} PRIVATE
    ${JIVI_PREFIX}/lib
    ${JIVI_CORE_BUILD}/http
    ${JIVI_CORE_BUILD}/service/devicemanager
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    jivi_core::flatbuffers
    ${SYSTEMD_LIBRARIES}
    ${PAHO_MQTT3AS}
    ${PAHO_MQTTPP3}
    ${JIVI_PREFIX}/lib/libobjectbox.so
    jivi_core_http
    jivi_core_service_devicemanager
    pthread
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
)

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)

message(STATUS "")
message(STATUS "=== DeviceManager Build Configuration ===")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "jivi-core src: ${JIVI_CORE_SRC}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "=========================================")
message(STATUS "")
