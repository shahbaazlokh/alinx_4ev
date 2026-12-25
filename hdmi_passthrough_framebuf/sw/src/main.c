/******************************************************************************
 * ALINX 4EV HDMI passthrough bare-metal application using the Xilinx video
 * framebuffer writer and reader IP.
 ******************************************************************************/

#include "platform.h"
#include "PS_i2c.h"
#include "adv7511.h"
#include "xgpio.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xv_frmbufrd.h"
#include "xv_frmbufwr.h"
#include "xvidc.h"
#include "xvtc.h"
#include "sleep.h"

#include <string.h>

#define VIDEO_WIDTH             1920U
#define VIDEO_HEIGHT            1080U
#define BYTES_PER_PIXEL         3U
#define VIDEO_STRIDE            (VIDEO_WIDTH * BYTES_PER_PIXEL)
#define FRAME_BYTES             (VIDEO_STRIDE * VIDEO_HEIGHT)
#define HDMI_OUT_I2C_ADDRESS    (0x72U >> 1)

/* These addresses are kept equal to the VDMA project's control map. */
#define FRMBUF_RD_BASEADDR      0x0080010000ULL
#define VTC_OUT_BASEADDR        0x0080020000ULL
#define FRMBUF_WR_BASEADDR      0x0080030000ULL

/* Keep the framebuffer in DDR, away from the application image. */
#define FRAME_BUFFER_BASEADDR   (XPAR_DDR_MEM_BASEADDR + 0x20000000U)

static XV_frmbufrd FramebufRd;
static XV_frmbufwr FramebufWr;
static XVtc VtcOut;
static XIicPs HdmiOutIic;
static XIicPs HdmiInIic;
static XGpio HdmiResetGpio;

extern void adv7611_init(XIicPs instance);

static int configure_vtc(void)
{
    XVtc_Config *config;
    XVtc_Timing timing;
    XVtc_SourceSelect source;
    int status;

    config = XVtc_LookupConfig(VTC_OUT_BASEADDR);
    if (config == NULL) {
        xil_printf("Output VTC configuration not found\r\n");
        return XST_DEVICE_NOT_FOUND;
    }
    status = XVtc_CfgInitialize(&VtcOut, config, config->BaseAddress);
    if (status != XST_SUCCESS) {
        xil_printf("Output VTC initialization failed: %d\r\n", status);
        return status;
    }

    XVtc_Reset(&VtcOut);
    XVtc_DisableGenerator(&VtcOut);
    XVtc_RegUpdateEnable(&VtcOut);
    memset(&source, 0, sizeof(source));
    source.VBlankPolSrc = 1U;
    source.VSyncPolSrc = 1U;
    source.HBlankPolSrc = 1U;
    source.HSyncPolSrc = 1U;
    source.ActiveVideoPolSrc = 1U;
    source.VActiveSrc = 1U;
    source.VBackPorchSrc = 1U;
    source.VSyncSrc = 1U;
    source.VFrontPorchSrc = 1U;
    source.VTotalSrc = 1U;
    source.HActiveSrc = 1U;
    source.HBackPorchSrc = 1U;
    source.HSyncSrc = 1U;
    source.HFrontPorchSrc = 1U;
    source.HTotalSrc = 1U;
    XVtc_SetSource(&VtcOut, &source);

    memset(&timing, 0, sizeof(timing));
    timing.HActiveVideo = VIDEO_WIDTH;
    timing.HFrontPorch = 88U;
    timing.HSyncWidth = 44U;
    timing.HBackPorch = 148U;
    timing.HSyncPolarity = 1U;
    timing.VActiveVideo = VIDEO_HEIGHT;
    timing.V0FrontPorch = 4U;
    timing.V0SyncWidth = 5U;
    timing.V0BackPorch = 36U;
    timing.V1FrontPorch = 4U;
    timing.V1SyncWidth = 5U;
    timing.V1BackPorch = 36U;
    timing.VSyncPolarity = 1U;
    timing.Interlaced = 0U;
    XVtc_SetGeneratorTiming(&VtcOut, &timing);
    XVtc_RegUpdateEnable(&VtcOut);
    XVtc_EnableGenerator(&VtcOut);
    xil_printf("Output VTC configured: 1920x1080 progressive\r\n");
    return XST_SUCCESS;
}

