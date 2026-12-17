#pragma once

#include "../Model/TreadmillModel.h"

#include <stdint.h>
#include <string>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class SerialView {
 public:
  SerialView();
  bool begin();

  void printBleInitializationFailed();
  void printBleDeviceAddress(const std::string& address);
  void printRscServerInitializationFailed();
  void printRscServerReady();
  void printAdvertisingStarted(bool success);
  void printScanStarted();
  void printScanResultCount(int count);
  void printDiscoveredDevice(const std::string& name,
                             int rssi,
                             const std::string& address,
                             bool advertisesFtms);
  void printTreadmillConnectionAttempt(const std::string& name);
  void printTreadmillConnectionFailed();
  void printFtmsServiceMissing();
  void printTreadmillDataCharacteristicMissing();
  void printTreadmillDataNotifiableError();
  void printTreadmillDataSubscriptionFailed();
  void printTreadmillDataSubscribed();
  void printTreadmillDisconnected(int reason);
  void printNoConnectedTreadmill();

  void printRscClientConnected(const std::string& address);
  void printRscClientDisconnected(int reason);
  void printRscFeatureRead(const std::string& address);
  void printRscSubscription(const std::string& address, uint16_t value);
  void printRscNotificationFailed();
  void printRscStatus(bool advertising,
                      const std::string& address,
                      bool clientConnected,
                      bool subscribed,
                      const RscMeasurement& measurement,
                      uint32_t notificationsSent,
                      uint32_t notificationsFailed);

  void printInvalidTreadmillPacket(size_t length);
  void printTreadmillFrame(const TreadmillFrame& frame);

 private:
  SemaphoreHandle_t mutex_;
};
