#ifndef _MHAL_DISP_DATATYPE_H_
#define _MHAL_DISP_DATATYPE_H_

#include <linux/types.h>
#include "mhal_cmdq.h"
#include "mhal_common.h"

typedef enum
{
    E_MHAL_DISP_OUTPUT_PAL = 0,
    E_MHAL_DISP_OUTPUT_NTSC = 1,
    E_MHAL_DISP_OUTPUT_960H_PAL = 2,
    E_MHAL_DISP_OUTPUT_960H_NTSC = 3,
    E_MHAL_DISP_OUTPUT_1080P24 = 4,
    E_MHAL_DISP_OUTPUT_1080P25 = 5,
    E_MHAL_DISP_OUTPUT_1080P30 = 6,
    E_MHAL_DISP_OUTPUT_720P50 = 7,
    E_MHAL_DISP_OUTPUT_720P60 = 8,
    E_MHAL_DISP_OUTPUT_1080I50 = 9,
    E_MHAL_DISP_OUTPUT_1080I60 = 10,
    E_MHAL_DISP_OUTPUT_1080P50 = 11,
    E_MHAL_DISP_OUTPUT_1080P60 = 12,
    E_MHAL_DISP_OUTPUT_576P50 = 13,
    E_MHAL_DISP_OUTPUT_480P60 = 14,
    E_MHAL_DISP_OUTPUT_640x480_60 = 15,
    E_MHAL_DISP_OUTPUT_800x600_60 = 16,
    E_MHAL_DISP_OUTPUT_1024x768_60 = 17,
    E_MHAL_DISP_OUTPUT_1280x1024_60 = 18,
    E_MHAL_DISP_OUTPUT_1366x768_60 = 19,
    E_MHAL_DISP_OUTPUT_1440x900_60 = 20,
    E_MHAL_DISP_OUTPUT_1280x800_60 = 21,
    E_MHAL_DISP_OUTPUT_1680x1050_60 = 22,
    E_MHAL_DISP_OUTPUT_1920x2160_30 = 23,
    E_MHAL_DISP_OUTPUT_1600x1200_60 = 24,
    E_MHAL_DISP_OUTPUT_1920x1200_60 = 25,
    E_MHAL_DISP_OUTPUT_2560x1440_30 = 26,
    E_MHAL_DISP_OUTPUT_2560x1600_60 = 27,
    E_MHAL_DISP_OUTPUT_3840x2160_30 = 28,
    E_MHAL_DISP_OUTPUT_3840x2160_60 = 29,
    E_MHAL_DISP_OUTPUT_USER = 30,
    E_MHAL_DISP_OUTPUT_MAX = 31,
} MHAL_DISP_DeviceTiming_e;

typedef enum
{
    E_MHAL_DISP_CSC_MATRIX_BYPASS = 0,
    E_MHAL_DISP_CSC_MATRIX_BT601_TO_BT709 = 1,
    E_MHAL_DISP_CSC_MATRIX_BT709_TO_BT601 = 2,
    E_MHAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC = 3,
    E_MHAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC = 4,
    E_MHAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC = 5,
    E_MHAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC = 6,
    E_MHAL_DISP_CSC_MATRIX_MAX = 7,
} MHAL_DISP_CscMattrix_e;

typedef enum
{
    E_MHAL_DISP_COMPRESS_MODE_NONE = 0,
    E_MHAL_DISP_COMPRESS_MODE_SEG = 1,
    E_MHAL_DISP_COMPRESS_MODE_LINE = 2,
    E_MHAL_DISP_COMPRESS_MODE_FRAME = 3,
    E_MHAL_DISP_COMPRESS_MODE_MAX = 4,
} MHAL_DISP_PixelCompressMode_e;

typedef enum
{
    E_MHAL_DISP_TILE_MODE_NONE = 0,
    E_MHAL_DISP_TILE_MODE_16x16 = 1,
    E_MHAL_DISP_TILE_MODE_16x32 = 2,
    E_MHAL_DISP_TILE_MODE_32x16 = 3,
    E_MHAL_DISP_TILE_MODE_32x32 = 4,
} MHAL_DISP_TileMode_e;

