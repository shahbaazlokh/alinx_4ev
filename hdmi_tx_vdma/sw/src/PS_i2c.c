#include "PS_i2c.h"

#include "xil_printf.h"

int i2c_init(XIicPs *instance, UINTPTR base_address, u32 clock_hz)
{
    XIicPs_Config *config = XIicPs_LookupConfig(base_address);
    int status;

    if (config == NULL) {
        xil_printf("XIicPs configuration not found\r\n");
        return XST_DEVICE_NOT_FOUND;
    }

    status = XIicPs_CfgInitialize(instance, config, config->BaseAddress);
    if (status != XST_SUCCESS) {
        return status;
    }

    XIicPs_SetSClk(instance, clock_hz);
    while (XIicPs_BusIsBusy(instance)) {
    }
    return XST_SUCCESS;
}

int i2c_reg8_write(XIicPs *instance, u8 address, u8 reg, u8 data)
{
    u8 buffer[2] = {reg, data};
    int status = XIicPs_MasterSendPolled(instance, buffer, 2U, address);
    while (XIicPs_BusIsBusy(instance)) {
    }
    return status;
}

u8 i2c_reg8_read(XIicPs *instance, u8 address, u8 reg)
{
    u8 data = 0U;
    int status = XIicPs_SetOptions(instance, XIICPS_REP_START_OPTION);

    if (status != XST_SUCCESS) {
        return 0U;
    }
    status = XIicPs_MasterSendPolled(instance, &reg, 1U, address);
    if (status == XST_SUCCESS) {
        status = XIicPs_MasterRecvPolled(instance, &data, 1U, address);
    }
    while (XIicPs_BusIsBusy(instance)) {
    }
    XIicPs_ClearOptions(instance, XIICPS_REP_START_OPTION);
    return status == XST_SUCCESS ? data : 0U;
}
