#include "Bluetooth/NimbleBluetoothAdapter.h"
#include "BluetoothUuids.h"

#include <nimble/nimble/host/services/gap/include/services/gap/ble_svc_gap.h>

#ifndef AMAZFIT_SUPPORT
// This name is OK for Garmin
const char DEVICE_NAME[] = "ESP32 Treadmill Foot Pod";
const char DEVICE_MANUFACTURER[] = "TJ Works";
#else
// Amazfit requires Stryd
const char DEVICE_NAME[] = "Stryd Treadmill Foot Pod";
const char DEVICE_MANUFACTURER[] = "Stryd";
#endif

RscServerCallbacks::RscServerCallbacks(NimbleBluetoothAdapter &adapter)
    : m_Adapter(adapter) {}

void RscServerCallbacks::onConnect(NimBLEServer *, NimBLEConnInfo &connInfo)
{
  m_Adapter.handleRscClientConnected(connInfo);
}

void RscServerCallbacks::onDisconnect(NimBLEServer *,
                                      NimBLEConnInfo &,
                                      int reason)
{
  m_Adapter.handleRscClientDisconnected(reason);
}

RscMeasurementCallbacks::RscMeasurementCallbacks(
    NimbleBluetoothAdapter &adapter)
    : m_Adapter(adapter) {}

void RscMeasurementCallbacks::onSubscribe(NimBLECharacteristic *,
                                          NimBLEConnInfo &connInfo,
                                          uint16_t subValue)
{
  m_Adapter.handleRscSubscription(connInfo, subValue);
}

RscFeatureCallbacks::RscFeatureCallbacks(NimbleBluetoothAdapter &adapter)
    : m_Adapter(adapter) {}

void RscFeatureCallbacks::onRead(NimBLECharacteristic *,
                                 NimBLEConnInfo &connInfo)
{
  m_Adapter.handleRscFeatureRead(connInfo);
}

TreadmillClientCallbacks::TreadmillClientCallbacks(
    NimbleBluetoothAdapter &adapter)
    : m_Adapter(adapter) {}

void TreadmillClientCallbacks::onDisconnect(NimBLEClient *, int reason)
{
  m_Adapter.handleTreadmillDisconnected(reason);
}

NimbleBluetoothAdapter::NimbleBluetoothAdapter()
    : m_Events(nullptr),
      m_Scan(nullptr),
      m_TreadmillClient(nullptr),
      m_RscServer(nullptr),
      m_TreadmillDataCharacteristic(nullptr),
      m_RscMeasurementCharacteristic(nullptr),
      m_TreadmillConnected(false),
      m_RscClientConnected(false),
      m_RscClientSubscribed(false),
      m_NotificationsSent(0),
      m_NotificationsFailed(0),
      m_RscServerCallbacks(*this),
      m_RscMeasurementCallbacks(*this),
      m_RscFeatureCallbacks(*this),
      m_TreadmillClientCallbacks(*this) {}

bool NimbleBluetoothAdapter::begin(BluetoothEvents &events)
{
  m_Events = &events;
  if (!NimBLEDevice::init(DEVICE_NAME))
  {
    m_Events->onBleInitializationFailed();
    return false;
  }
  m_Events->onBleInitialized(deviceAddress());

#ifndef AMAZFIT_SUPPORT
  // For garmin we announce ourself as Food Pod - Walking Sensor: In Shoe
  const int appearanceStatus = ble_svc_gap_device_appearance_set(BluetoothUuids::kRscAppearance);
#else
  // For Amafit as Cycling Power Service
  const int appearanceStatus = ble_svc_gap_device_appearance_set(BluetoothUuids::kCpsAppearance);
#endif

  if (appearanceStatus != 0)
  {
    m_Events->onGapAppearanceSetFailed(appearanceStatus);
    return false;
  }

#ifndef AMAZFIT_SUPPORT
  if (!setupRscServer())
  {
    m_Events->onRscServerInitializationFailed();
    return false;
  }
  m_Events->onRscServerReady();
#else
  if (!setupCpsServer())
  {
    // m_Events->onRscServerInitializationFailed();
    return false;
  }
  m_Events->onRscServerReady();
#endif

  m_Scan = NimBLEDevice::getScan();
  m_Scan->setInterval(100);
  m_Scan->setWindow(99);
  return true;
}

