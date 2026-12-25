#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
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
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define ISP_DEV_ID       0
#define ISP_CHN_NUM      ARRAY_SIZE(((CommonIspDev_t *)0)->_pIspChDatas)
#define ISP_LINE_LEN     128
#define ISP_BANK_LEN     1024
#define ISP_MAX_ARGS     5
#define ISP_RESET_MASK   0x7FFF
#define ISP_RING_DIV_MAX 16
#define ISP_UNITY_GAIN   0x400
#define ISP_DEFAULT_BV   (-5 * 16384)
#define ISP_BUILD_TIME   "2025-04-01_17-24-47"

#define ISP_BORDER                                                                                                                         \
    " ==================================================================================================================================" \
    "========\n"
#define ISP_RULE                                                                                                                           \
    " ----------------------------------------------------------------------------------------------------------------------------------" \
    "--------\n"

extern MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

static CamOsMutex_t g_stRegInfoLock;

static MI_ISP_ProcfsOps_t *_HAL_ISP_DEBUG_GetOps(void)
{
    return (*g_pstIspModDbgParam)->pstIspProcfsOps;
}

static CommonIspChData_t *_HAL_ISP_DEBUG_GetChn(MI_U32 u32Chn)
{
    CommonIspChData_t *pstChn = NULL;

    if (u32Chn < ISP_CHN_NUM)
    {
        pstChn = (*g_pstIspModDbgParam)->pstCommonIspDev[ISP_DEV_ID]._pIspChDatas[u32Chn];
    }
    return pstChn && pstChn->_bIspChnEn ? pstChn : NULL;
}

static void _HAL_ISP_DEBUG_IntsShow(CamProcSeqFile_t *m, void *pPrivData)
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
}

static void _HAL_ISP_DEBUG_ShowChnCfg(CamProcSeqFile_t *m, MI_U32 u32Chn, CommonIspChData_t *pstChn)
{
    CamProcSeqPrintf(m,
                     "  %2d %4d %4d   %d   %d    %d   %d  %2d     %d     %d 0x%03x 0x%04x     %d     %d      %d      %d     0x%02x  0x%02x %8lld "
                     "     %d\n",
                     u32Chn, pstChn->_stIspCfgAttr.tCrop.w, pstChn->_stIspCfgAttr.tCrop.h, pstChn->_eIspRunMode, pstChn->stHdrCfg.eHDRMode,
                     pstChn->_uIsp3dnrLevel, pstChn->_eIspRotationType, pstChn->_stIspCfgAttr.eIspDataPrecision,
                     pstChn->_stIspCfgAttr.eSnrBayerID, pstChn->_stIspCfgAttr.eSnrRgbIrId, pstChn->_uIspSensorBindId & 0xFFF,
                     pstChn->_uIspWdmaBindId & 0xFFFF, pstChn->_stIspSnrInfo.nAEShutterDelay, pstChn->_stIspSnrInfo.nAEGainDelay,
                     pstChn->stIsp3aFrameCntInfo._u32FrmCntDiffSnrShutter, pstChn->stIsp3aFrameCntInfo._u32FrmCntDiffSnrGain,
                     pstChn->_uIspCtrlFlag, pstChn->_uIspCus3aFlag, pstChn->_u64IspFrameCount,
                     _HAL_ISP_DEBUG_GetOps()->BufPoolGetMaxUsed(pstChn->hIspStatsBufPoolHnd));
}

