#include <linux/string.h>
#include "cam_os_wrapper.h"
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
#include "mi_ldc_res_mgn.h"
#include "include/iford/mi_ldc_bin_cfg.h"
#include "mi_ldc_common.h"
#include "mi_ldc_drv.h"
#include "mi_ldc_log.h"



static MI_S32 _MI_LDC_RES_InvalidInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstLdcInfo)
{
    if (pstLdcInfo == NULL)
        MI_SYS_Proc_BugOn(0x19);
    if (pstLdcInfo->pVirAddr != NULL)
        MI_LDC_COMMON_MemFree(pstChnInfo,pstLdcInfo,1);
    CamOsMemset(pstLdcInfo,0,0x20);
    return 0;
}

static MI_S32 _MI_LDC_RES_UpdateInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstLdcInfo, mi_ldc_MMaBuf_t *pstSrcInfo)
{
    MI_PHY MVar1;
    u32 uVar2;
    MI_U32 MVar3;
    void *pvVar4;
    u32 uVar5;

    if (pstLdcInfo == NULL)
        MI_SYS_Proc_BugOn(0x2a);
    if (pstLdcInfo->pVirAddr != NULL)
    {
        DBG_DEBUG(47, "Info has be assigned, invalid it first");
        _MI_LDC_RES_InvalidInfo(pstChnInfo,pstLdcInfo);
    }
    uVar2 = *(u32 *)((u8 *)pstSrcInfo + 0x4);
    MVar1 = pstSrcInfo->phyAddr;
    uVar5 = *(u32 *)((int)&pstSrcInfo->phyAddr + 4);
    pstLdcInfo->pVirAddr = pstSrcInfo->pVirAddr;
    *(u32 *)((u8 *)pstLdcInfo + 0x4) = uVar2;
    *(int *)&pstLdcInfo->phyAddr = (int)MVar1;
    *(u32 *)((int)&pstLdcInfo->phyAddr + 4) = uVar5;
    MVar3 = pstSrcInfo->u32Private;
    pvVar4 = pstSrcInfo->pUsrVirAddr;
    uVar2 = *(u32 *)((u8 *)pstSrcInfo + 0x1c);
    pstLdcInfo->u32BufSize = pstSrcInfo->u32BufSize;
    pstLdcInfo->u32Private = MVar3;
    pstLdcInfo->pUsrVirAddr = pvVar4;
    *(u32 *)((u8 *)pstLdcInfo + 0x1c) = uVar2;
    CamOsMemset(pstSrcInfo,0,0x20);
    return 0;
}

static MI_S32 _MI_LDC_RES_InValidateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_RES_ViewRes_t *pstViewRes)
{
    mi_ldc_MMaBuf_t *pmVar1;
    u32 uVar2;

    if (pstViewRes == NULL)
        MI_SYS_Proc_BugOn(0x3d);
    pmVar1 = &pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo;
    for (uVar2 = 0; uVar2 < (u32)pstViewRes->s32ViewNum; uVar2 = uVar2 + 1)
    {
        _MI_LDC_RES_InvalidInfo(pstChnInfo,pmVar1);
        _MI_LDC_RES_InvalidInfo(pstChnInfo,pmVar1 + 1);
        pmVar1 = (mi_ldc_MMaBuf_t *)&pmVar1[3].u32BufSize;
    }
    pmVar1 = pstViewRes->stPrivateRes;
    for (uVar2 = 0; uVar2 < (u32)pstViewRes->s32PrivateCnt; uVar2 = uVar2 + 1)
    {
        MI_LDC_COMMON_MemFree(pstChnInfo,pmVar1,1);
        pmVar1 = pmVar1 + 1;
    }
    CamOsMemset(pstViewRes,0,0x6b0);
    return 0;
}

MI_S32 MI_LDC_RES_ViewResInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    DBG_ENTER(81, "");
    CamOsTsemInit((void **)&pstChnInfo->stViewRes,1);
    CAM_OS_INIT_LIST_HEAD(&pstChnInfo->stViewRes.stResHead);
    DBG_EXIT_OK(84, "");
    return 0;
}

