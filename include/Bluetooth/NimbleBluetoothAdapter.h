#pragma once

#include "Settings.hpp"
#include "Settings.hpp"

#include "BluetoothEvents.h"

#include <NimBLEDevice.h>

#include <atomic>
#include <map>

class NimbleBluetoothAdapter;

/** RSC is Running Speed and Cadence. */

/** Forwards RSC (Running Speed and Cadence) server connection callbacks to the Bluetooth NimbleBluetoothAdapter. */
class RscServerCallbacks : public NimBLEServerCallbacks
{

public:
  /** @param adapter Adapter that owns the RSC server. */
  explicit RscServerCallbacks(NimbleBluetoothAdapter &adapter);
  /**
   * Handles a client connecting to the RSC server.
   * @param server RSC server that accepted the connection.
   * @param connInfo Connection details supplied by NimBLE.
   */

  void onConnect(NimBLEServer *server, NimBLEConnInfo &connInfo) override;
  /**
   * Handles a client disconnecting from the RSC server.
   * @param server RSC server that lost the connection.
   * @param connInfo Connection details supplied by NimBLE.
   * @param reason NimBLE disconnect reason code.
   */

  void onDisconnect(NimBLEServer *server,
                    NimBLEConnInfo &connInfo,
                    int reason) override;

private:
  NimbleBluetoothAdapter &m_Adapter; ///< Adapter receiving server events.
};

/** Forwards RSC Measurement subscription changes to the NimbleBluetoothAdapter. */
class RscMeasurementCallbacks : public NimBLECharacteristicCallbacks
{
public:
  /** @param adapter Adapter that owns the RSC characteristic. */
  explicit RscMeasurementCallbacks(NimbleBluetoothAdapter &adapter);
  /**
   * Handles a client's change to the Measurement CCCD.
   * @param characteristic Measurement characteristic whose CCCD changed.
   * @param connInfo Client connection details.
   * @param subValue Raw CCCD subscription value.
   */
  void onSubscribe(NimBLECharacteristic *characteristic,
                   NimBLEConnInfo &connInfo,
                   uint16_t subValue) override;

private:
  NimbleBluetoothAdapter &m_Adapter; ///< Adapter receiving subscription events.
};

/** Forwards reads of the RSC Feature characteristic to the NimbleBluetoothAdapter. */
class RscFeatureCallbacks : public NimBLECharacteristicCallbacks
{
public:
  /** @param adapter Adapter that owns the RSC characteristic. */
  explicit RscFeatureCallbacks(NimbleBluetoothAdapter &adapter);
  /**
   * Handles a client reading the Feature characteristic.
   * @param characteristic Feature characteristic being read.
   * @param connInfo Client connection details.
   */
  void onRead(NimBLECharacteristic *characteristic,
              NimBLEConnInfo &connInfo) override;

private:
  NimbleBluetoothAdapter &m_Adapter; ///< Adapter receiving read events.
};

/** Forwards treadmill BLE client disconnections to NimbleBluetoothAdapter. */
class TreadmillClientCallbacks : public NimBLEClientCallbacks
{
public:
  /** @param adapter Adapter that owns the treadmill client. */
  explicit TreadmillClientCallbacks(NimbleBluetoothAdapter &adapter);
  /**
   * Handles loss of the treadmill connection.
   * @param client NimBLE client that disconnected.
   * @param reason NimBLE disconnect reason code.
   */
  void onDisconnect(NimBLEClient *client, int reason) override;

private:
  NimbleBluetoothAdapter &m_Adapter; ///< Adapter receiving client events.
};

/**
 * Implements BLE central access to FTMS and peripheral access to RSC
 * (Running Speed and Cadence).
 *
 * It scans for and subscribes to treadmill data while exposing an RSC GATT
 * (Generic Attribute Profile) service and characteristics to a BLE central client.
 * This allows the ESP32 to act as a BLE central for a treadmill and a BLE peripheral
 * server for a watch or other fitness client.
 */
class NimbleBluetoothAdapter
{
public:
  /** Creates the adapter and its NimBLE callback forwarders. */
  NimbleBluetoothAdapter();

  /**
   * Initializes NimBLE, the RSC server, and the treadmill scanner.
   * @param events Receiver for BLE lifecycle and data events; it must outlive
   *               this adapter.
   * @return True when BLE, the RSC server, and scanning are initialized.
   */
  bool begin(BluetoothEvents &events);
  /** Starts RSC advertising unless an RSC client is already connected. */
  void startRscAdvertising();
  /** Scans for FTMS devices and attempts to connect to a treadmill. */
  void scanForTreadmill();
  /**
   * Sets the current RSC Measurement value and notifies subscribed clients.
   * @param data Encoded RSC Measurement payload.
   * @param length Number of bytes in the payload.
   */
#ifndef AMAZFIT_SUPPORT
  void notifyRscMeasurement(const uint8_t *data, size_t length);
#endif
#ifdef AMAZFIT_SUPPORT
  /**
   * Sets the current Cycling Power Measurement value and notifies subscribers.
   * @param data Encoded Cycling Power Measurement payload.
   * @param length Number of bytes in the payload.
   */
  void notifyCpsMeasurement(const uint8_t *data, size_t length);
#endif

