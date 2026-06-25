#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Servo.h>

RF24 radio(9, 10);
const byte address[6] = "00001";

Servo servoMotor;

// LED-uri
const int ledPower = A4;
const int ledRF = A3;

// senzor distanta HC-SR04
const int trigPin = 2;
const int echoPin = 3;

// Servo
const int servoPin = 6;

// L298N
const int IN1 = 7;
const int IN2 = 8;
const int ENA = 5;

unsigned long lastReceive = 0;

struct Data {
  int servoValue;
  int motorValue;
};

Data data;

long readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return 999;
  }

  long distance = duration * 0.034 / 2;
  return distance;
}

void setup() {
  Serial.begin(9600);

  pinMode(ledPower, OUTPUT);
  pinMode(ledRF, OUTPUT);

  digitalWrite(ledPower, HIGH);
  digitalWrite(ledRF, LOW);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  servoMotor.attach(servoPin);
  servoMotor.write(90);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);

  if (!radio.begin()) {
    Serial.println("EROARE modul");
    digitalWrite(ledRF, LOW);
    while (1);
  }

  radio.setAutoAck(false);
  radio.setPALevel(RF24_PA_MIN);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(76);

  radio.openReadingPipe(1, address);
  radio.startListening();

  Serial.println("Receptor pornit");
}

void loop() {
  if (radio.available()) {
    radio.read(&data, sizeof(data));
    lastReceive = millis();

    static float currentAngle = 90;

int targetAngle = map(data.servoValue, 0, 1023, 0, 130);

// zonă moartă: ignoră schimbări foarte mici
if (abs(targetAngle - currentAngle) > 2) {
  currentAngle = currentAngle + (targetAngle - currentAngle) * 0.25;
  servoMotor.write((int)currentAngle);
}

    int motorSpeed = map(data.motorValue, 0, 1023, -255, 255);

    long distance = readDistance();

    // 🔥 oprește DOAR dacă merge înainte și este obstacol
    if (motorSpeed > 25 && distance < 20) {
      motorSpeed = 0;
    }

    if (motorSpeed > 25) {
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      analogWrite(ENA, motorSpeed);
    } 
    else if (motorSpeed < -25) {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
      analogWrite(ENA, -motorSpeed);
    } 
    else {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, LOW);
      analogWrite(ENA, 0);
    }

    Serial.print("Distanta: ");
    Serial.print(distance);
    Serial.print(" cm | Servo: ");
    Serial.print(currentAngle);
    Serial.print(" | Motor: ");
    Serial.println(motorSpeed);
  }

  if (millis() - lastReceive < 500) {
    digitalWrite(ledRF, HIGH);
  } else {
    digitalWrite(ledRF, LOW);
  }
}