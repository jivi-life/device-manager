.. _com.jivi.DeviceManager.Endpoint:

===========================
jivi.DeviceManager.Endpoint
===========================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Endpoint Description:





.. _com.jivi.DeviceManager.Endpoint Methods:

-------
Methods
-------

.. _com.jivi.DeviceManager.Endpoint.GetInfo:

com.jivi.DeviceManager.Endpoint.GetInfo
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetInfo (
      OUT infoJson s
    )





infoJson
  



.. _com.jivi.DeviceManager.Endpoint.GetState:

com.jivi.DeviceManager.Endpoint.GetState
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetState (
      OUT stateJson s
    )





stateJson
  



.. _com.jivi.DeviceManager.Endpoint.SetState:

com.jivi.DeviceManager.Endpoint.SetState
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    SetState (
      IN stateJson s,
      OUT resultCode i
    )





stateJson
  

resultCode
  



.. _com.jivi.DeviceManager.Endpoint.SetName:

com.jivi.DeviceManager.Endpoint.SetName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    SetName (
      IN deviceName s,
      OUT resultCode i
    )





deviceName
  

resultCode
  



.. _com.jivi.DeviceManager.Endpoint.GetName:

com.jivi.DeviceManager.Endpoint.GetName
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    GetName (
      OUT deviceName s,
      OUT resultCode i
    )





deviceName
  

resultCode
  


.. _com.jivi.DeviceManager.Endpoint Signals:

-------
Signals
-------

.. _com.jivi.DeviceManager.Endpoint::StateNotify:

com.jivi.DeviceManager.Endpoint::StateNotify
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    StateNotify (
      stateJson s
    )





stateJson
  



.. _com.jivi.DeviceManager.Endpoint::StateChanged:

com.jivi.DeviceManager.Endpoint::StateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    StateChanged (
      stateJson s
    )





stateJson
  



.. _com.jivi.DeviceManager.Endpoint::NameChanged:

com.jivi.DeviceManager.Endpoint::NameChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    NameChanged (
      deviceName s
    )





deviceName
  


