#include "config.h"
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdarg.h>


DeviceInfo devices[MAX_DEVICES];
int total_devices = 0;
EnergyMeter_Data enemt[10];

//pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

EnergyMeter_Data energy[MAX_DEVICES];
int energy_count = 0;

RegisterInfo reg_info[MAX_PARAMETERS];
int total_registers = 0;

// log directory
static int ensure_log_directory(const char *dir_path)
{
  struct stat st = {0};
  uid_t uid = getuid();
  gid_t gid = getgid();
  if (stat(dir_path, &st) == -1)
  {
    if (mkdir(dir_path, 0755) == -1)
    {
      fprintf(stderr, "Failed to create directory %s: %s\n", dir_path, strerror(errno));
      return -1;
    }
    if (chown(dir_path, uid, gid) == -1)
    {
      fprintf(stderr, "Failed to set ownership for %s: %s\n", dir_path, strerror(errno));
      return -1;
    }
  }
  else
  {
    if (chmod(dir_path, 0755) == -1)
    {
      fprintf(stderr, "Failed to set permissions for %s: %s\n", dir_path, strerror(errno));
      return -1;
    }
    if (chown(dir_path, uid, gid) == -1)
    {
      fprintf(stderr, "Failed to set ownership for %s: %s\n", dir_path, strerror(errno));
      return -1;
    }
  }
  return 0;
}

int read_devices(void)
{
  FILE *file = fopen(DEVICE_PATH, "r");
  if (file == NULL)
  {
    fprintf(stderr, "Failed to open device.csv : %s\n", strerror(errno));
    return -1;
  }

  char line[MAX_LINE_SIZE];
  char data[MAX_DEVICES][MAX_COLS][MAX_LINE_SIZE];
  int row = 0;

  fgets(line, sizeof(line), file);

  while  (fgets(line, sizeof(line), file) && row < MAX_DEVICES)
  {
    char *token = strtok(line, ",");
    int  col = 0;

    while (token && col < 8)
    {
      token[strcspn(token, "\r\n")] = '\0';
      strncpy(data[row][col], token, MAX_LINE_SIZE-1);
      data[row][col][MAX_LINE_SIZE - 1] = '\0';
      token = strtok(NULL, ","); 
      col++;
    }
    if (col >= 6)
    {
      row++;
    }
  }
  fclose(file);

  total_devices = row;
  printf("Total flow meter Devices loaded: %d\n\n", total_devices);

  for (int i = 0; i < row; i++)
  {
    devices[i].id            = atoi(data[i][0]);   // Sno
    devices[i].ip            = strdup(data[i][1]);
    devices[i].port          = atoi(data[i][2]);
    devices[i].start_address = atoi(data[i][3]);   // Address
    devices[i].slave_id      = atoi(data[i][4]);   // slave ID   ← Correct
    devices[i].function_code = atoi(data[i][5]);   // FunctionCode
    devices[i].quantity      = atoi(data[i][6]);   // Quantity

    printf("Energy meter Elmeasure %-2d | IP: %-15s | Slave: %-3d | Addr: %-4d | FC: %d | Qty: %d\n",
	devices[i].id, devices[i].ip, devices[i].slave_id,
	devices[i].start_address, devices[i].function_code, devices[i].quantity);
  }
  printf("\n");
  return 0;
}

int read_registers(void)
{
    FILE *file = fopen(REGISTER_PATH, "r");

    if (file == NULL)
    {
        printf("Failed to open register.csv : %s\n", strerror(errno));
        return -1;
    }

    char line[MAX_LINE_SIZE];

    // Skip header
    fgets(line, sizeof(line), file);

    int row = 0;

    while (fgets(line, sizeof(line), file) && row < MAX_PARAMETERS)
    {
        char *token;

        // ===== Column 1 : S.No =====
        token = strtok(line, ",");

        // ===== Column 2 : Parameter =====
        token = strtok(NULL, ",");
        if (token)
        {
            token[strcspn(token, "\r\n")] = '\0';

            strncpy(reg_info[row].parameter,
                    token,
                    sizeof(reg_info[row].parameter) - 1);

            reg_info[row].parameter[
                sizeof(reg_info[row].parameter) - 1
            ] = '\0';
        }

        // ===== Column 3 : Register =====
        token = strtok(NULL, ",");
        if (token)
        {
            reg_info[row].reg = atoi(token);
        }

        // ===== Column 4 : Offset =====
        token = strtok(NULL, ",");
        if (token)
        {
            reg_info[row].offset = atoi(token);
        }

        row++;
    }

    fclose(file);

    total_registers = row;

    printf("\nTotal Registers Loaded : %d\n\n", total_registers);

    for (int i = 0; i < total_registers; i++)
    {
        printf("Parameter : %-15s Register : %-5d Offset : %-5d\n",
               reg_info[i].parameter,
               reg_info[i].reg,
               reg_info[i].offset);
    }

    printf("\n");

    return 0;
}

