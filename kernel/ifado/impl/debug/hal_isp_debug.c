#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "../common/hal_common/hal_isp_cmdq_if.h"
#include "../isp/hal_common/mload_common.h"
#include "../isp/hal_common/ifado/hal_mload.h"
#include "../isp/hal_common/drv_mload.h"
#include "../isp/hal_common/ifado/hal_isp_af.h"
#include "../isp/hal_common/drv_ms_isp_general.h"
#include "../isp/hal_common/drv_ms_rwcfg.h"
#include "../isp/hal_common/ifado/ifado_reg_isp0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_af1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_af.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_alsc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_ci.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_ct_spk.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_decomp.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr00.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr01.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr02.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr03.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr04.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr05.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr06.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dnr07.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dobc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_dpc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_ee.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_fbcd.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_gain1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_hdr1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_hdr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_tnr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_log.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_lsc.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_mlnr0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_mlnr1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_mload.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_patgen.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_pxl0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_pxl1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_rgbir.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_rot.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_shp0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_sta.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_tnr_log.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr3.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr4.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr5.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_wdr6.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_xnr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_xvr2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_xvr.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee0.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee10.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee11.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee12.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee1.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yee2.h"
#include "../isp/hal_common/ifado/ifado_reg_isp_yuv0.h"
#include "../isp/hal_common/ifado/hal_isp.h"
#include "../isp/hal_common/ifado/hal_isp_shadow.h"
#include "../isp/hal_common/drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../isp/hal_common/ifado/iq_apiset.h"
#include "mi_isp_ae_datatype.h"
#include "../isp/hal_common/isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "../isp/hal_common/drv_isp.h"
#include "../isp/hal_common/drv_isp_private.h"
#include "../isp/hal_common/libcamera.h"
#include "../isp/hal_common/isp_utility.h"
#include "../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_internal.h"
#include "../../interface/include/vif/mi_vif_internal.h"
#include "../isp/hal_common/libcamera_private.h"
#include "../isp/hal_common/ifado/hal_interrupt_handler.h"
#include "../isp/mi_isp_impl_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

static void _HAL_ISP_DEBUG_RegInfoRead(CamProcSeqFile_t *m, void *v);
MS_S32 _HAL_ISP_COMMON_RegInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId);
static void _HAL_ISP_DEBUG_RegInfoWrite(char *u8Buf, int nLen, void *v);
MS_S32 _HAL_ISP_COMMON_RegInfoStore(MS_U32 uDevId, char *pBuf);
MS_S32 HalIspIntsProcShow(CamProcSeqFile_t *m, MS_U32 uDevId);
MS_S32 _HAL_ISP_COMMON_IspInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId);
MS_S32 _HAL_ISP_COMMON_IspClkShow(CamProcSeqFile_t *m, MS_U32 uDevId);
MS_S32 _HAL_ISP_COMMON_IspClkStore(MS_U32 uDevId, MS_U32 uClkRate);
MS_S32 _HAL_ISP_COMMON_IspResetShow(CamProcSeqFile_t *m, MS_U32 uDevId);
MS_S32 _HAL_ISP_COMMON_IspResetStore(MS_U32 uDevId, MS_U32 uFlag);
MS_S32 _HAL_ISP_COMMON_IspFileWriteStore(MS_U32 uDevId, char *buf);
MS_S32 _HAL_ISP_COMMON_IspRootShow(CamProcSeqFile_t *m, MS_U32 uDevId);
MS_S32 _HAL_ISP_COMMON_IspRootStore(MS_U32 uDevId, char *pu8Path);
MS_S32 _HAL_ISP_COMMON_MloadInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId);
MS_S32 _HAL_ISP_COMMON_MloadFileWriteStore(MS_U32 uDevId, char *buf);
static void _HAL_ISP_DEBUG_IspIntsRead(CamProcSeqFile_t *m, void *v);
static void _HAL_ISP_DEBUG_IspmidInfoRead(CamProcSeqFile_t *m, void *v);
static void _HAL_ISP_DEBUG_IspClkRead(CamProcSeqFile_t *m, void *v);
static void _HAL_ISP_DEBUG_IspClkWrite(char *u8Buf, int nLen, void *v);
static void _HAL_ISP_DEBUG_IspResetRead(CamProcSeqFile_t *m, void *v);
static void _HAL_ISP_DEBUG_IspResetWrite(char *u8Buf, int nLen, void *v);
static void _HAL_ISP_DEBUG_IspFileWrite(char *u8Buf, int nLen, void *v);
static void _HAL_ISP_DEBUG_IspRootRead(CamProcSeqFile_t *m, void *v);
static void _HAL_ISP_DEBUG_IspRootWrite(char *u8Buf, int nLen, void *v);
static void _HAL_ISP_DEBUG_MloadInfoRead(CamProcSeqFile_t *m, void *v);
static void _HAL_ISP_DEBUG_MloadFileWrite(char *u8Buf, int nLen, void *v);

MI_U32 g_initHalIspProc;

CamProcEntry_t *g_pRootIspHalDir;

