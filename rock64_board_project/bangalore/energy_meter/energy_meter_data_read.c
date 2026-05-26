#include "energy_meter_data_read.h"
#include <stdio.h>
#include <unistd.h>
#include <errno.h>

int read_energymeter_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs)
{
    if (dev->quantity > max_regs)
    {
        fprintf(stderr, "Quantity too big!\n");
        return -1;
    }

    modbus_t *ctx = modbus_new_tcp(dev->ip, dev->port);

    if (ctx == NULL)
    {
        fprintf(stderr, "modbus_new_tcp failed\n");
        return -1;
    }

    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;

    modbus_set_response_timeout(ctx, timeout.tv_sec, timeout.tv_usec);
    modbus_set_slave(ctx, dev->slave_id);

    // ================= CONNECT RETRY =================

    int connect_retry = 0;

    while (modbus_connect(ctx) == -1)
    {
        connect_retry++;

        fprintf(stderr,
                "Modbus connect failed (%d) %s:%d -> %s\n",
                connect_retry,
                dev->ip,
                dev->port,
                modbus_strerror(errno));

        modbus_close(ctx);

        sleep(5);
    }

    // ================= READ RETRY =================

    int nb = -1;
    int read_retry = 3;

    while (read_retry--)
    {
        if (dev->function_code == 3)
        {
            nb = modbus_read_registers(ctx,
                                       dev->start_address,
                                       dev->quantity,
                                       regs);
        }
        else if (dev->function_code == 2)
        {
            nb = modbus_read_input_bits(ctx,
                                        dev->start_address,
                                        dev->quantity,
                                        (uint8_t *)regs);
        }
        else
        {
            nb = modbus_read_input_registers(ctx,
                                             dev->start_address,
                                             dev->quantity,
                                             regs);
        }

        if (nb != -1)
        {
            break;
        }

        fprintf(stderr,
                "Modbus read failed Addr=%d Slave=%d : %s\n",
                dev->start_address,
                dev->slave_id,
                modbus_strerror(errno));

        modbus_close(ctx);

        sleep(1);

        if (modbus_connect(ctx) == -1)
        {
            fprintf(stderr, "Reconnect failed: %s\n",
                    modbus_strerror(errno));
        }
    }

    modbus_close(ctx);

    modbus_free(ctx);

    return nb;
}
