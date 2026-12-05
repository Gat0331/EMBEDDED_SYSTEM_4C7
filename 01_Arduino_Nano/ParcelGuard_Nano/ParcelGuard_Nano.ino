#include "ParcelGuard.h"
#include <LiquidCrystal_I2C.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <avr/power.h>
#include <stdlib.h>
#include <string.h>
Communication communication(Serial);
ParcelSensors sensors(communication.port());
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
char OWNER_PIN[5] = "0000"; // Example only: set a private four-digit PIN before use.
char riderPIN[5] = "";
bool riderActive=false;
enum Mode { AUTO, MAINTENANCE, SLEEP };
Mode mode=AUTO;
void setMode(Mode m);
void loadPins();
volatile bool wakeFlag=false;
ISR(PCINT1_vect){ if(!(PINC & _BV(PC1))) wakeFlag=true; }
bool enrolling=false, lcdEnabled=true;
unsigned long enrollAt=0;
// Two owner UID slots, separate from weight calibration EEPROM.
byte ownerUID[2][10];
byte ownerSize[2] = {0,0};
byte ownerCount = 0;
const bool PASSIVE_BUZZER = true;
// Matches the earlier monolithic Nano reference firmware.
// Keep the solenoid power disconnected during first logic tests.
const bool ENABLE_SOLENOID = true;
const unsigned long UNLOCK_TIME = 5000;
bool lcdOnline = false;
unsigned long startupTime = 0;
bool unlocked = false;
unsigned long unlockStarted = 0;
bool buzzerActive = false;
unsigned long buzzerStarted = 0;
unsigned long buzzerDuration = 0;
byte boxState = 0;
byte pendingState = 0;
unsigned long boxChanged = 0;
// =====================================
// SECURITY VARIABLES
// =====================================
byte failedAttempts = 0;
bool alarmActive = false;
char enteredPIN[5] = "";
byte pinLength = 0;
bool pinOverflow = false;
unsigned long lastPINEntry = 0;
// =====================================
// LCD VARIABLES
// =====================================
byte lcdPage = 0;
unsigned long lastLCD = 0;
unsigned long lastPage = 0;
bool welcomeActive = true;
bool messageActive = false;
unsigned long messageStarted = 0;
unsigned long messageDuration = 0;
unsigned long lastStatus = 0;
unsigned long lastDevices = 0;

// Application function declarations
void stopBuzzer();
void beep(int frequency,
          unsigned long duration);
void updateBuzzer();
void clearLine(byte row);
void message(
  const __FlashStringHelper *line1,
  const __FlashStringHelper *line2,
  unsigned long duration
);
void lockDoor();
void unlockDoor();
void updateLock();
void accessDenied();
void loadOwnerCards();
bool verifyRFID();
bool enrollOwnerCard();
void checkRFID();
void clearPIN();
void handleKey(char key);
void checkKeypad();
void checkDoor();
void checkParcel();
void updateLCD();
bool fourDigits(const char* p);
void savePin(byte addr,const char* p);
void telemetry();
void outputsOff();
void sleepNow();
void ack(const char* id, bool ok);
void processCommand(char* c);
void checkSerial();
void checkDevices();

void stopBuzzer() {
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW);
  buzzerActive = false;
}

void beep(int frequency,
          unsigned long duration) {
  if (alarmActive) return;
  if (PASSIVE_BUZZER) {
    tone(BUZZER_PIN, frequency);
  } else {
    digitalWrite(BUZZER_PIN, HIGH);
  }
  buzzerActive = true;
  buzzerStarted = millis();
  buzzerDuration = duration;
}

void updateBuzzer() {
  if (alarmActive) return;
  if (buzzerActive &&
      millis() - buzzerStarted >=
      buzzerDuration) {
    stopBuzzer();
  }
}

void clearLine(byte row) {
  if (!lcdOnline || !lcdEnabled) return;
  lcd.setCursor(0, row);
  lcd.print(F("                "));
  lcd.setCursor(0, row);
}

void message(
  const __FlashStringHelper *line1,
  const __FlashStringHelper *line2,
  unsigned long duration
) {
  if (!lcdOnline || !lcdEnabled) return;
  clearLine(0);
  lcd.print(line1);
  clearLine(1);
  lcd.print(line2);
  messageActive = true;
  messageStarted = millis();
  messageDuration = duration;
}

