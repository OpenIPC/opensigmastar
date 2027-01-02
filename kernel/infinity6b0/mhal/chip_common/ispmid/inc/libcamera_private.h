#ifndef _MHAL_CHIP_COMMON_ISPMID_INC_LIBCAMERA_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISPMID_INC_LIBCAMERA_PRIVATE_H_

#include "../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../common/hal_isp_cmdq_if.h"
#include "../../isp/common/drv_ms_isp_general.h"
#include "../../isp/drv/pub/drv_isp.h"
#include "../../isp/hal/infinity6b0/pub/hal_isp.h"
#include "../../isp/hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../mload/drv/pub/mdrv_mload.h"
#include "../../sensorif/drv/pub/drv_sensor_if.h"
#include "../pub/libcamera.h"
#include "cam_os_wrapper.h"
#include "isp_utility.h"

typedef struct
{
    unsigned int nISP3AFramePeriodTotal;
    unsigned int nISP3AFrameCountDoAe;
    unsigned int nISP3AFrameCountDoAwb;
    unsigned int nIsp3AFrameCountDoAwbPerFrames;
    unsigned int nISP3AFrameCountDoIq;
    unsigned int nISP3AFrameCountSetShutter;
    unsigned int nISP3AFrameCountSetGain;
    unsigned int nISP3AFrameCountShadowFrameStart;
    unsigned int nISP3AFrameCountShadowFrameEnd;
    unsigned int uShutterFrmCntDiff;
    unsigned int uGainFrmCntDiff;
    unsigned int uIspGainFrmCntDiff;
    unsigned int uApplyIQFrmCntDiff;
} ISP_3A_FrameCountInfo_t;

typedef struct
{
    unsigned int nWidth;
    unsigned int nHeight;
    unsigned int nPitch;
    unsigned int nVirt;
    unsigned int nPhysAddr;
    unsigned int nMiuAddr;
    unsigned int nBufSize;
} FrameBufferInfo_t;

typedef struct
{
    IqCfgHandle hIq;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    IqOutput_t tIqOutput;
    IQDEBUG_t tIqDbg;
    unsigned int : 32;
    unsigned int : 32;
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
    unsigned int nTimeCur;
    unsigned int nTimeDiffCur;
    unsigned int nTimeDiffMin;
    unsigned int nTimeDiffMax;
    unsigned int nTimeDiffCount;
    unsigned int nTimeDiffAvg;
} CameraTimeInfo_t;

typedef struct
{
    unsigned int nCount;
    unsigned int nContextSwitch;
    unsigned int nFrameDoneFenceID;
    unsigned int nAwbR;
    unsigned int nAwbGR;
    unsigned int nAwbGB;
    unsigned int nAwbB;
    unsigned int VpeCmdQFenceID;
    unsigned int nLastFrameIndex;
    unsigned int Shutter[6];
    unsigned int SensorGain[6];
    unsigned int ColorTmp[6];
} IspMidChDbgInfo_t;

typedef struct
{
    unsigned int nCtrlFlag;
    long long unsigned int nFrameCount;
    CameraMode_e eRunningMode;
    AeInfo_t tAe;
    AwbInfo_t tAwb;
    unsigned int : 32;
    unsigned int : 32;
    IqInfo_t tIq[3];
    ISP_DBGBUF_HANDLE sIspCfgDbgHnd;
    unsigned int nFlagCus3A;
    unsigned char bForceIqUpdate;
    ISP_3A_FrameCountInfo_t tIsp_3A_FrameCnt;
    SensorPlaneInfo_t tSrInfo;
    unsigned int nSensorID;
    unsigned char bChEnabled;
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
    unsigned int n3DnrLevel;
    MLOAD_HANDLE hMload;
    int nMloadBufID;
    IspMIdWorkQueue_t tIspMidWorkQ;
    unsigned int nIspImageStoreCounter;
    unsigned int nCapHdrPipeBufMiuAddr;
    unsigned int nIspImageStoreRdmaCounter;
    IspMidChDbgInfo_t tDbgInfo;
    unsigned char bNextFrameEnable;
    unsigned int nSensorLastFrame;
    IQNoiseEst_t IqNE0;
    IQWDRDefog_t Defog;
    IQHDREst_t IqHDR;
    unsigned int ntIq_active_index;
    unsigned int ntIqPerFrame_active_index;
    HalIspRegShadowPerFrame_t tIqShdPerFrame[9];
    ISP_AWB_SOURCE_SELECT eAwbSrcSel;
    int nApplyIQFsResult;
    int nApplyIQFeResult;
    int nMloadFireResult;
    unsigned int u32ApplyIQFsCnt;
    unsigned int u32ApplyIQFsLostCnt;
    unsigned int u32ApplyIQFeCnt;
    unsigned int u32ApplyIQFeLostCnt;
    unsigned int u32MloadProcCnt;
    unsigned int u32MloadLostCnt;
} IspMidChData_t;

typedef struct
{
    unsigned int nCurSerialCh;
    CamOsMutex_t tGlobalLock;
    FrameBufferInfo_t tP1Buf;
    CameraMemAlloctor_t tMemAlloc;
    struct MHAL_CMDQ_CmdqInterface_s *pCurMhalCmdQ;
    struct MHAL_CMDQ_CmdqInterface_s *pLocalMhalCmdQ;
    IspCmdqIf_t tIspCmdQ;
    unsigned int nCmdQBufMode;
    unsigned int u32CmdQBufMaxWrSize;
    unsigned int u32CmdQWriteBufIndex;
    IspMidChData_t *pChData[4];
    unsigned int nFlagCus3A[4];
    unsigned int nCtrlFlag[4];
    FrameBufferInfo_t tCmdQBufPoolInfo;
    BufPoolHandle hCmdQBufPoolHandler;
    unsigned int u32CmdQBufPoolMaxSize;
    unsigned int u32CmdQBufWritePtr;
    BufHandle hRefCmdQBufHandler[2];
    unsigned char bCmdQBufdirty[2];
    unsigned int u32RefCmdQWriteBufIndex[2];
} IspMidHandle_t;

typedef struct
{
    unsigned int FNx10;
    unsigned int Shutter;
    unsigned int SensorGain;
    unsigned int IspGain;
    unsigned int ShutterHDR;
    unsigned int SensorGainHDR;
    unsigned int IspGainHDR;
    unsigned int HDRExpRatio;
    unsigned int MaxLongShutter;
    unsigned int MinLongShutter;
    unsigned int MaxShortShutter;
    unsigned int MinShortShutter;
    unsigned int MaxLongSensorGain;
    unsigned int MinLongSensorGain;
    unsigned int MaxShortSensorGain;
    unsigned int MinShortSensorGain;
    unsigned char HDRMode;
} ISP_AE_HDR_Linear_Conversion_Input_t;

typedef struct
{
    unsigned int FNx10;
    unsigned int Shutter;
    unsigned int SensorGain;
    unsigned int IspGain;
    unsigned int ShutterHDR;
    unsigned int SensorGainHDR;
    unsigned int IspGainHDR;
} ISP_AE_HDR_Linear_Conversion_Output_t;

typedef struct
{
    unsigned int u32ChipId;
    unsigned int u32ChipRevision;
    CamOsDramInfo_t tDramInfo;
    short unsigned int u16ResolutionId;
} ChipInfo_t;

#endif
