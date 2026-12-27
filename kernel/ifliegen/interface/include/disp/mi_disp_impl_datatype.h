#ifndef _MI_DISP_IMPL_DATATYPE_H_
#define _MI_DISP_IMPL_DATATYPE_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_DISP_Csc_s MI_DISP_Csc_t;
typedef struct MI_DISP_GammaParam_s MI_DISP_GammaParam_t;
typedef struct MI_DISP_IMPL_CapabilityConfig_s MI_DISP_IMPL_CapabilityConfig_t;
typedef struct MI_DISP_IMPL_DispCheckBuffInfo_s MI_DISP_IMPL_CheckBuffInfo_t;
typedef struct MI_DISP_IMPL_DevCapability_s MI_DISP_IMPL_DevCapability_t;
typedef struct MI_DISP_IMPL_DevIrqInfo_s MI_DISP_IMPL_DevIrqInfo_t;
typedef struct MI_DISP_IMPL_DevPassRes_s MI_DISP_IMPL_DevPassRes_t;
typedef struct MI_DISP_IMPL_DevRes_s MI_DISP_IMPL_DevRes_t;
typedef struct MI_DISP_IMPL_FuncInfo_s MI_DISP_IMPL_FuncInfo_t;
typedef struct MI_DISP_IMPL_InputChnRes_s MI_DISP_IMPL_InputChnRes_t;
typedef struct MI_DISP_IMPL_InterfaceCapability_s MI_DISP_IMPL_InterfaceCapability_t;
typedef struct MI_DISP_IMPL_LayerCapability_s MI_DISP_IMPL_LayerCapability_t;
typedef struct MI_DISP_IMPL_LayerRes_s MI_DISP_IMPL_LayerRes_t;
typedef struct MI_DISP_IMPL_ModRes_s MI_DISP_IMPL_ModRes_t;
typedef struct MI_DISP_IMPL_PerfStatInfo_s MI_DISP_IMPL_PerfStatInfo_t;
typedef struct MI_DISP_IMPL_PortCapability_s MI_DISP_IMPL_PortCapability_t;
typedef struct MI_DISP_IMPL_SramInfo_s MI_DISP_IMPL_SramInfo_t;
typedef struct MI_DISP_IMPL_StrInfo_s MI_DISP_IMPL_StrInfo_t;
typedef struct MI_DISP_IMPL_WbcCapabiliyt_s MI_DISP_IMPL_WbcCapabiliyt_t;
typedef struct MI_DISP_IMPL_WbcRes_s MI_DISP_IMPL_WbcRes_t;
typedef struct MI_DISP_InputPortAttr_s MI_DISP_InputPortAttr_t;
typedef struct MI_DISP_PubAttr_s MI_DISP_PubAttr_t;
typedef struct MI_DISP_RotateConfig_s MI_DISP_RotateConfig_t;
typedef struct MI_DISP_SyncInfo_s MI_DISP_SyncInfo_t;
typedef struct MI_DISP_VidWin_Rect_s MI_DISP_VidWinRect_t;
typedef struct MI_DISP_VideoLayerAttr_s MI_DISP_VideoLayerAttr_t;
typedef struct MI_DISP_WBC_Attr_s MI_DISP_WBC_Attr_t;
typedef struct MI_DISP_WBC_Source_s MI_DISP_WBC_Source_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;
typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

struct MI_DISP_IMPL_DispCheckBuffInfo_s
{
    MI_U32 u32InportRecvBufCnt;
    MI_U32 u32RecvBufWidth;
    MI_U32 u32RecvBufHeight;
    MI_U32 u32ContentWidth;
    MI_U32 u32ContentHeight;
    MI_U32 u32RecvBufStride;
    MI_SYS_PixelFormat_e ePixFormat;
    MI_SYS_CompressMode_e eCompressMode;
};

typedef struct MI_DISP_IMPL_DispCheckBuffInfo_s MI_DISP_IMPL_CheckBuffInfo_t;

typedef enum
{
    E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_DISABLE = 0,
    E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_ENABLE = 1,
    E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_HIDE = 2,
    E_MI_DISP_IMPL_FUNC_TYPE_INPUTPORT_SHOW = 3,
    E_MI_DISP_IMPL_FUNC_TYPE_MAX = 4,
} MI_DISP_IMPL_FuncType_e;

struct MI_DISP_IMPL_FuncInfo_s
{
    MI_U32 u32LayerId;
    MI_U8 u8PortId;
    void *pstChnRes;
    MI_U8 *pu8Param;
    struct CamOsListHead_t stFuncInfoNode;
};

typedef struct MI_DISP_IMPL_FuncInfo_s MI_DISP_IMPL_FuncInfo_t;

typedef enum
{
    E_MI_DISP_IMPL_CHNSTATUS_ENABLE = 268435456,
    E_MI_DISP_IMPL_CHNSTATUS_STOP = 1,
    E_MI_DISP_IMPL_CHNSTATUS_STEP = 2,
    E_MI_DISP_IMPL_CHNSTATUS_CROP = 4,
    E_MI_DISP_IMPL_CHNSTATUS_ATTRSET = 8,
    E_MI_DISP_IMPL_CHNSTATUS_HIDE = 16,
    E_MI_DISP_IMPL_CHNSTATUS_SUSPEND = 32,
    E_MI_DISP_IMPL_CHNSTATUS_PAUSE = 64,
    E_MI_DISP_IMPL_CHNSTATUS_BATCHDEF = 128,
} MI_DISP_IMPL_ChnStatus_e;

struct MI_DISP_IMPL_PerfStatInfo_s
{
    MI_U64 u64StatDurationSec;
    MI_U64 u64TimeStampLast;
    MI_U32 u32IntervalUs;
    MI_U32 au32MaxIntervalUs[2];
    MI_U32 au32MinIntervalUs[2];
    MI_U64 u64Cnt;
    MI_U64 u64CntLast;
    MI_U64 u64CntDiff;
    MI_U64 u64CntJiffiesLast;
    MI_U64 u64CntJiffiesDiff;
};

