/*
 * 센서부 (BLE Peripheral)
 * 빗물센서 + 진동센서 감지 → BLE 특성으로 광고
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

// 시뮬레이션 모드 (테스트용)
bool SIMULATION_MODE = true;

// 센서 핀
const int rainSensorPin = 25;
const int shockSensorPin = 26;

// BLE 서비스/특성 UUID (고유값)
#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890AB"
#define CHARACTERISTIC_UUID "87654321-4321-4321-4321-BA0987654321"

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;

void simulateSensorInput(bool &rain, bool &shock) {
  int rainChance = random(0,10);
  int shockChance = random(0,10);
  rain = (rainChance >= 2 && rainChance <= 3);
  shock = (shockChance >= 7 && shockChance <= 8);
}

void readRealSensors(bool &rain, bool &shock) {
  rain  = (digitalRead(rainSensorPin)  == LOW);
  shock = (digitalRead(shockSensorPin) == LOW);
}

class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("Central connected");
  }
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    pServer->getAdvertising()->start();
    Serial.println("Central disconnected");
  }
};

void setup() {
  Serial.begin(115200);
  pinMode(rainSensorPin, INPUT_PULLUP);
  pinMode(shockSensorPin, INPUT_PULLUP);

  BLEDevice::init("RainSensorESP32");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  pCharacteristic->setValue("0,0"); // 초기값
  pService->start();
  pServer->getAdvertising()->start();

  Serial.println("BLE Peripheral started (advertising...)");
}

void loop() {
  bool rain=false, shock=false;
  if (SIMULATION_MODE) simulateSensorInput(rain, shock);
  else readRealSensors(rain, shock);

  String data = String(rain) + "," + String(shock);
  pCharacteristic->setValue(data.c_str());
  pCharacteristic->notify(); // 데이터 전송

  Serial.print("Advertised Data: ");
  Serial.println(data);

  delay(3000); // 3초마다 광고 데이터 갱신
}
