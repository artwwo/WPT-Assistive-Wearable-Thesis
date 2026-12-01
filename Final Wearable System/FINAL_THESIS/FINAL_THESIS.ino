
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_INA219.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "final_thesis_random_forest.h"

// RANDOM FOREST MODEL
Eloquent::ML::Port::RandomForest classifier;

// PIN CONFIGURATION
const int flexPins[5] = {32, 35, 34, 39, 36};
const int batteryPin = 33;
const int SDA_PIN = 26;
const int SCL_PIN = 27;
const char* fingerNames[5] = {
  "Thumb", "Index", "Middle", "Ring", "Pinky"
};

// GESTURE CONFIGURATION
const char* gestureNames[6] = {
  "REST",
  "HELP",
  "WATER",
  "PAIN",
  "MEDICINE",
  "HUNGRY"
};
const char* gestureMessages[6] = {
  "No assistance requested.",
  "I need assistance.",
  "I need water.",
  "I am in pain.",
  "I need my medicine.",
  "I am hungry."
};
int currentGesture = 0;
float straight[5];
float bent[5];
float features[5];
const int NUM_VOTES = 10;
bool calibrated = false;

// OLED AND INA219
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C
Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);
Adafruit_INA219 ina219;
bool oledReady = false;
bool inaReady = false;
float wptVoltage = 0;
float wptCurrent = 0;
float wptPower = 0;
float batteryVoltage = 0;
float batteryPercent = 0;
const float BAT_MIN = 3.2;
const float BAT_MAX = 4.0;
const float DIVIDER_RATIO = 2.0;

// WIFI STATION MODE
const char* ssid = "WIFI_NAME";
const char* password = "WIFI_PASSWORD";
WebServer server(80);
bool previouslyConnected = false;

// PHONE AND LAPTOP WEB INTERFACE
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport"
content="width=device-width, initial-scale=1">
<title>Assistive Wearable</title>
<style>
body {
  margin: 0;
  padding: 20px;
  background: #eef2f6;
  font-family: Arial, sans-serif;
  text-align: center;
}
.container {
  max-width: 500px;
  margin: 40px auto;
  background: white;
  padding: 30px;
  border-radius: 20px;
  box-shadow: 0 4px 15px #00000020;
}
h2 {
  color: #183153;
  font-size: 20px;
  line-height: 1.5;
}
.subtitle {
  color: #64748b;
  font-size: 14px;
}
.gesture {
  font-size: 42px;
  font-weight: bold;
  margin: 35px 0 15px;
  color: #2563eb;
}
.message {
  font-size: 24px;
  color: #1e293b;
  margin-bottom: 35px;
}
.status {
  font-size: 14px;
  color: #15803d;
}
hr {
  border: none;
  border-top: 1px solid #dddddd;
}
</style>
</head>
<body>
<div class="container">
<h2>WPT-POWERED<br>ASSISTIVE WEARABLE</h2>
<p class="subtitle">
Gesture-Based Communication System
</p>
<hr>
<p class="subtitle">Detected Gesture</p>
<div class="gesture" id="gesture">
WAITING
</div>
<div class="message" id="message">
Connecting to wearable...
</div>
<hr>
<p class="status" id="status">
Connecting...
</p>
</div>
<script>
async function updateGesture() {
  try {
    const response = await fetch(
      '/gesture',
      {cache: 'no-store'}
    );
    if (!response.ok) {
      throw new Error('Connection error');
    }
    const data = await response.json();
    document.getElementById(
      'gesture'
    ).innerText = data.gesture;
    document.getElementById(
      'message'
    ).innerText = data.message;
    document.getElementById(
      'status'
    ).innerText = 'Device connected';
    document.getElementById(
      'status'
    ).style.color = '#15803d';
    if (data.gesture === 'HELP' ||
        data.gesture === 'PAIN') {
      document.getElementById(
        'gesture'
      ).style.color = '#dc2626';
    } else {
      document.getElementById(
        'gesture'
      ).style.color = '#2563eb';
    }
  } catch (error) {
    document.getElementById(
      'gesture'
    ).innerText = 'OFFLINE';
    document.getElementById(
      'message'
    ).innerText = 'Waiting for wearable connection';
    document.getElementById(
      'status'
    ).innerText = 'Device disconnected';
    document.getElementById(
      'status'
    ).style.color = '#dc2626';
  }
  setTimeout(updateGesture, 500);
}
updateGesture();
</script>
</body>
</html>
)rawliteral";

