#ifndef MQTT_H
#define MQTT_H

#include <MQTTClient.h>

#define ADDRESS  "v4dev.zedbee.in" //"zedbee.io"
#define CLIENTID "DEV_ZBDID02BA86068689"
#define QOS 0
#define TIMEOUT 10000L

// Forward declarations of store/forward functions
void store_message(const char *topic, const char *payload);
void forward_stored_messages(MQTTClient *client);


int MQTT_Init(MQTTClient *client);
int MQTT_Connect(MQTTClient *client, const char *username, const char *password);
void MQTT_Disconnect(MQTTClient *client);
int MQTT_Publish(MQTTClient *client, const char *payload, const char *topic); 

#endif
