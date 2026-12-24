#include "View/SerialView.h"
#include "../Bluetooth/BluetoothUuids.h"

#include <Arduino.h>

namespace
{

  /** Acquires a FreeRTOS mutex for the lifetime of a serial output operation. */
  class SerialOutputLock
  {
  public:
    /**
     * Takes the supplied mutex, if it exists.
     * @param mutex Mutex protecting serial output.
     */
    explicit SerialOutputLock(SemaphoreHandle_t mutex) : m_Mutex(mutex)
    {
      if (m_Mutex != nullptr)
      {
        xSemaphoreTake(m_Mutex, portMAX_DELAY);
      }
    }

    /** Releases the mutex acquired by the constructor. */
    ~SerialOutputLock()
    {
      if (m_Mutex != nullptr)
      {
        xSemaphoreGive(m_Mutex);
      }
    }

  private:
    SemaphoreHandle_t m_Mutex; ///< Mutex held while the lock object exists.
  };

} // namespace

SerialView::SerialView() : m_Mutex(nullptr) {}

bool SerialView::begin()
{
  Serial.begin(115200);
  delay(1000);
  m_Mutex = xSemaphoreCreateMutex();
  if (m_Mutex == nullptr)
  {
    Serial.println("Failed to create SerialView mutex");
    return false;
  }
  SerialOutputLock lock(m_Mutex);
  Serial.println("ESP32 FTMS-to-RSC Treadmill Bridge");
  return true;
}

void SerialView::printBleInitializationFailed()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("Failed to initialize NimBLE");
}

void SerialView::printBleDeviceAddress(const std::string &address)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("BLE device address: %s\n", address.c_str());
}

void SerialView::printGapAppearanceSetFailed(int errorCode)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf(
      "Failed to set GAP Appearance characteristic (0x%s), error %d\n",
      BluetoothUuids::kGapAppearanceCharacteristicUuid,
      errorCode);
}

void SerialView::printRscServerInitializationFailed()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("BLE RSC server initialization failed");
}

void SerialView::printRscServerReady()
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf(
      "RSC GATT ready: Feature 0x%s (read), Measurement 0x%s (notify)\n",
      BluetoothUuids::kRscFeatureCharacteristicUuid,
      BluetoothUuids::kRscMeasurementCharacteristicUuid);
}

void SerialView::printAdvertisingStarted(bool success)
{
  SerialOutputLock lock(m_Mutex);
  if (success)
  {
    Serial.printf("Advertising as BLE RSC foot pod (service 0x%s)\n",
                  BluetoothUuids::kRunningSpeedAndCadenceServiceUuid);
  }
  else
  {
    Serial.println("Failed to start BLE RSC advertising");
  }
}

void SerialView::printScanStarted()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("Scanning for BLE devices...");
}

void SerialView::printScanResultCount(int count)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("Found %d BLE devices\n", count);
}

void SerialView::printDiscoveredDevice(const std::string &name,
                                       int rssi,
                                       const std::string &address,
                                       bool advertisesFtms)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("BLE device name: %s | RSSI: %d dBm | Address: %s",
                name.empty() ? "(name not advertised)" : name.c_str(),
                rssi,
                address.c_str());
  if (advertisesFtms)
    Serial.print(" | FTMS");
  Serial.println();
}

void SerialView::printTreadmillConnectionAttempt(const std::string &name)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("Connecting to treadmill: %s\n",
                name.empty() ? "(unnamed)" : name.c_str());
}

void SerialView::printTreadmillConnectionFailed()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("Treadmill connection failed");
}

void SerialView::printFtmsServiceMissing()
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("FTMS service 0x%s not found\n",
                BluetoothUuids::kFitnessMachineServiceUuid);
}

void SerialView::printTreadmillDataCharacteristicMissing()
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("Treadmill Data characteristic 0x%s not found\n",
                BluetoothUuids::kTreadmillDataCharacteristicUuid);
}

void SerialView::printTreadmillDataNotifiableError()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("Treadmill Data characteristic does not support notify");
}

void SerialView::printTreadmillDataSubscriptionFailed()
{
  SerialOutputLock lock(m_Mutex);

  Serial.println("Could not subscribe to Treadmill Data");
}

void SerialView::printTreadmillDataSubscribed()
{
  SerialOutputLock lock(m_Mutex);

  m_connectionLedIndicator.signalTreadmillConnected();

  Serial.printf("Subscribed to Treadmill Data 0x%s\n",
                BluetoothUuids::kTreadmillDataCharacteristicUuid);
}

void SerialView::printTreadmillDisconnected(int reason)
{
  SerialOutputLock lock(m_Mutex);

  m_connectionLedIndicator.signalTreadmillDisconnected();

  Serial.printf("Disconnected from treadmill (reason %d)\n", reason);
}

void SerialView::printNoConnectedTreadmill()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("No connected FTMS treadmill");
}

void SerialView::printRscClientConnected(const std::string &address)
{
  SerialOutputLock lock(m_Mutex);

  m_connectionLedIndicator.signalWatchConnected();

  Serial.printf(
      "BLE RSC client connected: %s; awaiting feature read/measurement subscription\n",
      address.c_str());
}

void SerialView::printRscClientDisconnected(int reason)
{
  SerialOutputLock lock(m_Mutex);

  m_connectionLedIndicator.signalWatchDisconnected();

  Serial.printf("BLE RSC client disconnected (reason %d / 0x%02X)\n",
                reason, static_cast<unsigned>(reason));
}

