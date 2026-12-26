#include "hal_math.h"
#include "hal_vcodec_common.h"
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "drv_venc50_common.h"
#include "drv_venc_ctx.h"
#include "drv_venc_dev.h"
#include "drv_venc_rc.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "drv_venc_ctx.c"

#define DRV_VENC_BUF_NAME_LEN      32
#define DRV_VENC_HEADER_SIZE       0x1000
#define DRV_VENC_RISCV_FRAME_SIZE  0x100
#define DRV_VENC_ALG_LUT_SIZE      0x200
#define DRV_VENC_SCALING_LIST_SIZE 0x180
#define DRV_VENC_RC_CFG_OUT_SIZE   0x2800
#define DRV_VENC_REG_MAP_SIZE      0x10c0
#define DRV_VENC_TASK_NUM          2
#define DRV_VENC_BSP_RING_NUM      2
#define DRV_VENC_BSP_TAIL_MARGIN   0x2800
#define DRV_VENC_SAD_PIC_NUM       4
#define DRV_VENC_SCDN_MIN_SIZE     64
#define DRV_VENC_SCDN_MAX_SCALE    16
#define DRV_VENC_SCDN_MAX_WIDTH    2048
#define DRV_VENC_DDA_LINE_WIDTH    1024
#define DRV_VENC_LINE_BUF_WIDTH    2048
#define DRV_VENC_LTR_UV_RATIO      50
#define DRV_VENC_CMD_SLOT_NUM      6
#define DRV_VENC_CMD_SLOT_SIZE     (sizeof(ST_HAL_FRAME_PARAM) + sizeof(ST_HAL_SEQ_PARAM))
#define DRV_VENC_MBX_BANK          0x1a64
#define DRV_VENC_MBX_EXTRA_CMD     6
#define DRV_VENC_EXTRA_CMD_WAIT_MS 2000

#define DRV_VENC_ALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))
#define DRV_VENC_MIN_BUF(size)      ((size) < 0x2000 ? 0x2000 : (size))
#define DRV_VENC_BUF_SIZE(size)     DRV_VENC_MIN_BUF(DRV_VENC_ALIGN(size, 64))

#define DRV_VENC_FLUSH(cb, addr, size) \
    do                                 \
    {                                  \
        if ((cb) != NULL)              \
        {                              \
            (cb)((addr), (size));      \
        }                              \
        else                           \
        {                              \
            CamOsMemFlush((addr), (size)); \
        }                              \
    } while (0)

extern uint32 g_u32TmvpEnable;

static const uint8 g_u8AvcMatrix4x4HwScanOrder[10] = {
    0, 1, 2, 3, 5,
    6, 7, 10, 11, 15,
};

static const uint8 g_u8AvcMatrix8x8HwScanOrder[36] = {
    0, 1, 2, 3, 4, 5, 6, 7,
    9, 10, 11, 12, 13, 14, 15, 18,
    19, 20, 21, 22, 23, 27, 28, 29,
    30, 31, 36, 37, 38, 39, 45, 46,
    47, 54, 55, 63,
};

static uint8 g_u8AvcScalingListIntra4x4Luma[16] = {
    16, 16, 20, 28,
    16, 20, 28, 32,
    20, 28, 32, 37,
    28, 32, 37, 42,
};

static uint8 g_u8AvcScalingListIntra4x4Chroma[16] = {
    16, 16, 20, 28,
    16, 20, 28, 32,
    20, 28, 32, 37,
    28, 32, 37, 42,
};

static uint8 g_u8AvcScalingListInter4x4Luma[16] = {
    16, 16, 20, 24,
    16, 20, 24, 27,
    20, 24, 27, 30,
    24, 27, 30, 34,
};

static uint8 g_u8AvcScalingListInter4x4Chroma[16] = {
    16, 16, 20, 24,
    16, 20, 24, 27,
    20, 24, 27, 30,
    24, 27, 30, 34,
};

static uint8 g_u8AvcScalingListIntra8x8Luma[64] = {
    10, 12, 14, 16, 18, 23, 25, 27,
    12, 13, 16, 18, 23, 25, 27, 29,
    14, 16, 18, 23, 25, 27, 29, 31,
    16, 18, 23, 25, 27, 29, 31, 33,
    18, 23, 25, 27, 29, 31, 33, 36,
    23, 25, 27, 29, 31, 33, 36, 38,
    25, 27, 29, 31, 33, 36, 38, 40,
    27, 29, 31, 33, 36, 38, 40, 42,
};

static uint8 g_u8AvcScalingListInter8x8Luma[64] = {
    11, 13, 15, 17, 19, 21, 22, 24,
    13, 13, 17, 19, 21, 22, 24, 25,
    15, 17, 19, 21, 22, 24, 25, 27,
    17, 19, 21, 22, 24, 25, 27, 28,
    19, 21, 22, 24, 25, 27, 28, 30,
    21, 22, 24, 25, 27, 28, 30, 32,
    22, 24, 25, 27, 28, 30, 32, 33,
    24, 25, 27, 28, 30, 32, 33, 35,
};

static const uint8 g_u8HevcMatrix4x4HwScanOrder[10] = {
    0, 1, 2, 3, 5,
    6, 7, 10, 11, 15,
};

static const uint8 g_u8HevcMatrix8x8HwScanOrder[36] = {
    0, 1, 2, 3, 4, 5, 6, 7,
    9, 10, 11, 12, 13, 14, 15, 18,
    19, 20, 21, 22, 23, 27, 28, 29,
    30, 31, 36, 37, 38, 39, 45, 46,
    47, 54, 55, 63,
};

static uint8 g_u8HevcScalingListIntra4x4[16] = {
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
};

static uint8 g_u8HevcScalingListInter4x4[16] = {
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
};

static uint8 g_u8HevcScalingListIntra8x8[64] = {
    16, 16, 16, 16, 17, 18, 21, 24,
    16, 16, 16, 16, 17, 19, 22, 25,
    16, 16, 17, 18, 20, 22, 25, 29,
    16, 16, 18, 21, 24, 27, 31, 36,
    17, 17, 20, 24, 30, 35, 41, 47,
    18, 19, 22, 27, 35, 44, 54, 65,
    21, 22, 25, 31, 41, 54, 70, 88,
    24, 25, 29, 36, 47, 65, 88, 115,
};

static uint8 g_u8HevcScalingListInter8x8[64] = {
    16, 16, 16, 16, 17, 18, 20, 24,
    16, 16, 16, 17, 18, 20, 24, 25,
    16, 16, 17, 18, 20, 24, 25, 28,
    16, 17, 18, 40, 24, 25, 28, 33,
    17, 18, 20, 24, 25, 28, 33, 41,
    18, 20, 24, 25, 28, 33, 41, 54,
    20, 24, 25, 28, 33, 41, 54, 71,
    24, 25, 28, 33, 41, 54, 71, 91,
};

static uint8 g_u8HevcScalingListIntra16x16[64] = {
    16, 16, 16, 17, 19, 22, 25, 29,
    16, 17, 18, 20, 22, 25, 29, 36,
    16, 18, 21, 24, 27, 31, 36, 47,
    17, 20, 24, 30, 35, 41, 47, 65,
    19, 22, 27, 35, 44, 54, 65, 88,
    22, 25, 31, 41, 54, 70, 88, 115,
    25, 29, 36, 47, 65, 88, 115, 140,
    29, 36, 47, 65, 88, 115, 140, 180,
};

static uint8 g_u8HevcScalingListInter16x16[64] = {
    16, 24, 27, 31, 36, 47, 65, 88,
    24, 30, 35, 41, 47, 65, 88, 115,
    27, 35, 44, 54, 65, 88, 115, 150,
    31, 41, 54, 70, 88, 115, 150, 200,
    36, 47, 65, 88, 115, 150, 200, 220,
    47, 65, 88, 115, 150, 200, 220, 230,
    65, 88, 115, 150, 200, 220, 230, 240,
    88, 115, 150, 200, 220, 230, 240, 255,
};

static E_CODEC_RET _DRV_VENC_CTX_WaitTopRiscCmdEnd(ST_TOP_RISC_EXTRA_CMD_WITH_ARM *pstExtraCmd)
{
    CamOsTimespec_t stStart, stNow;

    CamOsGetMonotonicTime(&stStart);
    while (1)
    {
        CamOsGetMonotonicTime(&stNow);
        pstExtraCmd->u32Val = VENC_REG_READ(DRV_VENC_MBX_BANK, DRV_VENC_MBX_EXTRA_CMD);
        if (!pstExtraCmd->u8ExtraCmdVaild)
        {
            return E_CODEC_RET_SUCCESS;
        }
        if (CamOsTimeDiff(&stStart, &stNow, CAM_OS_TIME_DIFF_MS) >= DRV_VENC_EXTRA_CMD_WAIT_MS)
        {
            return E_CODEC_RET_FAIL;
        }
        CamOsUsSleep(100);
    }
}

int DRV_VENC_CTX_TriggerTopRiscCmd(DRV_VENC_CTX_S_t *pstCtx, E_TOP_RISC_CMD eCmd)
{
    DRV_VENC_DEV_S_t       *pstDrvVencDev = pstCtx->pDrvVencDev;
    E_CODEC_RET             eRet          = E_CODEC_RET_SUCCESS;
    void                   *pCmdBufferAddr;
    ST_TOP_RISC_INIT_PARAM *pstInitParam = &pstDrvVencDev->stInitParam;

    pstCtx->stFrameParam.eTopRiscCmd = eCmd;
    pstCtx->stFrameParam.u8CtxId     = pstCtx->u8CtxId;
    if (eCmd == E_TOP_RISC_CMD_ENCODE_FRAME)
    {
        if (!DRV_VENC_DEV_CheckCmdNextWrPtrValid(pstDrvVencDev))
        {
            HAL_VCODEC_COMMON_VenLogOut("%s %d, ctx%u ecmd%u fail\n", __func__, 250, pstCtx->u8CtxId, eCmd);
            return E_CODEC_RET_FAIL;
        }
        pCmdBufferAddr = pstInitParam->stTopRiscCmdBuf.pVirtAddr + (uint8)(pstDrvVencDev->u8TopRiscWrPtr % DRV_VENC_CMD_SLOT_NUM) * DRV_VENC_CMD_SLOT_SIZE;
        if (pstCtx->stSeqParam.stPartialUpdate.eBitFlag != E_HAL_PART_UPDATE_FRAME)
        {
            pstCtx->stFrameParam.u8UpdateSeqParam = 1;
            CamOsMemcpy(pCmdBufferAddr, &pstCtx->stFrameParam, sizeof(ST_HAL_FRAME_PARAM));
            CamOsMemcpy(pCmdBufferAddr + sizeof(ST_HAL_FRAME_PARAM), &pstCtx->stSeqParam, sizeof(ST_HAL_SEQ_PARAM));
            VENC_MEM_FLUSH(pstDrvVencDev, pCmdBufferAddr, DRV_VENC_CMD_SLOT_SIZE);
        }
        else
        {
            pstCtx->stFrameParam.u8UpdateSeqParam = 0;
            CamOsMemcpy(pCmdBufferAddr, &pstCtx->stFrameParam, sizeof(ST_HAL_FRAME_PARAM));
            VENC_MEM_FLUSH(pstDrvVencDev, pCmdBufferAddr, sizeof(ST_HAL_FRAME_PARAM));
        }
        DRV_VENC_DEV_UpdateCmdWrPtr(pstDrvVencDev);
        DRV_VENC_DEV_TriggerIsr();
    }
    else if (eCmd == E_TOP_RISC_CMD_CREATE_INST || eCmd == E_TOP_RISC_CMD_DESTROY_INST || eCmd == E_TOP_RISC_CMD_UPDATE_RCPARA || eCmd == E_TOP_RISC_CMD_DUMP_RCPARA)
    {
        ST_TOP_RISC_EXTRA_CMD_WITH_ARM stExtraCmd;

        pCmdBufferAddr = pstInitParam->stTopRiscInitCmdBuf.pVirtAddr;
        if (_DRV_VENC_CTX_WaitTopRiscCmdEnd(&stExtraCmd) != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d; ctx %u cmd %d wait timeout 1\n", __func__, 286, pstCtx->u8CtxId, eCmd);
            return E_CODEC_RET_FAIL;
        }
        stExtraCmd.u8ExtraCmdVaild = 1;
        pstCtx->stSeqParam.eVencEngType = pstCtx->eVencEngType;
        CamOsMemcpy(pCmdBufferAddr, &pstCtx->stFrameParam, sizeof(ST_HAL_FRAME_PARAM));
        CamOsMemcpy(pCmdBufferAddr + sizeof(ST_HAL_FRAME_PARAM), &pstCtx->stSeqParam, sizeof(ST_HAL_SEQ_PARAM));
        VENC_REG_WRITE(DRV_VENC_MBX_BANK, DRV_VENC_MBX_EXTRA_CMD, stExtraCmd.u32Val);
        DRV_VENC_DEV_TriggerIsr();
        if (_DRV_VENC_CTX_WaitTopRiscCmdEnd(&stExtraCmd) != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d; ctx %u cmd %d wait timeout 2\n", __func__, 308, pstCtx->u8CtxId, eCmd);
            return E_CODEC_RET_FAIL;
        }
    }
    return eRet;
}

