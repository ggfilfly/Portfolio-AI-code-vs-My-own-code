/*
 * Device 02: Ultrasonic Radar & Room Area/Perimeter Meter (v2.2 - Extended Range up to 5.0m)
 * Hardware: Arduino Nano, HC-SR04, SG90 Servo, 0.96" OLED (U8g2), KY-036 Touch Sensor
 */

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Servo.h>

U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);
Servo radarServo;

// Hardware Pin Definitions
#define TRIG_PIN   9
#define ECHO_PIN   10
#define SERVO_PIN  6
#define TOUCH_DO   2   // KY-036 digital output
#define TOUCH_VCC  4   // +5V power pin for low-current KY-036 sensor

#define MAX_DIST   500 // Extended maximum range in cm (5.0 meters)

int distances[181];
int currentAngle = 15;
int stepDir = 3;

// State machine: 0 = Radar, 1 = Measure Length (a), 2 = Measure Width (b), 3 = Show Result
int appState = 0;
float dimA = 0.0;
float dimB = 0.0;
unsigned long lastTouchTime = 0;

// Single ultrasonic distance measurement in cm (up to 500 cm)
float readSingleDist() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // 38000 us timeout covers ~6.5m round-trip without stalling the servo
  long duration = pulseIn(ECHO_PIN, HIGH, 38000);
  if (duration == 0) return -1.0;

  float dist = duration * 0.0343 / 2.0;
  if (dist <= 2.0 || dist > MAX_DIST) return -1.0;
  return dist;
}

// 5-sample valid median filter for long-range wall accuracy (3-5m)
float getStableDistance() {
  float valid[5];
  int count = 0;

  for (int i = 0; i < 5; i++) {
    float d = readSingleDist();
    if (d > 0) {
      valid[count++] = d;
    }
    delay(20); // Wait for previous ultrasonic echoes in large rooms to fade out
  }

  if (count == 0) return -1.0;

  // Sort valid readings
  for (int i = 0; i < count - 1; i++) {
    for (int j = i + 1; j < count; j++) {
      if (valid[i] > valid[j]) {
        float tmp = valid[i];
        valid[i] = valid[j];
        valid[j] = tmp;
      }
    }
  }
  return valid[count / 2];
}

// Debounced touch check for KY-036
bool isTouched() {
  if (digitalRead(TOUCH_DO) == HIGH && (millis() - lastTouchTime > 650)) {
    lastTouchTime = millis();
    return true;
  }
  return false;
}

// Helper to print length cleanly in cm or meters
void printLengthValue(float cm) {
  if (cm < 0) {
    u8g2.print("---");
  } else if (cm >= 100.0) {
    u8g2.print(cm / 100.0, 2);
    u8g2.print(" m");
  } else {
    u8g2.print(cm, 1);
    u8g2.print(" cm");
  }
}

void setup() {
  u8g2.begin();
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(TOUCH_VCC, OUTPUT);
  digitalWrite(TOUCH_VCC, HIGH);
  pinMode(TOUCH_DO, INPUT);

  radarServo.attach(SERVO_PIN);
  radarServo.write(90);

  for (int i = 0; i <= 180; i++) distances[i] = -1;
}

