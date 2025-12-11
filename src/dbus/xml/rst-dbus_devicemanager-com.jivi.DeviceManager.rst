.. _com.jivi.DeviceManager:

==================
jivi.DeviceManager
==================

-----------
Description
-----------

.. _com.jivi.DeviceManager Description:





.. _com.jivi.DeviceManager Methods:

-------
Methods
-------

.. _com.jivi.DeviceManager.GetDeviceIdPathList:

com.jivi.DeviceManager.GetDeviceIdPathList
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetDeviceIdPathList (
      OUT deviceIdPathList a{ss}
    )





deviceIdPathList
  



.. _com.jivi.DeviceManager.RequestDeviceRemove:

com.jivi.DeviceManager.RequestDeviceRemove
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestDeviceRemove (
      IN deviceId s,
      IN forceRemove b,
      IN block b,
      OUT resultCode i
    )





deviceId
  

forceRemove
  

block
  

resultCode
  



.. _com.jivi.DeviceManager.RequestSetDeviceName:

com.jivi.DeviceManager.RequestSetDeviceName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    RequestSetDeviceName (
      IN deviceId s,
      IN deviceName s,
      OUT resultCode i
    )





deviceId
  

deviceName
  

resultCode
  


.. _com.jivi.DeviceManager Signals:

-------
Signals
-------

.. _com.jivi.DeviceManager::DeviceAdded:

com.jivi.DeviceManager::DeviceAdded
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceAdded (
      deviceId s,
      devicePath s
    )





deviceId
  

devicePath
  



.. _com.jivi.DeviceManager::DeviceRemoved:

com.jivi.DeviceManager::DeviceRemoved
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRemoved (
      deviceId s,
      devicePath s
    )





deviceId
  

devicePath
  



.. _com.jivi.DeviceManager::DeviceRenamed:

com.jivi.DeviceManager::DeviceRenamed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRenamed (
      deviceId s,
      deviceName s
    )





deviceId
  

deviceName
  


