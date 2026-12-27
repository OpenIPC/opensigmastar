#include "cam_fs_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "drv_disp_if.h"
#include "mhal_cmdq.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_disp_common.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_macros.h"
#include "mi_disp_modparam.h"
#include "mi_disp_platform.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

MI_U64 MI_DISP_COMMON_GetTimestamp(void)
{
    CamOsTimespec_t stTimeSpec;

    CamOsMemset(&stTimeSpec, 0, sizeof(stTimeSpec));
    CamOsGetMonotonicTime(&stTimeSpec);
    return stTimeSpec.nSec * 1000000ULL + stTimeSpec.nNanoSec / 1000;
}

void MI_DISP_COMMON_PrintPnlInfo(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo)
{
    DBG_INFO(95, "pPanelName: %s\n", pstPanelInfo->pPanelName);
    DBG_INFO(96, "eIntfType: %d\n", pstPanelInfo->eIntfType);
    DBG_INFO(97, "eDisplayTiming: %d\n", pstPanelInfo->eDisplayTiming);
    if (pstPanelInfo->u8TgnPolarityFlag)
    {
        DBG_INFO(100, "u8TgnPolarityFlag: %d\n", pstPanelInfo->u8TgnPolarityFlag);
        DBG_INFO(101, "u8InvDCLK: %d\n", pstPanelInfo->stTgnPolarityInfo.u8InvDCLK);
        DBG_INFO(102, "u8InvDE: %d\n", pstPanelInfo->stTgnPolarityInfo.u8InvDE);
        DBG_INFO(103, "u8InvHSync: %d\n", pstPanelInfo->stTgnPolarityInfo.u8InvHSync);
        DBG_INFO(104, "u8InvVSync: %d\n", pstPanelInfo->stTgnPolarityInfo.u8InvVSync);
    }
    if (pstPanelInfo->u8TgnTimingFlag)
    {
        DBG_INFO(108, "u8TgnTimingFlag: %d\n", pstPanelInfo->u8TgnTimingFlag);
        DBG_INFO(109, "u16HSyncWidth: %hu\n", pstPanelInfo->stTgnTimingInfo.u16HSyncWidth);
        DBG_INFO(110, "u16HSyncBackPorch: %hu\n", pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch);
        DBG_INFO(111, "u16VSyncWidth: %hu\n", pstPanelInfo->stTgnTimingInfo.u16VSyncWidth);
        DBG_INFO(112, "u16VSyncBackPorch: %hu\n", pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch);
        DBG_INFO(113, "u16HStart: %hu\n", pstPanelInfo->stTgnTimingInfo.u16HStart);
        DBG_INFO(114, "u16VStart: %hu\n", pstPanelInfo->stTgnTimingInfo.u16VStart);
        DBG_INFO(115, "u16HActive: %hu\n", pstPanelInfo->stTgnTimingInfo.u16HActive);
        DBG_INFO(116, "u16VActive: %hu\n", pstPanelInfo->stTgnTimingInfo.u16VActive);
        DBG_INFO(117, "u16HTotal: %hu\n", pstPanelInfo->stTgnTimingInfo.u16HTotal);
        DBG_INFO(118, "u16VTotal: %hu\n", pstPanelInfo->stTgnTimingInfo.u16VTotal);
        DBG_INFO(119, "u32Dclk: %u\n", pstPanelInfo->stTgnTimingInfo.u32Dclk);
    }
    if (pstPanelInfo->u8TgnRgbSwapFlag)
    {
        DBG_INFO(123, "u8TgnRgbSwapFlag: %d\n", pstPanelInfo->u8TgnRgbSwapFlag);
        DBG_INFO(124, "u8SwapChnR: %d\n", pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnR);
        DBG_INFO(125, "u8SwapChnG: %d\n", pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnG);
        DBG_INFO(126, "u8SwapChnB: %d\n", pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnB);
        DBG_INFO(127, "u8SwapRgbML: %d\n", pstPanelInfo->stTgnRgbSwapInfo.u8SwapRgbML);
    }
    if (pstPanelInfo->u8RgbDataFlag)
    {
        DBG_INFO(131, "u8RgbDataFlag: %d\n", pstPanelInfo->u8RgbDataFlag);
        DBG_INFO(132, "eRgbDtype: %d\n", pstPanelInfo->stRgbDataInfo.eRgbDtype);
        DBG_INFO(133, "u8RgbDswap: %d\n", pstPanelInfo->stRgbDataInfo.u8RgbDswap);
    }
    if (pstPanelInfo->u8TgnPadMuxFlag)
    {
        DBG_INFO(137, "u8TgnPadMuxFlag: %d\n", pstPanelInfo->u8TgnPadMuxFlag);
        DBG_INFO(138, "u16PadMux: %hu\n", pstPanelInfo->u16PadMux);
    }
    if (pstPanelInfo->u8Bt1120PhaseFlag)
    {
        DBG_INFO(142, "u8Bt1120PhaseFlag: %d\n", pstPanelInfo->u8Bt1120PhaseFlag);
        DBG_INFO(143, "u8Bt1120Phase: %d\n", pstPanelInfo->u8Bt1120Phase);
    }
    if (pstPanelInfo->u8PadDrvngFlag)
    {
        DBG_INFO(147, "u8PadDrvngFlag: %d\n", pstPanelInfo->u8PadDrvngFlag);
        DBG_INFO(148, "u8PadDrvngLvl: %d\n", pstPanelInfo->stPadDrvngInfo.u8PadDrvngLvl);
    }
    if (pstPanelInfo->ePnlScanMode == E_MI_DISP_MHALPNL_SCAN_INTERLACE_EXT)
    {
        DBG_INFO(153, "u16OddVfdeStart: %d\n", pstPanelInfo->stTgnTimingInfo.u16OddVfdeStart);
        DBG_INFO(154, "u16OddVfdeEnd: %d\n", pstPanelInfo->stTgnTimingInfo.u16OddVfdeEnd);
        DBG_INFO(155, "u16EvenVfdeStart: %d\n", pstPanelInfo->stTgnTimingInfo.u16EvenVfdeStart);
        DBG_INFO(156, "u16EvenVfdeEnd: %d\n", pstPanelInfo->stTgnTimingInfo.u16EvenVfdeEnd);
        DBG_INFO(157, "u16Field0Start: %d\n", pstPanelInfo->stTgnTimingInfo.u16Field0Start);
        DBG_INFO(158, "u16Field0End: %d\n", pstPanelInfo->stTgnTimingInfo.u16Field0End);
    }
}

MI_S32 MI_DISP_COMMON_GetArraySize(cJSON *pstObj, const char *szKey, MI_S32 s32DefaultValue)
{
    MI_S32 s32Ret = s32DefaultValue;

    if (pstObj && pstObj->type == cJSON_Array)
    {
        s32Ret = MI_COMMON_CJSON_GetArraySize(pstObj);
    }
    return s32Ret;
}

