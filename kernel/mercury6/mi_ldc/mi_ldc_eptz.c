#include <linux/kernel.h>
#include <linux/string.h>

#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_sys_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_bin_cfg.h"
#include "mhal_ldc.h"
#include "mi_mve.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_print.h"
#include "mi_ldc_impl.h"
#include "mi_ldc_eptz.h"

#define LDC_EPTZ_CFG_BIN_MAGIC 0x66666666
#define LDC_EPTZ_TEXT_CFG_MAX_SIZE 0x800

MI_S32 MI_LDC_IMPL_MemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_BOOL bCache);
MI_S32 MI_LDC_IMPL_MemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache);
void MI_LDC_IMPL_TraceTime(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd);
MI_S32 MI_LDC_IMPL_GetFileSize(char *pName);

static MI_S32 ftol(float f)
{
    MI_S32 a = *(MI_S32 *)&f;
    MI_S32 sign = a >> 31;
    MI_S32 exponent = ((a >> 23) & 0xff) - 127;
    MI_S32 mantissa = (a & 0x7fffff) | 0x800000;
    MI_S32 r = (MI_S32)(((MI_U32)mantissa << 8) >> (31 - exponent));

    r = (r ^ sign) - sign;
    return exponent < 0 ? 0 : r;
}

#define LDC_EPTZ_HANDLE_PRINT(fmt, args...) handle->OnPrintOut(*handle, fmt, ##args)

#define LDC_EPTZ_BIN_DUMP(PRINT)                                                                                   \
    do                                                                                                              \
    {                                                                                                               \
        const MI_LDC_BIN_BlkConfig_t *pblk = pLdcbin->stBlkConf;                                                    \
        PRINT("LDC Bin TotalSize: %d\n", s32Size);                                                                  \
        PRINT("Header:\n");                                                                                         \
        PRINT("Mode: %d\n", pLdcbin->stHeader.stPreHeader.mode);                                                    \
        PRINT("Id: %d \n", pLdcbin->stHeader.u32Id);                                                                \
        PRINT("NumRuns: %d \n", pLdcbin->stHeader.u32NumRuns);                                                      \
        PRINT("Fmt: %d \n", pLdcbin->stHeader.eImgFmt);                                                             \
        PRINT("eOpMode: %d \n", pLdcbin->stHeader.eOpMode);                                                         \
        PRINT("eFlipMode: %d \n", pLdcbin->stHeader.eFlipMode);                                                     \
        PRINT("InPut: x%d y%d w%d h%d\n", pLdcbin->stHeader.stLdcInputImage.u16StartX,                              \
              pLdcbin->stHeader.stLdcInputImage.u16StartY, pLdcbin->stHeader.stLdcInputImage.u16Width,              \
              pLdcbin->stHeader.stLdcInputImage.u16Height);                                                         \
        PRINT("OutPut: x%d y%d w%d h%d\n", pLdcbin->stHeader.stLdcOutputImage.u16StartX,                            \
              pLdcbin->stHeader.stLdcOutputImage.u16StartY, pLdcbin->stHeader.stLdcOutputImage.u16Width,            \
              pLdcbin->stHeader.stLdcOutputImage.u16Height);                                                        \
        PRINT("SclOut: x%d y%d w%d h%d\n", pLdcbin->stHeader.stSclOutImage.u16StartX,                               \
              pLdcbin->stHeader.stSclOutImage.u16StartY, pLdcbin->stHeader.stSclOutImage.u16Width,                  \
              pLdcbin->stHeader.stSclOutImage.u16Height);                                                           \
        for (s32Index = 0; s32Index < pLdcbin->stHeader.u32NumRuns; s32Index++, pblk++)                             \
        {                                                                                                           \
            PRINT("LDC BLK: %d \n", s32Index);                                                                      \
            PRINT("InBlk: X:%04d,y:%04d,w:%04d,h:%04d\n", pblk->stInBlock.u16StartX, pblk->stInBlock.u16StartY,     \
                  pblk->stInBlock.u16Width, pblk->stInBlock.u16Height);                                             \
            PRINT("OutBlk: X:%04d,y:%04d,w:%04d,h:%04d\n", pblk->stOutBlock.u16StartX, pblk->stOutBlock.u16StartY,  \
                  pblk->stOutBlock.u16Width, pblk->stOutBlock.u16Height);                                           \
            PRINT("SclBlk: X:%04d,y:%04d,w:%04d,h:%04d\n", pblk->stSclBlock.u16StartX, pblk->stSclBlock.u16StartY,  \
                  pblk->stSclBlock.u16Width, pblk->stSclBlock.u16Height);                                           \
            PRINT("Scale: X:%04d,y:%04d\n", pblk->stScale.u8XScale, pblk->stScale.u8YScale);                        \
            PRINT("DeltaBase: X:%04d,y:%04d, offset:0x%04x, size:0x%04x\n", pblk->stDeltaBase.u8DeltaBaseX,         \
                  pblk->stDeltaBase.u8DeltaBaseY,                                                                   \
                  (MI_U32)((MI_U8 *)pLdcbin->stBlkConf[s32Index].stDeltaTbl - (MI_U8 *)pLdcbin),                    \
                  (MI_U32)(sizeof(pblk->stDeltaTbl) / sizeof(pblk->stDeltaTbl[0])));                                \
            PRINT("bOutCropEn: %d\n", pblk->bOutCropEn);                                                            \
        }                                                                                                           \
    } while (0)

void MI_LDC_EPTZ_BinDebug(const MI_LDC_BIN_Config_t *pLdcbin, MI_S32 s32Size, MI_SYS_DEBUG_HANDLE_t *handle)
{
    MI_S32 s32Index;

    if (handle)
    {
        LDC_EPTZ_BIN_DUMP(LDC_EPTZ_HANDLE_PRINT);
    }
    else
    {
        LDC_EPTZ_BIN_DUMP(CamOsPrintf);
    }
}

