#ifndef _MHAL_INCLUDE_ISPMID_MHAL_VPE_ISP_H_
#define _MHAL_INCLUDE_ISPMID_MHAL_VPE_ISP_H_

#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_vpe_common.h"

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
} MHalVpeIspChannel_e;

typedef enum
{
    E_MHAL_VPE_SENSOR_INVALID = 0,
    E_MHAL_VPE_SENSOR0 = 1,
    E_MHAL_VPE_SENSOR1 = 2,
    E_MHAL_VPE_SENSOR2 = 3,
    E_MHAL_VPE_SENSOR3 = 4,
} MHalVpeSensorID_e;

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

typedef struct
{
    MHalVpeIspInputFormat_e enInType;
    MHalPixelFormat_e ePixelFormat;
    MHalDataPrecision_e eDataPrecision;
    MHalPixelCompressMode_e eCompressMode;
    MS_S32 u32Width;
    MS_S32 u32Height;
    MHalVpeTopInputMode_e eInput;
    MHalHDRType_e eHDRMode;
    MS_U32 u323DNRLevel;
    MS_U32 u32DmaFbcEnable;
} MHalVpeIspInputConfig_t;

typedef MHalVideoBufferInfo_t MHalVpeIspVideoInfo_t;

typedef struct
{
    MHalVpeIspChannel_e eIspCh;
    MHalVpeSensorID_e eSensorBind;
    MS_BOOL bForceIspSclAckEnable;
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
    MS_U8 MetaVal[];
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
    MHalVpeSclCropConfig_t stCropInfo;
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

MS_BOOL MHalVpeCreateIspInstance(const MHalAllocPhyMem_t *, const MhalVpeIspCreate_t *, void **);

MS_BOOL MHalVpeDestroyIspInstance(void *);

MS_BOOL MHalVpeIspProcess(void *, MHAL_CMDQ_CmdqInterface_t *, const MHalVpeIspProcessConfig_t *);

MS_BOOL MHalVpeIspDbgLevel(void *);

MS_BOOL MHalVpeIspInputConfig(void *, const MHalVpeIspInputConfig_t *);

MS_BOOL MHalVpeIspRotationConfig(void *, const MHalVpeIspRotationConfig_t *);

MS_BOOL MHalVpeIspGetIrqNum(unsigned int *);

MS_BOOL MHalVpeIspEnableIrq(MHalVpeIspIrqMode_e, unsigned int);

MS_BOOL MHalVpeIspClearIrq(MHalVpeIspIrqMode_e);

MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHalVpeIspIrqMode_e);

MS_BOOL MHalVpeIspGetCaps(void *, MHalVpeIspCap_t *);

MS_BOOL MHalVpeIspAssignMetadataBuffer(void *, MHalMetadataBufferInfo_t *);

MS_BOOL MHalVpeIspNextFramePTS(void *, MHAL_CMDQ_CmdqInterface_t *, MHalFrameInfo_t *);

MS_BOOL MHalVpeIspSnrEarlyInitParam(void *, MhalVpeIspSensorEarlyInitParam_t *);

MS_S32 MHalIspApiSet(unsigned int, unsigned int, unsigned int, void *);

MS_S32 MHalIspApiGet(unsigned int, unsigned int, unsigned int, void *);

MS_BOOL MHalVpeIspInit(void);

MS_BOOL MHalVpeIspDeInit(void);

#endif
