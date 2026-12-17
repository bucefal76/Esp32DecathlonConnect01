#include "NimbleBluetoothAdapter.h"

RscServerCallbacks::RscServerCallbacks(NimbleBluetoothAdapter& adapter)
    : adapter_(adapter) {}

void RscServerCallbacks::onConnect(NimBLEServer*, NimBLEConnInfo& connInfo) {
  adapter_.handleRscClientConnected(connInfo);
}

void RscServerCallbacks::onDisconnect(NimBLEServer*,
                                      NimBLEConnInfo&,
                                      int reason) {
  adapter_.handleRscClientDisconnected(reason);
}

RscMeasurementCallbacks::RscMeasurementCallbacks(
    NimbleBluetoothAdapter& adapter)
    : adapter_(adapter) {}

void RscMeasurementCallbacks::onSubscribe(NimBLECharacteristic*,
                                         NimBLEConnInfo& connInfo,
                                         uint16_t subValue) {
  adapter_.handleRscSubscription(connInfo, subValue);
}

RscFeatureCallbacks::RscFeatureCallbacks(NimbleBluetoothAdapter& adapter)
    : adapter_(adapter) {}

void RscFeatureCallbacks::onRead(NimBLECharacteristic*,
                                NimBLEConnInfo& connInfo) {
  adapter_.handleRscFeatureRead(connInfo);
}

TreadmillClientCallbacks::TreadmillClientCallbacks(
    NimbleBluetoothAdapter& adapter)
    : adapter_(adapter) {}

void TreadmillClientCallbacks::onDisconnect(NimBLEClient*, int reason) {
  adapter_.handleTreadmillDisconnected(reason);
}

NimbleBluetoothAdapter::NimbleBluetoothAdapter()
    : events_(nullptr),
      scan_(nullptr),
      treadmillClient_(nullptr),
      rscServer_(nullptr),
      treadmillDataCharacteristic_(nullptr),
      rscMeasurementCharacteristic_(nullptr),
      treadmillConnected_(false),
      rscClientConnected_(false),
      rscClientSubscribed_(false),
      notificationsSent_(0),
      notificationsFailed_(0),
      rscServerCallbacks_(*this),
      rscMeasurementCallbacks_(*this),
      rscFeatureCallbacks_(*this),
      treadmillClientCallbacks_(*this) {}

bool NimbleBluetoothAdapter::begin(BluetoothEvents& events) {
  events_ = &events;
  if (!NimBLEDevice::init("ESP32 Treadmill Foot Pod")) {
    events_->onBleInitializationFailed();
    return false;
  }
  events_->onBleInitialized(deviceAddress());

  if (!setupRscServer()) {
    events_->onRscServerInitializationFailed();
    return false;
  }
  events_->onRscServerReady();

  scan_ = NimBLEDevice::getScan();
  scan_->setInterval(100);
  scan_->setWindow(99);
  return true;
}

bool NimbleBluetoothAdapter::setupRscServer() {
  rscServer_ = NimBLEDevice::createServer();
  rscServer_->setCallbacks(&rscServerCallbacks_);

  NimBLEService* rscService = rscServer_->createService("1814");
  NimBLECharacteristic* featureCharacteristic =
      rscService->createCharacteristic("2A54", NIMBLE_PROPERTY::READ);
  featureCharacteristic->setCallbacks(&rscFeatureCallbacks_);
  rscMeasurementCharacteristic_ =
      rscService->createCharacteristic("2A53", NIMBLE_PROPERTY::NOTIFY, 8);
  rscMeasurementCharacteristic_->setCallbacks(&rscMeasurementCallbacks_);

  const uint8_t features[2] = {0x06, 0x00};
  featureCharacteristic->setValue(features, sizeof(features));

  if (!rscServer_->start()) return false;

  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  advertising->setName("ESP32 Treadmill Foot Pod");
  advertising->setAppearance(0x0440);
  advertising->addServiceUUID("1814");
  advertising->enableScanResponse(true);
  return true;
}

void NimbleBluetoothAdapter::startRscAdvertising() {
  if (rscClientConnected_.load()) return;

  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  if (advertising->isAdvertising()) return;

  events_->onAdvertisingStarted(advertising->start());
}

