#ifndef _MHAL_VPE_ISP_H_
#define _MHAL_VPE_ISP_H_

#include "../../chip_common/cmdq/drv/pub/mhal_cmdq.h"
#include "../../chip_common/common/mhal_common.h"
#include "../common/mhal_common.h"
#include "cam_os_wrapper.h"

typedef MS_U32 MHAL_ISP_DEV;

typedef enum
{
    E_MHAL_ISP_INPUT_YUV420 = 0,
    E_MHAL_ISP_INPUT_YUV422 = 1,
    E_MHAL_ISP_INPUT_RGBIR_IR = 2,
    E_MHAL_ISP_INPUT_RGBIR_YUV = 3,
    E_MHAL_ISP_INPUT_TYPE = 4,
} MHalVpeIspInputFormat_e;

typedef enum
{
    E_MHAL_VPE_ISP_CH_INVALID = 0,
    E_MHAL_VPE_ISP_CH0 = 1,
    E_MHAL_VPE_ISP_CH1 = 2,
    E_MHAL_VPE_ISP_CH2 = 3,
    E_MHAL_VPE_ISP_CH3 = 4,
    E_MHAL_VPE_ISP_CH4 = 5,
    E_MHAL_VPE_ISP_CH5 = 6,
    E_MHAL_VPE_ISP_CH6 = 7,
    E_MHAL_VPE_ISP_CH7 = 8,
    E_MHAL_VPE_ISP_CH8 = 9,
    E_MHAL_VPE_ISP_CH9 = 10,
    E_MHAL_VPE_ISP_CH10 = 11,
    E_MHAL_VPE_ISP_CH11 = 12,
    E_MHAL_VPE_ISP_CH12 = 13,
    E_MHAL_VPE_ISP_CH13 = 14,
    E_MHAL_VPE_ISP_CH14 = 15,
    E_MHAL_VPE_ISP_CH15 = 16,
    E_MHAL_VPE_ISP_CH_MAX = 17,
} MHalVpeIspChannel_e;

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
    E_MHAL_AF_ROI_MODE_NORMAL = 0,
    E_MHAL_AF_ROI_MODE_MATRIX = 1,
} MHalVpeAfWinLayout_e;

typedef enum
{
    E_MHAL_ISP_IRQ_WDMA420 = 1,
    E_MHAL_ISP_IRQ_DSP_SEG1 = 2,
    E_MHAL_ISP_IRQ_DSP_SEG2 = 4,
    E_MHAL_ISP_IRQ_DSP_SEG3 = 8,
    E_MHAL_ISP_IRQ_DSP_SEG4 = 16,
} MHalVpeIspIrqMode_e;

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
    E_ISP_INIT_DEINIT = 0,
    E_ISP_INIT_BY_CREATE = 1,
    E_ISP_INIT_TYPE = 2,
} DrvIspInitType_e;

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
    E_MHAL_ISP_INPUT_MODE_REALTIME_MULTICAM_MODE = 5,
} MHalIspTopInputMode_e;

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
    E_MHAL_ISP_WDMA_ISPOUT = 0,
    E_MHAL_ISP_WDMA_HDROUT = 1,
    E_MHAL_ISP_WDMA_BF_3DNR = 2,
    E_MHAL_ISP_WDMA_BF_WDR = 3,
    E_MHAL_ISP_WDMA_BF_RGB2YUV = 4,
    E_MHAL_ISP_WDMA_MAX = 5,
} MHalExtWdmaNode_e;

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

typedef struct
{
    MHalVpeIspRotationType_e enRotType;
    u32 u32MaxFps;
    u32 u32ExtraEn;
} MHalVpeIspRotationConfig_t;

typedef struct
{
    MHAL_ISP_DEV u32DevId;
    u32 u32Channel;
    u32 u32Width;
    u32 u32Height;
    MHalPixelFormat_e ePixelFmt;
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
    MHalPixelFormat_e ePixelFormat;
    MHalDataPrecision_e eDataPrecision;
    MHalPixelCompressMode_e eCompressMode;
    MS_S32 u32Width;
    MS_S32 u32Height;
    MHalIspTopInputMode_e eInput;
    MHalHDRType_e eHDRMode;
    MS_U32 u323DNRLevel;
    MS_U32 u32DmaFbcEnable;
    MHalVpeBindWdmaID_e eBindWdma;
    MS_BOOL bForceIspSclAckEnable;
    MHalIspRdmaY2bCfg_t tRdmaY2bCfg;
    MS_U32 u32RdmaHwStartOffsetX;
    MHalCrcMode_e eCrcMode;
} MHalVpeIspInputConfig_t;