int get_register_offset(int reg)
{
    for (int i = 0; i < total_registers; i++)
    {
        if (reg_info[i].reg == reg)
        {
            return reg_info[i].offset;
        }
    }

    return -1;
}

char *get_parameter_name(int reg)
{
    for (int i = 0; i < total_registers; i++)
    {
        if (reg_info[i].reg == reg)
        {
            return reg_info[i].parameter;
        }
    }

    return NULL;
}

// log error message
void log_error(const char *str, ...)
{
  char dir_path[256];
  strncpy(dir_path, ERROR_LOG_FILE_PATH, sizeof(dir_path));

  dir_path[sizeof(dir_path) - 1] = '\0';

  char *last_slash = strrchr(dir_path, '/');
  if (last_slash)
  {
    *last_slash = '\0';
    if (ensure_log_directory(dir_path) == -1)
    {
      fprintf(stderr, "Cannot ensure error log directory %s\n", dir_path);
    }
  }
  FILE *file = fopen(ERROR_LOG_FILE_PATH, "a");
  if (file == NULL)
  {
    fprintf(stderr, "cannot open the error log file %s: %s\n", ERROR_LOG_FILE_PATH, strerror(errno));
    return;
  }

  va_list args;
  va_start(args, str);

  char buffer[1024];
  vsnprintf(buffer, sizeof(buffer), str, args);
  va_end(args);

  time_t now = time(NULL);
  char *time_str = ctime(&now);

  time_str[strcspn(time_str, "\n")] = '\0';
  fprintf(file, "[%s] %s\n", time_str, buffer);

  if (fchmod(fileno(file), 0644) == -1)
  {
    fprintf(stderr, "Failed to set permissions for %s: %s\n", ERROR_LOG_FILE_PATH, strerror(errno));
  }
  if (fchown(fileno(file), getuid(), getgid()) == -1)
  {
    fprintf(stderr, "Failed to set ownership for %s: %s\n", ERROR_LOG_FILE_PATH, strerror(errno));
  }
  fclose(file);
}

// log data message
void log_data(const char *str, ...)
{
  char filename[256];
  time_t now = time(NULL);
  struct tm *tm = localtime(&now);
  snprintf(filename, sizeof(filename), "%s%04d-%02d-%02d.txt", LOG_FILE_PATH, tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);

  char dir_path[256];
  strncpy(dir_path, LOG_FILE_PATH, sizeof(dir_path));
  dir_path[sizeof(dir_path) - 1] = '\0';

  size_t len = strlen(dir_path);

  if (len > 0 && dir_path[len - 1] == '/')
  {
    dir_path[len - 1] = '\0';
  }
  if (ensure_log_directory(dir_path) == -1)
  {
    fprintf(stderr, "Cannot ensure log directory %s\n", dir_path);
  }
  FILE *file = fopen(filename, "a");
  if (file == NULL)
  {
    fprintf(stderr, "cannot open the log file %s: %s\n", filename, strerror(errno));
    return;
  }

  va_list args;
  va_start(args, str);

  char buffer[1024];
  vsnprintf(buffer, sizeof(buffer), str, args);

  va_end(args);

  char *str_tm = ctime(&now);

  str_tm[strcspn(str_tm, "\n")] = '\0';
  fprintf(file, "[%s] %s\n", str_tm, buffer);

  if (fchmod(fileno(file), 0644) == -1)
  {
    fprintf(stderr, "Failed to set permissions for %s: %s\n", filename, strerror(errno));
  }
  if (fchown(fileno(file), getuid(), getgid()) == -1)
  {
    fprintf(stderr, "Failed to set ownership for %s: %s\n", filename, strerror(errno));
  }
  fclose(file);
}