char *MI_DISP_COMMON_GetStr(cJSON *pstObj, const char *szKey, char *szDefault)
{
    char *szRet = szDefault;
    cJSON *pstItem = MI_COMMON_CJSON_GetObjectItem(pstObj, szKey);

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
    cJSON *pstItem = MI_COMMON_CJSON_GetObjectItem(pstObj, szKey);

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
        DBG_ERR(299, "fail. path: %s\n", path);
        return -1;
    }
    filelen = CamFsSeek(tFd, 0, CAM_FS_SEEK_END);
    CamFsClose(tFd);
    return filelen;
}

MI_S32 MI_DISP_COMMON_ReadFile(const char *path, MI_U8 *pu8OutBuf, MI_S32 s32BufSize)
{
    CamFsFd tFd = NULL;
    MI_S32 s32Ret;
    MI_S32 readLen = 0;

    s32Ret = CamFsOpen(&tFd, path, CAM_FS_O_RDONLY, 0644);
    if (s32Ret != CAM_FS_OK)
    {
        DBG_ERR(316, "fail. path: %s\n", path);
        return -1;
    }
    while (readLen < s32BufSize)
    {
        s32Ret = CamFsRead(tFd, pu8OutBuf + readLen, s32BufSize - readLen);
        if (s32Ret < 0)
        {
            DBG_ERR(325, "fail. Size: %d\n", s32Ret);
            CamFsClose(tFd);
            return -1;
        }
        if (s32Ret == 0)
        {
            break;
        }
        readLen += s32Ret;
    }
    CamFsClose(tFd);
    return readLen;
}

void *MI_DISP_COMMON_ParseToIntArray(cJSON *pstCmdBuffNode, MI_S32 *pNums)
{
    cJSON *pstCmdBuffChildNode;
    MI_S32 s32Cnt = 0;
    MI_S32 s32Index;
    MI_U32 *pBase = NULL;

    DBG_ENTER(342, "");
    if (pstCmdBuffNode->type != cJSON_Array)
    {
        DBG_ERR(346, "is't array\n");
        return NULL;
    }
    s32Cnt = MI_COMMON_CJSON_GetArraySize(pstCmdBuffNode);
    if (s32Cnt <= 0)
    {
        DBG_ERR(352, "Array cnt: %d\n", s32Cnt);
        return NULL;
    }
    pBase = CamOsMemAlloc(s32Cnt * sizeof(MI_U32));
    MI_DISP_BUG_ON(356, pBase == NULL);
    CamOsMemset(pBase, 0, s32Cnt * sizeof(MI_U32));
    for (s32Index = 0; s32Index < s32Cnt; s32Index++)
    {
        pstCmdBuffChildNode = MI_COMMON_CJSON_GetArrayItem(pstCmdBuffNode, s32Index);
        if (pstCmdBuffChildNode == NULL)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Null CmdBuffChildNode\n\x1b[m", __FUNCTION__, 364);
            goto EXIT;
        }
        if (pstCmdBuffChildNode->type != cJSON_String)
        {
            DBG_ERR(369, "is't str\n");
            goto EXIT;
        }
        pBase[s32Index] = CamOsStrtoul(pstCmdBuffChildNode->valuestring, NULL, 0);
    }
    *pNums = s32Cnt;
    DBG_INFO(376, " Array number cnt: %d!\n", *pNums);
    DBG_EXIT_OK(377, "");
    return pBase;
EXIT:
    if (pBase)
    {
        CamOsMemRelease(pBase);
    }
    return NULL;
}

void *MI_DISP_COMMON_ParseToU8Array(cJSON *pstCmdBuffNode, MI_S32 *pNums)
{
    cJSON *pstCmdBuffChildNode;
    MI_S32 s32Cnt = 0;
    MI_S32 s32Index;
    MI_U8 *pBase = NULL;

    DBG_ENTER(393, "");
    if (pstCmdBuffNode->type != cJSON_Array)
    {
        DBG_ERR(397, "is't array\n");
        return NULL;
    }
    s32Cnt = MI_COMMON_CJSON_GetArraySize(pstCmdBuffNode);
    if (s32Cnt <= 0)
    {
        DBG_ERR(403, "Array cnt: %d\n", s32Cnt);
        return NULL;
    }
    pBase = CamOsMemAlloc(s32Cnt * sizeof(MI_U8));
    MI_DISP_BUG_ON(407, pBase == NULL);
    CamOsMemset(pBase, 0, s32Cnt * sizeof(MI_U8));
    for (s32Index = 0; s32Index < s32Cnt; s32Index++)
    {
        pstCmdBuffChildNode = MI_COMMON_CJSON_GetArrayItem(pstCmdBuffNode, s32Index);
        if (pstCmdBuffChildNode == NULL)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Null CmdBuffChildNode\n\x1b[m", __FUNCTION__, 415);
            goto EXIT;
        }
        if (pstCmdBuffChildNode->type != cJSON_String)
        {
            DBG_ERR(420, "is't str\n");
            goto EXIT;
        }
        pBase[s32Index] = CamOsStrtoul(pstCmdBuffChildNode->valuestring, NULL, 0);
    }
    *pNums = s32Cnt;
    DBG_INFO(427, " Array number cnt: %d!\n", *pNums);
    DBG_EXIT_OK(428, "");
    return pBase;
EXIT:
    if (pBase)
    {
        CamOsMemRelease(pBase);
    }
    return NULL;
}

void MI_DISP_COMMON_GetU8CmdBuffer(cJSON *pstObj, const char *szKey, MI_U8 **pu8CmdBuf, MI_U32 *u32CmdBufSize)
{
    void *pTempCmd = NULL;
    MI_S32 s32Nmemb = 0;
    cJSON *pstCmdBuffStr = MI_COMMON_CJSON_GetObjectItem(pstObj, szKey);

    if (pstCmdBuffStr)
    {
        pTempCmd = MI_DISP_COMMON_ParseToU8Array(pstCmdBuffStr, &s32Nmemb);
        if (pTempCmd)
        {
            *pu8CmdBuf = pTempCmd;
            *u32CmdBufSize = s32Nmemb;
            DBG_INFO(452, "CmdBuf: %s; size:%d\n", szKey, s32Nmemb);
        }
    }
}

