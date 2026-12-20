#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include <NimBLEDevice.h>

#define private public
#include "Bluetooth/NimbleBluetoothAdapter.h"
#undef private

#include <unity.h>

namespace
{
  class RecordingEvents : public BluetoothEvents
  {
  public:
    void onBleInitializationFailed() override {}
    void onBleInitialized(const std::string &) override {}
    void onGapAppearanceSetFailed(int) override {}
    void onRscServerInitializationFailed() override {}
    void onRscServerReady() override {}
    void onAdvertisingStarted(bool) override {}
    void onScanStarted() override { ++scanStarted; }
    void onScanResults(int count) override { scanResultCount = count; }
    void onDeviceDiscovered(const std::string &name, int, const std::string &,
                            bool advertisesFtms) override
    {
      discoveredNames.push_back(name);
      discoveredFtms.push_back(advertisesFtms);
    }
    void onTreadmillConnectionAttempt(const std::string &name) override
    {
      attemptedNames.push_back(name);
    }
    void onTreadmillConnectionFailed() override { ++connectionFailures; }
    void onFtmsServiceMissing() override {}
    void onTreadmillDataCharacteristicMissing() override {}
    void onTreadmillDataNotifiableError() override {}
    void onTreadmillDataSubscriptionFailed() override {}
    void onTreadmillDataSubscribed() override {}
    void onTreadmillDisconnected(int) override {}
    void onNoConnectedTreadmill() override { ++noTreadmill; }
    void onTreadmillData(const uint8_t *, size_t) override {}
    void onRscClientConnected(const std::string &) override {}
    void onRscClientDisconnected(int) override {}
    void onRscFeatureRead(const std::string &) override {}
    void onRscSubscription(const std::string &, uint16_t) override {}
    void onRscNotificationFailed() override {}

    int scanStarted = 0;
    int scanResultCount = -1;
    int connectionFailures = 0;
    int noTreadmill = 0;
    std::vector<std::string> discoveredNames;
    std::vector<bool> discoveredFtms;
    std::vector<std::string> attemptedNames;
  };

  struct ScanFixture
  {
    NimbleBluetoothAdapter adapter;
    RecordingEvents events;
    NimBLEScan scan;

    ScanFixture()
    {
      adapter.m_Events = &events;
      adapter.m_Scan = &scan;
    }

    void run(const std::vector<const NimBLEAdvertisedDevice *> &devices)
    {
      scan.setResults(devices);
      adapter.scanForTreadmill();
    }

    void assertScanStartedWithCount(size_t expectedCount)
    {
      TEST_ASSERT_EQUAL_INT(1, events.scanStarted);
      TEST_ASSERT_EQUAL_UINT32(expectedCount, events.discoveredNames.size());
      TEST_ASSERT_EQUAL_INT(static_cast<int>(expectedCount),
                            events.scanResultCount);
      TEST_ASSERT_TRUE(scan.m_ActiveScan);
      TEST_ASSERT_EQUAL_UINT32(10000, scan.m_Duration);
      TEST_ASSERT_FALSE(scan.m_ContinueScan);
    }
  };

  NimBLEAdvertisedDevice device(const std::string &name, bool treadmill,
                                int8_t txPower, bool connectable = true)
  {
    return NimBLEAdvertisedDevice(name, "00:00:00:00:00:01", -60, treadmill,
                                  connectable, txPower);
  }

  void assertAttempted(ScanFixture &fixture, const std::string &expectedName)
  {
    TEST_ASSERT_EQUAL_UINT32(1, fixture.events.attemptedNames.size());
    TEST_ASSERT_EQUAL_STRING(expectedName.c_str(),
                             fixture.events.attemptedNames.front().c_str());
    TEST_ASSERT_EQUAL_INT(1, fixture.events.connectionFailures);
    TEST_ASSERT_EQUAL_INT(0, fixture.events.noTreadmill);
  }

  void testNoDevicesFound()
  {
    ScanFixture fixture;
    fixture.run({});

    fixture.assertScanStartedWithCount(0);
    TEST_ASSERT_EQUAL_UINT32(0, fixture.events.attemptedNames.size());
    TEST_ASSERT_EQUAL_INT(1, fixture.events.noTreadmill);
  }

  void testThreeDevicesFoundButNoneAdvertisesFtms()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Device 1", false, 50);
    NimBLEAdvertisedDevice second = device("Device 2", false, 40);
    NimBLEAdvertisedDevice third = device("Device 3", false, 30);
    fixture.run({&first, &second, &third});

