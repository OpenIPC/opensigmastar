#ifndef _MHAL_LDC_H_
#define _MHAL_LDC_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../../../../include/common/mhal_common.h"

typedef void *MHAL_LDC_DEV_HANDLE;

typedef void *MHAL_LDC_INST_HANDLE;

typedef enum
{
    MHAL_LDC_WORK_MODE_LDC = 0,
    MHAL_LDC_WORK_MODE_EIS = 1,
    MHAL_LDC_WORK_MODE_LUT = 2,
} MHAL_LDC_WORK_MODE_E;

typedef enum
{
    MHAL_LDC_OP_MODE_2048PIX = 0,
    MHAL_LDC_OP_MODE_1024PIX = 1,
    MHAL_LDC_OP_MODE_512PIX = 2,
    MHAL_LDC_OP_MODE_256PIX = 3,
    MHAL_LDC_OP_MODE_128PIX = 4,
    MHAL_LDC_OP_MODE_NUM = 5,
} MHAL_LDC_OP_MODE_E;

typedef enum
{
    MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR = 0,
    MHAL_LDC_IMG_FMT_YUV420_PLANAR = 1,
    MHAL_LDC_IMG_FMT_ARGB8888 = 2,
    MHAL_LDC_IMG_FMT_BGRA8888 = 3,
    MHAL_LDC_IMG_FMT_RGBA8888 = 4,
    MHAL_LDC_IMG_FMT_NUM = 5,
} MHAL_LDC_IMG_FMT_E;

typedef enum
{
    MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR = 0,
    MHAL_LDC_WDMA_FMT_YUV420_PLANAR = 1,
    MHAL_LDC_WDMA_FMT_YUV422_PACK = 2,
    MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR = 3,
    MHAL_LDC_WDMA_FMT_YUV422_PLANAR = 4,
    MHAL_LDC_WDMA_FMT_ARGB8888 = 5,
    MHAL_LDC_WDMA_FMT_BGRA8888 = 6,
    MHAL_LDC_WDMA_FMT_RGBA8888 = 7,
    MHAL_LDC_WDMA_FMT_NUM = 8,
} MHAL_LDC_WDMA_FMT_E;

typedef enum
{
    MHAL_LDC_DELTA_TABLE_MODE_GRID = 0,
    MHAL_LDC_DELTA_TABLE_MODE_PER_PIXEL = 1,
    MHAL_LDC_DELTA_TABLE_MODE_ONE_HALF = 2,
    MHAL_LDC_DELTA_TABLE_MODE_ONE_FOURTH = 3,
    MHAL_LDC_DELTA_TABLE_MODE_ONE_EIGHTH = 4,
    MHAL_LDC_DELTA_TABLE_MODE_ONE_SIXTEEN = 5,
} MHAL_LDC_DELTA_TABLE_MODE_E;

typedef enum
{
    MHAL_LDC_DELTA_TABLE_WIDTH_32 = 0,
    MHAL_LDC_DELTA_TABLE_WIDTH_64 = 1,
    MHAL_LDC_DELTA_TABLE_WIDTH_96 = 2,
    MHAL_LDC_DELTA_TABLE_WIDTH_128 = 3,
    MHAL_LDC_DELTA_TABLE_WIDTH_160 = 4,
    MHAL_LDC_DELTA_TABLE_WIDTH_192 = 5,
    MHAL_LDC_DELTA_TABLE_WIDTH_224 = 6,
    MHAL_LDC_DELTA_TABLE_WIDTH_256 = 7,
} MHAL_LDC_DELTA_TABLE_WIDTH_E;

typedef struct
{
    MS_U32 u32Size;
    union
    {
        struct
        {
            MS_U8 u8VersionMajor;
            MS_U8 u8VersionMinor;
            MS_U8 u8Revision;
            MS_U8 u8Step;
        } stVersion;
        MS_U32 u32Version;
    };
} MHAL_LDC_VERSION_T;

typedef struct
{
    MHAL_LDC_VERSION_T stVerCtl;
    MS_U32 u32Val;
} MHAL_LDC_PARAM_INIT_T;

typedef struct
{
    MS_U8 u8XScale;
    MS_U8 u8YScale;
} MHAL_LDC_SCALE_T;

typedef struct
{
    MS_U8 u8DeltaBaseX;
    MS_U8 u8DeltaBaseY;
} MHAL_LDC_DELTA_T;