#ifndef AMAZFIT_SUPPORT
bool NimbleBluetoothAdapter::setupRscServer()
{
  m_RscServer = NimBLEDevice::createServer();
  m_RscServer->setCallbacks(&m_RscServerCallbacks);

  NimBLEService *deviceInformationService =
      m_RscServer->createService(
          BluetoothUuids::kDeviceInformationServiceUuid);
  deviceInformationService
      ->createCharacteristic(
          BluetoothUuids::kManufacturerNameCharacteristicUuid,
          NIMBLE_PROPERTY::READ)
      ->setValue(DEVICE_MANUFACTURER);
  deviceInformationService
      ->createCharacteristic(
          BluetoothUuids::kModelNumberCharacteristicUuid,
          NIMBLE_PROPERTY::READ)
      ->setValue(DEVICE_NAME);

  NimBLEService *batteryService =
      m_RscServer->createService(BluetoothUuids::kBatteryServiceUuid);
  NimBLECharacteristic *batteryLevelCharacteristic =
      batteryService->createCharacteristic(
          BluetoothUuids::kBatteryLevelCharacteristicUuid,
          NIMBLE_PROPERTY::READ);
  const uint8_t batteryLevel = 100; // Fixed compatibility-test value, not measured.
  batteryLevelCharacteristic->setValue(batteryLevel);

  NimBLEService *rscService =
      m_RscServer->createService(
          BluetoothUuids::kRunningSpeedAndCadenceServiceUuid);
  NimBLECharacteristic *featureCharacteristic =
      rscService->createCharacteristic(
          BluetoothUuids::kRscFeatureCharacteristicUuid,
          NIMBLE_PROPERTY::READ);
  featureCharacteristic->setCallbacks(&m_RscFeatureCallbacks);
  m_RscMeasurementCharacteristic =
      rscService->createCharacteristic(
          BluetoothUuids::kRscMeasurementCharacteristicUuid,
          NIMBLE_PROPERTY::NOTIFY,
          8);
  m_RscMeasurementCharacteristic->setCallbacks(&m_RscMeasurementCallbacks);

  const uint8_t features[2] = {0x06, 0x00};
  featureCharacteristic->setValue(features, sizeof(features));

  if (!m_RscServer->start())
    return false;

  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  advertising->enableScanResponse(true);

  /*
    Primary advertisement payload: Fenix 7 and other Garmin watches
    expects Flags (0x06), Appearance (0x0441 In-Shoe), and the complete 16-bit UUID 0x1814
    inside the primary 31-byte advertisement packet.
    (not pushed into the scan response when the device name overflows 31 bytes).
    Sending this UUIDS (appearance and service UUID) in the primary advertisement packet is required
    for Fenix 7 to recognize the device as a foot pod!
    I have spend lot of time to figure this out!
    If not done this way, the Fenix 7 will not recognize the device as a foot pod and will not connect to it.
    To some extent Fenix 8 will connect to the device even if the UUIDS are not in the primary advertisement packet, but it will not work properly.
    Will connect only once and then will not connect again, until the device is removed and re-added in the Fenix 8.
  */
  NimBLEAdvertisementData primaryData;
  if (!primaryData.setFlags(0x06) ||
      !primaryData.setAppearance(BluetoothUuids::kRscAppearance) ||
      !primaryData.addServiceUUID(
          BluetoothUuids::kRunningSpeedAndCadenceServiceUuid))
    return false;

  NimBLEAdvertisementData scanResponseData;
  if (!scanResponseData.setName(DEVICE_NAME) ||
      !advertising->setAdvertisementData(primaryData) ||
      !advertising->setScanResponseData(scanResponseData))
    return false;

  return true;
}
#else
bool NimbleBluetoothAdapter::setupCpsServer()
{
  m_RscServer = NimBLEDevice::createServer();
  m_RscServer->setCallbacks(&m_RscServerCallbacks);

  NimBLEService *deviceInformationService =
      m_RscServer->createService(
          BluetoothUuids::kDeviceInformationServiceUuid);
  deviceInformationService
      ->createCharacteristic(
          BluetoothUuids::kManufacturerNameCharacteristicUuid,
          NIMBLE_PROPERTY::READ)
      ->setValue(DEVICE_MANUFACTURER);
  deviceInformationService
      ->createCharacteristic(
          BluetoothUuids::kModelNumberCharacteristicUuid,
          NIMBLE_PROPERTY::READ)
      ->setValue(DEVICE_NAME);

  // 2. Cycling Power Service (0x1818)
  NimBLEService *cpsService = m_RscServer->createService(BluetoothUuids::kCyclingPowerServiceUuid);

  // Cycling Power Measurement (0x2A63) - NOTIFY
  // Save this pointer as a class member (e.g., m_CpsMeasurementChar) to send treadmill updates
  m_RscMeasurementCharacteristic = cpsService->createCharacteristic(BluetoothUuids::kCyclingPowerMeasurementCharacteristicUuid, NIMBLE_PROPERTY::NOTIFY);

  // 4-byte payload: flags 0x0000 and instantaneous power 0 watts.
  uint8_t initialMeasurement[4] = {0};
  m_RscMeasurementCharacteristic->setValue(initialMeasurement, sizeof(initialMeasurement));

  // Cycling Power Feature (0x2A65) - READ
  // No optional CPS fields are currently implemented.
  NimBLECharacteristic *cpsFeatureChar = cpsService->createCharacteristic(BluetoothUuids::kCyclingPowerFeatureCharacteristicUuid, NIMBLE_PROPERTY::READ);
  uint32_t cpsFeatures = 0x00000000;
  cpsFeatureChar->setValue((uint8_t *)&cpsFeatures, sizeof(cpsFeatures));

  // Sensor Location (0x2A5D) - READ
  // 0x03 = Chainring
  NimBLECharacteristic *sensorLocationChar = cpsService->createCharacteristic(
      NimBLEUUID((uint16_t)0x2A5D),
      NIMBLE_PROPERTY::READ);
  uint8_t sensorLocation = 0x03;
  sensorLocationChar->setValue(&sensorLocation, sizeof(sensorLocation));

  // Battery service
  NimBLEService *batteryService =
      m_RscServer->createService(BluetoothUuids::kBatteryServiceUuid);
  NimBLECharacteristic *batteryLevelCharacteristic =
      batteryService->createCharacteristic(
          BluetoothUuids::kBatteryLevelCharacteristicUuid,
          NIMBLE_PROPERTY::READ);
  const uint8_t batteryLevel = 100; // Fixed compatibility-test value, not measured.
  batteryLevelCharacteristic->setValue(batteryLevel);

  if (!m_RscServer->start())
    return false;

  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  advertising->enableScanResponse(true);

  NimBLEAdvertisementData primaryData;
  if (!primaryData.setFlags(0x06) ||
      !primaryData.setAppearance(BluetoothUuids::kCpsAppearance) ||
      !primaryData.addServiceUUID(
          BluetoothUuids::kCyclingPowerServiceUuid))
    return false;

  NimBLEAdvertisementData scanResponseData;
  if (!scanResponseData.setName(DEVICE_NAME) ||
      !advertising->setAdvertisementData(primaryData) ||
      !advertising->setScanResponseData(scanResponseData))
    return false;

  return true;
}

