/******************************************************************************
 * ALINX 4EV HDMI TX VDMA bare-metal example.
 *
 * The reference design used an AXI dynamic-clock IP. This hardware design uses
 * a fixed top-level MMCME4_ADV, so software only configures the VTC, VDMA and
 * ADV7511. The MMCM already supplies the 148.571 MHz video clock.
 ******************************************************************************/

#include "platform.h"
#include "xaxivdma.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xvtc.h"
#include "sleep.h"

#include <string.h>

#include "PS_i2c.h"
#include "adv7511.h"

#define VIDEO_WIDTH       1920U
#define VIDEO_HEIGHT      1080U
#define BYTES_PER_PIXEL   3U
#define VIDEO_STRIDE      (VIDEO_WIDTH * BYTES_PER_PIXEL)
#define FRAME_BYTES       (VIDEO_STRIDE * VIDEO_HEIGHT)
#define FRAME_COUNT       3U

#define HDMI_I2C_ADDRESS  (0x72U >> 1)

#define HDMI_I2C_BASEADDR XPAR_XIICPS_0_BASEADDR

static XAxiVdma Vdma;
static XVtc Vtc;
static XIicPs Iic;
static u8 FrameBuffer[FRAME_COUNT][FRAME_BYTES] __attribute__((aligned(64)));

static int configure_vtc(void)
{
    XVtc_Config *config;
    XVtc_Timing timing;
    XVtc_SourceSelect source;
    int status;

    config = XVtc_LookupConfig(XPAR_XVTC_0_BASEADDR);
    if (config == NULL) {
        xil_printf("VTC configuration not found\r\n");
        return XST_DEVICE_NOT_FOUND;
    }

    status = XVtc_CfgInitialize(&Vtc, config, config->BaseAddress);
    if (status != XST_SUCCESS) {
        xil_printf("VTC initialization failed: %d\r\n", status);
        return status;
    }

    /* Put the generator in a known state and commit writes to the active bank. */
    XVtc_Reset(&Vtc);
    XVtc_DisableGenerator(&Vtc);
    XVtc_RegUpdateEnable(&Vtc);

    memset(&source, 0, sizeof(source));
    source.VBlankPolSrc = 1U;
    source.VSyncPolSrc = 1U;
    source.HBlankPolSrc = 1U;
    source.HSyncPolSrc = 1U;
    source.ActiveVideoPolSrc = 1U;
    source.ActiveChromaPolSrc = 1U;
    source.VChromaSrc = 1U;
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
    XVtc_SetSource(&Vtc, &source);

    /* 1920x1080p60: 2200 x 1125 total pixels at approximately 148.5 MHz. */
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

    XVtc_SetGeneratorTiming(&Vtc, &timing);
    /* The VTC must see the complete timing before the video output starts. */
    XVtc_RegUpdateEnable(&Vtc);
    XVtc_EnableGenerator(&Vtc);
    xil_printf("VTC configured: 1920x1080 progressive\r\n");
    return XST_SUCCESS;
}

static void make_color_bars(u8 *frame)
{
    static const u8 bars[8][3] = {
        {255U, 255U, 255U}, {255U, 255U, 0U}, {0U, 255U, 255U},
        {0U, 255U, 0U}, {255U, 0U, 255U}, {255U, 0U, 0U},
        {0U, 0U, 255U}, {0U, 0U, 0U}
    };
    u32 y;
    u32 x;

    for (y = 0U; y < VIDEO_HEIGHT; ++y) {
        u8 *line = frame + (y * VIDEO_STRIDE);
        for (x = 0U; x < VIDEO_WIDTH; ++x) {
            u32 bar = (x * 8U) / VIDEO_WIDTH;
            line[x * 3U + 0U] = bars[bar][2]; /* B */
            line[x * 3U + 1U] = bars[bar][1]; /* G */
            line[x * 3U + 2U] = bars[bar][0]; /* R */
        }
    }
}

