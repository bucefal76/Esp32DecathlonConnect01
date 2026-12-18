#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>

/**
 * Receives lifecycle and data events from the Bluetooth adapter.
 *
 * Implementations decide how each event is handled, keeping BLE operations
 * independent of application control flow and presentation.
 */
class BluetoothEvents {
 public:
  /** Allows deletion through the event interface. */
  virtual ~BluetoothEvents() {}

  /** Reports that NimBLE could not be initialized. */
  virtual void onBleInitializationFailed() = 0;
  /** Reports successful BLE initialization. @param address This device's BLE address. */
  virtual void onBleInitialized(const std::string& address) = 0;
  /**
   * Reports failure to set the GAP Appearance characteristic.
   * @param errorCode NimBLE host error code.
   */
  virtual void onGapAppearanceSetFailed(int errorCode) = 0;
  /** Reports that the RSC GATT server could not be initialized. */
  virtual void onRscServerInitializationFailed() = 0;
  /** Reports that the RSC GATT service and characteristics are ready. */
  virtual void onRscServerReady() = 0;
  /** Reports the result of starting RSC advertising. @param success True if advertising started. */
  virtual void onAdvertisingStarted(bool success) = 0;
  /** Reports that a treadmill scan has begun. */
  virtual void onScanStarted() = 0;
  /**
   * Reports the number of devices returned by a scan.
   * @param count Number of discovered devices.
   */
  virtual void onScanResults(int count) = 0;
  /**
   * Reports a discovered BLE device.
   * @param name Advertised name, which may be empty.
   * @param rssi Signal strength in dBm.
   * @param address Device BLE address.
   * @param advertisesFtms True if the device advertises the FTMS service.
   */
  virtual void onDeviceDiscovered(const std::string& name,
                                  int rssi,
                                  const std::string& address,
                                  bool advertisesFtms) = 0;
  /** Reports an attempt to connect to a treadmill. @param name Advertised treadmill name. */
  virtual void onTreadmillConnectionAttempt(const std::string& name) = 0;
  /** Reports that a treadmill connection attempt failed. */
  virtual void onTreadmillConnectionFailed() = 0;
  /** Reports that the connected device does not provide the FTMS service. */
  virtual void onFtmsServiceMissing() = 0;
  /** Reports that the FTMS Treadmill Data characteristic is missing. */
  virtual void onTreadmillDataCharacteristicMissing() = 0;
  /** Reports that Treadmill Data does not support notifications. */
  virtual void onTreadmillDataNotifiableError() = 0;
  /** Reports that subscribing to Treadmill Data notifications failed. */
  virtual void onTreadmillDataSubscriptionFailed() = 0;
  /** Reports that the adapter subscribed to Treadmill Data notifications. */
  virtual void onTreadmillDataSubscribed() = 0;
  /** Reports treadmill disconnection. @param reason NimBLE disconnect reason code. */
  virtual void onTreadmillDisconnected(int reason) = 0;
  /** Reports that the scan ended without a connected treadmill. */
  virtual void onNoConnectedTreadmill() = 0;
  /**
   * Delivers a notification from the FTMS Treadmill Data characteristic.
   * @param data Pointer to the received packet bytes.
   * @param length Number of bytes in the packet.
   */
  virtual void onTreadmillData(const uint8_t* data, size_t length) = 0;
  /** Reports an RSC client connection. @param address Connected client's BLE address. */
  virtual void onRscClientConnected(const std::string& address) = 0;
  /** Reports RSC client disconnection. @param reason NimBLE disconnect reason code. */
  virtual void onRscClientDisconnected(int reason) = 0;
  /**
   * Reports that the RSC Feature characteristic was read.
   * @param address Reading client's BLE address.
   */
  virtual void onRscFeatureRead(const std::string& address) = 0;
  /**
   * Reports an RSC Measurement subscription change.
   * @param address Client's BLE address.
   * @param value Raw CCCD subscription value.
   */
  virtual void onRscSubscription(const std::string& address,
                                 uint16_t value) = 0;
  /** Reports failure to send an RSC Measurement notification. */
  virtual void onRscNotificationFailed() = 0;
};
