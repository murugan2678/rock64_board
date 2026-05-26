#include "jsonify.h"
#include "boodskap.h"
#include <string.h>
#include <stdio.h>

void createMainPkt_energy(char *buffer, time_t current_time)
{
    cJSON *root = cJSON_CreateObject();
    char ts[32];
    snprintf(ts, sizeof(ts), "%ld000", current_time);

    cJSON_AddStringToObject(root, "timestamp", ts);
    cJSON_AddStringToObject(root, "customerid", B_CUSTOMER_ID);
    cJSON_AddStringToObject(root, "tenantid", B_TENANT_ID);
    cJSON_AddStringToObject(root, "deviceid", B_DEVICE_ID);
    cJSON_AddStringToObject(root, "datatype", "metadata");
    cJSON_AddStringToObject(root, "datamode", "monitoring");

    cJSON *equip_array = cJSON_CreateArray();
    cJSON_AddItemToObject(root, "equipment", equip_array);

    pthread_mutex_lock(&data_mutex);
    
    B_energy(equip_array, 1);   // Slave 1 → ZBEID118
    B_energy(equip_array, 2);   // Slave 2 → ZBEID119
    B_energy(equip_array, 3);   // Slave 3 → ZBEID120
    B_energy(equip_array, 4);   // Slave 4 → ZBEID121
    B_energy(equip_array, 5);   // Slave 5 → ZBEID122
    B_energy(equip_array, 6);   // Slave 6 → ZBEID123
    B_energy(equip_array, 7);   // Slave 7 → ZBEID124
    B_energy(equip_array, 8);   // Slave 8 → ZBEID125

    pthread_mutex_unlock(&data_mutex);

    cJSON_PrintPreallocated(root, buffer, BUFFER_SIZE, 0);
    cJSON_Delete(root);
}
