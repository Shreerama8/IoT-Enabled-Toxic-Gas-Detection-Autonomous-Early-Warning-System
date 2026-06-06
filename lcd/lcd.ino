#include "esp_camera.h"
#include <WiFi.h>
#include <ESPmDNS.h>

// ================= WIFI =================
const char* ssid = "************8";
const char* password = "***********";


// ================= CAMERA PINS (AI THINKER) =================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define FLASH_LED 4
// ================= WEB SERVER =================
#include <WebServer.h>
WebServer server(80);

// ================= HTML =================

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 CAM</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body {
      margin: 0;
      background: black;
      color: white;
      text-align: center;
      font-family: Arial;
    }

    h2 {
      margin: 10px;
    }

    button {
      padding: 12px 25px;
      font-size: 16px;
      margin: 5px;
      border: none;
      border-radius: 8px;
    }

    .start { background: green; }
    .stop { background: red; }

    img {
  width: 100%;
  height: auto;
  max-height: 85vh;
  object-fit: contain;
  display: block;
  margin: auto;
}


  </style>
</head>

<body>

  <h2>ESP32 CAM</h2>

<button class="start" onclick="start()">Start</button>
<button class="stop" onclick="stop()">Stop</button>

<br>

<button onclick="ledOn()">LED ON</button>
<button onclick="ledOff()">LED OFF</button>

  <img id="stream">

  <script>
    function start() {
      document.getElementById("stream").src = "/stream";
    }

    function stop() {
      document.getElementById("stream").src = "";
    }

    function ledOn() {
  fetch('/led_on');
}

function ledOff() {
  fetch('/led_off');
}
  </script>

</body>
</html>
)rawliteral";

// ================= STREAM =================
void handle_stream() {
  WiFiClient client = server.client();

  String response = "HTTP/1.1 200 OK\r\n";
  response += "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
  server.sendContent(response);

  while (client.connected()) {
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) continue;

    server.sendContent("--frame\r\n");
    server.sendContent("Content-Type: image/jpeg\r\n\r\n");
    server.sendContent((const char *)fb->buf, fb->len);
    server.sendContent("\r\n");

    esp_camera_fb_return(fb);
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // Camera config
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.frame_size = FRAMESIZE_UXGA;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
pinMode(FLASH_LED, OUTPUT);
digitalWrite(FLASH_LED, LOW); // OFF initially
  if(psramFound()){
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  // Init camera
  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera init failed");
    return;
  }

  // WiFi connect
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // mDNS start
  if (MDNS.begin("esp32cam")) {
    Serial.println("mDNS started!");
    Serial.println("Open: http://esp32cam.local");
  } else {
    Serial.println("mDNS failed!");
  }

  // Routes
  server.on("/", []() {
    server.send_P(200, "text/html", index_html);
  });

  server.on("/stream", HTTP_GET, handle_stream);

  server.begin();

server.on("/led_on", []() {
  digitalWrite(FLASH_LED, HIGH);
  server.send(200, "text/plain", "LED ON");
});

server.on("/led_off", []() {
  digitalWrite(FLASH_LED, LOW);
  server.send(200, "text/plain", "LED OFF");
});


}

// ================= LOOP =================
void loop() {
  server.handleClient();
}