MI_S32 MI_LDC_RES_ViewResDeinit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pEntry;
    MI_LDC_RES_ViewRes_t *pstViewRes;
    int iVar4;
    int iVar5;

    __typeof__(((struct MI_LDC_IMPL_ChnInfo_s *)0)->stViewRes) *p0;
    p0 = &pstChnInfo->stViewRes;
    iVar5 = 100;
    DBG_ENTER(93, "");
    while (iVar5 = iVar5 + -1, iVar5 != -1)
    {
        CamOsTsemDown((void **)p0);
        pEntry = pstChnInfo->stViewRes.stResHead.pNext;
        iVar4 = 0;
        pCVar2 = pEntry->pNext;
        while ( 1 )
        {
            pCVar1 = pCVar2;
            pstViewRes = (MI_LDC_RES_ViewRes_t *)(pEntry + -0xd5);
            if (pEntry == &pstChnInfo->stViewRes.stResHead)
                break;
            if ((pstViewRes->u32Ref == 0) || (iVar5 == 1))
            {
                CAM_OS_LIST_DEL(pEntry);
                _MI_LDC_RES_InValidateViewRes(pstChnInfo,pstViewRes);
                CamOsMemRelease(pstViewRes);
            }
            else
                iVar4 = iVar4 + 1;
            pCVar2 = pCVar1->pNext;
            pEntry = pCVar1;
        }
        CamOsTsemUp((void **)p0);
        if (iVar4 != 0)
            CamOsMsSleep(5);
    }
    CamOsTsemDeinit((void **)p0);
    DBG_EXIT_OK(122, "");
    return 0;
}

static MI_U32 _MI_LDC_RES_GetViewResNum(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 MVar1;
    struct CamOsListHead_t *pCVar2;

    MVar1 = 0;
    for (pCVar2 = pstChnInfo->stViewRes.stResHead.pNext; pCVar2 != &pstChnInfo->stViewRes.stResHead; pCVar2 = pCVar2->pNext)
        MVar1 = MVar1 + 1;
    return MVar1;
}

MI_U32 MI_LDC_RES_GetViewResNum(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 MVar1;

    CamOsTsemDown((void **)&pstChnInfo->stViewRes);
    MVar1 = _MI_LDC_RES_GetViewResNum(pstChnInfo);
    CamOsTsemUp((void **)&pstChnInfo->stViewRes);
    return MVar1;
}

static void _MI_LDC_RES_InvalOldestViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64CurPts)
{
    MI_LDC_RES_ViewRes_t *pstViewRes = NULL;
    MI_LDC_RES_ViewRes_t *pstNextRes = NULL;

    if (u64CurPts == 0)
    {
        if (_MI_LDC_RES_GetViewResNum(pstChnInfo) <= 1)
            return;
        pstViewRes = CAM_OS_LIST_FIRST_ENTRY(&pstChnInfo->stViewRes.stResHead, MI_LDC_RES_ViewRes_t, node);
        if (pstViewRes->u32Ref != 0)
            return;
        CAM_OS_LIST_DEL(&pstViewRes->node);
        _MI_LDC_RES_InValidateViewRes(pstChnInfo, pstViewRes);
        CamOsMemRelease(pstViewRes);
        return;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstViewRes, pstNextRes, &pstChnInfo->stViewRes.stResHead, node)
    {
        if (pstViewRes->u64Pts < u64CurPts && pstViewRes->u32Ref == 0)
        {
            CAM_OS_LIST_DEL(&pstViewRes->node);
            _MI_LDC_RES_InValidateViewRes(pstChnInfo, pstViewRes);
            CamOsMemRelease(pstViewRes);
        }
    }
}

static void _MI_LDC_RES_DeleteExcessViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    MI_U32 MVar3;
    struct CamOsListHead_t *pEntry;
    MI_LDC_RES_ViewRes_t *pstViewRes;

    MVar3 = _MI_LDC_RES_GetViewResNum(pstChnInfo);
    if (1 < MVar3)
    {
        pEntry = pstChnInfo->stViewRes.stResHead.pNext;
        pCVar2 = pEntry->pNext;
        while ((pCVar1 = pCVar2, pstViewRes = (MI_LDC_RES_ViewRes_t *)(pEntry + -0xd5), pEntry != &pstChnInfo->stViewRes.stResHead && (MVar3 != 1)))
        {
            if (pstViewRes->u32Ref == 0)
            {
                CAM_OS_LIST_DEL(pEntry);
                MVar3 = MVar3 - 1;
                _MI_LDC_RES_InValidateViewRes(pstChnInfo,pstViewRes);
                CamOsMemRelease(pstViewRes);
            }
            pCVar2 = pCVar1->pNext;
            pEntry = pCVar1;
        }
    }
}

