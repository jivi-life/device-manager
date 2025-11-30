cmake_minimum_required(VERSION 3.16)
project(devicemanager VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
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
pkg_check_modules(GLIB REQUIRED glib-2.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
pkg_check_modules(GOBJECT REQUIRED gobject-2.0)

# Find systemd
pkg_check_modules(SYSTEMD REQUIRED libsystemd)

# Paho MQTT libraries (system installed)
find_library(PAHO_MQTT3AS paho-mqtt3as REQUIRED)
find_library(PAHO_MQTTPP3 paho-mqttpp3 REQUIRED)

# ObjectBox - add as subdirectory
add_subdirectory(src/common/objectbox-c)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/common/jsoncpp/include
    ${CMAKE_SOURCE_DIR}/src/common/objectbox-c/include
    ${CMAKE_SOURCE_DIR}/src/common/objectbox-c/external
    ${GLIB_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GOBJECT_INCLUDE_DIRS}
    ${SYSTEMD_INCLUDE_DIRS}
)

# GLib/GIO specific include path for gio-unix
execute_process(
    COMMAND ${PKG_CONFIG_EXECUTABLE} --variable=includedir gio-unix-2.0
    OUTPUT_VARIABLE GIO_UNIX_INCLUDE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(GIO_UNIX_INCLUDE_DIR)
    include_directories(${GIO_UNIX_INCLUDE_DIR}/gio-unix-2.0)
endif()

# JsonCpp source files (using local copy)
set(JSONCPP_SOURCES
    src/common/jsoncpp/src/lib_json/json_reader.cpp
    src/common/jsoncpp/src/lib_json/json_value.cpp
    src/common/jsoncpp/src/lib_json/json_writer.cpp
)

# Source files
set(SOURCES
    src/main.cpp
    src/DeviceManager.cpp
    
    # JsonCpp
    ${JSONCPP_SOURCES}
    
    # DBus
    src/dbus/DBusSignalEmitter.cpp
    src/dbus/DBusMethodHandler.cpp
    src/dbus/gdbus-codegen-method.c
    src/dbus/gdbus-codegen-signal.c
    
    # MQTT
    src/mqtt/MqttAdapter.cpp
    
    # Controller
    src/controller/BaseController.cpp
    src/controller/ZigbeeController.cpp
    src/controller/MatterController.cpp
    
    # Device
    src/controller/device/ZigbeeDevice.cpp
    src/controller/device/ZigbeeChildDevice.cpp
    
    # Device Expose
    src/controller/device/expose/ZigbeeExpose.cpp
    src/controller/device/expose/ZigbeeExposeNumeric.cpp
    src/controller/device/expose/ZigbeeExposeBinary.cpp
    src/controller/device/expose/ZigbeeExposeEnum.cpp
    src/controller/device/expose/ZigbeeExposeComposite.cpp
    src/controller/device/expose/ZigbeeExposeList.cpp
    src/controller/device/expose/ZigbeeExposeText.cpp
    src/controller/device/expose/ZigbeeExposeSwitch.cpp
    src/controller/device/expose/ZigbeeExposeLock.cpp
    src/controller/device/expose/ZigbeeExposeLight.cpp
    src/controller/device/expose/ZigbeeExposeCover.cpp
    src/controller/device/expose/ZigbeeExposeFan.cpp
    src/controller/device/expose/ZigbeeExposeClimate.cpp
    src/controller/device/expose/ZigbeeExposeUtils.cpp
    
    # Database
    src/controller/database/Database.cpp
    src/controller/database/DeviceDAO.cpp
    src/controller/database/device.obx.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link directories
link_directories(
    ${GLIB_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GOBJECT_LIBRARY_DIRS}
    ${SYSTEMD_LIBRARY_DIRS}
)

# Link libraries
target_link_libraries(${PROJECT_NAME}
    ${GLIB_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GOBJECT_LIBRARIES}
    ${SYSTEMD_LIBRARIES}
    ${PAHO_MQTT3AS}
    ${PAHO_MQTTPP3}
    objectbox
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
