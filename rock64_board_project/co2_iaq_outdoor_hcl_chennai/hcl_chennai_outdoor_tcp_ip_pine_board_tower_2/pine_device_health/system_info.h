#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H

#define _GNU_SOURCE

#include <stdint.h>
#include <time.h>
#include <sys/types.h>
#include <dirent.h>
#include <math.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <ctype.h>
#include <sys/inotify.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <inttypes.h>

typedef struct 
{
    int network_down;
    char gateway_ip[32];
    int ping_results[12];
    int ping_index;
    int ping_fail_count;
    
    uint16_t disk_percent;     // 0-100, device health, Storage means ---> disk percent ---> mnemonics for "strg"
    //uint32_t ram_kb;
    //float ram_kb_per;
    float    soc_temp;         // °C
    int      brownout;         // 1 if unexpected reboot
    //float cpu_us;
    float cpu_usage;
    float ram_mem_usage;
    uint32_t uptime_device;   // device health, Uptime mnemonics for "upt"
    float cpu_thermal;

    // reserved log file size
    uint16_t  reserved_log;

    // restart reason. example --> 1 power failure, 2 watchdog reset, 3 manual restart, 4 bms restart
    uint8_t rstr;

    //  rssi wifi signal strength in dBm
    float rsi;

    // ssid wifi connect or check and wifi name showing
    char ssid[64];

    //  basic wifi config time (Wi-Fi / Modbus) - epoch time
    uint64_t wifiConfigTime;

    //  service file config any exchange the inside files
    long long service_config_time_ms;

    //  service file active or inactive 
    int stats;

    //  servie file when restart example service file iaq.service file
    uint64_t serviceResTime;

} HealthData_t;

int getHealthData(HealthData_t *data);

// Global variables shared across files
extern uint32_t app_uptime_seconds;
extern time_t last_uptime_check;
extern uint32_t last_app_uptime;

// extern time_t last_health_publish;        // Change to time_t, not int

extern int service_down_detected;
extern int health_stale_detected;
extern int thread_leak;

extern int login_auther_failed;
extern int tls_valid;
extern int ntp_event_time_change;

//extern time_t last_mqtt_sync;
// extern int current_publish_status;

/* firmware update related function */

/* Firmware update related functions */
extern long long get_futFirmware_timestamp(void);
extern int send_futFirmware(long long *ts_out);
extern void futFirmware_send(long long ts);
extern void set_fty_update(int type);        // 0 = manual, 1 = OTA/auto
extern int get_fty_value(void);
extern long long read_lastsend_firmware(void);   // NEW: exposed
extern void write_last_send_firmware(long long ts); // NEW: exposed

/* extern long long get_futFirmware_timestamp(void);
extern int  send_futFirmware(long long *ts_out);
extern void futFirmware_send(long long ts); */

/* when firmware update 0 or 1 send. manual maens send = 0, 1 = autmatic/ ota update */

/* extern void set_fty_update(int type);
extern int get_fty_value(void);
extern int send_fty(long long *ts_out); */


/* store local mqtt data */
extern int mqtt_store_active;		//  1 = storing messages locally (MQTT down ), 0 = publishing live
extern int store_enable;		//  exiting once


// extern void saveRst(uint8_t reason);
extern void save_reset_reason(uint8_t reason);

void* wifi_config_watcher_thread(void* arg);

// new add
// extern time_t last_successful_publish;
long long get_mrt_timestamp(void);           // Most Recent Telemetry = last successful publish time


// Add these lines if not already present
extern int current_publish_status;
extern time_t last_mqtt_sync;
extern time_t last_successful_publish;
extern time_t last_health_publish;
#endif
