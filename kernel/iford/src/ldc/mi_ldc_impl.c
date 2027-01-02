#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_ldc_dis.h"
#include "mi_ldc_common.h"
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
#include "mi_ldc_res_mgn.h"
#include "mi_ldc_blending.h"
#include "hal/dis/hal_common/drv_dis.h"
#include "hal/multiband/hal_common/drv_multiband.h"
#include "mi_ldc_drv.h"
#include "mi_ldc_log.h"




MI_LDC_IMPL_ModRes_t g_stLdcModRes;


MI_LDC_IMPL_DbgRes_t g_stLdcDbgRes;

MI_S32 MI_LDC_IMPL_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask)
{
    DBG_ERR(123, "No Support This Function\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_IMPL_SetBatchCfg(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_MMaBuf_t *pstBinCfgBuf)
{
    MI_BOOL bVar1;
    MI_LDC_RES_ViewRes_t *pMVar2;
    MI_U32 MVar3;
    mi_ldc_BinBuf_t *pmVar4;
    MI_S32 MVar6;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    mi_ldc_BinCfg_t *pmVar7;
    void *pvVar8;
    MI_U8 devId_00;
    mi_ldc_ChnParam_t *pmVar9;
    MI_U32 u32BufSize;
    MI_LDC_CHN v3;
    MI_LDC_DbgBufType_e v2;
    u32 uVar10;
    MI_U16 local_78;
    MI_LDC_RES_ViewRes_t *pstTempViewRes;
    MI_LDC_RES_ViewCfg_t stViewCfg;
    MI_U8 au8MmaName[32];

    memset(&stViewCfg,0,0x18);
    au8MmaName[0] = 0;
    au8MmaName[1] = 0;
    au8MmaName[2] = 0;
    au8MmaName[3] = 0;
    memset(au8MmaName + 4,0,0x1c);
    pstTempViewRes = NULL;
    v2 = devId;
    v3 = chnId;
    DBG_ENTER(141, "dev%d chn%d", devId, chnId);
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        DBG_ERR(143, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    if ((pstBinCfgBuf == NULL) || (pstBinCfgBuf->pUsrVirAddr == NULL))
    {
        DBG_ERR(147, "invalid ChnParam\n");
        return MI_ERR_LDC_NULL_PTR;
    }
    local_78 = (MI_U16)chnId;
    devId_00 = (MI_U8)devId;
    MVar6 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,local_78,2);
    if (MVar6 != 0)
        return MI_ERR_LDC_DEV_NOT_CREATE;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId_00,local_78);
    if (pstChnInfo == NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,local_78,3);
        DBG_ERR(156, "dev:%d chn:%d has not been created:%d\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    if (pstChnInfo->pstInternalBinCfg == NULL)
    {
        pmVar7 = CamOsMemCalloc(1,0x3d0);
        pstChnInfo->pstInternalBinCfg = pmVar7;
        if (pmVar7 != NULL)
            goto LAB_600070bc;
        DBG_ERR(165, "failed to Alloc Memory\n");
    LAB_p1:
        pvVar8 = (void *)MI_ERR_LDC_NOMEM;
    }
    else
    {
    LAB_600070bc:
        MI_LDC_COMMON_Memcpy(pstChnInfo->pstInternalBinCfg,pstBinCfgBuf->pUsrVirAddr,0x3d0,0);
        pmVar7 = pstChnInfo->pstInternalBinCfg;
        stViewCfg.pstCfg = (mi_ldc_BinBuf_t *)(pmVar7 + 1);
        stViewCfg.u64Pts = pmVar7->u64Pts;
        stViewCfg.u32CfgNum = 0;
        bVar1 = 0;
        for (uVar10 = 0; pmVar4 = stViewCfg.pstCfg, uVar10 < pstChnInfo->pstInternalBinCfg->u32BufNum; uVar10 = uVar10 + 1)
        {
            if ((stViewCfg.pstCfg[uVar10].stBinBuf.pVirAddr == NULL) && (stViewCfg.pstCfg[uVar10].eType == MI_LDC_DBGBIN_BUTT))
            {
                if ((pstTempViewRes == NULL) && (pvVar8 = (void *)MI_LDC_RES_GetSuitableViewRes(pstChnInfo,(void **)&pstTempViewRes,0), pvVar8 != NULL))
                    goto LAB_600071ee;
                pMVar2 = pstTempViewRes;
                CamOsSnprintf((char *)au8MmaName,0x20,"Ldc%dChn%d-%dBin",devId,chnId,uVar10);
                MVar6 = MI_LDC_COMMON_MemAlloc(pstChnInfo,(char *)au8MmaName,&pmVar4[uVar10].stBinBuf, pMVar2->stLdcViewInfo[uVar10].stLdcViewBinInfo.u32BufSize,0,0);
                if (MVar6 != 0)
                {
                    DBG_ERR(201, "Failed to alloc mem \n");
                    goto LAB_p3;
                }
                MVar6 = MI_LDC_COMMON_Memcpy(pmVar4[uVar10].stBinBuf.pVirAddr, pMVar2->stLdcViewInfo[uVar10].stLdcViewBinInfo.pVirAddr, pMVar2->stLdcViewInfo[uVar10].stLdcViewBinInfo.u32BufSize,0);
                if (MVar6 != 0)
                {
                    DBG_ERR(208, "Failed to CamOsMemcpy\n");
                    goto LAB_p2;
                }
                CamOsMemcpy(stViewCfg.pstCfg[uVar10].as32Matrix, pstTempViewRes->stLdcViewInfo[uVar10].as32Projection3x3Matrix,0x24);
                stViewCfg.pstCfg[uVar10].eType = MI_LDC_DBGBIN_LDCBIN;
            }
            stViewCfg.u32CfgNum = stViewCfg.u32CfgNum + 1;
            if (stViewCfg.pstCfg[uVar10].eType == MI_LDC_DBGBIN_STITCHINFO)
                bVar1 = 1;
            v3 = stViewCfg.pstCfg[uVar10].stBinBuf.u32BufSize;
            v2 = stViewCfg.pstCfg[uVar10].eType;
            DBG_INFO(228, "bin type: %d, bin size: %d, bin addr: %px %llx", v2, v3, stViewCfg.pstCfg[uVar10].stBinBuf.pVirAddr, stViewCfg.pstCfg[uVar10].stBinBuf.phyAddr);
            if (stViewCfg.pstCfg[uVar10].as32Matrix[8] != 0)
            {
                v3 = stViewCfg.pstCfg[uVar10].as32Matrix[1];
                v2 = stViewCfg.pstCfg[uVar10].as32Matrix[0];
                DBG_INFO(236, "matrix data: 0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x", v2, v3, stViewCfg.pstCfg[uVar10].as32Matrix[2], stViewCfg.pstCfg[uVar10].as32Matrix[3], stViewCfg.pstCfg[uVar10].as32Matrix[4], stViewCfg.pstCfg[uVar10].as32Matrix[5], stViewCfg.pstCfg[uVar10].as32Matrix[6], stViewCfg.pstCfg[uVar10].as32Matrix[7], stViewCfg.pstCfg[uVar10].as32Matrix[8]);
            }
            if ((int)pstChnInfo->pstInternalBinCfg[uVar10 * 5 + 3].u64Pts == 0)
            {
                DBG_ERR(246, "invalid viraddr Memory\n");
                goto LAB_p1;
            }
        }
        if (((bVar1) || (pmVar9 = pstChnInfo->pstInternalChnParam, pmVar9->eWorkMode != MI_LDC_WORKMODE_STITCH)) || (pmVar9->bCustom != 0))
        {
        LAB_6000739c:
            if (pstTempViewRes != NULL)
            {
                MI_LDC_RES_PutViewRes(pstChnInfo,pstTempViewRes);
                pstTempViewRes = NULL;
            }
            DBG_DEBUG(298, "bin number:%d Pts:%lld, after fixup bin num:%d", pstChnInfo->pstInternalBinCfg->u32BufNum, pstChnInfo->pstInternalBinCfg->u64Pts, stViewCfg.u32CfgNum);
            pvVar8 = (void *)MI_LDC_RES_AddViewRes (pstChnInfo,&stViewCfg, 1 < (pstChnInfo->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS);
            if (pvVar8 == NULL)
                goto LAB_60007446;
            DBG_ERR(305, "Failed to Set Bin. Ret: 0x%px\n", pvVar8);
        }
        else if ((pstTempViewRes != NULL) || (pvVar8 = (void *)MI_LDC_RES_GetSuitableViewRes(pstChnInfo,(void **)&pstTempViewRes,0), pvVar8 == NULL))
        {
            pmVar4 = stViewCfg.pstCfg;
            MVar3 = stViewCfg.u32CfgNum;
            u32BufSize = pstTempViewRes->stPrivateRes[0].u32BufSize;
            if (u32BufSize == 0)
            {
                pvVar8 = (void *)MI_ERR_LDC_FAIL;
            }
            else
            {
                MVar6 = MI_LDC_COMMON_MemAlloc(pstChnInfo,"LdcStitchInfo", &stViewCfg.pstCfg[stViewCfg.u32CfgNum].stBinBuf,u32BufSize,0,0);
                if (MVar6 == 0)
                {
                    MVar6 = MI_LDC_COMMON_Memcpy(pmVar4[MVar3].stBinBuf.pVirAddr, pstTempViewRes->stPrivateRes[0].pVirAddr, pstTempViewRes->stPrivateRes[0].u32BufSize,0);
                    if (MVar6 == 0)
                    {
                        stViewCfg.pstCfg[stViewCfg.u32CfgNum].eType = MI_LDC_DBGBIN_STITCHINFO;
                        stViewCfg.u32CfgNum = stViewCfg.u32CfgNum + 1;
                        goto LAB_6000739c;
                    }
                    DBG_ERR(281, "Failed to CamOsMemcpy\n");
                LAB_p2: ;
                }
                else
                {
                    DBG_ERR(273, "Failed to alloc mem \n");
                LAB_p3: ;
                }
                pvVar8 = (void *)MI_ERR_LDC_NULL_PTR;
            }
        }
    }
LAB_600071ee:
    for (uVar10 = 0; uVar10 < stViewCfg.u32CfgNum; uVar10 = uVar10 + 1)
        MI_LDC_COMMON_MemFree(pstChnInfo,&stViewCfg.pstCfg[uVar10].stBinBuf,1);
    if (pstChnInfo->pstInternalBinCfg != NULL)
    {
        CamOsMemRelease(pstChnInfo->pstInternalBinCfg);
        pstChnInfo->pstInternalBinCfg = NULL;
    }
LAB_60007446:
    if (pstTempViewRes != NULL)
    {
        MI_LDC_RES_PutViewRes(pstChnInfo,pstTempViewRes);
        pstTempViewRes = NULL;
    }
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
    DBG_EXIT_OK(329, "");
    return (MI_S32)pvVar8;
}

static MI_S32 _MI_LDC_IMPL_UnSetBatchCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    if (pstChnInfo->pstInternalBinCfg != NULL)
    {
        CamOsMemRelease(pstChnInfo->pstInternalBinCfg);
        pstChnInfo->pstInternalBinCfg = NULL;
    }
    return 0;
}

static MI_S32 _MI_LDC_IMPL_StartChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_U16 chnId_00;
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pstLdcDevInfo;
    MI_U8 devId_00;
    MI_LDC_WorkMode_e MVar4;
    int local_3c;
    MI_SYS_FrameBufExtraConfig_t stLdcBufExtCfg;

    stLdcBufExtCfg.u16BufHAlignment = 0;
    stLdcBufExtCfg.u16BufVAlignment = 0;
    stLdcBufExtCfg.u16BufChromaAlignment = 0;
    stLdcBufExtCfg.u16BufCompressAlignment = 0;
    stLdcBufExtCfg.u16BufExtraSize = 0;
    stLdcBufExtCfg.bClearPadding = 0;
    *(u8 *)((char *)&stLdcBufExtCfg + 11) = 0;
    DBG_ENTER(354, "dev%d chn%d", devId, chnId);
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        DBG_ERR(356, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    *(u16 *)((char *)&local_3c + 0) = (MI_U16)chnId;
    chnId_00 = (MI_U16)local_3c;
    devId_00 = (MI_U8)devId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,(MI_U16)local_3c,0);
    if (MVar2 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId_00,(MI_U16)local_3c);
        if (pstChnInfo == NULL)
        {
            MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,(MI_U16)local_3c,1);
            DBG_ERR(368, "dev:%d chn:%d has not been created\n", devId, chnId);
            return MI_ERR_LDC_CHN_NOT_CREATE;
        }
        pstLdcDevInfo = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
        MVar4 = (pstChnInfo->pstInternalChnParam)->eWorkMode;
        if ((MVar4 == MI_LDC_WORKMODE_LUT) || (pstChnInfo->pstInternalBinCfg != NULL))
        {
        LAB_60006cbe:
            if (pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
            {
                if (MVar4 - MI_LDC_WORKMODE_DIS < 2)
                {
                    MVar2 = MI_LDC_DIS_Init(pstChnInfo,pstLdcDevInfo);
                    if (MVar2 != 0)
                        goto LAB_60006c90;
                    ((pstChnInfo->pstDisPool)->stDisalgoAttr).u8LogLevel = 0;
                }
                pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_START;
                MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
                if ((pstChnInfo->pstInternalChnParam)->eInputBindType == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    DBG_WRN(424, "channel %d, force increase max enq task \n", chnId);
                    g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks (pstLdcDevInfo->hDevSysHandle,1,(MI_U16)local_3c,3);
                }
                local_3c = 0;
                do
                {
                    g_mi_sys_internal_apis.mi_sys_EnableInputPort (pstLdcDevInfo->hDevSysHandle,chnId_00,(MI_U8)local_3c,0);
                    g_mi_sys_internal_apis.mi_sys_EnableOutputPort (pstLdcDevInfo->hDevSysHandle,chnId_00,(MI_U8)local_3c,0);
                    local_3c = local_3c + 1;
                } while (local_3c != 3);
                g_mi_sys_internal_apis.mi_sys_EnableChannel(pstLdcDevInfo->hDevSysHandle,chnId_00);
                stLdcBufExtCfg.bClearPadding = 0;
                stLdcBufExtCfg.u16BufChromaAlignment = 1;
                stLdcBufExtCfg.u16BufHAlignment = 0x10;
                stLdcBufExtCfg.u16BufVAlignment = 2;
                g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (pstLdcDevInfo->hDevSysHandle,chnId_00,0,0,&stLdcBufExtCfg);
                stLdcBufExtCfg.u16BufHAlignment = 0x10;
                stLdcBufExtCfg.u16BufVAlignment = 2;
                g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (pstLdcDevInfo->hDevSysHandle,chnId_00,1,0,&stLdcBufExtCfg);
                stLdcBufExtCfg.u16BufHAlignment = 0x10;
                stLdcBufExtCfg.u16BufVAlignment = 2;
                g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (pstLdcDevInfo->hDevSysHandle,chnId_00,2,0,&stLdcBufExtCfg);
                stLdcBufExtCfg.u16BufHAlignment = 0x10;
                stLdcBufExtCfg.u16BufVAlignment = 2;
                g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf (pstLdcDevInfo->hDevSysHandle,chnId_00,1,0,&stLdcBufExtCfg);
                stLdcBufExtCfg.u16BufHAlignment = 0x10;
                stLdcBufExtCfg.u16BufVAlignment = 2;
                g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf (pstLdcDevInfo->hDevSysHandle,chnId_00,2,0,&stLdcBufExtCfg);
                MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,0);
                if (MVar2 == 0)
                {
                    MI_LDC_PASS_DealWithOuputPortSideBandMsg(pstChnInfo,0);
                    MI_LDC_PASS_DealWithOuputPortSideBandMsg(pstChnInfo,1);
                    MI_LDC_PASS_DealWithOuputPortSideBandMsg(pstChnInfo,2);
                    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,1);
                    if (MVar2 == 0)
                    {
                        DBG_EXIT_OK(483, "");
                        return 0;
                    }
                }
                goto LAB_60006c08;
            }
            DBG_WRN(396, "channel %d, have start \n", chnId);
            MVar2 = 0;
        }
        else
        {
            if ((pstChnInfo->stSrcWin.u16Width == 0) || (pstChnInfo->stSrcWin.u16Height == 0))
            {
                DBG_ERR(379, "Invalid input Port Attr\n");
            }
            else
            {
                if ((pstChnInfo->stOutPortInfo[0].stPortMode.u16Width != 0) && (pstChnInfo->stOutPortInfo[0].stPortMode.u16Height != 0))
                    goto LAB_60006cbe;
                DBG_ERR(387, "Invalid Output Port Attr\n");
            }
            MVar2 = MI_ERR_LDC_ILLEGAL_PARAM;
        }
    LAB_60006c90:
        MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
    }
    else
    {
    LAB_60006c08:
        MVar2 = MI_ERR_LDC_DEV_NOT_CREATE;
    }
    return MVar2;
}

