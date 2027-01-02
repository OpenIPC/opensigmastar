#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <asm/neon.h>

#include "mi_sys_internal.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_fs_wrapper.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_bin_cfg.h"
#include "mhal_ldc.h"
#include "mhal_dis.h"
#include "mhal_vpe_isp.h"
#include "mhal_sensorif_datatype.h"
#include "mhal_sensorif.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_mve.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_print.h"
#include "mi_ldc_impl.h"
#include "mi_eptz_impl.h"

#define MI_LDC_IS_KERNEL_ADDR(addr) ((unsigned long)(addr) >= 0xC0000000)
#define MI_LDC_ABS_DIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

#define LDC_GET_TIME_US(u64Time)                                                    \
    do                                                                              \
    {                                                                               \
        CamOsTimespec_t stTime1;                                                    \
        CamOsGetMonotonicTime(&stTime1);                                            \
        u64Time = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;        \
    } while (0)

MI_BOOL _MI_LDC_WaitEventTimeout(CamOsTcond_t *pstCond, MI_U32 u32TimeoutMs);


static inline char *_MI_LDC_IMPL_TransLdcMode2Str(MI_S16 mode)
{
    return (mode == LDC_MODE_4R_CM) ? "4R_CM" : (mode == LDC_MODE_4R_WM) ? "4R_WM" : (mode == LDC_MODE_1R) ? "1R"
           : (mode == LDC_MODE_2P_CM) ? "2P_CM" : (mode == LDC_MODE_1P_CM) ? "1P_CM" : (mode == LDC_MODE_1P_WM) ? "1P_WM"
           : (mode == LDC_MODE_1O) ? "1O" : (mode == LDC_MODE_1R_WM) ? "1R_WM" : (mode == LDC_MODE_2P_DM) ? "2P_DM"
           : (mode == LDC_MODE_RSC) ? "RSC" : (mode == LDC_MODE_1P_DM) ? "1P_DM" : (mode == LDC_MODE_CYLINDER) ? "Cylinder"
           : (mode == LDC_MODE_STITCH) ? "stitch" : (mode == LDC_MODE_MAP2BIN) ? "Map2Bin" : (mode == LDC_MODE_ST_STITCH) ? "st_stitch"
           : "ERROR";
}

static inline MI_BOOL _MI_LDC_IMPL_IsBinDebugBlk(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_S32 s32ViewId, MI_S32 s32BlkId)
{
    MI_S32 s32Index = s32ViewId * MI_LDC_MAX_BLK_NUM + s32BlkId;

    return (pstChnInfo->stDebug.au32BinDebugMask[s32Index / 32] >> (s32Index % 32)) & 1;
}

static inline char *SCORE2CHAR(MI_LDC_IMPL_ViewResScore_e eScore)
{
    switch (eScore)
    {
        case E_MI_LDC_VIEW_RES_SCORE_1:
            return "score_1";
        case E_MI_LDC_VIEW_RES_SCORE_2:
            return "score_2";
        default:
            return "invalid";
    }
}

MI_LDC_IMPL_IsrCallBk_t _LdcISR_CallBk_Func;

static MI_LDC_IMPL_ModRes_t g_stLdcModRes;

static MI_S32 g_threadPriority = 70;
module_param_named(thread_priority, g_threadPriority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set ldc work thread priority");

static MI_S32 g_cmdqBuffSize = 0x60000;
module_param_named(CMDQBUFFSIZE, g_cmdqBuffSize, int, 0644);
MODULE_PARM_DESC(CMDQBUFFSIZE, "set Ldc cmdq buffer size");

static inline MI_LDC_IMPL_DevInfo_t *_MI_LDC_IMPL_GetLdcDevInfo(MI_U32 u32DevId, void *UserData)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *p, *n, *node = NULL;

    if (pstModRes->u32MagicNumber == __MI_LDC_MOD_EXT_MAGIC__)
        u32DevId = 0;
    else if (UserData)
        return (MI_LDC_IMPL_DevInfo_t *)UserData;

    /* mi_vpe asks before the module was used for the first time */
    if (!pstModRes->listDevHead.pNext)
        return NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstModRes->listDevHead, node)
    {
        if (p->u32DevId == u32DevId && p->u32MagicNumber == __MI_LDC_DEV_MAGIC__ && p->bCreated == TRUE)
        {
            node = p;
            break;
        }
    }

    return node;
}

static inline MI_LDC_IMPL_ChnInfo_t *_MI_LDC_IMPL_GetLdcChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, NULL);
    MI_LDC_IMPL_ChnInfo_t *p, *n, *node = NULL;

    if (!pstDevInfo)
        return NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstDevInfo->listChnHead, node)
    {
        if (p->u32ChnId == u32ChnId && p->u32MagicNumber == __MI_LDC_CHN_MAGIC__ && p->bCreated == TRUE)
        {
            node = p;
            break;
        }
    }

    return node;
}

MI_S32 mi_ldc_Memcpy(void *pdst, void *psrc, MI_U32 u32Length)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;

    if (!u32Length)
        return s32Ret;

    if (!MI_LDC_IS_KERNEL_ADDR(psrc))
    {
        if (CamOsCopyFromUpperLayer(pdst, psrc, u32Length))
            return s32Ret;
    }
    else
        memcpy(pdst, psrc, u32Length);

    s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 mi_Ldc_MiSysMemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void *pVirAddr, MI_PHY phyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(491, !phyAddr);

    if (pVirAddr)
    {
        MI_SYS_BUG_ON(495, u32Size==0);
        s32Ret = mi_sys_VFlushInvCache(pVirAddr, u32Size);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(499, "failed to flushInvalid mem, ret: %d\n", s32Ret);
        mi_sys_UnVmap(pVirAddr);
    }

    s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_LDC, 0, 0, phyAddr);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(509, "failed to free mem: %llx %llx %d\n", pVirAddr, phyAddr, u32Size);

    return s32Ret;
}

MI_S32 mi_Ldc_MiSysMemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, void **ppVirAddr, MI_PHY *phyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(521, phyAddr==NULL);
    MI_SYS_BUG_ON(522, u32Size==0);

    *phyAddr = 0;
    if (!pu8Name)
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_LDC, 0, 0, (MI_U8 *)"LDC-mhal", u32Size, phyAddr, FALSE);
    else
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_LDC, 0, 0, (MI_U8 *)pu8Name, u32Size, phyAddr, FALSE);
    if (ppVirAddr && s32Ret == MI_SUCCESS)
    {
        *ppVirAddr = NULL;
        *ppVirAddr = mi_sys_Vmap(*phyAddr, u32Size, bCache);
        if (!*ppVirAddr)
            s32Ret = MI_ERR_LDC_FAIL;
    }

    if (s32Ret != MI_SUCCESS)
    {
        if (*phyAddr)
        {
            mi_Ldc_MiSysMemFree(pstChnInfo, *ppVirAddr, *phyAddr, u32Size, bCache);
            *phyAddr = 0;
        }
        DBG_ERR(544, "failed to alloc mem: %s %d\n", pu8Name, u32Size);
    }

    return s32Ret;
}

MI_S32 mi_ldc_MiSysFlushCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_SYS_BUG_ON(551, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void mi_ldc_MiSysUnVmap(void *pVirtAddr, MI_U32 u32Size)
{
    MI_SYS_BUG_ON(563, NULL == pVirtAddr);
    MI_SYS_BUG_ON(564, 0 == u32Size);

    mi_sys_VFlushInvCache(pVirtAddr, u32Size);
    mi_sys_UnVmap(pVirtAddr);
}

void mi_ldc_trace_time(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd)
{
    MI_U64 u64PerfTime;

    MI_SYS_BUG_ON(577, pstTrace==NULL);

    LDC_GET_TIME_US(u64PerfTime);
    if (bEnd)
    {
        pstTrace->u64TraceEnd = (u64PerfTime < pstTrace->u64TraceStart) ? (pstTrace->u64TraceStart - u64PerfTime)
                                                                         : (u64PerfTime - pstTrace->u64TraceStart);
    }
    else
    {
        pstTrace->u64TraceStart = u64PerfTime;
    }
}

long unsigned int _mi_ldc_time_diff(long unsigned int start, long unsigned int end)
{
    MI_U32 u32Diff = end - start;

    if (end < start)
        u32Diff += 0x3FFFFFFE;

    return u32Diff;
}

static inline void _MI_LDC_IMPL_DebugGetBufCnt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId;
    MI_LDC_IMPL_OutPortInfo_t *pstPortInfo;

    for (u8PortId = 0; u8PortId < MI_LDC_MAX_OUTPUTPORT_NUM; u8PortId++)
    {
        pstPortInfo = &pstChnInfo->stOutPortInfo[u8PortId];
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            pstPortInfo->u64FinishOutputBufferCnt++;
            pstPortInfo->u32FrameCntpers++;
            if (jiffies - pstPortInfo->u32FrameCntJiffies > SSTAR_CONFIG_HZ)
            {
                pstPortInfo->u8PortFps = pstPortInfo->u32FrameCntpers;
                pstPortInfo->u32FrameCntpers = 0;
                pstPortInfo->u32FrameCntJiffies = jiffies;
            }
        }
    }
}

static inline void _MI_Ldc_ProtectTableBuffer(MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo)
{
    MI_SYS_BUG_ON(603, pstLdcViewInfo==NULL);
}

static inline MI_S32 _MI_LDC_IMPL_InvalidViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo)
{
    MI_SYS_BUG_ON(646, pstLdcViewInfo==NULL);

    if (pstLdcViewInfo->stLdcViewBinInfo.pVirAddr)
        mi_Ldc_MiSysMemFree(pstChnInfo, pstLdcViewInfo->stLdcViewBinInfo.pVirAddr, pstLdcViewInfo->stLdcViewBinInfo.phyAddr,
                            pstLdcViewInfo->stLdcViewBinInfo.u32Size, TRUE);

    memset(&pstLdcViewInfo->stLdcViewBinInfo, 0, sizeof(MI_LDC_IMPL_ViewBinInfo_t));

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_UpdateViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo,
                                                 MI_LDC_BIN_Config_t *pVirViewBinAddr, MI_PHY phyViewBinAddr, MI_U32 u32ConfigSize)
{
    MI_SYS_BUG_ON(666, pstLdcViewInfo==NULL);
    MI_SYS_BUG_ON(667, pVirViewBinAddr==NULL);
    MI_SYS_BUG_ON(668, phyViewBinAddr==0);
    MI_SYS_BUG_ON(669, u32ConfigSize==0);

    if (pstLdcViewInfo->stLdcViewBinInfo.pVirAddr)
    {
        LDC_DEBUG(673, "ViewInfo has be assigned, invalid it first");
        _MI_LDC_IMPL_InvalidViewInfo(pstChnInfo, pstLdcViewInfo);
    }

    pstLdcViewInfo->stLdcViewBinInfo.u32Size = u32ConfigSize;
    pstLdcViewInfo->stLdcViewBinInfo.phyAddr = phyViewBinAddr;
    pstLdcViewInfo->stLdcViewBinInfo.pVirAddr = pVirViewBinAddr;

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_InValidateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_U32 u32Index;

    MI_SYS_BUG_ON(687, pstViewRes==NULL);

    for (u32Index = 0; u32Index < pstViewRes->s32ViewNum; u32Index++)
        _MI_LDC_IMPL_InvalidViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u32Index]);

    memset(pstViewRes, 0, sizeof(MI_LDC_IMPL_ViewRes_t));

    return MI_SUCCESS;
}

static MI_S32 MI_LDC_InValidateAllViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 u32Index;

    MI_SYS_BUG_ON(701, pstChnInfo==NULL);

    LDC_CHN_VLOCK(703, pstChnInfo);
    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
        _MI_LDC_InValidateViewRes(pstChnInfo, &pstChnInfo->stLdcViewRes[u32Index]);
    LDC_CHN_VUNLOCK(708, pstChnInfo);

    return MI_SUCCESS;
}

static inline MI_U32 _MI_LDC_IMPL_SetChannelViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_U32 u32Index;
    MI_LDC_BIN_Config_t *pstLdcViewBin = pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;

    pstChnInfo->stOutPortInfo[0].stPortMode.u16Width = pstLdcViewBin->stHeader.stSclOutImage.u16Width;
    pstChnInfo->stOutPortInfo[0].stPortMode.u16Height = pstLdcViewBin->stHeader.stSclOutImage.u16Height;

    if (pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;

    for (u32Index = 0; u32Index < pstViewRes->s32ViewNum; u32Index++)
        _MI_Ldc_ProtectTableBuffer(&pstViewRes->stLdcViewInfo[u32Index]);

    pstChnInfo->u8LdcChnViewNum = u32Index;

    return u32Index;
}

#define LDC_DUMP_VIEW_RES(line, pstChnInfo)                                                                       \
    do                                                                                                            \
    {                                                                                                             \
        MI_U32 u32ViewIndex, u32BinIndex;                                                                         \
        MI_LDC_IMPL_ViewRes_t *pstViewRes;                                                                        \
        for (u32ViewIndex = 0; u32ViewIndex < MI_LDC_VIEW_RES_NUM; u32ViewIndex++)                                \
        {                                                                                                         \
            pstViewRes = &(pstChnInfo)->stLdcViewRes[u32ViewIndex];                                               \
            LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", line, " ResIndex:%d, %10s, ResPts:%llu Ref:%u Res:0x%x ", \
                      pstViewRes, SCORE2CHAR(pstViewRes->eScore), pstViewRes->u64Pts, pstViewRes->u32Ref, pstViewRes); \
            for (u32BinIndex = 0; u32BinIndex < MI_LDC_MAX_VIEW_NUM; u32BinIndex++)                               \
            {                                                                                                     \
                MI_LDC_BIN_Config_t *pstLdcViewBin = pstViewRes->stLdcViewInfo[u32BinIndex].stLdcViewBinInfo.pVirAddr; \
                if (pstLdcViewBin)                                                                                \
                    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", line, "\t BinIndex:%d, (w:%4d h:%4d)",     \
                              u32BinIndex, pstLdcViewBin->stHeader.stLdcInputImage.u16Width,                     \
                              pstLdcViewBin->stHeader.stLdcInputImage.u16Height);                                \
            }                                                                                                     \
        }                                                                                                         \
    } while (0)

static MI_S32 MI_LDC_UpdateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_Config_t *pstCfg, MI_U32 u32CfgNum, MI_BOOL bWorkRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Index;
    MI_U8 u8ViewId;
    MI_U16 u16AlignW, u16AlignH;
    MI_U32 u32ConfigSize = 0;
    MI_LDC_BIN_Config_t *pVirViewBinAddr = NULL;
    MI_PHY phyViewBinAddr = 0;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstNewViewRes = NULL;

    MI_SYS_BUG_ON(751, pstChnInfo==NULL);

    if (u32CfgNum > MI_LDC_MAX_VIEW_NUM)
    {
        DBG_ERR(752, "%u views, at most %d are possible\n", u32CfgNum, MI_LDC_MAX_VIEW_NUM);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    LDC_CHN_VLOCK(753, pstChnInfo);

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (bWorkRes)
        {
            if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_1)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            {
                pstNewViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
        }
        else
        {
            if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            {
                pstNewViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
        }
    }

    if (bWorkRes)
    {
        if (!pstViewRes && pstNewViewRes)
        {
            pstViewRes = pstNewViewRes;
            pstNewViewRes = NULL;
        }
        else if (pstViewRes && pstViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_INV && pstNewViewRes)
        {
            pstViewRes = pstNewViewRes;
            pstNewViewRes = NULL;
        }
    }

    if (!pstViewRes || (pstViewRes->u32Ref && !bWorkRes) || pstNewViewRes)
    {
        s32Ret = MI_ERR_LDC_BUSY;
        goto failed;
    }

    for (u32Index = 0; u32Index < u32CfgNum; u32Index++)
    {
        u16AlignW = 0;
        u16AlignH = 0;
        pVirViewBinAddr = NULL;
        phyViewBinAddr = 0;
        u32ConfigSize = pstCfg[u32Index].u32CfgSize;

        if (pstChnInfo->stViewConfig.pstEptzPara)
            memcpy(&pstViewRes->stEptzPara, pstChnInfo->stViewConfig.pstEptzPara, sizeof(mi_eptz_para));

        if (u32ConfigSize < sizeof(MI_LDC_BIN_Header_t))
        {
            DBG_ERR(820, "the configuration has only %u bytes\n", u32ConfigSize);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto failed;
        }

        if (!MI_LDC_IS_KERNEL_ADDR(pstCfg[u32Index].pCfgAddr))
        {
            if (!access_ok(VERIFY_READ, pstCfg[u32Index].pCfgAddr, u32ConfigSize))
            {
                DBG_ERR(823, "Invalid addr 0x%x, size:%d \n", pstCfg[u32Index].pCfgAddr, u32ConfigSize);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto failed;
            }
        }
        else if (!pstCfg[u32Index].pCfgAddr)
        {
            DBG_ERR(831, "Invalid addr 0x%x, size:%d \n", pstCfg[u32Index].pCfgAddr, u32ConfigSize);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto failed;
        }

        s32Ret = mi_Ldc_MiSysMemAlloc(pstChnInfo, "ldc-loadbin", (void **)&pVirViewBinAddr, &phyViewBinAddr, u32ConfigSize, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(842, "Failed to alloc mem \n");
            s32Ret = MI_ERR_LDC_NULL_PTR;
            goto failed;
        }

        s32Ret = mi_ldc_Memcpy(pVirViewBinAddr, pstCfg[u32Index].pCfgAddr, u32ConfigSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(849, "Failed to memcpy\n");
            s32Ret = MI_ERR_LDC_NULL_PTR;
            goto failed;
        }

        mi_ldc_MiSysFlushCache(pVirViewBinAddr, u32ConfigSize);

        u8ViewId = pVirViewBinAddr->stHeader.u32Id;
        if (mi_ldc_eptz_getAlignInfo(&pstViewRes->stEptzPara, &u16AlignW, &u16AlignH) != MI_SUCCESS)
        {
            DBG_ERR(858, "failed to get align info\n");
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto failed;
        }

        if (pVirViewBinAddr->stHeader.stSclOutImage.u16Width % u16AlignW || pVirViewBinAddr->stHeader.stSclOutImage.u16Height % u16AlignH)
        {
            DBG_WRN(866, "LDC Output should be aligned to (viewId: %d width:%d height:%d, cur: w%d h%d),size:%d\n", u8ViewId,
                    (pVirViewBinAddr->stHeader.stSclOutImage.u16Width + 31) / 32 * 32,
                    (pVirViewBinAddr->stHeader.stSclOutImage.u16Height + 15) / 16 * 16,
                    pVirViewBinAddr->stHeader.stSclOutImage.u16Width, pVirViewBinAddr->stHeader.stSclOutImage.u16Height, u32ConfigSize);
        }

        if (u8ViewId >= MI_LDC_MAX_VIEW_NUM)
        {
            DBG_ERR(877, "view %d does not exist\n", u8ViewId);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto failed;
        }

        _MI_LDC_IMPL_UpdateViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u8ViewId], pVirViewBinAddr, phyViewBinAddr, u32ConfigSize);
    }

    pstViewRes->s32ViewNum = 0;
    for (u32Index = 0; u32Index < u32CfgNum; u32Index++)
    {
        if (pstViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.phyAddr)
            pstViewRes->s32ViewNum++;
    }

    if (!bWorkRes || pstViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
        pstViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_2;

    LDC_CHN_VUNLOCK(900, pstChnInfo);
    LDC_DEBUG(901, "Set Successfully");

    return MI_SUCCESS;

failed:
    if (s32Ret != MI_ERR_LDC_BUSY)
        DBG_ERR(906, "paddr: 0x%x vaddr:0x%x s32Ret: 0x%x \n", pVirViewBinAddr, phyViewBinAddr, s32Ret);

    if (phyViewBinAddr)
        mi_Ldc_MiSysMemFree(pstChnInfo, pVirViewBinAddr, phyViewBinAddr, u32ConfigSize, TRUE);

    if (pstViewRes)
        _MI_LDC_InValidateViewRes(pstChnInfo, pstViewRes);

    LDC_CHN_VUNLOCK(911, pstChnInfo);

    return s32Ret;
}

