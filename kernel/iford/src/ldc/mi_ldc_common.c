#include "cam_fs_wrapper.h"
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "common/mi_common_rgnsub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "include/mi_ldc_dbgbin.h"
#include "include/iford/mi_eptz_linux.h"
#include "include/mi_ldc_share_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_modparam.h"
#include "hal/ldc/hal_common/drv_ldc.h"
#include "hal/dis/hal_common/drv_dis_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_common.h"
#include "mi_ldc_log.h"

typedef void *CamFsFd;

MI_S32 MI_LDC_COMMON_ChannelWriteLock(void *pdev, MI_U8 devId, MI_U16 chnId);
MI_S32 MI_LDC_COMMON_ChannelWriteUnlock(void *pchn, MI_U8 devId, MI_U16 chnId);
MI_S32 MI_LDC_COMMON_ChannelReadLock(void *pdev, MI_U8 devId, MI_U16 chnId);
MI_S32 MI_LDC_COMMON_MmaFree(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_ldc_MMaBuf_t *pstBuf, MI_BOOL bCache);



MI_LDC_IMPL_ModRes_t *MI_LDC_COMMON_GetLdcModRes(void)
{
    return &g_stLdcModRes;
}

MI_LDC_IMPL_DevInfo_t *MI_LDC_COMMON_GetLdcDevInfo(MI_U8 u8DevId, MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MI_LDC_IMPL_DevInfo_t *pstNext;

    if (g_stLdcModRes.u32MagicNumber != 0x56533333)
    {
        if (pstChnInfo != NULL)
            return pstChnInfo->private_data;
        if (u8DevId != 0)
        {
            DBG_ERR(39, "u8DevId err:%u\n", u8DevId);
            return NULL;
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevInfo, pstNext, &g_stLdcModRes.listDevHead, node)
    {
        if (pstDevInfo->u8DevId == 0 && pstDevInfo->u32MagicNumber == 0x56577724 && pstDevInfo->u8InitCnt != 0)
            return pstDevInfo;
    }
    return NULL;
}



MI_S32 MI_LDC_COMMON_GetLdcChnCnt(MI_U8 u8DevId)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    MI_LDC_IMPL_DevInfo_t *pMVar3;
    int iVar4;
    struct CamOsListHead_t *pCVar5;

    pMVar3 = MI_LDC_COMMON_GetLdcDevInfo(u8DevId,NULL);
    if (pMVar3 == NULL)
    {
        iVar4 = -1;
    }
    else
    {
        pCVar5 = pMVar3->listChnHead.pNext;
        iVar4 = 0;
        pCVar2 = pCVar5->pNext;
        while (pCVar1 = pCVar2, pCVar5 != &pMVar3->listChnHead)
        {
            if ((pCVar5[-0x25b].pNext == (struct CamOsListHead_t *)0x56588888) && (*(s8 *)&pCVar5[-0x25c].pPrev == 1))
                iVar4 = iVar4 + 1;
            pCVar2 = pCVar1->pNext;
            pCVar5 = pCVar1;
        }
    }
    return iVar4;
}

MI_LDC_IMPL_ChnInfo_t *MI_LDC_COMMON_GetLdcChnInfo(MI_U8 u8DevId, MI_U16 u16ChnId)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    MI_LDC_IMPL_DevInfo_t *pMVar3;
    struct CamOsListHead_t *pCVar4;

    pMVar3 = MI_LDC_COMMON_GetLdcDevInfo(u8DevId,NULL);
    if (pMVar3 != NULL)
    {
        pCVar4 = pMVar3->listChnHead.pNext;
        pCVar2 = pCVar4->pNext;
        while (pCVar1 = pCVar2, pCVar4 != &pMVar3->listChnHead)
        {
            if (((*(MI_U16 *)((int)&pCVar4[-0x25c].pPrev + 2) == u16ChnId) && (pCVar4[-0x25b].pNext == (struct CamOsListHead_t *)0x56588888)) && (*(s8 *)&pCVar4[-0x25c].pPrev == 1))
                return (MI_LDC_IMPL_ChnInfo_t *)&pCVar4[-0x25c].pPrev;
            pCVar2 = pCVar1->pNext;
            pCVar4 = pCVar1;
        }
    }
    return NULL;
}