void lockDoor() {
  digitalWrite(SOLENOID_PIN, LOW);
  unlocked = false;
}

void unlockDoor() {
  if (unlocked || sensors.getCalibrating() || alarmActive) return;
  if (sensors.getDoorOpen() ||
      digitalRead(REED_PIN) == HIGH) {
    communication.port().println(F("CLOSE DOOR FIRST"));
    message(
      F("CLOSE DOOR FIRST"),
      F("TRY AGAIN"),
      2000
    );
    return;
  }
  if (!ENABLE_SOLENOID) {
    failedAttempts = 0;
    beep(2000, 300);
    communication.port().println(F("ACCESS VERIFIED"));
    communication.port().println(F("SOLENOID TEST DISABLED"));
    message(
      F("ACCESS VERIFIED"),
      F("DRIVER DISABLED"),
      2000
    );
    return;
  }
  sensors.resetWeight();
  boxState = 0;
  pendingState = 0;
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  // Activate MOSFET and 12V solenoid
  digitalWrite(SOLENOID_PIN, HIGH);
  unlocked = true;
  unlockStarted = millis();
  failedAttempts = 0;
  communication.event(F("ACCESS_GRANTED"));
  communication.port().println(F("SOLENOID: ON"));
  message(
    F("ACCESS GRANTED"),
    F("OPEN THE BOX"),
    2000
  );
  beep(2000, 300);
}

void updateLock() {
  if (!unlocked) return;
  if (digitalRead(REED_PIN) == HIGH ||
      millis() - unlockStarted >=
      UNLOCK_TIME) {
    lockDoor();
    messageActive = false;
    communication.port().println(F("SOLENOID: OFF"));
  }
}

void accessDenied() {
  if (alarmActive || unlocked) return;
  failedAttempts++;
  communication.port().println(F("ACCESS DENIED"));
  communication.port().print(F("FAILED ATTEMPTS: "));
  communication.port().println(failedAttempts);
  if (failedAttempts >= 3) {
    lockDoor();
    alarmActive = true;
    buzzerActive = true;
    if (PASSIVE_BUZZER) {
      tone(BUZZER_PIN, 2500);
    } else {
      digitalWrite(BUZZER_PIN, HIGH);
    }
    communication.event(F("SECURITY_ALARM"));
  } else {
    message(
      F("ACCESS DENIED"),
      F("TRY AGAIN"),
      2000
    );
    beep(500, 500);
  }
}

void loadOwnerCards() {
  ownerCount = 0;
  for (byte slot=0; slot<2; slot++) {
    int addr = 80 + slot*12;
    ownerSize[slot] = 0;
    if (EEPROM.read(addr)!=0xD7) continue;
    byte n=EEPROM.read(addr+1);
    if (n!=4 && n!=7 && n!=10) continue;
    for (byte i=0;i<n;i++) ownerUID[slot][i]=EEPROM.read(addr+2+i);
    ownerSize[slot]=n;
    ownerCount++;
  }
}

bool verifyRFID() {
  for (byte slot=0;slot<2;slot++) {
    if (ownerSize[slot] && ownerSize[slot]==sensors.uid().size &&
        memcmp(ownerUID[slot],sensors.uid().uidByte,ownerSize[slot])==0) return true;
  }
  return false;
}

bool enrollOwnerCard() {
  byte n=sensors.uid().size;
  if (n!=4 && n!=7 && n!=10) return false;
  for (byte slot=0;slot<2;slot++) {
    if (ownerSize[slot]) continue;
    int addr=80+slot*12;
    EEPROM.update(addr,0);
    EEPROM.update(addr+1,n);
    for (byte i=0;i<n;i++) {
      ownerUID[slot][i]=sensors.uid().uidByte[i];
      EEPROM.update(addr+2+i,ownerUID[slot][i]);
    }
    EEPROM.update(addr,0xD7);
    ownerSize[slot]=n;
    ownerCount++;
    return true;
  }
  return false;
}

