#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <Dabble.h>

// L298N Motor Driver pins (verified wiring)
const int ENA = 3;   // PWM speed control for Left motors
const int IN1 = 4;   // Left motors direction 1
const int IN2 = 5;   // Left motors direction 2

const int IN3 = 6;   // Right motors direction 1
const int IN4 = 7;   // Right motors direction 2
const int ENB = 9;   // PWM speed control for Right motors

// Motor trim calibration
int leftSpeed  = 220;
int rightSpeed = 220;

void setup() {
  // Dabble uses SoftwareSerial internally: pass RX = 10, TX = 11 for Arduino Nano/Uno
  Dabble.begin(9600, 10, 11);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  stopMotors();
}

void loop() {
  Dabble.processInput(); // Continuously read gamepad state from smartphone

  if (GamePad.isUpPressed()) {
    moveForward();
  } 
  else if (GamePad.isDownPressed()) {
    moveBackward();
  } 
  else if (GamePad.isLeftPressed()) {
    turnLeft();
  } 
  else if (GamePad.isRightPressed()) {
    turnRight();
  } 
  else {
    stopMotors(); // Automatically stops as soon as you release the button
  }
}

void moveForward() {
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void moveBackward() {
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
