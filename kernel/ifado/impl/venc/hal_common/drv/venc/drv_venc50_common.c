#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_dev.h"

#define VENC_FILE_NAME "drv_venc50_common.c"

#define VENC_MMA_HEAP_NAME_LEN     64
#define VENC_MIU_PROTECT_ID_NUM    2
#define VENC_MIU_BLOCK_ALREADY     (-2)
#define VENC_MMA_HEAP_DESTORY_SIZE 0xffffffff

static ST_VencMiuProtectAttr stVencMiuProtectAttr;

ST_VencMiuProtectAttr *DrvVenc50MmaGetST_VencMiuProtectAttr(void)
{
    return &stVencMiuProtectAttr;
}

void DrvVenc50MmaAttrParametersInit(void)
{
    ST_VencMiuProtectAttr *pstVencMiuProtectAttr = DrvVenc50MmaGetST_VencMiuProtectAttr();

    CamOsMemset(pstVencMiuProtectAttr, 0, sizeof(ST_VencMiuProtectAttr));
    pstVencMiuProtectAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexInit(&pstVencMiuProtectAttr->stVencAttrMutex);
}

void DrvVenc50MmaAttrParametersDeinit(void)
{
    ST_VencMiuProtectAttr *pstVencMiuProtectAttr = DrvVenc50MmaGetST_VencMiuProtectAttr();

    pstVencMiuProtectAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexDestroy(&pstVencMiuProtectAttr->stVencAttrMutex);
    CamOsMemset(pstVencMiuProtectAttr, 0, sizeof(ST_VencMiuProtectAttr));
}

int DrvVenc50MmaMiuProtectEnable(EncMMACB *pstMmaCb)
{
    ST_VencMiuProtectAttr *pstVencMiuProtectAttr = DrvVenc50MmaGetST_VencMiuProtectAttr();

    if (pstMmaCb == NULL)
    {
        VenLogE("%s:%d no MMACB to use\n", VENC_FILE_NAME, 70);
        return -1;
    }
    CamOsMutexLock(&pstVencMiuProtectAttr->stVencAttrMutex);
    if (pstVencMiuProtectAttr->u8MiuProtectExecutedCnt == 0)
    {
        if (pstMmaCb->GetMMaHeapName != NULL && pstMmaCb->SetMiuProtectMMa != NULL && !pstVencMiuProtectAttr->bMiuProtectHeapValid)
        {
            int32       s32Ret;
            const int32 s32MiuBlockIsAlreadyIdle                   = VENC_MIU_BLOCK_ALREADY;
            uint32      u32ProtectIdArray[VENC_MIU_PROTECT_ID_NUM] = {0x02, 0x70};
            uint32      u32ProtectIdNum                            = VENC_MIU_PROTECT_ID_NUM;

            CamOsMemset(pstVencMiuProtectAttr->u8MMAHeapName, 0, VENC_MMA_HEAP_NAME_LEN);
            s32Ret = pstMmaCb->GetMMaHeapName(pstVencMiuProtectAttr->u8MMAHeapName, VENC_MMA_HEAP_NAME_LEN, pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize);
            pstVencMiuProtectAttr->bMiuProtectHeapValid = (s32Ret == 0 && CamOsStrlen((char *)pstVencMiuProtectAttr->u8MMAHeapName) != 0) ? 1 : 0;
            VenLogKmsg("%s:%d s32Ret=0x%x, bMiuProtectHeapValid=%d u8MMAHeapName=%s, heapsize=%d.\n", VENC_FILE_NAME, 106, s32Ret, pstVencMiuProtectAttr->bMiuProtectHeapValid, pstVencMiuProtectAttr->u8MMAHeapName, pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize);
            if (pstVencMiuProtectAttr->bMiuProtectHeapValid)
            {
                s32Ret = pstMmaCb->SetMiuProtectMMa(pstVencMiuProtectAttr->u8MMAHeapName, u32ProtectIdArray, u32ProtectIdNum, 1);
                if (s32Ret == s32MiuBlockIsAlreadyIdle)
                {
                    VenLogW("%s:%d SetMiuProtectMMa is already enabled, s32Ret=0x%x.\n", VENC_FILE_NAME, 114, s32Ret);
                }
                else if (s32Ret != 0)
                {
                    VenLogW("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", VENC_FILE_NAME, 118, s32Ret);
                }
                VenLogKmsg("%s:%d SetMiuProtectMMa s32Ret=0x%x.\n", VENC_FILE_NAME, 120, s32Ret);
            }
        }
        else
        {
            pstVencMiuProtectAttr->bMiuProtectHeapValid = 0;
        }
    }
    pstVencMiuProtectAttr->u8MiuProtectExecutedCnt++;
    CamOsMutexUnlock(&pstVencMiuProtectAttr->stVencAttrMutex);
    return 0;
}

