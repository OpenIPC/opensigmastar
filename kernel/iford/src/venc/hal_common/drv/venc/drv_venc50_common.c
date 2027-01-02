#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_dev.h"

#define VENC_FILE_NAME "drv_venc50_common.c"

#define VENC_MMA_HEAP_NAME_LEN     64
#define VENC_MIU_PROTECT_ID_NUM    2
#define VENC_MIU_BLOCK_ALREADY     (-2)
#define VENC_MMA_HEAP_DESTORY_SIZE 0xffffffff

static ST_VencMiuProtectAttr stVencMiuProtectAttr;

static ST_VencMiuProtectAttr g_stVencMiuProtectAttr;

ST_VencMiuProtectAttr *DrvVenc50MmaGetST_VencMiuProtectAttr(void)
{
    return &g_stVencMiuProtectAttr;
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
    ST_VencMiuProtectAttr *p0;
    u32 uVar1;
    int iVar2;
    char *pu8Fmt;
    u32 uVar3;
    uint8 uVar4;
    int v3;
    uint32 u32ProtectIdArray[2];

    p0 = DrvVenc50MmaGetST_VencMiuProtectAttr();
    if (pstMmaCb == NULL)
    {
        VenLogE("%s:%d no MMACB to use\n","drv_venc50_common.c",0x39);
        return -1;
    }
    CamOsMutexLock(&p0->stVencAttrMutex);
    uVar4 = p0->u8MiuProtectExecutedCnt;
    if (uVar4 != 0)
        goto LAB_600186c6;
    if (((pstMmaCb->GetMMaHeapName == NULL) || (pstMmaCb->SetMiuProtectMMa == NULL)) || (p0->bMiuProtectHeapValid != 0))
    {
        p0->bMiuProtectHeapValid = 0;
    }
    else
    {
        u32ProtectIdArray[0] = 0x11;
        u32ProtectIdArray[1] = 0x72;
        CamOsMemset(p0,0,0x40);
        uVar1 = (*pstMmaCb->GetMMaHeapName)(p0->u8MMAHeapName,0x40,p0->u32MaxMiuProtectHeapSize);
        v3 = 0;
        if (uVar1 == 0)
        {
            iVar2 = CamOsStrlen((char *)p0);
            v3 = 0;
            if (iVar2 != 0)
                v3 = 1;
        }
        p0->bMiuProtectHeapValid = (uint8)v3;
        VenLogKmsg("%s:%d s32Ret=0x%x, bMiuProtectHeapValid=%d u8MMAHeapName=%s, heapsize=%d.\n", "drv_venc50_common.c",0x5d,uVar1,v3,(char *)p0,p0->u32MaxMiuProtectHeapSize);
        if (p0->bMiuProtectHeapValid != 0)
        {
            uVar1 = (*pstMmaCb->SetMiuProtectMMa)(p0->u8MMAHeapName,u32ProtectIdArray,2,1);
            if (uVar1 == 0xfffffffe)
            {
                pu8Fmt = "%s:%d SetMiuProtectMMa is already enabled, s32Ret=0x%x.\n";
                uVar3 = 0x65;
            LAB_60018754:
                VenLogW(pu8Fmt,"drv_venc50_common.c",uVar3,uVar1);
            }
            else if (uVar1 != 0)
            {
                pu8Fmt = "%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n";
                uVar3 = 0x69;
                goto LAB_60018754;
            }
            VenLogKmsg("%s:%d SetMiuProtectMMa s32Ret=0x%x.\n","drv_venc50_common.c",0x6b,uVar1);
        }
    }
    uVar4 = p0->u8MiuProtectExecutedCnt;
LAB_600186c6:
    p0->u8MiuProtectExecutedCnt = uVar4 + 1;
    CamOsMutexUnlock(&p0->stVencAttrMutex);
    return 0;
}