#endif

void NimbleBluetoothAdapter::startRscAdvertising()
{
  if (m_RscClientConnected.load())
    return;

  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  if (advertising->isAdvertising())
    return;

  m_Events->onAdvertisingStarted(advertising->start());
}

void NimbleBluetoothAdapter::scanForTreadmill()
{
  m_Events->onScanStarted();

  m_Scan->setActiveScan(true);

  NimBLEScanResults results = m_Scan->getResults(10000, false);

  m_Events->onScanResults(results.getCount());

  const NimBLEUUID ftmsUuid(BluetoothUuids::kFitnessMachineServiceUuid);

  devicesToPowerMapType devicesToPowerMap;

  for (int i = 0; i < results.getCount(); ++i)
  {
    const NimBLEAdvertisedDevice *device = results.getDevice(i);
    if (device == nullptr)
      continue;

    const std::string name = device->getName();
    const std::string address = device->getAddress().toString();

    const bool advertisesFtms = device->isAdvertisingService(ftmsUuid);

    m_Events->onDeviceDiscovered(name, device->getRSSI(), address,
                                 advertisesFtms);

    if (!device->isConnectable())
      continue;

    if (!m_TreadmillConnected.load() && advertisesFtms)
    {
      const int8_t devicePower = device->getTXPower();
      // Here we will add device to the map with its power
      devicesToPowerMap.insert(std::make_pair(device, devicePower));
    }
  }

  // Now we will connect to the device with the highest power
  if (!m_TreadmillConnected.load() && !devicesToPowerMap.empty())
  {
    // List of treadmill devices is read, now we will connect to the strongest one
    connectToStrongestFoundFtmsTreadmill(devicesToPowerMap);
  }
  else
  {
    m_Events->onNoConnectedTreadmill();
  }
}

