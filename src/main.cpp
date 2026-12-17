#include <Arduino.h>
#include <NimBLEDevice.h>

static NimBLEScan* bleScan = nullptr;
static NimBLEClient* treadmillClient = nullptr;
static NimBLEServer* rscServer = nullptr;
static NimBLERemoteCharacteristic* treadmillDataCharacteristic = nullptr;
static NimBLECharacteristic* rscMeasurementCharacteristic = nullptr;
static volatile bool treadmillConnected = false;
static volatile bool rscClientConnected = false;
static volatile bool rscClientSubscribed = false;
static unsigned long lastReconnectAttempt = 0;
static unsigned long lastRscDiagnostic = 0;
static const size_t MAX_TREADMILL_DATA_LENGTH = 64;
static uint16_t rscSpeed = 0;
static uint32_t rscDistance = 0;
static bool rscSpeedAvailable = false;
static bool rscDistanceAvailable = false;
static uint32_t rscNotificationsSent = 0;
static uint32_t rscNotificationsFailed = 0;

static void startRSCAdvertising();

class RSCServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo& connInfo) override {
    rscClientConnected = true;
    Serial.printf("BLE RSC client connected: %s; awaiting feature read/measurement subscription\n",
                  connInfo.getAddress().toString().c_str());
  }

  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int reason) override {
    rscClientConnected = false;
    rscClientSubscribed = false;
    Serial.printf("BLE RSC client disconnected (reason %d / 0x%02X)\n",
                  reason, static_cast<unsigned>(reason));
    startRSCAdvertising();
  }
};

class RSCMeasurementCallbacks : public NimBLECharacteristicCallbacks {
  void onSubscribe(NimBLECharacteristic*,
                   NimBLEConnInfo& connInfo,
                   uint16_t subValue) override {
    rscClientSubscribed = (subValue & 0x01) != 0;
    Serial.printf("RSC Measurement CCCD changed by %s: value=0x%04X, notifications=%s, indications=%s\n",
                  connInfo.getAddress().toString().c_str(),
                  subValue,
                  (subValue & 0x01) ? "enabled" : "disabled",
                  (subValue & 0x02) ? "enabled" : "disabled");
  }
};

class RSCFeatureCallbacks : public NimBLECharacteristicCallbacks {
  void onRead(NimBLECharacteristic*, NimBLEConnInfo& connInfo) override {
    Serial.printf("RSC Feature 0x2A54 read by %s\n",
                  connInfo.getAddress().toString().c_str());
  }
};

static RSCServerCallbacks rscServerCallbacks;
static RSCMeasurementCallbacks rscMeasurementCallbacks;
static RSCFeatureCallbacks rscFeatureCallbacks;

static uint16_t readUint16(const uint8_t* data, size_t offset) {
  return data[offset] | (static_cast<uint16_t>(data[offset + 1]) << 8);
}

static int16_t readInt16(const uint8_t* data, size_t offset) {
  return static_cast<int16_t>(readUint16(data, offset));
}

static uint32_t readUint24(const uint8_t* data, size_t offset) {
  return data[offset] | (static_cast<uint32_t>(data[offset + 1]) << 8) |
         (static_cast<uint32_t>(data[offset + 2]) << 16);
}

