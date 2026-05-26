#define _XOPEN_SOURCE

#include "system_info.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AUTH_FAILED 2
#define TLS_FAILED  0
#define TIME_CHANGE 0

// firmware update and the timestamp send 
#define FIRMWARE_MARKER_PATH 	"/boot"
#define LAST_SENT_DIR		"/var/lib/murugan"
#define LAST_SENT_FILE		"/var/lib/murugan/futFirmware_sent"

// log store tracked size
#define LOG_DIR_PATH 		"/home/zedbee/log"
#define LOG_PERCENT_FREE     	10	// 10% of free sapce on

// #define MAX_LOG_STORAGE_KB 	102400		// 100 MB = 100 * 1024 KB = 102,400 KB

// restart reason detected
#define LAST_REASON_FILE 	"/var/lib/murugan/last_reset_reason"

//  save current time when wi-fi (or) modbus config is applied
// #define BASIC_CONFIG_FILE 	"/var/lib/murugan/basic_config_time"

//  wifi config any changes means timestamp send
#define BASIC_CONFIG_TIME_FILE 	"/var/lib/murugan/basic_wifi_config_time"
#define WIFI_CONFIG_DIR 	"/etc/NetworkManager/system-connections"

//  service file when configuration change means that time timestamp showing
#define SERVICE_FILE 		"/etc/systemd/system/iaq.service"

//  service file active or inactive send to indicate send 1 or 0
#define SERVICE_NAME 		"iaq.service"

static int current_fty = 0;

// time_t last_successful_publish = 0;   // Add this line



uint32_t app_uptime_seconds = 0;

time_t last_uptime_check = 0;
uint32_t last_app_uptime = 0;
//time_t last_health_publish = 0;
int service_down_detected = 0;
int health_stale_detected = 0; 
int thread_leak = 0;

static time_t thread_check_start_time;
static int thread_start_count;

int login_auther_failed = 0;
int tls_valid = 0;
int ntp_event_time_change = 0;

//   Network/Connectivity	100–199 Network/Connectivity

//  Error code for 101 =======> NET_DOWN
static int get_network_status(int *network_down)
{
  char buf[128] = {0};
  FILE *fp;

  // int status;

  fp = popen("ip -4 addr show dev $(ip route | awk '/default/ {print $5}' | head -1) 2>/dev/null | grep -q \"inet \" && echo 0 || echo 1", "r");
  // printf("%s\n", fp);
  if (fp)
  {
    if (fgets(buf, sizeof(buf), fp))
    {
      // status = atoi(buf);
      *network_down = atoi(buf); // 0 means network_up, 1 means network_down
      //  printf("network status %d\n", status);
    }
    /* else
    {
      *network_down = 1;
    } */
    pclose(fp);
  }
  /* else
  {
    *network_down = 1;
  } */
  return 0;
}

//  Error code for 103 =======> GATEWAY_UNREACHABLE
static void check_gateway(HealthData_t *data)
{
  static time_t last = 0;
  time_t now = time(NULL);

  if (now - last < 10)
  {
    return;
  }
  last = now;

  FILE *f = popen("ip route | awk '/default/ {print $3}'", "r");
  if (f)
  {
    if (fgets(data->gateway_ip, sizeof(data->gateway_ip), f))
    {
      data->gateway_ip[strcspn(data->gateway_ip, "\n")] = '\0';
    }
    pclose(f);
  }

  if (data->gateway_ip[0] == '\0')
  {
    strcpy(data->gateway_ip, "192.168.0.1");
  }

  char cmd[128];

  snprintf(cmd, sizeof(cmd), "ping -c3 -W1 %s > /dev/null 2>&1", data->gateway_ip);
  int failed = (system(cmd) != 0);


  data->ping_fail_count -= data->ping_results[data->ping_index];
  data->ping_results[data->ping_index] = failed;
  data->ping_fail_count += failed;
  data->ping_index = (data->ping_index + 1) % 12;
}

//  400–499 Storage/Filesystem

/**********  Pine Device Health Storage for ---> mnemonic for "strg" **********/

//  Error code for  401 =======> DISK_HIGH, Error code for  402	=======> DISK_CRIT
static int get_disk_usage_percent(uint16_t *disk_percent)
{
  char buf[16] = {0};
  FILE *fp;

  // Disk %
  fp = popen("df / --output=pcent | tail -1 | tr -d ' %'", "r");
  if (fp)
  {
    if (fgets(buf, sizeof(buf), fp)) 
    {
      *disk_percent = (uint16_t)atoi(buf);
    }
    pclose(fp);
  }
  return 0;
}

/* static int get_total_ram_kb(uint32_t *ram_kb)
{

  char buf[32] = {0};
  FILE *fp;
  // RAM
  fp = popen("grep MemTotal /proc/meminfo | tr -d ',' | awk '{print $2}'", "r");
  if (fp) 
  {
    if (fgets(buf, sizeof(buf), fp))
    { 
      *ram_kb = atoi(buf);
    }
    pclose(fp);
  }
  return 0;
} */


//  1200–1299 Power/Hardware

//  Error code for  1202 =======> OVER_TEMP
static int get_soc_temperature(float *soc_temp)
{
  FILE *fp;

  // Temperature
  fp = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
  if (fp) 
  {
    float t;
    if (fscanf(fp, "%f", &t) == 1) 
    {
      *soc_temp = t / 1000.0f;
    }
    fclose(fp);
  }
  return 0;
}

