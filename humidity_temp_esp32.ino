/*
  ASTAR Coffee Experiment — ESP32 Full Code
  ─────────────────────────────────────────
  Hardware:
    - DHT22 module (3-pin: + out -)
    - I2C OLED (4-pin: VCC GND SCL SDA)
    - ESP32 DevKit 38-pin

  Wiring:
    DHT22  +   → 3V3
    DHT22  out → D4
    DHT22  -   → GND
    OLED   VCC → 3V3
    OLED   GND → GND
    OLED   SCL → D22
    OLED   SDA → D21

  Libraries — install all 4 via Arduino Library Manager:
    1. DHT sensor library         (by Adafruit)
    2. Adafruit Unified Sensor    (by Adafruit)
    3. Adafruit SSD1306           (by Adafruit)
    4. Adafruit GFX Library       (by Adafruit)
    5. ArduinoJson                (by Benoit Blanchon — install v6.x)
    
  HTTPClient and WiFi are built into the ESP32 Arduino core.
  No extra install needed for those.
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "DHT.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ═══════════════════════════════════════════
//   EDIT THESE BEFORE FLASHING
// ═══════════════════════════════════════════
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_IP     = "YOUR_LAPTOP_IP";  // run ipconfig to find this
const char* ROOM_LABEL    = "warm_kitchen";     // change per session:
                                                // warm_kitchen | cold_room | humid_room
// ═══════════════════════════════════════════

// ── Pin definitions ──────────────────────
#define DHTPIN      4
#define DHTTYPE     DHT22
#define OLED_SDA    21
#define OLED_SCL    22
#define SCREEN_W    128
#define SCREEN_H    64
#define OLED_ADDR   0x3C   // most I2C OLEDs use 0x3C, try 0x3D if blank

// ── Objects ──────────────────────────────
DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

// ── State ────────────────────────────────
float currentTemp     = 0;
float currentHumidity = 0;
int   brewCount       = 0;
bool  wifiOK          = false;
String serverURL;

// ─────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  // ── Init OLED ──
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found — check wiring and I2C address");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("  ASTAR Coffee");
  display.println("  Experiment v1");
  display.println("");
  display.println("  Starting up...");
  display.display();
  delay(1500);

  // ── Init DHT22 ──
  dht.begin();
  Serial.println("\n=== ASTAR Coffee Logger ===");
  Serial.println("DHT22 initialised on D4");

  // ── Connect WiFi ──
  serverURL = String("http://") + SERVER_IP + ":5000/log";
  
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.println(WIFI_SSID);
  display.display();

  Serial.printf("Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiOK = true;
    Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi OK");
    display.println(WiFi.localIP().toString());
    display.println("");
    display.println("Room:");
    display.println(ROOM_LABEL);
    display.display();
    delay(2000);
  } else {
    wifiOK = false;
    Serial.println("\nWiFi FAILED — running offline");
    Serial.println("Log readings manually from Serial Monitor");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi FAILED");
    display.println("Offline mode");
    display.println("Log manually");
    display.display();
    delay(2000);
  }

  Serial.println("\nPress ENTER in Serial Monitor after each brew.");
  Serial.println("══════════════════════════════");
}

// ─────────────────────────────────────────
void updateOLED(bool sendingData) {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("Room: ");
  display.println(ROOM_LABEL);

  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  display.setCursor(0, 13);
  display.print("Temp: ");
  display.setTextSize(2);
  display.print(currentTemp, 1);
  display.setTextSize(1);
  display.println(" C");

  display.setTextSize(1);
  display.setCursor(0, 33);
  display.print("Hum:  ");
  display.setTextSize(2);
  display.print(currentHumidity, 1);
  display.setTextSize(1);
  display.println(" %");

  display.setTextSize(1);
  display.drawLine(0, 54, 127, 54, SSD1306_WHITE);
  display.setCursor(0, 57);
  display.print("Brews: ");
  display.print(brewCount);

  if (sendingData) {
    display.setCursor(72, 57);
    display.print(">> SENDING");
  } else if (!wifiOK) {
    display.setCursor(72, 57);
    display.print("OFFLINE");
  } else {
    display.setCursor(72, 57);
    display.print("READY");
  }

  display.display();
}

// ─────────────────────────────────────────
void sendToFlask(float temp, float humidity) {
  if (!wifiOK) {
    Serial.println("No WiFi — data not sent. Log manually above.");
    return;
  }

  updateOLED(true);

  StaticJsonDocument<256> doc;
  doc["room_label"]  = ROOM_LABEL;
  doc["temperature"] = temp;
  doc["humidity"]    = humidity;

  String json;
  serializeJson(doc, json);

  HTTPClient http;
  http.begin(serverURL);
  http.addHeader("Content-Type", "application/json");

  int code = http.POST(json);

  if (code == 201) {
    StaticJsonDocument<64> resp;
    deserializeJson(resp, http.getString());
    int brewId = resp["brew_id"];

    Serial.println("✓ Sent to Flask!");
    Serial.printf("  Brew ID: %d\n", brewId);
    Serial.println("──────────────────────────────");
    Serial.println("Now:");
    Serial.println("  1. Read TDS on refractometer");
    Serial.println("  2. Weigh liquid output");
    Serial.printf("  3. Run: python update.py %d\n", brewId);
    Serial.println("──────────────────────────────");
  } else {
    Serial.printf("HTTP error: %d\n", code);
    Serial.println("Log this brew manually:");
    Serial.printf("  Temp: %.1f C | Humidity: %.1f%%\n", temp, humidity);
  }

  http.end();
}

// ─────────────────────────────────────────
void loop() {
  static unsigned long lastRead = 0;
  if (millis() - lastRead > 2500) {
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (!isnan(h) && !isnan(t)) {
      currentTemp     = t;
      currentHumidity = h;
    }

    updateOLED(false);
    lastRead = millis();
  }

  if (Serial.available()) {
    while (Serial.available()) Serial.read();

    Serial.println("\n>>> Brew triggered!");
    Serial.println("Reading DHT22...");
    delay(2500);

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      Serial.println("ERROR: DHT22 read failed.");
      Serial.println("Check: + → 3V3, out → D4, - → GND");
      return;
    }

    currentTemp     = t;
    currentHumidity = h;
    brewCount++;

    Serial.println("══════════════════════════════");
    Serial.printf("Brew #%d\n", brewCount);
    Serial.printf("Room:        %s\n", ROOM_LABEL);
    Serial.printf("Temperature: %.1f C\n", t);
    Serial.printf("Humidity:    %.1f %%\n", h);
    Serial.println("══════════════════════════════");

    sendToFlask(t, h);
    updateOLED(false);

    Serial.println("\nPress ENTER after next brew.\n");
  }
}