#define LDC_EPTZ_PARA_DUMP(PRINT)                                                                                  \
    do                                                                                                              \
    {                                                                                                               \
        PRINT("DUMP Eptz Para Info:\n");                                                                            \
        PRINT("\tpan:%d\n", pstEptzPara->pan);                                                                      \
        PRINT("\ttilt:%d\n", pstEptzPara->tilt);                                                                    \
        PRINT("\trotate:%d\n", pstEptzPara->rotate);                                                                \
        PRINT("\tzoom:~= %d\n", ftol(pstEptzPara->zoom));                                                           \
        PRINT("\tzoom_h:~= %d\n", ftol(pstEptzPara->zoom_h));                                                       \
        PRINT("\tzoom_v:~= %d\n", ftol(pstEptzPara->zoom_v));                                                       \
        PRINT("\tpi:~= %d\n", ftol(pstEptzPara->pi));                                                               \
        PRINT("\tfc:~= %d\n", ftol(pstEptzPara->fc));                                                               \
        PRINT("\tfov:~= %d\n", ftol(pstEptzPara->fov));                                                             \
        PRINT("\tout_rot:%d\n", pstEptzPara->out_rot);                                                              \
        PRINT("\tr_inside:%d r_outside:%d", pstEptzPara->r_inside, pstEptzPara->r_outside);                         \
        PRINT("\ttheta_start:%d theta_end:%d", pstEptzPara->theta_start, pstEptzPara->theta_end);                   \
        PRINT("\tfov_out:%d\n", pstEptzPara->fov_out);                                                              \
        PRINT("\tdeb_state:%d\n", pstEptzPara->deb_state);                                                          \
        PRINT("DUMP Eptz Config Para Info:\n");                                                                     \
        PRINT("\tldc_mode:%d\n", pstEptzCfg->ldc_mode);                                                             \
        PRINT("\tin_width:%d in_height:%d\n", pstEptzCfg->in_width, pstEptzCfg->in_height);                         \
        PRINT("\tout_width:%d out_height:%d\n", pstEptzCfg->out_width, pstEptzCfg->out_height);                     \
        PRINT("\tout_width_tile:%d out_height_tile:%d\n", pstEptzCfg->out_width_tile, pstEptzCfg->out_height_tile); \
        PRINT("\tin_xc:%d in_yc:%d\n", pstEptzCfg->in_xc, pstEptzCfg->in_yc);                                       \
        PRINT("\tin_fisheye_radius:%d\n", pstEptzCfg->in_fisheye_radius);                                           \
        PRINT("\tgrid_size:%d grid_size_h:%d\n", pstEptzCfg->grid_size, pstEptzCfg->grid_size_h);                   \
        PRINT("\tpan_min:%d pan_max:%d\n", pstEptzCfg->pan_min, pstEptzCfg->pan_max);                               \
        PRINT("\ttilt_min:%d tilt_max:%d\n", pstEptzCfg->tilt_min, pstEptzCfg->tilt_max);                           \
        PRINT("\tzoom_min:%d zoom_max:%d\n", pstEptzCfg->zoom_min, pstEptzCfg->zoom_max);                           \
        PRINT("\trotate_min:%d rotate_min:%d\n", pstEptzCfg->rotate_min, pstEptzCfg->rotate_min);                   \
        PRINT("\tradius_min:%d radius_max:%d\n", pstEptzCfg->radius_min, pstEptzCfg->radius_max);                   \
        PRINT("\thw_mode:%d\n", pstEptzCfg->hw_mode);                                                               \
        PRINT("\tin_xc_offset:%d in_yc_offset:%d\n", pstEptzCfg->in_xc_offset, pstEptzCfg->in_yc_offset);           \
        PRINT("\tframe_cnt:%d\n", pstEptzCfg->frame_cnt);                                                           \
        PRINT("\tldc_eis_split:%d\n", pstEptzCfg->ldc_eis_split);                                                   \
        PRINT("\ttable_width:%d\n", pstEptzCfg->table_width);                                                       \
        PRINT("\txBaseBits:%d yBaseBits:%d\n", pstEptzCfg->xBaseBits, pstEptzCfg->yBaseBits);                       \
        PRINT("\tfov_out_1p:%d\n", pstEptzCfg->fov_out_1p);                                                         \
        PRINT("\tmap_width:%d map_height:%d\n", pstEptzCfg->map_width, pstEptzCfg->map_height);                     \
        PRINT("\tmap_width_tile:%d map_width_tile:%d\n", pstEptzCfg->map_width_tile, pstEptzCfg->map_width_tile);   \
        PRINT("\tsquare_width:%d square_height:%d\n", pstEptzCfg->square_width, pstEptzCfg->square_height);         \
        PRINT("\tsquar_frame_number:%d\n", pstEptzCfg->squar_frame_number);                                         \
        PRINT("\tsquare_size:%d\n", pstEptzCfg->square_size);                                                       \
        PRINT("\tstereo_detect_en:%d\n", pstEptzCfg->stereo_detect_en);                                             \
        PRINT("\tstereo_calib_en:%d stereo_calib_op_mode:%d\n", pstEptzCfg->stereo_calib_en,                        \
              pstEptzCfg->stereo_calib_op_mode);                                                                    \
        PRINT("\tstereo_rectify_offset_x:%d stereo_rectify_offset_y:%d\n", pstEptzCfg->stereo_rectify_offset_x,     \
              pstEptzCfg->stereo_rectify_offset_y);                                                                 \
        PRINT("\tstereo_rectify_offset_rot:%d\n", pstEptzCfg->stereo_rectify_offset_rot);                           \
        PRINT("\tisShowing:%d\n", pstEptzCfg->isShowing);                                                           \
        PRINT("\tl0_percentage:%d ln_percentage:%d\n", pstEptzCfg->l0_percentage, pstEptzCfg->ln_percentage);       \
        PRINT("\tminBlendStart:%d\n", pstEptzCfg->minBlendStart);                                                   \
        PRINT("\toutput_offset_x:%d output_offset_y:%d\n", pstEptzCfg->output_offset_x, pstEptzCfg->output_offset_y); \
        PRINT("\tx_resize_ratio:%d y_resize_ratio:%d\n", pstEptzCfg->x_resize_ratio, pstEptzCfg->y_resize_ratio);   \
        PRINT("\tcalib_type:%d\n", pstEptzCfg->calib_type);                                                         \
        PRINT("\tcrop_en:%d\n", pstEptzCfg->crop_en);                                                               \
        PRINT("\ttable_mode:%d\n", pstEptzCfg->table_mode);                                                         \
    } while (0)

static void _MI_LDC_EPTZ_Debug(mi_eptz_para *pstEptzPara, MI_SYS_DEBUG_HANDLE_t *handle)
{
    mi_eptz_config_param *pstEptzCfg;

    if (!pstEptzPara)
        return;

    pstEptzCfg = &pstEptzPara->tconfig_para;
    if (handle)
    {
        LDC_EPTZ_PARA_DUMP(LDC_EPTZ_HANDLE_PRINT);
    }
    else
    {
        LDC_EPTZ_PARA_DUMP(CamOsPrintf);
    }
}

void MI_LDC_EPTZ_Debug(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_SYS_DEBUG_HANDLE_t *handle)
{
    MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr = &pstChnInfo->stInternalChnAttr;
    mi_eptz_para *pstEptzPara;

    if (!pstChnInfo)
        return;

    if (pstInerChnAttr->stConfigBuf.u32BufSize == sizeof(mi_eptz_para) + 1)
    {
        pstEptzPara = pstInerChnAttr->stConfigBuf.pVirAddr;
    }
    else
    {
        pstEptzPara = pstChnInfo->stViewConfig.stEptzCfg.pstLibParamList;
    }

    _MI_LDC_EPTZ_Debug(pstEptzPara, handle);
}

#define LDC_EPTZ_CHECK_DIFF(line, member)                                                                   \
    do                                                                                                       \
    {                                                                                                        \
        if (pcfg1->tconfig_para.member != pcfg2->tconfig_para.member)                                        \
        {                                                                                                    \
            LDC_DEBUG(line, "%s, cur:%d , update:%d", #member, pcfg1->tconfig_para.member,                   \
                      pcfg2->tconfig_para.member);                                                           \
            return TRUE;                                                                                     \
        }                                                                                                    \
        LDC_DEBUG(line, "%s, cur:%d , update:%d", #member, pcfg1->tconfig_para.member,                       \
                  pcfg2->tconfig_para.member);                                                               \
    } while (0)

