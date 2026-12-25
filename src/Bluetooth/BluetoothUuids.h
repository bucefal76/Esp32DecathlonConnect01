#pragma once

namespace BluetoothUuids
{
    // Here are the UUIDs for the Bluetooth services and characteristics used in this project.
    // Source for these UUIDs can be found at https://www.bluetooth.com/specifications/gatt/services/
    // and https://www.bluetooth.com/specifications/gatt/characteristics/
    static const char kGapAppearanceCharacteristicUuid[] = "2A01";
    static const char kDeviceInformationServiceUuid[] = "180A";
    static const char kManufacturerNameCharacteristicUuid[] = "2A29";
    static const char kModelNumberCharacteristicUuid[] = "2A24";
    static const char kFirmwareRevisionStringUuid[] = "2A26";
    static const char kHardwareRevisionStringUuid[] = "2A27";
    static const char kBatteryServiceUuid[] = "180F";
    static const char kBatteryLevelCharacteristicUuid[] = "2A19";
    static const char kRunningSpeedAndCadenceServiceUuid[] = "1814";
    static const char kRscMeasurementCharacteristicUuid[] = "2A53";
    static const char kRscFeatureCharacteristicUuid[] = "2A54";
    static const char kCyclingPowerServiceUuid[] = "1818";
    static const char kCyclingPowerMeasurementCharacteristicUuid[] = "2A63";
    static const char kCyclingPowerFeatureCharacteristicUuid[] = "2A65";
    static const char kFitnessMachineServiceUuid[] = "1826";
    static const char kTreadmillDataCharacteristicUuid[] = "2ACD";
    // We will use the Running Speed and Cadence Service (RSC) to provide foot pod data.
    // In this case we will use In-Shoe. Fenix 7 requires that.
    static const uint16_t kRscAppearance = 0x0441;

} // namespace BluetoothUuids