MI_S32 MI_LDC_IMPL_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 MVar1;

    MVar1 = _MI_LDC_IMPL_StartChannelWrap(devId,chnId);
    return MVar1;
}

MI_S32 MI_LDC_IMPL_AttachToChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstAttachChnPort)
{
    DBG_WRN(510, "no support this function\n\n");
    return 0;
}

static MI_S32 _MI_LDC_IMPL_StopChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_BOOL bVar1;
    MI_S32 MVar3;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pPrivate;
    int iVar4;
    MI_U8 MVar5;
    MI_U16 chnId_00;
    MI_LDC_IMPL_TimeTrace_t stWaitTime;

    memset(&stWaitTime,0,0x30);
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        DBG_ERR(527, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    chnId_00 = (MI_U16)chnId;
    MVar5 = (MI_U8)devId;
    MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,MVar5,chnId_00,0);
    if (MVar3 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(MVar5,chnId_00);
        if (pstChnInfo != NULL)
        {
            pPrivate = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
            DBG_ENTER(544, "dev%d chn%d", devId, chnId);
            if (pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START)
            {
                pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_STOP;
                if ((pstChnInfo->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS < 2)
                {
                    MI_LDC_DIS_SetTSMRes(pstChnInfo,0);
                    MI_LDC_DIS_WaitTaskDone(pstChnInfo,devId);
                    if (pstChnInfo->pstInternalChnParam[1].eInputBindType - E_MI_SYS_BIND_TYPE_FRAME_BASE < 2)
                    {
                        bVar1 = 1;
                    }
                    else
                        bVar1 = 0;
                }
                else
                    bVar1 = 0;
                MI_LDC_COMMON_TraceTime(&stWaitTime,0);
                do
                {
                    iVar4 = CamOsAtomicRead(&pstChnInfo->stAtomTask);
                    if (iVar4 == 0)
                    {
                        DBG_DEBUG(596, "[%s] ATOMtask %d,waitTime:%lldus", "LDC", CamOsAtomicRead(&pstChnInfo->stAtomTask), MI_LDC_COMMON_TimeDiff(&stWaitTime));
                        MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
                        g_mi_sys_internal_apis.mi_sys_DisableChannel(pPrivate->hDevSysHandle,chnId_00);
                        iVar4 = 0;
                        do
                        {
                            MVar5 = (MI_U8)iVar4;
                            g_mi_sys_internal_apis.mi_sys_DisableOutputPort (pPrivate->hDevSysHandle,chnId_00,MVar5,0,0);
                            iVar4 = iVar4 + 1;
                            g_mi_sys_internal_apis.mi_sys_DisableInputPort (pPrivate->hDevSysHandle,chnId_00,MVar5,0,0);
                        } while (iVar4 != 3);
                        if (bVar1)
                        {
                            g_mi_sys_internal_apis.mi_sys_DisableInputPort (pPrivate->hDevSysHandle,chnId_00,0,1,0);
                            g_mi_sys_internal_apis.mi_sys_DisableInputPort (pPrivate->hDevSysHandle,chnId_00,0,2,0);
                        }
                        DBG_EXIT_OK(617, "");
                        return 0;
                    }
                    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
                    CamOsUsSleep(10000);
                    MVar3 = MI_LDC_COMMON_ChannelLockOperate(pPrivate,MVar5,chnId_00,0);
                } while (MVar3 == 0);
                goto LAB_60006918;
            }
            DBG_WRN(548, "channel %d, not start \n", chnId);
            chnId_00 = 0;
            MVar5 = 0;
        }
        MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,MVar5,chnId_00,1);
        MVar3 = 0;
    }
    else
    {
    LAB_60006918:
        MVar3 = MI_ERR_LDC_DEV_NOT_CREATE;
    }
    return MVar3;
}

