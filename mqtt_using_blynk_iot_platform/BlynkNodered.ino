#include <Blynk.h>

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// Set ESP8266 Serial object
// #include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
// #include <SimpleTimer.h>
// SimpleTimer timer;

// Blynk
#define BLYNK_DEBUG
#define BLYNK_PRINT Serial
#define LED_BUILTIN 16
#define SENSOR 2 // D4
#define trig 5   // D1
#define echo 4   // D2

long currentMillis = 0;
long previousMillis = 0;
int interval = 1000;
boolean ledState = LOW;
float calibrationFactor = 4.5;
volatile byte pulseCount;
byte pulse1Sec = 0;
float flowRate;
unsigned long flowMilliLitres;
unsigned int totalMilliLitres;
float flowLitres;
float totalLitres;
long duration, inches;
int cm;
float level;
int set = 100;
int setpoint = 10;
int valve_state;
int counter = 0;
long int last_UP_change = millis();

long microsecondsToCentimeters(long microseconds);
long microsecondsToInches(long microseconds);

// Wireless settings
const char AUTH[] = "H4TJk6oZxAbHROh6Zt6eOCgQ5IUNdn1o";
const char SSID[] = "realmi 5";
const char PASSWORD[] = "12345678";
const char *mqtt_server = "test.mosquitto.org";
// const char* mqtt_username = "mqtt";
// const char* mqtt_password = "xxxx";
char *InTopic = "esp/water"; // subscribe to topic to be notified about
// char* InTopic1 = "tele/ESP23/STATE";
WiFiClient espClient;
PubSubClient client(espClient);
BlynkTimer timer;

void IRAM_ATTR pulseCounter()
{
  pulseCount++;
}

void setup()
{
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SENSOR, INPUT_PULLUP);
  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT);
  pulseCount = 0;
  flowRate = 0.0;
  flowMilliLitres = 0;
  totalMilliLitres = 0;
  previousMillis = 0;

  attachInterrupt(digitalPinToInterrupt(SENSOR), pulseCounter, FALLING);
  Serial.println(F("setup start"));

  // Blynk
  WiFi.mode(WIFI_STA);
  Blynk.begin(AUTH, SSID, PASSWORD, "test.mosquitto.org", 8442);
  while (Blynk.connect() == false)
  { // Wait until connected
    if ((millis() - last_UP_change) > 30000)
    { // 30s before reset
      Serial.println(F("resetting"));
      ESP.restart();
    }
  }
  wait(10);
  client.setServer(mqtt_server, 1883);
  void callback(char *topic, byte *payload, unsigned int length);
  client.setCallback(callback);
  reconnect();

  // OTA
  //   Port defaults to 8266
  ArduinoOTA.setPort(8266);
  //  Hostname defaults to esp8266-[ChipID]
  ArduinoOTA.setHostname("D1-MQTT_Bridge");
  //  No authentication by default
  ArduinoOTA.setPassword((const char *)"xxx");
  ArduinoOTA.onStart([]()
                     { Serial.println("Start"); });
  ArduinoOTA.onEnd([]()
                   { Serial.println("\nEnd"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                        { Serial.printf("Progress: %u%%\r", (progress / (total / 100))); });
  ArduinoOTA.onError([](ota_error_t error)
                     {
   Serial.printf("Error[%u]: ", error);
   if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
   else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
   else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
   else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
   else if (error == OTA_END_ERROR) Serial.println("End Failed"); });
  ArduinoOTA.begin();

  Serial.println(F("Entering loop"));
  wait(200);
  timer.setInterval(2003L, readData);

  Blynk.virtualWrite(level, 0);
  Blynk.virtualWrite(flowRate, 0);
  Blynk.virtualWrite(totalLitres, 0);
}

//
void readData()
{
  //  float h = dht.readHumidity();
  //  float t = dht.readTemperature(); // or dht.readTemperature(true) for Fahrenheit
  currentMillis = millis();
  if (currentMillis - previousMillis > interval)
  {

    pulse1Sec = pulseCount;
    pulseCount = 0;

    flowRate = ((1000.0 / (millis() - previousMillis)) * pulse1Sec) / calibrationFactor;
    previousMillis = millis();

    flowMilliLitres = (flowRate / 60) * 1000;
    flowLitres = (flowRate / 60);

    totalMilliLitres += flowMilliLitres;
    totalLitres += flowLitres;

    Serial.print("Flow rate: ");
    Serial.print(float(flowRate)); // Print the integer part of the variable
    Serial.print("L/min");
    Serial.print("\t"); // Print tab space

    // Print the cumulative total of litres flowed since starting
    Serial.print("Output Liquid Quantity: ");
    Serial.print(totalMilliLitres);
    Serial.print("mL / ");
    Serial.print(totalLitres);
    Serial.println("L");

    digitalWrite(trig, LOW);
    delayMicroseconds(2);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);

    duration = pulseIn(echo, HIGH);
    inches = microsecondsToInches(duration);
    cm = microsecondsToCentimeters(duration);
    level = set - cm;
    Serial.print(inches);
    Serial.print("in, ");
    Serial.print(level);
    Serial.print("cm");
    Serial.println();
    delay(100);
    Blynk.virtualWrite(V2, level);

    if (cm <= setpoint)
    {
      Serial.println("Tank is full");
      digitalWrite(LED_BUILTIN, LOW);
    }
    else
    {
      Serial.println("Tank is not full");
      digitalWrite(LED_BUILTIN, HIGH);
    }

    Blynk.virtualWrite(V3, flowRate);
    Blynk.virtualWrite(V6, totalLitres);
  }
}

