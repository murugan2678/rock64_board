#include "data_read.h"
#include <stdio.h>
#include <modbus/modbus.h>

int read_iaq_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs)
{
    
    if (dev->quantity > max_regs) 
    {
        fprintf(stderr, "Requested %d registers, buffer only %d\n", dev->quantity, max_regs);
        return -1;
    }


    //  modbus_t *modbus_new_tcp(const char *ip, int port);
    modbus_t *ctx = modbus_new_tcp(dev->ip, dev->port);
    if (ctx == NULL)
    {
        fprintf(stderr, "modbus tcp failed\n : %s %d\n",dev->ip, dev->port);
        return -1;
    }

    struct timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
  
    /* Set response timeout */
    //  int modbus_set_response_timeout(modbus_t *ctx, uint32_t to_sec, uint32_t to_usec);
    modbus_set_response_timeout(ctx, 1, 0);


    //  int modbus_set_slave(modbus_t *ctx, int slave);
    if (modbus_set_slave(ctx, dev->slave_id) == -1)
    {
        fprintf(stderr, "set slave id failed %d for %s\n", dev->slave_id, dev->ip);
        modbus_free(ctx);
        return -1;
    }

    //  int modbus_connect(modbus_t *ctx);
    if (modbus_connect(ctx) == -1)
    {
        fprintf(stderr, "connection failed %s : %d\n", dev->ip, dev->port);
        modbus_free(ctx);
        return -1;
    }



    //  int modbus_read_input_registers(modbus_t *ctx, int addr, int nb, uint16_t *dest);
    int nb = modbus_read_input_registers(ctx, START_ADDRESS, dev->quantity, regs);

    //  void modbus_close(modbus_t *ctx);
    modbus_close(ctx);

    //  void modbus_free(modbus_t *ctx);
    modbus_free(ctx);

    return nb;
}
