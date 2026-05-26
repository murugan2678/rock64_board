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

#define READ_INTERVAL 10
#define PUBLISH_INTERVAL 180

#define MQTT_USERNAME "DEV_BZHEZISEWY"
#define MQTT_PASSWORD "Yrzp62Nu20H0" // "UUOuKQvTSUtv" // this for main cloude Mqtt password ---> "UUOuKQvTSUtv"     , // this for testing cloude Mqtt password ---> "Yrzp62Nu20H0"
#define MQTT_TOPIC "/BZHEZISEWY/device/ZBDID7E8A7A49430C/msgs/Gateway/1/101"
// #define MQTT_TOPIC "/BZHEZISEWY/device/ZBDID7AC0724C13D0/msgs/Gateway/1/101"

volatile sig_atomic_t running = 1;
MQTTClient mqtt_client;
time_t last_publish = 0;
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

static void sig_handler(int sig) { running = 0; }

// Float conversion functions (keep your existing ones)
// Elmeasure Energy meter for CDAB converstion for reg[0] ===> 16bit and reg[1] ===> 16bit
float float_cdab(uint16_t r1, uint16_t r2)
{
    uint32_t temp = ((uint32_t)r2 << 16) | r1;
    float f;
    memcpy(&f, &temp, 4);
    return f;
}

// Assign parameter
void assign_parameter(EnergyMeter_Data *enm, const char *param, float raw_val)
{
  float final_value = raw_val;

  if (strcmp(param, "power") == 0 ||
      strcmp(param, "voltage") == 0 ||
      strcmp(param, "energy_eb") == 0 ||
      strcmp(param, "energy_dg") == 0
      )
  {
    final_value = raw_val / 1000.0f;
  }
  else if (strcmp(param, "powerfactor") == 0)
  {
    final_value = raw_val; // * -1;
  }

  // Assign to structure
    if (strcmp(param, "power") == 0) enm->power = final_value;
    else if (strcmp(param, "powerfactor") == 0) enm->powerfactor = final_value;
    else if (strcmp(param, "voltage") == 0) enm->voltage = final_value;
    else if (strcmp(param, "voltage_ry") == 0) enm->voltage_ry = final_value;
    else if (strcmp(param, "voltage_yb") == 0) enm->voltage_yb = final_value;
    else if (strcmp(param, "voltage_br") == 0) enm->voltage_br = final_value;
    else if (strcmp(param, "voltage_in") == 0) enm->voltage_in = final_value;
    else if (strcmp(param, "voltage_r") == 0) enm->voltage_r = final_value;
    else if (strcmp(param, "voltage_y") == 0) enm->voltage_y = final_value;
    else if (strcmp(param, "voltage_b") == 0) enm->voltage_b = final_value;
    else if (strcmp(param, "current") == 0) enm->current = final_value;
    else if (strcmp(param, "current_r") == 0) enm->current_r = final_value;
    else if (strcmp(param, "current_y") == 0) enm->current_y = final_value;
    else if (strcmp(param, "current_b") == 0) enm->current_b = final_value;
    else if (strcmp(param, "frequency") == 0) enm->frequency = final_value;
    else if (strcmp(param, "energy_eb") == 0) enm->energy_eb = final_value;
    else if (strcmp(param, "energy_dg") == 0) enm->energy_dg = final_value;
}

// ====================== READER THREAD ======================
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
        printf(" Energy Meter Readings - %s\n", ts);
        printf("====================================================\n\n");

        int success_count = 0;

        for (int i = 0; i < total_devices && running; i++)
        {
            DeviceInfo *dev = &devices[i];
            EnergyMeter_Data *enm = &enemt[dev->slave_id];

            printf("----------------------------------------------------\n");
            printf("Slave ID : %d | IP: %s\n", dev->slave_id, dev->ip);
            printf("----------------------------------------------------\n");

            int slave_success = 0;

            pthread_mutex_lock(&data_mutex);

            for (int r = 0; r < total_registers; r++)
            {
                uint16_t regs[2] = {0};

                DeviceInfo temp_dev = *dev;
                temp_dev.start_address = reg_info[r].reg;
                temp_dev.quantity = 2;

                int nb = read_energymeter_registers(&temp_dev, regs, 2);

                if (nb == 2)
                {
                    float value = float_cdab(regs[0], regs[1]);
                    float final_value = value;

                    assign_parameter(enm, reg_info[r].parameter, final_value);

                    printf("%-15s : %.3f\n", reg_info[r].parameter, final_value);
                    slave_success++;
                }
                else
                {
                    printf("%-15s : Read Failed\n", reg_info[r].parameter);
                }

                usleep(100000);  // 100ms delay between registers
            }

            pthread_mutex_unlock(&data_mutex);

            if (slave_success > 0)
	    {
	      success_count++;
	    }

            printf("Success: %d/%d parameters\n", slave_success, total_registers);
            printf("----------------------------------------------------\n\n");

            usleep(200000);
        }

        printf("Total Success Slaves : %d / %d\n", success_count, total_devices);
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

    printf("\n=======================================\n");
    printf(" Energy meter Elmeasure Modbus Reader\n");
    printf("=======================================\n\n");

    if (read_devices() != 0 || read_registers() != 0)
    {
        return 1;
    }

    if (MQTT_Init(&mqtt_client) != 0)
    {
        return 1;
    }

    MQTT_Connect(&mqtt_client, MQTT_USERNAME, MQTT_PASSWORD);

    pthread_t reader_tid;
    pthread_create(&reader_tid, NULL, energymeter_reader_thread, NULL);
    pthread_join(reader_tid, NULL);

    MQTT_Disconnect(&mqtt_client);

    for (int i = 0; i < total_devices; i++)
    {
        free(devices[i].ip);
    }

    printf("\nProgram Shutdown Complete.\n");
    return 0;
}
