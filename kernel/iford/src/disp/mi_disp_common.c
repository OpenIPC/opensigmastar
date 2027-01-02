#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/cjson.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "hal_common/disp_debug.h"
#include "mi_disp_common.h"
#include "hal_common/drv_disp_if.h"
#include "common/mi_common_cjson.h"
#include "mi_disp_platform.h"
#include "mi_disp_log.h"

#define MI_DISP_BUG_ON(line, cond)    \
    do                                \
    {                                 \
        if (cond)                     \
        {                             \
            MI_SYS_Proc_BugOn(line);  \
        }                             \
    } while (0)
#define MI_DISP_PIXEL_FORMAT_NAME(x) \
    ((x) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV ? "yuv422yuyv" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU ? "yuv422yvyu" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY ? "yuv422uyvy" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY ? "yuv422vyuy" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB8888 ? "argb8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ABGR8888 ? "abgr8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_BGRA8888 ? "bgra8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_RGB565 ? "rgb565" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB1555 ? "argb1555" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 ? "yuv422sp" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 ? "yuv420sp" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 ? "yuv420nv21" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR ? "yuv422p" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR ? "yuv420p" \
     : "UNKNOWN")
#define MI_DISP_IS_SUPPORT_PIXEL_FORMAT(x) \
    ({ \
        MI_BOOL _bRet = FALSE; \
        if ((x) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV \
            || (x) == E_MI_SYS_PIXEL_FRAME_ARGB8888 \
            || (x) == E_MI_SYS_PIXEL_FRAME_ABGR8888 \
            || (x) == E_MI_SYS_PIXEL_FRAME_BGRA8888 \
            || (x) == E_MI_SYS_PIXEL_FRAME_RGB565 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR \
            || (x) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) \
        { \
            _bRet = TRUE; \
        } \
        else \
        { \
            _bRet = FALSE; \
        } \
        _bRet; \
    })
#define MI_DISP_IS_VALID_DEV(line, dev) \
    ({ \
        int __ret = 1; \
        if ((dev) < 0 || (dev) >= g_stDispModRes.stCapabilityCfg.u32DeviceCnt) \
        { \
            DBG_ERR(line, "Invalid Dev:%d\n", dev); \
            __ret = 0; \
        } \
        __ret; \
    })
#define MI_DISP_IS_VALID_WBC(line, dev) \
    ({ \
        int __ret = 1; \
        if ((dev) < 0 || (dev) >= g_stDispModRes.stCapabilityCfg.u32WbcDeviceCnt) \
        { \
            DBG_ERR(line, "Invalid Wbc:%d\n", dev); \
            __ret = 0; \
        } \
        __ret; \
    })

#define DBG_TASK(line, fmt, args...) MI_PRINT(7, 7, "", "\x1b[1;32m", line, fmt, ##args)

#define cJSON_String        (1 << 4)
#define cJSON_Array         (1 << 5)



MI_U64 MI_DISP_COMMON_GetTimestamp(void)
{
    CamOsTimespec_t stTimeSpec;

    CamOsMemset(&stTimeSpec, 0, sizeof(stTimeSpec));
    CamOsGetMonotonicTime(&stTimeSpec);
    return stTimeSpec.nSec * 1000000ULL + stTimeSpec.nNanoSec / 1000;
}

void MI_DISP_COMMON_PrintPnlInfo(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo)
{
    DBG_INFO(47, "pPanelName: %s\n", pstPanelInfo);
    DBG_INFO(48, "eIntfType: %d\n", pstPanelInfo->eIntfType);
    DBG_INFO(49, "eDisplayTiming: %d\n", pstPanelInfo->eDisplayTiming);
    if (pstPanelInfo->u8TgnPolarityFlag != 0)
    {
        DBG_INFO(52, "u8TgnPolarityFlag: %d\n", (u32)pstPanelInfo->u8TgnPolarityFlag);
        DBG_INFO(53, "u8InvDCLK: %d\n", (u32)pstPanelInfo->stTgnPolarityInfo.u8InvDCLK);
        DBG_INFO(54, "u8InvDE: %d\n", (u32)pstPanelInfo->stTgnPolarityInfo.u8InvDE);
        DBG_INFO(55, "u8InvHSync: %d\n", (u32)pstPanelInfo->stTgnPolarityInfo.u8InvHSync);
        DBG_INFO(56, "u8InvVSync: %d\n", (u32)pstPanelInfo->stTgnPolarityInfo.u8InvVSync);
    }
    if (pstPanelInfo->u8TgnTimingFlag != 0)
    {
        DBG_INFO(60, "u8TgnTimingFlag: %d\n", (u32)pstPanelInfo->u8TgnTimingFlag);
        DBG_INFO(61, "u16HSyncWidth: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16HSyncWidth);
        DBG_INFO(62, "u16HSyncBackPorch: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch);
        DBG_INFO(63, "u16VSyncWidth: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16VSyncWidth);
        DBG_INFO(64, "u16VSyncBackPorch: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch);
        DBG_INFO(65, "u16HStart: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16HStart);
        DBG_INFO(66, "u16VStart: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16VStart);
        DBG_INFO(67, "u16HActive: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16HActive);
        DBG_INFO(68, "u16VActive: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16VActive);
        DBG_INFO(69, "u16HTotal: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16HTotal);
        DBG_INFO(70, "u16VTotal: %hu\n", (u32)pstPanelInfo->stTgnTimingInfo.u16VTotal);
        DBG_INFO(71, "u32Dclk: %u\n", pstPanelInfo->stTgnTimingInfo.u32Dclk);
    }
    if (pstPanelInfo->u8TgnRgbSwapFlag != 0)
    {
        DBG_INFO(75, "u8TgnRgbSwapFlag: %d\n", (u32)pstPanelInfo->u8TgnRgbSwapFlag);
        DBG_INFO(76, "u8SwapChnR: %d\n", (u32)pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnR);
        DBG_INFO(77, "u8SwapChnG: %d\n", (u32)pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnG);
        DBG_INFO(78, "u8SwapChnB: %d\n", (u32)pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnB);
        DBG_INFO(79, "u8SwapRgbML: %d\n", (u32)pstPanelInfo->stTgnRgbSwapInfo.u8SwapRgbML);
    }
    if (pstPanelInfo->u8RgbDataFlag != 0)
    {
        DBG_INFO(83, "u8RgbDataFlag: %d\n", (u32)pstPanelInfo->u8RgbDataFlag);
        DBG_INFO(84, "eRgbDtype: %d\n", pstPanelInfo->stRgbDataInfo.eRgbDtype);
        DBG_INFO(85, "u8RgbDswap: %d\n", (u32)pstPanelInfo->stRgbDataInfo.u8RgbDswap);
    }
    if (pstPanelInfo->u8TgnPadMuxFlag != 0)
    {
        DBG_INFO(89, "u8TgnPadMuxFlag: %d\n", (u32)pstPanelInfo->u8TgnPadMuxFlag);
        DBG_INFO(90, "u16PadMux: %hu\n", (u32)pstPanelInfo->u16PadMux);
    }
    if (pstPanelInfo->u8Bt1120PhaseFlag != 0)
    {
        DBG_INFO(94, "u8Bt1120PhaseFlag: %d\n", (u32)pstPanelInfo->u8Bt1120PhaseFlag);
        DBG_INFO(95, "u8Bt1120Phase: %d\n", (u32)pstPanelInfo->u8Bt1120Phase);
    }
    if (pstPanelInfo->u8PadDrvngFlag != 0)
    {
        DBG_INFO(99, "u8PadDrvngFlag: %d\n", (u32)pstPanelInfo->u8PadDrvngFlag);
        DBG_INFO(100, "u8PadDrvngLvl: %d\n", (u32)pstPanelInfo->stPadDrvngInfo.u8PadDrvngLvl);
    }
    if (pstPanelInfo->ePnlScanMode == E_MI_DISP_MHALPNL_SCAN_INTERLACE_EXT)
    {
        DBG_INFO(105, "u16OddVfdeStart: %d\n", (u32)pstPanelInfo->stTgnTimingInfo.u16OddVfdeStart);
        DBG_INFO(106, "u16OddVfdeEnd: %d\n", (u32)pstPanelInfo->stTgnTimingInfo.u16OddVfdeEnd);
        DBG_INFO(107, "u16EvenVfdeStart: %d\n", (u32)pstPanelInfo->stTgnTimingInfo.u16EvenVfdeStart);
        DBG_INFO(108, "u16EvenVfdeEnd: %d\n", (u32)pstPanelInfo->stTgnTimingInfo.u16EvenVfdeEnd);
        DBG_INFO(109, "u16Field0Start: %d\n", (u32)pstPanelInfo->stTgnTimingInfo.u16Field0Start);
        DBG_INFO(110, "u16Field0End: %d\n", (u32)pstPanelInfo->stTgnTimingInfo.u16Field0End);
    }
}

MI_S32 MI_DISP_COMMON_GetArraySize(cJSON *pstObj, const char *szKey, MI_S32 s32DefaultValue)
{
    MI_S32 s32Ret = s32DefaultValue;

    if (pstObj && pstObj->type == cJSON_Array)
    {
        s32Ret = mi_common_CjsonGetArraySize(pstObj);
    }
    return s32Ret;
}

char *MI_DISP_COMMON_GetStr(cJSON *pstObj, const char *szKey, char *szDefault)
{
    char *szRet = szDefault;
    cJSON *pstItem = mi_common_CjsonGetObjectItem(pstObj, szKey);

    if (pstItem)
    {
        szRet = pstItem->valuestring;
    }
    return szRet;
}

MI_S32 MI_DISP_COMMON_GetIntWithExist(cJSON *pstObj, const char *szKey, MI_S32 s32DefaultValue, MI_BOOL *pbExist)
{
    MI_S32 s32Ret = s32DefaultValue;
    MI_BOOL bExist = FALSE;
    cJSON *pstItem = mi_common_CjsonGetObjectItem(pstObj, szKey);

    if (pstItem)
    {
        s32Ret = pstItem->valueint;
        bExist = TRUE;
    }
    if (pbExist)
    {
        *pbExist = bExist;
    }
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_GetFileSize(const char *path)
{
    CamFsFd tFd;
    MI_U32 filelen;
    MI_S32 s32Ret;

    s32Ret = CamFsOpen(&tFd, path, CAM_FS_O_RDONLY, 0644);
    if (s32Ret != CAM_FS_OK)
    {
        DBG_ERR(269, "fail. path: %s\n", path);
        return -1;
    }
    filelen = CamFsSeek(tFd, 0, CAM_FS_SEEK_END);
    CamFsClose(tFd);
    return filelen;
}

MI_S32 MI_DISP_COMMON_ReadFile(const char *path, MI_U8 *pu8OutBuf, MI_U32 u32BufSize)
{
    u32 uVar1;
    int v2;
    u32 uVar3;
    CamFsFd tFd;

    tFd = (CamFsFd)0x0;
    uVar1 = CamFsOpen(&tFd,path,0x10001,0x1a4);
    uVar3 = 0;
    if (uVar1 == 0)
    {
        for (; uVar3 < u32BufSize; uVar3 = uVar3 + v2)
        {
            v2 = CamFsRead(tFd,pu8OutBuf + uVar3,u32BufSize - uVar3);
            if (v2 < 0)
            {
                DBG_ERR(295, "fail. Size: %d\n", v2);
                CamFsClose(tFd);
                goto LAB_6000acc8;
            }
        }
        CamFsClose(tFd);
    }
    else
    {
        DBG_ERR(286, "fail. path: %s\n", path);
    LAB_6000acc8:
        uVar3 = 0xffffffff;
    }
    return uVar3;
}

void *MI_DISP_COMMON_ParseToIntArray(cJSON *pstCmdBuffNode, MI_S32 *pNums)
{
    int v2;
    void *p0;
    void *pvVar2;
    u32 uVar3;
    int p1;

    DBG_ENTER(312, "");
    if (pstCmdBuffNode->type == 0x20)
    {
        v2 = mi_common_CjsonGetArraySize(pstCmdBuffNode);
        if (v2 < 1)
        {
            DBG_ERR(322, "Array cnt: %d\n", v2);
        }
        else
        {
            p0 = CamOsMemAlloc(v2 * 4);
            if (p0 == NULL)
                MI_SYS_Proc_BugOn(0x146);
            p1 = 0;
            CamOsMemset(p0,0,v2 * 4);
            while (pvVar2 = mi_common_CjsonGetArrayItem(pstCmdBuffNode,p1), *(int *)((int)pvVar2 + 0xc) == 0x10)
            {
                uVar3 = CamOsStrtoul(*(char **)((int)pvVar2 + 0x10),NULL,0);
                *(u32 *)((int)p0 + p1 * 4) = uVar3;
                p1 = p1 + 1;
                if (v2 == p1)
                {
                    *pNums = v2;
                    DBG_INFO(341, " Array number cnt: %d!\n", *pNums);
                    DBG_EXIT_OK(342, "");
                    return p0;
                }
            }
            DBG_ERR(334, "is\'t str\n");
            if (p0 == NULL)
                return NULL;
            CamOsMemRelease(p0);
        }
    }
    else
        DBG_ERR(316, "is\'t array\n");
    return NULL;
}

void *MI_DISP_COMMON_ParseToU8Array(cJSON *pstCmdBuffNode, MI_S32 *pNums)
{
    u32 p0;
    void *p0_00;
    void *pvVar2;
    u32 uVar3;
    u32 p1;

    DBG_ENTER(358, "");
    if (pstCmdBuffNode->type == 0x20)
    {
        p0 = mi_common_CjsonGetArraySize(pstCmdBuffNode);
        if ((int)p0 < 1)
        {
            DBG_ERR(368, "Array cnt: %d\n", p0);
        }
        else
        {
            p0_00 = CamOsMemAlloc(p0);
            if (p0_00 == NULL)
                MI_SYS_Proc_BugOn(0x174);
            p1 = 0;
            CamOsMemset(p0_00,0,p0);
            while (pvVar2 = mi_common_CjsonGetArrayItem(pstCmdBuffNode,p1), *(int *)((int)pvVar2 + 0xc) == 0x10)
            {
                uVar3 = CamOsStrtoul(*(char **)((int)pvVar2 + 0x10),NULL,0);
                *(s8 *)((int)p0_00 + p1) = (s8)uVar3;
                p1 = p1 + 1;
                if (p0 == p1)
                {
                    *pNums = p0;
                    DBG_INFO(387, " Array number cnt: %d!\n", *pNums);
                    DBG_EXIT_OK(388, "");
                    return p0_00;
                }
            }
            DBG_ERR(380, "is\'t str\n");
            if (p0_00 == NULL)
                return NULL;
            CamOsMemRelease(p0_00);
        }
    }
    else
        DBG_ERR(362, "is\'t array\n");
    return NULL;
}

static MI_S32 _MI_DISP_COMMON_ParsePanelInfo(cJSON *pstPnlListData, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo)
{
    MI_BOOL MVar1;
    char *pcVar2;
    MI_S32 MVar3;
    MI_DISP_Interface_e MVar4;
    MI_DISP_IMPL_MhalFrmSyncSrc_e MVar5;
    MI_DISP_IMPL_MhalPnlScanMode_e MVar6;
    MI_U32 MVar7;
    MI_DISP_IMPL_MhalPnlOutputFormatBitMode_e MVar8;
    MI_DISP_IMPL_MhalPnlRgbDataType_e MVar9;
    MI_DISP_IMPL_MhalPnlRgbDeltaMode_e MVar10;
    MI_DISP_OutputTiming_e MVar11;
    MI_BOOL bExist;

    bExist = 0;
    pcVar2 = MI_DISP_COMMON_GetStr(pstPnlListData,"m_pPanelName",NULL);
    if (pcVar2 != NULL)
    {
        pcVar2 = MI_DISP_COMMON_GetStr(pstPnlListData,"m_pPanelName",NULL);
        CamOsStrncpy((char *)pstPanelInfo,pcVar2,0x7f);
    }
    MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_bPanelDither",0,NULL);
    pstPanelInfo->bPanelDither = (MI_U8)MVar3;
    MVar4 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelIntfType",0,NULL);
    pstPanelInfo->eIntfType = MVar4;
    DBG_INFO(414, "PnlName: %s; eIntfType: %d\n", (char *)pstPanelInfo, pstPanelInfo->eIntfType);
    if (E_MI_DISP_INTF_MIPIDSI1 < pstPanelInfo->eIntfType)
        DBG_ERR(415, "invalid Intf: %d\n", pstPanelInfo->eIntfType);
    MVar1 = MI_DISP_PLATFORM_SupportInterface(pstPanelInfo->eIntfType);
    if (MVar1 == 0)
    {
        DBG_INFO(419, "eIntfType: %d, not support!\n", pstPanelInfo->eIntfType);
        MVar3 = 1;
    }
    else
    {
        pstPanelInfo->u8TgnTimingFlag = 1;
        MVar5 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wFrameSrcPad",0,&bExist);
        pstPanelInfo->u8FrameSyncFlag = pstPanelInfo->u8FrameSyncFlag | bExist;
        pstPanelInfo->eFrmSyncSrc = MVar5;
        if (pstPanelInfo->eIntfType - E_MI_DISP_INTF_BT656 < 2)
        {
            MVar6 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelScanMode",0,NULL);
            pstPanelInfo->ePnlScanMode = MVar6;
            if (MVar6 == E_MI_DISP_MHALPNL_SCAN_NONE)
            {
                DBG_INFO(433, "ePnlScanMode is NONE !!! def set E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT \n");
                pstPanelInfo->ePnlScanMode = E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT;
            }
            DBG_INFO(436, "ePanelScanMode: %d\n", pstPanelInfo->ePnlScanMode);
        }
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelOddVfdeStart",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16OddVfdeStart = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelOddVfdeEnd",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16OddVfdeEnd = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelEvenVfdeStart",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16EvenVfdeStart = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelEvenVfdeEnd",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16EvenVfdeEnd = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanellField0Start",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16Field0Start = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelField0End",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16Field0End = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelHSyncWidth",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16HSyncWidth = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelHSyncBackPorch",0,NULL) ;
        pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelVSyncWidth",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16VSyncWidth = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelVBackPorch",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelHStart",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16HStart = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelVStart",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16VStart = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelWidth",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16HActive = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelHeight",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16VActive = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelHTotal",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16HTotal = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelVTotal",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u16VTotal = (MI_U16)MVar3;
        MVar7 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelDCLK",0,NULL);
        pstPanelInfo->stTgnTimingInfo.u32Dclk = MVar7;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_bPanelInvDCLK",0,&bExist);
        pstPanelInfo->u8TgnPolarityFlag = pstPanelInfo->u8TgnPolarityFlag | bExist;
        pstPanelInfo->stTgnPolarityInfo.u8InvDCLK = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_bPanelInvDE",0,&bExist);
        pstPanelInfo->u8TgnPolarityFlag = pstPanelInfo->u8TgnPolarityFlag | bExist;
        pstPanelInfo->stTgnPolarityInfo.u8InvDE = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_bPanelInvHSync",0,&bExist);
        pstPanelInfo->u8TgnPolarityFlag = pstPanelInfo->u8TgnPolarityFlag | bExist;
        pstPanelInfo->stTgnPolarityInfo.u8InvHSync = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_bPanelInvVSync",0,&bExist);
        pstPanelInfo->u8TgnPolarityFlag = pstPanelInfo->u8TgnPolarityFlag | bExist;
        pstPanelInfo->stTgnPolarityInfo.u8InvVSync = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wSpreadSpectrumFreq",0,&bExist);
        pstPanelInfo->u8TgnSscFlag = pstPanelInfo->u8TgnSscFlag | bExist;
        pstPanelInfo->stTgnSscInfo.u16SpreadSpectrumStep = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wSpreadSpectrumRatio",0,&bExist);
        pstPanelInfo->u8TgnSscFlag = pstPanelInfo->u8TgnSscFlag | bExist;
        pstPanelInfo->stTgnSscInfo.u16SpreadSpectrumSpan = (MI_U16)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ucPanelSwapChnR",0,&bExist);
        pstPanelInfo->u8TgnRgbSwapFlag = pstPanelInfo->u8TgnRgbSwapFlag | bExist;
        pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnR = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ucPanelSwapChnG",0,&bExist);
        pstPanelInfo->u8TgnRgbSwapFlag = pstPanelInfo->u8TgnRgbSwapFlag | bExist;
        pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnG = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ucPanelSwapChnB",0,&bExist);
        pstPanelInfo->u8TgnRgbSwapFlag = pstPanelInfo->u8TgnRgbSwapFlag | bExist;
        pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnB = (MI_U8)MVar3;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ucPanelSwapRgbML",0,&bExist);
        pstPanelInfo->u8TgnRgbSwapFlag = pstPanelInfo->u8TgnRgbSwapFlag | bExist;
        pstPanelInfo->stTgnRgbSwapInfo.u8SwapRgbML = (MI_U8)MVar3;
        MVar8 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_eOutputFormatBitMode",0,&bExist);
        pstPanelInfo->u8TgnOutputBitMdFlag = pstPanelInfo->u8TgnOutputBitMdFlag | bExist;
        pstPanelInfo->eOutputFormatBitMode = MVar8;
        MVar9 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelRgbDataType",0,&bExist);
        pstPanelInfo->u8RgbDataFlag = pstPanelInfo->u8RgbDataFlag | bExist;
        pstPanelInfo->stRgbDataInfo.eRgbDtype = MVar9;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelRgbDataSwap",0,&bExist);
        pstPanelInfo->u8RgbDataFlag = pstPanelInfo->u8RgbDataFlag | bExist;
        pstPanelInfo->stRgbDataInfo.u8RgbDswap = (MI_U8)MVar3;
        MVar10 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelRgbDeltaOddMode",0,&bExist);
        pstPanelInfo->u8RgbDeltaMdFlag = pstPanelInfo->u8RgbDeltaMdFlag | bExist;
        pstPanelInfo->stRgbDeltaInfo.eOddLine = MVar10;
        MVar10 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelRgbDeltaEvenMode",0,&bExist);
        pstPanelInfo->u8RgbDeltaMdFlag = pstPanelInfo->u8RgbDeltaMdFlag | bExist;
        pstPanelInfo->stRgbDeltaInfo.eEvenLine = MVar10;
        MVar7 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPanelFixedDCLK",0,&bExist);
        pstPanelInfo->u8TgnFixedDclkFlag = pstPanelInfo->u8TgnFixedDclkFlag | bExist;
        pstPanelInfo->u32FDclk = MVar7;
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPadmux",0,&bExist);
        pstPanelInfo->u8TgnPadMuxFlag = pstPanelInfo->u8TgnPadMuxFlag | bExist;
        pstPanelInfo->u16PadMux = (MI_U16)MVar3;
        if ((pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT1120) || (pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT1120_DDR))
        {
            MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wBt1120Phase",0,&bExist);
            pstPanelInfo->u8Bt1120PhaseFlag = pstPanelInfo->u8Bt1120PhaseFlag | bExist;
            pstPanelInfo->u8Bt1120Phase = (MI_U8)MVar3;
        }
        MVar3 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_wPadDrvngLvl",0,&bExist);
        pstPanelInfo->u8PadDrvngFlag = pstPanelInfo->u8PadDrvngFlag | bExist;
        pstPanelInfo->stPadDrvngInfo.u8PadDrvngLvl = (MI_U8)MVar3;
        MVar11 = MI_DISP_COMMON_GetIntWithExist(pstPnlListData,"m_ePanelTiming",0x3b,NULL);
        pstPanelInfo->eDisplayTiming = MVar11;
        if (MVar11 == E_MI_DISP_OUTPUT_MAX)
            DBG_WRN(621, "Not get timing!, intface: %d\n", pstPanelInfo->eIntfType);
        MVar3 = 0;
    }
    return MVar3;
}

MI_S32 MI_DISP_COMMON_LoadPanelInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, const char **apszPnlNameList, MI_S32 s32PnlListCnt)
{
    void *pvVar2;
    int iVar3;
    cJSON *pstObj;
    MI_S32 MVar4;
    void *pvVar5;
    cJSON *pstPnlListData;
    int iVar7;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pMVar8;
    int iVar9;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo;
    int local_40;

    pMVar8 = pstParamInfo->apstPanelInfo;
    DBG_ENTER(712, "");
    pvVar2 = mi_common_CjsonGetObjectItem(pstParamInfo->pstDispNode,"content");
    if (pvVar2 == NULL)
    {
        iVar7 = 1;
        iVar3 = 1;
        DBG_ERR(717, "content is null\n");
    }
    else
    {
        local_40 = 0;
        for (iVar3 = 0; iVar3 < s32PnlListCnt; iVar3 = iVar3 + 1)
        {
            pstObj = mi_common_CjsonGetObjectItem(pvVar2,apszPnlNameList[iVar3]);
            if (pstObj == NULL)
            {
                DBG_INFO(726, "Get cJSON %s node fail !\n", apszPnlNameList[iVar3]);
            }
            else
            {
                MVar4 = MI_DISP_COMMON_GetArraySize(pstObj,apszPnlNameList[iVar3],0);
                pstPanelInfo = pMVar8 + local_40;
                for (iVar7 = 0; iVar7 < MVar4; iVar7 = iVar7 + 1)
                {
                    if (pstParamInfo->s32PanelInfoCnt <= local_40 + iVar7)
                        MI_SYS_Proc_BugOn(0x2dc);
                    pvVar5 = mi_common_CjsonGetArrayItem(pstObj,iVar7);
                    if ((pvVar5 == NULL) || (*(int *)((int)pvVar5 + 0xc) != 0x10))
                    {
                        iVar9 = iVar7;
                        DBG_INFO(736, "Can\'t get pnlList: %d or param is\'t str\n", iVar7);
                    LAB_p2: ;
                    }
                    else
                    {
                        pstPnlListData = mi_common_CjsonGetObjectItem(pstParamInfo->pstDispNode,*(char **)((int)pvVar5 + 0x10));
                        if (pstPnlListData == NULL)
                        {
                            iVar9 = *(int *)((int)pvVar5 + 0x10);
                            DBG_INFO(742, "Get cJSON %s node fail !\n", iVar9);
                            goto LAB_p2;
                        }
                        _MI_DISP_COMMON_ParsePanelInfo(pstPnlListData,pstPanelInfo);
                        if (pstParamInfo->aapstPanelInfo[pstPanelInfo->eIntfType][pstPanelInfo->eDisplayTiming] == NULL)
                        {
                            DBG_INFO(749, "Get PanelInfo! interface: %d, Timing: %d\n", pstPanelInfo->eIntfType, pstPanelInfo->eDisplayTiming);
                            pstParamInfo->aapstPanelInfo[pstPanelInfo->eIntfType][pstPanelInfo->eDisplayTiming] = pstPanelInfo;
                        }
                        else
                            DBG_INFO(756, "Existed! interface: %d, Timing: %d\n", pstPanelInfo->eIntfType, pstPanelInfo->eDisplayTiming);
                    }
                    pstPanelInfo = pstPanelInfo + 1;
                }
                if (-1 < MVar4)
                    local_40 = local_40 + MVar4;
                DBG_INFO(763, "apszPnlNameList[%d]: %s parse done\n", iVar3, apszPnlNameList[iVar3]);
            }
        }
        iVar7 = 9;
        iVar3 = 3;
        DBG_EXIT_OK(766, "");
    }
    return 0;
}

MI_S32 MI_DISP_COMMON_ParseMiscInfo(cJSON *pstMiscNode, MI_DISP_COMMON_MiscInfo_t *pstMiscCfgInfo)
{
    MI_BOOL bExist = FALSE;
    MI_S32 s32Ret = MI_SUCCESS;

    pstMiscCfgInfo->u32ColorMetrixId = MI_DISP_COMMON_GetIntWithExist(pstMiscNode, "m_wColorMetrixId", 0, &bExist);
    pstMiscCfgInfo->bColorMetrixIdValid = bExist;
    pstMiscCfgInfo->u32GopDstId = MI_DISP_COMMON_GetIntWithExist(pstMiscNode, "m_wGopDstId", 0, &bExist);
    pstMiscCfgInfo->bGopDstIdValid = bExist;
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_LoadMiscInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo)
{
    MI_S32 i;
    cJSON *pstMiscNode;
    cJSON *pstMiscChildNode;
    MI_DISP_COMMON_MiscInfo_t *apstMiscCfgInfo = pstParamInfo->apstMiscCfgInfo;

    DBG_ENTER(791, "");
    pstMiscNode = mi_common_CjsonGetObjectItem(pstParamInfo->pstDispNode, "MISC_DISP");
    if (pstMiscNode == NULL || pstMiscNode->type != cJSON_Array)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < pstParamInfo->s32MiscInfoCnt; i++)
    {
        pstMiscChildNode = mi_common_CjsonGetArrayItem(pstMiscNode, i);
        if (pstMiscChildNode == NULL)
        {
            return MI_SUCCESS;
        }
        MI_DISP_COMMON_ParseMiscInfo(pstMiscChildNode, &apstMiscCfgInfo[i]);
    }
    DBG_EXIT_OK(807, "");
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_ParsePQInfo(cJSON *pstDispNodeData, MI_DISP_COMMON_PqInfo_t *pstPqInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char *pTmp;
    char szSectionName[64];
    cJSON *pstPqData;

    CamOsMemset(szSectionName, 0, sizeof(szSectionName));
    CamOsSnprintf(szSectionName, sizeof(szSectionName), "PQ");
    pstPqData = mi_common_CjsonGetObjectItem(pstDispNodeData, szSectionName);
    if (pstPqData == NULL)
    {
        goto EXIT;
    }
    pstPqInfo->bEnable = MI_DISP_COMMON_GetIntWithExist(pstPqData, "m_bEnable", 0, NULL);
    pTmp = MI_DISP_COMMON_GetStr(pstPqData, "m_pFilePath", NULL);
    if (pTmp == NULL)
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    CamOsStrncpy(pstPqInfo->szPath, pTmp, sizeof(pstPqInfo->szPath) - 1);
EXIT:
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_GetPqDataSize(cJSON *pstDispNodeData)
{
    MI_S32 MVar1;
    MI_DISP_COMMON_PqInfo_t stPqInfo;

    CamOsMemset(&stPqInfo,0,0x8c);
    MVar1 = MI_DISP_COMMON_ParsePQInfo(pstDispNodeData,&stPqInfo);
    if (MVar1 == 0)
    {
        if ((stPqInfo.bEnable != 0) && (stPqInfo.u32Size = MI_DISP_COMMON_GetFileSize(stPqInfo.szPath), stPqInfo.u32Size == 0))
            stPqInfo.u32Size = 0;
    }
    else
    {
        DBG_INFO(846, "fail\n");
        stPqInfo.u32Size = 0;
    }
    return stPqInfo.u32Size;
}

MI_S32 MI_DISP_COMMON_LoadPQInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo)
{
    MI_S32 MVar2;
    MI_U8 *pu8OutBuf;
    MI_U32 u32BufSize;
    MI_U32 MVar3;

    DBG_ENTER(866, "");
    MVar2 = MI_DISP_COMMON_ParsePQInfo(pstParamInfo->pstDispNode,&pstParamInfo->stPqInfo);
    if ((MVar2 == 0) && (((pu8OutBuf = pstParamInfo->stPqInfo.pu8Data, MVar3 = 0, pu8OutBuf == NULL || (u32BufSize = pstParamInfo->stPqInfo.u32Size, u32BufSize == 0)) || (MVar3 = MI_DISP_COMMON_ReadFile(pstParamInfo->stPqInfo.szPath,pu8OutBuf,u32BufSize), pstParamInfo->stPqInfo.u32Size == MVar3))))
    {
        DBG_EXIT_OK(883, "");
    }
    else
        MVar3 = 0x1f;
    return MVar3;
}

MI_S32 MI_DISP_COMMON_GetPanelInfoCnt(cJSON *pstDispNodeData, const char **apszPnlNameList, MI_S32 s32PnlListCnt)
{
    MI_S32 s32PanelInfoTotalCnt = 0;
    cJSON *pstPnlNameArray;
    MI_S32 s32PnlCnt;
    MI_S32 i;
    cJSON *pstContent;

    DBG_ENTER(895, "");
    pstContent = mi_common_CjsonGetObjectItem(pstDispNodeData, "content");
    if (pstContent == NULL)
    {
        DBG_ERR(899, "content is null\n");
        return 0;
    }
    for (i = 0; i < s32PnlListCnt; i++)
    {
        pstPnlNameArray = mi_common_CjsonGetObjectItem(pstContent, apszPnlNameList[i]);
        if (pstPnlNameArray == NULL)
        {
            continue;
        }
        s32PnlCnt = MI_DISP_COMMON_GetArraySize(pstPnlNameArray, apszPnlNameList[i], 0);
        if (s32PnlCnt)
        {
            s32PanelInfoTotalCnt += s32PnlCnt;
        }
        else
        {
            DBG_INFO(916, "Array Cnt=%d\n", s32PnlCnt);
        }
    }
    DBG_EXIT_OK(921, "");
    return s32PanelInfoTotalCnt;
}

MI_S32 MI_DISP_COMMON_GetMiscInfoCnt(cJSON *pstDispNodeData)
{
    MI_S32 s32MiscCnt = 0;
    cJSON *pstMiscDev = mi_common_CjsonGetObjectItem(pstDispNodeData, "MISC_DISP");

    if (pstMiscDev && pstMiscDev->type == cJSON_Array)
    {
        s32MiscCnt = mi_common_CjsonGetArraySize(pstMiscDev);
    }
    return s32MiscCnt;
}

MI_S32 MI_DISP_COMMON_Init(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, const char **apszPnlNameList, MI_S32 s32PnlListCnt)
{
    MI_S32 MVar2;
    MI_U32 MVar3;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *p0;
    int iVar4;
    int iVar7;
    cJSON *pstDispNodeData;
    u32 p0_00;

    DBG_ENTER(947, "");
    pstDispNodeData = pstParamInfo->pstDispNode;
    if (pstDispNodeData == NULL)
    {
        DBG_ERR(950, "dispNode is NULL\n");
    }
    else
    {
        if (pstParamInfo->bPanelInfoEnable != 0)
        {
            MVar2 = MI_DISP_COMMON_GetPanelInfoCnt(pstDispNodeData,apszPnlNameList,s32PnlListCnt);
            pstParamInfo->s32PanelInfoCnt = MVar2;
        }
        if (pstParamInfo->bMiscInfoEnable != 0)
        {
            MVar2 = MI_DISP_COMMON_GetMiscInfoCnt(pstDispNodeData);
            pstParamInfo->s32MiscInfoCnt = MVar2;
        }
        if (pstParamInfo->bPqInfoEnable != 0)
        {
            MVar3 = MI_DISP_COMMON_GetPqDataSize(pstDispNodeData);
            pstParamInfo->stPqInfo.u32Size = MVar3;
        }
        DBG_INFO(967, "s32PanelInfoCnt[%d] s32MiscInfoCnt[%d]\n", pstParamInfo->s32PanelInfoCnt, pstParamInfo->s32MiscInfoCnt);
        p0_00 = pstParamInfo->s32PanelInfoCnt * 0x1a8 + pstParamInfo->s32MiscInfoCnt * 0x10 + pstParamInfo->stPqInfo.u32Size;
        p0 = CamOsMemAlloc(p0_00);
        if (p0 == NULL)
            MI_SYS_Proc_BugOn(0x3cc);
        CamOsMemset(p0,0,p0_00);
        DBG_INFO(974, "size: %d\n", p0_00);
        if (pstParamInfo->s32PanelInfoCnt < 1)
        {
            iVar4 = 0;
        }
        else
        {
            pstParamInfo->apstPanelInfo = p0;
            iVar4 = pstParamInfo->s32PanelInfoCnt * 0x1a8;
        }
        iVar7 = pstParamInfo->s32MiscInfoCnt;
        if (0 < iVar7)
        {
            pstParamInfo->apstMiscCfgInfo = (MI_DISP_COMMON_MiscInfo_t *)(p0->pPanelName + iVar4);
            iVar4 = iVar4 + iVar7 * 0x10;
        }
        if (pstParamInfo->stPqInfo.u32Size != 0)
            pstParamInfo->stPqInfo.pu8Data = (void *)(p0->pPanelName + iVar4);
    }
    DBG_EXIT_OK(992, "");
    return 0;
}

MI_S32 MI_DISP_COMMON_DeInit(MI_DISP_COMMON_ParamInfo_t *pstParamInfo)
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *p0;
    MI_U32 *pMVar2;
    MI_U8 *p0_00;
    u32 uVar3;
    u32 uVar4;

    uVar4 = 0;
    DBG_ENTER(1003, "");
    while ( 1 )
    {
        uVar3 = uVar4 & 0xff;
        p0 = pstParamInfo->apstPanelInfo;
        if (pstParamInfo->s32PanelInfoCnt <= (int)uVar3)
            break;
        pMVar2 = p0[uVar3].stMcuInfo.stMcuAutoCmd.pu32CmdBuf;
        if (pMVar2 != NULL)
        {
            CamOsMemRelease(pMVar2);
            p0[uVar3].stMcuInfo.stMcuAutoCmd.pu32CmdBuf = NULL;
            p0[uVar3].stMcuInfo.stMcuAutoCmd.u32CmdBufSize = 0;
        }
        pMVar2 = p0[uVar3].stMcuInfo.stMcuInitCmd.pu32CmdBuf;
        if (pMVar2 != NULL)
        {
            CamOsMemRelease(pMVar2);
            p0[uVar3].stMcuInfo.stMcuInitCmd.pu32CmdBuf = NULL;
            p0[uVar3].stMcuInfo.stMcuInitCmd.u32CmdBufSize = 0;
        }
        p0_00 = p0[uVar3].stMpdInfo.pu8CmdBuf;
        if (p0_00 != NULL)
        {
            CamOsMemRelease(p0_00);
            p0[uVar3].stMpdInfo.pu8CmdBuf = NULL;
            p0[uVar3].stMpdInfo.u32CmdBufSize = 0;
        }
        uVar4 = uVar4 + 1;
    }
    if (p0 != NULL)
    {
        CamOsMemRelease(p0);
        pstParamInfo->s32PanelInfoCnt = 0;
        pstParamInfo->apstPanelInfo = NULL;
    }
    DBG_EXIT_OK(1034, "");
    return 0;
}

MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *MI_DISP_COMMON_GetPanelInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo,
                                                                      MI_DISP_Interface_e eIntfType, MI_DISP_OutputTiming_e eTiming)
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pPanelInfo = pstParamInfo->aapstPanelInfo[eIntfType][eTiming];

    if (pPanelInfo == NULL)
    {
        DBG_INFO(1045, "eIntfType = %d eTiming = %d not found\n", eIntfType, eTiming);
    }
    return pPanelInfo;
}

MI_S32 MI_DISP_COMMON_ConvertTimingToRes(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;

    switch (pstDevRes->stPubAttr.eIntfSync)
    {
        case E_MI_DISP_OUTPUT_PAL:
        case E_MI_DISP_OUTPUT_576i50:
        case E_MI_DISP_OUTPUT_576P50:
            u16Width = 720;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
        case E_MI_DISP_OUTPUT_480i60:
        case E_MI_DISP_OUTPUT_480P60:
            u16Width = 720;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            u16Width = 960;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            u16Width = 960;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_848x480_60:
            u16Width = 848;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_720P50:
        case E_MI_DISP_OUTPUT_720P60:
        case E_MI_DISP_OUTPUT_1280x720_5994:
        case E_MI_DISP_OUTPUT_1280x720_2997:
        case E_MI_DISP_OUTPUT_720P24:
        case E_MI_DISP_OUTPUT_720P25:
        case E_MI_DISP_OUTPUT_720P30:
        case E_MI_DISP_OUTPUT_720I25:
        case E_MI_DISP_OUTPUT_720I30:
        case E_MI_DISP_OUTPUT_720I50:
        case E_MI_DISP_OUTPUT_720I60:
            u16Width = 1280;
            u16Height = 720;
            break;
        case E_MI_DISP_OUTPUT_1280x768_60:
            u16Width = 1280;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1280x960_60:
            u16Width = 1280;
            u16Height = 960;
            break;
        case E_MI_DISP_OUTPUT_1360x768_60:
            u16Width = 1360;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1400x1050_60:
            u16Width = 1400;
            u16Height = 1050;
            break;
        case E_MI_DISP_OUTPUT_1600x900_60:
            u16Width = 1600;
            u16Height = 900;
            break;
        case E_MI_DISP_OUTPUT_1920x1440_60:
            u16Width = 1920;
            u16Height = 1440;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
        case E_MI_DISP_OUTPUT_1080P25:
        case E_MI_DISP_OUTPUT_1080P30:
        case E_MI_DISP_OUTPUT_1080I50:
        case E_MI_DISP_OUTPUT_1080I60:
        case E_MI_DISP_OUTPUT_1080P50:
        case E_MI_DISP_OUTPUT_1080P60:
        case E_MI_DISP_OUTPUT_1920x1080_5994:
        case E_MI_DISP_OUTPUT_1920x1080_2997:
        case E_MI_DISP_OUTPUT_1920x1080_2398:
        case E_MI_DISP_OUTPUT_1080I25:
        case E_MI_DISP_OUTPUT_1080I30:
            u16Width = 1920;
            u16Height = 1080;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            u16Width = 640;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            u16Width = 800;
            u16Height = 600;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            u16Width = 1024;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            u16Width = 1280;
            u16Height = 1024;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            u16Width = 1366;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            u16Width = 1440;
            u16Height = 900;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            u16Width = 1280;
            u16Height = 800;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            u16Width = 1680;
            u16Height = 1050;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            u16Width = 1920;
            u16Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            u16Width = 1600;
            u16Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            u16Width = 1920;
            u16Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
        case E_MI_DISP_OUTPUT_2560x1440_50:
        case E_MI_DISP_OUTPUT_2560x1440_60:
            u16Width = 2560;
            u16Height = 1440;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            u16Width = 2560;
            u16Height = 1600;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_25:
        case E_MI_DISP_OUTPUT_3840x2160_30:
        case E_MI_DISP_OUTPUT_3840x2160_60:
        case E_MI_DISP_OUTPUT_3840x2160_2997:
        case E_MI_DISP_OUTPUt_3840x2160_24:
            u16Width = 3840;
            u16Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_USER:
            u16Width = pstDevRes->stPubAttr.stSyncInfo.u16Hact;
            u16Height = pstDevRes->stPubAttr.stSyncInfo.u16Vact;
            break;
        default:
            u16Width = 0;
            u16Height = 0;
            break;
    }
    *pu16Width = u16Width;
    *pu16Height = u16Height;
    return s32Ret;
}

MI_DISP_IMPL_LayerCapability_t *MI_DISP_COMMON_GetLayerCapability(MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg, MI_U32 u32LayerId)
{
    MI_S32 i;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability;

    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        pstLayerCapability = &pstCapabilityCfg->astLayerCapability[i];
        if (pstLayerCapability->u32LayerId == u32LayerId)
        {
            return pstLayerCapability;
        }
    }
    DBG_ERR(1234, "Not found. u32LayerId: %u\n", u32LayerId);
    return NULL;
}

MI_S32 MI_DISP_COMMON_GetInputPortBufConfig(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_FrameBufExtraConfig_t *pstBufCfg)
{
    MI_S32 MVar1;
    MI_U16 MVar2;
    MI_DISP_IMPL_LayerRes_t *pMVar3;

    if (pstChnRes == NULL)
        MI_SYS_Proc_BugOn(0x4db);
    pMVar3 = pstChnRes->pstLayerRes;
    if (pMVar3 == NULL)
        MI_SYS_Proc_BugOn(0x4dd);
    CamOsMemset(pstBufCfg,0,0xc);
    if (pMVar3->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_NONE)
    {
        pstBufCfg->u16BufHAlignment = 0x10;
        MVar2 = 2;
    }
    else
    {
        pstBufCfg->u16BufHAlignment = 0x80;
        MVar2 = 0x20;
    }
    pstBufCfg->u16BufVAlignment = MVar2;
    pstBufCfg->u16BufChromaAlignment = MVar2;
    if (pstChnRes->stInputPortAttr.eDecompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        pstBufCfg->u16BufHAlignment = 0x40;
        pstBufCfg->u16BufVAlignment = 2;
        pstBufCfg->u16BufChromaAlignment = 2;
    }
    MVar1 = g_stModuleParam.s32InBufExtraSize;
    pstBufCfg->bClearPadding = 0;
    pstBufCfg->u16BufExtraSize = (MI_U16)MVar1;
    DBG_INFO(1269, "[layer:%d][port:%d] Input Port HAlignment:%d VAlignment:%d, ChromAlignment:%d, u16BufExtraSize:%hu\n", pMVar3->u32LayerId, (u32)pstChnRes->u8PortId, (u32)pstBufCfg->u16BufHAlignment, (u32)pstBufCfg->u16BufVAlignment, (u32)pstBufCfg->u16BufChromaAlignment, (u32)pstBufCfg->u16BufExtraSize);
    return 0;
}

MI_BOOL MI_DISP_COMMON_IsValidLayerId(MI_U32 u32LayerId)
{
    return MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg, u32LayerId) != NULL;
}

MI_S32 MI_DISP_COMMON_EnableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;

    CamOsMemset(&stInputAlignment,0,0xc);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    MI_DISP_COMMON_GetInputPortBufConfig(pstChnRes,&stInputAlignment);
    g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (pstDevRes->hDevSysHandle,pstChnRes->u16ChnId,0,0,&stInputAlignment);
    g_mi_sys_internal_apis.mi_sys_EnableChannel(pstDevRes->hDevSysHandle,pstChnRes->u16ChnId);
    g_mi_sys_internal_apis.mi_sys_EnableInputPort (pstDevRes->hDevSysHandle,pstChnRes->u16ChnId,0,0);
    pstChnRes->eChnStatus = (pstChnRes->eChnStatus & ~E_MI_DISP_IMPL_CHNSTATUS_STOP) | E_MI_DISP_IMPL_CHNSTATUS_ENABLE;
    pstChnRes->bFirstShowFrame = 1;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return 0;
}

MI_U32 MI_DISP_COMMON_GetVideoLayerType(MI_U32 u32LayerId)
{
    MI_U32 MVar1;

    MVar1 = 0;
    if (u32LayerId != 0)
        MVar1 = 0xff;
    return MVar1;
}

static MI_S32 _MI_DISP_COMMON_GetLayerResIdleIndex(void)
{
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_S32 i;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        pstLayerRes = g_stDispModRes.apstLayerRes[i];
        if (pstLayerRes == NULL)
        {
            return i;
        }
    }
    DBG_INFO(1347, "Not found idle index\n");
    return 0;
}

MI_U32 MI_DISP_COMMON_GetLayerPortCnt(MI_U32 u32LayerId)
{
    MI_DISP_IMPL_LayerCapability_t *pMVar1;

    pMVar1 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,u32LayerId);
    return pMVar1->u32PortCnt;
}

MI_DISP_IMPL_LayerRes_t *MI_DISP_COMMON_CreateVideoLayerRes(MI_U32 u32LayerId)
{
    MI_BOOL MVar1;
    MI_DISP_IMPL_LayerRes_t *p0;
    MI_U32 MVar3;
    MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType;
    MI_S32 MVar4;
    u32 p0_00;

    MVar1 = MI_DISP_COMMON_IsValidLayerId(u32LayerId);
    if (MVar1 == 0)
    {
        p0 = NULL;
    }
    else
    {
        p0 = MI_DISP_COMMON_GetLayerRes(u32LayerId);
        if (p0 == NULL)
        {
            DBG_ENTER(1381, "u32LayerId: %d\n", u32LayerId);
            MVar3 = MI_DISP_COMMON_GetLayerPortCnt(u32LayerId);
            p0_00 = ((MVar3 * 4 + 0x1f) >> 5) * 4 + 0x78;
            p0 = CamOsMemAlloc(p0_00);
            if (p0 == NULL)
                MI_SYS_Proc_BugOn(0x56a);
            CamOsMemset(p0,0,p0_00);
            p0->pBatchBitMap = (long unsigned int *)&p0[1].u32LayerId;
            CamOsTsemInit(&p0->stLayerResSem,1);
            CAM_OS_INIT_LIST_HEAD(&p0->stLayerChnRefer);
            p0->u32BindDispId = 0xff;
            CAM_OS_INIT_LIST_HEAD(p0->astFuncInfoHead);
            CAM_OS_INIT_LIST_HEAD(p0->astFuncInfoHead + 1);
            CAM_OS_INIT_LIST_HEAD(p0->astFuncInfoHead + 2);
            CAM_OS_INIT_LIST_HEAD(p0->astFuncInfoHead + 3);
            eVidLayerType = MI_DISP_COMMON_GetVideoLayerType(u32LayerId);
            DRV_DISP_IF_VideoLayerCreateInstance(&g_stDispHalAlloc,eVidLayerType,&p0->pVideoLayerObj);
            p0->u32LayerType = eVidLayerType;
            p0->u32LayerId = u32LayerId;
            MVar4 = _MI_DISP_COMMON_GetLayerResIdleIndex();
            g_stDispModRes.apstLayerRes[MVar4] = p0;
            DBG_INFO(1407, "layer%d create success\n", u32LayerId);
            DBG_EXIT_OK(1409, "");
        }
    }
    return p0;
}

void MI_DISP_COMMON_EnsureDoubleBufFired(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    void *p0;
    int iVar1;
    u32 p1;
    int iVar2;
    int iVar3;
    int iVar4;
    u64 uVar5;
    u64 uVar6;

    iVar3 = (int)pstDevRes->stDevIrqInfo.u64IrqCnt;
    iVar4 = *(int *)((int)&pstDevRes->stDevIrqInfo.u64IrqCnt + 4);
    iVar2 = 2;
    do
    {
        uVar5 = CamOsGetTimeInMs();
        p0 = _CamOsConditionTokenAlloc(&pstDevRes->stWaitIsrTcond);
        p1 = 500;
        do
        {
            if ((*(int *)((int)&pstDevRes->stDevIrqInfo.u64IrqCnt + 4) != iVar4 || (int)pstDevRes->stDevIrqInfo.u64IrqCnt != iVar3) || (iVar1 = _CamOsConditionTokenTimedWait(p0,p1), iVar1 != 0))
                break;
            uVar6 = CamOsGetTimeInMs();
            p1 = ((int)uVar5 + 500) - (int)uVar6;
        } while (p1 < 0x1f5);
        _CamOsConditionTokenFree(&pstDevRes->stWaitIsrTcond,p0);
        if (iVar2 == 1)
            return;
        iVar3 = (int)pstDevRes->stDevIrqInfo.u64IrqCnt;
        iVar4 = *(int *)((int)&pstDevRes->stDevIrqInfo.u64IrqCnt + 4);
        iVar2 = 1;
    } while ( 1 );
}

MI_S32 MI_DISP_COMMON_SetChnRotateMode(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_RotateMode_e eRotateMode)
{
    struct MI_DISP_IMPL_DevRes_s *pMVar2;

    pMVar2 = pstChnRes->pstLayerRes->pstDevRes;
    if (eRotateMode == E_MI_DISP_ROTATE_NONE)
    {
        g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg (pMVar2->hDevSysHandle,pstChnRes->u16ChnId,0,0,0);
        pMVar2->stSramInfo.s32SramOffset = pMVar2->stSramInfo.s32SramOffset - pstChnRes->u32SramSize ;
        DBG_INFO(1440, "PortId: %d, free sram. size: %d\n", (u32)pstChnRes->u8PortId, pstChnRes->u32SramSize);
        if (pMVar2->stSramInfo.s32SramOffset < 1)
        {
            pMVar2->stSramInfo.bNeedSram = 0;
            pMVar2->stSramInfo.phySramAddr = 0;
            pMVar2->stSramInfo.u32SramSize = 0;
            pMVar2->stSramInfo.s32SramOffset = 0;
            DBG_INFO(1447, "DevId: %d, free sram.\n", (u32)pMVar2->u8DevId);
        }
        pstChnRes->u32SramSize = 0;
        pstChnRes->phySramAddr = 0;
    }
    else
    {
        g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg (pMVar2->hDevSysHandle,pstChnRes->u16ChnId,0,0, (((u64)(u32)(0x20000000) << 32) | (u32)(eRotateMode & 0x3ff)));
        if (pMVar2->stSramInfo.u32SramSize == 0)
        {
            pMVar2->stSramInfo.bNeedSram = 1;
            DBG_INFO(1460, "DevId: %d, malloc sram. size: %d\n", (u32)pMVar2->u8DevId, pMVar2->stSramInfo.u32SramSize);
        }
    }
    return 0;
}

MI_S32 MI_DISP_COMMON_InputVideoMute(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    u8 bVar1;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pMVar2;
    MI_DISP_RotateConfig_t stMhalRotateConfig;
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;

    pMVar2 = pstChnRes->pstLayerRes;
    pstDevRes = pMVar2->pstDevRes;
    DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj,0);
    bVar1 = pstChnRes->u8PortId;
    if ((bVar1 == E_MI_DISP_ROTATE_NONE) && (pMVar2->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE))
    {
        CamOsMemset(&stMhalRotateConfig,0,4);
        stMhalRotateConfig.eRotateMode = (u32)bVar1;
        DRV_DISP_IF_InputPortRotate(pstChnRes->pInputPortObj,&stMhalRotateConfig);
    }
    CamOsMemset(&stRegFlipCfg,0,8);
    stRegFlipCfg.bEnable = 1;
    stRegFlipCfg.pCmdqInf = NULL;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj,&stRegFlipCfg);
    if (1 < pstDevRes->stPubAttr.eIntfType - E_MI_DISP_INTF_MCU)
        MI_DISP_COMMON_EnsureDoubleBufFired(pstDevRes);
    return 0;
}

