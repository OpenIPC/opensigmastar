#include "hal_rgn_cmdq.h"
#include "mhal_cmdq.h"
#include "../rgn_debug.h"
#include "cam_os_wrapper.h"

#define HAL_RGN_CMDQ_RIU_BASE 0xFD000000
#define HAL_RGN_CMDQ_REG(reg) (*(volatile MS_U16 *)(HAL_RGN_CMDQ_RIU_BASE + ((reg) << 1)))
#define HAL_RGN_CMDQ_BANK(reg) (((reg) >> 8) & 0xffff)
#define HAL_RGN_CMDQ_OFFSET(reg) (((reg) & 0xff) >> 1)

typedef enum
{
    E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE = 0,
    E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ = 1,
    E_HAL_RGN_CMDQ_CMDQ_TYPE_MAX = 2,
} HAL_RGN_CMDQ_CmdType_e;

typedef struct HAL_RGN_CMDQ_CmdData_s
{
    HAL_RGN_CMDQ_CmdType_e enType;
    MHAL_CMDQ_MultiCmdBufMask_t stCmdBuf;
} HAL_RGN_CMDQ_CmdData_t;

typedef struct HAL_RGN_CMDQ_Mem_s
{
    MHAL_RGN_Cmdq_t stRgnCmdq;
    MHAL_CMDQ_MultiCmdBufMask_t *astBuf;
    MS_U32 u32Cnt;
    MS_U32 u32Size;
} HAL_RGN_CMDQ_Mem_t;

typedef struct HAL_RGN_CMDQ_Normal_s
{
    MHAL_RGN_Cmdq_t stRgnCmdq;
    HAL_RGN_CMDQ_CmdData_t *astBuf;
    MS_U32 u32Cnt;
    MS_U32 u32Size;
} HAL_RGN_CMDQ_Normal_t;

void _HAL_RGN_CMDQ_FillNormalCmdq(HAL_RGN_CMDQ_Normal_t *pstNormalCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (pstNormalCmdq->u32Cnt == pstNormalCmdq->u32Size)
    {
        return;
    }
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].enType = E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].stCmdBuf.u16Mask = u16Mask;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].stCmdBuf.u16RegValue = u16Val;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].stCmdBuf.u32RegAddr = u32Reg;
    pstNormalCmdq->u32Cnt++;
}

void _HAL_RGN_CMDQ_PollNormalRegEq(HAL_RGN_CMDQ_Normal_t *pstNormalCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (pstNormalCmdq->u32Cnt == pstNormalCmdq->u32Size)
    {
        return;
    }
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].enType = E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].stCmdBuf.u32RegAddr = u32Reg;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].stCmdBuf.u16RegValue = u16Val;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].stCmdBuf.u16Mask = u16Mask;
    pstNormalCmdq->u32Cnt++;
}

void HAL_RGN_CMDQ_NormalWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillNormalCmdq(pstNormalCmdq, u32Reg, u16Val, 0xffff);
    RGN_DBG(RGN_DBG_CMDQ, 146, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_NormalWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillNormalCmdq(pstNormalCmdq, u32Reg, u16Val, u16Mask);
    RGN_DBG(RGN_DBG_CMDQ, 157, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_NormalPollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_PollNormalRegEq(pstNormalCmdq, u32Reg, u16Val, u16Mask);
}

void HAL_RGN_CMDQ_NormalRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MS_U32 i;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    pstCmdqInf = pstNormalCmdq->stRgnCmdq.pstCmdqInf;
    RGN_DBG(RGN_DBG_CMDQ, 179, ">>> %d", pstNormalCmdq->u32Cnt);
    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        for (i = 0; i < pstNormalCmdq->u32Cnt; i++)
        {
            switch (pstNormalCmdq->astBuf[i].enType)
            {
                case E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE:
                    pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMask(pstCmdqInf, pstNormalCmdq->astBuf[i].stCmdBuf.u32RegAddr,
                                                           pstNormalCmdq->astBuf[i].stCmdBuf.u16RegValue, pstNormalCmdq->astBuf[i].stCmdBuf.u16Mask);
                    break;
                case E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ:
                    pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdqInf, pstNormalCmdq->astBuf[i].stCmdBuf.u32RegAddr,
                                                          pstNormalCmdq->astBuf[i].stCmdBuf.u16RegValue, pstNormalCmdq->astBuf[i].stCmdBuf.u16Mask, 1);
                    break;
                default:
                    break;
            }
        }
        pstNormalCmdq->u32Cnt = 0;
        RGN_DBG(RGN_DBG_CMDQ, 234, "<<<");
    }
    else
    {
        for (i = 0; i < pstNormalCmdq->u32Cnt; i++)
        {
            switch (pstNormalCmdq->astBuf[i].enType)
            {
                case E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE:
                    HAL_RGN_CMDQ_REG(pstNormalCmdq->astBuf[i].stCmdBuf.u32RegAddr) =
                        (HAL_RGN_CMDQ_REG(pstNormalCmdq->astBuf[i].stCmdBuf.u32RegAddr) & ~pstNormalCmdq->astBuf[i].stCmdBuf.u16Mask)
                        | (pstNormalCmdq->astBuf[i].stCmdBuf.u16RegValue & pstNormalCmdq->astBuf[i].stCmdBuf.u16Mask);
                    break;
                case E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ:
                    while ((HAL_RGN_CMDQ_REG(pstNormalCmdq->astBuf[i].stCmdBuf.u32RegAddr) & pstNormalCmdq->astBuf[i].stCmdBuf.u16Mask)
                           != pstNormalCmdq->astBuf[i].stCmdBuf.u16RegValue)
                    {
                    }
                    break;
                default:
                    break;
            }
        }
        pstNormalCmdq->u32Cnt = 0;
    }
}

