/******************************************************************************
 * ALINX 4EV HDMI to DisplayPort bare-metal application.
 *
 * HDMI input is captured by axi_vdma_in into PS DDR and axi_vdma_out reads the
 * same circular buffers for live PS DisplayPort. The video clock is fixed by
 * the top-level MMCME4_ADV; no AXI dynamic-clock driver is required.
 ******************************************************************************/

#include "platform.h"
#include "PS_i2c.h"
#include "adv7611.h"
#include "xdpdma_video_example.h"
#include "xaxivdma.h"
#include "xgpio.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xvtc.h"
#include "sleep.h"

#include <string.h>

#define VIDEO_WIDTH       1920U
#define VIDEO_HEIGHT      1080U
#define BYTES_PER_PIXEL   3U
#define VIDEO_STRIDE      (VIDEO_WIDTH * BYTES_PER_PIXEL)
#define FRAME_BYTES       (VIDEO_STRIDE * VIDEO_HEIGHT)
#define FRAME_COUNT       3U

/* These addresses are the project-specific address map in design_1.bd. */
#define VDMA_OUT_BASEADDR 0x0080010000ULL
#define VDMA_IN_BASEADDR  0x0080030000ULL
#define VTC_OUT_BASEADDR  0x0080020000ULL

static Run_Config RunCfg;
static XAxiVdma VdmaOut;
static XAxiVdma VdmaIn;
static XVtc VtcOut;
static XIicPs HdmiInIic;
static XGpio HdmiResetGpio;
static u8 FrameBuffer[FRAME_COUNT][FRAME_BYTES] __attribute__((aligned(64)));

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

static int configure_vdma_channel(XAxiVdma *vdma, UINTPTR base_address,
                                  u16 direction)
{
    XAxiVdma_Config *config;
    XAxiVdma_DmaSetup setup;
    UINTPTR addresses[FRAME_COUNT];
    u32 i;
    int status;

    config = XAxiVdma_LookupConfig(base_address);
    if (config == NULL) {
        xil_printf("VDMA configuration not found at 0x%llx\r\n",
                   (unsigned long long)base_address);
        return XST_DEVICE_NOT_FOUND;
    }

    if (config->MaxFrameStoreNum != FRAME_COUNT) {
        xil_printf("Unexpected VDMA frame store count: %d\r\n", config->MaxFrameStoreNum);
        return XST_FAILURE;
    }
    status = XAxiVdma_CfgInitialize(vdma, config, config->BaseAddress);
    if (status != XST_SUCCESS) {
        xil_printf("VDMA initialization failed: %d\r\n", status);
        return status;
    }

    memset(&setup, 0, sizeof(setup));
    setup.VertSizeInput = VIDEO_HEIGHT;
    setup.HoriSizeInput = VIDEO_STRIDE;
    setup.Stride = VIDEO_STRIDE;
    /* Follow the writer's external frame pointer one completed frame behind. */
    setup.FrameDelay = direction == XAXIVDMA_READ ? 1U : 0U;
    setup.EnableCircularBuf = 1U;
    setup.EnableSync = direction == XAXIVDMA_READ;
    setup.PointNum = 0U;
    setup.EnableFrameCounter = 0U;
    setup.FixedFrameStoreAddr = 0U;

    for (i = 0U; i < FRAME_COUNT; ++i) {
        addresses[i] = (UINTPTR)FrameBuffer[i];
        setup.FrameStoreStartAddr[i] = addresses[i];
        if (direction == XAXIVDMA_WRITE) {
            memset(FrameBuffer[i], 0, FRAME_BYTES);
            Xil_DCacheFlushRange(addresses[i], FRAME_BYTES);
        }
    }

    status = XAxiVdma_DmaConfig(vdma, direction, &setup);
    if (status != XST_SUCCESS) {
        xil_printf("VDMA channel configuration failed: %d\r\n", status);
        return status;
    }

    status = XAxiVdma_DmaSetBufferAddr(vdma, direction, addresses);
    if (status != XST_SUCCESS) {
        xil_printf("VDMA frame-buffer setup failed: %d\r\n", status);
        return status;
    }

    status = XAxiVdma_DmaStart(vdma, direction);
    if (status != XST_SUCCESS) {
        xil_printf("VDMA start failed: %d\r\n", status);
        return status;
    }

    xil_printf("VDMA %s channel running\r\n",
               direction == XAXIVDMA_WRITE ? "S2MM" : "MM2S");
    return XST_SUCCESS;
}

static int configure_i2c_and_hdmi(void)
{
    int status;

    status = XGpio_Initialize(&HdmiResetGpio, XPAR_XGPIO_0_BASEADDR);
    if (status != XST_SUCCESS) {
        xil_printf("HDMI reset GPIO initialization failed: %d\r\n", status);
        return status;
    }
    XGpio_SetDataDirection(&HdmiResetGpio, 1U, 0U);
    xil_printf("ADV7611 on PS I2C1 base=0x%x, 100 kHz, GPIO reset\r\n",
               (u32)XPAR_XIICPS_0_BASEADDR);
    for (unsigned attempt = 1; attempt <= 3; ++attempt) {
        XGpio_DiscreteWrite(&HdmiResetGpio, 1U, 0U);
        usleep(50000U);
        XGpio_DiscreteWrite(&HdmiResetGpio, 1U, 1U);
        usleep(50000U);

        /* I2C1 is the only enabled controller and is numbered 0 by Vitis. */
        status = i2c_init(&HdmiInIic, XPAR_XIICPS_0_BASEADDR, 100000U);
        if (status == XST_SUCCESS) {
            status = adv7611_init(&HdmiInIic);
        } else {
            xil_printf("HDMI input I2C initialization failed: %d\r\n", status);
        }
        if (status == XST_SUCCESS) {
            break;
        }
        xil_printf("ADV7611 attempt %d/3 failed: %d\r\n", attempt, status);
    }
    if (status != XST_SUCCESS) {
        return status;
    }
    xil_printf("ADV7611 initialized\r\n");
    return XST_SUCCESS;
}

int main(void)
{
    int status;

    init_platform();
    xil_printf("ALINX 4EV HDMI to DisplayPort bare-metal application\r\n");
    xil_printf("Video clock supplied by the top-level MMCME4_ADV\r\n");

    status = configure_i2c_and_hdmi();
    if (status == XST_SUCCESS) {
        status = configure_vtc();
    }
    if (status == XST_SUCCESS) {
        status = configure_vdma_channel(&VdmaIn, VDMA_IN_BASEADDR,
                                        XAXIVDMA_WRITE);
    }
    if (status == XST_SUCCESS) {
        status = configure_vdma_channel(&VdmaOut, VDMA_OUT_BASEADDR,
                                        XAXIVDMA_READ);
    }

    if (status == XST_SUCCESS) {
        status = DpdmaVideoExample(&RunCfg);
    }
    if (status != XST_SUCCESS) {
        xil_printf("HDMI to DisplayPort setup failed: %d\r\n", status);
        cleanup_platform();
        return status;
    }

    xil_printf("PS DisplayPort live video 1920x1080p60 RGB\r\n");
    /* Handle displays already attached at boot and subsequent HPD interrupts. */
    RunCfg.HpdPending = 1;
    for (;;) {
        if (RunCfg.HpdPending) {
            RunCfg.HpdPending = 0;
            DpPsu_Run(&RunCfg);
        } else {
            usleep(10000U);
        }
    }
}
