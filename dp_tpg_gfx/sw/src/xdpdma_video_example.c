/*******************************************************************************
 * Copyright (C) 2017 - 2022 Xilinx, Inc.  All rights reserved.
 * Copyright (C) 2022 - 2023 Advanced Micro Devices, Inc.  All rights reserved.
 * SPDX-License-Identifier: MIT
 *******************************************************************************/

/*****************************************************************************/
/**
 *
 * @file xdpdma_video_example.c
 *
 *
 * This file contains a design example using the DPDMA driver (XDpDma)
 * This example displays the PL test pattern through the DPDMA graphics channel.
 *
 * @note
 *
 * None.
 *
 * <pre>
 * MODIFICATION HISTORY:
 *
 * Ver   Who Date     Changes
 * ----- --- -------- -----------------------------------------------
 * 1.0	aad 10/19/17	Initial Release
 * 1.1   aad 02/22/18    Fixed the header
 *</pre>
 *
 ******************************************************************************/

/***************************** Include Files *********************************/

#include "sleep.h"
#include "xil_exception.h"
#include "xil_printf.h"
#include "xil_cache.h"
#include "xdpdma_video_example.h"

/************************** Constant Definitions *****************************/
#define DPPSU_BASEADDR XPAR_XDPPSU_0_BASEADDR
#define DPDMA_BASEADDR XPAR_XDPDMA_0_BASEADDR

static XDpDma DpDma;
static XDpPsu DpPsu;
static XAVBuf AVBuf;
XDpDma_FrameBuffer FrameBuffer;

int DpdmaVideoExample(Run_Config *RunCfgPtr, UINTPTR address)
{
    InitRunConfig(RunCfgPtr);
    int status = InitDpDmaSubsystem(RunCfgPtr);
    if (status != XST_SUCCESS)
        return status;

    FrameBuffer.Address = address;
    FrameBuffer.Stride = VIDEO_STRIDE;
    FrameBuffer.LineSize = VIDEO_STRIDE;
    FrameBuffer.Size = VIDEO_STRIDE * VIDEO_HEIGHT;
    return SetupInterrupts(RunCfgPtr);
}

void InitRunConfig(Run_Config *RunCfgPtr)
{
    /* Initial configuration parameters. */
    RunCfgPtr->DpPsuPtr = &DpPsu;
    RunCfgPtr->AVBufPtr = &AVBuf;
    RunCfgPtr->DpDmaPtr = &DpDma;
    RunCfgPtr->VideoMode = XVIDC_VM_3840x2160_30_P;
    RunCfgPtr->Bpc = XVIDC_BPC_8;
    RunCfgPtr->ColorEncode = XDPPSU_CENC_RGB;
    RunCfgPtr->LaneCount = LANE_COUNT_2;
    RunCfgPtr->LinkRate = LINK_RATE_540GBPS;
    RunCfgPtr->EnSynchClkMode = 0;
    RunCfgPtr->UseMaxLaneCount = 0;
    RunCfgPtr->UseMaxLinkRate = 0;
}

/*****************************************************************************/
/**
 *
 * The purpose of this function is to initialize the DP Subsystem (XDpDma,
 * XAVBuf, XDpPsu)
 *
 * @param	RunCfgPtr is a pointer to the application configuration structure.
 *
 * @return	None.
 *
 * @note		None.
 *
 *****************************************************************************/