struct HalVpeIspVideoInfo_s
{
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U64 u64MetaInfo;
    MS_U64 u64PhyEndAddr[3];
    MS_U64 u64PhyRingStartAddr[3];
    MS_U16 u16RingBufHeight;
    MS_U16 u16FrameIdx;
    MS_U16 u16RingBufStartLine;
    MHalPixelFormat_e eInDataFmt;
    MHalDataPrecision_e eInDataPrec;
    MHalIspSegPos_e eSegStart;
    MHalIspSegPos_e eSegEnd;
    MHalPixelCompressMode_e eMHalCompressMode;
    MHalCrcMode_e eCrcMode;
};

typedef struct HalVpeIspVideoInfo_s MHalVpeIspVideoInfo_t;

typedef struct
{
    MHAL_ISP_DEV DevId;
    MHalVpeIspChannel_e eIspCh;
    MHalVpeSensorID_e eSensorBind;
    MHalVpeIspChGroup_e eChGroupID;
    MhalVpeIspSync3AType_e eChSync3AType;
} MhalVpeIspCreate_t;

typedef struct
{
    MS_U32 u32StartX;
    MS_U32 u32StartY;
    MS_U32 u32EndX;
    MS_U32 u32EndY;
} MHalVpeAfWinPosition_t;

typedef struct
{
    MS_U32 u32MetadataBufferSize;
} MHalVpeIspCap_t;

struct MHalMetadataBufferInfo_s
{
    MS_U16 MetadataType;
    MHalVpeAfWinLayout_e eWinLayout;
    MS_U16 u16WinBlockNumX;
    MS_U16 u16WinBlockNumY;
    MHalVpeAfWinPosition_t stWinPos[16];
    MS_U8 MetaVal[0];
};

typedef struct MHalMetadataBufferInfo_s MHalMetadataBufferInfo_t;

struct MHalFrameInfo_s
{
    MS_U64 u64NextPTS;
};

typedef struct MHalFrameInfo_s MHalFrameInfo_t;

typedef struct
{
    MS_U32 u32Revision;
    MS_U32 u32Size;
    MS_U8 u8Data[64];
} MhalVpeIspSensorEarlyInitParam_t;

typedef struct
{
    MS_BOOL bDmaPortEn;
    MHalPixelFormat_e enFormat;
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U64 u64MetaInfo;
    MHalIspCropConfig_t stCropInfo;
    MHalDataPrecision_e eDataPrec;
    MHalPixelCompressMode_e eCompressMode;
    MHalCrcMode_e eCrcMode;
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
    MHalIspWaitDoneNode_e eWaitNode;
    MHalIspSegPos_e eSegStart;
    MHalIspSegPos_e eSegEnd;
} MHalVpeIspProcWaitDoneInfo_t;

MS_BOOL MHalVpeCreateIspInstance(const MHalIspAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);

MS_BOOL MHalVpeDestroyIspInstance(void *pCtx);

MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);

MS_BOOL MHalVpeIspProcessWaitDone(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcWaitDoneInfo_t *pstEventInfo);

MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);

void MHalVpeIspInputClose(void *pCtx);

MS_BOOL MHalVpeIspConfigAckTie1(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_BOOL bEn);

MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);

MS_BOOL MHalVpeIspDatagenConfig(void *pCtx, MHalVpeIspDatagenConfig_t *pCfg);

MS_BOOL MHalVpeIspGetIrqNum(MHAL_ISP_DEV DevId, unsigned int *piIrqNum);

MS_BOOL MHalVpeIspEnableIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable);

MS_BOOL MHalVpeIspClearIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);

MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);

MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);

MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);

MS_S32 MHalIspApiSet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);

MS_S32 MHalIspApiGet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);

MS_BOOL MHalVpeIspInit(MHAL_ISP_DEV DevId);

MS_BOOL MHalVpeIspDeInit(MHAL_ISP_DEV DevId);

#endif
