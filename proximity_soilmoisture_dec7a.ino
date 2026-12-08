
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

#define PROXIMITY_PIN D0
#define MOISTURE_PIN A0

// Wi-Fi credentials
const char* ssid = "JosephHPi5";
const char* password = "rajjoseph";

// ThingSpeak Write API Key
const char* writeAPIKey = "QYW17IXCE38R8Z8V";

const char* server = "http://api.thingspeak.com/update";

unsigned long lastUploadTime = 0;
const unsigned long uploadInterval = 15000;

void setup() {
    Serial.begin(115200);

    pinMode(PROXIMITY_PIN, INPUT);

    Serial.println();
    Serial.println("Connecting to WiFi...");

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    Serial.println("GreenSense monitoring started.");
}

void loop() {

    int proximityState = digitalRead(PROXIMITY_PIN);

    if (proximityState == HIGH) {

        Serial.println("Object Detected!");

        // Read moisture only when object is detected
        int moistureValue = analogRead(MOISTURE_PIN);

        Serial.print("Soil Moisture ADC: ");
        Serial.println(moistureValue);

        // Upload at 15-second intervals
        if (millis() - lastUploadTime >= uploadInterval) {

            if (WiFi.status() == WL_CONNECTED) {

                WiFiClient client;
                HTTPClient http;

                http.begin(client, server);
                http.addHeader(
                    "Content-Type",
                    "application/x-www-form-urlencoded"
                );

                String postData = "api_key=";
                postData += writeAPIKey;
                postData += "&field4=";
                postData += String(moistureValue);

                int httpCode = http.POST(postData);

                if (httpCode > 0) {
                    String response = http.getString();

                    Serial.print("ThingSpeak HTTP Code: ");
                    Serial.println(httpCode);

                    Serial.print("ThingSpeak Entry ID: ");
                    Serial.println(response);

                    if (response.toInt() > 0) {
                        Serial.println("Upload Successful!");
                    } else {
                        Serial.println("ThingSpeak rejected the update.");
                    }
                } else {
                    Serial.print("Upload failed: ");
                    Serial.println(http.errorToString(httpCode));
                }

                http.end();

            } else {
                Serial.println("WiFi disconnected!");
                WiFi.reconnect();
            }

            lastUploadTime = millis();
        }

    } else {
        Serial.println("No object detected. Moisture sensing skipped.");
    }

    delay(500);
}
