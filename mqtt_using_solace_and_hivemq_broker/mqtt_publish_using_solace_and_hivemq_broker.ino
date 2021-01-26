
#include <ESP8266WiFi.h>
#include <SPI.h>
#include <Wire.h>
#include <PubSubClient.h>
// #include <WiFi.h>

const char *ssid = "realme 5";
const char *pass = "12345678";

const char *mqtt_server = "broker.hivemq.com";
const char *mqtt_server_solace = "xxxxxxxx.messaging.solace.cloud";
const int mqttPort_solace = 8883;
const int mqttPort = 1883;

#define token = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"; // solace token

const char *password = "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy"; // solace password
const char *user = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";       // solace username
const char *clientID = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";   // solace clientID
// #define LED_BUILTIN 16
#define valveA 16 // D0
#define valveB 14 // D5
#define FlowA 2   // D4
#define FlowB 12  // D6
#define trig 5    // D1
#define echo 4    // D2

long currentMillis = 0;
long previousMillis = 0;
int interval = 1000;
boolean ledState = LOW;
float calibrationFactor = 4.5;
int calibration = 3;
volatile byte pulseCountA, pulseCountB;
byte pulse1SecA = 0;
byte pulse1SecB = 0;
float flowRateA, flowRateB;
unsigned long flowMilliLitresA, flowMilliLitresB;
unsigned int totalMilliLitresA, totalMilliLitresB;
float flowLitresA, flowLitresB;
float totalLitresA, totalLitresB;
long duration, inches;
int cm;
float level;
int adjust;
int set = 30;
int setpoint = 4;
int setpoint_two = 2;

void IRAM_ATTR pulseCounterA()
{

  pulseCountA++;
}

void IRAM_ATTR pulseCounterB()
{
  pulseCountB++;
}

WiFiClient client;
// WiFiClientSecure client;

// WiFiClient espClient;
// PubSubClient mqttclient(mqtt_server_solace,mqttPort_solace,client);
PubSubClient mqttclient(client);
long lastMsg = 0;
char msg[50];
int value = 0;

long microsecondsToCentimeters(long microseconds);
long microsecondsToInches(long microseconds);
// void reconnect();

void setup()
{

  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(FlowA, INPUT_PULLUP);
  pinMode(FlowB, INPUT_PULLUP);
  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT);
  pinMode(valveA, OUTPUT);
  pinMode(valveB, OUTPUT);
  pulseCountA = 0;
  pulseCountB = 0;
  flowRateA = 0.0;
  flowRateB = 0.0;
  flowMilliLitresA = 0;
  flowMilliLitresB = 0;
  totalMilliLitresA = 0;
  totalMilliLitresB = 0;
  previousMillis = 0;
  duration = 0;
  inches = 0;
  cm = 0;
  level = 0;
  int status = WL_IDLE_STATUS;
  while (status != WL_CONNECTED)
  {
    status = WiFi.begin(ssid, pass);
    delay(5000);
  }

  Serial.println("Connected to wifi");
  // mqttclient.setServer(mqtt_server_solace,mqttPort_solace);
  mqttclient.setServer(mqtt_server, mqttPort);
  mqttclient.setCallback(callback);
  if (mqttclient.connect(clientID))
  {
    Serial.println("Connected to MQTT Broker!");
  }
  else
  {
    Serial.println("Connection to MQTT Broker failed...");
    Serial.print(mqttclient.state());
  }

  attachInterrupt(digitalPinToInterrupt(FlowA), pulseCounterA, FALLING);
  attachInterrupt(digitalPinToInterrupt(FlowB), pulseCounterB, FALLING);
  mqttclient.subscribe("esp143/valveA");
  mqttclient.subscribe("esp143/valveB");

  reconnect();
}

void callback(char *topic, byte *payload, unsigned int length1)
{
  Serial.print("Message arrived on topic: ");
  Serial.print(topic);
  Serial.print(". Message: ");
  String messagechar;

  for (int i = 0; i < length1; i++)
  {
    Serial.print((char)payload[i]);
    // Serial.println(payload[i]);
    messagechar += (char)payload[i];
  }
  if (messagechar == "offA")
  {
    // digitalWrite(LED_BUILTIN,HIGH);
    digitalWrite(valveA, HIGH);
  }
  else if (messagechar == "onA")
  {
    // digitalWrite(LED_BUILTIN,LOW);
    digitalWrite(valveA, LOW);
  }
  else if (messagechar == "onB")
  {
    digitalWrite(valveB, LOW);
    // digitalWrite(LED_BUILTIN,LOW);
  }
  else if (messagechar == "offB")
  {
    // digitalWrite(LED_BUILTIN,HIGH);
    digitalWrite(valveB, HIGH);
  }
  Serial.println();
}