MI_S32 MI_DISP_COMMON_WaitCleanInputPortTaskDone(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    int iVar1;
    MI_BOOL bVar2;
    MI_U64 MVar3;
    MI_U64 MVar4;

    MVar3 = MI_DISP_COMMON_GetTimestamp();
    while ( 1 )
    {
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (pstDevRes->hDevSysHandle,pstDevRes->stDevPassRes.u8PassId,pstChnRes->u16ChnId,0) ;
        if (((pstChnRes->pstPendingTask == NULL) && (pstChnRes->pstFiredTask == NULL)) && (pstChnRes->pstOnScreenTask == NULL))
            return 0;
        MVar4 = MI_DISP_COMMON_GetTimestamp();
        iVar1 = (int)((MVar4 - MVar3) >> 0x20);
        bVar2 = iVar1 == 0;
        if (iVar1 == 0)
            bVar2 = (u32)(MVar4 - MVar3) < 2000000;
        if (!bVar2)
            break;
        CamOsMsSleep(10);
    }
    DBG_WRN(1514, "clean buf timeout\n");
    return 0;
}

MI_S32 MI_DISP_COMMON_DisableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    CamOsTsem_t *p0;

    p0 = &pstChnRes->stChnResSem;
    CamOsTsemDown(p0);
    pstChnRes->eChnStatus = pstChnRes->eChnStatus | E_MI_DISP_IMPL_CHNSTATUS_STOP;
    CamOsTsemUp(p0);
    if (pstChnRes->bFirstShowFrame != 0)
        MI_DISP_COMMON_EnsureDoubleBufFired(pstDevRes);
    MI_DISP_COMMON_InputVideoMute(pstChnRes);
    if (pstChnRes->pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
        MI_DISP_COMMON_SetChnRotateMode(pstChnRes,E_MI_DISP_ROTATE_NONE);
    g_mi_sys_internal_apis.mi_sys_DisableInputPort (pstDevRes->hDevSysHandle,pstChnRes->u16ChnId,0,0,0);
    g_mi_sys_internal_apis.mi_sys_DisableChannel(pstDevRes->hDevSysHandle,pstChnRes->u16ChnId);
    CamOsTsemDown(p0);
    pstChnRes->eChnStatus = pstChnRes->eChnStatus & ~(E_MI_DISP_IMPL_CHNSTATUS_ENABLE|E_MI_DISP_IMPL_CHNSTATUS_CROP);
    pstChnRes->eSyncMode = E_MI_DISP_SYNC_MODE_FREE_RUN;
    CamOsMemset(&pstChnRes->stDispCheckBuffInfo,0,0x20);
    CamOsTsemUp(p0);
    MI_DISP_COMMON_WaitCleanInputPortTaskDone(pstDevRes,pstChnRes);
    DBG_EXIT_OK(1555, "");
    return 0;
}

