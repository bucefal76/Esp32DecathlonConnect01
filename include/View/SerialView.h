#pragma once

#include "Model/TreadmillModel.h"
#include "../../src/View/LedIndicator.hpp"

#include <stdint.h>
#include <string>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

/**
 * Formats and writes bridge status and treadmill data to the serial console.
 *
 * A mutex serializes output because BLE callbacks and the main loop may print
 * from different execution contexts.
 */
class SerialView
{
public:
  /** Creates the view without allocating its output mutex. */
  SerialView();
  /**
   * Starts serial output and creates the output mutex.
   * @return True when the mutex was created successfully.
   */
  bool begin();

  /** Prints a BLE initialization failure. */
  void printBleInitializationFailed();
  /**
   * Prints this ESP32's BLE address.
   * @param address BLE address to display.
   */
  void printBleDeviceAddress(const std::string &address);
  /**
   * Prints failure to set the readable GAP Appearance characteristic.
   * @param errorCode NimBLE host error code.
   */
  void printGapAppearanceSetFailed(int errorCode);
  /** Prints an RSC GATT server initialization failure. */
  void printRscServerInitializationFailed();
  /** Prints that the RSC GATT service is ready. */
  void printRscServerReady();
  /**
   * Prints whether RSC advertising started.
   * @param success True if advertising started.
   */
  void printAdvertisingStarted(bool success);
  /** Prints that a BLE scan has started. */
  void printScanStarted();
  /**
   * Prints the number of devices found by a scan.
   * @param count Number of devices.
   */
  void printScanResultCount(int count);
  /**
   * Prints identifying and signal information for a discovered device.
   * @param name Advertised device name, possibly empty.
   * @param rssi Signal strength in dBm.
   * @param address Device BLE address.
   * @param advertisesFtms True if the device advertises FTMS.
   */
  void printDiscoveredDevice(const std::string &name,
                             int rssi,
                             const std::string &address,
                             bool advertisesFtms);
  /**
   * Prints a treadmill connection attempt.
   * @param name Advertised treadmill name.
   */
  void printTreadmillConnectionAttempt(const std::string &name);
  /** Prints a treadmill connection failure. */
  void printTreadmillConnectionFailed();
  /** Prints that the FTMS service was not found. */
  void printFtmsServiceMissing();
  /** Prints that the Treadmill Data characteristic was not found. */
  void printTreadmillDataCharacteristicMissing();
  /** Prints that the Treadmill Data characteristic cannot notify. */
  void printTreadmillDataNotifiableError();
  /** Prints a Treadmill Data notification subscription failure. */
  void printTreadmillDataSubscriptionFailed();
  /** Prints that Treadmill Data notifications are subscribed. */
  void printTreadmillDataSubscribed();
  /**
   * Prints treadmill disconnection details.
   * @param reason NimBLE disconnect reason code.
   */
  void printTreadmillDisconnected(int reason);
  /** Prints that no FTMS treadmill is connected. */
  void printNoConnectedTreadmill();

  /**
   * Prints the BLE address of a newly connected RSC client.
   * @param address Connected client's BLE address.
   */
  void printRscClientConnected(const std::string &address);
  /**
   * Prints RSC client disconnection details.
   * @param reason NimBLE disconnect reason code.
   */
  void printRscClientDisconnected(int reason);
  /**
   * Prints the address of a client reading the RSC Feature.
   * @param address Reading client's BLE address.
   */
  void printRscFeatureRead(const std::string &address);
  /**
   * Prints an RSC Measurement subscription change.
   * @param address Client BLE address.
   * @param value Raw CCCD subscription value.
   */
  void printRscSubscription(const std::string &address, uint16_t value);
  /** Prints an RSC Measurement notification failure. */
  void printRscNotificationFailed();
  /**
   * Prints advertising, connection, measurement, and notification status.
   * @param advertising True while the RSC service is advertising.
   * @param address This ESP32's BLE address.
   * @param clientConnected True while an RSC client is connected.
   * @param subscribed True while Measurement notifications are enabled.
   * @param measurement Latest RSC measurement to display.
   * @param notificationsSent Number of successful notifications.
   * @param notificationsFailed Number of failed notifications.
   */
#ifndef AMAZFIT_SUPPORT
  void printRscStatus(bool advertising,
                      const std::string &address,
                      bool clientConnected,
                      bool subscribed,
                      const RscMeasurement &measurement,
                      uint32_t notificationsSent,
                      uint32_t notificationsFailed);
#endif

  /**
   * Prints the size of an FTMS packet rejected by the model.
   * @param length Number of bytes in the rejected packet.
   */
  void printInvalidTreadmillPacket(size_t length);
  /**
   * Prints decoded fields and any unparsed trailing bytes in an FTMS frame.
   * @param frame Decoded frame to display.
   */
  void printTreadmillFrame(const TreadmillFrame &frame);

private:
  /// Serial output mutex shared by all print methods.
  SemaphoreHandle_t m_Mutex;
  /// Class that controls build in ESP-WROOM-32 LED (D2 pin) to indicate connection state.
  LedIndicator m_connectionLedIndicator;
};