static MI_S32 _MI_LDC_RES_CreateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_RES_ViewCfg_t *pstViewCfg, MI_LDC_RES_ViewRes_t **ppstViewRes)
{
    MI_LDC_RES_ViewRes_t *pstViewRes;
    MI_LDC_DbgBufType_e MVar2;
    mi_ldc_BinBuf_t *pmVar3;
    mi_ldc_BinBuf_t *pmVar4;
    u32 uVar5;
    MI_S32 *p0;
    u32 uVar6;
    MI_BOOL *pMVar7;
    MI_S32 MVar8;
    void *pvVar9;
    u32 v2;
    MI_U32 MVar10;
    mi_ldc_MMaBuf_t stViewBufInfo;
    mi_ldc_MMaBuf_t stTileBufInfo;

    memset(&stViewBufInfo,0,0x20);
    memset(&stTileBufInfo,0,0x20);
    DBG_ENTER(224, "");
    pstViewRes = CamOsMemCalloc(1,0x6b0);
    if (pstViewRes == NULL)
    {
        MVar8 = MI_ERR_LDC_NOMEM;
        DBG_ERR(229, "No Mem\n");
    LAB_6000c9ee:
        if (stViewBufInfo.phyAddr != 0)
            MI_LDC_COMMON_MemFree(pstChnInfo,&stViewBufInfo,1);
        if (stTileBufInfo.phyAddr != 0)
            MI_LDC_COMMON_MemFree(pstChnInfo,&stTileBufInfo,1);
        if (pstViewRes != NULL)
        {
            _MI_LDC_RES_InValidateViewRes(pstChnInfo,pstViewRes);
            CamOsMemRelease(pstViewRes);
        }
        DBG_DEBUG(456, "Create ViewRes fail");
    }
    else
    {
        uVar5 = 0;
        DBG_TRACE(234, "view num:%d", pstViewCfg->u32CfgNum);
        for (uVar6 = 0; uVar6 < pstViewCfg->u32CfgNum; uVar6 = uVar6 + 1)
        {
            stViewBufInfo.phyAddr = 0;
            pmVar3 = pstViewCfg->pstCfg;
            stViewBufInfo.pVirAddr = NULL;
            pvVar9 = pmVar3[uVar6].stBinBuf.pVirAddr;
            if ((pvVar9 == NULL) || (MVar10 = pmVar3[uVar6].stBinBuf.u32BufSize, MVar10 == 0))
            {
                MVar10 = pstViewCfg->pstCfg[uVar6].stBinBuf.u32BufSize;
                pvVar9 = pstViewCfg->pstCfg[uVar6].stBinBuf.pVirAddr;
                MVar8 = MI_ERR_LDC_ILLEGAL_PARAM;
                DBG_ERR(243, "Invalid addr 0x%llx, size:%d \n", pstViewCfg->pstCfg[uVar6].stBinBuf.pVirAddr, pstViewCfg->pstCfg[uVar6].stBinBuf.u32BufSize);
                goto LAB_6000c9ee;
            }
            stViewBufInfo.u32Private = pmVar3[uVar6].stBinBuf.u32Private;
            stViewBufInfo.phyAddr = pmVar3[uVar6].stBinBuf.phyAddr;
            stViewBufInfo.pVirAddr = pvVar9;
            stViewBufInfo.u32BufSize = MVar10;
            MI_LDC_COMMON_FlushCache(pvVar9,MVar10);
            if ((pstViewCfg->pstCfg[uVar6].eType == MI_LDC_DBGBIN_LDCBIN) && (uVar5 < *(u8 *)((int)pvVar9 + 7)))
                uVar5 = (u32)*(u8 *)((int)pvVar9 + 7);
        }
        for (uVar6 = 0; uVar6 < pstViewCfg->u32CfgNum; uVar6 = uVar6 + 1)
        {
            stViewBufInfo.phyAddr = 0;
            pmVar3 = pstViewCfg->pstCfg;
            stViewBufInfo.pVirAddr = NULL;
            pvVar9 = pmVar3[uVar6].stBinBuf.pVirAddr;
            if ((pvVar9 == NULL) || (MVar10 = pmVar3[uVar6].stBinBuf.u32BufSize, MVar10 == 0))
            {
                MVar10 = pstViewCfg->pstCfg[uVar6].stBinBuf.u32BufSize;
                pvVar9 = pstViewCfg->pstCfg[uVar6].stBinBuf.pVirAddr;
                MVar8 = MI_ERR_LDC_ILLEGAL_PARAM;
                DBG_ERR(273, "Invalid addr 0x%llx, size:%d \n", pstViewCfg->pstCfg[uVar6].stBinBuf.pVirAddr, pstViewCfg->pstCfg[uVar6].stBinBuf.u32BufSize);
                goto LAB_6000c9ee;
            }
            stViewBufInfo.u32Private = pmVar3[uVar6].stBinBuf.u32Private;
            pmVar3[uVar6].stBinBuf.pVirAddr = NULL;
            pmVar4 = pstViewCfg->pstCfg;
            stViewBufInfo.phyAddr = pmVar3[uVar6].stBinBuf.phyAddr;
            pmVar4[uVar6].stBinBuf.phyAddr = 0;
            stViewBufInfo.pVirAddr = pvVar9;
            stViewBufInfo.u32BufSize = MVar10;
            MI_LDC_COMMON_FlushCache(pvVar9,MVar10);
            MVar2 = pstViewCfg->pstCfg[uVar6].eType;
            if (MVar2 != MI_LDC_DBGBIN_LDCBIN)
            {
                if (MVar2 == MI_LDC_DBGBIN_ST_CUSTOM)
                {
                    DBG_TRACE(337, "Set Custom private bin: id:%d vaddr:0x%llx sz:%d", pstViewCfg->pstCfg[uVar6].eType, (((u64)(u32)(stViewBufInfo.pVirAddr) << 32) | (u32)(pstViewRes->s32PrivateCnt)), stViewBufInfo.u32BufSize);
                    MVar8 = _MI_LDC_RES_UpdateInfo(pstChnInfo,pstViewRes->stPrivateRes + pstViewRes->s32PrivateCnt, &stViewBufInfo);
                    if (MVar8 == 0)
                    {
                        pstViewRes->s32PrivateCnt = pstViewRes->s32PrivateCnt + 1;
                        goto LAB_6000cd38;
                    }
                }
                else
                {
                    if (MVar2 == MI_LDC_DBGBIN_STITCHINFO)
                    {
                        MVar2 = pstViewCfg->pstCfg[uVar6].eType;
                        DBG_ERR(387, "not support STITCH bin\n");
                    }
                    else
                    {
                        MVar2 = pstViewCfg->pstCfg[uVar6].eType;
                        DBG_ERR(393, "Unknown BinCfg:%d \n", pstViewCfg->pstCfg[uVar6].eType);
                    }
                LAB_6000ccd4:
                    MVar8 = MI_ERR_LDC_FAIL;
                }
                goto LAB_6000c9ee;
            }
            v2 = (u32)*(u8 *)((int)pvVar9 + 0x20);
            if (0xb < v2)
                MI_SYS_Proc_BugOn(0x125);
            DBG_TRACE(294, "Set ViewBin: id:%d vaddr:%px sz:%d", v2, stViewBufInfo.pVirAddr, stViewBufInfo.u32BufSize);
            if (*(int *)((int)pvVar9 + 0x24) != 0)
            {
                MVar8 = MI_LDC_COMMON_MemAlloc(pstChnInfo,"ldc-loadtile",&stTileBufInfo, *(int *)((int)pvVar9 + 0x24) << 5,1,0);
                if (MVar8 != 0)
                {
                    MVar8 = MI_ERR_LDC_NULL_PTR;
                    DBG_ERR(306, "Failed to alloc mem \n");
                    goto LAB_6000c9ee;
                }
                MVar8 = MI_LDC_DRV_LDCParseTile(&stViewBufInfo,&stTileBufInfo,uVar5 + 1);
                if (MVar8 != 0)
                {
                    DBG_ERR(314, "Failed to parse tile\n");
                    goto LAB_6000ccd4;
                }
                MI_LDC_COMMON_FlushCache(stTileBufInfo.pVirAddr,stTileBufInfo.u32BufSize);
                DBG_TRACE(321, "Set TileBuf: id:%d vaddr:%px sz:%d", v2, stTileBufInfo.pVirAddr, stTileBufInfo.u32BufSize);
            }
            _MI_LDC_RES_UpdateInfo(pstChnInfo,&pstViewRes->stLdcViewInfo[v2].stLdcTileBufInfo,&stTileBufInfo);
            MVar8 = _MI_LDC_RES_UpdateInfo(pstChnInfo,&pstViewRes->stLdcViewInfo[v2].stLdcViewBinInfo,&stViewBufInfo);
            if (MVar8 != 0)
                goto LAB_6000c9ee;
            LAB_6000cd38:;
        }
        p0 = pstViewRes->stLdcViewInfo[0].as32Projection3x3Matrix;
        pstViewRes->s32ViewNum = 0;
        pMVar7 = pstViewRes->bHwPadding;
        for (uVar5 = 0; uVar5 < pstViewCfg->u32CfgNum; uVar5 = uVar5 + 1)
        {
            *pMVar7 = pstViewCfg->pstCfg[uVar5].bHwPadding;
            if (p0[-0xd] != 0 || (int)*(MI_PHY *)(p0 + -0xe) != 0)
            {
                pstViewRes->s32ViewNum = pstViewRes->s32ViewNum + 1;
                if (pstViewCfg->pstCfg[uVar5].as32Matrix[8] != 0)
                    CamOsMemcpy(p0,pstViewCfg->pstCfg[uVar5].as32Matrix,0x24);
            }
            p0 = p0 + 0x1c;
            pMVar7 = pMVar7 + 1;
        }
        MVar8 = 0;
        *ppstViewRes = pstViewRes;
        DBG_EXIT_OK(437, "Create ViewRes Successfully");
    }
    return MVar8;
}

