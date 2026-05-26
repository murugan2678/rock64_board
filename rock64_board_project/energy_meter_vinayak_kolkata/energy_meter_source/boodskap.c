#include "boodskap.h"

static int energy_equip_id[] = {114}; // {120, 121};

void B_energy(cJSON *root, int slave_id)
{
    if (slave_id < 1 || slave_id > 2)
    {
        return;
    }

    cJSON *obj = cJSON_CreateObject();

    char id_str[20];

    int equip_idx = slave_id - 1;

    snprintf(id_str, sizeof(id_str), "ZBEID%04d", energy_equip_id[equip_idx]);

    cJSON_AddStringToObject(obj, "id", id_str);

    // Correct slave mapping
    EnergyMeter_Data *enm = &enemt[slave_id];

    // Apply scaling

    if (slave_id == 1 || slave_id == 2)
    {
      /* char torque_strs[20];
	 sprintf(torque_strs, "%.1f", (float)v->torque);
	 cJSON_AddRawToObject(obj, "trq", torque_str */

      /* nemonics and address */
      /* flowrate - 2006,
	 density - 2014,
	 temperature - 2016,
	 totalflow - 2609    */

      /*  cJSON_AddNumberToObject(obj, "flowrate", flm->mass_flow);
	  cJSON_AddNumberToObject(obj, "density", flm->density);
	  cJSON_AddNumberToObject(obj, "temperature", flm->temp);
	  cJSON_AddNumberToObject(obj, "totalflow", flm->reset_allTotal); */

      char val[32];

      snprintf(val, sizeof(val), "%.3f", enm->power / 1000.0f);
      cJSON_AddRawToObject(obj, "power", val);

      snprintf(val, sizeof(val), "%.3f", enm->powerfactor);
      cJSON_AddRawToObject(obj, "powerfactor", val);

      snprintf(val, sizeof(val), "%.3f", enm->voltage / 1000.0f);
      cJSON_AddRawToObject(obj, "voltage", val);

      snprintf(val, sizeof(val), "%.3f", enm->current / 1000.0f);
      cJSON_AddRawToObject(obj, "current", val);

      snprintf(val, sizeof(val), "%.3f", enm->frequency);
      cJSON_AddRawToObject(obj, "frequency", val);

      snprintf(val, sizeof(val), "%.3f", enm->energy_eb / 1000.0f);
      cJSON_AddRawToObject(obj, "energy-eb", val);
    }
    cJSON_AddItemToArray(root, obj);
}
