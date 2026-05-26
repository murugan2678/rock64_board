#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <time.h>
#include <modbus/modbus.h>


#define MAX_DEVICES	16
#define MAX_REGS	32
#define MAX_COLS	8
#define MAX_LINE_SIZE	512
#define DEVICE_PATH	"/home/zedbee/vfd/configuration/device.csv"


typedef struct
{
  int id;
  char *ip;
  int port;
  int slave_id;
  int function_code;	// 2 or 3
  int start_address;	// Important for VFDs
  int quantity;
} DeviceInfo;



extern DeviceInfo devices[MAX_DEVICES];
extern int total_devices;

int read_devices(void);


// ================== VFD DATA STRUCTURE ==================
typedef struct {
    // Slave 1 & 3 type
    uint16_t output_current;     // Addr 8
    uint16_t frequency;          // Addr 9
    uint16_t output_voltage;     // Addr 10
    uint16_t rpm;                // Addr 785
    uint16_t output_power;       // Addr 789
    uint16_t output_torque;      // Addr 790
    uint16_t operation_status;   // Addr 13

    // Slave 2 type (different mapping)
    uint16_t run_status;         // Addr 34
    uint16_t rpm2;               // Addr 340
    uint16_t frequency2;         // Addr 341
    uint16_t output_voltage2;    // Addr 342
    uint16_t bus_voltage;        // Addr 343
    uint16_t current2;           // Addr 344
    uint16_t torque2;            // Addr 345
    uint16_t power2;             // Addr 346
    uint32_t kwh;                // Addr 347 (may need 2 registers)
} VFD_Data;

extern VFD_Data vfds[MAX_DEVICES];
extern int vfd_count;

extern pthread_mutex_t data_mutex;

#endif
