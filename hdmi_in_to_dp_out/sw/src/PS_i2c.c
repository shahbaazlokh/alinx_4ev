#include "PS_i2c.h"

#include "sleep.h"
#include "xil_printf.h"

static int wait_idle(XIicPs *instance)
{
    for (unsigned i = 0; i < 10000U; ++i) {
        if (!XIicPs_BusIsBusy(instance)) {
            return XST_SUCCESS;
        }
        usleep(10U);
    }
    xil_printf("HDMI I2C timeout\r\n");
    return XST_FAILURE;
}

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

    status = XIicPs_SetSClk(instance, clock_hz);
    return status == XST_SUCCESS ? wait_idle(instance) : status;
}

static void report_failure(XIicPs *bus, const char *op, u8 addr, u8 reg, int status)
{
    UINTPTR base = bus->Config.BaseAddress;
    u32 isr = XIicPs_ReadReg(base, XIICPS_ISR_OFFSET);
    u32 sr = XIicPs_ReadReg(base, XIICPS_SR_OFFSET);
    xil_printf("I2C %s addr=0x%02x reg=0x%02x status=%d ISR=0x%x SR=0x%x%s\r\n",
               op, addr, reg, status, isr, sr,
               (isr & XIICPS_IXR_NACK_MASK) ? " NACK" : "");
}

int i2c_reg8_read(XIicPs *bus, u8 addr, u8 reg, u8 *data)
{
    int status = XIicPs_SetOptions(bus, XIICPS_REP_START_OPTION);
    if (status != XST_SUCCESS) {
        return status;
    }
    status = XIicPs_MasterSendPolled(bus, &reg, 1U, addr);
    XIicPs_ClearOptions(bus, XIICPS_REP_START_OPTION);
    if (status == XST_SUCCESS) {
        status = XIicPs_MasterRecvPolled(bus, data, 1U, addr);
    }
    if (status == XST_SUCCESS) {
        status = wait_idle(bus);
    }
    if (status != XST_SUCCESS) {
        report_failure(bus, "read", addr, reg, status);
        /* A failed register pointer write can leave HOLD asserted. */
        XIicPs_Abort(bus);
    }
    return status;
}

int i2c_reg8_write(XIicPs *bus, u8 addr, u8 reg, u8 data)
{
    u8 buffer[2] = {reg, data};
    int status = XIicPs_MasterSendPolled(bus, buffer, 2U, addr);
    if (status == XST_SUCCESS) {
        status = wait_idle(bus);
    }
    if (status != XST_SUCCESS) {
        report_failure(bus, "write", addr, reg, status);
        xil_printf("Write value=0x%02x\r\n", data);
    }
    return status;
}
