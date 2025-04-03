.. _com.jibi.DeviceManager.Signal:

=============================
com.jibi.DeviceManager.Signal
=============================

-----------
Description
-----------

.. _com.jibi.DeviceManager.Signal Description:





-------
Signals
-------

.. com.jibi.DeviceManager.Signal Signals:

com.jibi.DeviceManager.Signal::DeviceAdded
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceAdded (
      deviceInfoJson s
    )





deviceInfoJson
  



com.jibi.DeviceManager.Signal::DeviceInfoUpdated
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceInfoUpdated (
      deviceInfoJson s
    )





deviceInfoJson
  



com.jibi.DeviceManager.Signal::DeviceRemoved
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRemoved (
      deviceId s
    )





deviceId
  



com.jibi.DeviceManager.Signal::DeviceRenamed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRenamed (
      deviceId s,
      deviceName s
    )





deviceId
  

deviceName
  



com.jibi.DeviceManager.Signal::DeviceStateNotify
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceStateNotify (
      deviceId s,
      deviceStateJson s
    )





deviceId
  

deviceStateJson
  



com.jibi.DeviceManager.Signal::DeviceStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceStateChanged (
      deviceId s,
      deviceStateJson s
    )





deviceId
  

deviceStateJson
  



com.jibi.DeviceManager.Signal::ZigbeePermitJoinCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ZigbeePermitJoinCountdown (
      permitJoinCountdownSec i
    )





permitJoinCountdownSec
  



com.jibi.DeviceManager.Signal::MatterPermitJoinCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    MatterPermitJoinCountdown (
      permitJoinCountdownSec i
    )





permitJoinCountdownSec
  



com.jibi.DeviceManager.Signal::ZigbeeStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ZigbeeStateChanged (
      state b
    )





state
  



com.jibi.DeviceManager.Signal::MatterStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    MatterStateChanged (
      state b
    )





state
  