//  Error code for  1201 =======> BROWNOUT
static int get_brownout_status(int *brownout)
{
  // Simple brownout detection (first run = no alert)
  static int first = 1;
  if (first) 
  {
    *brownout = 0; // change logic in main if needed
    first = 0;
  }
  else
  {
    *brownout = 0;
  }
  return 0;
}


/* Service / Process releated ===> Error codes for 1001 to 1005 */

/* Error code for 1001 =======> SRV_DOWN */
static void check_srv_down(void)
{
  time_t now = time(NULL);

  if (last_uptime_check == 0)
  {
    last_uptime_check = now;
    last_app_uptime = app_uptime_seconds; 
    service_down_detected = 0;
    // last_uptime_check = time(NULL);
    return;
  }

  if (now - last_uptime_check >= 30)
  {
    // static uint32_t last_val = 0;
    //  printf("aapp_uptime_seconds :%d\n", app_uptime_seconds);
    if (app_uptime_seconds == last_app_uptime)
    {
      service_down_detected = 1;   // this for main indicating for srv down
    }
    else
    {
      service_down_detected = 0;
      //last_app_uptime = app_uptime_seconds;
    }

    last_app_uptime = app_uptime_seconds;
    last_uptime_check = now;
    // last_val = app_uptime_check;
    //  last_uptime_check = time(NULL);
  }
}


/* Error code for 1002 =======> HEALTH_STALE */
static void check_health_stale(time_t now)
{
  const int INTERVAL = 180;
  if (last_health_publish == 0)
  {
    last_health_publish = now;
    health_stale_detected = 0;
    return;
  }
  if (now - last_health_publish > INTERVAL * 2)
  {
    health_stale_detected = 1;   // this for main indicating for health stale
  }
  else
  {
    health_stale_detected = 0;
  }
}


/* Error code for 1003 =======> CPU_HIGH */
/* static float cpu_usages(float *cpu_us)
{
  static unsigned long long last_total = 0, last_idle = 0;
  FILE *fp =  fopen("/proc/stat", "r");
  if (fp == NULL)
  {
    perror("failed to open for proc stat spu");
    exit(-1);
  }


  unsigned long long u, n, s, i, io, irq, sirq, st;
  fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &u, &n, &s, &i, &io, &irq, &sirq, &st );


  unsigned long long total = u + n + s + i + io + irq + sirq + st;
  unsigned long long idle  = i + io;

  float cpu_percent = 0.0f;

  if (last_total != 0)
G  {
    unsigned long long dt = total - last_total;
    unsigned long long di = idle - last_idle;

    cpu_percent = 100.0f * (dt - di) / (float) dt;
  }

  last_total = total;
  last_idle  = idle;

  printf("CPU usage : %.2f\n", cpu_percent);

  return cpu_percent;
} */

static float cpu_usages(float *cpu_usage)
{
  char buf[64] = {0};

  //  FILE *fopen(const char *pathname, const char *mode);
  // FILE *fp = popen("top -bn1 | grep '^%Cpu' | awk '{printf \"%.1f%%\\n\", 100 - $8}'","r");
 // FILE *fp = popen("top -bn1 | grep '^%Cpu' | awk '{print 100 - $8}'","r");
  FILE *fp = popen("top -bn1 | grep '^%Cpu' | awk '{printf \"%.1f\", 100 - $8}'", "r");
  if (fp == NULL)
  {
    perror("cannot popen the cpu usage");
    *cpu_usage = 0.0f;
    exit(-1);
  }

  //  char *fgets(char *s, int size, FILE *stream);
  if (fgets(buf, sizeof(buf), fp) != NULL)
  {
    //  float strtof(const char *nptr, char **endptr);
    *cpu_usage = atof(buf);// strtof(buf, NULL);//roundf(atof(buf) * 10.0f) / 10.0f; // strtof(buf, NULL); //atof(buf); 
  }
  else
  {
    *cpu_usage = 0.0f;
  }
  //printf("******CPU usage : %s\n", buf);
  pclose(fp);
  return 0;
}


static float ram_mem_usages(float *ram_mem_usage)
{
  char buf[32];

  //  FILE *popen(const char *command, const char *type);
  // FILE *fp = popen("free | awk '/Mem/{printf \"%.1f%%\\n\", $3/$2 * 100}'", "r");
  FILE *fp = popen("free | awk '/Mem/{printf \"%.1f\", $3/$2 * 100}'", "r");
  if (fp == NULL)
  {
    perror("cannot open the ram usage cmd");
    *ram_mem_usage = 0.0f;
    exit(-1);
  }

  //  char *fgets(char *s, int size, FILE *stream);
  if (fgets(buf, sizeof(buf), fp) != NULL)
  {
    *ram_mem_usage = atof(buf); // strtof(buf, NULL);// atof(buf); 
  }
  else
  {
    *ram_mem_usage = 0.0f;
  }

  // printf("******Ram Usage :%s", buf);
  pclose(fp);
  return 0;
}

