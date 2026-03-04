#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

#define DHTPIN 15
#define DHTTYPE DHT22
#define SOIL_PIN 34
#define RELAY_PIN 4

const char* ssid = "A15";
const char* password = "15052004";
const char* serverName = "http://192.168.38.189:5000/sensor";

DHT dht(DHTPIN, DHTTYPE);

const int SOIL_THRESHOLD = 40;
unsigned long lastDataSent = 0;
const unsigned long dataInterval = 10000; // 10 sec for testing
const unsigned long checkInterval = 5000;
unsigned long lastCheckTime = 0;

void setup() {
    Serial.begin(115200);
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, HIGH);

    dht.begin();

    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    lastDataSent = millis() - dataInterval;
    lastCheckTime = millis();
}

void loop() {
    unsigned long currentTime = millis();

    if (currentTime - lastCheckTime >= checkInterval) {
        lastCheckTime = currentTime;

        // Read sensors
        float h = dht.readHumidity();
        float t = dht.readTemperature();
        int soilValue = analogRead(SOIL_PIN);
        int soilPercent = map(soilValue, 4095, 0, 0, 100);

        // Debug prints
        Serial.println("==============================");
        Serial.println("Loop started");
        Serial.println("Soil percent: " + String(soilPercent));
        Serial.println("Temperature: " + String(t));
        Serial.println("Humidity: " + String(h));

        // Control relay
        if (soilPercent < SOIL_THRESHOLD) {
            Serial.println("Soil dry -- turning pump ON");
            digitalWrite(RELAY_PIN, LOW);
        } else {
            Serial.println("Soil OK -- turning pump OFF");
            digitalWrite(RELAY_PIN, HIGH);
        }

        // Prepare JSON data
        String jsonData = "{\"soil\":" + String(soilPercent) +
                          ",\"temp\":" + String(isnan(t) ? -999 : t) +  // -999 if DHT fails
                          ",\"humidity\":" + String(isnan(h) ? -999 : h) + "}";

        Serial.println("Time since last send: " + String(currentTime - lastDataSent));
        if (currentTime - lastDataSent >= dataInterval) {
            lastDataSent = currentTime;

            if (WiFi.status() == WL_CONNECTED) {
                Serial.println("Sending data to server: " + jsonData);

                HTTPClient http;
                http.begin(serverName);
                http.addHeader("Content-Type", "application/json");
                int httpResponseCode = http.POST(jsonData);

                if (httpResponseCode > 0) {
                    Serial.println("Data sent successfully! Code: " + String(httpResponseCode));
                } else {
                    Serial.println("Error sending data: " + String(httpResponseCode) + 
                                   " Reason: " + http.errorToString(httpResponseCode));
                }
                http.end();
            } else {
                Serial.println("WiFi disconnected! Data not sent.");
            }
        }
    }

    delay(100);
}
