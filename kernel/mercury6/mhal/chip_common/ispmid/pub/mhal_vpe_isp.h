#ifndef _CHIP_COMMON_ISPMID_PUB_MHAL_VPE_ISP_H_
#define _CHIP_COMMON_ISPMID_PUB_MHAL_VPE_ISP_H_

#include "../../common/mhal_common.h"
#include "../../cmdq_service/drv/pub/mhal_cmdq.h"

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
    E_MHAL_VPE_SENSOR_MAX = 9,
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
    E_MHAL_VPE_BIND_WDMA_MAX = 17,
} MHalVpeBindWdmaID_e;

typedef enum
{
    E_MHAL_AF_ROI_MODE_NORMAL = 0,
    E_MHAL_AF_ROI_MODE_MATRIX = 1,
} MHalVpeAfWinLayout_e;

typedef enum
{
    E_MHAL_ISP_IRQ_WDMA420 = 1,
    E_MHAL_ISP_IRQ_BUSY_FALLING = 2,
} MHalVpeIspIrqMode_e;

typedef enum
{
    E_MHAL_ISP_IRQ_NONE = 0,
    E_MHAL_ISP_IRQ_FRAMEDONE = 1,
    E_MHAL_ISP_IRQ_FRAMEDROP = 2,
    E_MHAL_ISP_IRQ_VSYNC = 4,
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
    E_ISP_SYNC3A_TYPE_1ST_SNR_ONLY = 0x10,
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
} MHalIspTopInputMode_e;

typedef struct
{
    MHalVpeIspRotationType_e enRotType;
} MHalVpeIspRotationConfig_t;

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
    MHalVpeSensorID_e eSensorBind;
    MS_BOOL bForceIspSclAckEnable;
    MHalVpeIspChGroup_e eChGroupID;
    MhalVpeIspSync3AType_e eChSync3AType;
    MS_U32 nHdrBufAddrByMI;
    MS_U32 bEnHdrIMI;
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
    MS_U32 u32StartOffsetX[3];
};

typedef struct HalVpeIspVideoInfo_s MHalVpeIspVideoInfo_t;

typedef struct
{
    MHAL_ISP_DEV DevId;
    MHalVpeIspChannel_e eIspCh;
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
} MHalVpeIspProcessConfig_t;

MS_BOOL MHalVpeCreateIspInstance(const MHalIspAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);
MS_BOOL MHalVpeDestroyIspInstance(void *pCtx);
MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspDbgLevel(void *p);
MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);
MS_BOOL MHalVpeIspGetIrqNum(MHAL_ISP_DEV DevId, unsigned int *piIrqNum);
MS_BOOL MHalVpeIspEnableIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable);
MS_BOOL MHalVpeIspClearIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);
MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);
MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg);
MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);
void MHalVpeIspInputClose(void *pCtx);
MS_BOOL MHalVpeIspConfigAckTie1(void *pCtx, MS_BOOL bEn);
MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap);
MS_BOOL MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer);
MS_S32 MHalIspApiSet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_S32 MHalIspApiGet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);
MS_BOOL MHalVpeIspInit(void);
MS_BOOL MHalVpeIspDeInit(void);

#endif