uint8_t G_gaussian_array_36[36] = {0,   1,   2,   4,   7,   10,  14,  19,  24,  30,  37,  44,  52,  60,  69,  79,  89,  100,
                                   112, 124, 137, 151, 164, 177, 189, 200, 210, 219, 227, 234, 240, 245, 249, 252, 254, 255};

MI_MVE_RET Init_Alpha_Map(MVE_HANDLE handle, MVE_SRC_IMAGE_S *input)
{
    uint8_t tmp;
    int i, j, i2;
    MI_MVE_RET ret;
    MI_U32 u32BlendingWidth = input->u16Width;
    MI_U32 u32OverlapWidth;
    MVE_RESIZE_CTRL_S ctrl;
    MVE_SRC_IMAGE_S image_bak;
    MVE_SRC_IMAGE_S image_bak2;

    ctrl.enMode = MVE_RESIZE_TYPE_U8C1;

    image_bak = *input;
    image_bak.enType = MVE_IMAGE_TYPE_U8C1;

    image_bak.pu8Addr[0] = G_gaussian_array_36;
    image_bak.u16Stride[0] = image_bak.u16Width = 36;
    image_bak.u16Height = 1;

    image_bak2 = image_bak;
    image_bak2.pu8Addr[0] = CamOsMemAlloc(40);
    image_bak2.u16Stride[0] = image_bak2.u16Width = 40;

    MVE_SAFE_CALL(ret = MI_MVE_Resize(handle, &image_bak, &image_bak2, &ctrl, 1));

    u32OverlapWidth = (u32BlendingWidth - 40) / 2;
    memset(input->pu8Addr[0], 0, u32OverlapWidth);
    memcpy(input->pu8Addr[0] + u32OverlapWidth, image_bak2.pu8Addr[0], 40);
    memset(input->pu8Addr[0] + (u32BlendingWidth + 40) / 2, 0xff, u32OverlapWidth);

    for (i = input->u16Stride[0]; i < input->u16Stride[0] * input->u16Height; i += input->u16Stride[0])
    {
        memcpy(input->pu8Addr[0] + i, input->pu8Addr[0], input->u16Stride[0]);
    }

    image_bak = *input;
    image_bak.enType = MVE_IMAGE_TYPE_U8C1;

    for (i = 0, i2 = 0; i < input->u16Height * input->u16Stride[0] / 2; i += input->u16Stride[0], i2 += input->u16Stride[0] * 2)
    {
        for (j = 0; j < input->u16Width; j += 2)
        {
            tmp = input->pu8Addr[0][i2 + j];
            input->pu8Addr[1][i + j] = tmp;
            input->pu8Addr[1][i + j + 1] = tmp;
        }
    }

    image_bak.pu8Addr[0] = image_bak.pu8Addr[1];
    image_bak.u16Height = image_bak.u16Height / 2;

    CamOsMemRelease(image_bak2.pu8Addr[0]);

    return MI_MVE_RET_SUCCESS;
}

MI_MVE_RET Init_Resize_Alpha_Map(MVE_HANDLE handle, MVE_SRC_IMAGE_S *input, MI_LDC_IMPL_StitchLayout_t *pstLayout)
{
    uint8_t tmp;
    int i, j, i2;
    MI_MVE_RET ret;
    MVE_RESIZE_CTRL_S ctrl;
    MVE_SRC_IMAGE_S image_bak;

    ctrl.enMode = MVE_RESIZE_TYPE_U8C1;
    input->enType = MVE_IMAGE_TYPE_U8C1;
    image_bak.enType = MVE_IMAGE_TYPE_U8C1;
    image_bak.pu8Addr[0] = pstLayout->au8MaskTbl;
    image_bak.u16Stride[0] = image_bak.u16Width = MI_LDC_STITCH_MASK_WIDTH;
    image_bak.u16Height = MI_LDC_STITCH_MASK_HEIGHT;

    MVE_SAFE_CALL(ret = MI_MVE_Resize(handle, &image_bak, input, &ctrl, 1));

    input->enType = MVE_IMAGE_TYPE_YUV420SP;
    for (i = 0, i2 = 0; i < input->u16Height * input->u16Stride[0] / 2; i += input->u16Stride[0], i2 += input->u16Stride[0] * 2)
    {
        for (j = 0; j < input->u16Width; j += 2)
        {
            tmp = input->pu8Addr[0][i2 + j];
            input->pu8Addr[1][i + j] = tmp;
            input->pu8Addr[1][i + j + 1] = tmp;
        }
    }

    return ret;
}

MI_S32 _MI_LDC_SetBlendingCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U16 u16BlendingWidth, MI_U16 u16BlendingHeight, MI_LDC_IMPL_StitchInfo_t *pstStitchInfo)
{
    MI_MVE_RET mret;
    MVE_HANDLE hMve;
    MVE_SRC_IMAGE_S *palpha0;
    MVE_IMG_INFO info;

    palpha0 = &pstChnInfo->stLdcBlendingInfo.alpha0;

    info.width = u16BlendingWidth;
    info.height = u16BlendingHeight;

    if (palpha0->u16Width || palpha0->u16Height)
    {
        MVE_SAFE_CALL(MI_MVE_FreeImage(pstChnInfo->stLdcBlendingInfo.hMve, palpha0));
        palpha0->u16Width = 0;
        palpha0->u16Height = 0;
    }

    if (pstChnInfo->stLdcBlendingInfo.hMve)
    {
        MVE_SAFE_CALL(MI_MVE_Uninit(pstChnInfo->stLdcBlendingInfo.hMve));
        pstChnInfo->stLdcBlendingInfo.hMve = NULL;
    }

    MVE_SAFE_CALL(hMve = MI_MVE_Init(&info));
    pstChnInfo->stLdcBlendingInfo.hMve = hMve;

    if (!hMve)
    {
        DBG_ERR(1237, "Get MVE handle fail \n");
        return MI_SUCCESS;
    }

    MVE_SAFE_CALL(mret = MI_MVE_AllocateImage(hMve, palpha0, MVE_IMAGE_TYPE_YUV420SP, u16BlendingWidth, u16BlendingWidth,
                                              u16BlendingHeight, "MVE_Input1", MVE_MEM_ALLOC_TYPE_VIRTUAL));

    if (mret != MI_MVE_RET_SUCCESS)
        DBG_ERR(1245, "Blending Can't allocate input buffer\n");

    if (pstStitchInfo)
        Init_Resize_Alpha_Map(hMve, palpha0, &pstStitchInfo->stLayout);
    else
        Init_Alpha_Map(hMve, palpha0);

    return MI_SUCCESS;
}

static inline MI_U32 MI_LDC_UpdateViewResScore(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64Pts)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstOldViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstCurViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstWorkViewRes = NULL;

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 0x512, "Cur Pts:%llu ", u64Pts);

    LDC_CHN_VLOCK(1300, pstChnInfo);
    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_1)
            pstOldViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            pstCurViewRes = &pstChnInfo->stLdcViewRes[u32Index];
    }

    pstWorkViewRes = (pstOldViewRes && pstOldViewRes->u32Ref) ? pstOldViewRes : pstCurViewRes;
    MI_SYS_BUG_ON(1314, pstWorkViewRes==NULL);
    MI_SYS_BUG_ON(1315, pstWorkViewRes->u32Ref < 1);
    pstWorkViewRes->u32Ref--;

    if (pstOldViewRes)
    {
        if (u64Pts >= pstOldViewRes->u64Pts && pstOldViewRes->u32Ref == 0 && pstCurViewRes)
        {
            _MI_LDC_InValidateViewRes(pstChnInfo, pstOldViewRes);
            pstOldViewRes = NULL;
        }
    }

    if (!pstOldViewRes && pstCurViewRes)
        pstCurViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_1;

    LDC_CHN_VUNLOCK(1332, pstChnInfo);

    return s32Ret;
}

static MI_LDC_IMPL_ViewRes_t *MI_LDC_GetAndSetViewResByConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_SYS_WindowRect_t stConfig, MI_U64 u64Pts)
{
    MI_U32 u32ResIndex;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstViewResTmp = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    MI_SYS_BUG_ON(1344, 0 == pstChnInfo);
    MI_SYS_BUG_ON(1345, 0 == stConfig.u16Width || 0 == stConfig.u16Height);

    for (u32ResIndex = 0; u32ResIndex < MI_LDC_VIEW_RES_NUM; u32ResIndex++)
    {
        pstViewResTmp = &pstChnInfo->stLdcViewRes[u32ResIndex];
        if (pstViewResTmp->eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            continue;

        pstLdcViewBin = pstViewResTmp->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        if (!pstLdcViewBin)
        {
            DBG_ERR(1358, "res:%d score is valid, but with no Bin Cfg\n", u32ResIndex);
            continue;
        }

        if (pstLdcViewBin->stHeader.stLdcInputImage.u16Width == stConfig.u16Width
            && (((pstLdcViewBin->stHeader.stPreHeader.mode == LDC_MODE_STITCH || pstLdcViewBin->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH)
                 && (MI_U16)(pstLdcViewBin->stHeader.stLdcInputImage.u16Height % stConfig.u16Height))
                || stConfig.u16Height == pstLdcViewBin->stHeader.stLdcInputImage.u16Height))
        {
            if (!pstViewRes || pstViewRes->eScore < pstViewResTmp->eScore)
                pstViewRes = pstViewResTmp;
        }
    }

    if (!pstViewRes)
    {
        if (pstLdcViewBin)
            DBG_WRN(1381, "addr:0x%x, Input: (w:%d h:%d) Config: (w:%d h:%d)\n", pstLdcViewBin, stConfig.u16Width,
                    stConfig.u16Height, pstLdcViewBin->stHeader.stLdcInputImage.u16Width,
                    pstLdcViewBin->stHeader.stLdcInputImage.u16Height);
        LDC_DUMP_VIEW_RES(1388, pstChnInfo);
        goto __exit_func;
    }

    {
        MI_LDC_IMPL_StitchInfo_t *pstStitchInfo;

        if (pstViewRes->u64Pts == 0)
        {
            pstLdcViewBin = pstViewRes->stLdcViewInfo[2].stLdcViewBinInfo.pVirAddr;
            if (pstLdcViewBin
                && (pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr->stHeader.stPreHeader.mode == LDC_MODE_STITCH
                    || pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH))
            {
                pstStitchInfo = (MI_LDC_IMPL_StitchInfo_t *)pstViewRes->stLdcViewInfo[3].stLdcViewBinInfo.pVirAddr;
                if (pstStitchInfo)
                {
                    if (pstStitchInfo->s16Mode != MI_LDC_STITCH_INFO_MODE)
                    {
                        DBG_ERR(1401, "invalid blending mode:0x%x ", pstStitchInfo->s16Mode);
                        pstViewRes = NULL;
                        goto __exit_func;
                    }
                    _MI_LDC_SetBlendingCfg(pstChnInfo, pstStitchInfo->stLayout.total_width, pstStitchInfo->stLayout.stView[23].height,
                                           pstStitchInfo);
                }
                else
                {
                    _MI_LDC_SetBlendingCfg(pstChnInfo, pstLdcViewBin->stHeader.stLdcOutputImage.u16Width,
                                           pstLdcViewBin->stHeader.stLdcOutputImage.u16Height, NULL);
                }
            }
        }
        _MI_LDC_IMPL_SetChannelViewInfo(pstChnInfo, pstViewRes);
        pstViewRes->u64Pts = u64Pts;
        pstViewRes->u32Ref++;
        LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 0x58b, "Buf Pts:%llu Ref:%u (w:%04d h:%04d)Res: 0x%x", pstViewRes->u64Pts,
                  pstViewRes->u32Ref, stConfig.u16Width, stConfig.u16Height, pstViewRes);
    }

__exit_func:
    return pstViewRes;
}

static MI_LDC_IMPL_ViewRes_t *MI_LDC_GetViewResByPts(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64CurPts)
{
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    MI_SYS_BUG_ON(1433, 0 == pstChnInfo);

    LDC_CHN_VLOCK(1434, pstChnInfo);

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore != E_MI_LDC_VIEW_RES_SCORE_INV
            && pstChnInfo->stLdcViewRes[u32Index].u64Pts >= u64CurPts)
        {
            if (!pstViewRes || pstChnInfo->stLdcViewRes[u32Index].u64Pts < pstViewRes->u64Pts)
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        }
    }

    if (!pstViewRes)
    {
        DBG_ERR(1453, "No Suitable Res: CurPts:%llu \n", u64CurPts);
        LDC_DUMP_VIEW_RES(1454, pstChnInfo);
        goto __exit_unlock;
    }

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (u64CurPts == pstViewRes->u64Pts && u64CurPts == pstChnInfo->stLdcViewRes[u32Index].u64Pts
            && pstViewRes->eScore < pstChnInfo->stLdcViewRes[u32Index].eScore)
            pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
    }

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 0x5bd, "CurPts:%llu Buf Pts:%llu Res:0x%x", u64CurPts, pstViewRes->u64Pts, pstViewRes);

__exit_unlock:
    LDC_CHN_VUNLOCK(1472, pstChnInfo);

    return pstViewRes;
}

static MI_LDC_IMPL_ViewRes_t *MI_LDC_GetNewViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    MI_SYS_BUG_ON(1481, 0 == pstChnInfo);

    LDC_CHN_VLOCK(1482, pstChnInfo);

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore != E_MI_LDC_VIEW_RES_SCORE_INV)
            pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
    }

    if (!pstViewRes)
    {
        DBG_ERR(1499, "Pls Set And Validate View Config First\n");
        goto __exit_unlock;
    }

__exit_unlock:
    LDC_CHN_VUNLOCK(1504, pstChnInfo);

    return pstViewRes;
}

MI_BOOL _MI_LDC_WaitEventTimeout(CamOsTcond_t *pstCond, MI_U32 u32TimeoutMs)
{
    struct completion *pstCompletion = (struct completion *)&pstCond->nPriv[1];

    return wait_for_completion_timeout(pstCompletion, msecs_to_jiffies(u32TimeoutMs)) == 0;
}

static MI_S32 MI_LDC_MHAL_DIS_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_DIS_InitParam_t stInitParam;
    MHal_SNR_Info_t stSnrInfo;

    memset(&stInitParam, 0, sizeof(MHAL_DIS_InitParam_t));
    memset(&stSnrInfo, 0, sizeof(MHal_SNR_Info_t));

    s32Ret = MHal_SNR_GetInfo(0, &stSnrInfo);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(1518, "failed to get snr pad info\n");

    stInitParam.u16TotalLines = stSnrInfo.u32FrameLengthLine;
    stInitParam.u16VbLines = stSnrInfo.u32FrameLengthLine - stSnrInfo.u32FrameActiveLine;
    stInitParam.u32LineTime = stSnrInfo.u32RowTime;
    stInitParam.u16CellWidth = stSnrInfo.u32PixelSize;
    stInitParam.u16CellHeight = stSnrInfo.u32PixelSize;
    stInitParam.u32FocalLengthX = pstChnInfo->stChnAttr.u32FocalLengthX;
    stInitParam.u32FocalLengthY = pstChnInfo->stChnAttr.u32FocalLengthY;

    MHal_DIS_RegisterGetPtsCallback((MHAL_DIS_GetPts_fp)mi_sys_GetCurPts);
    s32Ret = MHAL_DIS_Init(0, 0, &stInitParam, &pstChnInfo->hDis);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1532, "Dis Init Failed\n");
        return MI_ERR_LDC_FAIL;
    }
    LDC_INFO(1535, "Dis:%x totalLine:%d Acline:%d VbLine:%d CellW:%d CellH:%d RowTime:%d,FocalLength:%d,%d", pstChnInfo->hDis,
             stSnrInfo.u32FrameLengthLine, stSnrInfo.u32FrameActiveLine, stInitParam.u16VbLines, stInitParam.u16CellWidth, stInitParam.u16CellHeight,
             stInitParam.u32LineTime, stInitParam.u32FocalLengthX, stInitParam.u32FocalLengthY);

    return MI_SUCCESS;
}

static MI_S32 MI_LDC_MHAL_DIS_GetMatrix(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U16 *pu16ViewNum, MI_S32 (*pzMatrix)[LDC_MAXTRIX_NUM],
                                        mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64Pts)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Index;
    MI_U64 u64CurPts;
    MHAL_DIS_Param_t stParam;
    MI_LDC_IMPL_IspAeInfo_t stAeInfo;

    memset(&stParam, 0, sizeof(MHAL_DIS_Param_t));
    memset(&stAeInfo, 0, sizeof(MI_LDC_IMPL_IspAeInfo_t));

    stParam.u16InputWidth = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
    stParam.u16InputHeight = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
    stParam.u16OutputWidth = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Width;
    stParam.u16OutputHeight = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Height;
    stParam.u32FocalLengthX = pstChnInfo->stChnAttr.u32FocalLengthX;
    stParam.u32FocalLengthY = pstChnInfo->stChnAttr.u32FocalLengthY;

    s32Ret = MHalIspApiGet(0, 0x2e05, sizeof(MI_LDC_IMPL_IspAeInfo_t), &stAeInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1584, "failed to MHalIspApiGet\n\n", s32Ret);
        return MI_ERR_LDC_FAIL;
    }

    stParam.u32ShutterDuration = stAeInfo.u32Shutter;
    stParam.u16FrameRate = stAeInfo.u32Fps;
    stParam.u16Suspend = pstChnInfo->stChnAttr.bBypass;
    stParam.u16UseUserMatrix = pstChnInfo->stChnAttr.bUseProjection3x3Matrix;
    memcpy(stParam.as32Matrix, pstChnInfo->stChnAttr.as32Projection3x3Matrix, sizeof(stParam.as32Matrix));
    stParam.u64GyroPts = u64Pts;

    LDC_GET_TIME_US(u64CurPts);
    LDC_DEBUG(1600, "current pts:%llu", u64CurPts);
    LDC_DEBUG(1602, "dis param: usermatrix:%d shutter%d fps:%d pts:%llu focallen:%d %d input:%d %d output:%d %d",
              stParam.u16UseUserMatrix, stParam.u32ShutterDuration, stParam.u16FrameRate, stParam.u64GyroPts, stParam.u32FocalLengthX,
              stParam.u32FocalLengthY, stParam.u16InputWidth, stParam.u16InputHeight, stParam.u16OutputWidth, stParam.u16OutputHeight);

    memset(pzMatrix, 0, sizeof(MI_S32) * LDC_MAXTRIX_NUM);
    s32Ret = MHAL_DIS_UpdateGyro(&pstChnInfo->hDis, &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1614, "failed to MHAL_DIS_UpdateGyro\n\n", s32Ret);
        return MI_ERR_LDC_FAIL;
    }

    s32Ret = MHAL_DIS_QuerySliceCnt(&pstChnInfo->hDis, &stParam, pstChnInfo->stChnAttr.u16UserSliceNum, pu16ViewNum);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1622, "failed to MHAL_DIS_QuerySliceCnt\n\n", s32Ret);
        return MI_ERR_LDC_FAIL;
    }

    s32Ret = MHAL_DIS_CalMatrix(&pstChnInfo->hDis, &stParam, *pu16ViewNum, (MHAL_DIS_Matrix_t *)pzMatrix);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1629, "failed to MHAL_DIS_CalMatrix\n\n", s32Ret);
        return MI_ERR_LDC_FAIL;
    }

    LDC_DEBUG(1633, KERN_DEBUG "final userslice: %d slice:%d", pstChnInfo->stChnAttr.u16UserSliceNum, *pu16ViewNum);
    for (u16Index = 0; u16Index < *pu16ViewNum; u16Index++)
    {
        LDC_DEBUG(1637, KERN_DEBUG "matrix[%d]: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x", u16Index, pzMatrix[u16Index][0],
                  pzMatrix[u16Index][1], pzMatrix[u16Index][2], pzMatrix[u16Index][3], pzMatrix[u16Index][4], pzMatrix[u16Index][5],
                  pzMatrix[u16Index][6], pzMatrix[u16Index][7], pzMatrix[u16Index][8]);
    }

    return MI_SUCCESS;
}

