#include "cam_os_wrapper.h"
#include "drv_venc50_common.h"
#include "drv_venc_dev.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "drv_venc50_common.c"

#define VENC_MMA_HEAP_NAME_LEN     64
#define VENC_MIU_PROTECT_ID_NUM    3
#define VENC_DEV_CHN_ID            0xffffffff
#define VENC_DEV_BUF_NUM           3
#define VENC_CHN_BUF_NUM           8
#define VENC_RISC_MIU_BASE         0x10000000
#define VENC_MIU_BLOCK_ALREADY     (-2)
#define VENC_MMA_HEAP_DESTORY_SIZE 0xffffffff

static DRV_VENC50_COMMON_MiuProtectAttr_t g_stVencMiuProtectAttr;

DRV_VENC50_COMMON_MiuProtectAttr_t *DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr(void)
{
    return &g_stVencMiuProtectAttr;
}

void DRV_VENC50_COMMON_MmaAttrParametersInit(void)
{
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstVencMiuProtectAttr = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();

    CamOsMemset(pstVencMiuProtectAttr, 0, sizeof(DRV_VENC50_COMMON_MiuProtectAttr_t));
    pstVencMiuProtectAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexInit(&pstVencMiuProtectAttr->stVencAttrMutex);
}

void DRV_VENC50_COMMON_MmaAttrParametersDeinit(void)
{
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstVencMiuProtectAttr = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();

    pstVencMiuProtectAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexDestroy(&pstVencMiuProtectAttr->stVencAttrMutex);
    CamOsMemset(pstVencMiuProtectAttr, 0, sizeof(DRV_VENC50_COMMON_MiuProtectAttr_t));
}

