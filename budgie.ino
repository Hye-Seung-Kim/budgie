#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include "secrets.h"

Servo budgie;
WebServer server(80);

const int servoPin = 13;

bool moving = false;
int currentAngle = 90;
int leftAngle = 75;
int rightAngle = 105;
bool toRight = true;

unsigned long lastMove = 0;
const int moveInterval = 450;

void setServo(int angle) {
  currentAngle = constrain(angle, 45, 135);
  budgie.write(currentAngle);
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body {
  margin: 0;
  height: 100vh;
  font-family: -apple-system, BlinkMacSystemFont, sans-serif;
  background: #f3f8ff;
  display: flex;
  align-items: center;
  justify-content: center;
  color: #10233f;
}
.app {
  width: 90%;
  max-width: 390px;
  text-align: center;
}
h1 {
  font-size: 42px;
  margin-bottom: 8px;
}
p {
  color: #607086;
  font-size: 20px;
  margin-bottom: 36px;
}
.servo-wrap {
  height: 250px;
  display: flex;
  align-items: center;
  justify-content: center;
}
.servo {
  position: relative;
  width: 110px;
  height: 150px;
  background: #2f7df6;
  border-radius: 16px;
  box-shadow: 0 12px 28px rgba(47,125,246,0.25);
}
.horn {
  position: absolute;
  width: 190px;
  height: 18px;
  background: #10233f;
  border-radius: 12px;
  top: 48px;
  left: 50%;
  transform: translateX(-50%) rotate(0deg);
  transform-origin: center center;
  touch-action: none;
}
.horn::before,
.horn::after {
  content: "";
  position: absolute;
  width: 7px;
  height: 7px;
  background: #f3f8ff;
  border-radius: 50%;
  top: 5px;
}
.horn::before { left: 18px; }
.horn::after { right: 18px; }
.center {
  position: absolute;
  width: 46px;
  height: 46px;
  background: #f3f8ff;
  border: 8px solid #10233f;
  border-radius: 50%;
  top: 34px;
  left: 50%;
  transform: translateX(-50%);
  z-index: 2;
  pointer-events: none;
}
.hint {
  font-size: 14px;
  color: #7a8899;
  margin-bottom: 24px;
}
button {
  width: 100%;
  padding: 18px;
  margin: 10px 0;
  border: none;
  border-radius: 18px;
  font-size: 22px;
  font-weight: 700;
}
.message {
  background: #dcecff;
  color: #10233f;
}
.stop {
  background: #ffe4e4;
  color: #7a1f1f;
}
</style>
</head>

<body>
<div class="app">
  <h1>Budgie</h1>
  <p>Your little messenger</p>

  <div class="servo-wrap">
    <div class="servo">
      <div id="horn" class="horn"></div>
      <div class="center"></div>
    </div>
  </div>

  <div class="hint">Drag the horn to control Budgie</div>

  <button class="message" onclick="startAuto()">Message Arrived</button>
  <button class="stop" onclick="stopAuto()">Stop</button>
</div>

<script>
const horn = document.getElementById("horn");

let dragging = false;
let autoTimer = null;
let autoDirection = true;
let lastFetch = 0;
let currentDeg = 0;

function setHorn(deg) {
  currentDeg = deg;
  horn.style.transform = `translateX(-50%) rotate(${deg}deg)`;
}

function sendAngle(deg) {
  const now = Date.now();
  if (now - lastFetch < 80) return;
  lastFetch = now;

  const angle = Math.round(90 + deg);
  fetch(`/angle?value=${angle}`);
}

function startAuto() {
  fetch("/message");

  if (autoTimer) clearInterval(autoTimer);

  autoTimer = setInterval(() => {
    const deg = autoDirection ? 15 : -15;
    setHorn(deg);
    autoDirection = !autoDirection;
  }, 450);
}

function stopAuto() {
  if (autoTimer) {
    clearInterval(autoTimer);
    autoTimer = null;
  }

  fetch("/stop");
}

function manualMove(e) {
  if (autoTimer) {
    clearInterval(autoTimer);
    autoTimer = null;
  }

  fetch("/manual");

  const rect = horn.getBoundingClientRect();
  const cx = rect.left + rect.width / 2;
  const cy = rect.top + rect.height / 2;

  const x = e.clientX - cx;
  const y = e.clientY - cy;

  let deg = Math.atan2(y, x) * 180 / Math.PI;

  if (deg < -45) deg = -45;
  if (deg > 45) deg = 45;

  setHorn(deg);
  sendAngle(deg);
}

horn.addEventListener("pointerdown", (e) => {
  dragging = true;
  horn.setPointerCapture(e.pointerId);
  manualMove(e);
});

horn.addEventListener("pointermove", (e) => {
  if (!dragging) return;
  manualMove(e);
});

horn.addEventListener("pointerup", () => {
  dragging = false;
});
</script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", html);
}

void handleMessage() {
  moving = true;
  server.send(200, "text/plain", "MESSAGE STARTED");
}

void handleStop() {
  moving = false;
  setServo(currentAngle);
  server.send(200, "text/plain", "STOPPED");
}

void handleManual() {
  moving = false;
  server.send(200, "text/plain", "MANUAL MODE");
}

void handleAngle() {
  moving = false;

  if (server.hasArg("value")) {
    int angle = server.arg("value").toInt();
    setServo(angle);
  }

  server.send(200, "text/plain", "ANGLE SET");
}

void setup() {
  Serial.begin(115200);

  budgie.setPeriodHertz(50);
  budgie.attach(servoPin, 500, 2400);
  setServo(90);

  WiFi.begin(ssid, password);
  Serial.print("Connecting");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Open this on your phone: http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/message", handleMessage);
  server.on("/stop", handleStop);
  server.on("/manual", handleManual);
  server.on("/angle", handleAngle);

  server.begin();
}

void loop() {
  server.handleClient();

  if (moving) {
    unsigned long now = millis();

    if (now - lastMove >= moveInterval) {
      lastMove = now;

      if (toRight) {
        setServo(rightAngle);
      } else {
        setServo(leftAngle);
      }

      toRight = !toRight;
    }
  }
}
