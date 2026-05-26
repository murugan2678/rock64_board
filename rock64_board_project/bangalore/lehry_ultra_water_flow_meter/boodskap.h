#ifndef _BOODSKAP_H
#define _BOODSKAP_H
#include "config.h"
#include "cjson/cJSON.h"
#include <time.h>

void B_sensor(cJSON *root, uint8_t id, FlowMeter_Data *flow, time_t timestamp, char *id_str);

#endif
