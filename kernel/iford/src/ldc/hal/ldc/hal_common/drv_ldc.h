#ifndef _IMPL_LDC_HAL_LDC_HAL_COMMON_DRV_LDC_H_
#define _IMPL_LDC_HAL_LDC_HAL_COMMON_DRV_LDC_H_

#include "mhal_cmdq.h"
#include "mi_common_datatype.h"

typedef void *DRV_LDC_DEV_HANDLE;

typedef void *DRV_LDC_INST_HANDLE;

typedef enum
{
    E_DRV_LDC_WORK_MODE_LDC = 0,
    E_DRV_LDC_WORK_MODE_LDC_LOW_LATENCY = 1,
    E_DRV_LDC_WORK_MODE_LDC_DIRECT = 2,
    E_DRV_LDC_WORK_MODE_EIS = 3,
    E_DRV_LDC_WORK_MODE_LUT = 4,
} DRV_LDC_WORK_MODE_e;

typedef enum
{
    DRV_LDC_OP_MODE_2048PIX = 0,
    DRV_LDC_OP_MODE_1024PIX = 1,
    DRV_LDC_OP_MODE_512PIX = 2,
    DRV_LDC_OP_MODE_256PIX = 3,
    DRV_LDC_OP_MODE_128PIX = 4,
    DRV_LDC_OP_MODE_NUM = 5,
} DRV_LDC_OP_MODE_E;

typedef enum
{
    E_DRV_LDC_RDMA_FMT_YUV420_SEMI_PLANAR = 0,
    E_DRV_LDC_RDMA_FMT_YUV420_PLANAR = 1,
    E_DRV_LDC_RDMA_FMT_ARGB8888 = 2,
    E_DRV_LDC_RDMA_FMT_BGRA8888 = 3,
    E_DRV_LDC_RDMA_FMT_RGBA8888 = 4,
    E_DRV_LDC_RDMA_FMT_GRAY8 = 5,
    E_DRV_LDC_RDMA_FMT_NUM = 6,
} DRV_LDC_RDMA_FMT_e;

typedef enum
{
    E_DRV_LDC_WDMA_FMT_YUV420_SEMI_PLANAR = 0,
    E_DRV_LDC_WDMA_FMT_YUV420_PLANAR = 1,
    E_DRV_LDC_WDMA_FMT_YUV422_PACK = 2,
    E_DRV_LDC_WDMA_FMT_YUV422_SEMI_PLANAR = 3,
    E_DRV_LDC_WDMA_FMT_YUV422_PLANAR = 4,
    E_DRV_LDC_WDMA_FMT_ARGB8888 = 5,
    E_DRV_LDC_WDMA_FMT_BGRA8888 = 6,
    E_DRV_LDC_WDMA_FMT_RGBA8888 = 7,
    E_DRV_LDC_WDMA_FMT_GRAY8 = 8,
    E_DRV_LDC_WDMA_FMT_NUM = 9,
} DRV_LDC_WDMA_FMT_e;

typedef struct
{
    MI_U32 u32Val;
    void *pVal;
} DRV_LDC_PARAM_INIT_T;

typedef struct
{
    MI_U8 u8DeltaBaseX;
    MI_U8 u8DeltaBaseY;
} DRV_LDC_DELTA_T;

typedef struct
{
    MI_U16 u16A;
    MI_U16 u16B;
    MI_U16 u16C;
    MI_U16 u16D;
    MI_U16 u16E;
    MI_U16 u16F;
    MI_U16 u16G;
    MI_U16 u16H;
    MI_U16 u16I;
} DRV_LDC_MATRIX_T;

typedef struct
{
    MI_U8 u8En;
    MI_U8 u8Y0;
    MI_U8 u8U0;
    MI_U8 u8V0;
    MI_U8 u8Y1;
    MI_U8 u8U1;
    MI_U8 u8V1;
    MI_U8 u8Colorbar_w;
} DRV_LDC_PATTERN_GEN_T;

typedef struct
{
    MI_PHY tPhyWeightMapAddr;
    MI_PHY tPhyPosXAddr;
    MI_PHY tPhyPosYAddr;
} DRV_LDC_LUT_T;

typedef struct
{
    MI_U16 u16StiGainsShft;
    MI_U16 u16StiGains;
} DRV_LDC_GAINS_CFG_T;

typedef struct
{
    MI_U16 u16SplitPosX;
    MI_U16 u16SplitEn;
} DRV_LDC_SPLIT_CFG_T;

typedef struct
{
    DRV_LDC_WORK_MODE_e eWorkMode;
    DRV_LDC_RDMA_FMT_e eImgFmt;
    DRV_LDC_OP_MODE_E eOpMode;
    DRV_LDC_LUT_T stLUT;
    DRV_LDC_MATRIX_T stMatrixEIS;
    DRV_LDC_PATTERN_GEN_T stPatternGen;
    MI_U8 u8PlaneNum;
    MI_PHY tPhyImgAddr[6];
    MI_U32 u32ImgPitch[6];
    MI_U32 u32BlockNum;
    MI_U32 u32FrmInCnt;
    MI_BOOL bFrmStart;
    DRV_LDC_DELTA_T stDeltaBase;
    MI_BOOL bOverUvDis;
    MI_BOOL bBoundExtEn;
    MI_BOOL bYOnlyEn;
    MI_PHY tPhyDeltaTblAddr;
    MI_PHY tPhyMaskTblAddr;
    MI_PHY tPhyTileBufAddr;
    MI_U8 u8FrmIdx;
    DRV_LDC_SPLIT_CFG_T stSplitCfg;
    DRV_LDC_GAINS_CFG_T stGainsCfg;
} DRV_LDC_IN_FRM_CONFIG_T;

