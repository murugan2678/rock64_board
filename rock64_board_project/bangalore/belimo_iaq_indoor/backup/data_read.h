#ifndef DATA_READ_H
#define DATA_READ_H

#include <modbus/modbus.h>
#include "config.h"


int read_iaq_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs);

#endif