static MI_BOOL _MI_LDC_EPTZ_ViewIsDiff(mi_eptz_para *pcfg1, mi_eptz_para *pcfg2)
{
    MI_SYS_BUG_ON(240, pcfg1 == NULL);
    MI_SYS_BUG_ON(241, pcfg2 == NULL);

    LDC_EPTZ_CHECK_DIFF(243, ldc_mode);
    LDC_EPTZ_CHECK_DIFF(244, in_width);
    LDC_EPTZ_CHECK_DIFF(245, in_height);
    LDC_EPTZ_CHECK_DIFF(246, out_width);
    LDC_EPTZ_CHECK_DIFF(247, out_height);
    LDC_EPTZ_CHECK_DIFF(248, in_xc);
    LDC_EPTZ_CHECK_DIFF(249, in_yc);
    LDC_EPTZ_CHECK_DIFF(250, in_fisheye_radius);
    LDC_EPTZ_CHECK_DIFF(251, grid_size);
    LDC_EPTZ_CHECK_DIFF(252, grid_size_h);
    LDC_EPTZ_CHECK_DIFF(253, pan_min);
    LDC_EPTZ_CHECK_DIFF(254, pan_max);
    LDC_EPTZ_CHECK_DIFF(255, tilt_min);
    LDC_EPTZ_CHECK_DIFF(256, tilt_max);
    LDC_EPTZ_CHECK_DIFF(257, zoom_min);
    LDC_EPTZ_CHECK_DIFF(258, zoom_max);
    LDC_EPTZ_CHECK_DIFF(259, rotate_min);
    LDC_EPTZ_CHECK_DIFF(260, rotate_max);
    LDC_EPTZ_CHECK_DIFF(261, radius_min);
    LDC_EPTZ_CHECK_DIFF(262, radius_max);
    LDC_EPTZ_CHECK_DIFF(263, hw_mode);
    LDC_EPTZ_CHECK_DIFF(264, in_xc_offset);
    LDC_EPTZ_CHECK_DIFF(265, in_yc_offset);
    LDC_EPTZ_CHECK_DIFF(266, frame_cnt);
    LDC_EPTZ_CHECK_DIFF(267, ldc_eis_split);
    LDC_EPTZ_CHECK_DIFF(268, table_width);
    LDC_EPTZ_CHECK_DIFF(269, xBaseBits);
    LDC_EPTZ_CHECK_DIFF(270, yBaseBits);
    LDC_EPTZ_CHECK_DIFF(271, fov_out_1p);
    LDC_EPTZ_CHECK_DIFF(272, map_width);
    LDC_EPTZ_CHECK_DIFF(273, map_height);
    LDC_EPTZ_CHECK_DIFF(274, square_width);
    LDC_EPTZ_CHECK_DIFF(275, square_height);
    LDC_EPTZ_CHECK_DIFF(276, squar_frame_number);
    LDC_EPTZ_CHECK_DIFF(277, square_size);
    LDC_EPTZ_CHECK_DIFF(278, stereo_detect_en);
    LDC_EPTZ_CHECK_DIFF(279, stereo_calib_en);
    LDC_EPTZ_CHECK_DIFF(280, stereo_calib_op_mode);
    LDC_EPTZ_CHECK_DIFF(281, stereo_rectify_offset_x);
    LDC_EPTZ_CHECK_DIFF(282, stereo_rectify_offset_y);
    LDC_EPTZ_CHECK_DIFF(283, stereo_rectify_offset_rot);
    LDC_EPTZ_CHECK_DIFF(284, isShowing);
    LDC_EPTZ_CHECK_DIFF(285, l0_percentage);
    LDC_EPTZ_CHECK_DIFF(286, ln_percentage);
    LDC_EPTZ_CHECK_DIFF(287, minBlendStart);
    LDC_EPTZ_CHECK_DIFF(288, output_offset_x);
    LDC_EPTZ_CHECK_DIFF(289, output_offset_y);
    LDC_EPTZ_CHECK_DIFF(290, x_resize_ratio);
    LDC_EPTZ_CHECK_DIFF(291, y_resize_ratio);
    LDC_EPTZ_CHECK_DIFF(292, calib_type);
    LDC_EPTZ_CHECK_DIFF(293, screen_width);
    LDC_EPTZ_CHECK_DIFF(294, screen_height);
    LDC_EPTZ_CHECK_DIFF(295, out_x);
    LDC_EPTZ_CHECK_DIFF(296, out_y);
    LDC_EPTZ_CHECK_DIFF(297, crop_en);
    LDC_EPTZ_CHECK_DIFF(298, table_mode);
    LDC_EPTZ_CHECK_DIFF(299, pixel_size);

    {
        mi_eptz_chnattr_t *pChnCfg1 = pcfg1->tconfig_para.ptchnattr;
        mi_eptz_chnattr_t *pChnCfg2 = pcfg2->tconfig_para.ptchnattr;

        if (pChnCfg1->u32CalibPolyBinSize != pChnCfg2->u32CalibPolyBinSize)
        {
            LDC_DEBUG(306, "poly bin has been update");
            return TRUE;
        }

        if (!pChnCfg1->pCalibPolyBinAddr != !pChnCfg2->pCalibPolyBinAddr)
        {
            LDC_DEBUG(312, "poly bin has been update");
            return TRUE;
        }

        if (pChnCfg1->pCalibPolyBinAddr
            && memcmp(pChnCfg1->pCalibPolyBinAddr, pChnCfg2->pCalibPolyBinAddr, pChnCfg1->u32CalibPolyBinSize))
        {
            LDC_DEBUG(317, "poly bin has been update");
            return TRUE;
        }
    }

    LDC_DEBUG(322, " No Need to Construct");
    return FALSE;
}

static inline MI_S32 GetLdcCfgViewNum(mi_LDC_MODE eLdcMode)
{
    MI_U32 u32ViewNum = 0;

    switch (eLdcMode)
    {
        case LDC_MODE_1R:
        case LDC_MODE_1P_CM:
        case LDC_MODE_1P_WM:
        case LDC_MODE_1O:
        case LDC_MODE_1R_WM:
        case LDC_MODE_RSC:
        case LDC_MODE_1P_DM:
        case LDC_MODE_CYLINDER:
        case LDC_MODE_MAP2BIN:
        case LDC_MODE_PERSPECTIVE:
            u32ViewNum = 1;
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_2P_DM:
            u32ViewNum = 2;
            break;
        case LDC_MODE_4R_CM:
        case LDC_MODE_4R_WM:
            u32ViewNum = 4;
            break;
        default:
            DBG_ERR(355, "########### ldc mode %d err \n", eLdcMode);
            break;
    }

    return u32ViewNum;
}

static MI_S32 _MI_LDC_EPTZ_GetViewNum(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr, MI_LDC_IMPL_ViewConfig_t *pstViewCfg,
                                      MI_LDC_IMPL_AlgoParam_t *pstParam)
{
    MI_U32 u32ViewNum = 0;
    mi_eptz_para *pstEptzPara;
    MI_LDC_IMPL_EptzCfgBinHeader_t *pstheader;

    MI_SYS_BUG_ON(368, pstViewCfg == NULL);
    LDC_ENTER(369, "eCfgtype:%d ", pstViewCfg->eCfgType);

    if (pstViewCfg->eCfgType == E_EPTZ_CONFIG_BIN_DEBUG)
    {
        MI_SYS_BUG_ON(373, pstInerChnAttr == NULL);
        pstheader = pstInerChnAttr->stConfigBuf.pVirAddr;
        u32ViewNum = pstheader->u16BinCount;
    }
    else
    {
        pstEptzPara = pstViewCfg->stEptzCfg.pstLibParamList;

        if (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_RSC)
        {
            u32ViewNum = pstParam->u16UserSliceNum ? pstParam->u16UserSliceNum : 1;
        }
        else
        {
            if (pstViewCfg->eCfgType == E_EPTZ_CONFIG_JSON_MULTI_VIEW)
            {
                u32ViewNum = mi_eptz_cjson_get_viewNum(pstViewCfg->stEptzCfg.hcjson);
            }

            if (u32ViewNum == 0)
            {
                u32ViewNum = GetLdcCfgViewNum(pstEptzPara->tconfig_para.ldc_mode);
            }
        }
    }

    LDC_DEBUG(402, "view num %d ", u32ViewNum);

    return u32ViewNum;
}

static MI_S32 _MI_LDC_EPTZ_ReleaseCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewConfig_t *pstViewCfg)
{
    LDC_ENTER(408, "");

    if (!pstViewCfg)
    {
        LDC_FLOW(412, "");
        pstViewCfg = &pstChnInfo->stViewConfig;
    }

    if (pstViewCfg->stEptzCfg.pstLibParamList)
    {
        CamOsMemRelease(pstViewCfg->stEptzCfg.pstLibParamList);
        pstViewCfg->stEptzCfg.pstLibParamList = NULL;
    }

    if (pstViewCfg->stEptzCfg.pstLibChnAttr)
    {
        CamOsMemRelease(pstViewCfg->stEptzCfg.pstLibChnAttr);
        pstViewCfg->stEptzCfg.pstLibChnAttr = NULL;
    }

    if (pstViewCfg->stEptzCfg.hcjson)
    {
        mi_eptz_cjson_free(pstViewCfg->stEptzCfg.hcjson);
        pstViewCfg->stEptzCfg.hcjson = NULL;
    }

    LDC_EXIT(434, "");

    return MI_SUCCESS;
}

static void _MI_LDC_EPTZ_SetLibChnAttr(mi_eptz_chnattr_t *pstEptzChnAttr, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr)
{
    pstEptzChnAttr->pConfigAddr = pstInerChnAttr->stConfigBuf.pVirAddr;
    pstEptzChnAttr->u32ConfigSize = pstInerChnAttr->stConfigBuf.u32BufSize;
    pstEptzChnAttr->pCalibPolyBinAddr = pstInerChnAttr->stCalibInfo.pVirAddr;
    pstEptzChnAttr->u32CalibPolyBinSize = pstInerChnAttr->stCalibInfo.u32BufSize;
    pstEptzChnAttr->pXmapAddr = pstInerChnAttr->stDispMapInfo_X.pVirAddr;
    pstEptzChnAttr->u32XmapSize = pstInerChnAttr->stDispMapInfo_X.u32BufSize;
    pstEptzChnAttr->pYmapAddr = pstInerChnAttr->stDispMapInfo_Y.pVirAddr;
    pstEptzChnAttr->u32YmapSize = pstInerChnAttr->stDispMapInfo_Y.u32BufSize;
}

