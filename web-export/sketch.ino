// Smart Office — firmware ESP32 (Arduino) cho Phòng Studio: 4 thiết bị + cảm biến DHT22 + màn OLED.
// BẢN WOKWI WEB: chuyển từ firmware PlatformIO, giữ nguyên logic. Chạy trên Wokwi (mô phỏng) hoặc ESP32 thật.
// Wokwi Public Gateway không tới được MQTT broker trong mạng LAN: ở bản web này MQTT sẽ báo kết nối thất bại (OLED MQTT 0/5), không giả lập thành công. Hợp đồng MQTT: SmartOffice-Mobile/IOT_MQTT_CONTRACT.md (CHƯA được Đức Tài/Lê Nho Tuấn chốt).
//   nhận  office/devices/<CODE>/control      {"status","desiredState","commandId","issuedAt", "temperature"(AC) | "speed"(FAN)}
//   gửi   office/devices/<CODE>/state        {"state","commandId","online","timestamp", "temperature"(AC) | "speed"(FAN)}  — SAU khi đã điều khiển GPIO
//   gửi   office/devices/<CODE>/availability "online" | Last Will "offline" (retained) — mỗi thiết bị một kết nối MQTT riêng
//   gửi   office/devices/SENSOR-WOKWI-01/telemetry {"temperature","humidity","timestamp"} mỗi 5 giây
// Trạng thái báo về là mức ĐỌC LẠI từ chân GPIO/PWM, không phải giá trị mong muốn. GPIO đổi trong Wokwi KHÔNG chứng minh thiết bị vật lý hoạt động.
// Nhiệt độ cài đặt của điều hòa chỉ là giá trị firmware lưu (hiện trên OLED); KHÔNG phải nhiệt độ phòng (DHT22 đo riêng).
#include <Arduino.h>
#include <WiFi.h>
#include <MQTT.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include "driver/gpio.h"
#include "config.h"

#define TOPIC_PREFIX "office"
#define DHT_PIN 4          // DHT22 (DATA)
#define OLED_SDA 21        // I2C OLED SSD1306 0x3C
#define OLED_SCL 22
#define TELEMETRY_MS 5000UL
#define HEARTBEAT_MS 30000UL
#define MAX_PAYLOAD 512
#define FAN_PWM_FREQ 5000
#define FAN_PWM_BITS 8

// Arduino-ESP32 core 3.x dung LEDC theo chan (pin), core 2.x theo kenh. Wokwi Web co the dung core khac PlatformIO.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
#define PWM_ATTACH(pin) ledcAttach(pin, FAN_PWM_FREQ, FAN_PWM_BITS)
#define PWM_WRITE(pin, duty) ledcWrite(pin, duty)
#define PWM_READ(pin) ledcRead(pin)
#else
#define PWM_CHANNEL 0
#define PWM_ATTACH(pin) do { ledcSetup(PWM_CHANNEL, FAN_PWM_FREQ, FAN_PWM_BITS); ledcAttachPin(pin, PWM_CHANNEL); } while (0)
#define PWM_WRITE(pin, duty) ledcWrite(PWM_CHANNEL, duty)
#define PWM_READ(pin) ledcRead(PWM_CHANNEL)
#endif

enum Kind { LIGHT, AC, FAN, PROJECTOR, SENSOR };
static const char* SPEEDS[] = { "LOW", "MEDIUM", "HIGH" };
static const uint8_t SPEED_DUTY[] = { 70, 150, 255 };   // độ sáng LED xanh lá = mức quạt (PWM 8 bit)

struct Device {
  const char* code; Kind kind; int pin; const char* label;
  int temperature = 26;     // AC: nhiệt độ cài đặt
  int speed = 0;            // FAN: 0=LOW 1=MEDIUM 2=HIGH
  WiFiClient net; MQTTClient* mqtt = nullptr;
  String tControl, tState, tAvail;
  String recent[6]; uint8_t recentNext = 0;
  unsigned long lastTry = 0, lastBeat = 0;
  bool pending = false; String pId; bool pOn = false; int pTemp = -1; int pSpeed = -1;
};

static Device devices[] = {
  { "LIGHT-WOKWI-01", LIGHT, 23, "DEN" },
  { "AC-WOKWI-01", AC, 26, "DIEU HOA" },
  { "FAN-WOKWI-01", FAN, 27, "QUAT" },
  { "PROJECTOR-WOKWI-01", PROJECTOR, 25, "MAY CHIEU" },
  { "SENSOR-WOKWI-01", SENSOR, -1, "CAM BIEN" },
};
static const int N = sizeof(devices) / sizeof(devices[0]);
static Device& sensor = devices[4];