void loop() {
  // Handle state transitions on KY-036 touch
  if (isTouched()) {
    if (appState == 0) {
      appState = 1;
      radarServo.write(90);
    } else if (appState == 1) {
      float d = getStableDistance();
      if (d > 0) {
        dimA = d;
        appState = 2;
      }
    } else if (appState == 2) {
      float d = getStableDistance();
      if (d > 0) {
        dimB = d;
        appState = 3;
      }
    } else {
      appState = 0;
    }
  }

  // -----------------------------------------------------------------------
  // STATE 0: LIVE ULTRASONIC RADAR (scaled to 5.0m)
  // -----------------------------------------------------------------------
  if (appState == 0) {
    radarServo.write(currentAngle);
    delay(38);

    float rawD = readSingleDist();
    int d = (rawD > 0) ? (int)rawD : -1;
    for (int a = currentAngle - 1; a <= currentAngle + 1; a++) {
      if (a >= 0 && a <= 180) distances[a] = d;
    }

    u8g2.firstPage();
    do {
      u8g2.drawCircle(64, 63, 30, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
      u8g2.drawCircle(64, 63, 60, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);

      float rad = currentAngle * PI / 180.0;
      int lx = 64 - (int)(60 * cos(rad));
      int ly = 63 - (int)(60 * sin(rad));
      u8g2.drawLine(64, 63, lx, ly);

      for (int a = 15; a <= 165; a += 3) {
        if (distances[a] > 0) {
          float r = map(distances[a], 0, MAX_DIST, 0, 60);
          float aRad = a * PI / 180.0;
          int px = 64 - (int)(r * cos(aRad));
          int py = 63 - (int)(r * sin(aRad));
          u8g2.drawDisc(px, py, 2);
        }
      }

      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.setCursor(0, 8);
      u8g2.print(currentAngle);
      u8g2.print("deg");

      u8g2.setCursor(43, 8);
      u8g2.print("[RADAR]");

      u8g2.setCursor(88, 8);
      if (rawD > 0 && rawD < 100.0) {
        u8g2.print((int)rawD);
        u8g2.print("cm");
      } else if (rawD >= 100.0) {
        u8g2.print(rawD / 100.0, 2);
        u8g2.print("m");
      } else {
        u8g2.print("---");
      }
    } while (u8g2.nextPage());

    currentAngle += stepDir;
    if (currentAngle >= 165 || currentAngle <= 15) {
      stepDir = -stepDir;
    }
    return;
  }

  // -----------------------------------------------------------------------
  // STATE 1: AIM & CAPTURE LENGTH (a)
  // -----------------------------------------------------------------------
  if (appState == 1) {
    float liveD = getStableDistance();
    u8g2.firstPage();
    do {
      u8g2.setFont(u8g2_font_6x10_tf);
      u8g2.setCursor(4, 12);
      u8g2.print("STEP 1/2: LENGTH (a)");
      u8g2.drawHLine(0, 15, 128);

      u8g2.setFont(u8g2_font_7x14B_tf);
      u8g2.setCursor(16, 36);
      u8g2.print("a = ");
      printLengthValue(liveD);

      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.setCursor(4, 52);
      u8g2.print("Aim at 1st wall &");
      u8g2.setCursor(4, 61);
      u8g2.print("touch KY-036 to lock");
    } while (u8g2.nextPage());
    delay(60);
    return;
  }

  // -----------------------------------------------------------------------
  // STATE 2: AIM & CAPTURE WIDTH (b)
  // -----------------------------------------------------------------------
  if (appState == 2) {
    float liveD = getStableDistance();
    u8g2.firstPage();
    do {
      u8g2.setFont(u8g2_font_6x10_tf);
      u8g2.setCursor(4, 12);
      u8g2.print("STEP 2/2: WIDTH (b)");
      u8g2.drawHLine(0, 15, 128);

      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.setCursor(4, 25);
      u8g2.print("Locked a = ");
      printLengthValue(dimA);

      u8g2.setFont(u8g2_font_7x14B_tf);
      u8g2.setCursor(16, 43);
      u8g2.print("b = ");
      printLengthValue(liveD);

      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.setCursor(4, 61);
      u8g2.print("Touch KY-036 -> CALC");
    } while (u8g2.nextPage());
    delay(60);
    return;
  }

  // -----------------------------------------------------------------------
  // STATE 3: DISPLAY AREA (S = a * b) AND PERIMETER (P = 2*(a + b))
  // -----------------------------------------------------------------------
  if (appState == 3) {
    double areaCm2 = (double)dimA * (double)dimB;
    double perimCm = 2.0 * ((double)dimA + (double)dimB);

    u8g2.firstPage();
    do {
      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.setCursor(2, 9);
      u8g2.print("a=");
      u8g2.print((int)dimA);
      u8g2.print("cm  b=");
      u8g2.print((int)dimB);
      u8g2.print("cm");
      u8g2.drawHLine(0, 12, 128);

      u8g2.setFont(u8g2_font_6x10_tf);
      u8g2.setCursor(4, 27);
      u8g2.print("S = ");
      if (areaCm2 >= 10000.0) {
        u8g2.print(areaCm2 / 10000.0, 2);
        u8g2.print(" m2");
      } else {
        u8g2.print((long)areaCm2);
        u8g2.print(" cm2");
      }

      u8g2.setCursor(4, 42);
      u8g2.print("P = ");
      if (perimCm >= 100.0) {
        u8g2.print(perimCm / 100.0, 2);
        u8g2.print(" m");
      } else {
        u8g2.print((int)perimCm);
        u8g2.print(" cm");
      }

      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.setCursor(4, 61);
      u8g2.print("Touch KY-036 -> RADAR");
    } while (u8g2.nextPage());
    delay(60);
  }
}
