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
#include "mi_eptz_impl.h"

#define LDC_EPTZ_CFG_BIN_MAGIC 0x66666666

static MI_S32 ftol(float f)
{
    MI_S32 a = *(MI_S32 *)&f;
    MI_S32 sign = a >> 31;
    MI_S32 exponent = (a >> 23) & 0xff;
    MI_S32 r = (MI_S32)((((MI_U32)(a & 0x7fffff) | 0x800000) << 8) >> (158 - exponent));

    r = (r ^ sign) - sign;
    if (exponent < 127)
        return 0;
    return r;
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
            PRINT("%");                                                                                             \
        }                                                                                                           \
    } while (0)

void mi_ldc_bin_Debug(const MI_LDC_BIN_Config_t *pLdcbin, MI_S32 s32Size, MI_SYS_DEBUG_HANDLE_t *handle)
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
        PRINT("\tr_inside:%d r_outside:%d\n", pstEptzPara->r_inside, pstEptzPara->r_outside);                         \
        PRINT("\ttheta_start:%d theta_end:%d\n", pstEptzPara->theta_start, pstEptzPara->theta_end);                   \
        PRINT("\tfov_out:%d\n", pstEptzPara->fov_out);                                                              \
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

void mi_ldc_eptz_Debug(mi_eptz_para *pstEptzPara, MI_SYS_DEBUG_HANDLE_t *handle)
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

void *mi_ldc_AllocEptzCfg(void *pConfigAddr, MI_U32 u32ConfigSize)
{
    void *pCfg = NULL;

    if (!pConfigAddr || !u32ConfigSize)
    {
        DBG_ERR(231, "Invalid 0x%x 0x%x %d \n", pConfigAddr, u32ConfigSize);
        return NULL;
    }

    pCfg = CamOsMemAlloc(u32ConfigSize);
    if (pCfg)
        mi_ldc_Memcpy(pCfg, pConfigAddr, u32ConfigSize);

    return pCfg;
}

void mi_ldc_FreeEptzCfg(void *pConfigAddr, MI_U32 u32ConfigSize)
{
    if (pConfigAddr)
        CamOsMemRelease(pConfigAddr);
}

MI_S32 mi_ldc_eptz_getAlignInfo(mi_eptz_para *pstEptzPara, MI_U16 *pu16AlignW, MI_U16 *pu16AlignH)
{
    if (!pstEptzPara || !pstEptzPara->tconfig_para.in_width || !pstEptzPara->tconfig_para.in_height)
    {
        *pu16AlignW = 32;
        *pu16AlignH = 16;
        goto exit;
    }

    if (pstEptzPara->tconfig_para.ldc_eis_split)
    {
        *pu16AlignW = 1;
        *pu16AlignH = 1;
        goto exit;
    }

    switch (pstEptzPara->tconfig_para.table_mode)
    {
        case TABLE_MODE_42x32_GRID:
            if (pstEptzPara->tconfig_para.grid_size != 16 && pstEptzPara->tconfig_para.grid_size != 32
                && pstEptzPara->tconfig_para.grid_size_h != 16 && pstEptzPara->tconfig_para.grid_size_h != 32)
            {
                DBG_ERR(286, "Invalid grid size:%d %d\n", pstEptzPara->tconfig_para.grid_size,
                        pstEptzPara->tconfig_para.grid_size_h);
                return -1;
            }
            *pu16AlignW = pstEptzPara->tconfig_para.grid_size;
            *pu16AlignH = pstEptzPara->tconfig_para.grid_size_h;
            break;
        case TABLE_MODE_PER_PIXELS:
            *pu16AlignW = 1;
            *pu16AlignH = 1;
            break;
        case TABLE_MODE_PER_2_PIXELS:
            *pu16AlignW = 2;
            *pu16AlignH = 2;
            break;
        case TABLE_MODE_PER_4_PIXELS:
            *pu16AlignW = 4;
            *pu16AlignH = 4;
            break;
        case TABLE_MODE_PER_8_PIXELS:
            *pu16AlignW = 8;
            *pu16AlignH = 8;
            break;
        case TABLE_MODE_PER_16_PIXELS:
            *pu16AlignW = 16;
            *pu16AlignH = 16;
            break;
        case TABLE_MODE_PER_32_PIXELS:
            *pu16AlignW = 32;
            *pu16AlignH = 32;
            break;
        case TABLE_MODE_PER_64_PIXELS:
            *pu16AlignW = 64;
            *pu16AlignH = 64;
            break;
        default:
            DBG_ERR(323, "Invalid Table Mode:%d \n", pstEptzPara->tconfig_para.table_mode);
            return -1;
    }

exit:
    LDC_INFO(327, "get align info : %d %d", *pu16AlignW, *pu16AlignH);

    return MI_SUCCESS;
}

