.. _com.jivi.DeviceManager.Signal:

=============================
com.jivi.DeviceManager.Signal
=============================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Signal Description:





-------
Signals
-------

.. com.jivi.DeviceManager.Signal Signals:

com.jivi.DeviceManager.Signal::DeviceAdded
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceAdded (
      deviceInfoJson s
    )





deviceInfoJson
  



com.jivi.DeviceManager.Signal::DeviceInfoUpdated
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceInfoUpdated (
      deviceInfoJson s
    )





deviceInfoJson
  



com.jivi.DeviceManager.Signal::DeviceRemoved
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRemoved (
      deviceId s
    )





deviceId
  



com.jivi.DeviceManager.Signal::DeviceRenamed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRenamed (
      deviceId s,
      deviceName s
    )





deviceId
  

deviceName
  



com.jivi.DeviceManager.Signal::DeviceStateNotify
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceStateNotify (
      deviceId s,
      deviceStateJson s
    )





deviceId
  

deviceStateJson
  



com.jivi.DeviceManager.Signal::DeviceStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceStateChanged (
      deviceId s,
      deviceStateJson s
    )





deviceId
  

deviceStateJson
  



com.jivi.DeviceManager.Signal::ZigbeePermitJoinCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ZigbeePermitJoinCountdown (
      permitJoinCountdownSec i
    )





permitJoinCountdownSec
  



com.jivi.DeviceManager.Signal::MatterPairingCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    MatterPairingCountdown (
      pairingCountdownSec i
    )





pairingCountdownSec
  



com.jivi.DeviceManager.Signal::ZigbeeStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ZigbeeStateChanged (
      state b
    )





state
  



com.jivi.DeviceManager.Signal::MatterStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    MatterStateChanged (
      state b
    )





state
  


