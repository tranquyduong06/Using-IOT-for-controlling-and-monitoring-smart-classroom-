#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <SPI.h>
#include <MFRC522.h>
#include <DHT.h>
#include <time.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD 16x2
const char* ssid = "Bao";
const char* password = "12345689";
#define DHTPIN 15
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
#define RST_PIN   4
#define SS_PIN    5
#define RELAY_DEN      14
#define RELAY_QUAT     27
#define RELAY_DIEUHOA  26
#define RELAY_TV       25
#define MQ135_PIN      34
#define BTN_DEN     12
#define BTN_QUAT    13
#define BTN_DIEUHOA 32
#define BTN_TV      33
AsyncWebServer server(80);
MFRC522 mfrc522(SS_PIN, RST_PIN);
bool denState = false;
bool quatState = false;
bool dieuhoaState = false;
bool tvState = false;
bool lastBtnDen = HIGH;
bool lastBtnQuat = HIGH;
bool lastBtnDieuhoa = HIGH;
bool lastBtnTV = HIGH;
struct Attendance {
  String name;
  String id;
  String time;
  String status; // Vào / Ra
};
Attendance listArr[50];
int listCount = 0;
struct UIDEntry {
  String uid;
  String name;
  String id;
};
UIDEntry allowed[] = {
  {"0C 46 76 06", "Dang Quang Anh", "SV001"},
  {"6E E8 F8 05", "Le Van Bao", "SV002"},
  {"B7 13 65 03", "Tran Quy Duong", "SV003"}
};
const int allowedCount = sizeof(allowed) / sizeof(allowed[0]);
bool isInside[10];
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0"/>
  <title>NHOM 12</title>
  <style>
    body { font-family: Arial, sans-serif; background-color: #f9f9f9; margin: 0; padding: 20px; text-align: center; }
    h1 { color: #333; margin-bottom: 30px; }
    .device-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 20px; max-width: 600px; margin: 0 auto; }
    .device { background-color: #fff; border-radius: 16px; padding: 20px; box-shadow: 0 4px 12px rgba(0,0,0,0.1); transition: transform 0.2s ease; }
    .device:hover { transform: scale(1.02); }
    .device img { width: 70px; height: 70px; }
    .device h3 { margin: 12px 0; font-size: 18px; color: #444; }
    .switch { position: relative; display: inline-block; width: 52px; height: 28px; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #ccc; transition: .4s; border-radius: 28px; }
    .slider:before { position: absolute; content: ""; height: 22px; width: 22px; left: 3px; bottom: 3px; background-color: white; transition: .4s; border-radius: 50%; }
    input:checked + .slider { background-color: #4CAF50; }
    input:checked + .slider:before { transform: translateX(24px); }
    .sensor { margin-top: 40px; font-size: 20px; color: #333; }
    .sensor .line { display: flex; align-items: center; justify-content: center; gap: 10px; margin: 8px 0; }
    .sensor img { width: 30px; height: 30px; }
.sensor span { font-weight: bold; }
    .table { margin: 20px auto; width: 90%; max-width: 600px; border-collapse: collapse; background: white; }
    .table th, .table td { border: 1px solid #ccc; padding: 8px; }
    .table th { background-color: #007bff; color: white; }
  </style>
</head>
<body>
  <h1>PHONG HOC DA NANG</h1>
  <div class="device-grid">
    <div class="device">
      <img src="https://img.icons8.com/color/96/light-on.png" alt="Đèn"/>
      <h3>Đèn</h3>
      <label class="switch">
        <input id="sw-den" type="checkbox" onchange="toggleDevice('den', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="device">
      <img src="https://img.icons8.com/color/96/fan.png" alt="Quạt"/>
      <h3>Quạt</h3>
      <label class="switch">
        <input id="sw-quat" type="checkbox" onchange="toggleDevice('quat', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="device">
      <img src="https://img.icons8.com/color/96/air-conditioner.png" alt="Điều hòa"/>
      <h3>Điều Hòa</h3>
      <label class="switch">
        <input id="sw-dieuhoa" type="checkbox" onchange="toggleDevice('dieuhoa', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="device">
      <img src="https://img.icons8.com/color/96/tv.png" alt="TV"/>
      <h3>TV</h3>
      <label class="switch">
        <input id="sw-tv" type="checkbox" onchange="toggleDevice('tv', this.checked)">
        <span class="slider"></span>
      </label>
    </div>
  </div>
  <div class="sensor">
    <div class="line">
      <img src="https://img.icons8.com/fluency/48/temperature.png" alt="Temperature"/>
      Nhiệt độ: <span id="nhietdo">--</span> °C
    </div>
    <div class="line">
      <img src="https://img.icons8.com/fluency/48/hygrometer.png" alt="Humidity"/>
      Độ ẩm: <span id="doam">--</span> %
    </div>
    <div class="line">
      <img src="https://img.icons8.com/fluency/48/co2-cloud.png" alt="CO2"/>
      MQ135: <span id="co2">--</span> ppm
    </div>
  </div>
  <h2>Danh sách điểm danh</h2>
  <table class="table" id="attendanceTable">
    <tr>
      <th>Tên</th>
      <th>Mã SV</th>
      <th>Thời gian</th>
      <th>Trạng thái</th>
    </tr>
  </table>
  <script>
    function toggleDevice(device, state) {
      fetch(`/toggle?device=${device}&state=${state ? 'on' : 'off'}`)
        .catch(err => console.log(err));
    }
    function updateSensor() {
      fetch('/sensor')
        .then(res => res.json())
        .then(data => {
          document.getElementById("nhietdo").innerText = data.temperature;
          document.getElementById("doam").innerText = data.humidity;
          document.getElementById("co2").innerText = data.co2;
        })
        .catch(err => console.log("Lỗi đọc cảm biến:", err));
    }
    function updateAttendanceTable(data) {
      let table = document.getElementById("attendanceTable");
table.innerHTML = `
        <tr>
          <th>Tên</th>
          <th>Mã SV</th>
          <th>Thời gian</th>
          <th>Trạng thái</th>
        </tr>`;
      data.forEach(entry => {
        table.innerHTML += `
          <tr>
            <td>${entry.name}</td>
            <td>${entry.id}</td>
            <td>${entry.time}</td>
            <td>${entry.status}</td>
          </tr>`;
      });
    }
    function fetchAttendance() {
      fetch('/attendance')
        .then(res => res.json())
        .then(data => updateAttendanceTable(data))
        .catch(err => console.log(err));
    }
    function updateStatus() {
      fetch('/status')
        .then(res => res.json())
        .then(data => {
          document.getElementById("sw-den").checked = data.den;
          document.getElementById("sw-quat").checked = data.quat;
          document.getElementById("sw-dieuhoa").checked = data.dieuhoa;
          document.getElementById("sw-tv").checked = data.tv;
        })
        .catch(err => console.log("Lỗi cập nhật trạng thái:", err));
    }
   setInterval(updateSensor, 5000);
setInterval(fetchAttendance, 3000);
setInterval(updateStatus, 2000);
    updateSensor();
    fetchAttendance();
    updateStatus();
  </script>
</body>
</html>
)rawliteral";
time_t now;
struct tm timeinfo;
String currentTime() {
  time(&now);
  localtime_r(&now, &timeinfo);
  if (timeinfo.tm_year < (2016 - 1900)) {
    return "NoNTP"; // nếu chưa có giờ thì trả về NoNTP
  }
  char buf[40];
  sprintf(buf, "%04d-%02d-%02d %02d:%02d:%02d",
          timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
          timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  return String(buf);
}
void addAttendance(String name, String id, bool inOut) {
  String status = inOut ? "Vào" : "Ra";
  if (listCount < 50) {
    listArr[listCount].name = name;
    listArr[listCount].id = id;
    listArr[listCount].time = currentTime();
    listArr[listCount].status = status;
    listCount++;
  } else {
    for (int i=1;i<50;i++) listArr[i-1] = listArr[i];
    listArr[49].name = name;
    listArr[49].id = id;
    listArr[49].time = currentTime();
    listArr[49].status = status;
  }
}

// ======= WEB HANDLERS =======
void handleRoot(AsyncWebServerRequest *request){
  request->send_P(200, "text/html", index_html);
}


void handleToggle(AsyncWebServerRequest *request){
  if (!request->hasParam("device") || !request->hasParam("state")) {
    request->send(400, "text/plain", "missing params");
    return;
  }
  String device = request->getParam("device")->value();
  String state = request->getParam("state")->value();
  bool on = (state == "on");
  if (device == "den") { digitalWrite(RELAY_DEN, on ? HIGH : LOW); denState = on; }
  else if (device == "quat") { digitalWrite(RELAY_QUAT, on ? HIGH : LOW); quatState = on; }
  else if (device == "dieuhoa") { digitalWrite(RELAY_DIEUHOA, on ? HIGH : LOW); dieuhoaState = on; }
else if (device == "tv") { digitalWrite(RELAY_TV, on ? HIGH : LOW); tvState = on; }
  request->send(200, "text/plain", "OK");
}
void handleSensor(AsyncWebServerRequest *request){
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int co2raw = analogRead(MQ135_PIN);
  if (isnan(t)) t = 0;
  if (isnan(h)) h = 0;
  int co2ppm = map(co2raw, 0, 4095, 400, 1000);
  String json = "{\"temperature\":" + String(t, 1) +
                ",\"humidity\":" + String(h, 1) +
                ",\"co2\":" + String(co2ppm) + "}";
  request->send(200, "application/json", json);
}
void handleAttendance(AsyncWebServerRequest *request){
  String json = "[";
  for (int i = 0; i < listCount; i++) {
    json += "{\"name\":\"" + listArr[i].name + "\",";
    json += "\"id\":\"" + listArr[i].id + "\",";
    json += "\"time\":\"" + listArr[i].time + "\",";
    json += "\"status\":\"" + listArr[i].status + "\"}";
    if (i < listCount - 1) json += ",";
  }
  json += "]";
  request->send(200, "application/json", json);
}
void handleStatus(AsyncWebServerRequest *request) {
  String json = "{";
  json += "\"den\":" + String(denState ? "true" : "false") + ",";
  json += "\"quat\":" + String(quatState ? "true" : "false") + ",";
  json += "\"dieuhoa\":" + String(dieuhoaState ? "true" : "false") + ",";
  json += "\"tv\":" + String(tvState ? "true" : "false");
  json += "}";
  request->send(200, "application/json", json);
}
void checkRFID() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  String uid = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) uid += " ";
  }
  uid.toUpperCase();
  Serial.println("UID: " + uid);
  for (int i=0;i<allowedCount;i++) {
    if (uid == allowed[i].uid) {
      if (!isInside[i]) {
        addAttendance(allowed[i].name, allowed[i].id, true);
        isInside[i] = true;
      } else {
        addAttendance(allowed[i].name, allowed[i].id, false);
        isInside[i] = false;
      }
      break;
    }
  }
  mfrc522.PICC_HaltA();
}
// ======= SETUP =======
unsigned long lastSensorMillis = 0;
float lastTemp = 0;
float lastHum = 0;
int lastCO2 = 0;
  // ======= SETUP =======
void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(300);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nIP: " + WiFi.localIP().toString());
    configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
  } else {
    WiFi.softAP("ESP32_AP", "12345678");
    Serial.println("AP mode IP: " + WiFi.softAPIP().toString());
  }
  // ====== Relay init (mặc định OFF) ======
  pinMode(RELAY_DEN, OUTPUT);
  pinMode(RELAY_QUAT, OUTPUT);
pinMode(RELAY_DIEUHOA, OUTPUT);
  pinMode(RELAY_TV, OUTPUT);

  pinMode(BTN_DEN, INPUT_PULLUP);
  pinMode(BTN_QUAT, INPUT_PULLUP);
  pinMode(BTN_DIEUHOA, INPUT_PULLUP);
  pinMode(BTN_TV, INPUT_PULLUP);
  
  digitalWrite(RELAY_DEN, LOW);
  digitalWrite(RELAY_QUAT, LOW);
  digitalWrite(RELAY_DIEUHOA, LOW);
  digitalWrite(RELAY_TV, LOW);
  dht.begin();
  SPI.begin(18, 19, 23, SS_PIN);
  mfrc522.PCD_Init();
  analogReadResolution(12);
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);
  // ====== Web server ======
  server.on("/", HTTP_GET, handleRoot);
  server.on("/toggle", HTTP_GET, handleToggle);
  server.on("/sensor", HTTP_GET, handleSensor);
  server.on("/attendance", HTTP_GET, handleAttendance);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/attendance", HTTP_POST, [](AsyncWebServerRequest *request){},
    NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      StaticJsonDocument<2048> doc;
      DeserializationError error = deserializeJson(doc, data, len);
      if (!error) {
        JsonArray students = doc["students"];
        Serial.println("=== Attendance List from Python ===");
        for (JsonObject student : students) {
          String id   = student["id"];
          String name = student["name"];
          String time = student["time"];

          if (listCount < 50) {
            listArr[listCount].id = id;
            listArr[listCount].name = name;
            listArr[listCount].time = time;
            listArr[listCount].status = "Python"; 
            listCount++;
          } else {
            for (int i = 1; i < 50; i++) listArr[i-1] = listArr[i];
            listArr[49].id = id;
            listArr[49].name = name;
            listArr[49].time = time;
            listArr[49].status = "Python";
          }
          Serial.println("ID: " + id + " | Name: " + name + " | Time: " + time);
        }
        Serial.println("=======================");
        request->send(200, "text/plain", "Attendance stored in listArr[]");
      } else {
        request->send(400, "text/plain", "Invalid JSON");
      }
    }
  );
  server.begin();
  Serial.println("HTTP server started");
}
// ======= LOOP =======
void loop() {
  checkRFID();
   // Nút nhấn điều khiển relay
  bool btnDen = digitalRead(BTN_DEN);
  bool btnQuat = digitalRead(BTN_QUAT);
  bool btnDieuhoa = digitalRead(BTN_DIEUHOA);
  bool btnTV = digitalRead(BTN_TV);
  unsigned long nowMillis = millis();
  if (nowMillis - lastSensorMillis > 5000) {
    lastSensorMillis = nowMillis;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    int co2raw = analogRead(MQ135_PIN);
    int co2ppm = map(co2raw, 0, 4095, 400, 1000);
    if (!isnan(t)) lastTemp = t;
    if (!isnan(h)) lastHum = h;
    lastCO2 = co2ppm;
    bool autoMode = true; // true: tự động theo nhiệt độ, false: điều khiển thủ công

if (autoMode) {
    if (lastTemp > 30) {
digitalWrite(RELAY_QUAT, HIGH);      // bật relay (mức LOW)
      digitalWrite(RELAY_DIEUHOA, HIGH);
      dieuhoaState = true;
      quatState = true;
    } else {
      digitalWrite(RELAY_QUAT, LOW);     // tắt relay (mức HIGH)
      digitalWrite(RELAY_DIEUHOA, LOW);
      dieuhoaState = false;
      quatState = false;
    }
}
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("T:" + String(lastTemp,1) + "C H:" + String(lastHum,1) + "%");
    lcd.setCursor(0,1);
    lcd.print("CO2:" + String(lastCO2)+"ppm");
  }
  if (lastBtnDen == HIGH && btnDen == LOW) {
  denState = !denState;
  digitalWrite(RELAY_DEN, denState ? HIGH : LOW);
}
lastBtnDen = btnDen;
// Nút quạt
if (lastBtnQuat == HIGH && btnQuat == LOW) {
  quatState = !quatState;
  digitalWrite(RELAY_QUAT, quatState ? HIGH : LOW);
}
lastBtnQuat = btnQuat;
// Nút điều hòa
if (lastBtnDieuhoa == HIGH && btnDieuhoa == LOW) {
  dieuhoaState = !dieuhoaState;
  digitalWrite(RELAY_DIEUHOA, dieuhoaState ? HIGH : LOW);
}
lastBtnDieuhoa = btnDieuhoa;
// Nút TV
if (lastBtnTV == HIGH && btnTV == LOW) {
  tvState = !tvState;
  digitalWrite(RELAY_TV, tvState ? HIGH : LOW);
}
lastBtnTV = btnTV;
}
