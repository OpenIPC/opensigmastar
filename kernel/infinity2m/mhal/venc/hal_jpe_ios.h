#ifndef _I2M_HAL_JPE_IOS_H_
#define _I2M_HAL_JPE_IOS_H_

#include <linux/spinlock.h>
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_st.h"
#include "mhve_def.h"
#include <linux/types.h>

struct JpeJob_t
{
    u32 i_code;
    u32 i_tick;
    u32 i_bits;
};

typedef struct JpeJob_t JpeJob_t;

typedef struct
{
    bool nCmdqEnable;
    int nCmdqCount;
    int nCmdqMultiCmdCount;
    u64 *nCmdqBuf;
    JpeJob_t mjob;
    union
    {
        struct
        {
            u16 nRegJpeGFrameStartSw : 1;
            u16 nRegJpeGSoftRstz : 1;
            u16 nRegJpeGEncMode : 1;
            u16 nRegJpeGEncFormat : 1;
            u16 nRegJpeGFrameIdx : 4;
            u16 nRegJpeGQscale : 5;
            u16 nRegJpeGMreq : 1;
            u16 nRegJpeGDctOnlyEn : 1;
            u16 nRegJpeGMode : 1;
        } tReg00;
        u16 nReg00;
    } uReg00;
    union
    {
        struct
        {
            u16 nRegJpeGPicWidth : 14;
        } tReg01;
        u16 nReg01;
    } uReg01;
    union
    {
        struct
        {
            u16 nRegJpeGPicHeight : 14;
        } tReg02;
        u16 nReg02;
    } uReg02;
    union
    {
        struct
        {
            u16 nReg0003Dummy : 6;
            u16 nRegJpeGTbcMode : 1;
        } tReg03;
        u16 nReg03;
    } uReg03;
    union
    {
        struct
        {
            u16 nRegJpeGBufYAdr0Low : 16;
        } tReg06;
        u16 nReg06;
    } uReg06;
    union
    {
        struct
        {
            u16 nRegJpeGBufYAdr0High : 8;
        } tReg07;
        u16 nReg07;
    } uReg07;
    union
    {
        struct
        {
            u16 nRegJpeGBufYAdr1Low : 16;
        } tReg08;
        u16 nReg08;
    } uReg08;
    union
    {
        struct
        {
            u16 nRegJpeGBufYAdr1High : 8;
        } tReg09;
        u16 nReg09;
    } uReg09;
    union
    {
        struct
        {
            u16 nRegJpeGBufCAdr0Low : 16;
        } tReg0a;
        u16 nReg0a;
    } uReg0a;
    union
    {
        struct
        {
            u16 nRegJpeGBufCAdr0High : 8;
        } tReg0b;
        u16 nReg0b;
    } uReg0b;
    union
    {
        struct
        {
            u16 nRegJpeGBufCAdr1Low : 16;
        } tReg0c;
        u16 nReg0c;
    } uReg0c;
    union
    {
        struct
        {
            u16 nRegJpeGBufCAdr1High : 8;
        } tReg0d;
        u16 nReg0d;
    } uReg0d;
    union
    {
        struct
        {
            u16 nReg000fDummy : 8;
            u16 nRegJpeGFsvsWptr : 8;
        } tReg0f;
        u16 nReg0f;
    } uReg0f;
    union
    {
        struct
        {
            u16 nRegJpeGRowDownCnt : 8;
        } tReg10;
        u16 nReg10;
    } uReg10;
    union
    {
        struct
        {
            u16 nRegJpeGClkGateEn : 5;
            u16 nRegJpeGSramGateEn : 1;
            u16 nRegJpeGBspObufClkGateEn : 1;
            u16 nRegJpeGYuvldrBlkClkGateEn : 1;
            u16 nRegJpeGYuvldrCtrlClkGateEn : 1;
            u16 nRegJpeGDmaLastbufClkGateEn : 1;
            u16 nRegJpeGSharedMiuClkGateEn : 1;
        } tReg16;
        u16 nReg16;
    } uReg16;
    union
    {
        struct
        {
            u16 nReg1802Dummy : 2;
            u16 nRegJpeGJpeBuffermode : 1;
            u16 nRegJpeSAutoRstWaitCnt : 6;
            u16 nRegJpeGJpeFsvsMode : 2;
            u16 nReg1804Dummy : 4;
            u16 nRegJpeGViuSoftRstz : 1;
        } tReg18;
        u16 nReg18;
    } uReg18;
    union
    {
        struct
        {
            u16 nRegJpeGIrqMask : 9;
        } tReg1c;
        u16 nReg1c;
    } uReg1c;
    union
    {
        struct
        {
            u16 nRegJpeGIrqClr : 9;
            u16 nRegJpeGSwrstSafe : 1;
            u16 nRegJpeGLastDoneZ : 1;
        } tReg1d;
        u16 nReg1d;
    } uReg1d;
    union
    {
        struct
        {
            u16 nRegJpeGIrqCpu : 9;
        } tReg1e;
        u16 nReg1e;
    } uReg1e;
    union
    {
        struct
        {
            u16 nRegJpeGIrqIp : 9;
        } tReg1f;
        u16 nReg1f;
    } uReg1f;
    union
    {
        struct
        {
            u16 nRegJpeGIrqForce : 9;
        } tReg20;
        u16 nReg20;
    } uReg20;
    union
    {
        struct
        {
            u16 nRegJpeGSramSdEn : 3;
        } tReg21;
        u16 nReg21;
    } uReg21;
    union
    {
        struct
        {
            u16 nRegJpeGCmqIrqMask : 9;
        } tReg22;
        u16 nReg22;
    } uReg22;
    union
    {
        struct
        {
            u16 nRegJpeGCmqIrqClr : 9;
        } tReg23;
        u16 nReg23;
    } uReg23;
    union
    {
        struct
        {
            u16 nRegJpeGCmqIrqCpu : 9;
        } tReg24;
        u16 nReg24;
    } uReg24;
    union
    {
        struct
        {
            u16 nRegJpeGCmqIrqIp : 9;
        } tReg25;
        u16 nReg25;
    } uReg25;
    union
    {
        struct
        {
            u16 nRegJpeSQuanIdxLast : 6;
            u16 nRegJpeSQuanIdxSwlast : 1;
        } tReg2c;
        u16 nReg2c;
    } uReg2c;
    union
    {
        struct
        {
            u16 nRegJpeSTxipMbx : 10;
            u16 nRegJpeSTxipSngMb : 1;
            u16 nRegJpeSTxipSngSet : 1;
            u16 nRegJpeSTxipDbfFullHaltEn : 1;
        } tReg2d;
        u16 nReg2d;
    } uReg2d;
    union
    {
        struct
        {
            u16 nRegJpeSTxipMby : 10;
        } tReg2e;
        u16 nReg2e;
    } uReg2e;
    union
    {
        struct
        {
            u16 nRegMfeSTxipIrfshMbE1Dummy : 11;
            u16 nRegJpeSTxipTimeoutEn : 1;
            u16 nRegJpeSTxipWaitMode : 1;
        } tReg32;
        u16 nReg32;
    } uReg32;
    union
    {
        struct
        {
            u16 nRegJpeSTxipIdlecnt : 16;
        } tReg33;
        u16 nReg33;
    } uReg33;
    union
    {
        struct
        {
            u16 nRegJpeSTxipTimeout : 16;
        } tReg34;
        u16 nReg34;
    } uReg34;
    union
    {
        struct
        {
            u16 nRegJpeSEcdbMbx : 9;
        } tReg35;
        u16 nReg35;
    } uReg35;
    union
    {
        struct
        {
            u16 nRegJpeSEcdbMby : 9;
        } tReg36;
        u16 nReg36;
    } uReg36;
    union
    {
        struct
        {
            u16 nRegJpeSRstEn : 1;
            u16 nRegJpeSRstMcuCntLow : 15;
        } tReg37;
        u16 nReg37;
    } uReg37;
    union
    {
        struct
        {
            u16 nRegJpeSRstMcuCntHigh : 11;
            u16 nRegJpeSRstIrqEn : 1;
        } tReg38;
        u16 nReg38;
    } uReg38;
    union
    {
        struct
        {
            u16 nRegJpeSRstBytePtrLow : 16;
        } tReg39;
        u16 nReg39;
    } uReg39;
    union
    {
        struct
        {
            u16 nRegJpeSRstBytePtrHigh : 15;
        } tReg3a;
        u16 nReg3a;
    } uReg3a;
    union
    {
        struct
        {
            u16 nRegJpeSBspobufSetAdr : 1;
            u16 nRegJpeSBspFdcOffset : 5;
            u16 nRegJpeObuffullIrqAtFrameEnd : 1;
            u16 nRegJpeObufToggleObuf0Status : 1;
            u16 nRegJpeObufToggleObuf1Status : 1;
            u16 nRegJpeObufHwEn : 1;
            u16 nRegJpeObufUpdateAdr : 1;
            u16 nRegJpeObufAdrRchkSe1 : 2;
            u16 nRegJpeObufAdrRchkEn : 1;
        } tReg3b;
        u16 nReg3b;
    } uReg3b;
    union
    {
        struct
        {
            u16 nRegJpeSBspobufAdrLow : 16;
        } tReg3c;
        u16 nReg3c;
    } uReg3c;
    union
    {
        struct
        {
            u16 nRegJpeSBspobufAdrHigh : 13;
            u16 nRegJpeSBspobufDummyBit : 1;
            u16 nRegJpeSBspobufId : 2;
        } tReg3d;
        u16 nReg3d;
    } uReg3d;
    union
    {
        struct
        {
            u16 nRegJpeSBspspobufWriteIdAdr : 1;
        } tReg3e;
        u16 nReg3e;
    } uReg3e;
    union
    {
        struct
        {
            u16 nRegJpeSBspByteIdx : 2;
            u16 nRegJpeSObufIdx : 2;
            u16 nRegJpeSObufSwIdx : 2;
            u16 RegJpeSObufAdrStatus : 6;
        } tReg42;
        u16 nReg42;
    } uReg42;
    union
    {
        struct
        {
            u16 nRegJpeSBspobufWptrLow : 16;
        } tReg44;
        u16 nReg44;
    } uReg44;
    union
    {
        struct
        {
            u16 nRegJpeSBspobufWptrHigh : 13;
        } tReg45;
        u16 nReg45;
    } uReg45;
    union
    {
        struct
        {
            u16 nRegJpeSRstByteLow : 16;
        } tReg45;
        u16 nReg45;
    } uReg46;
    union
    {
        struct
        {
            u16 nRegJpeSRstByteHigh : 15;
        } tReg45;
        u16 nReg45;
    } uReg47;
    union
    {
        struct
        {
            u16 nReg0048Dummy : 12;
            u16 nRegJpeSTbcEn : 1;
        } tReg48;
        u16 nReg48;
    } uReg48;
    union
    {
        struct
        {
            u16 nRegJpeSTbcRw : 1;
            u16 nRegJpeSTbcDoneClr : 1;
            u16 nRegJpeSTbcDone : 1;
            u16 nReg0049Dummy : 5;
            u16 nRegJpeSTbcAdr : 8;
        } tReg49;
        u16 nReg49;
    } uReg49;
    union
    {
        struct
        {
            u16 nRegJpeSTbcWdata : 8;
        } tReg4a;
        u16 nReg4a;
    } uReg4a;
    union
    {
        struct
        {
            u16 nRegJpeSTbcRdata : 8;
        } tReg4b;
        u16 nReg4b;
    } uReg4b;
    union
    {
        struct
        {
            u16 nRegJpeSDmaMrBurstThd : 5;
            u16 nRegJpeSDmaMrTimeout : 3;
            u16 nRegJpeSDmaMwBurstThd : 5;
            u16 nRegJpeSDmaMwTimeout : 3;
        } tReg54;
        u16 nReg54;
    } uReg54;
    union
    {
        struct
        {
            u16 nRegJpeSDmaMrpriorityThd : 7;
            u16 nRegJpeSDmaMrpriorityType : 1;
            u16 nRegJpeSDmaMwpriorityThd : 7;
            u16 nRegJpeSDmaMwpriorityType : 1;
        } tReg55;
        u16 nReg55;
    } uReg55;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mrpriority_sw : 2;
            u16 reg5600_dummy : 1;
            u16 reg_jpe_s_dma_mr_nwait_mw : 1;
            u16 reg_jpe_s_dma_mwpriority_sw : 2;
            u16 reg5601_dummy : 1;
            u16 reg_jpe_s_dma_mw_nwait_mr : 1;
            u16 reg_jpe_s_dma_mr_pending : 4;
            u16 reg_jpe_s_dma_32b_ad_nswap : 1;
            u16 reg_jpe_s_dma_miu_wmode : 1;
        } tReg56;
        u16 nReg56;
    } uReg56;
    union
    {
        struct
        {
            u16 nRegJpeSDmaMrlastThd : 5;
            u16 nRegJpeSDmaMwlastThd : 5;
            u16 nReg0057Dummy : 2;
            u16 nRegJpeSDmaBurstSplit : 4;
        } tReg57;
        u16 nReg57;
    } uReg57;
    union
    {
        struct
        {
            u16 nRegJpeSDmaUbound0Low : 16;
        } tReg58;
        u16 nReg58;
    } uReg58;
    union
    {
        struct
        {
            u16 nRegJpeSDmaUbound0High : 11;
        } tReg59;
        u16 nReg59;
    } uReg59;
    union
    {
        struct
        {
            u16 nRegJpeSDmaLbound0Low : 16;
        } tReg5a;
        u16 nReg5a;
    } uReg5a;
    union
    {
        struct
        {
            u16 nRegJpeSDmaLbound0High : 11;
            u16 nReg5bDummy : 3;
            u16 nRegJpeSDmaMiuOff : 1;
            u16 nRegJpeSDmaMiuBoundErr : 1;
        } tReg5b;
        u16 nReg5b;
    } uReg5b;
    union
    {
        struct
        {
            u16 nRegJpeSDmaMrRdffPriorThd : 4;
            u16 nRegJpeSDmaMrRdffPriorMask : 4;
            u16 nRegJpeSDmaMlastStallOld : 1;
            u16 nRegJpeSDmaRsv5c : 7;
        } tReg5c;
        u16 nReg5c;
    } uReg5c;
    union
    {
        struct
        {
            u16 nRegJpeSDmaMreqAlwaysActive : 1;
            u16 nRegJpeSDmaMreqModeSel : 1;
            u16 nRegJpeSDmaMiuBoundEn : 4;
        } tReg5d;
        u16 nReg5d;
    } uReg5d;
    union
    {
        struct
        {
            u16 nRegGJpeYPitch : 8;
            u16 nRegGJpeCPitch : 8;
        } tReg5e;
        u16 nReg5e;
    } uReg5e;
    union
    {
        struct
        {
            u16 nRegSJpeYuvldrRlastThd : 4;
            u16 nRegSJpeYuvldrMrprioritySw : 2;
            u16 nRegSJpeYuvldrMrpriorityThd : 7;
            u16 nRegSJpeYuvldrMrpriorityType : 1;
            u16 nRegSJpeYuvldrImiEn : 1;
            u16 nRegSJpeYuvldrCWwap : 1;
        } tReg5f;
        u16 nReg5f;
    } uReg5f;
    union
    {
        struct
        {
            u16 nRegJpeSBspobufWlastThd : 4;
            u16 nRegJpeSBspobufMwpriorityWw : 2;
            u16 nRegJpeSBspobufMwpriorityThd : 7;
            u16 nRegJpeSBspobufMwpriorityType : 1;
        } tReg60;
        u16 nReg60;
    } uReg60;
    union
    {
        struct
        {
            u16 nRegJpeSYuvldrImiBound : 11;
            u16 nRegJpeSYuvldrRowEn : 1;
            u16 nRegJpeSYuvldrTileEn : 1;
            u16 nRegJpeSYuvldrTileMode : 1;
            u16 nRegJpeSYuvldrHskSel : 2;
        } tReg61;
        u16 nReg61;
    } uReg61;
    union
    {
        struct
        {
            u16 nRegJpeGYPitchMsb : 2;
            u16 nReg0062Dummy : 6;
            u16 nRegJpeGCPitchMsb : 2;
        } tReg62;
        u16 nReg62;
    } uReg62;
    union
    {
        struct
        {
            u16 nRegJpeTlb : 1;
        } tReg64;
        u16 nReg64;
    } uReg64;
    union
    {
        struct
        {
            u16 nRegAutoMod : 1;
            u16 nRegAutoFstMod : 1;
            u16 nRegAuto1stFstMod : 1;
            u16 nRegDbBufMod : 1;
            u16 nRegRingBufMod : 1;
            u16 nRegImiEmiSw : 1;
            u16 nRegDbBufStop : 1;
            u16 nReg6500Dummy : 1;
            u16 nRegAutoRstCnt : 6;
        } tReg65;
        u16 nReg65;
    } uReg65;
    union
    {
        struct
        {
            u16 nRegAutoDbFdoneIdx : 1;
        } tReg6a;
        u16 nReg6a;
    } uReg6a;
    union
    {
        struct
        {
            u16 nRegAutoAddr0Low : 16;
        } tReg6b;
        u16 nReg6b;
    } uReg6b;
    union
    {
        struct
        {
            u16 nRegAutoAddr0High : 14;
            u16 nRegAutoAddr0ByteIdx : 2;
        } tReg6c;
        u16 nReg6c;
    } uReg6c;
    union
    {
        struct
        {
            u16 nRegAutoAddr1Low : 16;
        } tReg6d;
        u16 nReg6d;
    } uReg6d;
    union
    {
        struct
        {
            u16 nRegAutoAddr1High : 14;
            u16 nRegAutoAddr1ByteIdx : 2;
        } tReg6e;
        u16 nReg6e;
    } uReg6e;
    union
    {
        struct
        {
            u16 nRegJpeGPatGenInit : 16;
        } tReg6f;
        u16 nReg6f;
    } uReg6f;
    union
    {
        struct
        {
            u16 nRegJpeGDebugMode : 6;
            u16 nRegJpeGDebugTrigCycle : 10;
        } tReg70;
        u16 nReg70;
    } uReg70;
    union
    {
        struct
        {
            u16 nRegJpeGDebugTrigMbx : 11;
        } tReg71;
        u16 nReg71;
    } uReg71;
    union
    {
        struct
        {
            u16 nRegJpeGDebugTrigMby : 11;
        } tReg72;
        u16 nReg72;
    } uReg72;
    union
    {
        struct
        {
            u16 nRegJpeGDebugTrig : 1;
            u16 nRegJpeGDebugTrigMode : 2;
            u16 nRegJpeGDebugEn : 1;
            u16 nRegJpeGCrcMode : 4;
            u16 nRegJpeGDebugTcycleChkEn : 1;
            u16 nRegJpeGDebugTcycleChkSel : 1;
            u16 nRegJpeGRowDownIrqEn : 1;
            u16 nRegJpeGVsIrqEn : 1;
        } tReg73;
        u16 nReg73;
    } uReg73;
    union
    {
        struct
        {
            u16 nRegJpeGDebugState0 : 16;
        } tReg74;
        u16 nReg74;
    } uReg74;
    union
    {
        struct
        {
            u16 nRegJpeGSwBufferMode : 1;
            u16 nRegJpeGSwRowDone : 1;
            u16 nRegJpeGSwVsync : 1;
            u16 nRegJpeGPatGenEn : 1;
        } tReg75;
        u16 nReg75;
    } uReg75;
    union
    {
        struct
        {
            u16 nRegJpeGCrcResult0 : 16;
        } tReg76;
        u16 nReg76;
    } uReg76;
    union
    {
        struct
        {
            u16 nRegJpeGCrcResult1 : 16;
        } tReg77;
        u16 nReg77;
    } uReg77;
    union
    {
        struct
        {
            u16 nRegJpeGCrcResult2 : 16;
        } tReg78;
        u16 nReg78;
    } uReg78;
    union
    {
        struct
        {
            u16 nRegJpeGCrcResult3 : 16;
        } tReg79;
        u16 nReg79;
    } uReg79;
    union
    {
        struct
        {
            u16 nRegJpeGBistFail0 : 16;
        } tReg7a;
        u16 nReg7a;
    } uReg7a;
    union
    {
        struct
        {
            u16 nRegJpeGDebugOutLow : 16;
        } tReg7b;
        u16 nReg7b;
    } uReg7b;
    union
    {
        struct
        {
            u16 nRegJpeGDebugOutHigh : 5;
            u16 nRegJpeMiuSel : 2;
        } tReg7c;
        u16 nReg7c;
    } uReg7c;
    union
    {
        struct
        {
            u16 nRegJpeRsv0_block : 16;
        } tReg7d;
        u16 nReg7d;
    } uReg7d;
    union
    {
        struct
        {
            u16 nRegJpeFrmCycCntHigh : 16;
        } tReg7e;
        u16 nReg7e;
    } uReg7e;
    union
    {
        struct
        {
            u16 nRegJpeRsv2 : 16;
        } tReg7f;
        u16 nReg7f;
    } uReg7f;
    union
    {
        struct
        {
            u16 regClk_jpe_clock_setting : 2;
            u16 regClk_clock_source : 3;
        };
        u16 regClk;
    };
} JpeReg_t;

