#include "adv7511.h"

#include "PS_i2c.h"

int adv7511_init(XIicPs *iic, u8 address)
{
    static const u8 init_data[][2] = {
        {0x41U, 0x00U}, {0x98U, 0x03U}, {0x9AU, 0xE0U},
        {0x9CU, 0x30U}, {0x9DU, 0x61U}, {0xA2U, 0xA4U},
        {0xA3U, 0xA4U}, {0xE0U, 0xD0U}, {0xF9U, 0x00U},
        {0x55U, 0x12U}, {0x15U, 0x00U}, {0x16U, 0x00U},
        {0xD0U, 0x3CU}, {0xAFU, 0x04U}, {0x4CU, 0x04U},
        {0x40U, 0x00U}, {0xD6U, 0xC0U}
    };
    u32 i;

    for (i = 0U; i < (sizeof(init_data) / sizeof(init_data[0])); ++i) {
        int status = i2c_reg8_write(iic, address, init_data[i][0], init_data[i][1]);
        if (status != XST_SUCCESS) {
            return status;
        }
    }
    return XST_SUCCESS;
}