static void _HAL_ISP_DEBUG_ShowChnStat(CamProcSeqFile_t *m, MI_U32 u32Chn, CommonIspChData_t *pstChn)
{
    MI_U32 u32Last = pstChn->tDbgInfo.nLastFrameIndex % ARRAY_SIZE(pstChn->tDbgInfo.Shutter);

    CamProcSeqPrintf(m, "  %2u  %10u  %7u(%4u)  %8u(%4u)  %5u  %5u  %6u  %7u  %7u  %8u  %4u  %5u  %5u  %4u\n", u32Chn,
                     (MI_U32)pstChn->_uIspLastSensorFID % 10000, pstChn->u32ApplyIQFsCnt, pstChn->u32ApplyIQFsLostCnt,
                     pstChn->u32ApplyDGainCnt, pstChn->u32ApplyDGainLostCnt, pstChn->u32MloadLostCnt, pstChn->u32DoAeCount,
                     pstChn->u32DoAwbCount, pstChn->tDbgInfo.Shutter[u32Last], pstChn->tDbgInfo.SensorGain[u32Last],
                     pstChn->tDbgInfo.ColorTmp[u32Last], pstChn->tDbgInfo.nAwbR, pstChn->tDbgInfo.nAwbGR, pstChn->tDbgInfo.nAwbGB,
                     pstChn->tDbgInfo.nAwbB);
}

static void _HAL_ISP_DEBUG_InfoShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_ISP_ModDbgParams_t *pstParam = *g_pstIspModDbgParam;
    CommonIspChData_t *pstChn;
    MI_U32 i;

    CamProcSeqPrintf(m, "Build Info\t: [%s]\n", ISP_BUILD_TIME);
    CamProcSeqPrintf(m, "ChipRev: %d, Bus: %d, ResId: %d\n", pstParam->pstChipInfo->u32ChipRevision, pstParam->pstChipInfo->tDramInfo.nBusWidth,
                     pstParam->pstChipInfo->u16ResolutionId);
    CamProcSeqPrintf(m, "Dev ID = %d\n", ISP_DEV_ID);
    CamProcSeqPrintf(m, ISP_BORDER);
    CamProcSeqPrintf(m, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID WdmaID ShDly GnDly ShDiff GnDiff CtrlFlag  Cus3A  nFrmCnt MaxUse\n");
    CamProcSeqPrintf(m, ISP_RULE);
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstChn = _HAL_ISP_DEBUG_GetChn(i);
        if (pstChn)
        {
            _HAL_ISP_DEBUG_ShowChnCfg(m, i, pstChn);
        }
    }
    CamProcSeqPrintf(m, ISP_BORDER);
    CamProcSeqPrintf(m, ISP_BORDER);
    CamProcSeqPrintf(m, "  Ch  VifDoneCnt  IQFsCnt(Lost)  DGainCnt(Lost)  MLost  AeCnt  AwbCnt  Shutter  SnrGain  ColorTmp  AwbR  AwbGR  AwbRB  AwbB\n");
    CamProcSeqPrintf(m, ISP_RULE);
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstChn = _HAL_ISP_DEBUG_GetChn(i);
        if (pstChn)
        {
            _HAL_ISP_DEBUG_ShowChnStat(m, i, pstChn);
        }
    }
    CamProcSeqPrintf(m, ISP_BORDER);
    CamProcSeqPrintf(m, "HdrRing   : %d\n", pstParam->pstIspProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider(ISP_DEV_ID));
    CamProcSeqPrintf(m, "MaxCmdQWr : %d\n", pstParam->pstCommonIspDev[ISP_DEV_ID].u32IspDbgCmdqBufRegWriteMaxNum);
}

static void _HAL_ISP_DEBUG_ClkShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "%u\n", _HAL_ISP_DEBUG_GetOps()->DRV_ISP_CLK_GetClkRate(ISP_DEV_ID));
}

static void _HAL_ISP_DEBUG_ClkWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_ISP_ProcfsOps_t *pstOps = _HAL_ISP_DEBUG_GetOps();
    MI_U32 u32Rate;
    MI_U32 u32Now;

    if (!MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Rate))
    {
        return;
    }
    pstOps->DRV_ISP_CLK_SetClkRate(ISP_DEV_ID, u32Rate);
    u32Now = pstOps->DRV_ISP_CLK_GetClkRate(ISP_DEV_ID);
    if (u32Now != u32Rate)
    {
        DBG_ERR(749, "Set ISP clock:%u FAIL, it runs at %u\n", u32Rate, u32Now);
        return;
    }
    CamOsPrintf("Set ISP clock:%u SUCCESS!\n", u32Rate);
}