static MI_S32 MI_LDC_MHAL_LDC_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_BIN_Header_t *pstBinHead = pstTask->pstBinHead;
    MI_LDC_BIN_BlkConfig_t *pstBlkCfg = pstTask->pstBlkCfg;
    MI_U32 u32FmtYOffset = 0, u32FmtUVOffset = 0;
    MI_U32 u32YOffset, u32UVOffset;
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;
    MHAL_LDC_IMG_FMT_E eImgFmt;
    MHAL_LDC_WDMA_FMT_E eWdmaFmt;
    MHAL_LDC_IN_FRM_CONFIG_T stFrmConf;
    MHAL_LDC_BLK_CONFIG_T stBlkConf;
    MHAL_LDC_WDMA_CONFIG_T stWdmaConf;

    memset(&stBlkConf, 0, sizeof(MHAL_LDC_BLK_CONFIG_T));
    memset(&stFrmConf, 0, sizeof(MHAL_LDC_IN_FRM_CONFIG_T));
    memset(&stWdmaConf, 0, sizeof(MHAL_LDC_WDMA_CONFIG_T));

    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_LDC || pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        u32FmtYOffset = pstBinHead->stLdcInputImage.u16Width * pstBinHead->stLdcInputImage.u16StartY + pstBinHead->stLdcInputImage.u16StartX;
        u32FmtUVOffset = pstBinHead->stLdcInputImage.u16Width * (pstBinHead->stLdcInputImage.u16StartY / 2) + pstBinHead->stLdcInputImage.u16StartX;
        bMirror = (pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL || pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL);
        bFlip = (pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_VERICAL || pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL);
    }

    switch (pstTask->pstOutputFrame->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            eWdmaFmt = MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            eWdmaFmt = MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            eWdmaFmt = MHAL_LDC_WDMA_FMT_YUV422_PACK;
            break;
        default:
            DBG_ERR(1693, "invalid ldc pixel format %d \n", pstTask->pstOutputFrame->ePixelFormat);
            return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (pstTask->pstInputFrame->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        eImgFmt = MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR;
    else
    {
        DBG_ERR(1697, "invalid ldc pixel format %d \n", pstTask->pstInputFrame->ePixelFormat);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    stFrmConf.eImgFmt = eImgFmt;
    stFrmConf.eOpMode = (MHAL_LDC_OP_MODE_E)pstBinHead->eOpMode;
    stFrmConf.u8PlaneNum = 2;
    stFrmConf.tPhyImgAddr[0] = pstTask->pstInputFrame->phyAddr[0] + u32FmtYOffset;
    stFrmConf.tPhyImgAddr[1] = pstTask->pstInputFrame->phyAddr[1] + u32FmtUVOffset;
    stFrmConf.tPhyImgAddr[2] = 0;
    stFrmConf.u32ImgPitch[0] = pstTask->pstInputFrame->u32Stride[0];
    stFrmConf.u32ImgPitch[1] = pstTask->pstInputFrame->u32Stride[1];
    stFrmConf.u32ImgPitch[2] = 0;
    stFrmConf.u32FrmInCnt = pstChnInfo->u64GetInputBufferTodoCnt;
    stFrmConf.u32BlockNum = pstBinHead->u32NumRuns;

    stBlkConf.stInBlock.u16StartX = pstBlkCfg->stInBlock.u16StartX;
    stBlkConf.stInBlock.u16StartY = pstBlkCfg->stInBlock.u16StartY;
    stBlkConf.stInBlock.u16Width = pstBlkCfg->stInBlock.u16Width;
    stBlkConf.stInBlock.u16Height = pstBlkCfg->stInBlock.u16Height;
    stBlkConf.stOutBlock.u16StartX = pstBlkCfg->stOutBlock.u16StartX;
    stBlkConf.stOutBlock.u16StartY = pstBlkCfg->stOutBlock.u16StartY;
    stBlkConf.stOutBlock.u16Width = pstBlkCfg->stOutBlock.u16Width;
    stBlkConf.stOutBlock.u16Height = pstBlkCfg->stOutBlock.u16Height;
    stBlkConf.stSclBlock.u16StartX = pstBlkCfg->stSclBlock.u16StartX;
    stBlkConf.stSclBlock.u16StartY = pstBlkCfg->stSclBlock.u16StartY;
    stBlkConf.stSclBlock.u16Width = pstBlkCfg->stSclBlock.u16Width;
    stBlkConf.stSclBlock.u16Height = pstBlkCfg->stSclBlock.u16Height;
    stBlkConf.stScale.u8XScale = pstBlkCfg->stScale.u8XScale;
    stBlkConf.stScale.u8YScale = pstBlkCfg->stScale.u8YScale;
    stBlkConf.stDeltaBase.u8DeltaBaseX = pstBlkCfg->stDeltaBase.u8DeltaBaseX;
    stBlkConf.stDeltaBase.u8DeltaBaseY = pstBlkCfg->stDeltaBase.u8DeltaBaseY;
    stBlkConf.bOutCropEn = pstBlkCfg->bOutCropEn;
    LDC_DEBUG(1797, "block%d scale:%d %d in%d %d %d %d, out:%d %d %d %d,scl:%d %d %d %d\n", pstTask->u32BlockIndex,
              stBlkConf.stScale.u8XScale, stBlkConf.stScale.u8YScale, stBlkConf.stInBlock.u16StartX, stBlkConf.stInBlock.u16StartY,
              stBlkConf.stInBlock.u16Width, stBlkConf.stInBlock.u16Height, stBlkConf.stOutBlock.u16StartX,
              stBlkConf.stOutBlock.u16StartY, stBlkConf.stOutBlock.u16Width, stBlkConf.stOutBlock.u16Height,
              stBlkConf.stSclBlock.u16StartX, stBlkConf.stSclBlock.u16StartY, stBlkConf.stSclBlock.u16Width,
              stBlkConf.stSclBlock.u16Height);

    if (pstChnInfo->stChnAttr.eMode != MI_LDC_WORKMODE_DIS_GYRO || !pstChnInfo->stDebug.bUseHardEIS)
    {
        stBlkConf.tPhyPosTblAddr = pstTask->OtTask.phyTBlBaseAddr + offsetof(MI_LDC_BIN_Config_t, stBlkConf)
                                   + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t) + offsetof(MI_LDC_BIN_BlkConfig_t, stPosXTbl);
        stBlkConf.tPhyDeltaTblAddr = pstTask->OtTask.phyTBlBaseAddr + offsetof(MI_LDC_BIN_Config_t, stBlkConf)
                                     + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t) + offsetof(MI_LDC_BIN_BlkConfig_t, stDeltaTbl);
        stBlkConf.tPhyMaskTblAddr = pstTask->OtTask.phyTBlBaseAddr + offsetof(MI_LDC_BIN_Config_t, stBlkConf)
                                    + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t) + offsetof(MI_LDC_BIN_BlkConfig_t, stMaskTbl);
    }

    u32UVOffset = pstBlkCfg->stSclBlock.u16StartX;
    if (bMirror)
        u32UVOffset = pstBinHead->stLdcOutputImage.u16StartX * 2 + pstBinHead->stLdcOutputImage.u16Width - 1 - u32UVOffset;

    if (bFlip)
    {
        MI_S32 s32Line = pstBinHead->stLdcOutputImage.u16StartY * 2 - pstBlkCfg->stSclBlock.u16StartY + pstBinHead->stLdcOutputImage.u16Height;

        u32YOffset = pstBinHead->stSclOutImage.u16Width * (s32Line - 1) + u32UVOffset;
        u32UVOffset = pstBinHead->stSclOutImage.u16Width * (s32Line / 2 - 1) + u32UVOffset;
    }
    else
    {
        u32YOffset = pstBinHead->stSclOutImage.u16Width * pstBlkCfg->stSclBlock.u16StartY + u32UVOffset;
        if (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR)
            u32UVOffset = u32YOffset;
        else
            u32UVOffset = pstBinHead->stSclOutImage.u16Width * pstBlkCfg->stSclBlock.u16StartY / 2 + u32UVOffset;
    }

    if (eWdmaFmt != MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR && eWdmaFmt != MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR)
    {
        u32YOffset = u32YOffset * 2;
        u32UVOffset = 0;
    }

    stFrmConf.bFrmStart = (pstTask->u32BlockIndex == 0);

    if (pstDevInfo->hDevSysHandle)
    {
        mi_rgn_ProcessCmdInfo_t stRgnCmdInfo;

        memset(&stRgnCmdInfo, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
        stRgnCmdInfo.stChnPort.eModId = E_MI_RGN_MODID_LDC;
        stRgnCmdInfo.stChnPort.s32DevId = pstDevInfo->u32DevId;
        stRgnCmdInfo.stChnPort.s32ChnId = pstChnInfo->u32ChnId;
        stRgnCmdInfo.stChnPort.s32OutputPortId = 0;
        stRgnCmdInfo.stChnPortAttr.bEnable = TRUE;
        stRgnCmdInfo.stChnPortAttr.bPpBuf = TRUE;
        stRgnCmdInfo.stChnPortAttr.u8ProcessQNum = CamOsAtomicRead(&pstChnInfo->stAtomTask);
        stRgnCmdInfo.stChnPortAttr.stSize.u32Width = pstBlkCfg->stSclBlock.u16Width;
        stRgnCmdInfo.stChnPortAttr.stSize.u32Height = pstBlkCfg->stSclBlock.u16Height;
        stRgnCmdInfo.stChnPortAttr.stPoint.u32X = pstBlkCfg->stSclBlock.u16StartX;
        stRgnCmdInfo.stChnPortAttr.stPoint.u32Y = pstBlkCfg->stSclBlock.u16StartY;
        stRgnCmdInfo.stChnPortAttr.eMirFlipMode = E_MI_RGN_MIRFLIP_NONE;
        s32Ret = mi_rgn_Process(&stRgnCmdInfo, pstTask->pCmdqIntf);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(1881, "mi_rgn_LdcProcess failed.\n");
    }

    MHAL_LDC_SetFrmAttr(pstChnInfo->hLdcInst, &stFrmConf, pstTask->pCmdqIntf);
    MHAL_LDC_SetBlkAttr(pstChnInfo->hLdcInst, &stBlkConf, pstTask->pCmdqIntf);

    stWdmaConf.eFmt = eWdmaFmt;
    stWdmaConf.tPhyAddr[0] = pstTask->pstOutputFrame->phyAddr[0] + u32YOffset;
    stWdmaConf.tPhyAddr[1] = pstTask->pstOutputFrame->phyAddr[1] + u32UVOffset;
    stWdmaConf.u32Pitch[0] = pstTask->pstOutputFrame->u32Stride[0];
    stWdmaConf.u32Pitch[1] = pstTask->pstOutputFrame->u32Stride[1];
    LDC_DEBUG(1894, "fmtYoffset:%d fmtUVOffset:%d yOffset:%d uvOffset: %d", u32FmtYOffset, u32FmtUVOffset, u32YOffset, u32UVOffset);
    LDC_DEBUG(1896, "fmtInput: 0x%llx 0x%llx offset: %d, wdma OutPut: 0x%llx 0x%llx offset: %d", stFrmConf.tPhyImgAddr[0],
              stFrmConf.tPhyImgAddr[1], stFrmConf.tPhyImgAddr[1] - stFrmConf.tPhyImgAddr[0], stWdmaConf.tPhyAddr[0],
              stWdmaConf.tPhyAddr[1], stWdmaConf.tPhyAddr[1] - stWdmaConf.tPhyAddr[0]);
    stWdmaConf.u8PlaneNum = (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR) ? 2 : 1;
    stWdmaConf.u32Width = pstBlkCfg->stSclBlock.u16Width;
    stWdmaConf.u32Height = pstBlkCfg->stSclBlock.u16Height;
    stWdmaConf.stMirFlip.bMirror = bMirror;
    stWdmaConf.stMirFlip.bFlip = bFlip;
    MHAL_LDC_SetWDmaAttr(pstChnInfo->hLdcInst, &stWdmaConf, pstTask->pCmdqIntf);

    MHAL_LDC_SetBlkFence(pstChnInfo->hLdcInst, pstTask->u32BlockIndex);

    s32Ret = MHAL_LDC_Trigger(pstChnInfo->hLdcInst, pstTask->pCmdqIntf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1912, "MHAL_LDC_Trigger Error\n");
        return s32Ret;
    }

    if (!pstTask->pCmdqIntf)
    {
        if (_MI_LDC_WaitEventTimeout(&pstDevInfo->stCompletion, 330))
        {
            s32Ret = MI_ERR_LDC_BUSY;
            pstDevInfo->u32BlockDoneCnt++;
        }
        pstDevInfo->bIsrTrigger = FALSE;
    }

    return s32Ret;
}

static MI_S32 mi_ldc_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                             mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64Pts)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ViewId;
    MI_U32 index;
    unsigned long u32ViewStart, u32ViewEnd;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_IMPL_AlgoParam_t *pstParam = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    pstDevInfo->u32BlockDoneCnt = 0;

    if (!pstChnInfo)
        return -1;

    pstParam = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_AlgoParam_t));
    if (!pstParam)
    {
        DBG_ERR(1959, "faild to CamOsMemAlloc pstParam\n");
        return -1;
    }

    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        MI_SYS_WindowRect_t stConfig;
        MI_LDC_Config_t *pstConfig = NULL;

        memset(&stConfig, 0, sizeof(stConfig));
        stConfig.u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
        stConfig.u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
        if (!MI_LDC_GetAndSetViewResByConfig(pstChnInfo, stConfig, u64Pts))
        {
            DBG_WRN(1975, "output w/h has been changed\n");
            s32Ret = MI_ERR_LDC_BUSY;
            goto __exit_func;
        }

        s32Ret = MI_LDC_MHAL_DIS_GetMatrix(pstChnInfo, &pstParam->u16UserSliceNum, pstParam->as32Projection3x3Matrix, pstInputTask,
                                           pstOutputTask, u64Pts);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_LDC_BUSY;
            goto __exit_func;
        }

        s32Ret = mi_ldc_eptz_GetBin(pstChnInfo, pstParam, &pstConfig);
        if (s32Ret == MI_SUCCESS)
        {
            do
            {
                s32Ret = MI_LDC_UpdateViewRes(pstChnInfo, pstConfig, pstParam->u16UserSliceNum, TRUE);
            } while (s32Ret == MI_ERR_LDC_BUSY);
            mi_ldc_eptz_PutBin(pstChnInfo, &pstConfig, pstParam->u16UserSliceNum);
        }
    }

    pstLdcViewRes = MI_LDC_GetViewResByPts(pstChnInfo, u64Pts);
    MI_SYS_BUG_ON(2001, pstLdcViewRes==NULL);

    pstLdcViewBin = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    if (pstChnInfo->stOutPortInfo[0].stPortMode.u16Width != pstLdcViewBin->stHeader.stSclOutImage.u16Width
        || pstChnInfo->stOutPortInfo[0].stPortMode.u16Height != pstLdcViewBin->stHeader.stSclOutImage.u16Height)
    {
        LDC_INFO(2008, "ldc cfg has been update, pre (w:%d h:%d), cur(w:%d h:%d)", pstChnInfo->stOutPortInfo[0].stPortMode.u16Width,
                 pstChnInfo->stOutPortInfo[0].stPortMode.u16Height, pstLdcViewBin->stHeader.stSclOutImage.u16Width,
                 pstLdcViewBin->stHeader.stSclOutImage.u16Height);
        s32Ret = MI_ERR_LDC_BUSY;
        goto __exit_func;
    }

    mi_ldc_trace_time(&pstChnInfo->stDebug.stLdcDoneTime, FALSE);
    for (s32ViewId = 0; s32ViewId < MI_LDC_MAX_VIEW_NUM; s32ViewId++)
    {
        pstLdcViewBin = pstLdcViewRes->stLdcViewInfo[s32ViewId].stLdcViewBinInfo.pVirAddr;
        if (pstLdcViewBin)
        {
            CamOsTimespec_t stViewTime;

            CamOsGetMonotonicTime(&stViewTime);
            if (pstLdcViewBin->stHeader.stPreHeader.mode >= MI_LDC_STITCH_INFO_MODE)
            {
                DBG_INFO(2053, "stitch region, skip");
                continue;
            }

            if (pstLdcViewBin->stHeader.eImgFmt != E_MI_LDC_IMG_FMT_YUV420_SEMI_PLANAR)
            {
                DBG_ERR(2057, "invalid ldc pixel format %d \n", pstLdcViewBin->stHeader.eImgFmt);
                goto __exit_func;
            }

            LDC_INFO(2061, "process u8ViewId: %d ", s32ViewId);
            for (index = 0; index < pstLdcViewBin->stHeader.u32NumRuns; index++)
            {
                MI_LDC_IMPL_BlkTask_t stTask;
                MI_U64 u64Start, u64End;

                memset(&stTask, 0, sizeof(MI_LDC_IMPL_BlkTask_t));

                if (pstChnInfo->stDebug.eBinDebugMode == E_MI_LDC_BIN_DEBUG_PASS)
                {
                    if (!_MI_LDC_IMPL_IsBinDebugBlk(pstChnInfo, s32ViewId, index))
                    {
                        pstDevInfo->u32BlockDoneCnt++;
                        continue;
                    }
                }
                else if (pstChnInfo->stDebug.eBinDebugMode == E_MI_LDC_BIN_DEBUG_SKIP)
                {
                    if (_MI_LDC_IMPL_IsBinDebugBlk(pstChnInfo, s32ViewId, index))
                    {
                        pstDevInfo->u32BlockDoneCnt++;
                        continue;
                    }
                }

                stTask.pstBin = pstLdcViewBin;
                stTask.pstBinHead = &pstLdcViewBin->stHeader;
                stTask.pstBlkCfg = &pstLdcViewBin->stBlkConf[index];
                stTask.u32BlockIndex = index;
                stTask.pCmdqIntf = pstDevInfo->pstLdcCmdQInf;

                if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO && pstChnInfo->stDebug.bUseHardEIS)
                    stTask.EisTask.ps32Matrix = pstParam->as32Projection3x3Matrix[s32ViewId];
                else
                    stTask.OtTask.phyTBlBaseAddr = pstLdcViewRes->stLdcViewInfo[s32ViewId].stLdcViewBinInfo.phyAddr;

                stTask.pstInputFrame = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
                stTask.pstOutputFrame = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;

                LDC_GET_TIME_US(u64Start);
                s32Ret = MI_LDC_MHAL_LDC_Process(pstDevInfo, pstChnInfo, &stTask);
                if (s32Ret != MI_SUCCESS)
                {
                    if (s32Ret == MI_ERR_LDC_BUSY)
                        DBG_ERR(2093, "viewid:%d blk:%d wait completion timeout[%d]\n", s32ViewId, index, 330);
                    else
                        break;
                }
                LDC_GET_TIME_US(u64End);
                pstChnInfo->stDebug.u64TrigToDoneTime[s32ViewId][index] = _mi_ldc_time_diff(u64Start, u64End);
            }
            u32ViewStart = stViewTime.nSec * 1000000 + stViewTime.nNanoSec / 1000;
            CamOsGetMonotonicTime(&stViewTime);
            u32ViewEnd = stViewTime.nSec * 1000000 + stViewTime.nNanoSec / 1000;
            pstChnInfo->stDebug.u64ViewTime[s32ViewId] = _mi_ldc_time_diff(u32ViewStart, u32ViewEnd);
        }
    }

__exit_func:
    CamOsMemRelease(pstParam);

    return s32Ret;
}

