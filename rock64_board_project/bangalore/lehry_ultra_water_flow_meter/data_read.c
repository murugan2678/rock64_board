#include "data_read.h"
#include <stdio.h>
#include <modbus/modbus.h>

int read_meter_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs)
{
    if (dev->quantity > max_regs) {
        fprintf(stderr, "Requested %d registers, buffer only %d\n", dev->quantity, max_regs);
        return -1;
    }

    modbus_t *ctx = modbus_new_tcp(dev->ip, dev->port);
    if (ctx == NULL) {
        fprintf(stderr, "modbus tcp failed : %s %d\n", dev->ip, dev->port);
        return -1;
    }

    modbus_set_response_timeout(ctx, 1, 0);

    if (modbus_set_slave(ctx, dev->slave_id) == -1) {
        fprintf(stderr, "set slave id failed %d for %s\n", dev->slave_id, dev->ip);
        modbus_free(ctx);
        return -1;
    }

    if (modbus_connect(ctx) == -1) {
        fprintf(stderr, "connection failed %s : %d\n", dev->ip, dev->port);
        modbus_free(ctx);
        return -1;
    }

    int nb;
    if (dev->function_code == 3)
    {
        nb = modbus_read_registers(ctx, START_ADDRESS, dev->quantity, regs);        // FC=3
    }
   /* else if (dev->function_code == 4)
    {
        nb = modbus_read_input_registers(ctx, START_ADDRESS, dev->quantity, regs);  // FC=4
    }  */
    else
    {
        fprintf(stderr, "Unsupported function code %d\n", dev->function_code);
        nb = -1;
    }

    modbus_close(ctx);
    modbus_free(ctx);
    return nb;
}