typedef struct MI_DISP_IMPL_PerfStatInfo_s MI_DISP_IMPL_PerfStatInfo_t;

struct MI_DISP_IMPL_LayerRes_s
{
    MI_U32 u32LayerId;
    MI_U32 u32BindDispId;
    MI_S32 s32BindCnt;
    MI_U32 u32LayerType;
    MI_BOOL bCreate;
    MI_S32 s32EnableCnt;
    MI_U32 u32Toleration;
    struct CamOsListHead_t stLayerNode;
    struct CamOsListHead_t stLayerChnRefer;
    MI_DISP_VideoLayerAttr_t stVideoLayerAttr;
    MI_DISP_RotateConfig_t stRotateConfig;
    void *pVideoLayerObj;
    struct MI_DISP_IMPL_DevRes_s *pstDevRes;
    CamOsTsem_t stLayerResSem;
    MI_S32 s32BatchProcBeginCnt;
    struct CamOsListHead_t astFuncInfoHead[4];
    long unsigned int *pBatchBitMap;
};

typedef struct MI_DISP_IMPL_LayerRes_s MI_DISP_IMPL_LayerRes_t;

struct MI_DISP_IMPL_InputChnRes_s
{
    void *pInputPortObj;
    struct CamOsListHead_t stLayerChnRefer;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_U16 u16ChnId;
    MI_U8 u8PortId;
    MI_BOOL bFirstShowFrame;
    MI_DISP_IMPL_ChnStatus_e eChnStatus;
    MI_DISP_IMPL_ChnStatus_e eChnStatusBatch;
    MI_BOOL bFramePtsBefore;
    MI_U64 u64LastFiredTimeStamp;
    MI_U32 u32SramSize;
    MI_PHY phySramAddr;
    MI_DISP_SyncMode_e eSyncMode;
    MI_DISP_InputPortStatus_e eStatus;
    MI_DISP_VidWinRect_t stDispWin;
    MI_DISP_VidWinRect_t stCropWin;
    MI_DISP_InputPortAttr_t stInputPortAttr;
    MI_BOOL bUnBindInput;
    MI_U16 u16BindMode;
    mi_sys_ChnInputTaskInfo_t *pstPendingTask;
    mi_sys_ChnInputTaskInfo_t *pstFiredTask;
    mi_sys_ChnInputTaskInfo_t *pstOnScreenTask;
    CamOsTsem_t stChnResSem;
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;
    MI_BOOL bNeedFrcBySelf;
    MI_U32 u32SurplusTimeDiffMs;
    MI_U64 u64LastTime;
    MI_BOOL bStopGetInBuf;
    MI_BOOL bStopGetInMcu;
    MI_BOOL bEnDropInBuf;
    MI_U8 pu8DumpFramePath[128];
    MI_U32 u32DumpFrameSeq;
    MI_U64 u64EnTaskActiveDropCnt;
    MI_DISP_IMPL_CheckBuffInfo_t stDispCheckBuffInfo;
    MI_DISP_IMPL_PerfStatInfo_t stPerfStatInfo;
};

typedef struct MI_DISP_IMPL_InputChnRes_s MI_DISP_IMPL_InputChnRes_t;

struct MI_DISP_IMPL_DevPassRes_s
{
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
};

typedef struct MI_DISP_IMPL_DevPassRes_s MI_DISP_IMPL_DevPassRes_t;

struct MI_DISP_IMPL_DevIrqInfo_s
{
    MI_BOOL bEnabled;
    MI_U32 u32IrqNum;
    MI_U64 u64IrqCnt;
    MI_U8 au8IrqName[128];
};

typedef struct MI_DISP_IMPL_DevIrqInfo_s MI_DISP_IMPL_DevIrqInfo_t;

struct MI_DISP_IMPL_SramInfo_s
{
    MI_BOOL bNeedSram;
    MI_U32 u32SramSize;
    MI_PHY phySramAddr;
    MI_S32 s32SramOffset;
};

typedef struct MI_DISP_IMPL_SramInfo_s MI_DISP_IMPL_SramInfo_t;

struct MI_DISP_IMPL_DevRes_s
{
    void *pDispDevObj;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_BOOL bInit;
    MI_BOOL bNeedIndividual;
    MI_S32 s32EnableCnt;
    MI_U8 u8DevId;
    MI_DISP_IMPL_DevIrqInfo_t stDevIrqInfo;
    MI_DISP_IMPL_DevIrqInfo_t stLcdIrqInfo;
    void *pIrqHandleParamDevId;
    CamOsCondition_t stWaitIsrTcond;
    void *pIrqHandleParamLcd;
    void *pstPanelInfo;
    MI_DISP_IMPL_SramInfo_t stSramInfo;
    MI_U64 u64LastIntTimeStamp;
    MI_U64 u64CurrentIntTimeStamp;
    MI_U32 u32AccumInterruptCnt;
    MI_U32 u32AccumInterruptTimeStamp;
    MI_U32 u32VsyncInterval;
    MI_DISP_PubAttr_t stPubAttr;
    MI_U32 u32Interface;
    MI_DISP_ColorTemperature_t stColorTempInfo;
    MI_DISP_GammaParam_t stGammaParam;
    MI_U32 au32Gain[21];
    MI_U32 au32Sharpness[21];
    MI_DISP_Csc_t astCscParam[21];
    MI_DISP_IMPL_InputChnRes_t *apstInputChnRes[66];
    MI_DISP_IMPL_InputChnRes_t *pstSyncInputChnRes;
    struct CamOsListHead_t stBindedLayer;
    MI_DISP_IMPL_DevPassRes_t stDevPassRes;
    struct MI_DISP_IMPL_WbcRes_s *pstWbcRes;
    MI_U32 u32EnqueueTaskCnt;
    MI_U32 u32FiredTaskCnt;
    MI_BOOL bCloseRgn;
    MI_DISP_IMPL_PerfStatInfo_t stPerfStatInfo;
    MI_BOOL bRgnTaskDone;
};

typedef struct MI_DISP_IMPL_DevRes_s MI_DISP_IMPL_DevRes_t;