void NimbleBluetoothAdapter::scanForTreadmill() {
  events_->onScanStarted();
  scan_->setActiveScan(true);
  NimBLEScanResults results = scan_->getResults(10000, false);
  events_->onScanResults(results.getCount());

  const NimBLEUUID ftmsUuid("1826");
  for (int i = 0; i < results.getCount(); ++i) {
    const NimBLEAdvertisedDevice* device = results.getDevice(i);
    if (device == nullptr) continue;

    const std::string name = device->getName();
    const std::string address = device->getAddress().toString();
    const bool advertisesFtms = device->isAdvertisingService(ftmsUuid);
    events_->onDeviceDiscovered(name, device->getRSSI(), address,
                                advertisesFtms);

    if (!device->isConnectable()) continue;
    if (!treadmillConnected_.load() && advertisesFtms) {
      connectToFtmsTreadmill(device);
    }
  }

  if (!treadmillConnected_.load()) {
    events_->onNoConnectedTreadmill();
  }
}

bool NimbleBluetoothAdapter::connectToFtmsTreadmill(
    const NimBLEAdvertisedDevice* device) {
  if (treadmillClient_ == nullptr) {
    treadmillClient_ = NimBLEDevice::createClient();
    treadmillClient_->setClientCallbacks(&treadmillClientCallbacks_);
  }

  events_->onTreadmillConnectionAttempt(device->getName());
  if (!treadmillClient_->connect(device)) {
    events_->onTreadmillConnectionFailed();
    return false;
  }

  NimBLERemoteService* ftms = treadmillClient_->getService("1826");
  if (ftms == nullptr) {
    events_->onFtmsServiceMissing();
    treadmillClient_->disconnect();
    return false;
  }

  treadmillDataCharacteristic_ = ftms->getCharacteristic("2ACD");
  if (treadmillDataCharacteristic_ == nullptr) {
    events_->onTreadmillDataCharacteristicMissing();
    treadmillClient_->disconnect();
    return false;
  }

  if (!treadmillDataCharacteristic_->canNotify()) {
    events_->onTreadmillDataNotifiableError();
    treadmillClient_->disconnect();
    return false;
  }

  if (!treadmillDataCharacteristic_->subscribe(
          true,
          [this](NimBLERemoteCharacteristic*, uint8_t* data, size_t length,
                 bool) {
            if (events_ != nullptr) {
              events_->onTreadmillData(data, length);
            }
          },
          true)) {
    events_->onTreadmillDataSubscriptionFailed();
    treadmillClient_->disconnect();
    return false;
  }

  treadmillConnected_.store(true);
  events_->onTreadmillDataSubscribed();
  return true;
}

void NimbleBluetoothAdapter::notifyRscMeasurement(const uint8_t* data,
                                                   size_t length) {
  if (rscMeasurementCharacteristic_ == nullptr || data == nullptr) return;

  rscMeasurementCharacteristic_->setValue(data, length);
  if (!rscClientSubscribed_.load()) return;

  if (rscMeasurementCharacteristic_->notify()) {
    ++notificationsSent_;
  } else {
    ++notificationsFailed_;
    events_->onRscNotificationFailed();
  }
}

bool NimbleBluetoothAdapter::treadmillConnected() const {
  return treadmillConnected_.load();
}

bool NimbleBluetoothAdapter::rscClientConnected() const {
  return rscClientConnected_.load();
}

bool NimbleBluetoothAdapter::rscClientSubscribed() const {
  return rscClientSubscribed_.load();
}

bool NimbleBluetoothAdapter::advertising() const {
  return NimBLEDevice::getAdvertising()->isAdvertising();
}

std::string NimbleBluetoothAdapter::deviceAddress() const {
  return NimBLEDevice::getAddress().toString();
}

uint32_t NimbleBluetoothAdapter::notificationsSent() const {
  return notificationsSent_;
}

uint32_t NimbleBluetoothAdapter::notificationsFailed() const {
  return notificationsFailed_;
}

void NimbleBluetoothAdapter::handleRscClientConnected(
    NimBLEConnInfo& connInfo) {
  rscClientConnected_.store(true);
  events_->onRscClientConnected(connInfo.getAddress().toString());
}

void NimbleBluetoothAdapter::handleRscClientDisconnected(int reason) {
  rscClientConnected_.store(false);
  rscClientSubscribed_.store(false);
  events_->onRscClientDisconnected(reason);
}

void NimbleBluetoothAdapter::handleRscSubscription(
    NimBLEConnInfo& connInfo, uint16_t value) {
  rscClientSubscribed_.store((value & 0x01) != 0);
  events_->onRscSubscription(connInfo.getAddress().toString(), value);
}

void NimbleBluetoothAdapter::handleRscFeatureRead(
    NimBLEConnInfo& connInfo) {
  events_->onRscFeatureRead(connInfo.getAddress().toString());
}

void NimbleBluetoothAdapter::handleTreadmillDisconnected(int reason) {
  treadmillConnected_.store(false);
  treadmillDataCharacteristic_ = nullptr;
  events_->onTreadmillDisconnected(reason);
}
