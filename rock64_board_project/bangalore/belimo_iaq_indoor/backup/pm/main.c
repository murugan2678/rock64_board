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

#define MQTT_TOPIC       "/BZHEZISEWY/device/ZBDID02BA86068689/msgs/Gateway/1/101"
#define MQTT_USERNAME    "DEV_BZHEZISEWY"
#define MQTT_PASSWORD    "UUOuKQvTSUtv"

#define PUBLISH_INTERVAL_SEC     180
#define RECONNECT_INTERVAL_SEC    30
#define STATUS_LOG_INTERVAL_SEC   300

volatile sig_atomic_t running = 1;

pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

BelimoIAQ_Data sensors[MAX_DEVICES];
int sensor_count = 0;
bool data_ready = false;

static void sig_handler(int sig) 
{
    running = 0;
}


void *sensor_reader_thread(void *arg) 
{
    (void)arg;
    printf("[READER] Thread started – reading every 60s\n");

    while (running) 
    {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

        pthread_mutex_lock(&data_mutex);
        sensor_count = 0;

        printf("\n-------------------------------------------\n");
        printf(" Sensor Readings ─ %s \n", ts);
        printf("-------------------------------------------\n");

        for (int i = 0; i < total_devices && running; i++) 
        {
            uint16_t regs[16];
            int nb = read_iaq_registers(&devices[i], regs, 16);

            if (nb >= 12)
            {
                BelimoIAQ_Data *s = &sensors[sensor_count++];
                s->pm2_5            = regs[0];
                s->tvoc             = regs[1];
                s->temperature      = (regs[2] / 10.0f) - 273.15f;
                s->humidity         = regs[3] / 10.0f;
                s->co2              = regs[4];
                s->pm10             = regs[5];
                s->reserved1        = regs[6];
                s->reserved2        = regs[7];
                s->reserved3        = regs[8];
                s->module0_lifespan = regs[9];
                s->module1_lifespan = regs[10];
                s->aqi              = regs[11];

                printf(" Device %2d %s\n", devices[i].id, devices[i].ip ? devices[i].ip : "??");

                // Register map (0-based) from Belimo EXT-KA-SQ100 docs
                printf("%5u     |   PM2.5       |   %0.1f\n", regs[0], (float)regs[0]);
                printf("%5u     |   Tvoc        |   %0.1f\n", regs[1], (float)regs[1]);
                printf("%5u     |   Temperature |   %0.1f°C\n", regs[2], s->temperature);  // (regs[2] / 10.0f) - 273.15f); // regs[2], (float)regs[2] * 0.1f,
                printf("%5u     |   Humidty     |   %0.1f%%\n", regs[3], s->humidity);   // (float)regs[3]); //val / 10.0f);
                printf("%5u     |   Co2         |   %0.1f\n", regs[4], (float)regs[4]);
                printf("%5u     |   PM10        |   %0.1f\n", regs[5], (float)regs[5]);
                printf("%5u     |   Reserverd\n", regs[6]);
                printf("%5u     |   Reserverd\n", regs[7]);
                printf("%5u     |   Reserverd\n", regs[8]);
                printf("%5u     |   module 0 lifespan\n", regs[9]);
                printf("%5u     |   module 1 lifespan\n", regs[10]);
                printf("%5u     |   AQI\n", regs[11]);




                printf("---------------------------------------------------------\n\n");

            } 
            else if (nb >= 0) 
            {
                 fprintf(stderr, "[READER] Device %d → incomplete read (%d regs)\n", devices[i].id, nb);
            }
            else 
            {
                fprintf(stderr, "[READER] Device %d → read failed\n", devices[i].id);
            }
        }

        if (sensor_count > 0)
        {
            data_ready = true;
            printf("--->Collected %d / %d sensors\n\n", sensor_count, total_devices);
        }
        else
        {
            data_ready = false;
            printf("--->No valid sensor data this cycle\n");
        }

        pthread_mutex_unlock(&data_mutex);

        sleep(10);
    }

    printf("[READER] Thread exiting\n\n");
    return NULL;
}