typedef struct
{
    MI_BOOL bMirror;
    MI_BOOL bFlip;
} DRV_LDC_MIR_FLIP_T;

typedef struct
{
    DRV_LDC_WDMA_FMT_e eFmt;
    MI_U8 u8PlaneNum;
    MI_PHY tPhyAddr[6];
    MI_U32 u32Pitch[6];
    DRV_LDC_MIR_FLIP_T stMirFlip;
    MI_U32 u32Width;
    MI_U32 u32Height;
    DRV_LDC_SPLIT_CFG_T stSplitCfg;
} DRV_LDC_WDMA_CONFIG_T;

typedef struct
{
    MI_U32 u32Min_w;
    MI_U32 u32Max_w;
    MI_U32 u32Min_h;
    MI_U32 u32Max_h;
} DRV_LDC_RESOLUTION_T;

typedef union
{
    DRV_LDC_RESOLUTION_T stInputRes;
    DRV_LDC_RESOLUTION_T stOutputRes;
} DRV_LDC_DEV_CAPABILITY_U;

typedef struct
{
    struct
    {
        MI_U32 u32Tile_src_x : 13;
        MI_U32 u32Tile_rsvd0 : 3;
        MI_U32 u32Tile_src_y : 13;
        MI_U32 u32Tile_rsvd1 : 3;
    } stTileSrc0_t;
    struct
    {
        MI_U32 u32Tile_src_width : 13;
        MI_U32 u32Tile_rsvd0 : 3;
        MI_U32 u32Tile_src_height : 13;
        MI_U32 u32Tile_rsvd1 : 3;
    } stTileSrc1_t;
    struct
    {
        MI_U32 u32Tile_out_x : 13;
        MI_U32 u32Tile_rsvd0 : 3;
        MI_U32 u32Tile_out_y : 13;
        MI_U32 u32Tile_rsvd1 : 3;
    } stTileOutput0_t;
    struct
    {
        MI_U32 u32Tile_ldc_x_outlen : 13;
        MI_U32 u32Tile_rsvd0 : 3;
        MI_U32 u32Tile_ldc_y_outlen : 13;
        MI_U32 u32Tile_rsvd1 : 3;
    } stTileOutput1_t;
    struct
    {
        MI_U32 u32Tile_eis_bound_box_xstart : 13;
        MI_U32 u32Tile_rsvd0 : 3;
        MI_U32 u32Tile_eis_bound_box_ystart : 13;
        MI_U32 u32Tile_rsvd1 : 3;
    } stTileEis_t;
    struct
    {
        MI_U32 u32Tile_height : 13;
        MI_U32 u32Tile_rsvd0 : 3;
        MI_U32 u32Tile_width : 4;
        MI_U32 u32Tile_mode : 3;
        MI_U32 u32Tile_mask_en : 1;
        MI_U32 u32Tile_base_addr_sel : 1;
        MI_U32 u32Tile_frm_buf_ring_dis : 1;
        MI_U32 u32Tile_rsvd1 : 6;
    } stTileTable_t;
    struct
    {
        MI_U32 u32Tile_delta_addr_offset : 22;
        MI_U32 u32Tile_para_num : 10;
    } stTileOffsetTbl_t;
    struct
    {
        MI_U32 u32Tile_release_rd_line_cnt : 13;
        MI_U32 u32Tile_row_last_line : 1;
        MI_U32 u32Tile_rsvd0 : 2;
        MI_U32 u32Tile_release_wr_line_cnt : 16;
    } stTileNum_t;
} DRV_LDC_TILE_INFO_T;

void DRV_LDC_InitKernelModule(void) __attribute__((weak));

void DRV_LDC_DeInitKernelModule(void) __attribute__((weak));

MI_S32 DRV_LDC_CreateDevice(MI_U8 u8DevId, MI_U32 u32ClkRate, DRV_LDC_DEV_HANDLE *ppDevHandle);

MI_S32 DRV_LDC_DestroyDevice(DRV_LDC_DEV_HANDLE pDevHandle);

MI_S32 DRV_LDC_GetDevConfig(DRV_LDC_DEV_HANDLE pDevHandle, MI_U32 eType, void *pvParam);

MI_S32 DRV_LDC_CreateInstance(DRV_LDC_DEV_HANDLE pDevHandle, DRV_LDC_INST_HANDLE *ppInstHandle);

MI_S32 DRV_LDC_DestroyInstance(DRV_LDC_INST_HANDLE pInstHandle);

MI_S32 DRV_LDC_SetFrmAttr(DRV_LDC_INST_HANDLE pInstHandle, DRV_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MI_S32 DRV_LDC_SetWDmaAttr(DRV_LDC_INST_HANDLE pInstHandle, DRV_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MI_S32 DRV_LDC_Trigger(DRV_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MI_S32 DRV_LDC_LdcWaitEvent(DRV_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MI_S32 DRV_LDC_Reset(DRV_LDC_DEV_HANDLE pDevHandle);

MI_S32 DRV_LDC_EnableClock(DRV_LDC_DEV_HANDLE pDevHandle);

MI_S32 DRV_LDC_DisableClock(DRV_LDC_DEV_HANDLE pDevHandle);

MI_S32 DRV_LDC_IsrProc(DRV_LDC_DEV_HANDLE pDevHandle);

#endif