int DrvVenc50MmaMiuProtectDisable(EncMMACB *pstMmaCb)
{
    ST_VencMiuProtectAttr *pstVencMiuProtectAttr = DrvVenc50MmaGetST_VencMiuProtectAttr();

    if (pstMmaCb == NULL)
    {
        VenLogE("%s:%d no MMACB to use\n", VENC_FILE_NAME, 140);
        return -1;
    }
    CamOsMutexLock(&pstVencMiuProtectAttr->stVencAttrMutex);
    pstVencMiuProtectAttr->u8MiuProtectExecutedCnt--;
    if (pstVencMiuProtectAttr->u8MiuProtectExecutedCnt == 0 && pstVencMiuProtectAttr->bMiuProtectHeapValid)
    {
        int32       s32Ret;
        const int32 s32MiuBlockIsAlreadyIdle                   = VENC_MIU_BLOCK_ALREADY;
        uint32      u32ProtectIdArray[VENC_MIU_PROTECT_ID_NUM] = {0x02, 0x70};
        uint32      u32ProtectIdNum                            = VENC_MIU_PROTECT_ID_NUM;
        uint32      u32MiuProtectHeapDestoryValue              = VENC_MMA_HEAP_DESTORY_SIZE;

        if (pstMmaCb->SetMiuProtectMMa == NULL || pstMmaCb->GetMMaHeapName == NULL)
        {
            VenLogE("%s:%d pfnMmaCb->SetMiuProtectMMa/GetMMaHeapName is null.\n", VENC_FILE_NAME, 161);
            CamOsMutexUnlock(&pstVencMiuProtectAttr->stVencAttrMutex);
            return -1;
        }
        s32Ret = pstMmaCb->SetMiuProtectMMa(pstVencMiuProtectAttr->u8MMAHeapName, u32ProtectIdArray, u32ProtectIdNum, 0);
        if (s32Ret == s32MiuBlockIsAlreadyIdle)
        {
            VenLogW("%s:%d SetMiuProtectMMa is already disabled, s32Ret=0x%x.\n", VENC_FILE_NAME, 170, s32Ret);
        }
        else if (s32Ret != 0)
        {
            VenLogW("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", VENC_FILE_NAME, 174, s32Ret);
        }
        VenLogKmsg("%s:%d disable SetMiuProtectMMa s32Ret=0x%x.\n", VENC_FILE_NAME, 176, s32Ret);
        if (pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize)
        {
            s32Ret = pstMmaCb->GetMMaHeapName(pstVencMiuProtectAttr->u8MMAHeapName, VENC_MMA_HEAP_NAME_LEN, u32MiuProtectHeapDestoryValue);
            if (s32Ret != 0)
            {
                VenLogE("%s:%d destory mma_codec_heap, s32Ret=0x%x.\n", VENC_FILE_NAME, 184, s32Ret);
            }
            VenLogKmsg("%s:%d destory GetMMaHeapName=%s s32Ret=0x%x.\n", VENC_FILE_NAME, 186, pstVencMiuProtectAttr->u8MMAHeapName, s32Ret);
        }
        pstVencMiuProtectAttr->bMiuProtectHeapValid     = 0;
        pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize = 0;
        CamOsMemset(pstVencMiuProtectAttr->u8MMAHeapName, 0, VENC_MMA_HEAP_NAME_LEN);
    }
    CamOsMutexUnlock(&pstVencMiuProtectAttr->stVencAttrMutex);
    return 0;
}