static inline MI_S32 _MI_LDC_EPTZ_TryParseEptzWithMjson(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                                                        MI_LDC_IMPL_ViewConfig_t *pstViewCfg, MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_S32 s32ViewNum = 0;
    MI_S32 s32Update, index;
    CJSON_HANDLE cjson_handle = NULL;
    mi_eptz_chnattr_t *pstEptzChnAttr = NULL;
    mi_eptz_para *pstEptzParaList = NULL, *pstEptzPara = NULL;

    LDC_ENTER(448, "");

    pstEptzChnAttr = CamOsMemCalloc(1, sizeof(mi_eptz_chnattr_t));
    if (!pstEptzChnAttr)
    {
        DBG_ERR(453, "alloc pstEptzChnAttr buf\n");
        goto exit;
    }

    cjson_handle = mi_eptz_cjson_parse_mulview(pstInerChnAttr->stConfigBuf.pVirAddr);
    if (!cjson_handle)
    {
        LDC_INFO(461, "mi_eptz_cjson_parse_mulview parse failed");
        goto free_chnattr;
    }

    s32Update = mi_eptz_cjson_get_screenUpdate(cjson_handle);
    if (s32Update != TRUE && s32Update != FALSE)
    {
        LDC_INFO(469, "failed to get screenupdate arg");
        goto free_json;
    }

    *pbUpdateScreen = s32Update;

    s32ViewNum = mi_eptz_cjson_get_viewNum(cjson_handle);
    if (s32ViewNum == -1 || s32ViewNum == 0)
    {
        LDC_INFO(478, "invalid view num");
        goto free_json;
    }

    LDC_INFO(483, "view num:%d ", s32ViewNum);
    pstEptzParaList = CamOsMemCalloc(s32ViewNum, sizeof(mi_eptz_para));
    if (!pstEptzParaList)
    {
        DBG_ERR(487, "alloc pstEptzParaList buf\n");
        goto free_json;
    }

    _MI_LDC_EPTZ_SetLibChnAttr(pstEptzChnAttr, pstInerChnAttr);

    for (index = 0; index < s32ViewNum; index++)
    {
        pstEptzPara = &pstEptzParaList[index];

        s32Update = mi_eptz_cjson_get_viewUpdate(cjson_handle, index);
        if (s32Update != TRUE && s32Update != FALSE)
        {
            DBG_ERR(504, "index:%d failed to get viewupdate arg\n", index);
            goto free_json;
        }

        s32Ret = mi_eptz_cjson_fill_eptzPara(cjson_handle, index, &pstEptzPara);
        if (s32Ret != MI_EPTZ_ERR_NONE)
        {
            DBG_ERR(513, "mi_eptz_cjson_fill_eptzPara error: %d, multi view mode no support 2P/4R\n", s32Ret);
            goto free_json;
        }

        pstEptzPara->tconfig_para.ptchnattr = pstEptzChnAttr;
    }

    pstViewCfg->eCfgType = E_EPTZ_CONFIG_JSON_MULTI_VIEW;
    pstViewCfg->stEptzCfg.hcjson = cjson_handle;
    pstViewCfg->stEptzCfg.pstLibChnAttr = pstEptzChnAttr;
    pstViewCfg->stEptzCfg.pstLibParamAddr = NULL;
    pstViewCfg->stEptzCfg.pstLibParamList = pstEptzParaList;

    LDC_EXIT(526, "");

    return MI_SUCCESS;

free_json:
    mi_eptz_cjson_free(cjson_handle);

    if (pstEptzParaList)
    {
        CamOsMemRelease(pstEptzParaList);
    }

free_chnattr:
    CamOsMemRelease(pstEptzChnAttr);

exit:
    LDC_EXIT(542, "");

    return MI_ERR_LDC_FAIL;
}

static inline MI_S32 _MI_LDC_EPTZ_TryParseEptzWithJson(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                                                       MI_LDC_IMPL_ViewConfig_t *pstViewCfg, MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret;
    CJSON_HANDLE cjson_handle = NULL;
    mi_eptz_para *pstEptzPara = NULL;
    mi_eptz_chnattr_t *pstEptzChnAttr = NULL;

    LDC_ENTER(554, "");

    pstEptzChnAttr = CamOsMemCalloc(1, sizeof(mi_eptz_chnattr_t));
    if (!pstEptzChnAttr)
    {
        DBG_ERR(559, "alloc pstEptzChnAttr buf\n");
        goto failed;
    }

    pstEptzPara = CamOsMemCalloc(1, sizeof(mi_eptz_para));
    if (!pstEptzPara)
    {
        DBG_ERR(567, "alloc pstEptzPara buf\n");
        goto failed;
    }

    s32Ret = mi_eptz_cjson_parse(pstInerChnAttr->stConfigBuf.pVirAddr, &pstEptzPara, &cjson_handle);
    if (s32Ret != MI_EPTZ_ERR_NONE)
    {
        LDC_INFO(576, "mi_eptz_cjson_parse");
        goto failed;
    }

    pstViewCfg->eCfgType = E_EPTZ_CONFIG_JSON;
    _MI_LDC_EPTZ_SetLibChnAttr(pstEptzChnAttr, pstInerChnAttr);
    pstEptzPara->tconfig_para.ptchnattr = pstEptzChnAttr;

    pstViewCfg->stEptzCfg.pstLibChnAttr = pstEptzChnAttr;
    pstViewCfg->stEptzCfg.pstLibParamAddr = NULL;
    pstViewCfg->stEptzCfg.pstLibParamList = pstEptzPara;
    *pbUpdateScreen = TRUE;

    LDC_EXIT(593, "");

    return MI_SUCCESS;

failed:
    if (pstEptzPara)
    {
        CamOsMemRelease(pstEptzPara);
    }

    if (pstEptzChnAttr)
    {
        CamOsMemRelease(pstEptzChnAttr);
    }

    LDC_EXIT(606, "");

    return MI_ERR_LDC_FAIL;
}

static inline MI_S32 _MI_LDC_EPTZ_TryParseEptzWithDebugBin(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                                                           MI_LDC_IMPL_ViewConfig_t *pstViewCfg, MI_BOOL *pbUpdateScreen)
{
    MI_S32 index;
    MI_U16 u16BinCount;
    MI_U32 u32BufSize = 0;
    MI_U32 u32TotalSize = pstInerChnAttr->stConfigBuf.u32BufSize;
    MI_LDC_IMPL_EptzCfgBinHeader_t *pstheader = pstInerChnAttr->stConfigBuf.pVirAddr;

    LDC_ENTER(618, "");

    if (u32TotalSize < sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t) || pstheader->u32MagicNumber != LDC_EPTZ_CFG_BIN_MAGIC
        || pstheader->u16BinCount > MI_LDC_MAX_VIEW_NUM)
    {
        return MI_ERR_LDC_FAIL;
    }

    u16BinCount = pstheader->u16BinCount;
    for (index = 0; index < u16BinCount; index++)
    {
        if (u32TotalSize - u32BufSize < sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t))
        {
            return MI_ERR_LDC_FAIL;
        }

        pstheader = (MI_LDC_IMPL_EptzCfgBinHeader_t *)((MI_U8 *)pstInerChnAttr->stConfigBuf.pVirAddr + u32BufSize);

        LDC_DEBUG(629, "header : Magic:0x%x, type:%d, size:%d count:%d, index:%d", pstheader->u32MagicNumber,
                  pstheader->u32BinType, pstheader->u32BufSize, pstheader->u16BinCount, pstheader->u16BinIndex);

        if (pstheader->u32MagicNumber != LDC_EPTZ_CFG_BIN_MAGIC || pstheader->u16BinCount > MI_LDC_MAX_VIEW_NUM)
        {
            return MI_ERR_LDC_FAIL;
        }

        u32BufSize += sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t);
        if (pstheader->u32BufSize > u32TotalSize - u32BufSize
            || (pstheader->u32BinType <= 1 && pstheader->u32BufSize && pstheader->u32BufSize < sizeof(MI_LDC_BIN_Header_t)))
        {
            return MI_ERR_LDC_FAIL;
        }
        u32BufSize += pstheader->u32BufSize;
    }

    if (u32BufSize == pstInerChnAttr->stConfigBuf.u32BufSize
        || u32BufSize == pstInerChnAttr->stConfigBuf.u32BufSize - 1)
    {
        pstViewCfg->eCfgType = E_EPTZ_CONFIG_BIN_DEBUG;
        *pbUpdateScreen = TRUE;

        LDC_EXIT(650, "");

        return MI_SUCCESS;
    }

    LDC_DEBUG(643, "total size:%d %d", u32BufSize, pstInerChnAttr->stConfigBuf.u32BufSize);

    return MI_ERR_LDC_FAIL;
}