static MI_S32 _MI_DISP_COMMON_ParsePanelInfo(cJSON *pstPnlListData, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bExist = FALSE;
    cJSON *pstPnlInfoJson = pstPnlListData;

    if (MI_DISP_COMMON_GetStr(pstPnlInfoJson, "m_pPanelName", NULL))
    {
        CamOsStrncpy((char *)pstPanelInfo->pPanelName, MI_DISP_COMMON_GetStr(pstPnlInfoJson, "m_pPanelName", NULL),
                     sizeof(pstPanelInfo->pPanelName) - 1);
    }
    pstPanelInfo->bPanelDither = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_bPanelDither", 0, NULL);
    pstPanelInfo->eIntfType = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelIntfType", 0, NULL);
    DBG_INFO(475, "PnlName: %s; eIntfType: %d\n", pstPanelInfo->pPanelName, pstPanelInfo->eIntfType);
    if (pstPanelInfo->eIntfType >= E_MI_DISP_INTF_MAX)
    {
        DBG_ERR(476, "invalid Intf: %d\n", pstPanelInfo->eIntfType);
    }
    if (!MI_DISP_PLATFORM_SupportInterface(pstPanelInfo->eIntfType))
    {
        DBG_INFO(480, "eIntfType: %d, not support!\n", pstPanelInfo->eIntfType);
        return s32Ret;
    }
    pstPanelInfo->u8TgnTimingFlag = 1;
    pstPanelInfo->eFrmSyncSrc = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wFrameSrcPad", 0, &bExist);
    pstPanelInfo->u8FrameSyncFlag |= bExist;
    pstPanelInfo->stTgnTimingInfo.u16OddVfdeStart = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelOddVfdeStart", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16OddVfdeEnd = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelOddVfdeEnd", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16EvenVfdeStart = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelEvenVfdeStart", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16EvenVfdeEnd = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelEvenVfdeEnd", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16Field0Start = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelField0Start", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16Field0End = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelField0End", 0, NULL);
    if (pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT656 || pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT1120
        || pstPanelInfo->eIntfType == E_MI_DISP_INTF_TTL || pstPanelInfo->eIntfType == E_MI_DISP_INTF_TTL_SPI_IF
        || pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT601)
    {
        pstPanelInfo->ePnlScanMode = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelScanMode", E_MI_DISP_MHALPNL_SCAN_PROGRESSIVE_EXT, NULL);
        DBG_INFO(508, "ePanelScanMode: %d\n", pstPanelInfo->ePnlScanMode);
    }
    pstPanelInfo->stTgnTimingInfo.u16HSyncWidth = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelHSyncWidth", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16HSyncBackPorch = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelHSyncBackPorch", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16VSyncWidth = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelVSyncWidth", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16VSyncBackPorch = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelVBackPorch", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16HStart = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelHStart", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16VStart = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelVStart", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16HActive = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelWidth", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16VActive = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelHeight", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16HTotal = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelHTotal", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u16VTotal = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelVTotal", 0, NULL);
    pstPanelInfo->stTgnTimingInfo.u32Dclk = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelDCLK", 0, NULL);
    pstPanelInfo->stTgnPolarityInfo.u8InvDCLK = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_bPanelInvDCLK", 0, &bExist);
    pstPanelInfo->u8TgnPolarityFlag |= bExist;
    pstPanelInfo->stTgnPolarityInfo.u8InvDE = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_bPanelInvDE", 0, &bExist);
    pstPanelInfo->u8TgnPolarityFlag |= bExist;
    pstPanelInfo->stTgnPolarityInfo.u8InvHSync = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_bPanelInvHSync", 0, &bExist);
    pstPanelInfo->u8TgnPolarityFlag |= bExist;
    pstPanelInfo->stTgnPolarityInfo.u8InvVSync = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_bPanelInvVSync", 0, &bExist);
    pstPanelInfo->u8TgnPolarityFlag |= bExist;
    pstPanelInfo->stTgnSscInfo.u16SpreadSpectrumStep = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wSpreadSpectrumFreq", 0, &bExist);
    pstPanelInfo->u8TgnSscFlag |= bExist;
    pstPanelInfo->stTgnSscInfo.u16SpreadSpectrumSpan = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wSpreadSpectrumRatio", 0, &bExist);
    pstPanelInfo->u8TgnSscFlag |= bExist;
    pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnR = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ucPanelSwapChnR", 0, &bExist);
    pstPanelInfo->u8TgnRgbSwapFlag |= bExist;
    pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnG = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ucPanelSwapChnG", 0, &bExist);
    pstPanelInfo->u8TgnRgbSwapFlag |= bExist;
    pstPanelInfo->stTgnRgbSwapInfo.u8SwapChnB = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ucPanelSwapChnB", 0, &bExist);
    pstPanelInfo->u8TgnRgbSwapFlag |= bExist;
    pstPanelInfo->stTgnRgbSwapInfo.u8SwapRgbML = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ucPanelSwapRgbML", 0, &bExist);
    pstPanelInfo->u8TgnRgbSwapFlag |= bExist;
    pstPanelInfo->eOutputFormatBitMode = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_eOutputFormatBitMode", 0, &bExist);
    pstPanelInfo->u8TgnOutputBitMdFlag |= bExist;
    pstPanelInfo->stRgbDataInfo.eRgbDtype =
        MI_DISP_COMMON_CONVERT_RGB_DATA_TYPE(566, MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelRgbDataType", 0, &bExist));
    pstPanelInfo->u8RgbDataFlag |= bExist;
    pstPanelInfo->stRgbDataInfo.u8RgbDswap = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelRgbDataSwap", 0, &bExist);
    pstPanelInfo->u8RgbDataFlag |= bExist;
    pstPanelInfo->stRgbDeltaInfo.eOddLine = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelRgbDeltaOddMode", 0, &bExist);
    pstPanelInfo->u8RgbDeltaMdFlag |= bExist;
    pstPanelInfo->stRgbDeltaInfo.eEvenLine = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelRgbDeltaEvenMode", 0, &bExist);
    pstPanelInfo->u8RgbDeltaMdFlag |= bExist;
    pstPanelInfo->u32FDclk = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPanelFixedDCLK", 0, &bExist);
    pstPanelInfo->u8TgnFixedDclkFlag |= bExist;
    pstPanelInfo->u16PadMux = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPadmux", 0, &bExist);
    pstPanelInfo->u8TgnPadMuxFlag |= bExist;
    if (pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT1120 || pstPanelInfo->eIntfType == E_MI_DISP_INTF_BT1120_DDR)
    {
        pstPanelInfo->u8Bt1120Phase = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wBt1120Phase", 0, &bExist);
        pstPanelInfo->u8Bt1120PhaseFlag |= bExist;
    }
    pstPanelInfo->stPadDrvngInfo.u8PadDrvngLvl = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_wPadDrvngLvl", 0, &bExist);
    pstPanelInfo->u8PadDrvngFlag |= bExist;
    pstPanelInfo->eDisplayTiming = MI_DISP_COMMON_GetIntWithExist(pstPnlInfoJson, "m_ePanelTiming", E_MI_DISP_OUTPUT_MAX, NULL);
    if (pstPanelInfo->eDisplayTiming == E_MI_DISP_OUTPUT_MAX)
    {
        DBG_WRN(694, "Not get timing!, intface: %d\n", pstPanelInfo->eIntfType);
    }
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_LoadPanelInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, const char **apszPnlNameList, MI_S32 s32PnlListCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *apstPanelInfo = pstParamInfo->apstPanelInfo;
    MI_S32 s32PnlCnt;
    MI_S32 j;
    MI_S32 s32PnlIdx = 0;
    MI_S32 s32ListIdx;
    cJSON *pstContent;
    cJSON *pstPnlList;
    cJSON *pstPnlListData;
    cJSON *pstPnlListNameData;

    DBG_ENTER(786, "");
    pstContent = MI_COMMON_CJSON_GetObjectItem(pstParamInfo->pstDispNode, "content");
    if (pstContent == NULL)
    {
        DBG_ERR(791, "content is null\n");
        return s32Ret;
    }
    for (s32ListIdx = 0; s32ListIdx < s32PnlListCnt; s32ListIdx++)
    {
        pstPnlList = MI_COMMON_CJSON_GetObjectItem(pstContent, apszPnlNameList[s32ListIdx]);
        if (pstPnlList == NULL)
        {
            DBG_INFO(800, "Get cJSON %s node fail !\n", apszPnlNameList[s32ListIdx]);
            continue;
        }
        s32PnlCnt = MI_DISP_COMMON_GetArraySize(pstPnlList, apszPnlNameList[s32ListIdx], 0);
        for (j = 0; j < s32PnlCnt; j++)
        {
            MI_DISP_BUG_ON(806, s32PnlIdx + j >= pstParamInfo->s32PanelInfoCnt);
            pstPnlListNameData = MI_COMMON_CJSON_GetArrayItem(pstPnlList, j);
            if (pstPnlListNameData == NULL || pstPnlListNameData->type != cJSON_String)
            {
                DBG_INFO(810, "Can't get pnlList: %d or param is't str\n", j);
                continue;
            }
            pstPnlListData = MI_COMMON_CJSON_GetObjectItem(pstParamInfo->pstDispNode, pstPnlListNameData->valuestring);
            if (pstPnlListData == NULL)
            {
                DBG_INFO(816, "Get cJSON %s node fail !\n", pstPnlListNameData->valuestring);
                continue;
            }
            _MI_DISP_COMMON_ParsePanelInfo(pstPnlListData, &apstPanelInfo[s32PnlIdx + j]);
            if (apstPanelInfo[s32PnlIdx + j].eIntfType >= E_MI_DISP_INTF_MAX
                || apstPanelInfo[s32PnlIdx + j].eDisplayTiming >= E_MI_DISP_OUTPUT_MAX)
            {
                DBG_ERR(__LINE__, "%s: interface %d or timing %d is wrong\n", pstPnlListNameData->valuestring,
                        apstPanelInfo[s32PnlIdx + j].eIntfType, apstPanelInfo[s32PnlIdx + j].eDisplayTiming);
                continue;
            }
            if (pstParamInfo->aapstPanelInfo[apstPanelInfo[s32PnlIdx + j].eIntfType][apstPanelInfo[s32PnlIdx + j].eDisplayTiming] == NULL)
            {
                DBG_INFO(823, "Get PanelInfo! interface: %d, Timing: %d\n", apstPanelInfo[s32PnlIdx + j].eIntfType,
                         apstPanelInfo[s32PnlIdx + j].eDisplayTiming);
                pstParamInfo->aapstPanelInfo[apstPanelInfo[s32PnlIdx + j].eIntfType][apstPanelInfo[s32PnlIdx + j].eDisplayTiming] =
                    &apstPanelInfo[s32PnlIdx + j];
            }
            else
            {
                DBG_INFO(830, "Existed! interface: %d, Timing: %d\n", apstPanelInfo[s32PnlIdx + j].eIntfType,
                         apstPanelInfo[s32PnlIdx + j].eDisplayTiming);
            }
        }
        s32PnlIdx += j;
        DBG_INFO(837, "apszPnlNameList[%d]: %s parse done\n", s32ListIdx, apszPnlNameList[s32ListIdx]);
    }
    DBG_EXIT_OK(840, "");
    return s32Ret;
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

    DBG_ENTER(865, "");
    pstMiscNode = MI_COMMON_CJSON_GetObjectItem(pstParamInfo->pstDispNode, "MISC_DISP");
    if (pstMiscNode == NULL || pstMiscNode->type != cJSON_Array)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < pstParamInfo->s32MiscInfoCnt; i++)
    {
        pstMiscChildNode = MI_COMMON_CJSON_GetArrayItem(pstMiscNode, i);
        if (pstMiscChildNode == NULL)
        {
            return MI_SUCCESS;
        }
        MI_DISP_COMMON_ParseMiscInfo(pstMiscChildNode, &apstMiscCfgInfo[i]);
    }
    DBG_EXIT_OK(881, "");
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
    pstPqData = MI_COMMON_CJSON_GetObjectItem(pstDispNodeData, szSectionName);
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
    MI_DISP_COMMON_PqInfo_t stPqInfo;

    CamOsMemset(&stPqInfo, 0, sizeof(MI_DISP_COMMON_PqInfo_t));
    if (MI_DISP_COMMON_ParsePQInfo(pstDispNodeData, &stPqInfo) != MI_SUCCESS)
    {
        DBG_INFO(920, "fail\n");
        return 0;
    }
    if (stPqInfo.bEnable)
    {
        stPqInfo.s32Size = MI_DISP_COMMON_GetFileSize(stPqInfo.szPath);
        if (stPqInfo.s32Size <= 0)
        {
            return 0;
        }
    }
    return stPqInfo.s32Size;
}

