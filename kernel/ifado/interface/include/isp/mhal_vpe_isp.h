#ifndef _INTERFACE_INCLUDE_ISP_MHAL_VPE_ISP_H_
#define _INTERFACE_INCLUDE_ISP_MHAL_VPE_ISP_H_

#include "../../../impl/common/hal_common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "mi_isp_datatype.h"
#include "mi_sys_datatype.h"
#include "ms_platform.h"

typedef MS_U32 MHAL_ISP_DEV;

typedef enum
{
    E_MHAL_ISP_INPUT_YUV420 = 0,
    E_MHAL_ISP_INPUT_YUV422 = 1,
    E_MHAL_ISP_INPUT_RGBIR_IR = 2,
    E_MHAL_ISP_INPUT_RGBIR_YUV = 3,
    E_MHAL_ISP_INPUT_THERMALIR = 4,
    E_MHAL_ISP_INPUT_TYPE = 5,
} MHalVpeIspInputFormat_e;

typedef enum
{
    E_MHAL_VPE_SENSOR_INVALID = 0,
    E_MHAL_VPE_SENSOR0 = 1,
    E_MHAL_VPE_SENSOR1 = 2,
    E_MHAL_VPE_SENSOR2 = 3,
    E_MHAL_VPE_SENSOR3 = 4,
    E_MHAL_VPE_SENSOR4 = 5,
    E_MHAL_VPE_SENSOR5 = 6,
    E_MHAL_VPE_SENSOR6 = 7,
    E_MHAL_VPE_SENSOR7 = 8,
    E_MHAL_VPE_SENSOR_3A_STATS_ONLY = 0x80000000,
    E_MHAL_VPE_SENSOR_MAX = 0x80000001,
} MHalVpeSensorID_e;

typedef enum
{
    E_MHAL_VPE_BIND_WDMA_INVALID = 0,
    E_MHAL_VPE_BIND_WDMA0 = 1,
    E_MHAL_VPE_BIND_WDMA1 = 2,
    E_MHAL_VPE_BIND_WDMA2 = 3,
    E_MHAL_VPE_BIND_WDMA3 = 4,
    E_MHAL_VPE_BIND_WDMA4 = 5,
    E_MHAL_VPE_BIND_WDMA5 = 6,
    E_MHAL_VPE_BIND_WDMA6 = 7,
    E_MHAL_VPE_BIND_WDMA7 = 8,
    E_MHAL_VPE_BIND_WDMA8 = 9,
    E_MHAL_VPE_BIND_WDMA9 = 10,
    E_MHAL_VPE_BIND_WDMA10 = 11,
    E_MHAL_VPE_BIND_WDMA11 = 12,
    E_MHAL_VPE_BIND_WDMA12 = 13,
    E_MHAL_VPE_BIND_WDMA13 = 14,
    E_MHAL_VPE_BIND_WDMA14 = 15,
    E_MHAL_VPE_BIND_WDMA15 = 16,
    E_MHAL_VPE_BIND_WDMA16 = 17,
    E_MHAL_VPE_BIND_WDMA17 = 18,
    E_MHAL_VPE_BIND_WDMA18 = 19,
    E_MHAL_VPE_BIND_WDMA19 = 20,
    E_MHAL_VPE_BIND_WDMA20 = 21,
    E_MHAL_VPE_BIND_WDMA21 = 22,
    E_MHAL_VPE_BIND_WDMA22 = 23,
    E_MHAL_VPE_BIND_WDMA23 = 24,
    E_MHAL_VPE_BIND_WDMA24 = 25,
    E_MHAL_VPE_BIND_WDMA25 = 26,
    E_MHAL_VPE_BIND_WDMA26 = 27,
    E_MHAL_VPE_BIND_WDMA27 = 28,
    E_MHAL_VPE_BIND_WDMA28 = 29,
    E_MHAL_VPE_BIND_WDMA29 = 30,
    E_MHAL_VPE_BIND_WDMA30 = 31,
    E_MHAL_VPE_BIND_WDMA31 = 32,
    E_MHAL_VPE_BIND_WDMA_MAX = 33,
} MHalVpeBindWdmaID_e;

typedef enum
{
    E_MHAL_ISP_IRQ_NONE = 0,
    E_MHAL_ISP_IRQ_FRAMEDONE = 1,
    E_MHAL_ISP_IRQ_FRAMEDROP = 2,
    E_MHAL_ISP_IRQ_VSYNC = 4,
    E_MHAL_ISP_IRQ_CRC_FAIL = 16,
    E_MHAL_ISP_IRQ_RDMAVFC_FAIL = 32,
    E_MHAL_ISP_IRQ_3DNRVFC_FAIL = 64,
    E_MHAL_ISP_IRQ_FIFOFULL = 128,
} MHalVpeIspIrqStatus_e;