static inline MI_S32 _MI_LDC_EPTZ_TryParseEptzWithNormalCfg(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                                                            MI_LDC_IMPL_ViewConfig_t *pstViewCfg,
                                                            MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_eptz_para *pstEptzPara = NULL;
    mi_eptz_chnattr_t *pstEptzChnAttr = NULL;

    LDC_ENTER(662, "");

    pstEptzChnAttr = CamOsMemCalloc(1, sizeof(mi_eptz_chnattr_t));
    if (!pstEptzChnAttr)
    {
        DBG_ERR(667, "alloc pstEptzChnAttr buf\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto exit;
    }

    pstEptzPara = CamOsMemCalloc(1, sizeof(mi_eptz_para));
    if (!pstEptzPara)
    {
        DBG_ERR(675, "alloc pstEptzPara buf\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto failed;
    }

    _MI_LDC_EPTZ_SetLibChnAttr(pstEptzChnAttr, pstInerChnAttr);

    if (pstInerChnAttr->stConfigBuf.u32BufSize < LDC_EPTZ_TEXT_CFG_MAX_SIZE
        && mi_eptz_config_set(pstEptzChnAttr, pstEptzPara) == MI_EPTZ_ERR_NONE)
    {
        pstViewCfg->eCfgType = E_EPTZ_CONFIG_NORMAL;
        LDC_INFO(692, "mode FILE_TYPE_BIN ");
    }
    else
    {
        s32Ret = MI_LDC_IMPL_GetFileSize(pstInerChnAttr->stConfigBuf.pVirAddr);
        if (s32Ret <= 0)
        {
            s32Ret = MI_ERR_LDC_FAIL;
            goto failed;
        }

        s32Ret = mi_eptz_config_parse(pstInerChnAttr->stConfigBuf.pVirAddr, pstEptzPara);
        if (s32Ret != MI_EPTZ_ERR_NONE)
        {
            goto failed;
        }

        LDC_INFO(707, "mode E_EPTZ_CONFIG_FILE_PATH ");
        pstViewCfg->eCfgType = E_EPTZ_CONFIG_FILE_PATH;
    }

    pstViewCfg->stEptzCfg.pstLibChnAttr = pstEptzChnAttr;
    pstViewCfg->stEptzCfg.pstLibParamAddr = NULL;
    pstViewCfg->stEptzCfg.pstLibParamList = pstEptzPara;
    *pbUpdateScreen = TRUE;

    LDC_EXIT(716, "");

    return MI_SUCCESS;

failed:
    if (pstEptzPara)
    {
        CamOsMemRelease(pstEptzPara);
    }

    if (pstEptzChnAttr)
    {
        CamOsMemRelease(pstEptzChnAttr);
    }

exit:
    LDC_EXIT(728, "");

    return s32Ret;
}

static MI_S32 _MI_LDC_EPTZ_ParseCfg(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr, MI_LDC_IMPL_ViewConfig_t *pstViewCfg,
                                    MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_eptz_para *pstEptzPara = NULL;

    MI_SYS_BUG_ON(743, !pstInerChnAttr);

    LDC_ENTER(746, "va:%p sz:%d", pstInerChnAttr->stConfigBuf.pVirAddr, pstInerChnAttr->stConfigBuf.u32BufSize);

    if (!pstInerChnAttr->stConfigBuf.pVirAddr || !pstInerChnAttr->stConfigBuf.u32BufSize)
    {
        DBG_ERR(750, "Invalid Config, va:%p sz:%d\n", pstInerChnAttr->stConfigBuf.pVirAddr,
                pstInerChnAttr->stConfigBuf.u32BufSize);
        return MI_ERR_LDC_FAIL;
    }

    s32Ret = _MI_LDC_EPTZ_TryParseEptzWithMjson(pstInerChnAttr, pstViewCfg, pbUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = _MI_LDC_EPTZ_TryParseEptzWithJson(pstInerChnAttr, pstViewCfg, pbUpdateScreen);
    }

    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = _MI_LDC_EPTZ_TryParseEptzWithDebugBin(pstInerChnAttr, pstViewCfg, pbUpdateScreen);
    }

    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = _MI_LDC_EPTZ_TryParseEptzWithNormalCfg(pstInerChnAttr, pstViewCfg, pbUpdateScreen);
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(786, "confile file read error: %d\n", s32Ret);
        return s32Ret;
    }

    pstEptzPara = pstViewCfg->stEptzCfg.pstLibParamList;
    if (pstEptzPara)
    {
        LDC_FLOW(793, "ldc mode %d chn:%p, para:%p json:%p", pstEptzPara->tconfig_para.ldc_mode,
                 pstViewCfg->stEptzCfg.pstLibChnAttr, pstViewCfg->stEptzCfg.pstLibParamList,
                 pstViewCfg->stEptzCfg.hcjson);

        if (pstEptzPara->tconfig_para.ptchnattr)
        {
            LDC_FLOW(799, "Calib:%p sz:%d ", pstEptzPara->tconfig_para.ptchnattr->pCalibPolyBinAddr,
                     pstEptzPara->tconfig_para.ptchnattr->u32CalibPolyBinSize);
        }
    }

    LDC_EXIT(804, "");

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_EPTZ_DeInitEnv(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewConfig_t *pstViewCfg)
{
    if (!pstViewCfg)
    {
        pstViewCfg = &pstChnInfo->stViewConfig;
    }

    if (pstViewCfg->stEptzCfg.stLibWorkBuf.phyAddr)
    {
        MI_LDC_IMPL_MemFree(pstChnInfo, &pstViewCfg->stEptzCfg.stLibWorkBuf, TRUE);
        pstViewCfg->stEptzCfg.hLib = NULL;
        pstViewCfg->stEptzCfg.pstLibParamAddr = NULL;
        memset(&pstViewCfg->stEptzCfg.stLibWorkBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_EPTZ_PassWorkBuf(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewConfig_t *pstDstViewCfg,
                                              MI_LDC_IMPL_ViewConfig_t *pstSrcViewCfg)
{
    mi_eptz_para *pstEptzPara = NULL;

    LDC_ENTER(829, "");

    if (pstSrcViewCfg->eCfgType == E_EPTZ_CONFIG_BIN_DEBUG)
    {
        _MI_LDC_EPTZ_DeInitEnv(pstChnInfo, pstSrcViewCfg);
        LDC_EXIT(834, "");
        return MI_SUCCESS;
    }

    if (pstDstViewCfg->eCfgType == E_EPTZ_CONFIG_JSON_MULTI_VIEW
        && mi_eptz_cjson_get_screenUpdate(pstDstViewCfg->stEptzCfg.hcjson) == FALSE)
    {
        MI_S32 i, s32ViewNum;

        s32ViewNum = mi_eptz_cjson_get_viewNum(pstDstViewCfg->stEptzCfg.hcjson);
        for (i = 0; i < s32ViewNum; i++)
        {
            if (mi_eptz_cjson_get_viewUpdate(pstDstViewCfg->stEptzCfg.hcjson, i))
            {
                pstEptzPara = &((mi_eptz_para *)pstDstViewCfg->stEptzCfg.pstLibParamList)[i];
                break;
            }
        }
    }
    else
    {
        pstEptzPara = pstDstViewCfg->stEptzCfg.pstLibParamList;
    }

    if (!pstEptzPara || !pstSrcViewCfg->stEptzCfg.pstLibParamAddr
        || _MI_LDC_EPTZ_ViewIsDiff(pstEptzPara, pstSrcViewCfg->stEptzCfg.pstLibParamAddr) == TRUE)
    {
        _MI_LDC_EPTZ_DeInitEnv(pstChnInfo, pstSrcViewCfg);
    }
    else
    {
        pstDstViewCfg->stEptzCfg.hLib = pstSrcViewCfg->stEptzCfg.hLib;
        pstDstViewCfg->stEptzCfg.pstLibParamAddr = pstEptzPara;
        pstDstViewCfg->stEptzCfg.stLibWorkBuf = pstSrcViewCfg->stEptzCfg.stLibWorkBuf;
        memset(&pstSrcViewCfg->stEptzCfg.stLibWorkBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    }

    LDC_EXIT(877, "");

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_EPTZ_InitEnv(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewConfig_t *pstViewCfg,
                                   mi_eptz_para *pstEptzPara)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_MmaBuf_t stLibWorkBuf;
    EPTZ_DEV_HANDLE hEptz;

    memset(&stLibWorkBuf, 0, sizeof(stLibWorkBuf));

    MI_SYS_BUG_ON(892, pstChnInfo == NULL);

    if (!pstViewCfg)
    {
        pstViewCfg = &pstChnInfo->stViewConfig;
    }

    MI_SYS_BUG_ON(899, pstViewCfg == NULL);
    LDC_ENTER(900, "");
    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stEptzInit, FALSE);

    LDC_DEBUG(903, "ldc mode %d ", pstEptzPara->tconfig_para.ldc_mode);

    stLibWorkBuf.u32BufSize = mi_eptz_get_buffer_info(pstEptzPara);

    s32Ret = MI_LDC_IMPL_MemAlloc(pstChnInfo, "ldc-lib-workbuf", &stLibWorkBuf, stLibWorkBuf.u32BufSize, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(910, "buffer allocate error: size %d\n", stLibWorkBuf.u32BufSize);
        return MI_ERR_LDC_NOMEM;
    }

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stEptzInit, TRUE);

    hEptz = mi_eptz_runtime_init(stLibWorkBuf.pVirAddr, stLibWorkBuf.u32BufSize, pstEptzPara);
    if (!hEptz)
    {
        DBG_ERR(918, "EPTZ init error\n");
        _MI_LDC_EPTZ_Debug(pstEptzPara, NULL);
        goto failed;
    }

    pstViewCfg->stEptzCfg.pstLibParamAddr = pstEptzPara;
    pstViewCfg->stEptzCfg.stLibWorkBuf = stLibWorkBuf;
    pstViewCfg->stEptzCfg.hLib = hEptz;
    LDC_FLOW(928, "para:%p wbuf:%p hanle:%p", pstViewCfg->stEptzCfg.pstLibParamAddr,
             pstViewCfg->stEptzCfg.stLibWorkBuf.pVirAddr, pstViewCfg->stEptzCfg.hLib);

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stEptzInit, TRUE);
    LDC_EXIT(932, "");

    return s32Ret;

failed:
    if (stLibWorkBuf.pVirAddr)
    {
        MI_LDC_IMPL_MemFree(pstChnInfo, &stLibWorkBuf, TRUE);
    }

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stEptzInit, TRUE);
    LDC_EXIT(942, "");

    return MI_ERR_LDC_NOMEM;
}

static inline MI_S32 _MI_LDC_EPTZ_LibBinCheck(mi_eptz_para *pstEptzPara, MI_LDC_BIN_Config_t *pstLdcBinBuf)
{
    MI_LDC_BIN_Header_t *pstHeader = &pstLdcBinBuf->stHeader;

    if (!pstLdcBinBuf)
    {
        return MI_ERR_LDC_FAIL;
    }

    LDC_DEBUG(957, "addr:0x%x, mode:%d, viewid:%d, w:%dh:%d", pstLdcBinBuf, pstHeader->stPreHeader.mode,
              pstHeader->u32Id, pstHeader->stLdcInputImage.u16Width, pstHeader->stLdcInputImage.u16Height);

    if (!pstEptzPara)
    {
        return MI_ERR_LDC_FAIL;
    }

    if (pstHeader->stPreHeader.mode != pstEptzPara->tconfig_para.ldc_mode)
    {
        DBG_ERR(967, "Invalid ldc mode: bin:%d para:%d\n", pstHeader->stPreHeader.mode,
                pstEptzPara->tconfig_para.ldc_mode);
        return MI_ERR_LDC_FAIL;
    }

    if (pstHeader->u32Id >= MI_LDC_MAX_VIEW_NUM)
    {
        DBG_ERR(974, "Invalid ldc viewid: %d >= %d\n", pstHeader->u32Id, MI_LDC_MAX_VIEW_NUM);
        return MI_ERR_LDC_FAIL;
    }

    if (pstHeader->stLdcOutputImage.u16StartX != pstEptzPara->tconfig_para.out_x
        || pstHeader->stLdcOutputImage.u16StartY != pstEptzPara->tconfig_para.out_y)
    {
        DBG_ERR(980, "x%d y%d pram:x%d y%d\n", pstHeader->stLdcOutputImage.u16StartX,
                pstHeader->stLdcOutputImage.u16StartY, pstEptzPara->tconfig_para.out_x,
                pstEptzPara->tconfig_para.out_y);
    }

    if (pstHeader->stLdcInputImage.u16Width != pstEptzPara->tconfig_para.in_width
        || pstHeader->stLdcInputImage.u16Height != pstEptzPara->tconfig_para.in_height)
    {
        DBG_ERR(988, "Invalid ldc input w:%dh:%d !=w:%dh:%d\n", pstHeader->stLdcInputImage.u16Width,
                pstHeader->stLdcInputImage.u16Height, pstEptzPara->tconfig_para.in_width,
                pstEptzPara->tconfig_para.in_height);
        return MI_ERR_LDC_FAIL;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_EPTZ_LibarayGeneraBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewConfig_t *pstViewCfg,
                                                   MI_S32 s32ViewIndex, MI_LDC_IMPL_MmaBuf_t *pstBinCfg,
                                                   MI_LDC_IMPL_AlgoParam_t *pstParam)
{
    mi_eptz_err errState;
    MI_S32 s32TotalLen = 0;
    mi_eptz_para *pstEptzPara = pstViewCfg->stEptzCfg.pstLibParamAddr;
    EPTZ_DEV_HANDLE hEptz = pstViewCfg->stEptzCfg.hLib;
    MI_BOOL bUsedCfg = (pstViewCfg->eCfgType == E_EPTZ_CONFIG_NORMAL);

    if (bUsedCfg)
        pstEptzPara->tilt = 60;

    if (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_4R_WM)
    {
        if (bUsedCfg)
            pstEptzPara->tilt = 60;
    }

    if (bUsedCfg)
        pstEptzPara->zoom = 150.0;

    pstEptzPara->view_index = s32ViewIndex;

    switch (pstEptzPara->tconfig_para.ldc_mode)
    {
        case LDC_MODE_4R_CM:
            if (bUsedCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = -50;
                pstEptzPara->rotate = 0;
                pstEptzPara->zoom = 150.0;
                pstEptzPara->out_rot = 0;
            }
            break;
        case LDC_MODE_1R:
            if (bUsedCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->rotate = 0;
                pstEptzPara->zoom = 150.0;
                pstEptzPara->out_rot = 0;
            }
            break;
        case LDC_MODE_4R_WM:
        case LDC_MODE_1R_WM:
            if (bUsedCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 50;
                pstEptzPara->rotate = 0;
                pstEptzPara->zoom = 150.0;
                pstEptzPara->out_rot = 0;
            }
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            if (bUsedCfg)
            {
                pstEptzPara->r_inside = 10;
                pstEptzPara->r_outside = 550;
                pstEptzPara->theta_start = 0;
                pstEptzPara->theta_end = 360;
            }
            break;
        case LDC_MODE_1P_WM:
            if (bUsedCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->zoom_h = 100;
                pstEptzPara->zoom_v = 100;
                pstEptzPara->fc = 1.0;
            }
            break;
        case LDC_MODE_CYLINDER:
            if (bUsedCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->zoom_h = 100;
                pstEptzPara->zoom_v = 100;
            }
            break;
        case LDC_MODE_MAP2BIN:
            if (!pstEptzPara->tconfig_para.ptchnattr->pXmapAddr || !pstEptzPara->tconfig_para.ptchnattr->pYmapAddr)
            {
                DBG_ERR(1361, "ldc mode %d needs both displacement maps\n", pstEptzPara->tconfig_para.ldc_mode);
                return MI_ERR_LDC_ILLEGAL_PARAM;
            }
            break;
        case LDC_MODE_1O:
        case LDC_MODE_PERSPECTIVE:
            break;
        case LDC_MODE_RSC:
        {
            mi_eptz_blk *pstRscRegion;
            MI_S32 s32SliceHight;
            MI_S32 *s32Matrix;
            MI_S32 *ps32MaTrix;

            s32SliceHight = (pstEptzPara->tconfig_para.out_height
                             / (pstParam->u16UserSliceNum ? pstParam->u16UserSliceNum : 1) + 1) / 2 * 2;
            s32Matrix = (MI_S32 *)pstEptzPara->m33;

            if (bUsedCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->rotate = 0;
                pstEptzPara->out_rot = 0;
                pstEptzPara->zoom = 135.0;
            }

            pstRscRegion = &pstEptzPara->rsc_region;
            pstRscRegion->x = 0;
            pstRscRegion->y = s32SliceHight * s32ViewIndex;
            pstRscRegion->w = pstEptzPara->tconfig_para.out_width;
            pstRscRegion->h = s32SliceHight;
            pstEptzPara->tconfig_para.out_x = 0;
            pstEptzPara->tconfig_para.out_y = pstRscRegion->y;

            ps32MaTrix = &pstParam->as32Projection3x3Matrix[s32ViewIndex * 9];
            ps32MaTrix[0] = s32Matrix[0];
            ps32MaTrix[1] = s32Matrix[1];
            ps32MaTrix[2] = s32Matrix[2];
            ps32MaTrix[3] = s32Matrix[3];
            ps32MaTrix[4] = s32Matrix[4];
            ps32MaTrix[5] = s32Matrix[5];
            ps32MaTrix[6] = s32Matrix[6];
            ps32MaTrix[7] = s32Matrix[7];
            ps32MaTrix[8] = s32Matrix[8];

            LDC_DEBUG(1151, "rsc viewId:%2d region:x:%-4d y:%-4d  w:%-4d  h:%-4d", s32ViewIndex, pstRscRegion->x,
                      pstRscRegion->y, pstRscRegion->w, pstRscRegion->h);
            LDC_DEBUG(1153, "matrix:0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x", s32Matrix[0],
                      s32Matrix[1], s32Matrix[2], s32Matrix[3], s32Matrix[4], s32Matrix[5], s32Matrix[6],
                      s32Matrix[7], s32Matrix[8]);
        }
        break;
        default:
            DBG_ERR(1161, "********************err ldc mode %d \n", pstEptzPara->tconfig_para.ldc_mode);
            return MI_ERR_LDC_FAIL;
    }

    LDC_FLOW(1165, "handle:%p, para:%p", hEptz, pstEptzPara);
    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stOneBincalcSize, FALSE);
    errState = mi_eptz_runtime_bin_size(hEptz, pstEptzPara, &s32TotalLen);
    if (errState != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR(1170, "[MI EPTZ ERR] =  %d !! \n", errState);
        _MI_LDC_EPTZ_Debug(pstEptzPara, NULL);
        return errState;
    }
    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stOneBincalcSize, TRUE);

    errState = MI_LDC_IMPL_MemAlloc(pstChnInfo, "ldc-loadbin", pstBinCfg, s32TotalLen, TRUE);
    if (errState != MI_SUCCESS)
    {
        DBG_ERR(1178, "[MI EPTZ ERR] =  %d !! \n", errState);
        return errState;
    }

    LDC_FLOW(1182, "bin_gen view :%d ", pstEptzPara->view_index);

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stOneBinGenTime, FALSE);
    s32TotalLen = pstBinCfg->u32BufSize;
    errState = mi_eptz_runtime_bin_gen(hEptz, &pstBinCfg->pVirAddr, &s32TotalLen);
    if (errState != MI_EPTZ_ERR_NONE || _MI_LDC_EPTZ_LibBinCheck(pstEptzPara, pstBinCfg->pVirAddr) != MI_SUCCESS)
    {
        DBG_ERR(1189, "[MI EPTZ ERR] =  %d !! \n", errState);
        goto failed;
    }
    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stOneBinGenTime, TRUE);

    return MI_SUCCESS;