int InitDpDmaSubsystem(Run_Config *RunCfgPtr)
{
    u32 Status;
    XDpPsu *DpPsuPtr = RunCfgPtr->DpPsuPtr;
    XDpPsu_Config *DpPsuCfgPtr;
    XAVBuf *AVBufPtr = RunCfgPtr->AVBufPtr;
    XDpDma_Config *DpDmaCfgPtr;
    XDpDma *DpDmaPtr = RunCfgPtr->DpDmaPtr;

    /* Initialize DisplayPort driver. */
    DpPsuCfgPtr = XDpPsu_LookupConfig(DPPSU_BASEADDR);
    if (!DpPsuCfgPtr)
        return XST_FAILURE;
    XDpPsu_CfgInitialize(DpPsuPtr, DpPsuCfgPtr, DpPsuCfgPtr->BaseAddr);
    /* Initialize Video Pipeline driver */
    XAVBuf_CfgInitialize(AVBufPtr, DpPsuPtr->Config.BaseAddr);

    /* Initialize the DPDMA driver */
    DpDmaCfgPtr = XDpDma_LookupConfig(DPDMA_BASEADDR);
    if (!DpDmaCfgPtr)
        return XST_FAILURE;
    XDpDma_CfgInitialize(DpDmaPtr, DpDmaCfgPtr);

    /* Initialize the DisplayPort TX core. */
    Status = XDpPsu_InitializeTx(DpPsuPtr);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    /* Set the format graphics frame for DPDMA*/
    Status = XDpDma_SetGraphicsFormat(DpDmaPtr, RGBA8888);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    /* Set the format graphics frame for Video Pipeline*/
    Status = XAVBuf_SetInputNonLiveGraphicsFormat(AVBufPtr, RGBA8888);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    /* Set the QOS for Video */
    XDpDma_SetQOS(RunCfgPtr->DpDmaPtr, 11);
    /* Enable the Buffers required by Graphics Channel */
    XAVBuf_EnableGraphicsBuffers(RunCfgPtr->AVBufPtr, 1);
    /* Set the output Video Format */
    if (XAVBuf_SetOutputVideoFormat(AVBufPtr, RGB_8BPC) != XST_SUCCESS)
        return XST_FAILURE;

    /* Select the graphics-only frame from DDR. */
    XAVBuf_InputVideoSelect(AVBufPtr, XAVBUF_VIDSTREAM1_NONE, XAVBUF_VIDSTREAM2_NONLIVE_GFX);
    /* Configure Video pipeline for graphics channel */
    XAVBuf_ConfigureGraphicsPipeline(AVBufPtr);
    /* Configure the output video pipeline */
    XAVBuf_ConfigureOutputVideo(AVBufPtr);
    /* Disable the global alpha, since we are using the pixel based alpha */
    XAVBuf_SetBlenderAlpha(AVBufPtr, 0, 0);
    /* Set the clock mode */
    XDpPsu_CfgMsaEnSynchClkMode(DpPsuPtr, RunCfgPtr->EnSynchClkMode);
    /* Set the clock source depending on the use case.
     * Here for simplicity we are using PS clock as the source*/
    XAVBuf_SetAudioVideoClkSrc(AVBufPtr, XAVBUF_PS_CLK, XAVBUF_PS_CLK);
    /* Issue a soft reset after selecting the input clock sources */
    XAVBuf_SoftReset(AVBufPtr);

    return XST_SUCCESS;
}

/*****************************************************************************/
/**
 *
 * The purpose of this function is to setup call back functions for the DP
 * controller interrupts.
 *
 * @param	RunCfgPtr is a pointer to the application configuration structure.
 *
 * @return	None.
 *
 * @note		None.
 *
 *****************************************************************************/
int SetupInterrupts(Run_Config *RunCfgPtr)
{
    XDpPsu *DpPsuPtr = RunCfgPtr->DpPsuPtr;
    u32 IntrMask = XDPPSU_INTR_HPD_IRQ_MASK | XDPPSU_INTR_HPD_EVENT_MASK;

    XDpPsu_WriteReg(DpPsuPtr->Config.BaseAddr, XDPPSU_INTR_DIS, 0xFFFFFFFF);
    XDpPsu_WriteReg(DpPsuPtr->Config.BaseAddr, XDPPSU_INTR_MASK, 0xFFFFFFFF);

    XDpPsu_SetHpdEventHandler(DpPsuPtr, DpPsu_IsrHpdEvent, RunCfgPtr);
    XDpPsu_SetHpdPulseHandler(DpPsuPtr, DpPsu_IsrHpdPulse, RunCfgPtr);

    if (XSetupInterruptSystem(DpPsuPtr, XDpPsu_HpdInterruptHandler, DpPsuPtr->Config.IntrId,
                              DpPsuPtr->Config.IntrParent,
                              XINTERRUPT_DEFAULT_PRIORITY) != XST_SUCCESS ||
        XSetupInterruptSystem(
            RunCfgPtr->DpDmaPtr, XDpDma_InterruptHandler, RunCfgPtr->DpDmaPtr->Config.IntrId,
            RunCfgPtr->DpDmaPtr->Config.IntrParent, XINTERRUPT_DEFAULT_PRIORITY) != XST_SUCCESS) {
        return XST_FAILURE;
    }
    XDpPsu_WriteReg(DpPsuPtr->Config.BaseAddr, XDPPSU_INTR_EN, IntrMask);
    XDpDma_InterruptEnable(RunCfgPtr->DpDmaPtr, XDPDMA_IEN_VSYNC_INT_MASK);
    return XST_SUCCESS;
}
