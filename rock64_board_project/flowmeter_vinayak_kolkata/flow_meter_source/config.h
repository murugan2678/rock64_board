#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <time.h>
#include <modbus/modbus.h>
#include <pthread.h>

#define MAX_DEVICES 16
#define MAX_REGS    32
#define MAX_COLS 8
#define MAX_LINE_SIZE 512

#define ERROR_LOG_FILE_PATH "/home/zedbee/flow_meter_source/error.bin"
#define LOG_FILE_PATH "/home/zedbee/log/"
#define DEVICE_PATH "/home/zedbee/flow_meter_source/configuration/device.csv"

typedef struct {
    int id;
    char *ip;
    int port;
    int slave_id;
    int function_code;
    int start_address;
    int quantity;
} DeviceInfo;

extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;


int read_devices(void);

//	=================== Flow Meter Structure =====================

typedef struct 
{

  //  Slave id 201 and 202
  float mass_flow;
  float density;
  float temp;
  float reset_allTotal; 
} FlowMeter_Data;

extern FlowMeter_Data flow[MAX_DEVICES];
extern int flow_count;
extern FlowMeter_Data flowmt[4];

extern pthread_mutex_t data_mutex;

int read_devices(void);
void log_error(const char *str, ...);
void log_data(const char *str, ...);

#endif