struct MI_DISP_IMPL_WbcRes_s
{
    MI_U32 u32WbcId;
    MI_S32 s32EnableCnt;
    MI_BOOL bSourceSet;
    MI_BOOL bAttrSet;
    MI_BOOL bAttrChange;
    MI_BOOL bStopTask;
    void *pDmaObj;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_DISP_IMPL_DevIrqInfo_t stDmaIrqInfo;
    MI_S32 s32CrcType;
    MI_U32 u32InputWidth;
    MI_U32 u32InputHeight;
    MI_DISP_WBC_Source_t stWbcSource;
    MI_DISP_WBC_Attr_t stWbcAttr;
    mi_sys_ChnOutputTaskInfo_t *pstPendingOutputTask;
    mi_sys_ChnOutputTaskInfo_t *pstFiredOutputTask;
    mi_sys_ChnOutputTaskInfo_t *pstOnScreenOutputTask;
    CamOsTsem_t stWbcResSem;
    MI_U8 pu8DumpFramePath[128];
    MI_U32 u32DumpFrameSeq;
    MI_DISP_IMPL_PerfStatInfo_t stPerfStatInfo;
};

typedef struct MI_DISP_IMPL_WbcRes_s MI_DISP_IMPL_WbcRes_t;

struct MI_DISP_IMPL_InterfaceCapability_s
{
    MI_U32 u32HwCount;
    MI_BOOL abSupportTiming[59];
};

typedef struct MI_DISP_IMPL_InterfaceCapability_s MI_DISP_IMPL_InterfaceCapability_t;

struct MI_DISP_IMPL_PortCapability_s
{
    MI_U8 u8PortId;
};

typedef struct MI_DISP_IMPL_PortCapability_s MI_DISP_IMPL_PortCapability_t;

typedef enum
{
    E_MI_DISP_VIDEOLAYER_SINGLEWIN = 0,
    E_MI_DISP_VIDEOLAYER_MULTIWIN = 1,
    E_MI_DISP_VIDEOLAYER_REALTIMEWIN = 2,
    E_MI_DISP_VIDEOLAYER_UI = 3,
    E_MI_DISP_VIDEOLAYER_CURSOR = 4,
    E_MI_DISP_VIDEOLAYER_LOWLATENCY = 5,
    E_MI_DISP_VIDEOLAYER_TYPE = 6,
} MI_DISP_IMPL_MhalVideoLayerType_e;

struct MI_DISP_IMPL_LayerCapability_s
{
    MI_U32 u32LayerId;
    MI_U32 u32LayerType;
    MI_U32 u32PortCnt;
    MI_DISP_IMPL_PortCapability_t *astPortCapability;
    MI_BOOL bRotateSupport;
    MI_BOOL bCompressFmtSupport;
    MI_BOOL abCompressModeSupport[10];
    MI_U32 u32InputPortPitchAlignment;
    MI_U32 u32RotateHeightAlighment;
    MI_U32 u32RotateStrideAlighment;
    MI_U32 u32DefaultPriority;
};

typedef struct MI_DISP_IMPL_LayerCapability_s MI_DISP_IMPL_LayerCapability_t;

struct MI_DISP_IMPL_DevCapability_s
{
    MI_U32 u32PqType;
    MI_BOOL bWdmaSupport;
    MI_U32 u32MaxSupportPortCnt;
    MI_U32 au32BindLayerTypeCnt[6];
};

typedef struct MI_DISP_IMPL_DevCapability_s MI_DISP_IMPL_DevCapability_t;

struct MI_DISP_IMPL_WbcCapabiliyt_s
{
    MI_BOOL bCompressSupport;
    MI_BOOL abCompressModeSupport[10];
};

typedef struct MI_DISP_IMPL_WbcCapabiliyt_s MI_DISP_IMPL_WbcCapabiliyt_t;

struct MI_DISP_IMPL_CapabilityConfig_s
{
    MI_U32 u32DeviceCnt;
    MI_DISP_IMPL_DevCapability_t *astDevCapability;
    MI_U32 u32LayerCnt;
    MI_DISP_IMPL_LayerCapability_t *astLayerCapability;
    MI_U32 u32WbcDeviceCnt;
    MI_DISP_IMPL_WbcCapabiliyt_t *astWbcCapabiliyt;
    MI_DISP_IMPL_InterfaceCapability_t astInterfaceCapability[21];
};

typedef struct MI_DISP_IMPL_CapabilityConfig_s MI_DISP_IMPL_CapabilityConfig_t;

struct MI_DISP_IMPL_StrInfo_s
{
    MI_BOOL bEnsureBufFired;
    MI_BOOL bPreSuspendDone;
    MI_BOOL bSuspendDone;
    MI_BOOL bResumeDone;
};

typedef struct MI_DISP_IMPL_StrInfo_s MI_DISP_IMPL_StrInfo_t;

struct MI_DISP_IMPL_ModRes_s
{
    MI_U32 u32InitCnt;
    MI_U32 u32EnableCnt;
    MI_DISP_IMPL_CapabilityConfig_t stCapabilityCfg;
    MI_DISP_IMPL_DevRes_t **apstDevRes;
    MI_DISP_IMPL_LayerRes_t **apstLayerRes;
    MI_DISP_IMPL_WbcRes_t **apstWbcRes;
    MI_BOOL *pbRegisterStr;
    MI_BOOL *pbEnqueueTask;
    MI_DISP_IMPL_StrInfo_t stStrInfo;
};

typedef struct MI_DISP_IMPL_ModRes_s MI_DISP_IMPL_ModRes_t;

typedef enum
{
    E_MI_DISP_CRC16_OFF = 0,
    E_MI_DISP_CRC16_EXT = 1,
    E_MI_DISP_CRC16_OVERWRITE = 2,
} MI_DISP_IMPL_MhalCrc16Type_e;

typedef enum
{
    E_MI_DISP_DEVICE_NONE = 0,
    E_MI_DISP_DEVICE_0 = 1,
    E_MI_DISP_DEVICE_1 = 2,
    E_MI_DISP_DEVICE_2 = 4,
} MI_DISP_IMPL_MhalDeviceType_e;

