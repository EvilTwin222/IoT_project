#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>   // MQTT

#include "secrets.h"   // WiFi, API key, MQTT server (not uploaded to GitHub)

// Location (Viborg area)
const char* STED = "viborg";   // name used in the database
const char* LAT = "56.4532";
const char* LON = "9.4020";

// Number of forecast points (1 point = 3 hours, 8 = next 24 hours)
const int ANTAL = 8;

// How often to fetch new data: 10 minutes
const unsigned long OPDATER_MS = 10UL * 60UL * 1000UL;

// Max time to wait for WiFi before restarting: 20 seconds
const unsigned long WIFI_TIMEOUT_MS = 20000;

// MQTT: send data to the PC (Mosquitto -> Telegraf -> InfluxDB -> Grafana)
WiFiClient mqttNet;
PubSubClient mqtt(mqttNet);

struct Vejrdata {
  long dt;          // forecast time (unix seconds)
  String time;
  float clouds;
  float temp;
  float humidity;
  float wind_speed;
  float wind_retning;
};

Vejrdata vejrdata[ANTAL];

bool forbindWiFi() {
  if (WiFi.status() == WL_CONNECTED) return true;

  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
#ifdef WIFI_EAP_USERNAME
  // WPA2-Enterprise (e.g. DANIA school WiFi): username + password
  WiFi.begin(WIFI_SSID, WPA2_AUTH_PEAP, WIFI_EAP_USERNAME, WIFI_EAP_USERNAME, WIFI_PASSWORD);
#else
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
#endif

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > WIFI_TIMEOUT_MS) {
      Serial.println("\nWiFi failed! Check name/password in secrets.h");
      return false;
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  return true;
}

bool forbindMQTT() {
  if (mqtt.connected()) return true;
  Serial.print("Connecting to MQTT ");
  Serial.print(MQTT_SERVER);
  Serial.print(" ... ");
  String id = "esp32-vejr-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(id.c_str())) {
    Serial.println("OK");
    return true;
  }
  Serial.print("failed, state=");
  Serial.println(mqtt.state());
  return false;
}

// Send one forecast point as JSON to topic "vejr/<sted>"
bool sendMQTT(const Vejrdata& v) {
  if (!forbindMQTT()) return false;
  JsonDocument msg;
  msg["sted"]         = STED;
  msg["dt"]           = v.dt;
  msg["temp"]         = v.temp;
  msg["humidity"]     = v.humidity;
  msg["clouds"]       = v.clouds;
  msg["wind"]         = v.wind_speed;
  msg["wind_retning"] = v.wind_retning;
  char buf[256];
  serializeJson(msg, buf);
  String topic = String("vejr/") + STED;
  return mqtt.publish(topic.c_str(), buf);
}

bool hentVejr() {
  // cnt=ANTAL asks the API for only the points we need -> much smaller answer
  String url = String("https://api.openweathermap.org/data/2.5/forecast?lat=") + LAT +
               "&lon=" + LON + "&units=metric&cnt=" + ANTAL + "&appid=" + OWM_API_KEY;

  WiFiClientSecure client;
  client.setInsecure();  // No certificate check (simple school setup)

  HTTPClient http;
  if (!http.begin(client, url)) {
    Serial.println("Error: could not start HTTP connection");
    return false;
  }

  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.print("HTTP error: ");
    Serial.println(httpCode);
    if (httpCode == 401) Serial.println("-> Wrong API key");
    http.end();
    return false;
  }

  // Only keep the fields we use -> saves memory
  JsonDocument filter;
  JsonObject f = filter["list"].add<JsonObject>();
  f["dt"] = true;
  f["dt_txt"] = true;
  f["clouds"]["all"] = true;
  f["main"]["temp"] = true;
  f["main"]["humidity"] = true;
  f["wind"]["speed"] = true;
  f["wind"]["deg"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getString(),
                                             DeserializationOption::Filter(filter));
  http.end();

  if (err) {
    Serial.print("JSON error: ");
    Serial.println(err.c_str());
    return false;
  }

  JsonArray list = doc["list"];
  if (list.size() == 0) {
    Serial.println("Error: no forecast data in answer");
    return false;
  }

  for (int i = 0; i < ANTAL && i < (int)list.size(); i++) {
    JsonObject p = list[i];
    vejrdata[i].dt           = p["dt"].as<long>();
    vejrdata[i].time         = p["dt_txt"].as<String>();
    vejrdata[i].clouds       = p["clouds"]["all"].as<float>();
    vejrdata[i].temp         = p["main"]["temp"].as<float>();
    vejrdata[i].humidity     = p["main"]["humidity"].as<float>();
    vejrdata[i].wind_speed   = p["wind"]["speed"].as<float>();
    vejrdata[i].wind_retning = p["wind"]["deg"].as<float>();

    Serial.println();
    Serial.print("Tal: ");          Serial.println(i);
    Serial.print("Tid: ");          Serial.println(vejrdata[i].time);
    Serial.print("Clouds: ");       Serial.print(vejrdata[i].clouds);       Serial.println(" %");
    Serial.print("Temp: ");         Serial.print(vejrdata[i].temp);         Serial.println(" C");
    Serial.print("Humidity: ");     Serial.print(vejrdata[i].humidity);     Serial.println(" %");
    Serial.print("Wind: ");         Serial.print(vejrdata[i].wind_speed);   Serial.println(" m/s");
    Serial.print("Wind retning: "); Serial.print(vejrdata[i].wind_retning); Serial.println(" grader");
    Serial.println(sendMQTT(vejrdata[i]) ? "-> Sent to MQTT: vejr/" + String(STED) + " OK"
                                         : String("-> MQTT send FAILED"));
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);

  if (!forbindWiFi()) {
    Serial.println("Restarting in 5 seconds...");
    delay(5000);
    ESP.restart();
  }
}

void loop() {
  if (forbindWiFi()) {
    hentVejr();
  }

  Serial.println("\nWaiting 10 minutes before next update...");
  // Wait, but keep the MQTT connection alive
  unsigned long start = millis();
  while (millis() - start < OPDATER_MS) {
    mqtt.loop();
    delay(100);
  }
}
