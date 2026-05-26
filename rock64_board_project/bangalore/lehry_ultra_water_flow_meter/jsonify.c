#include "jsonify.h"
#include "boodskap.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

#define B_CUSTOMER_ID "ZBCID00016"
#define B_TENANT_ID "ZBTID0001"
#define B_DEVICE_ID "ZBDID02BA86068689"
#define BUFFER_SIZE 2048

void createMainPkt_B(char *buffer, int seq, time_t current_time, FlowMeter_Data *sensor_data, int sensor_count)
{
    cJSON *json = cJSON_CreateObject();
    char ts[25];
    sprintf(ts, "%ld000", current_time);

    cJSON_AddStringToObject(json, "timestamp", ts);
    cJSON_AddStringToObject(json, "customerid", B_CUSTOMER_ID);
    cJSON_AddStringToObject(json, "tenantid", B_TENANT_ID);
    cJSON_AddStringToObject(json, "deviceid", B_DEVICE_ID);
    cJSON_AddStringToObject(json, "datatype", "metdata");
    cJSON_AddStringToObject(json, "datamode", "monitoring");

    cJSON *data_array = cJSON_CreateArray();
    cJSON_AddItemToObject(json, "equipment", data_array);

    for (int i = 0; i < sensor_count; i++) 
    {
        B_sensor(data_array, i, &sensor_data[i], current_time, NULL);
    }

    cJSON_PrintPreallocated(json, buffer, BUFFER_SIZE, 0);
    cJSON_Delete(json);
}