static void _HAL_ISP_DEBUG_ResetShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "1: ISP All reset\n2: ISP channel 1 reset\n4: ISP 3DNR reset\n8: ISP ROT reset\n");
}

static void _HAL_ISP_DEBUG_ResetWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_U32 u32Flag;

    if (MI_DEBUG_ReadNum(pBuf, nLen, ISP_RESET_MASK, &u32Flag))
    {
        _HAL_ISP_DEBUG_GetOps()->DRV_ISP_PROXY_IpReset(ISP_DEV_ID, u32Flag);
    }
}

static void _HAL_ISP_DEBUG_RootShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "%s\n", (*g_pstIspModDbgParam)->pIspRoot);
}

static void _HAL_ISP_DEBUG_RootWrite(char *pBuf, int nLen, void *pPrivData)
{
    char *pIspRoot = (*g_pstIspModDbgParam)->pIspRoot;
    char szPath[ISP_LINE_LEN];

    MI_DEBUG_CopyLine(szPath, sizeof(szPath), pBuf, nLen);
    if (szPath[0] == '\0')
    {
        CamOsPrintf("need a path\n");
        return;
    }
    CamOsStrncpy(pIspRoot, szPath, sizeof(szPath));
    CamOsPrintf("Set isp root: %s\n", pIspRoot);
}

static void _HAL_ISP_DEBUG_MloadInfoShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MloadHandle_t *pstMload;
    MI_U32 i;

    for (i = 0; i < MLOAD_MAX_HANDLE; i++)
    {
        pstMload = (*(*g_pstIspModDbgParam)->ptBakMloadHandle)[i];
        if (!pstMload)
        {
            continue;
        }
        CamProcSeqPrintf(m, "\n[Mload] Index = %d, handle = %p", i, pstMload);
        CamProcSeqPrintf(m, "\nWorking = %d", pstMload->iMloadWorkingQueueIndex);
        CamProcSeqPrintf(m, "\nAvailable = %d", pstMload->iMloadAvailableCounter);
        CamProcSeqPrintf(m, "\nAllocated = %d", pstMload->iMloadAllocatedCounter);
        CamProcSeqPrintf(m, "\niDbgMaxAllocated = %d", pstMload->iDbgMaxAllocated);
        CamProcSeqPrintf(m, "\niDbgErrorFlag = 0x%x\n", pstMload->iDbgErrorFlag);
    }
}

static MI_U32 _HAL_ISP_DEBUG_MloadEntryNum(MI_U32 u32Bytes, MI_U32 u32Id)
{
    static const MI_U32 au32Size[E_I6DC_MAX_MLOAD_ID_NUM] = {
        [E_I6DC_MLOAD_ID_ALSC_H]   = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_alsc_h),
        [E_I6DC_MLOAD_ID_ALSC_V]   = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_alsc_v),
        [E_I6DC_MLOAD_ID_ALSC_P0]  = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_alsc_p0),
        [E_I6DC_MLOAD_ID_YUV_GM]   = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_yuv_gm),
        [E_I6DC_MLOAD_ID_ROI_GM]   = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_roi_gm),
        [E_I6DC_MLOAD_ID_WDR_LOC]  = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_wdr_loc),
        [E_I6DC_MLOAD_ID_WDR_TBL0] = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_wdr_tbl0),
        [E_I6DC_MLOAD_ID_WDR_TBL1] = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_wdr_tbl1),
        [E_I6DC_MLOAD_ID_WDR_TBL2] = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_wdr_tbl2),
        [E_I6DC_MLOAD_ID_GM12TO10] = sizeof(((I6DCMLoadLayout_t *)0)->i6dc_gm12to10),
    };

    if ((u32Bytes != 2 && u32Bytes != 4 && u32Bytes != 8) || u32Id >= E_I6DC_MAX_MLOAD_ID_NUM)
    {
        return 0;
    }
    return au32Size[u32Id] / u32Bytes;
}

