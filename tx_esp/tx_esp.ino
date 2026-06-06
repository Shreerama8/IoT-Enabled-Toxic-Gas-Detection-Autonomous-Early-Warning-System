#include "DHT.h"

// ================= DHT =================
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ================= MQ135 =================
#define MQ135_PIN 34
#define RL135 10.0
float RO135 = 76.63;

// ================= MQ136 =================
#define MQ136_PIN 35
#define RL136 10.0
#define A136 26.572
#define B136 -1.497
float RO136 = 20.0;   // replace after calibration

// ================= MQ137 =================
#define MQ137_PIN 32
#define RL137 47.0
#define A137 102.2
#define B137 -2.473
float RO137 = 18.0;   // replace after calibration

// ================= Ultrasonic =================
const int trigPin = 5;
const int echoPin = 18;
#define SOUND_SPEED 0.034

// ================= COMMON ADC AVG =================
int readADC_Avg(int pin) {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return sum / 16;
}

// ================= DHT FUNCTION =================
void readDHT() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("DHT Error!");
    return;
  }

  Serial.print("Humidity: ");
  Serial.print(h);
  Serial.print("%  Temp: ");
  Serial.print(t);
  Serial.println(" °C");
}

// ================= MQ135 (AQI) =================
String getAQI(float ratio) {
  if (ratio > 3.0) return "Good";
  else if (ratio > 2.0) return "Moderate";
  else if (ratio > 1.5) return "Unhealthy(SG)";
  else if (ratio > 1.0) return "Unhealthy";
  else if (ratio > 0.5) return "Very Unhealthy";
  else return "Hazardous";
}

void readMQ135() {
  int adc = readADC_Avg(MQ135_PIN);
  float voltage = adc * (3.3 / 4095.0);

  if (voltage < 0.01) return;

  float Rs = ((3.3 - voltage) / voltage) * RL135;
  float ratio = Rs / RO135;

  Serial.print("MQ135 AQI: ");
  Serial.println(getAQI(ratio));
}

// ================= MQ136 (H2S) =================
void readMQ136() {
  int adc = readADC_Avg(MQ136_PIN);
  float voltage = adc * (3.3 / 4095.0);

  if (voltage < 0.01) return;

  float Rs = ((3.3 - voltage) / voltage) * RL136;
  float ppm = A136 * pow((Rs / RO136), B136);

  Serial.print("MQ136 H2S: ");
  Serial.print(ppm);
  Serial.println(" ppm");
}

// ================= MQ137 (NH3) =================
void readMQ137() {
  int adc = readADC_Avg(MQ137_PIN);
  float voltage = adc * (3.3 / 4095.0);

  if (voltage < 0.01) return;

  float Rs = ((3.3 - voltage) / voltage) * RL137;
  float ppm = A137 * pow((Rs / RO137), B137);

  Serial.print("MQ137 NH3: ");
  Serial.print(ppm);
  Serial.println(" ppm");
}

// ================= ULTRASONIC =================
void readUltrasonic() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH);

  float distance = duration * SOUND_SPEED / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  dht.begin();

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  Serial.println("System Ready...");
}

// ================= LOOP =================
void loop() {

  readDHT();
  readMQ135();
  readMQ136();
  readMQ137();
  readUltrasonic();

  Serial.println("----------------------");

  delay(2000);
}
