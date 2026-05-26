#ifndef DATA_READ_H
#define DATA_READ_H
#include <modbus/modbus.h>
#include "config.h"

// Read Modbus registers for LEHRY Ultrasonic Water Meter
int read_meter_registers(const DeviceInfo *dev, uint16_t *regs, int max_regs);

#endif