static void forwardRSCMeasurement(uint16_t treadmillFlags,
                                  const uint8_t* data,
                                  size_t length) {
  size_t offset = 2;

  if ((treadmillFlags & (1u << 0)) == 0) {
    if (offset + 2 > length) return;

    const uint16_t treadmillSpeed = readUint16(data, offset);
    rscSpeed = static_cast<uint16_t>(
        (static_cast<uint32_t>(treadmillSpeed) * 256 + 180) / 360);
    rscSpeedAvailable = true;
    offset += 2;
  }

  if ((treadmillFlags & (1u << 1)) != 0) {
    if (offset + 2 > length) return;
    offset += 2;
  }

  if ((treadmillFlags & (1u << 2)) != 0) {
    if (offset + 3 > length) return;
    rscDistance = readUint24(data, offset);
    rscDistanceAvailable = true;
  }

  if (!rscSpeedAvailable || rscMeasurementCharacteristic == nullptr) return;

  uint8_t measurement[8] = {};
  size_t measurementLength = 4;
  if (rscDistanceAvailable) {
    measurement[0] |= 1u << 1;
    measurementLength += 4;
  }
  if (rscSpeed >= 512) {
    measurement[0] |= 1u << 2;
  }

  measurement[1] = static_cast<uint8_t>(rscSpeed & 0xFF);
  measurement[2] = static_cast<uint8_t>(rscSpeed >> 8);
  measurement[3] = 0;  // FTMS treadmill data does not provide step cadence.

  if (rscDistanceAvailable) {
    measurement[4] = static_cast<uint8_t>(rscDistance & 0xFF);
    measurement[5] = static_cast<uint8_t>((rscDistance >> 8) & 0xFF);
    measurement[6] = static_cast<uint8_t>((rscDistance >> 16) & 0xFF);
    measurement[7] = static_cast<uint8_t>((rscDistance >> 24) & 0xFF);
  }

  rscMeasurementCharacteristic->setValue(measurement, measurementLength);
  if (rscClientSubscribed) {
    if (rscMeasurementCharacteristic->notify()) {
      ++rscNotificationsSent;
    } else {
      ++rscNotificationsFailed;
    }
  }

  const unsigned long now = millis();
  if (now - lastRscDiagnostic >= 5000) {
    lastRscDiagnostic = now;
    Serial.printf(
        "RSC status: advertising=%s, address=%s, client=%s, subscribed=%s, treadmill speed=%s",
        NimBLEDevice::getAdvertising()->isAdvertising() ? "yes" : "no",
        NimBLEDevice::getAddress().toString().c_str(),
        rscClientConnected ? "connected" : "disconnected",
        rscClientSubscribed ? "yes" : "no",
        rscSpeedAvailable ? "" : "unavailable");
    if (rscSpeedAvailable) {
      Serial.printf("%.2f km/h", (rscSpeed * 3.6f) / 256.0f);
    }
    Serial.printf(", distance=%s", rscDistanceAvailable ? "" : "unavailable");
    if (rscDistanceAvailable) {
      Serial.printf("%lu m", static_cast<unsigned long>(rscDistance));
    }
    Serial.printf(", notify totals: %lu sent, %lu failed\n",
                  static_cast<unsigned long>(rscNotificationsSent),
                  static_cast<unsigned long>(rscNotificationsFailed));
  }
}

static void printHex(const uint8_t* data, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    if (i > 0) Serial.print(' ');
    if (data[i] < 0x10) Serial.print('0');
    Serial.print(data[i], HEX);
  }
  Serial.println();
}

