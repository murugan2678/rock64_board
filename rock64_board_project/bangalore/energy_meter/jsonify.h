#ifndef JSONIFY_H
#define JSONIFY_H

#include "cjson/cJSON.h"
#include <time.h>

#define B_CUSTOMER_ID "ZBCID00016"
#define B_TENANT_ID   "ZBTID0001"
#define B_DEVICE_ID   "ZBDID7E8A7A49430C" // "ZBDID7AC0724C13D0"
#define BUFFER_SIZE   4096

void createMainPkt_energy(char *buffer, time_t current_time);

#endif