/* Error code for 1004 =======> MEM_HIGH */
/* static uint32_t get_total_ram_kb(uint32_t *ram_kb)
{
  char buf[32] = {0};
  FILE *fp = popen("grep MemTotal /proc/meminfo | awk '{print $2}'", "r");
  if (fp == NULL)
  {
    perror("cannot open the memtotal for ram");
    exit(-1);
  }

  if (fgets(buf, sizeof(buf), fp))
  {
    *ram_kb = atoi(buf);
  }
  pclose(fp);
  return 0;
}


static uint32_t get_availble_ram_kb(float *ram_kb_per)
{
  char buf[32] = {0};
  FILE *fp = popen("grep MemAvailable /proc/meminfo | awk '{print $2}'", "r");
  if (fp == NULL)
  {
    perror("cannot open the memory available");
    exit(-1);
  }

  uint32_t avail = 0;
  if (fgets(buf, sizeof(buf), fp))
  {
    avail = atoi(buf);
  }

  uint32_t total_ram_kb = 0;
  get_total_ram_kb(&total_ram_kb);

  if (total_ram_kb == 0)
  {
    *ram_kb_per = 0.0f;
    return 0;
  }
 
  // printf("total ram_kb per :%d\n", total_ram_kb); 
  // float used_percent = 100.0f - (100.0f * avail / total_ram_kb);
  float used_percent = 100.0f - (100.0f * avail / (float)total_ram_kb);

  // printf("total ram_kb : %u, available : %u, used: %.1f%%\n", total_ram_kb, avail, used_percent);

  printf("****** RAM usage : %.1f\n\n", used_percent);
  *ram_kb_per = used_percent;
  return 0;
} */

/* Error code for 1005 =======> THREAD_LEAK */
// threads leak
static int count_threads(pid_t pid)
{
  char path[64];
  snprintf(path, sizeof(path), "/proc/%d/task", pid);
  DIR *d = opendir(path);
  if (!d)
  {
    perror("opendir failed");
    return -1;
  }

  int count = 0;
  struct dirent *e;
  while ((e = readdir(d)) != NULL)
  {
    if (e->d_name[0] >= '0' && e->d_name[0] <= '9')
    {
      count++;
    }
  }
  closedir(d);
  return count;
}

static void check_thread_leak()
{
  pid_t pid = getpid();
  int current = count_threads(pid);
  if (current < 0)
  {
    return;
  }

  time_t now = time(NULL);
  if (thread_check_start_time == 0)
  {
    thread_check_start_time = now;
    thread_start_count = current;
    //  printf("baseline thread count : %d\n", current);
    return;
  }

  double elapes = difftime(now, thread_check_start_time);
  if (elapes >= 600)
  {
    int increase = current - thread_start_count;
    if (increase > 10)
    {
      //  printf("error code 1005 (thread leak detected) +%d threads in %.0f seconds\n", increase, elapes);
      thread_leak = 1;    // this for main indicating for thread leak
    }
    else
    {
      thread_leak = 0;
    }
    thread_check_start_time = now;
    thread_start_count = current;
  }
  //sleep(60);
}

//  1000–1099 Services/Processes

/* Error code for 1101 =======> AUTH_FAIL_LOCAL */
static void system_login_auth_failed(void)
{
  static int alert = 0;
  int count = 0;
  char cmd[512];

  //  int snprintf(char *str, size_t size, const char *format, ...);
  snprintf(cmd, sizeof(cmd), "journalctl --since '2 minutes ago' --no-pager -q | grep -i -E 'FAILED LOGIN.*Authentication failure|incorrect password attempt' | grep -v -i sshd | wc -l");

  //  FILE *popen(const char *command, const char *type);
  FILE *fp = popen(cmd, "r");
  if (fp == NULL)
  {
    perror("cannot open for auth failed");
  }
  else
  {
    //  int fscanf(FILE *stream, const char *format, ...);
    fscanf(fp, "%d", &count);
  }
  pclose(fp);
  // printf("Author failed count :%d\n", count);

  if (count > AUTH_FAILED)
  {
    if (alert == 0)
    {
      //  printf("1101 Auth failed\n");
      login_auther_failed = 1;     // this for main indicating for author failed local login
      alert = 1;
    }
  }
  else if (count == 0)
  {
    alert = 0;
    login_auther_failed = 0;     // this for back to zero set
  }
}

/* Error code for 1102 =======> CERT_INVALID */
static void tls_vaild_failure(void)
{
  static int indicate = 0;
  int counts = 0;
  char cmds[512];

  snprintf(cmds, sizeof(cmds), "journalctl --since '1 minute ago' --no-pager -q 2>/dev/null | "
         "grep -i -E 'certificate verify failed|SSL certificate problem|"
         "unable to get local issuer certificate|self signed certificate|"
         "self-signed certificate in certificate chain|certificate has expired|"
         "hostname mismatch|tlsv1 alert unknown ca|"
         "ERR_SSL|gnutls.*handshake.*failed' | "
         "wc -l");
  FILE *fps = popen(cmds, "r");
  if (fps == NULL)
  {
    perror("cannot open for tls failed");
  }
  else
  {
    fscanf(fps, "%d", &counts);
  }
  pclose(fps);
  // printf("Tls valid Failed counts : %d\n", counts);

  if (counts > TLS_FAILED)
  {
    if (indicate == 0)
    {
      //  printf("1102 TLS Failed\n");
      tls_valid = 1;  // this for indicating for tls validation failure
      indicate = 1;
    }
  }
  else if (counts == 0)
  {
    indicate = 0;
  }
}

/* Error code for 1102 =======> CERT_INVALID */
static void ntp_time_change(void)
{
  static int time_indicate = 0;
  int countss = 0;
  char cmdds[512];

  snprintf(cmdds, sizeof(cmdds), "journalctl --since '2 minutes ago' --no-pager -q 2>/dev/null""| grep -i 'Time jumped backwards' ""| wc -l");

  FILE *fpt = popen(cmdds, "r");
  if (fpt == NULL)
  {
    perror("cannot open ntp time changed");
  } 
  else
  {
    fscanf(fpt, "%d", &countss);
  }
  pclose(fpt);
  //  printf("clock tamper time change count : %d\n", countss);

  if (countss > TIME_CHANGE)
  {
    if (time_indicate == 0)
    {
      //  printf("1103 NTP clock tamper time change\n");
      ntp_event_time_change = 1; // this for indicating for ntp time change
      time_indicate = 1;
    }
  }
  else if (countss == 0)
  {
    time_indicate = 0;
  }
}