void NimbleBluetoothAdapter::connectToStrongestFoundFtmsTreadmill(
    const devicesToPowerMapType &devicesToPowerMap)
{
  const NimBLEAdvertisedDevice *bestDevice = nullptr;
  int8_t bestPower = INT8_MIN;

  for (const auto &entry : devicesToPowerMap)
  {
    const NimBLEAdvertisedDevice *device = entry.first;
    const int8_t devicePower = entry.second;

    if (devicePower > bestPower)
    {
      bestPower = devicePower;
      bestDevice = device;
    }
  }

  if (bestDevice != nullptr)
  {
    // Now connect to the loudest device!
    connectToFtmsTreadmill(bestDevice);
  }
  else
  {
    m_Events->onNoConnectedTreadmill();
  }
}

bool NimbleBluetoothAdapter::connectToFtmsTreadmill(
    const NimBLEAdvertisedDevice *device)
{
  if (m_TreadmillClient == nullptr)
  {
    m_TreadmillClient = NimBLEDevice::createClient();
    m_TreadmillClient->setClientCallbacks(&m_TreadmillClientCallbacks);
  }

  m_Events->onTreadmillConnectionAttempt(device->getName());
  if (!m_TreadmillClient->connect(device))
  {
    m_Events->onTreadmillConnectionFailed();
    return false;
  }

  NimBLERemoteService *ftms = m_TreadmillClient->getService(
      BluetoothUuids::kFitnessMachineServiceUuid);
  if (ftms == nullptr)
  {
    m_Events->onFtmsServiceMissing();
    m_TreadmillClient->disconnect();
    return false;
  }

  m_TreadmillDataCharacteristic = ftms->getCharacteristic(
      BluetoothUuids::kTreadmillDataCharacteristicUuid);
  if (m_TreadmillDataCharacteristic == nullptr)
  {
    m_Events->onTreadmillDataCharacteristicMissing();
    m_TreadmillClient->disconnect();
    return false;
  }

  if (!m_TreadmillDataCharacteristic->canNotify())
  {
    m_Events->onTreadmillDataNotifiableError();
    m_TreadmillClient->disconnect();
    return false;
  }

  if (!m_TreadmillDataCharacteristic->subscribe(
          true,
          [this](NimBLERemoteCharacteristic *, uint8_t *data, size_t length,
                 bool)
          {
            if (m_Events != nullptr)
            {
              m_Events->onTreadmillData(data, length);
            }
          },
          true))
  {
    m_Events->onTreadmillDataSubscriptionFailed();
    m_TreadmillClient->disconnect();
    return false;
  }

  m_TreadmillConnected.store(true);
  m_Events->onTreadmillDataSubscribed();
  return true;
}

