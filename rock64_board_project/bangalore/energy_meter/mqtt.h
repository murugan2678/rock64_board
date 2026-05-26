#ifndef MQTT_H
#define MQTT_H

#include <MQTTClient.h>

#define ADDRESS  "v4dev.zedbee.in" // "zedbee.io" // this for main cloude prodeuction url ---> "zedbee.io" , // this for testing cloude url ---> "v4dev.zedbee.in"
#define CLIENTID  "DEV_ZBCID1234"

#define QOS       0
#define TIMEOUT   10000L

// Function declarations
int MQTT_Init(MQTTClient *client);
int MQTT_Connect(MQTTClient *client, const char *username, const char *password);
void MQTT_Disconnect(MQTTClient *client);
int MQTT_Publish(MQTTClient *client, const char *payload, const char *topic);

void store_message(const char *topic, const char *payload);
void forward_stored_messages(MQTTClient *client);

#endif