failed:
    if (pstBinCfg->phyAddr)
    {
        MI_LDC_IMPL_MemFree(pstChnInfo, pstBinCfg, TRUE);
        memset(pstBinCfg, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    }

    _MI_LDC_EPTZ_Debug(pstEptzPara, NULL);

    return MI_ERR_LDC_FAIL;
}

static MI_S32 _MI_LDC_EPTZ_LibarayFreeBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBinCfg)
{
    if (pstBinCfg->phyAddr)
    {
        MI_LDC_IMPL_MemFree(pstChnInfo, pstBinCfg, TRUE);
    }
    memset(pstBinCfg, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_EPTZ_GenViewBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                                             MI_LDC_IMPL_ViewConfig_t *pstViewCfg, MI_LDC_IMPL_AlgoParam_t *pstParam,
                                             MI_U32 u32ViewIndex, MI_LDC_IMPL_MmaBuf_t *pstCfgs, MI_BOOL bUpdate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Index, s32ViewNum;
    mi_eptz_para *pstEptzPara;

    LDC_FLOW(1226, "Cfg:%d", pstViewCfg->eCfgType);

    if (pstViewCfg->eCfgType == E_EPTZ_CONFIG_BIN_DEBUG)
    {
        MI_U32 u32BinOffset = 0;
        MI_LDC_BIN_Header_t *pstBinHeader;
        MI_LDC_IMPL_EptzCfgBinHeader_t *pstheader;

        s32ViewNum = ((MI_LDC_IMPL_EptzCfgBinHeader_t *)pstInerChnAttr->stConfigBuf.pVirAddr)->u16BinCount;

        for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
        {
            pstheader = (MI_LDC_IMPL_EptzCfgBinHeader_t *)((MI_U8 *)pstInerChnAttr->stConfigBuf.pVirAddr + u32BinOffset);

            LDC_DEBUG(1239, "header : Magic:0x%x, type:%d, size:%d count:%d, index:%d", pstheader->u32MagicNumber,
                      pstheader->u16BinIndex);

            if (pstheader->u32BinType <= 1 && pstheader->u32BufSize)
            {
                pstBinHeader = (MI_LDC_BIN_Header_t *)(pstheader + 1);

                MI_LDC_EPTZ_BinDebug((MI_LDC_BIN_Config_t *)pstBinHeader, pstheader->u32BufSize, NULL);
                if (pstBinHeader->u32Id == u32ViewIndex)
                {
                    s32Ret = MI_LDC_IMPL_MemAlloc(pstChnInfo, "ldc-loadbin", pstCfgs, pstheader->u32BufSize, TRUE);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(1251, "[MI EPTZ ERR] =  %d !! \n", s32Ret);
                        return MI_ERR_LDC_NOMEM;
                    }

                    memcpy(pstCfgs->pVirAddr, pstBinHeader, pstheader->u32BufSize);
                    LDC_FLOW(1257, "exit, va:%p pa:%llx ", pstCfgs->pVirAddr, pstCfgs->phyAddr);
                    return s32Ret;
                }
            }

            u32BinOffset += pstheader->u32BufSize + sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t);
        }

        LDC_FLOW(1263, "exit");
        return MI_ERR_LDC_FAIL;
    }
    else if (pstViewCfg->eCfgType == E_EPTZ_CONFIG_JSON_MULTI_VIEW)
    {
        if ((mi_eptz_cjson_get_screenUpdate(pstViewCfg->stEptzCfg.hcjson)
             | mi_eptz_cjson_get_viewUpdate(pstViewCfg->stEptzCfg.hcjson, u32ViewIndex))
            != TRUE)
        {
            LDC_INFO(1277, "ldc no need to update");
            return MI_ERR_LDC_BUSY;
        }

        pstEptzPara = &((mi_eptz_para *)pstViewCfg->stEptzCfg.pstLibParamList)[u32ViewIndex];
    }
    else
    {
        pstEptzPara = pstViewCfg->stEptzCfg.pstLibParamList;
    }

    if (pstViewCfg->stEptzCfg.stLibWorkBuf.pVirAddr)
    {
        if (_MI_LDC_EPTZ_ViewIsDiff(pstViewCfg->stEptzCfg.pstLibParamAddr, pstEptzPara) == TRUE)
        {
            _MI_LDC_EPTZ_DeInitEnv(pstChnInfo, pstViewCfg);
            s32Ret = _MI_LDC_EPTZ_InitEnv(pstChnInfo, pstViewCfg, pstEptzPara);
        }
        else
        {
            pstViewCfg->stEptzCfg.pstLibParamAddr = pstEptzPara;
        }
    }
    else
    {
        s32Ret = _MI_LDC_EPTZ_InitEnv(pstChnInfo, pstViewCfg, pstEptzPara);
    }

    if (s32Ret != MI_SUCCESS && s32Ret != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR(1309, "failed to Init Eptz\n");
        goto exit;
    }

    s32Ret = _MI_LDC_EPTZ_LibarayGeneraBin(pstChnInfo, pstViewCfg, u32ViewIndex, pstCfgs, pstParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1316, "Genera lib err\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto exit;
    }

    LDC_EXIT(1320, "");

    return MI_SUCCESS;