/* The numbers can come straight from a program */
static MI_BOOL _MI_LDC_COMMON_HasLock(MI_U8 devId, MI_U16 chnId)
{
    return devId < sizeof(g_stLdcModRes.stDevLock) / sizeof(g_stLdcModRes.stDevLock[0])
           && chnId < sizeof(((MI_LDC_IMPL_DevInfo_t *)0)->stChnLock) / sizeof(((MI_LDC_IMPL_DevInfo_t *)0)->stChnLock[0]);
}

MI_S32 MI_LDC_COMMON_ChannelWriteLock(void *pdev, MI_U8 devId, MI_U16 chnId)
{
    u32 v2;
    MI_LDC_IMPL_DevInfo_t *pd = pdev;

    v2 = (u32)devId;
    if (pd == NULL)
    {
        if (!_MI_LDC_COMMON_HasLock(devId, chnId))
            return 0x301;
        if (g_stLdcModRes.u8InitCnt != 0)
            CamOsTsemDown(g_stLdcModRes.stDevLock + v2);
        pd = MI_LDC_COMMON_GetLdcDevInfo(devId,NULL);
        if (pd == NULL)
        {
            if (g_stLdcModRes.u8InitCnt != 0)
                CamOsTsemUp(g_stLdcModRes.stDevLock + v2);
            DBG_WRN(116, "Dev:%d hasn\'t been created.\n", v2);
            return 0x301;
        }
        CamOsRwsemDownWrite(&pd->stChnLock[chnId].stChnRwLock);
        if (g_stLdcModRes.u8InitCnt != 0)
            CamOsTsemUp(g_stLdcModRes.stDevLock + v2);
    }
    else
        CamOsRwsemDownWrite(&pd->stChnLock[chnId].stChnRwLock);
    pd->stChnLock[chnId].s32WLockCnt = pd->stChnLock[chnId].s32WLockCnt + 1;
    return 0;
}

MI_S32 MI_LDC_COMMON_ChannelWriteUnlock(void *pchn, MI_U8 devId, MI_U16 chnId)
{
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    CamOsRwsem_t *pstLock;
    u32 uVar3;
    int iVar4;
    MI_LDC_IMPL_ChnInfo_t *pc = pchn;

    uVar3 = (u32)chnId;
    if (pc == NULL)
    {
        pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(devId,NULL);
        if (pMVar1 == NULL)
        {
            DBG_WRN(144, "Dev:%d hasn\'t been created.\n", (u32)devId);
            return 0x301;
        }
        iVar4 = pMVar1->stChnLock[uVar3].s32WLockCnt + -1;
        pMVar1->stChnLock[uVar3].s32WLockCnt = iVar4;
        if (iVar4 != 0)
            MI_SYS_Proc_BugOn(0x94);
        pstLock = &pMVar1->stChnLock[uVar3].stChnRwLock;
    }
    else
    {
        pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(0,pc);
        pMVar1->stChnLock[pc->u16ChnId].s32WLockCnt = pMVar1->stChnLock[pc->u16ChnId].s32WLockCnt + -1;
        if (pMVar1->stChnLock[pc->u16ChnId].s32WLockCnt != 0)
            MI_SYS_Proc_BugOn(0x88);
        pstLock = &pMVar1->stChnLock[pc->u16ChnId].stChnRwLock;
    }
    CamOsRwsemUpWrite(pstLock);
    return 0;
}

MI_S32 MI_LDC_COMMON_ChannelReadLock(void *pdev, MI_U8 devId, MI_U16 chnId)
{
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    u32 v2;
    MI_LDC_IMPL_DevInfo_t *pd = pdev;

    v2 = (u32)devId;
    if (pd == NULL)
    {
        if (!_MI_LDC_COMMON_HasLock(devId, chnId))
            return 0x301;
        if (g_stLdcModRes.u8InitCnt != 0)
            CamOsTsemDown(g_stLdcModRes.stDevLock + v2);
        pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(devId,NULL);
        if (pMVar1 == NULL)
        {
            if (g_stLdcModRes.u8InitCnt != 0)
                CamOsTsemUp(g_stLdcModRes.stDevLock + v2);
            DBG_INFO(174, "Dev:%d hasn\'t been created.", v2);
            return 0x301;
        }
        CamOsRwsemDownRead(&pMVar1->stChnLock[chnId].stChnRwLock);
        if (g_stLdcModRes.u8InitCnt == 0)
            return 0;
        CamOsTsemUp(g_stLdcModRes.stDevLock + v2);
    }
    else
        CamOsRwsemDownRead(&pd->stChnLock[chnId].stChnRwLock);
    return 0;
}

