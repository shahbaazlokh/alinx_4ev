/******************************************************************************
* ALINX 4EV bare-metal TPG/VTC application.
* SPDX-License-Identifier: MIT
******************************************************************************/
#include "xparameters.h"
#include "platform.h"
#include "xil_printf.h"
#include "xstatus.h"
#include "xvidc.h"
#include "xv_tpg.h"
#include "xvtc.h"
#include <string.h>

#define VIDEO_WIDTH  1920U
#define VIDEO_HEIGHT 1080U

static XV_tpg Tpg;
static XVtc Vtc;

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

    XVtc_Reset(&Vtc);
    XVtc_DisableGenerator(&Vtc);
    XVtc_Disable(&Vtc);

    /* Select the generator registers for all timing fields. */
    memset(&source, 0, sizeof(source));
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

    /* Use the standard library timing for progressive 1920x1080. */
    memset(&timing, 0, sizeof(timing));
    XVtc_ConvVideoMode2Timing(&Vtc, XVTC_VMODE_1080P, &timing);
    if ((timing.HActiveVideo != VIDEO_WIDTH) ||
        (timing.VActiveVideo != VIDEO_HEIGHT) || timing.Interlaced) {
        xil_printf("Unexpected VTC 1080p timing\r\n");
        return XST_FAILURE;
    }
    XVtc_SetGeneratorTiming(&Vtc, &timing);

    XVtc_Enable(&Vtc);
    XVtc_EnableGenerator(&Vtc);

    xil_printf("VTC configured: %ux%u progressive\r\n",
               timing.HActiveVideo, timing.VActiveVideo);
    return XST_SUCCESS;
}

static int configure_tpg(void)
{
    int status;

    status = XV_tpg_Initialize(&Tpg, XPAR_XV_TPG_0_BASEADDR);
    if (status != XST_SUCCESS) {
        xil_printf("TPG initialization failed: %d\r\n", status);
        return status;
    }

    if ((Tpg.Config.PixPerClk != 1U) ||
        (Tpg.Config.MaxDataWidth != 8U) ||
        (Tpg.Config.MaxWidth < VIDEO_WIDTH) ||
        (Tpg.Config.MaxHeight < VIDEO_HEIGHT)) {
        xil_printf("TPG hardware configuration is incompatible\r\n");
        return XST_FAILURE;
    }

    XV_tpg_DisableAutoRestart(&Tpg);
    XV_tpg_Set_width(&Tpg, VIDEO_WIDTH);
    XV_tpg_Set_height(&Tpg, VIDEO_HEIGHT);
    XV_tpg_Set_colorFormat(&Tpg, XVIDC_CSF_RGB);
    XV_tpg_Set_bckgndId(&Tpg, XTPG_BKGND_COLOR_BARS);
    XV_tpg_Set_ovrlayId(&Tpg, 0U);
    XV_tpg_Set_enableInput(&Tpg, 0U);
    XV_tpg_EnableAutoRestart(&Tpg);
    XV_tpg_Start(&Tpg);

    xil_printf("TPG configured: %ux%u, 1 PPC, 8 bpc, RGB color bars\r\n",
               VIDEO_WIDTH, VIDEO_HEIGHT);
    return XST_SUCCESS;
}

int main(void)
{
    int status;

    init_platform();
    xil_printf("ALINX 4EV TPG/VTC test\r\n");

    status = configure_vtc();
    if (status != XST_SUCCESS) {
        xil_printf("VTC setup failed\r\n");
        cleanup_platform();
        return status;
    }

    status = configure_tpg();
    if (status != XST_SUCCESS) {
        xil_printf("TPG setup failed\r\n");
        cleanup_platform();
        return status;
    }

    xil_printf("Video test pattern is running\r\n");
    cleanup_platform();
    return XST_SUCCESS;
}

