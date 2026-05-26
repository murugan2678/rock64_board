#ifndef VFD_DATA_READ_H
#define VFD_DATA_READ_H

#include "config.h"

int read_vfd_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs);

#endif
