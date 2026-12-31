#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "isp/mhal_vpe_isp.h"
#include "isp/mi_isp_internal.h"
#include "../common/hal_common/hal_isp_cmdq_if.h"
#include "../isp/hal_common/mload_common.h"
#include "../isp/hal_common/iford/hal_mload.h"
#include "../isp/hal_common/drv_mload.h"
#include "../isp/hal_common/iford/hal_isp_af.h"
#include "../isp/hal_common/drv_ms_isp_general.h"
#include "../isp/hal_common/drv_ms_rwcfg.h"
#include "../isp/hal_common/iford/iford_reg_isp0.h"
#include "../isp/hal_common/iford/iford_reg_isp1.h"
#include "../isp/hal_common/iford/iford_reg_isp2.h"
#include "../isp/hal_common/iford/iford_reg_isp_af1.h"
#include "../isp/hal_common/iford/iford_reg_isp_af.h"
#include "../isp/hal_common/iford/iford_reg_isp_alsc.h"
#include "../isp/hal_common/iford/iford_reg_isp_ci.h"
#include "../isp/hal_common/iford/iford_reg_isp_ct_spk.h"
#include "../isp/hal_common/iford/iford_reg_isp_decomp.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr00.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr01.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr02.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr03.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr04.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr05.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr06.h"
#include "../isp/hal_common/iford/iford_reg_isp_dnr07.h"
#include "../isp/hal_common/iford/iford_reg_isp_dobc.h"
#include "../isp/hal_common/iford/iford_reg_isp_dpc.h"
#include "../isp/hal_common/iford/iford_reg_isp_ee.h"
#include "../isp/hal_common/iford/iford_reg_isp_fbcd.h"
#include "../isp/hal_common/iford/iford_reg_isp_gain1.h"
#include "../isp/hal_common/iford/iford_reg_isp_hdr1.h"
#include "../isp/hal_common/iford/iford_reg_isp_hdr.h"
#include "../isp/hal_common/iford/iford_reg_isp_tnr.h"
#include "../isp/hal_common/iford/iford_reg_isp_log.h"
#include "../isp/hal_common/iford/iford_reg_isp_lsc.h"
#include "../isp/hal_common/iford/iford_reg_isp_mlnr0.h"
#include "../isp/hal_common/iford/iford_reg_isp_mlnr1.h"
#include "../isp/hal_common/iford/iford_reg_isp_mload.h"
#include "../isp/hal_common/iford/iford_reg_isp_patgen.h"
#include "../isp/hal_common/iford/iford_reg_isp_pxl0.h"
#include "../isp/hal_common/iford/iford_reg_isp_pxl1.h"
#include "../isp/hal_common/iford/iford_reg_isp_rgbir.h"
#include "../isp/hal_common/iford/iford_reg_isp_rot.h"
#include "../isp/hal_common/iford/iford_reg_isp_shp0.h"
#include "../isp/hal_common/iford/iford_reg_isp_sta.h"
#include "../isp/hal_common/iford/iford_reg_isp_tnr_log.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr0.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr1.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr2.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr3.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr4.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr5.h"
#include "../isp/hal_common/iford/iford_reg_isp_wdr6.h"
#include "../isp/hal_common/iford/iford_reg_isp_xnr.h"
#include "../isp/hal_common/iford/iford_reg_isp_xvr2.h"
#include "../isp/hal_common/iford/iford_reg_isp_xvr.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee0.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee10.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee11.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee12.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee1.h"
#include "../isp/hal_common/iford/iford_reg_isp_yee2.h"
#include "../isp/hal_common/iford/iford_reg_isp_yuv0.h"
#include "../isp/hal_common/iford/hal_isp.h"
#include "../isp/hal_common/iford/hal_isp_shadow.h"
#include "../isp/hal_common/drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../isp/hal_common/iford/iq_apiset.h"
#include "mi_isp_ae_datatype.h"
#include "../isp/hal_common/isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "../isp/hal_common/drv_isp.h"
#include "../isp/hal_common/drv_isp_private.h"
#include "../isp/hal_common/libcamera.h"
#include "../isp/hal_common/isp_utility.h"
#include "../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_internal.h"
#include "vif/mi_vif_internal.h"
#include "../isp/hal_common/libcamera_private.h"
#include "../isp/hal_common/iford/hal_interrupt_handler.h"
#include "../isp/mi_isp_impl_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

MS_S32 _HAL_ISP_COMMON_IspFileWriteStore(MS_U32 uDevId, char *buf);
static void _HAL_ISP_DEBUG_IspIntsRead(CamProcSeqFile_t *m, void *v);

MI_U32 g_initHalIspProc;

CamProcEntry_t *g_pRootIspHalDir;

