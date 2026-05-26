#ifndef  CONFIG_H
#define CONFIG_H


#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <modbus/modbus.h>

#define MAX_DEVICES 16
#define MAX_REGS    32
#define MAX_COLS 8
#define MAX_LINE_SIZE 512

#define DEVICE_PATH "/home/zedbee/energy/configuration/device.csv"


typedef struct
{
  int id;
  char *ip;
  int port;
  int slave_id;
  int function_code;	// 2 or 3
  int start_address;	// Important for Flow meter
  int quantity;
} DeviceInfo;


extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;


int read_devices(void);

//	=================== Flow Meter Structure =====================

typedef struct 
{

  //  Slave id 29
  uint16_t power;
  uint16_t powerfactor;
  uint16_t voltage;
  uint16_t current;
  uint16_t frequency;
  uint16_t energy_eb;

} EnergyMeter_Data;

extern EnergyMeter_Data energy[MAX_DEVICES];
extern int energy_count;

extern pthread_mutex_t data_mutex;

#endif
