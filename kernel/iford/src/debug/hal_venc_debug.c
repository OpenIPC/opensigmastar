#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "../venc/hal_common/hal/common/inc/mhve_def.h"
#include "mi_venc_datatype.h"
#include "venc/mi_venc_internal.h"
#include "../venc/mi_venc_impl.h"
#include "../venc/inc/venc_util.h"
#include "../venc/inc/mi_venc_modparam.h"
#include "../venc/hal_common/hal/common/inc/hal_vcodec_common.h"
#include "../venc/hal_common/hal/iford/venc/sstar_v5/venc/inc/hal_venc_common.h"
#include "../venc/hal_common/hal/iford/jpe/inc/hal_jpe_defs.h"
#include "../venc/mi_venc_core.h"
#include "../venc/mi_venc_drvcfg.h"
#include "../venc/mi_venc_debug.h"
#include "../venc/hal_common/hal/iford/venc/inc/fwRiscvIf.h"
#include "internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

#define CFG_FILE_SIZE 0x1000
#define CFG_LINE_SIZE 0x40
#define CFG_PARAM_NUM 64

#define IS_CFG(value, name) (CamOsStrncasecmp(value, name, CamOsStrlen(name)) == 0)

extern MI_VENC_DEBUG_ModuleParam_t **g_ppstVencModuleParam;

typedef struct
{
    char *pu8Strs[16];
    uint32 u32Size;
} VencDebugStrArray;

static u8 g_u8initHalVencProc;

static CamProcEntry_t *g_pRootHalVencDir;

static MI_VENC_DEBUG_ProcfsOps_t *_HalVencDebugGetProcOps(void)
{
    if (!g_ppstVencModuleParam || !*g_ppstVencModuleParam)
    {
        DBG_ERR(51, "proc ops = NULL, need create dev\n");
        return NULL;
    }
    if (!(*g_ppstVencModuleParam)->pstVencProcfsOps)
    {
        DBG_ERR(47, "proc ops = NULL, need create dev\n");
    }
    return (*g_ppstVencModuleParam)->pstVencProcfsOps;
}

static char *VencDebugRemoveSpace(char *pu8SrcStr)
{
    char *pu8Str = pu8SrcStr;
    int   i;

    while (*pu8Str == ' ' || *pu8Str == '\t')
    {
        pu8Str++;
    }
    for (i = CamOsStrlen(pu8Str) - 1; i >= 0 && pu8Str[i] == ' '; i--)
    {
        pu8Str[i] = 0;
    }
    return pu8Str;
}

static char *VencDebugSplitStr(char *pu8SrcStr, VencDebugStrArray *pstDescStrArray)
{
    const char *pu8Delimit      = ":";
    char *      pu8LeftStr      = pu8SrcStr;
    char *      pu8RightStr     = NULL;
    char *      pu8PrevRightStr = NULL;

    if (!pu8SrcStr || !CamOsStrlen(pu8Delimit))
    {
        return pu8SrcStr;
    }
    while (pu8LeftStr)
    {
        int i;

        pu8RightStr = CamOsStrstr(pu8LeftStr, pu8Delimit);
        if (!pu8RightStr)
        {
            if (pu8PrevRightStr)
            {
                pstDescStrArray->pu8Strs[pstDescStrArray->u32Size++] = pu8PrevRightStr;
            }
            break;
        }
        for (i = 0; i < CamOsStrlen(pu8Delimit); i++)
        {
            *pu8RightStr++ = 0;
        }
        pu8LeftStr                                           = VencDebugRemoveSpace(pu8LeftStr);
        pu8RightStr                                          = VencDebugRemoveSpace(pu8RightStr);
        pstDescStrArray->pu8Strs[pstDescStrArray->u32Size++] = pu8LeftStr;
        pu8LeftStr = pu8PrevRightStr = pu8RightStr;
    }
    return pu8LeftStr;
}