typedef enum
{
    E_MI_DISP_TIMEZONE_UNKONWN = 0,
    E_MI_DISP_TIMEZONE_SYNC = 1,
    E_MI_DISP_TIMEZONE_BACKPORCH = 2,
    E_MI_DISP_TIMEZONE_ACTIVE = 3,
    E_MI_DISP_TIMEZONE_FRONTPORCH = 4,
    E_MI_DISP_TIMEZONE_NUM = 5,
} MI_DISP_IMPL_MhalTimeZoneType_e;

typedef struct
{
    MI_DISP_IMPL_MhalTimeZoneType_e enType;
} MI_DISP_IMPL_MhalTimeZone_t;

typedef struct
{
    MI_U16 u16InvalidArea[5];
} MI_DISP_IMPL_MhalTimeZoneConfig_t;

typedef enum
{
    E_MI_DISP_REG_ACCESS_CPU = 0,
    E_MI_DISP_REG_ACCESS_CMDQ = 1,
    E_MI_DISP_REG_ACCESS_CMDQ_DIRECT = 2,
    E_MI_DISP_REG_ACCESS_NUM = 3,
} MI_DISP_IMPL_MhalRegAccessType_e;

typedef struct
{
    MI_DISP_IMPL_MhalRegAccessType_e enType;
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MI_DISP_IMPL_MhalRegAccessConfig_t;

typedef struct
{
    MI_U32 u32PqFlags;
    MI_U32 u32DataSize;
    void *pData;
} MI_DISP_IMPL_MhalPqConfig_t;

typedef enum
{
    E_MI_DISP_DMA_INPUT_DEVICE_FRONT = 0,
    E_MI_DISP_DMA_INPUT_DEVICE_BACK = 1,
    E_MI_DISP_DMA_INPUT_NUM = 2,
} MI_DISP_IMPL_MhalDmaInputType_e;

typedef enum
{
    E_MI_DISP_DMA_ACCESS_TYPE_IMI = 0,
    E_MI_DISP_DMA_ACCESS_TYPE_EMI = 1,
    E_MI_DISP_DMA_ACCESS_TYPE_NUM = 2,
} MI_DISP_IMPL_MhalDmaAccessType_e;

typedef enum
{
    E_MI_DISP_DMA_OUTPUT_MODE_FRAME = 0,
    E_MI_DISP_DMA_OUTPUT_MODE_RING = 1,
    E_MI_DISP_DMA_OUTPUT_MODE_NUM = 2,
} MI_DISP_IMPL_MhalDmaOutputMode_e;

typedef struct
{
    void *pSrcDevCtx;
    void *pDestDevCtx;
} MI_DISP_IMPL_MhalDmaBindConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalDmaInputType_e eType;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_DISP_IMPL_MhalDmaInputConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalDmaAccessType_e eAccessType;
    MI_DISP_IMPL_MhalDmaOutputMode_e eMode;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_DISP_IMPL_MhalDmaOutputConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalDmaInputConfig_t stInputCfg;
    MI_DISP_IMPL_MhalDmaOutputConfig_t stOutputCfg;
} MI_DISP_IMPL_MhalDmaAttrConfig_t;

typedef struct
{
    MI_U8 bEn;
    MI_PHY paPhyAddr[3];
    MI_U32 u32Stride[3];
    MI_U16 u16RingBuffHeight;
    MI_U16 u16RingStartLine;
    MI_U16 u16FrameIdx;
    MI_DISP_IMPL_MhalCrc16Type_e enCrcType;
} MI_DISP_IMPL_MhalDmaBufferAttrConfig_t;

typedef struct
{
    MI_U8 bEn;
    MI_U16 u16BuffHeight;
    MI_U16 u16BuffStartLine;
    MI_DISP_IMPL_MhalDmaAccessType_e eAccessType;
} MI_DISP_IMPL_MhalRingBufferAttr_t;

typedef struct
{
    MI_U8 bCompressSupport;
    MI_DISP_IMPL_MhalDeviceType_e eDeviceType;
    MI_U8 u8FormatWidthAlign[85];
    MI_U8 bSupportCompress[10];
} MI_DISP_IMPL_MhalDmaCapabiliytConfig_t;

typedef enum
{
    E_MI_DISP_PQ_INPUT_NONE = 0,
    E_MI_DISP_PQ_INPUT_GENERAL = 1,
    E_MI_DISP_PQ_INPUT_HDMIRX = 2,
    E_MI_DISP_PQ_INPUT_ONLINE_VIDEO = 3,
    E_MI_DISP_PQ_INPUT_MULTI_MEDIA = 4,
} MI_DISP_IMPL_MhalPqInputType_e;

typedef enum
{
    E_MI_DISP_DEV_PQ_MACE = 0,
    E_MI_DISP_DEV_PQ_HPQ = 1,
    E_MI_DISP_DEV_PQ_LITE = 2,
} MI_DISP_IMPL_MhalDevicePqType_e;

typedef struct
{
    MI_DISP_IMPL_MhalDevicePqType_e ePqType;
    MI_U8 bWdmaSupport;
    MI_U32 u32VideoLayerHwCnt;
    MI_U32 u32VideoLayerStartOffset;
} MI_DISP_IMPL_MhalDeviceCapabilityConfig_t;

