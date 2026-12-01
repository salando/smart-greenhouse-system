#include <Wire.h>
#include "rgb_lcd.h"
#include "settings.h"
rgb_lcd lcd;


// Pins
const int ROTARY_ANGLE_SENSOR = A2;
const unsigned long BUTTON_HOLD_MS = 700;

// Menu Items and Plant Profiles
const char* MENU_ITEMS[] = {"Profile", "Set Temp", "Light Level", "Back"};
const int MENU_COUNT = 4;


// Variable States
unsigned long lastDraw = 0;
int screen = 0;                     // 0 Home, 1 Menu, 2 Pick profile, 3 Set temp, 4 Set light
int menuIndex = 0;
int currentProfile = 0;             // Current Profile Selection
double editValue = 0;               // Shows the number when editing with the Rotary Angle Sensor

// After the set point changes, the TOO HOT and TOO COLD warnings wait
// 1 minute per 10 degrees between the temperature and the new set point
const unsigned long WAIT_PER_DEGREE_MS = 6000;
unsigned long tempWaitStart = 0;
unsigned long tempWaitLength = 0;

// Call this whenever the set point changes
void startTempWait() {
  float degreesOff = sysStatus.tempVal - settings.setTemp;
  if (degreesOff < 0) degreesOff = -degreesOff;   // same wait whether it's too hot or too cold
  tempWaitStart = millis();
  tempWaitLength = degreesOff * WAIT_PER_DEGREE_MS;
}

void displaySetup() {
  pinMode(BUTTON_PIN, INPUT);
  lcd.begin(16, 2);
  lcd.setRGB(255, 255, 255); // White
  lcd.print("Welcome");
}


// Updates the display interal status and logic for setting variable values
void displayUpdate() {
  int press = menuButtonEvent();
  static bool sensorDismissed = false;
  static bool hotDismissed = false;
  static bool coldDismissed = false;

  if (!sysStatus.sensorError) {
    sensorDismissed = false;
    if (!sysStatus.ventWarning) hotDismissed = false;
    if (sysStatus.tempVal >= 15) coldDismissed = false;
  }

  bool tempWaiting = millis() - tempWaitStart < tempWaitLength;   // still giving it time to adjust

  if (sysStatus.alarmOn) screen = 5;
  else if (screen == 5) screen = 0;
  else if (sysStatus.sensorError && !sensorDismissed) screen = 6;
  else if (!sysStatus.sensorError && sysStatus.ventWarning && !hotDismissed && !tempWaiting) screen = 7;
  else if (!sysStatus.sensorError && sysStatus.tempVal < 15 && !coldDismissed && !tempWaiting) screen = 8;
  else if (screen >= 6) screen = 0;

  if (screen >= 6) {
    if (press != 0) {
      if (screen == 6) sensorDismissed = true;
      if (screen == 7) hotDismissed = true;
      if (screen == 8) coldDismissed = true;
      screen = 0;
    }
  }
  else if (screen == 0) {
    if (press != 0) {
      screen = 1;
      menuIndex = 0;
    }
  }
  else if (screen == 1) {
    menuIndex = dialIndex(MENU_COUNT);   // Dial scrolls the menu
    if (press != 0) {                         // Short or long press selects
      if (menuIndex == 0) {
        screen = 2;
        menuIndex = 0;
      }
      else if (menuIndex == 1) screen = 3;    // Set Temperature Screen
      else if (menuIndex == 2) screen = 4;    // Set Light Screen
      else screen = 0;                         // Home Screen
    }
  }
  else if (screen == 2) {
    menuIndex = dialIndex(PROFILE_COUNT); // Dial scrolls the plant list
    if (press != 0) {
      currentProfile = menuIndex;
      settings.setTemp = PROFILES[menuIndex].temp;
      settings.darkThreshold = PROFILES[menuIndex].light;
      startTempWait();
      screen = 1;
      menuIndex = 0;
    }
  }
  else if (screen == 3) {
    editValue = map(analogRead(ROTARY_ANGLE_SENSOR), 0, 1022, 70, 30) / 2.0; // Showing 15-35 degrees with 0.5 degree accuracy
    if (press != 0) {
      settings.setTemp = editValue;
      startTempWait();
      currentProfile = -1;
      screen = 1;
      menuIndex = 1;
    }
  }
  else if (screen == 4) {
    editValue = map(analogRead(ROTARY_ANGLE_SENSOR), 0, 1022, 100, 0) * 10; // Light Threshold from 0-1000 with 10 increment
    if (press != 0) {
      settings.darkThreshold = editValue;
      currentProfile = -1;
      screen = 1;
      menuIndex = 2;
    }
  }
  if (millis() - lastDraw >= 250) {
    lastDraw = millis();
    displayDraw();
  }
}