void checkRFID() {
  if (unlocked || !sensors.readRFID()) return;
  communication.port().print(F("RFID UID: "));
  for (byte i = 0;
       i < sensors.uid().size;
       i++) {
    if (sensors.uid().uidByte[i] < 0x10) {
      communication.port().print('0');
    }
    communication.port().print(sensors.uid().uidByte[i], HEX);
    communication.port().print(' ');
  }
  communication.port().println();
  bool valid = verifyRFID();
  if (enrolling && mode==MAINTENANCE && ownerCount < 2) {
    if (!valid && enrollOwnerCard()) {
      enrolling=false;
      communication.event(F("RFID_REGISTERED"));
      communication.port().print(F("OWNER CARDS SAVED: "));
      communication.port().print(ownerCount); communication.port().println(F("/2"));
      message(ownerCount==1?F("CARD 1 SAVED"):F("2 CARDS SAVED"),
              ownerCount==1?F("SCAN CARD 2"):F("MASTER KEY READY"),2000);
      beep(2200,300);
    } else if (valid) {
      message(F("ALREADY SAVED"),F("SCAN OTHER CARD"),1500);
    }
    sensors.haltRFID();
    return; // Enrollment never energizes lock.
  }
  sensors.haltRFID();
  if(mode==MAINTENANCE){ communication.port().println(valid?F("E,OWNER_CARD_DETECTED"):F("E,CARD_DETECTED")); return; }
  if (valid) {
    communication.port().println(F("OWNER RFID VERIFIED"));
    failedAttempts = 0;
    pinLength = 0;
    pinOverflow = false;
    enteredPIN[0] = '\0';
    if (alarmActive) {
      alarmActive = false;
      stopBuzzer();
      communication.port().println(F("ALARM CLEARED"));
    }
    // MASTER RFID UNLOCKS SOLENOID
    unlockDoor();
  } else {
    accessDenied();
  }
}

void clearPIN() {
  pinLength = 0;
  pinOverflow = false;
  enteredPIN[0] = '\0';
}

void handleKey(char key) {
  if(mode==MAINTENANCE){ communication.port().print(F("E,KEY_TEST_")); communication.port().println(key); return; }
  if (alarmActive ||
      unlocked ||
      sensors.getCalibrating()) return;
  beep(1800, 80);
  messageActive = false;
  welcomeActive = false;
  if (key == '*') {
    clearPIN();
    return;
  }
  if (key == '#') {
    bool valid =
      pinLength == 4 &&
      !pinOverflow &&
      strcmp(enteredPIN, OWNER_PIN) == 0;
    bool rider=pinLength==4 && !pinOverflow && riderActive && strcmp(enteredPIN,riderPIN)==0;
    clearPIN();
    if(rider){
      if(ENABLE_SOLENOID && !sensors.getDoorOpen() && digitalRead(REED_PIN)==LOW && !sensors.getCalibrating()){ EEPROM.update(45,0); riderActive=false; communication.event(F("DELIVERY_USED")); unlockDoor(); }
      else message(F("CANNOT UNLOCK"),F("CHECK DOOR"),2000);
      return;
    }
    if (valid) {
      communication.port().println(F("OWNER PIN VERIFIED"));
      unlockDoor();
    } else {
      accessDenied();
    }
    return;
  }
  if (key >= '0' && key <= '9') {
    lastPINEntry = millis();
    if (pinLength < 4) {
      enteredPIN[pinLength++] = key;
      enteredPIN[pinLength] = '\0';
    } else {
      pinOverflow = true;
    }
  }
}

void checkKeypad() {
  if (pinLength > 0 && millis() - lastPINEntry >= 15000) clearPIN();
  char key = sensors.readKeypad();
  if (key) handleKey(key);
}

void checkDoor() {
  if (!sensors.doorClosedRaw() && unlocked) {
    lockDoor();
    communication.port().println(F("SOLENOID: OFF"));
  }
  if (!sensors.checkDoor()) return;
  if (sensors.getDoorOpen()) {
    communication.event(F("DOOR_OPENED"));
    message(F("DOOR OPENED"), F("PLEASE CLOSE"), 1500);
    if (mode == AUTO) beep(1500, 250);
  } else {
    communication.event(F("DOOR_CLOSED"));
    message(F("DOOR CLOSED"), F("SYSTEM READY"), 1500);
  }
}

