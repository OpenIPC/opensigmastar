#include "hal_rgn_cmdq.h"
#include "mhal_cmdq.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "rgn_macros.h"

#define HAL_RGN_CMDQ_RIU_BASE 0xFD000000
#define HAL_RGN_CMDQ_REG(reg) (*(volatile MS_U16 *)(HAL_RGN_CMDQ_RIU_BASE + ((reg) << 1)))
#define HAL_RGN_CMDQ_BANK(reg) (((reg) >> 8) & 0xffff)
#define HAL_RGN_CMDQ_OFFSET(reg) (((reg) & 0xff) >> 1)

#define HAL_RGN_CMDQ_REG32(reg) (*(volatile MS_U32 *)(HAL_RGN_CMDQ_RIU_BASE + ((reg) << 1)))

#define HAL_RGN_CMDQ_SCL_NUM 1248
#define HAL_RGN_CMDQ_DISP_NUM 1982
#define HAL_RGN_CMDQ_VENC_NUM 2000
#define HAL_RGN_CMDQ_JPE_NUM 1278

typedef enum
{
    E_HAL_RGN_CMDQ_CMDQ_TYPE_WRITE = 0,
    E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ = 1,
    E_HAL_RGN_CMDQ_CMDQ_TYPE_MAX = 2,
} HAL_RGN_CMDQ_CmdType_e;

typedef struct HAL_RGN_CMDQ_MemX32_s
{
    MHAL_RGN_Cmdq_t stRgnCmdq;
    MHAL_CMDQ_MultiX32CmdBufMask_t *astBuf;
    MS_U32 u32Cnt;
    MS_U32 u32Size;
} HAL_RGN_CMDQ_MemX32_t;

typedef struct HAL_RGN_CMDQ_Normal_s
{
    MHAL_RGN_Cmdq_t stRgnCmdq;
    MHAL_CMDQ_MultiCmdBufMask_t *astBuf;
    HAL_RGN_CMDQ_CmdType_e *aeType;
    MS_U32 u32Cnt;
    MS_U32 u32Size;
} HAL_RGN_CMDQ_Normal_t;

#define HAL_RGN_CMDQ_NORMAL(cmdq) CAM_OS_CONTAINER_OF(cmdq, HAL_RGN_CMDQ_Normal_t, stRgnCmdq)
#define HAL_RGN_CMDQ_MEMX32(cmdq) CAM_OS_CONTAINER_OF(cmdq, HAL_RGN_CMDQ_MemX32_t, stRgnCmdq)

void HAL_RGN_CMDQ_NormalWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val);
void HAL_RGN_CMDQ_NormalWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask);
void HAL_RGN_CMDQ_NormalPollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask);
MS_S32 HAL_RGN_CMDQ_NormalRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq);
void HAL_RGN_CMDQ_MemWrite4Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val);
void HAL_RGN_CMDQ_MemWrite4ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val, MS_U32 u32Mask);
MS_S32 HAL_RGN_CMDQ_MemX32RegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq);
void HAL_RGN_CMDQ_WakeWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val);
void HAL_RGN_CMDQ_WakeWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask);
void HAL_RGN_CMDQ_WakeWrite4Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val);
void HAL_RGN_CMDQ_WakeWrite4ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val, MS_U32 u32Mask);
void HAL_RGN_CMDQ_WakePollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask);
MS_S32 HAL_RGN_CMDQ_WakeRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq);

static MHAL_RGN_CmdqOps_t g_stMemX32CmdqOps = {
    .fpWrite4Byte = HAL_RGN_CMDQ_MemWrite4Byte,
    .fpWrite4ByteMsk = HAL_RGN_CMDQ_MemWrite4ByteMsk,
    .fpRegUpdate = HAL_RGN_CMDQ_MemX32RegUpdate,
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
    .fpWrite4Byte = HAL_RGN_CMDQ_WakeWrite4Byte,
    .fpWrite4ByteMsk = HAL_RGN_CMDQ_WakeWrite4ByteMsk,
    .fpRegUpdate = HAL_RGN_CMDQ_WakeRegUpdate,
    .fpPollRegEq = HAL_RGN_CMDQ_WakePollRegEq,
};

