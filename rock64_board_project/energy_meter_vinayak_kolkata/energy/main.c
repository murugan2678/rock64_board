#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>
#include "config.h"
#include "energy_meter_data_read.h"

#define READ_INTERVAL 10  // seconds

volatile sig_atomic_t running = 1;
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

// Signal Handler
static void sig_handler(int sig)
{
    running = 0;
}

/* float convert_abcd_to_float(uint16_t reg1, uint16_t reg2)
{
    uint32_t combined;
    float value;

    combined = ((uint32_t)reg2 << 16) | reg1;

    memcpy(&value, &combined, sizeof(value));

    return value;
} */

float float_abcd(uint16_t r1, uint16_t r2)
{
    uint32_t temp = ((uint32_t)r1 << 16) | r2;
    float f;
    memcpy(&f, &temp, 4);
    return f;
}

float float_badc(uint16_t r1, uint16_t r2)
{
    uint32_t temp =
        ((r1 & 0x00FF) << 24) |
        ((r1 & 0xFF00) << 8 ) |
        ((r2 & 0x00FF) << 8 ) |
        ((r2 & 0xFF00) >> 8 );

    float f;
    memcpy(&f, &temp, 4);
    return f;
}


// =================  This correct converstion for flow meter float cdab ============ 
float float_cdab(uint16_t r1, uint16_t r2)
{
    uint32_t temp = ((uint32_t)r2 << 16) | r1;
    float f;
    memcpy(&f, &temp, 4);
    return f;
}

float float_dcba(uint16_t r1, uint16_t r2)
{
    uint32_t temp =
        ((r2 & 0x00FF) << 24) |
        ((r2 & 0xFF00) << 8 ) |
        ((r1 & 0x00FF) << 8 ) |
        ((r1 & 0xFF00) >> 8 );

    float f;
    memcpy(&f, &temp, 4);
    return f;
}
 

// ====================== Energy READER THREAD ======================
void *energymeter_reader_thread(void *arg)
{
    (void)arg;
    printf("[energymeter Reader] Started - Reading every %d seconds\n\n", READ_INTERVAL);

    while (running)
    {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

        printf("===========================================\n");
        printf(" energymeter Readings ─ %s\n", ts);
        printf("===========================================\n\n");

        int success_count = 0;

        for (int i = 0; i < total_devices && running; i++)
        {
            uint16_t regs[MAX_REGS] = {0};
            DeviceInfo *dev = &devices[i];

            printf("Slave %-2d | Addr %-4d | Qty %-2d | FC %d ...\n", dev->slave_id, dev->start_address, dev->quantity, dev->function_code);

            int nb = read_energymeter_registers(dev, regs, MAX_REGS);
	    usleep(200000);

            if (nb > 0)
            {
                success_count++;
                printf("Success: Read %d registers\n", nb);

                // === Print All Raw Registers First ===
                printf("   Raw Data: ");
                for (int j = 0; j < nb; j++)
	       	{
                    printf("[%d]=%-5d \n", j, regs[j]);
                }
                printf("\n\n");

		// === Slave 29 ===
		if (dev->slave_id == 29)
		{
		  if (dev->start_address == 100)
		  {
		    printf("------- slave id 29 -------\n");
		    printf("   power   : %d\n", regs[0]);
		    printf("   power   : %d\n", regs[1]);

		    float mass_flow = float_cdab(regs[0], regs[1]);
		    printf("   power float value : %.3f\n", mass_flow / 1000.0f);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]) / 1000.0f);

		   // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		   // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		   // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }

		  if (dev->start_address == 116)
		  {
		    printf("   power factor     : %d\n", regs[0]);
		    printf("   poewr factor     : %d\n", regs[1]);

		    float density = float_cdab(regs[0], regs[1]) * -1;
		    printf("   power factor float value : %.3f\n", density);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]) * -1);

		    /* printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		    printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		    printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1])); */
		  }

		  if (dev->start_address == 132)
		  {
		    printf("   voltage     : %d\n", regs[0]);
		    printf("   voltage     : %d\n", regs[1]);

		    // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		    // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		    // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));

		    float temperature = float_cdab(regs[0], regs[1]);
	            printf("  voltage float value : %.3f\n", temperature / 1000.0f);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]) / 1000.0f);
	      	  }

		  if (dev->start_address == 148)
		  {
		    printf("   current : %d\n", regs[0]);
		    printf("   current : %d\n", regs[1]);

		    float reset = float_cdab(regs[0], regs[1]);
	            printf("   current float value : %.3f\n", reset / 1000.0f);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]) / 1000.0f);

		   // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		   // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		   // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }

		  if (dev->start_address == 156)
		  {
		    printf("   frequency  : %d\n", regs[0]);
		    printf("   frequency : %d\n", regs[1]);

		    float reset = float_cdab(regs[0], regs[1]);
	            printf("   frequency float value : %.3f\n", reset);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]));

		   // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		   // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		   // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }

		  if (dev->start_address == 158)
		  {
		    printf("   energy-eb : %d\n", regs[0]);
		    printf("   energy-eb : %d\n", regs[1]);

		    float reset = float_cdab(regs[0], regs[1]);
	            printf("   energy-eb float value : %.3f\n", reset / 1000.0f);
		    printf("CDAB : %.3f\n", float_cdab(regs[0], regs[1]) / 1000.0f);

		   // printf("ABCD : %.3f\n", float_abcd(regs[0], regs[1]));
		   // printf("BADC : %.3f\n", float_badc(regs[0], regs[1]));
		   // printf("DCBA : %.3f\n", float_dcba(regs[0], regs[1]));
		  }
      		  printf("-----------------------------------\n");
	     	}
		printf("\n");
	    }
            else
            {
                printf(" Failed\n\n");
            }
        }

        printf("Success: %d / %d energy meter\n", success_count, total_devices);
        printf("===========================================\n\n");

        sleep(READ_INTERVAL);
    }
    return NULL;
}




// ====================== MAIN ======================
int main(void)
{
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    printf("\n");
    printf("=======================================\n");
    printf("   Energy meter Modbus Reader (Console Mode)\n");
    printf("   Started: %s\n", __TIME__);
    printf("=======================================\n\n");

    if (read_devices() != 0)
    {
        fprintf(stderr, "Failed to load device.csv\n");
        return 1;
    }

    pthread_t reader_tid;
    if (pthread_create(&reader_tid, NULL, energymeter_reader_thread, NULL) != 0)
    {
        perror("Failed to create Energy meter Reader thread");
        return 1;
    }

    pthread_join(reader_tid, NULL);

    // Cleanup
    for (int i = 0; i < total_devices; i++)
    {
        free(devices[i].ip);
    }

    printf("\nFlow meter Reader shutdown complete.\n");
    return 0;
}