MI_S32 MI_DISP_COMMON_LoadPQInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo)
{
    MI_S32 s32Ret;
    MI_DISP_COMMON_PqInfo_t *pstPqInfo = &pstParamInfo->stPqInfo;

    DBG_ENTER(940, "");
    s32Ret = MI_DISP_COMMON_ParsePQInfo(pstParamInfo->pstDispNode, pstPqInfo);
    if (s32Ret != MI_SUCCESS)
    {
        return E_MI_ERR_FAILED;
    }
    if (pstPqInfo->pu8Data && pstPqInfo->s32Size > 0)
    {
        s32Ret = MI_DISP_COMMON_ReadFile(pstPqInfo->szPath, pstPqInfo->pu8Data, pstPqInfo->s32Size);
        if (pstPqInfo->s32Size != s32Ret)
        {
            return E_MI_ERR_FAILED;
        }
    }
    DBG_EXIT_OK(957, "");
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_GetPanelInfoCnt(cJSON *pstDispNodeData, const char **apszPnlNameList, MI_S32 s32PnlListCnt)
{
    MI_S32 s32PanelInfoTotalCnt = 0;
    cJSON *pstPnlNameArray;
    MI_S32 s32PnlCnt;
    MI_S32 i;
    cJSON *pstContent;

    DBG_ENTER(969, "");
    pstContent = MI_COMMON_CJSON_GetObjectItem(pstDispNodeData, "content");
    if (pstContent == NULL)
    {
        DBG_ERR(973, "content is null\n");
        return 0;
    }
    for (i = 0; i < s32PnlListCnt; i++)
    {
        pstPnlNameArray = MI_COMMON_CJSON_GetObjectItem(pstContent, apszPnlNameList[i]);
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
            DBG_INFO(990, "Array Cnt=%d\n", s32PnlCnt);
        }
    }
    DBG_EXIT_OK(995, "");
    return s32PanelInfoTotalCnt;
}