static MI_BOOL _HAL_ISP_DEBUG_CheckMload(MI_U32 u32Bytes, MI_U32 u32Num, MI_U32 u32Id)
{
    MI_U32 u32Max = _HAL_ISP_DEBUG_MloadEntryNum(u32Bytes, u32Id);

    if (u32Max == 0)
    {
        CamOsPrintf("table %u has no entries of %u bytes\n", u32Id, u32Bytes);
        return FALSE;
    }
    if (u32Num > u32Max)
    {
        CamOsPrintf("table %u has only %u entries of %u bytes\n", u32Id, u32Max, u32Bytes);
        return FALSE;
    }
    return TRUE;
}

static void _HAL_ISP_DEBUG_MloadWrite(char *pBuf, int nLen, void *pPrivData)
{
    static const MI_U32 au32Max[] = {8, U16_MAX, E_I6DC_MAX_MLOAD_ID_NUM - 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    char *apcArg[ARRAY_SIZE(au32Max) + 1];
    char szLine[ISP_LINE_LEN];
    ISP_MLOAD_OUTPUT stOutput;
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg) || strcmp(apcArg[0], "isp_read"))
    {
        CamOsPrintf("echo isp_read [bytes per entry] [entries] [table]\n");
        return;
    }
    if (!(*g_pstIspModDbgParam)->pstDrvIspHnd[ISP_DEV_ID][0].hHalIspHnd)
    {
        CamOsPrintf("the ISP is not open\n");
        return;
    }
    if (!MI_DEBUG_ParseNums((MI_U8 **)&apcArg[1], ARRAY_SIZE(au32Max), au32Max, au32Val)
        || !_HAL_ISP_DEBUG_CheckMload(au32Val[0], au32Val[1], au32Val[2]))
    {
        return;
    }
    CamOsPrintf("[isp_read] DevId:%d isp_read fmt=%dBytes, size=%d, id=%d\n", ISP_DEV_ID, au32Val[0], au32Val[1], au32Val[2]);
    for (i = 0; i < au32Val[1]; i++)
    {
        if (_HAL_ISP_DEBUG_GetOps()->DrvIspMloadRead(ISP_DEV_ID, au32Val[0], au32Val[2], i, &stOutput))
        {
            CamOsPrintf("\nDrvIsp_MLoadRead FAIL\n");
            return;
        }
        CamOsPrintf("%.3d:0x%.4X,0x%.4X,0x%.4X\n", i, (MI_U16)stOutput.mload_rdata[0], (MI_U16)stOutput.mload_rdata[1],
                    (MI_U16)stOutput.mload_rdata[2]);
    }
}

static void _HAL_ISP_DEBUG_RegInfoShow(CamProcSeqFile_t *m, void *pPrivData)
{
    IspHalDbgRegInfo_t *pstRegInfo = (*g_pstIspModDbgParam)->pstIspDbgRegInfo;
    char *szBank                   = CamOsMemAlloc(ISP_BANK_LEN);
    MI_U32 i;

    if (!szBank)
    {
        CamProcSeqPrintf(m, "alloc bankStr failed\n");
        return;
    }
    CamOsMutexLock(&g_stRegInfoLock);
    if (!pstRegInfo->pRegs)
    {
        CamProcSeqPrintf(m, "buffer is empty\n");
    }
    for (i = 0; pstRegInfo->pRegs && i < pstRegInfo->u32BankNum; i++)
    {
        _HAL_ISP_DEBUG_GetOps()->IspHalDbgRegtoStr(&pstRegInfo->pRegs[i], szBank);
        CamProcSeqPrintf(m, "%s", szBank);
    }
    CamOsMutexUnlock(&g_stRegInfoLock);
    CamOsMemRelease(szBank);
}

static void _HAL_ISP_DEBUG_RegClear(void)
{
    IspHalDbgRegInfo_t *pstRegInfo = (*g_pstIspModDbgParam)->pstIspDbgRegInfo;

    _HAL_ISP_DEBUG_GetOps()->IspHalDbgRegRelease(pstRegInfo);
    pstRegInfo->u32DumpCnt = 0;
}

