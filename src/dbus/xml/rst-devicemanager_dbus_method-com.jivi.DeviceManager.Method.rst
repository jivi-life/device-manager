.. _com.jivi.DeviceManager.Method:

=========================
jivi.DeviceManager.Method
=========================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Method Description:





.. _com.jivi.DeviceManager.Method Methods:

-------
Methods
-------

.. _com.jivi.DeviceManager.Method.GetDeviceIdNameList:

com.jivi.DeviceManager.Method.GetDeviceIdNameList
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceIdNameList (
      OUT deviceIdNameList a{ss}
    )





deviceIdNameList
  



.. _com.jivi.DeviceManager.Method.GetDeviceInfo:

com.jivi.DeviceManager.Method.GetDeviceInfo
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceInfo (
      IN deviceIdOrName s,
      OUT deviceInfoJson s
    )





deviceIdOrName
  

deviceInfoJson
  



.. _com.jivi.DeviceManager.Method.GetDeviceState:

com.jivi.DeviceManager.Method.GetDeviceState
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceState (
      IN deviceIdOrName s,
      OUT deviceStateJson s
    )





deviceIdOrName
  

deviceStateJson
  



.. _com.jivi.DeviceManager.Method.RequestSetDevice:

com.jivi.DeviceManager.Method.RequestSetDevice
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestSetDevice (
      IN deviceIdOrName s,
      IN setCommandJson s,
      OUT resultCode i
    )





deviceIdOrName
  

setCommandJson
  

resultCode
  



.. _com.jivi.DeviceManager.Method.RequestDeviceRemove:

com.jivi.DeviceManager.Method.RequestDeviceRemove
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestDeviceRemove (
      IN deviceIdOrName s,
      IN forceRemove b,
      IN block b,
      OUT resultCode i
    )





deviceIdOrName
  

forceRemove
  

block
  

resultCode
  



.. _com.jivi.DeviceManager.Method.RequestSetDeviceName:

com.jivi.DeviceManager.Method.RequestSetDeviceName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestSetDeviceName (
      IN deviceId s,
      IN deviceName s,
      OUT resultCode i
    )





deviceId
  

deviceName
  

resultCode
  



.. _com.jivi.DeviceManager.Method.RequestZigbeePermitJoin:

com.jivi.DeviceManager.Method.RequestZigbeePermitJoin
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestZigbeePermitJoin (
      IN time i,
      OUT resultCode i
    )





time
  

resultCode
  



.. _com.jivi.DeviceManager.Method.RequestZigbeePermitJoinStop:

com.jivi.DeviceManager.Method.RequestZigbeePermitJoinStop
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestZigbeePermitJoinStop (
      OUT resultCode i
    )





resultCode
  



.. _com.jivi.DeviceManager.Method.RequestMatterPairing:

com.jivi.DeviceManager.Method.RequestMatterPairing
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestMatterPairing (
      IN setupPayload s,
      OUT resultCode i
    )





setupPayload
  

resultCode
  



.. _com.jivi.DeviceManager.Method.RequestMatterPairingStop:

com.jivi.DeviceManager.Method.RequestMatterPairingStop
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestMatterPairingStop (
      OUT resultCode i
    )





resultCode
  


