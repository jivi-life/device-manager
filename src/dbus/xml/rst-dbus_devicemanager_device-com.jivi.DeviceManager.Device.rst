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
  



.. _com.jivi.DeviceManager.Device.GetState:

com.jivi.DeviceManager.Device.GetState
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetState (
      OUT stateJson s
    )





stateJson
  



.. _com.jivi.DeviceManager.Device.SetState:

com.jivi.DeviceManager.Device.SetState
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    SetState (
      IN stateJson s,
      OUT resultCode i
    )





stateJson
  

resultCode
  


.. _com.jivi.DeviceManager.Device Signals:

-------
Signals
-------

.. _com.jivi.DeviceManager.Device::StateNotify:

com.jivi.DeviceManager.Device::StateNotify
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    StateNotify (
      stateJson s
    )





stateJson
  



.. _com.jivi.DeviceManager.Device::StateChanged:

com.jivi.DeviceManager.Device::StateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    StateChanged (
      stateJson s
    )





stateJson
  



.. _com.jivi.DeviceManager.Device::InfoUpdated:

com.jivi.DeviceManager.Device::InfoUpdated
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    InfoUpdated (
      infoJson s
    )





infoJson
  