void *mqtt_thread(void *arg) 
{
    (void)arg;
    printf("[MQTT] Thread started\n\n");

    MQTTClient client = {0};
    bool connected = false;
    int seq = 0;

    time_t last_successful_publish = 0;	// last time we successfully sent
    time_t last_publish_attempt   = 0;	// last time we tired (success or fail)
    time_t last_reconnect = 0;
    time_t last_status    = 0;
    time_t last_store_attempt = 0;

    if (MQTT_Init(&client) != 0) 
    {
        fprintf(stderr, "[MQTT] Init failed\n");
        return NULL;
    }

    while (running) 
    {
        time_t now = time(NULL);

        // Reconnect only when NOT connected
        if (!connected && (now - last_reconnect >= RECONNECT_INTERVAL_SEC))
        {
            printf("[MQTT] Attempting reconnect...\n");
            last_reconnect = now;

            if (MQTT_Connect(&client, MQTT_USERNAME, MQTT_PASSWORD) == 0)
            {
                connected = true;
                // printf("[MQTT] Connected\n");

                // Forward only once after successful reconnect
                forward_stored_messages(&client);
            }
            else
            {
                fprintf(stderr, "[MQTT] Connect failed – will retry in %d sec\n", RECONNECT_INTERVAL_SEC);
            }
        }

        // Publish logic
        bool should_publish = false;

        pthread_mutex_lock(&data_mutex);
        if (data_ready && (now - last_publish >= PUBLISH_INTERVAL_SEC)) 
        {
            should_publish = true;
           // data_ready = false;
        }

        pthread_mutex_unlock(&data_mutex);

        if (should_publish) 
        {
            char json[2048] = {0};

            pthread_mutex_lock(&data_mutex);
            createMainPkt_B(json, ++seq, now, sensors, sensor_count);
            pthread_mutex_unlock(&data_mutex);

            printf("[MQTT] Publishing seq=%d (%d sensors)... ", seq, sensor_count);

            if (MQTT_Publish(&client, json, MQTT_TOPIC) == 0) 
            {
                last_publish = now;
                printf("OK\n");
		// Success → we can consume the data now
                pthread_mutex_lock(&data_mutex);
                data_ready = false;
                pthread_mutex_unlock(&data_mutex);
            }
            else
            {
                fprintf(stderr, "FAILED → queued\n");
		// Store only if 3 minutes passed since last store
                if (now - last_store_attempt >= PUBLISH_INTERVAL_SEC)
                {
                    last_store_attempt = now;
                    printf("[MQTT] Storing data locally (offline mode)...\n");
                    // store_message(MQTT_TOPIC, json);   // already called inside MQTT_Publish on failure
                }

                connected = false;  // force reconnect next time
            }
        }

        // Status log
        if (now - last_status >= STATUS_LOG_INTERVAL_SEC)
        {
            char timestr[32];
            strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", localtime(&now));
            printf("[STATUS] %s | MQTT=%s | data_ready=%d | last_pub %ld s ago | seq=%d\n",
                   timestr,
                   connected ? "connected" : "disconnected",
                   data_ready,
                   now - last_publish,
                   seq);
            last_status = now;
        }

        sleep(5);  // fast heartbeat → quick reaction to disconnects
    }

    if (connected)
    {
        MQTT_Disconnect(&client);
    }

    printf("[MQTT] Thread exiting\n");
    return NULL;
}

int main(void) 
{
    signal(SIGINT,  sig_handler);
    signal(SIGTERM, sig_handler);

    if (read_devices() != 0) 
    {
        fprintf(stderr, "Failed to load device configuration\n");
        return 1;
    }

    printf("\n");
    printf("   Belimo IAQ ---> Zedbee MQTT Gateway         \n");
    printf("   Started: %s                       \n\n", __TIME__);


    pthread_t reader_tid, mqtt_tid;

    if (pthread_create(&reader_tid, NULL, sensor_reader_thread, NULL) != 0) 
    {
        perror("Cannot create reader thread");
        return 1;
    }

    if (pthread_create(&mqtt_tid, NULL, mqtt_thread, NULL) != 0) 
    {
        perror("Cannot create MQTT thread");
        return 1;
    }

    pthread_join(reader_tid, NULL);
    pthread_join(mqtt_tid, NULL);

    for (int i = 0; i < total_devices; i++) 
    {
        free(devices[i].ip);
        devices[i].ip = NULL;
    }

    printf("\nGateway shutdown complete.\n");
    return 0;
}
