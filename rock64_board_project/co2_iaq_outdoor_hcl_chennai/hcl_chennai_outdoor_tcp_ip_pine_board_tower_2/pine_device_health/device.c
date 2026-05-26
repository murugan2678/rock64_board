#include "system_info.h"
#include "device.h"
#include "log.h"
#include "cjson/cJSON.h"
#include <stdio.h>

static int brownout_sent = 0;
static char message[300];

static time_t cpu_high = 0;
static int cpu_alert = 0;

static time_t mem_high = 0;

static int auth_failed = 0;

// static time_t high_start_time = 0;

typedef struct
{
  uint16_t code;
  const char *desc;
}errorDef_t;

/*static const errorDef_t error_table[] = { 
  {101, "NET_DOWN"},
  {201, "MQTT_DISCONNECTED"},
  {202, "MQTT_AUTH_FAIL"},
  {203, "MQTT_PUB_FAIL"},
  {204, "MQTT_SUB_FAIL"},
  {205, "MQTT_BACKPRESSURE"},
  {206, "MQTT_TIME_DRIFT"},
  {401, "DISK HIGH (>90%)"},
  {402, "DISK CRITICALLY FULL (>98%)"},
  {1001, "SRV_DOWN"},
  {1002, "HEALTH_STALE"},
  {1003, "CPU_HIGH CPU > (85%) for > 5m"},
  {1004, "MEM_HIGH"},
  {1005, "THREAD_LEAK"},
  {1101, "AUTH_FAIL_LOCAL"},
  {1102, "CERT_INVALID"},
  {1103, "CLOCK_TAMPER"},
  {1201, "UNEXPECTED REBOOT / POWER LOSS"},
  {1202, "OVER TEMPERATURE (>85C)"},
  {1301, "LOW RAM WARNING"},
  {1302, "CRITICAL RAM EXHAUSTED"},
  {1401, "HIGH CPU LOAD"},
  {0, NULL}
}; */

/* static const char *get_error_desc(uint16_t code)
{
    for (int i = 0; error_table[i].code != 0; i++) {
        if (error_table[i].code == code)
            return error_table[i].desc;
    }
    return "UNKNOWN ERROR";
} */


// Helper: add one error code object to the array
/* static void add_error_code(cJSON *array, uint16_t code)
{
    //cJSON *item = cJSON_CreateObject();
    cJSON_AddNumberToObject(item, "err", code);

    char message[300];
    snprintf(message, sizeof(message), "ALTER : %s (%u)", get_error_desc(code), code);
    printf("%s\n", message);
    // log_data("%s\n", message);
    //cJSON_AddItemToArray(array, item);

    // for (int i = 0; error_table[i].code != 0; i++)
   //  {
    //  if (error_table[i].code == code)
    //  {
//	snprintf(message, sizeof(message), "ALTER : %s (%u)", error_table[i].desc, code);
//	printf("%s\n", message);
//	log_data("%s\n", message);
//	break;
 //     }
  //  }
} */

/* void add_mqtt_error(int code, const char *desc)
{
  if (code ==  201)
  {
    mqtt_disconnected_reported = 1;
  }
} 

void clear_mqtt_error(int code)
{
  if (code == 201)
  {
    mqtt_disconnected_reported = 0;
    mqtt_lost_time = 0;
  }
} */


