#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>
#include "config.h"
#include "flow_meter_data_read.h"
#include "jsonify.h"
#include "mqtt.h"

#define READ_INTERVAL 10  // seconds
#define PUBLISH_INTERVAL  180   // 3 minutes

#define MQTT_USERNAME "DEV_BZHEZISEWY"  // Mqtt username ---> "DEV_BZHEZISEWY"
#define MQTT_PASSWORD "UUOuKQvTSUtv"    // this for main cloude Mqtt password ---> "UUOuKQvTSUtv"     , // this for testing cloude Mqtt password ---> "Yrzp62Nu20H0"
#define MQTT_TOPIC "/BZHEZISEWY/device/ZBDID7AC0724C13D0/msgs/Gateway/1/101"

volatile sig_atomic_t running = 1;
MQTTClient mqtt_client;
time_t last_publish = 0;

pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

// Signal Handler
static void sig_handler(int sig)
{
    running = 0;
}

/* float convert_abcd_to_float(uint16_t reg1, uint16_t reg2)
{
    uint32_t combined;
    float value;

    combined = ((uint32_t)reg2 << 16) | reg1;

    memcpy(&value, &combined, sizeof(value));

    return value;
} */

float float_abcd(uint16_t r1, uint16_t r2)
{
    uint32_t temp = ((uint32_t)r1 << 16) | r2;
    float f;
    memcpy(&f, &temp, 4);
    return f;
}

float float_badc(uint16_t r1, uint16_t r2)
{
    uint32_t temp =
        ((r1 & 0x00FF) << 24) |
        ((r1 & 0xFF00) << 8 ) |
        ((r2 & 0x00FF) << 8 ) |
        ((r2 & 0xFF00) >> 8 );

    float f;
    memcpy(&f, &temp, 4);
    return f;
}


// =================  This correct converstion for flow meter float cdab ============ 
float float_cdab(uint16_t r1, uint16_t r2)
{
    uint32_t temp = ((uint32_t)r2 << 16) | r1;
    float f;
    memcpy(&f, &temp, 4);
    return f;
}

float float_dcba(uint16_t r1, uint16_t r2)
{
    uint32_t temp =
        ((r2 & 0x00FF) << 24) |
        ((r2 & 0xFF00) << 8 ) |
        ((r1 & 0x00FF) << 8 ) |
        ((r1 & 0xFF00) >> 8 );

    float f;
    memcpy(&f, &temp, 4);
    return f;
}
 

