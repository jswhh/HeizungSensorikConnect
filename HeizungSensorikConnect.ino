// HeizungSensorikConnect.ino
// Version 1.0 
// für Wemos D1 Mini

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include "Credentials.h"   // include credentials

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection... ");

    // Authenticate with username + password
    if (client.connect("HeizungSensorik", MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("connected ✓");
    } else {
      Serial.print("failed (state ");
      Serial.print(client.state());
      Serial.println(") — retrying in 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(9600);  // Adjust if needed for your UART device
  setup_wifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Read and publish UART input
  if (Serial.available()) {
    String message = Serial.readStringUntil('\n');
    message.trim();

    if (message.length() > 0) {
      Serial.print("Publishing: ");
      Serial.println(message);

      client.publish(MQTT_TOPIC, message.c_str());
    }
  }
}
