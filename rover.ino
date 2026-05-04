// Robot greet - ESP32 + HC-SR04 + DFPlayer + Motor driver
// Raghav - example sketch

#include <Arduino.h>

// Pins - change to match your wiring
const int trigPin = 5;
const int echoPin = 18;

// Motor pins (example for a simple H-bridge)
const int A_IN1 = 12;
const int A_IN2 = 13;
const int B_IN1 = 14;
const int B_IN2 = 27;
const int PWM_PIN = 25; // speed control via ledc on ESP32

// DFPlayer on Serial2
HardwareSerial mp3Serial(2); // UART2
const int dfRxPin = 17; // ESP32 TX -> DFPlayer RX
const int dfTxPin = 16; // ESP32 RX <- DFPlayer TX (use voltage divider)

// Detection threshold (cm)
const long DIST_THRESHOLD = 80;

unsigned long lastGreeting = 0;
const unsigned long greetingCooldown = 5000; // don't greet more than once per 5s

// helper: send command frame to DFPlayer
void sendDFPlayer(uint8_t command, uint8_t p1, uint8_t p2) {
  uint8_t frame[10];
  frame[0] = 0x7E; // start
  frame[1] = 0xFF; // version
  frame[2] = 0x06; // length
  frame[3] = command; // command
  frame[4] = 0x00; // no feedback
  frame[5] = p1; // param high
  frame[6] = p2; // param low

  uint16_t sum = 0;
  for (int i = 1; i <= 6; i++) sum += frame[i];
  uint16_t checksum = 0 - sum;
  frame[7] = (checksum >> 8) & 0xFF; // checksum high
  frame[8] = checksum & 0xFF;        // checksum low
  frame[9] = 0xEF; // end

  mp3Serial.write(frame, 10);
}

// read distance from HC-SR04
long readDistanceCM() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000UL); // timeout 30ms
  if (duration == 0) return 9999;
  long distanceCm = (duration / 2) / 29.1;
  return distanceCm;
}

// motor helpers
void motorsForward(int speed = 200) {
  // speed 0-255 (we'll use ledc)
  digitalWrite(A_IN1, HIGH);
  digitalWrite(A_IN2, LOW);
  digitalWrite(B_IN1, HIGH);
  digitalWrite(B_IN2, LOW);
  ledcWrite(0, speed);
}

void motorsStop() {
  digitalWrite(A_IN1, LOW);
  digitalWrite(A_IN2, LOW);
  digitalWrite(B_IN1, LOW);
  digitalWrite(B_IN2, LOW);
  ledcWrite(0, 0);
}

void setup() {
  Serial.begin(115200);
  mp3Serial.begin(9600, SERIAL_8N1, dfTxPin, dfRxPin); // rx, tx pins
  delay(200);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(A_IN1, OUTPUT);
  pinMode(A_IN2, OUTPUT);
  pinMode(B_IN1, OUTPUT);
  pinMode(B_IN2, OUTPUT);

  // Setup LEDC PWM channel for motor speed (channel 0)
  ledcSetup(0, 5000, 8); // 5kHz, 8-bit
  ledcAttachPin(PWM_PIN, 0);

  // initial motor motion
  motorsForward(200);

  Serial.println("Ready. Moving and watching for people...");
}

void loop() {
  long d = readDistanceCM();
  // debug
  // Serial.print("Distance: "); Serial.println(d);

  if (d < DIST_THRESHOLD && (millis() - lastGreeting) > greetingCooldown) {
    Serial.println("Person detected! Greeting...");
    motorsStop();
    // Play track 1 (command 0x03 = play track by index)
    sendDFPlayer(0x03, 0x00, 0x01); // play 001.mp3
    lastGreeting = millis();
    // wait a bit for greeting duration (or you can check DFPlayer busy feedback)
    delay(3500); // adjust to length of your audio or implement busy check
    motorsForward(200);
  }
  delay(200);
}