typedef enum
{
    E_MI_DISP_DEV_CFG_NONE = 0,
    E_MI_DISP_DEV_CFG_BOOTLOGO = 1,
    E_MI_DISP_DEV_CFG_COLORID = 2,
    E_MI_DISP_DEV_CFG_GOPBLENDID = 4,
    E_MI_DISP_DEV_CFG_DISP_PAT = 8,
    E_MI_DISP_DEV_CFG_RST_MOP = 16,
    E_MI_DISP_DEV_CFG_RST_DISP = 32,
    E_MI_DISP_DEV_CFG_RST_DAC = 64,
    E_MI_DISP_DEV_CFG_RST_HDMITX = 128,
    E_MI_DISP_DEV_CFG_RST_LCD = 256,
    E_MI_DISP_DEV_CFG_RST_DACAFF = 512,
    E_MI_DISP_DEV_CFG_RST_DACSYN = 1024,
    E_MI_DISP_DEV_CFG_RST_FPLL = 2048,
    E_MI_DISP_DEV_CFG_CSC_EN = 4096,
    E_MI_DISP_DEV_CFG_CSC_MD = 8192,
    E_MI_DISP_DEV_CFG_MOP_Y_THRD = 16384,
    E_MI_DISP_DEV_CFG_MOP_C_THRD = 32768,
    E_MI_DISP_DEV_CFG_RST_WDMA = 65536,
    E_MI_DISP_DEV_CFG_DISP_MUTE = 131072,
    E_MI_DISP_DEV_CFG_WDMA_CSC = 262144,
    E_MI_DISP_DEV_CFG_WDMA_DV = 524288,
    E_MI_DISP_DEV_CFG_HVP_ST = 1048576,
    E_MI_DISP_DEV_CFG_RST_DACALL = 1600,
} MI_DISP_IMPL_MhalDeviceConfigType_e;

typedef struct
{
    MI_DISP_IMPL_MhalDeviceConfigType_e eType;
    MI_U8 bBootlogoEn;
    MI_U8 u8ColorId;
    MI_U8 u8GopBlendId;
    MI_U8 bDispPat;
    MI_U8 u8PatMd;
    MI_U8 bRstMop;
    MI_U8 bRstDisp;
    MI_U8 bRstDac;
    MI_U8 bRstHdmitx;
    MI_U8 bRstLcd;
    MI_U8 bRstDacAff;
    MI_U8 bRstDacSyn;
    MI_U8 bRstFpll;
    MI_U8 bCscEn;
    MI_U8 u8CscMd;
    MI_U8 bCtx;
    MI_U8 u8MopYThrd;
    MI_U8 u8MopCThrd;
    MI_U8 bMute;
    MI_U8 bFrameColor;
    MI_U8 u8DmaCsc;
    MI_U8 u8HvpVstOffset;
} MI_DISP_IMPL_MhalDeviceConfig_t;

typedef MI_S32 (*P_DISP_MEM_ALLOC)(MI_U8 *, MI_U32, MI_PHY *);

typedef MI_S32 (*P_DISP_MEM_FREE)(MI_PHY);

typedef struct
{
    P_DISP_MEM_ALLOC alloc;
    P_DISP_MEM_FREE free;
} MI_DISP_IMPL_MhalMemAllocConfig_t;

typedef enum
{
    E_MI_DISP_MHALPNL_SCAN_NONE = 0,
    E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_ORG = 1,
    E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT = 2,
    E_MI_DISP_MHALPNL_SCAN_INTERLACE_EXT = 3,
} MI_DISP_IMPL_MhalPnlScanMode_e;

typedef enum
{
    E_MI_DISP_FRMSYNC_SRC_HVP = 0,
    E_MI_DISP_FRMSYNC_SRC_CSI_0 = 10,
    E_MI_DISP_FRMSYNC_SRC_CSI_1 = 11,
    E_MI_DISP_FRMSYNC_SRC_CSI_2 = 12,
    E_MI_DISP_FRMSYNC_SRC_CSI_3 = 13,
    E_MI_DISP_FRMSYNC_SRC_MAX = 14,
} MI_DISP_IMPL_MhalFrmSyncSrc_e;

typedef enum
{
    E_MI_DISP_MHALPNL_OUTPUT_10BIT_MODE = 0,
    E_MI_DISP_MHALPNL_OUTPUT_6BIT_MODE = 1,
    E_MI_DISP_MHALPNL_OUTPUT_8BIT_MODE = 2,
    E_MI_DISP_MHALPNL_OUTPUT_565BIT_MODE = 3,
} MI_DISP_IMPL_MhalPnlOutputFormatBitMode_e;

typedef enum
{
    E_MI_DISP_MHALPNL_MCU_68SYS = 0,
    E_MI_DISP_MHALPNL_MCU_80SYS = 1,
} MI_DISP_IMPL_MhalPnlMcuType_e;

typedef enum
{
    E_MI_DISP_MHALPNL_MCU_RGB565_BUS16_CFG = 0,
    E_MI_DISP_MHALPNL_MCU_RGB444_BUS16_CFG = 1,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS16_CFG = 2,
    E_MI_DISP_MHALPNL_MCU_RGB888_BUS8_CFG = 3,
    E_MI_DISP_MHALPNL_MCU_RGB332_BUS8_CFG = 4,
    E_MI_DISP_MHALPNL_MCU_RGB444_BUS8_CFG = 5,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS8_CFG = 6,
    E_MI_DISP_MHALPNL_MCU_RGB565_BUS8_CFG = 7,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS18_CFG = 8,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS18_9_9_CFG = 9,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS18_2_16_CFG = 10,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS18_16_2_CFG = 11,
    E_MI_DISP_MHALPNL_MCU_RGB24_BUS18_16_8_CFG = 12,
    E_MI_DISP_MHALPNL_MCU_RGB24_BUS18_8_16_CFG = 13,
    E_MI_DISP_MHALPNL_MCU_RGB18_BUS8_2_8_8_CFG = 14,
    E_MI_DISP_MHALPNL_MCU_RGB666_BUS8_2_7_CFG = 15,
    E_MI_DISP_MHALPNL_MCU_RGB444_B12_EXT_B16_CFG = 16,
    E_MI_DISP_MHALPNL_MCU_RGB444_B15_4_CFG = 17,
    E_MI_DISP_MHALPNL_MCU_RGBB9_9_17_CFG = 18,
    E_MI_DISP_MHALPNL_MCU_CFG_NOT_SUPPORT = 19,
} MI_DISP_IMPL_MhalPnlMcuDataBusCfg_e;

