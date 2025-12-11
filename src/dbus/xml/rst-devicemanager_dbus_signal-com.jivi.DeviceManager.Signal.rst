.. _com.jivi.DeviceManager.Signal:

=========================
jivi.DeviceManager.Signal
=========================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Signal Description:





.. _com.jivi.DeviceManager.Signal Signals:

-------
Signals
-------

.. _com.jivi.DeviceManager.Signal::DeviceAdded:

com.jivi.DeviceManager.Signal::DeviceAdded
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceAdded (
      deviceInfoJson s
    )





deviceInfoJson
  



.. _com.jivi.DeviceManager.Signal::DeviceInfoUpdated:

com.jivi.DeviceManager.Signal::DeviceInfoUpdated
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceInfoUpdated (
      deviceInfoJson s
    )





deviceInfoJson
  



.. _com.jivi.DeviceManager.Signal::DeviceRemoved:

com.jivi.DeviceManager.Signal::DeviceRemoved
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRemoved (
      deviceId s
    )





deviceId
  



.. _com.jivi.DeviceManager.Signal::DeviceRenamed:

com.jivi.DeviceManager.Signal::DeviceRenamed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceRenamed (
      deviceId s,
      deviceName s
    )





deviceId
  

deviceName
  



.. _com.jivi.DeviceManager.Signal::DeviceStateNotify:

com.jivi.DeviceManager.Signal::DeviceStateNotify
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceStateNotify (
      deviceId s,
      deviceStateJson s
    )





deviceId
  

deviceStateJson
  



.. _com.jivi.DeviceManager.Signal::DeviceStateChanged:

com.jivi.DeviceManager.Signal::DeviceStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    DeviceStateChanged (
      deviceId s,
      deviceStateJson s
    )





deviceId
  

deviceStateJson
  



.. _com.jivi.DeviceManager.Signal::ZigbeePermitJoinCountdown:

com.jivi.DeviceManager.Signal::ZigbeePermitJoinCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ZigbeePermitJoinCountdown (
      permitJoinCountdownSec i
    )





permitJoinCountdownSec
  



.. _com.jivi.DeviceManager.Signal::MatterPairingCountdown:

com.jivi.DeviceManager.Signal::MatterPairingCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    MatterPairingCountdown (
      pairingCountdownSec i
    )





pairingCountdownSec
  



.. _com.jivi.DeviceManager.Signal::ZigbeeStateChanged:

com.jivi.DeviceManager.Signal::ZigbeeStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ZigbeeStateChanged (
      state b
    )





state
  



.. _com.jivi.DeviceManager.Signal::MatterStateChanged:

com.jivi.DeviceManager.Signal::MatterStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    MatterStateChanged (
      state b
    )





state
  


