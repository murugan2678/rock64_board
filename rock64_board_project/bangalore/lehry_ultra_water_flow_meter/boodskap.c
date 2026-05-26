#include "boodskap.h"
#include <stdio.h>
#include <string.h>

uint16_t sen_iaq_id[] = {469, 470, 471, 472, 473};

static char message[300];

void B_sensor(cJSON *root, uint8_t id, FlowMeter_Data *flow, time_t timestamp, char *id_str)
{
    if (id >= sizeof(sen_iaq_id)/sizeof(sen_iaq_id[0])) return;

    cJSON *json = cJSON_CreateObject();

    snprintf(message, sizeof(message), "ZBEID%04d", sen_iaq_id[id]);
    cJSON_AddStringToObject(json, "id", message);

    sprintf(message, "%.3f", flow->totalflow);
    cJSON_AddStringToObject(json, "totalflow", message);

    sprintf(message, "%.3f", flow->flowrate);
    cJSON_AddStringToObject(json, "flowrate", message);

    sprintf(message, "%.1f", flow->temp);
    cJSON_AddStringToObject(json, "temp", message);

    sprintf(message, "%.1f", flow->density);
    cJSON_AddStringToObject(json, "density", message);

    cJSON_AddItemToArray(root, json);
}