static uint32 _DRV_VENC_CTX_GenAvcScalingList(ST_HAL_SEQ_PARAM *pstSeqParam)
{
    ST_HAL_SCALING_LIST_INFO *pstScalingListInfo    = &pstSeqParam->stScalingListInfo;
    uint8                    *pu8InverseScalingList = pstSeqParam->stScalingListBuf.pVirtAddr;
    uint8                    *pu8ForwardScalingList = pu8InverseScalingList + 112;
    uint8                     u8Data;
    int                       i;

    if (pstScalingListInfo->u8UserScalinglistEn != 1)
    {
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_luma, g_u8AvcScalingListIntra4x4Luma, sizeof(g_u8AvcScalingListIntra4x4Luma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_luma, g_u8AvcScalingListInter4x4Luma, sizeof(g_u8AvcScalingListInter4x4Luma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_chroma, g_u8AvcScalingListIntra4x4Chroma, sizeof(g_u8AvcScalingListIntra4x4Chroma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_chroma, g_u8AvcScalingListInter4x4Chroma, sizeof(g_u8AvcScalingListInter4x4Chroma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra8x8_luma, g_u8AvcScalingListIntra8x8Luma, sizeof(g_u8AvcScalingListIntra8x8Luma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter8x8_luma, g_u8AvcScalingListInter8x8Luma, sizeof(g_u8AvcScalingListInter8x8Luma));
    }
    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra8x8_luma[g_u8AvcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter8x8_luma[g_u8AvcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_luma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_luma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_chroma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_chroma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstSeqParam->stScalingListBuf.pVirtAddr, pstSeqParam->stScalingListBuf.u32Size);
    return E_CODEC_RET_SUCCESS;
}

static uint32 _DRV_VENC_CTX_GenHevcScalingList(ST_HAL_SEQ_PARAM *pstSeqParam)
{
    ST_HAL_SCALING_LIST_INFO *pstScalingListInfo    = &pstSeqParam->stScalingListInfo;
    uint8                    *pu8InverseScalingList = pstSeqParam->stScalingListBuf.pVirtAddr;
    uint8                    *pu8ForwardScalingList = pu8InverseScalingList + 164;
    uint8                     u8Data;
    int                       i;

    if (pstScalingListInfo->u8UserScalinglistEn != 1)
    {
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_luma, g_u8HevcScalingListIntra4x4, sizeof(g_u8HevcScalingListIntra4x4));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_luma, g_u8HevcScalingListInter4x4, sizeof(g_u8HevcScalingListInter4x4));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra8x8_luma, g_u8HevcScalingListIntra8x8, sizeof(g_u8HevcScalingListIntra8x8));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter8x8_luma, g_u8HevcScalingListInter8x8, sizeof(g_u8HevcScalingListInter8x8));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra16x16_32x32, g_u8HevcScalingListIntra16x16, sizeof(g_u8HevcScalingListIntra16x16));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter16x16_32x32, g_u8HevcScalingListInter16x16, sizeof(g_u8HevcScalingListInter16x16));
    }
    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra8x8_luma[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter8x8_luma[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_luma[g_u8HevcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_luma[g_u8HevcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra16x16_32x32[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter16x16_32x32[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList = 2048 / u8Data;
        *pu8ForwardScalingList = u8Data;
        pu8InverseScalingList++;
        pu8ForwardScalingList++;
    }
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstSeqParam->stScalingListBuf.pVirtAddr, pstSeqParam->stScalingListBuf.u32Size);
    return E_CODEC_RET_SUCCESS;
}

static int _DRV_VENC_CTX_SetBspRingEntry(DRV_VENC_CTX_S_t *pstCtx, ST_BSP_RING_INFO *pstBspInfo, ST_VENC_BUF *pstBuf)
{
    ST_VENC_BUF       *pstEntryBuf = &pstBspInfo->stEntryBuffer;
    ST_BSP_RING_ENTRY *pstBspRingEntry;

    if (pstBuf->pVirtAddr == NULL)
    {
        return E_CODEC_RET_SUCCESS;
    }
    pstBspRingEntry = pstEntryBuf->pVirtAddr;
    if (pstBspRingEntry == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("flush bsp ring entry vir addr == 0x%x\n", pstBspRingEntry);
        return E_CODEC_RET_FAIL;
    }
    DRV_VENC_FLUSH(pstCtx->stSeqParam.funcFlushCacheCb, pstBspRingEntry, sizeof(ST_BSP_RING_ENTRY));
    if (pstBspRingEntry->u32ReadPtr == 0 && pstBspRingEntry->u32WritePtr == 0)
    {
        pstBspInfo->u64BaseAddr    = pstBuf->u64PhyAddr;
        pstBspInfo->u32RingBufSize = pstBuf->u32Size;
        pstBspInfo->u64EndAddr     = pstBspInfo->u64BaseAddr + pstBuf->u32Size;
        pstBspInfo->pVirBaseAddr   = pstBuf->pVirtAddr;
        pstBspInfo->pVirEndAddr    = pstBuf->pVirtAddr + pstBuf->u32Size;
        pstBspInfo->u32WriteOffset = 0;
        pstBspInfo->u32ReadOffset  = pstBuf->u32Size - 16;
        if (pstCtx->stSeqParam.bUtTestBspWptRing)
        {
            pstBspInfo->u32WriteOffset = pstBuf->u32Size / 2;
            pstBspInfo->u32ReadOffset  = pstBuf->u32Size / 2 - 16;
        }
        pstBspRingEntry->u64BaseAddr = pstBuf->u64PhyAddr;
        pstBspRingEntry->u32Size     = pstBuf->u32Size;
        pstBspRingEntry->u32ReadPtr  = pstBspInfo->u32ReadOffset;
        pstBspRingEntry->u32WritePtr = pstBspInfo->u32WriteOffset;
        DRV_VENC_FLUSH(pstCtx->stSeqParam.funcFlushCacheCb, pstEntryBuf->pVirtAddr, sizeof(ST_BSP_RING_ENTRY));
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_CTX_UpdateBspRingReadPtr(DRV_VENC_CTX_S_t *pstCtx, u64 u64PhyAddr, u32 u32Size)
{
    E_CODEC_RET        eRet = E_CODEC_RET_SUCCESS;
    ST_BSP_RING_INFO  *pstBspInfo;
    ST_VENC_BUF       *pstEntryBuf;
    ST_BSP_RING_ENTRY *pstBspRingEntry;
    ST_HAL_SEQ_PARAM  *pstSeqParam = &pstCtx->stSeqParam;
    u32                u32Offset;

    if (pstCtx->u8UseTmpBspRing && !pstCtx->u8IsTmpBspRingEmpty)
    {
        pstBspInfo      = &pstSeqParam->stBspRingInfo[1];
        pstEntryBuf     = &pstBspInfo->stEntryBuffer;
        pstBspRingEntry = pstEntryBuf->pVirtAddr;
        DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstBspRingEntry, pstEntryBuf->u32Size);
        u32Offset = pstBspInfo->u32ReadOffset + 16;
        if (u32Offset >= pstBspInfo->u32RingBufSize)
        {
            u32Offset -= pstBspInfo->u32RingBufSize;
        }
        if (pstBspRingEntry->u32WritePtr == u32Offset)
        {
            pstCtx->u8IsTmpBspRingEmpty = 1;
            pstBspInfo                  = &pstSeqParam->stBspRingInfo[0];
        }
    }
    else
    {
        pstBspInfo = &pstSeqParam->stBspRingInfo[0];
    }
    pstEntryBuf = &pstBspInfo->stEntryBuffer;
    pstBspRingEntry             = pstEntryBuf->pVirtAddr;
    u32Offset   = pstBspInfo->u32ReadOffset + 16;
    if (u32Offset >= pstBspInfo->u32RingBufSize)
    {
        u32Offset -= pstBspInfo->u32RingBufSize;
    }
    else if (u32Offset > pstBspInfo->u32RingBufSize - DRV_VENC_BSP_TAIL_MARGIN)
    {
        pstBspInfo->u32ReadOffset = pstBspInfo->u32RingBufSize - 16;
        u32Offset                 = 0;
    }
    if (u64PhyAddr != pstBspInfo->u64BaseAddr + u32Offset)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] ctx%d: bsp read ptr params 0x%llx != (0x%llx + 0x%x)\n", __func__, 566, pstCtx->u8CtxId, u64PhyAddr, pstBspInfo->u64BaseAddr, u32Offset);
        return E_CODEC_RET_FAIL;
    }
    pstBspInfo->u32ReadOffset += DRV_VENC_ALIGN(u32Size, 16);
    if (pstBspInfo->u32ReadOffset >= pstBspInfo->u32RingBufSize)
    {
        pstBspInfo->u32ReadOffset -= pstBspInfo->u32RingBufSize;
    }
    pstBspRingEntry             = pstEntryBuf->pVirtAddr;
    pstBspRingEntry->u32ReadPtr = pstBspInfo->u32ReadOffset;
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstEntryBuf->pVirtAddr, 64);
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_UpdateBspRingWritePtr(DRV_VENC_CTX_S_t *pstCtx, u64 u64PhyAddr)
{
    ST_HAL_SEQ_PARAM  *pstSeqParam = &pstCtx->stSeqParam;
    ST_BSP_RING_INFO  *pstBspInfo  = NULL;
    ST_VENC_BUF       *pstEntryBuf;
    ST_BSP_RING_ENTRY *pstBspRingEntry;

    if (u64PhyAddr >= pstSeqParam->stBspRingInfo[0].u64BaseAddr && u64PhyAddr < pstSeqParam->stBspRingInfo[0].u64EndAddr)
    {
        pstBspInfo = &pstSeqParam->stBspRingInfo[0];
    }
    else if (u64PhyAddr >= pstSeqParam->stBspRingInfo[1].u64BaseAddr && u64PhyAddr < pstSeqParam->stBspRingInfo[1].u64EndAddr)
    {
        pstBspInfo = &pstSeqParam->stBspRingInfo[1];
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("Invalid bsp write ptr 0x%llx\n", u64PhyAddr);
        return E_CODEC_RET_FAIL;
    }
    pstEntryBuf                  = &pstBspInfo->stEntryBuffer;
    pstBspRingEntry              = pstEntryBuf->pVirtAddr;
    pstBspRingEntry->u32WritePtr = DRV_VENC_ALIGN(u64PhyAddr, 16) - pstBspRingEntry->u64BaseAddr;
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, &pstBspRingEntry->u32WritePtr, 64);
    return E_CODEC_RET_SUCCESS;
}

DRV_VENC_CTX_Task_t *DRV_VENC_CTX_GetCurrEncTask(DRV_VENC_CTX_S_t *pstCtx)
{
    int                  i;
    DRV_VENC_CTX_Task_t *pstRet = NULL;

    i = pstCtx->stTaskQueue[0].u64FrmNum < pstCtx->stTaskQueue[1].u64FrmNum ? 0 : 1;
    if (!pstCtx->stTaskQueue[i].u8Used)
    {
        i = (i + 1) % 2;
    }
    if (pstCtx->stTaskQueue[i].u8Used)
    {
        pstRet = &pstCtx->stTaskQueue[i];
    }
    return pstRet;
}

DRV_VENC_CTX_Task_t *DRV_VENC_CTX_QueryUnusedEncTask(DRV_VENC_CTX_S_t *pstCtx)
{
    DRV_VENC_CTX_Task_t *pstTask = NULL;
    int                  i;

    for (i = 0; i < DRV_VENC_TASK_NUM; i++)
    {
        if (!pstCtx->stTaskQueue[i].u8Used)
        {
            pstTask = &pstCtx->stTaskQueue[i];
            break;
        }
    }
    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("Encqueue isn't enough\n");
        return NULL;
    }
    pstTask->u8Used     = 1;
    pstTask->u32TaskIdx = i;
    return pstTask;
}

