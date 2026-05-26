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
#include "vfd_data_read.h"

#define READ_INTERVAL 10  // seconds

volatile sig_atomic_t running = 1;
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;

// Signal Handler
static void sig_handler(int sig)
{
    running = 0;
}

// ====================== VFD READER THREAD ======================
void *vfd_reader_thread(void *arg)
{
    (void)arg;
    printf("[VFD Reader] Started - Reading every %d seconds\n\n", READ_INTERVAL);

    while (running)
    {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

        printf("===========================================\n");
        printf(" VFD Readings ─ %s\n", ts);
        printf("===========================================\n\n");

        int success_count = 0;

        for (int i = 0; i < total_devices && running; i++)
        {
            uint16_t regs[MAX_REGS] = {0};
            DeviceInfo *dev = &devices[i];

            printf("Slave %-2d | Addr %-4d | Qty %-2d | FC %d ...\n", dev->slave_id, dev->start_address, dev->quantity, dev->function_code);

            int nb = read_vfd_registers(dev, regs, MAX_REGS);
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

                // === Slave 1 ===
                if (dev->slave_id == 1)
                {
		  if (dev->start_address == 8)
		  {
		    printf("------- slave id 1 -------\n");
                    printf("   Current : %.1f A\n", regs[0] / 10.0);
                    printf("   Freq    : %.2f Hz\n", regs[1] / 100.0);
                    printf("   Voltage : %d V\n", regs[2]);
		  }
		  if (dev->start_address == 785)
		  {
		    printf("   RPM     : %d\n", regs[0]);
	      	  }
		  if (dev->start_address == 789)
		  {
		    printf("   output power     : %.1f\n", regs[0] / 10.0);
		    printf("   output torque    : %.1f\n", regs[1] / 10.0);
	      	  }
		  if (dev->start_address == 13)
		  {
		    printf("   operation status : %d\n", regs[0]);
		  }

      		  printf("-----------------------------------\n");
                }
		printf("\n");

                // === Slave 3 ===
                if (dev->slave_id == 3)
                {
		  if (dev->start_address == 8)
		  {
		    printf("++++++++ slave id 3 ++++++++\n");
                    printf("   Current : %.1f A\n", regs[0] / 10.0);
                    printf("   Freq    : %.2f Hz\n", regs[1] /100.0);
                    printf("   Voltage : %d V\n", regs[2]);
		  }

		  if (dev->start_address == 785)
		  {
		    printf("   RPM     : %d\n", regs[0]);
	      	  }
		  if (dev->start_address == 789)
		  {
		    printf("   output power     : %.1f\n", regs[0] / 10.0);
		    printf("   output torque    : %.1f\n", regs[1] / 10.0);
	      	  }
		  if (dev->start_address == 13)
		  {
		    printf("   operation status : %d\n", regs[0]);
		  }
		   
		  printf("++++++++++++++++++++++++++++++++++++\n");
                }


                // === Slave 2 ===
                else if (dev->slave_id == 2)
                {
		    printf("******* slave id 2 *******\n");
                    if (dev->start_address == 34)
		    {
                        printf("   Run Status : %d\n", regs[0]);
		    }
                    if (dev->start_address == 340)
                    {
                        printf("   RPM        : %d\n", regs[0]);   // adjust index after testing
                        printf("   Frequency  : %.2f Hz\n", regs[1] / 100.0);
                        printf("   Output Voltage    : %d V\n", regs[2]);
			printf("   Bus voltage : %d V\n", regs[3]);
                        printf("   Current    : %.1f A\n", regs[4] / 100.0);
             		printf("   Torque     : %.1f %%\n", regs[5] / 100.0);
			printf("   Power      : %.1f\n", regs[6] / 100.0);
			printf("   kwh	      : %d\n", regs[7]);
                    }
		    printf("*********************************\n");
                }
                printf("\n");
            }
            else
            {
                printf(" Failed\n\n");
            }
        }

        printf("Success: %d / %d VFDs\n", success_count, total_devices);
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
    printf("   VFD Modbus Reader (Console Mode)\n");
    printf("   Started: %s\n", __TIME__);
    printf("=======================================\n\n");

    if (read_devices() != 0)
    {
        fprintf(stderr, "Failed to load device.csv\n");
        return 1;
    }

    pthread_t reader_tid;
    if (pthread_create(&reader_tid, NULL, vfd_reader_thread, NULL) != 0)
    {
        perror("Failed to create VFD Reader thread");
        return 1;
    }

    pthread_join(reader_tid, NULL);

    // Cleanup
    for (int i = 0; i < total_devices; i++)
    {
        free(devices[i].ip);
    }

    printf("\nVFD Reader shutdown complete.\n");
    return 0;
}