MI_S32 LDC_DBG_DEBUGGetFileSize(char *pName)
{
    MI_S32 s32Size;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDONLY, 0644) != CAM_FS_OK)
    {
        DBG_ERR(2119, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    s32Size = CamFsSeek(tFd, 0, SEEK_END);
    CamFsClose(tFd);

    return s32Size;
}

MI_S32 LDC_DBG_DEBUGReadFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDWR | O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(2135, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    CamFsSeek(tFd, u32Offset, SEEK_SET);

    if (CamFsRead(tFd, pBuf, u32Len) < u32Len)
    {
        DBG_ERR(2143, "CamFsRead %s failed\n", pName);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_func;
    }

    LDC_INFO(2149, "read file(%s) v1 ok ..............[len:%d]", pName, u32Len);

__exit_func:
    CamFsClose(tFd);

    return s32Ret;
}

MI_S32 LDC_DBG_DEBUGWriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDWR | O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(2165, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    CamFsSeek(tFd, u32Offset, SEEK_SET);

    if (CamFsWrite(tFd, pBuf, u32Len) != u32Len)
    {
        DBG_ERR(2173, "CamFsWrite %s failed\n", pName);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_func;
    }

    DBG_WRN(2179, "read file(%s) v1 ok ..............[len:%d]\n", pName, u32Len);

__exit_func:
    CamFsClose(tFd);

    return s32Ret;
}


static void mi_ldc_DebugWriteTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    char as8FileName[256] = {0};
    void *pBuffer;
    MI_U32 u32BuffSize;
    MI_U32 u32Stride;
    MI_U16 u16Height;
    MI_SYS_PixelFormat_e ePixel;

    if (!pstOutputTask->pastOutputPortBufInfo[0] || !pstChnInfo)
    {
        DBG_WRN(2295, "DumpTask Failed: chn 0x%x outTask 0x%x\n", pstChnInfo, pstOutputTask);
        return;
    }

    u32BuffSize = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize;
    u32Stride = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32Stride[0];
    u16Height = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Height;
    ePixel = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePixelFormat;

    pBuffer = mi_sys_Vmap(pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
    sprintf(as8FileName, "%s/ldc_chn%d_%dx%d_pixel_%d_%llu.yuv", pstChnInfo->stDebug.s8DumpOutStrmPath, pstChnInfo->u32ChnId,
            u32Stride, u16Height, ePixel, pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);

    LDC_DBG_DEBUGWriteFile(as8FileName, pBuffer, u32BuffSize, 0);
    mi_ldc_MiSysUnVmap(pBuffer, u32BuffSize);
}



void _MI_LDC_ISR_Proc(MI_U32 nIrq, void *data)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)data;
    MHAL_LDC_DEV_HANDLE hHandle = pstDevInfo->hLdcHandle;
    MI_S32 ret;

    ret = MHAL_LDC_IsrProc(hHandle);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2324, "Mhal Isr Trigger Failed, ret:%d\n", ret);
        return;
    }

    pstDevInfo->u32IsrCnt++;
    pstDevInfo->u32BlockDoneCnt++;

    LDC_GET_TIME_US(pstDevInfo->u64IsrDoneTime);
    if (!pstDevInfo->pstLdcCmdQInf)
    {
        pstDevInfo->bIsrTrigger = TRUE;
        CamOsTcondSignal(&pstDevInfo->stCompletion);
    }

    if (pstDevInfo->u32BlockDoneCnt >= pstDevInfo->u32LdcTotalBlkNum)
    {
        pstDevInfo->u32BlockDoneCnt = 0;
        pstDevInfo->u32FrameDoneCnt++;

        if (pstDevInfo->hDevSysHandle)
        {
            mi_sys_NotifyWakeupISREvent(pstDevInfo->hDevSysHandle, 0);
        }
        else if (_LdcISR_CallBk_Func.pfnCallBk)
        {
            _LdcISR_CallBk_Func.pfnCallBk(TRUE);
        }
    }
}

static inline MI_U16 _MI_LDC_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;
    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);
    return u16Value;
}

static inline MI_BOOL _MI_LDC_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    if (u16ReadFence >= u16SwFence)
        return ((MI_U32)(u16ReadFence - u16SwFence) <= 0x7FFF) ? TRUE : FALSE;

    return ((MI_U32)(u16ReadFence + 0x10000 - u16SwFence) <= 0x7FFF) ? TRUE : FALSE;
}

#define LDC_HOLD_BUF_DEC(line, p)                       \
    do                                                  \
    {                                                   \
        if ((p)->u8HoldBufferCnt)                       \
            (p)->u8HoldBufferCnt--;                     \
        else                                            \
        {                                               \
            DBG_ERR(line, "HOLD BUF CNT err \n");       \
            (p)->u8HoldBufferCnt = 0;                   \
        }                                               \
    } while (0)

mi_sys_TaskPrepareRes_e _MI_LDC_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                  mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ViewId;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_SYS_WindowRect_t stConfig = {0};
    MI_U16 u16AlignW = 0, u16AlignH = 0;

    MI_SYS_BUG_ON(2378, !pstBufConfig);
    MI_SYS_BUG_ON(2379, !pstInputTask);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2384, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    LDC_CHN_RLOCK(2388, pstChnInfo);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0]
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME || !pstChnInfo->bCreated
        || pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START || pstChnInfo->bNeedDropTask == TRUE)
    {
        LDC_KMSG(2396, "maxinputnum %d, inputbufinfo 0x%x buftype:%d chnstatus:%d drop:%d", pstInputTask->u32MaxValidInputPortNum,
                 pstInputTask->pastInputPortBufInfo[0], pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnInfo->eStatus,
                 pstChnInfo->bNeedDropTask);
        pstChnInfo->bNeedDropTask = FALSE;
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto __exit_unlock;
    }

    if (!pstMHALCMDQ)
    {
        if (CamOsAtomicRead(&pstChnInfo->stAtomTask) > 0)
        {
            LDC_KMSG(2412, "riu mode atom %d drop task ", CamOsAtomicRead(&pstChnInfo->stAtomTask));
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
            goto __exit_unlock;
        }
    }

    LDC_CHN_VLOCK(2418, pstChnInfo);
    stConfig.u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
    stConfig.u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;

    pstLdcViewRes = MI_LDC_GetAndSetViewResByConfig(pstChnInfo, stConfig, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    if (!pstLdcViewRes)
    {
        DBG_ERR(2426, "failed to get view res\n");
        LDC_CHN_VUNLOCK(2427, pstChnInfo);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto __exit_unlock;
    }

    if (mi_ldc_eptz_getAlignInfo(&pstLdcViewRes->stEptzPara, &u16AlignW, &u16AlignH) != MI_SUCCESS)
    {
        DBG_ERR(2434, "failed to get align info\n");
        LDC_CHN_VUNLOCK(2435, pstChnInfo);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto __exit_unlock;
    }

    if (!pstMHALCMDQ)
    {
        MI_U32 u32LdcTotalBlkNum = 0;

        for (u8ViewId = 0; u8ViewId < MI_LDC_MAX_VIEW_NUM; u8ViewId++)
        {
            MI_LDC_BIN_Config_t *pstViewInfo = pstLdcViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo.pVirAddr;

            if (pstViewInfo)
            {
                u32LdcTotalBlkNum += pstViewInfo->stHeader.u32NumRuns;
            }
        }
        pstDevInfo->u32LdcTotalBlkNum = u32LdcTotalBlkNum;
    }
    LDC_CHN_VUNLOCK(2453, pstChnInfo);

    pstChnInfo->u64GetInputBufferCnt++;
    pstChnInfo->u8HoldBufferCnt++;
    pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode =
        pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = ALIGN_UP(pstChnInfo->stOutPortInfo[0].stPortMode.u16Width, u16AlignW);
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = ALIGN_UP(pstChnInfo->stOutPortInfo[0].stPortMode.u16Height, u16AlignH);
    pstBufConfig->bSupportInplaceProcess[0] = FALSE;
    pstBufConfig->bNeedAllocOutputBuf[0] = TRUE;

    LDC_INFO(2467, "port %d, width %d, height %d, pixel %d ", 0, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width,
             pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height,
             pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat);

    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

__exit_unlock:
    LDC_CHN_RUNLOCK(2474, pstChnInfo);

    return ePrePareTaskStatus;
}

static inline mi_sys_ChnInputTaskInfo_t *mi_ldc_DebugGetInputTask(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 s32Ret;
    MI_SYS_BufInfo_t *pstSrcBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_SYS_BufInfo_t *pstDstBufInfo = pstChnInfo->stDebug.pstInBufInfo;
    mi_sys_ChnInputTaskInfo_t *pstPrePareInputTask = pstChnInfo->stDebug.pstInputTask;

    if (pstChnInfo->stDebug.s32LoopBufCnt <= 0 || pstChnInfo->stDebug.s32LoopCurCnt >= pstChnInfo->stDebug.s32LoopBufCnt)
        return pstInputTask;

    if (!pstDstBufInfo)
    {
        pstDstBufInfo = CamOsMemAlloc(sizeof(MI_SYS_BufInfo_t));
        if (!pstDstBufInfo)
            goto __exit_func;

        pstPrePareInputTask = CamOsMemAlloc(sizeof(mi_sys_ChnInputTaskInfo_t));
        if (!pstPrePareInputTask)
            goto __exit_func;

        pstChnInfo->stDebug.u32BufSize = pstSrcBufInfo->stFrameData.u32BufSize;
        s32Ret = mi_Ldc_MiSysMemAlloc(pstChnInfo, "ldc-loopbuf", &pstChnInfo->stDebug.pVirAddr[0], &pstChnInfo->stDebug.phyAddr[0],
                                      pstChnInfo->stDebug.u32BufSize, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2215, "Failed to Malloc Buf\n\n");
            goto __exit_func;
        }

        pstChnInfo->stDebug.phyAddr[1] =
            pstChnInfo->stDebug.phyAddr[0] + pstSrcBufInfo->stFrameData.u32Stride[0] * pstSrcBufInfo->stFrameData.u16Height;
        pstChnInfo->stDebug.pVirAddr[1] =
            pstChnInfo->stDebug.pVirAddr[0] + pstSrcBufInfo->stFrameData.u32Stride[0] * pstSrcBufInfo->stFrameData.u16Height;

        mi_sys_MemcpyPa(pstChnInfo->stDebug.phyAddr[0], pstSrcBufInfo->stFrameData.phyAddr[0], pstSrcBufInfo->stFrameData.u32BufSize);

        pstChnInfo->stDebug.pstInBufInfo = pstDstBufInfo;
        pstChnInfo->stDebug.pstInputTask = pstPrePareInputTask;
    }

    memcpy(pstDstBufInfo, pstSrcBufInfo, sizeof(MI_SYS_BufInfo_t));
    pstDstBufInfo->stFrameData.phyAddr[0] = pstChnInfo->stDebug.phyAddr[0];
    pstDstBufInfo->stFrameData.phyAddr[1] = pstChnInfo->stDebug.phyAddr[1];
    pstDstBufInfo->stFrameData.pVirAddr[0] = pstChnInfo->stDebug.pVirAddr[0];
    pstDstBufInfo->stFrameData.pVirAddr[1] = pstChnInfo->stDebug.pVirAddr[1];

    memcpy(pstPrePareInputTask, pstInputTask, sizeof(mi_sys_ChnInputTaskInfo_t));
    pstPrePareInputTask->pastInputPortBufInfo[0] = pstDstBufInfo;

    pstChnInfo->stDebug.s32LoopCurCnt++;

    return pstPrePareInputTask;

__exit_func:
    if (pstDstBufInfo)
        CamOsMemRelease(pstDstBufInfo);

    if (pstPrePareInputTask)
        CamOsMemRelease(pstPrePareInputTask);

    return pstInputTask;
}

static MI_S32 mi_ldc_DebugPutInputTask(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_BOOL bDeInit)
{
    if (!pstChnInfo->stDebug.u32BufSize)
        return MI_SUCCESS;

    if (pstChnInfo->stDebug.s32LoopCurCnt >= pstChnInfo->stDebug.s32LoopBufCnt || bDeInit)
    {
        if (pstChnInfo->stDebug.phyAddr[0])
        {
            mi_Ldc_MiSysMemFree(pstChnInfo, pstChnInfo->stDebug.pVirAddr[0], pstChnInfo->stDebug.phyAddr[0],
                                pstChnInfo->stDebug.u32BufSize, FALSE);
            memset(pstChnInfo->stDebug.pVirAddr, 0, sizeof(pstChnInfo->stDebug.pVirAddr));
            memset(pstChnInfo->stDebug.phyAddr, 0, sizeof(pstChnInfo->stDebug.phyAddr));
            pstChnInfo->stDebug.u32BufSize = 0;
        }

        if (pstChnInfo->stDebug.pstInputTask)
        {
            CamOsMemRelease(pstChnInfo->stDebug.pstInputTask);
            pstChnInfo->stDebug.pstInputTask = NULL;
        }

        if (pstChnInfo->stDebug.pstInBufInfo)
        {
            CamOsMemRelease(pstChnInfo->stDebug.pstInBufInfo);
            pstChnInfo->stDebug.pstInBufInfo = NULL;
        }

        pstChnInfo->stDebug.s32LoopCurCnt = 0;
    }

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e _MI_LDC_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_TaskInfo_t stLdcTaskInfo;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DROP;
    mi_sys_ChnInputTaskInfo_t *pstPrePareInputTask = NULL;

    LDC_FLOW(2488, "");

    MI_SYS_BUG_ON(2490, !pstInputTask);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2495, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    LDC_CHN_RLOCK(2499, pstChnInfo);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0]
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME || !pstOutputTask
        || !pstChnInfo->bCreated || pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
    {
        LDC_KMSG(2507, "maxValidinputNum %d, inputbufferinfo 0x%x, buftype %d pstOutputTask:%llx chnstatus:%d",
                 pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0],
                 pstInputTask->pastInputPortBufInfo[0]->eBufType, pstOutputTask, pstChnInfo->eStatus);
        LDC_HOLD_BUF_DEC(2514, pstChnInfo);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    MI_SYS_BUG_ON(2520, pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0] && pstOutputTask->pastOutputPortBufInfo[0]);

    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt++;
    }
    else
    {
        pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt++;
        LDC_HOLD_BUF_DEC(2534, pstChnInfo);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    pstChnInfo->u64GetInputBufferTodoCnt++;
    pstChnInfo->stSrcWin.u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
    pstChnInfo->stSrcWin.u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
    pstChnInfo->stSrcWin.ePixelFormat = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat;
    pstChnInfo->stSrcWin.u32Stride[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[0];
    pstDevInfo->pstLdcCmdQInf = pstMHALCMDQ;

    stLdcTaskInfo.u32TaskIsrCnt = pstDevInfo->u32FrameDoneCnt;
    mi_ldc_trace_time(&pstChnInfo->stDebug.stFrameDoneTime, FALSE);

    pstChnInfo->last_jiffies = jiffies;
    pstOutputTask->pOutputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevInfo->stTaskInfoMemCach);
    pstInputTask->pInputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevInfo->stTaskInfoMemCach);

    if (pstOutputTask->pOutputTaskDrvPrivData && pstInputTask->pInputTaskDrvPrivData)
    {
        *(MI_LDC_IMPL_TaskInfo_t *)pstOutputTask->pOutputTaskDrvPrivData = stLdcTaskInfo;
        *(MI_LDC_IMPL_TaskInfo_t *)pstInputTask->pInputTaskDrvPrivData = stLdcTaskInfo;
    }
    else
    {
        DBG_ERR(2560, "memcache alloc fail \n");
    }

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 2563, "process start buf: 0x%x pts:%llu", pstInputTask->pastInputPortBufInfo[0],
              pstInputTask->pastInputPortBufInfo[0]->u64Pts);

    pstPrePareInputTask = mi_ldc_DebugGetInputTask(pstChnInfo, pstInputTask);

    s32Ret = mi_ldc_Process(pstDevInfo, pstPrePareInputTask, pstOutputTask, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    if (s32Ret != MI_SUCCESS)
    {
        MI_BOOL bIdleVal = FALSE;
        MI_U16 u16cnt;

        if (s32Ret == MI_ERR_LDC_BUSY)
        {
            LDC_HOLD_BUF_DEC(2581, pstChnInfo);
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto __exit_unlock;
        }

        DBG_ERR(2586, "kick fail \n");
        if (pstMHALCMDQ)
        {
            u16cnt = 31;
            do
            {
                u16cnt--;
                pstMHALCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstMHALCMDQ, &bIdleVal);
                CamOsMsSleep(1);
                if (u16cnt == 0)
                {
                    DBG_ERR(2595, "kick fail,wait cmdq idle 30ms reset engine\n");
                    break;
                }
            } while (!bIdleVal);

            if (bIdleVal == TRUE)
            {
                DBG_WRN(2602, "kick fail reset cmdq engine\n");
                if (pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ) != MI_SUCCESS)
                {
                    DBG_ERR(2605, "reset cmdq Fail \n");
                    MI_SYS_BUG(2606);
                }
            }
        }

        CamOsAtomicDecReturn(&pstChnInfo->stAtomTask);
        LDC_HOLD_BUF_DEC(2613, pstChnInfo);
        DBG_WRN(2614, "channel %d, drop task\n", pstInputTask->u32ChnId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }
    else
    {
        CamOsAtomicIncReturn(&pstChnInfo->stAtomTask);
        eTaskStatus = E_MI_SYS_TASK_RUNING;
    }

__exit_unlock:
    LDC_FLOW(2623, "");
    LDC_CHN_RUNLOCK(2625, pstChnInfo);

    return eTaskStatus;
}

MI_S32 _MI_LDC_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    LDC_FLOW(2632, "");

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e _MI_LDC_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_TaskInfo_t *pstLdcInputTaskInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_U64 u64CheckOutputTaskTime;
    CamOsTimespec_t stTime;

    LDC_FLOW(2644, "");

    MI_SYS_BUG_ON(2646, !pstInputTask);
    MI_SYS_BUG_ON(2647, !pstInputTask->pInputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2652, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DONE;
    }

    CamOsGetMonotonicTime(&stTime);

    LDC_CHN_RLOCK(2658, pstChnInfo);
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_LDC_IMPL_ReadFence(pstMHALCMDQ);

        if (_MI_LDC_IMPL_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence))
            eStatus = E_MI_SYS_TASK_DONE;
        else
            eStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        pstLdcInputTaskInfo = (MI_LDC_IMPL_TaskInfo_t *)pstInputTask->pInputTaskDrvPrivData;

        if (_mi_ldc_time_diff(pstChnInfo->last_jiffies, jiffies) > SSTAR_CONFIG_HZ * 2)
        {
            LDC_KMSG(2675, "LDC NO ISR for more than 2 seconds!!!, force drop input task.");
        }

        if (pstLdcInputTaskInfo->u32TaskIsrCnt != pstDevInfo->u32FrameDoneCnt)
            eStatus = E_MI_SYS_TASK_DONE;
        else
            eStatus = E_MI_SYS_TASK_RUNING;
    }

    LDC_FLOW(2684, "");

    if (eStatus != E_MI_SYS_TASK_DONE)
    {
        u64CheckOutputTaskTime = (MI_U64)stTime.nSec * 1000000 + stTime.nNanoSec / 1000;
        if (MI_LDC_ABS_DIFF(u64CheckOutputTaskTime, pstDevInfo->u64IsrDoneTime) > 33000 &&
            MI_LDC_ABS_DIFF(pstDevInfo->u64IsrDoneTime, pstChnInfo->u64ReTrigTime) > 33000)
        {
            LDC_INFO(2690, "LDC ReTrig Isr:[%llu] Retri:[%llu].", MI_LDC_ABS_DIFF(u64CheckOutputTaskTime, pstDevInfo->u64IsrDoneTime),
                     MI_LDC_ABS_DIFF(u64CheckOutputTaskTime, pstChnInfo->u64ReTrigTime));
            MHAL_LDC_ReTrigger(pstChnInfo->hLdcInst);
            pstChnInfo->stOutPortInfo[0].u64OverTimeCnt++;
            pstChnInfo->bNeedDropTask = TRUE;
            LDC_GET_TIME_US(pstChnInfo->u64ReTrigTime);
        }
    }

    LDC_CHN_RUNLOCK(2700, pstChnInfo);

    return eStatus;
}

mi_sys_TaskStatus_e _MI_LDC_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_FLOW(2710, "");

    MI_SYS_BUG_ON(2712, !pstInputTask);
    MI_SYS_BUG_ON(2713, !pstInputTask->pInputTaskDrvPrivData);

    CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstInputTask->pInputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2720, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DONE;
    }

    LDC_CHN_RLOCK(2724, pstChnInfo);
    mi_ldc_DebugPutInputTask(pstChnInfo, FALSE);
    LDC_CHN_RUNLOCK(2726, pstChnInfo);

    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e _MI_LDC_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                              MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_TaskInfo_t *pLdcOutTaskInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    LDC_FLOW(2737, "");

    MI_SYS_BUG_ON(2739, !pstOutputTask);
    MI_SYS_BUG_ON(2740, !pstOutputTask->pOutputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2745, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    LDC_CHN_RLOCK(2749, pstChnInfo);
    if (!pstChnInfo->bCreated)
    {
        DBG_WRN(2752, "channel %d have destroyed, drop task\n", pstOutputTask->u32ChnId);
        LDC_HOLD_BUF_DEC(2753, pstChnInfo);
        eStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_LDC_IMPL_ReadFence(pstMHALCMDQ);

        if (!_MI_LDC_IMPL_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence))
        {
            eStatus = E_MI_SYS_TASK_RUNING;
            goto __exit_unlock;
        }
        LDC_KMSG(2765, "readfence %d, swfence %d, framedone cnt %d, isrcnt %d .", u16ReadFence, pstOutputTask->u16TaskFence,
                 pstDevInfo->u32FrameDoneCnt, pstDevInfo->u32IsrCnt);
    }
    else
    {
        pLdcOutTaskInfo = (MI_LDC_IMPL_TaskInfo_t *)pstOutputTask->pOutputTaskDrvPrivData;

        if (_mi_ldc_time_diff(pstChnInfo->last_jiffies, jiffies) > SSTAR_CONFIG_HZ * 2)
        {
            LDC_KMSG(2777, "LDC NO ISR for more than 2 seconds!!!, force drop input task.");
        }

        if (pLdcOutTaskInfo->u32TaskIsrCnt == pstDevInfo->u32FrameDoneCnt)
        {
            eStatus = E_MI_SYS_TASK_RUNING;
            goto __exit_unlock;
        }
    }

    mi_ldc_trace_time(&pstChnInfo->stDebug.stLdcDoneTime, TRUE);
    eStatus = E_MI_SYS_TASK_DONE;