void checkParcel() {
  byte newState;
  if (sensors.getIrDetected() ||
      (sensors.getWeightReady() && sensors.getWeightDetected())) {
    newState = 2;
  } else if (sensors.getWeightReady() && sensors.getReferenceCalibrated() && sensors.getWeightGrams() <= EMPTY_WEIGHT) {
    newState = 1;
  } else {
    newState = 0;
  }
  if (newState != pendingState) {
    pendingState = newState;
    boxChanged = millis();
  }
  if (newState == 0 ||
      millis() - boxChanged >= 1000) {
    if (boxState != newState) {
      boxState = newState;
      if (boxState == 2) {
        communication.event(F("PARCEL_DETECTED"));
        if(mode==AUTO) beep(2000, 300);
      } else if (boxState == 1) {
        communication.event(F("BOX_AVAILABLE"));
      }
    }
  }
  if(mode!=AUTO) return;
  digitalWrite(
    GREEN_LED,
    boxState == 1 ? HIGH : LOW
  );
  digitalWrite(
    RED_LED,
    boxState == 2 ? HIGH : LOW
  );
}

void updateLCD() {
  if (!lcdOnline || !lcdEnabled) return;
  if (millis() - lastLCD < 350) return;
  lastLCD = millis();
  if (alarmActive) {
    clearLine(0);
    lcd.print(F("SECURITY ALARM"));
    clearLine(1);
    lcd.print(F("SCAN OWNER RFID"));
    return;
  }
  if (unlocked) {
    clearLine(0);
    lcd.print(F("ACCESS GRANTED"));
    clearLine(1);
    lcd.print(F("OPEN THE BOX"));
    return;
  }
  if (pinLength > 0) {
    clearLine(0);
    lcd.print(F("PIN: "));
    for (byte i = 0; i < 4; i++) {
      lcd.print(i < pinLength ? '*' : '_');
    }
    clearLine(1);
    lcd.print(
      pinOverflow ?
      F("PRESS * TO CLEAR") :
      F("PRESS # TO ENTER")
    );
    return;
  }
  if (messageActive) {
    if (millis() - messageStarted <
        messageDuration) {
      return;
    }
    messageActive = false;
  }
  if (welcomeActive) {
    if (millis() - startupTime < 2500) {
      clearLine(0);
      lcd.print(F("WELCOME TO"));
      clearLine(1);
      lcd.print(F("PARCELGUARD"));
      return;
    }
    welcomeActive = false;
    lastPage = millis();
  }
  if(enrolling){clearLine(0);lcd.print(F("REGISTER CARD"));clearLine(1);lcd.print(F("SCAN OWNER CARD"));return;}
  if(mode==MAINTENANCE && !sensors.getCalibrating()){clearLine(0);lcd.print(F("MAINTENANCE"));clearLine(1);lcd.print(F("TESTING MODE"));return;}
  if (!sensors.getZeroComplete() && sensors.getHxOnline()) {
    clearLine(0); lcd.print(F("AUTO ZERO..."));
    clearLine(1); lcd.print(F("KEEP BOX EMPTY"));
    return;
  }
  if (sensors.getCalibrating()) {
    clearLine(0);
    lcd.print(F("CALIBRATING"));
    clearLine(1);
    lcd.print(sensors.getCalibrationCount());
    lcd.print(F("/20 SAMPLES"));
    return;
  }
  if (millis() - lastPage >= 3000) {
    lastPage = millis();
    lcdPage = (lcdPage + 1) % 7;
  }
  clearLine(0);
  clearLine(1);
  // PAGE 1 - PARCEL AND WEIGHT
  if (lcdPage == 0) {
    lcd.setCursor(0, 0);
    if (boxState == 2) {
      lcd.print(F("BOX: OCCUPIED"));
    } else if (boxState == 1) {
      lcd.print(F("BOX: AVAILABLE"));
    } else {
      lcd.print(F("BOX: UNKNOWN"));
    }
    lcd.setCursor(0, 1);
    if (sensors.getWeightReady()) {
      lcd.print(sensors.getReferenceCalibrated() ? F("WEIGHT:") : F("EST:"));
      lcd.print(sensors.getWeightGrams(), 1);
      lcd.print(F("g"));
    } else if (sensors.getHxClockFault()) {
      lcd.print(F("HX711 SCK ERROR"));
    } else if (!sensors.getHxOnline()) {
      lcd.print(F("HX711 ERROR"));
    } else if (!sensors.getZeroComplete()) {
      lcd.print(F("AUTO ZERO..."));
    } else if (!sensors.getCalibrated()) {
      lcd.print(F("CAL REQUIRED"));
    } else {
      lcd.print(F("WEIGHT: N/A"));
    }
  }
  // PAGE 2 - IR AND REED SWITCH
  else if (lcdPage == 1) {
    lcd.setCursor(0, 0);
    lcd.print(F("IR: "));
    lcd.print(
      sensors.getIrDetected() ?
      F("DETECTED") :
      F("CLEAR")
    );
    lcd.setCursor(0, 1);
    lcd.print(F("DOOR: "));
    lcd.print(
      sensors.getDoorOpen() ?
      F("OPEN") :
      F("CLOSED")
    );
  }
  // PAGE 3 - RFID AND HX711
  else if (lcdPage == 2) {
    lcd.setCursor(0, 0);
    lcd.print(F("RFID: "));
    lcd.print(
      sensors.getRfidOnline() ?
      F("ONLINE") :
      F("ERROR")
    );
    lcd.setCursor(0, 1);
    lcd.print(F("HX711: "));
    lcd.print(
      sensors.getHxOnline() ?
      F("ONLINE") :
      F("ERROR")
    );
  }
  // PAGE 4 - KEYPAD AND SOLENOID
  else if (lcdPage == 3) {
    lcd.setCursor(0, 0);
    lcd.print(F("KEYPAD: "));
    lcd.print(
      sensors.getKeypadOnline() ?
      F("ONLINE") :
      F("ERROR")
    );
    lcd.setCursor(0, 1);
    lcd.print(F("SOLENOID: "));
    lcd.print(
      unlocked ?
      F("ON") :
      F("OFF")
    );
  }
  // PAGE 5 - PASSWORD INSTRUCTION
  else if (lcdPage == 4) {
    lcd.setCursor(0, 0);
    lcd.print(F("ENTER 4 DIGITS"));
    lcd.setCursor(0, 1);
    lcd.print(F("PRESS # TO ENTER"));
  }
  // PAGE 6 - OCCUPANCY INDICATORS
  else if (lcdPage == 5) {
    lcd.setCursor(0, 0);
    lcd.print(F("RED LED: "));
    lcd.print(digitalRead(RED_LED) ? F("ON") : F("OFF"));
    lcd.setCursor(0, 1);
    lcd.print(F("GREEN LED: "));
    lcd.print(digitalRead(GREEN_LED) ? F("ON") : F("OFF"));
  }
  // PAGE 7 - BUZZER AND SECURITY
  else if (lcdPage == 6) {
    lcd.setCursor(0, 0);
    lcd.print(F("BUZZER: "));
    lcd.print(buzzerActive ? F("ON") : F("OFF"));
    lcd.setCursor(0, 1);
    lcd.print(F("ALARM: "));
    lcd.print(alarmActive ? F("ON") : F("OFF"));
  }
}

