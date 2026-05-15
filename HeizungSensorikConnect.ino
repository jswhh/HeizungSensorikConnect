// HeizungSensorikConnect.ino
// Version 1.1 
// für Wemos D1 Mini

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include "Credentials.h"   // include credentials
#include <ArduinoJson.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 64
#define SCREEN_HEIGHT 48   // 0.66" Display ist meist 64x48
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

WiFiClient espClient;
PubSubClient client(espClient);
float temp_last_published[6]={0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
unsigned short num_publish_skipped[6]={0,0,0,0,0,0};

#define ABS(x) ((x) < 0 ? -(x) : (x))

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

  Wire.begin(D2, D1);  // SDA, SCL

  // Display starten
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED nicht gefunden");
    //while(true);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Initialize with I2C address 0x3C
  //display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  //display.clearDisplay();
  display.setTextSize(1);
  //display.setTextColor(WHITE);
  display.setCursor(0,0);
  display.println(WiFi.localIP());
  display.display();
  delay(400);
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

      if (message.charAt(0)=='{') { // json

        StaticJsonDocument<200> doc;

        // String direkt übergeben (kein .c_str() nötig)
        DeserializationError error = deserializeJson(doc, message);

        if (error) {
          //Serial.print("Fehler beim Parsen: ");
          //Serial.println(error.c_str());

          client.publish(MQTT_DEBUG_TOPIC, "Fehler beim Parsen:");
          client.publish(MQTT_DEBUG_TOPIC, error.c_str());
        }
        else {

          // Werte auslesen (weiterhin effizient als const char*)
          const char* id = doc["id"];

          // Typkonvertierung direkt aus JSON
          int index   = doc["index"].as<int>();
          float temp  = doc["temp"].as<float>();

          if (index<6) {
            // Wir publizieren, da sich der Wert signifikant geändert hat oder wir eine Weile übersprungen haben
            if (ABS(temp-temp_last_published[index])>0.13 || num_publish_skipped[index]>=5) {
              client.publish(MQTT_TOPIC, message.c_str());

              num_publish_skipped[index] = 0;
              temp_last_published[index] = temp;
            }
            // Wir publizieren nicht (bzw. nur in den Debug topic)
            else {
              client.publish(MQTT_DEBUG_TOPIC, message.c_str());

              num_publish_skipped[index]++;
            }
          }

          if (index==0) {
             // Temperatur-Anzeige auf Display
             display.clearDisplay();
             display.setTextSize(2);      // größerer Text
             display.setCursor(0, 0);
             display.print(temp,1);
             display.display();           // wichtig: Inhalt anzeigen
          }
        }
      }
      else {                        // debug
        client.publish(MQTT_DEBUG_TOPIC, message.c_str());
      }
    }
  }
}