MI_S32 MI_LDC_IMPL_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 MVar1;

    MVar1 = _MI_LDC_IMPL_StopChannelWrap(devId,chnId);
    return MVar1;
}

MI_S32 MI_LDC_IMPL_DetachFromChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstAttachChnPort)
{
    DBG_WRN(643, "no support this function\n\n");
    return 0;
}

MI_S32 MI_LDC_IMPL_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr)
{
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    u32 uVar2;
    MI_U8 devId_00;
    MI_SYS_PixelFormat_e MVar3;
    MI_U16 chnId_00;
    MI_S32 MVar4;

    DBG_ENTER(655, "dev%d chn%d", devId, chnId);
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        MVar4 = MI_ERR_LDC_MOD_NOT_INIT;
        DBG_ERR(657, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
    }
    else
    {
        devId_00 = (MI_U8)devId;
        chnId_00 = (MI_U16)chnId;
        MVar4 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
        if (MVar4 == 0)
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
            if (pPrivate == NULL)
            {
                MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
                MVar4 = MI_ERR_LDC_CHN_NOT_CREATE;
                DBG_ERR(664, "dev %d chn %d not created\n", devId, chnId);
            }
            else
            {
                if ((pPrivate->pstInternalChnParam)->eWorkMode != MI_LDC_WORKMODE_LUT)
                {
                    uVar2 = *(u32 *)&pPrivate->stOutPortInfo[0].stPortMode;
                    MVar3 = pPrivate->stOutPortInfo[0].stPortMode.ePixelFmt;
                    pstGetOutputAttr->u16Width = (short)uVar2;
                    pstGetOutputAttr->u16Height = (short)((u32)uVar2 >> 0x10);
                    pstGetOutputAttr->ePixelFmt = MVar3;
                    DBG_EXIT_OK(675, "chn %d, portattr(%d,%d,%d) ", chnId, (u32)pstGetOutputAttr->u16Width, (u32)pstGetOutputAttr->u16Height, pstGetOutputAttr->ePixelFmt);
                }
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
                MVar4 = 0;
            }
        }
        else
            MVar4 = MI_ERR_LDC_DEV_NOT_CREATE;
    }
    return MVar4;
}

MI_S32 MI_LDC_IMPL_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    DRV_LDC_WDMA_FMT_e DVar3;
    MI_LDC_IMPL_ChnInfo_t *pMVar4;
    MI_BOOL *pMVar5;
    MI_U8 local_30;
    MI_U16 local_2c;

    DBG_ENTER(692, "dev%d chn%d, portattr(%d, %d, %d) ", devId, chnId, (u32)pstSetOutputAttr->u16Width, (u32)pstSetOutputAttr->u16Height, pstSetOutputAttr->ePixelFmt);
    local_30 = (MI_U8)devId;
    local_2c = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,local_30,local_2c,0);
    if (MVar2 != 0)
        return MI_ERR_LDC_DEV_NOT_CREATE;
    pPrivate = MI_LDC_COMMON_GetLdcChnInfo(local_30,local_2c);
    if (pPrivate == NULL)
    {
        DBG_ERR(701, "dev %d chn %d not created\n", devId, chnId);
        MI_LDC_COMMON_ChannelLockOperate(NULL,local_30,local_2c,1);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    if ((pPrivate->pstInternalChnParam)->eWorkMode == MI_LDC_WORKMODE_LUT)
    {
        DBG_EXIT_OK(708, "");
    }
    else
    {
        DVar3 = _MI_LDC_COMMON_ConvertSysFmt2WdmaFmt(pstSetOutputAttr->ePixelFmt);
        if (((DVar3 == E_DRV_LDC_WDMA_FMT_NUM) || (pstSetOutputAttr->u16Width == 0)) || (pstSetOutputAttr->u16Height == 0))
        {
            MVar2 = MI_ERR_LDC_ILLEGAL_PARAM;
            DBG_ERR(715, "invalid para, w:%d, h:%d, fmt:%d\n", (u32)pstSetOutputAttr->u16Width, (u32)pstSetOutputAttr->u16Height, pstSetOutputAttr->ePixelFmt);
            goto LAB_600077e2;
        }
        DBG_DEBUG(722, "set output w:%d h:%d fmt:%d", (u32)pstSetOutputAttr->u16Width, (u32)pstSetOutputAttr->u16Height, pstSetOutputAttr->ePixelFmt);
        pPrivate->stOutPortInfo[0].u32PlaneNum = 1;
        pMVar4 = pPrivate;
        do
        {
            pMVar5 = &pMVar4->bAttached;
            pMVar4->stOutPortInfo[0].stPortMode.u16Width = pstSetOutputAttr->u16Width;
            pMVar4->stOutPortInfo[0].stPortMode.u16Height = pstSetOutputAttr->u16Height;
            pMVar4->stOutPortInfo[0].stPortMode.ePixelFmt = pstSetOutputAttr->ePixelFmt;
            pMVar4 = (MI_LDC_IMPL_ChnInfo_t *)pMVar5;
        } while ((MI_PHY *)pMVar5 != pPrivate->stSrcWin.phyAddr + 1);
        DBG_EXIT_OK(734, "");
    }
    MVar2 = 0;
LAB_600077e2:
    MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,1);
    return MVar2;
}

MI_S32 MI_LDC_IMPL_GetInputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_InputPortAttr_t *pstGetInputAttr)
{
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_U8 devId_00;
    MI_U16 chnId_00;
    MI_S32 MVar2;

    DBG_ENTER(746, "dev%d chn%d", devId, chnId);
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        MVar2 = MI_ERR_LDC_MOD_NOT_INIT;
        DBG_ERR(748, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
    }
    else
    {
        devId_00 = (MI_U8)devId;
        chnId_00 = (MI_U16)chnId;
        MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
        if (MVar2 == 0)
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
            if (pPrivate == NULL)
            {
                MVar2 = MI_ERR_LDC_CHN_NOT_CREATE;
                MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
                DBG_ERR(755, "dev %d chn %d not created\n", devId, chnId);
            }
            else
            {
                if ((pPrivate->pstInternalChnParam)->eWorkMode != MI_LDC_WORKMODE_LUT)
                {
                    pstGetInputAttr->u16Width = pPrivate->stSrcWin.u16Width;
                    pstGetInputAttr->u16Height = pPrivate->stSrcWin.u16Height;
                }
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
                MVar2 = 0;
            }
        }
        else
            MVar2 = MI_ERR_LDC_DEV_NOT_CREATE;
    }
    return MVar2;
}