static MI_BOOL _HAL_ISP_DEBUG_RegDump(char **apcArg, MI_U32 u32Argc)
{
    MI_ISP_ModDbgParams_t *pstParam = *g_pstIspModDbgParam;
    HAL_ISP_HANDLE hHalIsp          = pstParam->pstDrvIspHnd[ISP_DEV_ID][0].hHalIspHnd;
    MI_U32 u32MainOnly              = 0;

    if (u32Argc > 1 && !MI_DEBUG_ParseNum(apcArg[1], 1, &u32MainOnly))
    {
        return FALSE;
    }
    if (!hHalIsp)
    {
        CamOsPrintf("the ISP is not open\n");
        return TRUE;
    }
    if (pstParam->pstIspDbgRegInfo->pRegs)
    {
        CamOsPrintf("buffer is not empty, please run clear first\n");
        return TRUE;
    }
    pstParam->pstIspProcfsOps->IspHalDbgRegDump(hHalIsp, u32MainOnly);
    return TRUE;
}

static MI_BOOL _HAL_ISP_DEBUG_RegMode(char **apcArg, MI_U32 u32Argc)
{
    static const struct
    {
        const char *szName;
        IspDbgRegMode_e eMode;
        MI_U32 u32Argc;
    } astMode[] = {
        {"direct", E_ISP_DBG_REG_LOG_ONCE, 3},
        {"buffer", E_ISP_DBG_REG_LOG_MAIN_ONCE, 3},
        {"file", E_ISP_DBG_REG_FILE_ONCE, 4},
    };
    IspHalDbgRegInfo_t *pstRegInfo = (*g_pstIspModDbgParam)->pstIspDbgRegInfo;
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(astMode); i++)
    {
        if (u32Argc != astMode[i].u32Argc || strcmp(apcArg[1], astMode[i].szName))
        {
            continue;
        }
        if (strcmp(apcArg[2], "last") && strcmp(apcArg[2], "first"))
        {
            return FALSE;
        }
        if (u32Argc == 4 && CamOsStrlen(apcArg[3]) >= sizeof(pstRegInfo->szPath))
        {
            CamOsPrintf("the path is too long\n");
            return FALSE;
        }
        if (u32Argc == 4)
        {
            CamOsStrncpy(pstRegInfo->szPath, apcArg[3], sizeof(pstRegInfo->szPath));
        }
        pstRegInfo->eMode = astMode[i].eMode + (strcmp(apcArg[2], "last") == 0);
        _HAL_ISP_DEBUG_RegClear();
        CamOsPrintf("Set Mode [%s %s] success\n", apcArg[1], apcArg[2]);
        return TRUE;
    }
    return FALSE;
}

static void _HAL_ISP_DEBUG_RegInfoWrite(char *pBuf, int nLen, void *pPrivData)
{
    char szLine[ISP_LINE_LEN];
    char *apcArg[ISP_MAX_ARGS];
    MI_BOOL bOk = FALSE;
    MI_U32 u32Argc;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32Argc = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    CamOsMutexLock(&g_stRegInfoLock);
    if (u32Argc > 0 && strcmp(apcArg[0], "dump") == 0)
    {
        bOk = _HAL_ISP_DEBUG_RegDump(apcArg, u32Argc);
    }
    else if (u32Argc > 0 && strcmp(apcArg[0], "clear") == 0)
    {
        _HAL_ISP_DEBUG_RegClear();
        CamOsPrintf("clear buffer success\n");
        bOk = TRUE;
    }
    else if (u32Argc > 0 && strcmp(apcArg[0], "mode") == 0)
    {
        bOk = _HAL_ISP_DEBUG_RegMode(apcArg, u32Argc);
    }
    CamOsMutexUnlock(&g_stRegInfoLock);
    if (!bOk)
    {
        CamOsPrintf("echo dump [0/1] | clear | mode direct [first/last] | mode buffer [first/last] | mode file [first/last] [directory]\n");
    }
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

static const char *_HAL_ISP_DEBUG_SkipFuncName(MI_U32 u32Flag)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astIspSkipFuncName); i++)
    {
        if (g_astIspSkipFuncName[i].u32Flag == u32Flag)
        {
            return g_astIspSkipFuncName[i].szName;
        }
    }
    return "Unknown";
}

