#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// -------- PINS --------
#define TRIG_PIN 9
#define ECHO_PIN 10

#define GREEN_LED 5
#define YELLOW_LED 6
#define RED_LED 3

#define BUZZER 8

// -------- VARIABLES --------
long duration;
int distance;
int finalDistance = 0;

unsigned long lastScreenChange = 0;
unsigned long lastBeepTime = 0;

int displayMode = 0;

// Stabilization
int lastValidDistance = 0;
bool objectDetected = false;

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  pinMode(BUZZER, OUTPUT);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("Smart Parking");
  lcd.setCursor(0,1);
  lcd.print("System Ready");
  delay(2000);
  lcd.clear();
}

void loop() {

  // -------- ULTRASONIC --------
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if(duration == 0) {
    objectDetected = false;
    noTone(BUZZER);
    analogWrite(GREEN_LED, 0);
    analogWrite(YELLOW_LED, 0);
    analogWrite(RED_LED, 0);
    return;
  }

  // -------- DISTANCE CALIBRATION --------
  distance = (duration * 0.034 / 2) - 3;
  if(distance < 0) distance = 0;

  finalDistance = distance;

  // -------- FILTER --------
  if(distance > 0 && distance < 200) {
    lastValidDistance = distance;
    objectDetected = true;
  } else {
    objectDetected = false;
  }

  Serial.print("Distance: ");
  Serial.println(lastValidDistance);

  // -------- LED CONTROL (REDUCED RANGE) --------
  analogWrite(GREEN_LED, 0);
  analogWrite(YELLOW_LED, 0);
  analogWrite(RED_LED, 0);

  // GREEN
  if(lastValidDistance > 12) {
    analogWrite(GREEN_LED, 255);
  }

  // YELLOW
  else if(lastValidDistance > 5) {
    int interval = map(lastValidDistance, 8, 20, 120, 400);
    int state = (millis() / interval) % 2;
    analogWrite(YELLOW_LED, state ? 255 : 0);
  }

  // RED BLINK
  else if(lastValidDistance > 4) {
    int interval = map(lastValidDistance, 4, 8, 80, 200);
    int state = (millis() / interval) % 2;
    analogWrite(RED_LED, state ? 255 : 0);
  }

  // STOP
  else {
    analogWrite(RED_LED, 255);
  }

  // -------- BUZZER --------
  if(lastValidDistance > 20) {
    noTone(BUZZER);
  }

  else if(lastValidDistance > 8) {
    int interval = map(lastValidDistance, 8, 20, 150, 500);

    if(millis() - lastBeepTime > interval) {
      tone(BUZZER, 450, 80);
      lastBeepTime = millis();
    }
  }

  else if(lastValidDistance > 4) {
    int interval = map(lastValidDistance, 4, 8, 80, 200);

    if(millis() - lastBeepTime > interval) {
      tone(BUZZER, 700, 80);
      lastBeepTime = millis();
    }
  }

  else {
    tone(BUZZER, 900);
  }

  // -------- LCD ROTATION --------
  if(millis() - lastScreenChange > 3000) {
    displayMode++;
    if(displayMode > 2) displayMode = 0;
    lcd.clear();
    lastScreenChange = millis();
  }

  // -------- SCREEN 1 --------
  if(displayMode == 0) {
    lcd.setCursor(0,0);
    lcd.print("Distance: ");
    lcd.print(finalDistance);
    lcd.print(" cm");

    lcd.setCursor(0,1);
    lcd.print("Monitoring...  ");
  }

  // -------- SCREEN 2 --------
  if(displayMode == 1) {
    lcd.setCursor(0,0);
    lcd.print("Proximity Meter");

    lcd.setCursor(0,1);
    lcd.print("                ");

    int bars = map(lastValidDistance, 40, 4, 0, 10);

    lcd.setCursor(0,1);
    for(int i=0;i<bars;i++) {
      lcd.print("|");
    }
  }

  // -------- SCREEN 3 --------
  if(displayMode == 2) {
    lcd.setCursor(0,0);
    lcd.print("Car Position   ");

    lcd.setCursor(0,1);
    lcd.print("                ");

    int pos = map(lastValidDistance, 40, 4, 0, 10);

    lcd.setCursor(pos,1);
    lcd.print("CAR>");
  }

  // -------- FINAL MESSAGE --------
  if(lastValidDistance <= 4) {
    lcd.clear();

    lcd.setCursor(0,0);
    lcd.print("Final Dist:");
    lcd.print(finalDistance);
    lcd.print("cm");

    lcd.setCursor(0,1);
    lcd.print("Parking Done!");

    delay(3000);
    lcd.clear();
  }

  delay(20);
}
