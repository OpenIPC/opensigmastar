#include "isp_macros.h"

typedef struct
{
    u32 addr;
    u16 val;
    u16 mask;
} ISP_CmdqRegMultiWriteMask_t;

ISP_CmdqRegMultiWriteMask_t *g_pIspCmdqRegMultiWriteBufPtr[1];

u8 HAL_ISP_RegBitShift(u16 mask)
{
    u32 i;

    for (i = 0; i < 16; i++)
    {
        if (((int)mask >> i) & 1)
        {
            return (u8)i;
        }
    }
    return 16;
}

int HAL_ISP_RegOpsInit(u32 dev)
{
    ISP_CmdqRegMultiWriteMask_t *pIspCmdqRegMultiWriteBufPtr;

    pIspCmdqRegMultiWriteBufPtr = ISP_SYS_MemAlloc(150 * sizeof(ISP_CmdqRegMultiWriteMask_t));
    g_pIspCmdqRegMultiWriteBufPtr[dev] = pIspCmdqRegMultiWriteBufPtr;
    if (pIspCmdqRegMultiWriteBufPtr != NULL)
    {
        return 0;
    }
    ISP_ERR(52, "alloc mem for cmdq reg multi buffer fail, dev:%d, size:%d\n", dev, 0x4b0);
    return -1;
}

int HAL_ISP_RegOpsDeinit(u32 dev)
{
    if (g_pIspCmdqRegMultiWriteBufPtr[dev] != NULL)
    {
        ISP_SYS_MemRelease(g_pIspCmdqRegMultiWriteBufPtr + dev);
        g_pIspCmdqRegMultiWriteBufPtr[dev] = NULL;
    }
    return 0;
}

void HAL_ISP_RegW(ISP_HalHandle_t *handle, volatile void *pVirtBase, u16 offset, u16 val)
{
    if (handle == NULL || handle->pHalRegCmdq == NULL)
    {
        ((u16 *)pVirtBase)[offset] = val;
        return;
    }
    handle->pHalRegCmdq->RegW(handle->dev, handle->pHalRegCmdq, offset + (HAL_ISP_SysRegV2R(pVirtBase) >> 1), val);
}

void HAL_ISP_RegWM(ISP_HalHandle_t *handle, volatile void *pVirtBase, u16 offset, u16 val, u16 mask)
{
    s8 shift;
    volatile u16 *pReg;

    shift = HAL_ISP_RegBitShift(mask);
    if (handle == NULL || handle->pHalRegCmdq == NULL)
    {
        pReg = (volatile u16 *)pVirtBase + offset;
        *pReg = ((val << shift) & mask) | (*pReg & ~mask);
        return;
    }
    handle->pHalRegCmdq->RegWM(handle->dev, handle->pHalRegCmdq, offset + (HAL_ISP_SysRegV2R(pVirtBase) >> 1), val << shift, mask);
}

void HAL_ISP_RegIndexTableWM(ISP_HalHandle_t *handle, volatile void *pVirtBase, void *pSrcShadow, ISP_RegIndexTableWM_t *pIspRegTable, u16 tableLen)
{
    u32 i;
    u16 offset;
    u16 mask;
    u16 val;
    s8 shift;
    ISP_CmdqRegMultiWriteMask_t *pMultiWrite;

    if (pVirtBase == NULL || pSrcShadow == NULL)
    {
        return;
    }
    for (i = 0; i < tableLen; i++)
    {
        offset = pIspRegTable[i].offset;
        mask = pIspRegTable[i].mask;
        shift = HAL_ISP_RegBitShift(mask);
        val = ((u16 *)pSrcShadow)[offset] >> shift;
        if (handle == NULL || g_pIspCmdqRegMultiWriteBufPtr[handle->dev] == NULL || handle->pHalRegCmdq == NULL || i >= 150)
        {
            HAL_ISP_RegWM(handle, pVirtBase, offset, val, mask);
            continue;
        }
        pMultiWrite = &g_pIspCmdqRegMultiWriteBufPtr[handle->dev][i];
        pMultiWrite->addr = offset + (HAL_ISP_SysRegV2R(pVirtBase) >> 1);
        pMultiWrite->mask = mask;
        pMultiWrite->val = val << shift;
        if (i == tableLen - 1 || i == 149)
        {
            handle->pHalRegCmdq->RegWMaskMulti(handle->dev, handle->pHalRegCmdq, g_pIspCmdqRegMultiWriteBufPtr[handle->dev], tableLen);
            if (tableLen > 150)
            {
                CamOsPrintf("\n---===Warning! [%s], actual length = %d, Max = %d", __FUNCTION__, tableLen, 150);
            }
        }
    }
}