void reconnect()
{
  while (!mqttclient.connected())
  {
    Serial.print("Attempting MQTT connection...");
    if (mqttclient.connect("ESP8266Client99"))
    {
      Serial.println("connected");
      mqttclient.subscribe("esp143/valveA");
      mqttclient.subscribe("esp143/valveB");
    }
    else
    {
      Serial.print("failed, rc=");
      Serial.print(mqttclient.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void loop()
{
  if (!mqttclient.connected())
  {
    reconnect();
  }
  mqttclient.loop();

  long now = millis();
  if (now - lastMsg > 5000)
  {
    lastMsg = now;

    currentMillis = millis();
    if (currentMillis - previousMillis > interval)
    {

      pulse1SecA = pulseCountA;
      pulse1SecB = pulseCountB;
      pulseCountA = 0;
      pulseCountB = 0;

      flowRateA = ((1000.0 / (millis() - previousMillis)) * pulse1SecA) / calibrationFactor;
      flowRateB = ((1000.0 / (millis() - previousMillis)) * pulse1SecB) / calibrationFactor;
      previousMillis = millis();
      //    ThingSpeak.writeField(id, 1,flowRate, apiKey1); //Update in ThingSpeak

      flowMilliLitresA = (flowRateA / 60) * 1000;
      flowLitresA = (flowRateA / 60) * 3;

      totalMilliLitresA += flowMilliLitresA;
      totalLitresA += flowLitresA;

      flowMilliLitresB = (flowRateB / 60) * 1000;
      flowLitresB = (flowRateB / 60) * 3;

      totalMilliLitresB += flowMilliLitresB;
      totalLitresB += flowLitresB;
      //     ThingSpeak.writeField(id, 2,totalLitres, apiKey1);

      Serial.print("Flow rate A : ");
      Serial.print(float(flowRateA));
      Serial.print("L/min");
      Serial.print("\t");

      Serial.print("Output Liquid Quantity A : ");
      Serial.print(totalMilliLitresA);
      Serial.print("mL / ");
      Serial.print(totalLitresA);
      Serial.println("L");

      Serial.print("Flow rate B : ");
      Serial.print(float(flowRateB));
      Serial.print("L/min");
      Serial.print("\t");

      Serial.print("Output Liquid Quantity B : ");
      Serial.print(totalMilliLitresB);
      Serial.print("mL / ");
      Serial.print(totalLitresB);
      Serial.println("L");
    }

    pinMode(trig, OUTPUT);
    digitalWrite(trig, LOW);
    delayMicroseconds(2);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);
    pinMode(echo, INPUT);
    duration = pulseIn(echo, HIGH);
    inches = microsecondsToInches(duration);
    cm = microsecondsToCentimeters(duration);
    adjust = cm - 5;
    level = set - adjust;
    Serial.print(inches);
    Serial.print("in, ");
    Serial.print(level);
    //   Serial.print("//");
    //   Serial.print(cm);
    //   Serial.print("//");
    // Serial.print(adjust);
    // Serial.print("//");
    Serial.print("cm");
    Serial.println();
    delay(100);
    if (adjust <= setpoint)
    {
      Serial.println("Tank is full");
      // digitalWrite(LED_BUILTIN, LOW);
      mqttclient.publish("esp143/cautionA", "Tank is full");
    }
    if (adjust <= setpoint_two)
    {
      mqttclient.publish("esp143/cautionB", "Close valve");
    }

    char flowStringA[8];
    dtostrf(flowRateA, 1, 2, flowStringA);
    mqttclient.publish("esp143/flowrateA", flowStringA);

    char volStringA[8];
    dtostrf(flowLitresA, 1, 2, volStringA);
    mqttclient.publish("esp143/volumeA", volStringA);

    char flowStringB[8];
    dtostrf(flowRateB, 1, 2, flowStringB);
    mqttclient.publish("esp143/flowrateB", flowStringB);

    char volStringB[8];
    dtostrf(flowLitresB, 1, 2, volStringB);
    mqttclient.publish("esp143/volumeB", volStringB);

    char levelString[8];
    dtostrf(level, 1, 2, levelString);
    mqttclient.publish("esp143/level", levelString);
  }
}

long microsecondsToInches(long microseconds)
{
  return microseconds / 74 / 2;
}

long microsecondsToCentimeters(long microseconds)
{
  return microseconds / 29 / 2;
}
