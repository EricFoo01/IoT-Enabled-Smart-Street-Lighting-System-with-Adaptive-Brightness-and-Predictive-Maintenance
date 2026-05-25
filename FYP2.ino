#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <DHT.h>

// ===== WiFi credentials =====
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ===== Login Accounts =====
const char* USER_NAME = "user";
const char* USER_PASS = "user123";

const char* ADMIN_NAME = "admin";
const char* ADMIN_PASS = "admin123";

// ===== DHT =====
#define DHTPIN 4
#define DHTTYPE DHT22
#define LDR_PIN 34
#define RED_PIN   23
#define GREEN_PIN 22
#define BLUE_PIN  21
#define VOLTAGE_PIN 35
#define CURRENT_PIN 32

DHT dht(DHTPIN, DHTTYPE);

// ===== Web server =====
AsyncWebServer server(80);

// ===== Predictive Maintenance Variables =====
String warningMsg = "Normal";
bool maintenanceWarning = false;
int lastLdrValue = 0;
int stableCount = 0;

// ===== HTML page =====
const char login_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Login</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">

  <style>

    body {
      margin: 0;
      padding: 0;
      font-family: Arial;
      background: linear-gradient(135deg, #0f2027, #203a43, #2c5364);
      height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      color: white;
    }

    .login-box {
      background: rgba(255,255,255,0.08);
      backdrop-filter: blur(10px);
      padding: 35px;
      border-radius: 20px;
      width: 320px;
      text-align: center;
      box-shadow: 0 0 20px rgba(0,0,0,0.4);
    }

    h2 {
      margin-bottom: 25px;
      color: #00d4ff;
    }

    input {
      width: 90%;
      padding: 12px;
      margin: 10px 0;
      border: none;
      border-radius: 10px;
      outline: none;
      font-size: 15px;
    }

    button {
      width: 95%;
      padding: 12px;
      margin-top: 15px;
      border: none;
      border-radius: 10px;
      background: #00bcd4;
      color: white;
      font-size: 16px;
      cursor: pointer;
      transition: 0.3s;
    }

    button:hover {
      background: #0097a7;
      transform: scale(1.03);
    }

    .accounts {
      margin-top: 20px;
      font-size: 14px;
      color: #ddd;
    }

  </style>
</head>

<body>

  <div class="login-box">

    <h2>Smart Street Light Login</h2>

    <form action="/auth" method="GET">

      <input type="text" name="user" placeholder="Username" required>

      <input type="password" name="pass" placeholder="Password" required>

      <button type="submit">Login</button>

    </form>

    <div class="accounts">
      <p>User: user / user123</p>
      <p>Admin: admin / admin123</p>
    </div>

  </div>

</body>
</html>
)rawliteral";

const char user_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>User Dashboard</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">

  <style>

    body {
      font-family: Arial;
      background: #121212;
      color: white;
      margin: 0;
      padding: 20px;
      text-align: center;
    }

    h2 {
      color: #00d4ff;
    }

    .card {
      background: #1e1e1e;
      padding: 20px;
      margin: 15px auto;
      border-radius: 15px;
      width: 90%;
      max-width: 500px;
      box-shadow: 0 0 10px rgba(0,0,0,0.5);
    }

    .value {
      font-size: 28px;
      font-weight: bold;
      color: #00ffcc;
    }

    progress {
      width: 90%;
      height: 25px;
      border-radius: 10px;
      overflow: hidden;
    }

    .logout {
      display: inline-block;
      margin-top: 20px;
      color: white;
      text-decoration: none;
      background: #e91e63;
      padding: 10px 20px;
      border-radius: 10px;
    }

  </style>
</head>

<body>

  <h2>Smart Street Lighting Dashboard</h2>

  <div class="card">
    <p>Temperature</p>
    <div class="value"><span id="temp">--</span> °C</div>
  </div>

  <div class="card">
    <p>Humidity</p>
    <div class="value"><span id="hum">--</span> %</div>
  </div>

  <div class="card">
    <p>Darkness</p>
    <div class="value"><span id="bright">--</span></div>
    <br>
    <progress id="bar" value="0" max="255"></progress>
  </div>

  <a class="logout" href="/logout">Logout</a>

  <script>

    setInterval(() => {

      fetch("/data")
        .then(response => response.json())
        .then(data => {

          document.getElementById("temp").innerHTML = data.temp;
          document.getElementById("hum").innerHTML = data.hum;
          document.getElementById("bright").innerHTML = data.brightness;

          document.getElementById("bar").value = data.brightness;

        });

    }, 2000);

  </script>

</body>
</html>
)rawliteral";

