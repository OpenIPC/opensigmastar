#ifndef _MHAL_LDC_H_
#define _MHAL_LDC_H_

#include "mhal_cmdq.h"
#include "mhal_common.h"

typedef void *MHAL_LDC_DEV_HANDLE;

typedef void *MHAL_LDC_INST_HANDLE;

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
    MHAL_LDC_IMG_FMT_NUM = 2,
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
    MHAL_LDC_WDMA_FMT_NUM = 7,
} MHAL_LDC_WDMA_FMT_E;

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
    MHAL_LDC_IMAGE_DESC_T stInBlock;
    MHAL_LDC_IMAGE_DESC_T stOutBlock;
    MHAL_LDC_IMAGE_DESC_T stSclBlock;
    MHAL_LDC_SCALE_T stScale;
    MHAL_LDC_DELTA_T stDeltaBase;
    MS_BOOL bOutCropEn;
    MS_PHY tPhyPosTblAddr;
    MS_PHY tPhyDeltaTblAddr;
    MS_PHY tPhyMaskTblAddr;
} MHAL_LDC_BLK_CONFIG_T;

typedef struct
{
    MHAL_LDC_IMG_FMT_E eImgFmt;
    MHAL_LDC_OP_MODE_E eOpMode;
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

MS_S32 MHAL_LDC_CreateDevice(MS_U32 u32DevId, MHAL_LDC_DEV_HANDLE *ppDevHandle);

MS_S32 MHAL_LDC_DestroyDevice(MHAL_LDC_DEV_HANDLE pDevHandle);

MS_S32 MHAL_LDC_GetDevConfig(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, void *pvParam);

MS_S32 MHAL_LDC_CreateInstance(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_LDC_INST_HANDLE *ppInstHandle);

MS_S32 MHAL_LDC_DestroyInstance(MHAL_LDC_INST_HANDLE pInstHandle);

MS_S32 MHAL_LDC_SetFrmAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_SetBlkAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_BLK_CONFIG_T *pstBlkCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_SetWDmaAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_SetBlkFence(MHAL_LDC_INST_HANDLE pInstHandle, MS_U32 u32Fence);

MS_S32 MHAL_LDC_Trigger(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MS_S32 MHAL_LDC_ReTrigger(MHAL_LDC_INST_HANDLE pInstHandle);

MS_S32 MHAL_LDC_IsrProc(MHAL_LDC_DEV_HANDLE pDevHandle);

#endif
