/*
  Disesuaikan untuk Flask Python + WebSocket
  Berdasarkan kode asli: Rui Santos & Sara Santos - Random Nerd Tutorials
  Perubahan: HTTPClient diganti ArduinoWebsockets
*/

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoWebsockets.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Arduino_JSON.h>

using namespace websockets;

// ── WiFi credentials ───────────────────────────────────────
const char* ssid     = "dewa24";   // ganti nama WiFi
const char* password = "siuuuuuu";   // ganti password WiFi

// ── Alamat WebSocket Flask ─────────────────────────────────
// Ganti x.x dengan IP laptop kamu (cek pakai ipconfig)
const char* wsServer = "ws://10.167.101.92:5000/ws-esp32";

// ── WebSocket client ───────────────────────────────────────
WebsocketsClient wsClient;
bool wsConnected = false;

// ── Timer ─────────────────────────────────────────────────
unsigned long lastGyro   = 0;
unsigned long lastAcc    = 0;
unsigned long lastTemp   = 0;
unsigned long lastSend   = 0;
unsigned long lastReconn = 0;

// ── Sensor ────────────────────────────────────────────────
Adafruit_MPU6050 mpu;
sensors_event_t a, g, temp;

float gyroX = 0, gyroY = 0, gyroZ = 0;
float accX, accY, accZ;
float temperature;

float gyroXoffset = 0, gyroYoffset = 0, gyroZoffset = 0;
float gyroXerror = 0.07, gyroYerror = 0.03, gyroZerror = 0.01;

// ── Kalibrasi ─────────────────────────────────────────────
void calibrateMPU() {
  Serial.println("Kalibrasi... Jangan gerakkan ESP32!");
  float sumX = 0, sumY = 0, sumZ = 0;
  int samples = 200;
  for (int i = 0; i < samples; i++) {
    mpu.getEvent(&a, &g, &temp);
    sumX += g.gyro.x;
    sumY += g.gyro.y;
    sumZ += g.gyro.z;
    delay(10);
  }
  gyroXoffset = sumX / samples;
  gyroYoffset = sumY / samples;
  gyroZoffset = sumZ / samples;
  Serial.println("Kalibrasi selesai!");
}

// ── Init sensor ───────────────────────────────────────────
void initMPU() {
  if (!mpu.begin()) {
    Serial.println("MPU6050 tidak ditemukan!");
    while (1) { delay(10); }
  }
  Serial.println("MPU6050 Found!");
  calibrateMPU();
}

// ── Init WiFi ─────────────────────────────────────────────
void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println("");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}

// ── Callback: terima pesan dari Flask (flag reset) ─────────
void onMessageCallback(WebsocketsMessage message) {
  String data = message.data();
  JSONVar obj = JSON.parse(data);

  if (JSON.typeof(obj) == "object") {
    if ((bool)obj["resetX"]) { gyroX = 0; Serial.println("Reset X"); }
    if ((bool)obj["resetY"]) { gyroY = 0; Serial.println("Reset Y"); }
    if ((bool)obj["resetZ"]) { gyroZ = 0; Serial.println("Reset Z"); }
  }
}

void onEventsCallback(WebsocketsEvent event, String data) {
  if (event == WebsocketsEvent::ConnectionOpened) {
    wsConnected = true;
    Serial.println("WebSocket terhubung ke Flask!");
  } else if (event == WebsocketsEvent::ConnectionClosed) {
    wsConnected = false;
    Serial.println("WebSocket terputus!");
  }
}

// ── Koneksi ke Flask WebSocket ─────────────────────────────
void connectToFlask() {
  Serial.println("Mencoba connect ke Flask WebSocket...");
  wsClient.onMessage(onMessageCallback);
  wsClient.onEvent(onEventsCallback);
  wsClient.connect(wsServer);
}

// ── Update sensor ─────────────────────────────────────────
void updateGyro() {
  mpu.getEvent(&a, &g, &temp);
  float gX = g.gyro.x - gyroXoffset;
  float gY = g.gyro.y - gyroYoffset;
  float gZ = g.gyro.z - gyroZoffset;
  if (abs(gX) > gyroXerror) gyroX += gX / 50.00;
  if (abs(gY) > gyroYerror) gyroY += gY / 70.00;
  if (abs(gZ) > gyroZerror) gyroZ += gZ / 90.00;
}

void updateAcc() {
  mpu.getEvent(&a, &g, &temp);
  accX = a.acceleration.x;
  accY = a.acceleration.y;
  accZ = a.acceleration.z;
}

void updateTemperature() {
  mpu.getEvent(&a, &g, &temp);
  temperature = temp.temperature;
}

// ── Kirim data ke Flask via WebSocket ─────────────────────
void sendToFlask() {
  if (!wsConnected) return;

  String payload = "{";
  payload += "\"gyroX\":\"" + String(gyroX) + "\",";
  payload += "\"gyroY\":\"" + String(gyroY) + "\",";
  payload += "\"gyroZ\":\"" + String(gyroZ) + "\",";
  payload += "\"accX\":\""  + String(accX)  + "\",";
  payload += "\"accY\":\""  + String(accY)  + "\",";
  payload += "\"accZ\":\""  + String(accZ)  + "\",";
  payload += "\"temperature\":\"" + String(temperature) + "\"";
  payload += "}";

  wsClient.send(payload);
}

// ── Setup ─────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  initWiFi();
  initMPU();
  connectToFlask();
}

// ── Loop ──────────────────────────────────────────────────
void loop() {
  // Proses pesan WebSocket masuk (flag reset dll)
  wsClient.poll();

  // Auto reconnect jika terputus
  if (!wsConnected && (millis() - lastReconn) > 3000) {
    Serial.println("Reconnecting...");
    connectToFlask();
    lastReconn = millis();
  }

  // Update sensor
  if ((millis() - lastGyro) > 10) {
    updateGyro();
    lastGyro = millis();
  }
  if ((millis() - lastAcc) > 200) {
    updateAcc();
    lastAcc = millis();
  }
  if ((millis() - lastTemp) > 1000) {
    updateTemperature();
    lastTemp = millis();
  }

  // Kirim data setiap 50ms (lebih cepat dari HTTP POST)
  if ((millis() - lastSend) > 50) {
    sendToFlask();
    lastSend = millis();
  }
}