int DrvVenc50MmaMiuProtectDisable(EncMMACB *pstMmaCb)
{
    ST_VencMiuProtectAttr *v2;
    u32 uVar1;
    char *pu8Fmt;
    u32 uVar2;
    uint8 uVar3;
    CamOsMutex_t *p0;
    uint32 u32ProtectIdArray[2];

    v2 = DrvVenc50MmaGetST_VencMiuProtectAttr();
    if (pstMmaCb == NULL)
    {
        VenLogE("%s:%d no MMACB to use\n","drv_venc50_common.c",0x7f);
        return -1;
    }
    p0 = &v2->stVencAttrMutex;
    CamOsMutexLock(p0);
    uVar3 = v2->u8MiuProtectExecutedCnt + 0xff;
    v2->u8MiuProtectExecutedCnt = uVar3;
    if ((uVar3 != 0) || (v2->bMiuProtectHeapValid == 0))
        goto LAB_600187f6;
    u32ProtectIdArray[0] = 0x11;
    u32ProtectIdArray[1] = 0x72;
    if ((pstMmaCb->SetMiuProtectMMa == NULL) || (pstMmaCb->GetMMaHeapName == NULL))
    {
        VenLogE("%s:%d pfnMmaCb->SetMiuProtectMMa/GetMMaHeapName is null.\n","drv_venc50_common.c",0x94) ;
        CamOsMutexUnlock(p0);
        return -1;
    }
    uVar1 = (*pstMmaCb->SetMiuProtectMMa)(v2->u8MMAHeapName,u32ProtectIdArray,2,0);
    if (uVar1 == 0xfffffffe)
    {
        pu8Fmt = "%s:%d SetMiuProtectMMa is already disabled, s32Ret=0x%x.\n";
        uVar2 = 0x9d;
    LAB_6001884a:
        VenLogW(pu8Fmt,"drv_venc50_common.c",uVar2,uVar1);
    }
    else if (uVar1 != 0)
    {
        pu8Fmt = "%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n";
        uVar2 = 0xa1;
        goto LAB_6001884a;
    }
    VenLogKmsg("%s:%d disable SetMiuProtectMMa s32Ret=0x%x.\n","drv_venc50_common.c",0xa3,uVar1);
    if (v2->u32MaxMiuProtectHeapSize != 0)
    {
        uVar1 = (*pstMmaCb->GetMMaHeapName)(v2->u8MMAHeapName,0x40,0xffffffff);
        if (uVar1 != 0)
            VenLogE("%s:%d destory mma_codec_heap, s32Ret=0x%x.\n","drv_venc50_common.c",0xab,uVar1);
        VenLogKmsg("%s:%d destory GetMMaHeapName=%s s32Ret=0x%x.\n","drv_venc50_common.c",0xad, (char *)v2,uVar1);
    }
    v2->bMiuProtectHeapValid = 0;
    v2->u32MaxMiuProtectHeapSize = 0;
    CamOsMemset(v2,0,0x40);
LAB_600187f6:
    CamOsMutexUnlock(p0);
    return 0;
}

E_CODEC_RET DrvVenc50AllocateBuf(void *pstDev, uint32 u32ChnId, ST_VencBuf *pBuf, uint8 *pMmaHeapName, char *pu8Name, uint8 u8NeedVmap)
{
    int32 iVar1;
    void *p0;
    ST_DrvVencDev *pstVencDev = pstDev;
    int32 (*p_Var2)(void *, uint32);

    if ((pstVencDev == NULL) || (pBuf == NULL))
    {
        VenLogE("%s %d. dev or buf struct is NULL, name %s\n","drv_venc50_common.c",0xbf,pu8Name);
    }
    else
    {
        if ((pBuf->u32Size & 0xfff) != 0)
            VenLogW("%s Cma Allocate Size(0x%x) is not 4k Align \n",pu8Name,pBuf->u32Size);
        if (pBuf->u32Size < 0x2000)
            VenLogW("%s Cma Allocate Size(0x%x) is not greater than 8k  \n",pu8Name,pBuf->u32Size);
        iVar1 = (*pstVencDev->stVencMmaCb.Alloc) (pstVencDev->stVencMmaCb.pMmaHandle,u32ChnId,pMmaHeapName,(u8 *)pu8Name, pBuf->u32Size,&pBuf->u64PhyAddr);
        if (iVar1 == 0)
        {
            if (u8NeedVmap == 0)
            {
                pBuf->pVirtAddr = NULL;
            }
            else
            {
                p0 = (*pstVencDev->stVencMmaCb.Map)(pBuf->u64PhyAddr,pBuf->u32Size,0);
                pBuf->pVirtAddr = p0;
                if (p0 == NULL)
                {
                    (*pstVencDev->stVencMmaCb.Free)(pstVencDev->stVencMmaCb.pMmaHandle,u32ChnId,pBuf->u64PhyAddr);
                    *(u32 *)&pBuf->u64PhyAddr = 0xffffffff;
                    *(u32 *)((int)&pBuf->u64PhyAddr + 4) = 0;
                    VenLogE("cma map fail %s %d Name:%s size:0x%x\n","drv_venc50_common.c",0xdb,pu8Name, pBuf->u32Size);
                    return ~E_CODEC_RET_SUCCESS;
                }
                CamOsMemset(p0,0,pBuf->u32Size);
                p_Var2 = pstVencDev->stVencMmaCb.Flush;
                if (p_Var2 != NULL)
                {
                    (*p_Var2)(pBuf->pVirtAddr,pBuf->u32Size);
                    return E_CODEC_RET_SUCCESS;
                }
                CamOsMemFlush(pBuf->pVirtAddr,pBuf->u32Size);
            }
            return E_CODEC_RET_SUCCESS;
        }
        pBuf->u64PhyAddr = 0;
        VenLogE("alloc cma fail %s %d Name:%s size:0x%x\n","drv_venc50_common.c",0xd0,pu8Name, pBuf->u32Size);
    }
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET DrvVenc50FreeBuf(void *pstDev, uint32 u32ChnId, ST_VencBuf *pBuf, uint8 *pMmaHeapName)
{
    ST_DrvVencDev *pstVencDev = (ST_DrvVencDev *)pstDev;
    EncMMACB *     pMMACB     = &pstVencDev->stVencMmaCb;

    if (pstVencDev == NULL || pBuf == NULL)
    {
        VenLogE("%s %d. dev or buf struct is NULL\n", VENC_FILE_NAME, 0xef);
        return E_CODEC_RET_FAIL;
    }
    if (pBuf->pVirtAddr != NULL)
    {
        pMMACB->Unmap(pBuf->pVirtAddr);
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
