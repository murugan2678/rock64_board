#ifndef _JSONIFY_H
#define _JSONIFY_H
#include "cjson/cJSON.h"
#include "config.h"
#include <time.h>

void createMainPkt_B(char *buffer, int seq, time_t current_time, FlowMeter_Data *sensor_data, int sensor_count);

#endif