bool fourDigits(const char* p){if(strlen(p)!=4)return false;for(byte i=0;i<4;i++)if(p[i]<'0'||p[i]>'9')return false;return true;}

void loadPins(){
 char p[5]={0}; if(EEPROM.read(40)==0xC3){for(byte i=0;i<4;i++)p[i]=EEPROM.read(41+i);if(fourDigits(p))strcpy(OWNER_PIN,p);}
 if(EEPROM.read(45)==0xC3){for(byte i=0;i<4;i++)p[i]=EEPROM.read(46+i);if(fourDigits(p)&&strcmp(p,OWNER_PIN)){strcpy(riderPIN,p);riderActive=true;}}
}

void savePin(byte addr,const char* p){EEPROM.update(addr,0);for(byte i=0;i<4;i++)EEPROM.update(addr+1+i,p[i]);EEPROM.update(addr,0xC3);}

void telemetry() {
  ParcelTelemetry data = {
    (byte)mode, sensors.getWeightGrams(), sensors.getWeightReady() && !unlocked && !sensors.getCalibrating(),
    sensors.getIrDetected(), sensors.doorClosedRaw(), boxState, unlocked, buzzerActive,
    digitalRead(GREEN_LED) == HIGH, digitalRead(RED_LED) == HIGH,
    failedAttempts, alarmActive, sensors.getRfidOnline(), sensors.getKeypadOnline(), lcdOnline,
    sensors.getHxOnline(), sensors.getReferenceCalibrated(), sensors.getZeroComplete(), ownerCount, riderActive, lcdEnabled
  };
  communication.sendTelemetry(data);
}

void outputsOff(){lockDoor();stopBuzzer();digitalWrite(GREEN_LED,LOW);digitalWrite(RED_LED,LOW);}

