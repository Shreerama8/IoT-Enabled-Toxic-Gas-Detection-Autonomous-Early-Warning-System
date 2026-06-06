#include <WiFi.h>
#include <esp_now.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

//  JOYSTICK 
#define UP     32
#define DOWN   33
#define PRESS  27

//  MOTOR 
#define IN1 14
#define IN2 12
#define ENA 13

//  AQI LEDs 
#define LED_GOOD 17
#define LED_MOD  25
#define LED_BAD  26

//  BUZZER 
#define BUZZ 21

//  DATA 
typedef struct struct_message {
  float temp;
  float hum;
  float nh3;
  float h2s;
  float distance;
  char aqi[20];
} struct_message;

struct_message data;
bool newData = false;

//  MOTOR 
int speedValue = 150;
bool motorRunning = false;
String direction = "STOP";

//  ESP-NOW 
void OnDataRecv(const esp_now_recv_info *info, const uint8_t *incomingData, int len) {
  memcpy(&data, incomingData, sizeof(data));
  newData = true;
}

//  BUZZER 
void beepOn() {
  digitalWrite(BUZZ, HIGH);
}

void beepOff() {
  digitalWrite(BUZZ, LOW);
}

//  AQI 
void updateAQI() {
  String aqi = String(data.aqi);

  digitalWrite(LED_GOOD, LOW);
  digitalWrite(LED_MOD, LOW);
  digitalWrite(LED_BAD, LOW);

  if (aqi == "Good") {
    digitalWrite(LED_GOOD, HIGH);
  }
  else if (aqi == "Moderate") {
    digitalWrite(LED_MOD, HIGH);
  }
  else {
    digitalWrite(LED_BAD, HIGH);

    //  alert beep
    beepOn();
    delay(80);
    beepOff();
  }
}

//   DISPLAY  to print
void updateDisplay() {
  tft.fillScreen(TFT_BLACK);

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);

  tft.drawString("ENV MONITOR", 20, 10);

  tft.drawString("Temp: " + String(data.temp), 10, 40);
  tft.drawString("Hum : " + String(data.hum), 10, 60);

  tft.drawString("NH3 : " + String(data.nh3), 10, 80);
  tft.drawString("H2S : " + String(data.h2s), 10, 100);

  tft.drawString("Dist: " + String(data.distance), 10, 120);

  tft.drawString("AQI : " + String(data.aqi), 10, 140);

  tft.drawString("Dir : " + direction, 10, 170);
  tft.drawString("Spd : " + String(speedValue), 10, 200);
}


void setup() {
  Serial.begin(115200);

  // TFT
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // Joystick
  pinMode(UP, INPUT_PULLUP);
  pinMode(DOWN, INPUT_PULLUP);
  pinMode(PRESS, INPUT_PULLUP);

  // Motor
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  ledcAttach(ENA, 1000, 8);

  // LEDs
  pinMode(LED_GOOD, OUTPUT);
  pinMode(LED_MOD, OUTPUT);
  pinMode(LED_BAD, OUTPUT);

  // Buzzer
  pinMode(BUZZ, OUTPUT);

  // ESP-NOW
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP NOW FAIL");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("System Ready");
}


void loop() {

  bool joystickActive = false;


  if (digitalRead(UP) == LOW) {
    direction = "FORWARD";
    motorRunning = true;

    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

    speedValue += 5;
    if (speedValue > 255) speedValue = 255;

    joystickActive = true;
  }

  else if (digitalRead(DOWN) == LOW) {
    direction = "REVERSE";
    motorRunning = true;

    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);

    speedValue -= 5;
    if (speedValue < 0) speedValue = 0;

    joystickActive = true;
  }

  else if (digitalRead(PRESS) == LOW) {
    direction = "STOP";
    motorRunning = false;
    speedValue = 0;

    joystickActive = true;
  }

  //  BUZZER CONTROL 
  if (joystickActive) {
    beepOn();   
  } else {
    beepOff();  
  }

  //  MOTOR 
  if (motorRunning)
    ledcWrite(ENA, speedValue);
  else
    ledcWrite(ENA, 0);

  if (newData) {
    newData = false;

    updateAQI();
    updateDisplay();
  }

  delay(100);
}