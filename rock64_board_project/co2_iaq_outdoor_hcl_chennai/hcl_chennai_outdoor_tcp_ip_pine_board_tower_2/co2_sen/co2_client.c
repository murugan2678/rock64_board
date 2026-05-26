#include "co2_client.h"
#include "config.h"
#include "server.h"
static int keep_running = 1;
void *co2_client_thread(void *arg)
{
  modbus_t *ctx[MAX_DEVICES] = {NULL};
  uint16_t current_reg[6];
  uint16_t current_scaled_ppm[6];
  float ppm;
  // current time
  time_t last_log_time = time(NULL);
  int start_reg_arr[MAX_DEVICES] = {0, 6, 10, 16};
  for (int i = 0; i < total_devices; i++)
  {
    /* modbus tcp for client 192.168.0.200 and 192.168.0.201, port 502 */
    ctx[i] = modbus_new_tcp(devices[i].device_IP, devices[i].device_port_number);
    if (ctx[i] == NULL)
    {
      log_error("Failed to create Modbus context for device ");
      printf("Failed to create Modbus context for device\n");
      continue;
    }
    /* modbus for client slave id set */
    if (modbus_set_slave(ctx[i], devices[i].device_slave_ID) != 0)
    {
      log_error("Failed to set slave ID");
      printf("Failed to set slave ID %d for device %d: %s\n", devices[i].device_slave_ID, devices[i].id, modbus_strerror(errno));
      modbus_free(ctx[i]);
      ctx[i] = NULL;
      continue;
    }
    /* modbus connect for device 1 and device 2 */
    if (modbus_connect(ctx[i]) != 0)
    {
      log_error("Failed to connect to device");
      printf("Failed to connect to device\n");
      modbus_free(ctx[i]);
      ctx[i] = NULL;
    }
    // set timeout for client
    uint32_t old_response_to_sec, old_response_to_usec;
    modbus_get_response_timeout(ctx[i], &old_response_to_sec, &old_response_to_usec);
    modbus_set_response_timeout(ctx[i], 0, 1000000); // 1000ms
    printf("Connected to client device %d\n", devices[i].id);
  }
  // modbus server tcp IP 192.168.0.136, port 5503
  modbus_t *server_ctx = modbus_new_tcp(SERVER_ADDRESS, SERVER_PORT);
  if (server_ctx == NULL || modbus_connect(server_ctx) != 0)
  {
    log_error("Failed to connect to Modbus server");
    printf("Failed to connect to Modbus server\n");
    for (int i = 0; i < total_devices; i++)
    {
      if (ctx[i]) modbus_free(ctx[i]);
    }
    return NULL;
  }
  uint32_t server_old_to_sec, server_old_to_usec;
  modbus_get_response_timeout(server_ctx, &server_old_to_sec, &server_old_to_usec);
  modbus_set_response_timeout(server_ctx, 0, 1000000); // 1000ms
  // modbus server set slave id
  if (modbus_set_slave(server_ctx, SERVER_SLAVE_ID) == -1)
  {
    log_error("Failed to set slave ID for server");
    printf("Failed to set slave ID for server");
    modbus_free(server_ctx);
    for (int i = 0; i < total_devices; i++)
    {
      if (ctx[i]) modbus_free(ctx[i]);
    }
    return NULL;
  }
  while (keep_running) // running data
  {
    time_t current_time = time(NULL);
    if (current_time - last_log_time >= 30)
    {
      log_data("CO2 client thread is active. Current time: %s", ctime(&current_time));
      printf("CO2 client thread is active at %s", ctime(&current_time));
      last_log_time = current_time;
    }
    // total devices
    for (int i = 0; i < total_devices; i++)
    {
      int start_reg = start_reg_arr[i];
      int num_regs = NUM_OF_REGISTERS; // number of registers
      // Reconnect if context is NULL, reconnect modbus clients --> client TCP IP ===> 192.168.0.200, 192.168.0.201. Port ===> for 502
      if (ctx[i] == NULL)
      {
        ctx[i] = modbus_new_tcp(devices[i].device_IP, devices[i].device_port_number);
        if (ctx[i] == NULL || modbus_set_slave(ctx[i], devices[i].device_slave_ID) != 0 || modbus_connect(ctx[i]) != 0)
        {
          log_error("Failed to reconnect to device ");
          printf("Failed to reconnect to device");
          ctx[i] = NULL;
          // when modbus failed all register to zero
          uint16_t zero_regs[6] = {0};
          if (modbus_write_registers(server_ctx, start_reg, 6, zero_regs) == -1)
          {
            log_error("Failed to write zeros to registers device %d", devices[i].id);
            printf("Failed to write zeros to registers device %d\n", devices[i].id);
          }
          else
          {
            printf("Write zeros to registers device %d failure\n", devices[i].id);
          }
          continue;
        }
        uint32_t old_response_to_sec, old_response_to_usec;
        modbus_get_response_timeout(ctx[i], &old_response_to_sec, &old_response_to_usec);
        modbus_set_response_timeout(ctx[i], 0, 1000000); // 1000ms
        printf("Reconnected to device\n");
      }
      // current regs set 0 and current_scaled_ppm
      memset(current_reg, 0, sizeof(uint16_t) * num_regs);
      memset(current_scaled_ppm, 0, sizeof(uint16_t) * num_regs);
      int success = 0;
      int retry_count = 0;
      const int max_retries = 5;
      while (retry_count < max_retries && keep_running)
      {
        int rc = modbus_read_registers(ctx[i], 0, num_regs, current_reg);
        if (rc == num_regs)
        {
          success = 1;
          break;
        }
        else if (rc == -1)
        {
          log_error("CO2 Modbus read failed for device\n");
          printf("CO2 Modbus read failed for device rc :%d\n", rc);
          modbus_close(ctx[i]);
          // modbus reconnect tcp for clients
          ctx[i] = modbus_new_tcp(devices[i].device_IP, devices[i].device_port_number);
          if (ctx[i] == NULL || modbus_set_slave(ctx[i], devices[i].device_slave_ID) != 0 || modbus_connect(ctx[i]) != 0)
          {
            log_error("CO2 Modbus reconnect failed for device\n");
            printf("CO2 Modbus reconnect failed for device\n");
            ctx[i] = NULL;
            break;
          }
          /* modbus set time out */
          uint32_t old_response_to_sec, old_response_to_usec;
          modbus_get_response_timeout(ctx[i], &old_response_to_sec, &old_response_to_usec);
          modbus_set_response_timeout(ctx[i], 0, 1000000); // 1000ms
          retry_count++;
          sleep(1); // or 3
        }
      }
      if (!success && keep_running)
      {
        log_error("Failed to read registers for device\n");
        printf("Failed to read registers for device\n");
        // Write zeros to registers for failed device
        uint16_t zero_regs[6] = {0};
        if (modbus_write_registers(server_ctx, start_reg, 6, zero_regs) == -1)
        {
          log_error("Failed to write zeros to registers device %d: %s", devices[i].id, modbus_strerror(errno));
          printf("Failed to write zeros to registers device %d: %s\n", devices[i].id, modbus_strerror(errno));
          fflush(stdout);
        }
        else
        {
          printf("Wrote zeros to registers for device %d failure\n", devices[i].id);
          fflush(stdout);
        }
      }
      // This one for main client data send server
      if (success)
      {
        const char *labels[] = {
            "Co2 ", // j = 0 ---> Co2
            "Pm2" , // j = 1 ---> PM2.5
            "Pm10", // j = 2 ---> PM10
            "Some", // j = 3 ---> whatever this is (0 in your data)
            "Temp", // j = 4 ---> Temperature
            "RH" , // j = 5 ---> Relative Humidity
          };
        for (int j = 0; j < num_regs; j++)
        {
          float ppm = 0.0;
          uint8_t slave_id = devices[i].device_slave_ID;
          if (slave_id == 1) 
          {
            float scale = 0.0;
          
            if (j == 0) 
            {
             scale = 2000.0;
            }
            else if 
            {
            	(j == 4) scale = 5000.0;
            }
            else if 
            {
              (j == 5) scale = 100.0;
            }
            if (scale > 0.0) 
            {
              ppm = (float)current_reg[j] / 4095.0 * scale;
              current_scaled_ppm[j] = (uint16_t)ppm;
            }
          } 
          else if (slave_id == 2)
           {
            if (j == 1 || j == 2)
            {
              ppm = (float)current_reg[j];
              current_scaled_ppm[j] = current_reg[j];
            }
          }
          const char *label = (j < 6) ? labels[j] : "Some";
          printf("%s device%d : raw %d = %d, %s %d = %.2f\n", label, devices[i].id, j + start_reg, current_reg[j], label, j + start_reg, ppm);
          log_data("%s device%d : raw %d = %d, %s %d = %.2f\n", label, devices[i].id, j + start_reg, current_reg[j], label, j + start_reg, ppm);
        }
	printf("\n\n");
        if (modbus_write_registers(server_ctx, start_reg, num_regs, current_scaled_ppm) == -1) // modbus write register
        {
          log_error("Failed to write to server registers %d-%d: %s", start_reg, start_reg + num_regs - 1, modbus_strerror(errno));
          printf("Failed to write to server registers %d-%d: %s\n", start_reg, start_reg + num_regs - 1, modbus_strerror(errno));
          modbus_close(server_ctx);
          if (modbus_connect(server_ctx) == -1)
          {
            log_error("Server Modbus reconnect failed: %s", modbus_strerror(errno));
            printf("Server Modbus reconnect failed: %s\n", modbus_strerror(errno));
          }
        }
      }
    }
    sleep(5);
  }
  // Write zeros to server registers before exiting
  if (server_ctx != NULL)
  {
    uint16_t zero_regs[30] = {0};
    if (modbus_write_registers(server_ctx, 0, 30, zero_regs) == -1)
    {
      log_error("Failed to write zeros to server registers on exit: %s", modbus_strerror(errno));
      printf("Failed to write zeros to server registers on exit: %s\n", modbus_strerror(errno));
      fflush(stdout);
    }
    else
    {
      printf("Wrote zeros to server registers on CO2 client exit\n");
      fflush(stdout);
    }
  }
  for (int i = 0; i < total_devices; i++)
  {
    if (ctx[i])
    {
      modbus_close(ctx[i]);
      modbus_free(ctx[i]);
    }
  }
  return NULL;
}