typedef enum
{
    E_MHAL_DISP_ROTATE_NONE = 0,
    E_MHAL_DISP_ROTATE_90 = 1,
    E_MHAL_DISP_ROTATE_180 = 2,
    E_MHAL_DISP_ROTATE_270 = 3,
    E_MHAL_DISP_ROTATE_NUM = 4,
} MHAL_DISP_RorateMode_e;

typedef enum
{
    E_MHAL_DISP_TIMEZONE_UNKONWN = 0,
    E_MHAL_DISP_TIMEZONE_SYNC = 1,
    E_MHAL_DISP_TIMEZONE_BACKPORCH = 2,
    E_MHAL_DISP_TIMEZONE_ACTIVE = 3,
    E_MHAL_DISP_TIMEZONE_FRONTPORCH = 4,
    E_MHAL_DISP_TIMEZONE_NUM = 5,
} MHAL_DISP_TimeZoneType_e;

typedef enum
{
    E_MHAL_DISP_REG_ACCESS_CPU = 0,
    E_MHAL_DISP_REG_ACCESS_CMDQ = 1,
    E_MHAL_DISP_REG_ACCESS_NUM = 2,
} MHAL_DISP_RegAccessType_e;

typedef enum
{
    E_MHAL_DISP_DMA_INPUT_DEVICE_FRONT = 0,
    E_MHAL_DISP_DMA_INPUT_DEVICE_BACK = 1,
    E_MHAL_DISP_DMA_INPUT_NUM = 2,
} MHAL_DISP_DmaInputType_e;

typedef enum
{
    E_MHAL_DISP_DMA_ACCESS_TYPE_IMI = 0,
    E_MHAL_DISP_DMA_ACCESS_TYPE_EMI = 1,
    E_MHAL_DISP_DMA_ACCESS_TYPE_NUM = 2,
} MHAL_DISP_DmaAccessType_e;

typedef enum
{
    E_MHAL_DISP_DMA_OUTPUT_MODE_FRAME = 0,
    E_MHAL_DISP_DMA_OUTPUT_MODE_RING = 1,
    E_MHAL_DISP_DMA_OUTPUT_MODE_NUM = 2,
} MHAL_DISP_DmaOutputMode_e;

struct MHAL_DISP_SyncInfo_s
{
    MS_BOOL bSynm;
    MS_BOOL bIop;
    MS_U8 u8Intfb;
    MS_U16 u16Vact;
    MS_U16 u16Vbb;
    MS_U16 u16Vfb;
    MS_U16 u16Hact;
    MS_U16 u16Hbb;
    MS_U16 u16Hfb;
    MS_U16 u16Hmid;
    MS_U16 u16Bvact;
    MS_U16 u16Bvbb;
    MS_U16 u16Bvfb;
    MS_U16 u16Hpw;
    MS_U16 u16Vpw;
    MS_BOOL bIdv;
    MS_BOOL bIhs;
    MS_BOOL bIvs;
    MS_U32 u32FrameRate;
};

typedef struct MHAL_DISP_SyncInfo_s MHAL_DISP_SyncInfo_t;

typedef struct
{
    MHAL_DISP_DeviceTiming_e eTimeType;
    MHAL_DISP_SyncInfo_t *pstSyncInfo;
} MHAL_DISP_DeviceTimingInfo_t;

typedef struct
{
    MHAL_DISP_CscMattrix_e eCscMatrix;
    MS_U32 u32Luma;
    MS_U32 u32Contrast;
    MS_U32 u32Hue;
    MS_U32 u32Saturation;
} MHAL_DISP_Csc_t;

typedef struct
{
    MHAL_DISP_Csc_t stCsc;
    MS_U32 u32Gain;
    MS_U32 u32Sharpness;
} MHAL_DISP_VgaParam_t;

typedef struct
{
    MHAL_DISP_Csc_t stCsc;
    MS_U32 u32Sharpness;
} MHAL_DISP_HdmiParam_t;

typedef struct
{
    MS_BOOL bEnable;
} MHAL_DISP_CvbsParam_t;

