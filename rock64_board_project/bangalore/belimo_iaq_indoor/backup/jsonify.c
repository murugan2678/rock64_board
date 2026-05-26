#include "jsonify.h"
#include "boodskap.h"
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <stdio.h>



#define B_CUSTOMER_ID   "ZBCID00016"
#define B_TENANT_ID     "ZBTID0001"
#define B_DEVICE_ID     "ZBDID02BA86068689" //"ZBDID02BA2CA259E4"
#define BUFFER_SIZE     2048


void createTestPkt(char *buffer)
{
    cJSON *json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "name", "John Doe");
    cJSON_AddNumberToObject(json, "age", 30);
    cJSON_AddStringToObject(json, "email", "john.doe@example.com");

    char *json_str  =   cJSON_PrintUnformatted(json);

    //  char *strncpy(char *dest, const char *src, size_t n);
    strncpy(buffer, json_str, BUFFER_SIZE - 1);
    buffer[BUFFER_SIZE - 1] = '\0';
    
    free(json_str);
    cJSON_Delete(json);
}

void createMainPkt_B(char * buffer, int seq, time_t current_time, BelimoIAQ_Data *sensor_data, int sensor_count)
{
    cJSON *json = cJSON_CreateObject();
    char message[25];

    //  int sprintf(char *str, const char *format, ...);
    sprintf(message, "%ld000", current_time);

    cJSON_AddStringToObject(json, "timestamp", message);
    cJSON_AddStringToObject(json, "customerid", B_CUSTOMER_ID);
    cJSON_AddStringToObject(json, "tenantid", B_TENANT_ID);
    cJSON_AddStringToObject(json, "deviceid", B_DEVICE_ID);
    cJSON_AddStringToObject(json, "datatype", "metdata");
    cJSON_AddStringToObject(json, "datamode", "monitoring");

    cJSON *data_array   =   cJSON_CreateArray();

    cJSON_AddItemToObject(json, "equipment", data_array);
    for (int i = 0; i < sensor_count; i++)
    {
        B_sensor(data_array, i, &sensor_data[i], current_time, NULL);
    }

    cJSON_PrintPreallocated(json, buffer, BUFFER_SIZE, 0);
    cJSON_Delete(json);
}