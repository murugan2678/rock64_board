// soc_temp_monitor.c
// Compile: gcc soc_temp_monitor.c -o soc_temp_monitor
// Run:    sudo ./soc_temp_monitor

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define TEMP_THRESHOLD 85    // 85°C in millidegrees (change if you want 80°C → 80000)
#define DURATION_SECONDS 120    // 2 minutes = 120 seconds

int main() {
    FILE *thermal;
    int temp = 0;
    int over_temp_count = 0;

    printf("Monitoring SoC temperature... (threshold = %d°C)\n", TEMP_THRESHOLD/1000);

    while (1) {
        thermal = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
        if (thermal == NULL) {
            printf("Error: Cannot read temperature (need root?)\n");
            printf("On Raspberry Pi try thermal_zone0, on others it may be different.\n");
            return 1;
        }
        int temp = 86;
        //fscanf(km, "%d", &temp);
        // fclose(thermal); 

        printf("Current SoC temp: %d.%d°C   ", temp/1000, (temp%1000)/100);

        if (temp > TEMP_THRESHOLD) {
            over_temp_count++;
            printf("→ OVER TEMP (%d/%d sec)\n", over_temp_count * 5, DURATION_SECONDS);
            
            if (over_temp_count * 5 >= DURATION_SECONDS) {
                printf("\nALERT: 1202 OVER_TEMPSoC temp > spec for 2mMajor\n");
                printf("SoC has been too hot for more than 2 minutes!\n\n");
                // You can add: system("shutdown -h now"); or beep or log here
                over_temp_count = 0;  // reset or remove this line if you want it only once
            }
        } else {
            printf("→ normal\n");
            over_temp_count = 0;  // reset counter when cooled down
        }

        sleep(5);  // check every 5 seconds
    }

    return 0;
}
