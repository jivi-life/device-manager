cmake_minimum_required(VERSION 3.10)
set(CMAKE_CXX_STANDARD 20)

# Set the project name
project(DeviceManager)

# Add include directory for headers
include_directories(${CMAKE_SOURCE_DIR}/include)

# Specify the source files
set(SOURCES
    src/adapter/SerialPort.cpp
    src/adapter/ZigbeeAdapter.cpp
    src/adapter/MTResponse.cpp
    src/adapter/ZigbeeAdapterNV.cpp
    src/adapter/ZigbeeNetworkProcessor.cpp
    src/adapter/MTResponseNV.cpp
    src/controller/ZigbeeController.cpp
    src/controller/DeviceController.cpp
    src/controller/device/EndPoint.cpp
    src/controller/device/Device.cpp
    src/controller/device/ZCLFrame.cpp
    src/controller/device/ZCLFrameResponse.cpp
    src/controller/database/Database.cpp
    src/dbus/DBusReceiver.cpp
    src/dbus/DBusSender.cpp
)
# Add the headers to the project
add_executable(DeviceManager main.cpp ${SOURCES})

# sdbus-c++, sqlite3, SQLiteCpp 라이브러리 찾기
find_package(sdbus-c++ REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(SQLiteCpp REQUIRED)

# sdbus-c++, sqlite3, SQLiteCpp 동적 링크
target_link_libraries(DeviceManager PRIVATE sdbus-c++ SQLite::SQLite3 SQLiteCpp)