#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

class NimBLEAddress
{
public:
  explicit NimBLEAddress(std::string value = {}) : m_Value(value) {}
  std::string toString() const { return m_Value; }

private:
  std::string m_Value;
};

class NimBLEUUID
{
public:
  NimBLEUUID(const char *value) : m_Value(value) {}
  NimBLEUUID(const std::string &value) : m_Value(value) {}
  bool operator==(const NimBLEUUID &other) const { return m_Value == other.m_Value; }

private:
  std::string m_Value;
};

class NimBLEAdvertisedDevice
{
public:
  NimBLEAdvertisedDevice(std::string name = {}, std::string address = {},
                         int8_t rssi = 0, bool ftms = false,
                         bool connectable = true, int8_t txPower = 0)
      : m_Name(name),
        m_Address(address),
        m_Rssi(rssi),
        m_Ftms(ftms),
        m_Connectable(connectable),
        m_TxPower(txPower)
  {
  }

  std::string getName() const { return m_Name; }
  NimBLEAddress getAddress() const { return NimBLEAddress(m_Address); }
  int8_t getRSSI() const { return m_Rssi; }
  bool isAdvertisingService(const NimBLEUUID &) const { return m_Ftms; }
  bool isConnectable() const { return m_Connectable; }
  int8_t getTXPower() const { return m_TxPower; }

private:
  std::string m_Name;
  std::string m_Address;
  int8_t m_Rssi;
  bool m_Ftms;
  bool m_Connectable;
  int8_t m_TxPower;
};

class NimBLEScanResults
{
public:
  int getCount() const { return static_cast<int>(m_Devices.size()); }

  const NimBLEAdvertisedDevice *getDevice(int index) const
  {
    return m_Devices.at(static_cast<size_t>(index));
  }

  std::vector<const NimBLEAdvertisedDevice *> m_Devices;
};

class NimBLEScan
{
public:
  void setInterval(uint16_t) {}
  void setWindow(uint16_t) {}
  void setActiveScan(bool active) { m_ActiveScan = active; }

  NimBLEScanResults getResults(uint32_t duration, bool continueScan)
  {
    m_Duration = duration;
    m_ContinueScan = continueScan;
    return m_Results;
  }

  void setResults(const std::vector<const NimBLEAdvertisedDevice *> &devices)
  {
    m_Results.m_Devices = devices;
  }

  bool m_ActiveScan = false;
  uint32_t m_Duration = 0;
  bool m_ContinueScan = true;

private:
  NimBLEScanResults m_Results;
};

class NimBLEConnInfo
{
public:
  NimBLEAddress getAddress() const { return NimBLEAddress("00:00:00:00:00:00"); }
};

class NimBLEServer;
class NimBLEClient;
class NimBLECharacteristic;
class NimBLERemoteCharacteristic;

class NimBLEServerCallbacks
{
public:
  virtual ~NimBLEServerCallbacks() {}
  virtual void onConnect(NimBLEServer *, NimBLEConnInfo &) {}
  virtual void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) {}
};

class NimBLECharacteristicCallbacks
{
public:
  virtual ~NimBLECharacteristicCallbacks() {}
  virtual void onSubscribe(NimBLECharacteristic *, NimBLEConnInfo &, uint16_t) {}
  virtual void onRead(NimBLECharacteristic *, NimBLEConnInfo &) {}
};

class NimBLEClientCallbacks
{
public:
  virtual ~NimBLEClientCallbacks() {}
  virtual void onDisconnect(NimBLEClient *, int) {}
};

class NimBLECharacteristic
{
public:
  void setValue(const std::string &) {}
  void setValue(uint8_t) {}
  void setValue(const uint8_t *, size_t) {}
  void setCallbacks(NimBLECharacteristicCallbacks *) {}
  bool notify() { return true; }
};

class NimBLEService
{
public:
  NimBLECharacteristic *createCharacteristic(const std::string &, uint32_t,
                                              size_t = 0)
  {
    static NimBLECharacteristic characteristic;
    return &characteristic;
  }
};

class NimBLEAdvertising;
class NimBLEAdvertisementData
{
public:
  bool setFlags(uint8_t) { return true; }
  bool setAppearance(uint16_t) { return true; }
  bool addServiceUUID(const NimBLEUUID &) { return true; }
  bool setName(const std::string &) { return true; }
};

class NimBLEAdvertising
{
public:
  void enableScanResponse(bool) {}
  bool setAdvertisementData(const NimBLEAdvertisementData &) { return true; }
  bool setScanResponseData(const NimBLEAdvertisementData &) { return true; }
  bool isAdvertising() const { return false; }
  bool start() { return true; }
};

class NimBLEServer
{
public:
  void setCallbacks(NimBLEServerCallbacks *) {}
  NimBLEService *createService(const std::string &)
  {
    static NimBLEService service;
    return &service;
  }
  bool start() { return true; }
};

class NimBLERemoteCharacteristic
{
public:
  bool canNotify() const { return true; }

  template <typename Callback>
  bool subscribe(bool, Callback, bool)
  {
    return true;
  }
};

class NimBLERemoteService
{
public:
  NimBLERemoteCharacteristic *getCharacteristic(const std::string &)
  {
    static NimBLERemoteCharacteristic characteristic;
    return &characteristic;
  }
};

class NimBLEClient
{
public:
  void setClientCallbacks(NimBLEClientCallbacks *) {}
  bool connect(const NimBLEAdvertisedDevice *device)
  {
    m_LastConnectedDevice = device;
    return m_ConnectResult;
  }
  NimBLERemoteService *getService(const std::string &)
  {
    static NimBLERemoteService service;
    return &service;
  }
  void disconnect() {}

  const NimBLEAdvertisedDevice *m_LastConnectedDevice = nullptr;
  bool m_ConnectResult = false;
};

struct NIMBLE_PROPERTY
{
  enum
  {
    READ = 1,
    NOTIFY = 2
  };
};

class NimBLEDevice
{
public:
  static bool init(const char *) { return true; }

  static NimBLEScan *getScan()
  {
    static NimBLEScan scan;
    return &scan;
  }

  static NimBLEServer *createServer()
  {
    static NimBLEServer server;
    return &server;
  }

  static NimBLEClient *createClient()
  {
    static NimBLEClient client;
    return &client;
  }

  static NimBLEAdvertising *getAdvertising()
  {
    static NimBLEAdvertising advertising;
    return &advertising;
  }

  static NimBLEAddress getAddress() { return NimBLEAddress("00:00:00:00:00:01"); }
};