void _HAL_RGN_CMDQ_FillMemCmdq(HAL_RGN_CMDQ_Mem_t *pstMemCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (pstMemCmdq->u32Cnt == pstMemCmdq->u32Size)
    {
        return;
    }
    pstMemCmdq->astBuf[pstMemCmdq->u32Cnt].u16Mask = u16Mask;
    pstMemCmdq->astBuf[pstMemCmdq->u32Cnt].u16RegValue = u16Val;
    pstMemCmdq->astBuf[pstMemCmdq->u32Cnt].u32RegAddr = u32Reg;
    pstMemCmdq->u32Cnt++;
}

void HAL_RGN_CMDQ_MemWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillMemCmdq(pstMemCmdq, u32Reg, u16Val, 0xffff);
    RGN_DBG(RGN_DBG_CMDQ, 257, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_MemWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillMemCmdq(pstMemCmdq, u32Reg, u16Val, u16Mask);
    RGN_DBG(RGN_DBG_CMDQ, 268, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_MemPollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return;
    }
    RGN_DBG(RGN_DBG_CMDQ, 277, "Unsupport polling");
}

void HAL_RGN_CMDQ_MemRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MS_U32 i;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return;
    }
    pstCmdqInf = pstMemCmdq->stRgnCmdq.pstCmdqInf;
    RGN_DBG(RGN_DBG_CMDQ, 289, ">>> %d\n", pstMemCmdq->u32Cnt);
    if (pstCmdqInf && pstCmdqInf->MHAL_MemCMDQ_WriteRegCmdqMaskMulti)
    {
        pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pstMemCmdq->astBuf, pstMemCmdq->u32Cnt);
        pstMemCmdq->u32Cnt = 0;
        RGN_DBG(RGN_DBG_CMDQ, 302, "<<<");
    }
    else
    {
        for (i = 0; i < pstMemCmdq->u32Cnt; i++)
        {
            HAL_RGN_CMDQ_REG(pstMemCmdq->astBuf[i].u32RegAddr) =
                (HAL_RGN_CMDQ_REG(pstMemCmdq->astBuf[i].u32RegAddr) & ~pstMemCmdq->astBuf[i].u16Mask) | (pstMemCmdq->astBuf[i].u16RegValue & pstMemCmdq->astBuf[i].u16Mask);
        }
        pstMemCmdq->u32Cnt = 0;
    }
}

