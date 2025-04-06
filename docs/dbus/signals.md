# DeviceManager D-Bus Signals

> Auto-generated from DeviceManager_DBus_Signal.xml on 2025-04-06 18:06:53

This document describes the D-Bus signals exposed by the DeviceManager service.

## Interface: `com.jibi.DeviceManager.Signal`

### DeviceAdded

**Arguments:**
- `deviceInfoJson`(string)

### DeviceInfoUpdated

**Arguments:**
- `deviceInfoJson`(string)

### DeviceRemoved

**Arguments:**
- `deviceId`(string)

### DeviceRenamed

**Arguments:**
- `deviceId`(string)
- `deviceName`(string)

### DeviceStateNotify

**Arguments:**
- `deviceId`(string)
- `deviceStateJson`(string)

### DeviceStateChanged

**Arguments:**
- `deviceId`(string)
- `deviceStateJson`(string)

### ZigbeePermitJoinCountdown

**Arguments:**
- `permitJoinCountdownSec`(integer)

### MatterPermitJoinCountdown

**Arguments:**
- `permitJoinCountdownSec`(integer)

### ZigbeeStateChanged

**Arguments:**
- `state`(boolean)

### MatterStateChanged

**Arguments:**
- `state`(boolean)