MI_S32 MI_DISP_COMMON_GetMiscInfoCnt(cJSON *pstDispNodeData)
{
    MI_S32 s32MiscCnt = 0;
    cJSON *pstMiscDev = MI_COMMON_CJSON_GetObjectItem(pstDispNodeData, "MISC_DISP");

    if (pstMiscDev && pstMiscDev->type == cJSON_Array)
    {
        s32MiscCnt = MI_COMMON_CJSON_GetArraySize(pstMiscDev);
    }
    return s32MiscCnt;
}

MI_S32 MI_DISP_COMMON_Init(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, const char **apszPnlNameList, MI_S32 s32PnlListCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Size;
    MI_U8 *pBase;
    MI_S32 s32Offset = 0;
    cJSON *pstDispNodeData;

    DBG_ENTER(1021, "");
    pstDispNodeData = pstParamInfo->pstDispNode;
    if (pstDispNodeData == NULL)
    {
        DBG_ERR(1024, "dispNode is NULL\n");
        goto EXIT;
    }
    if (pstParamInfo->bPanelInfoEnable)
    {
        pstParamInfo->s32PanelInfoCnt = MI_DISP_COMMON_GetPanelInfoCnt(pstDispNodeData, apszPnlNameList, s32PnlListCnt);
    }
    if (pstParamInfo->bMiscInfoEnable)
    {
        pstParamInfo->s32MiscInfoCnt = MI_DISP_COMMON_GetMiscInfoCnt(pstDispNodeData);
    }
    if (pstParamInfo->bPqInfoEnable)
    {
        pstParamInfo->stPqInfo.s32Size = MI_DISP_COMMON_GetPqDataSize(pstDispNodeData);
    }
    DBG_INFO(1041, "s32PanelInfoCnt[%d] s32MiscInfoCnt[%d]\n", pstParamInfo->s32PanelInfoCnt, pstParamInfo->s32MiscInfoCnt);
    s32Size = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t) * pstParamInfo->s32PanelInfoCnt
              + sizeof(MI_DISP_COMMON_MiscInfo_t) * pstParamInfo->s32MiscInfoCnt + pstParamInfo->stPqInfo.s32Size;
    pBase = CamOsMemAlloc(s32Size);
    MI_DISP_BUG_ON(1046, pBase == NULL);
    CamOsMemset(pBase, 0, s32Size);
    DBG_INFO(1048, "size: %d\n", s32Size);
    if (pstParamInfo->s32PanelInfoCnt > 0)
    {
        pstParamInfo->apstPanelInfo = (MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *)(pBase + s32Offset);
        s32Offset += sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t) * pstParamInfo->s32PanelInfoCnt;
    }
    if (pstParamInfo->s32MiscInfoCnt > 0)
    {
        pstParamInfo->apstMiscCfgInfo = (MI_DISP_COMMON_MiscInfo_t *)(pBase + s32Offset);
        s32Offset += sizeof(MI_DISP_COMMON_MiscInfo_t) * pstParamInfo->s32MiscInfoCnt;
    }
    if (pstParamInfo->stPqInfo.s32Size > 0)
    {
        pstParamInfo->stPqInfo.pu8Data = pBase + s32Offset;
    }
EXIT:
    DBG_EXIT_OK(1066, "");
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_DeInit(MI_DISP_COMMON_ParamInfo_t *pstParamInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8PnlIdx;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo;

    DBG_ENTER(1077, "");
    for (u8PnlIdx = 0; u8PnlIdx < pstParamInfo->s32PanelInfoCnt; u8PnlIdx++)
    {
        pstPanelInfo = &pstParamInfo->apstPanelInfo[u8PnlIdx];
        if (pstPanelInfo->stMcuInfo.stMcuAutoCmd.pu32CmdBuf)
        {
            CamOsMemRelease(pstPanelInfo->stMcuInfo.stMcuAutoCmd.pu32CmdBuf);
            pstPanelInfo->stMcuInfo.stMcuAutoCmd.pu32CmdBuf = NULL;
            pstPanelInfo->stMcuInfo.stMcuAutoCmd.u32CmdBufSize = 0;
        }
        if (pstPanelInfo->stMcuInfo.stMcuInitCmd.pu32CmdBuf)
        {
            CamOsMemRelease(pstPanelInfo->stMcuInfo.stMcuInitCmd.pu32CmdBuf);
            pstPanelInfo->stMcuInfo.stMcuInitCmd.pu32CmdBuf = NULL;
            pstPanelInfo->stMcuInfo.stMcuInitCmd.u32CmdBufSize = 0;
        }
        if (pstPanelInfo->stMpdInfo.pu8CmdBuf)
        {
            CamOsMemRelease(pstPanelInfo->stMpdInfo.pu8CmdBuf);
            pstPanelInfo->stMpdInfo.pu8CmdBuf = NULL;
            pstPanelInfo->stMpdInfo.u32CmdBufSize = 0;
        }
    }
    if (pstParamInfo->apstPanelInfo)
    {
        CamOsMemRelease(pstParamInfo->apstPanelInfo);
    }
    else if (pstParamInfo->apstMiscCfgInfo)
    {
        CamOsMemRelease(pstParamInfo->apstMiscCfgInfo);
    }
    else if (pstParamInfo->stPqInfo.pu8Data)
    {
        CamOsMemRelease(pstParamInfo->stPqInfo.pu8Data);
    }
    pstParamInfo->s32PanelInfoCnt = 0;
    pstParamInfo->apstPanelInfo = NULL;
    pstParamInfo->s32MiscInfoCnt = 0;
    pstParamInfo->apstMiscCfgInfo = NULL;
    pstParamInfo->stPqInfo.s32Size = 0;
    pstParamInfo->stPqInfo.pu8Data = NULL;
    DBG_EXIT_OK(1108, "");
    return s32Ret;
}

MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *MI_DISP_COMMON_GetPanelInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo,
                                                                      MI_DISP_Interface_e eIntfType, MI_DISP_OutputTiming_e eTiming)
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pPanelInfo = pstParamInfo->aapstPanelInfo[eIntfType][eTiming];

    if (pPanelInfo == NULL)
    {
        DBG_INFO(1119, "eIntfType = %d eTiming = %d not found\n", eIntfType, eTiming);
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
    DBG_ERR(1308, "Not found. u32LayerId: %u\n", u32LayerId);
    return NULL;
}