void displayDraw() {
  // Wipe the screen when switching to a different screen, so no letters are left over
  static int lastScreen = -1;
  if (screen != lastScreen) {
    lcd.clear();
    lastScreen = screen;
  }

  lcd.setCursor(0, 0);
  if (screen <= 4) lcd.setRGB(255, 255, 255);

  if (screen == 0) {
    if (currentProfile == -1) lcd.print("Custom");
    else lcd.print(PROFILES[currentProfile].name);
    lcd.print("          ");                            // Removes previous letters
    lcd.setCursor(13, 0);
    lcd.print(sysStatus.fanOn ? "F" : "-");
    lcd.print(sysStatus.ventOpen ? "V" : "-");
    lcd.print(sysStatus.lightOn ? "L" : "-");
    lcd.setCursor(0, 1);
    lcd.print(sysStatus.tempVal, 0);
    lcd.print("/");
    lcd.print(settings.setTemp, 0);
    lcd.print("C  Lt:");
    lcd.print(sysStatus.lightVal);
    lcd.print("    ");
  }
  else if (screen == 1) {                              // Menu Screen
    lcd.print("MENU            ");
    lcd.setCursor(0, 1);
    lcd.print("> ");
    lcd.print(MENU_ITEMS[menuIndex]);
    lcd.print("          ");
  }
  else if (screen == 2) {
    lcd.print("Pick plant      ");
    lcd.setCursor(0, 1);
    lcd.print("> ");
    lcd.print(PROFILES[menuIndex].name);
    lcd.print("          ");
  }
  else if (screen == 3) {                              // Set Temperature Screen
    lcd.print("Set temp:       ");
    lcd.setCursor(0, 1);
    lcd.print("> ");
    lcd.print(editValue, 1);                            // 1 decimal place
    lcd.print(" C        ");
  }
  else if (screen == 4) {                              // Set Light Screen
    lcd.print("Set light:      ");
    lcd.setCursor(0, 1);
    lcd.print("> ");
    lcd.print((int)editValue);                          // whole number
    lcd.print("          ");
  }
  else if (screen == 5) {
    lcd.setRGB(255, 0, 0);
    lcd.setCursor(0, 0);
    if (sysStatus.sensorError) {
    lcd.print("SENSOR ERROR    ");
    } else {
      lcd.print("Temp: ");
      lcd.print(sysStatus.tempVal, 1);
      lcd.print(" C    ");
      }
    lcd.setCursor(0, 1);
    lcd.print(sysStatus.alarmMuted ? "ALARM - MUTED   " : "ALARM! Press btn");
  }
  else if (screen == 6) {
    lcd.setRGB(255, 0, 0);
    lcd.print("SENSOR ERROR    ");
    lcd.setCursor(0, 1);
    lcd.print("Check temp cable");
  }
  else if (screen == 7) {
    lcd.setRGB(255, 150, 0);
    lcd.print("TOO HOT: ");
    lcd.print(sysStatus.tempVal, 1);
    lcd.print("C  ");
    lcd.setCursor(0, 1);
    lcd.print("Check vent & fan");
  }
  else if (screen == 8) {
    lcd.setRGB(0, 120, 255);
    lcd.print("TOO COLD: ");
    lcd.print(sysStatus.tempVal, 1);
    lcd.print("C ");
    lcd.setCursor(0, 1);
    lcd.print("Keep plants warm");
  }

}


// Picks a list item (0 to count-1) from the dial position
int dialIndex(int count) {
  long pos = 1023 - analogRead(ROTARY_ANGLE_SENSOR);         // Flipped to match the Set Temp direction
  return constrain(pos * count / 1024, 0, count - 1);
}

// Returns: 0 = no press, 1 = short press, 2 = long press
int menuButtonEvent() {
  static bool lastButton = LOW;
  static unsigned long lastButtonChange = 0;
  static unsigned long pressStart;
  static bool holdReported = false;
  
  bool now = digitalRead(BUTTON_PIN);
  int result = 0;

  if (now != lastButton && millis() - lastButtonChange > 40) {
    lastButtonChange = millis();
    lastButton = now;
    if (now == HIGH) {
      pressStart = millis();
      holdReported = false;
    } else {
      if (!holdReported) result = 1;
    }
  }
  if (lastButton == HIGH && !holdReported && millis() - pressStart >= BUTTON_HOLD_MS) {
    result = 2;
    holdReported = true;
  }
  return result;
}