/**********  Pine Device Health total time device power on and restart Uptime for ---> mnemonic for "upt" **********/

static uint32_t get_device_uptime_minutes(uint32_t *uptime_device)
{
  char buf[32];
  // uint32_t min;

  //  FILE *popen(const char *command, const char *type);
  FILE *fp = popen("awk '{print int($1/60)}' /proc/uptime", "r");
  if (fp == NULL)
  {
    perror("cannot open the uptime devices");
    exit(-1);
  }

  //  char *fgets(char *s, int size, FILE *stream);
  if (fgets(buf, sizeof(buf), fp))
  {
    *uptime_device = atoi(buf);
  }
  // printf("*********uptime %d\n\n", *uptime_device);

  pclose(fp);
  return 0;
}

static float pineBoard_cpu_thermal_temp(float *cpu_thermal)
{
  char buf[32];

  //  FILE *popen(const char *command, const char *type);
  FILE *fp = popen("awk '{printf \"%.1f\", $1/1000}' /sys/class/thermal/thermal_zone0/temp", "r");
  if (fp == NULL)
  {
    perror("cannot open pine board cpu thermal");
    exit(-1);
    *cpu_thermal = 0.0f;
  }

  //  char *fgets(char *s, int size, FILE *stream);
  if (fgets(buf, sizeof(buf), fp) != NULL)
  {
    *cpu_thermal = atof(buf); //strtof(buf, NULL);
  }
  else
  {
    *cpu_thermal = 0.0f;
  }

  //  printf("Pine Board CPU Temperature. thermal_zone0: cpu ---> %.1f°C\n", *cpu_thermal);
  pclose(fp);
  return 0;
}

/**************************************************************************************************************************/

long long get_mrt_timestamp(void)
{
    if (last_successful_publish == 0) 
    {
        return 0;
    }
    return (long long)last_successful_publish * 1000LL;
}

/* firmware update time for timestamp  send */

/* Get current firmware timestamp */
long long get_futFirmware_timestamp(void)
{
  struct stat st;

  //  firmware path for /boot ---> boot directory
  if (stat(FIRMWARE_MARKER_PATH, &st) != 0)
  {
    perror("stat /boot file failed");
  }
  return (long long)st.st_mtime * 1000LL;
}

/* Ensure directory and file exist */
// static void ensure_sentfile(void)
//{
  /* check user's permissions for a file */
  //  int access(const char *pathname, int mode);

/*  if (access(LAST_SENT_DIR, F_OK) != 0)
  {
    int ret = system("sudo mkdir -p /var/lib/murugan");
    if (ret != 0)
    {
      perror("Failed to create dirctory murugan");
      mkdir(LAST_SENT_DIR, 0775);
    }
  }

  if (access(LAST_SENT_FILE, F_OK) != 0)
  {
    int ret = system("sudo touch /var/lib/murugan/futFirmware_sent");
    if (ret != 0)
    {
      perror("failed to create file futFirmware");
    }
    system("sudo chmod 666 /var/lib/murugan/futFirmware_sent");
  }
  else
  {
    system("sudo chmod 666 /var/lib/murugan/futFirmware_sent 2>/dev/null || chmod 666 /var/lib/murugan/futFirmware_sent");
  }
} */

// Helper: ensure directory and file exist with proper permissions
static void ensure_sentfile(void)
{
    if (access(LAST_SENT_DIR, F_OK) != 0) 
    {
        mkdir(LAST_SENT_DIR, 0775);
        system("sudo mkdir -p /var/lib/murugan 2>/dev/null");
    }
    if (access(LAST_SENT_FILE, F_OK) != 0) 
    {
        system("sudo touch /var/lib/murugan/futFirmware_sent");
        system("sudo chmod 666 /var/lib/murugan/futFirmware_sent");
    } 
    else 
    {
        system("sudo chmod 666 /var/lib/murugan/futFirmware_sent 2>/dev/null || chmod 666 /var/lib/murugan/futFirmware_sent");
    }
}

/* Read last sent timestamp */
long long read_lastsend_firmware(void)
{
  ensure_sentfile();

  //  open the file to read for ---> /var/lib/zedbee/futFirmware_sent
  FILE *fp = fopen(LAST_SENT_FILE, "r");
  if (!fp)
  {
    perror("fopen read failed for firmware file");
    return 0;
  }

  long long ts = 0;

  // fscanf for file for a what the file
  fscanf(fp, "%lld", &ts);

  fclose(fp);

  return ts;
}

/* Write last sent timestamp */
void write_last_send_firmware(long long ts)
{
  ensure_sentfile();

  //  open the file to read for ---> /var/lib/zedbee/futFirmware_sent
  FILE *fp = fopen(LAST_SENT_FILE, "w");
  if (!fp)
  {
    perror("fopen write to failed for firmware file");
    return;
  }

  fprintf(fp, "%lld\n", ts);
  fclose(fp);
}


/* decide for firmware timestamp */
int send_futFirmware(long long *ts_out)
{
  long long current = get_futFirmware_timestamp();
  long long last_sent = read_lastsend_firmware();

  if (ts_out)
  {
    *ts_out = current;
  }

  /* if (last_sent == 0)
  {
    return 1;
  }
  if (current > last_sent)
  {
    return 1;
  } */

  if (last_sent == 0 || current > last_sent)
  {
    return 1;
  }

  return 0;
}