MI_S32 MI_DISP_COMMON_GetInputPortBufConfig(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_FrameBufExtraConfig_t *pstBufCfg)
{
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    MI_DISP_BUG_ON(1317, pstChnRes == NULL);
    pstLayerRes = pstChnRes->pstLayerRes;
    MI_DISP_BUG_ON(1319, pstLayerRes == NULL);
    CamOsMemset(pstBufCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        pstBufCfg->u16BufHAlignment = 128;
        pstBufCfg->u16BufVAlignment = 32;
        pstBufCfg->u16BufChromaAlignment = 32;
    }
    else
    {
        switch (pstLayerRes->stVideoLayerAttr.ePixFormat)
        {
            default:
                pstBufCfg->u16BufHAlignment = 16;
                pstBufCfg->u16BufVAlignment = 2;
                pstBufCfg->u16BufChromaAlignment = 2;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                pstBufCfg->u16BufHAlignment = 32;
                pstBufCfg->u16BufVAlignment = 2;
                pstBufCfg->u16BufChromaAlignment = 2;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                pstBufCfg->u16BufHAlignment = 8;
                pstBufCfg->u16BufVAlignment = 1;
                pstBufCfg->u16BufChromaAlignment = 2;
                break;
            case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                pstBufCfg->u16BufHAlignment = 4;
                pstBufCfg->u16BufVAlignment = 1;
                pstBufCfg->u16BufChromaAlignment = 2;
                break;
        }
    }
    if (pstChnRes->stInputPortAttr.eDecompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        pstBufCfg->u16BufHAlignment = 64;
        pstBufCfg->u16BufVAlignment = 2;
        pstBufCfg->u16BufChromaAlignment = 2;
    }
    pstBufCfg->u16BufExtraSize = g_stModuleParam.s32InBufExtraSize;
    pstBufCfg->bClearPadding = FALSE;
    DBG_INFO(1372,
             "[layer:%d][port:%d] Input Port ePixFormat:%s, HAlignment:%d VAlignment:%d, ChromAlignment:%d, u16BufExtraSize:%hu\n",
             pstLayerRes->u32LayerId, pstChnRes->u8PortId, MI_DISP_PIXEL_FORMAT_NAME(pstLayerRes->stVideoLayerAttr.ePixFormat),
             pstBufCfg->u16BufHAlignment, pstBufCfg->u16BufVAlignment, pstBufCfg->u16BufChromaAlignment, pstBufCfg->u16BufExtraSize);
    return MI_SUCCESS;
}

MI_BOOL MI_DISP_COMMON_IsValidLayerId(MI_U32 u32LayerId)
{
    return MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg, u32LayerId) != NULL;
}

MI_S32 MI_DISP_COMMON_EnableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;

    CamOsMemset(&stInputAlignment, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    CamOsTsemDown(&pstChnRes->stChnResSem);
    MI_DISP_COMMON_GetInputPortBufConfig(pstChnRes, &stInputAlignment);
    g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, &stInputAlignment);
    g_miSysInternalApis.mi_sys_EnableChannel(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId);
    g_miSysInternalApis.mi_sys_EnableInputPort(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0);
    pstChnRes->eChnStatus &= ~E_MI_DISP_IMPL_CHNSTATUS_STOP;
    pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_ENABLE;
    pstChnRes->bFirstShowFrame = TRUE;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return MI_SUCCESS;
}

MI_U32 MI_DISP_COMMON_GetVideoLayerType(MI_U32 u32LayerId)
{
    MI_U32 u32VideoLayerType;

    switch (u32LayerId)
    {
        case 0:
            u32VideoLayerType = E_MI_DISP_VIDEOLAYER_SINGLEWIN;
            break;
        case 10:
            u32VideoLayerType = E_MI_DISP_VIDEOLAYER_REALTIMEWIN;
            break;
        default:
            u32VideoLayerType = 0xFF;
            break;
    }
    return u32VideoLayerType;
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
    DBG_INFO(1461, "Not found idle index\n");
    return 0;
}

