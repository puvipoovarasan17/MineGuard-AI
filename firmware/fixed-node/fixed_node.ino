/*
 * =====================================================================================
 *  Project   : MineGuard AI - Fixed Underground Monitoring Node
 *  Module    : Fixed Node Firmware (ESP32 + SX1278 LoRa + BME280 + Multi-Gas Array)
 *  Author    : Poovarasan L
 *  Hardware  : ESP32-WROOM-32, SX1278 (433MHz), BME280, MQ-4, MQ-7, MQ-135, Flame, Buzzer
 *  Disclaimer: Research Prototype. MQ-series are demonstration sensors, NOT certified.
 * =====================================================================================
 */

#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// --- Configuration Constants ---
#define NODE_ID             "NODE01"
#define LOCATION_NAME       "Main_Portal_SectionA"
#define LORA_FREQUENCY      433E6    // 433 MHz ISM Band
#define TX_INTERVAL_MS      3000     // Telemetry interval (3 seconds)

// --- Pin Allocations ---
#define LORA_SS             5
#define LORA_RST            14
#define LORA_DIO0           2

#define PIN_MQ4_METHANE     34   // Analog Input (ADC1)
#define PIN_MQ7_CO          35   // Analog Input (ADC1)
#define PIN_MQ135_AIR       32   // Analog Input (ADC1)
#define PIN_FLAME_DIGITAL   33   // Digital Input (Active LOW)
#define PIN_BATTERY_DIVIDER 36   // Analog Input (ADC1 - 100k/10k Divider)
#define PIN_BUZZER          25   // Local Warning Alarm
#define PIN_STATUS_LED      26   // Local Heartbeat/Status LED

// --- Safety Thresholds (Demonstration) ---
#define THRESHOLD_CH4_PPM   250.0f
#define THRESHOLD_CO_PPM    50.0f
#define THRESHOLD_TEMP_C    45.0f

Adafruit_BME280 bme;
unsigned long g_lastTxTime = 0;
uint32_t g_sequenceNumber = 1000;

float readBatteryPercentage() {
  int rawAdc = analogRead(PIN_BATTERY_DIVIDER);
  float batteryVoltage = (rawAdc / 4095.0f) * 3.3f * (110.0f / 10.0f); // 11:1 voltage divider
  float percentage = ((batteryVoltage - 3.2f) / (4.2f - 3.2f)) * 100.0f;
  return constrain(percentage, 0.0f, 100.0f);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_FLAME_DIGITAL, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_STATUS_LED, HIGH);

  Serial.println("\n[+] Initializing MineGuard AI Fixed Node: " NODE_ID);

  // Initialize I2C and BME280
  Wire.begin(21, 22);
  if (!bme.begin(0x76, &Wire)) {
    Serial.println("[-] Warning: BME280 sensor not found at 0x76. Using baseline fallback.");
  }

  // Initialize LoRa SX1278
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println("[-] Fatal: LoRa transceiver initialization failed!");
    while (1) {
      digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
      delay(200);
    }
  }

  LoRa.setTxPower(20);          // Max power 20dBm for underground penetration
  LoRa.setSpreadingFactor(10);  // High sensitivity SF10
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();

  Serial.println("[+] LoRa Initialized @ 433 MHz. Ready for continuous telemetry.");
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - g_lastTxTime >= TX_INTERVAL_MS) {
    g_lastTxTime = currentMillis;
    g_sequenceNumber++;

    // 1. Read Environmental Sensors
    float temperature = bme.readTemperature();
    float humidity    = bme.readHumidity();
    float pressureHPa = bme.readPressure() / 100.0F;

    if (isnan(temperature)) temperature = 28.5f;
    if (isnan(humidity))    humidity = 65.0f;

    // 2. Read Gas Array
    int rawMQ4   = analogRead(PIN_MQ4_METHANE);
    int rawMQ7   = analogRead(PIN_MQ7_CO);
    int rawMQ135 = analogRead(PIN_MQ135_AIR);
    int flame    = (digitalRead(PIN_FLAME_DIGITAL) == LOW) ? 1 : 0;
    float batteryPct = readBatteryPercentage();

    // Scale to estimated PPM (Demonstration scaling)
    float ch4_ppm = (rawMQ4 / 4095.0f) * 500.0f;
    float co_ppm  = (rawMQ7 / 4095.0f) * 200.0f;

    // 3. Local Multi-Variable Risk Assessment
    String riskLevel = "SAFE";
    if (ch4_ppm > THRESHOLD_CH4_PPM || co_ppm > THRESHOLD_CO_PPM || flame == 1 || temperature > THRESHOLD_TEMP_C) {
      riskLevel = "CRITICAL";
      digitalWrite(PIN_BUZZER, HIGH);
    } else if (ch4_ppm > (THRESHOLD_CH4_PPM * 0.6f) || co_ppm > (THRESHOLD_CO_PPM * 0.6f)) {
      riskLevel = "WARNING";
      digitalWrite(PIN_BUZZER, LOW);
    } else {
      riskLevel = "SAFE";
      digitalWrite(PIN_BUZZER, LOW);
    }

    // 4. Construct Compact Structured LoRa Telemetry Frame
    // Format: NODE_ID|DEV_TYPE|CH4|CO|TEMP|HUM|FLAME|BAT|LOC|RISK|SEQ
    String payload = String(NODE_ID) + "|" +
                     "NODE|" +
                     String(ch4_ppm, 1) + "|" +
                     String(co_ppm, 1) + "|" +
                     String(temperature, 1) + "|" +
                     String(humidity, 1) + "|" +
                     String(flame) + "|" +
                     String(batteryPct, 0) + "|" +
                     String(LOCATION_NAME) + "|" +
                     riskLevel + "|" +
                     String(g_sequenceNumber);

    // 5. Transmit LoRa Packet
    LoRa.beginPacket();
    LoRa.print(payload);
    LoRa.endPacket();

    Serial.printf("[TX][%u] %s (Payload: %d bytes)\n", g_sequenceNumber, payload.c_str(), payload.length());
  }
}