MI_S32 MI_LDC_IMPL_SetInputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_InputPortAttr_t *pstSetInputAttr)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_U16 chnId_00;
    MI_U8 local_30;

    DBG_ENTER(778, "dev%d chn%d, portattr(%d, %d) ", devId, chnId, (u32)pstSetInputAttr->u16Width, (u32)pstSetInputAttr->u16Height);
    local_30 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,local_30,chnId_00,0);
    if (MVar2 != 0)
        return MI_ERR_LDC_DEV_NOT_CREATE;
    pPrivate = MI_LDC_COMMON_GetLdcChnInfo(local_30,chnId_00);
    if (pPrivate == NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,local_30,chnId_00,1);
        DBG_ERR(787, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    if ((pPrivate->pstInternalChnParam)->eWorkMode == MI_LDC_WORKMODE_LUT)
    {
        DBG_EXIT_OK(793, "");
    }
    else
    {
        if ((pstSetInputAttr->u16Width == 0) || (pstSetInputAttr->u16Height == 0))
        {
            MVar2 = MI_ERR_LDC_ILLEGAL_PARAM;
            DBG_ERR(799, "invalid para, w:%d, h:%d\n", (u32)pstSetInputAttr->u16Width, (u32)pstSetInputAttr->u16Height);
            goto LAB_60007ad4;
        }
        DBG_DEBUG(805, "chn[%u] set Input w:%d h:%d", (u32)pPrivate->u16ChnId, (u32)pstSetInputAttr->u16Width, (u32)pstSetInputAttr->u16Height);
        pPrivate->stSrcWin.u16Width = pstSetInputAttr->u16Width;
        pPrivate->stSrcWin.u16Height = pstSetInputAttr->u16Height;
        DBG_EXIT_OK(812, "");
    }
    MVar2 = 0;
LAB_60007ad4:
    MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,1);
    return MVar2;
}

MI_S32 MI_LDC_IMPL_UnbindAllInputport(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_U8 devId_00;
    MI_U16 chnId_00;
    mi_ldc_ChnParam_t *pmVar3;
    u32 uVar4;
    u32 uVar5;
    MI_SYS_ChnPort_t stInputPort;

    memset(&stInputPort,0,0x10);
    DBG_ENTER(828, "dev%d chn%d", devId, chnId);
    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
    if (MVar2 == 0)
    {
        pPrivate = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
        if (pPrivate == NULL)
        {
            MVar2 = MI_ERR_LDC_CHN_NOT_CREATE;
            MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
            DBG_KMSG(835, "dev %d chn %d not created", devId, chnId);
        }
        else
        {
            pmVar3 = pPrivate->pstInternalChnParam;
            if (pmVar3->eWorkMode - MI_LDC_WORKMODE_DIS < 2)
            {
                if (pmVar3[1].eInputBindType - E_MI_SYS_BIND_TYPE_FRAME_BASE < 2)
                {
                    uVar5 = 3;
                }
                else
                    uVar5 = 1;
            }
            else
                uVar5 = 1;
            uVar4 = 0;
            MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
            stInputPort.eModId = E_MI_MODULE_ID_LDC;
            stInputPort.u32DevId = devId;
            stInputPort.u32ChnId = chnId;
            do
            {
                stInputPort.u32PortId = uVar4;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL,&stInputPort);
                if (uVar4 == 2)
                    break;
                uVar4 = uVar4 + 1;
            } while ((uVar4 & 0xff) < uVar5);
            DBG_EXIT_OK(859, "dev%d chn%d", devId, chnId);
            MVar2 = 0;
        }
    }
    else
        MVar2 = MI_ERR_LDC_DEV_NOT_CREATE;
    return MVar2;
}

static MI_S32 _MI_LDC_IMPL_UnRegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    MI_S32 MVar1;

    MVar1 = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
    return MVar1;
}

static MI_S32 _MI_LDC_IMPL_RegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U8 u8DevId)
{
    void * (*p_Var1)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    mi_sys_ModuleDevInfo_t *p0;
    MI_S32 MVar2;
    CamProcEntry_t *pCVar3;
    MI_SYS_DRV_HANDLE pvVar4;

    p0 = CamOsMemCalloc(1,0x3a8);
    if (p0 == NULL)
    {
        DBG_ERR(876, "failed to calloc modinfo\n");
        MVar2 = MI_ERR_LDC_NOMEM;
    }
    else
    {
        p0->eModuleId = E_MI_MODULE_ID_LDC;
        p0->u8DevInputPortNum = 3;
        p0->u8DevPassNum = 3;
        p0->u8DevOutputPortNum = 1;
        p0->u8DevId = u8DevId;
        p0->u16DevChnNum = 0x10;
        p0->u8ThreadPriority = (MI_U8)g_stModParam.threadPriority;
        CamOsMemcpy(p0->astDevPassOps,g_astDevPassOps,0x2a0);
        p0->astModuleDevOps.onGetInterBindInputPortPassId = MI_LDC_PASS_ModuleonGetInterBindInputPortPassId;
        p0->astModuleDevOps.onGetInterBindOutputPortPassId = MI_LDC_PASS_ModuleonGetInterBindOutputPortPassId;
        p_Var1 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
        pCVar3 = MI_DEVICE_GetSelfDir_ldc();
        pvVar4 = (*p_Var1)(p0,(void *)(MI_U32)u8DevId,&g_stLdcDbgRes,pCVar3);
        pstDevInfo->hDevSysHandle = pvVar4;
        if (pvVar4 == (MI_SYS_DRV_HANDLE)0x0)
        {
            CamOsMemRelease(p0);
            MVar2 = MI_ERR_LDC_FAIL;
        }
        else
        {
            CamOsMemRelease(p0);
            MVar2 = 0;
        }
    }
    return MVar2;
}

static MI_S32 _MI_LDC_IMPL_UnRegisterDrvlDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    MI_S32 MVar1;

    if (pstDevInfo->bEnbaleIrq != 0)
    {
        pstDevInfo->bEnbaleIrq = 0;
        CamOsIrqFree(pstDevInfo->u32LdcIrqNum,pstDevInfo);
        CamOsConditionDeinit(&pstDevInfo->stCompletion);
        MVar1 = DRV_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
        return MVar1;
    }
    return 0;
}

static MI_S32 _MI_LDC_IMPL_RegisterDrvDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U8 u8DevId)
{
    MI_S32 MVar1;
    u32 uVar4;
    DRV_LDC_PARAM_INIT_T stLdcParam;

    stLdcParam.u32Val = 0;
    stLdcParam.pVal = NULL;
    MVar1 = DRV_LDC_CreateDevice(u8DevId,g_stModParam.ldc_clock,&pstDevInfo->hLdcHandle);
    if (MVar1 != 0)
    {
        DBG_ERR(934, "Create drv_ldc dev %d failed\n", (u32)u8DevId);
        return MI_ERR_LDC_FAIL;
    }
    MVar1 = DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle,1,&stLdcParam);
    if (MVar1 == 0)
    {
        DBG_KMSG(945, "drv Need CmdqBuf %d", stLdcParam.u32Val);
        MVar1 = DRV_LDC_GetDevConfig(pstDevInfo->hLdcHandle,0,&stLdcParam);
        if (MVar1 == 0)
        {
            pstDevInfo->u32LdcIrqNum = stLdcParam.u32Val;
            DBG_KMSG(956, "Requeset irq %d", pstDevInfo->u32LdcIrqNum);
            uVar4 = CamOsIrqRequest(pstDevInfo->u32LdcIrqNum,MI_LDC_DRV_LdcIsr,"_LdcIsr",pstDevInfo);
            if (uVar4 == 0)
            {
                CamOsConditionInit(&pstDevInfo->stCompletion);
                pstDevInfo->bEnbaleIrq = 1;
                return 0;
            }
            DBG_ERR(960, "Request irq %d failed\n", pstDevInfo->u32LdcIrqNum);
            goto LAB_600066a0;
        }
        DBG_ERR(950, "DRV_LDC_GetDevConfig Get IrqNum Fail\n");
    }
    else
        DBG_ERR(941, "DRV_LDC_GetDevConfig Get CmdqLen Fail\n");
LAB_600066a0:
    DRV_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
    return MI_ERR_LDC_FAIL;
}

MI_S32 MI_LDC_IMPL_CreateDevice(MI_LDC_DEV devId)
{
    MI_U8 u8DevId;
    MI_S32 MVar4;
    int i;
    CamOsTsem_t *p0_00;
    MI_LDC_IMPL_DevInfo_t *pMVar2;

    DBG_ENTER(986, "devid %d ", devId);
    if (devId >= sizeof(g_stLdcModRes.stDevLock) / sizeof(g_stLdcModRes.stDevLock[0]))
    {
        DBG_ERR(986, "invalid dev:%d\n", devId);
        return MI_ERR_LDC_INVALID_DEVID;
    }
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        MVar4 = MI_ERR_LDC_MOD_NOT_INIT;
        DBG_ERR(988, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
    }
    else
    {
        p0_00 = g_stLdcModRes.stDevLock + devId;
        CamOsTsemDown(p0_00);
        u8DevId = (MI_U8)devId;
        pMVar2 = MI_LDC_COMMON_GetLdcDevInfo(u8DevId,NULL);
        if (pMVar2 == NULL)
        {
            pMVar2 = CamOsMemAlloc(0xe0);
            if (pMVar2 == NULL)
            {
                MVar4 = MI_ERR_LDC_FAIL;
                DBG_ERR(1002, "faild to CamOsMemAlloc pstDevInfo\n");
            }
            else
            {
                CamOsMemset(pMVar2,0,0xe0);
                pMVar2->hDevSysHandle = (MI_SYS_DRV_HANDLE)0x0;
                pMVar2->u8DevId = u8DevId;
                pMVar2->u32MagicNumber = 0x56577724;
                CAM_OS_INIT_LIST_HEAD(&pMVar2->listChnHead);
                for (i = 0; i < 16; i++)
                    CamOsRwsemInit(&pMVar2->stChnLock[i].stChnRwLock);
                pMVar2->u8InitCnt = 1;
                CAM_OS_LIST_ADD_TAIL(&pMVar2->node,&g_stLdcModRes.listDevHead);
                MVar4 = _MI_LDC_IMPL_RegisterSysDev(pMVar2,u8DevId);
                if (MVar4 == 0)
                {
                    MVar4 = _MI_LDC_IMPL_RegisterDrvDev(pMVar2,u8DevId);
                    if (MVar4 == 0)
                    {
                        if (g_stLdcModRes.u8InitCnt != 0)
                            CamOsTsemUp(p0_00);
                        DBG_INFO(1039, "success to register dev:%px, id:%d.", pMVar2, (u32)pMVar2->u8DevId);
                        return 0;
                    }
                    DBG_ERR(1033, "Fail to register drv dev.\n");
                }
                else
                    DBG_ERR(1024, "Fail to register sys dev.\n");
                if (pMVar2->hDevSysHandle != (MI_SYS_DRV_HANDLE)0x0)
                    _MI_LDC_IMPL_UnRegisterSysDev(pMVar2);
                CAM_OS_LIST_DEL(&pMVar2->node);
                CamOsMemRelease(pMVar2);
            }
        }
        else
        {
            pMVar2->u8InitCnt = pMVar2->u8InitCnt + 1;
            MVar4 = 0;
            DBG_WRN(995, "Dev:%d has been created %d\n", devId, (u32)pMVar2->u8InitCnt);
        }
        if (g_stLdcModRes.u8InitCnt != 0)
            CamOsTsemUp(p0_00);
    }
    return MVar4;
}