void HAL_ISP_RegValueTableWM(ISP_HalHandle_t *handle, volatile void *pVirtBase, ISP_RegValueTableWM_t *pIspRegTable, u16 tableLen)
{
    ISP_CmdqRegMultiWriteMask_t *pMultiWrite;
    u16 offset;
    u16 mask;
    u16 val;
    u32 i;

    if (pVirtBase == NULL)
    {
        return;
    }
    for (i = 0; i < tableLen; i++)
    {
        offset = pIspRegTable[i].offset;
        mask = pIspRegTable[i].mask;
        val = pIspRegTable[i].val;
        if (handle == NULL || g_pIspCmdqRegMultiWriteBufPtr[handle->dev] == NULL || handle->pHalRegCmdq == NULL || i >= 150)
        {
            HAL_ISP_RegWM(handle, pVirtBase, offset, val, mask);
            continue;
        }
        pMultiWrite = &g_pIspCmdqRegMultiWriteBufPtr[handle->dev][i];
        pMultiWrite->addr = offset + (HAL_ISP_SysRegV2R(pVirtBase) >> 1);
        pMultiWrite->mask = mask;
        pMultiWrite->val = val << HAL_ISP_RegBitShift(mask);
        if (i == tableLen - 1 || i == 149)
        {
            handle->pHalRegCmdq->RegWMaskMulti(handle->dev, handle->pHalRegCmdq, g_pIspCmdqRegMultiWriteBufPtr[handle->dev], tableLen);
            if (tableLen > 150)
            {
                CamOsPrintf("\n---===Warning! [%s], actual length = %d, Max = %d", __FUNCTION__, tableLen, 150);
            }
        }
    }
}

int HAL_ISP_RegPoll(ISP_HalHandle_t *handle, volatile void *pVirtBase, u16 offset, u16 val, u16 mask, u32 timeUs)
{
    int ret = 0;
    u32 timeCnt = 0;

    if (handle != NULL && handle->pHalRegCmdq != NULL && handle->pHalRegCmdq->RegPollWait != NULL)
    {
        handle->pHalRegCmdq->RegPollWait(handle->dev, handle->pHalRegCmdq, (HAL_ISP_SysRegV2R(pVirtBase) >> 1) + offset, val, mask, timeUs);
        if (0 >= timeUs)
        {
            ret = -1;
        }
    }
    else
    {
        do
        {
            timeCnt++;
            CamOsUsDelay(1);
            if (timeCnt >= timeUs)
            {
                ret = -1;
                break;
            }
        } while ((*(volatile u16 *)((u16 *)pVirtBase + offset) & mask) != val);
    }
    return ret;
}

void HAL_ISP_RegDelay(ISP_HalHandle_t *handle, u32 time)
{
}

int HAL_ISP_RegTableW(HAL_ISP_HANDLE hnd, volatile u16 *dest, u16 *src_start, u16 *src_end)
{
    ISP_HalHandle_t *handle = hnd;
    int n;
    int lastReg;

    lastReg = ((u32)src_end - (u32)src_start) / 4;
    for (n = 0; n <= lastReg; n++)
    {
        HAL_ISP_RegW(handle, &dest[n * 2], 0, src_start[n * 2]);
    }
    return 0;
}

u16 HAL_ISP_RegReadInBankOffset(u32 bank, u8 offset)
{
    return *(u16 *)((u8 *)HAL_ISP_SysGetRegBase() + ((bank * 512 + offset * 4) & 0x1fffffe));
}