// WEB SERVER FUNCTIONS
void handleRoot() {
  server.send_P(
    200,
    "text/html",
    webpage
  );
}
void handleGesture() {
  String json;
  if (!calibrated) {
    json = "{\"gesture\":\"CALIBRATING\",";
    json += "\"message\":\"Please wait.\"}";
  } else {
    json = "{\"gesture\":\"";
    json += gestureNames[currentGesture];
    json += "\",\"message\":\"";
    json += gestureMessages[currentGesture];
    json += "\"}";
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(
    200,
    "application/json",
    json
  );
}

// WIFI CONNECTION MONITORING
void monitorWiFi() {
  bool connected =
    WiFi.status() == WL_CONNECTED;
  if (connected && !previouslyConnected) {
    Serial.println("\nWiFi connected!");
    Serial.print("Connected to: ");
    Serial.println(ssid);
    Serial.print("Webpage IP Address: ");
    Serial.println(WiFi.localIP());
  }
  if (!connected && previouslyConnected) {

    Serial.println("WiFi disconnected.");
    Serial.println("Waiting for reconnection...");
  }
  previouslyConnected = connected;
}
void serviceDelay(unsigned long duration) {
  unsigned long start = millis();
  while (millis() - start < duration) {
    server.handleClient();
    delay(1);
  }
}

// FLEX SENSOR AVERAGING
float readAverage(int pin, int samples) {
  float sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    serviceDelay(2);
  }
  return sum / samples;
}

// CALIBRATION DISPLAY
void calibrationDisplay(
  const char* instruction,
  int seconds
) {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("CALIBRATION");
  display.setCursor(0, 20);
  display.println(instruction);
  display.setCursor(0, 40);
  display.print("Starting in: ");
  display.print(seconds);
  display.println("s");
  display.display();
}

// FLEX SENSOR CALIBRATION
void calibrate() {
  Serial.println("Keep all fingers STRAIGHT.");
  for (int i = 5; i > 0; i--) {
    calibrationDisplay("STRAIGHT fingers", i);
    Serial.println(i);
    serviceDelay(1000);
  }
  for (int i = 0; i < 5; i++) {
    straight[i] = readAverage(
      flexPins[i], 100
    );
  }
  Serial.println("Straight calibration completed.");
  Serial.println("BEND all fingers fully.");
  for (int i = 5; i > 0; i--) {
    calibrationDisplay("BEND all fingers", i);
    Serial.println(i);
    serviceDelay(1000);
  }
  for (int i = 0; i < 5; i++) {
    bent[i] = readAverage(
      flexPins[i], 100
    );
  }
  Serial.println("Bent calibration completed.");
  for (int i = 0; i < 5; i++) {
    Serial.print(fingerNames[i]);
    Serial.print(" | Straight: ");
    Serial.print(straight[i]);
    Serial.print(" | Bent: ");
    Serial.println(bent[i]);
  }
  calibrated = true;
  Serial.println("Gesture recognition started!");
}

// FEATURE NORMALIZATION
void readFeatures() {
  for (int i = 0; i < 5; i++) {
    float current = readAverage(
      flexPins[i], 5
    );
    float range = bent[i] - straight[i];
    if (abs(range) < 1.0) {
      features[i] = 0;
    } else {
      features[i] =
        (current - straight[i]) / range;
    }
    features[i] = constrain(
      features[i], -0.2, 1.2
    );
  }
}

// RANDOM FOREST MAJORITY VOTING
int predictGesture() {
  int votes[6] = {0, 0, 0, 0, 0, 0};
  for (int i = 0; i < NUM_VOTES; i++) {
    readFeatures();
    int prediction = classifier.predict(
      features
    );
    if (prediction >= 0 && prediction < 6) {
      votes[prediction]++;
    }
    serviceDelay(20);
  }
  int winner = 0;
  for (int i = 1; i < 6; i++) {
    if (votes[i] > votes[winner]) {
      winner = i;
    }
  }
  return winner;
}

