#ifndef CO2_CLIENT_H
#define CO2_CLIENT_H
#include "config.h"
#define NUM_OF_REGISTERS 6 // sensor register data reading
//#define NUM_OF_REGISTERS1 8 // renu card analog input pinout for 8 this only connect for sensor data 6 pin connect wires
#define CO2_REGISTER_START 0 // Store CO2 data at Modbus register 0
void *co2_client_thread(void *arg);
#endif