void loop()
{
  Blynk.run();
  if (!Blynk.connected())
  {
    Serial.println(F("Resetting in loop"));
    ESP.restart();
  }

  timer.run();
  if (!client.connected())
  {
    reconnect();
  }
  client.loop();
  ArduinoOTA.handle();
}

void wait(int ms)
{
  long current_time = millis();
  long end_time = current_time + ms;
  while (current_time < end_time)
  {
    current_time = millis();
  }
}

void blinkonoff()
{
  // Turn runn LED on/off
  Blynk.virtualWrite(UP_LED, runn * 255); // turn Up off
  runn = !runn;
  last_UP_change = millis();
}

BLYNK_WRITE(V1)
{ // ON Off switch
  if (param.asInt())
  {
    client.publish("esp/valve", "1");
    valve_state = 1;
  }
  else
  {
    client.publish("cmnd/arilux74/power", "0");
    valve_state = 0;
  }
  Blynk.virtualWrite(LED_BUILTIN, valve_state * 255);
}

BLYNK_WRITE(V2)
{ // Dimmer 0-100
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  duration = pulseIn(echo, HIGH);
  inches = microsecondsToInches(duration);
  cm = microsecondsToCentimeters(duration);
  level = set - cm;
  Serial.print(inches);
  Serial.print("in, ");
  Serial.print(level);
  Serial.print("cm");
  Serial.println();
  delay(100);
  Blynk.virtualWrite(V2, level);
  int V2state = param.asInt();
  char levelString[4];
  dtostrf(V2state, 3, 0, levelString);
  client.publish("esp/level", levelString);
}

BLYNK_WRITE(V3)
{ // Speed 0-100
  currentMillis = millis();
  if (currentMillis - previousMillis > interval)
  {
    pulse1Sec = pulseCount;
    pulseCount = 0;
    flowRate = ((1000.0 / (millis() - previousMillis)) * pulse1Sec) / calibrationFactor;
    previousMillis = millis();
  }
  Blynk.virtualWrite(V3, flowRate);
  int V3state = param.asInt();
  char flowString[4];
  dtostrf(V3state, 3, 0, flowString);
  client.publish("esp/flow", flowString);
}

BLYNK_WRITE(V4)
{ // Color select 0-255 each
  currentMillis = millis();
  if (currentMillis - previousMillis > interval)
  {
    pulse1Sec = pulseCount;
    pulseCount = 0;
    flowRate = ((1000.0 / (millis() - previousMillis)) * pulse1Sec) / calibrationFactor;
    previousMillis = millis();
    flowMilliLitres = (flowRate / 60) * 1000;
    flowLitres = (flowRate / 60);
    totalMilliLitres += flowMilliLitres;
    totalLitres += flowLitres;
  }
  Blynk.virtualWrite(V4, totalLitres);
  int V4state = param.asInt();
  char volString[4];
  dtostrf(V4state, 3, 0, volString);
  client.publish("esp/volume", volString);
}

void reconnect()
{
  // Loop until we're reconnected
  while (!client.connected())
  {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect("BlinkMQTTBridge"))
    {
      Serial.println("connected");
      counter = 0;
      // ... and resubscribe
      client.subscribe(InTopic);
      //     client.subscribe(InTopic1);
    }
    else
    {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 0.3 second");
      ++counter;
      if (counter > 180)
        ESP.reset();
      // Wait .3 seconds before retrying
      delay(300);
    }
  }
}

void callback(char *topic, byte *payload, unsigned int length)
{
  StaticJsonBuffer<450> jsonBuffer;
  // const char* json = "{"Time":"2018-02-09T14:55:30","Uptime":1,"Vcc":3.180,"POWER":"ON","Dimmer":73,"Color":"BA3E00","Scheme":0,"Fade":"OFF","Speed":1,"LedTable":"OFF","Wifi":{"AP":1,"SSId":"mmwireless","RSSI":66,"APMac":"0E:41:58:01:03:F0"}}";
  JsonObject &root = jsonBuffer.parseObject((char *)payload);
}

long microsecondsToInches(long microseconds)
{
  return microseconds / 74 / 2;
}

long microsecondsToCentimeters(long microseconds)
{
  return microseconds / 29 / 2;
}
