.. _com.jivi.DeviceManager.Method:

=============================
com.jivi.DeviceManager.Method
=============================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Method Description:





-------
Methods
-------

.. com.jivi.DeviceManager.Method Methods:

com.jivi.DeviceManager.Method.GetDeviceIdNameList
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceIdNameList (
      OUT deviceIdNameList a{ss}
    )







com.jivi.DeviceManager.Method.GetDeviceInfo
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceInfo (
      IN deviceIdOrName s,
      OUT deviceInfoJson s
    )





deviceIdOrName
  



com.jivi.DeviceManager.Method.GetDeviceState
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceState (
      IN deviceIdOrName s,
      OUT deviceStateJson s
    )





deviceIdOrName
  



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
  



com.jivi.DeviceManager.Method.RequestZigbeePermitJoin
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestZigbeePermitJoin (
      IN time i,
      OUT resultCode i
    )





time
  



com.jivi.DeviceManager.Method.RequestZigbeePermitJoinStop
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestZigbeePermitJoinStop (
      OUT resultCode i
    )







com.jivi.DeviceManager.Method.RequestMatterPairing
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestMatterPairing (
      IN setupPayload s,
      OUT resultCode i
    )





setupPayload
  



com.jivi.DeviceManager.Method.RequestMatterPairingStop
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestMatterPairingStop (
      OUT resultCode i
    )






