#pragma once

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include "Globals/Globals.h"

// BLE Server Callbacks
class MyServerCallbacks: public BLEServerCallbacks {};

// BLE Characteristic Callbacks - Receive card payload from app: <card_id>|<grading_company>|<grade>
class CardIdCallbacks: public BLECharacteristicCallbacks {};

// Create and start BLE server/characteristics
void createAndStartBLEServer();