typedef struct
{
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHAL_DISP_VidWinRect_t;

typedef struct
{
    MS_U32 u32Width;
    MS_U32 u32Height;
} MHAL_DISP_VideoLayerSize_t;

typedef struct
{
    MHAL_DISP_VidWinRect_t stVidLayerDispWin;
    MHAL_DISP_VideoLayerSize_t stVidLayerSize;
    MHalPixelFormat_e ePixFormat;
} MHAL_DISP_VideoLayerAttr_t;

typedef struct
{
    MHAL_DISP_VidWinRect_t stDispWin;
    MS_U16 u16SrcWidth;
    MS_U16 u16SrcHeight;
} MHAL_DISP_InputPortAttr_t;

struct MHAL_DISP_VideoFrameData_s
{
    MHalPixelFormat_e ePixelFormat;
    MHAL_DISP_PixelCompressMode_e eCompressMode;
    MHAL_DISP_TileMode_e eTileMode;
    MS_PHYADDR aPhyAddr[3];
    MS_U32 au32Stride[3];
};

typedef struct MHAL_DISP_VideoFrameData_s MHAL_DISP_VideoFrameData_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U16 u16BuffHeight;
    MS_U16 u16BuffStartLine;
    MHAL_DISP_DmaAccessType_e eAccessType;
} MHAL_DISP_RingBufferAttr_t;

typedef struct
{
    MS_S32 (*alloc)(MS_U8 *, MS_U32, long long unsigned int *);
    MS_S32 (*free)(long long unsigned int);
} MHAL_DISP_AllocPhyMem_t;

typedef struct
{
    MHAL_DISP_RorateMode_e enRotate;
} MHAL_DISP_RotateConfig_t;

typedef struct
{
    MS_U32 u32IrqMask;
    MS_U32 u32IrqFlag;
} MHAL_DISP_IRQFlag_t;

typedef struct
{
    MS_U16 u16RedOffset;
    MS_U16 u16GreenOffset;
    MS_U16 u16BlueOffset;
    MS_U16 u16RedColor;
    MS_U16 u16GreenColor;
    MS_U16 u16BlueColor;
} MHAL_DISP_ColorTempeture_t;

typedef struct
{
    MHAL_DISP_Csc_t stCsc;
    MS_U32 u32Sharpness;
} MHAL_DISP_LcdParam_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U16 u16EntryNum;
    MS_U8 *pu8ColorR;
    MS_U8 *pu8ColorG;
    MS_U8 *pu8ColorB;
} MHAL_DISP_GammaParam_t;

typedef struct
{
    MHAL_DISP_TimeZoneType_e enType;
} MHAL_DISP_TimeZone_t;

typedef struct
{
    u16 u16InvalidArea[5];
} MHAL_DISP_TimeZoneConfig_t;

typedef struct
{
    MHAL_DISP_RegAccessType_e enType;
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MHAL_DISP_RegAccessConfig_t;

typedef struct
{
    MS_BOOL bEnable;
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MHAL_DISP_RegFlipConfig_t;

typedef struct
{
    MS_U32 u32WaitType;
    MHAL_CMDQ_CmdqInterface_t *pCmdqInf;
} MHAL_DISP_RegWaitDoneConfig_t;

typedef struct
{
    void *pSrcDevCtx;
    void *pDestDevCtx;
} MHAL_DISP_DmaBindConfig_t;

typedef struct
{
    MHAL_DISP_DmaInputType_e eType;
    MHalPixelFormat_e ePixelFormat;
    MHAL_DISP_PixelCompressMode_e eCompressMode;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHAL_DISP_DmaInputConfig_t;

typedef struct
{
    MHAL_DISP_DmaAccessType_e eAccessType;
    MHAL_DISP_DmaOutputMode_e eMode;
    MHalPixelFormat_e ePixelFormat;
    MHAL_DISP_PixelCompressMode_e eCompressMode;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHAL_DISP_DmaOutputConfig_t;

typedef struct
{
    MHAL_DISP_DmaInputConfig_t stInputCfg;
    MHAL_DISP_DmaOutputConfig_t stOutputCfg;
} MHAL_DISP_DmaAttrConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U64 u64PhyAddr[3];
    MS_U32 u32Stride[3];
    MS_U16 u16RingBuffHeight;
    MS_U16 u16RingStartLine;
    MS_U16 u16FrameIdx;
} MHAL_DISP_DmaBufferAttrConfig_t;

#endif