exit:
    LDC_EXIT(1324, "");

    return s32Ret;
}

MI_S32 MI_LDC_EPTZ_GetBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                          MI_LDC_IMPL_ViewConfig_t *pstViewCfg, MI_LDC_IMPL_AlgoParam_t *pstParam,
                          MI_LDC_IMPL_MmaBuf_t **ppstCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Index;
    MI_S32 s32ViewNum = 0;
    MI_S32 s32Array = 0;
    MI_LDC_IMPL_MmaBuf_t *pstTmpCfgs = NULL;

    LDC_ENTER(1342, "");

    MI_SYS_BUG_ON(1344, pstChnInfo == NULL);

    if (!pstInerChnAttr)
    {
        LDC_FLOW(1348, "use channel default attr");
        pstInerChnAttr = &pstChnInfo->stInternalChnAttr;
    }

    if (!pstViewCfg)
    {
        LDC_FLOW(1354, "use channel default view cfg");
        pstViewCfg = &pstChnInfo->stViewConfig;
    }

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stBinGenTotalTime, FALSE);
    s32ViewNum = _MI_LDC_EPTZ_GetViewNum(pstInerChnAttr, pstViewCfg, pstParam);
    if (s32ViewNum <= 0 || s32ViewNum > MI_LDC_MAX_VIEW_NUM)
    {
        DBG_ERR(1370, "invalid view num %d\n", s32ViewNum);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstTmpCfgs = CamOsMemCalloc(s32ViewNum, sizeof(MI_LDC_IMPL_MmaBuf_t));
    if (!pstTmpCfgs)
        return MI_ERR_LDC_NOMEM;
    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        s32Ret = _MI_LDC_EPTZ_GenViewBin(pstChnInfo, pstInerChnAttr, pstViewCfg, pstParam, s32Index,
                                         &pstTmpCfgs[s32Array], TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            if (s32Ret == MI_ERR_LDC_BUSY)
            {
                continue;
            }
            goto exit;
        }

        LDC_INFO(1380, "bin:0x%x 0x%x 0x%x 0x%x", ((MI_U8 *)pstTmpCfgs[s32Array].pVirAddr)[0],
                 ((MI_U8 *)pstTmpCfgs[s32Array].pVirAddr)[1], ((MI_U8 *)pstTmpCfgs[s32Array].pVirAddr)[2],
                 ((MI_U8 *)pstTmpCfgs[s32Array].pVirAddr)[3]);
        LDC_INFO(1383, "succeed in getbin: viewid:%d s32Array:%d va:%p pa:%lx", s32Index, s32Array,
                 pstTmpCfgs[s32Array].pVirAddr, pstTmpCfgs[s32Array].phyAddr);
        s32Array++;
    }
    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stBinGenTotalTime, TRUE);

    *ppstCfg = pstTmpCfgs;
    pstParam->u16UserSliceNum = s32Array;
    LDC_EXIT(1391, "valid view num:%d ", pstParam->u16UserSliceNum);
    return MI_SUCCESS;

