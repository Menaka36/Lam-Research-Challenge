#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include "ESP32Servo.h"

#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcdefab-1234-1234-1234-abcdefabcdef"

#define SERVO1_PIN 25
#define SERVO2_PIN 26
#define SERVO3_PIN 27
#define SERVO4_PIN 13
#define SERVO5_PIN 5

Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;
Servo servo5;
Servo* servos[] = {&servo1, &servo2, &servo3, &servo4, &servo5};
const int servoPins[] = {SERVO1_PIN, SERVO2_PIN, SERVO3_PIN, SERVO4_PIN, SERVO5_PIN};

uint8_t s1 = 90, s2 = 90, s3 = 90, s4 = 90, s5 = 90;

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;

#define ESP2_SERIAL_BAUD 115200

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) override {
    const uint8_t* data = pChar->getData();
    size_t length = pChar->getLength();

    Serial.printf("[DATA] Received %u bytes.\n", length);

    if (length >= 8) {
      uint8_t jx  = data[0];
      uint8_t jy  = data[1];
      uint8_t rot = data[2];

      uint8_t servoVals[5] = {data[3], data[4], data[5], data[6], data[7]};

      Serial.printf("[DATA] Joystick: Jx=%u, Jy=%u, Rot=%u\n", jx, jy, rot);
      Serial.printf("[DATA] Servos: S1=%u, S2=%u, S3=%u, S4=%u, S5=%u\n", 
          servoVals[0], servoVals[1], servoVals[2], servoVals[3], servoVals[4]);

      Serial2.write(jx);
      Serial2.write(jy);
      Serial2.write(rot);
      Serial.printf("[UART] Forwarded Jx, Jy, Rot to ESP2 over Serial2\n");

      for (int i = 0; i < 5; i++) {
        int angle = constrain(servoVals[i], 0, 180);
        servos[i]->write(angle);
        Serial.printf("  > Servo %d: Angle %d\n", i + 1, angle);
      }

    } else {
      Serial.println("[WARN] Received packet too short! Expected 8 bytes.");
    }

    Serial.println("---------------------------------");
  }
};

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    deviceConnected = true;
    Serial.println("[INFO] Device connected!");
  }

  void onDisconnect(BLEServer *pServer) override {
    deviceConnected = false;
    Serial.println("[INFO] Device disconnected!");
    pServer->startAdvertising();
  }
};

void setup() {
  Serial.begin(115200);
  Serial2.begin(ESP2_SERIAL_BAUD);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (int i = 0; i < 5; i++) {
    servos[i]->setPeriodHertz(50);
    servos[i]->attach(servoPins[i], 500, 2500);
    servos[i]->write(90);
  }
  delay(500);

  BLEDevice::init("ESP32-BLE-Device");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_WRITE | 
      BLECharacteristic::PROPERTY_NOTIFY | 
      BLECharacteristic::PROPERTY_WRITE_NR
  );
  pCharacteristic->setCallbacks(new MyCallbacks());
  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->start();

  Serial.println("[INFO] BLE advertising started...");
}

void loop() {
  delay(20);
}