DHT dht(DHT_PIN, DHT22);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static bool oledOk = false, faultStuck = false, oledDirty = true;
static float lastT = NAN, lastH = NAN;
static unsigned long lastTelemetry = 0, lastOled = 0;

// ───────── GPIO ─────────
static bool isOn(const Device& d) {
  if (d.kind == SENSOR) return false;
  if (d.kind == FAN) return PWM_READ(d.pin) > 0;
  return gpio_get_level((gpio_num_t)d.pin) == 1;   // đọc lại mức thật của chân
}
static int fanSpeedFromDuty(const Device& d) {      // suy mức tốc độ từ PWM đang xuất
  uint32_t duty = PWM_READ(d.pin);
  for (int i = 0; i < 3; i++) if (duty == SPEED_DUTY[i]) return i;
  return d.speed;
}
static void applyOutput(Device& d, bool on) {
  if (faultStuck) { Serial.printf("[FAULT] %s: GPIO 'ket' (kiem thu), khong ghi chan\r\n", d.code); return; }
  if (d.kind == FAN) PWM_WRITE(d.pin, on ? SPEED_DUTY[d.speed] : 0);
  else digitalWrite(d.pin, on ? HIGH : LOW);
}

// ───────── MQTT ─────────
static String isoNow() {
  struct tm t;
  if (!getLocalTime(&t, 0)) return "";
  char buf[25]; strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &t); return String(buf);
}
static Device* findByControlTopic(const String& topic) {
  for (int i = 0; i < N; i++) if (devices[i].kind != SENSOR && devices[i].tControl == topic) return &devices[i];
  return nullptr;
}
static void publishState(Device& d, const String& commandId) {
  if (!d.mqtt || !d.mqtt->connected()) return;
  JsonDocument doc;
  doc["state"] = isOn(d) ? "ON" : "OFF";
  if (d.kind == AC) doc["temperature"] = d.temperature;
  if (d.kind == FAN) doc["speed"] = SPEEDS[fanSpeedFromDuty(d)];
  if (commandId.length()) doc["commandId"] = commandId;
  doc["online"] = true;
  String ts = isoNow(); if (ts.length()) doc["timestamp"] = ts;
  String out; serializeJson(doc, out);
  bool ok = d.mqtt->publish(d.tState, out, false, 1);
  Serial.printf("[MQTT] -> %s %s %s\r\n", d.tState.c_str(), out.c_str(), ok ? "(da gui)" : "(LOI gui)");
}

// Callback chỉ kiểm tra và xếp lệnh; loop() mới thực thi rồi xác nhận (thư viện không cho publish trong callback).
static void onMessage(String& topic, String& payload) {
  Device* d = findByControlTopic(topic);
  if (!d) { Serial.printf("[MQTT] bo qua chu de khong thuoc bo mach: %s\r\n", topic.c_str()); return; }
  if (payload.length() > MAX_PAYLOAD) { Serial.printf("[CMD] %s bo qua: payload qua dai\r\n", d->code); return; }
  JsonDocument doc;
  if (deserializeJson(doc, payload)) { Serial.printf("[CMD] %s bo qua: JSON khong hop le\r\n", d->code); return; }
  String status = doc["status"] | "", desired = doc["desiredState"] | "";
  status.toUpperCase(); desired.toUpperCase();
  String want = desired.length() ? desired : status;
  if (want != "ON" && want != "OFF") { Serial.printf("[CMD] %s bo qua: trang thai khong hop le\r\n", d->code); return; }
  if (desired.length() && status.length() && desired != status) { Serial.printf("[CMD] %s bo qua: status/desiredState mau thuan\r\n", d->code); return; }
  String id = doc["commandId"] | "";
  if (id.length() > 64) { Serial.printf("[CMD] %s bo qua: commandId qua dai\r\n", d->code); return; }
  int temp = -1, speed = -1;
  if (!doc["temperature"].isNull()) {
    if (d->kind != AC || !doc["temperature"].is<int>()) { Serial.printf("[CMD] %s bo qua: temperature khong hop le cho thiet bi nay\r\n", d->code); return; }
    temp = doc["temperature"].as<int>();
    if (temp < 16 || temp > 30) { Serial.printf("[CMD] %s bo qua: nhiet do %d ngoai 16-30\r\n", d->code, temp); return; }
  }
  if (!doc["speed"].isNull()) {
    String sp = doc["speed"] | ""; sp.toUpperCase();
    for (int i = 0; i < 3; i++) if (sp == SPEEDS[i]) speed = i;
    if (d->kind != FAN || speed < 0) { Serial.printf("[CMD] %s bo qua: speed khong hop le cho thiet bi nay\r\n", d->code); return; }
  }
  d->pending = true; d->pId = id; d->pOn = (want == "ON"); d->pTemp = temp; d->pSpeed = speed;
  Serial.printf("[CMD] %s nhan lenh %s%s%s commandId=%s\r\n", d->code, want.c_str(), temp >= 0 ? (" " + String(temp) + "C").c_str() : "", speed >= 0 ? (String(" ") + SPEEDS[speed]).c_str() : "", id.length() ? id.c_str() : "(khong co)");
}

