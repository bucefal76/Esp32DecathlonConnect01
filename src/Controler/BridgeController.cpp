#include "Controler/BridgeController.h"

#include <Arduino.h>

BridgeController::BridgeController(NimbleBluetoothAdapter &bluetooth,
                                   TreadmillModel &model,
                                   SerialView &view)
    : m_Bluetooth(bluetooth),
      m_Model(model),
      m_View(view),
      m_LastReconnectAttempt(0),
      m_LastRscDiagnostic(0),
      m_Initialized(false) {}

void BridgeController::begin()
{
  if (!m_View.begin())
    return;
  if (!m_Bluetooth.begin(*this))
    return;

  m_Initialized = true;
  m_Bluetooth.startRscAdvertising();
  m_Bluetooth.scanForTreadmill();
}

void BridgeController::update()
{
  if (!m_Initialized || m_Bluetooth.treadmillConnected())
    return;

  const unsigned long now = millis();
  if (now - m_LastReconnectAttempt >= 5000)
  {
    m_LastReconnectAttempt = now;
    m_Bluetooth.scanForTreadmill();
  }
}

void BridgeController::onBleInitializationFailed()
{
  m_View.printBleInitializationFailed();
}

void BridgeController::onBleInitialized(const std::string &address)
{
  m_View.printBleDeviceAddress(address);
}

void BridgeController::onGapAppearanceSetFailed(int errorCode)
{
  m_View.printGapAppearanceSetFailed(errorCode);
}

void BridgeController::onRscServerInitializationFailed()
{
  m_View.printRscServerInitializationFailed();
}

void BridgeController::onRscServerReady()
{
  m_View.printRscServerReady();
}

void BridgeController::onAdvertisingStarted(bool success)
{
  m_View.printAdvertisingStarted(success);
}

void BridgeController::onScanStarted()
{
  m_View.printScanStarted();
}

void BridgeController::onScanResults(int count)
{
  m_View.printScanResultCount(count);
}

void BridgeController::onDeviceDiscovered(const std::string &name,
                                          int rssi,
                                          const std::string &address,
                                          bool advertisesFtms)
{
  m_View.printDiscoveredDevice(name, rssi, address, advertisesFtms);
}

void BridgeController::onTreadmillConnectionAttempt(
    const std::string &name)
{
  m_View.printTreadmillConnectionAttempt(name);
}

void BridgeController::onTreadmillConnectionFailed()
{
  m_View.printTreadmillConnectionFailed();
}

void BridgeController::onFtmsServiceMissing()
{
  m_View.printFtmsServiceMissing();
}

void BridgeController::onTreadmillDataCharacteristicMissing()
{
  m_View.printTreadmillDataCharacteristicMissing();
}

void BridgeController::onTreadmillDataNotifiableError()
{
  m_View.printTreadmillDataNotifiableError();
}

void BridgeController::onTreadmillDataSubscriptionFailed()
{
  m_View.printTreadmillDataSubscriptionFailed();
}

void BridgeController::onTreadmillDataSubscribed()
{
  m_View.printTreadmillDataSubscribed();
  m_Bluetooth.startRscAdvertising();
}

void BridgeController::onTreadmillDisconnected(int reason)
{
  m_View.printTreadmillDisconnected(reason);

  if (!m_Bluetooth.rscClientConnected())
  {
    m_Bluetooth.startRscAdvertising();
  }
}

void BridgeController::onNoConnectedTreadmill()
{
  m_View.printNoConnectedTreadmill();
}

void BridgeController::onTreadmillData(const uint8_t *data, size_t length)
{
  if (!m_Model.ingestFtmsPacket(data, length))
  {
    m_View.printInvalidTreadmillPacket(length);
    return;
  }

  m_View.printTreadmillFrame(m_Model.latestFrame());
#ifndef AMAZFIT_SUPPORT
  if (m_Model.shouldNotifyRsc())
  {
    const RscMeasurement &measurement = m_Model.rscMeasurement();
    m_Bluetooth.notifyRscMeasurement(measurement.payload, measurement.length);
  }
#else
  if (m_Model.shouldNotifyCps())
  {
    const CpsMeasurement &measurement = m_Model.cpsMeasurement();
    m_Bluetooth.notifyCpsMeasurement(measurement.payload, measurement.length);
  }
#endif

  const unsigned long now = millis();
  if (now - m_LastRscDiagnostic >= 5000)
  {
    m_LastRscDiagnostic = now;
#ifndef AMAZFIT_SUPPORT
    const RscMeasurement &measurement = m_Model.rscMeasurement();
    m_View.printRscStatus(m_Bluetooth.advertising(),
                          m_Bluetooth.deviceAddress(),
                          m_Bluetooth.rscClientConnected(),
                          m_Bluetooth.rscClientSubscribed(),
                          measurement,
                          m_Bluetooth.notificationsSent(),
                          m_Bluetooth.notificationsFailed());
#endif
  }
}

void BridgeController::onRscClientConnected(const std::string &address)
{
  m_View.printRscClientConnected(address);
}

void BridgeController::onRscClientDisconnected(int reason)
{
  m_View.printRscClientDisconnected(reason);
  m_Bluetooth.startRscAdvertising();
}

void BridgeController::onRscFeatureRead(const std::string &address)
{
  m_View.printRscFeatureRead(address);
}

void BridgeController::onRscSubscription(const std::string &address,
                                         uint16_t value)
{
  m_View.printRscSubscription(address, value);
}

void BridgeController::onRscNotificationFailed()
{
  m_View.printRscNotificationFailed();
}
