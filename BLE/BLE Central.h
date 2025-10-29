/*
 * 구동부 (BLE Central)
 * 센서부 광고 수신 → "비 + 진동" 감지 시 모터 작동
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// BLE UUID 일치 시 연결
#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890AB"
#define CHARACTERISTIC_UUID "87654321-4321-4321-4321-BA0987654321"

// 모터 제어 핀 (TB6612 예시)
const int AIN1 = 13;
const int AIN2 = 12;
const int PWMA = 14;

bool deviceFound = false;
BLEAdvertisedDevice* myDevice;

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    if (advertisedDevice.haveServiceUUID() && advertisedDevice.isAdvertisingService(BLEUUID(SERVICE_UUID))) {
      Serial.println("Sensor device found!");
      myDevice = new BLEAdvertisedDevice(advertisedDevice);
      deviceFound = true;
    }
  }
};

void driveMotorClose() {
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 200);
  delay(2000);
  analogWrite(PWMA, 0);
  Serial.println("Motor closed window");
}

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(PWMA, OUTPUT);

  BLEDevice::init("");
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true);

  Serial.println("Scanning for sensor device...");
  pBLEScan->start(5, false);
}

void loop() {
  if (deviceFound) {
    deviceFound = false;

    BLEClient* pClient = BLEDevice::createClient();
    pClient->connect(myDevice);

    BLERemoteService* pRemoteService = pClient->getService(SERVICE_UUID);
    if (pRemoteService == nullptr) {
      Serial.println("Service not found");
      pClient->disconnect();
      return;
    }

    BLERemoteCharacteristic* pRemoteChar = pRemoteService->getCharacteristic(CHARACTERISTIC_UUID);
    if (pRemoteChar == nullptr) {
      Serial.println("Characteristic not found");
      pClient->disconnect();
      return;
    }

    std::string value = pRemoteChar->readValue();
    Serial.print("Received Data: ");
    Serial.println(value.c_str());

    // "1,1"이면 비와 진동 감지
    if (value == "1,1") {
      driveMotorClose();
    }

    pClient->disconnect();
    delay(3000); // 3초마다 재스캔
    BLEDevice::getScan()->start(3, false);
  }
}