static void _HAL_RGN_CMDQ_FillNormalCmdq(HAL_RGN_CMDQ_Normal_t *pstNormalCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (g_bMask)
    {
        return;
    }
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

static void _HAL_RGN_CMDQ_PollNormalRegEq(HAL_RGN_CMDQ_Normal_t *pstNormalCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    if (g_bMask)
    {
        return;
    }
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
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = HAL_RGN_CMDQ_NORMAL(pstRgnCmdq);

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillNormalCmdq(pstNormalCmdq, u32Reg, u16Val, 0xffff);
    RGN_DBG(RGN_DBG_CMDQ, 190, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_NormalWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = HAL_RGN_CMDQ_NORMAL(pstRgnCmdq);

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_FillNormalCmdq(pstNormalCmdq, u32Reg, u16Val, u16Mask);
    RGN_DBG(RGN_DBG_CMDQ, 201, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_NormalPollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = HAL_RGN_CMDQ_NORMAL(pstRgnCmdq);

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_PollNormalRegEq(pstNormalCmdq, u32Reg, u16Val, u16Mask);
    RGN_DBG(RGN_DBG_CMDQ, 212, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

#define HAL_RGN_CMDQ_POLL_TIMEOUT_US 100000

MS_S32 HAL_RGN_CMDQ_NormalRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = HAL_RGN_CMDQ_NORMAL(pstRgnCmdq);
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MS_U32 i;
    MS_U32 u32KickStart;
    MS_U32 u32Wait;

    if (!pstNormalCmdq || !pstNormalCmdq->astBuf)
    {
        return 0;
    }
    if (pstNormalCmdq->u32Cnt > pstNormalCmdq->u32Size)
    {
        RGN_ERR(226, "[%d > %d]", pstNormalCmdq->u32Cnt, pstNormalCmdq->u32Size);
        pstNormalCmdq->u32Cnt = 0;
        return -1;
    }
    pstCmdqInf = pstNormalCmdq->stRgnCmdq.pstCmdqInf;
    RGN_DBG(RGN_DBG_CMDQ, 231, ">>> %d", pstNormalCmdq->u32Cnt);
    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        u32KickStart = 0;
        for (i = 0; i < pstNormalCmdq->u32Cnt; i++)
        {
            if (pstNormalCmdq->aeType[i] == E_HAL_RGN_CMDQ_CMDQ_TYPE_POLLEQ)
            {
                if (u32KickStart < i)
                {
                    pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, &pstNormalCmdq->astBuf[u32KickStart], i - u32KickStart);
                }
                pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdqInf, pstNormalCmdq->astBuf[i].u32RegAddr, pstNormalCmdq->astBuf[i].u16RegValue,
                                                      pstNormalCmdq->astBuf[i].u16Mask, 1);
                u32KickStart = i + 1;
            }
        }
        if (u32KickStart < i)
        {
            pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, &pstNormalCmdq->astBuf[u32KickStart], i - u32KickStart);
        }
        pstNormalCmdq->u32Cnt = 0;
        RGN_DBG(RGN_DBG_CMDQ, 288, "<<<");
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
                            RGN_ERR(226, "Poll 0x%x timeout", pstNormalCmdq->astBuf[i].u32RegAddr);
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

static void _HAL_RGN_CMDQ_Fill4ByteMemCmdq(HAL_RGN_CMDQ_MemX32_t *pstMemX32Cmdq, MS_U32 u32Reg, MS_U32 u32Val, MS_U32 u32Mask)
{
    if (g_bMask)
    {
        return;
    }
    if (pstMemX32Cmdq->u32Cnt >= pstMemX32Cmdq->u32Size)
    {
        pstMemX32Cmdq->u32Cnt++;
        return;
    }
    pstMemX32Cmdq->astBuf[pstMemX32Cmdq->u32Cnt].u32Mask = u32Mask;
    pstMemX32Cmdq->astBuf[pstMemX32Cmdq->u32Cnt].u32RegValue = u32Val;
    pstMemX32Cmdq->astBuf[pstMemX32Cmdq->u32Cnt].u32RegAddr = u32Reg;
    pstMemX32Cmdq->u32Cnt++;
}

void HAL_RGN_CMDQ_MemWrite4Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val)
{
    HAL_RGN_CMDQ_MemX32_t *pstMemX32Cmdq = HAL_RGN_CMDQ_MEMX32(pstRgnCmdq);

    if (!pstMemX32Cmdq || !pstMemX32Cmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_Fill4ByteMemCmdq(pstMemX32Cmdq, u32Reg, u32Val, 0xffffffff);
    RGN_DBG(RGN_DBG_CMDQ, 317, "0x%04X[%02X]=>%08X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u32Val);
}

void HAL_RGN_CMDQ_MemWrite4ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val, MS_U32 u32Mask)
{
    HAL_RGN_CMDQ_MemX32_t *pstMemX32Cmdq = HAL_RGN_CMDQ_MEMX32(pstRgnCmdq);

    if (!pstMemX32Cmdq || !pstMemX32Cmdq->astBuf)
    {
        return;
    }
    _HAL_RGN_CMDQ_Fill4ByteMemCmdq(pstMemX32Cmdq, u32Reg, u32Val, u32Mask);
    RGN_DBG(RGN_DBG_CMDQ, 328, "0x%04X[%02X]=>%08X|%08X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u32Val, u32Mask);
}

MS_S32 HAL_RGN_CMDQ_MemX32RegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    HAL_RGN_CMDQ_MemX32_t *pstMemX32Cmdq = HAL_RGN_CMDQ_MEMX32(pstRgnCmdq);
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MS_U32 i;

    if (!pstMemX32Cmdq || !pstMemX32Cmdq->astBuf)
    {
        return -1;
    }
    if (pstMemX32Cmdq->u32Cnt > pstMemX32Cmdq->u32Size)
    {
        RGN_ERR(341, "[%d > %d]", pstMemX32Cmdq->u32Cnt, pstMemX32Cmdq->u32Size);
        pstMemX32Cmdq->u32Cnt = 0;
        return -1;
    }
    pstCmdqInf = pstMemX32Cmdq->stRgnCmdq.pstCmdqInf;
    RGN_DBG(RGN_DBG_CMDQ, 346, ">>> %d\n", pstMemX32Cmdq->u32Cnt);
    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegX32CmdqMaskMulti)
    {
        pstCmdqInf->MHAL_CMDQ_WriteRegX32CmdqMaskMulti(pstCmdqInf, pstMemX32Cmdq->astBuf, pstMemX32Cmdq->u32Cnt);
        pstMemX32Cmdq->u32Cnt = 0;
        RGN_DBG(RGN_DBG_CMDQ, 359, "<<<");
    }
    else
    {
        for (i = 0; i < pstMemX32Cmdq->u32Cnt; i++)
        {
            HAL_RGN_CMDQ_REG32(pstMemX32Cmdq->astBuf[i].u32RegAddr) =
                (HAL_RGN_CMDQ_REG32(pstMemX32Cmdq->astBuf[i].u32RegAddr) & ~pstMemX32Cmdq->astBuf[i].u32Mask)
                | (pstMemX32Cmdq->astBuf[i].u32RegValue & pstMemX32Cmdq->astBuf[i].u32Mask);
        }
        pstMemX32Cmdq->u32Cnt = 0;
    }
    return 0;
}

void HAL_RGN_CMDQ_WakeWrite2Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val)
{
    RGN_DBG(RGN_DBG_CMDQ, 366, "0x%04X[%02X]=>%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val);
}

void HAL_RGN_CMDQ_WakeWrite2ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 372, "0x%04X[%02X]=>%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

void HAL_RGN_CMDQ_WakeWrite4Byte(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val)
{
    RGN_DBG(RGN_DBG_CMDQ, 377, "0x%04X[%02X]=>%08X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u32Val);
}

void HAL_RGN_CMDQ_WakeWrite4ByteMsk(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U32 u32Val, MS_U32 u32Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 383, "0x%04X[%02X]=>%08X|%08X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u32Val, u32Mask);
}

void HAL_RGN_CMDQ_WakePollRegEq(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    RGN_DBG(RGN_DBG_CMDQ, 388, "Polling 0x%04X[%02X]==%04X|%04X", HAL_RGN_CMDQ_BANK(u32Reg), HAL_RGN_CMDQ_OFFSET(u32Reg), u16Val, u16Mask);
}

MS_S32 HAL_RGN_CMDQ_WakeRegUpdate(const struct MHAL_RGN_Cmdq_s *pstRgnCmdq)
{
    RGN_DBG(RGN_DBG_CMDQ, 394, "<<<");
    return 0;
}

#define HAL_RGN_CMDQ_CREATE_NORMAL(size)                                                                     \
    do                                                                                                       \
    {                                                                                                        \
        HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_Normal_t));                 \
        if (!pstNormalCmdq)                                                                                  \
        {                                                                                                    \
            return NULL;                                                                                     \
        }                                                                                                    \
        pstNormalCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_NORMAL;                                       \
        pstNormalCmdq->stRgnCmdq.pstOps = &g_stNormalCmdqOps;                                                \
        pstNormalCmdq->astBuf = CamOsMemAlloc((size) * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));                 \
        pstNormalCmdq->aeType = CamOsMemAlloc((size) * sizeof(HAL_RGN_CMDQ_CmdType_e));                      \
        if (!pstNormalCmdq->astBuf || !pstNormalCmdq->aeType)                                                \
        {                                                                                                    \
            CamOsMemRelease(pstNormalCmdq->aeType);                                                          \
            CamOsMemRelease(pstNormalCmdq->astBuf);                                                          \
            CamOsMemRelease(pstNormalCmdq);                                                                  \
            return NULL;                                                                                     \
        }                                                                                                    \
        pstNormalCmdq->u32Cnt = 0;                                                                           \
        pstNormalCmdq->u32Size = (size);                                                                     \
        return &pstNormalCmdq->stRgnCmdq;                                                                    \
    } while (0)