static int configure_framebuffers(void)
{
    int status;

    status = XV_frmbufrd_Initialize(&FramebufRd,
                                    XPAR_XV_FRMBUF_RD_0_BASEADDR);
    if (status != XST_SUCCESS) {
        xil_printf("Framebuffer reader initialization failed: %d\r\n", status);
        return status;
    }
    status = XV_frmbufwr_Initialize(&FramebufWr,
                                    XPAR_XV_FRMBUF_WR_0_BASEADDR);
    if (status != XST_SUCCESS) {
        xil_printf("Framebuffer writer initialization failed: %d\r\n", status);
        return status;
    }

    XV_frmbufrd_Set_HwReg_width(&FramebufRd, VIDEO_WIDTH);
    XV_frmbufrd_Set_HwReg_height(&FramebufRd, VIDEO_HEIGHT);
    XV_frmbufrd_Set_HwReg_stride(&FramebufRd, VIDEO_STRIDE);
    XV_frmbufrd_Set_HwReg_video_format(&FramebufRd, XVIDC_CSF_MEM_RGB8);
    XV_frmbufrd_Set_HwReg_frm_buffer_V(&FramebufRd, FRAME_BUFFER_BASEADDR);
    XV_frmbufrd_EnableAutoRestart(&FramebufRd);

    XV_frmbufwr_Set_HwReg_width(&FramebufWr, VIDEO_WIDTH);
    XV_frmbufwr_Set_HwReg_height(&FramebufWr, VIDEO_HEIGHT);
    XV_frmbufwr_Set_HwReg_stride(&FramebufWr, VIDEO_STRIDE);
    XV_frmbufwr_Set_HwReg_video_format(&FramebufWr, XVIDC_CSF_MEM_RGB8);
    XV_frmbufwr_Set_HwReg_frm_buffer_V(&FramebufWr, FRAME_BUFFER_BASEADDR);
    XV_frmbufwr_EnableAutoRestart(&FramebufWr);

    Xil_DCacheFlushRange(FRAME_BUFFER_BASEADDR, FRAME_BYTES);
    XV_frmbufrd_Start(&FramebufRd);
    XV_frmbufwr_Start(&FramebufWr);
    xil_printf("Framebuffer RGB8 path running: 1920x1080, 1 PPC\r\n");
    return XST_SUCCESS;
}

static int configure_i2c_and_hdmi(void)
{
    int status;

    status = i2c_init(&HdmiOutIic, XPAR_XIICPS_0_BASEADDR, 100000U);
    if (status != XST_SUCCESS) {
        xil_printf("HDMI output I2C initialization failed: %d\r\n", status);
        return status;
    }
    status = i2c_init(&HdmiInIic, XPAR_XIICPS_1_BASEADDR, 100000U);
    if (status != XST_SUCCESS) {
        xil_printf("HDMI input I2C initialization failed: %d\r\n", status);
        return status;
    }
    status = XGpio_Initialize(&HdmiResetGpio, XPAR_XGPIO_0_BASEADDR);
    if (status != XST_SUCCESS) {
        xil_printf("HDMI reset GPIO initialization failed: %d\r\n", status);
        return status;
    }
    XGpio_SetDataDirection(&HdmiResetGpio, 1U, 0U);
    XGpio_DiscreteWrite(&HdmiResetGpio, 1U, 0U);
    usleep(50000U);
    XGpio_DiscreteWrite(&HdmiResetGpio, 1U, 1U);
    adv7611_init(HdmiInIic);
    status = adv7511_init(&HdmiOutIic, HDMI_OUT_I2C_ADDRESS);
    if (status != XST_SUCCESS) {
        xil_printf("ADV7511 initialization failed: %d\r\n", status);
        return status;
    }
    xil_printf("ADV7611 and ADV7511 initialized\r\n");
    return XST_SUCCESS;
}

int main(void)
{
    int status;

    init_platform();
    xil_printf("ALINX 4EV HDMI passthrough framebuffer application\r\n");
    xil_printf("Video clock supplied by the top-level MMCME4_ADV\r\n");
    status = configure_i2c_and_hdmi();
    if (status == XST_SUCCESS) {
        status = configure_vtc();
    }
    if (status == XST_SUCCESS) {
        status = configure_framebuffers();
    }
    if (status != XST_SUCCESS) {
        xil_printf("HDMI passthrough framebuffer setup failed: %d\r\n", status);
        cleanup_platform();
        return status;
    }
    xil_printf("HDMI passthrough framebuffer path is running\r\n");
    while (1) {
        sleep(1U);
    }
}
