/* Pine Board Device Health Monitor */

#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include "system_info.h"
#include "jsonify.h"
#include "device.h"
#include "mqtt.h"
#include "log.h"

#define ALERT_TOPIC "/BZHEZISEWY/device/ZBDID02BA71834603/msgs/Gateway/1/104"
// #define CMD_SUBSCRIBE_TOPIC "/BZHEZISEWY/device/ZBDID02BA2CA259E4/cmds"
// #define CMD_ACK_TOPIC "/BZHEZISEWY/device/ZBDID02BA2CA259E4/msgs/Gateway/1/103"


#define MQTT_USERNAME "DEV_BZHEZISEWY"  
#define MQTT_PASSWORD "UUOuKQvTSUtv" // "Yrzp62Nu20H0"


int current_publish_status = 0;
time_t last_mqtt_sync = 0;
time_t last_successful_publish = 0;
time_t last_health_publish = 0;

//int current_publish_status;

int main()
{
  // time_t last_health_publish = 0;
  // time_t last_health_publish = 0;

  MQTTClient client;

  if (MQTT_Init(&client) != 0)
  {
    printf("MQTT init failed\n");
    return 1;
  }

  // try to connect
  if (MQTT_Connect(&client, MQTT_USERNAME, MQTT_PASSWORD) != 0)
  {
    printf("Mqtt connect failed wil to try store and forward\n");
  }


  extern void* wifi_config_watcher_thread(void*);  // declared in system_info.c

  pthread_t watcher_thread;
  if (pthread_create(&watcher_thread, NULL, wifi_config_watcher_thread, NULL) != 0)
  {
    perror("Failed to create WiFi config watcher thread");
  }
  else
  {
    pthread_detach(watcher_thread);
    // No need to print here — the thread itself prints the two lines
  } 


  HealthData_t data = {0};
  char payload[2048];

  // previous values for chnage detection
  static long long prev_fut_ts = 0;
  static uint64_t prev_bct = 0;
  static long long prev_sect = 0;
  static int prev_stat = -1;
  static uint8_t prev_rstr = 0;
  static int prev_str_mode = -1;
  // static char prev_ssid[64] = "";
  
  static time_t next_periodic_send = 0;

  while(1)
  {
    getHealthData(&data);
    // check_mqtt_health();

    // printf("Network : %s DISK : %3d Temp : %.1f pingfail: %d/12 Ram_mem : %.1f%%\n", data.network_down ? "DOWN" : "UP", data.disk_percent, data.soc_temp, data.ping_fail_count, data.ram_mem_usage);
    
    //printf("\n * * * * * * * * * * Device health monitor * * * * * * * * * *\n");

    //printf("\n""\033[38;5;94m* * * * * * * * * * \033[0m""\033[38;5;51mDevice health monitor\033[0m""\033[38;5;94m * * * * * * * * * *\033[0m\n");

    printf("\n""\033[38;5;201m* * * * * * * * * * \033[0m""\033[38;5;51mDevice health monitor\033[0m""\033[38;5;201m * * * * * * * * * *\033[0m\n");


    printf("\033[38;5;226mcpu\033[0m   : \033[38;5;226m%.1f%%\033[0m\n", data.cpu_usage);
    printf("\033[38;5;30mmem\033[0m   : \033[38;5;30m%.1f%%\033[0m\n",data.ram_mem_usage);
    printf("\033[38;5;51msrv\033[0m   : \033[38;5;51m%llu sec\033[0m\n", (unsigned long long)data.serviceResTime);

    printf("\033[38;5;41mBtemp\033[0m : \033[38;5;41m%.1f°C\033[0m\n", data.cpu_thermal);



    //printf("\033[38;5;98mstrg\033[0m   : \033[38;5;98m%d%%\033[0m\n", data.disk_percent);

    printf("\033[38;5;180mstrg\033[0m  : \033[38;5;180m%d%%\033[0m\n", data.disk_percent);
    printf("\033[38;5;116mupt\033[0m   : \033[38;5;116m%u min\033[0m\n", data.uptime_device);
    printf("\033[38;5;149mrssi\033[0m  : \033[38;5;149m%.1f dBm\033[0m\n", data.rsi);
    printf("\033[38;5;149mssid\033[0m  : \033[38;5;149m%s\033[0m\n", data.ssid[0] ? data.ssid : "(not connected)");
    printf("\033[38;5;41mpbs\033[0m   : \033[38;5;41m%d\033[0m\n", current_publish_status);
    printf("\033[38;5;220mrlogp\033[0m : \033[38;5;220m%d%%\033[0m\n", data.reserved_log);
    printf("\033[38;5;90mmrt\033[0m   : \033[38;5;90m%ld\033[0m\n",last_mqtt_sync);



   /*  printf("cpu   : %.1f%%\n", data.cpu_usage);
    printf("mem   : %.1f%%\n", data.ram_mem_usage);
    printf("srv   : %llu sec\n", (unsigned long long)data.serviceResTime);
    printf("Btemp : %.1f\n", data.cpu_thermal);
    printf("strg  : %d%%\n", data.disk_percent);
    printf("upt   : %u min\n", data.uptime_device);
    printf("rssi  : %.1f dBm\n", data.rsi);
    printf("ssid  : %s\n", data.ssid[0] ? data.ssid : "(not connected)");
    printf("pbs   : %d\n",  current_publish_status);
    printf("rlogp : %d%%\n", data.reserved_log);  */


    time_t now = time(NULL);
    int event_detected = 0;

    //  Detect changes
    long long current_fut = get_futFirmware_timestamp();
    if (current_fut > prev_fut_ts)
    {
      event_detected = 1;
      /* printf("fty   : %d\n", get_fty_value());
      printf("fut   : %lld\n", get_futFirmware_timestamp()); */

      printf("\033[38;5;100mfty\033[0m   : \033[38;5;100m%d\033[0m\n", get_fty_value());
      printf("\033[38;5;90mfut\033[0m   : \033[38;5;90m%lld\033[0m\n", get_futFirmware_timestamp());
    }

    if (data.wifiConfigTime > 0 && data.wifiConfigTime != prev_bct)
    {
      event_detected = 1;
      // printf("bct   : %lu\n", data.wifiConfigTime);
      printf("\033[38;5;178mbct\033[0m   : \033[38;5;178m%lu\033[0m\n", data.wifiConfigTime);
    }

    if (data.service_config_time_ms != prev_sect)
    {
      event_detected = 1;
      // printf("sect  : %lld\n", data.service_config_time_ms);

      printf("\033[38;5;81msect\033[0m  : \033[38;5;81m%lld\033[0m\n", data.service_config_time_ms);
    }

    if (data.stats != prev_stat)
    {
      event_detected = 1; 
      // printf("stat   : %d\n", data.stats);
      printf("\033[38;5;21mstat\033[0m  : \033[38;5;21m%d\033[0m\n", data.stats);
    }

    if (data.rstr != 0 && data.rstr != prev_rstr)
    {
      event_detected = 1; 
      // printf("rstr   : %d\n", data.rstr);
      printf("\033[38;5;136mrstr\033[0m  : \033[38;5;136m%d\033[0m\n", data.rstr);
    }

    if (mqtt_store_active != prev_str_mode)
    {
      event_detected = 1; 
      // printf("str    : %d\n", mqtt_store_active);
      printf("\033[38;5;90mstr\033[0m   : \033[38;5;90m%d\033[0m\n", mqtt_store_active);
    }

   /* if (strcmp(data.ssid, prev_ssid) != 0)
    {
      event_detected = 1;
    } */

    //  send if periodic time reached OR event detected
    int shouldSend = (now >= next_periodic_send) || event_detected;

    if (shouldSend)
    {
      // include_event_fields = 1 only if event, else 0 for clean packet
      createHealthJSON(payload, sizeof(payload), now, &data, event_detected);

      int rc = MQTT_Publish(&client, payload, ALERT_TOPIC);

      if (rc != 0)
      {
	printf("Mqtt Publish stored locally\n");
	
	// Try to reconnect and resend the current message
       	if (MQTT_Connect(&client, MQTT_USERNAME, MQTT_PASSWORD) == 0)
	{
	  printf("Reconnected successfully! Retrying current message\n");
          MQTT_Publish(&client, payload, ALERT_TOPIC);
        }
	
	 current_publish_status = 2; // this for Pine Board Device health ---> Publish Status (mnemonic) ===> "pbs". when Mqtt failed Publish send ---> 2
      }
      else if (rc == 0)
      {
	// printf("\n2 Published to topic :%s %s\n", ALERT_TOPIC, payload);
	// printf("\n2 Published to topic :\033[38;5;202m%s\033[0m \033[38;5;46m%s\033[0m\n",ALERT_TOPIC, payload);

	printf("\n\033[38;5;98mPublished to topic :\033[0m ""\033[38;5;202m%s\033[0m ""\033[38;5;46m%s\033[0m\n", ALERT_TOPIC, payload);

	log_data("\nPublished to topic '%s': %s\n", ALERT_TOPIC, payload);
	
	current_publish_status = 1; // this for Pine Board Device health ---> Publish Status (mnemonic) ===> "pbs". when Mqtt Publish send ---> 1
	last_mqtt_sync = now;
	last_successful_publish = now;
	last_health_publish = now;
      }

      // update previous values
      prev_fut_ts = current_fut;
      prev_bct = data.wifiConfigTime;
      prev_sect = data.service_config_time_ms;
      prev_stat = data.stats;
      prev_rstr = data.rstr;
      prev_str_mode = mqtt_store_active;

      //last_health_publish = time(NULL);
      // next_periodic_send = now + 180; // every 3 minutes once mqtt data publish
      next_periodic_send = now + 1800; // every 30 minutes once mqttt data publish
    }
    sleep(2);
  }

  MQTT_Disconnect(&client);
  //MQTT_destory(&client);
  return 0;
}

