/* ALINX 4EV: PL color bars -> AXI VDMA -> DDR -> PS DPDMA graphics. */
#include "xdpdma_video_example.h"
#include "sleep.h"
#include "xaxivdma.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xv_tpg.h"

static XV_tpg Tpg;
static XAxiVdma Writer;
static Run_Config RunCfg;
static u32 Frame[VIDEO_HEIGHT][VIDEO_WIDTH] __attribute__((aligned(256)));

static int start_writer(void)
{
    XAxiVdma_Config *cfg = XAxiVdma_LookupConfig(XPAR_XAXIVDMA_0_BASEADDR);
    XAxiVdma_DmaSetup setup = {0};
    if (!cfg || !cfg->HasS2Mm || cfg->S2MmStreamWidth != 64 || !cfg->MaxFrameStoreNum ||
        cfg->MaxFrameStoreNum > XAXIVDMA_MAX_FRAMESTORE) {
        return XST_INVALID_PARAM;
    }

    int status = XAxiVdma_CfgInitialize(&Writer, cfg, cfg->BaseAddress);
    if (status != XST_SUCCESS)
        return status;

    /* Park on frame zero. DPDMA always scans the same graphics buffer. */
    setup.EnableCircularBuf = 0;
    setup.FixedFrameStoreAddr = 0;
    setup.VertSizeInput = VIDEO_HEIGHT;
    setup.HoriSizeInput = VIDEO_STRIDE;
    setup.Stride = VIDEO_STRIDE;
    for (unsigned i = 0; i < cfg->MaxFrameStoreNum; ++i) {
        setup.FrameStoreStartAddr[i] = (UINTPTR)Frame;
    }
    status = XAxiVdma_DmaConfig(&Writer, XAXIVDMA_WRITE, &setup);
    if (status != XST_SUCCESS)
        return status;
    status = XAxiVdma_DmaSetBufferAddr(&Writer, XAXIVDMA_WRITE, setup.FrameStoreStartAddr);
    if (status != XST_SUCCESS)
        return status;
    return XAxiVdma_DmaStart(&Writer, XAXIVDMA_WRITE);
}

int main(void)
{
    xil_printf("ALINX 4EV TPG to DisplayPort graphics, 3840x2160p30 RGB\r\n");
    int status = XV_tpg_Initialize(&Tpg, XPAR_XV_TPG_0_BASEADDR);
    if (status != XST_SUCCESS || Tpg.Config.PixPerClk != 2 || Tpg.Config.MaxDataWidth != 10 ||
        Tpg.Config.MaxWidth < VIDEO_WIDTH || Tpg.Config.MaxHeight < VIDEO_HEIGHT) {
        xil_printf("TPG initialization or hardware configuration failed\r\n");
        return XST_FAILURE;
    }

    XV_tpg_DisableAutoRestart(&Tpg);
    XV_tpg_Set_height(&Tpg, VIDEO_HEIGHT);
    XV_tpg_Set_width(&Tpg, VIDEO_WIDTH);
    XV_tpg_Set_colorFormat(&Tpg, XVIDC_CSF_RGB);
    XV_tpg_Set_bckgndId(&Tpg, XTPG_BKGND_COLOR_BARS);
    XV_tpg_Set_ovrlayId(&Tpg, 1);
    XV_tpg_Set_boxSize(&Tpg, 100);
    XV_tpg_Set_motionSpeed(&Tpg, 10);

    /* Keep both the graphics frame and DPDMA descriptors visible to DMA. */
    Xil_DCacheDisable();
    volatile u32 *last_pixel = &Frame[VIDEO_HEIGHT - 1][VIDEO_WIDTH - 1];
    *last_pixel = 0;
    status = start_writer();
    if (status != XST_SUCCESS) {
        xil_printf("S2MM initialization failed (%d)\r\n", status);
        return XST_FAILURE;
    }
    XV_tpg_EnableAutoRestart(&Tpg);
    XV_tpg_Start(&Tpg);
    /* The subset converter sets the alpha byte of every pixel to 0xff. */
    for (unsigned i = 0; i < 500 && (*last_pixel >> 24) != 0xffU; ++i) {
        usleep(1000);
    }
    if ((*last_pixel >> 24) != 0xffU) {
        xil_printf("No complete TPG frame, S2MM status 0x%x\r\n",
                   XAxiVdma_GetStatus(&Writer, XAXIVDMA_WRITE));
        return XST_FAILURE;
    }
    xil_printf("TPG and S2MM running, RGBA8888 stride %d bytes\r\n", VIDEO_STRIDE);

    status = DpdmaVideoExample(&RunCfg, (UINTPTR)Frame);
    if (status != XST_SUCCESS) {
        xil_printf("DisplayPort initialization failed (%d)\r\n", status);
        return XST_FAILURE;
    }

    RunCfg.HpdPending = 1;
    for (;;) {
        if (RunCfg.HpdPending) {
            RunCfg.HpdPending = 0;
            DpPsu_Run(&RunCfg);
        } else {
            usleep(10000);
        }
    }
}
