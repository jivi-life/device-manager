cmake_minimum_required(VERSION 3.16)
project(devicemanager VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2")

find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)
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

    src/device/expose/ZigbeeExpose.cpp
    src/device/expose/ZigbeeExposeNumeric.cpp
    src/device/expose/ZigbeeExposeBinary.cpp
    src/device/expose/ZigbeeExposeEnum.cpp
    src/device/expose/ZigbeeExposeComposite.cpp
    src/device/expose/ZigbeeExposeList.cpp
    src/device/expose/ZigbeeExposeText.cpp

    src/database/DeviceDAO.cpp
    ${OBX_DEVICEMANAGER_DIR}/DeviceManager.obx.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${JSONCPP_INCLUDE_DIRS}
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
    ${JSONCPP_LIBRARIES}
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