typedef enum
{
    E_ISP_GROUP_NONE = 0,
    E_ISP_GROUP_ID0 = 1,
    E_ISP_GROUP_ID1 = 2,
    E_ISP_GROUP_ID2 = 3,
    E_ISP_GROUP_ID3 = 4,
    E_ISP_GROUP_MAX = 5,
} MHalVpeIspChGroup_e;

typedef enum
{
    E_ISP_SYNC3A_TYPE_NONE = 0,
    E_ISP_SYNC3A_TYPE_AE = 1,
    E_ISP_SYNC3A_TYPE_AWB = 2,
    E_ISP_SYNC3A_TYPE_IQ = 4,
    E_ISP_SYNC3A_TYPE_SEP_AEACC = 8,
    E_ISP_SYNC3A_TYPE_SINGLE_SNR = 16,
} MhalVpeIspSync3AType_e;

typedef enum
{
    E_MHAL_ISP_ROTATION_Off = 0,
    E_MHAL_ISP_ROTATION_90 = 1,
    E_MHAL_ISP_ROTATION_180 = 2,
    E_MHAL_ISP_ROTATION_270 = 3,
    E_MHAL_ISP_MIRROR = 4,
    E_MHAL_ISP_FLIP = 5,
    E_MHAL_ISP_ROTATION_90_MIRROR = 6,
    E_MHAL_ISP_ROTATION_270_MIRROR = 7,
    E_MHAL_ISP_ROTATION_TYPE = 8,
} MHalVpeIspRotationType_e;

typedef enum
{
    E_MHAL_ISP_INPUT_MODE_INVALID = 0,
    E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE = 1,
    E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE = 2,
    E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE = 3,
    E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DSP_MODE = 4,
    E_MHAL_ISP_INPUT_MODE_MAX = 5,
} MHalIspTopInputMode_e;

typedef enum
{
    E_MHAL_ISP_PDAF_Off = 0,
    E_MHAL_ISP_PDAF_On = 1,
} MHalVpeIspPdafMode_e;

typedef struct
{
    MHalVpeIspPdafMode_e enMHalIspPdafMode;
} MHalVpeIspPdafConfig_t;

typedef enum
{
    E_MHAL_ISP_SEG_NONE = 0,
    E_MHAL_ISP_SEG_1 = 1,
    E_MHAL_ISP_SEG_2 = 2,
    E_MHAL_ISP_SEG_3 = 3,
    E_MHAL_ISP_SEG_4 = 4,
    E_MHAL_ISP_SEG_MAX = 5,
} MHalIspSegPos_e;

typedef enum
{
    E_MHAL_ISP_EVENT_NODE_NONE = 0,
    E_MHAL_ISP_EVENT_NODE_ISPOUT = 1,
    E_MHAL_ISP_EVENT_NODE_IR = 2,
    E_MHAL_ISP_EVENT_NODE_HDROUT = 4,
    E_MHAL_ISP_EVENT_NODE_BF_3DNR = 8,
    E_MHAL_ISP_EVENT_NODE_BF_WDR = 16,
    E_MHAL_ISP_EVENT_NODE_BF_RGB2YUV = 32,
} MHalIspWaitDoneNode_e;

typedef enum
{
    E_MHAL_VPE_ISP_CRC_NONE = 0,
    E_MHAL_VPE_ISP_CRC_FRM_LAST = 1,
    E_MHAL_VPE_ISP_CRC_AFTER_FRM = 2,
    E_MHAL_VPE_ISP_CRC_READ_ONLY = 3,
} MHalVpeIspCrcMode_e;

typedef struct
{
    MHalVpeIspRotationType_e enRotType;
    u32 u32MaxFps;
    u32 u32ExtraEn;
} MHalVpeIspRotationConfig_t;

typedef struct
{
    MI_ISP_HDRType_e eHDRMode;
    MI_ISP_HDRFusionType_e eHDRFusionType;
    MS_U16 u16HDRExposureMask;
} MHalVpeIspHdrConfig_t;

typedef enum
{
    E_MHAL_ISP_WDMA_TYPE_NORMAL = 0,
    E_MHAL_ISP_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC = 1,
    E_MHAL_ISP_WDMA_TYPE_MAX = 2,
} MHalVpeIspWDMAType_e;

typedef struct
{
    MHAL_ISP_DEV u32DevId;
    u32 u32Channel;
    u32 u32Width;
    u32 u32Height;
    MI_SYS_PixelFormat_e ePixelFmt;
    MS_BOOL bEnable;
} MHalVpeIspDatagenConfig_t;