MS_S32 _HAL_ISP_COMMON_IspInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    ChipInfo_t *       pstChipInfo     = (*g_pstIspModDbgParam)->pstChipInfo;
    CommonIspDev_t *   pstCommonIspDev = (*g_pstIspModDbgParam)->pstCommonIspDev;
    CommonIspChData_t *pChData;
    int                nCh;

    if (uDevId != 0 || !pstChipInfo || !pstCommonIspDev || !(*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider
        || !(*g_pstIspModDbgParam)->pstIspProcfsOps->BufPoolGetMaxUsed)
    {
        DBG_ERR(471, "%s, ISP device ID(%d) pstChipInfo %p pstCommonIspDev %p LIBCAMERA_IspMidGetHdrRingDividerError %p BufPoolGetMaxUsed %p err !\n",
                __FUNCTION__, uDevId, pstChipInfo, pstCommonIspDev, (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider,
                (*g_pstIspModDbgParam)->pstIspProcfsOps->BufPoolGetMaxUsed);
        return 0;
    }
    CamProcSeqPrintf(m, "Build Info\t: [%s]\n", "2024-09-24_16-42-44");
    CamProcSeqPrintf(m, "ChipRev: %d, Bus: %d, ResId: %d\n", pstChipInfo->u32ChipRevision, pstChipInfo->tDramInfo.nBusWidth, pstChipInfo->u16ResolutionId);
    CamProcSeqPrintf(m, "Dev ID = %d\n", 0);
    CamProcSeqPrintf(m, " ==========================================================================================================================================\n");
    CamProcSeqPrintf(m, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID WdmaID ShDly GnDly ShDiff GnDiff CtrlFlag Cus3A  nFrmCnt MaxUse\n");
    CamProcSeqPrintf(m, " ------------------------------------------------------------------------------------------------------------------------------------------\n");
    for (nCh = 0; nCh < 4; nCh++)
    {
        pChData = pstCommonIspDev->_pIspChDatas[nCh];
        if (!pChData || !pChData->_bIspChnEn)
        {
            continue;
        }
        CamProcSeqPrintf(m, "  %2d %4d %4d   %d   %d    %d   %d  %2d     %d     %d 0x%03x 0x%04x     %d     %d      %d      %d     0x%02x  0x%02x %8lld      %d\n", nCh,
                         pChData->_stIspCfgAttr.tCrop.w, pChData->_stIspCfgAttr.tCrop.h, pChData->_eIspRunMode, pChData->stHdrCfg.eHDRMode,
                         pChData->_uIsp3dnrLevel, pChData->_eIspRotationType, pChData->_stIspCfgAttr.eIspDataPrecision, pChData->_stIspCfgAttr.eSnrBayerID,
                         pChData->_stIspCfgAttr.eSnrRgbIrId, pChData->_uIspSensorBindId & 0xfff, pChData->_uIspWdmaBindId & 0xffff,
                         pChData->_stIspSnrInfo.nAEShutterDelay, pChData->_stIspSnrInfo.nAEGainDelay, pChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrShutter,
                         pChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrGain, pChData->_uIspCtrlFlag, pChData->_uIspCus3aFlag, pChData->_u64IspFrameCount,
                         (*g_pstIspModDbgParam)->pstIspProcfsOps->BufPoolGetMaxUsed(pChData->hIspStatsBufPoolHnd));
    }
    CamProcSeqPrintf(m, "HdrRing\t: %d\n", (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider(0));
    CamProcSeqPrintf(m, "MaxCmdQWr\t: %d\n", pstCommonIspDev->u32IspDbgCmdqBufRegWriteMaxNum);
    pChData = pstCommonIspDev->_pIspChDatas[0];
    if (pChData)
    {
        CamProcSeqPrintf(m, "AWB\t\t: R=%u, GR=%u, GB=%u, B=%u \n", pChData->tDbgInfo.nAwbR, pChData->tDbgInfo.nAwbGR, pChData->tDbgInfo.nAwbGB,
                         pChData->tDbgInfo.nAwbB);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspmidInfoRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_IspInfoShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_IspClkShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    MI_U32  u32CurRate, u32Rate;
    MI_U32  i;
    MI_BOOL bExtClk = TRUE;
    MI_U8   u8ExtClkNumerator, u8ExtClkDenominator;

    if (!(*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate || !(*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetRateByIdx || !(*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkDfs)
    {
        DBG_ERR(669, "Func err: %p %p %p\n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate, (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetRateByIdx, (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkDfs);
        return -1;
    }
    u32CurRate = (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate(uDevId);
    for (i = 0; (u32Rate = (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetRateByIdx(uDevId, 0, i)) != 0; i++)
    {
        if (u32Rate == u32CurRate)
        {
            CamProcSeqPrintf(m, "[%d] %lu <--\n", i, u32Rate);
            bExtClk = FALSE;
        }
        else
        {
            CamProcSeqPrintf(m, "[%d] %lu\n", i, u32Rate);
        }
    }
    if (bExtClk)
    {
        u8ExtClkNumerator   = 1;
        u8ExtClkDenominator = 1;
        u32Rate             = (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkDfs(uDevId, 0, &u8ExtClkNumerator, &u8ExtClkDenominator);
        CamProcSeqPrintf(m, "Extend CLK:%lu = %lu * %d / %d\n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate(uDevId), u32Rate, u8ExtClkNumerator, u8ExtClkDenominator);
    }
    else
    {
        CamProcSeqPrintf(m, "Current CLK:%lu\n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate(uDevId));
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspClkRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_IspClkShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_IspClkStore(MS_U32 uDevId, MS_U32 uClkRate)
{
    MI_U32 u32Rate;

    if (!(*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_SetClkRate || !(*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate)
    {
        DBG_ERR(714, "DRV_ISP_MODULE_SetClkRate %p DRV_ISP_MODULE_SetClkRate %p err\n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_SetClkRate, (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate);
        return -1;
    }
    (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_SetClkRate(uDevId, uClkRate);
    u32Rate = (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate(uDevId);
    if (u32Rate == uClkRate)
    {
        CamOsPrintf("Set ISP clock:%lu SUCCESS!\n", uClkRate);
    }
    else
    {
        DBG_WRN(724, "Set ISP clock:%lu FAIL! Round rate:%lu\n", uClkRate, u32Rate);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspClkWrite(char *u8Buf, int nLen, void *v)
{
    s32 s32Ret;
    MS_U32 stMSU32;
    char cVals[128] = {0};

    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%u", &stMSU32);
    if (s32Ret == 1)
    {
        _HAL_ISP_COMMON_IspClkStore(0, stMSU32);
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
}

MS_S32 _HAL_ISP_COMMON_IspResetShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    CamProcSeqPrintf(m, "1: ISP All reset\n2: ISP channel 1 reset\n4: ISP 3DNR reset\n8: ISP ROT reset\n");
    return 0;
}

static void _HAL_ISP_DEBUG_IspResetRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_IspResetShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_IspResetStore(MS_U32 uDevId, MS_U32 uFlag)
{
    MS_S32 stMSS32;

    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_PROXY_IpReset == NULL)
    {
        DBG_ERR(740, "DRV_ISP_PROXY_IpReset %p err \n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_PROXY_IpReset);
        stMSS32 = -1;
    }
    else
    {
        (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_PROXY_IpReset(uDevId, uFlag);
        stMSS32 = 0;
    }
    return stMSS32;
}

static void _HAL_ISP_DEBUG_IspResetWrite(char *u8Buf, int nLen, void *v)
{
    s32 s32Ret;
    MS_U32 stMSU32;
    char cVals[128] = {0};

    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%u", &stMSU32);
    if (s32Ret == 1)
    {
        _HAL_ISP_COMMON_IspResetStore(0, stMSU32);
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
}

static void _HAL_ISP_DEBUG_IspFileWrite(char *u8Buf, int nLen, void *v)
{
    u32 num;
    char cVals[128] = {0};

    num = nLen;
    if (nLen > 0x7e)
    {
        num = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, num);
    cVals[num] = 0;
    if (nLen < 1)
    {
        CamOsPrintf(": %s parse fail.\n", cVals);
    }
    else
    {
        _HAL_ISP_COMMON_IspFileWriteStore(0, cVals);
    }
}

MS_S32 _HAL_ISP_COMMON_IspRootShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    if ((*g_pstIspModDbgParam)->pIspRoot == NULL)
    {
        DBG_ERR(1105, "ps8IspRoot %p \n", 0);
    }
    else
    {
        CamProcSeqPrintf(m, "%s\n", (*g_pstIspModDbgParam)->pIspRoot);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspRootRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_IspRootShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_IspRootStore(MS_U32 uDevId, char *pu8Path)
{
    s32 s32Ret;
    char *dest;

    dest = (*g_pstIspModDbgParam)->pIspRoot;
    if (dest == NULL)
    {
        DBG_ERR(1120, "ps8IspRoot %p \n", 0);
    }
    else
    {
        s32Ret = CamOsStrlen(pu8Path);
        CamOsStrncpy(dest, pu8Path, s32Ret + 1);
        CamOsPrintf("%s Set isp root: %s\n", __FUNCTION__, dest);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspRootWrite(char *u8Buf, int nLen, void *v)
{
    u32 num;
    char cVals[128] = {0};

    num = nLen;
    if (nLen > 0x7e)
    {
        num = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, num);
    cVals[num] = 0;
    if (nLen < 1)
    {
        CamOsPrintf(": %s parse fail.\n", cVals);
    }
    else
    {
        _HAL_ISP_COMMON_IspRootStore(0, cVals);
    }
}

MS_S32 _HAL_ISP_COMMON_MloadInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    MLOAD_HANDLE(*ptBakMloadHandle)[32] = (*g_pstIspModDbgParam)->ptBakMloadHandle;
    MloadHandle_t *pHandle;
    int            i;

    if (!ptBakMloadHandle)
    {
        DBG_ERR(1132, "ptBakMloadHandle %p err \n", ptBakMloadHandle);
        return -1;
    }
    for (i = 0; i < 32; i++)
    {
        pHandle = (MloadHandle_t *)ptBakMloadHandle[i];
        if (pHandle)
        {
            CamProcSeqPrintf(m, "\n[Mload] Index = %d, handle = %p", i, pHandle);
            CamProcSeqPrintf(m, "\nWorking = %d", pHandle->iMloadWorkingQueueIndex);
            CamProcSeqPrintf(m, "\nAvailable = %d", pHandle->iMloadAvailableCounter);
            CamProcSeqPrintf(m, "\nAllocated = %d", pHandle->iMloadAllocatedCounter);
            CamProcSeqPrintf(m, "\niDbgMaxAllocated = %d", pHandle->iDbgMaxAllocated);
            CamProcSeqPrintf(m, "\niDbgErrorFlag = 0x%x\n", pHandle->iDbgErrorFlag);
        }
    }
    return 0;
}

static void _HAL_ISP_DEBUG_MloadInfoRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_MloadInfoShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_MloadFileWriteStore(MS_U32 uDevId, char *buf)
{
    u32 num;
    s32 s32Ret;
    int s32Val;
    int s32Val2;
    ISP_MLOAD_OUTPUT stISPMLOADOUTPUT;
    int param[6] = {0};
    char cVals[32];

    CamOsSscanf(buf, "%s", cVals);
    num = CamOsStrlen("isp_read");
    s32Ret = CamOsStrncmp(cVals, "isp_read", num);
    if (s32Ret == 0)
    {
        CamOsSscanf(buf, "%s %d %d %d", cVals, &param[0], &param[1], param + 2);
        CamOsPrintf("[isp_read] DevId:%d isp_read fmt=%dBytes, size=%d, id=%d\n", uDevId, param[0], param[1], param[2]);
        for (s32Val2 = 0; s32Val2 < param[1]; s32Val2++)
        {
            s32Val = (*g_pstIspModDbgParam)->pstIspProcfsOps->DrvIspMloadRead(uDevId, param[0], param[2], s32Val2, &stISPMLOADOUTPUT);
            if (s32Val == 0)
            {
                CamOsPrintf("%.3d:0x%.4X,0x%.4X,0x%.4X\n", s32Val2, (u32)(u16)stISPMLOADOUTPUT.mload_rdata[0], (u32)(u16)stISPMLOADOUTPUT.mload_rdata[1], (u32)(u16)stISPMLOADOUTPUT.mload_rdata[2]);
            }
            else
            {
                CamOsPrintf("\nDrvIsp_MLoadRead FAIL\n");
            }
        }
    }
    else
    {
        CamOsPrintf("Unknown:%s\n", cVals);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_MloadFileWrite(char *u8Buf, int nLen, void *v)
{
    u32 num;
    char cVals[128] = {0};

    num = nLen;
    if (nLen > 0x7e)
    {
        num = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, num);
    cVals[num] = 0;
    if (nLen < 1)
    {
        CamOsPrintf(": %s parse fail.\n", cVals);
    }
    else
    {
        _HAL_ISP_COMMON_MloadFileWriteStore(0, cVals);
    }
}

void HalIspProcInit(void)
{
    g_pRootIspHalDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_ISP);
    if (g_initHalIspProc || !g_pRootIspHalDir)
    {
        return;
    }
    if (!CamProcCreate("isp_ints", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspIntsRead, NULL, NULL))
    {
        DBG_ERR(1327, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1327);
        return;
    }
    if (!CamProcCreate("ispmid_info", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspmidInfoRead, NULL, NULL))
    {
        DBG_ERR(1335, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1335);
        goto fail_isp_ints;
    }
    if (!CamProcCreate("isp_clk", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspClkRead, _HAL_ISP_DEBUG_IspClkWrite, NULL))
    {
        DBG_ERR(1343, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1343);
        goto fail_ispmid_info;
    }
    if (!CamProcCreate("isp_reset", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspResetRead, _HAL_ISP_DEBUG_IspResetWrite, NULL))
    {
        DBG_ERR(1350, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1350);
        goto fail_isp_clk;
    }
    if (!CamProcCreate("isp", g_pRootIspHalDir, NULL, _HAL_ISP_DEBUG_IspFileWrite, NULL))
    {
        DBG_ERR(1357, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1357);
        goto fail_isp_reset;
    }
    if (!CamProcCreate("isproot", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspRootRead, _HAL_ISP_DEBUG_IspRootWrite, NULL))
    {
        DBG_ERR(1364, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1364);
        goto fail_isp;
    }
    if (!CamProcCreate("mload_info", g_pRootIspHalDir, _HAL_ISP_DEBUG_MloadInfoRead, NULL, NULL))
    {
        DBG_ERR(1371, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1371);
        goto fail_isproot;
    }
    if (!CamProcCreate("mload", g_pRootIspHalDir, NULL, _HAL_ISP_DEBUG_MloadFileWrite, NULL))
    {
        DBG_ERR(1378, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 1378);
        goto fail_mload_info;
    }
    g_initHalIspProc = 1;
    return;

fail_mload_info:
    CamProcRemoveEntry("isp", g_pRootIspHalDir);
fail_isproot:
    CamProcRemoveEntry("isproot", g_pRootIspHalDir);
fail_isp:
    CamProcRemoveEntry("isp", g_pRootIspHalDir);
fail_isp_reset:
    CamProcRemoveEntry("isp_reset", g_pRootIspHalDir);
fail_isp_clk:
    CamProcRemoveEntry("isp_clk", g_pRootIspHalDir);
fail_ispmid_info:
    CamProcRemoveEntry("ispmid_info", g_pRootIspHalDir);
fail_isp_ints:
    CamProcRemoveEntry("isp_ints", g_pRootIspHalDir);
}

void HalIspProcDeInit(void)
{
    if (g_initHalIspProc != 0)
    {
        CamProcRemoveEntry("mload",g_pRootIspHalDir);
        CamProcRemoveEntry("mload_info",g_pRootIspHalDir);
        CamProcRemoveEntry("isproot",g_pRootIspHalDir);
        CamProcRemoveEntry("isp",g_pRootIspHalDir);
        CamProcRemoveEntry("isp_reset",g_pRootIspHalDir);
        CamProcRemoveEntry("isp_clk",g_pRootIspHalDir);
        CamProcRemoveEntry("ispmid_info",g_pRootIspHalDir);
        CamProcRemoveEntry("isp_ints",g_pRootIspHalDir);
        g_initHalIspProc = 0;
    }
}

#define ISP_TS(intr, bit) \
    (MI_U32)(*pstIspIrqTS)[0][intr].ts[bit].nSec % 100, (MI_U32)(*pstIspIrqTS)[0][intr].ts[bit].nNanoSec / 1000
#define ISP_INTERVAL_US(intr, bit) ((*pstIspFrameIntervalInfo)[0][intr][bit].u32FrameIntervalNanoSec / 1000)

MS_S32 HalIspIntsProcShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    IspIsrStatis_t *   pstIspInts                              = (*g_pstIspModDbgParam)->pstIspInts;
    IspFrameIntervalInfo_t (*pstIspFrameIntervalInfo)[1][7][16] = (*g_pstIspModDbgParam)->pstIspFrameIntervalInfo;
    IspIrqTimeStamp_t (*pstIspIrqTS)[1][7]                      = (*g_pstIspModDbgParam)->pstIspIrqTS;
    MI_U32 (*pu32IspIrqLineCnt)[1][7][16]                       = (*g_pstIspModDbgParam)->pu32IspIrqLineCnt;
    MI_U32 (*pu32IspIrqLineCntStats)[1][7][16][16]              = (*g_pstIspModDbgParam)->pu32IspIrqLineCntStats;
    MI_U16 *pu16IspFrameModeEn                                  = (*g_pstIspModDbgParam)->pu16IspFrameModeEn;
    MI_U16 *pu16IspChMap                                        = (*g_pstIspModDbgParam)->pu16IspChMap;
    MI_U32 (*pu32IspFrameDoneIntCnt)[1][4]                      = (*g_pstIspModDbgParam)->pu32IspFrameDoneIntCnt;
    MI_U32 (*pu32IspFrameDonePeriod)[1][4]                      = (*g_pstIspModDbgParam)->pu32IspFrameDonePeriod;
    int i;

    if (uDevId != 0 || !pstIspInts || !pstIspFrameIntervalInfo || !pu32IspIrqLineCnt || !pu32IspIrqLineCntStats || !pu16IspFrameModeEn || !pu16IspChMap
        || !pu32IspFrameDoneIntCnt || !pu32IspFrameDonePeriod)
    {
        DBG_ERR(281,
                "devid %d pstIspInts %p, pstIspFrameIntervalInfo %p pu32IspIrqLineCnt %p pu32IspIrqLineCntStats %p pu16IspFrameModeEn %p pu16IspChMap %p "
                "pu32IspFrameDoneIntCnt %p pu32IspFrameDonePeriod %p err \n",
                uDevId, pstIspInts, pstIspFrameIntervalInfo, pu32IspIrqLineCnt, pu32IspIrqLineCntStats, pu16IspFrameModeEn, pu16IspChMap,
                pu32IspFrameDoneIntCnt, pu32IspFrameDonePeriod);
        return -1;
    }
    CamProcSeqPrintf(m, " === ISP Core %d int info ==================================\n", 0);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "frame_count", pstIspInts->nFrameCount);
    CamProcSeqPrintf(m, "%s\t\t\t: %d us\n", "frame interval", ISP_INTERVAL_US(0, 12));
    CamProcSeqPrintf(m, "%s\t\t: %d\n", "P0 VIF FS Rising", pstIspInts->nIspIntCnt[0]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P0_FIFO_FULL", pstIspInts->nIspIntCnt[6]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P1_FIFO_FULL", pstIspInts->nIspIntCnt[7]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P2_FIFO_FULL", pstIspInts->nIspIntCnt[8]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P0_VS_ERR", pstIspInts->nIspIntCnt[14]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P1_VS_ERR", pstIspInts->nIspIntCnt[15]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d, %02d.%06u, %u\n", "ISPIF_VSYNC", pstIspInts->nIspIntCnt[12], ISP_TS(0, 12), (*pu32IspIrqLineCnt)[0][0][12]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d, %02d.%06u, %u\n", "AE_DONE    ", pstIspInts->nIspInt4Cnt[1], ISP_TS(3, 1), (*pu32IspIrqLineCnt)[0][3][1]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d us\n", "AE_DONE period", ISP_INTERVAL_US(3, 1));
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "AWB_DONE", pstIspInts->nIspInt4Cnt[3]);
    CamProcSeqPrintf(m, "%s\t\t\t\t: %d\n", "AF_DONE", pstIspInts->nIspInt4Cnt[7]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "AF_DMA_ERR", pstIspInts->nIspInt4Cnt[9]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "MLOAD_DONE", pstIspInts->nIspInt4Cnt[0]);
    CamProcSeqPrintf(m, "%s\t\t: %d, %02d.%06u\n", "SW_INT_OUTPUT_DONE    ", pstIspInts->nIspInt2Cnt[14], ISP_TS(1, 14));
    CamProcSeqPrintf(m, "%s\t\t: %d us\n", "OUTPUT_DONE period", ISP_INTERVAL_US(1, 14));
    if (*pu16IspFrameModeEn)
    {
        for (i = 0; i < 4; i++)
        {
            if (*pu16IspChMap & (1 << i))
            {
                CamProcSeqPrintf(m, "\t%s%d\t\t\t: %d (%d us)\n", "CH", i, (*pu32IspFrameDoneIntCnt)[0][i], (*pu32IspFrameDonePeriod)[0][i]);
            }
        }
    }
    CamProcSeqPrintf(m, "%s\t\t\t: %d, %02d.%06u\n", "ISP_IDLE", pstIspInts->nIspIntCnt[10], ISP_TS(0, 10));
    CamProcSeqPrintf(m, "%s\t\t\t: %d us\n", "ISP BUSY period", ISP_INTERVAL_US(0, 10));
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "RDMA0_DONE", pstIspInts->nIspInt3Cnt[3]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "RDMA1_DONE", pstIspInts->nIspInt3Cnt[4]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA0_DONE", pstIspInts->nIspInt5Cnt[0]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA1_DONE", pstIspInts->nIspInt5Cnt[3]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA4_DONE", pstIspInts->nIspInt6Cnt[0]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA420_DONE", pstIspInts->nIspInt7Cnt[14]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "HDR_FRAME_DONE", pstIspInts->nIspInt2Cnt[8]);
    CamProcSeqPrintf(m, "%s\t\t: %d\n", "3DNR0_WDMA_REF_DONE", pstIspInts->nIspInt3Cnt[1]);
    CamProcSeqPrintf(m, "%s\t\t: %d\n", "3DNR0_WDMA_HIST_DONE", pstIspInts->nIspInt3Cnt[2]);
    CamProcSeqPrintf(m, "%s\t\t: %d, %02d.%06u\n", "3DNR0_FRAME_DONE", pstIspInts->nIspInt3Cnt[0], ISP_TS(2, 0));
    CamProcSeqPrintf(m, "%s\t\t: %d us\n", "3DNR0_FRAME_DONE period", ISP_INTERVAL_US(2, 0));
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "TNR_DONE", pstIspInts->nIspInt3Cnt[9]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "TNR_RDMA_MISC", pstIspInts->nIspInt3Cnt[10]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "ROT_WDMA_DONE", pstIspInts->nIspInt2Cnt[7]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "ROT_RDMA_DONE", pstIspInts->nIspInt2Cnt[10]);
    CamProcSeqPrintf(m, "%s\t\t: %d us\n", "ROT_FRAME_DONE period", ISP_INTERVAL_US(1, 10));
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "ROT_ERR_TRIG", pstIspInts->nIspInt2Cnt[11]);
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%s", "ISPIF_VSYNC :");
    for (i = 0; i < 16; i++)
    {
        CamProcSeqPrintf(m, "%d, ", (*pu32IspIrqLineCntStats)[0][0][12][i]);
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, " ===========================================================\n");
    return 0;
}

static void _HAL_ISP_DEBUG_IspIntsRead(CamProcSeqFile_t *m, void *v)
{
    HalIspIntsProcShow(m, 0);
}

static const struct
{
    MI_U32 u32Flag;
    const char *szName;
} g_astIspSkipFuncName[] = {
    {0x1, "ISP_SKIP_FUNC_SENSOR"},
    {0x2, "ISP_SKIP_FUNC_FRAME_PROC"},
    {0x4, "ISP_FORCE_ICP_ACK_TIE_ENABLE"},
    {0x8, "ISP_INFO_DBG_CMDQ_BUF"},
    {0x10, "ISP_EN_SENSOR_IN_OPEN"},
    {0x20, "ISP_SKIP_MI_ISP_ALGO_CMD"},
    {0x40, "ISP_UT_CHECK_MD5"},
    {0x80, "ISP_FORCE_ISP_CONFIG"},
    {0x100, "ISP_FORCE_3DNR_PV"},
    {0x200, "ISP_FORCE_DEF_3A"},
    {0x400, "ISP_FORCE_RDMA_BUF_ALOC"},
    {0x1000, "ISP_SKIP_CMDQ_IDX"},
    {0x2000, "ISP_FORCE_NORMAL_BAYER"},
    {0x4000, "ISP_SKIP_LOAD_IQ_FILE"},
    {0x8000, "ISP_SKIP_VIP_STATS"},
    {0x10000, "ISP_SKIP_WDR_LPF"},
    {0x40000, "ISP_FORCE_BAYER_3A"},
    {0x80000, "ISP_SKIP_ISP_RESET"},
};

MS_S32 _HAL_ISP_COMMON_IspFileWriteStore(MS_U32 uDevId, char *buf)
{
    char cmd[32];
    MS_S32 param[6] = {0};
    MI_U32 *pu32IspHalLogFlag = (*g_pstIspModDbgParam)->pu32IspHalLogFlag;
    MI_U32 *pnIspDbgSkipFuncFlag = (*g_pstIspModDbgParam)->pnIspDbgSkipFuncFlag;
    CommonIspDev_t *pstCommonIspDev = (*g_pstIspModDbgParam)->pstCommonIspDev;

    if (!pu32IspHalLogFlag || !pnIspDbgSkipFuncFlag || !pstCommonIspDev || !(*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider || !(*g_pstIspModDbgParam)->pstIspProcfsOps->IspMLoadTableGet)
    {
        DBG_ERR(759, "pu32IspHalLogFlag %p  pnIspDbgSkipFuncFlag %p pstCommonIspDev %p LIBCAMERA_IspMidSetHdrRingDivider %p IspMLoadTableGet %p err \n", pu32IspHalLogFlag, pnIspDbgSkipFuncFlag, pstCommonIspDev, (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider, (*g_pstIspModDbgParam)->pstIspProcfsOps->IspMLoadTableGet);
        return -1;
    }
    CamOsSscanf(buf, "%s", cmd);
    if (CamOsStrncmp(cmd, "log_hal_en", CamOsStrlen("log_hal_en")) == 0)
    {
        CamOsSscanf(buf, "%s %d", cmd, &param[0]);
        CamOsPrintf("[log_hal_en] 0x%x\n", param[0]);
        *pu32IspHalLogFlag = param[0];
    }
    else if (CamOsStrncmp(cmd, "log_en", CamOsStrlen("log_en")) == 0)
    {
        CamOsSscanf(buf, "%s %d %d", cmd, &param[0], &param[1]);
        CamOsPrintf("[log_en] id:%d en:%d\n", param[0], param[1]);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->IspLogSetEn(param[0], param[1]);
    }
    else if (CamOsStrncmp(cmd, "isp_irq_mask", CamOsStrlen("isp_irq_mask")) == 0)
    {
        CamOsPrintf("[isp_irq_mask]\n");
        if ((*g_pstIspModDbgParam)->pstDrvIspHnd[uDevId])
            (*g_pstIspModDbgParam)->pstIspProcfsOps->HalIspMaskIntAll((*g_pstIspModDbgParam)->pstDrvIspHnd[uDevId]);
    }
    else if (CamOsStrncmp(cmd, "ctlflag", CamOsStrlen("ctlflag")) == 0)
    {
        CamOsSscanf(buf, "%s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->CameraDebugSetControlFlag(param[3], param[0], param[1], param[2]);
        CamOsPrintf("[ctlflag] DevId:%d Ch:%d Flag:0x%X En:%d\n", param[3], param[0], param[1], param[2]);
    }
    else if (CamOsStrncmp(cmd, "hdr_ring_cfg", CamOsStrlen("hdr_ring_cfg")) == 0)
    {
        CamOsSscanf(buf, "%s %d %d", cmd, &param[0], &param[1]);
        if (param[1] <= 16 && param[1] != 0)
        {
            (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider(param[0], param[1]);
        }
        CamOsPrintf("[hdr_ring_cfg] %d\n", param[1]);
    }
    else if (CamOsStrncmp(cmd, "skip_func", CamOsStrlen("skip_func")) == 0)
    {
        CamOsSscanf(buf, "%s %d", cmd, &param[0]);
        CamOsPrintf("[skip_func] 0x%x\n", param[0]);
        switch (param[0])
        {
            case 0x1:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_FUNC_SENSOR");
                break;
            case 0x2:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_FUNC_FRAME_PROC");
                break;
            case 0x4:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_ICP_ACK_TIE_ENABLE");
                break;
            case 0x8:
                CamOsPrintf("Cmd[%s]\n", "ISP_INFO_DBG_CMDQ_BUF");
                break;
            case 0x10:
                CamOsPrintf("Cmd[%s]\n", "ISP_EN_SENSOR_IN_OPEN");
                break;
            case 0x20:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_MI_ISP_ALGO_CMD");
                break;
            case 0x40:
                CamOsPrintf("Cmd[%s]\n", "ISP_UT_CHECK_MD5");
                break;
            case 0x80:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_ISP_CONFIG");
                break;
            case 0x100:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_3DNR_PV");
                break;
            case 0x200:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_DEF_3A");
                break;
            case 0x400:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_RDMA_BUF_ALOC");
                break;
            case 0x1000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_CMDQ_IDX");
                break;
            case 0x2000:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_NORMAL_BAYER");
                break;
            case 0x4000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_LOAD_IQ_FILE");
                break;
            case 0x8000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_VIP_STATS");
                break;
            case 0x10000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_WDR_LPF");
                break;
            case 0x40000:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_BAYER_3A");
                break;
            case 0x80000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_ISP_RESET");
                break;
            case 0x100000:
                CamOsPrintf("Cmd[%s]\n", "ISP_AOV_RECOVERY");
                break;
            case 0x200000:
                CamOsPrintf("Cmd[%s]\n", "ISP_INIT_STATS_BUFF_AS_ZERO");
                break;
            default:
                CamOsPrintf("Cmd[%s]\n", "Unknown");
                break;
        }
        if (param[0] == 0)
        {
            *pnIspDbgSkipFuncFlag = 0;
        }
        else
        {
            *pnIspDbgSkipFuncFlag |= param[0];
        }
    }
    else if (CamOsStrncmp(cmd, "ae_gain", CamOsStrlen("ae_gain")) == 0)
    {
        CamOsSscanf(buf, "%s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAe.tAeOutput.SensorGain = param[1] ? param[1] : 0x400;
        pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAe.tAeOutput.IspGain = param[2] ? param[2] : 0x400;
        pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAe.tAeOutput.i4BVx16384 = param[3] ? param[3] : -5 * 16384;
        CamOsPrintf("\n------> SensorGain=%d, IspGain=%d, i4BVx16384=%d.-", pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAe.tAeOutput.SensorGain, pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAe.tAeOutput.IspGain, pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAe.tAeOutput.i4BVx16384);
    }
    else if (CamOsStrncmp(cmd, "awb_gain", CamOsStrlen("awb_gain")) == 0)
    {
        CamOsSscanf(buf, "%s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAwb.tAwbOutput.tGain.nRgain = param[1] ? param[1] : 0x400;
        pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAwb.tAwbOutput.tGain.nBgain = param[2] ? param[2] : 0x400;
        CamOsPrintf("\n------> AWB Gain R=%d, B=%d.-", pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAwb.tAwbOutput.tGain.nRgain, pstCommonIspDev[uDevId]._pIspChDatas[param[0]]->tAwb.tAwbOutput.tGain.nBgain);
    }
    else if (CamOsStrncmp(cmd, "isp_mload_read", CamOsStrlen("isp_mload_read")) == 0)
    {
        const u16 *pData;
        MS_S32 n;
        MS_S32 id = 0;
        MS_S32 nNumData = 0;
        MS_S32 nDataWidthInBytes = 0;
        MS_S32 nIspCh = 0;

        CamOsSscanf(buf, "%s %d %d %d %d", cmd, &nDataWidthInBytes, &nNumData, &id, &nIspCh);
        CamOsPrintf("[isp_mload_read] fmt=%dBytes, size=%d, id=%d, ch=%d\n", nDataWidthInBytes, nNumData, id, nIspCh);
        if (pstCommonIspDev[uDevId]._pIspChDatas[nIspCh] && pstCommonIspDev[uDevId]._pIspChDatas[nIspCh]->_hIspMloadHnd)
        {
            pData = (const u16 *)(*g_pstIspModDbgParam)->pstIspProcfsOps->IspMLoadTableGet(pstCommonIspDev[uDevId]._pIspChDatas[nIspCh]->_hIspMloadHnd, id);
            if (pData)
            {
                for (n = 0; n < nNumData; n++)
                {
                    switch (nDataWidthInBytes)
                    {
                        case 2:
                            CamOsPrintf("%d:0x%.4X\n", n, pData[0]);
                            pData++;
                            break;
                        case 4:
                            CamOsPrintf("%d:0x%.4X,0x%.4X\n", n, pData[0], pData[1]);
                            pData += 2;
                            break;
                        case 8:
                            CamOsPrintf("%d:0x%.4X,0x%.4X,0x%.4X\n", n, pData[0], pData[1], pData[2]);
                            pData += 4;
                            break;
                    }
                }
            }
            else
            {
                CamOsPrintf("Mload bffer is NULL!\n");
            }
        }
        else
        {
            CamOsPrintf("ChData or Mload handle is NULL!\n");
        }
    }
    else if (CamOsStrncmp(cmd, "dump_data", CamOsStrlen("dump_data")) == 0)
    {
        CommonIspChData_t *pIspChData;
        MS_U32 uDevId = 0;
        MS_U32 uDevCh = 0;
        MS_U32 uBufType = 0;
        MS_U32 uCopySize;
        CamOsTimespec_t tRes;
        char strTempFileName[128];
        CamFsFd fd = NULL;
        void *pVirtAddr;

        CamOsGetMonotonicTime(&tRes);
        CamOsSscanf(buf, "%s %d %d %d", cmd, &uDevId, &uDevCh, &uBufType);
        pIspChData = pstCommonIspDev[uDevId]._pIspChDatas[uDevCh];
        if (!pIspChData || !pIspChData->_bIspChnEn)
        {
            CamOsPrintf("ERROR! pIspChData is NULL or pIspChData  is disable\n");
            return -1;
        }
        switch (uBufType)
        {
            case 3:
                pVirtAddr = pIspChData->stIsp3dnrRefBufPoolInfo.pVirt;
                uCopySize = pIspChData->stIsp3dnrRefBufPoolInfo.nBufSize;
                CamOsSprintf(strTempFileName, "/mnt/Isp3dnrRefData_dev%d_ch%d_%d", uDevId, uDevCh, (u32)tRes.nSec);
                break;
            case 4:
                pVirtAddr = pIspChData->stIsp3dnrHistBufPoolInfo.pVirt;
                uCopySize = pIspChData->stIsp3dnrHistBufPoolInfo.nBufSize;
                CamOsSprintf(strTempFileName, "/mnt/Isp3dnrHistData_dev%d_ch%d_%d", uDevId, uDevCh, (u32)tRes.nSec);
                break;
            case 5:
                pVirtAddr = pIspChData->stIsp3dnrMotBufPoolInfo.pVirt;
                uCopySize = pIspChData->stIsp3dnrMotBufPoolInfo.nBufSize;
                CamOsSprintf(strTempFileName, "/mnt/IspMotionData_dev%d_ch%d_%d", uDevId, uDevCh, (u32)tRes.nSec);
                break;
            case 6:
                pVirtAddr = pIspChData->stIspWdrBufPoolInfo.pVirt;
                uCopySize = pIspChData->stIspWdrBufPoolInfo.nBufSize;
                CamOsSprintf(strTempFileName, "/mnt/IspWdrBigData_dev%d_ch%d_%d", uDevId, uDevCh, (u32)tRes.nSec);
                break;
            case 7:
                pVirtAddr = pIspChData->stIspWdrSmaBufPoolInfo.pVirt;
                uCopySize = pIspChData->stIspWdrSmaBufPoolInfo.nBufSize;
                CamOsSprintf(strTempFileName, "/mnt/IspWdrSmallData_dev%d_ch%d_%d", uDevId, uDevCh, (u32)tRes.nSec);
                break;
            default:
                CamOsPrintf("[dump_data] Invalid Buffer type!!!! BufType = %d\n", uBufType);
                return -1;
        }
        if (CamFsOpen(&fd, strTempFileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
        {
            CamOsPrintf("Open %s Faild\n", strTempFileName);
        }
        if (fd)
        {
            CamFsSeek(fd, 0, CAM_FS_SEEK_SET);
            if (CamFsWrite(fd, pVirtAddr, uCopySize) != uCopySize)
            {
                CamOsPrintf("fwrite %s fail\n", strTempFileName);
            }
            else
            {
                CamOsPrintf("dump file %s ok len%d offset%d\n", strTempFileName, uCopySize, 0);
            }
            CamFsClose(fd);
        }
    }
    else
    {
        CamOsPrintf("Unknown:%s\n", cmd);
    }
    return 0;
}