static int configure_vdma(void)
{
    XAxiVdma_Config *config;
    XAxiVdma_DmaSetup read_setup;
    UINTPTR addresses[FRAME_COUNT];
    u32 i;
    int status;

    config = XAxiVdma_LookupConfig(XPAR_XAXIVDMA_0_BASEADDR);
    if (config == NULL) {
        xil_printf("AXI VDMA configuration not found\r\n");
        return XST_DEVICE_NOT_FOUND;
    }

    status = XAxiVdma_CfgInitialize(&Vdma, config, config->BaseAddress);
    if (status != XST_SUCCESS) {
        xil_printf("AXI VDMA initialization failed: %d\r\n", status);
        return status;
    }

    memset(&read_setup, 0, sizeof(read_setup));
    read_setup.VertSizeInput = VIDEO_HEIGHT;
    read_setup.HoriSizeInput = VIDEO_STRIDE;
    read_setup.Stride = VIDEO_STRIDE;
    read_setup.FrameDelay = 0U;
    read_setup.EnableCircularBuf = 1U;
    read_setup.EnableSync = 0U;
    read_setup.PointNum = 0U;
    read_setup.EnableFrameCounter = 0U;
    read_setup.FixedFrameStoreAddr = 0U;

    for (i = 0U; i < FRAME_COUNT; ++i) {
        addresses[i] = (UINTPTR)FrameBuffer[i];
        read_setup.FrameStoreStartAddr[i] = addresses[i];
        make_color_bars(FrameBuffer[i]);
        Xil_DCacheFlushRange((UINTPTR)FrameBuffer[i], FRAME_BYTES);
    }

    status = XAxiVdma_DmaConfig(&Vdma, XAXIVDMA_READ, &read_setup);
    if (status != XST_SUCCESS) {
        xil_printf("AXI VDMA read configuration failed: %d\r\n", status);
        return status;
    }

    status = XAxiVdma_DmaSetBufferAddr(&Vdma, XAXIVDMA_READ, addresses);
    if (status != XST_SUCCESS) {
        xil_printf("AXI VDMA frame buffer setup failed: %d\r\n", status);
        return status;
    }

    status = XAxiVdma_DmaStart(&Vdma, XAXIVDMA_READ);
    if (status != XST_SUCCESS) {
        xil_printf("AXI VDMA start failed: %d\r\n", status);
        return status;
    }

    status = XAxiVdma_StartParking(&Vdma, 0U, XAXIVDMA_READ);
    if (status != XST_SUCCESS) {
        xil_printf("AXI VDMA parking failed: %d\r\n", status);
        return status;
    }

    xil_printf("AXI VDMA running: %ux%u RGB frames in PS DDR\r\n",
               VIDEO_WIDTH, VIDEO_HEIGHT);
    return XST_SUCCESS;
}

static int configure_hdmi(void)
{
    int status;

    status = i2c_init(&Iic, HDMI_I2C_BASEADDR, 100000U);
    if (status != XST_SUCCESS) {
        xil_printf("PS I2C initialization failed: %d\r\n", status);
        return status;
    }

    status = adv7511_init(&Iic, HDMI_I2C_ADDRESS);
    if (status != XST_SUCCESS) {
        xil_printf("ADV7511 initialization failed: %d\r\n", status);
        return status;
    }

    xil_printf("ADV7511 initialized\r\n");
    return XST_SUCCESS;
}

int main(void)
{
    int status;

    init_platform();
    xil_printf("ALINX 4EV HDMI TX VDMA bare-metal application\r\n");
    xil_printf("Video clock is supplied by the top-level MMCME4_ADV\r\n");

    status = configure_hdmi();
    if (status == XST_SUCCESS) {
        status = configure_vtc();
    }
    if (status == XST_SUCCESS) {
        status = configure_vdma();
    }

    if (status != XST_SUCCESS) {
        xil_printf("HDMI VDMA setup failed: %d\r\n", status);
        cleanup_platform();
        return status;
    }

    xil_printf("HDMI color bars are running\r\n");
    while (1) {
        sleep(1U);
    }
}