MI_S32 MI_LDC_IMPL_DestroyDevice(MI_LDC_DEV devId)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MI_S32 MVar2;
    MI_S32 MVar3;
    CamOsTsem_t *p0;
    int i;

    DBG_ENTER(1064, "devid %d ", devId);
    if (devId >= sizeof(g_stLdcModRes.stDevLock) / sizeof(g_stLdcModRes.stDevLock[0]))
    {
        DBG_ERR(1064, "invalid dev:%d\n", devId);
        return MI_ERR_LDC_INVALID_DEVID;
    }
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        MVar3 = MI_ERR_LDC_MOD_NOT_INIT;
        DBG_ERR(1066, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
    }
    else
    {
        p0 = g_stLdcModRes.stDevLock + devId;
        CamOsTsemDown(p0);
        pstDevInfo = MI_LDC_COMMON_GetLdcDevInfo((MI_U8)devId,NULL);
        if (pstDevInfo == NULL)
        {
            if (g_stLdcModRes.u8InitCnt == 0)
                return 0;
            CamOsTsemUp(p0);
        }
        else
        {
            if (pstDevInfo->u8InitCnt < 2)
            {
                MVar3 = MI_LDC_COMMON_GetLdcChnCnt((MI_U8)devId);
                if (0 < (short)MVar3)
                {
                    DBG_ERR(1088, "ldc dev%d has %d chn running!\n", devId, (int)(short)MVar3);
                    if (g_stLdcModRes.u8InitCnt != 0)
                        CamOsTsemUp(p0);
                    return MI_ERR_LDC_FAIL;
                }
                CAM_OS_LIST_DEL(&pstDevInfo->node);
                pstDevInfo->u8InitCnt = 0;
                if (g_stLdcModRes.u8InitCnt != 0)
                    CamOsTsemUp(p0);
                MVar2 = _MI_LDC_IMPL_UnRegisterDrvlDev(pstDevInfo);
                MVar3 = 0;
                if (MVar2 != 0)
                {
                    MVar3 = MI_ERR_LDC_FAIL;
                    DBG_ERR(1099, "mi UnRegister drv dev %d failed\n", devId);
                }
                MVar2 = _MI_LDC_IMPL_UnRegisterSysDev(pstDevInfo);
                if (MVar2 != 0)
                {
                    MVar3 = MI_ERR_LDC_FAIL;
                    DBG_ERR(1105, "mi UnRegister Sys dev %d failed\n", devId);
                }
                for (i = 0; i < 16; i++)
                    CamOsRwsemDeinit(&pstDevInfo->stChnLock[i].stChnRwLock);
                CamOsMemRelease(pstDevInfo);
                DBG_EXIT_OK(1114, "devid %d ", devId);
                return MVar3;
            }
            pstDevInfo->u8InitCnt = pstDevInfo->u8InitCnt - 1;
            if (g_stLdcModRes.u8InitCnt != 0)
                CamOsTsemUp(p0);
            DBG_WRN(1081, "another one occupy the dev, InitCnt:%d\n", (u32)pstDevInfo->u8InitCnt);
        }
        MVar3 = 0;
    }
    return MVar3;
}

