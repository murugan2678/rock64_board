#ifndef CONFIG_H
#define CONFIG_H


#include <stdint.h>
#include <errno.h>

#define MAX_DEVICES 10
#define MAX_COLS 6
#define MAX_LINE_SIZE 512
#define MAX_INFO_MAX_COL 6
#define START_ADDRESS 0

#define DEVICE_PATH "/home/murugan/project/lehry_ultra_water_flow_meter/configurations/device.csv"

//  this for device.csv file struture
typedef struct
{
  int id;
  char *ip;
  int port;
  int slave_id;
  int function_code;
  int quantity;
}DeviceInfo;

extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;


//  this for water flow meter register structure
typedef struct
{
  float totalflow;
  float flowrate;
  float temp;
  float density;
}FlowMeter_Data;

extern FlowMeter_Data flow_sensors[MAX_DEVICES];
extern int sensor_count;

int read_devices(void);

#endif
