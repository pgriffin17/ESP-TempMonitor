/***************************************************************************
  This is a library for the BME280 humidity, temperature & pressure sensor

  Designed specifically to work with the Adafruit BME280 Breakout
  ----> http://www.adafruit.com/products/2652

  These sensors use I2C or SPI to communicate, 2 or 4 pins are required
  to interface. The device's I2C address is either 0x76 or 0x77.

  Adafruit invests time and resources providing this open source code,
  please support Adafruit andopen-source hardware by purchasing products
  from Adafruit!

  Written by Limor Fried & Kevin Townsend for Adafruit Industries.
  BSD license, all text above must be included in any redistribution
  See the LICENSE file for details.
 ***************************************************************************/
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <Adafruit_SHT4x.h>

//#define BME_SCK 13
//#define BME_MISO 12
//#define BME_MOSI 11
//#define BME_CS 10

#define SEALEVELPRESSURE_HPA (1018.0)

Adafruit_BME280 bme; // I2C
//Adafruit_BME280 bme(BME_CS); // hardware SPI
//Adafruit_BME280 bme(BME_CS, BME_MOSI, BME_MISO, BME_SCK); // software SPI

Adafruit_SHT4x sht4 = Adafruit_SHT4x();

unsigned long delayTime;

const char* ssid     = "";
const char* password = "";

ESP8266WebServer server(80);

float temp_tmp36;  // Values read from sensor
String webString="";     // String to display
// Generally, you should use "unsigned long" for variables that hold time
unsigned long previousMillis = 0;        // will store last temp was read
const long interval = 2000;              // interval at which to read sensor

void handle_root() {
  server.send(200, "text/plain", "Hello from the weather esp8266, read from /temp or /humidity");
  delay(100);
}

void setup() {
    Serial.begin(115200);
    Serial.println(F("BME280 and SHT41"));
    while(!Serial);    // time to get serial running
    Serial.println(F("BME280 test"));

    unsigned status;
    
    // default settings
    status = bme.begin();  
    // You can also pass in a Wire library object like &Wire2
    // status = bme.begin(0x76, &Wire2)
    if (!status) {
        Serial.println("Could not find a valid BME280 sensor, check wiring, address, sensor ID!");
        Serial.print("SensorID was: 0x"); Serial.println(bme.sensorID(),16);
        Serial.print("        ID of 0xFF probably means a bad address, a BMP 180 or BMP 085\n");
        Serial.print("   ID of 0x56-0x58 represents a BMP 280,\n");
        Serial.print("        ID of 0x60 represents a BME 280.\n");
        Serial.print("        ID of 0x61 represents a BME 680.\n");
        while (1) delay(10);
    }
    
    Serial.println("-- Default Test --");
    delayTime = 1000;

    Serial.println();

    Serial.println("Adafruit SHT4x test");
    if (! sht4.begin()) {
      Serial.println("Couldn't find SHT4x");
      while (1) delay(1);
    }
    Serial.println("Found SHT4x sensor");
    Serial.print("Serial number 0x");
    Serial.println(sht4.readSerial(), HEX);

  // You can have 3 different precisions, higher precision takes longer
  sht4.setPrecision(SHT4X_HIGH_PRECISION);
  switch (sht4.getPrecision()) {
     case SHT4X_HIGH_PRECISION: 
       Serial.println("High precision");
       break;
     case SHT4X_MED_PRECISION: 
       Serial.println("Med precision");
       break;
     case SHT4X_LOW_PRECISION: 
       Serial.println("Low precision");
       break;
  }

  // You can have 6 different heater settings
  // higher heat and longer times uses more power
  // and reads will take longer too!
  sht4.setHeater(SHT4X_NO_HEATER);
  switch (sht4.getHeater()) {
     case SHT4X_NO_HEATER: 
       Serial.println("No heater");
       break;
     case SHT4X_HIGH_HEATER_1S: 
       Serial.println("High heat for 1 second");
       break;
     case SHT4X_HIGH_HEATER_100MS: 
       Serial.println("High heat for 0.1 second");
       break;
     case SHT4X_MED_HEATER_1S: 
       Serial.println("Medium heat for 1 second");
       break;
     case SHT4X_MED_HEATER_100MS: 
       Serial.println("Medium heat for 0.1 second");
       break;
     case SHT4X_LOW_HEATER_1S: 
       Serial.println("Low heat for 1 second");
       break;
     case SHT4X_LOW_HEATER_100MS: 
       Serial.println("Low heat for 0.1 second");
       break;
  }
     
  // Connect to WiFi network
  WiFi.begin(ssid, password);
  Serial.print("\n\r \n\rWorking to connect");

  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("DHT Weather Reading Server");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
   
  server.on("/", handle_root);
  
  server.on("/temp", [](){  // if you add this subdirectory to your webserver call, you get text below :)
    gettemperature_tmp36();       // read sensor
//    webString=String(temp_f, 2);   // Arduino has a hard time with float to string
//    server.send(200, "text/plain", webString);            // send to someones browser when asked
    StaticJsonDocument<512> doc;
    doc["TMP36"]["temp_c"]        = temp_tmp36;

    sensors_event_t humidity_sht41, temp_sht41;
    sht4.getEvent(&humidity_sht41, &temp_sht41);// populate temp and humidity objects with fresh data
    
    doc["SHT41"]["temp_c"]        = temp_sht41.temperature;
    doc["SHT41"]["rh"]            = humidity_sht41.relative_humidity;
    
    doc["BME280"]["temp_c"]       = bme.readTemperature();
    doc["BME280"]["rh"]           = bme.readHumidity();
    doc["BME280"]["pressure_hpa"] = bme.readPressure() / 100.0F;

    String requestBody;
    serializeJson(doc, requestBody);

    server.send(200, "application/json", requestBody);
  });

//  server.on("/humidity", [](){  // if you add this subdirectory to your webserver call, you get text below :)
//    gettemperature_tmp36();           // read sensor
//    webString="Humidity: "+String((int)humidity)+"%";
//    server.send(200, "text/plain", webString);               // send to someones browser when asked
//  });
  
  server.begin();
  Serial.println("HTTP server started");
   
}


