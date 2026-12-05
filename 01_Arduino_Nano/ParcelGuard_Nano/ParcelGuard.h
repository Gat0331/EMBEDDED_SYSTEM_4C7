#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <HX711.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <avr/power.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

// ================= PIN ASSIGNMENTS =================
#define RFID_RST      2
#define HX711_DT      3
#define HX711_SCK     4
#define IR_PIN        5
#define GREEN_LED     6
#define BUZZER_PIN    7
#define SOLENOID_PIN  8
#define REED_PIN      9
#define RFID_SS       10
#define RED_LED       A0
#define PCF_ADDRESS   0x20
#define LCD_ADDRESS   0x27

constexpr byte WAKE_PIN = A1;
constexpr float DETECT_WEIGHT = 50.0f;
constexpr float EMPTY_WEIGHT = 30.0f;

// ================= SHARED DATA STRUCTURES =================
struct ParcelTelemetry {
  byte mode;
  float grams;
  bool weightValid;
  bool ir, doorClosed;
  byte box;
  bool lock, buzzer, green, red;
  byte attempts;
  bool alarm, rfid, keypad, lcd, hx, calibrated, zero;
  byte cards;
  bool riderActive, lcdEnabled;
};

struct ParcelCommand {
  const char *id, *operation, *argument;
};

// ================= SENSOR CLASS =================
class ParcelSensors {
private:
  Print &log;
  MFRC522 rfid;
  HX711 scale;
  bool rfidOnline = false, keypadOnline = false;
  bool hxOnline = false, hxClockFault = false;
  bool irDetected = false, doorOpen = false;
  bool lastIR = false, lastDoor = false;
  unsigned long irChanged = 0, doorChanged = 0;
  bool referenceCalibrated = false;
  float calibrationFactor = 125.38f;
  bool zeroComplete = false;
  bool calibrated = false;
  bool weightReady = false;
  bool weightDetected = false;
  long rawWeight = 0;
  long zeroOffset = 0;
  long zeroTotal = 0;
  byte zeroCount = 0;
  float weightGrams = 0;
  unsigned long lastWeight = 0;
  unsigned long startupTime = 0;
  float samples[10];
  byte sampleIndex = 0;
  byte sampleCount = 0;
  // Calibration collection
  bool calibrating = false;
  float referenceWeight = 0;
  long calibrationTotal = 0;
  byte calibrationCount = 0;
  unsigned long calibrationStarted = 0;
  char previousKey = 0, stableKey = 0;
  unsigned long keyChanged = 0, lastKeyScan = 0;
  static const char keys[4][4];
  bool pcfWrite(uint16_t data);
  uint16_t pcfRead();
  char scanKeypad();
  void loadCalibration();
public:
  explicit ParcelSensors(Print &diagnostics);
  void begin();
  void checkModules();
  bool checkI2C(byte address);
  bool checkDoor(); // true only on a debounced change
  void checkIR();
  void checkWeight(bool unlocked);
  char readKeypad(); // new debounced key, or zero
  bool readRFID();
  const MFRC522::Uid &uid() const;
  void haltRFID();
  void resetWeight();
  void startCalibration(float grams);
  void sleepSensors();
  void wakeSensors();
  bool doorClosedRaw() const { return digitalRead(REED_PIN) == LOW; }
  bool getRfidOnline() const { return rfidOnline; }
  bool getKeypadOnline() const { return keypadOnline; }
  bool getHxOnline() const { return hxOnline; }
  bool getHxClockFault() const { return hxClockFault; }
  bool getIrDetected() const { return irDetected; }
  bool getDoorOpen() const { return doorOpen; }
  bool getZeroComplete() const { return zeroComplete; }
  bool getCalibrated() const { return calibrated; }
  bool getReferenceCalibrated() const { return referenceCalibrated; }
  bool getWeightReady() const { return weightReady; }
  bool getWeightDetected() const { return weightDetected; }
  float getWeightGrams() const { return weightGrams; }
  bool getCalibrating() const { return calibrating; }
  byte getCalibrationCount() const { return calibrationCount; }
};

// ================= COMMUNICATION CLASS =================
class Communication {
private:
  HardwareSerial &serial;
  char buffer[64];
  byte length = 0;
  bool overflow = false;
public:
  explicit Communication(HardwareSerial &port) : serial(port) {}
  void begin();
  char *receive();
  void resetInput();
  void flush();
  bool decode(char *line, ParcelCommand &command);
  void ack(const char *id, bool ok);
  void event(const __FlashStringHelper *name);
  void sendTelemetry(const ParcelTelemetry &data);
  // Diagnostic output shares the UART; ESP32 ignores non-protocol lines.
  HardwareSerial &port() { return serial; }
};