MS_S32 _HAL_ISP_COMMON_IspInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    u32 u32Mod0;
    u32 u32Val;
    MI_U32 stU32;
    CommonIspChData_t *pVal;
    u32 u32Val2;
    IspRotationType_e stIspRotationTypee;
    u64 u64Val;
    u32 u32Val3;
    MI_ISP_ModDbgParams_t *pVal2;
    MS_U32 stMSU32;
    MS_U32 stMSU322;
    IspRunMode_e stIspRunModee;
    IspHdrType_e stIspHdrTypee;
    u32 u32Val4;
    ISP_DATAPRECISION stISPDATAPRECISION;
    SEN_BAYER stSENBAYER;
    SEN_RGBIR stSENRGBIR;
    MI_U32 stU322;
    MI_U32 stU323;
    u32 u32Val6;
    u32 u32Val7;
    u32 u32Val8;
    CommonIspDev_t *pVal3;
    ChipInfo_t *pVal4;
    int s32Val;
    CommonIspChData_t **pVal5;

    pVal2 = *g_pstIspModDbgParam;
    pVal4 = pVal2->pstChipInfo;
    pVal3 = pVal2->pstCommonIspDev;
    if ((((uDevId == 0) && (pVal4 != (ChipInfo_t *)0)) && (pVal3 != (CommonIspDev_t *)0)) && ((pVal2->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider != (void *)0 && (pVal2->pstIspProcfsOps->BufPoolGetMaxUsed != (void *)0))))
    {
        CamProcSeqPrintf(m, "Build Info\t: [%s]\n", "2025-04-01_17-24-47");
        CamProcSeqPrintf(m, "ChipRev: %d, Bus: %d, ResId: %d\n", pVal4->u32ChipRevision, (u32)(pVal4->tDramInfo).nBusWidth, (u32)pVal4->u16ResolutionId);
        CamProcSeqPrintf(m, "Dev ID = %d\n", 0);
        CamProcSeqPrintf(m, " ==========================================================================================================================================\n");
        CamProcSeqPrintf(m, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID WdmaID ShDly GnDly ShDiff GnDiff CtrlFlag  Cus3A  nFrmCnt MaxUse\n");
        CamProcSeqPrintf(m, " ------------------------------------------------------------------------------------------------------------------------------------------\n");
        s32Val = 0;
        pVal5 = pVal3->_pIspChDatas;
        do
        {
            pVal = *pVal5;
            if ((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0))
            {
                u32Val = pVal->_uIspSensorBindId;
                stMSU32 = (pVal->_stIspCfgAttr).tCrop.w;
                stMSU322 = (pVal->_stIspCfgAttr).tCrop.h;
                stIspRunModee = pVal->_eIspRunMode;
                stIspHdrTypee = (pVal->stHdrCfg).eHDRMode;
                u32Val4 = pVal->_uIsp3dnrLevel;
                stIspRotationTypee = pVal->_eIspRotationType;
                stISPDATAPRECISION = (pVal->_stIspCfgAttr).eIspDataPrecision;
                stSENBAYER = (pVal->_stIspCfgAttr).eSnrBayerID;
                stSENRGBIR = (pVal->_stIspCfgAttr).eSnrRgbIrId;
                u32Val3 = pVal->_uIspWdmaBindId;
                stU322 = (pVal->_stIspSnrInfo).nAEShutterDelay;
                stU323 = (pVal->_stIspSnrInfo).nAEGainDelay;
                u32Val6 = (pVal->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrShutter;
                u32Val7 = (pVal->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrGain;
                u32Val8 = pVal->_uIspCtrlFlag;
                u32Val2 = pVal->_uIspCus3aFlag;
                u64Val = pVal->_u64IspFrameCount;
                stU32 = (*g_pstIspModDbgParam)->pstIspProcfsOps->BufPoolGetMaxUsed(pVal->hIspStatsBufPoolHnd);
                CamProcSeqPrintf(m, "  %2d %4d %4d   %d   %d    %d   %d  %2d     %d     %d 0x%03x 0x%04x     %d     %d      %d      %d     0x%02x  0x%02x %8lld      %d\n", s32Val, stMSU32, stMSU322, stIspRunModee, stIspHdrTypee, u32Val4, stIspRotationTypee, stISPDATAPRECISION, stSENBAYER, stSENRGBIR, u32Val & 0xfff, (u32)(u16)u32Val3, stU322, stU323, u32Val6, u32Val7, u32Val8, u32Val2, u64Val, stU32);
            }
            s32Val++;
            pVal5++;
        } while (s32Val != 0x20);
        CamProcSeqPrintf(m, " ==========================================================================================================================================\n");
        CamProcSeqPrintf(m, " ==========================================================================================================================================\n");
        CamProcSeqPrintf(m, "  Ch  VifDoneCnt  IQFsCnt(Lost)  DGainCnt(Lost)  MLost  AeCnt  AwbCnt  Shutter  SnrGain  ColorTmp  AwbR  AwbGR  AwbRB  AwbB\n");
        CamProcSeqPrintf(m, " ------------------------------------------------------------------------------------------------------------------------------------------\n");
        s32Val = 0;
        pVal5 = pVal3->_pIspChDatas;
        do
        {
            pVal = *pVal5;
            if ((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0))
            {
                u32Val3 = (pVal->tDbgInfo).nLastFrameIndex;
                u32Mod0 = (u32)pVal->_uIspLastSensorFID % 10000;
                CamProcSeqPrintf(m, "  %2u  %10u  %7u(%4u)  %8u(%4u)  %5u  %5u  %6u  %7u  %7u  %8u  %4u  %5u  %5u  %4u\n", s32Val, u32Mod0, pVal->u32ApplyIQFsCnt, pVal->u32ApplyIQFsLostCnt, pVal->u32ApplyDGainCnt, pVal->u32ApplyDGainLostCnt, pVal->u32MloadLostCnt, pVal->u32DoAeCount, pVal->u32DoAwbCount, (pVal->tDbgInfo).Shutter[u32Val3], (pVal->tDbgInfo).SensorGain[u32Val3], (pVal->tDbgInfo).ColorTmp[u32Val3], (pVal->tDbgInfo).nAwbR, (pVal->tDbgInfo).nAwbGR, (pVal->tDbgInfo).nAwbGB, (pVal->tDbgInfo).nAwbB);
            }
            s32Val++;
            pVal5++;
        } while (s32Val != 0x20);
        CamProcSeqPrintf(m, " ==========================================================================================================================================\n");
        stU32 = (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider(0);
        CamProcSeqPrintf(m, "HdrRing   : %d\n", stU32);
        CamProcSeqPrintf(m, "MaxCmdQWr : %d\n", pVal3->u32IspDbgCmdqBufRegWriteMaxNum);
    }
    else
    {
        DBG_ERR(635, "%s, ISP device ID(%d) pstChipInfo %p pstCommonIspDev %p LIBCAMERA_IspMidGetHdrRingDividerError %p BufPoolGetMaxUsed %p err !\n", __FUNCTION__, uDevId, pVal4, pVal3, (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider, (*g_pstIspModDbgParam)->pstIspProcfsOps->BufPoolGetMaxUsed);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspmidInfoRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_IspInfoShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_IspClkShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    MS_S32 stMSS32;
    MI_U32 stU32;

    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate == (void *)0)
    {
        DBG_ERR(726, "DRV_ISP_MODULE_GetClkRate %p err \n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate);
        stMSS32 = -1;
    }
    else
    {
        stU32 = (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate(uDevId);
        CamProcSeqPrintf(m, "%lu\n", stU32);
        stMSS32 = 0;
    }
    return stMSS32;
}

static void _HAL_ISP_DEBUG_IspClkRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_IspClkShow(m, 0);
}

MS_S32 _HAL_ISP_COMMON_IspClkStore(MS_U32 uDevId, MS_U32 uClkRate)
{
    MS_S32 stMSS32;
    MI_U32 stU32;

    if (((*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_SetClkRate == (void *)0) || ((*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate == (void *)0))
    {
        DBG_ERR(740, "DRV_ISP_MODULE_SetClkRate %p DRV_ISP_MODULE_SetClkRate %p err\n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_SetClkRate, (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate);
        stMSS32 = -1;
    }
    else
    {
        (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_SetClkRate(uDevId, uClkRate);
        stU32 = (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_CLK_GetClkRate(uDevId);
        if (stU32 == uClkRate)
        {
            CamOsPrintf("Set ISP clock:%lu SUCCESS!\n", stU32);
        }
        else
        {
            DBG_ERR(749, "Set ISP clock:%lu FAIL!\n", uClkRate);
        }
        stMSS32 = 0;
    }
    return stMSS32;
}

static void _HAL_ISP_DEBUG_IspClkWrite(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MS_U32 stMSU32;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%u", &stMSU32);
    if (sts32 == 1)
    {
        _HAL_ISP_COMMON_IspClkStore(0, stMSU32);
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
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

    if ((*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_PROXY_IpReset == (void *)0)
    {
        DBG_ERR(765, "DRV_ISP_PROXY_IpReset %p err \n", (*g_pstIspModDbgParam)->pstIspProcfsOps->DRV_ISP_PROXY_IpReset);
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
    s32 sts32;
    MS_U32 stMSU32;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%u", &stMSU32);
    if (sts32 == 1)
    {
        _HAL_ISP_COMMON_IspResetStore(0, stMSU32);
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}


static void _HAL_ISP_DEBUG_IspFileWrite(char *u8Buf, int nLen, void *v)
{
    u32 num;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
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
    return;
}

MS_S32 _HAL_ISP_COMMON_IspRootShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    if ((*g_pstIspModDbgParam)->pIspRoot == (char *)0)
    {
        DBG_ERR(1023, "ps8IspRoot %p \n", 0);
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
    s32 sts32;
    char *dest;

    dest = (*g_pstIspModDbgParam)->pIspRoot;
    if (dest == (char *)0)
    {
        DBG_ERR(1038, "ps8IspRoot %p \n", 0);
    }
    else
    {
        sts32 = CamOsStrlen(pu8Path);
        CamOsStrncpy(dest, pu8Path, sts32 + 1);
        CamOsPrintf("%s Set isp root: %s\n", __FUNCTION__, dest);
    }
    return 0;
}

static void _HAL_ISP_DEBUG_IspRootWrite(char *u8Buf, int nLen, void *v)
{
    u32 num;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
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
    return;
}

MS_S32 _HAL_ISP_COMMON_MloadInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    MS_S32 stMSS32;
    MLOAD_HANDLE stMLOADHANDLE;
    int s32Val;

    MLOAD_HANDLE(*papvVar5)
    [32];
    papvVar5 = (*g_pstIspModDbgParam)->ptBakMloadHandle;
    if (papvVar5 == (MLOAD_HANDLE(*)[32])0)
    {
        DBG_ERR(1050, "ptBakMloadHandle %p err \n", 0);
        stMSS32 = -1;
    }
    else
    {
        s32Val = 0;
        do
        {
            stMLOADHANDLE = (*papvVar5)[s32Val];
            if (stMLOADHANDLE != (MLOAD_HANDLE)0)
            {
                CamProcSeqPrintf(m, "\n[Mload] Index = %d, handle = %p", s32Val, stMLOADHANDLE);
                CamProcSeqPrintf(m, "\nWorking = %d", *(u32 *)((int)stMLOADHANDLE + 0x2c));
                CamProcSeqPrintf(m, "\nAvailable = %d", *(u32 *)((int)stMLOADHANDLE + 0x30));
                CamProcSeqPrintf(m, "\nAllocated = %d", *(u32 *)((int)stMLOADHANDLE + 0x34));
                CamProcSeqPrintf(m, "\niDbgMaxAllocated = %d", *(u32 *)((int)stMLOADHANDLE + 0x40));
                CamProcSeqPrintf(m, "\niDbgErrorFlag = 0x%x\n", *(u32 *)((int)stMLOADHANDLE + 0x48));
            }
            s32Val++;
        } while (s32Val != 0x20);
        stMSS32 = 0;
    }
    return stMSS32;
}

static void _HAL_ISP_DEBUG_MloadInfoRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_MloadInfoShow(m, 0);
    return;
}

MS_S32 _HAL_ISP_COMMON_MloadFileWriteStore(MS_U32 uDevId, char *buf)
{
    u32 num;
    s32 sts32;
    int s32Val;
    int s32Val2;
    ISP_MLOAD_OUTPUT stISPMLOADOUTPUT;
    int s32Val3;
    int s32Val4;
    int s32Vals[4];
    char cVals[32];

    memset(&s32Val3, 0, 0x18);
    CamOsSscanf(buf, "%s", cVals);
    num = CamOsStrlen("isp_read");
    sts32 = CamOsStrncmp(cVals, "isp_read", num);
    if (sts32 == 0)
    {
        CamOsSscanf(buf, "%s %d %d %d", cVals, &s32Val3, &s32Val4, s32Vals);
        CamOsPrintf("[isp_read] DevId:%d isp_read fmt=%dBytes, size=%d, id=%d\n", uDevId, s32Val3, s32Val4, s32Vals[0]);
        for (s32Val2 = 0; s32Val2 < s32Val4; s32Val2++)
        {
            s32Val = (*g_pstIspModDbgParam)->pstIspProcfsOps->DrvIspMloadRead(uDevId, s32Val3, s32Vals[0], s32Val2, &stISPMLOADOUTPUT);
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
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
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
    return;
}

MS_S32 _HAL_ISP_COMMON_RegInfoStore(MS_U32 uDevId, char *pBuf)
{
    u32 u32Val;
    s32 sts32;
    char *szFmt;
    IspHalDbgRegInfo_t *pVal;
    HAL_ISP_HANDLE stHALISPHANDLE;
    u32 u32Val2;
    char cVals[32];
    char cVals2[32];
    char cVals3[32];

    u32Val2 = 0;
    pVal = (*g_pstIspModDbgParam)->pstIspDbgRegInfo;
    stHALISPHANDLE = (*g_pstIspModDbgParam)->pstDrvIspHnd[uDevId][0].hHalIspHnd;
    CamOsSscanf(pBuf, "%s", cVals);
    u32Val = CamOsStrlen("dump");
    sts32 = CamOsStrncmp(cVals, "dump", u32Val);
    if (sts32 == 0)
    {
        if (pVal->pRegs == (IspHalDbgRegBank_t *)0)
        {
            CamOsSscanf(pBuf, "%s %d", cVals, &u32Val2);
            (*g_pstIspModDbgParam)->pstIspProcfsOps->IspHalDbgRegDump(stHALISPHANDLE, u32Val2);
            return 0;
        }
        szFmt = "buffer is not empty, please run clear first\n";
    }
    else
    {
        u32Val = CamOsStrlen("clear");
        sts32 = CamOsStrncmp(cVals, "clear", u32Val);
        if (sts32 != 0)
        {
            u32Val = CamOsStrlen("mode");
            sts32 = CamOsStrncmp(cVals, "mode", u32Val);
            if (sts32 != 0)
            {
                return 0;
            }
            sts32 = CamOsSscanf(pBuf, "%s %s %s", cVals, cVals2, cVals3);
            if (sts32 != 3)
            {
                return -1;
            }
            u32Val = CamOsStrlen("direct");
            sts32 = CamOsStrncmp(cVals2, "direct", u32Val);
            if (sts32 == 0)
            {
                pVal->eMode = 0;
            }
            else
            {
                u32Val = CamOsStrlen("buffer");
                sts32 = CamOsStrncmp(cVals2, "buffer", u32Val);
                if (sts32 == 0)
                {
                    pVal->eMode = 2;
                }
                else
                {
                    u32Val = CamOsStrlen("file");
                    sts32 = CamOsStrncmp(cVals2, "file", u32Val);
                    if (sts32 != 0)
                    {
                        return -1;
                    }
                    pVal->eMode = 4;
                    sts32 = CamOsSscanf(pBuf, "%s %s %s %s", cVals, cVals2, cVals3, pVal->szPath);
                    if (sts32 != 4)
                    {
                        return -1;
                    }
                }
            }
            u32Val = CamOsStrlen("last");
            sts32 = CamOsStrncmp(cVals3, "last", u32Val);
            if (sts32 == 0)
            {
                pVal->eMode = pVal->eMode + 1;
            }
            else
            {
                u32Val = CamOsStrlen("first");
                sts32 = CamOsStrncmp(cVals3, "first", u32Val);
                if (sts32 != 0)
                {
                    return -1;
                }
            }
            (*g_pstIspModDbgParam)->pstIspProcfsOps->IspHalDbgRegRelease(pVal);
            pVal->u32DumpCnt = 0;
            CamOsPrintf("Set Mode [%s %s] success\n", cVals2, cVals3);
            return 0;
        }
        (*g_pstIspModDbgParam)->pstIspProcfsOps->IspHalDbgRegRelease(pVal);
        szFmt = "clear buffer success\n";
        pVal->u32DumpCnt = 0;
    }
    CamOsPrintf(szFmt);
    return 0;
}

static void _HAL_ISP_DEBUG_RegInfoWrite(char *u8Buf, int nLen, void *v)
{
    MI_S32 stS32;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > -1)
    {
        if (nLen > 0x7e)
        {
            nLen = 0x7f;
        }
        CamOsMemcpy(cVals, u8Buf, nLen);
        cVals[nLen] = 0;
        stS32 = _HAL_ISP_COMMON_RegInfoStore(0, cVals);
        if (stS32 < 0)
        {
            CamOsPrintf("Command Error!\n");
        }
    }
    return;
}

MS_S32 _HAL_ISP_COMMON_RegInfoShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    char *pcVal;
    u32 u32Val;
    IspHalDbgRegInfo_t *pVal;

    pVal = (*g_pstIspModDbgParam)->pstIspDbgRegInfo;
    if (pVal->pRegs == (IspHalDbgRegBank_t *)0)
    {
        pcVal = "buffer is empty\n";
    }
    else
    {
        pcVal = CamOsMemAlloc(0x400);
        if (pcVal != (char *)0)
        {
            for (u32Val = 0; u32Val < pVal->u32BankNum; u32Val++)
            {
                (*g_pstIspModDbgParam)->pstIspProcfsOps->IspHalDbgRegtoStr(pVal->pRegs + u32Val, pcVal);
                CamProcSeqPrintf(m, "%s", pcVal);
            }
            return 0;
        }
        pcVal = "alloc bankStr failed\n";
    }
    CamProcSeqPrintf(m, pcVal);
    return 0;
}

static void _HAL_ISP_DEBUG_RegInfoRead(CamProcSeqFile_t *m, void *v)
{
    _HAL_ISP_COMMON_RegInfoShow(m, 0);
}

void HalIspProcInit(void)
{
    CamProcEntry_t *pVal;

    g_pRootIspHalDir = MI_DEVICE_GetProcHalDir_Tag(0x21);
    if ((g_initHalIspProc == 0) && (g_pRootIspHalDir != (CamProcEntry_t *)0))
    {
        pVal = CamProcCreate("isp_ints", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspIntsRead, (CamProcWriteCb)0, (void *)0);
        if (pVal != (CamProcEntry_t *)0)
        {
            pVal = CamProcCreate("ispmid_info", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspmidInfoRead, (CamProcWriteCb)0, (void *)0);
            if (pVal == (CamProcEntry_t *)0)
            {
                DBG_ERR(1371, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x55b);
            }
            else
            {
                pVal = CamProcCreate("isp_clk", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspClkRead, _HAL_ISP_DEBUG_IspClkWrite, (void *)0);
                if (pVal == (CamProcEntry_t *)0)
                {
                    DBG_ERR(1379, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x563);
                }
                else
                {
                    pVal = CamProcCreate("isp_reset", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspResetRead, _HAL_ISP_DEBUG_IspResetWrite, (void *)0);
                    if (pVal == (CamProcEntry_t *)0)
                    {
                        DBG_ERR(1386, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x56a);
                    }
                    else
                    {
                        pVal = CamProcCreate("isp", g_pRootIspHalDir, (CamProcReadCb)0, _HAL_ISP_DEBUG_IspFileWrite, (void *)0);
                        if (pVal == (CamProcEntry_t *)0)
                        {
                            DBG_ERR(1393, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x571);
                        }
                        else
                        {
                            pVal = CamProcCreate("isproot", g_pRootIspHalDir, _HAL_ISP_DEBUG_IspRootRead, _HAL_ISP_DEBUG_IspRootWrite, (void *)0);
                            if (pVal == (CamProcEntry_t *)0)
                            {
                                DBG_ERR(1400, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x578);
                            }
                            else
                            {
                                pVal = CamProcCreate("mload_info", g_pRootIspHalDir, _HAL_ISP_DEBUG_MloadInfoRead, (CamProcWriteCb)0, (void *)0);
                                if (pVal == (CamProcEntry_t *)0)
                                {
                                    DBG_ERR(1407, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x57f);
                                }
                                else
                                {
                                    pVal = CamProcCreate("mload", g_pRootIspHalDir, (CamProcReadCb)0, _HAL_ISP_DEBUG_MloadFileWrite, (void *)0);
                                    if (pVal == (CamProcEntry_t *)0)
                                    {
                                        DBG_ERR(1414, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x586);
                                    }
                                    else
                                    {
                                        pVal = CamProcCreate("reg_info", g_pRootIspHalDir, _HAL_ISP_DEBUG_RegInfoRead, _HAL_ISP_DEBUG_RegInfoWrite, (void *)0);
                                        if (pVal != (CamProcEntry_t *)0)
                                        {
                                            g_initHalIspProc = 1;
                                            return;
                                        }
                                        DBG_ERR(1421, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x58d);
                                        CamProcRemoveEntry("mload", g_pRootIspHalDir);
                                    }
                                    CamProcRemoveEntry("mload_info", g_pRootIspHalDir);
                                }
                                CamProcRemoveEntry("isproot", g_pRootIspHalDir);
                            }
                            CamProcRemoveEntry("isp", g_pRootIspHalDir);
                        }
                        CamProcRemoveEntry("isp_reset", g_pRootIspHalDir);
                    }
                    CamProcRemoveEntry("isp_clk", g_pRootIspHalDir);
                }
                CamProcRemoveEntry("ispmid_info", g_pRootIspHalDir);
            }
            CamProcRemoveEntry("isp_ints", g_pRootIspHalDir);
            return;
        }
        DBG_ERR(1363, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x553);
    }
    return;
}

void HalIspProcDeInit(void)
{
    if (g_initHalIspProc != 0)
    {
        CamProcRemoveEntry("reg_info", g_pRootIspHalDir);
        CamProcRemoveEntry("mload", g_pRootIspHalDir);
        CamProcRemoveEntry("mload_info", g_pRootIspHalDir);
        CamProcRemoveEntry("isproot", g_pRootIspHalDir);
        CamProcRemoveEntry("isp", g_pRootIspHalDir);
        CamProcRemoveEntry("isp_reset", g_pRootIspHalDir);
        CamProcRemoveEntry("isp_clk", g_pRootIspHalDir);
        CamProcRemoveEntry("ispmid_info", g_pRootIspHalDir);
        CamProcRemoveEntry("isp_ints", g_pRootIspHalDir);
        g_initHalIspProc = 0;
    }
    return;
}

MS_S32 HalIspIntsProcShow(CamProcSeqFile_t *m, MS_U32 uDevId)
{
    MI_ISP_ModDbgParams_t *pstParam = *g_pstIspModDbgParam;
    IspIsrStatis_t *pstInts = pstParam->pstIspInts;
    IspFrameIntervalInfo_t(*paInterval)[1][8][16] = pstParam->pstIspFrameIntervalInfo;
    IspIrqTimeStamp_t(*paIrqTS)[1][8] = pstParam->pstIspIrqTS;
    MI_U32(*paLineCnt)[1][8][16] = pstParam->pu32IspIrqLineCnt;
    MI_U32(*paLineCntStats)[1][8][16][16] = pstParam->pu32IspIrqLineCntStats;
    MI_U16 *pu16FrameModeEn = pstParam->pu16IspFrameModeEn;
    MI_U16 *pu16ChMap = pstParam->pu16IspChMap;
    MI_U32(*paFrameDoneCnt)[1][32] = pstParam->pu32IspFrameDoneIntCnt;
    MI_U32(*paFrameDonePeriod)[1][32] = pstParam->pu32IspFrameDonePeriod;
    CamOsTimespec_t *pstTime;
    MI_U32 i;

    if (uDevId != 0 || !pstInts || !paInterval || !paLineCnt || !paLineCntStats || !pu16FrameModeEn || !pu16ChMap || !paFrameDoneCnt || !paFrameDonePeriod)
    {
        DBG_ERR(456, "devid %d pstIspInts %p, pstIspFrameIntervalInfo %p pu32IspIrqLineCnt %p pu32IspIrqLineCntStats %p pu16IspFrameModeEn %p pu16IspChMap %p pu32IspFrameDoneIntCnt %p pu32IspFrameDonePeriod %p err \n", uDevId, pstInts, paInterval, paLineCnt, paLineCntStats, pu16FrameModeEn, pu16ChMap, paFrameDoneCnt, paFrameDonePeriod);
        return -1;
    }

    CamProcSeqPrintf(m, " === ISP Core %d int info ==================================\n", 0);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "frame_count", pstInts->nFrameCount);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "isp frame done", pstInts->nIspIntCnt[5]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d us\n", "frame interval", (*paInterval)[0][0][12].u32FrameIntervalNanoSec / 1000);
    CamProcSeqPrintf(m, "%s\t\t: %d\n", "P0 VIF FS Rising", pstInts->nIspIntCnt[0]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P0_FIFO_FULL", pstInts->nIspIntCnt[6]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P1_FIFO_FULL", pstInts->nIspIntCnt[7]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P0_VS_ERR", pstInts->nIspIntCnt[14]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "P1_VS_ERR", pstInts->nIspIntCnt[15]);
    pstTime = &(*paIrqTS)[0][0].ts[12];
    CamProcSeqPrintf(m, "%s\t\t\t: %d, %02d.%06u, %u\n", "ISPIF_VSYNC", pstInts->nIspIntCnt[12], (int)(pstTime->nSec % 100), (u32)(pstTime->nNanoSec / 1000), (*paLineCnt)[0][0][12]);
    pstTime = &(*paIrqTS)[0][3].ts[1];
    CamProcSeqPrintf(m, "%s\t\t\t: %d, %02d.%06u, %u\n", "AE_DONE    ", pstInts->nIspInt4Cnt[1], (int)(pstTime->nSec % 100), (u32)(pstTime->nNanoSec / 1000), (*paLineCnt)[0][3][1]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d us\n", "AE_DONE period", (*paInterval)[0][3][1].u32FrameIntervalNanoSec / 1000);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "AWB_DONE", pstInts->nIspInt4Cnt[3]);
    CamProcSeqPrintf(m, "%s\t\t\t\t: %d\n", "AF_DONE", pstInts->nIspInt4Cnt[7]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "AF_DMA_ERR", pstInts->nIspInt4Cnt[9]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "MLOAD_DONE", pstInts->nIspInt4Cnt[0]);
    pstTime = &(*paIrqTS)[0][1].ts[14];
    CamProcSeqPrintf(m, "%s\t\t: %d, %02d.%06u\n", "SW_INT_OUTPUT_DONE    ", pstInts->nIspInt2Cnt[14], (int)(pstTime->nSec % 100), (u32)(pstTime->nNanoSec / 1000));
    CamProcSeqPrintf(m, "%s\t\t: %d us\n", "OUTPUT_DONE period", (*paInterval)[0][1][14].u32FrameIntervalNanoSec / 1000);
    if (*pu16FrameModeEn)
    {
        for (i = 0; i != 32; i++)
        {
            if ((*pu16ChMap >> i) & 1)
            {
                CamProcSeqPrintf(m, "\t%s%d\t\t\t: %d (%d us)\n", "CH", i, (*paFrameDoneCnt)[0][i], (*paFrameDonePeriod)[0][i]);
            }
        }
    }
    pstTime = &(*paIrqTS)[0][0].ts[10];
    CamProcSeqPrintf(m, "%s\t\t\t: %d, %02d.%06u\n", "ISP_IDLE", pstInts->nIspIntCnt[10], (int)(pstTime->nSec % 100), (u32)(pstTime->nNanoSec / 1000));
    CamProcSeqPrintf(m, "%s\t\t\t: %d us\n", "ISP BUSY period", (*paInterval)[0][0][10].u32FrameIntervalNanoSec / 1000);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "RDMA0_DONE", pstInts->nIspInt3Cnt[3]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA0_DONE", pstInts->nIspInt5Cnt[0]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA1_DONE", pstInts->nIspInt5Cnt[3]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "WDMA420_DONE", pstInts->nIspInt7Cnt[14]);
    CamProcSeqPrintf(m, "%s\t\t: %d\n", "3DNR0_WDMA_REF_DONE", pstInts->nIspInt3Cnt[1]);
    CamProcSeqPrintf(m, "%s\t\t: %d\n", "3DNR0_WDMA_HIST_DONE", pstInts->nIspInt3Cnt[2]);
    pstTime = &(*paIrqTS)[0][2].ts[0];
    CamProcSeqPrintf(m, "%s\t\t: %d, %02d.%06u\n", "3DNR0_FRAME_DONE", pstInts->nIspInt3Cnt[0], (int)(pstTime->nSec % 100), (u32)(pstTime->nNanoSec / 1000));
    CamProcSeqPrintf(m, "%s\t\t: %d us\n", "3DNR0_FRAME_DONE period", (*paInterval)[0][2][0].u32FrameIntervalNanoSec / 1000);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "ROT_FRAME_DONE", pstInts->nIspInt2Cnt[10]);
    CamProcSeqPrintf(m, "%s\t\t: %d us\n", "ROT_FRAME_DONE period", (*paInterval)[0][1][10].u32FrameIntervalNanoSec / 1000);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "ROT_ERR_TRIG", pstInts->nIspInt2Cnt[11]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "TNR_DONE", pstInts->nIspInt3Cnt[9]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "LDC_DONE", pstInts->nIspInt3Cnt[15]);
    CamProcSeqPrintf(m, "%s\t\t\t: %d\n", "RDMA0_MISC", pstInts->nIspInt3Cnt[12]);
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%s", "ISPIF_VSYNC :");
    for (i = 0; i != 16; i++)
    {
        CamProcSeqPrintf(m, "%d, ", (*paLineCntStats)[0][0][12][i]);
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

static const char *_HAL_ISP_COMMON_SkipFuncName(MI_U32 u32Flag)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astIspSkipFuncName); i++)
    {
        if (g_astIspSkipFuncName[i].u32Flag == u32Flag)
            return g_astIspSkipFuncName[i].szName;
    }
    return "Unknown";
}

static MI_BOOL _HAL_ISP_COMMON_IsCmd(char *szCmd, char *szName)
{
    return CamOsStrncmp(szCmd, szName, CamOsStrlen(szName)) == 0;
}

static MS_S32 _HAL_ISP_COMMON_MloadRead(CommonIspDev_t *pstIspDev, char *szCmd, char *buf)
{
    CommonIspChData_t *pstChData;
    MI_U16 *pu16Table;
    MI_S32 s32Bytes = 0, s32Count = 0, s32TableId = 0, s32Ch = 0;
    MI_S32 i;

    CamOsSscanf(buf, "%s %d %d %d %d", szCmd, &s32Bytes, &s32Count, &s32TableId, &s32Ch);
    CamOsPrintf("[isp_mload_read] fmt=%dBytes, size=%d, id=%d, ch=%d\n", s32Bytes, s32Count, s32TableId, s32Ch);
    pstChData = pstIspDev->_pIspChDatas[s32Ch];
    if (!pstChData || !pstChData->_hIspMloadHnd)
    {
        CamOsPrintf("ChData or Mload handle is NULL!\n");
        return 0;
    }
    pu16Table = (MI_U16 *)(*g_pstIspModDbgParam)->pstIspProcfsOps->IspMLoadTableGet(pstChData->_hIspMloadHnd, s32TableId);
    if (!pu16Table)
    {
        CamOsPrintf("Mload bffer is NULL!\n");
        return 0;
    }
    for (i = 0; i < s32Count; i++)
    {
        switch (s32Bytes)
        {
            case 2:
                CamOsPrintf("%d:0x%.4X\n", i, pu16Table[0]);
                pu16Table++;
                break;
            case 4:
                CamOsPrintf("%d:0x%.4X,0x%.4X\n", i, pu16Table[0], pu16Table[1]);
                pu16Table += 2;
                break;
            case 8:
                CamOsPrintf("%d:0x%.4X,0x%.4X,0x%.4X\n", i, pu16Table[0], pu16Table[1], pu16Table[2]);
                pu16Table += 4;
                break;
            default:
                break;
        }
    }
    return 0;
}

MS_S32 _HAL_ISP_COMMON_IspFileWriteStore(MS_U32 uDevId, char *buf)
{
    MI_ISP_ModDbgParams_t *pstParam = *g_pstIspModDbgParam;
    CommonIspDev_t *pstIspDev = pstParam->pstCommonIspDev;
    MI_U32 *pu32LogFlag = pstParam->pu32IspHalLogFlag;
    MI_U32 *pu32SkipFlag = pstParam->pnIspDbgSkipFuncFlag;
    MI_U32 au32Val[4] = {0};
    char szCmd[32];

    if (!pu32LogFlag || !pu32SkipFlag || !pstIspDev || !pstParam->pstIspProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider || !pstParam->pstIspProcfsOps->IspMLoadTableGet)
    {
        DBG_ERR(784, "pu32IspHalLogFlag %p  pnIspDbgSkipFuncFlag %p pstCommonIspDev %p LIBCAMERA_IspMidSetHdrRingDivider %p IspMLoadTableGet %p err \n", pu32LogFlag, pu32SkipFlag, pstIspDev, pstParam->pstIspProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider, pstParam->pstIspProcfsOps->IspMLoadTableGet);
        return -1;
    }
    pstIspDev += uDevId;
    CamOsSscanf(buf, "%s", szCmd);
    if (_HAL_ISP_COMMON_IsCmd(szCmd, "log_hal_en"))
    {
        CamOsSscanf(buf, "%s %d", szCmd, &au32Val[0]);
        CamOsPrintf("[log_hal_en] 0x%x\n", au32Val[0]);
        *pu32LogFlag = au32Val[0];
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "log_en"))
    {
        CamOsSscanf(buf, "%s %d %d", szCmd, &au32Val[0], &au32Val[1]);
        CamOsPrintf("[log_en] id:%d en:%d\n", au32Val[0], au32Val[1]);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->IspLogSetEn(au32Val[0], au32Val[1]);
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "isp_irq_mask"))
    {
        HAL_ISP_HANDLE hHalIsp;

        CamOsPrintf("[isp_irq_mask]\n");
        hHalIsp = (*g_pstIspModDbgParam)->pstDrvIspHnd[uDevId][0].hHalIspHnd;
        if (hHalIsp)
            (*g_pstIspModDbgParam)->pstIspProcfsOps->HalIspMaskIntAll(hHalIsp);
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "ctlflag"))
    {
        CamOsSscanf(buf, "%s %d %d %d %d", szCmd, &au32Val[0], &au32Val[1], &au32Val[2], &au32Val[3]);
        (*g_pstIspModDbgParam)->pstIspProcfsOps->CameraDebugSetControlFlag(au32Val[3], au32Val[0], au32Val[1], (u8)au32Val[2]);
        CamOsPrintf("[ctlflag] DevId:%d Ch:%d Flag:0x%X En:%d\n", au32Val[3], au32Val[0], au32Val[1], au32Val[2]);
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "hdr_ring_cfg"))
    {
        CamOsSscanf(buf, "%s %d %d", szCmd, &au32Val[0], &au32Val[1]);
        if ((MI_S32)au32Val[1] <= 16 && au32Val[1])
            (*g_pstIspModDbgParam)->pstIspProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider(au32Val[0], au32Val[1]);
        CamOsPrintf("[hdr_ring_cfg] %d\n", au32Val[1]);
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "skip_func"))
    {
        CamOsSscanf(buf, "%s %d", szCmd, &au32Val[0]);
        CamOsPrintf("[skip_func] 0x%x\n", au32Val[0]);
        CamOsPrintf("Cmd[%s]\n", _HAL_ISP_COMMON_SkipFuncName(au32Val[0]));
        *pu32SkipFlag = au32Val[0] ? *pu32SkipFlag | au32Val[0] : 0;
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "ae_gain"))
    {
        CommonIspChData_t *pstChData;

        CamOsSscanf(buf, "%s %d %d %d %d", szCmd, &au32Val[0], &au32Val[1], &au32Val[2], &au32Val[3]);
        pstChData = pstIspDev->_pIspChDatas[au32Val[0]];
        pstChData->tAe.tAeOutput.SensorGain = au32Val[1] ? au32Val[1] : 0x400;
        pstChData->tAe.tAeOutput.IspGain = au32Val[2] ? au32Val[2] : 0x400;
        pstChData->tAe.tAeOutput.i4BVx16384 = au32Val[3] ? (MI_S32)au32Val[3] : -5 * 16384;
        CamOsPrintf("\n------> SensorGain=%d, IspGain=%d, i4BVx16384=%d.-", pstChData->tAe.tAeOutput.SensorGain, pstChData->tAe.tAeOutput.IspGain, pstChData->tAe.tAeOutput.i4BVx16384);
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "awb_gain"))
    {
        CommonIspChData_t *pstChData;

        CamOsSscanf(buf, "%s %d %d %d", szCmd, &au32Val[0], &au32Val[1], &au32Val[2]);
        pstChData = pstIspDev->_pIspChDatas[au32Val[0]];
        pstChData->tAwb.tAwbOutput.tGain.nRgain = au32Val[1] ? au32Val[1] : 0x400;
        pstChData->tAwb.tAwbOutput.tGain.nBgain = au32Val[2] ? au32Val[2] : 0x400;
        CamOsPrintf("\n------> AWB Gain R=%d, B=%d.-", pstChData->tAwb.tAwbOutput.tGain.nRgain, pstChData->tAwb.tAwbOutput.tGain.nBgain);
    }
    else if (_HAL_ISP_COMMON_IsCmd(szCmd, "isp_mload_read"))
    {
        return _HAL_ISP_COMMON_MloadRead(pstIspDev, szCmd, buf);
    }
    else
    {
        CamOsPrintf("Unknown:%s\n", szCmd);
    }
    return 0;
}
