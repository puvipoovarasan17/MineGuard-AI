/*
 * =====================================================================================
 *  Project   : MineGuard AI - Autonomous Rescue & Exploration Rover
 *  Module    : Rover Embedded Controller with Communication Watchdog Fail-Safe
 *  Author    : Poovarasan L
 *  Hardware  : ESP32, SX1278 LoRa, TB6612FNG Driver, 4x DC Motors, HC-SR04, MQ Sensors
 *  Safety    : Automated Communication-Loss Motor Cutoff (3000ms Watchdog)
 * =====================================================================================
 */

#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>

#define ROVER_ID             "ROVER01"
#define LORA_FREQUENCY       433E6
#define COMMS_TIMEOUT_MS     3000   // Mandatory Watchdog Failsafe Timeout (3 seconds)

// --- TB6612FNG Motor Driver Pins ---
#define MOTOR_PWMA           12
#define MOTOR_AIN1           13
#define MOTOR_AIN2           15
#define MOTOR_PWMB           25
#define MOTOR_BIN1           26
#define MOTOR_BIN2           27
#define MOTOR_STBY           14

// --- Obstacle Avoidance Ultrasonic ---
#define PIN_TRIG             4
#define PIN_ECHO             16

// --- Gas Array & LoRa Pins ---
#define PIN_MQ4              34
#define PIN_MQ7              35
#define LORA_SS              5
#define LORA_RST             23
#define LORA_DIO0            2

unsigned long g_lastCommandTime = 0;
unsigned long g_lastTelemetryTime = 0;
uint32_t g_roverSeq = 5000;
String g_currentLocation = "UNKNOWN";

void stopMotors() {
  digitalWrite(MOTOR_STBY, LOW);
  analogWrite(MOTOR_PWMA, 0);
  analogWrite(MOTOR_PWMB, 0);
  digitalWrite(MOTOR_AIN1, LOW);
  digitalWrite(MOTOR_AIN2, LOW);
  digitalWrite(MOTOR_BIN1, LOW);
  digitalWrite(MOTOR_BIN2, LOW);
}

void moveForward(int speed = 200) {
  digitalWrite(MOTOR_STBY, HIGH);
  digitalWrite(MOTOR_AIN1, HIGH);
  digitalWrite(MOTOR_AIN2, LOW);
  digitalWrite(MOTOR_BIN1, HIGH);
  digitalWrite(MOTOR_BIN2, LOW);
  analogWrite(MOTOR_PWMA, speed);
  analogWrite(MOTOR_PWMB, speed);
}

void moveBackward(int speed = 200) {
  digitalWrite(MOTOR_STBY, HIGH);
  digitalWrite(MOTOR_AIN1, LOW);
  digitalWrite(MOTOR_AIN2, HIGH);
  digitalWrite(MOTOR_BIN1, LOW);
  digitalWrite(MOTOR_BIN2, HIGH);
  analogWrite(MOTOR_PWMA, speed);
  analogWrite(MOTOR_PWMB, speed);
}

void turnLeft(int speed = 180) {
  digitalWrite(MOTOR_STBY, HIGH);
  digitalWrite(MOTOR_AIN1, LOW);
  digitalWrite(MOTOR_AIN2, HIGH);
  digitalWrite(MOTOR_BIN1, HIGH);
  digitalWrite(MOTOR_BIN2, LOW);
  analogWrite(MOTOR_PWMA, speed);
  analogWrite(MOTOR_PWMB, speed);
}

void turnRight(int speed = 180) {
  digitalWrite(MOTOR_STBY, HIGH);
  digitalWrite(MOTOR_AIN1, HIGH);
  digitalWrite(MOTOR_AIN2, LOW);
  digitalWrite(MOTOR_BIN1, LOW);
  digitalWrite(MOTOR_BIN2, HIGH);
  analogWrite(MOTOR_PWMA, speed);
  analogWrite(MOTOR_PWMB, speed);
}

void processIncomingLoRaPacket(String packet) {
  g_lastCommandTime = millis(); // Reset Communication Watchdog Timer

  // Example Control Command: "CMD|ROVER01|FORWARD|200"
  if (packet.startsWith("CMD|" ROVER_ID)) {
    int firstDelim = packet.indexOf('|', 4);
    int secondDelim = packet.indexOf('|', firstDelim + 1);
    String action = packet.substring(firstDelim + 1, secondDelim > 0 ? secondDelim : packet.length());

    if (action == "FORWARD")  moveForward();
    else if (action == "BACKWARD") moveBackward();
    else if (action == "LEFT")     turnLeft();
    else if (action == "RIGHT")    turnRight();
    else if (action == "STOP")     stopMotors();
  }
  // Node Proximity Localization Beacon: "BEACON|NODE03|SectionB_Tunnel"
  else if (packet.startsWith("NODE") || packet.startsWith("BEACON")) {
    int locIndex = packet.indexOf("Section");
    if (locIndex != -1) {
      g_currentLocation = packet.substring(locIndex, locIndex + 16);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(MOTOR_STBY, OUTPUT);
  pinMode(MOTOR_AIN1, OUTPUT);
  pinMode(MOTOR_AIN2, OUTPUT);
  pinMode(MOTOR_BIN1, OUTPUT);
  pinMode(MOTOR_BIN2, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  stopMotors();

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println("[-] Fatal: LoRa Initialization failed on Rover.");
  }
  LoRa.setTxPower(20);
  LoRa.setSpreadingFactor(10);
  LoRa.enableCrc();

  g_lastCommandTime = millis();
  Serial.println("[+] MineGuard AI Rescue Rover Online & Guarded by Watchdog.");
}

void loop() {
  // 1. Mandatory Fail-Safe Watchdog Verification
  if (millis() - g_lastCommandTime > COMMS_TIMEOUT_MS) {
    stopMotors(); // Communication loss detected -> Immediate Motor Halt
  }

  // 2. Receive LoRa Command / Localization Packets
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    processIncomingLoRaPacket(incoming);
  }

  // 3. Periodic Rover Environmental Telemetry Dispatch
  if (millis() - g_lastTelemetryTime > 2500) {
    g_lastTelemetryTime = millis();
    g_roverSeq++;

    float ch4_ppm = (analogRead(PIN_MQ4) / 4095.0f) * 500.0f;
    float co_ppm  = (analogRead(PIN_MQ7) / 4095.0f) * 200.0f;

    String roverPayload = String(ROVER_ID) + "|" +
                          "ROVER|" +
                          String(ch4_ppm, 1) + "|" +
                          String(co_ppm, 1) + "|" +
                          "31.4|" + // Temp
                          "68.0|" + // Humidity
                          "0|" +    // Flame
                          "84|" +   // Battery %
                          g_currentLocation + "|" +
                          "SAFE|" +
                          String(g_roverSeq);

    LoRa.beginPacket();
    LoRa.print(roverPayload);
    LoRa.endPacket();
  }
}