int B_deviceHealth(const HealthData_t *data, time_t timestamp)
{

    /* if (mqtt_lost_time != 0 && (time(NULL) - mqtt_lost_time > 60))
    {
      add_error_code(device, 201);
      printf("201\n");
    } */

   /* if (mqtt_disconnected_reported)
    {
      add_error_code(device, 201);
    }


    if (mqtt_auth_failed)
    {
      add_error_code(device, 202);
    }

    if (mqtt_pub_fail_count >= 3)
    {
      add_error_code(device, 203);
    }

    if (mqtt_queue_size > 50)
    {
      add_error_code(device, 205);
    } */

    /* if (mqtt_queue_size > 50 && (time(NULL) - mqtt_last_pub_time > 120))
    {	
      add_error_code(device, 205);
    } */

    // static time_t network_down_timer = 0;

    if (data->network_down)  // the network Down right now 
    {
      printf("network :%d\n", data->network_down);
      // add_error_code(device, 102);	// yes trigger the critical 101 NET_DOWN error  
      return 101;
      /* if (network_down_timer == 0)  // first time we see it down
      {
	network_down_timer = time(NULL);  // start the 60-sec timer On now
      }
      if (time(NULL) - network_down_timer > 60)  // has it been down continuously for 60> seconds?
      {
	add_error_code(device, 101);	// yes trigger the critical 101 NET_DOWN error  
      } */
    }
    
    /*else
    {
      network_down_timer = 0;	// network just came back -- reset timer immediately
    } */

    if (data->ping_fail_count >= 10)
    {
      //add_error_code(device, 103);
      printf("100–199 Network/Connectivity 103 GATEWAY_UNREACHABLE Default gateway ping loss > 80 over 2mMajor\n");
      fflush(stdout);   // optional: forces immediate print (useful with buffering)
      return 103;
    }

    // 402 DISK_CRIT - Storage > 98%
    //if (data->disk_percent > 98) 
    if (data->disk_percent >= 98 && data->disk_percent <= 100)
    {
        // add_error_code(device, 402);
	//snprintf("%d", data->disk_percent);
	snprintf(message, sizeof(message), "ALERT : DISK_CRIT (402) %d%%", data->disk_percent);
        printf("%s\n", message);
	fflush(stdout);
        //return; // critical has priority, no need to send 401 too
	return 402;
    }

     printf("401 Disk_high 90 to 98 :%d\n", data->disk_percent);
    // 401 DISK_HIGH - Storage > 90%
    if (data->disk_percent >= 90 && data->disk_percent < 98)
    {
        // add_error_code(device, 401);
	// snprintf("%d", data->disk_percent);
	return 401;
    }

    // 1202 OVER_TEMP - SoC temp > 85°C
    if (data->soc_temp > 85.0f)
    {
        // add_error_code(device, 1202);
	return 1202;
	//snprintf("%d", data->disk_percent);
    }

    // 1201 BROWNOUT - only once after reboot
    if (data->brownout && !brownout_sent) 
    {
        // add_error_code(device, 1201);
        return 1201;

	// snprintf("%d", data->disk_percent);
        brownout_sent = 1;  // mark as sent
    }


    if (service_down_detected)
    {
      // add_error_code(device, 1001);
      return 1001;
    }

    if (health_stale_detected)
    {
	//add_error_code(device, 1002);
      return 1002;
    }


    // Error code : 1003 ---> CPU_HIGH. 5 minutes once send
    time_t now_tm = time(NULL); 
    if (data->cpu_usage > 85.0f)
    {
      if (cpu_high == 0)
      {
	cpu_high = now_tm;
	// cpu_alert = 0;
	printf("CPU high (%.1f%%) - timer started\n", data->cpu_usage);
      }
      else
      {
	double elap = difftime(now_tm, cpu_high);
	if (elap > 300)
	{
	  printf("elap cpu_alert :%d\n", cpu_alert);
	  // add_error_code(device, 1003);
	  return 1003;
	  printf("CPU > 85%% for >5 min (%.0f)sec error 1003\n", elap);
	  cpu_high = now_tm;
	}
      }
    }
    else
    {
      if (cpu_high != 0)
      {
	double elaps = difftime(now_tm, cpu_high);
	printf("CPU normal again after %.0f sec\n", elaps);
	cpu_high = 0;
      }
    }


    // Error code : 1004 ---> RAM_HIGH. 5 minutes once send
    time_t now = time(NULL); 
    if (data->ram_mem_usage > 85.0f)
    {
      if (mem_high == 0)
      {
	mem_high = now;
	//mem_alert = 0;
	printf("RAM high (%.1f%%) - timer started\n", data->ram_mem_usage);
      }
      else
      {
	double elaped = difftime(now, mem_high);
	if (elaped > 300)
	{
  	  // add_error_code(device, 1004);
	  return 1004;
  	  printf("RAM > 85%% for >5 min (%.0f)sec error 1004\n", elaped);
  	  mem_high = now;
	}
      }
    }
    else
    {
      if (mem_high != 0)
      {
	double elapeds = difftime(now, mem_high);
	printf("RAM normal again after %.0f sec\n", elapeds);
	mem_high = 0;
      }
    }

    if (thread_leak)
    {
      printf("inside thread_leak :%d\n", thread_leak);
      // add_error_code(device, 1005);
      return 1005;
    }
    else
    {
      printf("normal thread_leak :%d\n", thread_leak);
    }

    // login auther failed this normal
    /*if (login_auther_failed)
    {
      add_error_code(device, 1101);
    } */


    // ERROR code : 1101 ---> AUTH_FAIL_LOCAL login auther failed this 5 minutes once send

    time_t am_now = time(NULL);

    if (login_auther_failed)
    {
      if (auth_failed == 0 || difftime(now, auth_failed) >= 300)
      {
	auth_failed = am_now;
	return 1101;
      }
    }
    else
    {
      auth_failed = 0;
    }

/*    if (login_auther_failed)
    {
      if (auth_failed == 0)
      {
	auth_failed = am_now;
	printf("auth_failed %d - timer started\n", auth_failed);
      }
      else
      {
	double elapy = difftime(now, auth_failed);
	printf("Failed local login > 5 in 5 min (%.0f)sec error 1101\n", elapy);
	//add_error_code(device, 1101);
	return 1101;
	auth_failed = am_now;
      }
    }
    else
    {
      if (auth_failed != 0)
      {
	double elapys = difftime(now, auth_failed);
	printf("local login normal :%.0f sec\n",elapys);
	auth_failed = 0;
      }
    } */


    //  ERROR code : 1102 ---> CERT_INVALID TLS validataion failure

    if (tls_valid)
    {
      // add_error_code(device, 1102);
      return 1102;
    }
    
    if (ntp_event_time_change)
    {
      // add_error_code(device, 1103);
      return 1103;
    } 


    /* if (data->cpu_us > 85.0f)
    {

      if (high_start_time == 0)
      {
	high_start_time = time(NULL);
      }
      //  double difftime(time_t time1, time_t time0);
      else if (difftime(time(NULL), high_start_time) > 300)
      {
	add_error_code(device, 1003);
	printf("5 min :1003\n");
      }
    }
    else
    {
      high_start_time = 0;
    }

    static int high_count = 0;
    printf("ram_kb_per device.c : %.1f\n", data->ram_kb_per);
    if (data->ram_kb_per > 85.0f)
    {
      printf("inside ram_kb_per device.c : %.1f\n", data->ram_kb_per);
      high_count++;
      printf("outside high count :%d\n", high_count);
      if (high_count >= 10)
      {
	printf("inside high count :%d\n", high_count);
	add_error_code(device, 1004);
      }
    }  */

   /* if (data->ram_kb_per)
    {
	add_error_code(device, 1004);
    } */


      /* static count = 0;


      if (++count >= 10)
      {
	add_error_code(arr, 1003);

      }
      else
      {
	double difftime(time_t time1, time_t time0);
	count = 0;
      } */
   return 0;    
}
