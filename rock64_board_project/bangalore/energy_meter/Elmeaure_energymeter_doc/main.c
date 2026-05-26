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
#include "energy_meter_data_read.h"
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

void assign_parameter(EnergyMeter_Data *enm, const char *param, float val)
{
    if (strcmp(param, "power") == 0)        enm->power = val;
    else if (strcmp(param, "powerfactor") == 0) enm->powerfactor = val;
    else if (strcmp(param, "voltage") == 0)     enm->voltage = val;
    else if (strcmp(param, "voltage_ry") == 0)  enm->voltage_ry = val;
    else if (strcmp(param, "voltage_yb") == 0)  enm->voltage_yb = val;
    else if (strcmp(param, "voltage_br") == 0)  enm->voltage_br = val;
    else if (strcmp(param, "voltage_in") == 0)  enm->voltage_in = val;
    else if (strcmp(param, "voltage_r") == 0)   enm->voltage_r = val;
    else if (strcmp(param, "voltage_y") == 0)   enm->voltage_y = val;
    else if (strcmp(param, "voltage_b") == 0)   enm->voltage_b = val;
    else if (strcmp(param, "current") == 0)     enm->current = val;
    else if (strcmp(param, "current_r") == 0)   enm->current_r = val;
    else if (strcmp(param, "current_y") == 0)   enm->current_y = val;
    else if (strcmp(param, "current_b") == 0)   enm->current_b = val;
    else if (strcmp(param, "frequency") == 0)   enm->frequency = val;
    else if (strcmp(param, "energy_eb") == 0)   enm->energy_eb = val;
    else if (strcmp(param, "energy_dg") == 0)   enm->energy_dg = val;
}
// ====================== Energy Meter READER THREAD ======================
void *energymeter_reader_thread(void *arg)
{
    (void)arg;
    printf("[Energy Meter Reader] Started - Reading every %d seconds\n\n", READ_INTERVAL);

    while (running)
    {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

        printf("====================================================\n");
        printf(" Energy Meter Elmeasure Readings - %s\n", ts);
        printf("====================================================\n\n");

        int success_count = 0;

        for (int i = 0; i < total_devices && running; i++)
        {
            uint16_t regs[MAX_REGS] = {0};
            DeviceInfo *dev = &devices[i];

            printf("----------------------------------------------------\n");
            printf("Slave ID : %d | IP: %s | Start: %d | Qty: %d\n",
                   dev->slave_id, dev->ip, dev->start_address, dev->quantity);
            printf("----------------------------------------------------\n");

            int nb = read_energymeter_registers(dev, regs, MAX_REGS);

            if (nb > 0)
            {
                success_count++;
                printf("STATUS : SUCCESS (Read %d registers)\n\n", nb);

                EnergyMeter_Data *enm = &enemt[dev->slave_id];

                pthread_mutex_lock(&data_mutex);

                for (int r = 0; r < total_registers; r++)
                {
                    int reg_addr = reg_info[r].reg;
                    int offset = reg_info[r].offset;

                    if (offset + 1 >= nb) continue;  // Out of range

                    float value = float_cdab(regs[offset], regs[offset + 1]);
                    float final_value = value;

                    // Apply scaling
                    if (strcmp(reg_info[r].parameter, "power") == 0 ||
                        strcmp(reg_info[r].parameter, "voltage") == 0 ||
                        strcmp(reg_info[r].parameter, "current") == 0 ||
                        strcmp(reg_info[r].parameter, "energy_eb") == 0 ||
                        strcmp(reg_info[r].parameter, "energy_dg") == 0)
                    {
                        final_value = value / 1000.0f;
                    }
                    else if (strcmp(reg_info[r].parameter, "powerfactor") == 0)
                    {
                        final_value = value;  // adjust sign if needed
                    }

                    // Store in structure
                    assign_parameter(enm, reg_info[r].parameter, final_value);

                    printf("%-15s : %.3f\n", reg_info[r].parameter, final_value);
                }

                pthread_mutex_unlock(&data_mutex);

                log_data("Slave=%d Read Success - %d params", dev->slave_id, total_registers);
            }
            else
            {
                printf("STATUS : FAILED\n");
                log_error("Modbus Read Failed - Slave=%d", dev->slave_id);
            }

            printf("----------------------------------------------------\n\n");
            usleep(300000);  // 300ms delay between slaves
        }

        printf("SUCCESS COUNT : %d / %d\n", success_count, total_devices);
        printf("====================================================\n\n");

        // MQTT Publish logic remains same...
        if ((now - last_publish) >= PUBLISH_INTERVAL)
        {
            char json_buf[BUFFER_SIZE];

            createMainPkt_energy(json_buf, now);

            printf(">>> MQTT PUBLISH STARTED\n");
            printf("TOPIC : %s\n", MQTT_TOPIC);
            printf("JSON  : %s\n\n", json_buf);

            log_data("MQTT Publish\n");
            log_data("Topic : %s\n", MQTT_TOPIC);
            log_data("JSON  : %s\n", json_buf);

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
  printf("   Energy meter Elmeasure Modbus Reader (Console Mode)\n");
  printf("   Started: %s\n", __TIME__);
  printf("=======================================\n\n");

  if (read_devices() != 0)
  {
    fprintf(stderr, "Failed to load device.csv\n");
    return 1;
  }
  if (read_registers() != 0)
  {
    fprintf(stderr, "Failed to load register.csv\n");
    return 1;
  }

  if (MQTT_Init(&mqtt_client) != 0)
  {
    return 1;
  }
  MQTT_Connect(&mqtt_client, MQTT_USERNAME, MQTT_PASSWORD);

  pthread_t reader_tid;
  if (pthread_create(&reader_tid, NULL, energymeter_reader_thread, NULL) != 0)
  {
    perror("Failed to create Energy meter Reader thread");
    return 1;
  }

  pthread_join(reader_tid, NULL);

  MQTT_Disconnect(&mqtt_client);

  // Cleanup
  for (int i = 0; i < total_devices; i++)
  {
    free(devices[i].ip);
  }

  printf("\nEnergy meter Reader shutdown complete.\n");
  return 0;
}