const char admin_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Admin Dashboard</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">

  <style>

    body {
      font-family: Arial;
      background: #121212;
      color: white;
      margin: 0;
      padding: 20px;
      text-align: center;
    }

    h2 {
      color: #00d4ff;
    }

    .card {
      background: #1e1e1e;
      padding: 20px;
      margin: 15px auto;
      border-radius: 15px;
      width: 90%;
      max-width: 500px;
      box-shadow: 0 0 10px rgba(0,0,0,0.5);
    }

    .value {
      font-size: 28px;
      font-weight: bold;
      color: #00ffcc;
    }

    progress {
      width: 90%;
      height: 25px;
      border-radius: 10px;
      overflow: hidden;
    }

    button {
      border: none;
      padding: 12px 18px;
      margin: 5px;
      border-radius: 10px;
      font-size: 16px;
      cursor: pointer;
      transition: 0.3s;
    }

    button:hover {
      transform: scale(1.05);
    }

    .auto { background: #00bcd4; color: white; }
    .off { background: #555; color: white; }
    .b25 { background: #4caf50; color: white; }
    .b50 { background: #ff9800; color: white; }
    .b75 { background: #ff5722; color: white; }
    .b100 { background: #f44336; color: white; }

    .status {
      color: #00ff66;
      font-weight: bold;
    }

    .logout {
      display: inline-block;
      margin-top: 20px;
      color: white;
      text-decoration: none;
      background: #e91e63;
      padding: 10px 20px;
      border-radius: 10px;
    }

  </style>
</head>

<body>

  <h2>Smart Street Light Admin Dashboard</h2>

  <div class="card">
    <p>Temperature</p>
    <div class="value"><span id="temp">--</span> °C</div>
  </div>

  <div class="card">
    <p>Humidity</p>
    <div class="value"><span id="hum">--</span> %</div>
  </div>

  <div class="card">
    <p>Darkness</p>
    <div class="value"><span id="bright">--</span></div>
    <br>
    <progress id="bar" value="0" max="255"></progress>
  </div>

  <div class="card">
    <p>Maintenance Status</p>
    <div class="status" id="maint">Normal</div>
  </div>

  <div class="card">
    <h3>Light Control</h3>

    <button class="auto" onclick="setMode('auto')">AUTO</button>
    <button class="off" onclick="setMode('off')">OFF</button>
    <button class="b25" onclick="setMode('25')">25%</button>
    <button class="b50" onclick="setMode('50')">50%</button>
    <button class="b75" onclick="setMode('75')">75%</button>
    <button class="b100" onclick="setMode('100')">100%</button>

    <p>Current Mode: <span id="mode">AUTO</span></p>
  </div>

  <div class="card">
    <p>Voltage</p>
    <div class="value"><span id="voltage">--</span> V</div>

    <p>Current</p>
    <div class="value"><span id="current">--</span> A</div>

    <p>Power Usage</p>
    <div class="value"><span id="power">--</span> W</div>
  </div>

  <a class="logout" href="/logout">Logout</a>

  <script>

    setInterval(() => {

      fetch("/data")
        .then(response => response.json())
        .then(data => {

          document.getElementById("temp").innerHTML = data.temp;
          document.getElementById("hum").innerHTML = data.hum;
          document.getElementById("bright").innerHTML = data.brightness;

          document.getElementById("maint").innerHTML = data.maint;

          document.getElementById("voltage").innerHTML = data.voltage;
          document.getElementById("current").innerHTML = data.current;
          document.getElementById("power").innerHTML = data.power;

          document.getElementById("bar").value = data.brightness;

        });

    }, 2000);

    function setMode(mode) {

      fetch("/setMode?mode=" + mode)
        .then(response => response.text())
        .then(data => {

          document.getElementById("mode").innerHTML = data;

        });

    }

  </script>

</body>
</html>
)rawliteral";

String currentUser = "";

void setColor(int r, int g, int b);

float smoothBrightness = 0;  // smoothed value

String lightMode = "auto"; // auto, off, 25, 50, 75, 100

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(LDR_PIN, INPUT);
  pinMode(VOLTAGE_PIN, INPUT);
  pinMode(CURRENT_PIN, INPUT);

  // ===== Connect WiFi =====
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  // ===== Web routes =====
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){

    float t = dht.readTemperature();
    float h = dht.readHumidity();
  
    // ===== Read Voltage Sensor =====
    int voltageRaw = analogRead(VOLTAGE_PIN);
  
    // Convert ADC reading to voltage
    float voltage = (voltageRaw / 4095.0) * 25.0;
  
    // ===== Read Current Sensor =====
    int currentRaw = analogRead(CURRENT_PIN);
  
    // ACS712 output voltage
    float sensorVoltage = (currentRaw / 4095.0) * 3.3;
  
    // ACS712 5A sensitivity = 185mV per A
    float current = (sensorVoltage - 1.65) / 0.185;
  
    // Prevent negative current
    if (current < 0) {
      current = 0;
    }
  
    // ===== Calculate Power =====
    float power = voltage * current;
  
    // ===== JSON Data =====
    String json = "{";
  
    json += "\"temp\":" + String(t) + ",";
    json += "\"hum\":" + String(h) + ",";
    json += "\"brightness\":" + String((int)smoothBrightness) + ",";
    json += "\"maint\":\"" + warningMsg + "\",";
    json += "\"voltage\":" + String(voltage, 2) + ",";
    json += "\"current\":" + String(current, 2) + ",";
    json += "\"power\":" + String(power, 2);
  
    json += "}";
  
    request->send(200, "application/json", json);
  });

  server.on("/login", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", login_html);
  });

  server.on("/auth", HTTP_GET, [](AsyncWebServerRequest *request){

    String user = request->getParam("user")->value();
    String pass = request->getParam("pass")->value();
  
    if (user == USER_NAME && pass == USER_PASS) {
      currentUser = "user";
      request->redirect("/user");
    }
    else if (user == ADMIN_NAME && pass == ADMIN_PASS) {
      currentUser = "admin";
      request->redirect("/admin");
    }
    else {
      request->send(200, "text/html", "<h3>Login Failed</h3><a href='/login'>Try again</a>");
    }
  
  });

  server.on("/user", HTTP_GET, [](AsyncWebServerRequest *request){
    if (currentUser == "user") {
      request->send_P(200, "text/html", user_html);
    } else {
      request->redirect("/login");
    }
  });

  server.on("/admin", HTTP_GET, [](AsyncWebServerRequest *request){
    if (currentUser == "admin") {
      request->send_P(200, "text/html", admin_html);
    } else {
      request->redirect("/login");
    }
  });

  server.on("/logout", HTTP_GET, [](AsyncWebServerRequest *request){
    currentUser = "";
    request->redirect("/login");
  });

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->redirect("/login");
  });

  server.on("/setMode", HTTP_GET, [](AsyncWebServerRequest *request){
  
    if (request->hasParam("mode")) {
      lightMode = request->getParam("mode")->value();
    }
  
    request->send(200, "text/plain", lightMode);
  });

  server.begin();

  ledcAttach(RED_PIN, 5000, 8);
  ledcAttach(GREEN_PIN, 5000, 8);
  ledcAttach(BLUE_PIN, 5000, 8);

}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int ldrValue = analogRead(LDR_PIN);

  maintenanceWarning = false;
  warningMsg = "Normal";

  if (isnan(t) || isnan(h)) {
    maintenanceWarning = true;
    warningMsg = "DHT22 sensor malfunction detected";
  }
  
  if (abs(ldrValue - lastLdrValue) < 5) {
    stableCount++;
  } else {
    stableCount = 0;
  }
  
  if (stableCount > 150) { // ~5 minutes
    maintenanceWarning = true;
    warningMsg = "LDR sensor may be faulty or blocked";
  }
  lastLdrValue = ldrValue;

  if (t > 60) {
    maintenanceWarning = true;
    warningMsg = "Overheating risk – maintenance recommended";
  }

  int rawBrightness = map(ldrValue, 0, 4095, 0, 255);
  rawBrightness = constrain(rawBrightness, 0, 255);
  
  // Exponential smoothing (0.0–1.0)
  // Lower = smoother but slower response
  float alpha = 0.2;  
  smoothBrightness = (alpha * rawBrightness) + ((1 - alpha) * smoothBrightness);
  
  int brightness = (int)smoothBrightness;
  
  // ===== MANUAL CONTROL =====
  
  if (lightMode == "off") {
    brightness = 0;
  }
  else if (lightMode == "25") {
    brightness = 64;
  }
  else if (lightMode == "50") {
    brightness = 128;
  }
  else if (lightMode == "75") {
    brightness = 191;
  }
  else if (lightMode == "100") {
    brightness = 255;
  }
  
  // ===== AUTO MODE =====
  else if (lightMode == "auto") {
  
    // Daytime OFF
    if (brightness < 30) {
      brightness = 0;
    }
  }
  
  // ===== APPLY LIGHT OUTPUT =====
  
  if (brightness == 0) {
  
    setColor(0, 0, 0);
    Serial.println("Light OFF");
  
  }
  else {
  
    if (h > 70) {
  
      // Warm light (rainy)
      setColor(
        (255 * brightness) / 255,
        (160 * brightness) / 255,
        (80 * brightness) / 255
      );
  
      Serial.println("Warm Light");
  
    }
    else {
  
      // Cool light (dry)
      setColor(
        (180 * brightness) / 255,
        (220 * brightness) / 255,
        (255 * brightness) / 255
      );
  
      Serial.println("Cool Light");
    }
  }
  
  delay(1000);
}

void setColor(int r, int g, int b){
  ledcWrite(RED_PIN, r);
  ledcWrite(GREEN_PIN, g);
  ledcWrite(BLUE_PIN, b);
}