static void _HAL_ISP_DEBUG_LogHalEn(MI_U32 *pu32Val, char **apcArg)
{
    CamOsPrintf("[log_hal_en] 0x%x\n", pu32Val[0]);
    *(*g_pstIspModDbgParam)->pu32IspHalLogFlag = pu32Val[0];
}

static void _HAL_ISP_DEBUG_LogEn(MI_U32 *pu32Val, char **apcArg)
{
    CamOsPrintf("[log_en] id:%d en:%d\n", pu32Val[0], pu32Val[1]);
    _HAL_ISP_DEBUG_GetOps()->IspLogSetEn(pu32Val[0], pu32Val[1]);
}

static void _HAL_ISP_DEBUG_IrqMask(MI_U32 *pu32Val, char **apcArg)
{
    HAL_ISP_HANDLE hHalIsp = (*g_pstIspModDbgParam)->pstDrvIspHnd[ISP_DEV_ID][0].hHalIspHnd;

    CamOsPrintf("[isp_irq_mask]\n");
    if (hHalIsp)
    {
        _HAL_ISP_DEBUG_GetOps()->HalIspMaskIntAll(hHalIsp);
    }
}

static void _HAL_ISP_DEBUG_CtlFlag(MI_U32 *pu32Val, char **apcArg)
{
    _HAL_ISP_DEBUG_GetOps()->CameraDebugSetControlFlag(ISP_DEV_ID, pu32Val[0], pu32Val[1], pu32Val[2]);
    CamOsPrintf("[ctlflag] DevId:%d Ch:%d Flag:0x%X En:%d\n", ISP_DEV_ID, pu32Val[0], pu32Val[1], pu32Val[2]);
}

static void _HAL_ISP_DEBUG_HdrRing(MI_U32 *pu32Val, char **apcArg)
{
    _HAL_ISP_DEBUG_GetOps()->LIBCAMERA_IspMidSetHdrRingDivider(pu32Val[0], pu32Val[1]);
    CamOsPrintf("[hdr_ring_cfg] %d\n", pu32Val[1]);
}

static void _HAL_ISP_DEBUG_SkipFunc(MI_U32 *pu32Val, char **apcArg)
{
    MI_U32 *pu32Skip = (*g_pstIspModDbgParam)->pnIspDbgSkipFuncFlag;

    CamOsPrintf("[skip_func] 0x%x\n", pu32Val[0]);
    CamOsPrintf("Cmd[%s]\n", _HAL_ISP_DEBUG_SkipFuncName(pu32Val[0]));
    *pu32Skip = pu32Val[0] ? *pu32Skip | pu32Val[0] : 0;
}

static void _HAL_ISP_DEBUG_AeGain(MI_U32 *pu32Val, char **apcArg)
{
    CommonIspChData_t *pstChn = _HAL_ISP_DEBUG_GetChn(pu32Val[0]);
    MI_S32 s32Bv;

    if (!pstChn || !MI_DEBUG_ParseInt(apcArg[3], S32_MIN, S32_MAX, &s32Bv))
    {
        CamOsPrintf("no such channel, or a wrong brightness value\n");
        return;
    }
    pstChn->tAe.tAeOutput.SensorGain = pu32Val[1] ? pu32Val[1] : ISP_UNITY_GAIN;
    pstChn->tAe.tAeOutput.IspGain    = pu32Val[2] ? pu32Val[2] : ISP_UNITY_GAIN;
    pstChn->tAe.tAeOutput.i4BVx16384 = s32Bv ? s32Bv : ISP_DEFAULT_BV;
    CamOsPrintf("SensorGain=%d, IspGain=%d, i4BVx16384=%d\n", pstChn->tAe.tAeOutput.SensorGain, pstChn->tAe.tAeOutput.IspGain,
                pstChn->tAe.tAeOutput.i4BVx16384);
}