MI_S32 MI_DISP_COMMON_OpenFile(CamFsFd *ptFd, const char *pathname, MI_BOOL bOpenForWrite)
{
    if (CamFsOpen(ptFd, pathname, bOpenForWrite ? CAM_FS_O_WRONLY | CAM_FS_O_CREAT | CAM_FS_O_TRUNC : CAM_FS_O_RDONLY, 0644) != CAM_FS_OK)
    {
        DBG_ERR(1565, "open file:%s failed\n", pathname);
        return MI_ERR_DISP_FAILED;
    }
    CamFsSeek(*ptFd, 0, CAM_FS_SEEK_SET);
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_WriteFile(CamFsFd tFd, const void *pBuf, MI_U32 u32BufSize)
{
    if (CamFsWrite(tFd, pBuf, u32BufSize) != u32BufSize)
    {
        DBG_ERR(1578, "write file failed\n");
        return MI_ERR_DISP_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_CloseFile(CamFsFd tFd)
{
    if (CamFsClose(tFd) != CAM_FS_OK)
    {
        DBG_ERR(1589, "close file failed\n");
        return MI_ERR_DISP_FAILED;
    }
    return MI_SUCCESS;
}

void MI_DISP_COMMON_DumpFrameToFile(MI_SYS_BufInfo_t *pstBufInfo, MI_S8 *s8FilePath)
{
    void *pVirAddr = NULL;
    MI_U32 u32BufSize = 0;
    CamFsFd tFd = NULL;

    if (MI_DISP_COMMON_OpenFile(&tFd, (const char *)s8FilePath, TRUE) != MI_SUCCESS)
    {
        return;
    }
    DBG_INFO(1609, "dumpframe(width:%d height:%d stride:%d size:%d) to %s\n", pstBufInfo->stFrameData.u16Width,
             pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u32BufSize, s8FilePath);
    if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        goto Exit;
    }
    u32BufSize = pstBufInfo->stFrameData.u32BufSize;
    pVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], u32BufSize, FALSE);
    if (pVirAddr == NULL)
    {
        goto Exit;
    }
    if (MI_DISP_COMMON_WriteFile(tFd, pVirAddr, u32BufSize) != MI_SUCCESS)
    {
        DBG_INFO(1638, "write file failed\n");
    }
    else
    {
        DBG_INFO(1643, "dump frame buff(width:%d height:%d stride:%d) success\n", pstBufInfo->stFrameData.u16Width,
                 pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0]);
    }
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirAddr);
Exit:
    if (tFd)
    {
        MI_DISP_COMMON_CloseFile(tFd);
    }
}