MI_S32 MI_LDC_COMMON_ChannelReadUnlock(void *pchn, MI_U8 devId, MI_U16 chnId)
{
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pc = pchn;

    if (pc == NULL)
    {
        pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(devId,NULL);
        if (pMVar1 == NULL)
        {
            DBG_WRN(195, "Dev:%d hasn\'t been created.\n", (u32)devId);
            MVar2 = 0x301;
        }
        else
        {
            CamOsRwsemUpRead(&pMVar1->stChnLock[chnId].stChnRwLock);
            MVar2 = 0;
        }
    }
    else
    {
        pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(0,pc);
        CamOsRwsemUpRead(&pMVar1->stChnLock[pc->u16ChnId].stChnRwLock);
        MVar2 = 0;
    }
    return MVar2;
}

MI_S32 MI_LDC_COMMON_ChannelLockOperate(void *pPrivate, MI_U8 devId, MI_U16 chnId, MI_U8 operate)
{
    MI_S32 MVar1;

    switch ((u32)operate)
    {
        case 0:
            MVar1 = MI_LDC_COMMON_ChannelWriteLock(pPrivate,devId,chnId);
            return MVar1;
        case 1:
            MVar1 = MI_LDC_COMMON_ChannelWriteUnlock(pPrivate,devId,chnId);
            return MVar1;
        case 2:
            MVar1 = MI_LDC_COMMON_ChannelReadLock(pPrivate,devId,chnId);
            return MVar1;
        case 3:
            MVar1 = MI_LDC_COMMON_ChannelReadUnlock(pPrivate,devId,chnId);
            return MVar1;
        default:
            DBG_ERR(220, "unknow loc operate type:%d\n", (u32)operate);
            return 8;
    }
}

MI_S32 MI_LDC_COMMON_GetLdcAttachedChn(MI_U8 u8DevId, MI_U16 u16ChnId, MI_SYS_ChnPort_t *pstAttachedChnPort, MI_LDC_IMPL_ChnInfo_t **ppstChnInfo)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    MI_LDC_IMPL_DevInfo_t *pMVar3;
    int iVar5;
    struct CamOsListHead_t *pCVar6;

    pMVar3 = MI_LDC_COMMON_GetLdcDevInfo(u8DevId,NULL);
    if (pMVar3 == NULL)
        return MI_ERR_LDC_FAIL;
    if (pstAttachedChnPort == NULL)
    {
    LAB_6000301e:
        pCVar6 = pMVar3->listChnHead.pNext;
        pCVar2 = pCVar6->pNext;
        while (pCVar1 = pCVar2, pCVar6 != &pMVar3->listChnHead)
        {
            if ((pCVar6[-0x25b].pNext == (struct CamOsListHead_t *)0x56588888) && ((u32)*(u16 *)((int)&pCVar6[-0x25c].pPrev + 2) == (u32)u16ChnId))
            {
                if (pCVar6[-600].pNext != (struct CamOsListHead_t *)0x2)
                    return MI_ERR_LDC_FAIL;
                if (*(s8 *)&pCVar6[-0x25b].pPrev == 1)
                {
                    if (ppstChnInfo != NULL)
                        *ppstChnInfo = (MI_LDC_IMPL_ChnInfo_t *)&pCVar6[-0x25c].pPrev;
                    return MI_ERR_LDC_BUSY;
                }
            }
            pCVar2 = pCVar1->pNext;
            pCVar6 = pCVar1;
        }
    }
    else if ((u32)u8DevId == pstAttachedChnPort->u32DevId)
    {
        if (pstAttachedChnPort->u32ChnId < 0x10)
        {
            pCVar6 = pMVar3->listChnHead.pNext;
            pCVar2 = pCVar6->pNext;
            while (pCVar1 = pCVar2, pCVar6 != &pMVar3->listChnHead)
            {
                if (((pCVar6[-0x25b].pNext == (struct CamOsListHead_t *)0x56588888) && (*(s8 *)&pCVar6[-0x25b].pPrev == 1)) && (iVar5 = CamOsMemcmp(pCVar6 + -0x25a,pstAttachedChnPort,0x10), iVar5 == 0))
                {
                    if (ppstChnInfo != NULL)
                    {
                        *ppstChnInfo = (MI_LDC_IMPL_ChnInfo_t *)&pCVar6[-0x25c].pPrev;
                        return 0;
                    }
                    return 0;
                }
                pCVar2 = pCVar1->pNext;
                pCVar6 = pCVar1;
            }
            goto LAB_6000301e;
        }
        DBG_ERR(252, "Invalid dev id: %d attach chnId: %d.\n", (u32)u16ChnId, pstAttachedChnPort->u32ChnId);
    }
    else
        DBG_ERR(246, "Invalid dev id: %d attach devId: %d.\n", (u32)u16ChnId, pstAttachedChnPort->u32DevId);
    return MI_ERR_LDC_FAIL;
}

