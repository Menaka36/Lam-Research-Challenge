#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include "HX711.h"

#define TFT_CS     22
#define TFT_DC     21
#define TFT_RST    4

#define IR_DISPLAY 17
#define IR_LED     13
#define IR_PUMP    27

#define RELAY_LED  14
#define RELAY_PUMP 26

#define LOADCELL_DOUT_PIN 16
#define LOADCELL_SCK_PIN  32

#define CALIBRATION_FACTOR 420.0
#define TARGET_ML          125.0
#define SAFETY_TIMEOUT_MS  30000
#define RELAY_ON           LOW
#define RELAY_OFF          HIGH

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
HX711 scale;

bool pumpTriggered = false;
bool pumpFinished = false;
bool ledTriggered = false;
bool lcdTriggered = false;
unsigned long pumpStartTime = 0;

bool isSensorTriggered(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(50);
    if (digitalRead(pin) == LOW) return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);

  pinMode(IR_DISPLAY, INPUT);
  pinMode(IR_LED, INPUT);
  pinMode(IR_PUMP, INPUT);
  
  pinMode(RELAY_LED, OUTPUT);
  pinMode(RELAY_PUMP, OUTPUT);
  
  digitalWrite(RELAY_LED, RELAY_OFF);
  digitalWrite(RELAY_PUMP, RELAY_OFF);

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale(CALIBRATION_FACTOR);
  scale.tare();

  tft.begin();
  tft.invertDisplay(false);
  tft.fillScreen(ILI9341_BLACK);
  delay(50);
}

void loop() {
  if (!pumpTriggered && isSensorTriggered(IR_PUMP)) {
    pumpTriggered = true;
    pumpStartTime = millis();
    digitalWrite(RELAY_PUMP, RELAY_ON);
  }

  if (pumpTriggered && !pumpFinished) {
    float currentWeight = scale.get_units(1);
    
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 500) {
      Serial.print("Water: "); Serial.print(currentWeight); Serial.println(" ml");
      lastPrint = millis();
    }

    if (currentWeight >= TARGET_ML) {
      digitalWrite(RELAY_PUMP, RELAY_OFF);
      pumpFinished = true;
    }
    
    if (millis() - pumpStartTime > SAFETY_TIMEOUT_MS) {
      digitalWrite(RELAY_PUMP, RELAY_OFF);
      pumpFinished = true;
    }
  }

  if (!ledTriggered && isSensorTriggered(IR_LED)) {
    ledTriggered = true;
    digitalWrite(RELAY_LED, RELAY_ON);
  }

  if (!lcdTriggered && isSensorTriggered(IR_DISPLAY)) {
    lcdTriggered = true;
    
    tft.fillScreen(ILI9341_BLUE);
    tft.drawRect(10, 10, 300, 220, ILI9341_WHITE);
    tft.setCursor(40, 80);
    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(3);
    tft.println("RACE FINISH!");
    
    tft.setCursor(60, 140);
    tft.setTextSize(2);
    tft.print("Water: ");
    tft.print(scale.get_units(5));
    tft.print(" ml");
  }
}
