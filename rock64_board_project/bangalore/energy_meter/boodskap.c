#include "boodskap.h"

static int energy_equip_id[] = {91, 92, 93, 94, 95, 96, 97, 98}; // {114}; // {120, 121};

void B_energy(cJSON *root, int slave_id)
{
  if (slave_id < 1 || slave_id > 8)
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

  if (slave_id == 1 || slave_id == 2 || slave_id == 3 || slave_id == 4 || slave_id == 5 || slave_id == 6 || slave_id == 7 || slave_id == 8)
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

         snprintf(val, sizeof(val), "%.3f", enm->power);
	cJSON_AddRawToObject(obj, "power", val);

	snprintf(val, sizeof(val), "%.3f", enm->powerfactor);
	cJSON_AddRawToObject(obj, "powerfactor", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage);
	cJSON_AddRawToObject(obj, "voltage", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_ry);
	cJSON_AddRawToObject(obj, "voltage_ry", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_yb);
	cJSON_AddRawToObject(obj, "voltage_yb", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_br);
	cJSON_AddRawToObject(obj, "voltage_br", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_in);
	cJSON_AddRawToObject(obj, "voltage_ln", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_r);
	cJSON_AddRawToObject(obj, "voltage_r", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_y);
	cJSON_AddRawToObject(obj, "voltage_y", val);

	snprintf(val, sizeof(val), "%.3f", enm->voltage_b);
	cJSON_AddRawToObject(obj, "voltage_b", val);

	snprintf(val, sizeof(val), "%.3f", enm->current);
	cJSON_AddRawToObject(obj, "current", val);

	snprintf(val, sizeof(val), "%.3f", enm->current_r);
	cJSON_AddRawToObject(obj, "current_r", val);

	snprintf(val, sizeof(val), "%.3f", enm->current_y);
	cJSON_AddRawToObject(obj, "current_y", val);

	snprintf(val, sizeof(val), "%.3f", enm->current_b);
	cJSON_AddRawToObject(obj, "current_b", val);

	snprintf(val, sizeof(val), "%.3f", enm->frequency);
	cJSON_AddRawToObject(obj, "frequency", val);

	snprintf(val, sizeof(val), "%.3f", enm->energy_eb);
	cJSON_AddRawToObject(obj, "energy-eb", val);

	snprintf(val, sizeof(val), "%.3f", enm->energy_dg);
	cJSON_AddRawToObject(obj, "energy-dg", val); 
  }
  cJSON_AddItemToArray(root, obj);
}
