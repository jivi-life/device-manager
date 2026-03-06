cmake_minimum_required(VERSION 3.16)
project(devicemanager VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2")

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)
pkg_check_modules(SYSTEMD REQUIRED libsystemd)

# Paho MQTT libraries (system installed)
find_library(PAHO_MQTT3AS paho-mqtt3as REQUIRED)
find_library(PAHO_MQTTPP3 paho-mqttpp3 REQUIRED)

# Jivi (/opt/jivi: DBus glue, ObjectBox headers/util)
set(JIVI_PREFIX "/opt/jivi")
set(SDBUS_INCLUDE_DIRS "${JIVI_PREFIX}/include" "${JIVI_PREFIX}/include/sdbus-c++")
set(SDBUS_LIBRARY "${JIVI_PREFIX}/lib/libsdbus-c++.so")

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${JSONCPP_INCLUDE_DIRS}
    ${SDBUS_INCLUDE_DIRS}
    ${SYSTEMD_INCLUDE_DIRS}
    ${JIVI_PREFIX}/include/shared_core
    ${JIVI_PREFIX}/include
    ${JIVI_PREFIX}/include/shared_core/objectbox/devicemanager
)

# Source files
set(SOURCES
    src/main.cpp
    src/DeviceManager.cpp
    
    # MQTT
    src/mqtt/MqttAdapter.cpp
    
    # Controller
    src/controller/ControllerBase.cpp
    src/controller/ZigbeeController.cpp
    src/controller/MatterController.cpp
    
    # Device
    src/controller/device/DeviceBase.cpp
    src/controller/device/DeviceEndpoint.cpp
    src/controller/device/ZigbeeDevice.cpp
    
    # Device Expose
    src/controller/device/expose/ZigbeeExpose.cpp
    src/controller/device/expose/ZigbeeExposeNumeric.cpp
    src/controller/device/expose/ZigbeeExposeBinary.cpp
    src/controller/device/expose/ZigbeeExposeEnum.cpp
    src/controller/device/expose/ZigbeeExposeComposite.cpp
    src/controller/device/expose/ZigbeeExposeList.cpp
    src/controller/device/expose/ZigbeeExposeText.cpp
    
    # Database (ObjectBox generated impl from jivi)
    src/controller/database/DeviceDAO.cpp
    ${JIVI_PREFIX}/include/shared_core/objectbox/devicemanager/DeviceManager.obx.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Ensure sdbus-c++ and jivi libs are found at link time
target_link_directories(${PROJECT_NAME} PRIVATE
    ${JIVI_PREFIX}/lib
)

# Link directories
link_directories(
    ${JSONCPP_LIBRARY_DIRS}
    ${SYSTEMD_LIBRARY_DIRS}
    ${JIVI_PREFIX}/lib
)

if(NOT EXISTS "${SDBUS_LIBRARY}")
    message(FATAL_ERROR "sdbus-c++ library not found: ${SDBUS_LIBRARY}")
endif()

# Link libraries (objectbox from jivi; sdbus-c++ from pkg-config)
target_link_libraries(${PROJECT_NAME}
    ${JSONCPP_LIBRARIES}
    ${SDBUS_LIBRARY}
    ${SYSTEMD_LIBRARIES}
    ${PAHO_MQTT3AS}
    ${PAHO_MQTTPP3}
    ${JIVI_PREFIX}/lib/libobjectbox.so
    pthread
)

# Compile definitions
target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
)

# Install target
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# Print configuration summary
message(STATUS "")
message(STATUS "=== DeviceManager Build Configuration ===")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "=========================================")
message(STATUS "")
