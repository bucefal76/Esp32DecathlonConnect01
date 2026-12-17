#pragma once

#include "../Bluetooth/BluetoothEvents.h"
#include "../Bluetooth/NimbleBluetoothAdapter.h"
#include "../Model/TreadmillModel.h"
#include "../View/SerialView.h"

class BridgeController : public BluetoothEvents {
 public:
  BridgeController(NimbleBluetoothAdapter& bluetooth,
                   TreadmillModel& model,
                   SerialView& view);

  void begin();
  void update();

  void onBleInitializationFailed() override;
  void onBleInitialized(const std::string& address) override;
  void onRscServerInitializationFailed() override;
  void onRscServerReady() override;
  void onAdvertisingStarted(bool success) override;
  void onScanStarted() override;
  void onScanResults(int count) override;
  void onDeviceDiscovered(const std::string& name,
                          int rssi,
                          const std::string& address,
                          bool advertisesFtms) override;
  void onTreadmillConnectionAttempt(const std::string& name) override;
  void onTreadmillConnectionFailed() override;
  void onFtmsServiceMissing() override;
  void onTreadmillDataCharacteristicMissing() override;
  void onTreadmillDataNotifiableError() override;
  void onTreadmillDataSubscriptionFailed() override;
  void onTreadmillDataSubscribed() override;
  void onTreadmillDisconnected(int reason) override;
  void onNoConnectedTreadmill() override;
  void onTreadmillData(const uint8_t* data, size_t length) override;
  void onRscClientConnected(const std::string& address) override;
  void onRscClientDisconnected(int reason) override;
  void onRscFeatureRead(const std::string& address) override;
  void onRscSubscription(const std::string& address,
                         uint16_t value) override;
  void onRscNotificationFailed() override;

 private:
  NimbleBluetoothAdapter& bluetooth_;
  TreadmillModel& model_;
  SerialView& view_;
  unsigned long lastReconnectAttempt_;
  unsigned long lastRscDiagnostic_;
  bool initialized_;
};