void futFirmware_send(long long ts)
{
  write_last_send_firmware(ts);
}


/* fty - Firmware Update Type (0 = manual, 1 = auto  */
void set_fty_update(int type)
{
  if (type == 0 || type == 1)
  {
    current_fty = type;
  }
}

int get_fty_value(void)
{
  return current_fty;
}

/*int send_fty(long long *fut_ts_out)
{
  return send_futFirmware(fut_ts_out);
} */


/* rlogp - Reserved log storage percentage (1-100)% */

// this program log store for automatical take size

static uint16_t get_log_storage_percent(void)
{
  struct statvfs fs_stats;
  struct dirent *entry;
  struct stat st;

  DIR *dir;
  off_t total_bytes = 0;
  uint64_t max_log_kb = 0;


  // int statvfs(const char *path, struct statvfs *buf);
  if (statvfs("/", &fs_stats) != 0)
  {
    return 0;
  }

  uint64_t free_bytes = (uint64_t)fs_stats.f_bavail * fs_stats.f_frsize;
  uint64_t free_kb = free_bytes / 1024;

  // Auto quota 10% of free space
  max_log_kb = (free_kb * LOG_PERCENT_FREE) / 100;

  // safety limits
  if (max_log_kb < 1024)
  {
    max_log_kb = 1024;   // min 1 MB
  }

  if (max_log_kb > 5ULL * 1024 * 1024) // max 5 GB
  {
    max_log_kb = 5ULL * 1024 * 1024;
  }

  if (max_log_kb == 0)
  {
    max_log_kb = 10240;
  }

  // open the log file
  dir = opendir(LOG_DIR_PATH);
  if (!dir)
  {
    return 0;
  }

  while ((entry = readdir(dir)) != NULL)
  {
    const char *name = entry->d_name;

    //  must be exactly "log_YYYY-MM-DD.txt"
    //  length must exactly 19 charactes

    if (strlen(name) != 19)
    {
      continue;
    }

    // start with "log_"
    if (strncmp(name, "log_", 4) != 0)
    {
      continue;
    }

    // end with ".txt"
    if (strcmp(name + 15, ".txt") != 0)
    {
      continue;
    }

    //  Positions 4 to 14 must be YYYY-MM-DD with digits and hyphens
    // Format: log_2025-12-31.txt --> positions:
    //         0123456789012345678  ---> this for count totaly coming 19
    //         log_YYYY-MM-DD.txt

    if (name[4] < '0' || name[4] > '9' ||
	name[5] < '0' || name[5] > '9' ||
	name[6] < '0' || name[6] > '9' ||
	name[7] < '0' || name[7] > '9' ||
	name[8] != '-'||
	name[9] < '0' || name[9] > '9' ||
	name[10] < '0' || name[10] > '9' ||
	name[11] != '-'||
	name[12] < '0' || name[12] > '9' ||
	name[13] < '0' || name[13] > '9')
    {
	continue;
    }

    // get size;
    char fulPath[512];

    snprintf(fulPath, sizeof(fulPath), "%s/%s", LOG_DIR_PATH, name);

    if (stat(fulPath, &st) == 0 && S_ISREG(st.st_mode)) 
    {
      total_bytes += st.st_size;
    }
  }
  closedir(dir);

  off_t total_kb = (total_bytes + 1023) / 1024;

  if (total_kb == 0)
  {
    return 0;
  }

  // uint32_t percent = (uint32_t)((total_kb * 100LL) / max_log_kb);

  // Use 64-bit math, then clamp
  uint64_t numerator = (uint64_t)total_kb * 100;
  uint32_t percent = (uint32_t)(numerator / max_log_kb);

  if (percent > 100)
  {
    percent = 100;
  }

  return(uint16_t)percent;
}

// down program log store for manual set buffer size 1024 1MB
/* static uint16_t get_log_storage_percent(void)
{
  DIR *dir;
  struct dirent *entry;
  struct stat st;
  off_t total_bytes = 0;

  dir = opendir(LOG_DIR_PATH);
  if (!dir)
  {
    return 1;
  }

  while ((entry = readdir(dir)) != NULL)
  {
    if (strncmp(entry->d_name, "log_", 4) == 0 && strlen(entry->d_name) == 19 && strcmp(entry->d_name + 15, ".txt") == 0)
    {
      char fulPath[512];
      snprintf(fulPath, sizeof(fulPath), "%s%s", LOG_DIR_PATH, entry->d_name);

      if (stat(fulPath, &st) == 0 && S_ISREG(st.st_mode))
      {
	total_bytes += st.st_size;
      }
    }
  }
  closedir(dir);

  printf("\ntotal bytes : %ld\n\n", total_bytes);
  off_t total_kb = (total_bytes + 1023) / 1024;
  if (total_kb == 0)
  {
    return 0;
  }

  // Real percentage: e.g., 330 KB → ~0.3% → rounded to 0 or 1
  uint32_t percent = (uint32_t)((total_kb * 100LL) / MAX_LOG_STORAGE_KB);
 
  if (percent > 100)
  {
    percent = 100;
  }

  return (uint16_t)percent;

  // this like comming ---> log.txt storage tracked 

   Current Log Sizer		logp Value 	Meaning
     330 KB			0		< 1% (too small)
     1 MB			1		1%
     10 MB			10		10%	
     50 MB			50		Half full
     100 MB			100		Full → alert!	
} */



/*  rstr ---> restart reason detection (1-99) */

void save_reset_reason(uint8_t reason)
{
  mkdir("/var/lib/murugan", 0775);

  FILE *f = fopen(LAST_REASON_FILE, "w");
  if (f)
  {
    fprintf(f, "%u", reason);
    fclose(f);
  }
}

