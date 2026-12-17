#include <Arduino.h>

#include "Bluetooth/NimbleBluetoothAdapter.h"
#include "Controler/BridgeController.h"
#include "Model/TreadmillModel.h"
#include "View/SerialView.h"

namespace {

TreadmillModel treadmillModel;
SerialView serialView;
NimbleBluetoothAdapter bluetoothAdapter;
BridgeController bridgeController(bluetoothAdapter,
                                  treadmillModel,
                                  serialView);

}  // namespace

void setup() {
  bridgeController.begin();
}

void loop() {
  bridgeController.update();
  delay(50);
}
