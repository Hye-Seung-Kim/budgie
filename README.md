# Budgie

ESP32-based servo controller with a mobile-friendly web interface. Connect over WiFi and control a servo motor by dragging a virtual horn — or trigger an automatic wiggle animation.

## Hardware

- ESP32
- Servo motor (signal wire → GPIO 13)

## Setup

1. Copy `secrets.h.example` to `secrets.h` and fill in your WiFi credentials:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

2. Install the required libraries in Arduino IDE:
   - **ESP32Servo**

3. Upload `budgie.ino` to your ESP32.

4. Open the Serial Monitor (115200 baud) to get the device IP address.

5. Navigate to `http://<device-ip>` on your phone or browser.

## Usage

| Control | Action |
|---|---|
| **Message Arrived** | Starts automatic left-right wiggle |
| **Stop** | Stops movement |
| **Drag the horn** | Manual control |
