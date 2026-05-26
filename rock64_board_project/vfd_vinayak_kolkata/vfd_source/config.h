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
#define MAX_LINE_SIZE 512

#define ERROR_LOG_FILE_PATH "/home/zedbee/vfd_source/error.bin"
#define LOG_FILE_PATH "/home/zedbee/log/"
#define DEVICE_PATH "/home/zedbee/vfd_source/configuration/device.csv"

typedef struct {
    int id;
    char *ip;
    int port;
    int slave_id;
    int function_code;
    int start_address;
    int quantity;
} DeviceInfo;

typedef struct {
    uint16_t current;
    uint16_t frequency;
    uint16_t voltage;
    uint16_t rpm;
    uint16_t power;
    uint16_t torque;
    uint16_t status;
    uint16_t trip;
    uint16_t runTimeData;
    uint16_t runTimeMinute;
    uint16_t DateMinute;

    // Slave 2 specific
    uint16_t run_status;
    uint16_t bus_voltage;   // dcv
    uint32_t kwh;           // energy-eb
} VFD_Data;

extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;
extern VFD_Data vfds[4];
extern pthread_mutex_t data_mutex;

int read_devices(void);

void log_error(const char *str, ...);
void log_data(const char *str, ...);
#endif