static MI_BOOL _MI_LDC_IMPL_CheckCapatity(MI_LDC_DEV devId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    MI_LDC_IMPL_ChnInfo_t *pMVar2;
    int iVar3;
    MI_BOOL bVar4;

    if (((pstChnAttr->eWorkMode < (MI_LDC_WORKMODE_PMF|MI_LDC_WORKMODE_LDC)) && ((1 << (pstChnAttr->eWorkMode & (MI_LDC_WORKMODE_LDC_HORIZONTAL|MI_LDC_WORKMODE_DPU|MI_LDC_WORKMODE_NIR| MI_LDC_WORKMODE_STITCH|MI_LDC_WORKMODE_PMF|MI_LDC_WORKMODE_BUTT|MI_LDC_WORKMODE_LDC)) & 0x112U) != 0)) && ((pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE || (pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC))))
    {
        pMVar1 = MI_LDC_COMMON_GetLdcDevInfo((MI_U8)devId,NULL);
        if (pMVar1 != NULL)
        {
            iVar3 = 0;
            do
            {
                pMVar2 = MI_LDC_COMMON_GetLdcChnInfo(pMVar1->u8DevId,(MI_U16)iVar3);
                if (pMVar2 != NULL)
                {
                    if ((pMVar2->pstInternalChnParam)->eInputBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE)
                        return 0;
                    if (pstChnAttr->eInputBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE)
                        return 0;
                }
                iVar3 = iVar3 + 1;
            } while (iVar3 != 0x10);
            if (pstChnAttr->eWorkMode == MI_LDC_WORKMODE_LDC)
            {
                if (pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
                    return 1;
                bVar4 = pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
            }
            else
            {
                if (pstChnAttr->eWorkMode == MI_LDC_WORKMODE_STITCH)
                    return 0;
                bVar4 = pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE;
            }
            if (!bVar4)
                return 0;
            return 1;
        }
        DBG_ERR(1200, "get dev[%d] failed\n", devId);
    }
    return 0;
}

MI_S32 MI_LDC_IMPL_QueryChannelShareData(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_ShareMem_t *pstShareMem)
{
    MI_PHY MVar1;
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pMVar3;
    MI_U8 devId_00;
    u32 uVar4;
    MI_U32 MVar5;
    MI_U16 chnId_00;
    void *pvVar6;
    u32 uVar7;

    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
    if (MVar2 == 0)
    {
        pMVar3 = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
        if (pMVar3 == NULL)
        {
            MVar2 = MI_ERR_LDC_CHN_NOT_CREATE;
            DBG_INFO(1269, "dev %d chn %d not created", devId, chnId);
        }
        else
        {
            uVar4 = *(u32 *)((u8 *)&pMVar3->stBufChnParam + 0x4);
            MVar1 = pMVar3->stBufChnParam.phyAddr;
            uVar7 = *(u32 *)((int)&pMVar3->stBufChnParam.phyAddr + 4);
            pstShareMem->stBufChnParam.pVirAddr = pMVar3->stBufChnParam.pVirAddr;
            *(u32 *)((u8 *)&(pstShareMem->stBufChnParam) + 0x4) = uVar4;
            *(int *)&pstShareMem->stBufChnParam.phyAddr = (int)MVar1;
            *(u32 *)((int)&pstShareMem->stBufChnParam.phyAddr + 4) = uVar7;
            MVar5 = pMVar3->stBufChnParam.u32Private;
            pvVar6 = pMVar3->stBufChnParam.pUsrVirAddr;
            uVar4 = *(u32 *)((u8 *)&pMVar3->stBufChnParam + 0x1c);
            pstShareMem->stBufChnParam.u32BufSize = pMVar3->stBufChnParam.u32BufSize;
            pstShareMem->stBufChnParam.u32Private = MVar5;
            pstShareMem->stBufChnParam.pUsrVirAddr = pvVar6;
            *(u32 *)((u8 *)&(pstShareMem->stBufChnParam) + 0x1c) = uVar4;
            uVar4 = *(u32 *)((u8 *)&pMVar3->stBufDisPool + 0x4);
            MVar1 = pMVar3->stBufDisPool.phyAddr;
            uVar7 = *(u32 *)((int)&pMVar3->stBufDisPool.phyAddr + 4);
            pstShareMem->stBufDisPool.pVirAddr = pMVar3->stBufDisPool.pVirAddr;
            *(u32 *)((u8 *)&(pstShareMem->stBufDisPool) + 0x4) = uVar4;
            *(int *)&pstShareMem->stBufDisPool.phyAddr = (int)MVar1;
            *(u32 *)((int)&pstShareMem->stBufDisPool.phyAddr + 4) = uVar7;
            MVar5 = pMVar3->stBufDisPool.u32Private;
            pvVar6 = pMVar3->stBufDisPool.pUsrVirAddr;
            uVar4 = *(u32 *)((u8 *)&pMVar3->stBufDisPool + 0x1c);
            pstShareMem->stBufDisPool.u32BufSize = pMVar3->stBufDisPool.u32BufSize;
            pstShareMem->stBufDisPool.u32Private = MVar5;
            pstShareMem->stBufDisPool.pUsrVirAddr = pvVar6;
            *(u32 *)((u8 *)&(pstShareMem->stBufDisPool) + 0x1c) = uVar4;
            MVar2 = 0;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
    }
    else
        MVar2 = MI_ERR_LDC_DEV_NOT_CREATE;
    return MVar2;
}

MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr, mi_ldc_ShareMem_t *pstShareMem)
{
    MI_PHY MVar1;
    MI_BOOL MVar2;
    MI_S32 MVar4;
    MI_LDC_IMPL_ChnInfo_t *pMVar5;
    MI_LDC_IMPL_DevInfo_t *pMVar6;
    MI_U8 devId_00;
    u32 uVar7;
    MI_U32 MVar8;
    void *pvVar9;
    u32 uVar10;
    mi_ldc_MMaBuf_t *pmVar11;
    MI_U16 local_4c;
    MI_S8 as8Name[20];

    as8Name[0] = 0;
    as8Name[1] = 0;
    as8Name[2] = 0;
    as8Name[3] = 0;
    memset(as8Name + 4,0,0x10);
    DBG_ENTER(1290, "dev%d chn%d", devId, chnId);
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        DBG_ERR(1292, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    local_4c = (MI_U16)chnId;
    devId_00 = (MI_U8)devId;
    MVar4 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,local_4c,0);
    if (MVar4 != 0)
        return MI_ERR_LDC_DEV_NOT_CREATE;
    pMVar5 = MI_LDC_COMMON_GetLdcChnInfo(devId_00,local_4c);
    if (pMVar5 != NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,local_4c,1);
        DBG_WRN(1299, "dev %d chn %d has been created\n", devId, chnId);
        return MI_ERR_LDC_CHN_CREATED;
    }
    MVar2 = _MI_LDC_IMPL_CheckCapatity(devId,pstChnAttr);
    if (MVar2 == 0)
    {
        DBG_WRN(1305, "no support dev:%d chn:%d workmode:%d bindtype:%d \n\n", devId, chnId, pstChnAttr->eWorkMode, pstChnAttr->eInputBindType);
    LAB_60008314:
        MVar4 = MI_ERR_LDC_ILLEGAL_PARAM;
    }
    else
    {
        pMVar6 = MI_LDC_COMMON_GetLdcDevInfo(devId_00,NULL);
        if (pMVar6 == NULL)
        {
            DBG_ERR(1314, "get dev[%d] failed\n", devId);
            goto LAB_60008314;
        }
        pMVar5 = CamOsMemCalloc(1,0x12e8);
        if (pMVar5 == NULL)
        {
            MVar4 = MI_ERR_LDC_NOMEM;
            DBG_ERR(1322, "alloc chninfo failed\n");
        }
        else
        {
            pMVar5->eStatus = E_MI_LDC_CHANNEL_STATUS_INVALID;
            MI_LDC_COMMON_InitMmaMgmt(pMVar5);
            MVar4 = DRV_LDC_CreateInstance(pMVar6->hLdcHandle,&pMVar5->hLdcInst);
            if (MVar4 == 0)
            {
                if ((pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_REALTIME) && (MI_LDC_DRV_RegisterIspCallBack == NULL))
                {
                    DBG_ERR(1344, "not support isp internal api\n");
                    goto LAB_600083dc;
                }
                if ((pstChnAttr->eInputBindType == E_MI_SYS_BIND_TYPE_REALTIME) && (MI_LDC_DRV_RegisterIspCallBack() != 0))
                {
                    DBG_ERR(1351, "Ldc Register Isp callback Fail\n");
                    goto LAB_600083dc;
                }
                pMVar5->private_data = pMVar6;
                if (pstChnAttr->eWorkMode - MI_LDC_WORKMODE_DIS < 2)
                {
                    pmVar11 = &pMVar5->stBufDisPool;
                    CamOsSprintf((char *)as8Name,"Ldc%dChn%d-DisData",devId,chnId);
                    MVar4 = MI_LDC_COMMON_MemAlloc(pMVar5,(char *)as8Name,pmVar11,0x1638,0,0);
                    if (MVar4 == 0)
                    {
                        CamOsMemset(pMVar5->stBufDisPool.pVirAddr,0,0x1638);
                        pMVar5->pstDisPool = pMVar5->stBufDisPool.pVirAddr;
                        uVar7 = *(u32 *)((u8 *)&pMVar5->stBufDisPool + 0x4);
                        MVar1 = pMVar5->stBufDisPool.phyAddr;
                        uVar10 = *(u32 *)((int)&pMVar5->stBufDisPool.phyAddr + 4);
                        pstShareMem->stBufDisPool.pVirAddr = pmVar11->pVirAddr;
                        *(u32 *)((u8 *)&(pstShareMem->stBufDisPool) + 0x4) = uVar7;
                        *(int *)&pstShareMem->stBufDisPool.phyAddr = (int)MVar1;
                        *(u32 *)((int)&pstShareMem->stBufDisPool.phyAddr + 4) = uVar10;
                        MVar8 = pMVar5->stBufDisPool.u32Private;
                        pvVar9 = pMVar5->stBufDisPool.pUsrVirAddr;
                        uVar7 = *(u32 *)((u8 *)&pMVar5->stBufDisPool + 0x1c);
                        pstShareMem->stBufDisPool.u32BufSize = pMVar5->stBufDisPool.u32BufSize;
                        pstShareMem->stBufDisPool.u32Private = MVar8;
                        pstShareMem->stBufDisPool.pUsrVirAddr = pvVar9;
                        *(u32 *)((u8 *)&(pstShareMem->stBufDisPool) + 0x1c) = uVar7;
                        CamOsConditionInit(&pMVar5->stWaitDisCallBack);
                        goto LAB_6000854a;
                    }
                    MVar4 = MI_ERR_LDC_NOMEM;
                    DBG_ERR(1380, "alloc chnpara failed\n");
                }
                else
                {
                LAB_6000854a:
                    pmVar11 = &pMVar5->stBufChnParam;
                    CamOsSprintf((char *)as8Name,"Ldc%dChn%d-Param",devId,chnId);
                    MVar4 = MI_LDC_COMMON_MemAlloc(pMVar5,(char *)as8Name,pmVar11,0x12098,1,0);
                    if (MVar4 == 0)
                    {
                        CamOsMemset(pMVar5->stBufChnParam.pVirAddr,0,0x12098);
                        MI_LDC_COMMON_FlushCache(pMVar5->stBufChnParam.pVirAddr,0x12098);
                        pMVar5->pstInternalChnParam = pMVar5->stBufChnParam.pVirAddr;
                        uVar7 = *(u32 *)((u8 *)&pMVar5->stBufChnParam + 0x4);
                        MVar1 = pMVar5->stBufChnParam.phyAddr;
                        uVar10 = *(u32 *)((int)&pMVar5->stBufChnParam.phyAddr + 4);
                        pstShareMem->stBufChnParam.pVirAddr = pmVar11->pVirAddr;
                        *(u32 *)((u8 *)&(pstShareMem->stBufChnParam) + 0x4) = uVar7;
                        *(int *)&pstShareMem->stBufChnParam.phyAddr = (int)MVar1;
                        *(u32 *)((int)&pstShareMem->stBufChnParam.phyAddr + 4) = uVar10;
                        MVar8 = pMVar5->stBufChnParam.u32Private;
                        pvVar9 = pMVar5->stBufChnParam.pUsrVirAddr;
                        uVar7 = *(u32 *)((u8 *)&pMVar5->stBufChnParam + 0x1c);
                        pstShareMem->stBufChnParam.u32BufSize = pMVar5->stBufChnParam.u32BufSize;
                        pstShareMem->stBufChnParam.u32Private = MVar8;
                        pstShareMem->stBufChnParam.pUsrVirAddr = pvVar9;
                        *(u32 *)((u8 *)&(pstShareMem->stBufChnParam) + 0x1c) = uVar7;
                        DBG_INFO(1409, "dev%d, chn%d, stBufChnParam: 0x%llx", devId, chnId, pstShareMem->stBufChnParam.phyAddr);
                        (pMVar5->pstInternalChnParam)->eWorkMode = pstChnAttr->eWorkMode;
                        (pMVar5->pstInternalChnParam)->eInputBindType = pstChnAttr->eInputBindType;
                        CamOsAtomicSet(&pMVar5->stAtomTask,0);
                        pMVar5->bCreated = 1;
                        pMVar5->u16ChnId = local_4c;
                        pMVar5->u32MagicNumber = 0x56588888;
                        pMVar5->eStatus = E_MI_LDC_CHANNEL_STATUS_INITED;
                        MI_LDC_RES_ViewResInit(pMVar5);
                        CAM_OS_LIST_ADD_TAIL(&pMVar5->node,&pMVar6->listChnHead);
                        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,local_4c,1);
                        MVar4 = 0;
                        DBG_EXIT_OK(1425, "");
                        return MVar4;
                    }
                    MVar4 = MI_ERR_LDC_NOMEM;
                    DBG_ERR(1400, "alloc chnpara failed\n");
                }
            }
            else
            {
                DBG_ERR(1335, "DRV_LDC_CreateInstance Failed, ret: %d.\n", MVar4);
            LAB_600083dc:
                MVar4 = MI_ERR_LDC_FAIL;
            }
            if (pMVar5->pstInternalChnParam != NULL)
                MI_LDC_COMMON_MemFree(pMVar5,&pMVar5->stBufChnParam,1);
            if (pMVar5->pstDisPool != NULL)
                MI_LDC_COMMON_MemFree(pMVar5,&pMVar5->stBufDisPool,1);
            CamOsMemRelease(pMVar5);
        }
    }
    MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,local_4c,1);
    DBG_EXIT_OK(1443, "");
    return MVar4;
}

