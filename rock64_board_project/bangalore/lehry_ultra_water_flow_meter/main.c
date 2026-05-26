#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>
#include "config.h"
#include "mqtt.h"
#include "jsonify.h"
#include "data_read.h"

#define MQTT_TOPIC "/BZHEZISEWY/device/ZBDID02BA86068689/msgs/Gateway/1/101"
#define MQTT_USERNAME "DEV_BZHEZISEWY"
#define MQTT_PASSWORD "Yrzp62Nu20H0"
#define BUF_SIZE 2048
#define PUBLISH_INTERVAL 180

volatile sig_atomic_t running = 1;
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

static void sig_handler(int sig)
{
    running = 0;
}

void *sensor_reader_thread(void *arg)
{
    (void)arg;
    printf("[READER] Thread started – reading LEHRY Flow Meter every 60s\n");

    while (running)
    {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

        pthread_mutex_lock(&data_mutex);
        sensor_count = 0;

        printf("\n-------------------------------------------\n");
        printf(" LEHRY Ultrasonic Flow Meter ─ %s \n", ts);
        printf("-------------------------------------------\n");

        for (int i = 0; i < total_devices && running; i++)
        {
            uint16_t regs[16];
            int nb = read_meter_registers(&devices[i], regs, 16);   // ← Correct function

            if (nb >= 5)
            {
                FlowMeter_Data *s = &flow_sensors[sensor_count++];

                uint32_t total_raw = ((uint32_t)regs[0] << 16) | regs[1];
                s->totalflow = total_raw / 1000.0f;   // m³
                s->flowrate  = regs[2] / 1000.0f;     // m³/h
                s->temp      = regs[3] / 10.0f;       // °C
                s->density   = regs[4] / 10.0f;       // kg/m³

                printf(" Device %2d %s (Slave %d)\n", devices[i].id, devices[i].ip, devices[i].slave_id);
                printf(" Totalflow   | %.3f m³\n", s->totalflow);
                printf(" Flowrate    | %.3f m³/h\n", s->flowrate);
                printf(" Temp        | %.1f°C\n", s->temp);
                printf(" Density     | %.1f\n", s->density);
                printf("---------------------------------------------------------\n\n");
            }
            else
            {
                fprintf(stderr, "[READER] Device %d → read failed\n", devices[i].id);
            }
        }
        printf("--->Collected %d / %d flow meters\n\n", sensor_count, total_devices);
        pthread_mutex_unlock(&data_mutex);
        sleep(10);
    }
    return NULL;
}

void *mqtt_thread(void *arg)
{
    (void)arg;
    printf("[MQTT] Thread started\n");

    MQTTClient client = NULL;
    if (MQTT_Init(&client) != 0)
    {
        fprintf(stderr, "[MQTT] Client creation failed\n");
        return NULL;
    }

    while (running)
    {
        // Reconnect if needed
        if (!MQTTClient_isConnected(client))
        {
            printf("Not connected → attempting reconnect...\n");
            if (MQTT_Connect(&client, MQTT_USERNAME, MQTT_PASSWORD) == 0)
            {
                printf("Reconnect success\n");
            }
            else
            {
                printf("Reconnect failed - will retry later\n");
            }
        }

        // Publish latest data
        char json_buffer[BUF_SIZE] = {0};

        pthread_mutex_lock(&data_mutex);
        int count = sensor_count;
        FlowMeter_Data local_data[MAX_DEVICES];                    // ← Fixed type
        if (count > 0)
        {
            memcpy(local_data, flow_sensors, sizeof(FlowMeter_Data) * count);  // ← Fixed
        }
        pthread_mutex_unlock(&data_mutex);

        if (count > 0)
        {
            static int seq = 0;
            seq++;
            time_t now = time(NULL);
            createMainPkt_B(json_buffer, seq, now, local_data, count);   // ← Correct type

            printf("Attempting publish of new data...\n");
            if (MQTT_Publish(&client, json_buffer, MQTT_TOPIC) != 0)
            {
                printf("Publish failed → message stored locally\n");
            }
            else
            {
                printf("Publish succeeded\n");
            }
        }
        else
        {
            printf("No new sensor data to publish this cycle\n");
        }

        MQTTClient_yield();

        for (int i = 0; i < PUBLISH_INTERVAL && running; i++) {
            MQTTClient_yield();
            sleep(1);
        }
    }

    // Cleanup
    if (client) {
        if (MQTTClient_isConnected(client)) {
            MQTT_Disconnect(&client);
        }
        MQTTClient_destroy(&client);
    }
    printf("[MQTT] Thread exiting\n");
    return NULL;
}

int main(void)
{
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    if (read_devices() != 0)
    {
        fprintf(stderr, "Failed to load device configuration\n");
        return 1;
    }

    printf("\n LEHRY Ultrasonic Water Meter ---> Zedbee MQTT Gateway\n");
    printf(" Started: %s \n\n", __TIME__);

    pthread_t reader_tid, mqtt_tid;
    pthread_create(&reader_tid, NULL, sensor_reader_thread, NULL);
    pthread_create(&mqtt_tid, NULL, mqtt_thread, NULL);

    pthread_join(reader_tid, NULL);
    pthread_join(mqtt_tid, NULL);

    for (int i = 0; i < total_devices; i++)
        free(devices[i].ip);

    printf("\nGateway shutdown complete.\n");
    return 0;
}
