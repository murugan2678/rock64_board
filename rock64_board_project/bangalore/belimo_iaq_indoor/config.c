#include "config.h"

//  DeviceInfo structure access for maxmimum devices. taken in macro.
DeviceInfo devices[MAX_DEVICES];
int total_devices = 0;

//  this function for device.csv files read.
int read_devices(void) 
{
  //  open the file for device.csv and read. "r" means read permission.
  //  FILE *fopen(const char *pathname, const char *mode);
  FILE *file = fopen(DEVICE_PATH, "r");
  if (file == NULL)
  {
    fprintf(stderr, "Faield to open device.csv file : %s", strerror(errno));
    exit(EXIT_FAILURE);
  }

  //  A single temporary buffer used to read one line at a time. Reading one CSV line, one log line, one command.
  char line[MAX_LINE_SIZE];  //  Maximum line size

  //  A 3D array that stores many strings organized in a table-like structure. Storing configuration or latest readings from many devices
  char data[MAX_DEVICES][MAX_COLS][MAX_LINE_SIZE];

  //  device.csv file inside the row count.
  int row = 0;

  //  input of characters and strings
  //  char *fgets(char *s, int size, FILE *stream);
  char *fg = fgets(line, MAX_LINE_SIZE, file);
  if (fg == NULL)
  {
    fprintf(stderr, "empty file for device.csc : %s", strerror(errno));
    exit(EXIT_FAILURE);
  }

  //  while loop for inside the device.csv content. comma ",". total maxmium devices. row < MAX_DEVICES
  //  char *fgets(char *s, int size, FILE *stream);
  while (fgets(line, MAX_LINE_SIZE, file) && row < MAX_DEVICES)
  {
    //  char *strtok(char *str, const char *delim);                
    char *token = strtok(line, ",");
    int col = 0;

    while (token && col < MAX_INFO_MAX_COL)
    {
      //  size_t strcspn(const char *s, const char *reject);
      token[strcspn(token, "\r\n")] = '\0';

      //  char *strncpy(char *dest, const char *src, size_t n);
      strncpy(data[row][col], token, MAX_LINE_SIZE - 1);
      data[row][col][MAX_LINE_SIZE - 1] = '\0';

      //  char *strtok(char *str, const char *delim);
      token = strtok(NULL, ",");

      col++;
    }
    if (col == MAX_COLS) //INFO_MAX_COL)
    {
      row++;
    }
  }

  fclose(file);
  total_devices = row;

  printf("total devices : %d\n\n\n", total_devices);

  for (int i = 0; i < row; i++)
  {   
    //  int atoi(const char *nptr);
    devices[i].id = atoi(data[i][0]);

    //  char *strdup(const char *s); 
    devices[i].ip = strdup(data[i][1]);

    devices[i].port = atoi(data[i][2]);

    devices[i].slave_id = atoi(data[i][3]);

    devices[i].function_code = atoi(data[i][4]);

    devices[i].quantity = atoi(data[i][5]);

    //  the print 5 devices ip and quantity, count.
    printf("device : %d  | device_ip : %s  | port : %d  | slave_id : %d | function_code : %d | quantity : %d\n\n", devices[i].id, devices[i].ip, devices[i].port, devices[i].slave_id,  devices[i].function_code, devices[i].quantity); 
  }
  printf("\n");

  return 0;
}
