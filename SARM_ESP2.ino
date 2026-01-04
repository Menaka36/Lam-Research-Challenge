#include <Arduino.h>
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

#define M1_EN_A_PIN 4  
#define M1_IN1_PIN 25
#define M1_IN2_PIN 26

#define M2_EN_B_PIN 2  
#define M2_IN3_PIN 27
#define M2_IN4_PIN 13

#define M3_EN_A_PIN 0  
#define M3_IN1_PIN 14
#define M3_IN2_PIN 12

#define M4_EN_B_PIN 15 
#define M4_IN3_PIN 19
#define M4_IN4_PIN 5

const int freq = 5000;
const int resolution = 8;

int speedVal = 200;

void setup() {
  SerialBT.begin("ESP32_RC_Car");

  pinMode(M1_IN1_PIN, OUTPUT); pinMode(M1_IN2_PIN, OUTPUT);
  pinMode(M2_IN3_PIN, OUTPUT); pinMode(M2_IN4_PIN, OUTPUT);
  pinMode(M3_IN1_PIN, OUTPUT); pinMode(M3_IN2_PIN, OUTPUT);
  pinMode(M4_IN3_PIN, OUTPUT); pinMode(M4_IN4_PIN, OUTPUT);

  ledcAttach(M1_EN_A_PIN, freq, resolution);
  ledcAttach(M2_EN_B_PIN, freq, resolution);
  ledcAttach(M3_EN_A_PIN, freq, resolution);
  ledcAttach(M4_EN_B_PIN, freq, resolution);
}

void driveMotor(int in1Pin, int in2Pin, int pwmPin, int speed) {
  if (speed > 0) {
    digitalWrite(in1Pin, HIGH);
    digitalWrite(in2Pin, LOW);
    ledcWrite(pwmPin, speed);
  } 
  else if (speed < 0) {
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, HIGH);
    ledcWrite(pwmPin, -speed);
  } 
  else {
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, LOW);
    ledcWrite(pwmPin, 0);
  }
}

void loop() {
  if (SerialBT.available()) {
    char command = SerialBT.read();

    if (command == 'F') {
      driveMotor(M1_IN1_PIN, M1_IN2_PIN, M1_EN_A_PIN, speedVal);
      driveMotor(M2_IN3_PIN, M2_IN4_PIN, M2_EN_B_PIN, speedVal);
      driveMotor(M3_IN1_PIN, M3_IN2_PIN, M3_EN_A_PIN, speedVal);
      driveMotor(M4_IN3_PIN, M4_IN4_PIN, M4_EN_B_PIN, speedVal);
    } 
    else if (command == 'B') {
      driveMotor(M1_IN1_PIN, M1_IN2_PIN, M1_EN_A_PIN, -speedVal);
      driveMotor(M2_IN3_PIN, M2_IN4_PIN, M2_EN_B_PIN, -speedVal);
      driveMotor(M3_IN1_PIN, M3_IN2_PIN, M3_EN_A_PIN, -speedVal);
      driveMotor(M4_IN3_PIN, M4_IN4_PIN, M4_EN_B_PIN, -speedVal);
    } 
    else if (command == 'L') {
      driveMotor(M1_IN1_PIN, M1_IN2_PIN, M1_EN_A_PIN, -speedVal);
      driveMotor(M2_IN3_PIN, M2_IN4_PIN, M2_EN_B_PIN, -speedVal);
      driveMotor(M3_IN1_PIN, M3_IN2_PIN, M3_EN_A_PIN, speedVal);
      driveMotor(M4_IN3_PIN, M4_IN4_PIN, M4_EN_B_PIN, speedVal);
    } 
    else if (command == 'R') {
      driveMotor(M1_IN1_PIN, M1_IN2_PIN, M1_EN_A_PIN, speedVal);
      driveMotor(M2_IN3_PIN, M2_IN4_PIN, M2_EN_B_PIN, speedVal);
      driveMotor(M3_IN1_PIN, M3_IN2_PIN, M3_EN_A_PIN, -speedVal);
      driveMotor(M4_IN3_PIN, M4_IN4_PIN, M4_EN_B_PIN, -speedVal);
    } 
    else if (command == 'S') {
      driveMotor(M1_IN1_PIN, M1_IN2_PIN, M1_EN_A_PIN, 0);
      driveMotor(M2_IN3_PIN, M2_IN4_PIN, M2_EN_B_PIN, 0);
      driveMotor(M3_IN1_PIN, M3_IN2_PIN, M3_EN_A_PIN, 0);
      driveMotor(M4_IN3_PIN, M4_IN4_PIN, M4_EN_B_PIN, 0);
    }
    else if (command == '0') speedVal = 100;
    else if (command == '1') speedVal = 140;
    else if (command == '2') speedVal = 180;
    else if (command == '3') speedVal = 220;
    else if (command == '4') speedVal = 255;
  }
  delay(20);
}
