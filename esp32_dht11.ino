#include <WiFi.h>
#include <WebSocketsClient.h>
#include "DHT.h"

// ====== DHT CONFIG ======
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ====== USER CONFIG ======
const char* WIFI_SSID     = "SANJAY";     // 2.4 GHz SSID only
const char* WIFI_PASSWORD = "charsanj";
const char* WS_SERVER     = "10.104.153.52"; // your PC IP (check with ipconfig)
const uint16_t WS_PORT    = 5000;
const char* WS_PATH       = "/";
// =========================

WebSocketsClient webSocket;
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 5000; // 5 seconds

// ====== WEBSOCKET EVENT HANDLER ======
void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.println("[WSc] Disconnected");
      break;
    case WStype_CONNECTED:
      Serial.println("[WSc] Connected to server");
      break;
    case WStype_TEXT:
      Serial.printf("[WSc] Got text: %s\n", payload);
      break;
    default:
      break;
  }
}

// ====== WIFI CONNECT FUNCTION ======
void connectWiFi() {
  WiFi.disconnect(true); // Clear previous config
  delay(1000);

  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - startAttemptTime > 20000) { // 20s timeout
      Serial.println("\nFailed to connect to WiFi - restarting...");
      ESP.restart(); // Restart ESP if no connection
    }
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// ====== SETUP ======
void setup() {
  Serial.begin(115200);
  delay(1000);

  dht.begin();
  connectWiFi();

  // Connect WebSocket
  webSocket.begin(WS_SERVER, WS_PORT, WS_PATH);
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(5000); // try reconnect every 5s
}

// ====== MAIN LOOP ======
void loop() {
  webSocket.loop();

  if (millis() - lastSend >= SEND_INTERVAL) {
    lastSend = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isnan(t) || isnan(h)) {
      Serial.println("DHT read failed!");
      return; // skip send
    }

    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.2f,%.2f", t, h);

    if (webSocket.isConnected()) {
      webSocket.sendTXT(buffer);
      Serial.print("Sent: ");
      Serial.println(buffer);
    } else {
      Serial.println("WebSocket not connected - waiting...");
    }
  }
}