void setMode(Mode m){outputsOff();clearPIN();enrolling=false;mode=m;lcdEnabled=true;if(lcdOnline){lcd.display();lcd.backlight();}messageActive=false;sensors.resetWeight();boxState=0;pendingState=0;}

void sleepNow(){
 outputsOff();clearPIN();mode=SLEEP;enrolling=false;
 if(lcdOnline){lcd.noBacklight();lcd.noDisplay();}lcdEnabled=false;
 sensors.sleepSensors();
 telemetry();communication.event(F("SLEEP_ENTERED"));communication.port().flush();
 uint8_t prr=PRR,adc=ADCSRA,pcicr=PCICR,mask=PCMSK1;
 noInterrupts();wakeFlag=false;PCMSK1=_BV(PCINT9);PCIFR=_BV(PCIF1);PCICR|=_BV(PCIE1);ADCSRA &= ~_BV(ADEN);power_all_disable();set_sleep_mode(SLEEP_MODE_PWR_DOWN);
 while(!wakeFlag && digitalRead(WAKE_PIN)==HIGH){sleep_enable();sleep_bod_disable();interrupts();sleep_cpu();sleep_disable();noInterrupts();}
 PCICR=pcicr;PCMSK1=mask;PRR=prr;ADCSRA=adc;interrupts();
 sensors.wakeSensors();
 communication.resetInput();
 setMode(AUTO); // retain existing zeroOffset
 message(F("SYSTEM AWAKE"),F("AUTO MODE"),2000);communication.event(F("WAKE_COMPLETED"));telemetry();
}

void ack(const char* id, bool ok) { communication.ack(id, ok); }

void processCommand(char* c){
 // Transaction envelope: PG,<id>,<operation>,<argument>
 if(!strcmp(c,"STATUS")){telemetry();return;}
 if(!strcmp(c,"DIAG")){
   communication.port().print(F("DIAG: RFID="));communication.port().print(sensors.getRfidOnline());
   communication.port().print(F(" LCD="));communication.port().print(lcdOnline);
   communication.port().print(F(" KEYPAD="));communication.port().print(sensors.getKeypadOnline());
   communication.port().print(F(" HX711="));communication.port().print(sensors.getHxOnline());
   communication.port().print(F(" SCK="));communication.port().print(digitalRead(HX711_SCK));
   communication.port().print(F(" DT="));communication.port().println(digitalRead(HX711_DT));return;
 }
 if(!strcmp(c,"OFF")){lockDoor();return;}
 // Local bench commands use the same validation as website commands.
 ParcelCommand command;
 if (!communication.decode(c, command)) return;
 const char *id=command.id, *op=command.operation, *arg=command.argument;
 if(!strcmp(op,"SOLENOID_OFF")){lockDoor();ack(id,true);telemetry();return;}
 if(alarmActive||unlocked){ack(id,false);return;}
 bool ok=true;
 if(!strcmp(op,"MODE_AUTO")&&!sensors.getCalibrating())setMode(AUTO);
 else if(!strcmp(op,"MODE_MAINTENANCE")&&!sensors.getCalibrating()&&!sensors.getDoorOpen()&&digitalRead(REED_PIN)==LOW)setMode(MAINTENANCE);
 else if(!strcmp(op,"MODE_SLEEP")&&!sensors.getCalibrating()&&!sensors.getDoorOpen()&&digitalRead(REED_PIN)==LOW&&digitalRead(WAKE_PIN)==HIGH){ack(id,true);sleepNow();return;}
 else if(!strcmp(op,"OWNER")&&fourDigits(arg)&&(!riderActive||strcmp(arg,riderPIN))){savePin(40,arg);strcpy(OWNER_PIN,arg);clearPIN();}
 else if(!strcmp(op,"DELIVERY")&&fourDigits(arg)&&strcmp(arg,OWNER_PIN)){savePin(45,arg);strcpy(riderPIN,arg);riderActive=true;}
 else if(!strcmp(op,"REVOKE")){EEPROM.update(45,0);riderActive=false;}
 else if(mode==MAINTENANCE){
  if(!strcmp(op,"SENSOR_CHECK")){}
  else if(!strcmp(op,"GREEN_ON"))digitalWrite(GREEN_LED,HIGH);
  else if(!strcmp(op,"GREEN_OFF"))digitalWrite(GREEN_LED,LOW);
  else if(!strcmp(op,"RED_ON"))digitalWrite(RED_LED,HIGH);
  else if(!strcmp(op,"RED_OFF"))digitalWrite(RED_LED,LOW);
  else if(!strcmp(op,"BUZZER_TEST"))beep(2000,1000);
  else if(!strcmp(op,"BUZZER_OFF"))stopBuzzer();
  else if(!strcmp(op,"LCD_OFF")){if(lcdOnline){lcd.noDisplay();lcd.noBacklight();}lcdEnabled=false;}
  else if(!strcmp(op,"LCD_ON")||!strcmp(op,"LCD_TEST")){lcdEnabled=true;if(lcdOnline){lcd.display();lcd.backlight();}if(!strcmp(op,"LCD_TEST"))message(F("LCD TEST"),F("DISPLAY WORKING"),2000);}
  else if(!strcmp(op,"REGISTER")&&ownerCount<2){enrolling=true;enrollAt=millis();}
  else if(!strcmp(op,"CANCEL_REGISTER"))enrolling=false;
  else if(!strcmp(op,"CAL")&&sensors.getZeroComplete()&&sensors.getHxOnline()&&!sensors.getCalibrating()){char* end;float g=strtod(arg,&end);if(*end||!isfinite(g)||g<=0||g>5000)ok=false;else{sensors.startCalibration(g);}}
  else if(!strcmp(op,"SOLENOID_TEST")&&ENABLE_SOLENOID&&!sensors.getDoorOpen()&&digitalRead(REED_PIN)==LOW&&!sensors.getCalibrating()){ack(id,true);unlockDoor();return;}
  else ok=false;
 }else ok=false;
 ack(id,ok);telemetry();
}

