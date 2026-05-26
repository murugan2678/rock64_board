#ifndef ENERGY_METER_DATA_READ_H
#define ENERGY_METER_DATA_READ_H

#include "config.h"

int read_energymeter_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs);

#endif