static void printTreadmillData(NimBLERemoteCharacteristic*,
                               uint8_t* data,
                               size_t length,
                               bool) {
  if (length < 2 || length > MAX_TREADMILL_DATA_LENGTH) {
    Serial.printf("Invalid Treadmill Data packet length: %u\n",
                  static_cast<unsigned>(length));
    return;
  }

  const uint16_t flags = readUint16(data, 0);
  forwardRSCMeasurement(flags, data, length);
  size_t offset = 2;

  Serial.print("Treadmill flags: 0x");
  Serial.println(flags, HEX);
  Serial.print("Raw: ");
  printHex(data, length);

  // Bit 0 clear means Instantaneous Speed is present (0.01 km/h).
  if ((flags & (1u << 0)) == 0 && offset + 2 <= length) {
    Serial.printf("Speed: %.2f km/h\n", readUint16(data, offset) * 0.01f);
    offset += 2;
  }

  // Bit 1: Average Speed present.
  if ((flags & (1u << 1)) != 0 && offset + 2 <= length) {
    Serial.printf("Average speed: %.2f km/h\n", readUint16(data, offset) * 0.01f);
    offset += 2;
  }

  // Bit 2: Total Distance present (24-bit, meters).
  if ((flags & (1u << 2)) != 0 && offset + 3 <= length) {
    Serial.printf("Total distance: %lu m\n", static_cast<unsigned long>(readUint24(data, offset)));
    offset += 3;
  }

  // Bit 3: Inclination and Ramp Angle are both present.
  if ((flags & (1u << 3)) != 0 && offset + 4 <= length) {
    Serial.printf("Inclination: %.1f %%\n", readInt16(data, offset) * 0.1f);
    offset += 2;
    Serial.printf("Ramp angle: %.1f deg\n", readInt16(data, offset) * 0.1f);
    offset += 2;
  }

  // Bit 4: Positive and negative Elevation Gain are both present.
  if ((flags & (1u << 4)) != 0 && offset + 4 <= length) {
    Serial.printf("Positive elevation gain: %.1f m\n", readUint16(data, offset) * 0.1f);
    offset += 2;
    Serial.printf("Negative elevation gain: %.1f m\n", readUint16(data, offset) * 0.1f);
    offset += 2;
  }

  // Bit 5: Instantaneous Pace present (seconds/km).
  if ((flags & (1u << 5)) != 0 && offset < length) {
    const uint8_t pace = data[offset++];
    Serial.printf("Instantaneous pace: %u s/km\n", pace);
  }

  // Bit 6: Average Pace present (seconds/km).
  if ((flags & (1u << 6)) != 0 && offset < length) {
    const uint8_t pace = data[offset++];
    Serial.printf("Average pace: %u s/km\n", pace);
  }

  // Bit 7: Expended Energy present (uint16 kcal + uint16 kcal/h + uint8 kcal/min).
  if ((flags & (1u << 7)) != 0 && offset + 5 <= length) {
    Serial.printf("Total energy: %u kcal\n", readUint16(data, offset));
    offset += 2;
    Serial.printf("Energy per hour: %u kcal/h\n", readUint16(data, offset));
    offset += 2;
    Serial.printf("Energy per minute: %u kcal/min\n", data[offset++]);
  }

  // Bit 8: Heart Rate present (uint8 bpm).
  if ((flags & (1u << 8)) != 0 && offset < length) {
    Serial.printf("Heart rate: %u bpm\n", data[offset++]);
  }

  // Bit 9: Metabolic Equivalent present (0.1 MET).
  if ((flags & (1u << 9)) != 0 && offset < length) {
    Serial.printf("MET: %.1f\n", data[offset++] * 0.1f);
  }

  // Bit 10: Elapsed Time present (seconds).
  if ((flags & (1u << 10)) != 0 && offset + 2 <= length) {
    Serial.printf("Elapsed time: %u s\n", readUint16(data, offset));
    offset += 2;
  }

  // Bit 11: Remaining Time present (seconds).
  if ((flags & (1u << 11)) != 0 && offset + 2 <= length) {
    Serial.printf("Remaining time: %u s\n", readUint16(data, offset));
    offset += 2;
  }

  // Bit 12: Force on Belt and Power Output are both present.
  if ((flags & (1u << 12)) != 0 && offset + 4 <= length) {
    Serial.printf("Force on belt: %u N\n", readUint16(data, offset));
    offset += 2;
    Serial.printf("Power output: %d W\n", readInt16(data, offset));
    offset += 2;
  }

  if (offset < length) {
    Serial.print("Unparsed trailing bytes:");
    for (size_t i = offset; i < length; ++i) {
      Serial.printf(" %02X", data[i]);
    }
    Serial.println();
  }
  Serial.println();
}

class TreadmillClientCallbacks : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient*, int reason) override {
    treadmillConnected = false;
    treadmillDataCharacteristic = nullptr;
    Serial.printf("Disconnected from treadmill (reason %d)\n", reason);
    if (!rscClientConnected) {
      startRSCAdvertising();
    }
  }
};

static TreadmillClientCallbacks treadmillClientCallbacks;

static void startRSCAdvertising() {
  if (rscClientConnected) return;

  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  if (advertising->isAdvertising()) return;

  if (advertising->start()) {
    Serial.println("Advertising as BLE RSC foot pod (service 0x1814)");
  } else {
    Serial.println("Failed to start BLE RSC advertising");
  }
}