MI_S32 MI_LDC_RES_AddViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_RES_ViewCfg_t *pstViewCfg, MI_BOOL bLimit)
{
    MI_S32 MVar2;
    MI_U32 MVar4;
    u32 uVar5;

    __typeof__(((struct MI_LDC_IMPL_ChnInfo_s *)0)->stViewRes) *p0_00;
    char *p4;
    MI_LDC_RES_ViewRes_t *pstNewViewRes;
    pstNewViewRes = NULL;
    DBG_ENTER(465, "");
    if (pstChnInfo == NULL)
        MI_SYS_Proc_BugOn(0x1d2);
    p0_00 = &pstChnInfo->stViewRes;
    CamOsTsemDown((void **)p0_00);
    if (bLimit == 0)
    {
    LAB_6000d09c:
        MVar2 = _MI_LDC_RES_CreateViewRes(pstChnInfo,pstViewCfg,&pstNewViewRes);
        if (MVar2 == 0)
        {
            uVar5 = *(u32 *)((int)&pstViewCfg->u64Pts + 4);
            *(int *)&pstNewViewRes->u64Pts = (int)pstViewCfg->u64Pts;
            *(u32 *)((int)&pstNewViewRes->u64Pts + 4) = uVar5;
            CAM_OS_LIST_ADD_TAIL(&pstNewViewRes->node,&pstChnInfo->stViewRes.stResHead);
            CamOsTsemUp((void **)p0_00);
            uVar5 = 0x1e9;
            p4 = "Set Bin Successfully";
            DBG_EXIT_OK(489, p4);
            return MVar2;
        }
        else
        {
            CamOsTsemUp((void **)p0_00);
            uVar5 = 0x1ee;
            p4 = "Set Bin fail";
            DBG_DEBUG(494, p4);
        }
    }
    else
    {
        _MI_LDC_RES_DeleteExcessViewRes(pstChnInfo);
        MVar4 = _MI_LDC_RES_GetViewResNum(pstChnInfo);
        if (MVar4 < 3)
        {
            goto LAB_6000d09c;
        }
        else
        {
            MVar2 = MI_ERR_LDC_BUSY;
            CamOsTsemUp((void **)p0_00);
            uVar5 = 0x1ee;
            p4 = "Set Bin fail";
            DBG_DEBUG(494, p4);
        }
    }
    return MVar2;
}

