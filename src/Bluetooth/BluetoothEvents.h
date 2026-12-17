#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>

class BluetoothEvents {
 public:
  virtual ~BluetoothEvents() {}

  virtual void onBleInitializationFailed() = 0;
  virtual void onBleInitialized(const std::string& address) = 0;
  virtual void onRscServerInitializationFailed() = 0;
  virtual void onRscServerReady() = 0;
  virtual void onAdvertisingStarted(bool success) = 0;
  virtual void onScanStarted() = 0;
  virtual void onScanResults(int count) = 0;
  virtual void onDeviceDiscovered(const std::string& name,
                                  int rssi,
                                  const std::string& address,
                                  bool advertisesFtms) = 0;
  virtual void onTreadmillConnectionAttempt(const std::string& name) = 0;
  virtual void onTreadmillConnectionFailed() = 0;
  virtual void onFtmsServiceMissing() = 0;
  virtual void onTreadmillDataCharacteristicMissing() = 0;
  virtual void onTreadmillDataNotifiableError() = 0;
  virtual void onTreadmillDataSubscriptionFailed() = 0;
  virtual void onTreadmillDataSubscribed() = 0;
  virtual void onTreadmillDisconnected(int reason) = 0;
  virtual void onNoConnectedTreadmill() = 0;
  virtual void onTreadmillData(const uint8_t* data, size_t length) = 0;
  virtual void onRscClientConnected(const std::string& address) = 0;
  virtual void onRscClientDisconnected(int reason) = 0;
  virtual void onRscFeatureRead(const std::string& address) = 0;
  virtual void onRscSubscription(const std::string& address,
                                 uint16_t value) = 0;
  virtual void onRscNotificationFailed() = 0;
};