exit:
    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        _MI_LDC_EPTZ_LibarayFreeBin(pstChnInfo, &pstTmpCfgs[s32Index]);
    }

    if (pstTmpCfgs)
    {
        CamOsMemRelease(pstTmpCfgs);
    }

    LDC_EXIT(1403, "");

    return s32Ret;
}

MI_S32 MI_LDC_EPTZ_PutBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t **ppstCfg, MI_S32 s32CfgNum)
{
    MI_S32 s32Index;
    MI_S32 s32ViewNum = s32CfgNum;
    MI_LDC_IMPL_MmaBuf_t *stCfg;

    if (!pstChnInfo || !ppstCfg || !*ppstCfg)
    {
        return MI_SUCCESS;
    }

    stCfg = *ppstCfg;
    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        _MI_LDC_EPTZ_LibarayFreeBin(pstChnInfo, &stCfg[s32Index]);
    }

    CamOsMemRelease(*ppstCfg);
    *ppstCfg = NULL;

    return MI_SUCCESS;
}

MI_S32 MI_LDC_EPTZ_FreeCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    LDC_ENTER(1438, "");

    MI_SYS_BUG_ON(1440, pstChnInfo == NULL);

    _MI_LDC_EPTZ_DeInitEnv(pstChnInfo, NULL);
    _MI_LDC_EPTZ_ReleaseCfg(pstChnInfo, NULL);

    LDC_EXIT(1445, "");

    return MI_SUCCESS;
}

MI_S32 MI_LDC_EPTZ_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr,
                             MI_LDC_IMPL_AlgoParam_t *pstParam, MI_LDC_IMPL_MmaBuf_t **ppstCfg, MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ViewConfig_t stViewCfg;

    memset(&stViewCfg, 0, sizeof(stViewCfg));

    s32Ret = _MI_LDC_EPTZ_ParseCfg(pstInerChnAttr, &stViewCfg, pbUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_EXIT(1471, "");
        return s32Ret;
    }

    LDC_INFO(1475, "eCfgtype:%d ", stViewCfg.eCfgType);

    if (stViewCfg.eCfgType != E_EPTZ_CONFIG_BIN_DEBUG && pstChnInfo->stViewConfig.stEptzCfg.stLibWorkBuf.phyAddr)
    {
        _MI_LDC_EPTZ_PassWorkBuf(pstChnInfo, &stViewCfg, &pstChnInfo->stViewConfig);
    }

    s32Ret = MI_LDC_EPTZ_GetBin(pstChnInfo, pstInerChnAttr, &stViewCfg, pstParam, ppstCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1494, "GetBin err\n");
        goto failed;
    }

    _MI_LDC_EPTZ_ReleaseCfg(pstChnInfo, NULL);
    pstChnInfo->stViewConfig = stViewCfg;
    LDC_EXIT(1503, "eCfgtype:%d ", pstChnInfo->stViewConfig.eCfgType);

    return s32Ret;

failed:
    _MI_LDC_EPTZ_DeInitEnv(pstChnInfo, &stViewCfg);
    _MI_LDC_EPTZ_ReleaseCfg(pstChnInfo, &stViewCfg);
    LDC_EXIT(1509, "");

    return s32Ret;
}
