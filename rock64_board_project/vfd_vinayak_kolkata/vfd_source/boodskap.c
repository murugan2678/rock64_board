#include "boodskap.h"

static int vfd_equip_id[] = {124, 125, 126};

void B_vfd(cJSON *root, int slave_id)
{
    if (slave_id < 1 || slave_id > 3)
    {
        return;
    }

    cJSON *obj = cJSON_CreateObject();

    char id_str[20];

    int equip_idx = slave_id - 1;

    snprintf(id_str, sizeof(id_str), "ZBEID%04d", vfd_equip_id[equip_idx]);

    cJSON_AddStringToObject(obj, "id", id_str);

    // Correct slave mapping
    VFD_Data *v = &vfds[slave_id];


    // Apply scaling

    if (slave_id == 2)
    {
      cJSON_AddNumberToObject(obj, "status", v->run_status);

      cJSON_AddNumberToObject(obj, "rpm",       v->rpm);

      char frequency_str[20];
      sprintf(frequency_str, "%.1f", (float)v->frequency / 100.0f);
      cJSON_AddRawToObject(obj, "frequency", frequency_str);

      cJSON_AddNumberToObject(obj, "dcv",        v->bus_voltage);


      char voltage_str[20];
      sprintf(voltage_str, "%.1f", (float)v->voltage);
      cJSON_AddRawToObject(obj, "voltage", voltage_str);

      char current_str[20];
      sprintf(current_str, "%.1f", (float)v->current / 100.0f);
      cJSON_AddRawToObject(obj, "current", current_str);

      char torque_str[20];
      sprintf(torque_str, "%.1f", (float)v->torque / 100.0f);
      cJSON_AddRawToObject(obj, "trq", torque_str);

      char power_str[20]; 
      sprintf(power_str, "%.1f", (float)v->power / 100.0f);
      cJSON_AddRawToObject(obj, "power", power_str);

      cJSON_AddNumberToObject(obj, "energy-eb",  v->kwh);

      /* cJSON_AddNumberToObject(obj, "frequency", v->frequency / 100.0);
      cJSON_AddNumberToObject(obj, "current",   v->current / 100.0);
      cJSON_AddNumberToObject(obj, "trq",       v->torque / 100.0);
      cJSON_AddNumberToObject(obj, "power",     v->power / 100.0); */
    }
    else if (slave_id == 1 || slave_id == 3)
    {
      /* cJSON_AddNumberToObject(obj, "frequency", v->frequency / 100.0);
      cJSON_AddNumberToObject(obj, "current",   v->current / 100.0);

      char torque_str[20];
      sprintf(torque_str, "%.1f", (float)v->torque / 100.0f);
      cJSON_AddRawToObject(obj, "trq", torque_str);   */
      
      char current_strs[20];
      sprintf(current_strs, "%.1f", (float)v->current / 10.0f);
      cJSON_AddRawToObject(obj, "current", current_strs);

      char frequency_strs[20];
      sprintf(frequency_strs, "%.1f", (float)v->frequency / 100.0f);
      cJSON_AddRawToObject(obj, "frequency", frequency_strs);

      char voltage_strs[20];
      sprintf(voltage_strs, "%.1f", (float)v->voltage);
      cJSON_AddRawToObject(obj, "voltage", voltage_strs);

      cJSON_AddNumberToObject(obj, "rpm",       v->rpm);
      
      char power_strs[20]; 
      sprintf(power_strs, "%.1f", (float)v->power / 10.0f);
      cJSON_AddRawToObject(obj, "power", power_strs);

      char torque_strs[20];
      sprintf(torque_strs, "%.1f", (float)v->torque);
      cJSON_AddRawToObject(obj, "trq", torque_strs);

      cJSON_AddNumberToObject(obj, "status",    v->status);
      cJSON_AddNumberToObject(obj, "trp",    v->trip);

      cJSON_AddNumberToObject(obj, "runhours", v->DateMinute);
    }

    cJSON_AddItemToArray(root, obj);
}
