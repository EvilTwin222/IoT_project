#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>


//Put your WiFi Credentials here
const char* ssid = "RASPBERRYNET";
const char* password = "VerySecret";

//URL Endpoint for the API
String URL = "https://api.openweathermap.org/data/2.5/forecast?";
String ApiKey = "b5b5340c9a729437469c8d66b418b8b3";

// Replace with your location Credentials
String lat = "56.4532";
String lon = "9.4020";

void setup() {
  Serial.begin(115200);


  // We start by connecting to a WiFi network
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // wait for WiFi connection
  if (WiFi.status() == WL_CONNECTED) {

    HTTPClient http;

    //Set HTTP Request Final URL with Location and API key information
    http.begin(URL + "lat=" + lat + "&lon=" + lon + "&units=metric&appid=" + ApiKey);

    // start connection and send HTTP Request
    int httpCode = http.GET();

    // httpCode will be negative on error
    if (httpCode > 0) {

      //Read Data as a JSON string
      String JSON_Data = http.getString();
      //Serial.println(JSON_Data);

      //Retrieve some information about the weather from the JSON format
      DynamicJsonDocument doc(2048);
      deserializeJson(doc, JSON_Data);
      JsonObject obj = doc.as<JsonObject>();

      struct vejrdata{
        String time;
        float clouds;
        float temp;
        float wind_speed;
        float wind_retning;
        float humidity;

      };

      vejrdata vejrdati[8];

      for (int i = 0; i < 8; i++) {
        vejrdati[i].time = obj["list"][i]["dt_txt"].as<String>();
        vejrdati[i].clouds = obj["list"][i]["clouds"]["all"].as<float>();
        vejrdati[i].temp = obj["list"][i]["main"]["temp"].as<float>();
        vejrdati[i].humidity = obj["list"][i]["main"]["humidity"].as<float>();
        vejrdati[i].wind_speed = obj["list"][i]["wind"]["speed"].as<float>();
        vejrdati[i].wind_retning = obj["list"][i]["wind"]["deg"].as<float>();

        Serial.print("\n ");
        Serial.print("Tal: ");
        Serial.print(i);
        Serial.print("\n ");
        Serial.print("Tid: ");
        Serial.print(vejrdati[i].time);
        Serial.print("\n ");
        Serial.print("Clouds: ");
        Serial.print(vejrdati[i].clouds);
        Serial.print("\n ");
        Serial.print("Temp: ");
        Serial.print(vejrdati[i].temp);
        Serial.print("\n ");
        Serial.print("Humidity: ");
        Serial.print(vejrdati[i].humidity);
        Serial.print("\n ");
        Serial.print("Wind: ");
        Serial.print(vejrdati[i].wind_speed);
        Serial.print("\n ");
        Serial.print("Wind retning: ");
        Serial.print(vejrdati[i].wind_retning);
        Serial.println("\n ");
        delay(3000);
      }


      //Display the Current Weather Info
      //const char* description = obj["weather"][0]["description"].as<const char*>();

      // const float clouds = obj["clouds"]["all"].as<float>();
      // const float temp = obj["main"]["temp"].as<float>();
      // const float humidity = obj["main"]["humidity"].as<float>();
      // const float wind_speed = obj["wind"]["speed"].as<float>();
      // const float wind_retning = obj["wind"]["deg"].as<float>();

      //Serial.print("\n ");
      //Serial.print("Clouds: ");
      //Serial.print(clouds);
      //Serial.print(" %");
      //Serial.print("\n ");
      //Serial.print("Temp: ");
      //Serial.print(temp);
      //Serial.print(" C ");
      //Serial.print("\n ");
      //Serial.print("Luftfugtighed: ");
      //Serial.print(humidity);
      //Serial.print(" %");
      //Serial.print("\n ");
      //Serial.print("Vind: ");
      //Serial.print(wind_speed);
      //Serial.println(" m/s");
      //Serial.print("\n ");
      //Serial.print("Vindretning: ");
      //Serial.print(wind_retning);
      //Serial.print(" Grader");


    } else {
      Serial.println("Error!");
    }

    http.end();

  }

  //Wait for 30 seconds
  delay(3000);
}