void HAL_RGN_CMDQ_WakeWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val)
{
    RGN_DBG(RGN_DBG_CMDQ, 307, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_WakeWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 312, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_WakePollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 316, "Polling 0x%04X[%02X]==%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_WakeRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    RGN_DBG(RGN_DBG_CMDQ, 321, "<<<");
}

static MHAL_RGN_CmdqOps_t g_stMemCmdqOps = {
    .fpWrite2Byte = HAL_RGN_CMDQ_MemWrite2Byte,
    .fpWrite2ByteMsk = HAL_RGN_CMDQ_MemWrite2ByteMsk,
    .fpRegUpdate = HAL_RGN_CMDQ_MemRegUpdate,
    .fpPollRegEq = HAL_RGN_CMDQ_MemPollRegEq,
};

static MHAL_RGN_CmdqOps_t g_stNormalCmdqOps = {
    .fpWrite2Byte = HAL_RGN_CMDQ_NormalWrite2Byte,
    .fpWrite2ByteMsk = HAL_RGN_CMDQ_NormalWrite2ByteMsk,
    .fpRegUpdate = HAL_RGN_CMDQ_NormalRegUpdate,
    .fpPollRegEq = HAL_RGN_CMDQ_NormalPollRegEq,
};

static MHAL_RGN_CmdqOps_t g_stWakeCmdqOps = {
    .fpWrite2Byte = HAL_RGN_CMDQ_WakeWrite2Byte,
    .fpWrite2ByteMsk = HAL_RGN_CMDQ_WakeWrite2ByteMsk,
    .fpRegUpdate = HAL_RGN_CMDQ_WakeRegUpdate,
    .fpPollRegEq = HAL_RGN_CMDQ_WakePollRegEq,
};

MHAL_RGN_Cmdq_t *HAL_RGN_CMDQ_Create(MHAL_RGN_TargetType_e eTargetType)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq;
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq;

    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            pstMemCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_Mem_t));
            pstMemCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_NORMAL;
            pstMemCmdq->stRgnCmdq.pstOps = &g_stMemCmdqOps;
            pstMemCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_VENC_SIZE * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
            pstMemCmdq->u32Cnt = 0;
            pstMemCmdq->u32Size = HAL_RGN_CMDQ_VENC_SIZE;
            return &pstMemCmdq->stRgnCmdq;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            pstNormalCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_Normal_t));
            pstNormalCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_NORMAL;
            pstNormalCmdq->stRgnCmdq.pstOps = &g_stNormalCmdqOps;
            pstNormalCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_VENC_SIZE * sizeof(HAL_RGN_CMDQ_CmdData_t));
            pstNormalCmdq->u32Cnt = 0;
            pstNormalCmdq->u32Size = HAL_RGN_CMDQ_VENC_SIZE;
            return &pstNormalCmdq->stRgnCmdq;
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
            pstNormalCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_Normal_t));
            pstNormalCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_NORMAL;
            pstNormalCmdq->stRgnCmdq.pstOps = &g_stNormalCmdqOps;
            pstNormalCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_SCL_SIZE * sizeof(HAL_RGN_CMDQ_CmdData_t));
            pstNormalCmdq->u32Cnt = 0;
            pstNormalCmdq->u32Size = HAL_RGN_CMDQ_SCL_SIZE;
            return &pstNormalCmdq->stRgnCmdq;
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            pstNormalCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_Normal_t));
            pstNormalCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_NORMAL;
            pstNormalCmdq->stRgnCmdq.pstOps = &g_stNormalCmdqOps;
            pstNormalCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_CUR_SIZE * sizeof(HAL_RGN_CMDQ_CmdData_t));
            pstNormalCmdq->u32Cnt = 0;
            pstNormalCmdq->u32Size = HAL_RGN_CMDQ_CUR_SIZE;
            return &pstNormalCmdq->stRgnCmdq;
        default:
            return NULL;
    }
}

void HAL_RGN_CMDQ_Destory(MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;

    if (!pstRgnCmdq)
    {
        return;
    }
    switch (pstRgnCmdq->eCmdqType)
    {
        case E_HAL_RGN_CMDQ_MD_MEM:
            CamOsMemRelease(pstMemCmdq->astBuf);
            CamOsMemRelease(pstMemCmdq);
            break;
        case E_HAL_RGN_CMDQ_MD_NORMAL:
            CamOsMemRelease(pstNormalCmdq->astBuf);
            CamOsMemRelease(pstNormalCmdq);
            break;
        default:
            break;
    }
}

void HAL_RGN_CMDQ_Enable(MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    switch (pstRgnCmdq->eCmdqType)
    {
        case E_HAL_RGN_CMDQ_MD_MEM:
            pstRgnCmdq->pstOps = &g_stMemCmdqOps;
            break;
        case E_HAL_RGN_CMDQ_MD_NORMAL:
            pstRgnCmdq->pstOps = &g_stNormalCmdqOps;
            break;
        default:
            break;
    }
}

void HAL_RGN_CMDQ_Disable(MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    pstRgnCmdq->pstOps = &g_stWakeCmdqOps;
}
