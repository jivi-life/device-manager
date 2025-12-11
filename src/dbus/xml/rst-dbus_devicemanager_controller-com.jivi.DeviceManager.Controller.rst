.. _com.jivi.DeviceManager.Controller:

=============================
jivi.DeviceManager.Controller
=============================

-----------
Description
-----------

.. _com.jivi.DeviceManager.Controller Description:





.. _com.jivi.DeviceManager.Controller Methods:

-------
Methods
-------

.. _com.jivi.DeviceManager.Controller.StartPairing:

com.jivi.DeviceManager.Controller.StartPairing
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    StartPairing (
      IN time i,
      OUT resultCode i
    )





time
  

resultCode
  



.. _com.jivi.DeviceManager.Controller.StopPairing:

com.jivi.DeviceManager.Controller.StopPairing
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    StopPairing (
      OUT resultCode i
    )





resultCode
  


.. _com.jivi.DeviceManager.Controller Signals:

-------
Signals
-------

.. _com.jivi.DeviceManager.Controller::PairingCountdown:

com.jivi.DeviceManager.Controller::PairingCountdown
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    PairingCountdown (
      pairingCountdownSec i
    )





pairingCountdownSec
  



.. _com.jivi.DeviceManager.Controller::ControllerStateChanged:

com.jivi.DeviceManager.Controller::ControllerStateChanged
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

::

    ControllerStateChanged (
      state b
    )





state
  