void DRV_VENC_CTX_SetEncTaskUnused(DRV_VENC_CTX_Task_t *pstTask)
{
    pstTask->u8Used = 0;
}

void DRV_VENC_CTX_InitEncTask(DRV_VENC_CTX_S_t *pstCtx, DRV_VENC_CTX_Task_t *pstTask, void *pstTaskInfo)
{
    pstTask->u64FrmNum     = pstCtx->u64FrmNum;
    pstTask->u8GetSliceCnt = 0;
    pstTask->pstTaskInfo   = pstTaskInfo;
}

E_CODEC_RET DRV_VENC_CTX_ReadRcCfg(void *pDrvVencDev, uint32 u32CtxId, ST_VENC_BUF *pstRcCfgBuf, uint8 *pu8CfgPath)
{
    E_CODEC_RET       eRet = E_CODEC_RET_SUCCESS;
    char             *pRcCfg;
    char             *pRcTmp;
    int32             s32RcFileSize;
    int32             s32ReadSize;
    CamFsFd           stFdRc = NULL;
    CamFsRet_e        eFsRet;
    char              u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    DRV_VENC_DEV_S_t *pstDrvVencDev                    = pDrvVencDev;

    eFsRet = CamFsOpen(&stFdRc, (char *)pu8CfgPath, CAM_FS_O_RDONLY, 0644);
    if (eFsRet != CAM_FS_OK)
    {
        HAL_VCODEC_COMMON_VenLogE("open rc config %s fail\n", pu8CfgPath);
        eRet = E_CODEC_RET_FAIL;
        goto EXIT;
    }
    CamFsSeek(stFdRc, 0, CAM_FS_SEEK_SET);
    s32RcFileSize = CamFsSeek(stFdRc, 0, CAM_FS_SEEK_END);
    if (s32RcFileSize > 0)
    {
        s32RcFileSize        = (s32RcFileSize + 1 + 3) / 4 * 4 * 2;
        pstRcCfgBuf->u32Size = DRV_VENC_MIN_BUF((s32RcFileSize + 63) / 64 * 64);
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id5", pstDrvVencDev->u8DevId, u32CtxId, 0);
        eRet = DRV_VENC50_COMMON_50AllocateBuf(pstDrvVencDev, u32CtxId, pstRcCfgBuf, NULL, u8BufName, 1);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d. alloc rc cfg buffer fail, size %x, name %s\n", VENC_FILE_NAME, 722, pstRcCfgBuf->u32Size, u8BufName);
            goto EXIT;
        }
        pRcCfg = pstRcCfgBuf->pVirtAddr;
        CamFsSeek(stFdRc, 0, CAM_FS_SEEK_SET);
        s32ReadSize = CamFsRead(stFdRc, pRcCfg, s32RcFileSize);
        if (s32ReadSize <= 0)
        {
            HAL_VCODEC_COMMON_VenLogE("read rc config %s fail\n", pu8CfgPath);
            DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, u32CtxId, pstRcCfgBuf, NULL);
            eRet = E_CODEC_RET_FAIL;
            goto EXIT;
        }
        pRcTmp = pstRcCfgBuf->pVirtAddr + pstRcCfgBuf->u32Size / 2;
        CamOsMemcpy(pRcTmp, pstRcCfgBuf->pVirtAddr, pstRcCfgBuf->u32Size / 2);
        VENC_MEM_FLUSH(pstDrvVencDev, pstRcCfgBuf->pVirtAddr, pstRcCfgBuf->u32Size);
    }
EXIT:
    if (stFdRc != NULL)
    {
        CamFsClose(stFdRc);
    }
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_SetVenParaCfgUpdatePath(DRV_VENC_CTX_S_t *pstCtx, uint8 *u8CfgPath)
{
    E_CODEC_RET eRet = E_CODEC_RET_SUCCESS;

    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. chn%u not ready to update para cfg path\n", VENC_FILE_NAME, 763, pstCtx->u8CtxId);
        return E_CODEC_RET_FAIL;
    }
    eRet = DRV_VENC_CTX_ReadRcCfg(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstCtx->stFrameParam.stRcCfgBuf, u8CfgPath);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. read rc cfg %s fail\n", VENC_FILE_NAME, 770, u8CfgPath);
        return eRet;
    }
    eRet = DRV_VENC_CTX_TriggerTopRiscCmd(pstCtx, E_TOP_RISC_CMD_UPDATE_RCPARA);
    if (pstCtx->stFrameParam.stRcCfgBuf.pVirtAddr != NULL)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstCtx->stFrameParam.stRcCfgBuf, NULL);
        CamOsMemset(&pstCtx->stFrameParam.stRcCfgBuf, 0, sizeof(ST_VENC_BUF));
    }
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_DumpVenParaCfg(DRV_VENC_CTX_S_t *pstCtx, uint8 *u8CfgPath)
{
    E_CODEC_RET       eRet                             = E_CODEC_RET_SUCCESS;
    char              u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    DRV_VENC_DEV_S_t *pstDrvVencDev                    = pstCtx->pDrvVencDev;
    ST_VENC_BUF      *pstRcCfgOutBuf                   = &pstCtx->stFrameParam.stRcCfgOutBuf;
    CamFsFd           stFdRc                           = NULL;
    CamFsRet_e        eFsRet;
    int32             s32CfgSize;

    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. chn%u not ready to dump para cfg\n", VENC_FILE_NAME, 797, pstCtx->u8CtxId);
        return E_CODEC_RET_FAIL;
    }
    pstRcCfgOutBuf->u32Size = DRV_VENC_RC_CFG_OUT_SIZE;
    CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id5", pstDrvVencDev->u8DevId, pstCtx->u8CtxId, 0);
    eRet = DRV_VENC50_COMMON_50AllocateBuf(pstDrvVencDev, pstCtx->u8CtxId, pstRcCfgOutBuf, NULL, u8BufName, 1);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. alloc rc cfg out buffer fail, size %x, name %s\n", VENC_FILE_NAME, 807, pstRcCfgOutBuf->u32Size, u8BufName);
        return eRet;
    }
    eRet = DRV_VENC_CTX_TriggerTopRiscCmd(pstCtx, E_TOP_RISC_CMD_DUMP_RCPARA);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, pstCtx->u8CtxId, pstRcCfgOutBuf, NULL);
        CamOsMemset(pstRcCfgOutBuf, 0, sizeof(ST_VENC_BUF));
        return eRet;
    }
    eFsRet = CamFsOpen(&stFdRc, (char *)u8CfgPath, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC, 0644);
    if (eFsRet != CAM_FS_OK)
    {
        HAL_VCODEC_COMMON_VenLogE("open rc out config %s fail\n", u8CfgPath);
        DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, pstCtx->u8CtxId, pstRcCfgOutBuf, NULL);
        return E_CODEC_RET_FAIL;
    }
    s32CfgSize = CamOsStrlen(pstRcCfgOutBuf->pVirtAddr);
    if (s32CfgSize != 0)
    {
        CamFsWrite(stFdRc, pstRcCfgOutBuf->pVirtAddr, s32CfgSize);
    }
    DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, pstCtx->u8CtxId, pstRcCfgOutBuf, NULL);
    CamFsClose(stFdRc);
    return eRet;
}

static E_CODEC_RET _DRV_VENC_CTX_AllocAligMixBuf(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_DPB_BUF_POOL *pstDpbBufPool)
{
    char           u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    E_CODEC_RET    eRet                             = E_CODEC_RET_SUCCESS;
    int32          i;
    uint32         u32YWidthAlign        = 0;
    uint32         u32YHeighthAlign      = 0;
    uint32         u32YHeaderSize        = 0;
    uint32         u32UvWidthAlign       = 0;
    uint32         u32UvHeighthAlign     = 0;
    uint32         u32UvHeaderSize       = 0;
    uint32         u32YHeaderSizeBuf0    = 0;
    uint32         u32UvHeaderSizeBuf0   = 0;
    uint32         u32TmvpBufSize        = 0;
    uint32         u32SseBufSize         = 0;
    uint32         u32GopFaceFlagBufSize = 0;
    ST_VENC_BUF     stAlgMixBuf           = {0};
    ST_HAL_RES_PARAM *pstResParam          = &pstSeqParam->stResParam;
    uint8          u8TmvBuf              = pstSeqParam->u8TmvpBufEnable;
    uint64         u64PhyAddr;

    if (pstSeqParam->u8RefIfcEnable)
    {
        u32YWidthAlign    = (pstResParam->u16EncWidthAlign + 31) / 32 * 32;
        u32YHeighthAlign  = DRV_VENC_ALIGN(pstResParam->u16EncHeightAlign, 64);
        u32UvWidthAlign   = (pstResParam->u16EncWidthAlign + 63) / 64 * 64;
        u32UvHeighthAlign = DRV_VENC_ALIGN(pstResParam->u16EncHeightAlign / 2, 64);
        u32YHeaderSize    = (u32YWidthAlign >> 5) * ((u32YHeighthAlign + (pstSeqParam->u8RecRefRingEnable ? 128 : 0)) >> 3) * 16;
        u32UvHeaderSize   = (u32UvWidthAlign >> 6) * ((u32UvHeighthAlign + (pstSeqParam->u8RecRefRingEnable ? 64 : 0)) >> 3) * 16;
    }
    if (u8TmvBuf == 1)
    {
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            u32TmvpBufSize = DRV_VENC_MIN_BUF(((pstResParam->u16EncWidthAlign + 63) >> 6) * 8 * ((pstResParam->u16EncHeightAlign + 63) >> 6) * 8);
        }
        else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1)
        {
            u32TmvpBufSize = DRV_VENC_MIN_BUF(((pstResParam->u16EncWidthAlign + 63) >> 6) * 8 * ((pstResParam->u16EncHeightAlign + 63) >> 6) * 32);
        }
    }
    u32YHeaderSizeBuf0    = (u32YWidthAlign >> 5) * (u32YHeighthAlign >> 3) * 16;
    u32UvHeaderSizeBuf0   = (u32UvWidthAlign >> 6) * (u32UvHeighthAlign >> 3) * 16;
    u32SseBufSize         = (((pstResParam->u16EncWidth + 31) >> 5) * ((pstResParam->u16EncHeight + 31) >> 5) * 4096 / 1024 + 63) / 64 * 64;
    u32GopFaceFlagBufSize = (((pstResParam->u16EncWidth + 31) >> 5) * ((pstResParam->u16EncHeight + 31) >> 5) * 1024 / 512 + 63) / 64 * 64;
    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        if (pstSeqParam->u8RefIfcEnable)
        {
            if (!pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod && i == 0)
            {
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size = u32YHeaderSizeBuf0;
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size = u32UvHeaderSizeBuf0;
                stAlgMixBuf.u32Size += DRV_VENC_ALIGN(u32YHeaderSizeBuf0 + u32UvHeaderSizeBuf0, 64);
            }
            else
            {
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size = u32YHeaderSize;
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size = u32UvHeaderSize;
                stAlgMixBuf.u32Size += u32YHeaderSize + u32UvHeaderSize;
            }
        }
        else
        {
            pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size = 0;
            pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size = 0;
        }
        if (u8TmvBuf == 1)
        {
            pstSeqParam->stTmvpBuf[i].u32Size = u32TmvpBufSize;
            stAlgMixBuf.u32Size += u32TmvpBufSize;
        }
        pstSeqParam->stSseBuf[i].u32Size         = u32SseBufSize;
        pstSeqParam->stGopFaceFlagBuf[i].u32Size = u32GopFaceFlagBufSize;
        stAlgMixBuf.u32Size += u32SseBufSize + u32GopFaceFlagBufSize;
    }
    {
        ST_HAL_RES_PARAM *pstResParam = &pstSeqParam->stResParam;
        u32               u32Size;

        u32Size                           = ((pstResParam->u16EncWidthAlign + 31) >> 5) * ((pstResParam->u16EncHeightAlign + 31) >> 5);
        u32Size                           = ((u32Size + 127) >> 7) * 128 * 128 / 128;
        pstSeqParam->stPmvBufInfo.u32Size = DRV_VENC_ALIGN(u32Size + 128, 0x1000);
        stAlgMixBuf.u32Size += pstSeqParam->stPmvBufInfo.u32Size;
    }
    stAlgMixBuf.u32Size = DRV_VENC_BUF_SIZE(stAlgMixBuf.u32Size);
    CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id2", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
    eRet = DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stAlgMixBuf, NULL, u8BufName, 0);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. alloc fbcd&tmvp buffer fail, size %x, name %s\n", VENC_FILE_NAME, 944, stAlgMixBuf.u32Size, u8BufName);
        return eRet;
    }
    pstSeqParam->stAlgMixBuf = stAlgMixBuf;
    u64PhyAddr               = stAlgMixBuf.u64PhyAddr;
    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u64PhyAddr = pstSeqParam->u8RefIfcEnable ? u64PhyAddr : 0;
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].pVirtAddr  = NULL;
        u64PhyAddr += pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size;
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u64PhyAddr = pstSeqParam->u8RefIfcEnable ? u64PhyAddr : 0;
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].pVirtAddr  = NULL;
        u64PhyAddr += pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size;
        pstSeqParam->stTmvpBuf[i].u64PhyAddr = (u8TmvBuf == 1) ? u64PhyAddr : 0;
        pstSeqParam->stTmvpBuf[i].pVirtAddr  = NULL;
        u64PhyAddr += pstSeqParam->stTmvpBuf[i].u32Size;
        pstSeqParam->stSseBuf[i].u64PhyAddr = u64PhyAddr;
        pstSeqParam->stSseBuf[i].pVirtAddr  = NULL;
        u64PhyAddr += pstSeqParam->stSseBuf[i].u32Size;
        pstSeqParam->stGopFaceFlagBuf[i].u64PhyAddr = u64PhyAddr;
        pstSeqParam->stGopFaceFlagBuf[i].pVirtAddr  = NULL;
        u64PhyAddr += pstSeqParam->stGopFaceFlagBuf[i].u32Size;
    }
    pstSeqParam->stPmvBufInfo.u64PhyAddr = u64PhyAddr;
    {
        DRV_VENC_DEV_S_t         *pstVencDev = pstCtx->pDrvVencDev;
        HAL_VCODEC_COMMON_MMACB_t *pMMACB    = &pstVencDev->stVencMmaCb;

        pstSeqParam->stPmvBufInfo.pVirtAddr = pMMACB->Map(pstSeqParam->stPmvBufInfo.u64PhyAddr, pstSeqParam->stPmvBufInfo.u32Size, 0);
        if (pstSeqParam->stPmvBufInfo.pVirtAddr == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("cma map fail %s %d size:0x%x\n", VENC_FILE_NAME, 983, pstSeqParam->stPmvBufInfo.u32Size);
            return -1;
        }
        CamOsMemset(pstSeqParam->stPmvBufInfo.pVirtAddr, 0, pstSeqParam->stPmvBufInfo.u32Size);
        DRV_VENC_FLUSH(pMMACB->Flush, pstSeqParam->stPmvBufInfo.pVirtAddr, pstSeqParam->stPmvBufInfo.u32Size);
        pMMACB->Unmap(pstSeqParam->stPmvBufInfo.pVirtAddr);
        pstSeqParam->stPmvBufInfo.pVirtAddr = NULL;
    }
    return eRet;
}

