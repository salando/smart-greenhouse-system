#include "settings.h"
#include <Adafruit_NeoPixel.h> // LED Strip Library

const int lightSensorPin = A0; // Light sensor on A0
const int ledPin = 6;          // Relay/LED on 
const int LED_COUNT = 8;
const int LED_BRIGHTNESS = 150;
const unsigned long LIGHT_ON_DELAY_MS = 5000; // 5-second wait before turning grow light on

Adafruit_NeoPixel strip(LED_COUNT, ledPin, NEO_GRB + NEO_KHZ800);
const int WHITE_LIGHT = Adafruit_NeoPixel::Color(255, 255, 255); // White light colour


void setLight(bool on) {                // Changes the light only when the status in sysStatus changes
  if (on == sysStatus.lightOn) return;
  if (on) strip.fill(WHITE_LIGHT);
  else strip.clear();
  strip.show();
  sysStatus.lightOn = on;
}

void lightSetup() {
  strip.begin();
  strip.setBrightness(LED_BRIGHTNESS);
  strip.clear();
  strip.show();
  sysStatus.lightOn = false;
  // OLD LED CODE
  // pinMode(ledPin, OUTPUT);
  // digitalWrite(ledPin, LOW);
}

void trackSunlight() {
  static unsigned long lastSample = 0;
  static unsigned long darkStartMs = 0;
  static bool isDarkTiming = false;

  unsigned long now = millis();
  if (now - lastSample < 1000) return; 
  lastSample = now;

  int lightVal = analogRead(lightSensorPin); 
  sysStatus.lightVal = lightVal; 

  // 5-second debounce before turning grow light on when light drops below threshold
  if (lightVal < settings.darkThreshold) { 
    if (!isDarkTiming) {
      isDarkTiming = true;
      darkStartMs = now;
    } else if (now - darkStartMs >= LIGHT_ON_DELAY_MS) {
      setLight(true);
      // digitalWrite(ledPin, HIGH); // Turn grow light ON 
    }
  } else {
    // Light recovered -> cancel timer, and only turn off once clearly bright so the LED can't switch itself off
    isDarkTiming = false;
    if (lightVal >= settings.darkThreshold + 100) setLight(false);
    // digitalWrite(ledPin, LOW); OLD CODE
  }
}