void MI_LDC_COMMON_TraceTime(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd)
{
    s64 sVar1;
    u32 uVar2;
    u32 uVar3;
    CamOsTimespec_t *p0;
    s64 lVar4;

    if (pstTrace == NULL)
        MI_SYS_Proc_BugOn(0x133);
    p0 = &pstTrace->stTraceTemp;
    if (bEnd == 0)
    {
        lVar4 = CamOsTimeDiff(p0,&pstTrace->stTraceEnd,2);
        if (-1 < lVar4)
        {
            CamOsGetMonotonicTime(p0);
            return;
        }
    }
    else
    {
        lVar4 = CamOsTimeDiff((CamOsTimespec_t *)pstTrace,p0,2);
        if (lVar4 != 0)
        {
            CamOsGetMonotonicTime(&pstTrace->stTraceEnd);
            uVar2 = *(u32 *)((int)&pstTrace->stTraceTemp.nSec + 4);
            sVar1 = pstTrace->stTraceTemp.nNanoSec;
            uVar3 = *(u32 *)((int)&pstTrace->stTraceTemp.nNanoSec + 4);
            *(int *)&pstTrace->stTraceStart.nSec = (int)p0->nSec;
            *(u32 *)((int)&pstTrace->stTraceStart.nSec + 4) = uVar2;
            *(int *)&pstTrace->stTraceStart.nNanoSec = (int)sVar1;
            *(u32 *)((int)&pstTrace->stTraceStart.nNanoSec + 4) = uVar3;
        }
    }
}

MI_S64 MI_LDC_COMMON_TimeDiff(MI_LDC_IMPL_TimeTrace_t *pstTrace)
{
    s64 lVar1;

    if (pstTrace == NULL)
        MI_SYS_Proc_BugOn(0x148);
    lVar1 = CamOsTimeDiff((CamOsTimespec_t *)pstTrace,&pstTrace->stTraceEnd,2);
    return lVar1;
}

MI_S32 MI_LDC_COMMON_GetFileSize(char *pName)
{
    u32 uVar1;
    int iVar2;
    CamFsFd tFd;

    tFd = pName;
    uVar1 = CamFsOpen(&tFd,pName,0x10001,0x1a4);
    if (uVar1 == 0)
    {
        iVar2 = CamFsSeek(tFd,0,0xff000002);
        CamFsClose(tFd);
    }
    else
        iVar2 = 0;
    return iVar2;
}

MI_S32 MI_LDC_COMMON_ReadFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    u32 uVar1;
    int iVar3;
    MI_S32 MVar5;
    CamFsFd tFd;

    uVar1 = CamFsOpen(&tFd,pName,0xc000c,0x1ff);
    if (uVar1 != 0)
    {
        MVar5 = MI_ERR_LDC_FAIL;
        DBG_ERR(356, "Open %s FAIL\n\n", pName);
        goto LAB_60003256;
    }
    iVar3 = CamFsSeek(tFd,u32Offset,0xff000000);
    if (iVar3 < 0)
    {
        DBG_ERR(362, "CamFsSeek %s failed\n", pName);
    LAB_p1:
        MVar5 = MI_ERR_LDC_FAIL;
    }
    else
    {
        uVar1 = CamFsRead(tFd,pBuf,u32Len);
        if (uVar1 < u32Len)
        {
            DBG_ERR(369, "CamFsRead %s failed\n", pName);
            goto LAB_p1;
        }
        DBG_INFO(375, "read file(%s) v1 ok ..............[len:%d]", pName, u32Len);
        MVar5 = 0;
    }
    CamFsClose(tFd);
LAB_60003256:
    return MVar5;
}