  /** @return True if the FTMS treadmill is connected. */
  bool treadmillConnected() const;
  /** @return True if a client is connected to the RSC server. */
  bool rscClientConnected() const;
  /** @return True if the RSC client enabled Measurement notifications. */
  bool rscClientSubscribed() const;
  /** @return True if the RSC service is currently advertising. */
  bool advertising() const;
  /** @return This ESP32's BLE device address as a string. */
  std::string deviceAddress() const;
  /** @return Number of successful RSC Measurement notifications. */
  uint32_t notificationsSent() const;
  /** @return Number of failed RSC Measurement notifications. */
  uint32_t notificationsFailed() const;

private:
  typedef std::map<const NimBLEAdvertisedDevice *, int8_t> devicesToPowerMapType;

  friend class RscServerCallbacks;
  friend class RscMeasurementCallbacks;
  friend class RscFeatureCallbacks;
  friend class TreadmillClientCallbacks;

  BluetoothEvents *m_Events;       ///< Application event receiver.
  NimBLEScan *m_Scan;              ///< NimBLE scanner used to discover FTMS devices.
  NimBLEClient *m_TreadmillClient; ///< BLE central client for the treadmill.
  NimBLEServer *m_RscServer;       ///< BLE peripheral server providing RSC.
  /** Upstream FTMS Treadmill Data characteristic. */
  NimBLERemoteCharacteristic *m_TreadmillDataCharacteristic;
  /** Downstream RSC Measurement characteristic. */
  NimBLECharacteristic *m_RscMeasurementCharacteristic;
  std::atomic<bool> m_TreadmillConnected; ///< Connection state shared with NimBLE callbacks.
  std::atomic<bool> m_RscClientConnected; ///< RSC client state shared with NimBLE callbacks.
  /** RSC subscription state shared with NimBLE callbacks. */
  std::atomic<bool> m_RscClientSubscribed;
  uint32_t m_NotificationsSent;   ///< Successful RSC notification count.
  uint32_t m_NotificationsFailed; ///< Failed RSC notification count.

  RscMeasurementCallbacks m_RscMeasurementCallbacks;   ///< Handles Measurement subscriptions.
  RscServerCallbacks m_RscServerCallbacks;             ///< Handles RSC server connections.
  RscFeatureCallbacks m_RscFeatureCallbacks;           ///< Handles Feature characteristic reads.
  TreadmillClientCallbacks m_TreadmillClientCallbacks; ///< Handles treadmill disconnects.

#ifndef AMAZFIT_SUPPORT
  /** Creates and configures the RSC GATT service and characteristics (for Garmin). */
  bool setupRscServer();
#else
  /** Creates and configures the CPS GATT service and characteristics (for Amazfit). */
  bool setupCpsServer();
#endif
  /**
   * Connects to an advertised FTMS treadmill and subscribes to its data.
   * @param device Discovered BLE device advertising FTMS.
   * @return True if connection and notification subscription succeed.
   */
  bool connectToFtmsTreadmill(const NimBLEAdvertisedDevice *device);
  /**
   * Records an RSC client connection and reports it to the event receiver.
   * @param connInfo Connection details supplied by NimBLE.
   */
  void handleRscClientConnected(NimBLEConnInfo &connInfo);
  /**
   * Clears RSC client and subscription state and reports disconnection.
   * @param reason NimBLE disconnect reason code.
   */
  void handleRscClientDisconnected(int reason);
  /**
   * Updates subscription state and reports the CCCD value.
   * @param connInfo Client connection details.
   * @param value Raw CCCD subscription value.
   */
  void handleRscSubscription(NimBLEConnInfo &connInfo, uint16_t value);
  /**
   * Reports a read of the RSC Feature characteristic.
   * @param connInfo Client connection details.
   */
  void handleRscFeatureRead(NimBLEConnInfo &connInfo);
  /**
   * Clears treadmill connection state and reports disconnection.
   * @param reason NimBLE disconnect reason code.
   */
  void handleTreadmillDisconnected(int reason);

  /**
   * Connects to the strongest signal of the FTMS treadmill advertising in the scan results.
   */
  void connectToStrongestFoundFtmsTreadmill(const devicesToPowerMapType &devicesToPowerMap);
};
