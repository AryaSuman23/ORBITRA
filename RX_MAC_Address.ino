#include <Adafruit_LiquidCrystal.h>

// Initialize I2C LCD (address 0x27)
Adafruit_LiquidCrystal lcd(7);

// HC-SR04 pin connections
const int trigPin = 9;
const int echoPin = 10;

void setup() {

  // Initialize LCD
  lcd.begin(16, 2);
  lcd.setBacklight(HIGH);

  // Configure ultrasonic sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Display welcome message
  lcd.setCursor(0, 0);
  lcd.print("Distance Meter");

  delay(2000);
  lcd.clear();
}

void loop() {

  // Send trigger pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  // Read echo duration in microseconds
  long duration = pulseIn(echoPin, HIGH, 30000);

  // Calculate distance in centimetres
  float distance = duration * 0.0343 / 2;

  // Display distance on LCD
  lcd.setCursor(0, 0);
  lcd.print("Distance Meter  ");

  lcd.setCursor(0, 1);

  if (duration == 0) {
    lcd.print("Out of range    ");
  }
  else {
    lcd.print("Distance: ");
    lcd.print(distance, 1);
    lcd.print(" cm   ");
  }

  delay(500);
}
