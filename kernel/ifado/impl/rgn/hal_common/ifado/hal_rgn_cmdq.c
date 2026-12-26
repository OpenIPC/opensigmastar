#include "hal_rgn_cmdq.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "../rgn_debug.h"
#include "cam_os_wrapper.h"

#define HAL_RGN_CMDQ_RIU_BASE 0xFD000000
#define HAL_RGN_CMDQ_REG(reg) (*(volatile MS_U16 *)(HAL_RGN_CMDQ_RIU_BASE + ((reg) << 1)))
#define HAL_RGN_CMDQ_BANK(reg) (((reg) >> 8) & 0xffff)
#define HAL_RGN_CMDQ_OFFSET(reg) (((reg) & 0xff) >> 1)

#define HAL_RGN_CMDQ_POLL_TIMEOUT_US 100000
#define HAL_RGN_CMDQ_NORMAL_SIZE 0x82e
#define HAL_RGN_CMDQ_MEM_SIZE 0x6ce

typedef enum
{
    E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE = 0,
    E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ = 1,
    E_HAL_RGN_CMDQ_CMDQ_TYPE_MAX = 2,
} HAL_RGN_CMDQ_CmdType_e;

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
    MHAL_CMDQ_MultiCmdBufMask_t *astBuf;
    HAL_RGN_CMDQ_CmdType_e *aeType;
    MS_U32 u32Cnt;
    MS_U32 u32Size;
} HAL_RGN_CMDQ_Normal_t;

void _HAL_RGN_CMDQ_FillNormalCmdq(HAL_RGN_CMDQ_Normal_t *pstNormalCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (pstNormalCmdq->u32Cnt >= pstNormalCmdq->u32Size)
    {
        pstNormalCmdq->u32Cnt++;
        return;
    }
    pstNormalCmdq->aeType[pstNormalCmdq->u32Cnt] = E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].u16Mask = u16Mask;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].u16RegValue = u16Val;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].u32RegAddr = u32Reg;
    pstNormalCmdq->u32Cnt++;
}

void _HAL_RGN_CMDQ_PollNormalRegEq(HAL_RGN_CMDQ_Normal_t *pstNormalCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (pstNormalCmdq->u32Cnt >= pstNormalCmdq->u32Size)
    {
        pstNormalCmdq->u32Cnt++;
        return;
    }
    pstNormalCmdq->aeType[pstNormalCmdq->u32Cnt] = E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].u32RegAddr = u32Reg;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].u16RegValue = u16Val;
    pstNormalCmdq->astBuf[pstNormalCmdq->u32Cnt].u16Mask = u16Mask;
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
    RGN_DBG(RGN_DBG_CMDQ, 0x90, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_NormalWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillNormalCmdq(pstNormalCmdq, u32Reg, u16Val, u16Mask);
    RGN_DBG(RGN_DBG_CMDQ, 0x9b, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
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

MS_S32 HAL_RGN_CMDQ_NormalRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = (HAL_RGN_CMDQ_Normal_t *)pstRgnCmdq;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MS_U32 i;
    MS_U32 u32Start;
    MS_U32 u32Wait;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return 0;
    }
    if (pstNormalCmdq->u32Cnt > pstNormalCmdq->u32Size)
    {
        RGN_ERR(0xb3, "[%d > %d]", pstNormalCmdq->u32Cnt, pstNormalCmdq->u32Size);
        pstNormalCmdq->u32Cnt = 0;
        return -1;
    }
    pstCmdqInf = pstNormalCmdq->stRgnCmdq.pstCmdqInf;
    RGN_DBG(RGN_DBG_CMDQ, 0xb8, ">>> %d", pstNormalCmdq->u32Cnt);
    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        u32Start = 0;
        for (i = 0; i < pstNormalCmdq->u32Cnt; i++)
        {
            if (pstNormalCmdq->aeType[i] == E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ)
            {
                if (u32Start < i)
                {
                    pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, &pstNormalCmdq->astBuf[u32Start], i - u32Start);
                }
                pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdqInf, pstNormalCmdq->astBuf[i].u32RegAddr, pstNormalCmdq->astBuf[i].u16RegValue,
                                                      pstNormalCmdq->astBuf[i].u16Mask, 1);
                u32Start = i + 1;
            }
        }
        if (u32Start < i)
        {
            pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, &pstNormalCmdq->astBuf[u32Start], i - u32Start);
        }
        pstNormalCmdq->u32Cnt = 0;
        RGN_DBG(RGN_DBG_CMDQ, 0xf1, "<<<");
    }
    else
    {
        for (i = 0; i < pstNormalCmdq->u32Cnt; i++)
        {
            switch (pstNormalCmdq->aeType[i])
            {
                case E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE:
                    HAL_RGN_CMDQ_REG(pstNormalCmdq->astBuf[i].u32RegAddr) = (HAL_RGN_CMDQ_REG(pstNormalCmdq->astBuf[i].u32RegAddr) & ~pstNormalCmdq->astBuf[i].u16Mask)
                                                                           | (pstNormalCmdq->astBuf[i].u16RegValue & pstNormalCmdq->astBuf[i].u16Mask);
                    break;
                case E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ:
                    u32Wait = 0;
                    while ((HAL_RGN_CMDQ_REG(pstNormalCmdq->astBuf[i].u32RegAddr) & pstNormalCmdq->astBuf[i].u16Mask) != pstNormalCmdq->astBuf[i].u16RegValue)
                    {
                        if (++u32Wait > HAL_RGN_CMDQ_POLL_TIMEOUT_US)
                        {
                            RGN_ERR(0xb3, "Poll 0x%x timeout", pstNormalCmdq->astBuf[i].u32RegAddr);
                            break;
                        }
                        CamOsUsDelay(1);
                    }
                    break;
                default:
                    break;
            }
        }
        pstNormalCmdq->u32Cnt = 0;
    }
    return 0;
}