static bool seen(Device& d, const String& id) { for (auto& x : d.recent) if (x == id) return true; return false; }

static void execute(Device& d) {
  if (!d.pending) return;
  d.pending = false;
  if (d.pId.length() && seen(d, d.pId)) {   // lệnh trùng (QoS 1 giao lại): không thực hiện lại, xác nhận lại trạng thái thật
    Serial.printf("[CMD] %s lenh trung %s: khong doi GPIO\r\n", d.code, d.pId.c_str());
    publishState(d, d.pId); return;
  }
  if (d.pTemp >= 0) d.temperature = d.pTemp;
  if (d.pSpeed >= 0) d.speed = d.pSpeed;
  applyOutput(d, d.pOn);
  delay(10);
  bool actual = isOn(d);
  Serial.printf("[GPIO] %s GPIO%d -> %s%s\r\n", d.code, d.pin, actual ? "BAT" : "TAT", actual != d.pOn ? " (KHAC lenh!)" : "");
  if (d.pId.length()) { d.recent[d.recentNext] = d.pId; d.recentNext = (d.recentNext + 1) % 6; }
  oledDirty = true;
  publishState(d, d.pId);
}

static void ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("[WIFI] ket noi %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) { delay(250); Serial.print("."); }
  Serial.println(WiFi.status() == WL_CONNECTED ? " OK " + WiFi.localIP().toString() : " that bai, se thu lai");
  if (WiFi.status() == WL_CONNECTED) configTime(0, 0, "pool.ntp.org");
  oledDirty = true;
}

static void ensureMqtt(Device& d) {
  if (d.mqtt->connected() || millis() - d.lastTry < 3000) return;
  d.lastTry = millis();
  String clientId = String("esp32-") + d.code;
  d.mqtt->setWill(d.tAvail.c_str(), "offline", true, 1);
  if (!d.mqtt->connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD)) {
    Serial.printf("[MQTT] %s ket noi that bai (loi=%d, ma=%d)\r\n", d.code, d.mqtt->lastError(), d.mqtt->returnCode());
    oledDirty = true; return;
  }
  Serial.printf("[MQTT] %s da ket noi\r\n", d.code);
  if (d.kind != SENSOR) d.mqtt->subscribe(d.tControl, 1);
  d.mqtt->publish(d.tAvail, "online", true, 1);
  if (d.kind != SENSOR) publishState(d, String());   // đồng bộ reported_state với chân thật khi (kết nối lại)
  d.lastBeat = millis();
  oledDirty = true;
}

static void readAndPublishSensor() {
  float h = dht.readHumidity(), t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { Serial.println("[DHT22] doc loi: khong gui so lieu"); lastT = lastH = NAN; oledDirty = true; return; }
  lastT = t; lastH = h; oledDirty = true;
  if (!sensor.mqtt->connected()) return;
  JsonDocument doc;
  doc["temperature"] = round(t * 10) / 10.0;
  doc["humidity"] = round(h * 10) / 10.0;
  String ts = isoNow(); if (ts.length()) doc["timestamp"] = ts;
  String out; serializeJson(doc, out);
  String topic = String(TOPIC_PREFIX) + "/devices/" + sensor.code + "/telemetry";
  bool ok = sensor.mqtt->publish(topic, out, false, 1);
  Serial.printf("[DHT22] -> %s %s %s\r\n", topic.c_str(), out.c_str(), ok ? "(da gui)" : "(LOI gui)");
}

