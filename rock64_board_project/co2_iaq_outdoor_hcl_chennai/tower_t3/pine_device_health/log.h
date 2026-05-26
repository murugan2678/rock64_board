#ifndef __LOG_H
#define __LOG_H

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <pthread.h>


#define ERROR_LOG_FILE_PATH "/home/zedbee/pine_device_health/log/error.bin"
#define LOG_FILE_PATH "/home/zedbee/pine_device_health/log/"

void log_error(const char *str, ...);
void log_data(const char *str, ...);


#endif