static void VencDebugProcSetRcParam(uint32 u32DevId, uint32 u32ChnId, char **pu8CfgParam, int32 s32TotalLine)
{
    int32                        s32Line;
    int32                        s32Value;
    char *                       pu8Value;
    char *                       pu8Cfg;
    MI_VENC_ParamH265Dblk_t      stH265Dblk;
    MI_VENC_ParamH264Dblk_t      stH264Dblk;
    ST_HalRcParam                stRcParams;
    MHAL_VENC_IMPL_Penalty_t *   pstPenalty;
    MHAL_VENC_IMPL_Scalinglist_t *pstScalingList;
    MHAL_VENC_ProcDebugParams_t *pstProcDebugParams;
    MI_VENC_CORE_DevRes_t *      pstDevRes;
    MI_VENC_CORE_ChnRes_t *      pstChnRes;
    MI_VENC_DEBUG_ProcfsOps_t *  pstProcOps;

    pstProcOps = _HalVencDebugGetProcOps();
    if (!pstProcOps)
    {
        return;
    }
    pstDevRes = (*g_ppstVencModuleParam)->pstVencModuleRes->pastDevRes[u32DevId];
    if (!pstDevRes)
    {
        DBG_ERR(140, "dev %d isn't create \n", u32DevId);
        return;
    }
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (!pstChnRes)
    {
        DBG_ERR(145, "chn %d isn't create \n", u32ChnId);
        return;
    }
    if (!pstChnRes->pstDebugProcSet)
    {
        pstChnRes->pstDebugProcSet = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_ProcSet_t));
    }
    CamOsMemset(pstChnRes->pstDebugProcSet, 0, sizeof(MI_VENC_DEBUG_ProcSet_t));
    pstPenalty                                 = &pstChnRes->pstDebugProcSet->stPenalty;
    pstScalingList                             = &pstChnRes->pstDebugProcSet->stScalingList;
    pstProcDebugParams                         = &pstChnRes->pstDebugProcSet->stProcDebugParams;
    pstScalingList->s32Scalinglist             = -1;
    pstChnRes->pstDebugProcSet->s8DefloatLevel = -1;
    stRcParams                                 = pstChnRes->stVencRcParam;
    if (pstChnRes->eDevType == E_MI_VENC_IMPL_DEV_H264)
    {
        pstProcOps->VencGetParams(u32DevId, u32ChnId, E_MI_VENC_264_DBLK, &stH264Dblk);
    }
    else
    {
        pstProcOps->VencGetParams(u32DevId, u32ChnId, E_MI_VENC_265_DBLK, &stH265Dblk);
    }
    for (s32Line = 1; s32Line < s32TotalLine; s32Line++)
    {
        VencDebugStrArray stStrArray;

        CamOsMemset(&stStrArray, 0, sizeof(stStrArray));
        VencDebugSplitStr(pu8CfgParam[s32Line], &stStrArray);
        if (stStrArray.u32Size != 2)
        {
            DBG_ERR(182, "%s %d. more than one : exists, may parse fail\n", __FILE__, 182);
        }
        pu8Cfg = stStrArray.pu8Strs[0];
        if (!pu8Cfg)
        {
            continue;
        }
        pu8Value = stStrArray.pu8Strs[1];
        CamOsPrintf("%s: %s\n", pu8Cfg, pu8Value);
        if (IS_CFG(pu8Cfg, "rcmode"))
        {
            if (IS_CFG(pu8Value, "cbr"))
            {
                stRcParams.eRcMode = E_HAL_RC_MODE_CBR;
            }
            else if (IS_CFG(pu8Value, "vbr"))
            {
                stRcParams.eRcMode = E_HAL_RC_MODE_VBR;
            }
            else if (IS_CFG(pu8Value, "avbr"))
            {
                stRcParams.eRcMode = E_HAL_RC_MODE_AVBR;
            }
            else if (IS_CFG(pu8Value, "cvbr"))
            {
                stRcParams.eRcMode = E_HAL_RC_MODE_CVBR;
            }
            else if (IS_CFG(pu8Value, "fixqp"))
            {
                stRcParams.eRcMode = E_HAL_RC_MODE_FIXQP;
            }
            else
            {
                DBG_ERR(214, "%s %d. parse rc mode %s error\n", __FILE__, 214, pu8Value);
                break;
            }
            continue;
        }
        s32Value = CamOsStrtol(pu8Value, NULL, 10);
        if (IS_CFG(pu8Cfg, "Gop"))
        {
            stRcParams.u32IntraPeriod = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "fpsn"))
        {
            stRcParams.u32SrcFrmRateNum = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "fpsd"))
        {
            stRcParams.u32SrcFrmRateDen = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "Bitrate"))
        {
            stRcParams.u32BitRate = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MaxPQp"))
        {
            stRcParams.u8MaxPQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MinPQp"))
        {
            stRcParams.u8MinPQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MaxIQp"))
        {
            stRcParams.u8MaxIQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MinIQp"))
        {
            stRcParams.u8MinIQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "QpDelta"))
        {
            stRcParams.s8IQPDelta = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "Changepos"))
        {
            stRcParams.u8ChangePos = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MaxIPProp"))
        {
            stRcParams.u16MaxIPProp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MaxISize"))
        {
            stRcParams.u32MaxISize = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "MaxPSize"))
        {
            stRcParams.u32MaxPSize = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "Motion"))
        {
            stRcParams.u8MotionSensitivity = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "Still"))
        {
            stRcParams.u8MinStillPercent = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "maxstillqp"))
        {
            stRcParams.u8MaxStillQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "iqp"))
        {
            stRcParams.u8IQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "pqp"))
        {
            stRcParams.u8PQp = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "reg_ven_rc_ifbc_level"))
        {
            pstProcDebugParams->s8IfbcLevel = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 0;
        }
        else if (IS_CFG(pu8Cfg, "reg_ven_rc_hvs_level"))
        {
            pstProcDebugParams->s8HvsLevel = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 1;
        }
        else if (IS_CFG(pu8Cfg, "reg_ven_rc_cu_inc_delta_qp"))
        {
            pstProcDebugParams->s8CuIncDeltaQp = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 2;
        }
        else if (IS_CFG(pu8Cfg, "reg_ven_rc_cu_dec_delta_qp"))
        {
            pstProcDebugParams->s8CuDecDeltaQp = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 3;
        }
        else if (IS_CFG(pu8Cfg, "lambda_cal_alg"))
        {
            pstProcDebugParams->s8LambdaCalAlg = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 4;
        }
        else if (IS_CFG(pu8Cfg, "lambda_factor_i"))
        {
            pstProcDebugParams->s8LambdaFactorI = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 5;
        }
        else if (IS_CFG(pu8Cfg, "lambda_factor_p"))
        {
            pstProcDebugParams->s8LambdaFactorP = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 6;
        }
        else if (IS_CFG(pu8Cfg, "deflicker_enable"))
        {
            pstProcDebugParams->s8DeflickerEnable = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 7;
        }
        else if (IS_CFG(pu8Cfg, "deflicker_strength0"))
        {
            pstProcDebugParams->s8DeflickerHwLevel = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 9;
        }
        else if (IS_CFG(pu8Cfg, "deflicker_rc_min_intra_bit_ratio"))
        {
            pstProcDebugParams->s8DeflickerRcMinIntraBitRatio = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 8;
        }
        else if (IS_CFG(pu8Cfg, "deflicker_rc_min_intra_bit_ratio_ex"))
        {
            pstProcDebugParams->s8DeflickerRcMinIntraBitRatioEx = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 23;
        }
        else if (IS_CFG(pu8Cfg, "BitTolerance"))
        {
            pstProcDebugParams->s8BitTolerance = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 11;
        }
        else if (IS_CFG(pu8Cfg, "IntitalQP"))
        {
            pstProcDebugParams->s8IntitalQp = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 14;
        }
        else if (IS_CFG(pu8Cfg, "MaxIncQp"))
        {
            pstProcDebugParams->s8MaxIncQp = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 15;
        }
        else if (IS_CFG(pu8Cfg, "MaxDecQp"))
        {
            pstProcDebugParams->s8MaxDecQp = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 16;
        }
        else if (IS_CFG(pu8Cfg, "MDResponseSpeed"))
        {
            pstProcDebugParams->s8MDResponseSpeed = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 19;
        }
        else if (IS_CFG(pu8Cfg, "MDDownSpeedRatio"))
        {
            pstProcDebugParams->s8MDDownSpeedRatio = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 20;
        }
        else if (IS_CFG(pu8Cfg, "StillBRCompensate"))
        {
            pstProcDebugParams->s8StillBRCompensate = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 21;
        }
        else if (IS_CFG(pu8Cfg, "IBitReferPeriod"))
        {
            pstProcDebugParams->s8IBitReferPeriod = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 18;
        }
        else if (IS_CFG(pu8Cfg, "AdvanceOptions"))
        {
            pstProcDebugParams->s8AdvanceOptions = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 17;
        }
        else if (IS_CFG(pu8Cfg, "VbvBufferSize"))
        {
            pstProcDebugParams->s32VbvBufferSize = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 12;
        }
        else if (IS_CFG(pu8Cfg, "VbvBufferInitLevel"))
        {
            pstProcDebugParams->s8VbvBufferInitLevel = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 13;
        }
        else if (IS_CFG(pu8Cfg, "DefloatMode"))
        {
            pstProcDebugParams->s8DefloatMode = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 24;
        }
        else if (IS_CFG(pu8Cfg, "penaltyintra4"))
        {
            pstPenalty->s16Intra4x4Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 0;
        }
        else if (IS_CFG(pu8Cfg, "penaltyintra8"))
        {
            pstPenalty->s16Intra8x8Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 1;
        }
        else if (IS_CFG(pu8Cfg, "penaltyintra16"))
        {
            pstPenalty->s16Intra16x16Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 2;
        }
        else if (IS_CFG(pu8Cfg, "penaltyintra32"))
        {
            pstPenalty->s16Intra32x32Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 3;
        }
        else if (IS_CFG(pu8Cfg, "penaltyinter8"))
        {
            pstPenalty->s16Inter8x8Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 4;
        }
        else if (IS_CFG(pu8Cfg, "penaltyinter16"))
        {
            pstPenalty->s16Inter16x16Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 5;
        }
        else if (IS_CFG(pu8Cfg, "penaltyinter32"))
        {
            pstPenalty->s16Inter32x32Penalty = s32Value;
            pstPenalty->u64ChangeMask |= 1 << 6;
        }
        else if (IS_CFG(pu8Cfg, "skip_penatly_stren"))
        {
            pstProcDebugParams->u8SkipPenaltStren = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 25;
        }
        else if (IS_CFG(pu8Cfg, "reg_ven_rc_defloat_sensitivity"))
        {
            pstProcDebugParams->u8DefloatSensitivity = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 27;
        }
        else if (IS_CFG(pu8Cfg, "defloat_internal_mv_frame_cnt"))
        {
            pstProcDebugParams->u8DefloatInternalMvFrameCnt = s32Value;
            pstProcDebugParams->s64ChangeMask |= 1 << 28;
        }
        else if (IS_CFG(pu8Cfg, "isolevel"))
        {
        }
        else if (IS_CFG(pu8Cfg, "DeblockingA"))
        {
            stH264Dblk.slice_alpha_c0_offset_div2 = s32Value;
            stH265Dblk.slice_tc_offset_div2       = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "DeblockingB"))
        {
            stH264Dblk.slice_beta_offset_div2 = s32Value;
            stH265Dblk.slice_beta_offset_div2 = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "Deblocking"))
        {
            if (IS_CFG(pu8Value, "on"))
            {
                stH264Dblk.disable_deblocking_filter_idc = 0;
                stH265Dblk.disable_deblocking_filter_idc = 0;
            }
            else if (IS_CFG(pu8Value, "off"))
            {
                stH264Dblk.disable_deblocking_filter_idc = 1;
                stH265Dblk.disable_deblocking_filter_idc = 1;
            }
            else if (IS_CFG(pu8Value, "dbk2"))
            {
                stH264Dblk.disable_deblocking_filter_idc = 2;
                stH265Dblk.disable_deblocking_filter_idc = 2;
            }
        }
        else if (IS_CFG(pu8Cfg, "Scalinglist"))
        {
            pstScalingList->s32Scalinglist = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "reg_ven_defloat_strenth"))
        {
            pstChnRes->pstDebugProcSet->s8DefloatLevel = s32Value;
        }
        else if (IS_CFG(pu8Cfg, "block"))
        {
            pstChnRes->bBlockRcParam = s32Value;
        }
        else
        {
            DBG_ERR(507, "%s %d. %s is not rc cfg. ignore it\n", __FILE__, 507, pu8Cfg);
        }
    }
    pstChnRes->stVencRcParam = stRcParams;
    pstChnRes->u32SetParam |= 0x3000;
    if (pstChnRes->eDevType == E_MI_VENC_IMPL_DEV_H264)
    {
        pstProcOps->VencSetParams(u32DevId, u32ChnId, E_MI_VENC_264_DBLK, &stH264Dblk);
    }
    else
    {
        pstProcOps->VencSetParams(u32DevId, u32ChnId, E_MI_VENC_265_DBLK, &stH265Dblk);
    }
    pstChnRes->pstDebugProcSet->u8Setflag = 1;
}

