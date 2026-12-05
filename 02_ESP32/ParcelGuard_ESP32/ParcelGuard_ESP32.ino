#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "WebAssets.h"



// =====================================================
// PARCELGUARD V3.3 - ESP32 DOIT DEVKIT V1 (30-PIN)
// AP + STA Wi-Fi, Nano UART, website API, BC547 wake
// =====================================================

// ESP32 ACCESS POINT (DIRECT CONNECTION)
const char* AP_NAME = "ParcelGuard";
const char* AP_PASS = "CHANGE_AP_PASSWORD";

// EXISTING 2.4 GHz ROUTER / HOTSPOT
const char* STA_NAME = "YOUR_WIFI_SSID";
const char* STA_PASS = "CHANGE_WIFI_PASSWORD";

// WEBSITE LOGIN
const char* WEB_USER = "parcelguard_owner";
const char* WEB_PASS = "CHANGE_API_PASSWORD";

// HARDWARE
HardwareSerial Nano(2);
WebServer server(80);

// ESP32 GPIO4 -> 1k resistor -> BC547 base
// BC547 base -> 10k resistor -> GND
// BC547 collector -> Nano A1 (WAKE input)
// BC547 emitter -> common GND
// Nano A1 uses INPUT_PULLUP; BC547 pulls it LOW to wake.
//
// Nano TX (D1) -> divider -> ESP32 GPIO16 (RX2)
// ESP32 GPIO17 (TX2) -> Nano RX (D0)
// ESP32 GND <-> Nano GND
//

const int WAKE_PIN = 4;

const uint32_t NANO_BAUD = 9600;
const uint32_t USB_BAUD = 115200;


const char* names[] = {
  "mode", "grams", "ir", "door", "box",
  "lock", "buzzer", "green", "red", "tries",
  "alarm", "rfid", "keypad", "lcd", "hx",
  "cal", "zero", "cards", "riderActive", "lcdEnabled"
};

float vals[20] = {0};

bool haveTelemetry = false;
bool sleeping = false;
bool waking = false;

unsigned long lastTelemetryAt = 0;
unsigned long wakePulseStartedAt = 0;

// UART RX BUFFER AND ACK TRACKING
char nanoBuffer[160];
size_t nanoPosition = 0;
bool nanoOverflow = false;

String ackId;
String ackResult;

String events[16];
unsigned eventCount = 0;
unsigned eventIndex = 0;


// WI-FI STATE
// AP-first Wi-Fi state machine. One bounded STA attempt at a time.
enum RouterState { ROUTER_IDLE, ROUTER_CONNECTING, ROUTER_ONLINE };
RouterState routerState = ROUTER_IDLE;
bool apStarted = false;
unsigned long routerAttemptAt = 0;
unsigned long lastRouterStop = 0;
unsigned long lastHeartbeat = 0;
bool firstRouterAttempt = true;
const unsigned long ROUTER_TIMEOUT_MS = 15000;
const unsigned long ROUTER_RETRY_MS = 60000;
const unsigned long FIRST_ATTEMPT_DELAY_MS = 2000;

// AUTHENTICATION
bool authenticateRequest() {
  if (server.authenticate(WEB_USER, WEB_PASS)) {
    return true;
  }

  server.requestAuthentication();
  return false;
}


// JSON STRING ESCAPING

String jsonQuote(const String& input) {
  String output = "\"";

  for (size_t i = 0; i < input.length(); i++) {
    char c = input[i];

    if (c == '"' || c == '\\') {
      output += '\\';
    }

    if ((unsigned char)c >= 32) {
      output += c;
    }
  }

  output += '"';
  return output;
}

// EVENT BUFFER

void rememberEvent(const String& eventText) {
  events[eventIndex] = eventText;
  eventIndex = (eventIndex + 1) % 16;

  if (eventCount < 16) {
    eventCount++;
  }

  Serial.println(eventText);
}


