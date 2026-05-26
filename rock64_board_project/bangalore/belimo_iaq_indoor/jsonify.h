#ifndef _JSONIFY_H
#define _JSONIFY_H

#include "cjson/cJSON.h"
#include "config.h"
#include <time.h>

//  create the json default in this function
void createTestPkt(char *buffer);

//  create the json formate function
void createMainPkt_B(char *buffer, int seq, time_t current_time, BelimoIAQ_Data *sensor_data, int sensor_count);

#endif