static E_CODEC_RET _DRV_VENC_CTX_AllocRefBuf(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_DPB_BUF_POOL *pstDpbBufPool)
{
    ST_HAL_RES_PARAM *pstResParam = &pstSeqParam->stResParam;
    uint32         u32ReconFbYSize;
    uint32         u32ReconFbUvSize;
    uint32         u32ReconFbYSizeBuf0;
    uint32         u32ReconFbUvSizeBuf0;
    uint32         u32YRatio, u32UvRatio;
    int            i;
    char           u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    E_CODEC_RET    eRet                             = E_CODEC_RET_SUCCESS;
    ST_VENC_BUF     stRefBuf;

    pstDpbBufPool->u8SaveBuf = pstSeqParam->u8RefIfcEnable;
    if (pstSeqParam->u8RefIfcEnable && pstSeqParam->u8RecRefRingEnable && !pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod)
    {
        pstDpbBufPool->u8LtrISaveBuf = 1;
        u32YRatio                    = 100;
        u32UvRatio                   = DRV_VENC_LTR_UV_RATIO;
    }
    else
    {
        pstDpbBufPool->u8LtrISaveBuf = 0;
        if (pstDpbBufPool->u8SaveBuf)
        {
            u32YRatio  = pstSeqParam->u8YBuffRatio;
            u32UvRatio = pstSeqParam->u8UvBuffRatio;
        }
        else
        {
            u32YRatio  = 100;
            u32UvRatio = 100;
        }
    }
    u32ReconFbYSize = ((pstResParam->u16EncWidthAlign + 31) >> 5) * ((pstResParam->u16EncHeightAlign + 31) >> 5) * 1024;
    if (u32YRatio != 100)
    {
        u32ReconFbYSize = u32ReconFbYSize / 100 * u32YRatio;
    }
    u32ReconFbYSizeBuf0 = DRV_VENC_ALIGN(u32ReconFbYSize, 64);
    u32ReconFbUvSize    = ((pstResParam->u16EncWidthAlign + 63) / 64 * 64) * ((pstResParam->u16EncHeightAlign + 31) / 32 * 16);
    if (u32UvRatio != 100)
    {
        u32ReconFbUvSize = u32ReconFbUvSize / 100 * u32UvRatio;
    }
    u32ReconFbUvSizeBuf0 = DRV_VENC_ALIGN(u32ReconFbUvSize, 64);
    u32ReconFbYSize      = u32ReconFbYSizeBuf0 + (pstSeqParam->u8RecRefRingEnable ? 128 : 0) * ((pstResParam->u16EncWidthAlign + 31) >> 5) * 32;
    u32ReconFbUvSize     = DRV_VENC_ALIGN(u32ReconFbUvSizeBuf0 + (((pstSeqParam->u8RecRefRingEnable ? 128 : 0) * ((pstResParam->u16EncWidthAlign + 63) / 64 * 64)) >> 1), 64);
    pstDpbBufPool->u32ReconFbYSizeBuf0  = u32ReconFbYSizeBuf0;
    pstDpbBufPool->u32ReconFbUvSizeBuf0 = u32ReconFbUvSizeBuf0;
    pstDpbBufPool->u32ReconFbYSize      = u32ReconFbYSize;
    pstDpbBufPool->u32ReconFbUvSize     = u32ReconFbUvSize;
    if (pstDpbBufPool->u8LtrISaveBuf)
    {
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id0", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId, 0);
        stRefBuf.u32Size = DRV_VENC_BUF_SIZE(u32ReconFbYSizeBuf0 + u32ReconFbYSize);
        eRet             = DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stRefBuf, NULL, u8BufName, 0);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d. alloc rec buffer fail, size %x, name %s\n", VENC_FILE_NAME, 1057, stRefBuf.u32Size, u8BufName);
            return eRet;
        }
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u32Size    = stRefBuf.u32Size;
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u32Size    = u32ReconFbYSize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr + u32ReconFbYSizeBuf0;
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id0", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId, 1);
        stRefBuf.u32Size = DRV_VENC_BUF_SIZE(u32ReconFbUvSizeBuf0 + u32ReconFbUvSize);
        eRet             = DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stRefBuf, NULL, u8BufName, 0);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0], NULL);
            HAL_VCODEC_COMMON_VenLogE("%s %d. alloc rec buffer fail, size %x, name %s\n", VENC_FILE_NAME, 1072, stRefBuf.u32Size, u8BufName);
            return eRet;
        }
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u32Size    = stRefBuf.u32Size;
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u32Size    = u32ReconFbUvSize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr + u32ReconFbUvSizeBuf0;
    }
    else
    {
        for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
        {
            CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id0", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId, i);
            if (!pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod && i == 0)
            {
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u32Size = u32ReconFbYSizeBuf0;
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u32Size = u32ReconFbUvSizeBuf0;
                stRefBuf.u32Size                                  = DRV_VENC_BUF_SIZE(u32ReconFbYSizeBuf0 + u32ReconFbUvSizeBuf0);
            }
            else
            {
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u32Size = u32ReconFbYSize;
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u32Size = u32ReconFbUvSize;
                stRefBuf.u32Size                                  = DRV_VENC_BUF_SIZE(u32ReconFbYSize + u32ReconFbUvSize);
            }
            eRet = DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stRefBuf, NULL, u8BufName, 0);
            if (eRet != E_CODEC_RET_SUCCESS)
            {
                int j;

                for (j = 0; j < pstDpbBufPool->s8PhyBufNum; j++)
                {
                    if (pstDpbBufPool->stPhyBufMap[j].stDpbBuf[0].u64PhyAddr != 0)
                    {
                        DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[j].stDpbBuf[0], NULL);
                    }
                }
                HAL_VCODEC_COMMON_VenLogE("%s %d. alloc rec buffer fail, size %x, name %s\n", VENC_FILE_NAME, 1111, stRefBuf.u32Size, u8BufName);
                return eRet;
            }
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr;
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].pVirtAddr  = NULL;
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr + pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u32Size;
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].pVirtAddr  = NULL;
        }
    }
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_AllocInstMixBuf(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_FRAME_PARAM *pstFrameParam)
{
    char        u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    E_CODEC_RET eRet;
    ST_VENC_BUF stInstMixBuf = {0};
    int         i;
    uint64      u64PhyAddr;
    void       *pVirAddr;

    pstSeqParam->stHeaderBuf.u32Size = DRV_VENC_HEADER_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stHeaderBuf.u32Size;
    pstSeqParam->stRiscvFrameBuf.u32Size = DRV_VENC_RISCV_FRAME_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stRiscvFrameBuf.u32Size;
    pstSeqParam->stAlgLutBuf.u32Size = DRV_VENC_ALG_LUT_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stAlgLutBuf.u32Size;
    pstSeqParam->stScalingListBuf.u32Size = DRV_VENC_SCALING_LIST_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stScalingListBuf.u32Size;
    pstSeqParam->stSadResultBuf.u32Size = 0;
    stInstMixBuf.u32Size += pstSeqParam->stSadResultBuf.u32Size;
    for (i = 0; i < DRV_VENC_BSP_RING_NUM; i++)
    {
        pstSeqParam->stBspRingInfo[i].stEntryBuffer.u32Size = sizeof(ST_BSP_RING_ENTRY);
        stInstMixBuf.u32Size += pstSeqParam->stBspRingInfo[i].stEntryBuffer.u32Size;
    }
    stInstMixBuf.u32Size = DRV_VENC_BUF_SIZE(stInstMixBuf.u32Size);
    CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id3", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
    eRet = DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stInstMixBuf, NULL, u8BufName, 1);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. alloc dump reg buffer fail, size %x, name %s\n", VENC_FILE_NAME, 1165, stInstMixBuf.u32Size, u8BufName);
        return eRet;
    }
    pstSeqParam->stInstMixBuf = stInstMixBuf;
    u64PhyAddr                = stInstMixBuf.u64PhyAddr;
    pVirAddr                  = stInstMixBuf.pVirtAddr;
    CamOsMemset(pVirAddr, 0, pstSeqParam->stInstMixBuf.u32Size);
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstSeqParam->stInstMixBuf.pVirtAddr, pstSeqParam->stInstMixBuf.u32Size);
    pstSeqParam->stHeaderBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stHeaderBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stHeaderBuf.u32Size;
    pVirAddr += pstSeqParam->stHeaderBuf.u32Size;
    pstSeqParam->stRiscvFrameBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stRiscvFrameBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stRiscvFrameBuf.u32Size;
    pVirAddr += pstSeqParam->stRiscvFrameBuf.u32Size;
    pstSeqParam->stAlgLutBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stAlgLutBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stAlgLutBuf.u32Size;
    pVirAddr += pstSeqParam->stAlgLutBuf.u32Size;
    pstSeqParam->stScalingListBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stScalingListBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stScalingListBuf.u32Size;
    pVirAddr += pstSeqParam->stScalingListBuf.u32Size;
    pstSeqParam->stSadResultBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stSadResultBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stSadResultBuf.u32Size;
    pVirAddr += pstSeqParam->stSadResultBuf.u32Size;
    for (i = 0; i < DRV_VENC_BSP_RING_NUM; i++)
    {
        pstSeqParam->stBspRingInfo[i].stEntryBuffer.u64PhyAddr = u64PhyAddr;
        pstSeqParam->stBspRingInfo[i].stEntryBuffer.pVirtAddr  = pVirAddr;
        u64PhyAddr += pstSeqParam->stBspRingInfo[i].stEntryBuffer.u32Size;
        pVirAddr += pstSeqParam->stBspRingInfo[i].stEntryBuffer.u32Size;
    }
    return eRet;
}