static uint8_t detected_reset_reason(void)
{
  uint8_t reason = 0;
  // check saved manual bms reset
  FILE *f = fopen(LAST_REASON_FILE, "r");
  if (f)
  {
    uint8_t saved = 0;
   /* if (fscanf(f, "%hhu", &saved) == 1)
    {
      if (saved == 3 || saved == 4)
      {
	reason = saved;
      }
     
    } */
    if (fscanf(f, "%hhu", &saved) == 1 && (saved == 3 || saved == 4)) 
    {
      reason = saved;
    }
    fclose(f);
    unlink(LAST_REASON_FILE);
    return reason;
  }


  // 2. Watchdog reset
  if (system("journalctl -b -1 2>/dev/null | grep -qi 'watchdog.*reset'") == 0) 
  {
    return 2;
  }

  // 3. Power failure / crash (previous boot not clean)
  if (system("journalctl --list-boots 2>/dev/null | "
               "awk 'NR==2 {if ($NF != \"(+)\") exit 0} END {exit 1}'") == 0) 
  {
    return 1;
  }

  // watchdog reset
/*  if (system("journalctl -b -1 2>/dev/null | grep -qi watchdog") == 0)
  {
    return 2;
  }

  if (system("journalctl --list-boots | head -2 | tail -1 | grep -qi clean") != 0)
  {
    return 1;  // Power failure / crash
  } */
  /*FILE *fp = popen("journalctl -b -1 --no-pager 2>/dev/null | grep -i 'Power.*press' | head     -1", "r");
  if (fp)
  {
    char buf[256];
    int clean = (fgets(buf, sizeof(buf), fp) != NULL);
    pclose(fp);
    if (!clean)
    {
      return 1;
    }
  } */

  //printf("+++++ reason : %d\n", reason);
  return 0;
}

//  Wifi Signal Strength in dBm

static float get_wifi_rssi(void)
{
  char buf[128] = {0};
  float rsi = 0.0f;

  //  FILE *popen(const char *command, const char *type);
  FILE *fp = popen("iw dev $(iw dev | awk '$1==\"Interface\"{print $2}' | head -1) link 2>/dev/null | grep 'signal:' | awk '{print $2}'", "r");
  if (fp == NULL)
  {
    perror("cannot open the wifi signal strength");
  }
  //  char *fgets(char *s, int size, FILE *stream);
  if (fgets(buf, sizeof(buf), fp) != NULL)
  {
    //  int sscanf(const char *str, const char *format, ...);
    sscanf(buf, "%f", &rsi);
    // printf("wifi signal strenth : %.1f\n", rsi);
  }
  return rsi;
}

// ssid wifi connect or check and wifi name showing
static void get_wifi_ssid(char *ssidBuf, char bufSize)
{
  FILE *fp;
  char line[256];
  ssidBuf[0] = '\0';

  fp = popen("iw dev $(iw dev | awk '$1==\"Interface\"{print $2}' | head -1) link 2>/dev/null | grep 'SSID:'", "r");
  if (fp == NULL)
  {
    perror("cannot open the ssid wifi network");
  }

  if (fgets(line, sizeof(line), fp) != NULL)
  {
    char *ssidSt = strstr(line, "SSID:");
    if (ssidSt)
    {
      ssidSt += 5;
      while (*ssidSt == ' ' || *ssidSt == '\t')
      {
	ssidSt++;
      }

      char *end = strchr(ssidSt, '\n');
      if (end)
      {
	*end = '\0';
      }

      strncpy(ssidBuf, ssidSt, bufSize - 1);
      ssidBuf[bufSize - 1] = '\0';
    }
  }
  pclose(fp);
}


/* wifi config any chanegs mean that time. timestamp showing */
static void saveBasicConfigTime(void)
{
  struct stat st = {0};
  if (stat("/var/lib/murugan", &st) ==  -1)
  {
    mkdir("/var/lib/murugan", 0755);
  }

  FILE *fp = fopen(BASIC_CONFIG_TIME_FILE, "w");
  if (fp)
  {
    struct timespec ts;

    //  int clock_gettime(clockid_t clockid, struct timespec *tp);
    clock_gettime(CLOCK_REALTIME, &ts);

    uint64_t ms = (uint64_t)ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL;
    fprintf(fp, "%lu\n", ms);
    fclose(fp);
    //  rintf("timestamp wifi or static config changed :%lu ms (%s)\n", ms, BASIC_CONFIG_TIME_FILE);
  }
  else
  {
    perror("Error cannot write timestamp file");
  }
}

/* static uint64_t get_wifi_config_time(void)
{
  int in_fd = inotify_init();
  if (in_fd < 0)
  {
    perror("inotify_init failed");
    return 1;
  }

  int wd = inotify_add_watch(in_fd, WIFI_CONFIG_DIR, IN_CREATE |IN_DELETE | IN_MODIFY | IN_MOVED_TO | IN_MOVED_FROM);
  if (wd < 0)
  {
    perror("inotify add watch failed on" WIFI_CONFIG_DIR);
    printf("run with sudo user\n");
    close(in_fd);
    return 0;
  }
  printf("WiFi config watcher started\n");
  printf("Watching : %s\n", WIFI_CONFIG_DIR);

  char buffer[4096];

  ssize_t len = read(in_fd, buffer, sizeof(buffer));
  if (len > 0)
  {
    saveBasicConfigTime();

    //  optionally this one, reload NetworkManager connections
    system("nmcli connection reload > /dev/null 2>&1");
  }


  inotify_rm_watch(in_fd, wd);
  close(in_fd);

  //  Read back the timestamp
  uint64_t ts = 0;
  FILE *fp = fopen(BASIC_CONFIG_TIME_FILE, "r"); 
  if (fp)
  {
    fscanf(fp , "%lu", &ts);
  }

  return ts;
} */

