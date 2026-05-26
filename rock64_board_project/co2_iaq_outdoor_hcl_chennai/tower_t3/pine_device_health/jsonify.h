#ifndef JSONIFY_H
#define JSONIFY_H

#include <time.h>
#include "system_info.h"

void creatTestPkt(char *buffer);
// void createHealthJSON(char *buffer, int size, time_t current_time, const HealthData_t *data);
void createHealthJSON(char *buffer, int size, time_t current_time, const HealthData_t *data, int include_event_fields);

#endif
