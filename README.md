### MQTT Implementation using different broker

***Description***

All project are implemented and tested successfully on ESP8266 and developed using Arduino IDE.
You have to install required ESP packages.
Although the method is same as all projects uses **PubSubClient.h** library for MQTT communication, the configuration is different.

For example,

- Mosquitto and HiveMQ brokers are public broker so **no need of extra authentication**.

- solace broker, Blynk and ThingSpeak requires separate **token for authentication.**

- ThingsSpeak  has its own way of creating **publish or subsribe topic** using API key.

- AWS uses **TLS 1.2** securtiy layer, hence requires **CA certificate and PEM key** along with libraries such as **FS.h, BearSSLHelpers.h, CertStoreBearSSL.h**