__exit_unlock:
    LDC_FLOW(2790, "");
    LDC_CHN_RUNLOCK(2792, pstChnInfo);

    return eStatus;
}

static MI_S32 _MI_LDC_AlphaBlending(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_S32 ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
    MVE_SRC_IMAGE_S src0;
    MVE_DST_IMAGE_S dst0;
    MI_U8 *pVirBufferPoint[2];
    MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;
    MI_LDC_IMPL_StitchInfo_t *pstStitchInfo = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    memset(&src0, 0, sizeof(MVE_SRC_IMAGE_S));
    memset(&dst0, 0, sizeof(MVE_DST_IMAGE_S));

    if (pstFrameData->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(2812, "output pixel %d no support, only support yuv420nv12 blending\n", pstFrameData->ePixelFormat);
        return ret;
    }

    pVirBufferPoint[0] = mi_sys_Vmap(pstFrameData->phyAddr[0], pstFrameData->u32BufSize, TRUE);
    pVirBufferPoint[1] = pVirBufferPoint[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height;

    src0.enType = MVE_IMAGE_TYPE_YUV420SP;
    pstStitchInfo = (MI_LDC_IMPL_StitchInfo_t *)pstViewRes->stLdcViewInfo[3].stLdcViewBinInfo.pVirAddr;
    if (pstStitchInfo)
    {
        MI_LDC_IMPL_StitchLayout_t *pstLayout = &pstStitchInfo->stLayout;
        MI_S32 s32Offset, s32Offset2, s32Length;
        MI_S32 i;

        if (pstStitchInfo->s16Mode != MI_LDC_STITCH_INFO_MODE)
        {
            DBG_ERR(2828, "no support blending mode:0x%x", pstStitchInfo->s16Mode);
            return ret;
        }

        s32Offset = pstLayout->stView[23].x - (pstLayout->stView[0].x + pstLayout->stView[0].width)
                    + pstLayout->stView[pstLayout->view_total + 1].width + (pstLayout->stView[23].width - pstLayout->total_width) / 2;
        s32Length = pstLayout->stView[pstLayout->view_total + 1].width - pstLayout->total_width - s32Offset;
        s32Offset2 = s32Offset + pstLayout->stView[1].x - pstLayout->stView[2].width;
        s32Offset += pstLayout->stView[2].x;

        src0.pu8Addr[0] = pVirBufferPoint[0] + s32Offset;
        src0.pu8Addr[1] = pVirBufferPoint[1] + s32Offset;
        src0.u16Stride[0] = src0.u16Stride[1] = pstLayout->stView[2].x + pstLayout->stView[2].width;
        src0.u16Width = pstLayout->total_width;
        src0.u16Height = pstLayout->stView[23].height;

        dst0.enType = MVE_IMAGE_TYPE_YUV420SP;
        dst0.pu8Addr[0] = pVirBufferPoint[0] + s32Offset2;
        dst0.pu8Addr[1] = pVirBufferPoint[1] + s32Offset2;
        dst0.u16Stride[0] = dst0.u16Stride[1] = src0.u16Stride[0];
        dst0.u16Width = src0.u16Width;
        dst0.u16Height = src0.u16Height;

        MVE_SAFE_CALL(ret = MI_MVE_AlphaBlending(pstChnInfo->stLdcBlendingInfo.hMve, &src0, &dst0, &pstChnInfo->stLdcBlendingInfo.alpha0,
                                                 &dst0, 1));
        if (ret != MI_MVE_RET_SUCCESS)
            DBG_ERR(2872, "MI_MVE_AlphaBlending() return ERROR 0x%X\n", ret);

        for (i = 0; i < pstViewRes->stLdcViewInfo[2].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16Height; i++)
            memcpy(dst0.pu8Addr[0] + src0.u16Stride[0] * i + pstLayout->total_width,
                   src0.pu8Addr[0] + src0.u16Stride[0] * i + pstLayout->total_width, s32Length);
        for (i = 0; i < pstViewRes->stLdcViewInfo[2].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16Height / 2; i++)
            memcpy(dst0.pu8Addr[1] + src0.u16Stride[0] * i + pstLayout->total_width,
                   src0.pu8Addr[1] + src0.u16Stride[0] * i + pstLayout->total_width, s32Length);
    }
    else
    {
        pstLdcViewBin = pstViewRes->stLdcViewInfo[2].stLdcViewBinInfo.pVirAddr;
        src0.pu8Addr[0] = pVirBufferPoint[0] + pstLdcViewBin->stHeader.stLdcOutputImage.u16StartX;
        src0.pu8Addr[1] = pVirBufferPoint[1] + pstLdcViewBin->stHeader.stLdcOutputImage.u16StartX;
        src0.u16Width = pstLdcViewBin->stHeader.stLdcOutputImage.u16Width;
        src0.u16Height = pstLdcViewBin->stHeader.stLdcOutputImage.u16Height;
        src0.u16Stride[0] = src0.u16Stride[1] = pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr->stHeader.stSclOutImage.u16Width;

        dst0.enType = MVE_IMAGE_TYPE_YUV420SP;
        dst0.pu8Addr[0] = pVirBufferPoint[0]
                          + (pstViewRes->stLdcViewInfo[1].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16StartX - src0.u16Width);
        dst0.pu8Addr[1] = pVirBufferPoint[1]
                          + (pstViewRes->stLdcViewInfo[1].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16StartX - src0.u16Width);
        dst0.u16Stride[0] = dst0.u16Stride[1] = src0.u16Stride[0];
        dst0.u16Width = src0.u16Width;
        dst0.u16Height = src0.u16Height;

        MVE_SAFE_CALL(ret = MI_MVE_AlphaBlending(pstChnInfo->stLdcBlendingInfo.hMve, &src0, &dst0, &pstChnInfo->stLdcBlendingInfo.alpha0,
                                                 &dst0, 1));
        if (ret != MI_MVE_RET_SUCCESS)
            DBG_ERR(2911, "MI_MVE_AlphaBlending() return ERROR 0x%X\n", ret);
    }

    pstFrameData->stContentCropWindow.u16X = 0;
    pstFrameData->stContentCropWindow.u16Y = 0;
    pstFrameData->stContentCropWindow.u16Width =
        pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16Width
        + pstViewRes->stLdcViewInfo[1].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16Width;
    pstFrameData->stContentCropWindow.u16Height =
        pstViewRes->stLdcViewInfo[1].stLdcViewBinInfo.pVirAddr->stHeader.stLdcOutputImage.u16Height;

    mi_ldc_MiSysUnVmap(pVirBufferPoint[0], pstFrameData->u32BufSize);

    return ret;
}

mi_sys_TaskStatus_e _MI_LDC_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    LDC_FLOW(2936, "");

    MI_SYS_BUG_ON(2938, !pstOutputTask);
    MI_SYS_BUG_ON(2939, !pstOutputTask->pOutputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2943, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
        CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);
        return E_MI_SYS_TASK_DONE;
    }

    LDC_CHN_RLOCK(2948, pstChnInfo);
    MI_SYS_BUG_ON(2950, CamOsAtomicRead(&pstChnInfo->stAtomTask) == 0);
    CamOsAtomicDecReturn(&pstChnInfo->stAtomTask);

    if (pstDevInfo->hDevSysHandle)
    {
        MI_RGN_ChnPort_t stRgnChnPort;

        stRgnChnPort.eModId = E_MI_RGN_MODID_LDC;
        stRgnChnPort.s32DevId = pstDevInfo->u32DevId;
        stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
        stRgnChnPort.s32OutputPortId = 0;
        if (mi_rgn_NotifyFrameDone(&stRgnChnPort) != MI_SUCCESS)
            DBG_ERR(2964, " mi_rgn_LdcNotifyFenceDone failed.\n");
    }

    if (pstChnInfo->stDebug.s32DumpOutStrmCnt)
    {
        mi_ldc_DebugWriteTaskFile(pstChnInfo, pstOutputTask);
        pstChnInfo->stDebug.s32DumpOutStrmCnt--;
    }

    mi_ldc_trace_time(&pstChnInfo->stDebug.stFrameDoneTime, TRUE);

    CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);

    _MI_LDC_IMPL_DebugGetBufCnt(pstChnInfo, pstOutputTask);

    LDC_HOLD_BUF_DEC(2981, pstChnInfo);
    pstViewRes = MI_LDC_GetViewResByPts(pstChnInfo, pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);
    if (pstViewRes
        && (((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader.stPreHeader.mode == LDC_MODE_STITCH
            || ((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH))
    {
        mi_ldc_trace_time(&pstChnInfo->stDebug.stBlendingTime, FALSE);
        _MI_LDC_AlphaBlending(pstDevInfo, pstOutputTask, pstViewRes);
        mi_ldc_trace_time(&pstChnInfo->stDebug.stBlendingTime, TRUE);
    }

    MI_LDC_UpdateViewResScore(pstChnInfo, pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);

    LDC_FLOW(2992, "");
    LDC_CHN_RUNLOCK(2993, pstChnInfo);

    return E_MI_SYS_TASK_DONE;
}

MI_BOOL MI_LDC_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return TRUE;
}

MI_S32 _MI_LDC_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_SYS_BUG_ON(3005, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_LDC_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                         mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                         void *pUsrData)
{
    MI_SYS_BUG_ON(3014, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_LDC_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3024, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurInputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3026, "Chn %d, overrange >= %d\n", pstChnCurInputPort->u32ChnId, MI_LDC_MAX_INPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }
    s32Ret = (pstChnCurInputPort->eModId != E_MI_MODULE_ID_LDC);

    return s32Ret;
}

MI_S32 _MI_LDC_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3043, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurInputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3045, "Chn %d, overrange >= %d\n", pstChnCurInputPort->u32ChnId, MI_LDC_MAX_INPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }
    s32Ret = (pstChnCurInputPort->eModId != E_MI_MODULE_ID_LDC);

    return s32Ret;
}

MI_S32 _MI_LDC_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3063, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurOutputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3065, "Chn %d, overrange >= %d\n", pstChnCurOutputPort->u32ChnId, MI_LDC_MAX_OUTPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
    {
        return (pstChnCurOutputPort->u32PortId >= MI_LDC_MAX_OUTPUTPORT_NUM);
    }

    return 1;
}

MI_S32 _MI_LDC_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                              mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3084, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurOutputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3086, "Chn %d, overrange >= %d\n", pstChnCurOutputPort->u32ChnId, MI_LDC_MAX_OUTPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
    {
        return (pstChnCurOutputPort->u32PortId >= MI_LDC_MAX_OUTPUTPORT_NUM);
    }

    return 1;
}

#define LDC_SET_CFG_RETRY_CNT 100

MI_S32 MI_LDC_IMPL_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pConfigAddr, MI_U32 u32ConfigSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_Config_t stCfg = {0};
    MI_S32 s32RetryCnt;

    LDC_ENTER(3114, "Devid %d, chnid %d", devId, chnId);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3119, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
    stCfg.pCfgAddr = pConfigAddr;
    stCfg.u32CfgSize = u32ConfigSize;
retry:
    LDC_CHN_WLOCK(3126, pstChnInfo);

    s32Ret = MI_LDC_UpdateViewRes(pstChnInfo, &stCfg, 1, TRUE);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(3131, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3136, "Failed to Set Config Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }

    LDC_CHN_WUNLOCK(3142, pstChnInfo);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_Config_t *pstCfg, MI_U32 u32CfgNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_S32 s32RetryCnt;

    LDC_ENTER(3154, "Devid %d, chnid %d", devId, chnId);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3159, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
retry:
    LDC_CHN_WLOCK(3164, pstChnInfo);

    s32Ret = MI_LDC_UpdateViewRes(pstChnInfo, pstCfg, u32CfgNum, FALSE);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(3169, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3174, "Set Config ERR,Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }

    LDC_CHN_WUNLOCK(3180, pstChnInfo);

    return s32Ret;
}

#define LDC_FREE_ATTR_BUF(addr, size)       \
    do                                      \
    {                                       \
        if ((addr) && (size))               \
        {                                   \
            CamOsMemRelease(addr);          \
            (addr) = NULL;                  \
            (size) = 0;                     \
        }                                   \
    } while (0)

#define LDC_COPY_ATTR_BUF(line, dst, dstsize, src, srcsize)                 \
    do                                                                      \
    {                                                                       \
        if ((src) && (srcsize))                                             \
        {                                                                   \
            dst = CamOsMemAlloc(srcsize);                                   \
            if (!dst)                                                       \
            {                                                               \
                DBG_ERR(line, "failed to malloc: " #dst "\n");              \
                s32Ret = MI_ERR_LDC_NOMEM;                                  \
                goto __exit_func;                                           \
            }                                                               \
            mi_ldc_Memcpy(dst, src, srcsize);                               \
            dstsize = srcsize;                                              \
        }                                                                   \
        else                                                                \
        {                                                                   \
            LDC_INFO(line, "Invalid args: 0x%x %d", src, srcsize);          \
            goto __exit_func;                                               \
        }                                                                   \
    } while (0)

static MI_S32 mi_ldc_SetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_ChnAttr_t *pstChnAttr, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_DisplacementMapInfo_t *pstDispMapInfo = NULL;
    MI_LDC_SensorCalibInfo_t *pstCalibInfo = NULL;
    void *pConfigAddr = NULL;
    MI_U32 u32ConfigSize = 0;

    if (!pstChnInfo || (!pstChnAttr && !pstChnParam))
    {
        DBG_ERR(3224, "Invalid Param: 0x%x 0x%x 0x%x\n", pstChnInfo, pstChnAttr, pstChnParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (pstChnAttr)
    {
        pstChnInfo->stChnAttr.eMode = pstChnAttr->eMode;
        if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_LUT)
            return s32Ret;

        if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
        {
            if (pstChnAttr->u16UserSliceNum == 0 || pstChnAttr->u16UserSliceNum > MI_LDC_MAX_VIEW_NUM)
            {
                DBG_ERR(3239, "Invalid SliceNum:%d \n", pstChnAttr->u16UserSliceNum);
                return MI_ERR_LDC_ILLEGAL_PARAM;
            }

            if (pstChnAttr->bUseProjection3x3Matrix)
            {
                memcpy(pstChnInfo->stChnAttr.as32Projection3x3Matrix, pstChnAttr->as32Projection3x3Matrix,
                       sizeof(pstChnAttr->as32Projection3x3Matrix));
                LDC_INFO(3257, "as32Projection3x3Matrix : %d %d %d %d %d %d %d %d %d\n", pstChnAttr->as32Projection3x3Matrix[0],
                         pstChnAttr->as32Projection3x3Matrix[1], pstChnAttr->as32Projection3x3Matrix[2],
                         pstChnAttr->as32Projection3x3Matrix[3], pstChnAttr->as32Projection3x3Matrix[4],
                         pstChnAttr->as32Projection3x3Matrix[5], pstChnAttr->as32Projection3x3Matrix[6],
                         pstChnAttr->as32Projection3x3Matrix[7], pstChnAttr->as32Projection3x3Matrix[8]);
            }
            pstChnInfo->stChnAttr.bBypass = pstChnAttr->bBypass;
            pstChnInfo->stChnAttr.bUseProjection3x3Matrix = pstChnAttr->bUseProjection3x3Matrix;
            pstChnInfo->stChnAttr.u16UserSliceNum = pstChnAttr->u16UserSliceNum;
            pstChnInfo->stChnAttr.u32FocalLengthX = pstChnAttr->u32FocalLengthX;
            pstChnInfo->stChnAttr.u32FocalLengthY = pstChnAttr->u32FocalLengthY;
            pstChnInfo->stDebug.bUseHardEIS = FALSE;
        }

        pstChnInfo->stChnAttr.eInfoType = pstChnAttr->eInfoType;
        pstDispMapInfo = &pstChnAttr->stDispMapInfo;
        pstCalibInfo = &pstChnAttr->stCalibInfo;
        pConfigAddr = pstChnAttr->pConfigAddr;
        u32ConfigSize = pstChnAttr->u32ConfigSize;
    }
    else
    {
        if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_LUT)
            return s32Ret;

        if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
        {
            if (pstChnInfo->stChnAttr.u16UserSliceNum == 0 || pstChnInfo->stChnAttr.u16UserSliceNum > MI_LDC_MAX_VIEW_NUM)
            {
                DBG_ERR(3298, "Invalid SliceNum:%d \n", pstChnInfo->stChnAttr.u16UserSliceNum);
                return MI_ERR_LDC_ILLEGAL_PARAM;
            }

            if (pstChnParam->bUseProjection3x3Matrix)
                memcpy(pstChnInfo->stChnAttr.as32Projection3x3Matrix, pstChnParam->as32Projection3x3Matrix,
                       sizeof(pstChnParam->as32Projection3x3Matrix));
            pstChnInfo->stChnAttr.bBypass = pstChnParam->bBypass;
            pstChnInfo->stChnAttr.bUseProjection3x3Matrix = pstChnParam->bUseProjection3x3Matrix;
            pstChnInfo->stChnAttr.u32FocalLengthX = pstChnParam->u32FocalLengthX;
            pstChnInfo->stChnAttr.u32FocalLengthY = pstChnParam->u32FocalLengthY;
        }

        pstDispMapInfo = &pstChnParam->stDispMapInfo;
        pstCalibInfo = &pstChnParam->stCalibInfo;
        switch (pstChnInfo->stChnAttr.eInfoType)
        {
        case MI_LDC_MAPINFOTYPE_DISPMAP:
            if (pstDispMapInfo->pXmapAddr && pstDispMapInfo->u32XmapSize)
                LDC_FREE_ATTR_BUF(pstChnInfo->stChnAttr.stDispMapInfo.pXmapAddr, pstChnInfo->stChnAttr.stDispMapInfo.u32XmapSize);
            if (pstDispMapInfo->pYmapAddr && pstDispMapInfo->u32YmapSize)
                LDC_FREE_ATTR_BUF(pstChnInfo->stChnAttr.stDispMapInfo.pYmapAddr, pstChnInfo->stChnAttr.stDispMapInfo.u32YmapSize);
            break;
        case MI_LDC_MAPINFOTYPE_SENSORCALIB:
            if (pstCalibInfo->pCalibPolyBinAddr && pstCalibInfo->u32CalibPolyBinSize)
                LDC_FREE_ATTR_BUF(pstChnInfo->stChnAttr.stCalibInfo.pCalibPolyBinAddr,
                                  pstChnInfo->stChnAttr.stCalibInfo.u32CalibPolyBinSize);
            break;
        default:
            break;
        }

        pConfigAddr = pstChnParam->pConfigAddr;
        u32ConfigSize = pstChnParam->u32ConfigSize;
        if (pConfigAddr && u32ConfigSize)
        {
            mi_ldc_FreeEptzCfg(pstChnInfo->stChnAttr.pConfigAddr, pstChnInfo->stChnAttr.u32ConfigSize);
            pstChnInfo->stChnAttr.pConfigAddr = NULL;
            pstChnInfo->stChnAttr.u32ConfigSize = 0;
        }
    }

    if (pConfigAddr && u32ConfigSize)
    {
        pstChnInfo->stChnAttr.pConfigAddr = mi_ldc_AllocEptzCfg(pConfigAddr, u32ConfigSize);
        if (!pstChnInfo->stChnAttr.pConfigAddr)
        {
            DBG_ERR(3373, "Failed to alloc EptzCfg:%d \n", u32ConfigSize);
            return MI_ERR_LDC_NOMEM;
        }
        pstChnInfo->stChnAttr.u32ConfigSize = u32ConfigSize;
    }

    switch (pstChnInfo->stChnAttr.eInfoType)
    {
        case MI_LDC_MAPINFOTYPE_DISPMAP:
            LDC_COPY_ATTR_BUF(3399, pstChnInfo->stChnAttr.stDispMapInfo.pXmapAddr,
                              pstChnInfo->stChnAttr.stDispMapInfo.u32XmapSize, pstDispMapInfo->pXmapAddr, pstDispMapInfo->u32XmapSize);
            LDC_COPY_ATTR_BUF(3403, pstChnInfo->stChnAttr.stDispMapInfo.pYmapAddr,
                              pstChnInfo->stChnAttr.stDispMapInfo.u32YmapSize, pstDispMapInfo->pYmapAddr, pstDispMapInfo->u32YmapSize);
            break;
        case MI_LDC_MAPINFOTYPE_SENSORCALIB:
            LDC_COPY_ATTR_BUF(3409, pstChnInfo->stChnAttr.stCalibInfo.pCalibPolyBinAddr,
                              pstChnInfo->stChnAttr.stCalibInfo.u32CalibPolyBinSize, pstCalibInfo->pCalibPolyBinAddr,
                              pstCalibInfo->u32CalibPolyBinSize);
            break;
        default:
            DBG_ERR(3415, "no support such map mode:%d\n", pstChnInfo->stChnAttr.eInfoType);
            return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    return s32Ret;

__exit_func:
    LDC_FLOW(3423, "s32Ret:%d ", s32Ret);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_GetChnAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);

    if (!pstChnInfo)
    {
        DBG_ERR(3192, "Dev%d Channel:%d No Create.\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    LDC_CHN_RLOCK(3196, pstChnInfo);
    memset(pstChnAttr, 0, sizeof(MI_LDC_ChnAttr_t));
    pstChnAttr->eMode = pstChnInfo->stChnAttr.eMode;
    pstChnAttr->bBypass = pstChnInfo->stChnAttr.bBypass;
    pstChnAttr->bUseProjection3x3Matrix = pstChnInfo->stChnAttr.bUseProjection3x3Matrix;
    memcpy(pstChnAttr->as32Projection3x3Matrix, pstChnInfo->stChnAttr.as32Projection3x3Matrix,
           sizeof(pstChnAttr->as32Projection3x3Matrix));
    pstChnAttr->u16UserSliceNum = pstChnInfo->stChnAttr.u16UserSliceNum;
    pstChnAttr->u32FocalLengthX = pstChnInfo->stChnAttr.u32FocalLengthX;
    pstChnAttr->u32FocalLengthY = pstChnInfo->stChnAttr.u32FocalLengthY;
    pstChnAttr->eInfoType = pstChnInfo->stChnAttr.eInfoType;
    LDC_CHN_RUNLOCK(3207, pstChnInfo);

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_AlgoParam_t *pstParam = NULL;
    MI_LDC_Config_t *pstConfig = NULL;
    MI_S32 s32RetryCnt;
    MI_BOOL bGyro;

    LDC_ENTER(3439, "chn%d", chnId);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3444, "Dev%d Channel:%d No Create.\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    LDC_CHN_WLOCK(3448, pstChnInfo);
    s32Ret = mi_ldc_SetChnAttr(pstChnInfo, NULL, pstChnParam);
    if (s32Ret != MI_SUCCESS)
        goto __exit_func;

    pstParam = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_AlgoParam_t));
    if (!pstParam)
    {
        DBG_ERR(3460, "faild to CamOsMemAlloc pstParam\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto __exit_func;
    }

    if (!pstChnParam->u32ConfigSize)
        goto __exit_func;

    s32Ret = mi_ldc_eptz_UpdateCfg(pstChnInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3473, "failed to Update eptzlib cfg\n");
        goto __exit_func;
    }

    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        pstParam->u16UserSliceNum = pstChnInfo->stChnAttr.u16UserSliceNum;
        bGyro = TRUE;
    }
    else
        bGyro = FALSE;

    s32Ret = mi_ldc_eptz_GetBin(pstChnInfo, pstParam, &pstConfig);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3486, "\n");
        goto __exit_func;
    }

    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
    while (1)
    {
        s32Ret = MI_LDC_UpdateViewRes(pstChnInfo, pstConfig, pstParam->u16UserSliceNum, bGyro);
        if (s32Ret != MI_ERR_LDC_BUSY || --s32RetryCnt == 0)
            break;
        LDC_CHN_WUNLOCK(3495, pstChnInfo);
        CamOsMsSleep(2);
        LDC_CHN_WLOCK(3497, pstChnInfo);
    }

    if (s32Ret != MI_SUCCESS)
        DBG_ERR(3501, "Failed to Set Config Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);

    mi_ldc_eptz_PutBin(pstChnInfo, &pstConfig, pstParam->u16UserSliceNum);
    CamOsMemRelease(pstParam);
    LDC_CHN_WUNLOCK(3508, pstChnInfo);
    LDC_EXIT(3509, "chn%d", chnId);

    return s32Ret;

__exit_func:
    if (pstParam)
        CamOsMemRelease(pstParam);
    LDC_CHN_WUNLOCK(3516, pstChnInfo);
    LDC_EXIT(3517, "chn%d s32Ret:%d ", chnId, s32Ret);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t stLutTask)
{
    DBG_ERR(3640, "No Support This Function\n");

    return MI_ERR_LDC_BUSY;
}