// TELEMETRY FRESHNESS

bool nanoIsFresh() {
  return haveTelemetry &&
         !sleeping &&
         (millis() - lastTelemetryAt < 8000);
}


// PARSE NANO LINE


void parseNanoLine(char* line) {


  if (strncmp(line, "ACK,", 4) == 0) {
    char* separator = strchr(line + 4, ',');

    if (separator != nullptr) {
      *separator = '\0';
      ackId = line + 4;
      ackResult = separator + 1;
    }

    return;
  }

  // Event line: E,<event>
  if (strncmp(line, "E,", 2) == 0) {
    String eventText = String(line + 2);

    if (eventText == "SLEEP_ENTERED") {
      sleeping = true;
    } else if (eventText == "WAKE_COMPLETED" ||
               eventText == "SYSTEM_STARTED") {
      sleeping = false;
      haveTelemetry = false;
    }

    rememberEvent(eventText);
    return;
  }

  // Telemetry line: PG3,<20 comma-separated fields>
  if (strncmp(line, "PG3,", 4) != 0) {
    return;
  }

  float parsed[20];
  char* context = nullptr;
  char* token = strtok_r(line + 4, ",", &context);
  int field = 0;

  while (token != nullptr && field < 20) {
    char* endPointer = nullptr;
    parsed[field] = strtof(token, &endPointer);

    if (endPointer == token ||
        *endPointer != '\0' ||
        !isfinite(parsed[field])) {
      return;
    }

    field++;
    token = strtok_r(nullptr, ",", &context);
  }

  if (field != 20 || token != nullptr) {
    return;
  }

  // Validate the fields whose ranges are defined by Nano.
  if (parsed[0] < 0 || parsed[0] > 2 ||
      parsed[4] < 0 || parsed[4] > 2) {
    return;
  }

  memcpy(vals, parsed, sizeof(vals));

  haveTelemetry = true;
  lastTelemetryAt = millis();
  sleeping = ((int)vals[0] == 2);
}


// READ NANO UART WITHOUT WAITING FOR A FULL BUFFER

void readNano() {
  for (int count = 0; count < 512 && Nano.available(); count++) {
    char c = (char)Nano.read();

    if (c == '\r') {
      continue;
    }

    if (c == '\n') {
      if (nanoPosition > 0 && !nanoOverflow) {
        nanoBuffer[nanoPosition] = '\0';
        parseNanoLine(nanoBuffer);
      }

      nanoPosition = 0;
      nanoOverflow = false;
    } else {
      if (nanoPosition < sizeof(nanoBuffer) - 1) {
        nanoBuffer[nanoPosition++] = c;
      } else {
        nanoOverflow = true;
      }
    }
  }
}


// JSON RESPONSE HELPERS

void sendMessage(int statusCode, const String& messageText) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(
    statusCode,
    "application/json",
    String("{\"message\":") + jsonQuote(messageText) + "}"
  );
}


// WI-FI STATUS API
// GET /api/wifi

void handleWifiStatus() {
  if (!authenticateRequest()) {
    return;
  }

  bool staConnected = (WiFi.status() == WL_CONNECTED);

  String json = "{";
  json += "\"ap_connected\":";
  json += apStarted ? "true," : "false,";
  json += "\"ap_ssid\":" + jsonQuote(AP_NAME) + ",";
  json += "\"ap_ip\":" + jsonQuote(WiFi.softAPIP().toString()) + ",";
  json += "\"sta_connected\":";
  json += staConnected ? "true" : "false";
  json += ",\"sta_ssid\":" + jsonQuote(STA_NAME) + ",";
  json += "\"sta_ip\":";
  json += jsonQuote(staConnected ? WiFi.localIP().toString() : String(""));
  json += ",\"rssi\":";
  json += staConnected ? String(WiFi.RSSI()) : String("null");
  json += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}


// MAIN STATUS API
// GET /api/box
// Matches WebAssets.h SCRIPT_ASSET

