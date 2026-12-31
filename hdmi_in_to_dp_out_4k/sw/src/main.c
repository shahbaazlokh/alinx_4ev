/******************************************************************************
 * ALINX 4EV FHD HDMI to 4K30 DisplayPort bare-metal application.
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
#include "xvprocss.h"
#include "sleep.h"

#include <stdint.h>
#include <string.h>

#define VIDEO_WIDTH       1920U
#define VIDEO_HEIGHT      1080U
#define UHD_WIDTH         3840U
#define UHD_HEIGHT        2160U
#define VIDEO_PPC         1U
#define BYTES_PER_PIXEL   2U
#define VIDEO_STRIDE      (VIDEO_WIDTH * BYTES_PER_PIXEL)
#define FRAME_BYTES       (VIDEO_STRIDE * VIDEO_HEIGHT)
#define FRAME_COUNT       3U

static XVprocSs CaptureCsc;
static XVprocSs DisplayCsc;
static XVprocSs Scaler;
static Run_Config RunCfg;
static XAxiVdma VdmaOut;
static XAxiVdma VdmaIn;
static XVtc VtcIn;
static XVtc VtcOut;
static XIicPs HdmiInIic;
static XGpio ResetGpio;
static u8 FrameBuffer[FRAME_COUNT][FRAME_BYTES] __attribute__((aligned(64)));

static int init_vpss(XVprocSs *ip, UINTPTR base, u32 topology)
{
    XVprocSs_Config *cfg = XVprocSs_LookupConfig(base);
    if (!cfg || cfg->Topology != topology || cfg->PixPerClock != VIDEO_PPC ||
        cfg->ColorDepth != XVIDC_BPC_8) {
        xil_printf("Unexpected VPSS configuration at 0x%x\r\n", (u32)base);
        return XST_FAILURE;
    }

    int status = XVprocSs_CfgInitialize(ip, cfg, cfg->BaseAddress);
    if (status != XST_SUCCESS) return status;
    if (topology == XVPROCSS_TOPOLOGY_CSC_ONLY &&
        (!ip->CscPtr || !XV_CscIs422Enabled(ip->CscPtr))) {
        xil_printf("CSC requires YUV422 support at 0x%x\r\n", (u32)base);
        return XST_FAILURE;
    }
    return XST_SUCCESS;
}

static XVidC_VideoStream video_stream(uint32_t rows, uint32_t cols,
                                     XVidC_ColorFormat format, XVidC_FrameRate rate)
{
    XVidC_VideoStream stream = {0};
    stream.VmId = XVIDC_VM_CUSTOM;
    stream.Timing.HActive = cols;
    stream.Timing.VActive = rows;
    stream.ColorFormatId = format;
    stream.ColorDepth = XVIDC_BPC_8;
    stream.PixPerClk = XVIDC_PPC_1;
    stream.FrameRate = rate;
    return stream;
}

int rgb_yuv_stream(uint32_t rows, uint32_t cols)
{
    if (rows != VIDEO_HEIGHT || cols != VIDEO_WIDTH) return XST_INVALID_PARAM;
    XVprocSs_Stop(&CaptureCsc);
    XVidC_VideoStream input = video_stream(rows, cols, XVIDC_CSF_RGB, XVIDC_FR_60HZ);
    XVidC_VideoStream output = video_stream(rows, cols, XVIDC_CSF_YCRCB_422, XVIDC_FR_60HZ);

    int status = XVprocSs_SetVidStreamIn(&CaptureCsc, &input);
    if (status != XST_SUCCESS) return status;
    status = XVprocSs_SetVidStreamOut(&CaptureCsc, &output);
    if (status != XST_SUCCESS) return status;
    return XVprocSs_SetSubsystemConfig(&CaptureCsc);
}

int yuv_rgb_stream(uint32_t rows, uint32_t cols)
{
    if (rows != VIDEO_HEIGHT || cols != VIDEO_WIDTH) return XST_INVALID_PARAM;
    XVprocSs_Stop(&DisplayCsc);
    XVidC_VideoStream input = video_stream(rows, cols, XVIDC_CSF_YCRCB_422, XVIDC_FR_30HZ);
    XVidC_VideoStream output = video_stream(rows, cols, XVIDC_CSF_RGB, XVIDC_FR_30HZ);

    int status = XVprocSs_SetVidStreamIn(&DisplayCsc, &input);
    if (status != XST_SUCCESS) return status;
    status = XVprocSs_SetVidStreamOut(&DisplayCsc, &output);
    if (status != XST_SUCCESS) return status;
    return XVprocSs_SetSubsystemConfig(&DisplayCsc);
}

int scaler_stream(uint32_t rows, uint32_t cols)
{
    if (rows != VIDEO_HEIGHT || cols != VIDEO_WIDTH) return XST_INVALID_PARAM;
    XVprocSs_Stop(&Scaler);
    XVidC_VideoStream input = video_stream(rows, cols, XVIDC_CSF_RGB, XVIDC_FR_30HZ);
    XVidC_VideoStream output = video_stream(UHD_HEIGHT, UHD_WIDTH, XVIDC_CSF_RGB, XVIDC_FR_30HZ);

    int status = XVprocSs_SetVidStreamIn(&Scaler, &input);
    if (status != XST_SUCCESS) return status;
    status = XVprocSs_SetVidStreamOut(&Scaler, &output);
    if (status != XST_SUCCESS) return status;
    return XVprocSs_SetSubsystemConfig(&Scaler);
}

static int configure_input_vtc(void)
{
    XVtc_Config *cfg = XVtc_LookupConfig(XPAR_V_TC_IN_BASEADDR);
    if (!cfg) return XST_DEVICE_NOT_FOUND;

    int status = XVtc_CfgInitialize(&VtcIn, cfg, cfg->BaseAddress);
    if (status != XST_SUCCESS) return status;
    XVtc_Reset(&VtcIn);
    XVtc_EnableDetector(&VtcIn);
    return XST_SUCCESS;
}

/* Detection is diagnostic. The fixed-mode path can boot before HDMI locks. */
static void report_input_lock(void)
{
    static int previous = -1;
    int locked = (XVtc_GetDetectionStatus(&VtcIn) & XVTC_STAT_LOCKED_MASK) != 0U;
    if (locked == previous) return;
    previous = locked;
    if (!locked) {
        xil_printf("Input VTC waiting for HDMI lock\r\n");
        return;
    }

    XVtc_Timing timing = {0};
    XVtc_GetDetectorTiming(&VtcIn, &timing);
    xil_printf("Input VTC locked: %dx%d%s\r\n", timing.HActiveVideo,
               timing.VActiveVideo, timing.Interlaced ? "i" : "p");
    if (timing.HActiveVideo != VIDEO_WIDTH || timing.VActiveVideo != VIDEO_HEIGHT ||
        timing.Interlaced) {
        xil_printf("Unsupported HDMI timing, set source to 1920x1080p60 RGB\r\n");
    }
}

