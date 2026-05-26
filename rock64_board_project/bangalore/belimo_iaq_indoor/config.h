#ifndef CONFIG_H	//  header file config
#define CONFIG_H	//  create CONFIG_H header flag like switch ON


// library includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <time.h>
#include <modbus/modbus.h>



//  Define here macros and access program.

#define MAX_DEVICES  16
#define MAX_REGS 16
#define MAX_COLS 6
#define MAX_LINE_SIZE  512
#define MAX_INFO_MAX_COL 6
#define START_ADDRESS 0


#define DEVICE_PATH  "/home/murugan/project/belimo_iaq_indoor/configurations/device.csv"


// type cast means exiting data types.
// typedef gives a new name (alias) to an existing type.

// struct is a way to group different types of data together under one name. 
typedef struct		//  create custom data type
{			//  this struct for device.csv files access. inside modbus TCP/IP communicate the file.
    int id;		//  device id.  ex..(1)
    char *ip;		//  ip address.  ex..[ip : 192.168.0.200] 
    int port;		//  port.  ex..(Port : 502)
    int slave_id;   	//  slave id.  ex..(Slave Id : 1)
    int function_code;      // 4 = input register for IAQ Indoor sensor
    int quantity;	//  sensors parameters quantity.  ex..(quantity : 21)
}DeviceInfo;		// this name only access for typdef struct deviceInfo.

//  extern in C is a storage class specifier that is mainly used for sharing global variables (and sometimes functions) across multiple source files (.c files).
extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;

int read_devices(void); 


//  This structure for sensor parameter registers access. total for 12 parameters
typedef struct
{
    uint16_t pm2_5;
    uint16_t tvoc;
    float temperature;
    float humidity;
    uint16_t co2;
    uint16_t pm10;
    uint16_t reserved1;
    uint16_t reserved2;
    uint16_t reserved3;
    uint16_t module0_lifespan;
    uint16_t module1_lifespan;
    uint16_t aqi;
}BelimoIAQ_Data;

extern BelimoIAQ_Data sensors[MAX_DEVICES];
extern int  sensor_count;

extern pthread_mutex_t data_mutex;


#endif	// end if