MI_S32 MI_LDC_RES_GetSuitableViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void **ppstViewRes, MI_U64 u64ExpectPts)
{
    MI_LDC_RES_ViewRes_t *pstViewRes = NULL;
    MI_LDC_RES_ViewRes_t *pstPos;
    MI_S32 i = 0;

    DBG_ENTER(503, "");
    MI_BUG_ON(504, pstChnInfo == NULL);
    CamOsTsemDown(&pstChnInfo->stViewRes.stResMutex);
    if (CAM_OS_LIST_EMPTY(&pstChnInfo->stViewRes.stResHead))
    {
        DBG_ERR(509, "No ViewRes\n");
        CamOsTsemUp(&pstChnInfo->stViewRes.stResMutex);
        return MI_ERR_LDC_FAIL;
    }
    if (u64ExpectPts != 0)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstChnInfo->stViewRes.stResHead, node)
        {
            if (pstPos->u64Pts == u64ExpectPts)
            {
                pstViewRes = pstPos;
                break;
            }
        }
        if (pstViewRes == NULL)
        {
            DBG_ERR(544, "cant find expect pts %llu view resouces, current list is: \n", u64ExpectPts);
            CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstChnInfo->stViewRes.stResHead, node)
            {
                DBG_WRN(547, "id:%3d,pts:%llu,refcnt:%3d,phy:0x%llx\n", i, pstPos->u64Pts, pstPos->u32Ref, pstPos->stLdcViewInfo[0].stLdcViewBinInfo.phyAddr);
                i++;
            }
        }
    }
    else
    {
        pstViewRes = CAM_OS_LIST_LAST_ENTRY(&pstChnInfo->stViewRes.stResHead, MI_LDC_RES_ViewRes_t, node);
        if (pstViewRes == NULL)
            DBG_ERR(554, "view resource list is empty, has no ldc bin find!\n");
    }
    if (pstViewRes != NULL)
        pstViewRes->u32Ref++;
    CamOsTsemUp(&pstChnInfo->stViewRes.stResMutex);
    *ppstViewRes = pstViewRes;
    DBG_EXIT_OK(560, "");
    return pstViewRes != NULL ? MI_SUCCESS : MI_ERR_LDC_FAIL;
}