MI_U32 MI_DISP_COMMON_GetLayerPortCnt(MI_U32 u32LayerId)
{
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability = MI_DISP_COMMON_GetLayerCapability(pstCapabilityCfg, u32LayerId);

    if (pstLayerCapability)
    {
        return pstLayerCapability->u32PortCnt;
    }
    CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapability\n\x1b[m", __FUNCTION__, 1476);
    return 0;
}

MI_DISP_IMPL_LayerRes_t *MI_DISP_COMMON_CreateVideoLayerRes(MI_U32 u32LayerId)
{
    MI_DISP_IMPL_LayerRes_t *pstLayerRes = NULL;
    MI_U8 i;
    MI_S32 s32Size;
    MI_U8 *pBase;
    MI_S32 s32Offset;
    MI_S32 s32IdleIndex;
    MI_U32 u32VideoLayerType;

    if (!MI_DISP_COMMON_IsValidLayerId(u32LayerId) || g_stDispModRes.apstLayerRes == NULL)
    {
        return NULL;
    }
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(u32LayerId);
    if (pstLayerRes)
    {
        return pstLayerRes;
    }
    DBG_ENTER(1501, "u32LayerId: %d\n", u32LayerId);
    s32Size = sizeof(MI_DISP_IMPL_LayerRes_t);
    s32Size += (MI_DISP_COMMON_GetLayerPortCnt(u32LayerId) * E_MI_DISP_IMPL_FUNC_TYPE_MAX + 31) / 32 * sizeof(long unsigned int);
    pBase = CamOsMemAlloc(s32Size);
    MI_DISP_BUG_ON(1506, pBase == NULL);
    CamOsMemset(pBase, 0, s32Size);
    s32Offset = 0;
    pstLayerRes = (MI_DISP_IMPL_LayerRes_t *)(pBase + s32Offset);
    s32Offset += sizeof(MI_DISP_IMPL_LayerRes_t);
    pstLayerRes->pBatchBitMap = (long unsigned int *)(pBase + s32Offset);
    CamOsTsemInit(&pstLayerRes->stLayerResSem, 1);
    CAM_OS_INIT_LIST_HEAD(&pstLayerRes->stLayerChnRefer);
    pstLayerRes->u32BindDispId = 0xFF;
    for (i = 0; i < E_MI_DISP_IMPL_FUNC_TYPE_MAX; i++)
    {
        CAM_OS_INIT_LIST_HEAD(&pstLayerRes->astFuncInfoHead[i]);
    }
    u32VideoLayerType = MI_DISP_COMMON_GetVideoLayerType(u32LayerId);
    DRV_DISP_IF_VideoLayerCreateInstance(u32VideoLayerType, &pstLayerRes->pVideoLayerObj);
    pstLayerRes->u32LayerType = u32VideoLayerType;
    pstLayerRes->u32LayerId = u32LayerId;
    s32IdleIndex = _MI_DISP_COMMON_GetLayerResIdleIndex();
    g_stDispModRes.apstLayerRes[s32IdleIndex] = pstLayerRes;
    DBG_INFO(1527, "layer%d create success\n", u32LayerId);
    DBG_EXIT_OK(1529, "");
    return pstLayerRes;
}

void MI_DISP_COMMON_EnsureBufFired(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_U8 u8EnsureBufCnt)
{
    MI_U8 u8WaitVsyncCnt;
    MI_U64 u64ISRNum = pstDevRes->stDevIrqInfo.u64IrqCnt;

    for (u8WaitVsyncCnt = 0; u8WaitVsyncCnt < u8EnsureBufCnt; u8WaitVsyncCnt++)
    {
        CamOsConditionTimedWait(&pstDevRes->stWaitIsrTcond, pstDevRes->stDevIrqInfo.u64IrqCnt != u64ISRNum, 500);
        u64ISRNum = pstDevRes->stDevIrqInfo.u64IrqCnt;
    }
}

MI_S32 MI_DISP_COMMON_SetChnRotateMode(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_RotateMode_e eRotateMode)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes = pstChnRes->pstLayerRes;
    MI_S8 s8bufName[128];

    pstDevRes = pstLayerRes->pstDevRes;
    if (eRotateMode == E_MI_DISP_ROTATE_NONE)
    {
        g_miSysInternalApis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, 0);
        pstDevRes->stSramInfo.s32SramOffset -= pstChnRes->u32SramSize;
        DBG_INFO(1561, "PortId: %d, free sram. size: %d\n", pstChnRes->u8PortId, pstChnRes->u32SramSize);
        if (pstDevRes->stSramInfo.u32SramSize)
        {
            g_miSysInternalApis.mi_sys_MmaFree(pstDevRes->stSramInfo.phySramAddr);
        }
        if (pstDevRes->stSramInfo.s32SramOffset <= 0)
        {
            pstDevRes->stSramInfo.bNeedSram = FALSE;
            pstDevRes->stSramInfo.phySramAddr = 0;
            pstDevRes->stSramInfo.u32SramSize = 0;
            pstDevRes->stSramInfo.s32SramOffset = 0;
            DBG_INFO(1573, "DevId: %d, free sram.\n", pstDevRes->u8DevId);
        }
        pstChnRes->u32SramSize = 0;
        pstChnRes->phySramAddr = 0;
    }
    else
    {
        g_miSysInternalApis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0,
                                                           ((MI_U64)0x20000000 << 32) | (eRotateMode & 0x3FF));
        if (pstDevRes->stSramInfo.u32SramSize == 0)
        {
            pstDevRes->stSramInfo.bNeedSram = TRUE;
            CamOsSprintf((char *)s8bufName, "mi_disp%d_sram", pstDevRes->u8DevId);
            g_miSysInternalApis.mi_sys_MmaAlloc((MI_U8 *)"imi_mma_heap", (MI_U8 *)s8bufName, pstDevRes->stSramInfo.u32SramSize,
                                                &pstDevRes->stSramInfo.phySramAddr);
            DBG_INFO(1590, "DevId: %d, malloc sram. size: %d\n", pstDevRes->u8DevId, pstDevRes->stSramInfo.u32SramSize);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_InputVideoMute(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes = pstChnRes->pstLayerRes;
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;
    MI_DISP_RotateConfig_t stMhalRotateConfig;

    pstDevRes = pstLayerRes->pstDevRes;
    DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, FALSE);
    if (pstChnRes->u8PortId == 0 && pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        CamOsMemset(&stMhalRotateConfig, 0, sizeof(MI_DISP_RotateConfig_t));
        stMhalRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
        DRV_DISP_IF_InputPortRotate(pstChnRes->pInputPortObj, &stMhalRotateConfig);
    }
    CamOsMemset(&stRegFlipCfg, 0, sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t));
    stRegFlipCfg.bEnable = TRUE;
    stRegFlipCfg.pCmdqInf = NULL;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj, &stRegFlipCfg);
    if (pstDevRes->stPubAttr.eIntfType != E_MI_DISP_INTF_MCU && pstDevRes->stPubAttr.eIntfType != E_MI_DISP_INTF_MCU_NOFLM)
    {
        MI_DISP_COMMON_EnsureBufFired(pstDevRes, 1);
    }
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_WaitCleanInputPortTaskDone(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 u64TimeStamp = MI_DISP_COMMON_GetTimestamp();

    while (1)
    {
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hDevSysHandle, pstDevRes->stDevPassRes.u8PassId, pstChnRes->u16ChnId,
                                                        FALSE);
        if (pstChnRes->pstPendingTask == NULL && pstChnRes->pstFiredTask == NULL && pstChnRes->pstOnScreenTask == NULL)
        {
            break;
        }
        if (MI_DISP_COMMON_GetTimestamp() - u64TimeStamp >= 2000000)
        {
            DBG_WRN(1644, "clean buf timeout\n");
            break;
        }
        CamOsMsSleep(10);
    }
    return s32Ret;
}

