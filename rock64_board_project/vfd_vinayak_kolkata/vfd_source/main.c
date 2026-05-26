#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "config.h"
#include "vfd_data_read.h"
#include "jsonify.h"
#include "mqtt.h"

#define READ_INTERVAL     10
#define PUBLISH_INTERVAL  180   // 3 minutes

#define MQTT_USERNAME "DEV_BZHEZISEWY"  // Mqtt username ---> "DEV_BZHEZISEWY"
#define MQTT_PASSWORD "UUOuKQvTSUtv"    // this for main cloude Mqtt password ---> "UUOuKQvTSUtv" , // this for testing cloude Mqtt password ---> "Yrzp62Nu20H0"

volatile sig_atomic_t running = 1;
MQTTClient mqtt_client;

static void sig_handler(int sig) {
  running = 0;
}

void *vfd_reader_thread(void *arg)
{
  printf("[VFD Reader] Started - Reading every %d seconds | Publishing every 3 minutes\n\n", READ_INTERVAL);

  time_t last_publish = 0;

  while (running)
  {
    time_t now = time(NULL);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

    printf("===========================================\n");
    printf(" VFD Readings ─ %s\n", ts);
    printf("===========================================\n\n");

    log_data("===========================================\n");
    log_data(" VFD Readings ─ %s\n", ts);
    log_data("===========================================\n\n");

    int success_count = 0;

    for (int i = 0; i < total_devices && running; i++)
    {
      uint16_t regs[MAX_REGS] = {0};
      DeviceInfo *dev = &devices[i];

      printf("Slave %-2d | Addr %-4d | Qty %-2d | FC %d ...\n",dev->slave_id, dev->start_address, dev->quantity, dev->function_code);
      log_data("Slave %-2d | Addr %-4d | Qty %-2d | FC %d ...\n",dev->slave_id, dev->start_address, dev->quantity, dev->function_code);

      int nb = read_vfd_registers(dev, regs, MAX_REGS);
      usleep(200000);

      if (nb > 0)
      {
	success_count++;

	pthread_mutex_lock(&data_mutex);
	VFD_Data *v = &vfds[dev->slave_id];   // <--- Use slave_id as index

	if (dev->slave_id == 1 || dev->slave_id == 3)
	{
	  if (dev->start_address == 8) 
	  {
	    v->current   = regs[0];
	    v->frequency = regs[1];
	    v->voltage   = regs[2];
	  }
	  else if (dev->start_address == 13) 
	  {
	    // v->status = regs[0];

	    // operational status
	    v->status = regs[0] & 0x01;
	    if (v->status == 0)
	    {
	      v->status = 1;
	    }
	    else if (v->status == 1)
	    {
	      v->status = 0;
	    } 

	    // trip status
	    v->trip = regs[0] & 0x08;

	  }
	  else if (dev->start_address == 785) 
	  {
	    v->rpm = regs[0];
	  }
	  else if (dev->start_address == 789) 
	  {
	    v->power  = regs[0];
	    v->torque = regs[1];
	  }
	  else if (dev->start_address == 834)
	  {
	    // this one method
	    /* v->runTimeData = regs[0] * 24 * 60; 
	    v->runTimeMinute = regs[1]; 
	    v->DateMinute = v->runTimeData + v->runTimeMinute; */

	    // this one method
	    v->DateMinute = (regs[0] * 24 * 60) + regs[1];

	  }
	}
	else if (dev->slave_id == 2)
	{
	  if (dev->start_address == 34)
	  {
	    v->run_status = regs[0];
	  }
	  else if (dev->start_address == 340)
	  {
	    v->rpm         = regs[0];
	    v->frequency   = regs[1];
	    v->voltage     = regs[2];
	    v->bus_voltage = regs[3];
	    v->current     = regs[4];
	    v->torque      = regs[5];
	    v->power       = regs[6];
	    if (nb >= 8)
	    {
	      v->kwh = regs[7];
	      //v->kwh = ((uint32_t)regs[7] << 16) | regs[8];
	    }
	  }
	}
	pthread_mutex_unlock(&data_mutex);


	// ================== PRINT SECTION ==================
	printf("Success: Read %d registers\n", nb);
	printf(" Raw Data: ");
	log_data("Success: Read %d registers\n", nb);
	log_data(" Raw Data: ");
	for (int j = 0; j < nb; j++) 
	{
	  printf("reg[%d]=%d ", j, regs[j]);
	  log_data("reg[%d]=%d ", j, regs[j]);
	}
	printf("\n\n");

	if (dev->slave_id == 1) 
	{
	  printf("------- slave id 1 -------\n");
	  log_data("------- slave id 1 -------\n");
	}
	else if (dev->slave_id == 3) 
	{
	  printf("++++++++ slave id 3 ++++++++\n");
	  log_data("++++++++ slave id 3 ++++++++\n");
	}

	else if (dev->slave_id == 2) 
	{
	  printf("******* slave id 2 *******\n");
	  log_data("******* slave id 2 *******\n");
	}

	if (dev->start_address == 8) 
	{
	  printf(" Current : %.1f A\n", regs[0]/10.0);
	  printf(" Freq : %.2f Hz\n", regs[1]/100.0);
	  printf(" Voltage : %d V\n", regs[2]);

	  log_data(" Current : %.1f A\n", regs[0]/10.0);
	  log_data(" Freq : %.2f Hz\n", regs[1]/100.0);
	  log_data(" Voltage : %d V\n", regs[2]);
	}
	else if (dev->start_address == 13)
	{
	  printf(" operation status : %d\n", regs[0]);
	  printf(" b0 status : %d\n", v->status);
	  log_data(" b0 status : %d\n", v->status);
	  log_data(" operation status : %d\n", regs[0]);
	  printf(" trip : %d\n", v->trip);
	  log_data(" trip : %d\n", v->trip);

	  printf(" Binary : ");
	  for (int bit = 15; bit >= 0; bit--)
	  {
	    printf("%d", (regs[0] >> bit) & 1);
    	    log_data("%d", (regs[0] >> bit) & 1);

	    if (bit % 4 == 0)
	    {
	      printf(" ");
	     // log_data(" ");
	    }
	  }
	  printf("\n");
	  log_data(" operation status : %d\n", regs[0]);
	}
	else if (dev->start_address == 785)
	{
	  printf(" RPM : %d\n", regs[0]);
	  log_data(" RPM : %d\n", regs[0]);
	}
	else if (dev->start_address == 789) 
	{
	  printf(" output power : %.1f\n", regs[0]/10.0);
	  printf(" output torque : %.1f\n", regs[1]/10.0);
	  log_data(" output power : %.1f\n", regs[0]/10.0);
	  log_data(" output torque : %.1f\n", regs[1]/10.0);
	}
	else if (dev->start_address == 34)
	{
	  printf(" Run Status : %d\n", regs[0]);
	  log_data(" Run Status : %d\n", regs[0]);
	}
	else if (dev->start_address == 834)
	{
	  printf(" Run time date : %d\n", regs[0]);
	  printf(" Run time minute : %d\n", regs[1]);
	  printf(" calculate total Run date and time : %d\n",  v->DateMinute);
	}
	else if (dev->start_address == 340) 
	{
	  printf(" RPM : %d\n", regs[0]);
	  printf(" Frequency : %.2f Hz\n", regs[1]/100.0);
	  printf(" Output Voltage : %d V\n", regs[2]);
	  printf(" Bus voltage : %d V\n", regs[3]);
	  printf(" Current : %.1f A\n", regs[4]/100.0);
	  printf(" Torque : %.1f %%\n", regs[5]/100.0);
	  printf(" Power : %.1f\n", regs[6]/100.0);
	  printf(" kwh : %u\n", (unsigned int)v->kwh);

	  log_data(" RPM : %d\n", regs[0]);
	  log_data(" Frequency : %.2f Hz\n", regs[1]/100.0);
	  log_data(" Output Voltage : %d V\n", regs[2]);
	  log_data(" Bus voltage : %d V\n", regs[3]);
	  log_data(" Current : %.1f A\n", regs[4]/100.0);
	  log_data(" Torque : %.1f %%\n", regs[5]/100.0);
	  log_data(" Power : %.1f\n", regs[6]/100.0);
	  log_data(" kwh : %u\n", (unsigned int)v->kwh);
	}

	if (dev->slave_id == 1)
	{
	  printf("-----------------------------------\n");
	  log_data("-----------------------------------\n");
	}
	else if (dev->slave_id == 3) 
	{ 
	  printf("++++++++++++++++++++++++++++++++++++\n");
	  log_data("++++++++++++++++++++++++++++++++++++\n");
	}
	else if (dev->slave_id == 2) 
	{
	  printf("*********************************\n");
	  log_data("*********************************\n");
	}

	printf("\n");
      }
      else
      {
	printf(" Failed\n\n");
	log_data(" Failed\n\n");
      }
    }

    printf("Success: %d / %d VFDs\n", success_count, total_devices);
    printf("===========================================\n\n");

    log_data("Success: %d / %d VFDs\n", success_count, total_devices);
    log_data("===========================================\n\n");

    // Publish every 3 minutes
    if (now - last_publish >= PUBLISH_INTERVAL)
    {
      char json_buf[BUFFER_SIZE];
      createMainPkt_VFD(json_buf, now);

      printf(">>> Publishing Data (Every 3 Minutes)...\n");
      printf("Topic: /BZHEZISEWY/device/ZBDID7AC0724C13D0/msgs/Gateway/1/101\n");
      printf("JSON: %s\n\n", json_buf);

      log_data(">>> Publishing Data (Every 3 Minutes)...\n");
      log_data("Topic: /BZHEZISEWY/device/ZBDID7AC0724C13D0/msgs/Gateway/1/101\n");
      log_data("JSON: %s\n\n", json_buf);

      MQTT_Publish(&mqtt_client, json_buf, "/BZHEZISEWY/device/ZBDID7AC0724C13D0/msgs/Gateway/1/101");
      //            log_data("Topic: %s | Payload: %s","/BZHEZISEWY/device/ZBDID7AC0724C13D0/msgs/Gateway/1/101", json_buf);
      last_publish = now;
    }

    sleep(READ_INTERVAL);
  }
  return NULL;
}

int main(void)
{
  signal(SIGINT, sig_handler);
  signal(SIGTERM, sig_handler);

  printf("=======================================\n");
  printf("   VFD Modbus Reader (Console Mode)\n");
  printf("   Started: %s\n", __TIME__);
  printf("=======================================\n\n");

  log_data("=======================================\n");
  log_data("   VFD Modbus Reader (Console Mode)\n");
  log_data("   Started: %s\n", __TIME__);
  log_data("=======================================\n\n");

  if (read_devices() != 0) return 1;

  if (MQTT_Init(&mqtt_client) != 0) return 1;
  MQTT_Connect(&mqtt_client, MQTT_USERNAME, MQTT_PASSWORD);

  pthread_t reader_tid;
  pthread_create(&reader_tid, NULL, vfd_reader_thread, NULL);
  pthread_join(reader_tid, NULL);

  MQTT_Disconnect(&mqtt_client);
  for (int i = 0; i < total_devices; i++) free(devices[i].ip);

  printf("\nVFD Reader shutdown complete.\n");
  return 0;
}