typedef struct
{
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalIspCropWindowConfig_t;

typedef struct
{
    MS_BOOL bCropEn;
    MHalIspCropWindowConfig_t stCropWin;
} MHalIspCropConfig_t;

typedef struct
{
    MS_S32 (*alloc)(MHAL_ISP_DEV, MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*free)(MHAL_ISP_DEV, MS_PHYADDR);
    void *(*map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*unmap)(void *);
    MS_S32 (*flush_cache)(void *, MS_U32);
} MHalIspAllocPhyMem_t;

typedef struct
{
    MS_BOOL bY2bEnable;
    MS_BOOL bDiEnable;
} MHalIspRdmaY2bCfg_t;

typedef struct
{
    MHalVpeIspInputFormat_e enInType;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_DataPrecision_e eDataPrecision;
    MI_SYS_CompressMode_e eCompressMode;
    MS_S32 u32Width;
    MS_S32 u32Height;
    MHalIspTopInputMode_e eInput;
    MHalVpeIspHdrConfig_t stHdrCfg;
    MS_U32 u323DNRLevel;
    MS_U32 u32DmaFbcEnable;
    MHalVpeBindWdmaID_e eBindWdma;
    MS_U8 u8ForceIspAckTieMask;
    MHalVpeSensorID_e eSensorBind;
    MS_BOOL bForceIspSclAckEnable;
    MHalVpeIspChGroup_e eChGroupID;
    MhalVpeIspSync3AType_e eChSync3AType;
    MHalIspRdmaY2bCfg_t tRdmaY2bCfg;
    MS_U32 u32RdmaHwStartOffsetX;
    MHalVpeIspCrcMode_e eCrcMode;
} MHalVpeIspInputConfig_t;

struct HalVpeIspVideoInfo_s
{
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U32 phyMetaDataAddr[4];
    MS_U32 u32MetaDataSize[4];
    MS_U64 u64MetaInfo;
    MS_U16 au16Reserved[25];
    MS_U16 u16CustomFlag;
    MS_U16 u16FrameIdx;
    MI_SYS_PixelFormat_e eInDataFmt;
    MI_SYS_DataPrecision_e eInDataPrec;
    MHalIspSegPos_e eSegStart;
    MHalIspSegPos_e eSegEnd;
    MI_SYS_CompressMode_e eMHalCompressMode;
    MHalVpeIspCrcMode_e eCrcMode;
};

typedef struct HalVpeIspVideoInfo_s MHalVpeIspVideoInfo_t;

typedef struct
{
    MS_BOOL bDmaPortEn;
    MI_SYS_PixelFormat_e enFormat;
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U64 u64MetaInfo;
    MHalIspCropConfig_t stCropInfo;
    MI_SYS_DataPrecision_e eDataPrec;
    MI_SYS_CompressMode_e eCompressMode;
    MHalVpeIspCrcMode_e eCrcMode;
    MS_U32 u32FrameIdx;
    MHalVpeIspWDMAType_e eWdmaType;
} MHalVpeIspExtDmaBufferConfig_t;

typedef struct
{
    MS_BOOL bDmaPortEn;
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U64 u64MetaInfo;
} MHalVpeIspIrDmaBufferConfig_t;

typedef struct
{
    MHalVpeIspVideoInfo_t stVidInfo;
    MHalVpeIspExtDmaBufferConfig_t stExtDmaCfg;
    MHalVpeIspIrDmaBufferConfig_t stIrDmaCfg;
    MHalVpeIspExtDmaBufferConfig_t stExtDmaCfgHdrOut;
    MHalVpeIspExtDmaBufferConfig_t stExtDmaCfgDnr;
    MHalVpeIspExtDmaBufferConfig_t stExtDmaCfgWdr;
    MHalVpeIspExtDmaBufferConfig_t stExtDmaCfgRgb2Yuv;
} MHalVpeIspProcessConfig_t;

typedef struct
{
    MS_BOOL bEnable;
    MS_U8 u8STAModeMask;
} MHalVpeIspSTAConfig_t;

typedef struct
{
    MS_U32 u32IsoGain;
    MS_U32 u32Shutter;
    MS_U32 u32SensorGain;
    MS_U32 u32IspGain;
    MS_U32 u32CurFPS;
    MS_U32 u32Reserved;
    MS_U32 u32HistDelayIdx;
    MS_U32 u32Reserved1[2];
} MhalVpeIspCus3AParams_t;

typedef struct
{
    MHalVpeBindWdmaID_e eWdmaId;
    MHalIspTopInputMode_e eInput;
} MhalVpeIspGetSnrPadInfo_t;

#endif
