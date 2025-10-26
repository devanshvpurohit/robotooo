#include <WiFi.h>
#include <ESPAsyncWebServer.h>

// Pin Definitions
#define MQ135_PIN 34
#define MQ7_PIN 35
#define TRIG_PIN 26
#define ECHO_PIN 27
#define MOTOR_ENA 14
#define MOTOR_IN1 12
#define MOTOR_IN2 13
#define MOTOR_ENB 25
#define MOTOR_IN3 33
#define MOTOR_IN4 32

// On-board LED pins for movement indication
#define LED_FORWARD 2   // Green
#define LED_BACKWARD 4  // Blue
#define LED_LEFT 16     // Yellow
#define LED_RIGHT 17    // Orange

// Wi-Fi credentials (ESP32 SoftAP)
const char* ssid = "AirQualityBot";
const char* password = "12345678";

// Create server
AsyncWebServer server(80);

// Global sensor variables
float co2PPM = 0;
float coPPM = 0;
long distance = 0;

// Robot movement state
String movement = "stop";

void setup() {
  Serial.begin(115200);

  // Pin setup
  pinMode(MQ135_PIN, INPUT);
  pinMode(MQ7_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(MOTOR_ENA, OUTPUT);
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(MOTOR_ENB, OUTPUT);
  pinMode(MOTOR_IN3, OUTPUT);
  pinMode(MOTOR_IN4, OUTPUT);

  // LED pins
  pinMode(LED_FORWARD, OUTPUT);
  pinMode(LED_BACKWARD, OUTPUT);
  pinMode(LED_LEFT, OUTPUT);
  pinMode(LED_RIGHT, OUTPUT);

  // Start Wi-Fi in SoftAP mode
  WiFi.softAP(ssid, password);
  Serial.println("Wi-Fi hotspot started");

  // Serve HTML dashboard with controls
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = "<!DOCTYPE html><html><head><title>Air Quality Bot</title>";
    html += "<style>button{width:100px;height:50px;margin:5px;font-size:16px;}</style>";
    html += "<script>";
    html += "function sendCommand(cmd){fetch('/move?cmd='+cmd);}";
    html += "setInterval(()=>{fetch('/data').then(res=>res.json()).then(d=>{";
    html += "document.getElementById('co2').innerText=d.co2;";
    html += "document.getElementById('co').innerText=d.co;";
    html += "document.getElementById('dist').innerText=d.distance;";
    html += "});},500);";
    html += "</script></head><body>";
    html += "<h2>ESP32 Air Quality Robot</h2>";
    html += "<p>CO2: <span id='co2'>0</span> ppm</p>";
    html += "<p>CO: <span id='co'>0</span> ppm</p>";
    html += "<p>Obstacle Distance: <span id='dist'>0</span> cm</p>";
    html += "<h3>Controls</h3>";
    html += "<button onclick=\"sendCommand('forward')\">Forward</button>";
    html += "<button onclick=\"sendCommand('backward')\">Backward</button><br>";
    html += "<button onclick=\"sendCommand('left')\">Left</button>";
    html += "<button onclick=\"sendCommand('right')\">Right</button>";
    html += "<button onclick=\"sendCommand('stop')\">Stop</button>";
    html += "</body></html>";
    request->send(200, "text/html", html);
  });

  // Endpoint for robot movement commands
  server.on("/move", HTTP_GET, [](AsyncWebServerRequest *request){
    if(request->hasParam("cmd")){
      movement = request->getParam("cmd")->value();
      Serial.println("Movement: " + movement);
    }
    request->send(200, "text/plain", "OK");
  });

  // Endpoint to provide sensor data as JSON
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{\"co2\":" + String(co2PPM) + ",\"co\":" + String(coPPM) + ",\"distance\":" + String(distance) + "}";
    request->send(200, "application/json", json);
  });

  server.begin();
}

void loop() {
  readSensors();
  handleMovement();
  delay(100);
}

void readSensors() {
  int mq135Value = analogRead(MQ135_PIN);
  int mq7Value = analogRead(MQ7_PIN);

  co2PPM = mq135Value * (5000.0 / 4095.0);
  coPPM = mq7Value * (1000.0 / 4095.0);

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH);
  distance = duration * 0.034 / 2; // cm
}

void handleMovement() {
  // Auto-stop if obstacle ahead
  if (distance < 15 && (movement == "forward")) {
    stopMotors();
    movement = "stop";
  }

  // Update motors and LEDs
  if (movement == "forward") forward();
  else if (movement == "backward") backward();
  else if (movement == "left") turnLeft();
  else if (movement == "right") turnRight();
  else stopMotors();
}

void resetLEDs() {
  digitalWrite(LED_FORWARD, LOW);
  digitalWrite(LED_BACKWARD, LOW);
  digitalWrite(LED_LEFT, LOW);
  digitalWrite(LED_RIGHT, LOW);
}

// Motor control functions with LED indicators
void forward() {
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_IN3, HIGH);
  digitalWrite(MOTOR_IN4, LOW);
  analogWrite(MOTOR_ENA, 200);
  analogWrite(MOTOR_ENB, 200);

  resetLEDs();
  digitalWrite(LED_FORWARD, HIGH);
}

void backward() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, HIGH);
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, HIGH);
  analogWrite(MOTOR_ENA, 200);
  analogWrite(MOTOR_ENB, 200);

  resetLEDs();
  digitalWrite(LED_BACKWARD, HIGH);
}

void turnLeft() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, HIGH);
  digitalWrite(MOTOR_IN3, HIGH);
  digitalWrite(MOTOR_IN4, LOW);
  analogWrite(MOTOR_ENA, 200);
  analogWrite(MOTOR_ENB, 200);

  resetLEDs();
  digitalWrite(LED_LEFT, HIGH);
}

void turnRight() {
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, HIGH);
  analogWrite(MOTOR_ENA, 200);
  analogWrite(MOTOR_ENB, 200);

  resetLEDs();
  digitalWrite(LED_RIGHT, HIGH);
}

void stopMotors() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, LOW);
  resetLEDs();
}