void SerialView::printRscFeatureRead(const std::string &address)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("RSC Feature 0x%s read by %s\n",
                BluetoothUuids::kRscFeatureCharacteristicUuid,
                address.c_str());
}

void SerialView::printRscSubscription(const std::string &address,
                                      uint16_t value)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf(
      "RSC Measurement CCCD changed by %s: value=0x%04X, notifications=%s, indications=%s\n",
      address.c_str(),
      value,
      (value & 0x01) ? "enabled" : "disabled",
      (value & 0x02) ? "enabled" : "disabled");
}

void SerialView::printRscNotificationFailed()
{
  SerialOutputLock lock(m_Mutex);
  Serial.println("Failed to forward BLE RSC Measurement notification");
}

#ifndef AMAZFIT_SUPPORT
void SerialView::printRscStatus(bool advertising,
                                const std::string &address,
                                bool clientConnected,
                                bool subscribed,
                                const RscMeasurement &measurement,
                                uint32_t notificationsSent,
                                uint32_t notificationsFailed)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf(
      "RSC status: advertising=%s, address=%s, client=%s, subscribed=%s, treadmill speed=%s",
      advertising ? "yes" : "no",
      address.c_str(),
      clientConnected ? "connected" : "disconnected",
      subscribed ? "yes" : "no",
      measurement.speedAvailable ? "" : "unavailable");
  if (measurement.speedAvailable)
  {
    Serial.printf("%.2f km/h", (measurement.speed * 3.6f) / 256.0f);
  }
  Serial.printf(", distance=%s",
                measurement.distanceAvailable ? "" : "unavailable");
  if (measurement.distanceAvailable)
  {
    Serial.printf("%lu m",
                  static_cast<unsigned long>(measurement.distance));
  }
  Serial.printf(", notify totals: %lu sent, %lu failed\n",
                static_cast<unsigned long>(notificationsSent),
                static_cast<unsigned long>(notificationsFailed));
}
#endif

void SerialView::printInvalidTreadmillPacket(size_t length)
{
  SerialOutputLock lock(m_Mutex);
  Serial.printf("Invalid Treadmill Data packet length: %u\n",
                static_cast<unsigned>(length));
}

void SerialView::printTreadmillFrame(const TreadmillFrame &frame)
{
  SerialOutputLock lock(m_Mutex);
  Serial.print("Treadmill flags: 0x");
  Serial.println(frame.flags, HEX);
  Serial.print("Raw: ");
  for (size_t i = 0; i < frame.length; ++i)
  {
    if (i > 0)
      Serial.print(' ');
    if (frame.raw[i] < 0x10)
      Serial.print('0');
    Serial.print(frame.raw[i], HEX);
  }
  Serial.println();

  if (frame.hasInstantaneousSpeed)
  {
    Serial.printf("Speed: %.2f km/h\n",
                  frame.instantaneousSpeed * 0.01f);
  }
  if (frame.hasAverageSpeed)
  {
    Serial.printf("Average speed: %.2f km/h\n",
                  frame.averageSpeed * 0.01f);
  }
  if (frame.hasTotalDistance)
  {
    Serial.printf("Total distance: %lu m\n",
                  static_cast<unsigned long>(frame.totalDistance));
  }
  if (frame.hasInclinationAndRamp)
  {
    Serial.printf("Inclination: %.1f %%\n",
                  frame.inclination * 0.1f);
    Serial.printf("Ramp angle: %.1f deg\n",
                  frame.rampAngle * 0.1f);
  }
  if (frame.hasElevationGain)
  {
    Serial.printf("Positive elevation gain: %.1f m\n",
                  frame.positiveElevationGain * 0.1f);
    Serial.printf("Negative elevation gain: %.1f m\n",
                  frame.negativeElevationGain * 0.1f);
  }
  if (frame.hasInstantaneousPace)
  {
    Serial.printf("Instantaneous pace: %u s/km\n",
                  frame.instantaneousPace);
  }
  if (frame.hasAveragePace)
  {
    Serial.printf("Average pace: %u s/km\n", frame.averagePace);
  }
  if (frame.hasEnergy)
  {
    Serial.printf("Total energy: %u kcal\n", frame.totalEnergy);
    Serial.printf("Energy per hour: %u kcal/h\n", frame.energyPerHour);
    Serial.printf("Energy per minute: %u kcal/min\n", frame.energyPerMinute);
  }
  if (frame.hasHeartRate)
  {
    Serial.printf("Heart rate: %u bpm\n", frame.heartRate);
  }
  if (frame.hasMetabolicEquivalent)
  {
    Serial.printf("MET: %.1f\n",
                  frame.metabolicEquivalent * 0.1f);
  }
  if (frame.hasElapsedTime)
  {
    Serial.printf("Elapsed time: %u s\n", frame.elapsedTime);
  }
  if (frame.hasRemainingTime)
  {
    Serial.printf("Remaining time: %u s\n", frame.remainingTime);
  }
  if (frame.hasForceAndPower)
  {
    Serial.printf("Force on belt: %u N\n", frame.forceOnBelt);
    Serial.printf("Power output: %d W\n", frame.powerOutput);
  }

  if (frame.trailingOffset < frame.length)
  {
    Serial.print("Unparsed trailing bytes:");
    for (size_t i = frame.trailingOffset; i < frame.length; ++i)
    {
      Serial.printf(" %02X", frame.raw[i]);
    }
    Serial.println();
  }
  Serial.println();
}
