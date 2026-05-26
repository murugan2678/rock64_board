#include "mqtt.h"
#include "config.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

#define DATA_STORE_FILE "mqtt_store_data.txt"
#define TEMP_STORE_FILE "tmp_store.txt"

void deliveryCompleted(void *context, MQTTClient_deliveryToken dt)
{
    printf("Message with token %d delivered\n", dt);
}

void connLostCb(void *context, char *cause)
{
    printf("Connection lost: %s\n", cause ? cause : "unknown");
}

int subscribeCallbacks(void *context, char *topicName, int topicLen, MQTTClient_message *message)
{
    printf("Message on topic %s: %s\n", topicName, (char *)message->payload);
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
    return 1;
}

void store_message(const char *topic, const char *payload)
{
    printf("Storing message locally\n");
    int fd = open(DATA_STORE_FILE, O_CREAT | O_WRONLY | O_APPEND, 0644);
    if (fd == -1) {
        fprintf(stderr, "store_message open failed: %s\n", strerror(errno));
        return;
    }

    FILE *fp = fdopen(fd, "a");
    if (!fp) {
        fprintf(stderr, "store_message fdopen failed: %s\n", strerror(errno));
        close(fd);
        return;
    }

    time_t now = time(NULL);
    fprintf(fp, "%ld|%s|%s\n", now, topic, payload);
    fclose(fp);

    printf("Message stored locally\n");
    log_data("Message stored locally\n");
}

void forward_stored_messages(MQTTClient *client)
{
    printf("Forwarding stored messages...\n");
    log_data("Forwarding stored messages...\n");

    int fd = open(DATA_STORE_FILE, O_RDONLY);
    if (fd == -1) {
        printf("No stored messages to forward.\n");
        return;
    }

    FILE *fp = fdopen(fd, "r");
    if (!fp) {
        close(fd);
        return;
    }

    int temp_fd = open(TEMP_STORE_FILE, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    FILE *temp_fp = fdopen(temp_fd, "w");

    char line[4096];
    int forwarded = 0, failed = 0;

    while (fgets(line, sizeof(line), fp)) {
        char *saveptr;
        char *ts = strtok_r(line, "|", &saveptr);
        char *topic = strtok_r(NULL, "|", &saveptr);
        char *payload = strtok_r(NULL, "\n", &saveptr);

        if (!ts || !topic || !payload) {
            fprintf(temp_fp, "%s", line);
            continue;
        }

        MQTTClient_message msg = MQTTClient_message_initializer;
        msg.payload = payload;
        msg.payloadlen = strlen(payload);
        msg.qos = QOS;
        msg.retained = 0;

        int rc = MQTTClient_publishMessage(*client, topic, &msg, NULL);
        if (rc != MQTTCLIENT_SUCCESS) {
            fprintf(temp_fp, "%s|%s|%s\n", ts, topic, payload);
            failed++;
        } else {
            forwarded++;
        }
    }

    fclose(fp);
    fclose(temp_fp);
    rename(TEMP_STORE_FILE, DATA_STORE_FILE);

    printf("Forward summary: %d success, %d failed\n", forwarded, failed);
}

// ====================== MQTT FUNCTIONS ======================

int MQTT_Init(MQTTClient *client)
{
    int rc = MQTTClient_create(client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (rc != MQTTCLIENT_SUCCESS) {
        fprintf(stderr, "Failed to create MQTT client: %d\n", rc);
        return -1;
    }
    return 0;
}

int MQTT_Connect(MQTTClient *client, const char *username, const char *password)
{
    if (*client == NULL) return -1;

    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    conn_opts.keepAliveInterval = 45;
    conn_opts.cleansession = 1;
    conn_opts.username = username;
    conn_opts.password = password;

    MQTTClient_setCallbacks(*client, NULL, connLostCb, subscribeCallbacks, deliveryCompleted);

    int rc = MQTTClient_connect(*client, &conn_opts);
    if (rc != MQTTCLIENT_SUCCESS) {
        fprintf(stderr, "MQTT Connect failed: %d\n", rc);
        return -1;
    }

    printf("MQTT Connected Successfully\n");
    log_data("MQTT Connected Successfully\n");
    forward_stored_messages(client);
    return 0;
}

void MQTT_Disconnect(MQTTClient *client)
{
    if (*client) {
        MQTTClient_disconnect(*client, TIMEOUT);
        // MQTTClient_destroy(client);   // Uncomment only if needed
    }
}

int MQTT_Publish(MQTTClient *client, const char *payload, const char *topic)
{
    MQTTClient_message msg = MQTTClient_message_initializer;
    msg.payload = (void *)payload;
    msg.payloadlen = strlen(payload);
    msg.qos = QOS;
    msg.retained = 0;

    int rc = MQTTClient_publishMessage(*client, topic, &msg, NULL);
    if (rc != MQTTCLIENT_SUCCESS) {
        fprintf(stderr, "Publish failed: %d\n", rc);
        log_data("Publish failed: %d\n", rc);
        store_message(topic, payload);
        return -1;
    }

    printf("Published successfully to %s\n", topic);
    log_data("Published successfully to %s\n", topic);

    return 0;
}