static E_CODEC_RET _DRV_VENC_CTX_AllocInstBuf(DRV_VENC_CTX_S_t *pstCtx)
{
    ST_HAL_SEQ_PARAM    *pstSeqParam   = &pstCtx->stSeqParam;
    ST_HAL_DPB_BUF_POOL *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    E_CODEC_RET          eRet;

    eRet = _DRV_VENC_CTX_AllocAligMixBuf(pstCtx, pstSeqParam, pstDpbBufPool);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        return eRet;
    }
    return _DRV_VENC_CTX_AllocRefBuf(pstCtx, pstSeqParam, pstDpbBufPool);
}

static E_CODEC_RET _DRV_VENC_CTX_FreeInstBuf(DRV_VENC_CTX_S_t *pstCtx)
{
    ST_HAL_SEQ_PARAM   *pstSeqParam   = &pstCtx->stSeqParam;
    ST_HAL_DPB_BUF_POOL *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    E_CODEC_RET          eRet = E_CODEC_RET_SUCCESS;
    int32            i;
    int8             s8BufNum = pstDpbBufPool->s8PhyBufNum;

    if (pstSeqParam->stAlgMixBuf.u32Size != 0)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stAlgMixBuf, NULL);
    }
    CamOsMemset(&pstSeqParam->stAlgMixBuf, 0, sizeof(ST_VENC_BUF));
    if (pstDpbBufPool->u8LtrISaveBuf)
    {
        if (pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u32Size != 0)
        {
            DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0], NULL);
        }
        if (pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u32Size != 0)
        {
            DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1], NULL);
        }
        pstDpbBufPool->u8LtrISaveBuf = 0;
    }
    else
    {
        for (i = 0; i < s8BufNum; i++)
        {
            if (pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u32Size != 0)
            {
                DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0], NULL);
            }
        }
    }
    for (i = 0; i < s8BufNum; i++)
    {
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0], 0, sizeof(ST_VENC_BUF));
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1], 0, sizeof(ST_VENC_BUF));
        CamOsMemset(&pstSeqParam->stTmvpBuf[i], 0, sizeof(ST_VENC_BUF));
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0], 0, sizeof(ST_VENC_BUF));
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1], 0, sizeof(ST_VENC_BUF));
        CamOsMemset(&pstSeqParam->stSseBuf[i], 0, sizeof(ST_VENC_BUF));
        CamOsMemset(&pstSeqParam->stGopFaceFlagBuf[i], 0, sizeof(ST_VENC_BUF));
    }
    return eRet;
}

static void _DRV_VENC_CTX_ResetGopParams(ST_HAL_SHORT_TERM_GOP_REF_SET *pstShortTermGopRefSet)
{
    pstShortTermGopRefSet->s8GopSize                    = 1;
    pstShortTermGopRefSet->stGopRefEntry[0].s8PocInGop  = 1;
    pstShortTermGopRefSet->stGopRefEntry[0].s8RefPoc[0] = 0;
    pstShortTermGopRefSet->stGopRefEntry[0].s8RefPoc[1] = 0;
}

static E_VENC_SAD_SCALEDOWN _DRV_VENC_CTX_TransSadScaleMode(uint8 u8ScRatio)
{
    E_VENC_SAD_SCALEDOWN eSclRatio;

    switch (u8ScRatio)
    {
        case 1:
            eSclRatio = E_VENC_SAD_SC_MODE_0;
            break;
        case 2:
            eSclRatio = E_VENC_SAD_SC_MODE_1;
            break;
        case 4:
            eSclRatio = E_VENC_SAD_SC_MODE_2;
            break;
        default:
            HAL_VCODEC_COMMON_VenLogE("trans sad scld mode %d invalid.\n", u8ScRatio);
            eSclRatio = E_VENC_SAD_SC_MODE_INVALID;
            break;
    }
    return eSclRatio;
}

static uint8 _DRV_VENC_CTX_CalcFactor(uint8 u8RemainPixel)
{
    uint8 u8Factor;
    uint8 u8Left;
    uint8 u8Decimal = 0;
    int   i;
    uint8 u8BasePixel = 64;

    if (u8RemainPixel == 0)
    {
        return 16;
    }
    if (u8RemainPixel <= 4)
    {
        return 255;
    }
    u8Factor = (u8BasePixel / u8RemainPixel) << 4;
    u8Left   = u8BasePixel % u8RemainPixel;
    for (i = 3; i >= 0; i--)
    {
        u8Left = u8Left << 1;
        if (u8Left >= u8RemainPixel)
        {
            u8Left -= u8RemainPixel;
            u8Decimal += 1 << i;
        }
    }
    return u8Factor + u8Decimal;
}

static void _DRV_VENC_CTX_CalcSadFactor(uint32 u32SclWidth, uint32 u32SclHeight, uint8 *pu8RightFactor, uint8 *pu8BottomFactor, uint8 *pu8LastFactor)
{
    uint8 u8RightPixel  = u32SclWidth & 7;
    uint8 u8BottomPixel = u32SclHeight & 7;

    *pu8RightFactor  = _DRV_VENC_CTX_CalcFactor(u8RightPixel << 3);
    *pu8BottomFactor = _DRV_VENC_CTX_CalcFactor(u8BottomPixel << 3);
    if (u8RightPixel && u8BottomPixel)
    {
        *pu8LastFactor = _DRV_VENC_CTX_CalcFactor(u8RightPixel * u8BottomPixel);
    }
    else if (u8RightPixel)
    {
        *pu8LastFactor = *pu8RightFactor;
    }
    else if (u8BottomPixel)
    {
        *pu8LastFactor = *pu8BottomFactor;
    }
    else
    {
        *pu8LastFactor = 16;
    }
}

static E_CODEC_RET _DRV_VENC_CTX_OpenSad(DRV_VENC_CTX_S_t *pstCtx, uint32 *pu32SadBufSize)
{
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;
    ST_HAL_SAD_INFO  *pstSadInfo  = &pstSeqParam->stSadInfo;
    ST_HAL_RES_PARAM *pstResParam = &pstSeqParam->stResParam;
    uint8          u8HScaleDownRatio;
    uint8          u8VScaleDownRatio;
    uint32         u32Width;
    uint32         u32Height;
    uint32         u32SclDownWidth;
    uint32         u32SclDownHeight;

    u32Width  = (pstResParam->u16EncWidth + 31) / 32 * 32;
    u32Height = (pstResParam->u16EncHeight + 31) / 32 * 32;
    DRV_VENC_RC_SetSadDefaultParameter(pstSadInfo);
    pstSadInfo->u8SwThrehold2 = 39;
    pstSadInfo->u8SwThrehold3 = 59;
    if (u32Width < 720)
    {
        u8HScaleDownRatio = 2;
        u32SclDownWidth   = u32Width >> 1;
    }
    else
    {
        u8HScaleDownRatio = 4;
        u32SclDownWidth   = u32Width >> 2;
        while (u32SclDownWidth > 1024)
        {
            u8HScaleDownRatio <<= 1;
            u32SclDownWidth = u32Width % u8HScaleDownRatio ? u32Width / u8HScaleDownRatio + 1 : u32Width / u8HScaleDownRatio;
        }
    }
    pstSadInfo->eHScaleDownMode = _DRV_VENC_CTX_TransSadScaleMode(u8HScaleDownRatio);
    pstSadInfo->u8HScaleRatio  = u8HScaleDownRatio;
    if (u32Height < 720)
    {
        u8VScaleDownRatio = 2;
        u32SclDownHeight  = u32Height >> 1;
    }
    else
    {
        u8VScaleDownRatio = 4;
        u32SclDownHeight  = u32Height >> 2;
        while (u32SclDownHeight > 1024)
        {
            u8VScaleDownRatio <<= 1;
            u32SclDownHeight = u32Height % u8VScaleDownRatio ? u32Height / u8VScaleDownRatio + 1 : u32Height / u8VScaleDownRatio;
        }
    }
    pstSadInfo->eVScaleDownMode = _DRV_VENC_CTX_TransSadScaleMode(u8VScaleDownRatio);
    pstSadInfo->u8VScaleRatio  = u8VScaleDownRatio;
    if (pstSadInfo->eHScaleDownMode == E_VENC_SAD_SC_MODE_INVALID || pstSadInfo->eVScaleDownMode == E_VENC_SAD_SC_MODE_INVALID)
    {
        HAL_VCODEC_COMMON_VenLogE("sad h scale %d or v scale %d invalid. id=%d\n", pstSadInfo->eHScaleDownMode, pstSadInfo->eVScaleDownMode, pstSeqParam->u8CtxId);
        CamOsMemset(pstSadInfo, 0, sizeof(ST_HAL_SAD_INFO));
        return E_CODEC_RET_FAIL;
    }
    pstSadInfo->u32MaxSadBlockCnt = (u32Width >> 5) * (u32Height >> 5);
    *pu32SadBufSize               = DRV_VENC_ALIGN(u32SclDownWidth, 16) * DRV_VENC_ALIGN(u32SclDownHeight, 8);
    _DRV_VENC_CTX_CalcSadFactor(u32SclDownWidth, u32SclDownHeight, &pstSadInfo->u8RightFactor, &pstSadInfo->u8BottomFactor, &pstSadInfo->u8RightBottomFactor);
    pstSadInfo->u8SADEnable         = 1;
    pstSadInfo->u8FrmCalcSADEn      = 0;
    pstSadInfo->u8FrmValidSadResult = 0;
    if (pstSeqParam->u8RecRefRingEnable)
    {
        *pu32SadBufSize += DRV_VENC_ALIGN(u32SclDownWidth, 16) * DRV_VENC_ALIGN(128 / u8VScaleDownRatio + (128 % u8VScaleDownRatio ? 1 : 0), 8);
    }
    return E_CODEC_RET_SUCCESS;
}

static void _DRV_VENC_CTX_MFEInitVui(ST_HAL_MFE_VUI *pstVui, ST_HAL_SEQ_PARAM *pstSeqParam)
{
    CamOsMemset(pstVui, 0, sizeof(ST_HAL_MFE_VUI));
    pstVui->stAspectRatioInfo.u8AspectRatioInfoPresentFlag = 0;
    pstVui->stAspectRatioInfo.u8AspectRatioIdc = 1;
    pstVui->stAspectRatioInfo.u16SarW = 1;
    pstVui->stAspectRatioInfo.u16SarH = 1;
    pstVui->stOverscanInfo.s8OverscanInfoPresentFlag = 0;
    pstVui->stOverscanInfo.s8OverscanAppropriateFlag = 0;
    if (pstSeqParam->u8CustAvcSps == 2)
    {
        pstVui->stVideoSignal.s8VideoSignalPres = 1;
        pstVui->stVideoSignal.s8VideoFormat = 5;
        pstVui->stVideoSignal.s8VideoFullRange = 1;
        pstVui->stVideoSignal.s8ColourDescPres = 1;
        pstVui->stVideoSignal.s8ColourPrimaries = 1;
        pstVui->stVideoSignal.s8TransfCharacter = 1;
        pstVui->stVideoSignal.s8MatrixCoeffs = 1;
        pstVui->stTimingInfo.u8TimingInfoPres = 1;
        pstVui->stTimingInfo.u8FixedFrameRate = 1;
        pstVui->stTimingInfo.u32NumUnitsInTick = 0;
        pstVui->stTimingInfo.u32TimeScale = 0;
        pstVui->u8PicStructPresentFlag = 1;
        pstVui->stBitRestric.u8BitstreamRestrictionFlag = 1;
        pstVui->stBitRestric.u8MotionVectorsOverPicBoundariesFlag = 1;
        pstVui->stBitRestric.u32MaxBytesPerPicDenom = 2;
        pstVui->stBitRestric.u32MaxBitsPerMbDenom = 1;
        pstVui->stBitRestric.u8Log2MaxMvLengthHorizontal = 16;
        pstVui->stBitRestric.u8Log2MaxMvLengthVertical = 16;
        pstVui->stBitRestric.u8NumReorderFrames = 0;
        pstVui->stBitRestric.u8MaxDecFrameBuffering = 1;
    }
    else
    {
        pstVui->stVideoSignal.s8VideoSignalPres = 0;
        pstVui->stVideoSignal.s8VideoFormat = 5;
        pstVui->stVideoSignal.s8VideoFullRange = 1;
        pstVui->stVideoSignal.s8ColourDescPres = 0;
        pstVui->stVideoSignal.s8ColourPrimaries = 1;
        pstVui->stVideoSignal.s8TransfCharacter = 1;
        pstVui->stVideoSignal.s8MatrixCoeffs = 1;
        pstVui->stTimingInfo.u8TimingInfoPres = 1;
        pstVui->stTimingInfo.u8FixedFrameRate = 0;
        pstVui->stTimingInfo.u32NumUnitsInTick = 0;
        pstVui->stTimingInfo.u32TimeScale = 0;
    }
}