MI_S32 MI_DISP_COMMON_DisableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_STOP;
    CamOsTsemUp(&pstChnRes->stChnResSem);
    if (pstChnRes->bFirstShowFrame)
    {
        MI_DISP_COMMON_EnsureBufFired(pstDevRes, 1);
    }
    MI_DISP_COMMON_InputVideoMute(pstChnRes);
    if (pstChnRes->pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        MI_DISP_COMMON_SetChnRotateMode(pstChnRes, E_MI_DISP_ROTATE_NONE);
    }
    g_miSysInternalApis.mi_sys_DisableInputPort(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, 0);
    g_miSysInternalApis.mi_sys_DisableChannel(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    pstChnRes->eChnStatus &= ~(E_MI_DISP_IMPL_CHNSTATUS_ENABLE | E_MI_DISP_IMPL_CHNSTATUS_CROP);
    pstChnRes->eSyncMode = E_MI_DISP_SYNC_MODE_FREE_RUN;
    CamOsMemset(&pstChnRes->stDispCheckBuffInfo, 0, sizeof(MI_DISP_IMPL_CheckBuffInfo_t));
    CamOsTsemUp(&pstChnRes->stChnResSem);
    MI_DISP_COMMON_WaitCleanInputPortTaskDone(pstDevRes, pstChnRes);
    DBG_EXIT_OK(1690, "");
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_OpenFile(CamFsFd *ptFd, const char *pathname, MI_BOOL bOpenForWrite)
{
    if (CamFsOpen(ptFd, pathname, bOpenForWrite ? CAM_FS_O_WRONLY | CAM_FS_O_CREAT | CAM_FS_O_TRUNC : CAM_FS_O_RDONLY, 0644) != CAM_FS_OK)
    {
        DBG_ERR(1700, "open file:%s failed\n", pathname);
        return MI_ERR_DISP_FAILED;
    }
    CamFsSeek(*ptFd, 0, CAM_FS_SEEK_SET);
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_WriteFile(CamFsFd tFd, const void *pBuf, MI_U32 u32BufSize)
{
    if (CamFsWrite(tFd, pBuf, u32BufSize) != u32BufSize)
    {
        DBG_ERR(1713, "write file failed\n");
        return MI_ERR_DISP_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_DISP_COMMON_CloseFile(CamFsFd tFd)
{
    if (CamFsClose(tFd) != CAM_FS_OK)
    {
        DBG_ERR(1724, "close file failed\n");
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
    DBG_INFO(1743, "dumpframe(width:%d height:%d stride:%d size:%d) to %s\n", pstBufInfo->stFrameData.u16Width,
             pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u32BufSize, s8FilePath);
    if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        goto Exit;
    }
    u32BufSize = pstBufInfo->stFrameData.u32BufSize;
    pVirAddr = g_miSysInternalApis.mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], u32BufSize, FALSE);
    if (pVirAddr == NULL)
    {
        goto Exit;
    }
    if (MI_DISP_COMMON_WriteFile(tFd, pVirAddr, u32BufSize) != MI_SUCCESS)
    {
        DBG_INFO(1771, "write file failed\n");
    }
    else
    {
        DBG_INFO(1776, "dump frame buff(width:%d height:%d stride:%d) success\n", pstBufInfo->stFrameData.u16Width,
                 pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0]);
    }
    g_miSysInternalApis.mi_sys_UnVmap(pVirAddr);
Exit:
    if (tFd)
    {
        MI_DISP_COMMON_CloseFile(tFd);
    }
}

static MI_U32 _MI_DISP_COMMON_GetChnPendingTaskCnt(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    mi_sys_ChnBufInfo_t stSysChnBufInfo;

    g_miSysInternalApis.mi_sys_GetChnBufInfo(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, &stSysChnBufInfo);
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
    MI_BOOL bRet = TRUE;
    MI_U8 u8DevId = pstChnRes->pstLayerRes->pstDevRes->u8DevId;

    if (pstChnRes->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->pstLayerRes->u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        return TRUE;
    }
    if (pstInFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME && pstInFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(1871, "[dev:%d][chn:%d] unsupport buff type:%d\n", u8DevId, pstChnRes->u16ChnId, pstInFrameBufInfo->eBufType);
        return FALSE;
    }
    if (pstInFrameBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && !MI_DISP_IS_SUPPORT_PIXEL_FORMAT(pstInFrameBufInfo->stFrameData.ePixelFormat))
    {
        DBG_ERR(1877, "[dev:%d][chn:%d] unsupport pixelformat:%d\n", u8DevId, pstChnRes->u16ChnId, pstInFrameBufInfo->stFrameData.ePixelFormat);
        return FALSE;
    }
    if (pstInFrameBufInfo->stFrameData.ePixelFormat != pstChnRes->pstLayerRes->stVideoLayerAttr.ePixFormat)
    {
        DBG_ERR(1883, "[dev:%d][chn:%d] frame data pixelformat:%d != layer pixelformat:%d\n", u8DevId, pstChnRes->u16ChnId,
                pstInFrameBufInfo->stFrameData.ePixelFormat, pstChnRes->pstLayerRes->stVideoLayerAttr.ePixFormat);
        return FALSE;
    }
    if (pstInFrameBufInfo->eBufType == E_MI_SYS_BUFDATA_META && pstInFrameBufInfo->stMetaData.pVirAddr == NULL)
    {
        DBG_ERR(1889, "[dev:%d][chn:%d] invaild meta data\n", u8DevId, pstChnRes->u16ChnId);
        return FALSE;
    }
    return bRet;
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
            DBG_TASK(1921,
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
            DBG_TASK(1936, "[dev:%d][chn:%d] cmdq is idle, but fence is not updated, sw fence:%hu, hw dummy:%hu\n", pstDevRes->u8DevId,
                     pstChnRes->pstFiredTask->u16ChnId, pstChnRes->pstFiredTask->u16TaskFence, u16HwDummyRegVal);
        }
        else
        {
            DBG_TASK(1942,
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
            DBG_ERR(1978, "invalid :%d\n", ePortStatus);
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
    MI_DISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (MI_DISP_IS_VALID_DEV(2030, u8DevId) && g_stDispModRes.apstDevRes)
    {
        pstDevRes = g_stDispModRes.apstDevRes[u8DevId];
    }
    return pstDevRes;
}

MI_DISP_IMPL_LayerRes_t *MI_DISP_COMMON_GetLayerRes(MI_DISP_LAYER u32LayerId)
{
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_S32 i;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;

    if (g_stDispModRes.apstLayerRes == NULL)
    {
        return NULL;
    }
    for (i = 0; i < pstCapabilityCfg->u32LayerCnt; i++)
    {
        pstLayerRes = g_stDispModRes.apstLayerRes[i];
        if (pstLayerRes && pstLayerRes->u32LayerId == u32LayerId)
        {
            return pstLayerRes;
        }
    }
    DBG_INFO(2056, "Not found. u32LayerId: %u\n", u32LayerId);
    return NULL;
}

MI_DISP_IMPL_InputChnRes_t *MI_DISP_COMMON_GetChnRes(MI_DISP_LAYER u32LayerId, MI_DISP_INPUTPORT u32PortId)
{
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnResPos;
    MI_DISP_IMPL_InputChnRes_t *pstGetChnRes = NULL;

    if (!MI_DISP_COMMON_IsValidLayerId(u32LayerId))
    {
        return NULL;
    }
    pstLayerRes = MI_DISP_COMMON_GetLayerRes(u32LayerId);
    if (pstLayerRes == NULL)
    {
        return NULL;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnResPos, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
    {
        if (pstChnResPos->u8PortId == u32PortId)
        {
            pstGetChnRes = pstChnResPos;
            break;
        }
    }
    return pstGetChnRes;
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
    MI_DISP_IMPL_WbcRes_t *pstDevRes = NULL;

    if (MI_DISP_IS_VALID_WBC(2100, u8Devid) && g_stDispModRes.apstWbcRes)
    {
        pstDevRes = g_stDispModRes.apstWbcRes[u8Devid];
    }
    return pstDevRes;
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

MI_BOOL MI_DISP_COMMON_IsLowLatencyMode(MI_U32 u32LayerType)
{
    return u32LayerType == E_MI_DISP_VIDEOLAYER_LOWLATENCY;
}