void loop() { 
//    printValues();
//
//    sensors_event_t humidity, temp;
//  
//    uint32_t timestamp = millis();
//    sht4.getEvent(&humidity, &temp);// populate temp and humidity objects with fresh data
//    timestamp = millis() - timestamp;
//  
//    Serial.print("Temperature: "); Serial.print(temp.temperature); Serial.println(" degrees C");
//    Serial.print("Humidity: "); Serial.print(humidity.relative_humidity); Serial.println("% rH");
//  
//    Serial.print("Read duration (ms): ");
//    Serial.println(timestamp);
//    
//    delay(delayTime);

    server.handleClient();

}


void printValues() {
    Serial.print("Temperature = ");
    Serial.print(bme.readTemperature());
    Serial.println(" °C");

    Serial.print("Pressure = ");

    Serial.print(bme.readPressure() / 100.0F);
    Serial.println(" hPa");

    Serial.print("Approx. Altitude = ");
    Serial.print(bme.readAltitude(SEALEVELPRESSURE_HPA));
    Serial.println(" m");

    Serial.print("Humidity = ");
    Serial.print(bme.readHumidity());
    Serial.println(" %");

    Serial.println();

    
}

void gettemperature_tmp36() {
  // Wait at least 2 seconds seconds between measurements.
  // if the difference between the current time and last time you read
  // the sensor is bigger than the interval you set, read the sensor
  // Works better than delay for things happening elsewhere also
  unsigned long currentMillis = millis();
 
  if(currentMillis - previousMillis >= interval) {
    // save the last time you read the sensor 
    previousMillis = currentMillis;

    int sensorValue = analogRead(A0);
//    Serial.println(sensorValue);
    // 9 counts is GND
    float voltage = (sensorValue - 9) * (1.0 / 1023.0) - 0.0332;
//    Serial.println(voltage, 4);
    float temperature = (voltage - 0.5)/0.010;
//    Serial.println(temperature, 2);
    temp_tmp36 = temperature;
//    temp_tmp36 = temperature * 9 / 5 + 32;
//    Serial.println(tempF, 2);

    // Check if any reads failed and exit early (to try again).
    if (isnan(temp_tmp36)) {
      Serial.println("Failed to read from TMP36 sensor!");
      return;
    }
  }
}