static void _HAL_ISP_DEBUG_AwbGain(MI_U32 *pu32Val, char **apcArg)
{
    CommonIspChData_t *pstChn = _HAL_ISP_DEBUG_GetChn(pu32Val[0]);

    if (!pstChn)
    {
        CamOsPrintf("no such channel\n");
        return;
    }
    pstChn->tAwb.tAwbOutput.tGain.nRgain = pu32Val[1] ? pu32Val[1] : ISP_UNITY_GAIN;
    pstChn->tAwb.tAwbOutput.tGain.nBgain = pu32Val[2] ? pu32Val[2] : ISP_UNITY_GAIN;
    CamOsPrintf("AWB Gain R=%d, B=%d\n", pstChn->tAwb.tAwbOutput.tGain.nRgain, pstChn->tAwb.tAwbOutput.tGain.nBgain);
}

static void _HAL_ISP_DEBUG_MloadTable(MI_U32 *pu32Val, char **apcArg)
{
    CommonIspChData_t *pstChn = _HAL_ISP_DEBUG_GetChn(pu32Val[3]);
    const MI_U16 *pu16Table;
    MI_U32 u32Step = pu32Val[0] / sizeof(*pu16Table);
    MI_U32 i;

    if (!_HAL_ISP_DEBUG_CheckMload(pu32Val[0], pu32Val[1], pu32Val[2]))
    {
        return;
    }
    CamOsPrintf("[isp_mload_read] fmt=%dBytes, size=%d, id=%d, ch=%d\n", pu32Val[0], pu32Val[1], pu32Val[2], pu32Val[3]);
    pu16Table = pstChn && pstChn->_hIspMloadHnd ? _HAL_ISP_DEBUG_GetOps()->IspMLoadTableGet(pstChn->_hIspMloadHnd, pu32Val[2]) : NULL;
    if (!pu16Table)
    {
        CamOsPrintf("the channel or its table does not exist\n");
        return;
    }
    for (i = 0; i < pu32Val[1]; i++, pu16Table += u32Step)
    {
        if (u32Step == 1)
        {
            CamOsPrintf("%d:0x%.4X\n", i, pu16Table[0]);
        }
        else if (u32Step == 2)
        {
            CamOsPrintf("%d:0x%.4X,0x%.4X\n", i, pu16Table[0], pu16Table[1]);
        }
        else
        {
            CamOsPrintf("%d:0x%.4X,0x%.4X,0x%.4X\n", i, pu16Table[0], pu16Table[1], pu16Table[2]);
        }
    }
}

typedef struct
{
    const char *szName;
    const char *szUsage;
    void (*pfnRun)(MI_U32 *pu32Val, char **apcArg);
    MI_U32 u32Args;
    MI_U32 u32Nums;
    MI_U32 au32Max[ISP_MAX_ARGS - 1];
} HAL_ISP_DebugCmd_t;

