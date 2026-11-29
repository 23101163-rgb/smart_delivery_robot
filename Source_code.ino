#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// =====================================================
// ESP32-CAM ACCESS POINT DETAILS
// =====================================================

const char* WIFI_SSID = "DeliveryBot";
const char* WIFI_PASSWORD = "12345678";

// Static IP for ESP8266
IPAddress local_IP(192, 168, 4, 2);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

// =====================================================
// MOTOR PINS
// =====================================================

#define PWM_A D1
#define PWM_B D2

#define DIR_A D3
#define DIR_B D4

// =====================================================
// ULTRASONIC
// =====================================================

#define TRIG_PIN D6
#define ECHO_PIN D7

// =====================================================
// BUZZER + LED
// =====================================================

#define WIFI_LED D0
#define BUZZER D5
#define LIGHT D8

// =====================================================
// WEB SERVER
// =====================================================

ESP8266WebServer server(80);

// =====================================================
// VARIABLES
// =====================================================

int SPEED = 800;

bool obstacleDetected = false;

unsigned long lastSensorCheck = 0;
unsigned long lastBeep = 0;

// Safety distance in cm
const int STOP_DISTANCE = 25;


// =====================================================
// MOTOR FUNCTIONS
// =====================================================

void stopMotors()
{
  analogWrite(PWM_A, 0);
  analogWrite(PWM_B, 0);

  digitalWrite(DIR_A, LOW);
  digitalWrite(DIR_B, LOW);
}


void forward()
{
  if (obstacleDetected)
  {
    stopMotors();
    return;
  }

  digitalWrite(DIR_A, HIGH);
  digitalWrite(DIR_B, HIGH);

  analogWrite(PWM_A, SPEED);
  analogWrite(PWM_B, SPEED);
}


void backward()
{
  digitalWrite(DIR_A, LOW);
  digitalWrite(DIR_B, LOW);

  analogWrite(PWM_A, SPEED);
  analogWrite(PWM_B, SPEED);
}


void left()
{
  if (obstacleDetected)
  {
    stopMotors();
    return;
  }

  digitalWrite(DIR_A, LOW);
  digitalWrite(DIR_B, HIGH);

  analogWrite(PWM_A, SPEED);
  analogWrite(PWM_B, SPEED);
}


void right()
{
  if (obstacleDetected)
  {
    stopMotors();
    return;
  }

  digitalWrite(DIR_A, HIGH);
  digitalWrite(DIR_B, LOW);

  analogWrite(PWM_A, SPEED);
  analogWrite(PWM_B, SPEED);
}


void forwardLeft()
{
  if (obstacleDetected)
  {
    stopMotors();
    return;
  }

  digitalWrite(DIR_A, HIGH);
  digitalWrite(DIR_B, HIGH);

  analogWrite(PWM_A, SPEED / 3);
  analogWrite(PWM_B, SPEED);
}


void forwardRight()
{
  if (obstacleDetected)
  {
    stopMotors();
    return;
  }

  digitalWrite(DIR_A, HIGH);
  digitalWrite(DIR_B, HIGH);

  analogWrite(PWM_A, SPEED);
  analogWrite(PWM_B, SPEED / 3);
}


void backwardLeft()
{
  digitalWrite(DIR_A, LOW);
  digitalWrite(DIR_B, LOW);

  analogWrite(PWM_A, SPEED / 3);
  analogWrite(PWM_B, SPEED);
}


void backwardRight()
{
  digitalWrite(DIR_A, LOW);
  digitalWrite(DIR_B, LOW);

  analogWrite(PWM_A, SPEED);
  analogWrite(PWM_B, SPEED / 3);
}


// =====================================================
// ULTRASONIC DISTANCE
// =====================================================

long getDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0)
    return 999;

  long distance = duration * 0.0343 / 2;

  return distance;
}


// =====================================================
// OBSTACLE CHECK
// =====================================================

