#ifndef _CHIP_COMMON_ISPMID_INC_LIBCAMERA_PRIVATE_H_
#define _CHIP_COMMON_ISPMID_INC_LIBCAMERA_PRIVATE_H_

#include "../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../common/hal_isp_cmdq_if.h"
#include "../../common/mhal_common.h"
#include "../../isp/common/drv_ms_isp_general.h"
#include "../../isp/drv/pub/drv_isp.h"
#include "../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../mload/drv/pub/mdrv_mload.h"
#include "../../sensorif/drv/pub/drv_sensor_if.h"
#include "../pub/libcamera.h"
#include "cam_os_wrapper.h"
#include "isp_utility.h"

typedef struct
{
    u32 nISP3AFramePeriodTotal;
    u32 nISP3AFrameCountDoAe;
    u32 nISP3AFrameCountDoAwb;
    u32 nIsp3AFrameCountDoAwbPerFrames;
    u32 nISP3AFrameCountDoIq;
    u32 nISP3AFrameCountSetShutter;
    u32 nISP3AFrameCountSetGain;
    u32 nISP3AFrameCountShadowFrameStart;
    u32 nISP3AFrameCountShadowFrameEnd;
    u32 uShutterFrmCntDiff;
    u32 uGainFrmCntDiff;
    u32 uIspGainFrmCntDiff;
    u32 uApplyIQFrmCntDiff;
} ISP_3A_FrameCountInfo_t;

typedef struct
{
    u32 nWidth;
    u32 nHeight;
    u32 nPitch;
    u32 nVirt;
    u32 nPhysAddr;
    u32 nMiuAddr;
    u32 nBufSize;
} FrameBufferInfo_t;

typedef struct
{
    IqCfgHandle hIq;
    IqOutput_t tIqOutput;
    IQDEBUG_t tIqDbg;
} IqInfo_t;

typedef struct
{
    AeHandle hAe;
    AeInitParam_t tAeInitParam;
    AeOutput_t tAeOutput;
    AEDEBUG_t tAeDbg;
} AeInfo_t;

typedef struct
{
    AwbHandle hAwb;
    AwbOutput_t tAwbOutput;
    AWBDEBUG_t tAwbDbg;
} AwbInfo_t;

typedef struct
{
    AfHandle hAf;
    AfOutput_t tAfOutput;
    AFDEBUG_t tAfDbg;
} AfInfo_t;

typedef struct
{
    u32 nTimeCur;
    u32 nTimeDiffCur;
    u32 nTimeDiffMin;
    u32 nTimeDiffMax;
    u32 nTimeDiffCount;
    u32 nTimeDiffAvg;
} CameraTimeInfo_t;

typedef struct
{
    u16 u16RegMask;
    u16 u16RegValue;
    u32 u32RegAddr;
} IspCmdqIdxDirectTable_t;

typedef struct
{
    u32 nCount;
    u32 nContextSwitch;
    u64 nContextExecID;
    u32 nAwbR;
    u32 nAwbGR;
    u32 nAwbGB;
    u32 nAwbB;
    u32 VpeCmdQFenceID;
    u32 nLastFrameIndex;
    u32 Shutter[6];
    u32 SensorGain[6];
    u32 ColorTmp[6];
    u32 nStatistBufGetCnt;
    u32 nStatistBufPutCnt;
} IspMidChDbgInfo_t;

typedef struct
{
    u32 nDevId;
    u32 nCtrlFlag;
    u64 nFrameCount;
    CameraMode_e eRunningMode;
    u64 nCurSensorFID;
    u64 nLast3ASensorFID;
    AeInfo_t tAe;
    AwbInfo_t tAwb;
    AfInfo_t tAf;
    IqInfo_t tIq[3];
    ISP_DBGBUF_HANDLE sIspCfgDbgHnd;
    u32 nFlagCus3A;
    u8 bForceIqUpdate;
    ISP_3A_FrameCountInfo_t tIsp_3A_FrameCnt;
    SensorPlaneInfo_t tSrInfo;
    u32 nSensorID;
    u32 nIspChWdmaID;
    u8 bChEnabled;
    IspInOutAttr_t tIspAttr;
    FrameBufferInfo_t tHwStatisticsBufPoolInfo;
    BufPoolHandle hHwStatisticsBufPoolHandler;
    BufHandle hRefStatisticsBufHandler;
    IspAllStats_t tRefStatisticsBuf;
    IspDNRAttr_t stDnrAttr;
    IspROTAttr_t stRotAttr;
    IspMotionAttr_t stMotionAttr;
    FrameBufferInfo_t t3dnr_hist_buf[1];
    FrameBufferInfo_t t3dnr_ref_buf[1];
    FrameBufferInfo_t t3dnr_motion_buf[1];
    FrameBufferInfo_t tIspWdrBuf;
    u32 n3DnrLevel;
    MLOAD_HANDLE hMload;
    int nMloadBufID;
    IspMIdWorkQueue_t tIspMidWorkQ;
    u32 nIspImageStoreCounter;
    u32 nCapHdrPipeBufMiuAddr;
    u32 nIspImageStoreRdmaCounter;
    IspMidChDbgInfo_t tDbgInfo;
    u8 bNextFrameEnable;
    u32 nSensorLastFrame;
    u8 bIspHistoNextFrameEnable;
    u64 u64CurVifFrameCnt;
    u64 u64CtxProcFrameID;
    u64 u64FDProcFrameID;
    u32 u32PreFrameCnt;
    u32 u32CurFrameCnt;
    u32 u32PreTime;
    u32 u32CurTime;
    u32 u32TimeDiff;
    u32 fps;
    u32 u32FrameEndTime;
    u32 u32SwProcTime;
    u32 u32HwProcTime;
    u32 u32RdmaFenceId;
    IQNoiseEst_t IqNE0;
    IQWDRDefog_t Defog;
    IQHDREst_t IqHDR;
    u32 ntIq_active_index;
    u32 ntIqPerFrame_active_index;
    HalIspRegShadowPerFrame_t tIqShdPerFrame[9];
    ISP_AWB_SOURCE_SELECT eAwbSrcSel;
    ISP_HISTO_SOURCE_SELECT eHistoSrcSel;
    u8 bReqExtDmaFrmToolEn;
    u32 u32ExtDmaCapBufMiuAddr;
    int nApplyIQFsResult;
    int nApplyIQFeResult;
    int nMloadFireResult;
    u32 u32ApplyIQFsCnt;
    u32 u32ApplyIQFsLostCnt;
    u32 u32ApplyIQFeCnt;
    u32 u32ApplyIQFeLostCnt;
    u32 u32MloadProcCnt;
    u32 u32MloadLostCnt;
    int nApplyDGainResult;
    u32 nEnIspHdrIMI;
    u32 uIspCmdqIndexModeEn;
    u32 *ptIspCmdqIdxBankRegTable;
    u32 uIspCmdqIdxDirectTableIndex;
    u32 uIspCmdqIdxDirectTableSize;
    IspCmdqIdxDirectTable_t *ptIspCmdqIdxDirectTable;
    void *pIspCmdqIdxTableVirtPtr;
    void *pIspCmdqIdxTablePhysPtr;
    void *pIspCmdqIdxTableMiuPtr;
    u8 bIspCmdqIdxTableIsMI;
    u32 uIspCmdqIdxDirectFrameCounter;
    u32 nSync3AGroupId;
    u32 nSync3AType;
    u32 nAeStatsPostProc;
    u32 nAwbStatsPostProc;
    u8 bMotionOff;
    u8 nHdrAwbSrcSel;
    u8 nHdrHistoSrcSel;
    void *pHdrAwbStats[2];
    u32 nDebandBackupFps;
    void *pHdrHistoStats[2];
    u32 nOpenSeq;
} IspMidChData_t;