int DRV_VENC50_COMMON_MmaMiuProtectEnable(HAL_VCODEC_COMMON_MMACB_t *pstMmaCb)
{
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstVencMiuProtectAttr = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();

    if (pstMmaCb == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("%s:%d no MMACB to use\n", VENC_FILE_NAME, 78);
        return -1;
    }
    CamOsMutexLock(&pstVencMiuProtectAttr->stVencAttrMutex);
    if (pstVencMiuProtectAttr->u8MiuProtectExecutedCnt == 0)
    {
        if (pstMmaCb->GetMMaHeapName != NULL && pstMmaCb->SetMiuProtectMMa != NULL && !pstVencMiuProtectAttr->bMiuProtectHeapValid)
        {
            int32       s32Ret;
            const int32 s32MiuBlockIsAlreadyIdle                   = VENC_MIU_BLOCK_ALREADY;
            uint32      u32ProtectIdArray[VENC_MIU_PROTECT_ID_NUM] = {0x73, 0x72, 0x13};
            uint32      u32ProtectIdNum                            = VENC_MIU_PROTECT_ID_NUM;

            CamOsMemset(pstVencMiuProtectAttr->u8MMAHeapName, 0, VENC_MMA_HEAP_NAME_LEN);
            s32Ret = pstMmaCb->GetMMaHeapName(pstVencMiuProtectAttr->u8MMAHeapName, VENC_MMA_HEAP_NAME_LEN, pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize);
            pstVencMiuProtectAttr->bMiuProtectHeapValid = (s32Ret == 0 && CamOsStrlen((char *)pstVencMiuProtectAttr->u8MMAHeapName) != 0) ? 1 : 0;
            HAL_VCODEC_COMMON_VenLogKmsg("%s:%d s32Ret=0x%x, bMiuProtectHeapValid=%d u8MMAHeapName=%s, heapsize=%d.\n", VENC_FILE_NAME, 114, s32Ret, pstVencMiuProtectAttr->bMiuProtectHeapValid, pstVencMiuProtectAttr->u8MMAHeapName, pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize);
            if (pstVencMiuProtectAttr->bMiuProtectHeapValid)
            {
                s32Ret = pstMmaCb->SetMiuProtectMMa(pstVencMiuProtectAttr->u8MMAHeapName, u32ProtectIdArray, u32ProtectIdNum, 1);
                if (s32Ret == s32MiuBlockIsAlreadyIdle)
                {
                    HAL_VCODEC_COMMON_VenLogW("%s:%d SetMiuProtectMMa is already enabled, s32Ret=0x%x.\n", VENC_FILE_NAME, 122, s32Ret);
                }
                else if (s32Ret != 0)
                {
                    HAL_VCODEC_COMMON_VenLogW("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", VENC_FILE_NAME, 126, s32Ret);
                }
                HAL_VCODEC_COMMON_VenLogKmsg("%s:%d SetMiuProtectMMa s32Ret=0x%x.\n", VENC_FILE_NAME, 128, s32Ret);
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

int DRV_VENC50_COMMON_MmaMiuProtectDisable(HAL_VCODEC_COMMON_MMACB_t *pstMmaCb)
{
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstVencMiuProtectAttr = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();

    if (pstMmaCb == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("%s:%d no MMACB to use\n", VENC_FILE_NAME, 148);
        return -1;
    }
    CamOsMutexLock(&pstVencMiuProtectAttr->stVencAttrMutex);
    pstVencMiuProtectAttr->u8MiuProtectExecutedCnt--;
    if (pstVencMiuProtectAttr->u8MiuProtectExecutedCnt == 0 && pstVencMiuProtectAttr->bMiuProtectHeapValid)
    {
        int32       s32Ret;
        const int32 s32MiuBlockIsAlreadyIdle                   = VENC_MIU_BLOCK_ALREADY;
        uint32      u32ProtectIdArray[VENC_MIU_PROTECT_ID_NUM] = {0x73, 0x72, 0x13};
        uint32      u32ProtectIdNum                            = VENC_MIU_PROTECT_ID_NUM;
        uint32      u32MiuProtectHeapDestoryValue              = VENC_MMA_HEAP_DESTORY_SIZE;

        if (pstMmaCb->SetMiuProtectMMa == NULL || pstMmaCb->GetMMaHeapName == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("%s:%d pfnMmaCb->SetMiuProtectMMa/GetMMaHeapName is null.\n", VENC_FILE_NAME, 169);
            CamOsMutexUnlock(&pstVencMiuProtectAttr->stVencAttrMutex);
            return -1;
        }
        s32Ret = pstMmaCb->SetMiuProtectMMa(pstVencMiuProtectAttr->u8MMAHeapName, u32ProtectIdArray, u32ProtectIdNum, 0);
        if (s32Ret == s32MiuBlockIsAlreadyIdle)
        {
            HAL_VCODEC_COMMON_VenLogW("%s:%d SetMiuProtectMMa is already disabled, s32Ret=0x%x.\n", VENC_FILE_NAME, 178, s32Ret);
        }
        else if (s32Ret != 0)
        {
            HAL_VCODEC_COMMON_VenLogW("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", VENC_FILE_NAME, 182, s32Ret);
        }
        HAL_VCODEC_COMMON_VenLogKmsg("%s:%d disable SetMiuProtectMMa s32Ret=0x%x.\n", VENC_FILE_NAME, 184, s32Ret);
        if (pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize)
        {
            s32Ret = pstMmaCb->GetMMaHeapName(pstVencMiuProtectAttr->u8MMAHeapName, VENC_MMA_HEAP_NAME_LEN, u32MiuProtectHeapDestoryValue);
            if (s32Ret != 0)
            {
                HAL_VCODEC_COMMON_VenLogE("%s:%d destory mma_codec_heap, s32Ret=0x%x.\n", VENC_FILE_NAME, 192, s32Ret);
            }
            HAL_VCODEC_COMMON_VenLogKmsg("%s:%d destory GetMMaHeapName=%s s32Ret=0x%x.\n", VENC_FILE_NAME, 194, pstVencMiuProtectAttr->u8MMAHeapName, s32Ret);
        }
        pstVencMiuProtectAttr->bMiuProtectHeapValid     = 0;
        pstVencMiuProtectAttr->u32MaxMiuProtectHeapSize = 0;
        CamOsMemset(pstVencMiuProtectAttr->u8MMAHeapName, 0, VENC_MMA_HEAP_NAME_LEN);
    }
    CamOsMutexUnlock(&pstVencMiuProtectAttr->stVencAttrMutex);
    return 0;
}

E_CODEC_RET DRV_VENC50_COMMON_50AllocateBuf(void *pstDev, uint32 u32ChnId, ST_VENC_BUF *pBuf, uint8 *pMmaHeapName, char *pu8Name, uint8 u8NeedVmap)
{
    DRV_VENC_DEV_S_t *pstVencDev = (DRV_VENC_DEV_S_t *)pstDev;
    HAL_VCODEC_COMMON_MMACB_t *     pMMACB     = &pstVencDev->stVencMmaCb;

    if (pstVencDev == NULL || pBuf == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. dev or buf struct is NULL, name %s\n", VENC_FILE_NAME, 212, pu8Name);
        return E_CODEC_RET_FAIL;
    }
    if (u32ChnId == VENC_DEV_CHN_ID)
    {
        if (pstVencDev->u8VencDevBufCount == VENC_DEV_BUF_NUM - 1)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d. dev buf cnt ov %u\n", VENC_FILE_NAME, 222, pstVencDev->u8VencDevBufCount);
            return E_CODEC_RET_FAIL;
        }
    }
    else
    {
        if (pstVencDev->u8VencChnBufCount[u32ChnId] == VENC_CHN_BUF_NUM - 1)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d. chn %u buf cnt ov %u\n", VENC_FILE_NAME, 230, u32ChnId, pstVencDev->u8VencChnBufCount[u32ChnId]);
            return E_CODEC_RET_FAIL;
        }
    }
    if (pBuf->u32Size & 0x3f)
    {
        HAL_VCODEC_COMMON_VenLogW("%s Cma Allocate Size(0x%x) is not 64byte Align \n", pu8Name, pBuf->u32Size);
    }
    if (pBuf->u32Size < 0x2000)
    {
        HAL_VCODEC_COMMON_VenLogW("%s Cma Allocate Size(0x%x) is not greater than 8k  \n", pu8Name, pBuf->u32Size);
    }
    if (pMMACB->Alloc(pMMACB->pMmaHandle, u32ChnId, pMmaHeapName, (uint8 *)pu8Name, pBuf->u32Size, &pBuf->u64PhyAddr) != 0)
    {
        pBuf->u64PhyAddr = 0;
        HAL_VCODEC_COMMON_VenLogE("alloc cma fail %s %d Name:%s size:0x%x\n", VENC_FILE_NAME, 246, pu8Name, pBuf->u32Size);
        return E_CODEC_RET_FAIL;
    }
    if (u8NeedVmap)
    {
        pBuf->pVirtAddr = pMMACB->Map(pBuf->u64PhyAddr, pBuf->u32Size, 0);
        if (pBuf->pVirtAddr == NULL)
        {
            pMMACB->Free(pMMACB->pMmaHandle, u32ChnId, pBuf->u64PhyAddr);
            pBuf->u64PhyAddr = 0;
            HAL_VCODEC_COMMON_VenLogE("cma map fail %s %d Name:%s size:0x%x\n", VENC_FILE_NAME, 257, pu8Name, pBuf->u32Size);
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
    if (u32ChnId == VENC_DEV_CHN_ID)
    {
        pstVencDev->stVencDevBufList[pstVencDev->u8VencDevBufCount] = *pBuf;
        pstVencDev->u8VencDevBufCount++;
    }
    else
    {
        pstVencDev->stVencChnBufList[u32ChnId][pstVencDev->u8VencChnBufCount[u32ChnId]] = *pBuf;
        pstVencDev->u8VencChnBufCount[u32ChnId]++;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC50_COMMON_50FreeBuf(void *pstDev, uint32 u32ChnId, ST_VENC_BUF *pBuf, uint8 *pMmaHeapName)
{
    DRV_VENC_DEV_S_t *pstVencDev = (DRV_VENC_DEV_S_t *)pstDev;
    HAL_VCODEC_COMMON_MMACB_t *     pMMACB     = &pstVencDev->stVencMmaCb;
    int                        i, j;

    if (pstVencDev == NULL || pBuf == NULL || pBuf->u64PhyAddr == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. dev or buf struct is NULL\n", VENC_FILE_NAME, 290);
        return E_CODEC_RET_FAIL;
    }
    if (u32ChnId == VENC_DEV_CHN_ID)
    {
        for (i = 0; i < VENC_DEV_BUF_NUM; i++)
        {
            if (pBuf->u64PhyAddr == pstVencDev->stVencDevBufList[i].u64PhyAddr)
            {
                for (j = i + 1; j < VENC_DEV_BUF_NUM; j++)
                {
                    pstVencDev->stVencDevBufList[j - 1] = pstVencDev->stVencDevBufList[j];
                }
                pstVencDev->u8VencDevBufCount--;
            }
        }
    }
    else
    {
        for (i = 0; i < VENC_CHN_BUF_NUM; i++)
        {
            if (pBuf->u64PhyAddr == pstVencDev->stVencChnBufList[u32ChnId][i].u64PhyAddr)
            {
                for (j = i + 1; j < VENC_CHN_BUF_NUM; j++)
                {
                    pstVencDev->stVencChnBufList[u32ChnId][j - 1] = pstVencDev->stVencChnBufList[u32ChnId][j];
                }
                pstVencDev->u8VencChnBufCount[u32ChnId]--;
            }
        }
    }
    if (pBuf->pVirtAddr != NULL)
    {
        pMMACB->Unmap(pBuf->pVirtAddr);
    }
    pMMACB->Free(pMMACB->pMmaHandle, u32ChnId, pBuf->u64PhyAddr);
    CamOsMemset(pBuf, 0, sizeof(ST_VENC_BUF));
    return E_CODEC_RET_SUCCESS;
}

void *DRV_VENC50_COMMON_Phy2VirMapping(void *pstDev, uint32 u32ChnId, uint64 u64PhyAddr)
{
    DRV_VENC_DEV_S_t *pstVencDev = (DRV_VENC_DEV_S_t *)pstDev;
    ST_VENC_BUF *     pBuf       = NULL;
    int               i;

    if (u64PhyAddr == 0)
    {
        return NULL;
    }
    u64PhyAddr -= VENC_RISC_MIU_BASE;
    for (i = 0; i < pstVencDev->u8VencDevBufCount; i++)
    {
        if (u64PhyAddr >= pstVencDev->stVencDevBufList[i].u64PhyAddr && u64PhyAddr < pstVencDev->stVencDevBufList[i].u64PhyAddr + pstVencDev->stVencDevBufList[i].u32Size)
        {
            pBuf = &pstVencDev->stVencDevBufList[i];
            break;
        }
    }
    if (pBuf == NULL)
    {
        for (i = 0; i < VENC_CHN_BUF_NUM; i++)
        {
            if (u64PhyAddr >= pstVencDev->stVencChnBufList[u32ChnId][i].u64PhyAddr && u64PhyAddr < pstVencDev->stVencChnBufList[u32ChnId][i].u64PhyAddr + pstVencDev->stVencChnBufList[u32ChnId][i].u32Size)
            {
                pBuf = &pstVencDev->stVencChnBufList[u32ChnId][i];
                break;
            }
        }
    }
    if (pBuf == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("ctx %u unknow phyaddr 0x%llx\n", u32ChnId, u64PhyAddr);
        return NULL;
    }
    if (pBuf->pVirtAddr == NULL)
    {
        return NULL;
    }
    return (char *)pBuf->pVirtAddr + (uint32)(u64PhyAddr - pBuf->u64PhyAddr);
}