// ====================== VFD READER THREAD ======================
void *flowmeter_reader_thread(void *arg)
{
    (void)arg;
    printf("[flowmeter Reader] Started - Reading every %d seconds\n\n", READ_INTERVAL);

    while (running)
    {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

        printf("===========================================\n");
        printf(" flowmeter Readings ─ %s\n", ts);
        printf("===========================================\n\n");

        int success_count = 0;

        for (int i = 0; i < total_devices && running; i++)
        {
            uint16_t regs[MAX_REGS] = {0};
            DeviceInfo *dev = &devices[i];

            printf("Slave %-2d | Addr %-4d | Qty %-2d | FC %d ...\n", dev->slave_id, dev->start_address, dev->quantity, dev->function_code);

            int nb = read_flowmeter_registers(dev, regs, MAX_REGS);
            usleep(200000);

	    if (nb > 0)
	    {
	      success_count++;

	      pthread_mutex_lock(&data_mutex);
	      int idx = (dev->slave_id == 201) ? 1 : 2;
              FlowMeter_Data *flm = &flowmt[idx];

	      if (dev->slave_id == 201 || dev->slave_id == 202)
	      {
		if (dev->start_address == 2006)
		{
		  flm->mass_flow = float_cdab(regs[0], regs[1]);
		}
		else if (dev->start_address == 2014)
		{
		  flm->density = float_cdab(regs[0], regs[1]);
		}
		else if (dev->start_address == 2016)
		{
		  flm->temp = float_cdab(regs[0], regs[1]);
		}
		else if (dev->start_address == 2609)
		{
		  flm->reset_allTotal = float_cdab(regs[0], regs[1]);
		}
	      }
	    }
	    pthread_mutex_unlock(&data_mutex);

            if (nb > 0)
            {
                printf("Success: Read %d registers\n", nb);

                // === Print All Raw Registers First ===
                printf("   Raw Data: ");
                for (int j = 0; j < nb; j++)
	       	{
                    printf("[%d]=%-5d \n", j, regs[j]);
                }
                printf("\n\n");

		// === Slave 201 ===
		if (dev->slave_id == 201)
		{
		  if (dev->start_address == 2006)
		  {
		    printf("------- slave id 201 -------\n");
		    printf("   mass flow    : %d\n", regs[0]);
		    printf("   mass flow    : %d\n", regs[1]);

		    float mass_flow = float_cdab(regs[0], regs[1]);
		    printf("   Mass Flow float value : %.3f\n", mass_flow);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("------- slave id 201 -------\n");
		    log_data("   mass flow    : %d\n", regs[0]);
		    log_data("   mass flow    : %d\n", regs[1]);
		    log_data("   Mass Flow float value : %.3f\n", mass_flow);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		   // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		   // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		   // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }

		  if (dev->start_address == 2014)
		  {
		    printf("   Density     : %d\n", regs[0]);
		    printf("   Density     : %d\n", regs[1]);

		    float density = float_cdab(regs[0], regs[1]);
		    printf("   Density float value : %.3f\n", density);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("   Density     : %d\n", regs[0]);
		    log_data("   Density     : %d\n", regs[1]);
		    log_data("   Density float value : %.3f\n", density);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		    // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		    // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }

		  if (dev->start_address == 2016)
		  {
		    printf("   temperature     : %d\n", regs[0]);
		    printf("   temperature     : %d\n", regs[1]);

		    // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		    // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		    // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));

		    float temperature = float_cdab(regs[0], regs[1]);
	            printf("   Temperature float value : %.3f\n", temperature);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("   temperature     : %d\n", regs[0]);
		    log_data("   temperature     : %d\n", regs[1]);
	            log_data("   Temperature float value : %.3f\n", temperature);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));
		  }

		  if (dev->start_address == 2609)
		  {
		    printf("   reset all total : %d\n", regs[0]);
		    printf("   reset all total : %d\n", regs[1]);

		    float reset = float_cdab(regs[0], regs[1]);
	            printf("   reset all total float value : %.3f\n", reset);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("   reset all total : %d\n", regs[0]);
		    log_data("   reset all total : %d\n", regs[1]);
	            log_data("   reset all total float value : %.3f\n", reset);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		   // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		   // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		   // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }

      		  printf("-----------------------------------\n");
                }
		printf("\n");

                // === Slave 202 ===

                
                if (dev->slave_id == 202)
                {
		  if (dev->start_address == 2006)
		  {
		    printf("------- slave id 202 -------\n");
                    printf("   mass flow    : %d\n", regs[0]);
                    printf("   mass flow    : %d\n", regs[1]);


		    float mass_flow = float_cdab(regs[0], regs[1]);
		    printf("   Mass Flow float value : %.3f\n", mass_flow);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));


		    log_data("------- slave id 202 -------\n");
		    log_data("   mass flow    : %d\n", regs[0]);
		    log_data("   mass flow    : %d\n", regs[1]);
		    log_data("   Mass Flow float value : %.3f\n", mass_flow);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));
		  }

		  if (dev->start_address == 2014)
		  {
		    printf("   Density     : %d\n", regs[0]);
		    printf("   Density     : %d\n", regs[1]);


		    float density = float_cdab(regs[0], regs[1]);
		    printf("   Density float value : %.3f\n", density);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("   Density     : %d\n", regs[0]);
		    log_data("   Density     : %d\n", regs[1]);
		    log_data("   Density float value : %.3f\n", density);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));
	      	  }

		  if (dev->start_address == 2016)
		  {
		    printf("   temperature     : %d\n", regs[0]);
		    printf("   temperature     : %d\n", regs[1]);

		    float temperature = float_cdab(regs[0], regs[1]);
	            printf("   Temperature float value : %.3f\n", temperature);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("   temperature     : %d\n", regs[0]);
		    log_data("   temperature     : %d\n", regs[1]);
	            log_data("   Temperature float value : %.3f\n", temperature);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));
	      	  }

		  if (dev->start_address == 2609)
		  {
		    printf("   reset all total : %d\n", regs[0]);
		    printf("   reset all total : %d\n", regs[1]);

		    float reset = float_cdab(regs[0], regs[1]);
	            printf("   reset all total float value : %.3f\n", reset);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		    log_data("   reset all total : %d\n", regs[0]);
		    log_data("   reset all total : %d\n", regs[1]);
	            log_data("   reset all total float value : %.3f\n", reset);
		    log_data("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));
		  }

		  printf("*********************************\n");
                }
		printf("\n");
            }
            else
            {
                printf(" Failed\n\n");
            }
        }

        printf("Success: %d / %d flow meter\n", success_count, total_devices);
        printf("===========================================\n\n");

	    // Publish every 3 minutes
    if (now - last_publish >= PUBLISH_INTERVAL)
    {
      char json_buf[BUFFER_SIZE];
      createMainPkt_flow(json_buf, now);

      printf(">>> Publishing Data (Every 3 Minutes)...\n");
      printf("Topic: %s\n", MQTT_TOPIC);
      printf("JSON: %s\n\n", json_buf);

      log_data(">>> Publishing Data (Every 3 Minutes)...\n");
      log_data("Topic: %s\n", MQTT_TOPIC);
      log_data("JSON: %s\n\n", json_buf);

      MQTT_Publish(&mqtt_client, json_buf, MQTT_TOPIC);
      last_publish = now;
    }

        sleep(READ_INTERVAL);
    }
    return NULL;
}




// ====================== MAIN ======================
int main(void)
{
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    printf("\n");
    printf("=======================================\n");
    printf("   Flow meter Modbus Reader (Console Mode)\n");
    printf("   Started: %s\n", __TIME__);
    printf("=======================================\n\n");

    if (read_devices() != 0)
    {
        fprintf(stderr, "Failed to load device.csv\n");
        return 1;
    }

    if (MQTT_Init(&mqtt_client) != 0)
    {
      return 1;
    }
    MQTT_Connect(&mqtt_client, MQTT_USERNAME, MQTT_PASSWORD);

    pthread_t reader_tid;
    if (pthread_create(&reader_tid, NULL, flowmeter_reader_thread, NULL) != 0)
    {
        perror("Failed to create Flow meter Reader thread");
        return 1;
    }

    pthread_join(reader_tid, NULL);

    MQTT_Disconnect(&mqtt_client);

    // Cleanup
    for (int i = 0; i < total_devices; i++)
    {
        free(devices[i].ip);
    }

    printf("\nFlow meter Reader shutdown complete.\n");
    return 0;
}

