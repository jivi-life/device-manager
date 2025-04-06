# DeviceManager D-Bus Methods

> Auto-generated from DeviceManager_DBus_Method.xml on 2025-04-06 18:06:53

This document describes the D-Bus methods exposed by the DeviceManager service.

## Interface: `com.jibi.DeviceManager.Method`

### GetDeviceIdNameList

**Output Arguments:**
- `deviceIdNameList` <span style="color:red">→</span> (dictionary of strings)

### GetDeviceInfo

**Input Arguments:**
- `deviceIdOrName` <span style="color:green">←</span> (string)

**Output Arguments:**
- `deviceInfoJson` <span style="color:red">→</span> (string)

### RequestSetDevice

**Input Arguments:**
- `deviceIdOrName` <span style="color:green">←</span> (string)
- `setCommandJson` <span style="color:green">←</span> (string)

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

### RequestDeviceRemove

**Input Arguments:**
- `deviceIdOrName` <span style="color:green">←</span> (string)
- `forceRemove` <span style="color:green">←</span> (boolean)
- `block` <span style="color:green">←</span> (boolean)

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

### RequestSetDeviceName

**Input Arguments:**
- `deviceId` <span style="color:green">←</span> (string)
- `deviceName` <span style="color:green">←</span> (string)

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

### RequestZigbeePermitJoin

**Input Arguments:**
- `time` <span style="color:green">←</span> (integer)

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

### RequestZigbeePermitJoinStop

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

### RequestMatterPermitJoin

**Input Arguments:**
- `time` <span style="color:green">←</span> (integer)

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

### RequestMatterPermitJoinStop

**Output Arguments:**
- `resultCode` <span style="color:red">→</span> (integer)

