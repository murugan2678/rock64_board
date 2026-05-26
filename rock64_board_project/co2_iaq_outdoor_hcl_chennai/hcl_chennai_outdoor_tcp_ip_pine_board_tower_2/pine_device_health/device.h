#ifndef _DEVICE_H
#define _DEVICE_H


// #include "/home/zedbee/co2_sen/mqtt.h"

#include "system_info.h"
#include "cjson/cJSON.h"
#include <time.h>

int B_deviceHealth(const HealthData_t *data, time_t timestamp);
// void B_deviceHealth(cJSON *equipment_array, const HealthData_t *data, int *brownout_sent);

void add_mqtt_error(int code, const char *desc);
void add_error_code(cJSON *array, uint16_t code);

//void clear_mqtt_error(int code);

/* extern time_t mqtt_lost_time;
extern int mqtt_disconnected_reported;
extern int mqtt_auth_failed;
extern int mqtt_pub_fail_count;
extern int mqtt_queue_size;
extern int mqtt_last_pub_time; */

/* void trigger_mqtt_error(int code);
void clear_mqtt_error(int code); */


#endif  
