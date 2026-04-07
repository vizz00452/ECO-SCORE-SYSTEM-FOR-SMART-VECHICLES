#include <Wire.h>
#include <BluetoothSerial.h>
#include <LiquidCrystal_I2C.h>
#include <MPU6050.h>
BluetoothSerial SerialBT;
LiquidCrystal_I2C lcd(0x27, 16, 2); // change to 0x3F if needed
MPU6050 mpu;
// Pins
#define MQ135 34
#define SOUND 32
#define TRIG 5
#define ECHO 18
#define IN1 26
#define IN2 27
#define IN3 14
#define IN4 12
int ecoScore = 100;
char cmd = 'S';
unsigned long lastSoundTime = 0;
19
unsigned long lastGasTime = 0;
unsigned long lastSpeedTime = 0;
String reason = "Smooth";
//Penalty system int
penaltyCount = 0; bool
inPenalty = false; unsigned
long penaltyStart = 0; int
penaltyTime = 0;
// Virtualspeed int virtualSpeed =
0; unsigned long lastSpeedUpdate
= 0;
// Ultrasonic long getDistance() {
digitalWrite(TRIG, LOW);
delayMicroseconds(2);
digitalWrite(TRIG, HIGH);
delayMicroseconds(10);
digitalWrite(TRIG, LOW); long
duration = pulseIn(ECHO, HIGH);
return duration * 0.034 / 2;
}
20
void setup() {
Serial.begin(115200);
SerialBT.begin("EcoCar");
pinMode(SOUND, INPUT);
pinMode(TRIG, OUTPUT);
pinMode(ECHO, INPUT);
pinMode(IN1, OUTPUT);
pinMode(IN2, OUTPUT);
pinMode(IN3, OUTPUT);
pinMode(IN4, OUTPUT);
Wire.begin(21,22);
mpu.initialize();
lcd.init();
lcd.backlight();
Serial.println("Eco Car Ready (Virtual Speed)");
}
void loop() {
// PENALTY SYSTEM
21
if (ecoScore < 30 && !inPenalty) {
penaltyCount++;
inPenalty = true;
penaltyStart = millis();
if (penaltyCount == 1) penaltyTime = 30000;
else penaltyTime = 60000;
Serial.println(" PENALTYACTIVATED!");
}
if (inPenalty) {
// Stop motors
digitalWrite(IN1, LOW);
digitalWrite(IN2, LOW);
digitalWrite(IN3, LOW);
digitalWrite(IN4, LOW);
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Penalty Mode");
lcd.setCursor(0,1);
lcd.print("Wait:");
lcd.print((penaltyTime - (millis() - penaltyStart)) / 1000);
22
if (millis() - penaltyStart >= penaltyTime) {
inPenalty = false; ecoScore = 100;
virtualSpeed = 0;
}
delay(200);
return;
}
// Bluetooth
if (SerialBT.available()) {
cmd = SerialBT.read();
}
// Virtual Speed Logic
bool isMoving = (cmd == 'F' || cmd == 'B' || cmd == 'L' || cmd == 'R');
if (isMoving) {
if (millis() - lastSpeedUpdate > 1000) {
virtualSpeed += 20;
lastSpeedUpdate = millis();
}
} else {
virtualSpeed = 0;
}
if (virtualSpeed > 100) virtualSpeed = 100;
// Sensor readings
23
int gas = analogRead(MQ135); int
sound=digitalRead(SOUND);
long distance = getDistance();
int16_t ax, ay, az;
mpu.getAcceleration(&ax, &ay, &az);
bool issue = false;
reason = "Smooth";
// ECO LOGIC
if (gas > 2500 && millis() - lastGasTime > 5000) {
ecoScore -= 10; reason = "Pollution!";
lastGasTime = millis();
issue = true;
}
if (sound == HIGH && millis() - lastSoundTime > 3000)
{ ecoScore -= 5;
reason = "Noise!";
lastSoundTime = millis();
issue = true;
}
if(distance < 10) {
ecoScore -= 10;
24
reason = "Obstacle!";
issue = true;
}
if (abs(ax) > 15000 || abs(ay) > 15000)
{ ecoScore -= 5; reason =
"Rough!"; issue = true;
}
if (virtualSpeed > 60 && millis() - lastSpeedTime > 3000)
{ ecoScore -= 10; reason = "Speed!";
lastSpeedTime = millis();
issue = true;
}
// Reward if (!issue &&
ecoScore < 100) {
ecoScore += 1;
}
ecoScore = constrain(ecoScore, 0, 100);
// MOTOR CONTROL
switch(cmd) {
25
case'F':
digitalWrite(IN1, HIGH);
digitalWrite(IN2, LOW);
digitalWrite(IN3, HIGH);
digitalWrite(IN4, LOW);
break;
case 'B':
digitalWrite(IN1, LOW);
digitalWrite(IN2, HIGH);
digitalWrite(IN3, LOW);
digitalWrite(IN4, HIGH);
break;
case 'L':
digitalWrite(IN1, LOW);
digitalWrite(IN2, HIGH);
digitalWrite(IN3, HIGH);
digitalWrite(IN4, LOW);
break;
case 'R':
digitalWrite(IN1, HIGH);
digitalWrite(IN2, LOW);
digitalWrite(IN3, LOW);
26
digitalWrite(IN4, HIGH);
break;
case 'S':
default:
digitalWrite(IN1,
LOW);
digitalWrite(IN2, LOW);
digitalWrite(IN3, LOW);
digitalWrite(IN4, LOW);
break; }
// LCD DISPLAY
lcd.clear();
lcd.setCursor(0,0);
lcd.print("Score:");
lcd.print(ecoScore);
lcd.setCursor(0,1);
lcd.print(reason);
lcd.print(" ");
lcd.print(virtualSpeed);
delay(200);}