static void _DRV_VENC_CTX_MHEInitVui(HAL_VENC_EXTEND_SYNTAX_MheVui_t *pstVui)
{
    CamOsMemset(pstVui, 0, sizeof(HAL_VENC_EXTEND_SYNTAX_MheVui_t));
    pstVui->stVideoSignal.s8VideoSignalPres = 0;
    pstVui->stVideoSignal.s8VideoFormat = 5;
    pstVui->stVideoSignal.s8VideoFullRange = 1;
    pstVui->stVideoSignal.s8ColourDescPres = 0;
    pstVui->stVideoSignal.s8ColourPrimaries = 1;
    pstVui->stVideoSignal.s8TransfCharacter = 1;
    pstVui->stVideoSignal.s8MatrixCoeffs = 1;
    pstVui->stTimingInfo.u8TimingInfoPres = 1;
    pstVui->stTimingInfo.u8PocProportionalToTimingFlag = 0;
    pstVui->stTimingInfo.u32NumUnitsInTick = 0;
    pstVui->stTimingInfo.u32TimeScale = 0;
    pstVui->stTimingInfo.u32NumTicksPocDiffOneMinus1 = 0;
    pstVui->StChromaLocInfo.u8ChromaLocInfoPresentFlag = 0;
    pstVui->stDispWin.u8DefaultDisplayWindowFlag = 0;
}

static E_CODEC_RET _DRV_VENC_CTX_SetDefaultSeqParam(ST_HAL_SEQ_PARAM *pstSeqParam, E_VCODEC_TYPE eVencEngType, ST_DRV_VENC_MODULE_PARAM *pstCtxModuleParam)
{
    ST_HAL_DPB_RPS             *pstDpbRps             = &pstSeqParam->stDpbRps;
    ST_HAL_SHORT_TERM_GOP_REF_SET *pstShortTermGopRefSet = &pstDpbRps->stShortTermGopRefSet;

    _DRV_VENC_CTX_ResetGopParams(pstShortTermGopRefSet);
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        pstSeqParam->u8AvcPocType   = pstCtxModuleParam->u8CustAvcSps ? 2 : 0;
        pstSeqParam->u8CustAvcSps = pstCtxModuleParam->u8CustAvcSps;
    }
    else
    {
        pstSeqParam->u8AvcPocType   = 0;
        pstSeqParam->u8CustAvcSps = 0;
    }
    pstSeqParam->u8RecRefRingEnable        = 1;
    pstSeqParam->u8RefIfcEnable            = 1;
    pstSeqParam->u8Colorbar                = 0;
    pstSeqParam->stPartialUpdate.eBitFlag  = E_HAL_PART_UPDATE_MAX;
    pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_IFC;
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        pstSeqParam->stResParam.u8BlockSize              = 16;
        pstSeqParam->stResParam.u8MinEncBlockSize        = 16;
        pstSeqParam->stProfileFeature.u8EntropyMode      = 1;
        pstSeqParam->stProfileFeature.u8Transform8x8Flag = 1;
        pstSeqParam->stProfileFeature.eProfile           = E_AVC_PROFILE_HP;
        pstSeqParam->u8TmvpEnable = 0;
        pstSeqParam->u8TmvpBufEnable                        = 0;
        pstSeqParam->u8EarlyTerminateEnable              = 0;
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        pstSeqParam->stResParam.u8BlockSize                = 32;
        pstSeqParam->stResParam.u8MinEncBlockSize          = 8;
        pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable = 1;
        pstSeqParam->u8TmvpEnable = g_u32TmvpEnable ? 1 : 0;
        pstSeqParam->u8TmvpBufEnable                          = 1;
        pstSeqParam->u8EarlyTerminateEnable                = 0;
    }
    if (pstSeqParam->u8TmvpBufEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_TMVP;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_TMVP;
    }
    if (pstSeqParam->u8CdefEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_CDEF;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_CDEF;
    }
    if (pstSeqParam->u8EarlyTerminateEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_EARLY_TERMINATE;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_EARLY_TERMINATE;
    }
    pstSeqParam->u8PreLoadEnable           = 1;
    pstSeqParam->u8RealTimeFps             = 3;
    pstSeqParam->stMulitSlice.u8SliceNum   = 1;
    pstSeqParam->stMulitSlice.u8EncSliceNum = 1;
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        _DRV_VENC_CTX_MFEInitVui(&pstSeqParam->stMfeVui, pstSeqParam);
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        _DRV_VENC_CTX_MHEInitVui(&pstSeqParam->stMheVui);
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_CTX_SetHwAdvanceConfig(DRV_VENC_CTX_S_t *pstCtx, uint8 u8RestFlag)
{
    E_CODEC_RET    eRet        = E_CODEC_RET_SUCCESS;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;
    ST_HAL_SAD_INFO  *pstSadInfo  = &pstSeqParam->stSadInfo;
    int            i;

    if (!u8RestFlag)
    {
        uint32     u32SadBufSize                    = 0;
        char       u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
        ST_VENC_BUF stSadBaseBuf                         = {0};
        uint64     u64PhyAddr;

        eRet = _DRV_VENC_CTX_OpenSad(pstCtx, &u32SadBufSize);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("ctx %d open sad fail\n", pstSeqParam->u8CtxId);
            return eRet;
        }
        u32SadBufSize    = DRV_VENC_ALIGN(u32SadBufSize, 256);
        stSadBaseBuf.u32Size = DRV_VENC_MIN_BUF(u32SadBufSize * pstSeqParam->stDpbBufPool.s8PhyBufNum + 256);
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id4", pstCtx->u8VenDevId, pstSeqParam->u8CtxId);
        if (DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stSadBaseBuf, NULL, u8BufName, 0) != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("alloc %s memory failed\n", u8BufName);
            CamOsMemset(pstSadInfo, 0, sizeof(ST_HAL_SAD_INFO));
            return eRet;
        }
        pstSeqParam->stSadPicBaseBuf[0].stVenBuf = stSadBaseBuf;
        u64PhyAddr                            = stSadBaseBuf.u64PhyAddr;
        for (i = 0; i < DRV_VENC_SAD_PIC_NUM; i++)
        {
            if (i < pstSeqParam->stDpbBufPool.s8PhyBufNum)
            {
                u64PhyAddr                             = (u64PhyAddr + 255) & ~(uint64)255;
                pstSeqParam->stSadPicBaseBuf[i].u32Size    = u32SadBufSize;
                pstSeqParam->stSadPicBaseBuf[i].pAccessVirtAddr = NULL;
                pstSeqParam->stSadPicBaseBuf[i].u64AccessPhyAddr = u64PhyAddr;
                u64PhyAddr += u32SadBufSize;
            }
        }
    }
    else
    {
        if (pstSeqParam->stSadPicBaseBuf[0].stVenBuf.u32Size != 0)
        {
            DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stSadPicBaseBuf[0].stVenBuf, NULL);
        }
        for (i = 0; i < DRV_VENC_SAD_PIC_NUM; i++)
        {
            CamOsMemset(&pstSeqParam->stSadPicBaseBuf[i], 0, sizeof(ST_VENC_ALIGN_BUF));
        }
        pstSadInfo->u8Sad8x8DumpEnable  = 0;
        pstSadInfo->u8SADEnable         = 0;
        pstSadInfo->u8FrmCalcSADEn      = 0;
        pstSadInfo->u8FrmValidSadResult = 0;
    }
    return eRet;
}

static uint32 _DRV_VENC_CTX_CalcHvsdBestRatio(uint16 u16HvsdIn, uint16 u16HvsdOut)
{
    uint64 u64Temp;
    uint64 u64Temp2 = 0;

    u64Temp = (uint64)(u16HvsdIn - 1) << 20;
    return CamOsMathDivU64(u64Temp, u16HvsdOut - 1, &u64Temp2) - 1;
}

static E_CODEC_RET _DRV_VENC_CTX_CheckScdnOutputBuff(ST_HAL_SEQ_PARAM *pstSeqParam, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    E_CODEC_RET           eRet        = E_CODEC_RET_FAIL;
    ST_HAL_ENC_SCDN_INFO *pstScdnInfo = &pstSeqParam->stScdnInfo;
    uint16                u16MinOutYuvHeight;

    if (pstScdnInfo->u16OutputBuffStrideY == 0 || pstScdnInfo->u16OutputBuffStrideC == 0)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output stride %u %u is 0!\n", VENC_FILE_NAME, 1854, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC);
        return eRet;
    }
    if (pstScdnInfo->u16OutputBuffStrideY % 16 || pstScdnInfo->u16OutputBuffStrideC % 16)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output stride %u %u need 16 align\n", VENC_FILE_NAME, 1862, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC);
        return eRet;
    }
    if (pstScdnInfo->u16OutputBuffStrideY < u16OutYuvWidth || pstScdnInfo->u16OutputBuffStrideC < u16OutYuvWidth)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output stride %u %u need > output width %d\n", VENC_FILE_NAME, 1869, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC, u16OutYuvWidth);
        return eRet;
    }
    if (pstScdnInfo->u64OutputBuffBaseY == 0 || pstScdnInfo->u64OutputBuffBaseC == 0)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output buf addr 0x%llx 0x%llx is 0!\n", VENC_FILE_NAME, 1876, pstScdnInfo->u64OutputBuffBaseY, pstScdnInfo->u64OutputBuffBaseC);
        return eRet;
    }
    u16MinOutYuvHeight = pstSeqParam->u8GroupModeEn ? 128 : u16OutYuvHeight;
    if ((pstScdnInfo->u64OutputBuffBaseY < pstScdnInfo->u64OutputBuffBaseC && pstScdnInfo->u64OutputBuffBaseY + (uint64)pstScdnInfo->u16OutputBuffStrideY * u16MinOutYuvHeight > pstScdnInfo->u64OutputBuffBaseC)
        || (pstScdnInfo->u64OutputBuffBaseC < pstScdnInfo->u64OutputBuffBaseY && pstScdnInfo->u64OutputBuffBaseC + (uint64)pstScdnInfo->u16OutputBuffStrideC * u16MinOutYuvHeight / 2 > pstScdnInfo->u64OutputBuffBaseY))
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output buff y addr:0x%llx stride:%d height:%d, buff c add:0x%llx stride:%d overlay.\n", VENC_FILE_NAME, 1890, pstScdnInfo->u64OutputBuffBaseY, pstScdnInfo->u16OutputBuffStrideY, u16MinOutYuvHeight,
                pstScdnInfo->u64OutputBuffBaseC, pstScdnInfo->u16OutputBuffStrideC);
        return eRet;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_CTX_CheckScdnParam(ST_HAL_SEQ_PARAM *pstSeqParam, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    uint16 u16InWidth;
    uint16 u16InHeight;
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (u16OutYuvWidth == 0 || u16OutYuvHeight == 0)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output yuv res(%dx%d) invalid\n", VENC_FILE_NAME, 1910, u16OutYuvWidth, u16OutYuvHeight);
        return eRet;
    }
    if (u16OutYuvWidth < DRV_VENC_SCDN_MIN_SIZE || u16OutYuvHeight < DRV_VENC_SCDN_MIN_SIZE)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. scaling output (%dx%d) is too small\n", VENC_FILE_NAME, 1916, u16OutYuvWidth, u16OutYuvHeight);
        return eRet;
    }
    u16InWidth  = pstSeqParam->stResParam.u16EncWidth;
    u16InHeight = pstSeqParam->stResParam.u16EncHeight;
    if (u16InWidth < u16OutYuvWidth || u16InHeight < u16OutYuvHeight)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. not support scaling up, (%dx%d)->(%dx%d)\n", VENC_FILE_NAME, 1922, u16InWidth, u16InHeight, u16OutYuvWidth, u16OutYuvHeight);
        return eRet;
    }
    if (u16OutYuvWidth % 2 || u16OutYuvHeight % 2)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output yuv width:%d need be %d pixel align, height:%d need be %d pixel align\n", VENC_FILE_NAME, 1928, u16OutYuvWidth, 2, u16OutYuvHeight, 2);
        return eRet;
    }
    if (u16InWidth > u16OutYuvWidth * DRV_VENC_SCDN_MAX_SCALE || u16InHeight > u16OutYuvHeight * DRV_VENC_SCDN_MAX_SCALE)
    {
        HAL_VCODEC_COMMON_VenLogW("input (%dx%d) output(%dx%d), and scaling w/h ratio only support max %d times\n", u16InWidth, u16InHeight, u16OutYuvWidth, u16OutYuvHeight, DRV_VENC_SCDN_MAX_SCALE);
        return -1;
    }
    return E_CODEC_RET_SUCCESS;
}