static MI_S32 MI_LDC_IMPL_StartChannel_WRAP(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32PassId = 0, u32PortId = 0;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_SYS_FrameBufExtraConfig_t stLdcBufExtCfg = {0};

    LDC_ENTER(3653, "dev %d chn %d", devId, chnId);

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(3658, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3665, "Invalid channel id: %d.\n", chnId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    LDC_CHN_WLOCK(3669, pstChnInfo);
    if (pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START)
    {
        DBG_ERR(3672, "channel %d, have start \n", chnId);
        LDC_CHN_WUNLOCK(3673, pstChnInfo);
        return MI_ERR_LDC_BUSY;
    }
    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_START;
    LDC_CHN_WUNLOCK(3677, pstChnInfo);

    if (!bExternal)
    {
        mi_sys_EnableInputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
        mi_sys_EnableOutputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
        mi_sys_EnableChannel(pstDevInfo->hDevSysHandle, chnId);

        stLdcBufExtCfg.u16BufHAlignment = 32;
        stLdcBufExtCfg.u16BufVAlignment = 2;
        stLdcBufExtCfg.u16BufChromaAlignment = 1;
        stLdcBufExtCfg.bClearPadding = FALSE;
        mi_sys_SetInputPortBufExtConf(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId, &stLdcBufExtCfg);

        stLdcBufExtCfg.u16BufHAlignment = 8;
        stLdcBufExtCfg.u16BufVAlignment = 2;
        stLdcBufExtCfg.u16BufChromaAlignment = 1;
        stLdcBufExtCfg.bClearPadding = FALSE;
        mi_sys_SetOutputPortBufExtConf(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId, &stLdcBufExtCfg);
    }

    LDC_EXIT(3700, "");

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_StartChannel_WRAP(devId, chnId, FALSE);
}

MI_S32 MI_LDC_IMPL_StartChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_StartChannel_WRAP(devId, chnId, TRUE);
}

static MI_S32 MI_LDC_IMPL_StopChannel_WRAP(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32PassId = 0, u32PortId = 0;
    MI_U8 u8AtomCnt = 51;

    LDC_ENTER(3721, "chn%d", chnId);

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(3726, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3733, "chn %d not created.\n", chnId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    LDC_CHN_WLOCK(3737, pstChnInfo);
    if (pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
    {
        DBG_WRN(3740, "channel %d, not start \n", chnId);
        LDC_CHN_WUNLOCK(3741, pstChnInfo);
        return s32Ret;
    }

    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_STOP;

    while (CamOsAtomicRead(&pstChnInfo->stAtomTask))
    {
        if (--u8AtomCnt == 0)
        {
            DBG_WRN(3755, "try 50, mhal not return buffer, or maybe LDC always can get buffer\n");
            break;
        }

        LDC_CHN_WUNLOCK(3758, pstChnInfo);
        CamOsMsSleep(5);
        LDC_CHN_WLOCK(3760, pstChnInfo);
    }
    LDC_CHN_WUNLOCK(3762, pstChnInfo);

    if (!bExternal)
    {
        mi_sys_DisableChannel(pstDevInfo->hDevSysHandle, chnId);
        mi_sys_DisableOutputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
        mi_sys_DisableInputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
    }

    LDC_EXIT(3772, "");

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_StopChannel_WRAP(devId, chnId, FALSE);
}

MI_S32 MI_LDC_IMPL_StopChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_StopChannel_WRAP(devId, chnId, TRUE);
}

MI_S32 MI_LDC_IMPL_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Port = 0;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3796, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(3800, pstChnInfo);
    pstLdcViewRes = MI_LDC_GetNewViewRes(pstChnInfo);
    if (!pstLdcViewRes || !pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)
    {
        DBG_ERR(3805, "Ldc on mode, not load table, cant get output attr\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_unlock;
    }
    else
    {
        MI_LDC_BIN_Config_t *pstViewInfo = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        MI_LDC_IMPL_OutPortInfo_t *pstOutPortInfo = &pstChnInfo->stOutPortInfo[u8Port];

        pstGetOutputAttr->u16Width = pstViewInfo->stHeader.stSclOutImage.u16Width;
        pstGetOutputAttr->u16Height = pstViewInfo->stHeader.stSclOutImage.u16Height;
        pstGetOutputAttr->ePixelFmt = pstOutPortInfo->stPortMode.ePixelFmt;
    }

    LDC_EXIT(3819, "chn %d, portattr(%d,%d,%d) ", chnId, pstGetOutputAttr->u16Width, pstGetOutputAttr->u16Height,
             pstGetOutputAttr->ePixelFmt);

__exit_unlock:
    LDC_CHN_RUNLOCK(3825, pstChnInfo);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_ENTER(3835, "chn %d, portattr(%d,%d,%d) ", chnId, pstSetOutputAttr->u16Width, pstSetOutputAttr->u16Height,
              pstSetOutputAttr->ePixelFmt);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3841, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_WLOCK(3845, pstChnInfo);
    pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt = pstSetOutputAttr->ePixelFmt;
    pstChnInfo->stOutPortInfo[0].stPortMode.u16Width = pstSetOutputAttr->u16Width;
    pstChnInfo->stOutPortInfo[0].stPortMode.u16Height = pstSetOutputAttr->u16Height;
    LDC_CHN_WUNLOCK(3851, pstChnInfo);

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3881, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(3885, pstChnInfo);
    pstLdcViewRes = MI_LDC_GetNewViewRes(pstChnInfo);
    if (!pstLdcViewRes)
        goto __exit_err;

    pstLdcViewBin = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    if (!pstLdcViewBin)
    {
        DBG_ERR(3896, "chn %d, viewid 0, table info null \n", chnId);
        goto __exit_err;
    }

    if (!pstSrcRect)
    {
        DBG_ERR(3903, "chn %d, param null \n", chnId);
        goto __exit_err;
    }

    pstSrcRect->u16X = pstLdcViewBin->stHeader.stLdcInputImage.u16StartX;
    pstSrcRect->u16Y = pstLdcViewBin->stHeader.stLdcInputImage.u16StartY;
    pstSrcRect->u16Width = pstLdcViewBin->stHeader.stLdcInputImage.u16Width;
    pstSrcRect->u16Height = pstLdcViewBin->stHeader.stLdcInputImage.u16Height;

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 3913, "input: %d %d %d %d ", pstSrcRect->u16X, pstSrcRect->u16Y, pstSrcRect->u16Width,
              pstSrcRect->u16Height);
    goto __exit_unlock;

__exit_err:
    s32Ret = MI_ERR_LDC_NULL_PTR;

__exit_unlock:
    LDC_CHN_RUNLOCK(3916, pstChnInfo);

    return s32Ret;
}

MI_S32 _MI_Ldc_ProcOnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MHAL_LDC_PARAM_INIT_T stParam;

    memset(&stParam, 0, sizeof(MHAL_LDC_PARAM_INIT_T));

    MI_SYS_BUG_ON(3928, handle.OnPrintOut == NULL);
    MI_SYS_BUG_ON(3929, pstDevInfo == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC DEV info --------------------------------\n");

    handle.OnPrintOut(handle, "%7s%12s%8s%8s%11s%12s%10s\n", "DevID", "IRQ_Enable", "IsrCnt", "IsrNum", "TotBlkNum", "FramDonCnt", "cmdqif");

    handle.OnPrintOut(handle, "%7d", u32DevId);
    handle.OnPrintOut(handle, "%12d", pstDevInfo->bEnbaleIrq);
    handle.OnPrintOut(handle, "%8d", pstDevInfo->u32IsrCnt);
    handle.OnPrintOut(handle, "%8d", pstDevInfo->u32LdcIrqNum);
    handle.OnPrintOut(handle, "%11d", pstDevInfo->u32LdcTotalBlkNum);
    handle.OnPrintOut(handle, "%12d", pstDevInfo->u32FrameDoneCnt);
    handle.OnPrintOut(handle, "%10p", pstDevInfo->pstLdcCmdQInf);

    stParam.stVerCtl.u32Size = sizeof(MHAL_LDC_PARAM_INIT_T);
    stParam.stVerCtl.u32Version = 1;

    handle.OnPrintOut(handle, "\n%14s%14s%14s%14s%14s\n", "HalInFrmCnt", "HalDoneFrmCnt", "HalDoneBlkCnt", "HalIsrDoneCnt", "HalIsrErrCnt");

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 2, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 3, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 4, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 6, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 7, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC dev %d info --------------------------------\n", u32DevId);

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcOnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_U32 u32ViewId;
    MI_U8 u8BlkId;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_BIN_Config_t *pstViewInfo = NULL;

    MI_SYS_BUG_ON(3979, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC CHN info --------------------------------\n");

    handle.OnPrintOut(handle, "%7s%10s%8s%11s%7s%7s%10s%11s%6s\n", "ChnId", "workmode", "status", "InputWH", "pixel", "stride", "InBufCnt",
                      "InTodoCnt", "atom");

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
        if (!pstChnInfo)
            continue;

        LDC_CHN_RLOCK(3991, pstChnInfo);
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%10s", (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_LDC)
                                              ? "ldc"
                                              : ((pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_LUT)
                                                     ? "lut"
                                                     : ((pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO) ? "dis-gyro" : "Unknown")));
        handle.OnPrintOut(handle, "%8d", pstChnInfo->eStatus);
        handle.OnPrintOut(handle, "(%4dx%4d)", pstChnInfo->stSrcWin.u16Width, pstChnInfo->stSrcWin.u16Height);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.ePixelFormat);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.u32Stride[0]);
        handle.OnPrintOut(handle, "%10llu", pstChnInfo->u64GetInputBufferCnt);
        handle.OnPrintOut(handle, "%11llu", pstChnInfo->u64GetInputBufferTodoCnt);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
        handle.OnPrintOut(handle, "\n");
        LDC_CHN_RUNLOCK(4002, pstChnInfo);
    }

    handle.OnPrintOut(handle, "%11s%11s%11s%11s%11s%11s%10s\n", "EptzInit", "OneBinSz", "OneBin", "TotalBin", "LdcDone", "EnqTDeq", "BlendT");

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
        if (!pstChnInfo)
            continue;

        LDC_CHN_RLOCK(4014, pstChnInfo);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stEptzInit.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stOneBincalcSize.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stOneBinGenTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stBinGenTotalTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stLdcDoneTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stFrameDoneTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%8lluus", pstChnInfo->stDebug.stBlendingTime.u64TraceEnd);
        handle.OnPrintOut(handle, "\n");
        LDC_CHN_RUNLOCK(4023, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\nLDC Table Info:\n");
    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
        if (!pstChnInfo)
            continue;

        LDC_CHN_RLOCK(4035, pstChnInfo);
        for (u32ViewId = 0; u32ViewId < MI_LDC_MAX_VIEW_NUM; u32ViewId++)
        {
            pstLdcViewRes = MI_LDC_GetNewViewRes(pstChnInfo);
            if (!pstLdcViewRes || !(pstViewInfo = pstLdcViewRes->stLdcViewInfo[u32ViewId].stLdcViewBinInfo.pVirAddr))
                continue;

            handle.OnPrintOut(handle, "%7s%8s%8s%9s%8s%8s%6s\n", "ChnId", "viewId", "mode", "NumRuns", "ImgFmt", "OpMode", "flip");

            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8d", pstViewInfo->stHeader.u32Id);
            handle.OnPrintOut(handle, "%8s", _MI_LDC_IMPL_TransLdcMode2Str(pstViewInfo->stHeader.stPreHeader.mode));
            handle.OnPrintOut(handle, "%9d", pstViewInfo->stHeader.u32NumRuns);
            handle.OnPrintOut(handle, "%8d", pstViewInfo->stHeader.eImgFmt);
            handle.OnPrintOut(handle, "%8d", pstViewInfo->stHeader.eOpMode);
            handle.OnPrintOut(handle, "%6d", pstViewInfo->stHeader.eFlipMode);

            handle.OnPrintOut(handle, "\n%20s%20s%20s%13s\n", "InSize", "ViewSize", "OutSize", "ViewTime");
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stHeader.stLdcInputImage.u16StartX,
                              pstViewInfo->stHeader.stLdcInputImage.u16StartY, pstViewInfo->stHeader.stLdcInputImage.u16Width,
                              pstViewInfo->stHeader.stLdcInputImage.u16Height);
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stHeader.stLdcOutputImage.u16StartX,
                              pstViewInfo->stHeader.stLdcOutputImage.u16StartY, pstViewInfo->stHeader.stLdcOutputImage.u16Width,
                              pstViewInfo->stHeader.stLdcOutputImage.u16Height);
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stHeader.stSclOutImage.u16StartX,
                              pstViewInfo->stHeader.stSclOutImage.u16StartY, pstViewInfo->stHeader.stSclOutImage.u16Width,
                              pstViewInfo->stHeader.stSclOutImage.u16Height);
            handle.OnPrintOut(handle, "(%10lluus)", pstChnInfo->stDebug.u64ViewTime[u32ViewId]);

            handle.OnPrintOut(handle, "\n");
            if (pstViewInfo->stHeader.u32NumRuns > 200)
            {
                handle.OnPrintOut(handle, "chn %d, view %d, blk num %d too much, procfs no support \n", u32ChnId, u32ViewId,
                                  pstViewInfo->stHeader.u32NumRuns);
                continue;
            }

            handle.OnPrintOut(handle, "\n%06s%20s%20s%20s%12s%12s%10s%9s\n", "Index:", "InBlk", "OutBlk", "SclBlk", "XYScale", "DeltaXY", "Crop-En", "BlkTime");
            for (u8BlkId = 0; u8BlkId < pstViewInfo->stHeader.u32NumRuns; u8BlkId++)
            {
                handle.OnPrintOut(handle, "%05d:", u8BlkId);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16StartX,
                                  pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16StartY, pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16Width,
                                  pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16StartX,
                                  pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16StartY, pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16Width,
                                  pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16StartX,
                                  pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16StartY, pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16Width,
                                  pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stScale.u8XScale,
                                  pstViewInfo->stBlkConf[u8BlkId].stScale.u8YScale);
                handle.OnPrintOut(handle, "(%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stDeltaBase.u8DeltaBaseX,
                                  pstViewInfo->stBlkConf[u8BlkId].stDeltaBase.u8DeltaBaseY);
                handle.OnPrintOut(handle, "(%04d)", pstViewInfo->stBlkConf[u8BlkId].bOutCropEn);
                handle.OnPrintOut(handle, "(%07lluus)", pstChnInfo->stDebug.u64TrigToDoneTime[u32ViewId][u8BlkId]);
                handle.OnPrintOut(handle, "\n");
            }
        }
        LDC_CHN_RUNLOCK(4113, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC CHN info -------------------------------\n");

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcOnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcOnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_U8 u8PortId;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_OutPortInfo_t *pstOutPortInfo = NULL;

    MI_SYS_BUG_ON(4136, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC OUTPUT PORT info -----------------------\n");

    handle.OnPrintOut(handle, "%7s%8s%7s%9s%9s%15s%13s%18s%5s%8s\n", "ChnId", "PortId", "Pixel", "OutputW", "OutputH", "GetOputBufCnt",
                      "FailOBufCnt", "FinishOputBufCnt", "fps", "OVTcnt");

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        for (u8PortId = 0; u8PortId < MI_LDC_MAX_OUTPUTPORT_NUM; u8PortId++)
        {
            pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
            if (!pstChnInfo)
                break;

            LDC_CHN_RLOCK(4149, pstChnInfo);
            pstOutPortInfo = &pstChnInfo->stOutPortInfo[u8PortId];
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8d", u8PortId);
            handle.OnPrintOut(handle, "%7d", pstOutPortInfo->stPortMode.ePixelFmt);
            handle.OnPrintOut(handle, "%9d", pstOutPortInfo->stPortMode.u16Width);
            handle.OnPrintOut(handle, "%9d", pstOutPortInfo->stPortMode.u16Height);
            handle.OnPrintOut(handle, "%15llu", pstOutPortInfo->u64GetOutputBufferCnt);
            handle.OnPrintOut(handle, "%13llu", pstOutPortInfo->u64GetOutputBuffFailCnt);
            handle.OnPrintOut(handle, "%18llu", pstOutPortInfo->u64FinishOutputBufferCnt);
            handle.OnPrintOut(handle, "%5d", pstOutPortInfo->u8PortFps);
            handle.OnPrintOut(handle, "%8llu", pstOutPortInfo->u64OverTimeCnt);
            LDC_CHN_RUNLOCK(4162, pstChnInfo);
        }
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC OUTPUT PORT info -------------------------\n");

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcDumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ChnId;
    MI_S32 s32DumpCnt;


    if (argc != 4)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u8ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u8ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u8ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4193, pstChnInfo);
    s32DumpCnt = (MI_U16)CamOsStrtoul((char *)args[2], NULL, 10);
    if (s32DumpCnt < 0 || s32DumpCnt >= 0xFFFF)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", s32DumpCnt);
        LDC_CHN_RUNLOCK(4202, pstChnInfo);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstChnInfo->stDebug.s32DumpOutStrmCnt = s32DumpCnt;

    if (strlen((char *)args[3]) + 30 > sizeof(pstChnInfo->stDebug.s8DumpOutStrmPath))
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", args[3] + 30, sizeof(pstChnInfo->stDebug.s8DumpOutStrmPath));
        LDC_CHN_RUNLOCK(4210, pstChnInfo);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    strcpy((char *)pstChnInfo->stDebug.s8DumpOutStrmPath, (char *)args[3]);
    LDC_CHN_RUNLOCK(4217, pstChnInfo);
    handle.OnPrintOut(handle, "ChanID %d DumpTaskFileNum %d filepath %s \n", u8ChnId, pstChnInfo->stDebug.s32DumpOutStrmCnt,
                      pstChnInfo->stDebug.s8DumpOutStrmPath);

    return s32Ret;
}

