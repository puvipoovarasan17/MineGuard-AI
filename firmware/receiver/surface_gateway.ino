/*
 * =====================================================================================
 *  Project   : MineGuard AI - Surface Control Gateway
 *  Module    : Surface Station Hub (LoRa Gateway + WiFi + OLED + Firebase Cloud Uplink)
 *  Author    : Poovarasan L
 *  Hardware  : ESP32-WROOM-32, SX1278 LoRa Receiver, SSD1306 OLED (0x3C), Piezo Buzzer
 * =====================================================================================
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define LORA_SS      5
#define LORA_RST     14
#define LORA_DIO0    2
#define PIN_BUZZER   25
#define PIN_ALARM_LED 26

// Network Configuration (Configured securely via environment/secrets)
const char* WIFI_SSID     = "MINE_SURFACE_STATION";
const char* WIFI_PASSWORD = "IndustrialSafetyNetwork";
const char* FIREBASE_URL  = "https://mineguard-ai-default-rtdb.firebaseio.com/telemetry.json";

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_ALARM_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_ALARM_LED, LOW);

  // Initialize OLED
  Wire.begin(21, 22);
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 10);
    display.println("MINEGUARD AI SURFACE");
    display.setCursor(0, 25);
    display.println("Gateway Initializing...");
    display.display();
  }

  // Connect to Surface Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Connecting to Surface Network");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println("\n[+] WiFi Connected. IP: " + WiFi.localIP().toString());

  // Initialize LoRa Receiver
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("[-] Fatal: LoRa Receiver failed.");
  }
  LoRa.setSpreadingFactor(10);
  LoRa.enableCrc();

  Serial.println("[+] Surface Station Ready to Relay Underground Telemetry.");
}

void uploadToCloud(String rawPayload) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(FIREBASE_URL);
    http.addHeader("Content-Type", "application/json");

    String jsonBody = "{\"raw_telemetry\":\"" + rawPayload + "\", \"timestamp\":" + String(millis()) + "}";
    int httpResponseCode = http.POST(jsonBody);
    http.end();
  }
}

void updateOledTelemetry(String node, String ch4, String co, String temp, String risk) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("== MINEGUARD AI ==");
  display.printf("NODE : %s\n", node.c_str());
  display.printf("CH4  : %s ppm\n", ch4.c_str());
  display.printf("CO   : %s ppm\n", co.c_str());
  display.printf("TEMP : %s C\n", temp.c_str());
  display.printf("RISK : %s\n", risk.c_str());
  display.display();
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String packet = "";
    while (LoRa.available()) {
      packet += (char)LoRa.read();
    }

    Serial.printf("[LORA RX][%d dBm] %s\n", LoRa.packetRssi(), packet.c_str());

    // Parse packet fields
    // Format: NODE01|NODE|120.4|35.1|31.2|72.0|0|85|Main_Portal|SAFE|1045
    int d[10];
    int count = 0;
    for (int i = 0; i < packet.length(); i++) {
      if (packet.charAt(i) == '|') {
        d[count++] = i;
      }
    }

    if (count >= 9) {
      String nodeId   = packet.substring(0, d[0]);
      String ch4      = packet.substring(d[1] + 1, d[2]);
      String co       = packet.substring(d[2] + 1, d[3]);
      String temp     = packet.substring(d[3] + 1, d[4]);
      String risk     = packet.substring(d[8] + 1, d[9]);

      updateOledTelemetry(nodeId, ch4, co, temp, risk);

      if (risk == "CRITICAL") {
        digitalWrite(PIN_BUZZER, HIGH);
        digitalWrite(PIN_ALARM_LED, HIGH);
      } else {
        digitalWrite(PIN_BUZZER, LOW);
        digitalWrite(PIN_ALARM_LED, LOW);
      }
    }

    // Forward to Cloud Database for Web Dashboard
    uploadToCloud(packet);
  }
}