static const HAL_ISP_DebugCmd_t g_astIspCmd[] = {
    {"log_hal_en", "[flags]", _HAL_ISP_DEBUG_LogHalEn, 1, 1, {U32_MAX}},
    {"log_en", "[flags] [0/1]", _HAL_ISP_DEBUG_LogEn, 2, 2, {U32_MAX, 1}},
    {"isp_irq_mask", "", _HAL_ISP_DEBUG_IrqMask, 0, 0, {0}},
    {"ctlflag", "[chn] [bit] [0/1]", _HAL_ISP_DEBUG_CtlFlag, 3, 3, {ISP_CHN_NUM - 1, 30, 1}},
    {"hdr_ring_cfg", "[dev] [divider 1..16]", _HAL_ISP_DEBUG_HdrRing, 2, 2, {ISP_DEV_ID, ISP_RING_DIV_MAX}},
    {"skip_func", "[flag, 0 clears all]", _HAL_ISP_DEBUG_SkipFunc, 1, 1, {U32_MAX}},
    {"ae_gain", "[chn] [sensor gain] [isp gain] [bv]", _HAL_ISP_DEBUG_AeGain, 4, 3, {ISP_CHN_NUM - 1, U32_MAX, U32_MAX}},
    {"awb_gain", "[chn] [r gain] [b gain]", _HAL_ISP_DEBUG_AwbGain, 3, 3, {ISP_CHN_NUM - 1, U16_MAX, U16_MAX}},
    {"isp_mload_read",
     "[bytes per entry] [entries] [table] [chn]",
     _HAL_ISP_DEBUG_MloadTable,
     4,
     4,
     {8, U16_MAX, E_I6DC_MAX_MLOAD_ID_NUM - 1, ISP_CHN_NUM - 1}},
};

static void _HAL_ISP_DEBUG_CmdWrite(char *pBuf, int nLen, void *pPrivData)
{
    char szLine[ISP_LINE_LEN];
    char *apcArg[ISP_MAX_ARGS] = {NULL};
    MI_U32 au32Val[ISP_MAX_ARGS - 1] = {0};
    const HAL_ISP_DebugCmd_t *pstCmd;
    MI_U32 u32Argc;
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32Argc = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    for (i = 0; u32Argc > 0 && i < ARRAY_SIZE(g_astIspCmd); i++)
    {
        pstCmd = &g_astIspCmd[i];
        if (strcmp(apcArg[0], pstCmd->szName))
        {
            continue;
        }
        if (u32Argc != pstCmd->u32Args + 1)
        {
            CamOsPrintf("echo %s %s\n", pstCmd->szName, pstCmd->szUsage);
        }
        else if (MI_DEBUG_ParseNums((MI_U8 **)&apcArg[1], pstCmd->u32Nums, pstCmd->au32Max, au32Val))
        {
            pstCmd->pfnRun(au32Val, &apcArg[1]);
        }
        return;
    }
    CamOsPrintf("Unknown:%s\n", u32Argc ? apcArg[0] : "");
}

static const MI_DEBUG_ProcFile_t g_astIspFile[] = {
    {"isp_ints", _HAL_ISP_DEBUG_IntsShow, NULL},
    {"ispmid_info", _HAL_ISP_DEBUG_InfoShow, NULL},
    {"isp_clk", _HAL_ISP_DEBUG_ClkShow, _HAL_ISP_DEBUG_ClkWrite},
    {"isp_reset", _HAL_ISP_DEBUG_ResetShow, _HAL_ISP_DEBUG_ResetWrite},
    {"isp", NULL, _HAL_ISP_DEBUG_CmdWrite},
    {"isproot", _HAL_ISP_DEBUG_RootShow, _HAL_ISP_DEBUG_RootWrite},
    {"mload_info", _HAL_ISP_DEBUG_MloadInfoShow, NULL},
    {"mload", NULL, _HAL_ISP_DEBUG_MloadWrite},
    {"reg_info", _HAL_ISP_DEBUG_RegInfoShow, _HAL_ISP_DEBUG_RegInfoWrite},
};

static MI_DEBUG_ProcDir_t g_stIspDir = MI_DEBUG_PROC_DIR(g_astIspFile);

void HalIspProcInit(void)
{
    if (!g_pstIspModDbgParam || !*g_pstIspModDbgParam || g_stIspDir.pstDir)
    {
        return;
    }
    CamOsMutexInit(&g_stRegInfoLock);
    MI_DEBUG_CreateFiles(&g_stIspDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_ISP));
}

void HalIspProcDeInit(void)
{
    if (!g_stIspDir.pstDir)
    {
        return;
    }
    MI_DEBUG_RemoveFiles(&g_stIspDir);
    CamOsMutexDestroy(&g_stRegInfoLock);
}
