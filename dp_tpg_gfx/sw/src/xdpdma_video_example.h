/*******************************************************************************
 * Copyright (C) 2017 - 2022 Xilinx, Inc.  All rights reserved.
 * Copyright (C) 2022 - 2023 Advanced Micro Devices, Inc.  All rights reserved.
 * SPDX-License-Identifier: MIT
 *******************************************************************************/

/*****************************************************************************/
/**
 *
 * @file xdpdma_video_example.h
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
 *</pre>
 *
 ******************************************************************************/

#ifndef SRC_DPDMA_VIDEO_EXAMPLE_H_
/* Prevent circular inclusions by using protection macros. */
#define SRC_DPDMA_VIDEO_EXAMPLE_H_

/******************************* Include Files ********************************/

#include "xparameters.h" /* SDK generated parameters */
#include "xdpdma.h"      /* DPDMA device driver */
#include "xinterrupt_wrap.h"
#include "xdppsu.h"     /* DP controller device driver */
#include "xavbuf.h"     /* AVBUF is the video pipeline driver */
#include "xavbuf_clk.h" /* Clock Driver for Video(VPLL) and Audio(RPLL) clocks */

/****************************** Type Definitions ******************************/

typedef enum {
    LANE_COUNT_1 = 1,
    LANE_COUNT_2 = 2,
} LaneCount_t;

typedef enum {
    LINK_RATE_162GBPS = 0x06,
    LINK_RATE_270GBPS = 0x0A,
    LINK_RATE_540GBPS = 0x14,
} LinkRate_t;

typedef struct {
    XDpPsu *DpPsuPtr;
    XAVBuf *AVBufPtr;
    XDpDma *DpDmaPtr;

    XVidC_VideoMode VideoMode;
    XVidC_ColorDepth Bpc;
    XDpPsu_ColorEncoding ColorEncode;

    u8 UseMaxLaneCount;
    u8 UseMaxLinkRate;
    u8 LaneCount;
    u8 LinkRate;
    u8 EnSynchClkMode;

    u32 PixClkHz;
    volatile u8 HpdPending;
} Run_Config;

/************************** Function Prototypes ******************************/
#define VIDEO_WIDTH 3840U
#define VIDEO_HEIGHT 2160U
#define VIDEO_STRIDE (VIDEO_WIDTH * 4U)

int DpdmaVideoExample(Run_Config *RunCfgPtr, UINTPTR address);
void InitRunConfig(Run_Config *RunCfgPtr);
int InitDpDmaSubsystem(Run_Config *RunCfgPtr);
int SetupInterrupts(Run_Config *RunCfgPtr);

/* DisplayPort interrupt related functions */
int DpPsu_SetupVideoStream(Run_Config *RunCfgPtr);

void DpPsu_Run(Run_Config *RunCfgPtr);
void DpPsu_IsrHpdEvent(void *ref);
void DpPsu_IsrHpdPulse(void *ref);

/************************** Variable Definitions *****************************/

#endif /* SRC_DPDMA_VIDEO_EXAMPLE_H_ */