static bool connectToFTMS(const NimBLEAdvertisedDevice* device) {
  if (treadmillClient == nullptr) {
    treadmillClient = NimBLEDevice::createClient();
    treadmillClient->setClientCallbacks(&treadmillClientCallbacks);
  }

  Serial.printf("Connecting to treadmill: %s\n",
                device->getName().empty() ? "(unnamed)" : device->getName().c_str());
  if (!treadmillClient->connect(device)) {
    Serial.println("Treadmill connection failed");
    return false;
  }

  NimBLERemoteService* ftms = treadmillClient->getService("1826");
  if (ftms == nullptr) {
    Serial.println("FTMS service 0x1826 not found");
    treadmillClient->disconnect();
    return false;
  }

  treadmillDataCharacteristic =
      ftms->getCharacteristic("2ACD");

  if (treadmillDataCharacteristic == nullptr) {
    Serial.println("Treadmill Data characteristic 0x2ACD not found");
    treadmillClient->disconnect();
    return false;
  }

  if (!treadmillDataCharacteristic->canNotify()) {
    Serial.println("Treadmill Data characteristic does not support notify");
    treadmillClient->disconnect();
    return false;
  }

  if (!treadmillDataCharacteristic->subscribe(true, printTreadmillData, true)) {
    Serial.println("Could not subscribe to Treadmill Data");
    treadmillClient->disconnect();
    return false;
  }

  treadmillConnected = true;
  Serial.println("Subscribed to Treadmill Data 0x2ACD");
  startRSCAdvertising();
  return true;
}

static bool setupRSCServer() {
  rscServer = NimBLEDevice::createServer();
  rscServer->setCallbacks(&rscServerCallbacks);

  NimBLEService* rsc = rscServer->createService("1814");
  NimBLECharacteristic* rscFeatureCharacteristic =
      rsc->createCharacteristic("2A54", NIMBLE_PROPERTY::READ);
  rscFeatureCharacteristic->setCallbacks(&rscFeatureCallbacks);
  rscMeasurementCharacteristic =
      rsc->createCharacteristic("2A53", NIMBLE_PROPERTY::NOTIFY, 8);
  rscMeasurementCharacteristic->setCallbacks(&rscMeasurementCallbacks);

  const uint8_t features[2] = {0x06, 0x00};
  rscFeatureCharacteristic->setValue(features, sizeof(features));

  if (!rscServer->start()) {
    Serial.println("Failed to start BLE RSC GATT server");
    return false;
  }

  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  advertising->setName("ESP32 Treadmill Foot Pod");
  advertising->setAppearance(0x0440);
  advertising->addServiceUUID("1814");
  advertising->enableScanResponse(true);
  Serial.println("RSC GATT ready: Feature 0x2A54 (read), Measurement 0x2A53 (notify)");
  return true;
}

static void startScan() {
  Serial.println("Scanning for BLE devices...");
  bleScan->setActiveScan(true);
  // getResults() takes milliseconds and blocks until the scan completes.
  NimBLEScanResults results = bleScan->getResults(10000, false);
  Serial.printf("Found %d BLE devices\n", results.getCount());

  NimBLEUUID ftmsUuid("1826");
  for (int i = 0; i < results.getCount(); ++i) {
    const NimBLEAdvertisedDevice* device = results.getDevice(i);
    if (device == nullptr) continue;

    const std::string name = device->getName();
    Serial.printf("BLE device name: %s | RSSI: %d dBm | Address: %s",
                  name.empty() ? "(name not advertised)" : name.c_str(),
                  device->getRSSI(),
                  device->getAddress().toString().c_str());

    const bool advertisesFTMS = device->isAdvertisingService(ftmsUuid);
    if (advertisesFTMS) Serial.print(" | FTMS");
    Serial.println();

    if (!device->isConnectable()) continue;

    if (!treadmillConnected && advertisesFTMS) {
      connectToFTMS(device);
    }
  }

  if (!treadmillConnected) {
    Serial.println("No connected FTMS treadmill");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32 FTMS-to-RSC Treadmill Bridge");

  if (!NimBLEDevice::init("ESP32 Treadmill Foot Pod")) {
    Serial.println("Failed to initialize NimBLE");
    return;
  }
  Serial.printf("BLE device address: %s\n",
                NimBLEDevice::getAddress().toString().c_str());
  if (!setupRSCServer()) {
    Serial.println("BLE RSC server initialization failed");
    return;
  }

  bleScan = NimBLEDevice::getScan();
  bleScan->setInterval(100);
  bleScan->setWindow(99);

  startRSCAdvertising();
  startScan();
}

void loop() {
  if (!treadmillConnected) {
    const unsigned long now = millis();
    if (now - lastReconnectAttempt >= 5000) {
      lastReconnectAttempt = now;
      startScan();
    }
  }

  delay(50);
}