MI_S32 MI_LDC_COMMON_WriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    u32 uVar1;
    int iVar3;
    MI_U32 MVar5;
    MI_S32 MVar6;
    CamFsFd tFd;

    uVar1 = CamFsOpen(&tFd,pName,0xc000c,0x1ff);
    if (uVar1 != 0)
    {
        MVar6 = MI_ERR_LDC_FAIL;
        DBG_ERR(391, "Open %s FAIL\n\n", pName);
        goto LAB_60003376;
    }
    iVar3 = CamFsSeek(tFd,u32Offset,0xff000000);
    if (iVar3 < 0)
    {
        DBG_ERR(397, "CamFsSeek %s failed\n", pName);
    LAB_p1:
        MVar6 = MI_ERR_LDC_FAIL;
    }
    else
    {
        if ((u32Len != 0) && (MVar5 = CamFsWrite(tFd,pBuf,u32Len), MVar5 != u32Len))
        {
            DBG_ERR(403, "CamFsWrite %s failed\n\n", pName);
            goto LAB_p1;
        }
        DBG_WRN(409, "write file(%s) v1 ok ..............[len:%d]\n\n", pName, u32Len);
        MVar6 = 0;
    }
    CamFsClose(tFd);
LAB_60003376:
    return MVar6;
}

MI_S32 MI_LDC_COMMON_Memcpy(void *pdst, void *psrc, MI_U32 u32Length, MI_BOOL bIsPhy)
{
    u32 uVar1;
    MI_S32 MVar2;

    if (u32Length == 0)
    {
        MVar2 = -0x5fe8dfe1;
    }
    else
    {
        uVar1 = CamOsMemIsUserSpace(psrc);
        if (uVar1 == 0)
        {
            CamOsCopyFromUpperLayer(pdst,psrc,u32Length);
            MVar2 = 0;
        }
        else
        {
            CamOsMemcpy(pdst,psrc,u32Length);
            MVar2 = 0;
        }
    }
    return MVar2;
}

void MI_LDC_COMMON_InitMmaMgmt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    CamOsTsemInit((void **)&pstChnInfo->stMmaBufferMgmt,1);
    CAM_OS_INIT_LIST_HEAD(&pstChnInfo->stMmaBufferMgmt.stListHead);
}

void MI_LDC_COMMON_DeInitMmaMgmt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    CamOsTsemDeinit((void **)&pstChnInfo->stMmaBufferMgmt);
}

void MI_LDC_COMMON_CheckAndFreeAllMmaNode(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    int iVar3;
    struct CamOsListHead_t *pEntry;
    struct CamOsListHead_t **p0;
    struct CamOsListHead_t *head;
    mi_ldc_MMaBuf_t stBuf;

    head = &pstChnInfo->stMmaBufferMgmt.stListHead;
    memset(&stBuf,0,0x20);
    iVar3 = CAM_OS_LIST_EMPTY(head);
    if (iVar3 == 0)
    {
        DBG_WRN(466, "Certain memory have not been freed, so compulsory measure for freeing buffer has taken!\n\n");
        DBG_WRN(467, "non-free list size=[%d], peak time=[%lld]\n", pstChnInfo->stMmaBufferMgmt.stMmaDbg.u32ListSize, pstChnInfo->stMmaBufferMgmt.stMmaDbg.s64PeakTime);
        CamOsTsemDown((void **)&pstChnInfo->stMmaBufferMgmt);
        pEntry = pstChnInfo->stMmaBufferMgmt.stListHead.pNext;
        pCVar2 = pEntry->pNext;
        while (pCVar1 = pCVar2, p0 = &pEntry[-3].pPrev, head != pEntry)
        {
            DBG_WRN(472, "va=[%p], pa=[%llx], size=[%d]\n\n", *p0, *(u64 *)&pEntry[-2].pPrev, (int)pEntry[-1].pPrev);
            *(u32 *)&stBuf.phyAddr = (u32)pEntry[-2].pPrev;
            *(u32 *)((char *)&stBuf.phyAddr + 4) = (u32)pEntry[-1].pNext;
            stBuf.pVirAddr = *p0;
            stBuf.u32BufSize = (MI_U32)pEntry[-1].pPrev;
            MI_LDC_COMMON_MmaFree(pstChnInfo->private_data,&stBuf,1);
            CAM_OS_LIST_DEL(pEntry);
            CamOsMemRelease(p0);
            pCVar2 = pCVar1->pNext;
            pEntry = pCVar1;
        }
        CamOsTsemUp((void **)&pstChnInfo->stMmaBufferMgmt);
    }
    MI_LDC_COMMON_DeInitMmaMgmt(pstChnInfo);
}

