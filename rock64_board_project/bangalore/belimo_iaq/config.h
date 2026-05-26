#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>

// modbus tcp
#define TCP_IP "10.9.0.241" //"192.168.0.200"
#define PORT   502

// modbes slave id
#define SLAVE_ID 1

// modbus read 
#define START_ADDRS 0
#define NUM_REGISTERS 15  // 13 // 6 // 15



typedef struct
{
    uint16_t pm2_5;
    uint16_t tvoc;
    uint16_t temperature;
    uint16_t humidty;
    uint16_t co2;
    uint16_t pm10;
    uint16_t Res1;
    uint16_t Res2;
    uint16_t Res3;
    uint16_t module0;
    uint16_t module1;
    uint16_t aqi;
}BelimoIAQ_Data;

#endif