    fixture.assertScanStartedWithCount(3);
    TEST_ASSERT_FALSE(fixture.events.discoveredFtms[0]);
    TEST_ASSERT_FALSE(fixture.events.discoveredFtms[1]);
    TEST_ASSERT_FALSE(fixture.events.discoveredFtms[2]);
    TEST_ASSERT_EQUAL_UINT32(0, fixture.events.attemptedNames.size());
    TEST_ASSERT_EQUAL_INT(1, fixture.events.noTreadmill);
  }

  void testOnlyFirstOfFiveDevicesAdvertisesFtms()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Treadmill 1", true, 10);
    NimBLEAdvertisedDevice second = device("Device 2", false, 100);
    NimBLEAdvertisedDevice third = device("Device 3", false, 90);
    NimBLEAdvertisedDevice fourth = device("Device 4", false, 80);
    NimBLEAdvertisedDevice fifth = device("Device 5", false, 70);
    fixture.run({&first, &second, &third, &fourth, &fifth});

    fixture.assertScanStartedWithCount(5);
    assertAttempted(fixture, "Treadmill 1");
  }

  void testOnlyThirdOfFiveDevicesAdvertisesFtms()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Device 1", false, 100);
    NimBLEAdvertisedDevice second = device("Device 2", false, 90);
    NimBLEAdvertisedDevice third = device("Treadmill 3", true, 10);
    NimBLEAdvertisedDevice fourth = device("Device 4", false, 80);
    NimBLEAdvertisedDevice fifth = device("Device 5", false, 70);
    fixture.run({&first, &second, &third, &fourth, &fifth});

    fixture.assertScanStartedWithCount(5);
    assertAttempted(fixture, "Treadmill 3");
  }

  void testOnlyFifthOfFiveDevicesAdvertisesFtms()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Device 1", false, 100);
    NimBLEAdvertisedDevice second = device("Device 2", false, 90);
    NimBLEAdvertisedDevice third = device("Device 3", false, 80);
    NimBLEAdvertisedDevice fourth = device("Device 4", false, 70);
    NimBLEAdvertisedDevice fifth = device("Treadmill 5", true, 10);
    fixture.run({&first, &second, &third, &fourth, &fifth});

    fixture.assertScanStartedWithCount(5);
    assertAttempted(fixture, "Treadmill 5");
  }

  void testFiveTreadmillsSelectTheFirstWithHighestPower()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Treadmill 1", true, 50);
    NimBLEAdvertisedDevice second = device("Treadmill 2", true, 20);
    NimBLEAdvertisedDevice third = device("Treadmill 3", true, 30);
    NimBLEAdvertisedDevice fourth = device("Treadmill 4", true, 40);
    NimBLEAdvertisedDevice fifth = device("Treadmill 5", true, 10);
    fixture.run({&first, &second, &third, &fourth, &fifth});

    fixture.assertScanStartedWithCount(5);
    assertAttempted(fixture, "Treadmill 1");
  }

  void testFiveTreadmillsSelectTheThirdWithHighestPower()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Treadmill 1", true, 20);
    NimBLEAdvertisedDevice second = device("Treadmill 2", true, 30);
    NimBLEAdvertisedDevice third = device("Treadmill 3", true, 50);
    NimBLEAdvertisedDevice fourth = device("Treadmill 4", true, 40);
    NimBLEAdvertisedDevice fifth = device("Treadmill 5", true, 10);
    fixture.run({&first, &second, &third, &fourth, &fifth});

    fixture.assertScanStartedWithCount(5);
    assertAttempted(fixture, "Treadmill 3");
  }

  void testFiveTreadmillsSelectTheFifthWithHighestPower()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice first = device("Treadmill 1", true, 20);
    NimBLEAdvertisedDevice second = device("Treadmill 2", true, 30);
    NimBLEAdvertisedDevice third = device("Treadmill 3", true, 40);
    NimBLEAdvertisedDevice fourth = device("Treadmill 4", true, 10);
    NimBLEAdvertisedDevice fifth = device("Treadmill 5", true, 50);
    fixture.run({&first, &second, &third, &fourth, &fifth});

    fixture.assertScanStartedWithCount(5);
    assertAttempted(fixture, "Treadmill 5");
  }

  void testNonConnectableTreadmillIsNotSelected()
  {
    ScanFixture fixture;
    NimBLEAdvertisedDevice unavailable =
        device("Unavailable treadmill", true, 100, false);
    NimBLEAdvertisedDevice available = device("Available treadmill", true, 10);
    fixture.run({&unavailable, &available});

    fixture.assertScanStartedWithCount(2);
    assertAttempted(fixture, "Available treadmill");
  }
} // namespace

int runAllTests()
{
  UNITY_BEGIN();
  /*
    With this test we are testing NimbleBluetoothAdapter::scanForTreadmill() for searching and selecting
    the strongest (signal) FTMS treadmill device from the scan results.
    The tests are using a RecordingEvents class to record the events that are triggered during the scan and selection process.
    Each test case sets up a specific scenario with different advertised devices and checks if the correct device is selected
    for connection based on the advertised FTMS service and signal strength (TX power).
  */
  RUN_TEST(testNoDevicesFound);
  RUN_TEST(testThreeDevicesFoundButNoneAdvertisesFtms);
  RUN_TEST(testOnlyFirstOfFiveDevicesAdvertisesFtms);
  RUN_TEST(testOnlyThirdOfFiveDevicesAdvertisesFtms);
  RUN_TEST(testOnlyFifthOfFiveDevicesAdvertisesFtms);
  RUN_TEST(testFiveTreadmillsSelectTheFirstWithHighestPower);
  RUN_TEST(testFiveTreadmillsSelectTheThirdWithHighestPower);
  RUN_TEST(testFiveTreadmillsSelectTheFifthWithHighestPower);
  RUN_TEST(testNonConnectableTreadmillIsNotSelected);
  return UNITY_END();
}

#ifdef ARDUINO
void setup()
{
  runAllTests();
}

void loop() {}
#else
int main()
{
  return runAllTests();
}
#endif
