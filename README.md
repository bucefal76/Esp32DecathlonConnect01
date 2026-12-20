# ESP32 Smart Treadmill to Garmin watch BTL bridge

Ver 1.0 2026.12.20

<b>Connect Garmin sport watch with your smart treadmill</b>

## The problem

For some :) reasons, Garmin watches are not compatible with smart treadmills that use Bluetooth with the open Fitness Machine Service protocol.
In this case, you may connect your treadmill to a smartphone with an app such as Kinomap, but your Garmin watch will not see any compatible equipment.
This happens despite your Garmin watch having all the hardware required for the job. It is frustrating!

However, Garmin watches can accept speed, cadence, and distance data from foot pod sensors. This loophole is the basis of this ESP32 program.

<b>Note: this firmware works only with Garmin watches!</b>

## What the program is

This is a BTL bridge between your treadmill and Garmin watch. 
An ESP32 Bluetooth LE bridge that reads treadmill data over the Fitness Machine Service (FTMS).
Then it republishes compatible running speed and distance data through the Running Speed and Cadence (RSC) service. 
This lets a BLE fitness client, such as a Garmin watch, receive treadmill speed and distance as if they came from a foot pod.

<b>Yes, now your Garmin watch sees real speed and distance from your treadmill during your activity!</b>

The firmware runs on the Wemos D1 R32 or ESP-WROOM-32 using the Arduino framework and NimBLE-Arduino.

## Compatibility

At this moment I have tested this firmware with:

Treadmill: Domyos-TC-0826 (RUN 500) see: https://www.decathlon.pl/p/bieznia-do-biegania-domyos-run500-skladana-16-km-h/306855/c1m8542707

Watches: Forerunner 165, Venue 3, Instinct Crossover, Fenix 7, Fenix 8.

## What it does

- Scans for BLE treadmills advertising FTMS, connects, and subscribes to Treadmill Data notifications.
- Decodes supported FTMS packet fields and prepares RSC Measurement notifications from the available speed and distance.
- Exposes an RSC GATT server with Feature and Measurement characteristics.
- Advertises as an in-shoe running speed and cadence sensor.
- Retries treadmill scans when disconnected and reports connection, packet, and notification diagnostics over serial at 115200 baud.

The battery service currently reports a fixed 100% level for compatibility testing; it is not measured from a battery.

## Build and upload

Install [PlatformIO](https://platformio.org/) and connect the ESP32 board. From this project directory, build with:

```sh
pio run -e wemos_d1_uno32
```

Upload to the board with:

```sh
pio run -e wemos_d1_uno32 -t upload
```

Open the serial monitor at 115200 baud to see startup and BLE diagnostics:

```sh
pio device monitor -b 115200
```

## How to use it

1. Flash the firmware to the Wemos D1 R32 or ESP-WROOM-32 (ESP32 first generation), then move close to the treadmill.
2. The device should automatically find and connect to an FTMS-compatible treadmill (the LED will start to blink).
    **Note: device will connect with the treadmill that has the strongest BLT signal!**
3. On your Garmin watch, press and hold the left-middle button to open the menu, then go to:
     **Watch Settings** -> **Connectivity** -> **Sensors And Accessories** -> **Add New** -> **Scan for Sensors**. 
     Add **ESP32 Treadmill Foot Pod** and wait for it to connect (the LED remains ON now).
4. Enjoy your ride!

## LED indicator

Application uses an LED connected to the D2 pin to signal machine and watch connectivity.

The LED behavior depends on the treadmill and watch connection states:
    - Neither connected: The LED is off.
    - Treadmill connected, watch disconnected: The LED blinks.
    - Watch connected: The LED remains continuously lit.
    - Treadmill connection changes while the watch is connected: The LED blinks five times.

## Firmware Architecture

Yes, this has some architecture; although AI did most of the heavy lifting, I politely asked it to structure this as an MVC app.

The `main.cpp` constructs the model, serial view, BLE adapter, and bridge controller. 
The `BridgeController` receives BLE lifecycle and treadmill-data events, delegates FTMS decoding and RSC payload preparation to `TreadmillModel`,
and asks the adapter to notify subscribed RSC clients0. 
The `SerialView` formats diagnostics and serializes output with a FreeRTOS mutex. Aidiotnally it uses LED controller to do LED blinking patterns.

```mermaid
classDiagram
    direction LR

    class BluetoothEvents {
        <<interface>>
        +onTreadmillData(data, length)
        +onTreadmillDisconnected(reason)
        +onRscClientConnected(address)
    }

    class BridgeController {
        -bluetooth : NimbleBluetoothAdapter
        -model : TreadmillModel
        -view : SerialView
        +begin()
        +update()
        +onTreadmillData(data, length)
    }

    class NimbleBluetoothAdapter {
        +begin(events)
        +scanForTreadmill()
        +startRscAdvertising()
        +notifyRscMeasurement(data, length)
    }

    class TreadmillModel {
        +ingestFtmsPacket(data, length) bool
        +latestFrame() TreadmillFrame
        +rscMeasurement() RscMeasurement
        +shouldNotifyRsc() bool
    }

    class TreadmillFrame {
        +flags
        +instantaneousSpeed
        +averageSpeed
        +totalDistance
    }

    class RscMeasurement {
        +speed
        +distance
        +payload
        +length
    }

    class SerialView {
        -outputMutex
        +begin() bool
        +printTreadmillFrame(frame)
        +printRscStatus(status)
    }

    BluetoothEvents <|.. BridgeController
    BridgeController --> NimbleBluetoothAdapter : controls
    BridgeController --> TreadmillModel : decodes FTMS
    BridgeController --> SerialView : reports status
    NimbleBluetoothAdapter --> BluetoothEvents : emits BLE events
    TreadmillModel --> TreadmillFrame : decodes into
    TreadmillModel --> RscMeasurement : prepares
    NimbleBluetoothAdapter ..> RscMeasurement : sends notifications
    SerialView ..> TreadmillFrame : formats
    SerialView ..> RscMeasurement : reports
```

## Source layout

- `src/main.cpp` — creates the application objects and drives the bridge.
- `include/Bluetooth/` — BLE adapter and event interface declarations.
- `src/Bluetooth/` — BLE adapter implementation and internal UUID definitions.
- `include/Controler/` and `src/Controler/` — application-level BLE event handling and bridge workflow.
- `include/Model/` and `src/Model/` — FTMS packet decoding and RSC measurement conversion.
- `include/View/` — serial view declaration.
- `src/View/` — serial diagnostics and LED indicator implementation and private declaration.
- `platformio.ini` — ESP32 board, framework, and library configuration.


## Who created that?

Yes, this is vibe-coded shit, but it is tested and works (and code does not look too bad).