static void _DRV_VENC_CTX_GetDdaOutSize(ST_HAL_SEQ_PARAM *pstSeqParam)
{
    ST_HAL_ENC_SCDN_INFO *pstScdnInfo = &pstSeqParam->stScdnInfo;
    uint16            u16InWidth   = pstScdnInfo->u16InputWidth;
    uint16            u16InHeight  = pstScdnInfo->u16InputHeight;
    uint16            u16OutWidth  = pstScdnInfo->u16OutputWidth;
    uint16            u16OutHeight = pstScdnInfo->u16OutputHeight;
    uint8             u8HDdaMode   = 0;
    uint8             u8VDdaMode   = 0;

    if (pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_FORCE_DDA)
    {
        pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16OutWidth;
        pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
    }
    else if (pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_AUTO || pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_FORCE_HVSD)
    {
        if (u16InWidth > u16OutWidth * 4)
        {
            u8HDdaMode = 1;
        }
        if (u16InHeight > u16OutHeight * 4)
        {
            u8VDdaMode = 1;
        }
        if ((u8HDdaMode || u8VDdaMode) && u16OutWidth >= DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16OutWidth;
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
            HAL_VCODEC_COMMON_VenLogW("%s %d. output width %d>=%d, force dda\n", VENC_FILE_NAME, 1982, u16OutWidth, DRV_VENC_DDA_LINE_WIDTH);
            return;
        }
        pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16InWidth;
        if (u8HDdaMode)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth * 4 > DRV_VENC_DDA_LINE_WIDTH ? DRV_VENC_DDA_LINE_WIDTH : u16OutWidth * 4;
        }
        else if (u8VDdaMode && u16InWidth > DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth = DRV_VENC_DDA_LINE_WIDTH;
        }
        if (u8VDdaMode)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight * 4;
        }
        else
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16InHeight;
        }
    }
    else if (pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_SYNC_SCL)
    {
        pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16InWidth;
        if (u16InWidth > u16OutWidth * 2)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
            u8HDdaMode                            = 1;
        }
        pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16InHeight;
        if (u16InHeight > u16OutHeight * 2)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
            u8VDdaMode                             = 1;
        }
        if (!u8HDdaMode && u8VDdaMode && u16InWidth != u16OutWidth && u16InWidth > DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
        }
        else if (u8HDdaMode && !u8VDdaMode && u16InHeight != u16OutHeight && u16OutWidth > DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
        }
    }
}

static void _DRV_VENC_CTX_SetDdaConfig(ST_HAL_SEQ_PARAM *pstSeqParam)
{
    uint32 u32InWidth   = pstSeqParam->stScdnInfo.u16InputWidth;
    uint32 u32InHeight  = pstSeqParam->stScdnInfo.u16InputHeight;
    uint32 u32OutWidth  = pstSeqParam->stScdnInfo.stDdaInfo.u16DdaOutWidth;
    uint32 u32OutHeight = pstSeqParam->stScdnInfo.stDdaInfo.u16DdaOutHeight;

    if (u32InWidth != u32OutWidth)
    {
        pstSeqParam->stScdnInfo.stDdaInfo.u16DdaHsclRatio = (u32OutWidth << 16) / u32InWidth + 1;
    }
    if (u32InHeight != u32OutHeight && u32InHeight != 0)
    {
        pstSeqParam->stScdnInfo.stDdaInfo.u16DdaVsclRatio = (u32OutHeight << 16) / u32InHeight + 1;
    }
}

static void _DRV_VENC_CTX_SetHvsdSubInfo(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_ENC_HVSD_SUB_INFO *pstSubInfo, uint16 u16InSize, uint16 u16OutSize, uint32 u32ScdnMode, uint8 u8Idx)
{
    if (u16InSize != u16OutSize && u16InSize != 0)
    {
        pstSubInfo->u32Ratio    = _DRV_VENC_CTX_CalcHvsdBestRatio(u16InSize, u16OutSize);
        pstSubInfo->eFilterMode = (u32ScdnMode >> 4) & 0xf;
        if (pstSubInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC)
        {
            pstSubInfo->eFilterSource = (u32ScdnMode >> 8) & 0x3;
        }
        if (pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_SRC_FROM_SRAM)
        {
            pstSubInfo->eFilterSource = E_VENC_HVSD_FILTER_SRC_FIXED_LUT;
        }
    }
}

static void _DRV_VENC_CTX_SetHvsdConfig(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, uint32 u32ScdnMode)
{
    ST_HAL_ENC_SCDN_INFO *pstScdnInfo = &pstSeqParam->stScdnInfo;

    _DRV_VENC_CTX_SetHvsdSubInfo(pstCtx, &pstScdnInfo->stHvsdInfo.stHsdInfo, pstScdnInfo->stDdaInfo.u16DdaOutWidth, pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize, u32ScdnMode, 0);
    _DRV_VENC_CTX_SetHvsdSubInfo(pstCtx, &pstScdnInfo->stHvsdInfo.stVsdInfo, pstScdnInfo->stDdaInfo.u16DdaOutHeight, pstScdnInfo->stHvsdInfo.stVsdInfo.u16OutSize, u32ScdnMode, 1);
}

static void _DRV_VENC_CTX_CalHwChnSwitchStep(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, uint32 u32ScdnMode)
{
    ST_HAL_ENC_SCDN_INFO *pstScdnInfo  = &pstSeqParam->stScdnInfo;
    uint16                u16DdaVInputW = 0, u16VsdInputW = 0;
    uint16                u16DdaVYNum = 0, u16DdaVCNum = 0, u16VsdYNum = 0, u16VsdCNum = 0;
    uint16                u16YNum, u16CNum;

    if (pstScdnInfo->stDdaInfo.u16DdaVsclRatio)
    {
        if (pstScdnInfo->stDdaInfo.u16DdaHsclRatio)
        {
            u16DdaVInputW = pstScdnInfo->stDdaInfo.u16DdaOutWidth;
        }
        else
        {
            u16DdaVInputW = pstScdnInfo->u16InputWidth;
        }
    }
    if (pstScdnInfo->stHvsdInfo.stVsdInfo.u32Ratio)
    {
        if (pstScdnInfo->stHvsdInfo.stHsdInfo.u32Ratio)
        {
            u16VsdInputW = pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize;
        }
        else if (pstScdnInfo->stDdaInfo.u16DdaHsclRatio)
        {
            u16VsdInputW = pstScdnInfo->stDdaInfo.u16DdaOutWidth;
        }
        else
        {
            u16VsdInputW = pstScdnInfo->u16InputWidth;
        }
    }
    if (pstScdnInfo->stDdaInfo.u16DdaVsclRatio)
    {
        u16DdaVYNum = (u16DdaVInputW + 3) / 4 + 8;
        u16DdaVCNum = (u16DdaVInputW + 1) / 2 + 8;
    }
    if (pstScdnInfo->stHvsdInfo.stVsdInfo.u32Ratio)
    {
        u16VsdYNum = (u16VsdInputW + 3) / 4 + 8;
        u16VsdCNum = (u16VsdInputW + 1) / 2 + 8;
    }
    u16YNum = u16DdaVYNum + u16VsdYNum;
    u16CNum = u16DdaVCNum + u16VsdCNum;
    if (u16YNum <= 0)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 0;
    }
    else if (u16YNum <= 132)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 1;
    }
    else if (u16YNum <= 198)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 2;
    }
    else if (u16YNum <= 264)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 3;
    }
    else if (u16YNum <= 330)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 4;
    }
    else if (u16YNum <= 396)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 5;
    }
    else if (u16YNum <= 462)
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 6;
    }
    else
    {
        pstSeqParam->u8ScdnYLineBufSwitchStep = 7;
    }
    if (u16CNum <= 0)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 0;
    }
    else if (u16CNum <= 260)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 1;
    }
    else if (u16CNum <= 390)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 2;
    }
    else if (u16CNum <= 520)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 3;
    }
    else if (u16CNum <= 650)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 4;
    }
    else if (u16CNum <= 780)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 5;
    }
    else if (u16CNum <= 910)
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 6;
    }
    else
    {
        pstSeqParam->u8ScdnCLineBufSwitchStep = 7;
    }
}