static int VencDebugProcSetParam(uint32 u32DevId, uint32 u32ChnId, char **pu8CfgParam, int32 s32TotalLine)
{
    if (CamOsStrncmp(pu8CfgParam[0], "rc", CamOsStrlen("rc")) == 0)
    {
        VencDebugProcSetRcParam(u32DevId, u32ChnId, pu8CfgParam, s32TotalLine);
    }
    else if (CamOsStrncmp(pu8CfgParam[0], "multislice", CamOsStrlen("multislice")) != 0)
    {
        DBG_ERR(545, "%s %d. parse cfg line 0 %s fail\n", __FILE__, 545, pu8CfgParam[0]);
    }
    return 0;
}

static int VencDebugProcParseCfg(uint32 u32DevId, uint32 u32ChnId, const char *pu8CfgName)
{
    CamFsFd pFpCfg = NULL;
    uint32  u32FileSize;
    uint32  i = 0;
    int     k;
    char *  pu8CfgValue;
    char *  pu8CfgLine;
    char *  pu8CfgParam[CFG_PARAM_NUM];
    char *  pu8Value;
    int32   s32Line = 0;

    pu8CfgValue = CamOsMemAlloc(CFG_FILE_SIZE);
    pu8CfgLine  = CamOsMemAlloc(CFG_LINE_SIZE);
    for (k = 0; k < CFG_PARAM_NUM; k++)
    {
        pu8CfgParam[k] = CamOsMemAlloc(CFG_FILE_SIZE);
    }
    CamFsOpen(&pFpCfg, pu8CfgName, CAM_FS_O_RDONLY, 0);
    if (!pFpCfg)
    {
        DBG_ERR(571, "file %s open err\n", pu8CfgName);
        goto FAIL;
    }
    CamFsSeek(pFpCfg, 0, CAM_FS_SEEK_SET);
    u32FileSize = CamFsRead(pFpCfg, pu8CfgValue, CFG_FILE_SIZE);
    if (u32FileSize > CFG_FILE_SIZE)
    {
        DBG_ERR(586, "file %s read err : file read size %d\n", pu8CfgName, u32FileSize);
        goto FAIL;
    }
    while (i < u32FileSize)
    {
        pu8Value = pu8CfgLine;
        while (i++ != u32FileSize && pu8CfgValue[i - 1] != '\n')
        {
            *pu8Value++ = pu8CfgValue[i - 1];
        }
        *pu8Value = 0;
        if (pu8CfgLine[0] == '#' || pu8CfgLine[0] == 0)
        {
            continue;
        }
        if (CamOsStrncmp(pu8CfgLine, "{", CamOsStrlen("{")) == 0)
        {
            continue;
        }
        if (CamOsStrncmp(pu8CfgLine, "}", CamOsStrlen("}")) == 0)
        {
            VencDebugProcSetParam(u32DevId, u32ChnId, pu8CfgParam, s32Line);
            for (k = 0; k < CFG_PARAM_NUM; k++)
            {
                CamOsMemset(pu8CfgParam[k], 0, CFG_FILE_SIZE);
            }
            CamOsMemset(pu8CfgLine, 0, CFG_LINE_SIZE);
            s32Line = 0;
            continue;
        }
        if (CamOsStrstr(pu8CfgLine, "paramtype"))
        {
            VencDebugStrArray stStrArray;

            CamOsMemset(&stStrArray, 0, sizeof(stStrArray));
            VencDebugSplitStr(pu8CfgLine, &stStrArray);
            if (stStrArray.u32Size != 2)
            {
                DBG_ERR(635, "%s %d. more than one : exists, may parse fail\n", __FILE__, 635);
            }
            CamOsStrncpy(pu8CfgParam[s32Line++], stStrArray.pu8Strs[1], CamOsStrlen(stStrArray.pu8Strs[1]) + 1);
        }
        else
        {
            CamOsStrncpy(pu8CfgParam[s32Line++], pu8CfgLine, CamOsStrlen(pu8CfgLine) + 1);
        }
    }
    CamOsMemRelease(pu8CfgValue);
    CamOsMemRelease(pu8CfgLine);
    for (k = 0; k < CFG_PARAM_NUM; k++)
    {
        CamOsMemRelease(pu8CfgParam[k]);
    }
    CamFsClose(pFpCfg);
    return 0;
FAIL:
    CamOsMemRelease(pu8CfgValue);
    CamOsMemRelease(pu8CfgLine);
    for (k = 0; k < CFG_PARAM_NUM; k++)
    {
        CamOsMemRelease(pu8CfgParam[k]);
    }
    CamFsClose(pFpCfg);
    return 1;
}