MI_BOOL mi_ldc_eptz_need_construct(mi_eptz_para *pstOldPara, mi_eptz_para *pstNewPara)
{
    if (pstOldPara->tconfig_para.ldc_mode != pstNewPara->tconfig_para.ldc_mode
        || pstOldPara->tconfig_para.out_width != pstNewPara->tconfig_para.out_width
        || pstOldPara->tconfig_para.out_height != pstNewPara->tconfig_para.out_height)
        return TRUE;

    return FALSE;
}

MI_S32 mi_ldc_eptz_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_LDC_IMPL_ViewConfig_t *pstViewCfg = &pstChnInfo->stViewConfig;

    MI_SYS_BUG_ON(542, pstChnInfo==NULL);

    if (pstViewCfg->pstEptzChnAttr)
    {
        CamOsMemRelease(pstViewCfg->pstEptzChnAttr);
        pstViewCfg->pstEptzChnAttr = NULL;
    }

    if (pstViewCfg->pstEptzPara)
    {
        CamOsMemRelease(pstViewCfg->pstEptzPara);
        pstViewCfg->pstEptzPara = NULL;
    }

    if (pstViewCfg->stLibWorkBuf.pVirAddr)
    {
        mi_Ldc_MiSysMemFree(pstChnInfo, pstViewCfg->stLibWorkBuf.pVirAddr,
                            pstViewCfg->stLibWorkBuf.phyAddr,
                            pstViewCfg->stLibWorkBuf.u32BufSize, TRUE);
        pstViewCfg->stLibWorkBuf.pVirAddr = NULL;
        pstViewCfg->stLibWorkBuf.phyAddr = 0;
        pstViewCfg->stLibWorkBuf.u32BufSize = 0;
    }

    pstViewCfg->hEptz = NULL;
    pstViewCfg->hcjson = NULL;

    return MI_SUCCESS;
}