typedef struct
{
    u32 nCurSerialCh;
    CamOsMutex_t tGlobalLock;
    FrameBufferInfo_t tP1Buf;
    CameraMemAlloctor_t tMemAlloc;
    struct MHAL_CMDQ_CmdqInterface_s *pCurMhalCmdQ;
    struct MHAL_CMDQ_CmdqInterface_s *pLocalMhalCmdQ;
    IspCmdqIf_t tIspCmdQ;
    u32 nCmdQBufMode;
    u32 u32CmdQBufMaxWrSize;
    u32 u32CmdQWriteBufIndex;
    RingBufHandle hProcFrameQueue;
    IspMidThreadWqPool_t tSensorWorkQ;
    u32 nRdmaFenceID;
    u32 nFDLastRdmaFenceID;
    u32 nFrameDoneProcFrameModeCounter;
    IspMidChData_t *pChData[32];
    u32 nFlagCus3A[32];
    u32 nCtrlFlag[32];
    FrameBufferInfo_t tCmdQBufPoolInfo;
    BufPoolHandle hCmdQBufPoolHandler;
    u32 u32CmdQBufPoolMaxSize;
    u32 u32CmdQBufWritePtr;
    BufHandle hRefCmdQBufHandler[2];
    MS_BOOL bCmdQBufdirty[2];
    u32 u32RefCmdQWriteBufIndex[2];
    int nIspApplySimpleBayerMechanism;
    ISRCB_Handle hIsrCB_SnrFrameDone_Hnd[32];
    struct MHAL_CMDQ_CmdqInterface_s *pIspIndexModeMhalCmdQ;
    MS_S32 nIspIndexModeMhalCmdqAvailableID;
} IspMidHandle_t;

typedef struct
{
    u32 nCh;
    u64 nFenceID;
    u64 nFrameID;
    void *pMload;
    BufHandle hStatisBuf;
    IspAllStats_t tStatsBufInfo;
    int nMloadBufID;
    int bUpdateIQ;
    u32 nOpenSeq;
    u8 nAwbSrcSel;
    u8 nHistoSrcSel;
} ProcFrameInfo_t;

typedef struct
{
    u32 FNx10;
    u32 Shutter;
    u32 SensorGain;
    u32 IspGain;
    u32 ShutterHDR;
    u32 SensorGainHDR;
    u32 IspGainHDR;
    u32 HDRExpRatio;
    u32 MaxLongShutter;
    u32 MinLongShutter;
    u32 MaxShortShutter;
    u32 MinShortShutter;
    u32 MaxLongSensorGain;
    u32 MinLongSensorGain;
    u32 MaxShortSensorGain;
    u32 MinShortSensorGain;
    u8 HDRMode;
} ISP_AE_HDR_Linear_Conversion_Input_t;

typedef struct
{
    u32 FNx10;
    u32 Shutter;
    u32 SensorGain;
    u32 IspGain;
    u32 ShutterHDR;
    u32 SensorGainHDR;
    u32 IspGainHDR;
} ISP_AE_HDR_Linear_Conversion_Output_t;

typedef struct
{
    u32 u32ChipId;
    u32 u32ChipRevision;
    CamOsDramInfo_t tDramInfo;
    u16 u16ResolutionId;
} ChipInfo_t;

extern IspMidHandle_t g_tIspMidHandler;
extern unsigned int g_nIspSkipFuncFlag;

#endif