MI_S32 MI_LDC_RES_CopySuitableViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void **ppstViewRes, MI_U64 u64ExpectPts)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_RES_ViewRes_t *pstSrcRes = NULL;
    MI_LDC_RES_ViewRes_t *pstViewRes = NULL;
    MI_U32 i;

    DBG_ENTER(571, "");
    MI_BUG_ON(572, pstChnInfo == NULL);
    CamOsTsemDown(&pstChnInfo->stViewRes.stResMutex);
    if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stViewRes.stResHead))
    {
        if (u64ExpectPts != 0)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstSrcRes, &pstChnInfo->stViewRes.stResHead, node)
            {
                DBG_DEBUG(587, "Pts:%lld expect:%lld ", pstSrcRes->u64Pts, u64ExpectPts);
                if (pstSrcRes->u64Pts == u64ExpectPts)
                    goto found;
            }
            goto not_found;
        }
        pstSrcRes = CAM_OS_LIST_LAST_ENTRY(&pstChnInfo->stViewRes.stResHead, MI_LDC_RES_ViewRes_t, node);
    found:
        if (pstSrcRes != NULL)
        {
            pstViewRes = CamOsMemAlloc(sizeof(MI_LDC_RES_ViewRes_t));
            if (pstViewRes == NULL)
            {
                DBG_ERR(608, "faild to CamOsMemAlloc pstDevInfo\n");
                goto out;
            }
            CamOsMemset(pstViewRes, 0, sizeof(MI_LDC_RES_ViewRes_t));
            pstViewRes->eType = pstSrcRes->eType;
            pstViewRes->s32ViewNum = pstSrcRes->s32ViewNum;
            pstViewRes->u64Pts = pstSrcRes->u64Pts;
            pstViewRes->s32PrivateCnt = pstSrcRes->s32PrivateCnt;
            for (i = 0; i < pstSrcRes->s32PrivateCnt; i++)
            {
                if (MI_LDC_COMMON_MemAlloc(pstChnInfo, "LdcDebugInfo", &pstViewRes->stPrivateRes[i], pstSrcRes->stPrivateRes[i].u32BufSize, 0, 0))
                {
                    DBG_ERR(623, "Failed to alloc mem \n");
                    s32Ret = MI_ERR_LDC_NULL_PTR;
                    goto out;
                }
                if (MI_LDC_COMMON_Memcpy(pstViewRes->stPrivateRes[i].pVirAddr, pstSrcRes->stPrivateRes[i].pVirAddr, pstSrcRes->stPrivateRes[i].u32BufSize, 0))
                {
                    DBG_ERR(631, "Failed to CamOsMemcpy\n");
                    s32Ret = MI_ERR_LDC_NULL_PTR;
                    goto out;
                }
            }
            for (i = 0; i < pstSrcRes->s32ViewNum; i++)
            {
                MI_LDC_RES_ViewInfo_t *pstDst = &pstViewRes->stLdcViewInfo[i];
                MI_LDC_RES_ViewInfo_t *pstSrc = &pstSrcRes->stLdcViewInfo[i];

                if (MI_LDC_COMMON_MemAlloc(pstChnInfo, "LdcDebugInfo", &pstDst->stLdcViewBinInfo, pstSrc->stLdcViewBinInfo.u32BufSize, 0, 0))
                {
                    DBG_ERR(643, "Failed to alloc mem \n");
                    s32Ret = MI_ERR_LDC_NULL_PTR;
                    goto out;
                }
                if (MI_LDC_COMMON_Memcpy(pstDst->stLdcViewBinInfo.pVirAddr, pstSrc->stLdcViewBinInfo.pVirAddr, pstSrc->stLdcViewBinInfo.u32BufSize, 0))
                {
                    DBG_ERR(651, "Failed to CamOsMemcpy\n");
                    s32Ret = MI_ERR_LDC_NULL_PTR;
                    goto out;
                }
                if (pstSrc->stLdcTileBufInfo.phyAddr != 0 && pstSrc->stLdcTileBufInfo.u32BufSize != 0)
                {
                    if (MI_LDC_COMMON_MemAlloc(pstChnInfo, "LdcDebugInfo", &pstDst->stLdcTileBufInfo, pstSrc->stLdcTileBufInfo.u32BufSize, 0, 0))
                    {
                        DBG_ERR(663, "Failed to alloc mem \n");
                        s32Ret = MI_ERR_LDC_NULL_PTR;
                        goto out;
                    }
                    if (MI_LDC_COMMON_Memcpy(pstDst->stLdcTileBufInfo.pVirAddr, pstSrc->stLdcTileBufInfo.pVirAddr, pstSrc->stLdcTileBufInfo.u32BufSize, 0))
                    {
                        DBG_ERR(671, "Failed to memcpy\n");
                        s32Ret = MI_ERR_LDC_NULL_PTR;
                        goto out;
                    }
                }
                pstDst->u32StitchGain = pstSrc->u32StitchGain;
                pstDst->u32StitchGainShift = pstSrc->u32StitchGainShift;
                CamOsMemcpy(pstDst->as32Projection3x3Matrix, pstSrc->as32Projection3x3Matrix, sizeof(pstDst->as32Projection3x3Matrix));
            }
            *ppstViewRes = pstViewRes;
            s32Ret = MI_SUCCESS;
            goto out;
        }
    not_found:
        DBG_ERR(690, "don't find ViewRes\n");
    }