MI_S32 _MI_Ldc_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    char as8FileName[128] = {0};
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_U32 u32ChnId;
    MI_U32 u32ViewId;
    MI_U32 u32Index;
    MI_U32 u32PathLen, u32NameLen;


    if (argc != 4)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (!strcasecmp((char *)args[2], "all"))
        u32ViewId = 0xFF;
    else
        u32ViewId = CamOsStrtoul((char *)args[2], NULL, 10);

    sprintf(as8FileName, "/ldc_chn%d_view%02d_table.bin", 0, MI_LDC_MAX_VIEW_NUM);
    u32PathLen = strlen((char *)args[3]);
    u32NameLen = strlen(as8FileName);
    if (u32PathLen + u32NameLen > sizeof(as8FileName))
    {
        handle.OnPrintOut(handle, "File Name Invalid: len (%d %d %d).\n", u32NameLen, u32PathLen, u32NameLen);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4269, pstChnInfo);
    pstLdcViewRes = MI_LDC_GetNewViewRes(pstChnInfo);
    if (!pstLdcViewRes)
    {
        LDC_CHN_RUNLOCK(4273, pstChnInfo);
        handle.OnPrintOut(handle, "Ldc Chn%d Cannot Find ViewCfg.\n", u32ChnId);
        return MI_ERR_LDC_FAIL;
    }

    for (u32Index = 0; u32Index < MI_LDC_MAX_VIEW_NUM; u32Index++)
    {
        if (u32ViewId == u32Index || u32ViewId == 0xFF)
        {
            if (!pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.pVirAddr)
            {
                if (u32ViewId == u32Index)
                    handle.OnPrintOut(handle, "Ldc Chn%d Cannot find view %d\n", u32ChnId, u32ViewId);
            }
            else
            {
                sprintf(as8FileName, "%s/ldc_chn%d_view%d_table.bin", args[3], u32ChnId, u32Index);
                LDC_DBG_DEBUGWriteFile(as8FileName, pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.pVirAddr,
                                      pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.u32Size, 0);
            }
        }
    }
    LDC_CHN_RUNLOCK(4300, pstChnInfo);

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcSetOutputAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8ChnId;
    MI_LDC_OutputPortAttr_t stOutputAttr = {0};

    MI_SYS_BUG_ON(4309, handle.OnPrintOut == NULL);

    u8ChnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    stOutputAttr.u16Width = CamOsStrtoul((char *)argv[2], NULL, 10);
    stOutputAttr.u16Height = CamOsStrtoul((char *)argv[3], NULL, 10);
    stOutputAttr.ePixelFmt = CamOsStrtoul((char *)argv[4], NULL, 10);

    MI_LDC_IMPL_SetOutputPortAttr(0, u8ChnId, &stOutputAttr);

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcLoopInputBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ChnId;
    MI_S32 s32LoopCnt;

    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u8ChnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u8ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u8ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4342, pstChnInfo);
    s32LoopCnt = (MI_U16)CamOsStrtoul((char *)argv[2], NULL, 10);
    if (s32LoopCnt < 0 || s32LoopCnt >= 0xFFFF)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", s32LoopCnt);
        LDC_CHN_RUNLOCK(4351, pstChnInfo);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstChnInfo->stDebug.s32LoopBufCnt = s32LoopCnt;
    LDC_CHN_RUNLOCK(4354, pstChnInfo);

    handle.OnPrintOut(handle, "ChanID %d loopbuf Cnt: %d \n", u8ChnId, pstChnInfo->stDebug.s32LoopBufCnt);

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcSetBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_Config_t stCfg = {0};
    MI_U8 u8ChnId;
    MI_S32 s32Size;
    void *pBuf = NULL;
    MI_S32 s32RetryCnt;


    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u8ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u8ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u8ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    s32Size = LDC_DBG_DEBUGGetFileSize((char *)args[2]);
    if (s32Size <= 0)
    {
        handle.OnPrintOut(handle, "Chn %d illegal param path:%s size:%d .\n", u8ChnId, args[2], s32Size);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "Chn %d size:%d .\n", u8ChnId, s32Size);

    pBuf = CamOsMemAlloc(s32Size);
    if (!pBuf)
    {
        handle.OnPrintOut(handle, "Chn %d no mem.\n", u8ChnId);
        return MI_ERR_LDC_NOMEM;
    }

    if (LDC_DBG_DEBUGReadFile((char *)args[2], pBuf, s32Size, 0) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto __exit_func;
    }

    stCfg.pCfgAddr = pBuf;
    stCfg.u32CfgSize = s32Size;
    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
retry:
    LDC_CHN_WLOCK(4411, pstChnInfo);
    s32Ret = MI_LDC_UpdateViewRes(pstChnInfo, &stCfg, 1, FALSE);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(4415, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4420, "Failed to Set Config Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }
    LDC_CHN_WUNLOCK(4423, pstChnInfo);

    handle.OnPrintOut(handle, "chn%d setBin: %s\n", u8ChnId, args[2]);

__exit_func:
    CamOsMemRelease(pBuf);

    return s32Ret;
}

MI_S32 _MI_Ldc_ProcEisSwitch(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ChnId;

    if (argc != 2)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u8ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u8ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u8ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_WLOCK(4454, pstChnInfo);
    LDC_CHN_WUNLOCK(4458, pstChnInfo);

    handle.OnPrintOut(handle, "chn%d use:%s eis\n", u8ChnId, pstChnInfo->stDebug.bUseHardEIS ? "hard" : "soft");

    return s32Ret;
}

MI_S32 _MI_Ldc_ProcBinDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ChnId;
    MI_U32 u32View, u32Blk, u32Mode;
    MI_U32 u32Index;

    MI_SYS_BUG_ON(4476, pUsrData == NULL);
    if (argc != 5)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u8ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u8ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u8ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    u32View = CamOsStrtoull((char *)args[2], NULL, 10);
    u32Blk = CamOsStrtoull((char *)args[3], NULL, 10);
    u32Mode = CamOsStrtoull((char *)args[4], NULL, 10);

    LDC_CHN_WLOCK(4495, pstChnInfo);
    if (u32Mode == E_MI_LDC_BIN_DEBUG_DISABLE)
        memset(pstChnInfo->stDebug.au32BinDebugMask, 0, sizeof(pstChnInfo->stDebug.au32BinDebugMask));
    else if (u32Mode == E_MI_LDC_BIN_DEBUG_PASS || u32Mode == E_MI_LDC_BIN_DEBUG_SKIP)
    {
        MI_U32 *pu32Mask = pstChnInfo->stDebug.au32BinDebugMask;

        u32Index = u32View * MI_LDC_MAX_BLK_NUM + u32Blk;
        if (u32Index > MI_LDC_MAX_VIEW_NUM * MI_LDC_MAX_BLK_NUM)
            handle.OnPrintOut(handle, "Invalid Param, u32View:%d u32Blk:%d.\n", u32View, u32Blk);
        else
        {
            pstChnInfo->stDebug.eBinDebugMode = u32Mode;
            pu32Mask[(MI_S32)u32Index >> 5] |= 1 << (u32Index & 31);
        }
    }
    else
        handle.OnPrintOut(handle, "Invalid Param, mode:%d.\n", u32Mode);
    LDC_CHN_WUNLOCK(4514, pstChnInfo);

    return MI_SUCCESS;
}

MI_S32 _MI_Ldc_ProcDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ChnId;
    MI_U64 u64Value;

    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u8ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u8ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u8ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4564, pstChnInfo);
    u64Value = CamOsStrtoull((char *)args[2], NULL, 10);

    handle.OnPrintOut(handle, "chn%d value:%llu str:%s\n", u8ChnId, u64Value, args[2]);
    if (!(u64Value > 0 && u64Value < 0xFFFFFFFF))
    {
        if (!strcasecmp((char *)args[2], "off"))
            u64Value = 1;
        else if (!strcasecmp((char *)args[2], "ViewRes"))
            u64Value = 2;
        else if (!strcasecmp((char *)args[2], "ViewLock"))
            u64Value = 3;
        else if (!strcasecmp((char *)args[2], "ChnRdLock"))
            u64Value = 4;
        else if (!strcasecmp((char *)args[2], "ChnWrLock"))
            u64Value = 5;
        else if (!strcasecmp((char *)args[2], "DisGyro"))
            u64Value = 6;
        else if (!strcasecmp((char *)args[2], "Eptz"))
        {
            if (pstChnInfo->stChnAttr.u32ConfigSize == sizeof(mi_eptz_para))
                mi_ldc_eptz_Debug(pstChnInfo->stChnAttr.pConfigAddr, &handle);
            else
                mi_ldc_eptz_Debug(pstChnInfo->stViewConfig.pstEptzPara, &handle);
            u64Value = 7;
        }
        else
        {
            u64Value = 0xFFFFFFFF;
            handle.OnPrintOut(handle, "argv[2] is %s match %d error.\n", args[2], u64Value);
            LDC_CHN_RUNLOCK(4618, pstChnInfo);
            return MI_ERR_LDC_ILLEGAL_PARAM;
        }
    }

    pstChnInfo->stDebug.u32TraceLevel ^= (1 << u64Value);
    LDC_CHN_RUNLOCK(4621, pstChnInfo);

    handle.OnPrintOut(handle, "ChanID %d tracelevel: 0x%x Mask:%lld \n", u8ChnId, pstChnInfo->stDebug.u32TraceLevel, u64Value);

    return MI_SUCCESS;
}

static MI_S32 _MI_Ldc_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(4632, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "Support Command:\n");
    handle.OnPrintOut(handle, " Dump OutPut File:\n");
    handle.OnPrintOut(handle, "\t echo writeoutfile [chnid, cnt, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, " Dump ViewTable:\n");
    handle.OnPrintOut(handle, "\t echo dumptablebin [chnid, viewid/all, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    handle.OnPrintOut(handle, " Change OutPutPort Attr:\n");
    handle.OnPrintOut(handle, "\t echo setout [chnid, width, height, pixel] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    handle.OnPrintOut(handle, " LoopBuf on/off(cnt == 0):\n");
    handle.OnPrintOut(handle, "\t echo loopbuf [chnid, cnt] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, " Set Channel DebugLevel:\n");
    handle.OnPrintOut(handle, " echo debug [chnid, str] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, "\t str: off, ViewRes, Viewlock, ChnRdLock, ChnWrLock, DisGyro, Eptz\n");
    handle.OnPrintOut(handle, " Switch between hardeis with softeis:\n");
    handle.OnPrintOut(handle, "\t echo eisswitch [chnid] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, " Set Ldc Bin Cfg:\n");
    handle.OnPrintOut(handle, "\t echo SetBin [chnid] [path (file/folder)] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    handle.OnPrintOut(handle, " Set Ldc Bin Skip Mask: \n");
    handle.OnPrintOut(handle, "\t echo bindebug [chnid] view blk mode > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, "\t mode: 0: diable, 1: pass mode, 2: skip mode (which for all blk)\n");

    return MI_SUCCESS;
}

static inline MI_S32 mi_ldc_UnRegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    return mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
}

static MI_S32 mi_ldc_RegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    memset(&pstModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));

    stModInfo.eModuleId = E_MI_MODULE_ID_LDC;
    stModInfo.u32DevInputPortNum = MI_LDC_MAX_INPUTPORT_NUM;
    stModInfo.u32DevOutputPortNum = MI_LDC_MAX_OUTPUTPORT_NUM;
    stModInfo.u32DevChnNum = MI_LDC_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32ThreadPriority = g_threadPriority;
    stModInfo.astDevPassOps[0].OnPreProcessInputTask = _MI_LDC_OnPreProcessInputTask;
    stModInfo.astDevPassOps[0].EnqueueInputTask = _MI_LDC_EnqueueInputTask;
    stModInfo.astDevPassOps[0].BarrierInputTask = _MI_LDC_BarrierInputTask;
    stModInfo.astDevPassOps[0].CheckInputTaskStatus = _MI_LDC_CheckInputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueInputTask = _MI_LDC_DequeueInputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_LDC_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_LDC_DequeueOutputTask;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_LDC_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_LDC_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPort = _MI_LDC_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPort = _MI_LDC_OnUnBindOutputPort;
    stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = _MI_LDC_OnGetInputPortBindCapability;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_LDC_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].NeedIndividualWorkThread = MI_LDC_NeedIndividualWorkThread;
    if (!g_cmdqBuffSize)
        stModInfo.astDevPassOps[0].reject_cmdq = TRUE;
    else
        stModInfo.astDevPassOps[0].u32CmdqBufSize = g_cmdqBuffSize;
    stModInfo.astDevPassOps[0].u16InputTaskTimeoutMS = 33;

    pstModuleProcfsOps.OnDumpDevAttr = _MI_Ldc_ProcOnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = _MI_Ldc_ProcOnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = _MI_Ldc_ProcOnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr = _MI_Ldc_ProcOnDumpOutPortAttr;
    pstModuleProcfsOps.OnHelp = _MI_Ldc_ProcOnHelp;

    pstDevInfo->hDevSysHandle = mi_sys_RegisterDev(&stModInfo, pstDevInfo, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!pstDevInfo->hDevSysHandle)
    {
        return MI_ERR_LDC_FAIL;
    }

    mi_sys_RegistCommand((MI_U8 *)"writeoutfile", 3, _MI_Ldc_ProcDumpTaskFile, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumptablebin", 3, _MI_Ldc_ProcDumpViewTableBin, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"setout", 4, _MI_Ldc_ProcSetOutputAttr, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"loopbuf", 2, _MI_Ldc_ProcLoopInputBuf, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"debug", 2, _MI_Ldc_ProcDebug, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"eisswitch", 1, _MI_Ldc_ProcEisSwitch, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"setbin", 2, _MI_Ldc_ProcSetBin, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"bindebug", 4, _MI_Ldc_ProcBinDebug, pstDevInfo->hDevSysHandle);

    return MI_SUCCESS;
}

static MI_S32 mi_ldc_UnRegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDevInfo->bEnbaleIrq)
    {
        pstDevInfo->bEnbaleIrq = FALSE;
        CamOsIrqFree(pstDevInfo->u32LdcIrqNum, pstDevInfo);
        CamOsMemCacheDestroy(&pstDevInfo->stTaskInfoMemCach);
        CamOsTcondDeinit(&pstDevInfo->stCompletion);
        s32Ret = MHAL_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
    }

    return s32Ret;
}

static inline MI_S32 mi_ldc_RegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId)
{
    MI_S32 s32Ret;
    MHAL_LDC_PARAM_INIT_T stParam;

    memset(&stParam, 0, sizeof(MHAL_LDC_PARAM_INIT_T));

    s32Ret = MHAL_LDC_CreateDevice(u32DevId, &pstDevInfo->hLdcHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4758, "Create mhal_ldc dev %d failed\n", u32DevId);
        return MI_ERR_LDC_FAIL;
    }

    stParam.stVerCtl.u32Size = sizeof(MHAL_LDC_PARAM_INIT_T);
    stParam.stVerCtl.u32Version = 1;

    s32Ret = MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 1, &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4772, "MHAL_LDC_GetDevConfig Get CmdqLen Fail\n");
        goto __exit_dev;
    }
    LDC_KMSG(4776, "Mhal Need CmdqBuf %d", stParam.u32Val);

    s32Ret = MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 0, &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4782, "MHAL_LDC_GetDevConfig Get IrqNum Fail\n");
        goto __exit_dev;
    }
    pstDevInfo->u32LdcIrqNum = stParam.u32Val;

    LDC_KMSG(4788, "Requeset irq %d", pstDevInfo->u32LdcIrqNum);
    if (CamOsIrqRequest(pstDevInfo->u32LdcIrqNum, _MI_LDC_ISR_Proc, "_LdcIsr", pstDevInfo) != CAM_OS_OK)
    {
        DBG_ERR(4793, "Request irq %d failed\n", pstDevInfo->u32LdcIrqNum);
        goto __exit_dev;
    }

    CamOsTcondInit(&pstDevInfo->stCompletion);
    pstDevInfo->bEnbaleIrq = TRUE;

    return MI_SUCCESS;

__exit_dev:
    MHAL_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
    return MI_ERR_LDC_FAIL;
}

#define LDC_MOD_IS_INITED(p) ((p)->u32InitCnt && ((p)->u32MagicNumber == __MI_LDC_MOD_EXT_MAGIC__ || (p)->u32MagicNumber == __MI_LDC_MOD_MAGIC__))