/* static uint8_t detect_reset_reason(void)
{
  uint8_t reason = 0;

  FILE *f = fopen(RESET_REASON_FILE, "r");
  if (f)
  {
    uint8_t saved;
    if (fscanf(f, "%hhu", &reason) == 1)
    {
      fclose(f);

      unlink(RESET_REASON_FILE);
      if (reason >= 1 && reason <= 99)
      {
	return reason;:wq:wq
	
      }
    }
    fclose(f);
  }

  // 1 power failure.

  // 2. Watchdog reset
  if (system("dmesg | grep -q 'watchdog'") == 0) 
  {
    return 2;
  }

  return 0;
}

void saveRst(uint8_t reason)
{
  system("mkdir -p /var/lib/murugan");

  FILE *f = fopen(RESET_REASON_FILE, "w");
  if (f)
  {
    fprintf(f, "%u", reason);
    fclose(f);
  }
} */


/* #include <pthread.h>
#include <sys/inotify.h>
#include <unistd.h> */

// Buffer big enough for multiple events
#define EVENT_BUF_LEN (1024 * (sizeof(struct inotify_event) + 16))

void *wifi_config_watcher_thread(void *arg)
{
    (void)arg;  // unused

    int in_fd = inotify_init();
    if (in_fd < 0) 
    {
        perror("inotify_init failed in watcher thread");
        return NULL;
    }

    int wd = inotify_add_watch(in_fd, WIFI_CONFIG_DIR, IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVED_TO | IN_MOVED_FROM);
    if (wd < 0) 
    {
        perror("inotify add watch failed on " WIFI_CONFIG_DIR);
        close(in_fd);
        return NULL;
    }

    // printf("WiFi config watcher started (background thread)\n");
   //  printf("Watching : %s\n", WIFI_CONFIG_DIR);

    char buffer[EVENT_BUF_LEN];

    while (1) 
    {
        ssize_t len = read(in_fd, buffer, EVENT_BUF_LEN);
        if (len < 0) 
	{
            if (errno == EINTR) continue;
            perror("read inotify");
            break;
        }

        // Process all events in the buffer
        for (char *ptr = buffer; ptr < buffer + len; ptr += sizeof(struct inotify_event) + ((struct inotify_event*)ptr)->len) 
	{
            // Any event means config possibly changed
            saveBasicConfigTime();  // This updates the timestamp file
            system("nmcli connection reload > /dev/null 2>&1");
        }
    }

    inotify_rm_watch(in_fd, wd);
    close(in_fd);
    return NULL;
}

static uint64_t get_wifi_config_time(void)
{
    uint64_t ts = 0;
    FILE *fp = fopen(BASIC_CONFIG_TIME_FILE, "r");
    if (fp) 
    {
        fscanf(fp, "%lu", &ts);
        fclose(fp);
    }

    // If file doesn't exist yet, return 0 or current time as fallback
    return ts;
} 

/* static int serviceFile_get_time(long long *epoch_ms)
{
  struct stat st;
  if (stat(SERVICE_FILE, &st) != 0)
  {
    perror("stat failed");
    return 1;
  } */

  /* convert seconds to epoch milliseconds */
  // *epoch_ms = (long long)st.st_mtime * 1000;
  // printf("service config timestamp :%lld\n", *epoch_ms);
 // return 0;
// } */
static int serviceFile_get_time(long long *epoch_ms)
{
    struct stat st;
    if (stat(SERVICE_FILE, &st) != 0)
    {
        // perror("stat failed");   // Remove noisy perror
        *epoch_ms = 0;
        return -1;
    }

    // Safe time formatting
    time_t mtime = st.st_mtime;
    struct tm *tm = localtime(&mtime);
    if (tm == NULL)
    {
        fprintf(stderr, "localtime failed for service file\n");
        *epoch_ms = 0;
        return -1;
    }

    char time_str[64];
    if (strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm) == 0)
    {
        fprintf(stderr, "strftime failed\n");
        *epoch_ms = 0;
        return -1;
    }

    // Convert to milliseconds
    *epoch_ms = (long long)mtime * 1000;
    return 0;
}


/* this for service active or inactive file. active means 1 and inactive means 0 */
static int get_service_stats_flag(void)
{
  FILE *fp;
  char buf[32] = {0};

  fp = popen("systemctl is-active " SERVICE_NAME, "r");
  if (!fp)
  {
    perror("popen failed");
    return 0;
  }

  if (fgets(buf, sizeof(buf), fp) == NULL)
  {
    pclose(fp);
    return 0;
  }
  pclose(fp);

  // remove new line 
  buf[strcspn(buf, "\n")] = 0;

  if (strcmp(buf, "active") == 0)
  {
    return 1;
  }
  else if (strcmp(buf, "inactive") == 0)
  {
    return 0;
  }
  return 0;
} 