static MI_U32 _MI_DISP_COMMON_GetChnPendingTaskCnt(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    mi_sys_ChnBufInfo_t stSysChnBufInfo;

    g_mi_sys_internal_apis.mi_sys_GetChnBufInfo (pstDevRes->hDevSysHandle,pstChnRes->u16ChnId,0,&stSysChnBufInfo);
    return stSysChnBufInfo.au16InputPortBufPendingCnt[0] - 1;
}

MI_U32 MI_DISP_COMMON_CheckPreStreamStop(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_ERR_DISP_FAILED;
    MI_U32 u32PendingTaskCnt;
    MI_U32 u32VsyncInterval;
    MI_U64 u64CurrentTime = MI_DISP_COMMON_GetTimestamp();

    if (pstChnRes->pstOnScreenTask == NULL)
    {
        goto Exit;
    }
    if (!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
    {
        goto Exit;
    }
    u32VsyncInterval = pstDevRes->u32VsyncInterval;
    u32PendingTaskCnt = _MI_DISP_COMMON_GetChnPendingTaskCnt(pstDevRes, pstChnRes);
    if (u64CurrentTime - pstChnRes->u64LastFiredTimeStamp >= u32VsyncInterval * 3 || u32PendingTaskCnt == 0)
    {
        s32Ret = MI_SUCCESS;
    }
Exit:
    return s32Ret;
}

MI_BOOL MI_DISP_COMMON_CheckFrameBufIsValid(MI_SYS_BufInfo_t *pstInFrameBufInfo, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_SYS_PixelFormat_e MVar3;
    u32 v2;

    v2 = (u32)pstChnRes->pstLayerRes->pstDevRes->u8DevId;
    if (pstInFrameBufInfo->eBufType - E_MI_SYS_BUFDATA_FRAME < 2)
    {
        if (pstInFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
        {
            if (pstInFrameBufInfo->stFrameData.eTileMode == E_MI_SYS_FRAME_TILE_MODE_NONE)
            {
                DBG_ERR(1745, "[dev:%d][chn:%d] invaild meta data\n", v2, (u32)pstChnRes->u16ChnId);
                return 0;
            }
            return 1;
        }
        MVar3 = pstInFrameBufInfo->stFrameData.ePixelFormat;
        if ((MVar3 < E_MI_SYS_PIXEL_FRAME_FBC_420) && ((int)((0x65c0fU >> (MVar3 & 0xff)) << 0x1f) < 0))
            return 1;
        DBG_ERR(1739, "[dev:%d][chn:%d] unsupport pixelformat:%d\n", v2, (u32)pstChnRes->u16ChnId, pstInFrameBufInfo->stFrameData.ePixelFormat);
    }
    else
        DBG_ERR(1733, "[dev:%d][chn:%d] unsupport buff type:%d\n", v2, (u32)pstChnRes->u16ChnId, pstInFrameBufInfo->eBufType);
    return 0;
}

MI_BOOL MI_DISP_COMMON_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    if (u16ReadFence >= u16SwFence)
    {
        return u16ReadFence - u16SwFence < 0x8000U;
    }
    return u16ReadFence + 0x10000 - u16SwFence < 0x8000U;
}

MI_BOOL MI_DISP_COMMON_CheckChnTaskDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_BOOL bCMDQEmptyIdle = FALSE;
    MI_U16 u16HwDummyRegVal = 0;
    MI_DISP_IMPL_DevRes_t *pstDevRes = pstChnRes->pstLayerRes->pstDevRes;

    if (pstDevRes->stDevIrqInfo.u64IrqCnt <= (MI_U32)pstChnRes->pstFiredTask->pInputTaskDrvPrivData)
    {
        return FALSE;
    }
    if (pstMHALCMDQ)
    {
        pstMHALCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstMHALCMDQ, &u16HwDummyRegVal);
        if (MI_DISP_COMMON_CheckFenceDone(u16HwDummyRegVal, pstChnRes->pstFiredTask->u16TaskFence))
        {
            DBG_TASK(1777,
                     "[dev:%d][chn:%d] input buff[%llx-%llx] fence is updated, sw fence:%hu, hw dummy:%hu irqnum:%llu, priv:%d, "
                     "timestamp:%lld\n",
                     pstDevRes->u8DevId, pstChnRes->pstFiredTask->u16ChnId,
                     pstChnRes->pstFiredTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0],
                     pstChnRes->pstFiredTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[1], pstChnRes->pstFiredTask->u16TaskFence,
                     u16HwDummyRegVal, pstDevRes->stDevIrqInfo.u64IrqCnt, (MI_U32)pstChnRes->pstFiredTask->pInputTaskDrvPrivData,
                     MI_DISP_COMMON_GetTimestamp());
            return TRUE;
        }
        pstMHALCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstMHALCMDQ, &bCMDQEmptyIdle);
        if (bCMDQEmptyIdle)
        {
            DBG_TASK(1792, "[dev:%d][chn:%d] cmdq is idle, but fence is not updated, sw fence:%hu, hw dummy:%hu\n", pstDevRes->u8DevId,
                     pstChnRes->pstFiredTask->u16ChnId, pstChnRes->pstFiredTask->u16TaskFence, u16HwDummyRegVal);
        }
        else
        {
            DBG_TASK(1798,
                     "[dev:%d][chn:%d] isr come in, but task fence is not updated, sw fence:%hu, hw dummy:%hu, irqnum:%llu, priv:%d\n",
                     pstDevRes->u8DevId, pstChnRes->pstFiredTask->u16ChnId, pstChnRes->pstFiredTask->u16TaskFence, u16HwDummyRegVal,
                     pstDevRes->stDevIrqInfo.u64IrqCnt, (MI_U32)pstChnRes->pstFiredTask->pInputTaskDrvPrivData);
        }
        return FALSE;
    }
    return TRUE;
}