typedef enum
{
    JPE_HAL_IRQ_FRAME_DONE = 1,
    JPE_HAL_IRQ_BSPOBUF0_FULL = 2,
    JPE_HAL_IRQ_IMGBUF_FULL = 4,
    JPE_HAL_IRQ_BSPOBUF1_FULL = 8,
    JPE_HAL_IRQ_FS_FAIL = 32,
    JPE_HAL_IRQ_LESS_ROW_DONE = 128,
    JPE_HAL_IRQ_IMI_OVERFLOW = 256,
    JPE_HAL_IRQ_TXIP_TIMEOUT = 268435456,
    JPE_HAL_IRQ_VS = 536870912,
    JPE_HAL_IRQ_NET_TRIGGER = 1073741824,
    JPE_HAL_IRQ_VIU_ROW_DONE = 0x80000000,
    JPE_HAL_IRQ_ALL = 0xf00001af,
} JpeHalIrqEvent_e;

struct JpeRegIndex_t
{
    int i_id;
    void *base;
    int size;
};

typedef struct JpeRegIndex_t JpeRegIndex_t;

struct JpeIosCB_t
{
    void (*release)(void *);
    JPE_IOC_RET_STATUS_e (*setBank)(void *, JpeRegIndex_t *);
    JPE_IOC_RET_STATUS_e (*encFire)(void *, void *, JpeJob_t *);
    JPE_IOC_RET_STATUS_e (*isrFunc)(void *, int);
    JPE_IOC_RET_STATUS_e (*irqMask)(void *, int);
    JPE_IOC_RET_STATUS_e (*addOutBuff)(void *, u32, u32);
    JPE_IOC_RET_STATUS_e (*encCancel)(void *);
};

