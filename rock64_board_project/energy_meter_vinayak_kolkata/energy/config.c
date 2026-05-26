#include "config.h"
#include <string.h>
#include <stdint.h>

DeviceInfo devices[MAX_DEVICES];
int total_devices = 0;

EnergyMeter_Data flow[MAX_DEVICES];
int flow_count = 0;

int read_devices(void)
{
  FILE *file = fopen(DEVICE_PATH, "r");
  if (file == NULL)
  {
    fprintf(stderr, "Failed to open device.csv : %s\n", strerror(errno));
    return -1;
  }

  char line[MAX_LINE_SIZE];
  char data[MAX_DEVICES][MAX_COLS][MAX_LINE_SIZE];
  int row = 0;

  fgets(line, sizeof(line), file);

  while  (fgets(line, sizeof(line), file) && row < MAX_DEVICES)
  {
    char *token = strtok(line, ",");
    int  col = 0;

    while (token && col < 8)
    {
      token[strcspn(token, "\r\n")] = '\0';
      strncpy(data[row][col], token, MAX_LINE_SIZE-1);
      data[row][col][MAX_LINE_SIZE - 1] = '\0';
      token = strtok(NULL, ","); 
      col++;
    }
    if (col >= 6)
    {
      row++;
    }
  }
  fclose(file);

  total_devices = row;
  printf("Total flow meter Devices loaded: %d\n\n", total_devices);

  for (int i = 0; i < row; i++)
  {
    devices[i].id            = atoi(data[i][0]);   // Sno
    devices[i].ip            = strdup(data[i][1]);
    devices[i].port          = atoi(data[i][2]);
    devices[i].start_address = atoi(data[i][3]);   // Address
    devices[i].slave_id      = atoi(data[i][4]);   // slave ID   ← Correct
    devices[i].function_code = atoi(data[i][5]);   // FunctionCode
    devices[i].quantity      = atoi(data[i][6]);   // Quantity

    printf("Flow meter %-2d | IP: %-15s | Slave: %-3d | Addr: %-4d | FC: %d | Qty: %d\n",
	devices[i].id, devices[i].ip, devices[i].slave_id,
	devices[i].start_address, devices[i].function_code, devices[i].quantity);
  }
  printf("\n");
  return 0;


}

