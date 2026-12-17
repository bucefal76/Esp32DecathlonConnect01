#pragma once

#include "BluetoothEvents.h"

#include <NimBLEDevice.h>

#include <atomic>

class NimbleBluetoothAdapter;

class RscServerCallbacks : public NimBLEServerCallbacks {
 public:
  explicit RscServerCallbacks(NimbleBluetoothAdapter& adapter);
  void onConnect(NimBLEServer* server, NimBLEConnInfo& connInfo) override;
  void onDisconnect(NimBLEServer* server,
                    NimBLEConnInfo& connInfo,
                    int reason) override;

 private:
  NimbleBluetoothAdapter& adapter_;
};

class RscMeasurementCallbacks : public NimBLECharacteristicCallbacks {
 public:
  explicit RscMeasurementCallbacks(NimbleBluetoothAdapter& adapter);
  void onSubscribe(NimBLECharacteristic* characteristic,
                   NimBLEConnInfo& connInfo,
                   uint16_t subValue) override;

 private:
  NimbleBluetoothAdapter& adapter_;
};

class RscFeatureCallbacks : public NimBLECharacteristicCallbacks {
 public:
  explicit RscFeatureCallbacks(NimbleBluetoothAdapter& adapter);
  void onRead(NimBLECharacteristic* characteristic,
              NimBLEConnInfo& connInfo) override;

 private:
  NimbleBluetoothAdapter& adapter_;
};

class TreadmillClientCallbacks : public NimBLEClientCallbacks {
 public:
  explicit TreadmillClientCallbacks(NimbleBluetoothAdapter& adapter);
  void onDisconnect(NimBLEClient* client, int reason) override;

 private:
  NimbleBluetoothAdapter& adapter_;
};

class NimbleBluetoothAdapter {
 public:
  NimbleBluetoothAdapter();

  bool begin(BluetoothEvents& events);
  void startRscAdvertising();
  void scanForTreadmill();
  void notifyRscMeasurement(const uint8_t* data, size_t length);

  bool treadmillConnected() const;
  bool rscClientConnected() const;
  bool rscClientSubscribed() const;
  bool advertising() const;
  std::string deviceAddress() const;
  uint32_t notificationsSent() const;
  uint32_t notificationsFailed() const;

 private:
  friend class RscServerCallbacks;
  friend class RscMeasurementCallbacks;
  friend class RscFeatureCallbacks;
  friend class TreadmillClientCallbacks;

  BluetoothEvents* events_;
  NimBLEScan* scan_;
  NimBLEClient* treadmillClient_;
  NimBLEServer* rscServer_;
  NimBLERemoteCharacteristic* treadmillDataCharacteristic_;
  NimBLECharacteristic* rscMeasurementCharacteristic_;
  std::atomic<bool> treadmillConnected_;
  std::atomic<bool> rscClientConnected_;
  std::atomic<bool> rscClientSubscribed_;
  uint32_t notificationsSent_;
  uint32_t notificationsFailed_;

  RscServerCallbacks rscServerCallbacks_;
  RscMeasurementCallbacks rscMeasurementCallbacks_;
  RscFeatureCallbacks rscFeatureCallbacks_;
  TreadmillClientCallbacks treadmillClientCallbacks_;

  bool setupRscServer();
  bool connectToFtmsTreadmill(const NimBLEAdvertisedDevice* device);
  void handleRscClientConnected(NimBLEConnInfo& connInfo);
  void handleRscClientDisconnected(int reason);
  void handleRscSubscription(NimBLEConnInfo& connInfo, uint16_t value);
  void handleRscFeatureRead(NimBLEConnInfo& connInfo);
  void handleTreadmillDisconnected(int reason);
};
