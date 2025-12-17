#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Ultrasonic.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// WiFi credentials
const char* ssid = "pop";
const char* password = "porjingxian";

// Google Script Web App URL
const char* scriptURL = "https://script.google.com/macros/s/AKfycbzbojDg8tOgcp0BN5oLLgUAb5yGEKHzUEwMvikwPSUKOkd1WjceloBC1r3-bhmRSSEc_Q/exec";

// Ultrasonic sensor pins
#define TRIG_PIN 5
#define ECHO_PIN 18
Ultrasonic ultrasonic(TRIG_PIN, ECHO_PIN);

// BME280 object
Adafruit_BME280 bme;
bool bmeStatus = false;

// Send interval (1 minute)
const unsigned long sendInterval = 60000;
unsigned long previousMillis = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32 Ultrasonic + BME280 Data Logger");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected to WiFi with IP: ");
  Serial.println(WiFi.localIP());

  // Initialize BME280
  bmeStatus = bme.begin(0x76); // Try 0x77 if 0x76 doesn’t work
  if (!bmeStatus) {
    Serial.println("BME280 not found. Check wiring or I2C address!");
  } else {
    Serial.println("BME280 sensor detected!");
  }
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= sendInterval) {
    previousMillis = currentMillis;

    // Read ultrasonic distance (in cm)
    long distance = ultrasonic.read();
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");

    // Read BME280 values (if available)
    float temperature = NAN, humidity = NAN, pressure = NAN;
    if (bmeStatus) {
      temperature = bme.readTemperature();      // °C
      humidity = bme.readHumidity();            // %
      pressure = bme.readPressure() / 100.0F;   // hPa
    }

    Serial.print("Temperature: "); Serial.println(temperature);
    Serial.print("Humidity: "); Serial.println(humidity);
    Serial.print("Pressure: "); Serial.println(pressure);

    // Send data to Google Sheets
    sendDataToGoogleSheets(distance, temperature, humidity, pressure);
  }
}

void sendDataToGoogleSheets(long distance, float temperature, float humidity, float pressure) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return;
  }

  HTTPClient http;
  http.begin(scriptURL);
  http.addHeader("Content-Type", "application/json");

  // Create JSON data
  StaticJsonDocument<256> doc;
  doc["distance"] = distance;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["pressure"] = pressure;

  String jsonString;
  serializeJson(doc, jsonString);

  // Send POST request
  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("HTTP Response code: " + String(httpResponseCode));
    Serial.println("Response: " + response);
  } else {
    Serial.print("Error on sending POST: ");
    Serial.println(httpResponseCode);
  }

  http.end();
}
