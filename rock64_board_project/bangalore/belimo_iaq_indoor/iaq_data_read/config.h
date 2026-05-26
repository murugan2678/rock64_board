#ifndef CONFIG_H
#define CONFIG_H


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <time.h>
#include <modbus/modbus.h>


#define MAX_DEVICES  16
#define MAX_REGS 16
#define MAX_COLS 6
#define MAX_LINE_SIZE  512
#define MAX_INFO_MAX_COL 6
#define START_ADDRESS 0


#define DEVICE_PATH  "/home/murugan/project/belimo_iaq_indoor/configurations/device.csv"



typedef struct
{
    int id;
    char *ip;
    int port;
    int slave_id;   
    int function_code;      // 4 = input register for IAQ Indoor sensor
    int quantity;
}DeviceInfo;

extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;
int read_devices(void); 


typedef struct
{
    uint16_t pm2_5;
    uint16_t tvoc;
    uint16_t temperature;
    uint16_t humidity;
    uint16_t co2;
    uint16_t pm10;
    uint16_t reserved1;
    uint16_t reserved2;
    uint16_t reserved3;
    uint16_t module0_lifespan;
    uint16_t module1_lifespan;
    uint16_t aqi;
}BelimoIAQ_Data;



#endif