static int configure_output_vtc(void)
{
    /* UHD30 progressive. Only horizontal timing is in native video clocks.
     * VTC vertical sync starts one line before active + front porch. */
    const u32 active = UHD_WIDTH / VIDEO_PPC;
    const u32 hsync = (UHD_WIDTH + 176U) / VIDEO_PPC;
    const u32 hsync_end = hsync + 88U / VIDEO_PPC;
    const u32 vsync = UHD_HEIGHT + 8U - 1U;
    const u32 vsync_end = vsync + 10U;
    const u32 polarity = XVTC_POL_AVP_MASK | XVTC_POL_HSP_MASK |
                         XVTC_POL_VSP_MASK | XVTC_POL_HBP_MASK | XVTC_POL_VBP_MASK;
    XVtc_Config *cfg = XVtc_LookupConfig(XPAR_V_TC_OUT_BASEADDR);
    if (!cfg) return XST_DEVICE_NOT_FOUND;
    const UINTPTR base = cfg->BaseAddress;
    int status = XVtc_CfgInitialize(&VtcOut, cfg, base);
    if (status != XST_SUCCESS) return status;

    XVtc_Reset(&VtcOut);
    usleep(10U);
    XVtc_WriteReg(base, XVTC_CTL_OFFSET, 0U);
    XVtc_WriteReg(base, XVTC_GASIZE_OFFSET, (UHD_HEIGHT << 16) | active);
    XVtc_WriteReg(base, XVTC_GFENC_OFFSET, 0U);
    XVtc_WriteReg(base, XVTC_GPOL_OFFSET, polarity);
    XVtc_WriteReg(base, XVTC_GHSIZE_OFFSET, 4400U / VIDEO_PPC);
    XVtc_WriteReg(base, XVTC_GVSIZE_OFFSET, (2250U << 16) | 2250U);
    XVtc_WriteReg(base, XVTC_GHSYNC_OFFSET, (hsync_end << 16) | hsync);
    XVtc_WriteReg(base, XVTC_GVBHOFF_OFFSET, (active << 16) | active);
    XVtc_WriteReg(base, XVTC_GVSYNC_OFFSET, (vsync_end << 16) | vsync);
    XVtc_WriteReg(base, XVTC_GVSHOFF_OFFSET, (hsync << 16) | hsync);
    XVtc_WriteReg(base, XVTC_CTL_OFFSET, XVTC_CTL_ALLSS_MASK |
                  XVTC_CTL_VASS_MASK | XVTC_CTL_INTERLACE_MASK |
                  XVTC_CTL_RU_MASK | XVTC_CTL_GE_MASK);
    xil_printf("Output VTC: UHD30, %d clocks x 2250 lines\r\n", 4400U / VIDEO_PPC);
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
    const int stream_width = direction == XAXIVDMA_READ ?
                             config->Mm2SStreamWidth : config->S2MmStreamWidth;
    if (stream_width != BYTES_PER_PIXEL * VIDEO_PPC * 8U) {
        xil_printf("Expected 16-bit packed YUV422, got %d bits\r\n", stream_width);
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
            /* Limited-range black, alternating luma and neutral chroma. */
            for (u32 j = 0; j < FRAME_BYTES; j += 2U) {
                FrameBuffer[i][j] = 16U;
                FrameBuffer[i][j + 1U] = 128U;
            }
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

    return XST_SUCCESS;
}

static int configure_i2c_and_hdmi(void)
{
    int status;

    status = XGpio_Initialize(&ResetGpio, XPAR_AXI_GPIO_0_BASEADDR);
    if (status != XST_SUCCESS) {
        xil_printf("Reset GPIO initialization failed: %d\r\n", status);
        return status;
    }
    /* Channel 2 resets both CSCs and the scaler before any VPSS access.
     * Allow time for synchronized release in all three clock domains. */
    XGpio_SetDataDirection(&ResetGpio, 2U, 0U);
    XGpio_DiscreteWrite(&ResetGpio, 2U, 1U);
    usleep(10U);
    XGpio_DiscreteWrite(&ResetGpio, 2U, 0U);
    usleep(10U);

    XGpio_SetDataDirection(&ResetGpio, 1U, 0U);
    xil_printf("ADV7611 on PS I2C1 base=0x%x, 100 kHz, GPIO reset\r\n",
               (u32)XPAR_XIICPS_0_BASEADDR);
    for (unsigned attempt = 1; attempt <= 3; ++attempt) {
        XGpio_DiscreteWrite(&ResetGpio, 1U, 0U);
        usleep(50000U);
        XGpio_DiscreteWrite(&ResetGpio, 1U, 1U);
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
    const uint32_t rows = VIDEO_HEIGHT;
    const uint32_t cols = VIDEO_WIDTH;
    int status;

    init_platform();
    xil_printf("ALINX 4EV FHD HDMI to 4K30 DisplayPort bare-metal application\r\n");
    xil_printf("HDMI 1080p60 RGB -> YUV422 DDR, stride 3840 -> UHD30 RGB\r\n");

    xil_printf("[1/9] VPSS reset and HDMI input receiver\r\n");
    status = configure_i2c_and_hdmi();
    if (status != XST_SUCCESS) goto setup_failed;

    xil_printf("[2/9] Input VTC detector\r\n");
    status = configure_input_vtc();
    if (status != XST_SUCCESS) goto setup_failed;

    xil_printf("[3/9] Initialize capture CSC, display CSC and scaler\r\n");
    status = init_vpss(&CaptureCsc, XPAR_V_PROC_SS_RGB_YUV_BASEADDR,
                       XVPROCSS_TOPOLOGY_CSC_ONLY);
    if (status != XST_SUCCESS) goto capture_csc_failed;
    status = init_vpss(&DisplayCsc, XPAR_V_PROC_SS_YUV_RGB_BASEADDR,
                       XVPROCSS_TOPOLOGY_CSC_ONLY);
    if (status != XST_SUCCESS) goto display_csc_failed;
    status = init_vpss(&Scaler, XPAR_V_PROC_SS_SCALER_BASEADDR,
                       XVPROCSS_TOPOLOGY_SCALER_ONLY);
    if (status != XST_SUCCESS) goto scaler_failed;

    /* Allow two seconds for the VPSS blocks to settle before programming the output VTC. */
    sleep(2);
    xil_printf("[4/9] Output VTC generator\r\n");
    status = configure_output_vtc();
    if (status != XST_SUCCESS) goto setup_failed;

    xil_printf("[5/9] RGB to YUV422, 1080p60\r\n");
    status = rgb_yuv_stream(rows, cols);
    if (status != XST_SUCCESS) goto capture_csc_failed;

    xil_printf("[6/9] Configure packed YUV422 S2MM and MM2S\r\n");
    status = configure_vdma_channel(&VdmaIn, XPAR_AXI_VDMA_IN_BASEADDR,
                                    XAXIVDMA_WRITE);
    if (status != XST_SUCCESS) goto setup_failed;
    status = configure_vdma_channel(&VdmaOut, XPAR_AXI_VDMA_OUT_BASEADDR,
                                    XAXIVDMA_READ);
    if (status != XST_SUCCESS) goto setup_failed;

    xil_printf("[7/9] YUV422 to RGB, then 1080p30 to UHD30 scaling\r\n");
    status = yuv_rgb_stream(rows, cols);
    if (status != XST_SUCCESS) goto display_csc_failed;
    status = scaler_stream(rows, cols);
    if (status != XST_SUCCESS) goto scaler_failed;

    /* DmaStart writes VSIZE to trigger each VDMA transfer. */
    xil_printf("[8/9] Start capture CSC, S2MM, MM2S, display CSC and scaler\r\n");
    XVprocSs_Start(&CaptureCsc);
    status = XAxiVdma_DmaStart(&VdmaIn, XAXIVDMA_WRITE);
    if (status != XST_SUCCESS) goto setup_failed;
    status = XAxiVdma_DmaStart(&VdmaOut, XAXIVDMA_READ);
    if (status != XST_SUCCESS) goto setup_failed;
    XVprocSs_Start(&DisplayCsc);
    XVprocSs_Start(&Scaler);

    xil_printf("[9/9] PS DisplayPort live input\r\n");
    status = DpdmaVideoExample(&RunCfg);
    if (status != XST_SUCCESS) goto setup_failed;

    xil_printf("PS DisplayPort live video 3840x2160p30 RGB\r\n");
    /* Handle displays already attached at boot and subsequent HPD interrupts. */
    RunCfg.HpdPending = 1;
    for (;;) {
        report_input_lock();
        if (RunCfg.HpdPending) {
            RunCfg.HpdPending = 0;
            DpPsu_Run(&RunCfg);
        } else {
            usleep(10000U);
        }
    }

capture_csc_failed:
    xil_printf("Capture CSC setup failed (%d)\r\n", status);
    XVprocSs_LogDisplay(&CaptureCsc);
    goto setup_failed;

display_csc_failed:
    xil_printf("Display CSC setup failed (%d)\r\n", status);
    XVprocSs_LogDisplay(&DisplayCsc);
    goto setup_failed;

scaler_failed:
    xil_printf("Scaler setup failed (%d)\r\n", status);
    XVprocSs_LogDisplay(&Scaler);

setup_failed:
    xil_printf("HDMI to DisplayPort setup failed: %d\r\n", status);
    cleanup_platform();
    return status;
}