void handleBoxStatus() {
  if (!authenticateRequest()) {
    return;
  }

  String json = "{\"online\":";
  json += nanoIsFresh() ? "true" : "false";

  json += ",\"sleeping\":";
  json += sleeping ? "true" : "false";

  json += ",\"age_ms\":";
  json += String(haveTelemetry ? millis() - lastTelemetryAt : 0);

  json += ",\"telemetry\":{";

  for (int i = 0; i < 20; i++) {
    if (i > 0) {
      json += ',';
    }

    json += jsonQuote(names[i]);
    json += ':';

    // A negative weight means Nano has no valid weight yet.
    if (i == 1 && vals[i] < 0) {
      json += "null";
    } else {
      json += String(vals[i], (i == 1) ? 1 : 0);
    }
  }

  json += "},\"events\":[";

  for (unsigned i = 0; i < eventCount; i++) {
    if (i > 0) {
      json += ',';
    }

    unsigned index = (eventIndex + 15 - i) % 16;
    json += jsonQuote(events[index]);
  }

  json += "]}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}


// FOUR-DIGIT PIN VALIDATION


bool isFourDigits(const String& pin) {
  if (pin.length() != 4) {
    return false;
  }

  for (int i = 0; i < 4; i++) {
    if (pin[i] < '0' || pin[i] > '9') {
      return false;
    }
  }

  return true;
}


// COMMAND API
// POST /api/command
//
// Required header: X-ParcelGuard: 1
// Body examples:
// SET_OWNER_PIN,1234
// SET_DELIVERY_PIN,5678
// REVOKE_PIN
// CAL,500
// MODE_AUTO
// MODE_MAINTENANCE
// MODE_SLEEP
// WAKE


void handleCommand() {
  if (!authenticateRequest()) {
    return;
  }

  if (server.header("X-ParcelGuard") != "1") {
    sendMessage(403, "Request rejected.");
    return;
  }

  String commandText = server.arg("plain");
  String operation = commandText;
  String argument = "-";


  if (commandText == "WAKE") {
    if (waking) {
      sendMessage(409, "Wake pulse already active.");
      return;
    }

    // GPIO4 HIGH turns on BC547, which pulls Nano A1 LOW.
    digitalWrite(WAKE_PIN, HIGH);
    wakePulseStartedAt = millis();
    waking = true;

    rememberEvent("WAKE_PULSE_SENT");
    sendMessage(202, "Wake pulse sent. Waiting for Nano readings.");
    return;
  }

  if (!nanoIsFresh()) {
    sendMessage(409, "No fresh Nano readings. Wake the Nano first.");
    return;
  }

  if (commandText.startsWith("SET_OWNER_PIN,")) {
    operation = "OWNER";
    argument = commandText.substring(14);
  } else if (commandText.startsWith("SET_DELIVERY_PIN,")) {
    operation = "DELIVERY";
    argument = commandText.substring(17);
  } else if (commandText == "REVOKE_PIN") {
    operation = "REVOKE";
  } else if (commandText.startsWith("CAL,")) {
    operation = "CAL";
    argument = commandText.substring(4);
  }

  if ((operation == "OWNER" || operation == "DELIVERY") &&
      !isFourDigits(argument)) {
    sendMessage(400, "PIN must contain exactly four digits.");
    return;
  }

  if (operation == "CAL") {
    char* endPointer = nullptr;
    float grams = strtof(argument.c_str(), &endPointer);

    if (endPointer == argument.c_str() ||
        *endPointer != '\0' ||
        !isfinite(grams) ||
        grams <= 0 ||
        grams > 5000 ||
        argument.length() > 12) {
      sendMessage(400, "Invalid reference weight.");
      return;
    }
  }

  // These operation names match processCommand() in
  // the uploaded Arduino Nano firmware.
  const char* allowedCommands[] = {
    "OWNER",
    "DELIVERY",
    "REVOKE",
    "CAL",
    "MODE_AUTO",
    "MODE_MAINTENANCE",
    "MODE_SLEEP",
    "SENSOR_CHECK",
    "GREEN_ON",
    "GREEN_OFF",
    "RED_ON",
    "RED_OFF",
    "BUZZER_TEST",
    "BUZZER_OFF",
    "LCD_ON",
    "LCD_OFF",
    "LCD_TEST",
    "SOLENOID_TEST",
    "SOLENOID_OFF",
    "REGISTER",
    "CANCEL_REGISTER"
  };

  bool allowed = false;

  for (const char* candidate : allowedCommands) {
    if (operation == candidate) {
      allowed = true;
      break;
    }
  }

  if (!allowed) {
    sendMessage(400, "Unsupported command.");
    return;
  }

  if (waking) {
    sendMessage(409, "Wait for wake pulse to finish.");
    return;
  }

  // Unique transaction ID lets ESP32 match the Nano ACK.
  String transactionId = String(esp_random(), HEX);

  ackId = "";
  ackResult = "";

  Nano.print("PG,");
  Nano.print(transactionId);
  Nano.print(",");
  Nano.print(operation);
  Nano.print(",");
  Nano.println(argument);

  unsigned long startedAt = millis();

  while (millis() - startedAt < 2500) {
    readNano();

    if (ackId == transactionId) {
      if (ackResult == "OK") {
        rememberEvent("Accepted: " + operation);
        sendMessage(
          200,
          "Nano accepted: " + operation +
          ". Check live status for completion."
        );
      } else {
        sendMessage(
          409,
          "Nano rejected the command. Check mode, door, alarm or PIN conflict."
        );
      }

      return;
    }

    delay(2);
  }

  sendMessage(
    504,
    "No confirmation from Nano. Verify device status before retrying."
  );
}

// AP + STA RECONNECTION MONITOR
// ESP32 AP and STA share one 2.4 GHz radio/channel.


void stopRouterAttempt() {
  // Disable the station radio role, not the local access point.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_AP);
  routerState = ROUTER_IDLE;
  lastRouterStop = millis();
  Serial.println("AP FALLBACK: use http://192.168.4.1");
}

void maintainWiFi() {
  unsigned long now = millis();
  if (routerState == ROUTER_ONLINE) {
    if (WiFi.status() != WL_CONNECTED) {
      rememberEvent("ROUTER_WIFI_DISCONNECTED");
      stopRouterAttempt();
    }
    return;
  }

  if (routerState == ROUTER_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      routerState = ROUTER_ONLINE;
      Serial.println("ROUTER WIFI CONNECTED");
      Serial.print("ROUTER IP: "); Serial.println(WiFi.localIP());
      Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());
      Serial.print("RSSI: "); Serial.println(WiFi.RSSI());
      rememberEvent("ROUTER_WIFI_CONNECTED");
    } else if (now - routerAttemptAt >= ROUTER_TIMEOUT_MS) {
      Serial.print("ROUTER TIMEOUT, STATUS: "); Serial.println((int)WiFi.status());
      stopRouterAttempt();
    }
    return;
  }

  // Do not disturb a user connected to the direct hotspot with new scans.
  unsigned long interval = firstRouterAttempt ? FIRST_ATTEMPT_DELAY_MS : ROUTER_RETRY_MS;
  if (now - lastRouterStop < interval || WiFi.softAPgetStationNum() > 0 || waking) return;
  firstRouterAttempt = false;
  if (!WiFi.mode(WIFI_AP_STA)) {
    Serial.println("AP+STA MODE FAILED");
    stopRouterAttempt();
    return;
  }
  WiFi.setAutoReconnect(false);
  routerAttemptAt = millis();
  routerState = ROUTER_CONNECTING;
  Serial.print("CONNECTING TO ROUTER: "); Serial.println(STA_NAME);
  WiFi.begin(STA_NAME, STA_PASS);
}