MI_S32 MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    int iVar3;
    MI_U8 devId_00;
    MI_U16 chnId_00;
    MI_LDC_IMPL_ChannelStatus_e MVar4;
    MI_LDC_WorkMode_e MVar5;
    MI_BOOL bVar6;

    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        DBG_ERR(1452, "Mod is No Init: Cnt:%d magic: 0x%px\n", (u32)g_stLdcModRes.u8InitCnt, (void *)g_stLdcModRes.u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,0);
    if (MVar2 != 0)
        return MI_ERR_LDC_DEV_NOT_CREATE;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
    if (pstChnInfo == NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,1);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }
    MVar4 = pstChnInfo->eStatus;
    if (MVar4 == E_MI_LDC_CHANNEL_STATUS_START)
    {
        DBG_ERR(1470, "dev%d chn%d is running!\n", devId, chnId);
        MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
        return MI_ERR_LDC_CHN_NOT_STOP;
    }
    if ((E_MI_LDC_CHANNEL_STATUS_START < MVar4) && (MVar4 != E_MI_LDC_CHANNEL_STATUS_STOP))
    {
        DBG_WRN(1474, "dev%d chn%d state %d is invalid!\n", devId, chnId, pstChnInfo->eStatus);
        MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
        return MI_ERR_LDC_FAIL;
    }
    DBG_ENTER(1479, "dev%d chn%d", devId, chnId);
    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_DESTROYED;
    CAM_OS_LIST_DEL(&pstChnInfo->node);
    pstChnInfo->bCreated = 0;
    MVar5 = (pstChnInfo->pstInternalChnParam)->eWorkMode;
    if (MVar5 < MI_LDC_WORKMODE_BUTT)
    {
        if ((MI_LDC_WORKMODE_LUT|MI_LDC_WORKMODE_LDC) < MVar5)
        {
            CamOsConditionDeinit(&pstChnInfo->stWaitDisCallBack);
            iVar3 = CamOsAtomicRead(&pstChnInfo->stDisAtomAlgo);
            if (iVar3 != 0)
                g_stLdcModRes.eDisChnStatus[chnId] = E_MI_LDC_CHANNEL_STATUS_DESTROYED;
            MI_LDC_DIS_DeInit(pstChnInfo);
            MI_LDC_COMMON_MemFree(pstChnInfo,&pstChnInfo->stBufDisPool,0);
            goto LAB_600087ee;
        }
        if (MVar5 - MI_LDC_WORKMODE_LDC < 2)
            goto LAB_600087ee;
    }
    else
    {
        if (MVar5 == MI_LDC_WORKMODE_DPU)
            goto LAB_600087ee;
        if (MVar5 < (MI_LDC_WORKMODE_DPU|MI_LDC_WORKMODE_LDC))
        {
            if (MVar5 == MI_LDC_WORKMODE_PMF)
                goto LAB_600087ee;
            bVar6 = MVar5 == MI_LDC_WORKMODE_NIR;
        }
        else
            bVar6 = MVar5 == MI_LDC_WORKMODE_LDC_HORIZONTAL;
        if (bVar6)
            goto LAB_600087ee;
    }
    DBG_ERR(1514, "Invalid WorkMode:%d\n", (pstChnInfo->pstInternalChnParam)->eWorkMode);
LAB_600087ee:
    MI_LDC_RES_ViewResDeinit(pstChnInfo);
    _MI_LDC_IMPL_UnSetBatchCfg(pstChnInfo);
    if (((pstChnInfo->pstInternalChnParam)->eInputBindType == E_MI_SYS_BIND_TYPE_REALTIME) && (MI_LDC_DRV_UnRegisterIspCallBack != NULL) && (MI_LDC_DRV_UnRegisterIspCallBack() != 0))
        DBG_ERR(1527, "Ldc UnRegister Isp callback Fail\n");
    MVar2 = DRV_LDC_DestroyInstance(pstChnInfo->hLdcInst);
    if (MVar2 != 0)
        DBG_ERR(1534, "Ldc Destroy instance Fail\n");
    MI_LDC_COMMON_MemFree(pstChnInfo,&pstChnInfo->stBufChnParam,1);
    MI_LDC_COMMON_CheckAndFreeAllMmaNode(pstChnInfo);
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
    CamOsMemRelease(pstChnInfo);
    DBG_EXIT_OK(1544, "");
    return 0;
}

MI_S32 MI_LDC_IMPL_Init(void)
{
    u32 uVar2;
    u32 uVar3;

    DBG_ENTER(1554, "");
    if ((g_stLdcModRes.u8InitCnt == 0) || ((g_stLdcModRes.u32MagicNumber != 0x56533333 && (g_stLdcModRes.u32MagicNumber != 0x56566666))))
    {
        MI_LDC_MODPARAM_ModparamInit();
        g_stLdcModRes.u8InitCnt = 1;
        CamOsTsemInit(g_stLdcModRes.stDevLock,1);
        uVar3 = mi_common_RgnsubInitRgn(&g_stLdcModRes.stRgnsubHandle);
        uVar2 = CamOsMemCacheCreate(&g_stLdcModRes.stTaskCache,"ldcTask-cache",0xc,0);
        g_stLdcModRes.u32MagicNumber = 0x56566666;
        uVar3 = uVar3 | uVar2;
        CAM_OS_INIT_LIST_HEAD(&g_stLdcModRes.listDevHead);
        DBG_EXIT_OK(1575, "");
    }
    else
    {
        g_stLdcModRes.u8InitCnt = g_stLdcModRes.u8InitCnt + 1;
        uVar3 = 0;
        DBG_WRN(1558, "already inited, InitCnt: %d.\n", (u32)g_stLdcModRes.u8InitCnt);
    }
    return uVar3;
}

MI_S32 MI_LDC_IMPL_DeInit(void)
{
    MI_S32 MVar3;

    DBG_ENTER(1585, "");
    if (g_stLdcModRes.u8InitCnt == 0)
    {
        MVar3 = 0;
        DBG_WRN(1589, "MI_LDC already DeInit, return ok !\n");
    }
    else
    {
        if ((g_stLdcModRes.u32MagicNumber != 0x56533333) && (g_stLdcModRes.u32MagicNumber != 0x56566666) )
        {
            DBG_ERR(1600, "unknown err\n");
            return MI_ERR_LDC_FAIL;
        }
        if (1 < g_stLdcModRes.u8InitCnt)
        {
            g_stLdcModRes.u8InitCnt = g_stLdcModRes.u8InitCnt + 0xff;
            DBG_WRN(1595, "another one occupy the module, InitCnt:%d\n", (u32)g_stLdcModRes.u8InitCnt);
            return 0;
        }
        CamOsTsemDeinit(g_stLdcModRes.stDevLock);
        MVar3 = mi_common_RgnsubDeinitRgn(&g_stLdcModRes.stRgnsubHandle);
        CamOsMemCacheDestroy(&g_stLdcModRes.stTaskCache);
        CamOsMemset(&g_stLdcModRes,0,0x90);
        MI_LDC_MODPARAM_ModparamDeinit();
        DBG_EXIT_OK(1617, "");
    }
    return MVar3;
}

MI_S32 MI_LDC_IMPL_DoneDisEvent(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_DisEvent_t *pstEvent)
{
    MI_S32 MVar1;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pMVar3;
    MI_U32 MVar4;
    MI_U8 devId_00;
    MI_U16 chnId_00;
    mi_ldc_DisEventPool_t *pmVar5;

    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar1 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
    if (MVar1 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
        if (pstChnInfo != NULL)
        {
            pMVar3 = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
            MVar4 = MI_LDC_DIS_NeedCmdqSize();
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (pMVar3->hDevSysHandle,0,-1,MVar4 != 0);
            pmVar5 = pstChnInfo->pstDisPool;
            DBG_EXIT_OK(1652, "donealgo dev:%d chn:%d rd:%d wr:%d submit:%d ret:%d\n", devId, chnId, (u32)(u8)pmVar5->s8RdSeqNum, (u32)(u8)pmVar5->s8WrSeqNum, (u32)(u8)pmVar5->s8SubmitNum, 0);
            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
            return 0;
        }
        MVar1 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
        if (MVar1 == 0)
        {
            DBG_ERR(1637, "dev:%d chn:%d has not been created:%d\n", devId, chnId);
            return MI_ERR_LDC_CHN_NOT_CREATE;
        }
    }
    return MI_ERR_LDC_DEV_NOT_CREATE;
}

