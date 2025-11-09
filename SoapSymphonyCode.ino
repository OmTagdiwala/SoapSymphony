/*
  ESP32 DevKit V1
  Water sensor + Ultrasonic sensor + Bluetooth tone playback + 20s timer
*/

#include "BluetoothA2DPSource.h"
#include <Arduino.h>

#define TRIG_PIN   18
#define ECHO_PIN   26
#define MIC_PIN    35
#define WATER_PIN  34

BluetoothA2DPSource a2dp_source;

const char* BT_SPEAKER_NAME = "My_BT_Speaker";  // Change this to your BT speaker name
const unsigned long TIMER_DURATION = 20000;
const int WATER_THRESHOLD = 500;
const float MOTION_THRESHOLD = 10.0;

bool timerRunning = false;
unsigned long startTime = 0;
float lastDistance = 0;

// 1 kHz sine wave tone generator
static const int sample_rate = 44100;
int32_t get_sound_data(Frame* frame, int32_t frame_count) {
  static float phase = 0.0;
  const float freq = 1000.0;
  const float two_pi = 6.28318530718;
  for (int i = 0; i < frame_count; i++) {
    float value = sin(phase) * 0.25;  // keep amplitude safe
    frame[i].channel1 = value;
    frame[i].channel2 = value;
    phase += two_pi * freq / sample_rate;
    if (phase >= two_pi) phase -= two_pi;
  }
  return frame_count;
}

float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  float distance = duration * 0.034 / 2.0;
  return distance;
}

bool detectMotion(float current, float previous) {
  return fabs(current - previous) > MOTION_THRESHOLD;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(WATER_PIN, INPUT);
  pinMode(MIC_PIN, INPUT);

  Serial.println("Initializing Bluetooth...");
  a2dp_source.start(BT_SPEAKER_NAME, get_sound_data);
  Serial.println("Bluetooth ready. Waiting for sensors...");
}

void loop() {
  float distance = getDistance();
  int waterValue = analogRead(WATER_PIN);
  bool waterDetected = waterValue > WATER_THRESHOLD;
  bool motionDetected = detectMotion(distance, lastDistance);
  lastDistance = distance;

  Serial.print("Water: "); Serial.print(waterValue);
  Serial.print(" | Distance: "); Serial.print(distance);
  Serial.print(" | Motion: "); Serial.print(motionDetected);
  Serial.print(" | Water Detected: "); Serial.println(waterDetected);

  if (waterDetected && motionDetected && !timerRunning) {
    timerRunning = true;
    startTime = millis();
    Serial.println("💧 Motion + Water detected → Starting 20s timer + playing music");
    a2esdp_source.play();
  }

  if (timerRunning) {
    unsigned long elapsed = millis() - startTime;
    if (elapsed >= TIMER_DURATION) {
      Serial.println("⏱ Timer done → stopping music");
      a2dp_source.end(true);  // correct method in latest library
      timerRunning = false;
    } else {
      Serial.print("⏱ Time elapsed: ");
      Serial.println(elapsed / 1000);
    }
  }

  delay(200);
}