#ifndef AMAZFIT_SUPPORT
void NimbleBluetoothAdapter::notifyRscMeasurement(const uint8_t *data,
                                                  size_t length)
{
  if (m_RscMeasurementCharacteristic == nullptr || data == nullptr)
    return;

  m_RscMeasurementCharacteristic->setValue(data, length);
  if (!m_RscClientSubscribed.load())
    return;

  if (m_RscMeasurementCharacteristic->notify())
  {
    ++m_NotificationsSent;
  }
  else
  {
    ++m_NotificationsFailed;
    m_Events->onRscNotificationFailed();
  }
}
#endif

#ifdef AMAZFIT_SUPPORT
void NimbleBluetoothAdapter::notifyCpsMeasurement(const uint8_t *data,
                                                  size_t length)
{
  if (m_RscMeasurementCharacteristic == nullptr || data == nullptr)
    return;

  m_RscMeasurementCharacteristic->setValue(data, length);
  if (!m_RscClientSubscribed.load())
    return;

  if (m_RscMeasurementCharacteristic->notify())
  {
    ++m_NotificationsSent;
  }
  else
  {
    ++m_NotificationsFailed;
    m_Events->onRscNotificationFailed();
  }
}
#endif

bool NimbleBluetoothAdapter::treadmillConnected() const
{
  return m_TreadmillConnected.load();
}

bool NimbleBluetoothAdapter::rscClientConnected() const
{
  return m_RscClientConnected.load();
}

bool NimbleBluetoothAdapter::rscClientSubscribed() const
{
  return m_RscClientSubscribed.load();
}

bool NimbleBluetoothAdapter::advertising() const
{
  return NimBLEDevice::getAdvertising()->isAdvertising();
}

std::string NimbleBluetoothAdapter::deviceAddress() const
{
  return NimBLEDevice::getAddress().toString();
}

uint32_t NimbleBluetoothAdapter::notificationsSent() const
{
  return m_NotificationsSent;
}

uint32_t NimbleBluetoothAdapter::notificationsFailed() const
{
  return m_NotificationsFailed;
}

void NimbleBluetoothAdapter::handleRscClientConnected(
    NimBLEConnInfo &connInfo)
{
  m_RscClientConnected.store(true);
  m_Events->onRscClientConnected(connInfo.getAddress().toString());
}

void NimbleBluetoothAdapter::handleRscClientDisconnected(int reason)
{
  m_RscClientConnected.store(false);
  m_RscClientSubscribed.store(false);
  m_Events->onRscClientDisconnected(reason);
}

void NimbleBluetoothAdapter::handleRscSubscription(
    NimBLEConnInfo &connInfo, uint16_t value)
{
  m_RscClientSubscribed.store((value & 0x01) != 0);
  m_Events->onRscSubscription(connInfo.getAddress().toString(), value);
}

void NimbleBluetoothAdapter::handleRscFeatureRead(
    NimBLEConnInfo &connInfo)
{
  m_Events->onRscFeatureRead(connInfo.getAddress().toString());
}

void NimbleBluetoothAdapter::handleTreadmillDisconnected(int reason)
{
  m_TreadmillConnected.store(false);
  m_TreadmillDataCharacteristic = nullptr;
  m_Events->onTreadmillDisconnected(reason);
}