MHAL_RGN_Cmdq_t *HAL_RGN_CMDQ_Create(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        {
            HAL_RGN_CMDQ_MemX32_t *pstMemCmdq = CamOsMemAlloc(sizeof(HAL_RGN_CMDQ_MemX32_t));

            if (!pstMemCmdq)
            {
                return NULL;
            }
            pstMemCmdq->stRgnCmdq.eCmdqType = E_HAL_RGN_CMDQ_MD_MEM_X32;
            pstMemCmdq->stRgnCmdq.pstOps = &g_stMemX32CmdqOps;
            pstMemCmdq->astBuf = CamOsMemAlloc(HAL_RGN_CMDQ_VENC_NUM * sizeof(MHAL_CMDQ_MultiX32CmdBufMask_t));
            if (!pstMemCmdq->astBuf)
            {
                CamOsMemRelease(pstMemCmdq);
                return NULL;
            }
            pstMemCmdq->u32Cnt = 0;
            pstMemCmdq->u32Size = HAL_RGN_CMDQ_VENC_NUM;
            return &pstMemCmdq->stRgnCmdq;
        }
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
            HAL_RGN_CMDQ_CREATE_NORMAL(HAL_RGN_CMDQ_SCL_NUM);
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            HAL_RGN_CMDQ_CREATE_NORMAL(HAL_RGN_CMDQ_DISP_NUM);
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            HAL_RGN_CMDQ_CREATE_NORMAL(HAL_RGN_CMDQ_JPE_NUM);
        default:
            return NULL;
    }
}

