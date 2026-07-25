#include "BLE/BLE.h"

// BLE Server Callbacks
class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    isDeviceConnected = true;
    Serial.println("BLE Client Connected");
  }

  void onDisconnect(BLEServer* pServer) {
    isDeviceConnected = false;
    Serial.println("BLE Client Disconnected");
    BLEDevice::startAdvertising();
  }
};

// BLE Characteristic Callbacks - Receive card payload from app: <card_id>|<grading_company>|<grade>
class CardIdCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String value = pCharacteristic->getValue().c_str();
    if (value.length() > 0) {
      int sep1 = value.indexOf('|');
      int sep2 = (sep1 >= 0) ? value.indexOf('|', sep1 + 1) : -1;
      if (sep1 < 0 || sep2 < 0) {
        Serial.println("BLE write: invalid format, expected <card_id>|<grading_company>|<grade>");
        return;
      }
      currentCardId = value.substring(0, sep1);
      currentGradingCompany = value.substring(sep1 + 1, sep2);
      currentGrade = value.substring(sep2 + 1);
      preferences.putString("cardid", currentCardId);
      preferences.putString("gradco", currentGradingCompany);
      preferences.putString("grade", currentGrade);
      Serial.printf("Received: card=%s company=%s grade=%s\n",
        currentCardId.c_str(), currentGradingCompany.c_str(), currentGrade.c_str());
      isFetchRequested = true; // defer actual fetch to main loop to avoid BLE callback deadlock
    }
  }
};

// Create and start BLE server/characteristics
void createAndStartBLEServer() {
  Serial.println(F("Init BLE: creating server and advertising"));
  BLEDevice::init(deviceNameStr.c_str());

  // Keep BLE objects as local references; no need for global pointers
  BLEServer* pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService = pServer->createService(SERVICE_UUID);

  // Card ID Characteristic (Write) - app sends card ID to device
  BLECharacteristic* pCardIdCharacteristic = pService->createCharacteristic(
    CARD_ID_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  pCardIdCharacteristic->setCallbacks(new CardIdCallbacks());

  pService->start();

  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  BLEAdvertisementData advData;
  BLEAdvertisementData scanResp;
  pAdvertising->addServiceUUID(BLEUUID(SERVICE_UUID));
  std::string mfr = "FlexBox;fw=v0.1";
  advData.setManufacturerData(mfr);
  scanResp.setName(deviceNameStr.c_str());
  pAdvertising->setAdvertisementData(advData);
  pAdvertising->setScanResponseData(scanResp);
  pAdvertising->start();
}