void checkObstacle()
{
  long distance = getDistance();

  if (distance <= STOP_DISTANCE)
  {
    if (!obstacleDetected)
    {
      obstacleDetected = true;

      stopMotors();

      digitalWrite(BUZZER, HIGH);
    }
  }
  else
  {
    obstacleDetected = false;

    digitalWrite(BUZZER, LOW);
  }
}


// =====================================================
// COMMAND HANDLER
// =====================================================

void handleCommand()
{
  if (!server.hasArg("cmd"))
  {
    server.send(400, "text/plain", "NO COMMAND");
    return;
  }

  String cmd = server.arg("cmd");

  if (cmd == "F")
    forward();

  else if (cmd == "B")
    backward();

  else if (cmd == "L")
    left();

  else if (cmd == "R")
    right();

  else if (cmd == "G")
    forwardLeft();

  else if (cmd == "I")
    forwardRight();

  else if (cmd == "H")
    backwardLeft();

  else if (cmd == "J")
    backwardRight();

  else if (cmd == "S")
    stopMotors();

  else if (cmd == "W")
    digitalWrite(LIGHT, HIGH);

  else if (cmd == "w")
    digitalWrite(LIGHT, LOW);

  else if (cmd == "V")
  {
    digitalWrite(BUZZER, HIGH);
    delay(150);
    digitalWrite(BUZZER, LOW);
  }

  // Speed levels
  else if (cmd == "0")
    SPEED = 330;

  else if (cmd == "1")
    SPEED = 400;

  else if (cmd == "2")
    SPEED = 470;

  else if (cmd == "3")
    SPEED = 540;

  else if (cmd == "4")
    SPEED = 610;

  else if (cmd == "5")
    SPEED = 680;

  else if (cmd == "6")
    SPEED = 750;

  else if (cmd == "7")
    SPEED = 820;

  else if (cmd == "8")
    SPEED = 890;

  else if (cmd == "9")
    SPEED = 960;

  else if (cmd == "q")
    SPEED = 1023;

  server.send(200, "text/plain", "OK");
}


// =====================================================
// STATUS
// =====================================================

void handleStatus()
{
  long distance = getDistance();

  String json = "{";

  json += "\"distance\":";
  json += distance;

  json += ",\"obstacle\":";
  json += obstacleDetected ? "true" : "false";

  json += ",\"speed\":";
  json += SPEED;

  json += "}";

  server.send(200, "application/json", json);
}


// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  pinMode(PWM_A, OUTPUT);
  pinMode(PWM_B, OUTPUT);

  pinMode(DIR_A, OUTPUT);
  pinMode(DIR_B, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(WIFI_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(LIGHT, OUTPUT);

  stopMotors();

  digitalWrite(BUZZER, LOW);
  digitalWrite(LIGHT, LOW);

  // Static IP
  WiFi.config(local_IP, gateway, subnet);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to ESP32-CAM AP");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Connected!");

  Serial.print("ESP8266 IP: ");
  Serial.println(WiFi.localIP());

  digitalWrite(WIFI_LED, HIGH);

  server.on("/command", handleCommand);
  server.on("/status", handleStatus);

  server.begin();

  Serial.println("ESP8266 server started");
}


// =====================================================
// LOOP
// =====================================================

void loop()
{
  server.handleClient();

  if (millis() - lastSensorCheck >= 100)
  {
    lastSensorCheck = millis();

    checkObstacle();
  }
}
// Cam COde-------------------------------------------------------------------
// #include "esp_camera.h"
// #include <WiFi.h>
// #include <WebServer.h>
// #include <HTTPClient.h>

// // =====================================================
// // WIFI ACCESS POINT
// // =====================================================

// const char* AP_SSID = "DeliveryBot";
// const char* AP_PASSWORD = "12345678";

// // =====================================================
// // ESP8266 IP
// // =====================================================

// const char* ESP8266_IP = "192.168.4.2";

// // =====================================================
// // WEB SERVER
// // =====================================================

// WebServer server(80);

// // Camera stream server
// WiFiServer streamServer(81);

// // =====================================================
// // AI THINKER ESP32-CAM PIN CONFIG
// // =====================================================