MI_S32 mi_ldc_eptz_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_eptz_err errState;
    MI_U8 u8Index;
    MI_U32 u32BufSize;
    EPTZ_DEV_HANDLE hEptz;
    CJSON_HANDLE cjson_handle;
    mi_eptz_para *psteptz_para;
    mi_eptz_chnattr_t *pstEptzChnAttr;
    MI_LDC_IMPL_EptzCfgBinHeader_t *pstheader;
    MI_LDC_IMPL_MmaBuf_t stLibWorkBuf;
    MI_LDC_IMPL_ViewConfig_t *pstViewCfg = &pstChnInfo->stViewConfig;

    memset(&stLibWorkBuf, 0, sizeof(stLibWorkBuf));
    psteptz_para = NULL;

    MI_SYS_BUG_ON(353, pstChnInfo==NULL);
    LDC_ENTER(354, "");
    if (!pstChnInfo->stChnAttr.pConfigAddr)
    {
        DBG_ERR(355, "the channel has no configuration\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    mi_ldc_trace_time(&pstChnInfo->stDebug.stEptzInit, FALSE);

    psteptz_para = CamOsMemAlloc(sizeof(mi_eptz_para));
    if (!psteptz_para)
    {
        DBG_ERR(362, "failed: %s: alloc psteptz_para buf\n", __func__);
        s32Ret = MI_ERR_LDC_FAIL;
        goto exit;
    }
    memset(psteptz_para, 0, sizeof(mi_eptz_para));

    pstEptzChnAttr = CamOsMemAlloc(sizeof(mi_eptz_chnattr_t));
    if (!pstEptzChnAttr)
    {
        DBG_ERR(371, "failed: %s: alloc pstEptzChnAttr buf\n", __func__);
        s32Ret = MI_ERR_LDC_FAIL;
        goto exit;
    }

    pstViewCfg->eCfgType = E_EPTZ_CONFIG_JSON;
    cjson_handle = NULL;
    errState = mi_eptz_cjson_parse(pstChnInfo->stChnAttr.pConfigAddr, &psteptz_para, &cjson_handle);
    if (errState == MI_EPTZ_ERR_NONE)
    {
        pstEptzChnAttr->pConfigAddr = pstChnInfo->stChnAttr.pConfigAddr;
        pstEptzChnAttr->u32ConfigSize = pstChnInfo->stChnAttr.u32ConfigSize;
        pstEptzChnAttr->pCalibPolyBinAddr = pstChnInfo->stChnAttr.stCalibInfo.pCalibPolyBinAddr;
        pstEptzChnAttr->u32CalibPolyBinSize = pstChnInfo->stChnAttr.stCalibInfo.u32CalibPolyBinSize;
        psteptz_para->tconfig_para.ptchnattr = pstEptzChnAttr;
    }
    else
    {
        pstheader = pstChnInfo->stChnAttr.pConfigAddr;
        LDC_INFO(402, "json buf parse failed, change mode to  E_EPTZ_CONFIG_BIN_DEBUG\n");
        if (pstChnInfo->stChnAttr.u32ConfigSize >= sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t)
            && pstheader->u32MagicNumber == LDC_EPTZ_CFG_BIN_MAGIC && pstheader->u16BinCount <= MI_LDC_MAX_VIEW_NUM)
        {
            u32BufSize = 0;
            for (u8Index = 0; u8Index < pstheader->u16BinCount; u8Index++)
            {
                if (u32BufSize > pstChnInfo->stChnAttr.u32ConfigSize - sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t))
                    break;
                pstheader = (MI_LDC_IMPL_EptzCfgBinHeader_t *)((MI_U8 *)pstChnInfo->stChnAttr.pConfigAddr + u32BufSize);
                LDC_DEBUG(412, "header : Magic:0x%x, type:%d, size:%d count:%d, index:%d\n", pstheader->u32MagicNumber,
                          pstheader->u32BinType, pstheader->u32BufSize, pstheader->u16BinCount, pstheader->u16BinIndex);
                if (pstheader->u32MagicNumber != LDC_EPTZ_CFG_BIN_MAGIC || pstheader->u16BinCount > MI_LDC_MAX_VIEW_NUM)
                    break;
                u32BufSize += pstheader->u32BufSize + sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t);
            }

            if (pstChnInfo->stChnAttr.u32ConfigSize == u32BufSize)
            {
                pstViewCfg->eCfgType = E_EPTZ_CONFIG_BIN_DEBUG;
                s32Ret = MI_SUCCESS;
                goto free_attr;
            }
            LDC_DEBUG(429, "total size:%d %d\n", u32BufSize, pstChnInfo->stChnAttr.u32ConfigSize);
        }

        pstViewCfg->eCfgType = E_EPTZ_CONFIG_NORMAL;
        LDC_INFO(442, "no bin files, change mode to FILE_TYPE_BIN \n");
        pstEptzChnAttr->pConfigAddr = pstChnInfo->stChnAttr.pConfigAddr;
        pstEptzChnAttr->u32ConfigSize = pstChnInfo->stChnAttr.u32ConfigSize;
        pstEptzChnAttr->pCalibPolyBinAddr = pstChnInfo->stChnAttr.stCalibInfo.pCalibPolyBinAddr;
        pstEptzChnAttr->u32CalibPolyBinSize = pstChnInfo->stChnAttr.stCalibInfo.u32CalibPolyBinSize;
        errState = mi_eptz_config_set(pstEptzChnAttr, psteptz_para);
        if (errState != MI_EPTZ_ERR_NONE)
        {
            s32Ret = LDC_DBG_DEBUGGetFileSize(pstChnInfo->stChnAttr.pConfigAddr);
            if (s32Ret > 0)
            {
                LDC_INFO(461, "cfg buf parse failed, change mode to E_EPTZ_CONFIG_FILE_PATH \n");
                pstViewCfg->eCfgType = E_EPTZ_CONFIG_FILE_PATH;
                errState = mi_eptz_config_parse(pstChnInfo->stChnAttr.pConfigAddr, psteptz_para);
            }

            if (errState != MI_EPTZ_ERR_NONE)
            {
                pstViewCfg->eCfgType = E_EPTZ_CONFIG_MIN;
                DBG_ERR(470, "confile file read error: %d\n", errState);
                goto free_attr;
            }
        }
    }

    if (pstViewCfg->stLibWorkBuf.pVirAddr)
    {
        if (!mi_ldc_eptz_need_construct(pstViewCfg->pstEptzPara, psteptz_para))
            goto free_attr;
        mi_ldc_eptz_DeInit(pstChnInfo);
    }

    LDC_DEBUG(486, "ldc mode %d ", psteptz_para->tconfig_para.ldc_mode);

    stLibWorkBuf.u32BufSize = mi_eptz_get_buffer_info(psteptz_para);
    s32Ret = mi_Ldc_MiSysMemAlloc(pstChnInfo, "ldc-lib-workbuf", &stLibWorkBuf.pVirAddr, &stLibWorkBuf.phyAddr,
                                  stLibWorkBuf.u32BufSize, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(495, "buffer allocate error: size %d\n", stLibWorkBuf.u32BufSize);
        s32Ret = MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
        goto free_attr;
    }

    hEptz = mi_eptz_runtime_init(stLibWorkBuf.pVirAddr, stLibWorkBuf.u32BufSize, psteptz_para);
    if (!hEptz)
    {
        DBG_ERR(503, "EPTZ init error\n");
        s32Ret = MI_EPTZ_ERR_NOT_INIT;
        mi_ldc_eptz_Debug(psteptz_para, NULL);
        goto free_attr;
    }

    pstViewCfg->pstEptzChnAttr = pstEptzChnAttr;
    pstViewCfg->pstEptzPara = psteptz_para;
    pstViewCfg->stLibWorkBuf = stLibWorkBuf;
    pstViewCfg->hEptz = hEptz;
    pstViewCfg->hcjson = NULL;
    mi_ldc_trace_time(&pstChnInfo->stDebug.stEptzInit, TRUE);
    LDC_EXIT(516, "");

    return s32Ret;

