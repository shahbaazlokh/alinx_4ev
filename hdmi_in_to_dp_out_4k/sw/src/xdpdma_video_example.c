/*******************************************************************************
* Copyright (C) 2017 - 2022 Xilinx, Inc.  All rights reserved.
* Copyright (C) 2022 - 2023 Advanced Micro Devices, Inc.  All rights reserved.
* SPDX-License-Identifier: MIT
*******************************************************************************/


/* PS DisplayPort example adapted for the HDMI application's live PL stream. */
#include "xdpdma_video_example.h"

static XDpPsu DpPsu;
static XAVBuf AVBuf;

int DpdmaVideoExample(Run_Config *RunCfgPtr)
{
	InitRunConfig(RunCfgPtr);
	if (InitDpDmaSubsystem(RunCfgPtr) != XST_SUCCESS) {
		return XST_FAILURE;
	}
	return SetupInterrupts(RunCfgPtr);
}

void InitRunConfig(Run_Config *RunCfgPtr)
{
	/* Initial configuration parameters. */
	RunCfgPtr->DpPsuPtr   = &DpPsu;
	RunCfgPtr->IntrPtr   = NULL;
	RunCfgPtr->AVBufPtr  = &AVBuf;
	RunCfgPtr->DpDmaPtr  = NULL;
	RunCfgPtr->VideoMode = OUTPUT_MODE;
	RunCfgPtr->Bpc		 = XVIDC_BPC_8;
	RunCfgPtr->ColorEncode			= XDPPSU_CENC_RGB;
	/* Request the two HBR2 lanes wired on the ALINX board. */
	RunCfgPtr->UseMaxCfgCaps		= 0;
	RunCfgPtr->LaneCount			= LANE_COUNT_2;
	RunCfgPtr->LinkRate				= LINK_RATE_540GBPS;
	RunCfgPtr->EnSynchClkMode		= 0;
	RunCfgPtr->UseMaxLaneCount		= 0;
	RunCfgPtr->UseMaxLinkRate		= 0;
}

int InitDpDmaSubsystem(Run_Config *RunCfgPtr)
{
	XDpPsu *DpPsuPtr = RunCfgPtr->DpPsuPtr;
	XAVBuf *AVBufPtr = RunCfgPtr->AVBufPtr;
	XDpPsu_Config *DpPsuCfgPtr = XDpPsu_LookupConfig(XPAR_XDPPSU_0_BASEADDR);

	if (!DpPsuCfgPtr) {
		return XST_FAILURE;
	}
	XDpPsu_CfgInitialize(DpPsuPtr, DpPsuCfgPtr, DpPsuCfgPtr->BaseAddr);
	XAVBuf_CfgInitialize(AVBufPtr, DpPsuPtr->Config.BaseAddr);

	/* The PL video bridge expands RGB888 to 12 bits per component. */
	if (XDpPsu_InitializeTx(DpPsuPtr) != XST_SUCCESS ||
	    XAVBuf_SetInputLiveVideoFormat(AVBufPtr, RGB_12BPC) != XST_SUCCESS ||
	    XAVBuf_SetOutputVideoFormat(AVBufPtr, RGB_8BPC) != XST_SUCCESS) {
		return XST_FAILURE;
	}
	XAVBuf_InputVideoSelect(AVBufPtr, XAVBUF_VIDSTREAM1_LIVE, XAVBUF_VIDSTREAM2_NONE);
	XAVBuf_ConfigureVideoPipeline(AVBufPtr);
	XAVBuf_ConfigureOutputVideo(AVBufPtr);
	XAVBuf_SetBlenderAlpha(AVBufPtr, 0, 0);
	XDpPsu_CfgMsaEnSynchClkMode(DpPsuPtr, RunCfgPtr->EnSynchClkMode);
	XAVBuf_SetAudioVideoClkSrc(AVBufPtr, XAVBUF_PL_CLK, XAVBUF_PS_CLK);
	XAVBuf_SoftReset(AVBufPtr);
	return XST_SUCCESS;
}

int SetupInterrupts(Run_Config *RunCfgPtr)
{
	XDpPsu *DpPsuPtr = RunCfgPtr->DpPsuPtr;
	u32 IntrMask = XDPPSU_INTR_HPD_IRQ_MASK | XDPPSU_INTR_HPD_EVENT_MASK;

	XDpPsu_WriteReg(DpPsuPtr->Config.BaseAddr, XDPPSU_INTR_DIS, 0xFFFFFFFF);
	XDpPsu_SetHpdEventHandler(DpPsuPtr, DpPsu_IsrHpdEvent, RunCfgPtr);
	XDpPsu_SetHpdPulseHandler(DpPsuPtr, DpPsu_IsrHpdPulse, RunCfgPtr);
	if (XSetupInterruptSystem(DpPsuPtr, XDpPsu_HpdInterruptHandler,
			DpPsuPtr->Config.IntrId, DpPsuPtr->Config.IntrParent,
			XINTERRUPT_DEFAULT_PRIORITY) != XST_SUCCESS) {
		return XST_FAILURE;
	}
	XDpPsu_WriteReg(DpPsuPtr->Config.BaseAddr, XDPPSU_INTR_EN, IntrMask);
	return XST_SUCCESS;
}