void HAL_RGN_CMDQ_Destory(MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    if (!pstRgnCmdq)
    {
        return;
    }
    switch (pstRgnCmdq->eCmdqType)
    {
        case E_HAL_RGN_CMDQ_MD_MEM_X32:
        {
            HAL_RGN_CMDQ_MemX32_t *pstMemX32Cmdq = HAL_RGN_CMDQ_MEMX32(pstRgnCmdq);

            CamOsMemRelease(pstMemX32Cmdq->astBuf);
            CamOsMemRelease(pstMemX32Cmdq);
            break;
        }
        case E_HAL_RGN_CMDQ_MD_NORMAL:
        case E_HAL_RGN_CMDQ_MD_MEM:
        {
            HAL_RGN_CMDQ_Normal_t *pstNormalCmdq = HAL_RGN_CMDQ_NORMAL(pstRgnCmdq);

            CamOsMemRelease(pstNormalCmdq->aeType);
            CamOsMemRelease(pstNormalCmdq->astBuf);
            CamOsMemRelease(pstNormalCmdq);
            break;
        }
        default:
            break;
    }
}

void HAL_RGN_CMDQ_Enable(MHAL_RGN_Cmdq_t *pstRgnCmdq)
{
    switch (pstRgnCmdq->eCmdqType)
    {
        case E_HAL_RGN_CMDQ_MD_MEM_X32:
            pstRgnCmdq->pstOps = &g_stMemX32CmdqOps;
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