free_attr:
    CamOsMemRelease(pstEptzChnAttr);
exit:
    if (psteptz_para)
        CamOsMemRelease(psteptz_para);
    if (stLibWorkBuf.pVirAddr)
        mi_Ldc_MiSysMemFree(pstChnInfo, stLibWorkBuf.pVirAddr, stLibWorkBuf.phyAddr, stLibWorkBuf.u32BufSize, TRUE);
    mi_ldc_trace_time(&pstChnInfo->stDebug.stEptzInit, TRUE);
    LDC_EXIT(529, "");

    return s32Ret;
}

MI_S32 mi_ldc_eptz_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    return mi_ldc_eptz_Init(pstChnInfo);
}

MI_S32 _mi_ldc_LibBin_Check(mi_eptz_para *pstEptzPara, MI_LDC_BIN_Config_t *pstLdcBinBuf)
{
    if (!pstLdcBinBuf)
        return -1;

    LDC_DEBUG(585, "addr:0x%x, mode:%d, viewid:%d, w:%dh:%d\n", pstLdcBinBuf, pstLdcBinBuf->stHeader.stPreHeader.mode,
              pstLdcBinBuf->stHeader.u32Id, pstLdcBinBuf->stHeader.stLdcInputImage.u16Width,
              pstLdcBinBuf->stHeader.stLdcInputImage.u16Height);

    if (!pstEptzPara)
        return -1;

    if (pstLdcBinBuf->stHeader.stPreHeader.mode != pstEptzPara->tconfig_para.ldc_mode)
    {
        DBG_ERR(597, "Invalid ldc mode: bin:%d para:%d\n\n", pstLdcBinBuf->stHeader.stPreHeader.mode,
                pstEptzPara->tconfig_para.ldc_mode);
        return -1;
    }

    if (pstLdcBinBuf->stHeader.u32Id >= MI_LDC_MAX_VIEW_NUM)
    {
        DBG_ERR(605, "Invalid ldc viewid: %d >= %d\n\n", pstLdcBinBuf->stHeader.u32Id, MI_LDC_MAX_VIEW_NUM);
        return -1;
    }

    if (pstLdcBinBuf->stHeader.stLdcInputImage.u16Width != pstEptzPara->tconfig_para.in_width
        || pstLdcBinBuf->stHeader.stLdcInputImage.u16Height != pstEptzPara->tconfig_para.in_height)
    {
        DBG_ERR(614, "Invalid ldc input w:%dh:%d !=w:%dh:%d\n\n", pstLdcBinBuf->stHeader.stLdcInputImage.u16Width,
                pstLdcBinBuf->stHeader.stLdcInputImage.u16Height, pstEptzPara->tconfig_para.in_width,
                pstEptzPara->tconfig_para.in_height);
        return -1;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _mi_ldc_Libaray_GeneraBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U32 u32ViewIndex,
                                               MI_LDC_IMPL_AlgoParam_t *pstParam, MI_LDC_Config_t *pstBinCfg)
{
    mi_eptz_err errState;
    void *pBinBuf = NULL;
    MI_S32 s32TotalLen = 0;
    mi_eptz_para *pstEptzPara = pstChnInfo->stViewConfig.pstEptzPara;
    EPTZ_DEV_HANDLE hEptz = pstChnInfo->stViewConfig.hEptz;
    MI_BOOL bDefaultCfg = (pstChnInfo->stViewConfig.eCfgType != E_EPTZ_CONFIG_JSON);

    if (bDefaultCfg)
        pstEptzPara->tilt = 60;

    if (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_4R_WM)
    {
        if (bDefaultCfg)
            pstEptzPara->tilt = 60;
    }

    if (bDefaultCfg)
        pstEptzPara->zoom = 150.0;

    pstEptzPara->view_index = u32ViewIndex;

    switch (pstEptzPara->tconfig_para.ldc_mode)
    {
        case LDC_MODE_4R_CM:
            if (bDefaultCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = -50;
                pstEptzPara->rotate = 0;
                pstEptzPara->zoom = 150.0;
                pstEptzPara->out_rot = 0;
            }
            break;
        case LDC_MODE_1R:
            if (bDefaultCfg)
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
            if (bDefaultCfg)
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
            if (bDefaultCfg)
            {
                pstEptzPara->r_inside = 10;
                pstEptzPara->r_outside = 550;
                pstEptzPara->theta_start = 0;
                pstEptzPara->theta_end = 360;
            }
            break;
        case LDC_MODE_1P_WM:
            if (bDefaultCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->zoom_h = 100;
                pstEptzPara->zoom_v = 100;
                pstEptzPara->fc = 1.0;
            }
            break;
        case LDC_MODE_1O:
            break;
        case LDC_MODE_RSC:
        {
            static MI_S32 s32SliceHeight, s32SliceRemain;
            MI_S16 s16AlignW, s16AlignH;
            MI_S32 s32Height;

            if (bDefaultCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->rotate = 0;
                pstEptzPara->out_rot = 0;
                pstEptzPara->zoom = 135.0;
            }

            if (mi_ldc_eptz_getAlignInfo(pstEptzPara, (MI_U16 *)&s16AlignW, (MI_U16 *)&s16AlignH) != MI_SUCCESS)
            {
                DBG_ERR(729, "mi_ldc_eptz_getAlignInfo !! \n");
                goto exit;
            }

            if (u32ViewIndex == 0)
            {
                s32Height = pstEptzPara->tconfig_para.out_height / pstParam->u16UserSliceNum;
                s32Height = (s32Height + s16AlignH - 1) / s16AlignH * s16AlignH;
                s32SliceHeight = s32Height - s16AlignH;
                s32SliceRemain = (pstEptzPara->tconfig_para.out_height - s32SliceHeight * pstParam->u16UserSliceNum) / s16AlignH;
                pstEptzPara->rsc_region.x = 0;
                pstEptzPara->rsc_region.y = 0;
                pstEptzPara->rsc_region.w = pstEptzPara->tconfig_para.out_width;
                pstEptzPara->rsc_region.h = s32Height;
            }
            else
            {
                pstEptzPara->rsc_region.y += pstEptzPara->rsc_region.h;
                if (u32ViewIndex >= s32SliceRemain)
                    pstEptzPara->rsc_region.h = s32SliceHeight;
            }
            LDC_DEBUG(753, "[%d]x=%d,y=%d,w=%d,h=%d\n", u32ViewIndex, pstEptzPara->rsc_region.x, pstEptzPara->rsc_region.y,
                      pstEptzPara->rsc_region.w, pstEptzPara->rsc_region.h);

            ((MI_S32 *)pstEptzPara->m33)[0] = pstParam->as32Projection3x3Matrix[u32ViewIndex][0];
            ((MI_S32 *)pstEptzPara->m33)[1] = pstParam->as32Projection3x3Matrix[u32ViewIndex][1];
            ((MI_S32 *)pstEptzPara->m33)[2] = pstParam->as32Projection3x3Matrix[u32ViewIndex][2];
            ((MI_S32 *)pstEptzPara->m33)[3] = pstParam->as32Projection3x3Matrix[u32ViewIndex][3];
            ((MI_S32 *)pstEptzPara->m33)[4] = pstParam->as32Projection3x3Matrix[u32ViewIndex][4];
            ((MI_S32 *)pstEptzPara->m33)[5] = pstParam->as32Projection3x3Matrix[u32ViewIndex][5];
            ((MI_S32 *)pstEptzPara->m33)[6] = pstParam->as32Projection3x3Matrix[u32ViewIndex][6];
            ((MI_S32 *)pstEptzPara->m33)[7] = pstParam->as32Projection3x3Matrix[u32ViewIndex][7];
            ((MI_S32 *)pstEptzPara->m33)[8] = pstParam->as32Projection3x3Matrix[u32ViewIndex][8];

            LDC_DEBUG(783, "rsc viewId:%2d region:x:%-4d y:%-4d  w:%-4d  h:%-4d", u32ViewIndex, pstEptzPara->rsc_region.x,
                      pstEptzPara->rsc_region.y, pstEptzPara->rsc_region.w, pstEptzPara->rsc_region.h);
            LDC_DEBUG(785, "matrix:0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x",
                      ((MI_S32 *)pstEptzPara->m33)[0], ((MI_S32 *)pstEptzPara->m33)[1], ((MI_S32 *)pstEptzPara->m33)[2],
                      ((MI_S32 *)pstEptzPara->m33)[3], ((MI_S32 *)pstEptzPara->m33)[4], ((MI_S32 *)pstEptzPara->m33)[5],
                      ((MI_S32 *)pstEptzPara->m33)[6], ((MI_S32 *)pstEptzPara->m33)[7], ((MI_S32 *)pstEptzPara->m33)[8]);
            break;
        }
        case LDC_MODE_CYLINDER:
            if (bDefaultCfg)
            {
                pstEptzPara->pan = 0;
                pstEptzPara->tilt = 0;
                pstEptzPara->zoom_h = 100;
                pstEptzPara->zoom_v = 100;
            }
            break;
        default:
            DBG_ERR(795, "********************err ldc mode %d \n", pstEptzPara->tconfig_para.ldc_mode);
            goto exit;
    }

    mi_ldc_trace_time(&pstChnInfo->stDebug.stOneBincalcSize, FALSE);
    errState = mi_eptz_runtime_bin_size(hEptz, pstEptzPara, &s32TotalLen);
    if (errState != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR(803, "[MI EPTZ ERR] =  %d !! \n", errState);
        mi_ldc_eptz_Debug(pstEptzPara, NULL);
        goto exit;
    }
    mi_ldc_trace_time(&pstChnInfo->stDebug.stOneBincalcSize, TRUE);

    pBinBuf = CamOsMemAlloc(s32TotalLen);
    mi_ldc_trace_time(&pstChnInfo->stDebug.stOneBinGenTime, FALSE);
    errState = mi_eptz_runtime_bin_gen(hEptz, &pBinBuf, &s32TotalLen);
    if (errState != MI_EPTZ_ERR_NONE || _mi_ldc_LibBin_Check(pstEptzPara, pBinBuf) != MI_SUCCESS)
    {
        DBG_ERR(814, "[MI EPTZ ERR] =  %d !! \n", errState);
        mi_ldc_eptz_Debug(pstEptzPara, NULL);
        goto exit;
    }
    mi_ldc_trace_time(&pstChnInfo->stDebug.stOneBinGenTime, TRUE);

exit:
    if (!pBinBuf || !s32TotalLen)
        return -1;

    pstBinCfg->pCfgAddr = pBinBuf;
    pstBinCfg->u32CfgSize = s32TotalLen;

    return MI_SUCCESS;
}

static inline MI_U32 GetLdcCfgViewNum(mi_LDC_MODE eLdcMode)
{
    MI_U32 u32ViewNum = 0;

    switch (eLdcMode)
    {
        case LDC_MODE_1R:
        case LDC_MODE_1P_CM:
        case LDC_MODE_1P_WM:
        case LDC_MODE_1O:
        case LDC_MODE_1R_WM:
        case LDC_MODE_1P_DM:
        case LDC_MODE_CYLINDER:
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
            DBG_ERR(860, "########### ldc mode %d err \n", eLdcMode);
            break;
    }
    LDC_DEBUG(864, "view num %d ", u32ViewNum);

    return u32ViewNum;
}

MI_S32 mi_ldc_eptz_GetBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_AlgoParam_t *pstParam, MI_LDC_Config_t **ppstCfg)
{
    MI_U32 u32Index;
    MI_U32 u32ViewNum = 0;
    mi_eptz_para *pstEptzPara;
    MI_LDC_Config_t astCfg[MI_LDC_MAX_VIEW_NUM];

    memset(astCfg, 0, sizeof(astCfg));

    MI_SYS_BUG_ON(878, pstChnInfo == NULL);

    if (pstChnInfo->stChnAttr.eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
    {
        DBG_ERR(886, "no support dispmap\n");
        goto exit;
    }

    pstEptzPara = pstChnInfo->stViewConfig.pstEptzPara;
    mi_ldc_trace_time(&pstChnInfo->stDebug.stBinGenTotalTime, FALSE);

    if (pstChnInfo->stViewConfig.eCfgType == E_EPTZ_CONFIG_BIN_DEBUG)
    {
        MI_S32 i;
        MI_U32 u32Offset = 0;
        void *pBinBuf;
        MI_LDC_IMPL_EptzCfgBinHeader_t *pstheader = pstChnInfo->stChnAttr.pConfigAddr;

        u32ViewNum = pstheader->u16BinCount;
        for (i = 0; i < (MI_S32)u32ViewNum; i++)
        {
            pstheader = (MI_LDC_IMPL_EptzCfgBinHeader_t *)((MI_U8 *)pstChnInfo->stChnAttr.pConfigAddr + u32Offset);
            if (pstheader->u32BinType == 0)
            {
                MI_U32 u32BinSize = pstheader->u32BufSize;

                pBinBuf = CamOsMemAlloc(u32BinSize);
                if (!pBinBuf)
                {
                    DBG_ERR(909, "Genera lib err\n");
                    goto exit;
                }
                memcpy(pBinBuf, pstheader + 1, u32BinSize);
                astCfg[i].pCfgAddr = pBinBuf;
                astCfg[i].u32CfgSize = u32BinSize;
            }
            u32Offset += pstheader->u32BufSize + sizeof(MI_LDC_IMPL_EptzCfgBinHeader_t);
        }
    }
    else
    {
        if (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_RSC)
            u32ViewNum = pstParam->u16UserSliceNum ? pstParam->u16UserSliceNum : 1;
        else
            u32ViewNum = GetLdcCfgViewNum(pstEptzPara->tconfig_para.ldc_mode);

        for (u32Index = 0; u32Index < u32ViewNum; u32Index++)
        {
            if (_mi_ldc_Libaray_GeneraBin(pstChnInfo, u32Index, pstParam, &astCfg[u32Index]) != MI_SUCCESS)
            {
                DBG_ERR(943, "Genera lib err\n");
                goto exit;
            }
        }
    }
    mi_ldc_trace_time(&pstChnInfo->stDebug.stBinGenTotalTime, TRUE);

    *ppstCfg = CamOsMemAlloc(u32ViewNum * sizeof(MI_LDC_Config_t));
    if (*ppstCfg)
        memcpy(*ppstCfg, astCfg, u32ViewNum * sizeof(MI_LDC_Config_t));
    pstParam->u16UserSliceNum = u32ViewNum;

    return MI_SUCCESS;

exit:
    for (u32Index = 0; u32Index < u32ViewNum; u32Index++)
    {
        if (astCfg[u32Index].pCfgAddr)
            CamOsMemRelease(astCfg[u32Index].pCfgAddr);
    }

    return -1;
}

MI_S32 mi_ldc_eptz_PutBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_Config_t **ppstCfg, MI_S32 s32CfgNum)
{
    MI_S32 s32Index;
    MI_LDC_Config_t *pstCfg;

    if (!pstChnInfo || !ppstCfg || !s32CfgNum)
        return MI_SUCCESS;

    pstCfg = *ppstCfg;
    for (s32Index = 0; s32Index < s32CfgNum; s32Index++)
    {
        if (pstCfg[s32Index].pCfgAddr)
            CamOsMemRelease(pstCfg[s32Index].pCfgAddr);
    }
    CamOsMemRelease(*ppstCfg);
    *ppstCfg = NULL;

    return MI_SUCCESS;
}