E_CODEC_RET DRV_VENC_CTX_SetScdnConfig(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_FRAME_PARAM *pstFrameParam)
{
    uint16            u16OutputWidth  = pstFrameParam->u16OutputWidth;
    uint16            u16OutputHeight = pstFrameParam->u16OutputHeight;
    E_CODEC_RET       eRet;
    ST_HAL_ENC_SCDN_INFO *pstScdnInfo = &pstSeqParam->stScdnInfo;

    eRet = _DRV_VENC_CTX_CheckScdnParam(pstSeqParam, u16OutputWidth, u16OutputHeight);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. need check ctx:%d bind inst or output yuv resolution\n", VENC_FILE_NAME, 2234, pstCtx->stSeqParam.u8CtxId);
        CamOsMemset(pstScdnInfo, 0, sizeof(ST_HAL_ENC_SCDN_INFO));
        pstFrameParam->u8OutputYuv = 0;
        return eRet;
    }
    eRet = _DRV_VENC_CTX_CheckScdnOutputBuff(pstSeqParam, u16OutputWidth, u16OutputHeight);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. need check ctx:%d output yuv buff\n", VENC_FILE_NAME, 2242, pstCtx->stSeqParam.u8CtxId);
        CamOsMemset(pstScdnInfo, 0, sizeof(ST_HAL_ENC_SCDN_INFO));
        pstFrameParam->u8OutputYuv = 0;
        return eRet;
    }
    if (pstScdnInfo->u16InputWidth == pstSeqParam->stResParam.u16EncWidth && pstScdnInfo->u16InputHeight == pstSeqParam->stResParam.u16EncHeight && pstScdnInfo->u16OutputWidth == u16OutputWidth
        && pstScdnInfo->u16OutputHeight == u16OutputHeight)
    {
        return eRet;
    }
    CamOsMemset(&pstScdnInfo->stDdaInfo, 0, sizeof(ST_HAL_ENC_DDA_INFO));
    CamOsMemset(&pstScdnInfo->stHvsdInfo, 0, sizeof(ST_HAL_ENC_HVSD_INFO));
    pstScdnInfo->u8ByPassMode = pstSeqParam->stResParam.u16EncWidth == u16OutputWidth && pstSeqParam->stResParam.u16EncHeight == u16OutputHeight;
    if (u16OutputWidth > DRV_VENC_SCDN_MAX_WIDTH && !pstScdnInfo->u8ByPassMode)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d. output yuv width:%d>%d\n", VENC_FILE_NAME, 2277, u16OutputWidth, DRV_VENC_SCDN_MAX_WIDTH);
        CamOsMemset(pstScdnInfo, 0, sizeof(ST_HAL_ENC_SCDN_INFO));
        pstFrameParam->u8OutputYuv = 0;
        return E_CODEC_RET_FAIL;
    }
    pstScdnInfo->u16InputWidth   = pstSeqParam->stResParam.u16EncWidth;
    pstScdnInfo->u16InputHeight  = pstSeqParam->stResParam.u16EncHeight;
    pstScdnInfo->u16OutputWidth  = u16OutputWidth;
    pstScdnInfo->u16OutputHeight = u16OutputHeight;
    pstScdnInfo->eScdnMode       = pstCtx->stFrameParam.u32ScdnMode & 0xf;
    if (!pstScdnInfo->u8ByPassMode)
    {
        _DRV_VENC_CTX_GetDdaOutSize(pstSeqParam);
        _DRV_VENC_CTX_SetDdaConfig(pstSeqParam);
        pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize = pstScdnInfo->u16OutputWidth;
        pstScdnInfo->stHvsdInfo.stVsdInfo.u16OutSize = pstScdnInfo->u16OutputHeight;
        _DRV_VENC_CTX_SetHvsdConfig(pstCtx, pstSeqParam, pstCtx->stFrameParam.u32ScdnMode);
    }
    _DRV_VENC_CTX_CalHwChnSwitchStep(pstCtx, pstSeqParam, pstCtx->stFrameParam.u32ScdnMode);
    pstScdnInfo->u8Avg444To420 = 1;
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_CheckStatus(DRV_VENC_CTX_S_t *pstCtx, codec_status_e *peCodecStatus)
{
    E_CODEC_RET                 eRet = E_CODEC_RET_FAIL;
    DRV_VENC_CTX_Task_t        *pstTask;
    ST_HAL_CUR_FRAME_DONE_INFO *pstDumpInfo;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]check ctx status, pstCtx = 0\n", __func__, 2313);
        return eRet;
    }
    pstTask = DRV_VENC_CTX_GetCurrEncTask(pstCtx);
    if (pstTask == NULL)
    {
        *peCodecStatus = E_CODEC_STATE_IDLE;
        return E_CODEC_RET_SUCCESS;
    }
    pstDumpInfo = (ST_HAL_CUR_FRAME_DONE_INFO *)pstCtx->stSeqParam.stTopRiscDumpRegBuf.pVirtAddr + pstTask->u32TaskIdx;
    DRV_VENC_FLUSH(pstCtx->stSeqParam.funcFlushCacheCb, &pstDumpInfo->eCodecStatus, sizeof(pstDumpInfo->eCodecStatus));
    *peCodecStatus = pstDumpInfo->eCodecStatus;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_CTX_Release(DRV_VENC_CTX_S_t *pstCtx)
{
    E_CODEC_RET                         eRet = E_CODEC_RET_SUCCESS;
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstAttr;
    ST_HAL_SEQ_PARAM                   *pstSeqParam;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]release,pstCtx = 0\n", __func__, 2340);
        return E_CODEC_RET_FAIL;
    }
    pstSeqParam = &pstCtx->stSeqParam;
    _DRV_VENC_CTX_FreeInstBuf(pstCtx);
    if (pstSeqParam->stUserDataBuf.u32Size != 0)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stUserDataBuf, NULL);
        pstSeqParam->s16UserDataSize = 0;
        pstSeqParam->s16UserDataCnt  = 0;
        CamOsMemset(&pstSeqParam->stUserDataBuf, 0, sizeof(ST_VENC_BUF));
    }
    pstAttr = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();
    CamOsMemset(&pstSeqParam->stRegMapBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstSeqParam->stDumpRegMapBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstSeqParam->stFrameDumpMapBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstSeqParam->stTopRiscCtxWorkBuf, 0, sizeof(ST_VENC_BUF));
    if (pstSeqParam->stInstMixBuf.u32Size != 0)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stInstMixBuf, NULL);
    }
    CamOsMemset(&pstSeqParam->stInstMixBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstSeqParam->stHeaderBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstSeqParam->stSadResultBuf, 0, sizeof(ST_VENC_BUF));
    VEN_MEM_FREE(pstCtx, 2371);
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_StreamOn(DRV_VENC_CTX_S_t *pstCtx)
{
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]stream on ctx, pstCtx = 0\n", __func__, 2387);
        return eRet;
    }
    else
    {
        ST_HAL_SEQ_PARAM       *pstSeqParam   = &pstCtx->stSeqParam;
        ST_HAL_DPB_BUF_POOL    *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
        int                     i;
        DRV_VENC_DEV_S_t       *pstVencDev   = pstCtx->pDrvVencDev;
        ST_TOP_RISC_INIT_PARAM *pstInitParam = &pstVencDev->stInitParam;

        pstSeqParam->eGroupModeChn = E_HAL_VENC_GROUPMODE_MAIN_A;
        if (pstSeqParam->u8GroupModeEn && pstCtx->pstPrevCtx != NULL)
        {
            DRV_VENC_CTX_S_t *pstPrevCtx = pstCtx->pstPrevCtx;

            if (pstPrevCtx->pstPrevCtx != NULL)
            {
                pstSeqParam->eGroupModeChn = E_HAL_VENC_GROUPMODE_SUB_C;
            }
            else
            {
                pstSeqParam->eGroupModeChn = E_HAL_VENC_GROUPMODE_SUB_B;
            }
        }
        if ((pstSeqParam->u8LongTermFlag && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod > 1) || pstSeqParam->eRefLayerMode == E_HAL_GOP_LAYER_THREE)
        {
            pstDpbBufPool->s8VirBufNum = 3;
            pstDpbBufPool->s8PhyBufNum = 3;
        }
        else
        {
            pstDpbBufPool->s8VirBufNum = 2;
            pstDpbBufPool->s8PhyBufNum = 2;
        }
        if (pstSeqParam->u8RecRefRingEnable)
        {
            pstDpbBufPool->s8PhyBufNum--;
        }
        if (pstSeqParam->eRefLayerMode == E_HAL_GOP_LAYER_TWO || (pstSeqParam->u8LongTermFlag && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod == 1))
        {
            pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable = 0;
            pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_DEFLICKER;
        }
        pstSeqParam->stPartialUpdate.eBitFlag = E_HAL_PART_UPDATE_MAX;
        eRet                                  = _DRV_VENC_CTX_AllocInstBuf(pstCtx);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s_%d]_DRV_VENC_CTX_AllocInstBuf fail\n", __func__, 2441);
            goto FAIL;
        }
        if (_DRV_VENC_CTX_SetHwAdvanceConfig(pstCtx, 0) != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogW("%s %d ctx %d set hw advance feature fail\n", VENC_FILE_NAME, 2448, pstSeqParam->u8CtxId);
        }
        for (i = 0; i < DRV_VENC_BSP_RING_NUM; i++)
        {
            _DRV_VENC_CTX_SetBspRingEntry(pstCtx, &pstSeqParam->stBspRingInfo[i], &pstSeqParam->stBspRingBuf[i]);
        }
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
        {
            _DRV_VENC_CTX_GenAvcScalingList(pstSeqParam);
        }
        else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            _DRV_VENC_CTX_GenHevcScalingList(pstSeqParam);
        }
        pstSeqParam->u8VencLineBufSwitchStep = (HAL_MATH_IntMin(pstSeqParam->stResParam.u16EncWidth, DRV_VENC_LINE_BUF_WIDTH) - 1) / 256;
        eRet = DRV_VENC_CTX_TriggerTopRiscCmd(pstCtx, E_TOP_RISC_CMD_CREATE_INST);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            _DRV_VENC_CTX_SetHwAdvanceConfig(pstCtx, 1);
            goto FAIL;
        }
        pstCtx->stFrameParam.u8DumpCfg       = 0;
        pstCtx->stFrameParam.u32FrameCnt     = 0;
        pstSeqParam->u8RcChanged             = 0;
        pstSeqParam->u16SFramePoc            = 0;
        pstCtx->stFrameParam.u8EncHeaderFlag = 1;
        for (i = 0; i < DRV_VENC_TASK_NUM; i++)
        {
            pstCtx->stTaskQueue[i].stRgnBuf.pVirtAddr  = pstSeqParam->stRegMapBuf.pVirtAddr + DRV_VENC_REG_MAP_SIZE + pstInitParam->u32RgnBufSize * i;
            pstCtx->stTaskQueue[i].stRgnBuf.u64PhyAddr = pstSeqParam->stRegMapBuf.u64PhyAddr + DRV_VENC_REG_MAP_SIZE + pstInitParam->u32RgnBufSize * i;
            pstCtx->stTaskQueue[i].stRgnBuf.u32Size    = pstInitParam->u32RgnBufSize;
            if (pstCtx->stTaskQueue[i].stRgnBuf.u64PhyAddr & 0xf)
            {
                HAL_VCODEC_COMMON_VenLogE("[%s_%d]rgn buff addr not aligned to 16 byte\n", __func__, 2486);
                break;
            }
        }
        pstCtx->eInstStatus = E_DRV_INST_STATUS_STREAN_ON;
    }
    return E_CODEC_RET_SUCCESS;
FAIL:
    _DRV_VENC_CTX_FreeInstBuf(pstCtx);
    return eRet;
}

E_CODEC_RET DRV_VENC_CTX_StreamOff(DRV_VENC_CTX_S_t *pstCtx, uint8 u8ResetFlag)
{
    E_CODEC_RET       eRet = E_CODEC_RET_FAIL;
    int               i;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]stream off ctx,pstCtx = 0\n", __func__, 2509);
        return eRet;
    }
    if (!u8ResetFlag)
    {
        DRV_VENC_CTX_TriggerTopRiscCmd(pstCtx, E_TOP_RISC_CMD_DESTROY_INST);
    }
    _DRV_VENC_CTX_FreeInstBuf(pstCtx);
    _DRV_VENC_CTX_SetHwAdvanceConfig(pstCtx, 1);
    for (i = 0; i < DRV_VENC_TASK_NUM; i++)
    {
        pstCtx->stTaskQueue[i].u8Used = 0;
    }
    pstCtx->eInstStatus = E_DRV_INST_STATUS_CREATE;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_CTX_Acquire(DRV_VENC_CTX_S_t **ppstCtx, E_VCODEC_TYPE eVencEngType, ST_DRV_VENC_MODULE_PARAM *pstCtxModuleParam)
{
    E_CODEC_RET       eRet = E_CODEC_RET_SUCCESS;
    DRV_VENC_CTX_S_t *pstCtx;

    VEN_MEM_ALLOC(pstCtx, sizeof(DRV_VENC_CTX_S_t), 2540);
    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]memory alloc pstCtx fail\n", __func__, 2543);
        return E_CODEC_RET_FAIL;
    }
    pstCtx->eVencEngType = eVencEngType;
    pstCtx->eInstStatus  = E_DRV_INST_STATUS_CREATE;
    _DRV_VENC_CTX_SetDefaultSeqParam(&pstCtx->stSeqParam, eVencEngType, pstCtxModuleParam);
    *ppstCtx = pstCtx;
    return eRet;
}

void DRV_VENC_CTX_SetWatchDogParam(DRV_VENC_CTX_S_t *pstCtx, int s32WatchdogDebugMode)
{
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (s32WatchdogDebugMode == 0)
    {
        pstSeqParam->stWatchDogParam.u8FrmWatchDogEn = 0;
        pstSeqParam->stWatchDogParam.u8BlkWatchDogEn = 0;
        pstSeqParam->stWatchDogParam.u8RsvWatchDogEn = 0;
        HAL_VCODEC_COMMON_VenLogOut("set s32VenWatchdogMode as %d, disable watchdog", s32WatchdogDebugMode);
    }
    else if (s32WatchdogDebugMode == 1)
    {
        pstSeqParam->stWatchDogParam.u8FrmWatchDogEn  = 1;
        pstSeqParam->stWatchDogParam.u8BlkWatchDogEn  = 1;
        pstSeqParam->stWatchDogParam.u8RsvWatchDogEn  = 1;
        pstSeqParam->stWatchDogParam.u16FrmWatchDogPer = 0xffff;
        pstSeqParam->stWatchDogParam.u16BlkWatchDogPer = 0xffff;
        HAL_VCODEC_COMMON_VenLogOut("set s32VenWatchdogMode as %d, set watchdog time max", s32WatchdogDebugMode);
    }
    else
    {
        pstSeqParam->stWatchDogParam.u8FrmWatchDogEn  = 1;
        pstSeqParam->stWatchDogParam.u8BlkWatchDogEn  = 1;
        pstSeqParam->stWatchDogParam.u8RsvWatchDogEn  = 1;
        pstSeqParam->stWatchDogParam.u16FrmWatchDogPer = 0x33a4;
        pstSeqParam->stWatchDogParam.u16BlkWatchDogPer = 0xe4;
    }
}