void _HAL_RGN_CMDQ_FillMemCmdq(HAL_RGN_CMDQ_Mem_t *pstMemCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (pstMemCmdq->u32Cnt >= pstMemCmdq->u32Size)
    {
        pstMemCmdq->u32Cnt++;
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
    RGN_DBG(RGN_DBG_CMDQ, 0x10a, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_MemWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillMemCmdq(pstMemCmdq, u32Reg, u16Val, u16Mask);
    RGN_DBG(RGN_DBG_CMDQ, 0x115, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_MemPollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return;
    }
    RGN_DBG(RGN_DBG_CMDQ, 0x11e, "Unsupport polling");
}

MS_S32 HAL_RGN_CMDQ_MemRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    HAL_RGN_CMDQ_Mem_t *pstMemCmdq = (HAL_RGN_CMDQ_Mem_t *)pstRgnCmdq;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MS_U32 i;

    if (!pstMemCmdq || !pstMemCmdq->astBuf)
    {
        return -1;
    }
    if (pstMemCmdq->u32Cnt > pstMemCmdq->u32Size)
    {
        RGN_ERR(0x12b, "[%d > %d]", pstMemCmdq->u32Cnt, pstMemCmdq->u32Size);
        pstMemCmdq->u32Cnt = 0;
        return -1;
    }
    pstCmdqInf = pstMemCmdq->stRgnCmdq.pstCmdqInf;
    RGN_DBG(RGN_DBG_CMDQ, 0x130, ">>> %d\n", pstMemCmdq->u32Cnt);
    if (pstCmdqInf && pstCmdqInf->MHAL_MemCMDQ_WriteRegCmdqMaskMulti)
    {
        pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pstMemCmdq->astBuf, pstMemCmdq->u32Cnt);
        pstMemCmdq->u32Cnt = 0;
        RGN_DBG(RGN_DBG_CMDQ, 0x13d, "<<<");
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
    return 0;
}

void HAL_RGN_CMDQ_WakeWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val)
{
    RGN_DBG(RGN_DBG_CMDQ, 0x143, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_WakeWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 0x148, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_WakePollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 0x14c, "Polling 0x%04X[%02X]==%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

MS_S32 HAL_RGN_CMDQ_WakeRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    RGN_DBG(RGN_DBG_CMDQ, 0x151, "<<<");
    return 0;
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
            if (!pstMemCmdq)
            {
                return NULL;
            }
            pstMemCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_MEM;
            pstMemCmdq->stRgnCmdq.pstOps = &g_stMemCmdqOps;
            pstMemCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_MEM_SIZE * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
            if (!pstMemCmdq->astBuf)
            {
                CamOsMemRelease(pstMemCmdq);
                return NULL;
            }
            pstMemCmdq->u32Cnt = 0;
            pstMemCmdq->u32Size = HAL_RGN_CMDQ_MEM_SIZE;
            return &pstMemCmdq->stRgnCmdq;
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            pstNormalCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_Normal_t));
            if (!pstNormalCmdq)
            {
                return NULL;
            }
            pstNormalCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_NORMAL;
            pstNormalCmdq->stRgnCmdq.pstOps = &g_stNormalCmdqOps;
            pstNormalCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_NORMAL_SIZE * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
            pstNormalCmdq->aeType = CamOsMemAlloc(HAL_RGN_CMDQ_NORMAL_SIZE * sizeof(HAL_RGN_CMDQ_CmdType_e));
            if (!pstNormalCmdq->astBuf || !pstNormalCmdq->aeType)
            {
                CamOsMemRelease(pstNormalCmdq->astBuf);
                CamOsMemRelease(pstNormalCmdq->aeType);
                CamOsMemRelease(pstNormalCmdq);
                return NULL;
            }
            pstNormalCmdq->u32Cnt = 0;
            pstNormalCmdq->u32Size = HAL_RGN_CMDQ_NORMAL_SIZE;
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
            CamOsMemRelease(pstNormalCmdq->aeType);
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