// #define PWDN_GPIO_NUM     32
// #define RESET_GPIO_NUM    -1
// #define XCLK_GPIO_NUM      0
// #define SIOD_GPIO_NUM     26
// #define SIOC_GPIO_NUM     27

// #define Y9_GPIO_NUM       35
// #define Y8_GPIO_NUM       34
// #define Y7_GPIO_NUM       39
// #define Y6_GPIO_NUM       36
// #define Y5_GPIO_NUM       21
// #define Y4_GPIO_NUM       19
// #define Y3_GPIO_NUM       18
// #define Y2_GPIO_NUM        5

// #define VSYNC_GPIO_NUM    25
// #define HREF_GPIO_NUM     23
// #define PCLK_GPIO_NUM     22


// // =====================================================
// // CAMERA INIT
// // =====================================================

// void startCamera()
// {
//   camera_config_t config;

//   config.ledc_channel = LEDC_CHANNEL_0;
//   config.ledc_timer = LEDC_TIMER_0;

//   config.pin_d0 = Y2_GPIO_NUM;
//   config.pin_d1 = Y3_GPIO_NUM;
//   config.pin_d2 = Y4_GPIO_NUM;
//   config.pin_d3 = Y5_GPIO_NUM;
//   config.pin_d4 = Y6_GPIO_NUM;
//   config.pin_d5 = Y7_GPIO_NUM;
//   config.pin_d6 = Y8_GPIO_NUM;
//   config.pin_d7 = Y9_GPIO_NUM;

//   config.pin_xclk = XCLK_GPIO_NUM;
//   config.pin_pclk = PCLK_GPIO_NUM;

//   config.pin_vsync = VSYNC_GPIO_NUM;
//   config.pin_href = HREF_GPIO_NUM;

//   config.pin_sscb_sda = SIOD_GPIO_NUM;
//   config.pin_sscb_scl = SIOC_GPIO_NUM;

//   config.pin_pwdn = PWDN_GPIO_NUM;
//   config.pin_reset = RESET_GPIO_NUM;

//   config.xclk_freq_hz = 20000000;

//   config.pixel_format = PIXFORMAT_JPEG;

//   if (psramFound())
//   {
//     config.frame_size = FRAMESIZE_VGA;
//     config.jpeg_quality = 10;
//     config.fb_count = 2;
//   }
//   else
//   {
//     config.frame_size = FRAMESIZE_QVGA;
//     config.jpeg_quality = 12;
//     config.fb_count = 1;
//   }

//   esp_err_t err = esp_camera_init(&config);

//   if (err != ESP_OK)
//   {
//     Serial.printf("Camera init failed: 0x%x\n", err);
//     while (true)
//     {
//       delay(1000);
//     }
//   }

//   sensor_t *s = esp_camera_sensor_get();

//   s->set_framesize(s, FRAMESIZE_QVGA);

//   Serial.println("Camera initialized");
// }


// // =====================================================
// // SEND COMMAND TO ESP8266
// // =====================================================

// void sendCommand(String command)
// {
//   HTTPClient http;

//   String url = "http://" + String(ESP8266_IP) +
//                "/command?cmd=" + command;

//   http.begin(url);

//   int httpCode = http.GET();

//   Serial.print("Command: ");
//   Serial.print(command);

//   Serial.print(" HTTP: ");
//   Serial.println(httpCode);

//   http.end();
// }


// // =====================================================
// // WEB UI
// // =====================================================

// const char MAIN_PAGE[] PROGMEM = R"rawliteral(

// <!DOCTYPE html>

// <html>

// <head>

// <meta name="viewport"
//       content="width=device-width,
//       initial-scale=1.0,
//       maximum-scale=1.0,
//       user-scalable=no">

// <title>Smart Delivery Bot</title>

// <style>

// body {
//     margin: 0;
//     background: #101318;
//     color: white;
//     font-family: Arial;
//     text-align: center;
// }

// .header {
//     background: #1b2029;
//     padding: 15px;
//     font-size: 22px;
//     font-weight: bold;
// }

// .camera {
//     width: 100%;
//     max-width: 640px;
//     margin: auto;
//     background: black;
// }