// WPT MONITORING
void readWPT() {
  if (!inaReady) return;
  float busVoltage =
    ina219.getBusVoltage_V();
  float shuntVoltage =
    ina219.getShuntVoltage_mV();
  wptVoltage =
    busVoltage + (shuntVoltage / 1000.0);
  wptCurrent =
    ina219.getCurrent_mA();
  wptPower =
    wptVoltage * wptCurrent;
}

// BATTERY MONITORING
void readBattery() {
  float sum = 0;
  for (int i = 0; i < 30; i++) {
    sum += analogReadMilliVolts(
      batteryPin
    );
    serviceDelay(2);
  }
  float average = sum / 30.0;
  batteryVoltage =
    (average / 1000.0) * DIVIDER_RATIO;
  batteryPercent =
    ((batteryVoltage - BAT_MIN) /
    (BAT_MAX - BAT_MIN)) * 100.0;
  batteryPercent = constrain(
    batteryPercent, 0.0, 100.0
  );
}

// OLED DISPLAY
void updateOLED() {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  if (inaReady) {
    display.print("WPT V: ");
    display.print(wptVoltage, 2);
    display.println(" V");
    display.print("WPT I: ");
    display.print(wptCurrent, 2);
    display.println(" mA");
    display.print("Power: ");
    display.print(wptPower, 2);
    display.println(" mW");
  } else {
    display.println("WPT V: N/A");
    display.println("WPT I: N/A");
    display.println("Power: N/A");
  }
  display.print("Batt:  ");
  display.print(batteryVoltage, 2);
  display.println(" V");
  display.print("Charge: ");
  display.print(batteryPercent, 0);
  display.println("%");
  display.drawLine(
    0, 43, 127, 43, SSD1306_WHITE
  );
  display.setCursor(0, 50);
  display.print("Gesture: ");
  display.println(
    gestureNames[currentGesture]
  );
  display.display();
}

// SERIAL MONITOR OUTPUT
void printReadings() {
  Serial.println("-------------------------");
  Serial.print("Gesture: ");
  Serial.println(gestureNames[currentGesture]);
  Serial.print("WPT Voltage: ");
  Serial.print(wptVoltage, 2);
  Serial.println(" V");
  Serial.print("WPT Current: ");
  Serial.print(wptCurrent, 2);
  Serial.println(" mA");
  Serial.print("WPT Power: ");
  Serial.print(wptPower, 2);
  Serial.println(" mW");
  Serial.print("Battery Voltage: ");
  Serial.print(batteryVoltage, 2);
  Serial.println(" V");
  Serial.print("Battery Percentage: ");
  Serial.print(batteryPercent, 0);
  Serial.println("%");
}

// SETUP
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(1000);
  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_ADDRESS,
    true,
    false
  );
  if (oledReady) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("FINAL THESIS");
    display.println("Assistive Wearable");
    display.println("Initializing...");
    display.display();
  } else {
    Serial.println("OLED initialization failed.");
  }
  inaReady = ina219.begin(&Wire);
  if (inaReady) {
    ina219.setCalibration_32V_2A();
  } else {
    Serial.println("INA219 initialization failed.");
  }

  // CONNECT TO WIFI BEFORE CALIBRATION
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to hotspot: ");
  Serial.println(ssid);
  if (oledReady) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Connecting to WiFi");
    display.println(ssid);
    display.println("");
    display.println("Please wait...");
    display.display();
  }
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  previouslyConnected = true;
  Serial.println("\nWiFi connected!");
  Serial.print("Connected to: ");
  Serial.println(ssid);
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  if (oledReady) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Connected!");
    display.print("Network: ");
    display.println(ssid);
    display.println("");
    display.println("IP Address:");
    display.println(WiFi.localIP());
    display.display();
  }
  server.on("/", handleRoot);
  server.on("/gesture", handleGesture);
  server.begin();
  Serial.println("Web server started.");
  serviceDelay(15000);
  while (WiFi.status() != WL_CONNECTED) {
    if (oledReady) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("WiFi disconnected");
      display.println("Reconnecting...");
      display.println(ssid);
      display.display();
    }
    Serial.println("Waiting for WiFi...");
    serviceDelay(1000);
  }
  monitorWiFi();
  calibrate();
}

// MAIN PROGRAM LOOP
void loop() {
  server.handleClient();
  monitorWiFi();
  currentGesture = predictGesture();
  readWPT();
  readBattery();
  updateOLED();
  printReadings();
  serviceDelay(200);
}