MI_S32 MI_LDC_COMMON_FreeMmaNodeFromList(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstBuf)
{
    struct CamOsListHead_t *pEntry;
    struct CamOsListHead_t *pCVar1;

    CamOsTsemDown((void **)&pstChnInfo->stMmaBufferMgmt);
    pEntry = pstChnInfo->stMmaBufferMgmt.stListHead.pPrev;
    pCVar1 = pEntry->pPrev;
    do
    {
        if (pEntry == &pstChnInfo->stMmaBufferMgmt.stListHead)
        {
            DBG_WRN(504, "No matched list node to free! 0x%llx, %px, %u\n\n", pstBuf->phyAddr, pstBuf->pVirAddr, pstBuf->u32BufSize);
        LAB_60003516:
            CamOsTsemUp((void **)&pstChnInfo->stMmaBufferMgmt);
            return 0;
        }
        if (*(struct CamOsListHead_t **)((int)&pstBuf->phyAddr + 4) == pEntry[-1].pNext && *(struct CamOsListHead_t **)&pstBuf->phyAddr == pEntry[-2].pPrev)
        {
            CAM_OS_LIST_DEL(pEntry);
            CamOsMemRelease(&pEntry[-3].pPrev);
            pstChnInfo->stMmaBufferMgmt.stMmaDbg.u32ListSize = pstChnInfo->stMmaBufferMgmt.stMmaDbg.u32ListSize - 1;
            goto LAB_60003516;
        }
        pEntry = pCVar1;
        pCVar1 = pCVar1->pPrev;
    } while ( 1 );
}

MI_S32 MI_LDC_COMMON_AddMmaNodeToList(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstBuf)
{
    u32 *puVar1;
    MI_S32 MVar3;
    u32 uVar4;

    puVar1 = CamOsMemCalloc(1,0x20);
    if (puVar1 == NULL)
    {
        DBG_ERR(518, "fail to alloc memory!\n");
        MVar3 = -0x5fe8dff4;
    }
    else
    {
        uVar4 = *(u32 *)((int)&pstBuf->phyAddr + 4);
        puVar1[2] = (int)pstBuf->phyAddr;
        puVar1[3] = uVar4;
        *puVar1 = (u32)pstBuf->pVirAddr;
        puVar1[4] = pstBuf->u32BufSize;
        CamOsTsemDown((void **)&pstChnInfo->stMmaBufferMgmt);
        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(puVar1 + 5),&pstChnInfo->stMmaBufferMgmt.stListHead);
        pstChnInfo->stMmaBufferMgmt.stMmaDbg.u32ListSize = pstChnInfo->stMmaBufferMgmt.stMmaDbg.u32ListSize + 1;
        CamOsTsemUp((void **)&pstChnInfo->stMmaBufferMgmt);
        MVar3 = 0;
    }
    return MVar3;
}

MI_S32 MI_LDC_COMMON_MmaFree(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_ldc_MMaBuf_t *pstBuf, MI_BOOL bCache)
{
    u32 v2;
    MI_SYS_DRV_HANDLE pvVar2;

    if (pstDevInfo == NULL)
        MI_SYS_Proc_BugOn(0x21c);
    pvVar2 = pstDevInfo->hDevSysHandle;
    if (pstBuf->pVirAddr == NULL)
    {
        v2 = 0;
    }
    else
    {
        if (pstBuf->u32BufSize == 0)
            MI_SYS_Proc_BugOn(0x223);
        v2 = 0;
        if ((bCache != 0) && (v2 = g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pstBuf->pVirAddr,pstBuf->u32BufSize), v2 != 0))
            DBG_ERR(553, "failed to flushInvalid mem, ret: %d\n", v2);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pstBuf->pVirAddr);
        pstBuf->pVirAddr = NULL;
    }
    if (pstBuf->phyAddr != 0)
    {
        v2 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pvVar2,0,pstBuf->phyAddr);
        if (v2 != 0)
            DBG_ERR(564, "failed to free mem: %llx %d\n", pstBuf->phyAddr, pstBuf->u32BufSize);
        pstBuf->phyAddr = 0;
    }
    return v2;
}