// .camera img {
//     width: 100%;
//     display: block;
// }

// .status {
//     padding: 10px;
//     background: #191e26;
// }

// #obstacle {
//     color: #00ff66;
//     font-weight: bold;
// }

// .controls {
//     max-width: 420px;
//     margin: 15px auto;
// }

// button {
//     width: 90px;
//     height: 70px;

//     margin: 5px;

//     border: none;
//     border-radius: 15px;

//     background: #29313d;
//     color: white;

//     font-size: 25px;
//     font-weight: bold;

//     touch-action: manipulation;
// }

// button:active {
//     background: #00aaff;
// }

// .stop {
//     background: #d92d2d;
// }

// .light {
//     background: #d89b00;
// }

// .speed {
//     margin: 15px;
// }

// .speed button {
//     width: 55px;
//     height: 45px;
//     font-size: 16px;
// }

// </style>

// </head>

// <body>

// <div class="header">
// 🚚 SMART DELIVERY BOT
// </div>

// <div class="camera">

// <img src="http://192.168.4.1:81/stream">

// </div>

// <div class="status">

// Distance:
// <span id="distance">---</span> cm

// <br>

// Status:
// <span id="obstacle">Checking...</span>

// </div>


// <div class="controls">

// <div>

// <button
// ontouchstart="cmd('G')"
// ontouchend="cmd('S')"
// onmousedown="cmd('G')"
// onmouseup="cmd('S')">
// ↖
// </button>

// <button
// ontouchstart="cmd('F')"
// ontouchend="cmd('S')"
// onmousedown="cmd('F')"
// onmouseup="cmd('S')">
// ⬆
// </button>

// <button
// ontouchstart="cmd('I')"
// ontouchend="cmd('S')"
// onmousedown="cmd('I')"
// onmouseup="cmd('S')">
// ↗
// </button>

// </div>


// <div>

// <button
// ontouchstart="cmd('L')"
// ontouchend="cmd('S')"
// onmousedown="cmd('L')"
// onmouseup="cmd('S')">
// ⬅
// </button>

// <button class="stop"
// onclick="cmd('S')">
// STOP
// </button>

// <button
// ontouchstart="cmd('R')"
// ontouchend="cmd('S')"
// onmousedown="cmd('R')"
// onmouseup="cmd('S')">
// ➡
// </button>

// </div>


// <div>

// <button
// ontouchstart="cmd('H')"
// ontouchend="cmd('S')"
// onmousedown="cmd('H')"
// onmouseup="cmd('S')">
// ↙
// </button>

// <button
// ontouchstart="cmd('B')"
// ontouchend="cmd('S')"
// onmousedown="cmd('B')"
// onmouseup="cmd('S')">
// ⬇
// </button>

// <button
// ontouchstart="cmd('J')"
// ontouchend="cmd('S')"
// onmousedown="cmd('J')"
// onmouseup="cmd('S')">
// ↘
// </button>

// </div>

// </div>


// <div>

// <button class="light"
// onclick="cmd('W')">
// 💡 ON
// </button>

// <button
// onclick="cmd('w')">
// 💡 OFF
// </button>

// <button
// onclick="cmd('V')">
// 🔔 BEEP
// </button>

// </div>


// <div class="speed">

// Speed

// <br>

// <button onclick="cmd('3')">30%</button>
// <button onclick="cmd('5')">50%</button>
// <button onclick="cmd('7')">70%</button>
// <button onclick="cmd('9')">90%</button>
// <button onclick="cmd('q')">MAX</button>

// </div>


// <script>

// function cmd(c)
// {
//     fetch("/cmd?c=" + c)
//     .catch(() => {});
// }


// function updateStatus()
// {
//     fetch("/status")
//     .then(response => response.json())
//     .then(data => {

//         document.getElementById("distance").innerHTML =
//             data.distance;

//         if (data.obstacle)
//         {
//             document.getElementById("obstacle").innerHTML =
//                 "⚠️ OBSTACLE - STOPPED";