typedef enum
{
    E_MI_DISP_MHALPNL_RGB_DTYPE_RGB888 = 0,
    E_MI_DISP_MHALPNL_RGB_DTYPE_RGB666 = 1,
    E_MI_DISP_MHALPNL_RGB_DTYPE_RGB565 = 2,
    E_MI_DISP_MHALPNL_RGB_DTYPE_RGB444 = 3,
    E_MI_DISP_MHALPNL_RGB_DTYPE_RGB333 = 4,
    E_MI_DISP_MHALPNL_RGB_DTYPE_RGB332 = 5,
    E_MI_DISP_MHALPNL_RGB_DTYPE_BGR888 = 8,
    E_MI_DISP_MHALPNL_RGB_DTYPE_BGR666 = 9,
    E_MI_DISP_MHALPNL_RGB_DTYPE_BGR565 = 10,
    E_MI_DISP_MHALPNL_RGB_DTYPE_BGR444 = 11,
    E_MI_DISP_MHALPNL_RGB_DTYPE_BGR333 = 12,
    E_MI_DISP_MHALPNL_RGB_DTYPE_BGR332 = 13,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_UY0VY1 = 15,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_VY0UY1 = 31,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_UY1VY0 = 47,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_VY1UY0 = 63,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y0UY1V = 79,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y0VY1U = 95,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y1UY0V = 111,
    E_MI_DISP_MHALPNL_RGB_DTYPE_YUV422_Y1VY0U = 127,
} MI_DISP_IMPL_MhalPnlRgbDataType_e;

typedef enum
{
    E_MI_DISP_MHALPNL_RGB_DELTA_RGB_MODE = 0,
    E_MI_DISP_MHALPNL_RGB_DELTA_RBG_MODE = 1,
    E_MI_DISP_MHALPNL_RGB_DELTA_GRB_MODE = 2,
    E_MI_DISP_MHALPNL_RGB_DELTA_GBR_MODE = 3,
    E_MI_DISP_MHALPNL_RGB_DELTA_BRG_MODE = 4,
    E_MI_DISP_MHALPNL_RGB_DELTA_BGR_MODE = 5,
} MI_DISP_IMPL_MhalPnlRgbDeltaMode_e;

typedef enum
{
    E_MI_DISP_MHALPNL_MIPI_DSI_LANE_NONE = 0,
    E_MI_DISP_MHALPNL_MIPI_DSI_LANE_1 = 1,
    E_MI_DISP_MHALPNL_MIPI_DSI_LANE_2 = 2,
    E_MI_DISP_MHALPNL_MIPI_DSI_LANE_3 = 3,
    E_MI_DISP_MHALPNL_MIPI_DSI_LANE_4 = 4,
} MI_DISP_IMPL_MhalPnlMipiDsiLaneMode_e;

typedef enum
{
    E_MI_DISP_MHALPNL_MIPI_DSI_RGB565 = 0,
    E_MI_DISP_MHALPNL_MIPI_DSI_RGB666 = 1,
    E_MI_DISP_MHALPNL_MIPI_DSI_LOOSELY_RGB666 = 2,
    E_MI_DISP_MHALPNL_MIPI_DSI_RGB888 = 3,
} MI_DISP_IMPL_MhalPnlMipiDsiFormat_e;

typedef enum
{
    E_MI_DISP_MHALPNL_MIPI_DSI_CMD_MODE = 0,
    E_MI_DISP_MHALPNL_MIPI_DSI_SYNC_PULSE = 1,
    E_MI_DISP_MHALPNL_MIPI_DSI_SYNC_EVENT = 2,
    E_MI_DISP_MHALPNL_MIPI_DSI_BURST_MODE = 3,
} MI_DISP_IMPL_MhalPnlMipiDsiCtrlMode_e;

typedef enum
{
    E_MI_DISP_MHALPNL_CH_SWAP_0 = 0,
    E_MI_DISP_MHALPNL_CH_SWAP_1 = 1,
    E_MI_DISP_MHALPNL_CH_SWAP_2 = 2,
    E_MI_DISP_MHALPNL_CH_SWAP_3 = 3,
    E_MI_DISP_MHALPNL_CH_SWAP_4 = 4,
} MI_DISP_IMPL_MhalPnlChannelSwapType_e;

typedef enum
{
    E_MI_DISP_MHALPNL_MIPI_DSI_PACKET_TYPE_DCS = 0,
    E_MI_DISP_MHALPNL_MIPI_DSI_PACKET_TYPE_GENERIC = 1,
} MI_DISP_IMPL_MhalPnlMipiDsiPacketType_e;

typedef enum
{
    E_MI_DISP_MHALPNL_LVDSTX_VESA = 0,
    E_MI_DISP_MHALPNL_LVDSTX_JEIDA = 1,
} MI_DISP_IMPL_MhalPnlLvdsTxFormat_e;

typedef enum
{
    E_MI_DISP_MHALPNL_LVDSTX_LANE_NONE = 0,
    E_MI_DISP_MHALPNL_LVDSTX_LANE_3 = 3,
    E_MI_DISP_MHALPNL_LVDSTX_LANE_4 = 4,
} MI_DISP_IMPL_MhalPnlLvdsTxLaneMode_e;

typedef struct
{
    MI_U16 u16HSyncWidth;
    MI_U16 u16HSyncBackPorch;
    MI_U16 u16VSyncWidth;
    MI_U16 u16VSyncBackPorch;
    MI_U16 u16HStart;
    MI_U16 u16VStart;
    MI_U16 u16HActive;
    MI_U16 u16VActive;
    MI_U16 u16HTotal;
    MI_U16 u16VTotal;
    MI_U32 u32Dclk;
    MI_U16 u16OddVfdeStart;
    MI_U16 u16OddVfdeEnd;
    MI_U16 u16EvenVfdeStart;
    MI_U16 u16EvenVfdeEnd;
    MI_U16 u16Field0Start;
    MI_U16 u16Field0End;
} MI_DISP_IMPL_MhalPnlUnifiedTgnTimingConfig_t;

