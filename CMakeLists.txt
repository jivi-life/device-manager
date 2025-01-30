cmake_minimum_required(VERSION 3.10)
set(CMAKE_CXX_STANDARD 20)

# Set the project name
project(DeviceManager)

# Add include directory for headers
include_directories(${CMAKE_SOURCE_DIR}/include)

# Specify the source files
set(SOURCES
    main.cpp
    src/dbus/DBusSender.cpp
    src/dbus/DBusReceiver.cpp
    src/adapter/MqttAdapter.cpp
    src/controller/ZigbeeController.cpp
    src/controller/DeviceManager.cpp
    src/controller/device/ZigbeeDevice.cpp
    src/controller/device/ZigbeeExposesHandler.cpp
    src/controller/database/Database.cpp
    src/controller/database/DeviceDAO.cpp
)

# Add the headers to the project
add_executable(devicemanager ${SOURCES})

# sdbus-c++, sqlite3, SQLiteCpp 라이브러리 찾기
find_package(sdbus-c++ REQUIRED)
find_package(SQLite3 REQUIRED)
# find_package(SQLiteCpp REQUIRED)
add_subdirectory(include/SQLiteCpp)
find_package(PahoMqttCpp REQUIRED)

# sdbus-c++, sqlite3, SQLiteCpp 동적 링크
target_link_libraries(devicemanager PRIVATE sdbus-c++ SQLite::SQLite3 SQLiteCpp PahoMqttCpp::paho-mqttpp3 sqlite3)