void MI_DISP_COMMON_PortStatusToChnStatus(const MI_DISP_InputPortStatus_e ePortStatus, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    switch (ePortStatus)
    {
        case E_MI_LAYER_INPUTPORT_STATUS_PAUSE:
            pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_PAUSE;
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_RESUME:
            pstChnRes->eChnStatus &= ~E_MI_DISP_IMPL_CHNSTATUS_PAUSE;
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_HIDE:
            pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_HIDE;
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_SHOW:
            pstChnRes->eChnStatus &= ~E_MI_DISP_IMPL_CHNSTATUS_HIDE;
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_STEP:
            pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_STEP;
            break;
        case E_MI_LAYER_INPUTPORT_STATUS_INVALID:
        case E_MI_LAYER_INPUTPORT_STATUS_REFRESH:
        case E_MI_LAYER_INPUTPORT_STATUS_NUM:
            break;
        default:
            DBG_ERR(1834, "invalid :%d\n", ePortStatus);
            break;
    }
}

MI_S32 MI_DISP_COMMON_PerfStatistics(MI_DISP_IMPL_PerfStatInfo_t *pstPerfStatInfo)
{
    MI_U64 u64TimeStamp;

    if (pstPerfStatInfo->u64CntJiffiesLast == 0)
    {
        pstPerfStatInfo->u64CntJiffiesLast = CamOsGetJiffies();
        pstPerfStatInfo->u64TimeStampLast = MI_DISP_COMMON_GetTimestamp();
        pstPerfStatInfo->au32MinIntervalUs[1] = 0xFFFFFFFF;
        pstPerfStatInfo->au32MaxIntervalUs[1] = 0;
        if (pstPerfStatInfo->u64StatDurationSec == 0)
        {
            pstPerfStatInfo->u64StatDurationSec = 1;
        }
        return MI_SUCCESS;
    }
    pstPerfStatInfo->u64Cnt++;
    if (pstPerfStatInfo->u64Cnt == 0)
    {
        MI_U32 _u32StatDurationSec = pstPerfStatInfo->u64StatDurationSec;

        CamOsMemset(pstPerfStatInfo, 0, sizeof(MI_DISP_IMPL_PerfStatInfo_t));
        pstPerfStatInfo->u64StatDurationSec = _u32StatDurationSec;
        return MI_SUCCESS;
    }
    u64TimeStamp = MI_DISP_COMMON_GetTimestamp();
    pstPerfStatInfo->u32IntervalUs = u64TimeStamp - pstPerfStatInfo->u64TimeStampLast;
    pstPerfStatInfo->u64TimeStampLast = u64TimeStamp;
    pstPerfStatInfo->au32MaxIntervalUs[1] = pstPerfStatInfo->u32IntervalUs > pstPerfStatInfo->au32MaxIntervalUs[1]
                                                ? pstPerfStatInfo->u32IntervalUs
                                                : pstPerfStatInfo->au32MaxIntervalUs[1];
    pstPerfStatInfo->au32MinIntervalUs[1] = pstPerfStatInfo->u32IntervalUs < pstPerfStatInfo->au32MinIntervalUs[1]
                                                ? pstPerfStatInfo->u32IntervalUs
                                                : pstPerfStatInfo->au32MinIntervalUs[1];
    if (CamOsJiffiesDiff(pstPerfStatInfo->u64CntJiffiesLast, CamOsGetJiffies()) >= pstPerfStatInfo->u64StatDurationSec * CamOsGetHz())
    {
        pstPerfStatInfo->u64CntJiffiesDiff = CamOsJiffiesDiff(pstPerfStatInfo->u64CntJiffiesLast, CamOsGetJiffies());
        pstPerfStatInfo->u64CntJiffiesLast = CamOsGetJiffies();
        pstPerfStatInfo->u64CntDiff = pstPerfStatInfo->u64Cnt - pstPerfStatInfo->u64CntLast;
        pstPerfStatInfo->u64CntLast = pstPerfStatInfo->u64Cnt;
        pstPerfStatInfo->au32MinIntervalUs[0] = pstPerfStatInfo->au32MinIntervalUs[1];
        pstPerfStatInfo->au32MaxIntervalUs[0] = pstPerfStatInfo->au32MaxIntervalUs[1];
        pstPerfStatInfo->au32MinIntervalUs[1] = 0xFFFFFFFF;
        pstPerfStatInfo->au32MaxIntervalUs[1] = 0;
    }
    return MI_SUCCESS;
}

