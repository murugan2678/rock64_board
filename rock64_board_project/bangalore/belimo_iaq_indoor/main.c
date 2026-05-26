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

//  this for mqtt topic 
#define MQTT_TOPIC       "/BZHEZISEWY/device/ZBDID02BA86068689/msgs/Gateway/1/101"
#define MQTT_USERNAME    "DEV_BZHEZISEWY"  // mqtt username
#define MQTT_PASSWORD    "Yrzp62Nu20H0" // mqtt password. zedbee.io ---> "UUOuKQvTSUtv".  vdev.iitmrp ---> "Yrzp62Nu20H0"


#define BUF_SIZE 2048  // buffer size
#define PUBLISH_INTERVAL  180	// publish interval time 180 seconds means ---> 3 minutes.

//  the shutdown a program.
volatile sig_atomic_t running = 1;

//  pthread create 
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

//  belimoIaq sensor structures 
BelimoIAQ_Data sensors[MAX_DEVICES];
int sensor_count = 0;
bool data_ready = false;

//  sigint handler.
static void sig_handler(int sig) 
{
    running = 0;
}

//  sensor read
void *sensor_reader_thread(void *arg) 
{
    (void)arg;
    printf("[READER] Thread started – reading every 60s\n");

    //  while run the program 1. keep on running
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
	    usleep(200000);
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
    printf("[MQTT] Thread started\n");

    MQTTClient client = NULL;
    if (MQTT_Init(&client) != 0) 
    {
        fprintf(stderr, "[MQTT] Client creation failed\n");
        return NULL;
    }

    while (running)
    {
        // Try reconnect if not connected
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

        // Always try to publish latest data (even if recently disconnected)
        char json_buffer[BUF_SIZE] = {0};

        pthread_mutex_lock(&data_mutex);
        int count = sensor_count;
        BelimoIAQ_Data local_data[MAX_DEVICES];

        if (count > 0)
       	{
            memcpy(local_data, sensors, sizeof(BelimoIAQ_Data) * count);
        }
        pthread_mutex_unlock(&data_mutex);

        if (count > 0)
        {
            static int seq = 0;
            seq++;

            time_t now = time(NULL);
            createMainPkt_B(json_buffer, seq, now, local_data, count);

            printf("Attempting publish of new data...\n");
            if (MQTT_Publish(&client, json_buffer, MQTT_TOPIC) != 0) 
	    {
                printf("Publish failed → message stored locally\n");
            }
	    else {
                printf("Publish succeeded\n");
            }
        }
        else
        {
            printf("No new sensor data to publish this cycle\n");
        }

        // Process network / keep-alive (important!)
        MQTTClient_yield();

        // Wait ~3 minutes between cycles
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

/* void *mqtt_thread(void *arg) 
{
    (void)arg;
    printf("[MQTT] Thread started\n\n");

    int seq = 0;
    MQTTClient client;
    int connected = 0; 

    time_t last_reconnect_attempt = 0;
    time_t last_forward_attempt = 0;

    if (MQTT_Init(&client) != 0) 
    {
        fprintf(stderr, "[MQTT] Init failed\n");
        return NULL;
    }

  //   mqtt connect 
    // int MQTTClient_connect(MQTTClient handle, MQTTClient_connectOptions * options)
    if (MQTT_Connect(&client, MQTT_USERNAME, MQTT_PASSWORD) == 0)
    {
      connected = 1;
      printf("MQTT connection successful\n");
    }
    else
    {
      fprintf(stderr, "MQTT connection failed\n");
    }


    time_t last_log_time = time(NULL);

    while (running) 
    {
        time_t current_time = time(NULL);

	if (current_time - last_log_time >= 30)
	{
	  printf("Mqtt thread is active. current time : %s", ctime(&current_time));
	  last_log_time = current_time;
	}

        // Attempt reconnection if not connected
        if (!connected && (current_time - last_reconnect_attempt >= 5))
        {
            printf("MQTT Attempting reconnect...\n");

	    MQTTClient_destroy(&client);   // <-- ADD THIS

	    if (MQTT_Init(&client) != 0)
	    {
	      fprintf(stderr, "Failed to reinitialize MQTT client\n");
	      last_reconnect_attempt = current_time;
	      sleep(5);
	      continue;
	    }

            if (MQTT_Connect(&client, MQTT_USERNAME, MQTT_PASSWORD) == 0)
            {
                connected = 1;
		printf("MQTT reconnected successfully\n");
            }
            else
            {
	      fprintf(stderr, "MQTT reconnection failed\n");
      	      last_reconnect_attempt = current_time;
            }
        }

	// forward stored message if connected
	// if (connected && (current_time - last_forward_attempt >= 30))
//	{
//	  forward_stored_messages(&client);
//	  last_forward_attempt = current_time;
//	} 

	char json_buffer[BUF_SIZE];

	pthread_mutex_lock(&data_mutex);

	int local_count = sensor_count;
	BelimoIAQ_Data local_sensors[MAX_DEVICES];
	memcpy(local_sensors, sensors, sizeof(BelimoIAQ_Data) * local_count);

        pthread_mutex_unlock(&data_mutex);


        //  createMainPkt_B(json_buffer, ++seq, current_time, sensors, sensor_count);

	if (local_count > 0 && connected)
	{
	  createMainPkt_B(json_buffer, ++seq, current_time, local_sensors, local_count);
	  
	  if (MQTT_Publish(&client, json_buffer, MQTT_TOPIC) != 0) 
	  {
	    printf("Publish failed...\n");
	    connected = 0;
	  }
	}
        //  sleep(PUBLISH_INTERVAL);
	for (int i = 0; i < PUBLISH_INTERVAL && running; i++)
	{
	  MQTTClient_yield();
	  sleep(1);
	}
    }

    if (connected)
    {
        MQTT_Disconnect(&client);
    }

    return NULL;
}*/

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