static MI_S32 MI_LDC_IMPL_CreateDevice_WRAP(MI_LDC_DEV devId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;

    LDC_ENTER(4813, "devid %d ", devId);

    if (!LDC_MOD_IS_INITED(pstModRes))
    {
        DBG_ERR(4815, "Mod is No Init: Cnt:%d magic: 0x%x\n", pstModRes->u32InitCnt, pstModRes->u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    if (devId >= MI_LDC_MAX_DEVICE_NUM)
    {
        DBG_ERR(4816, "DEV %d, overrange >= %d\n", devId, MI_LDC_MAX_DEVICE_NUM);
        return MI_ERR_LDC_INVALID_DEVID;
    }

    CamOsTsemDown(&pstModRes->stModLock);
    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (pstDevInfo)
    {
        DBG_WRN(4822, "Dev:%d has been created.\n", devId);
        goto __exit_unlock;
    }

    pstDevInfo = CamOsMemAlloc(sizeof(MI_LDC_IMPL_DevInfo_t));
    memset(pstDevInfo, 0, sizeof(MI_LDC_IMPL_DevInfo_t));
    pstDevInfo->u32DevId = devId;
    pstDevInfo->u32MagicNumber = __MI_LDC_DEV_MAGIC__;
    CAM_OS_INIT_LIST_HEAD(&pstDevInfo->listChnHead);

    if (!bExternal && mi_ldc_RegisterSysDev(pstDevInfo) != MI_SUCCESS)
    {
        DBG_ERR(4837, "Fail to register sys dev.\n");
        goto __exit_release_mem;
    }

    if (mi_ldc_RegisterMHalDev(pstDevInfo, devId) != MI_SUCCESS)
    {
        DBG_ERR(4844, "Fail to register mhal dev.\n");
        goto __exit_unreg_sysdev;
    }

    CamOsTsemInit(&pstDevInfo->stDevLock, 1);
    if (CamOsMemCacheCreate(&pstDevInfo->stTaskInfoMemCach, "mi_ldc_taskinfo", sizeof(MI_LDC_IMPL_TaskInfo_t), TRUE) != CAM_OS_OK)
    {
        DBG_ERR(4852, "Fail to Create Task Cache Info.\n");
        goto __exit_unreg_haldev;
    }

    pstDevInfo->bCreated = TRUE;
    CAM_OS_LIST_ADD_TAIL(&pstDevInfo->node, &pstModRes->listDevHead);

    CamOsTsemUp(&pstModRes->stModLock);
    LDC_INFO(4860, "success to register dev%d.", pstDevInfo->u32DevId);

    return s32Ret;

__exit_unreg_haldev:
    mi_ldc_UnRegisterMHalDev(pstDevInfo);
__exit_unreg_sysdev:
    mi_ldc_UnRegisterSysDev(pstDevInfo);
__exit_release_mem:
    if (pstDevInfo)
        CamOsMemRelease(pstDevInfo);
__exit_unlock:
    CamOsTsemUp(&pstModRes->stModLock);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_CreateDevice(MI_LDC_DEV devId)
{
    return MI_LDC_IMPL_CreateDevice_WRAP(devId, FALSE);
}

MI_S32 MI_LDC_IMPL_CreateDevice_External(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    s32Ret = MI_LDC_IMPL_Init_External();
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    return MI_LDC_IMPL_CreateDevice_WRAP(devId, TRUE);
}

static MI_S32 MI_LDC_IMPL_DestroyDevice_WRAP(MI_LDC_DEV devId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;

    LDC_ENTER(4899, "devid %d ", devId);

    if (!LDC_MOD_IS_INITED(pstModRes))
    {
        DBG_ERR(4901, "Mod is No Init: Cnt:%d magic: 0x%x\n", pstModRes->u32InitCnt, pstModRes->u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }

    CamOsTsemDown(&pstModRes->stModLock);
    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        LDC_INFO(4907, "Dev%d has been destroyed", devId);
        goto __exit_unlock;
    }

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, u32ChnId);
        if (pstChnInfo)
        {
            if (!bExternal)
            {
                MI_LDC_IMPL_StopChannel(devId, u32ChnId);
                MI_LDC_IMPL_DestroyChannel(devId, u32ChnId);
            }
            else
            {
                MI_LDC_IMPL_StopChannel_External(devId, u32ChnId);
                MI_LDC_IMPL_DestroyChannel_External(devId, u32ChnId);
            }
        }
    }

    pstDevInfo->bCreated = FALSE;
    CAM_OS_LIST_DEL(&pstDevInfo->node);

    if (mi_ldc_UnRegisterMHalDev(pstDevInfo) != MI_SUCCESS)
    {
        DBG_ERR(4934, "mi UnRegister Mhal dev %d failed\n", devId);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    if (!bExternal && mi_ldc_UnRegisterSysDev(pstDevInfo) != MI_SUCCESS)
    {
        DBG_ERR(4940, "mi UnRegister Sys dev %d failed\n", devId);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    CamOsTsemDeinit(&pstDevInfo->stDevLock);
    CamOsMemRelease(pstDevInfo);

__exit_unlock:
    CamOsTsemUp(&pstModRes->stModLock);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_DestroyDevice(MI_LDC_DEV devId)
{
    return MI_LDC_IMPL_DestroyDevice_WRAP(devId, FALSE);
}

MI_S32 MI_LDC_IMPL_DestroyDevice_External(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    s32Ret = MI_LDC_IMPL_DestroyDevice_WRAP(devId, TRUE);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    return MI_LDC_IMPL_DeInit();
}

static MI_S32 MI_LDC_IMPL_CreateChannel_WRAP(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bLdcMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_ENTER(4975, "chn%d", chnId);
    if (chnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(4976, "Chn %d, overrange >= %d\n", chnId, MI_LDC_MAX_DEVICE_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(4981, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (pstChnInfo)
    {
        DBG_WRN(4990, "dev %d chn %d has been created\n", devId, chnId);
        goto __exit_err_unlock;
    }

    pstChnInfo = CamOsMemAlloc(sizeof(MI_LDC_IMPL_ChnInfo_t));
    if (!pstChnInfo)
    {
        DBG_ERR(4997, "alloc chninfo failed\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto __exit_err_unlock;
    }
    memset(pstChnInfo, 0, sizeof(MI_LDC_IMPL_ChnInfo_t));

    s32Ret = MHAL_LDC_CreateInstance(pstDevInfo->hLdcHandle, &pstChnInfo->hLdcInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5006, "MHAL_LDC_CreateInstance Failed, ret: %d.\n", s32Ret);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_err_exit;
    }

    CamOsAtomicSet(&pstChnInfo->stAtomTask, 0);
    pstChnInfo->bCreated = TRUE;
    pstChnInfo->u32ChnId = chnId;
    pstChnInfo->u32MagicNumber = __MI_LDC_CHN_MAGIC__;
    pstChnInfo->private_data = pstDevInfo;
    CamOsRwsemInit(&pstChnInfo->stChnRwLock);
    CamOsTsemInit(&pstChnInfo->stViewResMutex, 1);
    CamOsAtomicSet(&pstChnInfo->stDebug.stAtomicLockCnt, 0);
    if (bLdcMode)
        pstChnInfo->stChnAttr.eMode = MI_LDC_WORKMODE_LDC;
    CAM_OS_LIST_ADD_TAIL(&pstChnInfo->node, &pstDevInfo->listChnHead);

    LDC_EXIT(5028, "");
    goto __exit_err_unlock;

__exit_err_exit:
    CamOsMemRelease(pstChnInfo);

__exit_err_unlock:
    CamOsTsemUp(&pstDevInfo->stDevLock);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_CreateChannel_WRAP(devId, chnId, FALSE);
}

MI_S32 MI_LDC_IMPL_CreateChannel_V3_WRAP(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_AlgoParam_t *pstParam = NULL;
    MI_LDC_Config_t *pstConfig = NULL;

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(5053, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    s32Ret = MI_LDC_IMPL_CreateChannel_WRAP(devId, chnId, bExternal);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    MI_SYS_BUG_ON(5065, !pstChnInfo);

    LDC_CHN_WLOCK(5067, pstChnInfo);
    pstParam = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_AlgoParam_t));
    if (!pstParam)
    {
        DBG_ERR(5073, "faild to CamOsMemAlloc pstParam\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto __exit_faild;
    }

    s32Ret = mi_ldc_SetChnAttr(pstChnInfo, pstChnnAttr, NULL);
    if (s32Ret != MI_SUCCESS)
        goto __exit_release;

    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_LUT)
        goto __exit_lut;

    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        s32Ret = MI_LDC_MHAL_DIS_Init(pstChnInfo);
        if (s32Ret != MI_SUCCESS)
            goto __exit_release;
        pstParam->u16UserSliceNum = pstChnInfo->stChnAttr.u16UserSliceNum;
    }

    s32Ret = mi_ldc_eptz_Init(pstChnInfo);
    if (s32Ret != MI_SUCCESS)
        goto __exit_dis;

    s32Ret = mi_ldc_eptz_GetBin(pstChnInfo, pstParam, &pstConfig);
    if (s32Ret != MI_SUCCESS)
        goto __exit_eptz;

    s32Ret = MI_LDC_UpdateViewRes(pstChnInfo, pstConfig, pstParam->u16UserSliceNum, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        mi_ldc_eptz_PutBin(pstChnInfo, &pstConfig, pstParam->u16UserSliceNum);
        goto __exit_eptz;
    }

    mi_ldc_eptz_PutBin(pstChnInfo, &pstConfig, pstParam->u16UserSliceNum);
    LDC_EXIT(5109, "");
    LDC_CHN_WUNLOCK(5110, pstChnInfo);

    return s32Ret;

__exit_lut:
    LDC_EXIT(5114, "");
    CamOsMemRelease(pstParam);
    LDC_CHN_WUNLOCK(5116, pstChnInfo);

    return s32Ret;

__exit_eptz:
    mi_ldc_eptz_DeInit(pstChnInfo);
__exit_dis:
    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO && pstChnInfo->hDis)
    {
        MHAL_DIS_Deinit(&pstChnInfo->hDis);
        pstChnInfo->hDis = NULL;
    }
__exit_release:
    CamOsMemRelease(pstParam);
__exit_faild:
    LDC_CHN_WUNLOCK(5132, pstChnInfo);
    MI_LDC_IMPL_DestroyChannel(devId, chnId);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_CreateChannel_V3(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr)
{
    return MI_LDC_IMPL_CreateChannel_V3_WRAP(devId, chnId, pstChnnAttr, FALSE);
}

MI_S32 MI_LDC_IMPL_CreateChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr)
{
    if (!pstChnnAttr || pstChnnAttr->eMode == MI_LDC_WORKMODE_LDC)
        return MI_LDC_IMPL_CreateChannel_WRAP(devId, chnId, TRUE);

    if (pstChnnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
        return MI_LDC_IMPL_CreateChannel_V3_WRAP(devId, chnId, pstChnnAttr, TRUE);

    DBG_ERR(5157, "only dis mode support external mode, current:%d \n", pstChnnAttr->eMode);

    return MI_ERR_LDC_ILLEGAL_PARAM;
}

static MI_S32 MI_LDC_IMPL_DestroyChannel_WRAP(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32TryCnt = 30;

    LDC_ENTER(5168, "chn%d", chnId);

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(5173, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        DBG_ERR(5183, "chn %d not created\n", devId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    while (CamOsAtomicRead(&pstChnInfo->stAtomTask) && u32TryCnt)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        CamOsMsSleep(1000 / SSTAR_CONFIG_HZ);
        u32TryCnt--;
        CamOsTsemDown(&pstDevInfo->stDevLock);
    }

    if (!u32TryCnt)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        DBG_ERR(5200, "wait 3s, atom=%d, mhal not return buffer\n", CamOsAtomicRead(&pstChnInfo->stAtomTask));
        return MI_ERR_LDC_FAIL;
    }

    CAM_OS_LIST_DEL(&pstChnInfo->node);
    CamOsTsemUp(&pstDevInfo->stDevLock);

    LDC_CHN_WLOCK(5207, pstChnInfo);
    pstChnInfo->bCreated = FALSE;

    MI_LDC_InValidateAllViewRes(pstChnInfo);

    if (pstChnInfo->stLdcBlendingInfo.alpha0.u16Width || pstChnInfo->stLdcBlendingInfo.alpha0.u16Height)
    {
        MI_MVE_FreeImage(pstChnInfo->stLdcBlendingInfo.hMve, &pstChnInfo->stLdcBlendingInfo.alpha0);
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Width = 0;
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Height = 0;
    }

    if (pstChnInfo->stLdcBlendingInfo.hMve)
    {
        MI_MVE_Uninit(pstChnInfo->stLdcBlendingInfo.hMve);
        pstChnInfo->stLdcBlendingInfo.hMve = NULL;
    }

    pstChnInfo->u8LdcChnViewNum = 0;
    mi_ldc_DebugPutInputTask(pstChnInfo, TRUE);

    mi_ldc_eptz_DeInit(pstChnInfo);
    if (pstChnInfo->stChnAttr.pConfigAddr && pstChnInfo->stChnAttr.u32ConfigSize)
    {
        mi_ldc_FreeEptzCfg(pstChnInfo->stChnAttr.pConfigAddr, pstChnInfo->stChnAttr.u32ConfigSize);
        pstChnInfo->stChnAttr.pConfigAddr = NULL;
        pstChnInfo->stChnAttr.u32ConfigSize = 0;
    }

    switch (pstChnInfo->stChnAttr.eInfoType)
    {
    case MI_LDC_MAPINFOTYPE_DISPMAP:
        LDC_FREE_ATTR_BUF(pstChnInfo->stChnAttr.stDispMapInfo.pXmapAddr, pstChnInfo->stChnAttr.stDispMapInfo.u32XmapSize);
        LDC_FREE_ATTR_BUF(pstChnInfo->stChnAttr.stDispMapInfo.pYmapAddr, pstChnInfo->stChnAttr.stDispMapInfo.u32YmapSize);
        break;
    case MI_LDC_MAPINFOTYPE_SENSORCALIB:
        LDC_FREE_ATTR_BUF(pstChnInfo->stChnAttr.stCalibInfo.pCalibPolyBinAddr,
                          pstChnInfo->stChnAttr.stCalibInfo.u32CalibPolyBinSize);
        break;
    default:
        break;
    }

    if (pstChnInfo->stChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO && pstChnInfo->hDis)
    {
        MHAL_DIS_Deinit(&pstChnInfo->hDis);
        pstChnInfo->hDis = NULL;
    }

    if (MHAL_LDC_DestroyInstance(pstChnInfo->hLdcInst) != MI_SUCCESS)
        DBG_ERR(5281, "Ldc Destroy instance Fail\n");

    MI_LDC_InValidateAllViewRes(pstChnInfo);

    if (pstChnInfo->stLdcBlendingInfo.alpha0.u16Width || pstChnInfo->stLdcBlendingInfo.alpha0.u16Height)
    {
        MI_MVE_FreeImage(pstChnInfo->stLdcBlendingInfo.hMve, &pstChnInfo->stLdcBlendingInfo.alpha0);
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Width = 0;
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Height = 0;
    }

    if (pstChnInfo->stLdcBlendingInfo.hMve)
    {
        MI_MVE_Uninit(pstChnInfo->stLdcBlendingInfo.hMve);
        pstChnInfo->stLdcBlendingInfo.hMve = NULL;
    }

    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_DESTROYED;
    LDC_CHN_WUNLOCK(5302, pstChnInfo);

    CamOsRwsemDeinit(&pstChnInfo->stChnRwLock);
    CamOsTsemDeinit(&pstChnInfo->stViewResMutex);
    CamOsMemRelease(pstChnInfo);

    LDC_EXIT(5308, "");

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_DestroyChannel_WRAP(devId, chnId);
}

MI_S32 MI_LDC_IMPL_DestroyChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_DestroyChannel_WRAP(devId, chnId);
}

static MI_S32 MI_LDC_IMPL_Init_WRAP(MI_BOOL bExternal)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;

    LDC_ENTER(5327, "");

    if (LDC_MOD_IS_INITED(pstModRes))
    {
        pstModRes->u32InitCnt++;
        DBG_WRN(5332, "already inited, InitCnt: %d.\n", pstModRes->u32InitCnt);
        return MI_SUCCESS;
    }

    pstModRes->u32InitCnt = 1;
    CamOsTsemInit(&pstModRes->stModLock, 1);
    pstModRes->u32MagicNumber = !bExternal ? __MI_LDC_MOD_MAGIC__ : __MI_LDC_MOD_EXT_MAGIC__;
    CAM_OS_INIT_LIST_HEAD(&pstModRes->listDevHead);

    LDC_EXIT(5346, "");

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_Init(void)
{
    return MI_LDC_IMPL_Init_WRAP(FALSE);
}

MI_S32 MI_LDC_IMPL_Init_External(void)
{
    return MI_LDC_IMPL_Init_WRAP(TRUE);
}

static MI_S32 MI_LDC_IMPL_DeInit_WRAP(MI_BOOL bExternal)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;

    LDC_ENTER(5365, "");

    if (!pstModRes->u32InitCnt)
    {
        DBG_WRN(5369, "MI_LDC already DeInit, return ok !\n");
        return MI_SUCCESS;
    }

    if (pstModRes->u32MagicNumber == __MI_LDC_MOD_EXT_MAGIC__ || pstModRes->u32MagicNumber == __MI_LDC_MOD_MAGIC__)
    {
        if (pstModRes->u32InitCnt > 1)
        {
            pstModRes->u32InitCnt--;
            DBG_WRN(5376, "another one occupy the module, InitCnt:%d\n", pstModRes->u32InitCnt);
            return MI_SUCCESS;
        }
    }
    else
    {
        DBG_ERR(5381, "unknown err\n");
        return MI_ERR_LDC_FAIL;
    }

    if (!bExternal)
        MI_LDC_IMPL_DestroyDevice(0);
    else
        MI_LDC_IMPL_DestroyDevice_External(0);

    pstModRes->u32InitCnt = 0;
    CamOsTsemDeinit(&pstModRes->stModLock);

    LDC_EXIT(5396, "");

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_DeInit(void)
{
    return MI_LDC_IMPL_DeInit_WRAP(FALSE);
}

MI_S32 MI_LDC_IMPL_DeInit_External(void)
{
    return MI_LDC_IMPL_DeInit_WRAP(TRUE);
}

MI_S32 MI_LDC_IMPL_RegisterLdcIsrCallBk(LDC_ISR_CALLBK_FUNC LdcIsrCallBk)
{
    _LdcISR_CallBk_Func.pfnCallBk = LdcIsrCallBk;

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_GetInternalParam(MI_LDC_IMPL_IsrCallBk_t *pstParam)
{
    _LdcISR_CallBk_Func.pfnCallBk = pstParam->pfnCallBk;
    _LdcISR_CallBk_Func.u32Param = pstParam->u32Param;

    return MI_SUCCESS;
}

EXPORT_SYMBOL(_MI_LDC_OnPreProcessInputTask);
EXPORT_SYMBOL(_MI_LDC_EnqueueInputTask);
EXPORT_SYMBOL(_MI_LDC_BarrierInputTask);
EXPORT_SYMBOL(_MI_LDC_CheckInputTaskStatus);
EXPORT_SYMBOL(_MI_LDC_DequeueInputTask);
EXPORT_SYMBOL(_MI_LDC_CheckOutputTaskStatus);
EXPORT_SYMBOL(_MI_LDC_DequeueOutputTask);
EXPORT_SYMBOL(MI_LDC_IMPL_StartChannel_External);
EXPORT_SYMBOL(MI_LDC_IMPL_StopChannel_External);
EXPORT_SYMBOL(MI_LDC_IMPL_SetOutputPortAttr);
EXPORT_SYMBOL(MI_LDC_IMPL_GetInternalParam);
EXPORT_SYMBOL(MI_LDC_IMPL_RegisterLdcIsrCallBk);
EXPORT_SYMBOL(_MI_Ldc_ProcOnDumpDevAttr);
EXPORT_SYMBOL(_MI_Ldc_ProcOnDumpChannelAttr);
EXPORT_SYMBOL(_MI_Ldc_ProcOnDumpInputPortAttr);
EXPORT_SYMBOL(_MI_Ldc_ProcOnDumpOutPortAttr);
EXPORT_SYMBOL(_MI_Ldc_ProcDumpViewTableBin);
EXPORT_SYMBOL(_MI_Ldc_ProcBinDebug);
EXPORT_SYMBOL(MI_LDC_IMPL_Init);
EXPORT_SYMBOL(MI_LDC_IMPL_DeInit);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateDevice);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateChannel);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyChannel);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyDevice);
EXPORT_SYMBOL(MI_LDC_IMPL_Init_External);
EXPORT_SYMBOL(MI_LDC_IMPL_DeInit_External);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateDevice_External);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateChannel_External);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyChannel_External);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyDevice_External);
EXPORT_SYMBOL(MI_LDC_IMPL_GetInputRect);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateChannel_V3);
EXPORT_SYMBOL(MI_LDC_IMPL_GetChnAttr);
EXPORT_SYMBOL(MI_LDC_IMPL_SetConfig);
EXPORT_SYMBOL(MI_LDC_IMPL_GetOutputPortAttr);
EXPORT_SYMBOL(MI_LDC_IMPL_SetBatchViewConfig);
EXPORT_SYMBOL(MI_LDC_IMPL_SetChnParam);