out:
    CamOsTsemUp(&pstChnInfo->stViewRes.stResMutex);
    if (s32Ret != MI_SUCCESS && pstViewRes != NULL)
    {
        _MI_LDC_RES_InValidateViewRes(pstChnInfo, pstViewRes);
        CamOsMemRelease(pstViewRes);
    }
    DBG_EXIT_OK(704, "");
    return s32Ret;
}


MI_S32 MI_LDC_RES_PutViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void *pstViewRes)
{
    DBG_ENTER(710, "");
    if (pstChnInfo == NULL)
        MI_SYS_Proc_BugOn(0x2c7);
    CamOsTsemDown((void **)&pstChnInfo->stViewRes);
    *(int *)pstViewRes = *(int *)pstViewRes + -1;
    _MI_LDC_RES_InvalOldestViewRes(pstChnInfo,*(MI_U64 *)((int)pstViewRes + 8));
    CamOsTsemUp((void **)&pstChnInfo->stViewRes);
    DBG_EXIT_OK(718, "");
    return 0;
}

MI_S32 MI_LDC_RES_ReleaseViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void *pstViewRes)
{
    DBG_ENTER(723, "");
    if (pstChnInfo == NULL)
        MI_SYS_Proc_BugOn(0x2d4);
    if (pstViewRes == NULL)
    {
        DBG_WRN(733, "ViewRes is NULL, there may have been a memory leak\n");
    }
    else
    {
        _MI_LDC_RES_InValidateViewRes(pstChnInfo,pstViewRes);
        CamOsMemRelease(pstViewRes);
    }
    DBG_EXIT_OK(736, "");
    return 0;
}
