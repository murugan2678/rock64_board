#include "jsonify.h"
//#include "system_info.h"
#include "device.h"
#include "mqtt.h"
#include "cjson/cJSON.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define B_CUSTOMER_ID "ZBCID00012"
#define B_TENANT_ID "ZBTID0001"
#define B_DEVICE_ID "ZBDID02BA71834603" // "ZBDID02BAD2F5FA6A" //02BA2CA259E4" 

#define BUFFER_SIZE 2048 

extern time_t last_mqtt_sync;
extern int current_publish_status;

void createTestPkt(char *buffer)
{
  cJSON *json = cJSON_CreateObject();

  cJSON_AddStringToObject(json, "name", "John Doe");
  cJSON_AddNumberToObject(json, "age", 30);
  cJSON_AddStringToObject(json, "email", "john.doe@example.com");

  char *json_str = cJSON_PrintUnformatted(json);

  strncpy(buffer, json_str, BUFFER_SIZE - 1);
  buffer[BUFFER_SIZE -1] = '\0';

  free(json_str);
  cJSON_Delete(json);
}

void createHealthJSON(char *buffer, int size, time_t current_time, const HealthData_t *data, int event_fileds)
{
  cJSON *json = cJSON_CreateObject();

  char message[25];

  sprintf(message, "%ld000", current_time);

  // alway this one include this
  cJSON_AddStringToObject(json, "timestamp", message);
  cJSON_AddStringToObject(json, "customerid", B_CUSTOMER_ID);
  cJSON_AddStringToObject(json, "tenantid", B_TENANT_ID);
  cJSON_AddStringToObject(json, "deviceid", B_DEVICE_ID);
  cJSON_AddStringToObject(json, "ver", "2.3.0");           // as string (recommended)
  cJSON_AddStringToObject(json, "datatype", "metadata");
  cJSON_AddStringToObject(json, "datamode", "monitoring"); 

  /* pine board usage */

  /* currently running. cpu ---> CPU usage , mem ---> RAM usage, srv ---> service uptime, dtb ---> database uptime, ver ---> pine board version, btmep ---> CPU or Board Temp */

  /* this for constant every 30 minutes send data publlish cloud */
  double cpu = round(data->cpu_usage * 10.0f) /10.0f;
  double ram_mem = round(data->ram_mem_usage * 10.0f) /10.0f;
  double cpu_temp = round(data->cpu_thermal  * 10.0f) /10.0f;

  cJSON_AddNumberToObject(json, "cpu", cpu); 
  cJSON_AddNumberToObject(json, "mem", ram_mem);//data->ram_mem_usage); 
  cJSON_AddNumberToObject(json, "srv", data->serviceResTime);  // iaq.service file when restart file that time and seconds 


  cJSON_AddNumberToObject(json, "Btemp", cpu_temp); // data->cpu_thermal); 

  // Pine Borad Device Health
  cJSON_AddNumberToObject(json, "strg", data->disk_percent); 
  cJSON_AddNumberToObject(json, "upt" , data->uptime_device);  
  cJSON_AddNumberToObject(json, "rssi", data->rsi);

  /* ssid ---> wifi name example for Murugan */
  if (data->ssid[0] != '\0')
  {
    cJSON_AddStringToObject(json, "ssid", data->ssid);
  }
  else
  {
    cJSON_AddStringToObject(json, "ssid", "");
  }

  //cJSON_AddStringToObject(json, "ssid", data->ssid);
  cJSON_AddNumberToObject(json, "pbs", current_publish_status);
  /* log reserved */
  cJSON_AddNumberToObject(json, "rlogp", data->reserved_log);


  /* rssi ---> wifi singal strength */
  /* if (data->rsi < 0.0f)
  {
    cJSON_AddNumberToObject(json, "rssi", data->rsi);
  }
  else
  {
    cJSON_AddNumberToObject(json, "rssi", 0);
  }   */


  /* last publish timestamp send */
  /* if (current_publish_status > 0)
  {
    cJSON_AddNumberToObject(json, "pbs", current_publish_status);
  }
  else
  {
    cJSON_AddNumberToObject(json, "pbs", current_publish_status);
  } */



  int64_t time_ms = 0;
  if (last_mqtt_sync > 0)
  {
    int64_t time_ms = (int64_t)last_mqtt_sync * 1000LL;
    cJSON_AddNumberToObject(json, "mrt" , time_ms); 
    // printf("+++++++ time_us %ld\n", time_ms);
  }
  else
  {
    cJSON_AddNumberToObject(json, "mrt" , time_ms); // firsttime publish means sendtofor mrt -> 0
    // printf("+++++++ mqtt_sync %ld\n", last_mqtt_sync);
  }

  /*************************************************************************************/



  /* firmware update means that time exchange timestamp and other timestamp not chnaged */
  /*  long long fut_ts = 0, fut_ts_temp = 0;

      if (send_futFirmware(&fut_ts))
      {
      cJSON_AddNumberToObject(json, "fut" , fut_ts);

  // mark_futFirmware_sent(fut_ts);

  futFirmware_send(fut_ts);
  printf(">>> Added futFirmware to JSON: %lld <<<\n", fut_ts);

  cJSON_AddNumberToObject(json, "fty", get_fty_value());
  printf(">>> Added fty to JSON: %d <<<\n", get_fty_value());
  } */



  /* when indicate any mnemonics that time immediately send to publish data cloud */
  if (event_fileds)
  {
      

    // === Firmware Update Info: Always Included ===
    long long current_fut_ts = get_futFirmware_timestamp();

    // Only mark as sent if it's actually a new firmware
    long long last_sent = read_lastsend_firmware();

    // printf(">>> Reported fut=%lld, fty=%d <<<\n", current_fut_ts, get_fty_value());
    if (current_fut_ts > last_sent) 
    {
      cJSON_AddNumberToObject(json, "fut", current_fut_ts);
      cJSON_AddNumberToObject(json, "fty", get_fty_value());
      futFirmware_send(current_fut_ts);
      printf(">>> New firmware detected and marked as sent <<<\n");
    }

    /* firmware update 0 = manual update, 1 = automatic/OTA update */
    /* long long fut_ts = 0, fut_ts_temp = 0;
       long long current = get_futFirmware_timestamp();
       long long last_sent = read_lastsend_firmware();
       printf("DEBUG: current_fut=%lld, last_sent=%lld, send_needed=%d\n", 
       current, last_sent, send_futFirmware(&fut_ts));  */

    /* firmware update 0 = manual update, 1 = automatic/OTA update */

    /* if (send_fty(&fut_ts_temp))
       {
       cJSON_AddNumberToObject(json, "fty", get_fty_value());
       printf(">>> Added fty to JSON: %d <<<\n", get_fty_value());
       } */

    // when service config file inside any exchange means
    if (data->service_config_time_ms > 0)
    {
      cJSON_AddNumberToObject(json, "setc", data->service_config_time_ms);
    }

    // wifi configuration any changes means thattime. which time modify thattime send for timestamp
    if (data->wifiConfigTime > 0)
    {
      cJSON_AddNumberToObject(json, "bct",data->wifiConfigTime);
    }

    cJSON_AddNumberToObject(json, "stat", data->stats);

    /* if (data->stats == 1)
    {
      // active
      cJSON_AddNumberToObject(json, "stat", data->stats);
    }
    else if (data->stats == 0)
    {
      // inactive
      cJSON_AddNumberToObject(json, "stat", data->stats);
    } */ 

    /* Add store and forward status send to mqtt data */

    cJSON_AddNumberToObject(json, "str", mqtt_store_active);


    /* restart reason */
    if (data->rstr != 0)
    {
      cJSON_AddNumberToObject(json, "rstr", data->rstr);
    }
  }

  // printf("+++++++ time_us %d\n", time_ms);

  // cJSON_AddStringToObject(json, "deviceid", B_DEVICE_ID);

  /* cJSON *equip = cJSON_CreateArray();
     cJSON_AddItemToObject(json, "error_code", equip);


     B_DeviceHealth(data_array, &data, current_time, NULL); */

  // cJSON *equipment = cJSON_CreateArray();
  // cJSON_AddItemToObject(json, "Device", equipment);

  // ALL ERROR LOGIC IS NOW IN device.c
  //B_deviceHealth(equipment, data, current_time);


  // int err = B_deviceHealth(data, current_time);

  //if (err != 0)
  // {
  // cJSON_AddNumberToObject(json, "err", err);
  // }


  cJSON_PrintPreallocated(json, buffer, BUFFER_SIZE, 0);
  cJSON_Delete(json);
}
