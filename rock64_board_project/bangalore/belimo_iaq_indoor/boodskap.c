#include "boodskap.h"

uint16_t sen_iaq_id[] = {469, 470, 471, 472, 473};

static char message[300];

void B_sensor(cJSON *root, uint8_t id, BelimoIAQ_Data *iaq_sen, time_t tiemstamp, char *id_str)
{
   if (id >= sizeof(sen_iaq_id)/sizeof(sen_iaq_id[0])) 
   {
     fprintf(stderr, "Sensor ID %d out of range (max %zu)\n", id, sizeof(sen_iaq_id)/sizeof(sen_iaq_id[0])-1);
     return;
   }
   cJSON *json = cJSON_CreateObject();
        
    //  int snprintf(char *str, size_t size, const char *format, ...);
    snprintf(message, sizeof(message), "ZBEID%04d", sen_iaq_id[id]);
    cJSON_AddStringToObject(json, "id", message);

    sprintf(message, "%d", iaq_sen->pm2_5);
    cJSON_AddStringToObject(json, "pmtwofive", message);

    sprintf(message, "%d", iaq_sen->tvoc);
    cJSON_AddStringToObject(json, "tvoc", message);
        
    sprintf(message, "%.1f", iaq_sen->temperature);
    cJSON_AddStringToObject(json, "temp", message);

    sprintf(message, "%.1f", iaq_sen->humidity);
    cJSON_AddStringToObject(json, "hum", message);

    sprintf(message, "%d", iaq_sen->co2);
    cJSON_AddStringToObject(json, "cotwo", message);

    sprintf(message, "%d", iaq_sen->pm10);
    cJSON_AddStringToObject(json, "pmten", message);

    cJSON_AddItemToArray(root, json);
    
}