static void _VencLogCtrlProcWrite(char *u8Buf, int nLen, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;
    MI_U32 stU32 = 0;
    void *pVal2;

    pVal2 = v;
    pVal = _HalVencDebugGetProcOps();
    if (pVal != (MI_VENC_DEBUG_ProcfsOps_t *)0)
    {
        CamOsSscanf(u8Buf, "%u", &stU32);
        pVal->VencProcWriteLogCtrl(stU32);
    }
}

static void _VencLogCtrlProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;

    pVal = _HalVencDebugGetProcOps();
    if (pVal != (MI_VENC_DEBUG_ProcfsOps_t *)0)
    {
        pVal->VencProcShowLogCtrl((PROC_PRINT)CamProcSeqPrintf, m, v);
    }
}

static void _VencExLogProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_DEBUG_ProcfsOps_t *pVal;

    pVal = _HalVencDebugGetProcOps();
    if (pVal != (MI_VENC_DEBUG_ProcfsOps_t *)0)
    {
        pVal->VencProcShowExlog((PROC_PRINT)CamProcSeqPrintf, m, v);
    }
}

static void _VencExlogProcWrite(char *u8Buf, int nLen, void *v)
{
    MI_U8                      szPath[128] = {0};
    MI_U8                      szTag[64]   = {0};
    MI_U32                     u32Level    = 0;
    MI_U32                     u32Type     = 0;
    MI_U32                     u32Value    = 0;
    char *                     pTag;
    MI_VENC_DEBUG_ProcfsOps_t *pstProcOps = _HalVencDebugGetProcOps();

    if (!pstProcOps)
    {
        return;
    }
    pTag = CamOsStrstr(u8Buf, "ramlog ");
    if (pTag == u8Buf)
    {
        if (CamOsSscanf(pTag, "%s %d %s", szTag, &u32Level, szPath) == 3)
        {
            pstProcOps->VencProcWriteRamlog(szTag, u32Level, szPath);
        }
        else if (CamOsSscanf(pTag, "%s %d", szTag, &u32Level) == 2)
        {
            pstProcOps->VencProcWriteRamlog(szTag, u32Level, NULL);
        }
        else
        {
            DBG_ERR(696, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
        }
        return;
    }
    pTag = CamOsStrstr(u8Buf, "rclog ");
    if (pTag == u8Buf)
    {
        if (CamOsSscanf(pTag, "%s %d %d", szTag, &u32Type, &u32Value) == 3)
        {
            pstProcOps->VencProcWriteRclog(szTag, u32Type, u32Value);
        }
        else
        {
            DBG_ERR(707, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
        }
        return;
    }
    DBG_ERR(712, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
}

static void _VencSetParamProcShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "use proc to set venc dynamic param. support rc, multislice, dbk, entropy ...\n") ;
    CamProcSeqPrintf(m,"\nusege: \n");
    CamProcSeqPrintf(m,"paramtype:xxx   -->   set xxx param, like rc, multislice\n");
    CamProcSeqPrintf(m,"{   -->   xxx type set start. can\'t delete\n");
    CamProcSeqPrintf(m,"\tparama:valuea   -->   set parama to valuea\n");
    CamProcSeqPrintf(m,"\tparamb:valueb   -->   set paramb to valueb\n");
    CamProcSeqPrintf(m,"\t...\n");
    CamProcSeqPrintf(m,"}   -->   xxx type set complete. can\'t delete\n");
    CamProcSeqPrintf(m,"\nexample: \n");
    CamProcSeqPrintf(m,"paramtype:rc\n");
    CamProcSeqPrintf(m,"{\n");
    CamProcSeqPrintf(m,"\trcmode:fixqp\n");
    CamProcSeqPrintf(m,"\tpqp:40\n");
    CamProcSeqPrintf(m,"}\n");
    CamProcSeqPrintf(m,"\n");
    CamProcSeqPrintf(m,"paramtype:multislice\n");
    CamProcSeqPrintf(m,"{\n");
    CamProcSeqPrintf(m,"\tirq:0\n");
    CamProcSeqPrintf(m,"\tenable:1\n");
    CamProcSeqPrintf(m,"\tslicerow:10\n");
    CamProcSeqPrintf(m,"}\n");
}

static void _VencSetParamProcWrite(char *u8Buf, int nLen, void *v)
{
    uint32 u32DevId       = 0;
    uint32 u32ChnId       = 0;
    char   u8CfgName[128] = {0};

    if (CamOsSscanf(u8Buf, "%d %d %s", &u32DevId, &u32ChnId, u8CfgName) != 3)
    {
        DBG_ERR(751, "Wrong tag:please echo <dev_id> <chn_id> <cfg_path> to use\n");
        return;
    }
    VencDebugProcParseCfg(u32DevId, u32ChnId, u8CfgName);
}

void HalVencProcInit(void)
{
    g_pRootHalVencDir = MI_DEVICE_GetProcHalDir_Tag(2);
    if ((g_u8initHalVencProc == 0) && (g_pRootHalVencDir != NULL))
    {
        g_u8initHalVencProc = 1;
        CamProcCreate("ex_log",g_pRootHalVencDir,_VencExLogProcShow,_VencExlogProcWrite,NULL);
        CamProcCreate("set_param",g_pRootHalVencDir,_VencSetParamProcShow,_VencSetParamProcWrite, NULL);
        CamProcCreate("log_ctrl",g_pRootHalVencDir,_VencLogCtrlProcShow,_VencLogCtrlProcWrite, NULL);
    }
}

void HalVencProcDeInit(void)
{
    if (g_u8initHalVencProc != 0)
    {
        g_u8initHalVencProc = 0;
        CamProcRemoveEntry("ex_log", g_pRootHalVencDir);
        CamProcRemoveEntry("set_param", g_pRootHalVencDir);
        CamProcRemoveEntry("log_ctrl", g_pRootHalVencDir);
        CamProcRemoveEntry("venc_scdn_table", g_pRootHalVencDir);
    }
}