typedef struct
{
    MI_U8 u8InvDCLK;
    MI_U8 u8InvDE;
    MI_U8 u8InvHSync;
    MI_U8 u8InvVSync;
} MI_DISP_IMPL_MhalPnlUnifiedTgnPolarityConfig_t;

typedef struct
{
    MI_U8 u8SwapChnR;
    MI_U8 u8SwapChnG;
    MI_U8 u8SwapChnB;
    MI_U8 u8SwapRgbML;
} MI_DISP_IMPL_MhalPnlUnifiedTgnRgbOutputSwapConfig_t;

typedef struct
{
    MI_U16 u16SpreadSpectrumStep;
    MI_U16 u16SpreadSpectrumSpan;
} MI_DISP_IMPL_MhalPnlUnifiedTgnSpreadSpectrumConfig_t;

typedef struct
{
    MI_U32 *pu32CmdBuf;
    MI_U32 u32CmdBufSize;
} MI_DISP_IMPL_MhalPnlUnifiedMcuInitCmdConfig_t;

typedef struct
{
    MI_U32 *pu32CmdBuf;
    MI_U32 u32CmdBufSize;
} MI_DISP_IMPL_MhalPnlUnifiedMcuAutoCmdConfig_t;

typedef struct
{
    MI_U32 u32HActive;
    MI_U32 u32VActive;
    MI_U8 u8WRCycleCnt;
    MI_U8 u8CSLeadWRCycleCnt;
    MI_U8 u8RSLeadCSCycleCnt;
    MI_DISP_IMPL_MhalPnlMcuType_e enMcuType;
    MI_DISP_IMPL_MhalPnlMcuDataBusCfg_e enMcuDataBusCfg;
    MI_DISP_IMPL_MhalPnlUnifiedMcuInitCmdConfig_t stMcuInitCmd;
    MI_DISP_IMPL_MhalPnlUnifiedMcuAutoCmdConfig_t stMcuAutoCmd;
} MI_DISP_IMPL_MhalPnlUnifiedMcuConfig_t;

typedef struct
{
    MI_U8 u8RgbDswap;
    MI_DISP_IMPL_MhalPnlRgbDataType_e eRgbDtype;
} MI_DISP_IMPL_MhalPnlUnifiedRgbDataConfig_t;

typedef struct
{
    MI_U8 u8DummyMode;
    MI_DISP_IMPL_MhalPnlRgbDeltaMode_e eOddLine;
    MI_DISP_IMPL_MhalPnlRgbDeltaMode_e eEvenLine;
} MI_DISP_IMPL_MhalPnlUnifiedRgbDeltaConfig_t;

typedef struct
{
    MI_U8 u8HsTrail;
    MI_U8 u8HsPrpr;
    MI_U8 u8HsZero;
    MI_U8 u8ClkHsPrpr;
    MI_U8 u8ClkHsExit;
    MI_U8 u8ClkTrail;
    MI_U8 u8ClkZero;
    MI_U8 u8ClkHsPost;
    MI_U8 u8DaHsExit;
    MI_U8 u8ContDet;
    MI_U8 u8Lpx;
    MI_U8 u8TaGet;
    MI_U8 u8TaSure;
    MI_U8 u8TaGo;
    MI_U16 u16Hactive;
    MI_U16 u16Hpw;
    MI_U16 u16Hbp;
    MI_U16 u16Hfp;
    MI_U16 u16Vactive;
    MI_U16 u16Vpw;
    MI_U16 u16Vbp;
    MI_U16 u16Vfp;
    MI_U16 u16Bllp;
    MI_U16 u16Fps;
    MI_DISP_IMPL_MhalPnlMipiDsiLaneMode_e enLaneNum;
    MI_DISP_IMPL_MhalPnlMipiDsiFormat_e enFormat;
    MI_DISP_IMPL_MhalPnlMipiDsiCtrlMode_e enCtrl;
    MI_DISP_IMPL_MhalPnlChannelSwapType_e enCh[5];
    MI_U8 *pu8CmdBuf;
    MI_U32 u32CmdBufSize;
    MI_U8 *pu8DeinitCmdBuf;
    MI_U32 u32DeinitCmdBufSize;
    MI_U8 *pu8AfterLP11Buf;
    MI_U32 u32AfterLP11BufSize;
    MI_U8 *pu8AfterInitBuf;
    MI_U32 u32AfterInitBufSize;
    MI_U8 *pu8AfterDeinitCmdBuf;
    MI_U32 u32AfterDeinitCmdBufSize;
    MI_U8 u8SyncCalibrate;
    MI_U16 u16VirHsyncSt;
    MI_U16 u16VirHsyncEnd;
    MI_U16 u16VsyncRef;
    MI_U16 u16DataClkSkew;
    MI_U8 u8PolCh0;
    MI_U8 u8PolCh1;
    MI_U8 u8PolCh2;
    MI_U8 u8PolCh3;
    MI_U8 u8PolCh4;
    MI_DISP_IMPL_MhalPnlMipiDsiPacketType_e enPacketType;
} MI_DISP_IMPL_MhalPnlUnifiedMipiDsiConfig_t;

typedef struct
{
    MI_U32 u32PadMode;
    MI_U8 u8PadDrvngLvl;
} MI_DISP_IMPL_MhalPnlUnifiedPadDrvngConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalPnlLvdsTxFormat_e enFormat;
    MI_DISP_IMPL_MhalPnlLvdsTxLaneMode_e eLaneNum;
    MI_U8 u8SwapOddEven;
    MI_U8 u8SwapML;
    MI_U8 u8PolHsync;
    MI_U8 u8PolVsync;
    MI_U8 u8ClkLane;
    MI_U8 u8PolLane0;
    MI_U8 u8PolLane1;
    MI_U8 u8PolLane2;
    MI_U8 u8PolLane3;
    MI_U8 u8PolLane4;
    MI_U8 u8SwapLane0;
    MI_U8 u8SwapLane1;
    MI_U8 u8SwapLane2;
    MI_U8 u8SwapLane3;
    MI_U8 u8SwapLane4;
} MI_DISP_IMPL_MhalPnlUnifiedLvdsTxConfig_t;