MI_DISP_IMPL_DevRes_t *MI_DISP_COMMON_GetDevRes(MI_DISP_DEV u8DevId)
{
    MI_DISP_IMPL_DevRes_t *pMVar1;

    if ((u8DevId < 0) || (g_stDispModRes.stCapabilityCfg.u32DeviceCnt <= (u32)u8DevId))
    {
        DBG_ERR(1886, "Invalid Dev:%d\n", u8DevId);
        pMVar1 = NULL;
    }
    else
        pMVar1 = g_stDispModRes.apstDevRes[u8DevId];
    return pMVar1;
}

MI_DISP_IMPL_LayerRes_t *MI_DISP_COMMON_GetLayerRes(MI_DISP_LAYER u32LayerId)
{
    MI_DISP_IMPL_LayerRes_t *pMVar1;
    MI_U32 MVar2;

    MVar2 = 0;
    while ( 1 )
    {
        if (g_stDispModRes.stCapabilityCfg.u32LayerCnt == MVar2)
        {
            DBG_INFO(1912, "Not found. u32LayerId: %u\n", u32LayerId);
            return NULL;
        }
        pMVar1 = g_stDispModRes.apstLayerRes[MVar2];
        if ((pMVar1 != NULL) && (pMVar1->u32LayerId == u32LayerId))
            break;
        MVar2 = MVar2 + 1;
    }
    return pMVar1;
}

