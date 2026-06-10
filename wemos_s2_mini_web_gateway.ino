#include <WiFi.h>
#include <WebServer.h>

HardwareSerial MySerial(1);

const char* AP_SSID = "Cable_Cutter_WiFi";
const char* AP_PASSWORD = "";

WebServer server(80);

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="uk">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Cable Cutter Control</title>
  <style>
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background-color: #f4f7f9;
      color: #333;
      display: flex;
      flex-direction: column;
      align-items: center;
      padding: 20px;
      margin: 0;
    }

    header h1 {
      color: #2c3e50;
      text-align: center;
      margin-bottom: 30px;
      font-weight: 300;
    }

    form {
      background: #ffffff;
      padding: 30px;
      border-radius: 12px;
      box-shadow: 0 10px 25px rgba(0, 0, 0, 0.1);
      width: 100%;
      max-width: 400px;
      border-top: 5px solid #3498db;
    }

    label {
      display: block;
      font-weight: 600;
      margin-bottom: 8px;
      color: #555;
    }

    input[type="number"], input[type="text"], input[list], textarea {
      width: 100%;
      padding: 12px;
      margin-bottom: 20px;
      border: 1px solid #dcdfe6;
      border-radius: 6px;
      box-sizing: border-box;
      font-size: 16px;
      transition: border-color 0.3s;
    }

    input:focus, textarea:focus {
      outline: none;
      border-color: #3498db;
      background-color: #f8faff;
    }

    input[type="submit"] {
      width: 100%;
      background-color: #3498db;
      color: white;
      padding: 14px;
      border: none;
      border-radius: 6px;
      font-size: 18px;
      font-weight: bold;
      cursor: pointer;
      transition: background-color 0.3s, transform 0.1s;
    }

    input[type="submit"]:hover { background-color: #2980b9; }
    input[type="submit"]:active { transform: scale(0.98); }
  </style>
</head>
<body>
  <header>
    <h1>Fill the form to start working</h1>
  </header>

  <form action="/get">
    <label for="length">Set length (mm):</label>
    <input type="number" id="length" name="length" placeholder="Наприклад: 150" required>

    <label for="w_num">How many (pcs):</label>
    <input type="number" id="w_num" name="w_num" min="1" max="50" placeholder="Наприклад: 5" required>

    <label for="diam_input">Choose diameter:</label>
    <input list="diam" id="diam_input" name="diam" placeholder="Оберіть або введіть">
    <datalist id="diam">
      <option value="0.5">
      <option value="2.5">
      <option value="4">
    </datalist>

    <label for="comment">Description:</label>
    <textarea name="comment" id="comment" rows="2" placeholder="Ваш коментар..."></textarea>

    <input type="submit" value="Submit">
  </form>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", index_html);
}

void handleGet() {
  if (!server.hasArg("length") || !server.hasArg("w_num")) {
    server.send(400, "text/plain; charset=utf-8", "Missing length or w_num");
    return;
  }

  String length = server.arg("length");
  String count = server.arg("w_num");

  // Формат, який обробляється на RP2040: L,N
  String packet = length + "," + count;
  MySerial.println(packet);

  String response =
    "<!DOCTYPE html><html lang='uk'><head>"
    "<meta charset='UTF-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
    "<title>Sent</title></head><body>"
    "<h2>Parameters sent</h2>"
    "<p>Length: " + length + " mm</p>"
    "<p>Count: " + count + " pcs</p>"
    "<p><a href='/'>Back</a></p>"
    "</body></html>";

  server.send(200, "text/html; charset=utf-8", response);
}

void setup() {
  Serial.begin(115200);

  // За документом: TX S2 Mini GPIO17 -> RX RP2040 GPIO1,
  // RX S2 Mini GPIO18 -> TX RP2040 GPIO0.
  MySerial.begin(115200, SERIAL_8N1, 18, 17);

  if (strlen(AP_PASSWORD) == 0) {
    WiFi.softAP(AP_SSID);
  } else {
    WiFi.softAP(AP_SSID, AP_PASSWORD);
  }

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/get", handleGet);
  server.begin();

  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