void checkSerial() {
  char *command = communication.receive();
  if (command) processCommand(command);
  updateLock();
}

void checkDevices() {
  if (unlocked || millis() - lastDevices < 3000) return;
  lastDevices = millis();
  sensors.checkModules();
  bool foundLCD = sensors.checkI2C(LCD_ADDRESS);
  if (foundLCD && !lcdOnline) {
    lcd.init();
    if (lcdEnabled) { lcd.display(); lcd.backlight(); }
    else { lcd.noDisplay(); lcd.noBacklight(); }
  }
  lcdOnline = foundLCD;
}

void setup() {
  digitalWrite(SOLENOID_PIN, LOW); pinMode(SOLENOID_PIN, OUTPUT);
  digitalWrite(GREEN_LED, LOW); pinMode(GREEN_LED, OUTPUT);
  digitalWrite(RED_LED, LOW); pinMode(RED_LED, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); pinMode(BUZZER_PIN, OUTPUT);
  communication.begin();
  communication.port().println(F("BOOT: PARCELGUARD OOP / 9600"));
  pinMode(WAKE_PIN, INPUT_PULLUP);
  sensors.begin();
  lcdOnline = sensors.checkI2C(LCD_ADDRESS);
  if (lcdOnline) {
    lcd.init(); lcd.backlight();
    lcd.setCursor(0,0); lcd.print(F("WELCOME TO"));
    lcd.setCursor(0,1); lcd.print(F("PARCELGUARD"));
  }
  loadOwnerCards(); loadPins();
  startupTime = millis();
  communication.event(F("SYSTEM_STARTED"));
  communication.port().println(ENABLE_SOLENOID ? F("SOLENOID DRIVER ENABLED") : F("SOLENOID DRIVER DISABLED"));
  beep(1500,300);
  telemetry();
}

void loop(){
 updateLock();
 if(unlocked){updateBuzzer();checkSerial();updateLock();if(millis()-lastStatus>=1000){lastStatus=millis();telemetry();}return;}
 checkSerial();if(unlocked)return;
 if(enrolling&&millis()-enrollAt>=30000){enrolling=false;communication.event(F("ENROLLMENT_TIMEOUT"));}
 switch(mode){case AUTO: case MAINTENANCE:
 checkDoor();sensors.checkIR();sensors.checkWeight(unlocked);checkRFID();if(unlocked)return;checkKeypad();if(unlocked)return;checkParcel();updateBuzzer();checkDevices();updateLCD();break;
 case SLEEP:break;}
 if(millis()-lastStatus>=2000){lastStatus=millis();telemetry();}
 updateLock();
}
