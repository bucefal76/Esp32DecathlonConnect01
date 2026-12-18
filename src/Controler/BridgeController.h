#pragma once

#include "../Bluetooth/BluetoothEvents.h"
#include "../Bluetooth/NimbleBluetoothAdapter.h"
#include "../Model/TreadmillModel.h"
#include "../View/SerialView.h"

/**
 * Coordinates BLE events, treadmill decoding, reconnects, and serial output.
 *
 * This is the application-level event receiver for NimbleBluetoothAdapter.
 */
class BridgeController : public BluetoothEvents {
 public:
  /**
   * Connects the controller to its hardware adapter, data model, and view.
   * @param bluetooth Adapter that performs BLE operations.
   * @param model Model that decodes FTMS data and prepares RSC values.
   * @param view View that formats application output.
   */
  BridgeController(NimbleBluetoothAdapter& bluetooth,
                   TreadmillModel& model,
                   SerialView& view);

  /** Initializes the view and BLE adapter, then starts advertising and scanning. */
  void begin();
  /** Performs periodic treadmill reconnection and diagnostic work. */
  void update();

  /** @copydoc BluetoothEvents::onBleInitializationFailed() */
  void onBleInitializationFailed() override;
  /** @copydoc BluetoothEvents::onBleInitialized(const std::string&) */
  void onBleInitialized(const std::string& address) override;
  /** @copydoc BluetoothEvents::onGapAppearanceSetFailed(int) */
  void onGapAppearanceSetFailed(int errorCode) override;
  /** @copydoc BluetoothEvents::onRscServerInitializationFailed() */
  void onRscServerInitializationFailed() override;
  /** @copydoc BluetoothEvents::onRscServerReady() */
  void onRscServerReady() override;
  /** @copydoc BluetoothEvents::onAdvertisingStarted(bool) */
  void onAdvertisingStarted(bool success) override;
  /** @copydoc BluetoothEvents::onScanStarted() */
  void onScanStarted() override;
  /** @copydoc BluetoothEvents::onScanResults(int) */
  void onScanResults(int count) override;
  /**
   * @copydoc BluetoothEvents::onDeviceDiscovered(const std::string&, int,
   *                                              const std::string&, bool)
   */
  void onDeviceDiscovered(const std::string& name,
                          int rssi,
                          const std::string& address,
                          bool advertisesFtms) override;
  /** @copydoc BluetoothEvents::onTreadmillConnectionAttempt(const std::string&) */
  void onTreadmillConnectionAttempt(const std::string& name) override;
  /** @copydoc BluetoothEvents::onTreadmillConnectionFailed() */
  void onTreadmillConnectionFailed() override;
  /** @copydoc BluetoothEvents::onFtmsServiceMissing() */
  void onFtmsServiceMissing() override;
  /** @copydoc BluetoothEvents::onTreadmillDataCharacteristicMissing() */
  void onTreadmillDataCharacteristicMissing() override;
  /** @copydoc BluetoothEvents::onTreadmillDataNotifiableError() */
  void onTreadmillDataNotifiableError() override;
  /** @copydoc BluetoothEvents::onTreadmillDataSubscriptionFailed() */
  void onTreadmillDataSubscriptionFailed() override;
  /** @copydoc BluetoothEvents::onTreadmillDataSubscribed() */
  void onTreadmillDataSubscribed() override;
  /** @copydoc BluetoothEvents::onTreadmillDisconnected(int) */
  void onTreadmillDisconnected(int reason) override;
  /** @copydoc BluetoothEvents::onNoConnectedTreadmill() */
  void onNoConnectedTreadmill() override;
  /**
   * Decodes the FTMS packet, prints its data, and forwards its RSC payload.
   * @param data Pointer to the received packet bytes.
   * @param length Number of bytes in the packet.
   */
  void onTreadmillData(const uint8_t* data, size_t length) override;
  /** @copydoc BluetoothEvents::onRscClientConnected(const std::string&) */
  void onRscClientConnected(const std::string& address) override;
  /** @copydoc BluetoothEvents::onRscClientDisconnected(int) */
  void onRscClientDisconnected(int reason) override;
  /** @copydoc BluetoothEvents::onRscFeatureRead(const std::string&) */
  void onRscFeatureRead(const std::string& address) override;
  /** @copydoc BluetoothEvents::onRscSubscription(const std::string&, uint16_t) */
  void onRscSubscription(const std::string& address,
                         uint16_t value) override;
  /** @copydoc BluetoothEvents::onRscNotificationFailed() */
  void onRscNotificationFailed() override;

 private:
  NimbleBluetoothAdapter& m_Bluetooth;  ///< BLE adapter controlled by this class.
  TreadmillModel& m_Model;  ///< FTMS/RSC data model used for treadmill packets.
  SerialView& m_View;  ///< Output view used to report events and data.
  unsigned long m_LastReconnectAttempt;  ///< Millisecond time of the last scan attempt.
  unsigned long m_LastRscDiagnostic;  ///< Millisecond time of the last RSC status report.
  bool m_Initialized;  ///< True after view and adapter initialization succeed.
};
