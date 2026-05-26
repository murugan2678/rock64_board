#include "boodskap.h"

static int flow_equip_id[] = {120, 121};

void B_flow(cJSON *root, int slave_id)
{
    if (slave_id < 1 || slave_id > 2)
    {
        return;
    }

    cJSON *obj = cJSON_CreateObject();

    char id_str[20];

    int equip_idx = slave_id - 1;

    snprintf(id_str, sizeof(id_str), "ZBEID%04d", flow_equip_id[equip_idx]);

    cJSON_AddStringToObject(obj, "id", id_str);

    // Correct slave mapping
    FlowMeter_Data *flm = &flowmt[slave_id];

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

      snprintf(val, sizeof(val), "%.3f", flm->mass_flow);
      cJSON_AddRawToObject(obj, "flowrate", val);

      snprintf(val, sizeof(val), "%.3f", flm->density);
      cJSON_AddRawToObject(obj, "density", val);

      snprintf(val, sizeof(val), "%.3f", flm->temp);
      cJSON_AddRawToObject(obj, "temp", val);

      snprintf(val, sizeof(val), "%.3f", flm->reset_allTotal);
      cJSON_AddRawToObject(obj, "totalflow", val);
    }
    cJSON_AddItemToArray(root, obj);
}