typedef struct
{
    MS_U16 u16StartX;
    MS_U16 u16StartY;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHAL_LDC_IMAGE_DESC_T;

typedef struct
{
    MHAL_LDC_DELTA_TABLE_MODE_E eMode;
    MHAL_LDC_DELTA_TABLE_WIDTH_E eWidth;
    MS_U16 u16Height;
} MHAL_LDC_DELTA_TABLE_T;

typedef struct
{
    MS_U16 u16A;
    MS_U16 u16B;
    MS_U16 u16C;
    MS_U16 u16D;
    MS_U16 u16E;
    MS_U16 u16F;
    MS_U16 u16G;
    MS_U16 u16H;
    MS_U16 u16I;
} MHAL_LDC_MATRIX_T;

typedef struct
{
    MS_U8 u8En;
    MS_U8 u8Y0;
    MS_U8 u8U0;
    MS_U8 u8V0;
    MS_U8 u8Y1;
    MS_U8 u8U1;
    MS_U8 u8V1;
    MS_U8 u8Colorbar_w;
} MHAL_LDC_PATTERN_GEN_T;

typedef struct
{
    MS_PHY tPhyWeightMapAddr;
    MS_PHY tPhyPosXAddr;
    MS_PHY tPhyPosYAddr;
} MHAL_LDC_LUT_T;

typedef struct
{
    MHAL_LDC_IMAGE_DESC_T stInBlock;
    MHAL_LDC_IMAGE_DESC_T stOutBlock;
    MHAL_LDC_IMAGE_DESC_T stSclBlock;
    MHAL_LDC_SCALE_T stScale;
    MHAL_LDC_DELTA_T stDeltaBase;
    MHAL_LDC_DELTA_TABLE_T stDeltaTable;
    MS_BOOL bOutCropEn;
    MS_BOOL bOverUvDis;
    MS_BOOL bBoundExtEn;
    MS_BOOL bYOnlyEn;
    MS_BOOL bMaskTableEn;
    MS_PHY tPhyPosTblAddr;
    MS_PHY tPhyDeltaTblAddr;
    MS_PHY tPhyMaskTblAddr;
} MHAL_LDC_BLK_CONFIG_T;

typedef struct
{
    MHAL_LDC_WORK_MODE_E eWorkMode;
    MHAL_LDC_IMG_FMT_E eImgFmt;
    MHAL_LDC_OP_MODE_E eOpMode;
    MHAL_LDC_LUT_T stLUT;
    MHAL_LDC_MATRIX_T stMatrixEIS;
    MHAL_LDC_PATTERN_GEN_T stPatternGen;
    MS_U8 u8PlaneNum;
    MS_PHY tPhyImgAddr[3];
    MS_U32 u32ImgPitch[3];
    MS_U32 u32BlockNum;
    MS_U32 u32FrmInCnt;
    MS_BOOL bFrmStart;
} MHAL_LDC_IN_FRM_CONFIG_T;

typedef struct
{
    MS_BOOL bMirror;
    MS_BOOL bFlip;
} MHAL_LDC_MIR_FLIP_T;

typedef struct
{
    MHAL_LDC_WDMA_FMT_E eFmt;
    MS_U8 u8PlaneNum;
    MS_PHY tPhyAddr[3];
    MS_U32 u32Pitch[3];
    MHAL_LDC_MIR_FLIP_T stMirFlip;
    MS_U32 u32Width;
    MS_U32 u32Height;
} MHAL_LDC_WDMA_CONFIG_T;

typedef struct
{
    MHAL_LDC_MATRIX_T stMatrix;
    MS_U8 u8Bri;
    MS_U8 u8ClampMode;
    MS_U8 u8Mode;
    MS_U8 u8YOff;
    MS_U8 u8CbOff;
    MS_U8 u8CrOff;
} MHAL_LDC_CSC_CONFIG_T;

typedef struct
{
    MS_U32 u32Min_w;
    MS_U32 u32Max_w;
    MS_U32 u32Min_h;
    MS_U32 u32Max_h;
} MHAL_LDC_RESOLUTION_T;

typedef union
{
    MHAL_LDC_RESOLUTION_T stInputRes;
    MHAL_LDC_RESOLUTION_T stOutputRes;
} MHAL_LDC_DEV_CAPABILITY_U;

void MHAL_LDC_InitKernelModule(void);

void MHAL_LDC_DeInitKernelModule(void);

MS_S32 MHAL_LDC_CreateDevice(MS_U32 u32DevId, MHAL_LDC_DEV_HANDLE *ppDevHandle);

MS_S32 MHAL_LDC_DestroyDevice(MHAL_LDC_DEV_HANDLE pDevHandle);

MS_S32 MHAL_LDC_GetDevConfig(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, void *pvParam);

MS_S32 MHAL_LDC_GetDevCapability(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, MHAL_LDC_DEV_CAPABILITY_U *pstDevCaps);

MS_S32 MHAL_LDC_CreateInstance(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_LDC_INST_HANDLE *ppInstHandle);

MS_S32 MHAL_LDC_DestroyInstance(MHAL_LDC_INST_HANDLE pInstHandle);

MS_S32 MHAL_LDC_SetFrmAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_SetBlkAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_BLK_CONFIG_T *pstBlkCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_SetWDmaAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_SetBlkFence(MHAL_LDC_INST_HANDLE pInstHandle, MS_U32 u32Fence);

MS_S32 MHAL_LDC_Trigger(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_Reset(MHAL_LDC_INST_HANDLE pInstHandle);

MS_S32 MHAL_LDC_Disable(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_ClearIrq(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_IsrProc(MHAL_LDC_DEV_HANDLE pDevHandle);

#endif