typedef struct
{
    const MI_U8 pPanelName[128];
    MI_U8 bPanelDither;
    MI_DISP_Interface_e eIntfType;
    MI_DISP_OutputTiming_e eDisplayTiming;
    MI_U8 u8TgnTimingFlag;
    MI_U8 u8TgnPolarityFlag;
    MI_U8 u8TgnRgbSwapFlag;
    MI_U8 u8TgnOutputBitMdFlag;
    MI_U8 u8TgnFixedDclkFlag;
    MI_U8 u8TgnSscFlag;
    MI_U8 u8TgnPadMuxFlag;
    MI_U8 u8McuPhaseFlag;
    MI_U8 u8McuPolarityFlag;
    MI_U8 u8McuRsPolarityFlag;
    MI_U8 u8McuConfigFlag;
    MI_U8 u8RgbDataFlag;
    MI_U8 u8RgbDeltaMdFlag;
    MI_U8 u8MpdFlag;
    MI_U8 u8Bt1120PhaseFlag;
    MI_U8 u8PadDrvngFlag;
    MI_U8 u8PadDrvngPadMdFlag;
    MI_U8 u8FrameSyncFlag;
    MI_U8 u8LvdsTxFlag;
    MI_DISP_IMPL_MhalPnlUnifiedTgnTimingConfig_t stTgnTimingInfo;
    MI_DISP_IMPL_MhalPnlUnifiedTgnPolarityConfig_t stTgnPolarityInfo;
    MI_DISP_IMPL_MhalPnlUnifiedTgnRgbOutputSwapConfig_t stTgnRgbSwapInfo;
    MI_DISP_IMPL_MhalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    MI_U32 u32FDclk;
    MI_U16 u16FDclk;
    MI_DISP_IMPL_MhalPnlUnifiedTgnSpreadSpectrumConfig_t stTgnSscInfo;
    MI_U16 u16PadMux;
    MI_U8 u8McuPhase;
    MI_U8 u8McuPolarity;
    MI_U8 u8McuRsPolarity;
    MI_DISP_IMPL_MhalPnlUnifiedMcuConfig_t stMcuInfo;
    MI_DISP_IMPL_MhalPnlUnifiedRgbDataConfig_t stRgbDataInfo;
    MI_DISP_IMPL_MhalPnlUnifiedRgbDeltaConfig_t stRgbDeltaInfo;
    MI_DISP_IMPL_MhalPnlUnifiedMipiDsiConfig_t stMpdInfo;
    MI_U8 u8Bt1120Phase;
    MI_DISP_IMPL_MhalPnlUnifiedPadDrvngConfig_t stPadDrvngInfo;
    MI_DISP_IMPL_MhalPnlUnifiedLvdsTxConfig_t stLvdsTxInfo;
    MI_DISP_IMPL_MhalPnlScanMode_e ePnlScanMode;
    MI_DISP_IMPL_MhalFrmSyncSrc_e eFrmSyncSrc;
} MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t;

typedef struct
{
    MI_U8 bEn;
} MI_DISP_IMPL_MhalPnlPowerConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalPnlMipiDsiPacketType_e enPacketType;
    MI_U32 u32CmdBufSize;
    MI_U8 *pu8CmdBuf;
} MI_DISP_IMPL_MhalPnlMipiDsiWriteCmdConfig_t;

typedef struct
{
    MI_U8 u8RegAddr;
    MI_U32 u32ReadBufSize;
    MI_U8 *pu8ReadBuf;
} MI_DISP_IMPL_MhalPnlMipiDsiReadCmdConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t stPnlUniParamCfg;
    MI_U32 u32OutputDev;
    MI_U8 bValid;
} MI_DISP_IMPL_MhalPanelConfig_t;

typedef struct
{
    MI_DISP_OutputTiming_e eTimeType;
    MI_DISP_SyncInfo_t *pstSyncInfo;
} MI_DISP_IMPL_MhalDeviceTimingInfo_t;

typedef struct
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_FrameTileMode_e eTileMode;
    MI_U8 u8FrmId;
    MI_PHY aPhyAddr[3];
    MI_U32 au32Stride[3];
} MI_DISP_IMPL_MhalVideoFrameData_t;

typedef struct
{
    MI_U8 bEnable;
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MI_DISP_IMPL_MhalRegFlipConfig_t;

typedef struct
{
    MI_U32 u32WaitType;
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MI_DISP_IMPL_MhalRegWaitDoneConfig_t;

typedef struct
{
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MI_DISP_IMPL_MhalCmdqInfConfig_t;

typedef struct
{
    MI_U8 u8DevId;
    MI_U8 bRotateSupport;
    MI_U32 u32InputPortHwCnt;
    MI_U8 bCompressFmtSupport;
    MI_U32 u32InputPortPitchAlignment;
    MI_U32 u32RotateHeightAlighment;
    MI_U32 u32RotateStrideAlighment;
    MI_U32 u32LayerTypeHwCnt;
} MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t;

typedef struct
{
    MI_U32 u32HwCount;
    MI_U8 bSupportTiming[59];
} MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t;

typedef struct
{
    MI_U32 u32IrqMask;
    MI_U32 u32IrqFlag;
} MI_DISP_IMPL_MhalIRQFlag_t;

typedef enum
{
    E_MI_DISP_PRESUSPEND_IDLE = 0,
    E_MI_DISP_PRESUSPEND_GOING = 1,
    E_MI_DISP_PRESUSPEND_REPENT = 2,
    E_MI_DISP_PRESUSPEND_DONE = 3,
    E_MI_DISP_PRESUSPEND_NONEED = 4,
} MI_DISP_IMPL_MhalPreSuspendType_e;

typedef struct
{
    MI_DISP_IMPL_MhalPreSuspendType_e enPreSuspendType;
} MI_DISP_IMPL_MhalPreSuspendConfig_t;

typedef struct
{
    MI_DISP_IMPL_MhalPqInputType_e enType;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_DISP_IMPL_MhalPqInputConfig_t;

#endif
