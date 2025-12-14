.. _com.jivi.DeviceManager.Device:

=========================
jivi.DeviceManager.Device
=========================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Device Description:





.. _com.jivi.DeviceManager.Device Methods:

-------
Methods
-------

.. _com.jivi.DeviceManager.Device.GetInfo:

com.jivi.DeviceManager.Device.GetInfo
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetInfo (
      OUT infoJson s
    )





infoJson
  



.. _com.jivi.DeviceManager.Device.GetEndpointIdPathList:

com.jivi.DeviceManager.Device.GetEndpointIdPathList
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetEndpointIdPathList (
      OUT endpointIdPathList a{ss}
    )





endpointIdPathList
  



.. _com.jivi.DeviceManager.Device.SetName:

com.jivi.DeviceManager.Device.SetName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    SetName (
      IN deviceName s,
      OUT resultCode i
    )





deviceName
  

resultCode
  



.. _com.jivi.DeviceManager.Device.GetName:

com.jivi.DeviceManager.Device.GetName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetName (
      OUT deviceName s,
      OUT resultCode i
    )





deviceName
  

resultCode
  


.. _com.jivi.DeviceManager.Device Signals:

-------
Signals
-------

.. _com.jivi.DeviceManager.Device::NameChanged:

com.jivi.DeviceManager.Device::NameChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    NameChanged (
      deviceName s
    )





deviceName
  


