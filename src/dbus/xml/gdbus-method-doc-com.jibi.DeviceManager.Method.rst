.. _com.jibi.DeviceManager.Method:

=============================
com.jibi.DeviceManager.Method
=============================

-----------
Description
-----------

.. _com.jibi.DeviceManager.Method Description:





-------
Methods
-------

.. com.jibi.DeviceManager.Method Methods:

com.jibi.DeviceManager.Method.GetDeviceIdNameList
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceIdNameList (
      OUT deviceIdNameList a{ss}
    )







com.jibi.DeviceManager.Method.GetDeviceInfo
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceInfo (
      IN deviceIdOrName s,
      OUT deviceInfoJson s
    )





deviceIdOrName
  



com.jibi.DeviceManager.Method.RequestSetDevice
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestSetDevice (
      IN deviceIdOrName s,
      IN setCommandJson s,
      OUT resultCode i
    )





deviceIdOrName
  

setCommandJson
  



com.jibi.DeviceManager.Method.RequestDeviceRemove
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
  



com.jibi.DeviceManager.Method.RequestSetDeviceName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestSetDeviceName (
      IN deviceId s,
      IN deviceName s,
      OUT resultCode i
    )





deviceId
  

deviceName
  



com.jibi.DeviceManager.Method.RequestZigbeePermitJoin
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestZigbeePermitJoin (
      IN time i,
      OUT resultCode i
    )





time
  



com.jibi.DeviceManager.Method.RequestZigbeePermitJoinStop
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestZigbeePermitJoinStop (
      OUT resultCode i
    )







com.jibi.DeviceManager.Method.RequestMatterPermitJoin
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestMatterPermitJoin (
      IN time i,
      OUT resultCode i
    )





time
  



com.jibi.DeviceManager.Method.RequestMatterPermitJoinStop
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestMatterPermitJoinStop (
      OUT resultCode i
    )