MI_S32 MI_LDC_COMMON_MemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstBuf, MI_BOOL bCache)
{
    MI_LDC_IMPL_TimeTrace_t *pstTrace = &pstChnInfo->stMmaBufferMgmt.stMmaDbg.stTraversalTime;
    MI_S64 s64Time;

    MI_LDC_COMMON_TraceTime(pstTrace,0);
    MI_LDC_COMMON_FreeMmaNodeFromList(pstChnInfo,pstBuf);
    MI_LDC_COMMON_TraceTime(pstTrace,1);
    s64Time = MI_LDC_COMMON_TimeDiff(pstTrace);
    if (pstChnInfo->stMmaBufferMgmt.stMmaDbg.s64PeakTime < s64Time)
        pstChnInfo->stMmaBufferMgmt.stMmaDbg.s64PeakTime = s64Time;
    return MI_LDC_COMMON_MmaFree(pstChnInfo->private_data,pstBuf,bCache);
}

MI_S32 MI_LDC_COMMON_MmaAlloc(MI_LDC_IMPL_DevInfo_t *pstDevInfo, char *pu8Name, mi_ldc_MMaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail)
{
    MI_SYS_DRV_HANDLE pvVar1;
    MI_S32 MVar2;
    void *pvVar4;

    if (pstDevInfo == NULL)
        MI_SYS_Proc_BugOn(0x25c);
    if (pstBuf == NULL)
        MI_SYS_Proc_BugOn(0x25d);
    if (u32BufSize == 0)
        MI_SYS_Proc_BugOn(0x25e);
    pvVar1 = pstDevInfo->hDevSysHandle;
    pstBuf->phyAddr = 0;
    MVar2 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc (pvVar1,0,NULL,(MI_U8 *)pu8Name,u32BufSize,&pstBuf->phyAddr,bTail);
    if (MVar2 == 0)
    {
        pstBuf->u32BufSize = u32BufSize;
        pvVar4 = g_mi_sys_internal_apis.mi_sys_Vmap(pstBuf->phyAddr,u32BufSize,bCache);
        pstBuf->pVirAddr = pvVar4;
        if (pvVar4 != NULL)
            return 0;
        MVar2 = MI_ERR_LDC_FAIL;
        DBG_ERR(623, "failed to map buf, phy:0x%llx size:%d \n", pstBuf->phyAddr, pstBuf->u32BufSize);
    }
    else
        DBG_ERR(614, "failed to alloc buf:%d \n", u32BufSize);
    if (pstBuf->phyAddr != 0)
        MI_LDC_COMMON_MmaFree(pstDevInfo,pstBuf,bCache);
    CamOsMemset(pstBuf,0,0x20);
    return MVar2;
}

MI_S32 MI_LDC_COMMON_MemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, mi_ldc_MMaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_COMMON_MmaAlloc(pstChnInfo->private_data,pu8Name,pstBuf,u32BufSize,bCache,bTail);
    if (MVar1 == 0)
    {
        MVar1 = MI_LDC_COMMON_AddMmaNodeToList(pstChnInfo,pstBuf);
        return MVar1;
    }
    return MVar1;
}

MI_S32 MI_LDC_COMMON_FlushCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_S32 MVar1;

    if (pVirtAddr == NULL)
        MI_SYS_Proc_BugOn(0x291);
    MVar1 = g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirtAddr,u32Size);
    return MVar1;
}

void *MI_LDC_COMMON_Vmap(MI_PHY PhyAddr, MI_U32 u32Size, MS_BOOL bCache)
{
    void *pvVar1;

    if ((PhyAddr != 0) && (u32Size != 0))
    {
        pvVar1 = g_mi_sys_internal_apis.mi_sys_Vmap(PhyAddr,u32Size,bCache);
        return pvVar1;
    }
    return NULL;
}

void MI_LDC_COMMON_UnVmap(void *pVirtAddr, MI_U32 u32Size)
{
    if (pVirtAddr == NULL)
        MI_SYS_Proc_BugOn(0x2a1);
    if (u32Size == 0)
        MI_SYS_Proc_BugOn(0x2a2);
    g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirtAddr,u32Size);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
}

MI_U32 MI_LDC_COMMON_FuncNotSupport(char *func)
{
    DBG_ERR(683, " %s NOT SUPPORT, please check chip config\n", func);
    return 0xa0172008;
}
