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

#define MAX_DEVICES 150
#define MAX_REGS    32 // 256
#define MAX_COLS 8
#define MAX_LINE_SIZE 512
#define MAX_PARAMETERS 32


#define ERROR_LOG_FILE_PATH "/home/murugan/project/bangalore/energy_meter/error.bin" // "/home/zedbee/energy_meter_source/error.bin"
#define LOG_FILE_PATH "/home/murugan/project/bangalore/energy_meter/log/" // "/home/zedbee/log/"
#define DEVICE_PATH "/home/murugan/project/bangalore/energy_meter/configuration/device.csv" // "/home/zedbee/energy_meter_source/configuration/device.csv"
#define REGISTER_PATH "/home/murugan/project/bangalore/energy_meter/configuration/register.csv"

// device.csv file structure
typedef struct {
    int id;
    char *ip;
    int port;
    int slave_id;
    int function_code;
    int start_address;
    int quantity;
} DeviceInfo;

// register.csv file structure
typedef struct
{
  char parameter[50];
  int reg;
  int offset;
} RegisterInfo;


// device.csv
extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;
int read_devices(void);

// register.csv
extern RegisterInfo reg_info[MAX_PARAMETERS];
extern int total_registers;


// register.csv
int read_registers(void);
int get_register_offset(int reg);
char *get_parameter_name(int reg);

//	=================== Energy Meter Structure ========

typedef struct 
{

  //  Slave id 1, 2, 3, 4, 5, 6, 7, 8	//  Energy meter model ---> Elmeasue_LG64XX_Modbus_register Address example : 40101, 40117, 40133 
					
  float power;				//	100	
  float powerfactor;			//	116
  float voltage;			//	132
  float voltage_ry;			//	134
  float voltage_yb;			//	136
  float voltage_br;			//	138
  float voltage_in;			//	140
  float voltage_r;			//	142
  float voltage_y;			//	144
  float voltage_b;			//	146
  float current;			//	148
  float current_r;			//	150
  float current_y;			//	152
  float current_b;			//	154
  float frequency;			//	156	
  float energy_eb;			//	158
  float energy_dg;			//	166

} EnergyMeter_Data;

extern EnergyMeter_Data energy[MAX_DEVICES];
extern int energy_count;
extern EnergyMeter_Data enemt[10];

extern pthread_mutex_t data_mutex;

void log_error(const char *str, ...);
void log_data(const char *str, ...);

#endif
