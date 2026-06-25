#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(9, 10);
const byte address[6] = "00001";

const int ledPower = A3;
const int ledRF = A4;

const int joyServo = A0;
const int joyMotor = A1;

unsigned long lastOK = 0;

struct Data {
  int servoValue;
  int motorValue;
};

Data data;

void setup() {
  Serial.begin(9600);

  pinMode(ledPower, OUTPUT);
  pinMode(ledRF, OUTPUT);

  digitalWrite(ledPower, HIGH); // alimentare ON

  if (!radio.begin()) {
    Serial.println("EROARE modul");
    while (1);
  }
  radio.setAutoAck(false);
  radio.setPALevel(RF24_PA_MIN);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(76);

  radio.openWritingPipe(address);
  radio.setRetries(5, 15);
  radio.stopListening();

  Serial.println("Emitator pornit");
}

void loop() {
  data.servoValue = analogRead(joyServo);
  data.motorValue = analogRead(joyMotor);

 radio.write(&data, sizeof(data));

digitalWrite(ledRF, HIGH);

Serial.print("Servo: ");
Serial.print(data.servoValue);
Serial.print(" | Motor: ");
Serial.println(data.motorValue);

delay(100);
}