E_CODEC_RET DrvVenc50AllocateBuf(void *pstDev, uint32 u32ChnId, ST_VencBuf *pBuf, uint8 *pMmaHeapName, char *pu8Name, uint8 u8NeedVmap)
{
    ST_DrvVencDev *pstVencDev = (ST_DrvVencDev *)pstDev;
    EncMMACB *     pMMACB     = &pstVencDev->stVencMmaCb;

    if (pstVencDev == NULL || pBuf == NULL)
    {
        VenLogE("%s %d. dev or buf struct is NULL, name %s\n", VENC_FILE_NAME, 204, pu8Name);
        return E_CODEC_RET_FAIL;
    }
    if (pBuf->u32Size & 0xfff)
    {
        VenLogW("%s Cma Allocate Size(0x%x) is not 4k Align \n", pu8Name, pBuf->u32Size);
    }
    if (pMMACB->Alloc(pMMACB->pMmaHandle, u32ChnId, pMmaHeapName, (uchar *)pu8Name, pBuf->u32Size, &pBuf->u64PhyAddr) != 0)
    {
        pBuf->u64PhyAddr = 0;
        VenLogE("alloc cma fail %s %d Name:%s size:0x%x\n", VENC_FILE_NAME, 224, pu8Name, pBuf->u32Size);
        return E_CODEC_RET_FAIL;
    }
    if (u8NeedVmap)
    {
        pBuf->pVirtAddr = pMMACB->Map(pBuf->u64PhyAddr, pBuf->u32Size, 0);
        if (pBuf->pVirtAddr == NULL)
        {
            pMMACB->Free(pMMACB->pMmaHandle, u32ChnId, pBuf->u64PhyAddr);
            pBuf->u64PhyAddr = 0;
            VenLogE("cma map fail %s %d Name:%s size:0x%x\n", VENC_FILE_NAME, 235, pu8Name, pBuf->u32Size);
            return E_CODEC_RET_FAIL;
        }
        CamOsMemset(pBuf->pVirtAddr, 0, pBuf->u32Size);
        if (pMMACB->Flush != NULL)
        {
            pMMACB->Flush(pBuf->pVirtAddr, pBuf->u32Size);
        }
        else
        {
            CamOsMemFlush(pBuf->pVirtAddr, pBuf->u32Size);
        }
    }
    else
    {
        pBuf->pVirtAddr = NULL;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVenc50FreeBuf(void *pstDev, uint32 u32ChnId, ST_VencBuf *pBuf, uint8 *pMmaHeapName)
{
    ST_DrvVencDev *pstVencDev = (ST_DrvVencDev *)pstDev;
    EncMMACB *     pMMACB     = &pstVencDev->stVencMmaCb;

    if (pstVencDev == NULL || pBuf == NULL)
    {
        VenLogE("%s %d. dev or buf struct is NULL\n", VENC_FILE_NAME, 255);
        return E_CODEC_RET_FAIL;
    }
    if (pBuf->pVirtAddr != NULL)
    {
        pMMACB->Unmap(pBuf->pVirtAddr);
        pBuf->pVirtAddr = NULL;
    }
    if (pBuf->u64PhyAddr == 0)
    {
        VenLogE("pDevBuf->phys_addr invalid\n");
        return E_CODEC_RET_FAIL;
    }
    pMMACB->Free(pMMACB->pMmaHandle, u32ChnId, pBuf->u64PhyAddr);
    CamOsMemset(pBuf, 0, sizeof(ST_VencBuf));
    return E_CODEC_RET_SUCCESS;
}
