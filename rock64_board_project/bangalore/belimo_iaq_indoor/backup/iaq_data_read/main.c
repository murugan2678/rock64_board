#include "config.h"
#include "data_read.h"
#include <unistd.h>
#include <signal.h>
#include <stdio.h>

volatile int running = 1;

 void print_iaq_data(int dev_id, const char *ip, const uint16_t *regs, int num_read)
 {
    printf("\n---------------------------------------\n");
    printf("│ Device %-2d   %s           |\n", dev_id, ip);
    printf("|-------------------------------------|\n");

    if (num_read < 12) 
    {
        printf("│ Warning: only %d registers read\n", num_read);
    }

    // Register map (0-based) from Belimo EXT-KA-SQ100 docs
    printf("%5u     |   PM2.5       |   %0.1f\n", regs[0], (float)regs[0]);
    printf("%5u     |   Tvoc        |   %0.1f\n", regs[1], (float)regs[1]);
    printf("%5u     |   Temperature |   %0.1f°C\n", regs[2], (regs[2] / 10.0f) - 273.15f); // regs[2], (float)regs[2] * 0.1f,
    printf("%5u     |   Humidty     |   %0.1f%%\n", regs[3], (float)regs[3]); //val / 10.0f);
    printf("%5u     |   Co2         |   %0.1f\n", regs[4], (float)regs[4]);
    printf("%5u     |   PM10        |   %0.1f\n", regs[5], (float)regs[5]);
    printf("%5u     |   Reserverd\n", regs[6]);
    printf("%5u     |   Reserverd\n", regs[7]);
    printf("%5u     |   Reserverd\n", regs[8]);
    printf("%5u     |   module 0 lifespan\n", regs[9]);
    printf("%5u     |   module 1 lifespan\n", regs[10]);
    printf("%5u     |   AQI\n", regs[11]);




    printf("*******************************************\n");
} 



static void handle_sig(int sig)
{
    running = 0;
}

int main(void)
{
    signal(SIGINT, handle_sig);
    signal(SIGTERM, handle_sig);

    if (read_devices() != 0)
    {
        fprintf(stderr, "failed to load devices\n");
        return 1;
    }

    uint16_t regs[16];

    printf("Starting Belimo IAQ reader (multiple-device / outdoor capable)...\n\n");

    while(running)
    {
        for (int i = 0; i < total_devices && running; i++)
        {
            int nb = read_iaq_registers(&devices[i], regs, 16);
            if (nb > 0)
            {
                print_iaq_data(devices[i].id, devices[i].ip, regs, nb);   
            }
            else
            {
                printf("Device %d (%s) read failed\n", devices[i].id, devices[i].ip);
            }
        }
       

        if (running)
        {
            printf("\n************** next ***************\n");
            sleep(10);
        }
    }
    printf("\nshutdown request\n");

    for (int i = 0; i < total_devices; i++)
    {
        free(devices[i].ip);
        devices[i].ip = NULL;
    }
    return 0;
}
