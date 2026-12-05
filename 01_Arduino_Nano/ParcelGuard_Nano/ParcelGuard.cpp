#include "ParcelGuard.h"

// ================= SENSOR IMPLEMENTATION =================
const char ParcelSensors::keys[4][4] = {
  {'1','2','3','A'}, {'4','5','6','B'},
  {'7','8','9','C'}, {'*','0','#','D'}
};
ParcelSensors::ParcelSensors(Print &diagnostics)
  : log(diagnostics), rfid(RFID_SS, RFID_RST) {}

void ParcelSensors::begin() {
  pinMode(IR_PIN, INPUT_PULLUP);
  pinMode(REED_PIN, INPUT_PULLUP);
  irDetected = lastIR = digitalRead(IR_PIN) == LOW;
  doorOpen = lastDoor = digitalRead(REED_PIN) == HIGH;
  Wire.begin();
  Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);
#endif
  keypadOnline = pcfWrite(0xFFFF);
  pinMode(RFID_SS, OUTPUT);
  digitalWrite(RFID_SS, HIGH);
  SPI.begin();
  rfid.PCD_Init();
  delay(50);
  rfid.PCD_AntennaOn();
  rfid.PCD_SetAntennaGain(MFRC522::RxGain_max);
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  rfidOnline = version != 0 && version != 255;
  scale.begin(HX711_DT, HX711_SCK);
  digitalWrite(HX711_SCK, LOW);
  if (digitalRead(HX711_SCK) == HIGH) {
    pinMode(HX711_SCK, INPUT);
    hxClockFault = true;
  }
  loadCalibration();
  startupTime = lastWeight = millis();
}
void ParcelSensors::checkModules() {
  bool found = checkI2C(PCF_ADDRESS);
  if (found && !keypadOnline) found = pcfWrite(0xFFFF);
  keypadOnline = found;
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  rfidOnline = version != 0 && version != 255;
}
bool ParcelSensors::readRFID() {
  return rfidOnline && rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial();
}
const MFRC522::Uid &ParcelSensors::uid() const { return rfid.uid; }
void ParcelSensors::haltRFID() {
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
bool ParcelSensors::checkDoor() {
  bool current = digitalRead(REED_PIN) == HIGH;
  if (current != lastDoor) { lastDoor = current; doorChanged = millis(); }
  if (millis() - doorChanged >= 50 && current != doorOpen) {
    doorOpen = current;
    return true;
  }
  return false;
}
char ParcelSensors::readKeypad() {
  if (millis() - lastKeyScan < 15) return 0;
  lastKeyScan = millis();
  char key = scanKeypad();
  if (key != previousKey) { previousKey = key; keyChanged = millis(); }
  if (millis() - keyChanged >= 50 && key != stableKey) {
    stableKey = key;
    return stableKey;
  }
  return 0;
}
void ParcelSensors::startCalibration(float grams) {
  referenceWeight = grams;
  calibrationTotal = 0;
  calibrationCount = 0;
  calibrationStarted = millis();
  calibrating = true;
  resetWeight();
}
void ParcelSensors::sleepSensors() {
  if (rfidOnline) rfid.PCD_AntennaOff();
  if (!hxClockFault) scale.power_down();
}
void ParcelSensors::wakeSensors() {
  if (!hxClockFault) scale.power_up();
  if (rfidOnline) rfid.PCD_AntennaOn();
  hxOnline = false;
  lastWeight = millis();
  zeroTotal = 0;
  zeroCount = 0;
  irDetected = lastIR = digitalRead(IR_PIN) == LOW;
  doorOpen = lastDoor = digitalRead(REED_PIN) == HIGH;
  resetWeight();
}

bool ParcelSensors::pcfWrite(uint16_t data) {
  Wire.beginTransmission(PCF_ADDRESS);
  Wire.write((uint8_t)(data & 0xFF));
  Wire.write((uint8_t)(data >> 8));
  return Wire.endTransmission() == 0;
}

uint16_t ParcelSensors::pcfRead() {
  Wire.requestFrom(
    (uint8_t)PCF_ADDRESS,
    (uint8_t)2
  );
  if (Wire.available() != 2) {
    keypadOnline = false;
    return 0xFFFF;
  }
  uint16_t lowByte = Wire.read();
  uint16_t highByte = Wire.read();
  return lowByte | (highByte << 8);
}

char ParcelSensors::scanKeypad() {
  if (!keypadOnline) return 0;
  char found = 0;
  byte count = 0;
  for (byte row = 0; row < 4; row++) {
    uint16_t output =
      0xFFFF & ~(1U << row);
    if (!pcfWrite(output)) {
      keypadOnline = false;
      return 0;
    }
    delayMicroseconds(150);
    uint16_t input = pcfRead();
    if (!keypadOnline) return 0;
    for (byte col = 0; col < 4; col++) {
      if (!(input & (1U << (col + 4)))) {
        found = keys[row][col];
        count++;
      }
    }
  }
  pcfWrite(0xFFFF);
  return count == 1 ? found : 0;
}

void ParcelSensors::checkIR() {
  bool current =
    digitalRead(IR_PIN) == LOW;
  if (current != lastIR) {
    lastIR = current;
    irChanged = millis();
  }
  if (millis() - irChanged >= 150) {
    irDetected = current;
  }
}

void ParcelSensors::loadCalibration() {
  calibrated = true; // provisional factor permits estimated readings
  referenceCalibrated = false;
  if (EEPROM.read(20) == 0xAC) {
    float saved;
    EEPROM.get(21, saved);
    if (isfinite(saved) &&
        fabs(saved) >= 0.001 &&
        fabs(saved) <= 10000000.0) {
      calibrationFactor = saved;
      calibrated = true;
      referenceCalibrated = true;
    }
  }
  scale.set_scale(calibrationFactor);
}

void ParcelSensors::resetWeight() {
  sampleIndex = 0;
  sampleCount = 0;
  weightReady = false;
  weightDetected = false;
}

void ParcelSensors::checkWeight(bool unlocked) {
  if (unlocked) {
    resetWeight();
    return;
  }
  if (calibrating &&
      millis() - calibrationStarted > 8000) {
    calibrating = false;
    log.println(F("E,CALIBRATION_TIMEOUT"));
  }
  if (hxClockFault) return;
  if (digitalRead(HX711_SCK) == HIGH) {
    pinMode(HX711_SCK, INPUT);
    hxClockFault = true;
    hxOnline = false;
    resetWeight();
    log.println(F("HX711 SCK STUCK HIGH"));
    return;
  }
  if (!scale.is_ready()) {
    if (millis() - lastWeight > 2000) {
      hxOnline = false;
      resetWeight();
      if (!zeroComplete) {
        zeroTotal = 0;
        zeroCount = 0;
      }
    }
    return;
  }
  long reading = scale.read();
  // Reject saturated values or stuck-low
  // data after the read cycle.
  if (reading == 8388607L ||
      reading == -8388608L ||
      digitalRead(HX711_DT) == LOW) {
    hxOnline = false;
    resetWeight();
    if (!zeroComplete) { zeroTotal = 0; zeroCount = 0; }
    if (calibrating) { calibrationTotal = 0; calibrationCount = 0; }
    return;
  }
  rawWeight = reading;
  hxOnline = true;
  lastWeight = millis();
  // AUTOMATIC ZERO AT STARTUP
  if (!zeroComplete) {
    if (millis() - startupTime < 1000) {
      return;
    }
    if (irDetected ||
        digitalRead(IR_PIN) == LOW ||
        doorOpen ||
        digitalRead(REED_PIN) == HIGH) {
      zeroTotal = 0;
      zeroCount = 0;
      return;
    }
    zeroTotal += rawWeight;
    zeroCount++;
    if (zeroCount >= 20) {
      zeroOffset = zeroTotal / zeroCount;
      scale.set_offset(zeroOffset);
      zeroComplete = true;
      weightGrams = 0;
      log.println(F("AUTO ZERO COMPLETE"));
      log.println(F("WEIGHT: 0.00 g"));
    }
    return;
  }
  // REFERENCE WEIGHT CALIBRATION
  if (calibrating) {
    calibrationTotal += rawWeight;
    calibrationCount++;
    if (calibrationCount >= 20) {
      float average =
        calibrationTotal / 20.0;
      float factor =
        (average - zeroOffset) /
        referenceWeight;
      calibrating = false;
      if (isfinite(factor) &&
          fabs(factor) >= 0.001 &&
          fabs(factor) <= 10000000.0) {
        calibrationFactor = factor;
        calibrated = true;
        referenceCalibrated = true;
        scale.set_scale(factor);
        EEPROM.update(20, 0);
        EEPROM.put(21, factor);
        EEPROM.update(20, 0xAC);
        resetWeight();
        log.println(F("E,CALIBRATION_COMPLETE"));
        log.print(F("FACTOR: "));
        log.println(factor, 6);
      } else {
        log.println(F("E,CALIBRATION_FAILED"));
      }
    }
    return;
  }
  if (!calibrated) return;
  float current =
    (rawWeight - zeroOffset) /
    calibrationFactor;
  samples[sampleIndex] = current;
  sampleIndex =
    (sampleIndex + 1) % 10;
  if (sampleCount < 10) {
    sampleCount++;
  }
  if (sampleCount < 10) return;
  float total = 0;
  for (byte i = 0; i < 10; i++) {
    total += samples[i];
  }
  weightGrams = total / 10.0;
  if (fabs(weightGrams) < 2.0) {
    weightGrams = 0;
  }
  if (weightGrams < -30.0 ||
      weightGrams > 5000.0) {
    weightReady = false;
    weightDetected = false;
    return;
  }
  weightReady = true;
  if (weightGrams >= DETECT_WEIGHT) {
    weightDetected = true;
  } else if (weightGrams <= EMPTY_WEIGHT) {
    weightDetected = false;
  }
}

bool ParcelSensors::checkI2C(byte address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

// ================= COMMUNICATION IMPLEMENTATION =================
#include <string.h>
#include <stdlib.h>



void Communication::begin() { serial.begin(9600); }
void Communication::flush() { serial.flush(); }
void Communication::resetInput() {
  while (serial.available()) serial.read();
  length = 0;
  overflow = false;
}
char *Communication::receive() {
  // Read at most 24 bytes per call; never wait for a complete line.
  for (byte budget = 0; budget < 24 && serial.available(); ++budget) {
    char c = serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      bool valid = length > 0 && !overflow;
      buffer[length] = '\0';
      length = 0;
      overflow = false;
      if (valid) return buffer;
    } else if (length < sizeof(buffer) - 1) {
      buffer[length++] = c;
    } else overflow = true;
  }
  return nullptr;
}
bool Communication::decode(char *line, ParcelCommand &command) {
  command.id = "LOCAL";
  command.operation = line;
  command.argument = "-";
  if (!strncmp(line, "CAL ", 4)) {
    command.operation = "CAL";
    command.argument = line + 4;
  } else if (!strncmp(line, "PG,", 3)) {
    char *context = nullptr;
    command.id = strtok_r(line + 3, ",", &context);
    command.operation = strtok_r(nullptr, ",", &context);
    command.argument = strtok_r(nullptr, ",", &context);
    if (!command.id || !command.operation || !command.argument ||
        strtok_r(nullptr, ",", &context)) return false;
  }
  return true;
}
void Communication::ack(const char *id, bool ok) {
  serial.print(F("ACK,"));
  serial.print(id);
  serial.println(ok ? F(",OK") : F(",REJECTED"));
}
void Communication::event(const __FlashStringHelper *name) {
  serial.print(F("E,"));
  serial.println(name);
}
void Communication::sendTelemetry(const ParcelTelemetry &d) {
  serial.print(F("PG3,"));
  serial.print(d.mode);
  serial.print(',');
  if (d.weightValid) serial.print(d.grams, 1); else serial.print(-1);
  serial.print(','); serial.print(d.ir);
  serial.print(','); serial.print(d.doorClosed);
  serial.print(','); serial.print(d.box);
  serial.print(','); serial.print(d.lock);
  serial.print(','); serial.print(d.buzzer);
  serial.print(','); serial.print(d.green);
  serial.print(','); serial.print(d.red);
  serial.print(','); serial.print(d.attempts);
  serial.print(','); serial.print(d.alarm);
  serial.print(','); serial.print(d.rfid);
  serial.print(','); serial.print(d.keypad);
  serial.print(','); serial.print(d.lcd);
  serial.print(','); serial.print(d.hx);
  serial.print(','); serial.print(d.calibrated);
  serial.print(','); serial.print(d.zero);
  serial.print(','); serial.print(d.cards);
  serial.print(','); serial.print(d.riderActive);
  serial.print(','); serial.print(d.lcdEnabled);
  serial.println();
}
