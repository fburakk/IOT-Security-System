#include "arduino_secrets.h"
#include "thingProperties.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define PIR_PIN 14
#define SOUND_PIN 34
#define BUZZER_PIN 26

const int SOUND_THRESHOLD = 120;
const int COOLDOWN = 500;

unsigned long lastBeepTime = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);

  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED bulunamadi.");
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Cloud starting...");
  display.display();

  delay(2000);
}

void loop() {
  ArduinoCloud.update();

  int motionRaw = digitalRead(PIR_PIN);

  int soundPeak = 0;
  for (int i = 0; i < 15; i++) {
    int val = analogRead(SOUND_PIN);
    if (val > soundPeak) soundPeak = val;
    delay(1);
  }

  motionDetected = motionRaw == HIGH;
  soundLevel = soundPeak;
  soundDetected = soundPeak > SOUND_THRESHOLD;

  alarmActive = motionDetected || soundDetected;

  bool shouldBuzz = alarmActive || buzzerControl;

  if (shouldBuzz && millis() - lastBeepTime > COOLDOWN) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(250);
    digitalWrite(BUZZER_PIN, LOW);
    lastBeepTime = millis();
  }

  display.clearDisplay();

  display.setCursor(0, 0);
  display.println("IoT Security System");

  display.setCursor(0, 16);
  display.print("Motion: ");
  display.println(motionDetected ? "DETECTED" : "None");

  display.setCursor(0, 30);
  display.print("Sound: ");
  display.print(soundLevel);
  display.print(soundDetected ? " HIGH" : " OK");

  display.setCursor(0, 48);
  display.print("Status: ");
  display.println(alarmActive ? "ALARM!" : "SAFE");

  display.display();

  Serial.print("Motion: ");
  Serial.print(motionDetected);
  Serial.print(" | Sound: ");
  Serial.print(soundLevel);
  Serial.print(" | Alarm: ");
  Serial.println(alarmActive);

  delay(100);
}

void onBuzzerControlChange() {
  digitalWrite(BUZZER_PIN, buzzerControl ? HIGH : LOW);
}