MI_S32 MI_LDC_IMPL_WaitDisEvent(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_DisEvent_t *pstEvent)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    void *p0;
    int iVar3;
    MI_U8 devId_00;
    MI_U16 chnId_00;
    mi_ldc_DisEventType_e mVar4;
    mi_ldc_DisEventPool_t *pmVar5;
    CamOsCondition_t *p0_00;
    u32 p1;
    u64 uVar6;
    u64 uVar7;

    DBG_ENTER(1674, "dev:%d chn:%d", devId, chnId);
    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
    if (MVar2 == 0)
    {
        pPrivate = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
        if (pPrivate != NULL)
        {
            if (pPrivate->eStatus != E_MI_LDC_CHANNEL_STATUS_DESTROYED)
            {
                if (pPrivate->bCreated == 0)
                {
                    pstEvent->eType = E_MI_LDC_DISEVENT_BUTT;
                    DBG_EXIT_OK(1700, "");
                }
                else
                {
                    uVar6 = CamOsGetTimeInMs();
                    p0_00 = &pPrivate->stWaitDisCallBack;
                    p1 = 100;
                    p0 = _CamOsConditionTokenAlloc(p0_00);
                    do
                    {
                        pmVar5 = pPrivate->pstDisPool;
                        if ((pmVar5->s8RdSeqNum < pmVar5->s8WrSeqNum) || ((int)((u32)(u8)(pmVar5->s8RdSeqNum ^ pmVar5->s8WrSeqNum) << 0x18) < 0))
                            goto LAB_60008e2e;
                        iVar3 = _CamOsConditionTokenTimedWait(p0,p1);
                        if (iVar3 != 0)
                            break;
                        uVar7 = CamOsGetTimeInMs();
                        p1 = ((int)uVar6 + 100) - (int)uVar7;
                    } while (p1 < 0x65);
                    pmVar5 = pPrivate->pstDisPool;
                    if (pmVar5->s8RdSeqNum < pmVar5->s8WrSeqNum)
                    {
                        p1 = 1;
                    }
                    else
                        p1 = (u32)((u8)(pmVar5->s8RdSeqNum ^ pmVar5->s8WrSeqNum) >> 7);
                LAB_60008e2e:
                    _CamOsConditionTokenFree(p0_00,p0);
                    if (p1 == 0)
                    {
                        mVar4 = E_MI_LDC_DISEVENT_BUTT;
                    }
                    else
                    {
                        DBG_EXIT_OK(1711, "");
                        pmVar5 = pPrivate->pstDisPool;
                        if (pmVar5->s8RdSeqNum < pmVar5->s8WrSeqNum)
                        {
                            mVar4 = E_MI_LDC_DISEVENT_DATARDY;
                        }
                        else if (((pmVar5->s8RdSeqNum ^ pmVar5->s8WrSeqNum) & 0x80U) == 0)
                        {
                            mVar4 = E_MI_LDC_DISEVENT_BUTT;
                        }
                        else
                            mVar4 = E_MI_LDC_DISEVENT_DATARDY;
                    }
                    pstEvent->eType = mVar4;
                    pmVar5 = pPrivate->pstDisPool;
                    DBG_EXIT_OK(1724, "dev:%d chn:%d rd:%d wr:%d submit:%d type:%d", devId, chnId, (u32)(u8)pmVar5->s8RdSeqNum, (u32)(u8)pmVar5->s8WrSeqNum, (u32)(u8)pmVar5->s8SubmitNum, pstEvent->eType);
                }
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
                return 0;
            }
            MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
            DBG_INFO(1692, "dev:%d chn:%d need to be destroyed", devId, chnId);
            mVar4 = E_MI_LDC_DISEVENT_CHNEXIT;
            goto LAB_60008d16;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
        DBG_INFO(1684, "dev:%d chn:%d has not been created", devId, chnId);
    }
    mVar4 = E_MI_LDC_DISEVENT_DEVEXIT;
LAB_60008d16:
    pstEvent->eType = mVar4;
    return 0;
}

MI_S32 MI_LDC_IMPL_MmaAlloc(MI_LDC_DEV devId, MI_LDC_CHN chnId, char *szBufName, MI_BOOL bTailAlloc, mi_ldc_MMaBuf_t *pstBuf)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_U8 devId_00;
    MI_U16 chnId_00;

    DBG_ENTER(1747, "devId=%d, chnId=[%d]\n", devId, chnId);
    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
    if (MVar2 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
        if (pstChnInfo == NULL)
        {
            MVar2 = MI_ERR_LDC_CHN_NOT_CREATE;
            DBG_ERR(1753, "dev:%d chn:%d has not been created:%d\n", devId, chnId);
        }
        else
            MVar2 = MI_LDC_COMMON_MemAlloc(pstChnInfo,szBufName,pstBuf,pstBuf->u32BufSize,1,bTailAlloc);
        DBG_EXIT_OK(1761, "pa=[%llx], va=[%p]\n", pstBuf->phyAddr, pstBuf->pVirAddr);
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
    }
    else
        MVar2 = MI_ERR_LDC_DEV_NOT_CREATE;
    return MVar2;
}

MI_S32 MI_LDC_IMPL_MmaFree(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_MMaBuf_t *pstBuf)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_U8 devId_00;
    MI_U16 chnId_00;

    DBG_ENTER(1771, "devId=%d, chnId=[%d]\n", devId, chnId);
    devId_00 = (MI_U8)devId;
    chnId_00 = (MI_U16)chnId;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,2);
    if (MVar2 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId_00,chnId_00);
        if (pstChnInfo == NULL)
        {
            MVar2 = MI_ERR_LDC_CHN_NOT_CREATE;
            DBG_ERR(1777, "dev:%d chn:%d has not been created:%d\n", devId, chnId);
        }
        else
            MVar2 = MI_LDC_COMMON_MemFree(pstChnInfo,pstBuf,1);
        DBG_EXIT_OK(1785, "");
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId_00,chnId_00,3);
    }
    else
        MVar2 = MI_ERR_LDC_DEV_NOT_CREATE;
    return MVar2;
}

MI_U32 MI_LDC_IMPL_DrvInsmod(void)
{
    if (DRV_LDC_InitKernelModule)
        DRV_LDC_InitKernelModule();
    if (DRV_DIS_InitKernelModule)
        DRV_DIS_InitKernelModule();
    if (DRV_Multiband_InitKernelModule)
        DRV_Multiband_InitKernelModule();

    return 0;
}

MI_U32 MI_LDC_IMPL_DrvRmmod(void)
{
    if (DRV_LDC_DeInitKernelModule)
        DRV_LDC_DeInitKernelModule();
    if (DRV_DIS_DeInitKernelModule)
        DRV_DIS_DeInitKernelModule();
    if (DRV_Multiband_DeInitKernelModule)
        DRV_Multiband_DeInitKernelModule();

    return 0;
}

MI_S32 MI_LDC_IMPL_Insmod(void)
{
    MI_LDC_IMPL_DbgOps_t *pMVar1;
    MI_S32 MVar2;

    g_stLdcDbgRes.pModParam = &g_stModParam;
    g_stLdcDbgRes.pstLdcModRes = &g_stLdcModRes;
    g_stLdcDbgRes.pstLdcDbgOps = CamOsMemCalloc(1,0x24);
    if (g_stLdcDbgRes.pstLdcDbgOps == NULL)
    {
        DBG_ERR(1816, "alloc dbgops failed\n");
        MVar2 = MI_ERR_LDC_NOMEM;
    }
    else
    {
        (g_stLdcDbgRes.pstLdcDbgOps)->MI_LDC_COMMON_GetLdcModRes = MI_LDC_COMMON_GetLdcModRes;
        (g_stLdcDbgRes.pstLdcDbgOps)->MI_LDC_COMMON_GetLdcDevInfo = MI_LDC_COMMON_GetLdcDevInfo;
        pMVar1 = g_stLdcDbgRes.pstLdcDbgOps;
        (g_stLdcDbgRes.pstLdcDbgOps)->MI_LDC_COMMON_GetLdcChnInfo = MI_LDC_COMMON_GetLdcChnInfo;
        pMVar1->MI_LDC_COMMON_TimeDiff = MI_LDC_COMMON_TimeDiff;
        pMVar1->MI_LDC_COMMON_WriteFile = MI_LDC_COMMON_WriteFile;
        pMVar1->MI_LDC_RES_CopySuitableViewRes = MI_LDC_RES_CopySuitableViewRes;
        pMVar1->MI_LDC_RES_ReleaseViewRes = MI_LDC_RES_ReleaseViewRes;
        pMVar1->DRV_LDC_GetDevConfig = DRV_LDC_GetDevConfig;
        pMVar1->MI_LDC_COMMON_ChannelLockOperate = MI_LDC_COMMON_ChannelLockOperate;
        if (MI_LDC_Blending_InitDbgOps)
            MI_LDC_Blending_InitDbgOps(pMVar1 + 1);
        if (MI_LDC_DIS_InitDbgOps)
            MI_LDC_DIS_InitDbgOps((MI_LDC_IMPL_DisDbgOps_t *)(g_stLdcDbgRes.pstLdcDbgOps + 1));
        g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_LDC,&g_stLdcDbgRes);
        MI_LDC_IMPL_DrvInsmod();
        MVar2 = 0;
    }
    return MVar2;
}

void MI_LDC_IMPL_Rmmod(void)
{
    CamOsMemRelease(g_stLdcDbgRes.pstLdcDbgOps);
    g_stLdcDbgRes.pstLdcDbgOps = NULL;
    MI_LDC_IMPL_DrvRmmod();
}