static void drawOled() {
  if (!oledOk || !oledDirty || millis() - lastOled < 200) return;
  oledDirty = false; lastOled = millis();
  int connected = 0; for (int i = 0; i < N; i++) if (devices[i].mqtt->connected()) connected++;
  oled.clearDisplay(); oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE); oled.setCursor(0, 0);
  oled.printf("PHONG STUDIO  MQTT %d/%d\n", connected, N);
  oled.drawFastHLine(0, 9, 128, SSD1306_WHITE); oled.setCursor(0, 12);
  for (int i = 0; i < 4; i++) {
    Device& d = devices[i]; bool on = isOn(d);
    oled.printf("%-9s %s", d.label, on ? "BAT" : "TAT");
    if (d.kind == AC) oled.printf(" %dC", d.temperature);
    if (d.kind == FAN) oled.printf(" %s", d.speed == 0 ? "THAP" : d.speed == 1 ? "TB" : "CAO");
    oled.print("\n");
  }
  oled.drawFastHLine(0, 50, 128, SSD1306_WHITE); oled.setCursor(0, 54);
  if (isnan(lastT)) oled.print("PHONG: --.-C  --%");
  else oled.printf("PHONG: %.1fC  %.0f%%", lastT, lastH);
  oled.display();
}

static void serialCommands() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'f') { faultStuck = !faultStuck; Serial.printf("[FAULT] gia lap GPIO ket: %s (CHI DE KIEM THU)\r\n", faultStuck ? "BAT" : "TAT"); }
    if (ch == 'd') { Serial.println("[TEST] ngat moi ket noi MQTT de thu ket noi lai"); for (int i = 0; i < N; i++) devices[i].mqtt->disconnect(); oledDirty = true; }
    if (ch == 's') for (int i = 0; i < N; i++) Serial.printf("[STATUS] %s mqtt=%d on=%d\r\n", devices[i].code, devices[i].mqtt->connected(), isOn(devices[i]));
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== Smart Office ESP32 | Phong Studio: den, dieu hoa, quat, may chieu, DHT22 ===");
  Serial.println("Phim tat Serial: s=trang thai, d=ngat MQTT (thu ket noi lai), f=gia lap GPIO ket (kiem thu)");
  for (int i = 0; i < N; i++) {
    Device& d = devices[i];
    String base = String(TOPIC_PREFIX) + "/devices/" + d.code;
    d.tControl = base + "/control"; d.tState = base + "/state"; d.tAvail = base + "/availability";
    if (d.kind == FAN) { PWM_ATTACH(d.pin); PWM_WRITE(d.pin, 0); }
    else if (d.kind != SENSOR) {
      pinMode(d.pin, OUTPUT);
      gpio_set_direction((gpio_num_t)d.pin, GPIO_MODE_INPUT_OUTPUT);   // cho phép đọc lại mức chân đang xuất
      digitalWrite(d.pin, LOW);
    }
    d.mqtt = new MQTTClient(1024);
    d.mqtt->begin(MQTT_HOST, MQTT_PORT, d.net);
    // 60 s: Wokwi có lúc chạy chậm hơn thời gian thực (~30% khi máy tải nặng); keepalive 15 s làm broker ngắt
    // "exceeded timeout" và thiết bị chập chờn offline. Ngắt đột ngột (Wokwi dừng) vẫn báo offline ngay nhờ Last Will.
    d.mqtt->setKeepAlive(60);
    d.mqtt->setCleanSession(true);
    d.mqtt->onMessage(onMessage);
  }
  dht.begin();
  Wire.begin(OLED_SDA, OLED_SCL);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!oledOk) Serial.println("[OLED] khong tim thay man hinh (bo qua)");
  ensureWifi();
}

void loop() {
  ensureWifi();
  for (int i = 0; i < N; i++) {
    Device& d = devices[i];
    ensureMqtt(d);
    d.mqtt->loop();
    execute(d);
    if (d.mqtt->connected() && millis() - d.lastBeat > HEARTBEAT_MS) { d.mqtt->publish(d.tAvail, "online", true, 1); d.lastBeat = millis(); }
  }
  if (millis() - lastTelemetry > TELEMETRY_MS) { lastTelemetry = millis(); readAndPublishSensor(); }
  serialCommands();
  drawOled();
  delay(5);
}