/* iaq service file when restart time or seconds. */
static uint64_t service_restart_time(void)
{
  char buf[256] = {0};
  uint64_t start_sec;
  uint64_t uptime_sec;
  time_t now;

  FILE *fp = popen("systemctl show " SERVICE_NAME" --property=ActiveEnterTimestamp --value", "r");
  if (fp == NULL)
  {
    perror("cannot open the iaq service file uptime");
    exit(-1);
  }

  if (fgets(buf, sizeof(buf), fp) == NULL)
  {
    perror("cannot get the service file");
    exit(-1);
  }

  struct tm tm = {0};

  if(!strptime(buf, "%a %Y-%m-%d %H:%M:%S", &tm))
  {
    perror("cannot time string format");
    exit(-1);
  }

  start_sec = mktime(&tm);
  //  printf("start seconds :%lu\n", start_sec);

  now = time(NULL);

  if (now < start_sec)
  {
    // printf("service start time\n");
    return 0;
  }
  
  uptime_sec = (uint64_t)(now - start_sec);

  //  printf("iaq service file uptime seconds :%lu\n", uptime_sec);

  return uptime_sec;

}
/* static uint64_t get_latest_wifi_mtime_ms(void)
{
    DIR *dir;
    struct dirent *ent;
    struct stat st;
    char path[512];
    uint64_t latest_ms = 0;

    dir = opendir(WIFI_CONFIG_DIR);
    if (!dir)
        return 0;

    while ((ent = readdir(dir)) != NULL)
    {
        if (!strstr(ent->d_name, ".nmconnection"))
            continue;

        snprintf(path, sizeof(path), "%s/%s",
                 WIFI_CONFIG_DIR, ent->d_name);

        if (stat(path, &st) == 0)
        {
            uint64_t ms =
                ((uint64_t)st.st_mtim.tv_sec * 1000ULL) +
                ((uint64_t)st.st_mtim.tv_nsec / 1000000ULL);

            if (ms > latest_ms)
                latest_ms = ms;
        }
    }

    closedir(dir);
    return latest_ms;
}

static uint64_t read_stored_time(void)
{
    FILE *fp = fopen(BASIC_CONFIG_TIME_FILE, "r");
    uint64_t t = 0;

    if (fp)
    {
        fscanf(fp, "%llu", (unsigned long long *)&t);
        fclose(fp);
    }
    return t;
}

static void write_stored_time(uint64_t t)
{
    FILE *fp = fopen(BASIC_CONFIG_TIME_FILE, "w");
    if (fp)
    {
        fprintf(fp, "%llu\n", (unsigned long long)t);
        fflush(fp);
        fsync(fileno(fp));
        fclose(fp);
    }
}

int get_wifi_basic_config_time(uint64_t *epoch_ms)
{
    uint64_t latest_ms;
    uint64_t stored_ms;

    if (!epoch_ms)
        return -1;

    latest_ms = get_latest_wifi_mtime_ms();
    if (latest_ms == 0)
        return -1;

    stored_ms = read_stored_time();

    if (latest_ms != stored_ms)
    {
        write_stored_time(latest_ms);
        *epoch_ms = latest_ms;
    }
    else
    {
        *epoch_ms = stored_ms;
    }

    return 0;
} */





int  getHealthData(HealthData_t *data)
{
  if (!data)
  {
    return -1;
  }

  // FIX: Increment app uptime every second (prevents false SRV_DOWN 1001)
  static time_t last_sec = 0;
  time_t now_sec = time(NULL);
  if (now_sec != last_sec)
  {
      app_uptime_seconds++;        // This makes uptime go up: 1, 2, 3...
      last_sec = now_sec;
  }

  data->disk_percent = 0;
  //data->ram_kb = 0;
  data->soc_temp = 0.0f;
  data->brownout = 0; 
  data->network_down = 1;

  get_network_status(&data->network_down);
  get_disk_usage_percent(&data->disk_percent);
  //get_total_ram_kb(&data->ram_kb);
  get_soc_temperature(&data->soc_temp);
  get_brownout_status(&data->brownout);

  check_gateway(data);

  /* Error codes for 1001 to 1005, Services / Processes */
  check_srv_down();
  check_health_stale(time(NULL));
  cpu_usages(&data->cpu_usage);
  ram_mem_usages(&data->ram_mem_usage);

  /* get_total_ram_kb(&data->ram_kb);
  get_availble_ram_kb(&data->ram_kb_per); */
  check_thread_leak();

  /* Error codes for 1100 to 1199, Security */
  system_login_auth_failed();
  tls_vaild_failure();
  ntp_time_change();

  // Pine Device Health 
  get_device_uptime_minutes(&data->uptime_device);
  pineBoard_cpu_thermal_temp(&data->cpu_thermal);

  // log storage
  data->reserved_log = get_log_storage_percent();


  // detect reset 
  data->rstr = detected_reset_reason(); // detect_reset_reason();

  //  wifi signal strength
  data->rsi = get_wifi_rssi();

  //  wifi ssid for example wifi name Raghul
  get_wifi_ssid(data->ssid, sizeof(data->ssid));

  
  //  when wifi connect and another wifi connect  that time timestamp show  
  data->wifiConfigTime = get_wifi_config_time();
   
/*  if (get_wifi_basic_config_time(&data->wifiConfigTime) != 0)
  {
    data->wifiConfigTime = 0;   // fallback
  } */





  // when service file any configuration changes means timestamp show
  serviceFile_get_time(&data->service_config_time_ms);

  // when service active or inactive. send 1 and send 0
  data->stats = get_service_stats_flag();

  // when service file restart time for seconds, srv ---> Service uptime 
  data->serviceResTime = service_restart_time();

  return 0;
}


/* printf("Disk:%3d%% | RAM:%6dKB | Temp:%5.1f°C\n", data->disk_percent, data->ram_kb, data->soc_temp);
   log_data("Disk:%3d%% | RAM:%6dKB | Temp:%5.1f°C\n", data->disk_percent, data->ram_kb, data->soc_temp); */

