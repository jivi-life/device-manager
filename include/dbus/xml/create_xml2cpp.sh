#!/bin/bash

./sdbus-c++-xml2cpp --adapter=DeviceManager_adapter.h DeviceManager.xml
./sdbus-c++-xml2cpp --adapter=Signal_adapter.h DeviceManager.Signal.xml


