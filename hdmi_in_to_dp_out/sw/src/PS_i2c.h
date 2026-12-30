#ifndef ALINX_4EV_PS_I2C_H
#define ALINX_4EV_PS_I2C_H

#include "xiicps.h"

int i2c_init(XIicPs *instance, UINTPTR base_address, u32 clock_hz);
int i2c_reg8_read(XIicPs *instance, u8 address, u8 reg, u8 *data);
int i2c_reg8_write(XIicPs *instance, u8 address, u8 reg, u8 data);

#endif