typedef struct JpeIosCB_t JpeIosCB_t;

typedef enum
{
    JPE_IMI_EMI_NORMAL_MODE = 0,
    JPE_IMI_EMI_DOUBLE_BUF_MODE = 1,
    JPE_IMI_EMI_RING_BUF_MODE = 2,
    JPE_IMI_EMI_ONEFRAME_MODE = 3,
} JpeIMIEMIEncodeMode_e;

typedef enum
{
    JPE_OUTPUTMOD_BUF_0 = 0,
    JPE_OUTPUTMOD_BUF_1 = 1,
    JPE_OUTPUTMOD_IMI_EMI_BUF_0 = 2,
    JPE_OUTPUTMOD_IMI_EMI_BUF_1 = 3,
} JpeOBufOdr_e;

struct JpeIos_t
{
    JpeIosCB_t mios;
    u32 nBaseAddr;
    u16 YQTable[64];
    u16 CQTable[64];
    JpeReg_t tJpeReg;
    JpeInBufCfg_t tJpeHalInBufCfg;
    JpeOutBufCfg_t tJpeHalOutBufCfg;
    codec_status_e eJpeDevStatus;
    JpeIMIEMIEncodeMode_e eJpeIMIEMIEncMode;
    JpeOBufOdr_e eJpeOutBufOdr;
    u32 nEncodeSize;
    u32 nTotalEncodeSize;
    u32 nHeaderLen;
    spinlock_t tIrqLock;
    bool bRunning; /* from the start of a picture until it is done or stopped */
};

typedef struct JpeIos_t JpeIos_t;

JpeIosCB_t *JpeIosAcquire(char *tags);

#endif
