#include "BridgeController.h"

#include <Arduino.h>

BridgeController::BridgeController(NimbleBluetoothAdapter& bluetooth,
                                   TreadmillModel& model,
                                   SerialView& view)
    : bluetooth_(bluetooth),
      model_(model),
      view_(view),
      lastReconnectAttempt_(0),
      lastRscDiagnostic_(0),
      initialized_(false) {}

void BridgeController::begin() {
  if (!view_.begin()) return;
  if (!bluetooth_.begin(*this)) return;

  initialized_ = true;
  bluetooth_.startRscAdvertising();
  bluetooth_.scanForTreadmill();
}

void BridgeController::update() {
  if (!initialized_ || bluetooth_.treadmillConnected()) return;

  const unsigned long now = millis();
  if (now - lastReconnectAttempt_ >= 5000) {
    lastReconnectAttempt_ = now;
    bluetooth_.scanForTreadmill();
  }
}

void BridgeController::onBleInitializationFailed() {
  view_.printBleInitializationFailed();
}

void BridgeController::onBleInitialized(const std::string& address) {
  view_.printBleDeviceAddress(address);
}

void BridgeController::onRscServerInitializationFailed() {
  view_.printRscServerInitializationFailed();
}

void BridgeController::onRscServerReady() {
  view_.printRscServerReady();
}

void BridgeController::onAdvertisingStarted(bool success) {
  view_.printAdvertisingStarted(success);
}

void BridgeController::onScanStarted() {
  view_.printScanStarted();
}

void BridgeController::onScanResults(int count) {
  view_.printScanResultCount(count);
}

void BridgeController::onDeviceDiscovered(const std::string& name,
                                          int rssi,
                                          const std::string& address,
                                          bool advertisesFtms) {
  view_.printDiscoveredDevice(name, rssi, address, advertisesFtms);
}

void BridgeController::onTreadmillConnectionAttempt(
    const std::string& name) {
  view_.printTreadmillConnectionAttempt(name);
}

void BridgeController::onTreadmillConnectionFailed() {
  view_.printTreadmillConnectionFailed();
}

void BridgeController::onFtmsServiceMissing() {
  view_.printFtmsServiceMissing();
}

void BridgeController::onTreadmillDataCharacteristicMissing() {
  view_.printTreadmillDataCharacteristicMissing();
}

void BridgeController::onTreadmillDataNotifiableError() {
  view_.printTreadmillDataNotifiableError();
}

void BridgeController::onTreadmillDataSubscriptionFailed() {
  view_.printTreadmillDataSubscriptionFailed();
}

void BridgeController::onTreadmillDataSubscribed() {
  view_.printTreadmillDataSubscribed();
  bluetooth_.startRscAdvertising();
}

void BridgeController::onTreadmillDisconnected(int reason) {
  view_.printTreadmillDisconnected(reason);
  if (!bluetooth_.rscClientConnected()) {
    bluetooth_.startRscAdvertising();
  }
}

void BridgeController::onNoConnectedTreadmill() {
  view_.printNoConnectedTreadmill();
}

void BridgeController::onTreadmillData(const uint8_t* data, size_t length) {
  if (!model_.ingestFtmsPacket(data, length)) {
    view_.printInvalidTreadmillPacket(length);
    return;
  }

  view_.printTreadmillFrame(model_.latestFrame());
  if (model_.shouldNotifyRsc()) {
    const RscMeasurement& measurement = model_.rscMeasurement();
    bluetooth_.notifyRscMeasurement(measurement.payload, measurement.length);
  }

  const unsigned long now = millis();
  if (now - lastRscDiagnostic_ >= 5000) {
    lastRscDiagnostic_ = now;
    const RscMeasurement& measurement = model_.rscMeasurement();
    view_.printRscStatus(bluetooth_.advertising(),
                         bluetooth_.deviceAddress(),
                         bluetooth_.rscClientConnected(),
                         bluetooth_.rscClientSubscribed(),
                         measurement,
                         bluetooth_.notificationsSent(),
                         bluetooth_.notificationsFailed());
  }
}

void BridgeController::onRscClientConnected(const std::string& address) {
  view_.printRscClientConnected(address);
}

void BridgeController::onRscClientDisconnected(int reason) {
  view_.printRscClientDisconnected(reason);
  bluetooth_.startRscAdvertising();
}

void BridgeController::onRscFeatureRead(const std::string& address) {
  view_.printRscFeatureRead(address);
}

void BridgeController::onRscSubscription(const std::string& address,
                                         uint16_t value) {
  view_.printRscSubscription(address, value);
}

void BridgeController::onRscNotificationFailed() {
  view_.printRscNotificationFailed();
}
