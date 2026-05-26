#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>



void belimo_iaq_regs(int idx, uint16_t val)
{
    switch (idx)
    {
        case 0:
            printf("reg = %2d   |   %5u     |    PM2.5      |   %0.1f\n", idx, val, (float)val);
            break;
        
        case 1:
            printf("reg = %2d   |   %5u     |    Tvoc       |   %0.1f\n", idx, val, (float)val);
            break;
        
        case 2:
            printf("reg = %2d   |   %5u     |   Temperature |   %0.1f°C\n", idx, val, (val / 10.0f) - 273.15f); // regs[2], (float)regs[2] * 0.1f,
            break;

        case 3:
            printf("reg = %2d   |   %5u     |   Humidty     |   %0.1f%%\n", idx, val, (float)val); //val / 10.0f);
            break;
        
        case 4:
            printf("reg = %2d   |   %5u     |   Co2         |   %0.1f\n", idx, val, (float)val);
            break;

        case 5:
            printf("reg = %2d   |   %5u     |   PM10        |   %0.1f\n", idx, val, (float)val);
            break;

        case 6:
            printf("reg = %2d   |   %5u     |   Reserverd\n", idx, val);
            break;
        
        case 7:
            printf("reg = %2d   |   %5u     |   Reserverd\n", idx, val);
            break;
        
        case 8:
            printf("reg = %2d   |   %5u     |   Reserverd\n", idx, val);
            break;

        case 9:
            printf("reg = %2d   |   %5u     |   module 0 lifespan\n", idx, val);
            break;

        case 10:
            printf("reg = %2d   |   %5u     |   module 1 lifespan\n", idx, val);
            break;

        case 11:
            printf("reg = %2d   |   %5u     |   AQI\n", idx, val);
            break;
            
        default:
            printf("nothing");
            break;
    }
}

extern int read_belimo_iaq_registers(uint16_t *regs);

int main()
{
    uint16_t regs[NUM_REGISTERS];

    while(1)
    {
        int nb = read_belimo_iaq_registers(regs);
        if (nb <= 0) 
        {
            printf("Failed to read sensor data\n");
            sleep(5);
            continue;
            //return 1;
        }

        printf("Register readings:\n");
        printf("----------------------------------------\n");

        for (int i = 0; i < nb; i++) 
        {
            belimo_iaq_regs(i, regs[i]);
            // or use just: print_belimo_iaq_register(i, regs[i]);   ← if you want 0-based index
        }
        sleep(5);
    }
    return 0;

 /*   int *value;
    
    modbus_tcp(&value);

    for (int i = 0; i < modRd; i++)
    {
        int belimo_iaq_regs(i,  &val);
    } */

    //  gcc -Wall -o iaq_reader main.c sensor.c -lmodbus

}


/*  output 
    
    murugan@linux:~/project/belimo_iaq$ =======>  gcc -Wall -o iaq_reader main.c belimo_iaq_sensor.c -lmodbus
    
    murugan@linux:~/project/belimo_iaq$ =======>./iaq_reader 

    
    Connected to Belimo IAQ sensor 10.9.0.241:502 (slave 1)

    Register readings:
    ----------------------------------------
    reg =  0   |      20     |    PM2.5      |   20.0
    reg =  1   |       0     |    Tvoc       |   0.0
    reg =  2   |    2983     |   Temperature |   25.1°C
    reg =  3   |     499     |   Humidty     |   499.0%
    reg =  4   |    1140     |   Co2         |   1140.0
    reg =  5   |      20     |   PM10        |   20.0
    reg =  6   |       0     |   Reserverd
    reg =  7   |       0     |   Reserverd
    reg =  8   |       0     |   Reserverd
    reg =  9   |       0     |   module 0 lifespan
    reg = 10   |       0     |   module 1 lifespan
    reg = 11   |       0     |   AQI
    nothingnothingnothingConnected to Belimo IAQ sensor 10.9.0.241:502 (slave 1)

    Register readings:
    ----------------------------------------
    reg =  0   |      20     |    PM2.5      |   20.0
    reg =  1   |      12     |    Tvoc       |   12.0
    reg =  2   |    2982     |   Temperature |   25.1°C
    reg =  3   |     499     |   Humidty     |   499.0%
    reg =  4   |    1141     |   Co2         |   1141.0
    reg =  5   |      22     |   PM10        |   22.0
    reg =  6   |       0     |   Reserverd
    reg =  7   |       0     |   Reserverd
    reg =  8   |       0     |   Reserverd
    reg =  9   |       0     |   module 0 lifespan
    reg = 10   |       0     |   module 1 lifespan
    reg = 11   |       0     |   AQI                        */