//             document.getElementById("obstacle").style.color =
//                 "red";
//         }
//         else
//         {
//             document.getElementById("obstacle").innerHTML =
//                 "CLEAR";

//             document.getElementById("obstacle").style.color =
//                 "#00ff66";
//         }

//     })
//     .catch(() => {});
// }


// setInterval(updateStatus, 300);

// updateStatus();


// // Extra safety:
// // release key -> STOP

// document.addEventListener("mouseup", function()
// {
//     cmd("S");
// });

// document.addEventListener("touchend", function()
// {
//     cmd("S");
// });

// </script>

// </body>

// </html>

// )rawliteral";


// // =====================================================
// // MAIN PAGE
// // =====================================================

// void handleRoot()
// {
//   server.send_P(
//     200,
//     "text/html",
//     MAIN_PAGE
//   );
// }


// // =====================================================
// // CONTROL COMMAND
// // =====================================================

// void handleCommand()
// {
//   if (!server.hasArg("c"))
//   {
//     server.send(400, "text/plain", "NO COMMAND");
//     return;
//   }

//   String command = server.arg("c");

//   sendCommand(command);

//   server.send(200, "text/plain", "OK");
// }


// // =====================================================
// // STATUS FROM ESP8266
// // =====================================================

// void handleStatus()
// {
//   HTTPClient http;

//   String url =
//     "http://" +
//     String(ESP8266_IP) +
//     "/status";

//   http.begin(url);

//   int code = http.GET();

//   if (code == 200)
//   {
//     String response = http.getString();

//     server.send(
//       200,
//       "application/json",
//       response
//     );
//   }
//   else
//   {
//     server.send(
//       500,
//       "application/json",
//       "{\"error\":true}"
//     );
//   }

//   http.end();
// }


// // =====================================================
// // CAMERA STREAM
// // =====================================================

// void handleStream()
// {
//   WiFiClient client = streamServer.available();

//   if (!client)
//     return;

//   client.println(
//     "HTTP/1.1 200 OK"
//   );

//   client.println(
//     "Content-Type: multipart/x-mixed-replace; boundary=frame"
//   );

//   client.println();

//   while (client.connected())
//   {
//     camera_fb_t *fb =
//       esp_camera_fb_get();

//     if (!fb)
//       continue;

//     client.printf(
//       "--frame\r\n"
//       "Content-Type: image/jpeg\r\n"
//       "Content-Length: %u\r\n\r\n",
//       fb->len
//     );

//     client.write(
//       fb->buf,
//       fb->len
//     );

//     client.println();

//     esp_camera_fb_return(fb);

//     delay(30);
//   }

//   client.stop();
// }


// // =====================================================
// // SETUP
// // =====================================================

// void setup()
// {
//   Serial.begin(115200);

//   delay(1000);

//   // Camera
//   startCamera();


//   // ===================================================
//   // START ACCESS POINT
//   // ===================================================

//   WiFi.mode(WIFI_AP);

//   WiFi.softAP(
//     AP_SSID,
//     AP_PASSWORD
//   );

//   IPAddress apIP =
//     WiFi.softAPIP();

//   Serial.println();

//   Serial.println(
//     "================================"
//   );

//   Serial.println(
//     "SMART DELIVERY BOT"
//   );

//   Serial.print(
//     "AP IP: "
//   );

//   Serial.println(apIP);

//   Serial.println(
//     "SSID: DeliveryBot"
//   );

//   Serial.println(
//     "Password: 12345678"
//   );

//   Serial.println(
//     "================================"
//   );


//   // ===================================================
//   // WEB ROUTES
//   // ===================================================

//   server.on(
//     "/",
//     handleRoot
//   );

//   server.on(
//     "/cmd",
//     handleCommand
//   );

//   server.on(
//     "/status",
//     handleStatus
//   );

//   server.begin();

//   streamServer.begin();

//   Serial.println(
//     "Web server started"
//   );

//   Serial.println(
//     "Camera stream started"
//   );
// }


// // =====================================================
// // LOOP
// // =====================================================

// void loop()
// {
//   server.handleClient();

//   handleStream();
// }