// WEBSITE ROUTES

void setupWebsiteRoutes() {
  const char* collectedHeaders[] = {
    "X-ParcelGuard"
  };

  server.collectHeaders(collectedHeaders, 1);

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_ASSET);
  });

  server.on("/index.html", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_ASSET);
  });

  server.on("/style.css", HTTP_GET, []() {
    server.send_P(200, "text/css", STYLE_ASSET);
  });

  server.on("/script.js", HTTP_GET, []() {
    server.send_P(200, "application/javascript", SCRIPT_ASSET);
  });

  server.on("/api/box", HTTP_GET, handleBoxStatus);
  server.on("/api/wifi", HTTP_GET, handleWifiStatus);
  server.on("/api/command", HTTP_POST, handleCommand);

  server.onNotFound([]() {
    if (!authenticateRequest()) return;
    server.send(404, "text/plain", "ParcelGuard: resource not found");
  });

  server.begin();
}

// SETUP

void setup() {
  // Set wake output LOW before configuring as output.
  digitalWrite(WAKE_PIN, LOW);
  pinMode(WAKE_PIN, OUTPUT);

  Serial.begin(USB_BAUD);

  Serial.println();
  Serial.println("================================");
  Serial.println("PARCELGUARD ESP32 V3.3 STABLE AP + STA");
  Serial.println("AP + STA WIFI MODE");
  Serial.println("================================");

  // Nano UART2: RX GPIO16, TX GPIO17
  Nano.begin(
    NANO_BAUD,
    SERIAL_8N1,
    16,
    17
  );

  Serial.println("NANO UART READY (9600)");

  // Start the AP first. STA is enabled by the state machine.
  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    Serial.print("STA disconnect reason: ");
    Serial.println(info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setAutoReconnect(false);

  // Start ParcelGuard's own Wi-Fi first.
  apStarted = WiFi.softAP(
    AP_NAME,
    AP_PASS
  );

  if (apStarted) {
    Serial.println("PARCELGUARD ACCESS POINT STARTED");
    Serial.print("AP SSID: ");
    Serial.println(AP_NAME);
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("ERROR: PARCELGUARD AP FAILED TO START");
  }

  // Start website routes and HTTP server.
  setupWebsiteRoutes();

  Serial.println();
  Serial.println("================================");
  Serial.println("PARCELGUARD WEB SERVER STARTED");
  Serial.print("DIRECT AP WEBSITE: http://");
  Serial.println(WiFi.softAPIP());
  Serial.println("ROUTER WEBSITE: IP WILL APPEAR AFTER CONNECTION");
  lastRouterStop = millis();
  Serial.println("WAITING FOR NANO TELEMETRY...");
  Serial.println("================================");
}


// MAIN LOOP

void loop() {
  // Keep reading Nano data even while router Wi-Fi reconnects.
  readNano();


  // BC547 wake pulse: keep GPIO4 HIGH for 250 ms.
  // This pulls Nano A1 LOW through the NPN transistor.
  if (waking &&
      millis() - wakePulseStartedAt >= 250) {
    digitalWrite(WAKE_PIN, LOW);
    waking = false;
    rememberEvent("WAKE_PULSE_COMPLETED");
  }

  maintainWiFi();
  if (millis() - lastHeartbeat >= 10000) {
    lastHeartbeat = millis();
    Serial.print("ESP32 ALIVE | AP clients: "); Serial.print(WiFi.softAPgetStationNum());
    Serial.print(" | Router: "); Serial.print(routerState == ROUTER_ONLINE ? "CONNECTED" : routerState == ROUTER_CONNECTING ? "CONNECTING" : "IDLE");
    Serial.print(" | Nano: "); Serial.println(sleeping ? "SLEEP" : nanoIsFresh() ? "ONLINE" : "OFFLINE");
  }
  // Serve AP and STA website clients.
  server.handleClient();

  delay(1);
}