MI_DISP_IMPL_InputChnRes_t *MI_DISP_COMMON_GetChnRes(MI_DISP_LAYER u32LayerId, MI_DISP_INPUTPORT u32PortId)
{
    MI_BOOL MVar1;
    MI_DISP_IMPL_LayerRes_t *pMVar2;
    struct CamOsListHead_t *pCVar3;

    MVar1 = MI_DISP_COMMON_IsValidLayerId(u32LayerId);
    if ((MVar1 != 0) && (pMVar2 = MI_DISP_COMMON_GetLayerRes(u32LayerId), pMVar2 != NULL))
    {
        for (pCVar3 = pMVar2->stLayerChnRefer.pNext; pCVar3 != &pMVar2->stLayerChnRefer; pCVar3 = pCVar3->pNext)
        {
            if (*(u8 *)((int)&pCVar3[1].pPrev + 2) == u32PortId)
                return (MI_DISP_IMPL_InputChnRes_t *)&pCVar3[-1].pPrev;
        }
    }
    return NULL;
}

MI_BOOL MI_DISP_COMMON_DeviceSetBackGroundColor(void *pDispDevObj, MI_U32 u32BgColor)
{
    return DRV_DISP_IF_DeviceSetBackGroundColor(pDispDevObj, u32BgColor);
}

