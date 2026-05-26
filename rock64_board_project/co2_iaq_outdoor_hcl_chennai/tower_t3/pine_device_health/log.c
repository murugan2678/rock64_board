#include "log.h"


static pthread_mutex_t log_mutex   = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t error_mutex = PTHREAD_MUTEX_INITIALIZER;

static char current_log_file[256] = "";
static int current_day = -1;

static void create_log_folder(void)
{
//  system("mkdir -p /home/zedbee/device_health_error/log");
  system("mkdir -p /home/zedbee/pine_device_health/log");
  system("mkdir -p /home/zedbee/pine_device_health/log/error");
}

void log_data(const char *str, ...)
{
  time_t now = time(NULL);
  struct tm *tm = localtime(&now);

  pthread_mutex_lock(&log_mutex);

  if (tm->tm_mday != current_day)
  {
    create_log_folder();

    snprintf(current_log_file, sizeof(current_log_file), "%slog_%04d-%02d-%02d.txt", LOG_FILE_PATH, tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);

    current_day = tm->tm_mday;
  }

  FILE *f = fopen(current_log_file, "a");
  if (f)
  {
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm);

    va_list args;
    va_start(args, str);

    fprintf(f, "[%s]", time_str);
    vfprintf(f, str, args);
    fprintf(f, "\n");
    va_end(args);
    fclose(f);
  }

  pthread_mutex_unlock(&log_mutex);
}

void log_error(const char *str, ...)
{
  pthread_mutex_lock(&error_mutex);
  FILE *f = fopen(ERROR_LOG_FILE_PATH, "a");
  if (f)
  {
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm);
    
    fprintf(f, "[%s] ERROR: ", time_str);

    va_list args;
    va_start(args, str);
    vfprintf(f, str, args);
    va_end(args);

    fprintf(f, "\n");
    fclose(f);
  }

  pthread_mutex_unlock(&error_mutex);
}

/* void log_thread_exit(const char *msg)
{
  pthread_mutex_loack(&log_mutex);
  FILE *f = fopen(EXIT_FILE_PATH, "a");
  if (f)
  {
    time_t now = time(NULL);
    char *t = ctime(&now);
    t[strlen(t) - 1] = '\0';
    fprintf(f, "[%s] THREAD EXIT: %s\n", t, msg ? msg : "finished normally");
    fclose(f);
  }
  pthread_mutex_unlock(&log_mutex);
} */


/* void log_error(const char *str, ...)
{
  char dir_path[256];

  strncpy(dir_path, ERROR_LOG_FILE_PATH, sizeof(dir_path));
  dir_path[sizeof(dir_path) - 1] = '\0';
  char *last_slash = strrchr(dir_path, '/');


  FILE *file = fopen(ERROR_LOG_FILE_PATH, "a");
  if (file == NULL)
  {
    fprintf(stderr, "cannot open the error log %s: %s\n", ERROR_LOG_FILE_PATH, strerror(errno));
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


void log_data(const char *str, ...)
{
  char filename[256];

  time_t now = time(NULL);
  struct tm *tm = localtime(&now);
  snprintf(filename, sizeof(filename), "%s%04d-%02d-%02d.txt", LOG_FILE_PATH, tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);
  char dir_path[256];

  strncpy(dir_path, LOG_FILE_PATH, sizeof(dir_path));
  dir_path[sizeof(dir_path) - 1] = '\0';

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
} */

