#include <ThingSpeak.h>
#include <WiFiClient.h>
#include <ESP8266WiFi.h>
#include <SPI.h>
#include <Wire.h>
#include <PubSubClient.h>

 


char ssid[] = "realme 5";         
char pass[] = "12345678";           
//char mqttUserName[] = "TSArduinoMQTTDemo";  
//char mqttPass[] = "XXXXXXXXXXXXXXXXX";      
char writeAPIKey[] = "api key from thing speak";    // Change to your channel write API key.
long channelID = 1284127;                    // Change to your channel ID.
//int fieldNumber = 4;


 
#define LED_BUILTIN 16
#define SENSOR  2
 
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

 
void IRAM_ATTR pulseCounter()
{
  pulseCount++;
}
 
WiFiClient client;

static const char alphanum[] ="0123456789"
                              "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                              "abcdefghijklmnopqrstuvwxyz";  // For random generation of client ID.


PubSubClient mqttClient(client); // Initialize the PubSubClient library.
const char* server = "mqtt.thingspeak.com";

unsigned long lastConnectionTime = 0; 
const unsigned long postingInterval = 20L * 1000L; // Post data every 20 seconds.


  void reconnect();
  void mqttPublishFeed();
void setup() {
  
  Serial.begin(9600);
  ThingSpeak.begin(client);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SENSOR, INPUT_PULLUP);
 
  pulseCount = 0;
  flowRate = 0.0;
  flowMilliLitres = 0;
  totalMilliLitres = 0;
  previousMillis = 0;
 
  int status = WL_IDLE_STATUS;  // Set temporary Wi-Fi status.

  // Attempt to connect to Wi-Fi network.
  while (status != WL_CONNECTED) 
  {
    status = WiFi.begin(ssid, pass); // Connect to WPA/WPA2 Wi-Fi network.
    delay(5000);
  }

  Serial.println("Connected to wifi");
  mqttClient.setServer(server, 1883);   // Set the MQTT broker details.
   attachInterrupt(digitalPinToInterrupt(SENSOR), pulseCounter, FALLING);
}


void loop() {


 // Reconnect if MQTT client is not connected.
  if (!mqttClient.connected()) 
  {
    reconnect();
  }

  mqttClient.loop();   // Call the loop continuously to establish connection to the server.

  // If interval time has passed since the last connection, publish data to ThingSpeak.
  if (millis() - lastConnectionTime > postingInterval) 
  {
    mqttPublishFeed(); // Publish three values simultaneously.
    // mqttPublishField(fieldNumber); // Use this function to publish to a single field
  }
}


 void reconnect() 
{
  char clientID[9];

  // Loop until reconnected.
  while (!mqttClient.connected()) 
  {
    Serial.print("Attempting MQTT connection...");
    // Generate ClientID
    for (int i = 0; i < 8; i++) {
        clientID[i] = alphanum[random(51)];
    }
    clientID[8]='\0';

    // Connect to the MQTT broker.
    if (mqttClient.connect(clientID)) 
    {
      Serial.println("connected");
    } else 
    {
      Serial.print("failed, rc=");
      // Print reason the connection failed.
      // See https://pubsubclient.knolleary.net/api.html#state for the failure code explanation.
      Serial.print(mqttClient.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}



void mqttPublishFeed() {
  currentMillis = millis();
  if (currentMillis - previousMillis > interval) 
  {
    
    pulse1Sec = pulseCount;
    pulseCount = 0;
 
    
    flowRate = ((1000.0 / (millis() - previousMillis)) * pulse1Sec) / calibrationFactor;
    previousMillis = millis();
//    ThingSpeak.writeField(id, 1,flowRate, apiKey1); //Update in ThingSpeak

 
    
    flowMilliLitres = (flowRate / 60) * 1000;
    flowLitres = (flowRate / 60);
 
    // Add the millilitres passed in this second to the cumulative total
    totalMilliLitres += flowMilliLitres;
    totalLitres += flowLitres;
//     ThingSpeak.writeField(id, 2,totalLitres, apiKey1);
    
    // Print the flow rate for this second in litres / minute
    Serial.print("Flow rate: ");
    Serial.print(float(flowRate));  // Print the integer part of the variable
    Serial.print("L/min");
    Serial.print("\t");       // Print tab space

 
    // Print the cumulative total of litres flowed since starting
    Serial.print("Output Liquid Quantity: ");
    Serial.print(totalMilliLitres);
    Serial.print("mL / ");
    Serial.print(totalLitres);
    Serial.println("L");
 
  }
  // Create data string to send to ThingSpeak.
  String data = String("field1=") + String(flowRate, DEC) + "&field2=" + String(totalLitres, DEC);
  int length = data.length();
  const char *msgBuffer;
  msgBuffer=data.c_str();
  Serial.println(msgBuffer);
  
  // Create a topic string and publish data to ThingSpeak channel feed. 
  String topicString = "channels/" + String( channelID ) + "/publish/"+String(writeAPIKey);
  length = topicString.length();
  const char *topicBuffer;
  topicBuffer = topicString.c_str();
  mqttClient.publish( topicBuffer, msgBuffer );
  lastConnectionTime = millis();
}

// function to publish data to a single field
//void mqttPublishField(int fieldNum) {
//  
//  float t = dht.readTemperature(true); // Read temperature from DHT sensor.
//  
//  // Create data string to send to ThingSpeak.
//  String data = String(t, DEC);
//  int length = data.length();
//  const char *msgBuffer;
//  msgBuffer = data.c_str();
//  Serial.println(msgBuffer);
//  
//  // Create a topic string and publish data to ThingSpeak channel feed. 
//  String topicString ="channels/" + String( channelID ) + "/publish/fields/field" + String(fieldNum) + "/" + String(writeAPIKey);
//  length = topicString.length();
//  const char *topicBuffer;
//  topicBuffer = topicString.c_str();
//  mqttClient.publish( topicBuffer, msgBuffer );
//
//  lastConnectionTime = millis();
//}
//                              