MI_BOOL MI_DISP_COMMON_VideoLayerSetPriority(void *pVideoLayerObj, MI_U32 u32Priority)
{
    return DRV_DISP_IF_VideoLayerSetPriority(pVideoLayerObj, u32Priority);
}

MI_DISP_IMPL_WbcRes_t *MI_DISP_COMMON_GetWbcDevRes(MI_DISP_DEV u8Devid)
{
    MI_DISP_IMPL_WbcRes_t *pMVar1;

    if ((u8Devid < 0) || (g_stDispModRes.stCapabilityCfg.u32WbcDeviceCnt <= (u32)u8Devid))
    {
        DBG_ERR(1956, "Invalid Wbc:%d\n", u8Devid);
        pMVar1 = NULL;
    }
    else
        pMVar1 = g_stDispModRes.apstWbcRes[u8Devid];
    return pMVar1;
}

MI_BOOL MI_DISP_COMMON_IsFrameSyncMode(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo;

    if (pstDevRes->u32Interface & ((1 << E_MI_DISP_INTF_MIPIDSI) | (1 << E_MI_DISP_INTF_MIPIDSI1)))
    {
        pstPanelInfo = (MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *)pstDevRes->pstPanelInfo;
        if (pstPanelInfo->u8FrameSyncFlag)
        {
            return TRUE;
        }
    }
    return FALSE;
}
