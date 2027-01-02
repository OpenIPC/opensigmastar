#include "ldc_print.h"

#include "cam_os_wrapper.h"
#include "ldc_api.h"
#include "ldc_eptz.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_bin_cfg.h"
#include "world2cam.h"

#define LDC_EPTZ_MAGIC 0x56784321

typedef struct LDC_EPTZ_Res_s
{
    void *pstLibParamAddr;
    MI_U32 u32ViewNum;
    mi_eptz_para *pstLibParamList;
    void *hLib;
    mi_ldc_MMaBuf_t stLibWorkBuf;
} LDC_EPTZ_Res_t;

typedef struct LDC_EPTZ_ViewConfig_s
{
    LDC_EPTZ_Res_t stEptzCfg;
} LDC_EPTZ_ViewConfig_t;

typedef struct LDC_EPTZ_ModInfo_s
{
    MI_S32 s32Magic;
    LDC_EPTZ_ViewConfig_t stViewCfg;
    MI_VIRT hMapBorder;
} LDC_EPTZ_ModInfo_t;

typedef struct LDC_EPTZ_MapBorderInfo_s
{
    void *pEptzHandle;
    mi_ldc_MMaBuf_t stLibBuf;
    mi_pf_para stMapBouderConf;
} LDC_EPTZ_MapBorderInfo_t;

typedef struct LDC_EPTZ_MapBorderHandle_s
{
    LDC_EPTZ_MapBorderInfo_t *pMapBorderInfo;
} LDC_EPTZ_MapBorderHandle_t;

static MI_S32 _LDC_EPTZ_SetChnParamUser(mi_ldc_ChnParamUser_t *pstChnParamUser, mi_eptz_para *pEptzParam, MI_U32 u32Index);

static MI_BOOL _LDC_EPTZ_ViewIsDiff(mi_eptz_para *pDstCfg, mi_eptz_para *pSrcCfg)
{
    mi_eptz_chnattr_t *pDstChnCfg;
    mi_eptz_chnattr_t *pSrcChnCfg;
    MI_BOOL bParaDiff;

    if (pSrcCfg->tconfig_para.ldc_mode == LDC_MODE_RSC)
    {
        /* These are set by the library itself */
        pDstCfg->tconfig_para.map_width = pSrcCfg->tconfig_para.map_width;
        pDstCfg->tconfig_para.map_height = pSrcCfg->tconfig_para.map_height;
        pDstCfg->tconfig_para.map_width_tile = pSrcCfg->tconfig_para.map_width_tile;
        pDstCfg->tconfig_para.map_height_tile = pSrcCfg->tconfig_para.map_height_tile;
        pDstCfg->tconfig_para.out_width_tile = pSrcCfg->tconfig_para.out_width_tile;
        pDstCfg->tconfig_para.out_height_tile = pSrcCfg->tconfig_para.out_height_tile;
        pDstCfg->tconfig_para.calib_type = pSrcCfg->tconfig_para.calib_type;
        pDstCfg->tconfig_para.in_xc = pSrcCfg->tconfig_para.in_xc;
        pDstCfg->tconfig_para.in_yc = pSrcCfg->tconfig_para.in_yc;
        pDstCfg->tconfig_para.out_x = pSrcCfg->tconfig_para.out_x;
        pDstCfg->tconfig_para.out_y = pSrcCfg->tconfig_para.out_y;
    }

    pDstChnCfg = pDstCfg->tconfig_para.ptchnattr;
    pSrcChnCfg = pSrcCfg->tconfig_para.ptchnattr;
    pDstCfg->tconfig_para.ptchnattr = NULL;
    pSrcCfg->tconfig_para.ptchnattr = NULL;
    bParaDiff = CamOsMemcmp(&pDstCfg->tconfig_para, &pSrcCfg->tconfig_para, sizeof(mi_eptz_config_param)) != 0;
    if (pDstCfg->tconfig_para.ldc_mode == LDC_MODE_RSC && !bParaDiff && pDstChnCfg == NULL && pSrcChnCfg == NULL)
    {
        return FALSE;
    }
    if (bParaDiff || pDstChnCfg == NULL || pSrcChnCfg == NULL)
    {
        DBG_INFO("IniParam is Diff\n");
        pDstCfg->tconfig_para.ptchnattr = pDstChnCfg;
        pSrcCfg->tconfig_para.ptchnattr = pSrcChnCfg;
        return TRUE;
    }
    pDstCfg->tconfig_para.ptchnattr = pDstChnCfg;
    pSrcCfg->tconfig_para.ptchnattr = pSrcChnCfg;

    if (pDstCfg->tconfig_para.ldc_mode == LDC_MODE_MAP2BIN)
    {
        if (pDstChnCfg->u32FloatXmapSize != pSrcChnCfg->u32FloatXmapSize
            || pDstChnCfg->u32FloatYmapSize != pSrcChnCfg->u32FloatYmapSize)
        {
            DBG_INFO("map bin has been update\n");
            return TRUE;
        }
        if (CamOsMemcmp(pDstChnCfg->pfloatXmapAddr, pSrcChnCfg->pfloatXmapAddr, pDstChnCfg->u32FloatXmapSize)
            || CamOsMemcmp(pDstChnCfg->pfloatYmapAddr, pSrcChnCfg->pfloatYmapAddr, pDstChnCfg->u32FloatYmapSize))
        {
            DBG_INFO("map bin has been update\n");
            return TRUE;
        }
    }
    else if (pDstCfg->tconfig_para.ldc_mode == LDC_MODE_PERSPECTIVE || pDstCfg->tconfig_para.ldc_mode == LDC_MODE_RSC)
    {
        if (CamOsMemcmp(pDstChnCfg, pSrcChnCfg, sizeof(mi_eptz_chnattr_t)))
        {
            DBG_INFO("rsc mode chn config has been update\n");
            return TRUE;
        }
    }
    else
    {
        if (pDstChnCfg->u32CalibPolyBinSize != pSrcChnCfg->u32CalibPolyBinSize)
        {
            DBG_INFO("poly bin has been update\n");
            return TRUE;
        }
        if (CamOsMemcmp(pDstChnCfg->pCalibPolyBinAddr, pSrcChnCfg->pCalibPolyBinAddr, pDstChnCfg->u32CalibPolyBinSize))
        {
            DBG_INFO("poly bin has been update\n");
            return TRUE;
        }
    }
    DBG_INFO(" No Need to Construct\n");
    return FALSE;
}

static MI_S32 _LDC_EPTZ_GetViewNum(LDC_EPTZ_ViewConfig_t *pstViewCfg, LDC_GENBIN_Param_t *pstParam)
{
    if (pstViewCfg->stEptzCfg.pstLibParamList->tconfig_para.ldc_mode == LDC_MODE_RSC)
    {
        return pstParam->u32UserSliceNum == 0 ? 1 : pstParam->u32UserSliceNum;
    }
    return pstViewCfg->stEptzCfg.u32ViewNum;
}

static MI_S32 _LDC_EPTZ_ReleaseCfg(LDC_EPTZ_ViewConfig_t *pstViewCfg)
{
    MI_U32 u32Index;
    mi_eptz_para *pstEptzPara;

    DBG_ENTER();
    if (pstViewCfg->stEptzCfg.pstLibParamList == NULL)
    {
        return MI_SUCCESS;
    }
    for (u32Index = 0; u32Index < pstViewCfg->stEptzCfg.u32ViewNum; u32Index++)
    {
        pstEptzPara = &pstViewCfg->stEptzCfg.pstLibParamList[u32Index];
        if (pstEptzPara->tconfig_para.ptchnattr != NULL)
        {
            CamOsMemRelease(pstEptzPara->tconfig_para.ptchnattr);
            pstEptzPara->tconfig_para.ptchnattr = NULL;
        }
    }
    CamOsMemRelease(pstViewCfg->stEptzCfg.pstLibParamList);
    pstViewCfg->stEptzCfg.pstLibParamList = NULL;
    pstViewCfg->stEptzCfg.u32ViewNum = 0;
    DBG_EXIT();
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_ParseCfg(LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_EPTZ_ViewConfig_t *pstViewCfg, MI_BOOL *pbUpdateScreen)
{
    MI_U32 u32Index;
    mi_eptz_para *pstEptzPara;
    mi_ldc_ChnParam_t *pstChnParam;
    mi_ldc_ChnParamUser_t *pstChnParamUser;
    MI_LDC_InputPortAttr_t *pstSrcWin;
    MI_LDC_OutputPortAttr_t *pstPortMode;
    mi_ldc_ViewPara_t *pstViewPara;
    MI_S32 s32TotalRegionNum = 0;
    int i;

    DBG_ENTER();
    pstChnParam = pstSetChnAttr->pstChnParam;
    pstChnParamUser = pstSetChnAttr->pstChnParamUser;
    pstSrcWin = pstSetChnAttr->pstSrcWin;
    pstPortMode = pstSetChnAttr->pstPortMode;
    if (pstChnParam == NULL || pstSrcWin == NULL || pstPortMode == NULL)
    {
        DBG_ERR("invalid arg\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    for (i = 0; i < pstChnParam->u8PlaneNum; i++)
    {
        s32TotalRegionNum += pstChnParam->u32RegionNumArry[i];
    }
    pstEptzPara = CamOsMemCalloc(s32TotalRegionNum, sizeof(mi_eptz_para));
    pstViewCfg->stEptzCfg.pstLibParamList = pstEptzPara;
    if (pstEptzPara == NULL)
    {
        DBG_ERR("failed to alloc memory\n");
        return MI_ERR_LDC_NOMEM;
    }
    pstViewCfg->stEptzCfg.u32ViewNum = s32TotalRegionNum;

    if (pstChnParam->eInputBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        CamOsMemcpy(pstEptzPara, &pstChnParam->stViewPara[0].stEptzPara, sizeof(mi_eptz_para));
        pstEptzPara->tconfig_para.ptchnattr = NULL;
        if (pstEptzPara->tconfig_para.out_width != pstPortMode->u16Width)
        {
            DBG_ERR("invalid output width:%d not equal to region:%d\n", pstPortMode->u16Width,
                    pstEptzPara->tconfig_para.out_width);
            goto EXIT;
        }
        if (pstEptzPara->tconfig_para.out_height != pstPortMode->u16Height)
        {
            DBG_ERR("invalid output height:%d not equal to region:%d\n", pstPortMode->u16Height,
                    pstEptzPara->tconfig_para.out_height);
            goto EXIT;
        }
    }

    for (u32Index = 0; u32Index < s32TotalRegionNum; u32Index++)
    {
        pstViewPara = &pstChnParam->stViewPara[u32Index];
        pstEptzPara = &pstViewCfg->stEptzCfg.pstLibParamList[u32Index];
        CamOsMemcpy(pstEptzPara, &pstViewPara->stEptzPara, sizeof(mi_eptz_para));
        pstEptzPara->tconfig_para.ptchnattr = NULL;
        if (pstEptzPara->tconfig_para.out_width == 0 && pstEptzPara->tconfig_para.out_height == 0)
        {
            pstEptzPara->tconfig_para.out_width = pstPortMode->u16Width;
            pstEptzPara->tconfig_para.out_height = pstPortMode->u16Height;
        }
        if (pstSrcWin->u16Width != 0 && pstSrcWin->u16Height != 0)
        {
            pstEptzPara->tconfig_para.in_width = pstSrcWin->u16Width;
            pstEptzPara->tconfig_para.in_height = pstSrcWin->u16Height;
            pstEptzPara->tconfig_para.map_width = pstSrcWin->u16Width;
            pstEptzPara->tconfig_para.map_height = pstSrcWin->u16Height;
            DBG_INFO("change inres:%d %d\n", pstEptzPara->tconfig_para.in_width, pstEptzPara->tconfig_para.in_height);
        }
        if (pstPortMode->u16Width < pstEptzPara->tconfig_para.out_x + pstEptzPara->tconfig_para.out_width)
        {
            DBG_ERR("invalid output width:%d smaller than region:%d, out_x:%u, out_width:%u\n", pstPortMode->u16Width,
                    pstEptzPara->tconfig_para.out_x + pstEptzPara->tconfig_para.out_width, pstEptzPara->tconfig_para.out_x,
                    pstEptzPara->tconfig_para.out_width);
            goto EXIT;
        }
        if (pstPortMode->u16Height < pstEptzPara->tconfig_para.out_y + pstEptzPara->tconfig_para.out_height)
        {
            DBG_ERR("invalid output height:%d smaller than region:%d\n", pstPortMode->u16Height,
                    pstEptzPara->tconfig_para.out_y + pstEptzPara->tconfig_para.out_height);
            goto EXIT;
        }
        pstEptzPara->tconfig_para.screen_width = pstPortMode->u16Width;
        pstEptzPara->tconfig_para.screen_height = pstPortMode->u16Height;

        if (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_INVALID
            || pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_PERSPECTIVE)
        {
            continue;
        }
        if (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_RSC)
        {
            if (pstViewPara->stEptzPara.tconfig_para.ptchnattr != NULL)
            {
                pstEptzPara->tconfig_para.ptchnattr = CamOsMemCalloc(1, sizeof(mi_eptz_chnattr_t));
                CamOsMemcpy(pstEptzPara->tconfig_para.ptchnattr, pstViewPara->stEptzPara.tconfig_para.ptchnattr,
                            sizeof(mi_eptz_chnattr_t));
            }
            continue;
        }
        if (_LDC_EPTZ_SetChnParamUser(pstChnParamUser, pstEptzPara, u32Index) != MI_SUCCESS
            && (pstEptzPara->tconfig_para.ldc_mode == LDC_MODE_MAP2BIN || pstEptzPara->tconfig_para.calib_type == 3))
        {
            goto EXIT; /* these two follow the data without a look at the pointer */
        }
    }
    *pbUpdateScreen = TRUE;
    DBG_EXIT();
    return MI_SUCCESS;

EXIT:
    _LDC_EPTZ_ReleaseCfg(pstViewCfg);
    DBG_EXIT();
    return MI_ERR_LDC_ILLEGAL_PARAM;
}

static MI_S32 _LDC_EPTZ_DeInitEnv(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_ViewConfig_t *pstViewCfg)
{
    DBG_ENTER();
    if (pstViewCfg->stEptzCfg.stLibWorkBuf.phyAddr != 0)
    {
        MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, &pstViewCfg->stEptzCfg.stLibWorkBuf);
        pstViewCfg->stEptzCfg.hLib = NULL;
        pstViewCfg->stEptzCfg.pstLibParamAddr = NULL;
        CamOsMemset(&pstViewCfg->stEptzCfg.stLibWorkBuf, 0, sizeof(mi_ldc_MMaBuf_t));
    }
    DBG_EXIT();
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_PassWorkBuf(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_ViewConfig_t *pstDstViewCfg,
                                    LDC_EPTZ_ViewConfig_t *pstSrcViewCfg)
{
    mi_eptz_para *pstEptzPara;

    DBG_ENTER();
    pstEptzPara = pstDstViewCfg->stEptzCfg.pstLibParamList;
    if (_LDC_EPTZ_ViewIsDiff(pstEptzPara, pstSrcViewCfg->stEptzCfg.pstLibParamAddr) == TRUE)
    {
        _LDC_EPTZ_DeInitEnv(pstChnInfo, pstSrcViewCfg);
    }
    else
    {
        pstDstViewCfg->stEptzCfg.pstLibParamAddr = pstEptzPara;
        pstDstViewCfg->stEptzCfg.hLib = pstSrcViewCfg->stEptzCfg.hLib;
        CamOsMemcpy(&pstDstViewCfg->stEptzCfg.stLibWorkBuf, &pstSrcViewCfg->stEptzCfg.stLibWorkBuf, sizeof(mi_ldc_MMaBuf_t));
        CamOsMemset(&pstSrcViewCfg->stEptzCfg.stLibWorkBuf, 0, sizeof(mi_ldc_MMaBuf_t));
    }
    DBG_EXIT();
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_InitEnv(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_ViewConfig_t *pstViewCfg, mi_eptz_para *pstEptzPara)
{
    MI_S32 s32Ret;
    mi_ldc_MMaBuf_t stLibWorkBuf = {0};
    EPTZ_DEV_HANDLE hEptz;

    DBG_ENTER();
    DBG_INFO("ldc mode %d \n", pstEptzPara->tconfig_para.ldc_mode);
    stLibWorkBuf.u32BufSize = mi_eptz_get_buffer_info(pstEptzPara);
    s32Ret = MI_LDC_AllocLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, (MI_U8 *)"eptzlib-workbuf", &stLibWorkBuf,
                                    stLibWorkBuf.u32BufSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("buffer allocate error: size %d\n", stLibWorkBuf.u32BufSize);
        return MI_ERR_LDC_NOMEM;
    }

    switch (pstChnInfo->pstChnParam->eInputBindType)
    {
    case E_MI_SYS_BIND_TYPE_FRAME_BASE:
        pstEptzPara->tconfig_para.connect_type = 0;
        break;
    case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
        pstEptzPara->tconfig_para.connect_type = 2;
        pstEptzPara->tconfig_para.tileH_max = 200;
        pstEptzPara->tconfig_para.bboxH_max = 200;
        break;
    default:
        DBG_ERR("********************err connect type %d \n", pstEptzPara->tconfig_para.connect_type);
        return -1;
    }

    hEptz = mi_eptz_runtime_init(stLibWorkBuf.pUsrVirAddr, stLibWorkBuf.u32BufSize, pstEptzPara);
    if (hEptz == NULL)
    {
        DBG_ERR("EPTZ init error\n");
        if (stLibWorkBuf.pUsrVirAddr != NULL)
        {
            MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, &stLibWorkBuf);
        }
        DBG_EXIT();
        return MI_ERR_LDC_NOMEM;
    }
    pstViewCfg->stEptzCfg.pstLibParamAddr = pstEptzPara;
    pstViewCfg->stEptzCfg.stLibWorkBuf = stLibWorkBuf;
    pstViewCfg->stEptzCfg.hLib = hEptz;
    DBG_INFO("para:%p wbuf:%p hanle:%p\n", pstViewCfg->stEptzCfg.pstLibParamAddr, pstViewCfg->stEptzCfg.stLibWorkBuf.pUsrVirAddr,
             pstViewCfg->stEptzCfg.hLib);
    DBG_EXIT();
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_LibBinCheck(mi_eptz_para *pstEptzPara, MI_LDC_BIN_Config_t *pstLdcBinBuf)
{
    MI_LDC_BIN_Header_t *pstHeader = &pstLdcBinBuf->stHeader;

    DBG_INFO("addr:%p, mode:%d, viewid:%d, w:%d h:%d\n", pstLdcBinBuf, pstHeader->stPreHeader.mode, pstHeader->u32Id,
             pstHeader->stLdcInputImage.u16Width, pstHeader->stLdcInputImage.u16Height);
    if (pstHeader->stPreHeader.mode != pstEptzPara->tconfig_para.ldc_mode)
    {
        DBG_ERR("Invalid ldc mode: bin:%d para:%d\n", pstHeader->stPreHeader.mode, pstEptzPara->tconfig_para.ldc_mode);
        return MI_ERR_LDC_FAIL;
    }
    if (pstHeader->u32Id >= LDC_MAX_REGION_NUM)
    {
        DBG_ERR("Invalid ldc viewid: %d >= %d\n", pstHeader->u32Id, LDC_MAX_REGION_NUM);
        return MI_ERR_LDC_FAIL;
    }
    if (pstHeader->stLdcOutputImage.u16StartX != pstEptzPara->tconfig_para.out_x
        || pstHeader->stLdcOutputImage.u16StartY != pstEptzPara->tconfig_para.out_y)
    {
        DBG_ERR("x%d y%d pram:x%d y%d\n", pstHeader->stLdcOutputImage.u16StartX, pstHeader->stLdcOutputImage.u16StartY,
                pstEptzPara->tconfig_para.out_x, pstEptzPara->tconfig_para.out_y);
        return MI_ERR_LDC_FAIL;
    }
    if (pstHeader->stLdcInputImage.u16Width != pstEptzPara->tconfig_para.in_width
        || pstHeader->stLdcInputImage.u16Height != pstEptzPara->tconfig_para.in_height)
    {
        DBG_ERR("Invalid ldc input w:%dh:%d !=w:%dh:%d\n", pstHeader->stLdcInputImage.u16Width,
                pstHeader->stLdcInputImage.u16Height, pstEptzPara->tconfig_para.in_width, pstEptzPara->tconfig_para.in_height);
        return MI_ERR_LDC_FAIL;
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_AddCustomOffset(mi_ldc_ChnParam_t *pstChnParam, LDC_GENBIN_Bin_t *pstTmpCfgs, MI_S32 s32ViewNum)
{
    MI_U8 u8PlaneIdx;
    MI_S32 s32BinIdx = 0;

    if (!pstChnParam->bCustom)
    {
        return MI_SUCCESS;
    }
    for (u8PlaneIdx = 0; u8PlaneIdx < pstChnParam->u8PlaneNum; u8PlaneIdx++)
    {
        MI_U8 u8MapIdx;
        MI_U16 u16InWidth = 0;
        MI_U16 u16InHeight = 0;
        mi_ldc_ViewPara_t *pstViewPara;

        for (u8MapIdx = 0; u8MapIdx < pstChnParam->u32RegionNumArry[u8PlaneIdx]; u8MapIdx++)
        {
            pstViewPara = &pstChnParam->stViewPara[s32BinIdx++];
            if (pstViewPara->stInRect.u16X + pstViewPara->stInRect.u16Width > u16InWidth)
            {
                u16InWidth = pstViewPara->stInRect.u16X + pstViewPara->stInRect.u16Width;
            }
            if (pstViewPara->stInRect.u16Y + pstViewPara->stInRect.u16Height > u16InHeight)
            {
                u16InHeight = pstViewPara->stInRect.u16Y + pstViewPara->stInRect.u16Height;
            }
        }
        s32BinIdx -= pstChnParam->u32RegionNumArry[u8PlaneIdx];

        for (u8MapIdx = 0; u8MapIdx < pstChnParam->u32RegionNumArry[u8PlaneIdx]; u8MapIdx++)
        {
            MI_LDC_BIN_Config_t *pstLdcBinBuf;
            MI_LDC_BIN_BlkConfig_t *pstBlkConf;
            MI_S32 s32BlkIdx;

            if (pstTmpCfgs[s32BinIdx].eType == E_LDC_GENBIN_TYPE_BUTT)
            {
                continue;
            }
            pstViewPara = &pstChnParam->stViewPara[s32BinIdx];
            pstLdcBinBuf = pstTmpCfgs[s32BinIdx].stBuf.pUsrVirAddr;
            pstLdcBinBuf->stHeader.stPreHeader.connect_type = 0;
            pstLdcBinBuf->stHeader.stPreHeader.snr_id = 0;
            pstLdcBinBuf->stHeader.stLdcInputImage.u16Width = u16InWidth;
            pstLdcBinBuf->stHeader.stLdcInputImage.u16Height = u16InHeight;
            pstLdcBinBuf->stHeader.u32Id = s32BinIdx;
            if (pstViewPara->stInRect.u16Y != 0)
            {
                pstLdcBinBuf->stHeader.stPreHeader.src_mode = 0;
                pstLdcBinBuf->stHeader.stPreHeader.snr_id = (MI_U32)pstViewPara->stInRect.u16Y / pstViewPara->stInRect.u16Height;
            }
            else if (pstViewPara->stInRect.u16X != 0)
            {
                pstLdcBinBuf->stHeader.stPreHeader.src_mode = 1;
                pstLdcBinBuf->stHeader.stPreHeader.snr_id = (MI_U32)pstViewPara->stInRect.u16X / pstViewPara->stInRect.u16Width;
            }
            pstBlkConf = pstLdcBinBuf->stBlkConf;
            for (s32BlkIdx = 0; s32BlkIdx < pstLdcBinBuf->stHeader.u32NumRuns; s32BlkIdx++, pstBlkConf++)
            {
                pstBlkConf->stInBlock.u16StartX += pstViewPara->stInRect.u16X;
                pstBlkConf->stInBlock.u16StartY += pstViewPara->stInRect.u16Y;
            }
            if (s32BinIdx >= s32ViewNum)
            {
                DBG_ERR("bin gen err %d >= %d\n", s32BinIdx, u16InHeight);
                return MI_ERR_LDC_FAIL;
            }
            s32BinIdx++;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_GetAlignInfo(const mi_eptz_para *pstCfg, MI_U16 *pu16H)
{
    switch (pstCfg->tconfig_para.table_mode)
    {
    case TABLE_MODE_42x32_GRID:
        if (pstCfg->tconfig_para.grid_size != 16 && pstCfg->tconfig_para.grid_size != 32
            && pstCfg->tconfig_para.grid_size_h != 16 && pstCfg->tconfig_para.grid_size_h != 32)
        {
            DBG_ERR("Invalid grid size:%d %d", pstCfg->tconfig_para.grid_size, pstCfg->tconfig_para.grid_size_h);
            return MI_ERR_LDC_FAIL;
        }
        *pu16H = pstCfg->tconfig_para.grid_size_h;
        break;
    case TABLE_MODE_PER_PIXELS:
        *pu16H = 1;
        break;
    case TABLE_MODE_PER_2_PIXELS:
        *pu16H = 2;
        break;
    case TABLE_MODE_PER_4_PIXELS:
        *pu16H = 4;
        break;
    case TABLE_MODE_PER_8_PIXELS:
        *pu16H = 8;
        break;
    case TABLE_MODE_PER_16_PIXELS:
        *pu16H = 16;
        break;
    case TABLE_MODE_PER_32_PIXELS:
        *pu16H = 32;
        break;
    case TABLE_MODE_PER_64_PIXELS:
        *pu16H = 64;
        break;
    default:
        DBG_ERR("Invalid Table Mode:%d ", pstCfg->tconfig_para.table_mode);
        return MI_ERR_LDC_FAIL;
    }
    return MI_SUCCESS;
}

static MI_BOOL _LDC_EPTZ_IsGyroDis(mi_ldc_ChnParam_t *pstChnParam)
{
    return (pstChnParam->eWorkMode == MI_LDC_WORKMODE_DIS || pstChnParam->eWorkMode == MI_LDC_WORKMODE_DIS_LDC)
           && pstChnParam->stViewPara[0].stDisAttr.eMode == MI_LDC_DIS_GYRO;
}

static MI_S32 _LDC_EPTZ_LibarayGeneraBin(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_ViewConfig_t *pstViewCfg,
                                         mi_eptz_para *pstPreEptzPara, MI_S32 s32ViewIndex, LDC_GENBIN_Bin_t *pstCfg,
                                         LDC_GENBIN_Param_t *pstParam)
{
    mi_eptz_err errState;
    MI_S32 s32TotalLen = 0;
    mi_eptz_para *pstEptzPara = pstViewCfg->stEptzCfg.pstLibParamAddr;
    EPTZ_DEV_HANDLE hEptz = pstViewCfg->stEptzCfg.hLib;
    mi_ldc_MMaBuf_t *pstBinCfg = &pstCfg->stBuf;
    MI_U8 au8MmaName[32] = {0};

    pstEptzPara->view_index = s32ViewIndex;
    switch (pstEptzPara->tconfig_para.ldc_mode)
    {
    case LDC_MODE_4R_CM:
    case LDC_MODE_4R_WM:
    case LDC_MODE_1R:
    case LDC_MODE_2P_CM:
    case LDC_MODE_1P_CM:
    case LDC_MODE_1P_WM:
    case LDC_MODE_1R_WM:
    case LDC_MODE_2P_DM:
    case LDC_MODE_1P_DM:
    case LDC_MODE_CYLINDER:
    case LDC_MODE_MAP2BIN:
    case LDC_MODE_DOORBELL:
        break;
    case LDC_MODE_1O:
        if (pstEptzPara->out_rot == 0)
        {
            pstCfg->bHwPadding = TRUE;
        }
        break;
    case LDC_MODE_RSC:
    {
        MI_S16 s16AlignH = 32;
        mi_eptz_blk *pstRscRegion = &pstEptzPara->rsc_region;
        mi_eptz_blk *pstPreRscRegion = &pstPreEptzPara->rsc_region;
        MI_S32 *ps32MaTrix = &pstParam->stDisParam.as32Projection3x3Matrix[s32ViewIndex * LDC_MAXTRIX_NUM];
        mi_ldc_DisBlk_t *pstDisBlk = &pstParam->stDisParam.stDisBlk[s32ViewIndex];

        pstPreEptzPara->pan = 0;
        pstPreEptzPara->tilt = 0;
        pstPreEptzPara->rotate = 0;
        pstPreEptzPara->out_rot = 0;
        pstPreEptzPara->zoom = 135;
        pstEptzPara->pan = 0;
        pstEptzPara->tilt = 0;
        pstEptzPara->rotate = 0;
        pstEptzPara->out_rot = 0;
        pstEptzPara->zoom = 135;
        if (pstEptzPara->tconfig_para.in_width != 0 && pstEptzPara->tconfig_para.in_height != 0)
        {
            if (pstEptzPara->tconfig_para.ldc_eis_split != 0)
            {
                s16AlignH = 1;
            }
            else if (_LDC_EPTZ_GetAlignInfo(pstEptzPara, (MI_U16 *)&s16AlignH) != MI_SUCCESS)
            {
                DBG_ERR("_LDC_EPTZ_GetAlignInfo !! ");
                return MI_ERR_LDC_FAIL;
            }
        }

        CamOsMemcpy(pstRscRegion, pstPreRscRegion, sizeof(mi_eptz_blk));
        if (s32ViewIndex == 0)
        {
            pstParam->s32RscAlignupH = (pstEptzPara->tconfig_para.out_height / pstParam->u32UserSliceNum + s16AlignH - 1)
                                       / s16AlignH * s16AlignH;
            pstParam->s32RscAligndownH = pstParam->s32RscAlignupH - s16AlignH;
            pstParam->s32RscAlignupNum =
                (pstEptzPara->tconfig_para.out_height - pstParam->u32UserSliceNum * pstParam->s32RscAligndownH) / s16AlignH;
            pstRscRegion->x = 0;
            pstRscRegion->y = 0;
            pstRscRegion->w = pstEptzPara->tconfig_para.out_width;
            pstRscRegion->h = pstParam->s32RscAlignupH;
        }
        else if (s32ViewIndex < pstParam->s32RscAlignupNum)
        {
            pstRscRegion->y = pstPreRscRegion->h + pstRscRegion->y;
        }
        else
        {
            pstRscRegion->y = pstPreRscRegion->h + pstRscRegion->y;
            pstRscRegion->h = pstParam->s32RscAligndownH;
        }
        pstEptzPara->tconfig_para.out_x = pstRscRegion->x;
        pstEptzPara->tconfig_para.out_y = pstRscRegion->y;
        if (s32ViewIndex >= pstViewCfg->stEptzCfg.u32ViewNum - 1)
        {
            pstViewCfg->stEptzCfg.pstLibParamAddr = pstViewCfg->stEptzCfg.pstLibParamList;
        }

        if (_LDC_EPTZ_IsGyroDis(pstChnInfo->pstChnParam))
        {
            if (pstDisBlk->s32x != pstRscRegion->x || pstDisBlk->s32y != pstRscRegion->y || pstDisBlk->s32w != pstRscRegion->w
                || pstDisBlk->s32h != pstRscRegion->h)
            {
                pstRscRegion->x = pstDisBlk->s32x;
                pstRscRegion->y = pstDisBlk->s32y;
                pstRscRegion->w = pstDisBlk->s32w;
                pstRscRegion->h = pstDisBlk->s32h;
                DBG_INFO("!!!region is no match\n");
            }
        }
        DBG_INFO("chn[%u] rsc_view[%d] sum_view[%d] x=%d,y=%d,w=%d,h=%d\n", pstChnInfo->u16ChnId, s32ViewIndex,
                 pstViewCfg->stEptzCfg.u32ViewNum, pstRscRegion->x, pstRscRegion->y, pstRscRegion->w, pstRscRegion->h);
        pstEptzPara->tconfig_para.out_x = pstRscRegion->x;
        pstEptzPara->tconfig_para.out_y = pstRscRegion->y;

        if (ps32MaTrix[LDC_MAXTRIX_NUM - 1] != 0 || _LDC_EPTZ_IsGyroDis(pstChnInfo->pstChnParam))
        {
            CamOsMemcpy(&pstEptzPara->m33[0], &ps32MaTrix[0], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[1], &ps32MaTrix[1], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[2], &ps32MaTrix[2], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[3], &ps32MaTrix[3], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[4], &ps32MaTrix[4], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[5], &ps32MaTrix[5], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[6], &ps32MaTrix[6], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[7], &ps32MaTrix[7], sizeof(float));
            CamOsMemcpy(&pstEptzPara->m33[8], &ps32MaTrix[8], sizeof(float));
        }
        pstCfg->bSupportMatrix = TRUE;
        CamOsMemcpy(pstCfg->as32Projection3x3Matrix, ps32MaTrix, sizeof(pstCfg->as32Projection3x3Matrix));
        DBG_INFO("rsc viewId:%2d region:x:%-4d y:%-4d  w:%-4d  h:%-4d\n", s32ViewIndex, pstRscRegion->x, pstRscRegion->y,
                 pstRscRegion->w, pstRscRegion->h);
        {
            MI_S32 *s32Matrix = (MI_S32 *)pstEptzPara->m33;

            DBG_INFO("matrix:0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n", s32Matrix[0], s32Matrix[1],
                     s32Matrix[2], s32Matrix[3], s32Matrix[4], s32Matrix[5], s32Matrix[6], s32Matrix[7], s32Matrix[8]);
        }
        break;
    }
    case LDC_MODE_PERSPECTIVE:
        pstCfg->bSupportMatrix = TRUE;
        CamOsMemcpy(pstCfg->as32Projection3x3Matrix, pstEptzPara->m33, sizeof(pstCfg->as32Projection3x3Matrix));
        break;
    default:
        DBG_ERR("********************err ldc mode %d \n", pstEptzPara->tconfig_para.ldc_mode);
        return MI_ERR_LDC_FAIL;
    }

    DBG_INFO("handle:%px, para:%px\n", hEptz, pstEptzPara);
    errState = mi_eptz_runtime_bin_size(hEptz, pstEptzPara, &s32TotalLen);
    if (errState != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR("[MI EPTZ ERR] =  %d !! \n", errState);
        return errState;
    }
    CamOsSnprintf((char *)au8MmaName, sizeof(au8MmaName), "Ldc%dChn%d-Bin%d", pstChnInfo->u8DevId, pstChnInfo->u16ChnId,
                  s32ViewIndex);
    errState = MI_LDC_AllocLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, au8MmaName, pstBinCfg, s32TotalLen);
    if (errState != MI_SUCCESS)
    {
        DBG_ERR("[MI EPTZ ERR] =  %d !! \n", errState);
        return errState;
    }
    CamOsMemset(pstBinCfg->pUsrVirAddr, 0, s32TotalLen);
    DBG_INFO("bin_gen view :%d \n", pstEptzPara->view_index);
    s32TotalLen = pstBinCfg->u32BufSize;
    errState = mi_eptz_runtime_bin_gen(hEptz, &pstBinCfg->pUsrVirAddr, &s32TotalLen);
    if (errState != MI_EPTZ_ERR_NONE || pstBinCfg->pUsrVirAddr == NULL
        || _LDC_EPTZ_LibBinCheck(pstEptzPara, pstBinCfg->pUsrVirAddr) != MI_SUCCESS)
    {
        DBG_ERR("[MI EPTZ ERR] =  %d !! \n", errState);
        if (pstBinCfg->phyAddr != 0)
        {
            MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, pstBinCfg);
            CamOsMemset(pstBinCfg, 0, sizeof(mi_ldc_MMaBuf_t));
        }
        return MI_ERR_LDC_FAIL;
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_FreeViewBin(mi_ldc_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstBinCfg)
{
    if (pstBinCfg->phyAddr != 0)
    {
        MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, pstBinCfg);
    }
    CamOsMemset(pstBinCfg, 0, sizeof(mi_ldc_MMaBuf_t));
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_GenViewBin(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_ViewConfig_t *pstViewCfg, LDC_GENBIN_Param_t *pstParam,
                                   MI_U32 u32ViewIndex, LDC_GENBIN_Bin_t *pstCfgs)
{
    MI_S32 s32Ret;
    mi_eptz_para *pstEptzPara = pstViewCfg->stEptzCfg.pstLibParamList;
    mi_eptz_para *pstPreEptzPara = pstViewCfg->stEptzCfg.pstLibParamList;

    if (u32ViewIndex < pstViewCfg->stEptzCfg.u32ViewNum)
    {
        pstEptzPara = &pstViewCfg->stEptzCfg.pstLibParamList[u32ViewIndex];
        if (u32ViewIndex != 0)
        {
            pstPreEptzPara = &pstViewCfg->stEptzCfg.pstLibParamList[u32ViewIndex - 1];
        }
    }

    if (pstViewCfg->stEptzCfg.stLibWorkBuf.pUsrVirAddr != NULL)
    {
        if (_LDC_EPTZ_ViewIsDiff(pstViewCfg->stEptzCfg.pstLibParamAddr, pstEptzPara) != TRUE)
        {
            pstViewCfg->stEptzCfg.pstLibParamAddr = pstEptzPara;
            goto GENBIN;
        }
        _LDC_EPTZ_DeInitEnv(pstChnInfo, pstViewCfg);
    }
    s32Ret = _LDC_EPTZ_InitEnv(pstChnInfo, pstViewCfg, pstEptzPara);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR("failed to Init Eptz\n");
        goto EXIT;
    }

GENBIN:
    s32Ret = _LDC_EPTZ_LibarayGeneraBin(pstChnInfo, pstViewCfg, pstPreEptzPara, u32ViewIndex, pstCfgs, pstParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("Genera lib err\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }
    DBG_EXIT();
    return MI_SUCCESS;

EXIT:
    DBG_EXIT();
    return s32Ret;
}

static MI_S32 _LDC_EPTZ_GenBinsByCfg(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr,
                                     LDC_EPTZ_ViewConfig_t *pstViewCfg, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg,
                                     MI_S32 *ps32ViewNum)
{
    MI_S32 s32Ret;
    MI_U32 u32Index;
    MI_U32 u32ViewNum;
    MI_S32 s32Array = 0;
    LDC_GENBIN_Bin_t *pstTmpCfgs;

    DBG_ENTER();
    u32ViewNum = _LDC_EPTZ_GetViewNum(pstViewCfg, pstParam);
    pstTmpCfgs = CamOsMemCalloc(u32ViewNum, sizeof(LDC_GENBIN_Bin_t));
    for (u32Index = 0; u32Index < u32ViewNum; u32Index++)
    {
        if (pstViewCfg->stEptzCfg.pstLibParamList[u32Index].tconfig_para.ldc_mode == LDC_MODE_INVALID)
        {
            DBG_INFO("u32Index%d no need genbin\n", u32Index);
            pstTmpCfgs[s32Array].eType = E_LDC_GENBIN_TYPE_BUTT;
            s32Array++;
            continue;
        }
        s32Ret = _LDC_EPTZ_GenViewBin(pstChnInfo, pstViewCfg, pstParam, u32Index, &pstTmpCfgs[s32Array]);
        if (s32Ret == MI_ERR_LDC_BUSY)
        {
            continue;
        }
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        pstTmpCfgs[s32Array].eType = E_LDC_GENBIN_TYPE_LDC;
        DBG_INFO("bin:0x%x 0x%x 0x%x 0x%x\n", ((MI_U8 *)pstTmpCfgs[s32Array].stBuf.pUsrVirAddr)[0],
                 ((MI_U8 *)pstTmpCfgs[s32Array].stBuf.pUsrVirAddr)[1], ((MI_U8 *)pstTmpCfgs[s32Array].stBuf.pUsrVirAddr)[2],
                 ((MI_U8 *)pstTmpCfgs[s32Array].stBuf.pUsrVirAddr)[3]);
        DBG_INFO("succeed in getbin: viewid:%d s32Array:%d va:%px pa:%llx size:%u\n", u32Index, s32Array,
                 pstTmpCfgs[s32Array].stBuf.pUsrVirAddr, pstTmpCfgs[s32Array].stBuf.phyAddr,
                 pstTmpCfgs[s32Array].stBuf.u32BufSize);
        s32Array++;
    }
    *ppstCfg = pstTmpCfgs;
    *ps32ViewNum = s32Array;
    _LDC_EPTZ_AddCustomOffset(pstSetChnAttr->pstChnParam, pstTmpCfgs, s32Array);
    DBG_INFO("valid view num:%d \n", *ps32ViewNum);
    return MI_SUCCESS;

EXIT:
    for (u32Index = 0; u32Index < u32ViewNum; u32Index++)
    {
        _LDC_EPTZ_FreeViewBin(pstChnInfo, &pstTmpCfgs[u32Index].stBuf);
    }
    if (pstTmpCfgs != NULL)
    {
        CamOsMemRelease(pstTmpCfgs);
    }
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_EPTZ_GenBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr,
                        LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    MI_S32 s32Ret;
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;

    DBG_ENTER();
    if (m->s32Magic != LDC_EPTZ_MAGIC)
    {
        DBG_WRN("not init\n");
        return MI_SUCCESS;
    }
    s32Ret = _LDC_EPTZ_GenBinsByCfg(pstChnInfo, pstSetChnAttr, &m->stViewCfg, pstParam, ppstCfg, ps32CfgNum);
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_EPTZ_FreeBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum)
{
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;
    MI_U32 u32Index;
    LDC_GENBIN_Bin_t *pstCfg = *ppstCfg;

    DBG_ENTER();
    if (m->s32Magic != LDC_EPTZ_MAGIC)
    {
        DBG_WRN("not init\n");
        return MI_SUCCESS;
    }
    if (s32CfgNum == 0)
    {
        DBG_EXIT("invalid param");
        return MI_SUCCESS;
    }
    for (u32Index = 0; u32Index < s32CfgNum; u32Index++)
    {
        _LDC_EPTZ_FreeViewBin(pstChnInfo, &pstCfg[u32Index].stBuf);
    }
    CamOsMemRelease(*ppstCfg);
    *ppstCfg = NULL;
    DBG_EXIT();
    return MI_SUCCESS;
}

MI_S32 LDC_EPTZ_MapBorderInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t phandle)
{
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)phandle;
    LDC_EPTZ_MapBorderHandle_t *pstMapBorderHandle;
    LDC_EPTZ_MapBorderInfo_t *pstMapBorderInfo;

    if (m->hMapBorder != 0)
    {
        DBG_INFO("inited\n");
        return MI_SUCCESS;
    }
    pstMapBorderHandle = CamOsMemCalloc(1, sizeof(LDC_EPTZ_MapBorderHandle_t));
    if (pstMapBorderHandle == NULL)
    {
        DBG_ERR("failed to alloc mem\n");
        goto EXIT;
    }
    m->hMapBorder = (MI_VIRT)pstMapBorderHandle;
    pstMapBorderInfo = CamOsMemCalloc(1, sizeof(LDC_EPTZ_MapBorderInfo_t));
    if (pstMapBorderInfo == NULL)
    {
        DBG_ERR("fail to alloc p_pfmode_para_in\n");
        goto EXIT;
    }
    pstMapBorderHandle->pMapBorderInfo = pstMapBorderInfo;
    pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in = CamOsMemCalloc(1, sizeof(mi_eptz_para));
    if (pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in == NULL)
    {
        DBG_ERR("fail to alloc p_pfmode_para_in\n");
        goto EXIT;
    }
    pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out = CamOsMemCalloc(1, sizeof(mi_eptz_para));
    if (pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out == NULL)
    {
        DBG_ERR("fail to alloc p_pfmode_para_in\n");
        goto EXIT;
    }
    return MI_SUCCESS;

EXIT:
    LDC_EPTZ_MapBorderDeInit(pstChnInfo, phandle);
    return MI_ERR_LDC_NOMEM;
}

MI_S32 LDC_EPTZ_MapBorderDeInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle)
{
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;

    DBG_ENTER();
    if (m == NULL)
    {
        DBG_INFO("not inited\n");
        return MI_SUCCESS;
    }
    if (m->hMapBorder != 0)
    {
        LDC_EPTZ_MapBorderHandle_t *pstMapBorderHandle = (LDC_EPTZ_MapBorderHandle_t *)m->hMapBorder;
        LDC_EPTZ_MapBorderInfo_t *pstMapBorderInfo = pstMapBorderHandle->pMapBorderInfo;

        if (pstMapBorderInfo != NULL)
        {
            if (pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in != NULL)
            {
                CamOsMemRelease(pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in);
            }
            if (pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out != NULL)
            {
                CamOsMemRelease(pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out);
            }
            MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, &pstMapBorderHandle->pMapBorderInfo->stLibBuf);
            CamOsMemRelease(pstMapBorderHandle->pMapBorderInfo);
        }
        CamOsMemRelease(pstMapBorderHandle);
    }
    m->hMapBorder = 0;
    DBG_EXIT();
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_SetChnParamUser(mi_ldc_ChnParamUser_t *pstChnParamUser, mi_eptz_para *pEptzParam, MI_U32 u32Index)
{
    mi_eptz_chnattr_t *pstEptzChnAttr = CamOsMemCalloc(1, sizeof(mi_eptz_chnattr_t));

    if (pstEptzChnAttr == NULL)
    {
        DBG_ERR("alloc pstEptzChnAttr buf\n");
        return MI_ERR_LDC_NOMEM;
    }
    if (pEptzParam->tconfig_para.ldc_mode == LDC_MODE_MAP2BIN)
    {
        mi_ldc_ViewParaUser_t *pstViewParaUser = &pstChnParamUser->stViewPara[u32Index];

        if (pstViewParaUser->stMapInfo.stXmap.pUsrVirAddr == NULL || pstViewParaUser->stMapInfo.stXmap.u32BufSize == 0
            || pstViewParaUser->stMapInfo.stYmap.pUsrVirAddr == NULL || pstViewParaUser->stMapInfo.stYmap.u32BufSize == 0)
        {
            DBG_ERR("view%d invalid mapinfo\n", u32Index);
            goto EXIT;
        }
        pstEptzChnAttr->pfloatXmapAddr = pstViewParaUser->stMapInfo.stXmap.pUsrVirAddr;
        pstEptzChnAttr->u32FloatXmapSize = pstViewParaUser->stMapInfo.stXmap.u32BufSize;
        pstEptzChnAttr->pfloatYmapAddr = pstViewParaUser->stMapInfo.stYmap.pUsrVirAddr;
        pstEptzChnAttr->u32FloatYmapSize = pstViewParaUser->stMapInfo.stYmap.u32BufSize;
    }
    else
    {
        if (pstChnParamUser->stCalibInfo.pUsrVirAddr == NULL || pstChnParamUser->stCalibInfo.u32BufSize == 0)
        {
            DBG_ERR("invalid calibInfo\n");
            goto EXIT;
        }
        pstEptzChnAttr->pCalibPolyBinAddr = pstChnParamUser->stCalibInfo.pUsrVirAddr;
        pstEptzChnAttr->u32CalibPolyBinSize = pstChnParamUser->stCalibInfo.u32BufSize;
        if ((pEptzParam->tconfig_para.calib_type == 1 || pEptzParam->tconfig_para.calib_type == 3)
            && world2cam_calib_check(pstEptzChnAttr, pEptzParam->tconfig_para.calib_type == 3) != MI_EPTZ_ERR_NONE)
        {
            DBG_ERR("damaged calibration data\n");
            goto EXIT;
        }
    }
    pEptzParam->tconfig_para.ptchnattr = pstEptzChnAttr;
    return MI_SUCCESS;

EXIT:
    CamOsMemRelease(pstEptzChnAttr);
    pEptzParam->tconfig_para.ptchnattr = NULL;
    return MI_ERR_LDC_ILLEGAL_PARAM;
}

static void _LDC_EPTZ_SetMapBorderPara(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_MapBorderInfo_t *pstMapBorderInfo, MI_U32 u32RegionId)
{
    mi_ldc_ViewPara_t *pViewParam = &pstChnInfo->pstChnParam->stViewPara[u32RegionId];

    CamOsMemcpy(pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in, &pViewParam->stEptzPara, sizeof(mi_eptz_para));
    _LDC_EPTZ_SetChnParamUser(&pstChnInfo->stChnParamUser, pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in, u32RegionId);
    CamOsMemcpy(pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out,
                &pstChnInfo->pstChnParam->stViewPara[pViewParam->u32MapRegionId].stEptzPara, sizeof(mi_eptz_para));
    _LDC_EPTZ_SetChnParamUser(&pstChnInfo->stChnParamUser, pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out,
                              pViewParam->u32MapRegionId);
}

static void _LDC_EPTZ_ReleaseMapBorderPara(LDC_EPTZ_MapBorderInfo_t *pstMapBorderInfo)
{
    if (pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in->tconfig_para.ptchnattr != NULL)
    {
        CamOsMemRelease(pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in->tconfig_para.ptchnattr);
        pstMapBorderInfo->stMapBouderConf.p_pfmode_para_in->tconfig_para.ptchnattr = NULL;
    }
    if (pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out->tconfig_para.ptchnattr != NULL)
    {
        CamOsMemRelease(pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out->tconfig_para.ptchnattr);
        pstMapBorderInfo->stMapBouderConf.p_pfmode_para_out->tconfig_para.ptchnattr = NULL;
    }
}

MI_S32 LDC_EPTZ_GetMapBorderSize(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, MI_U32 u32RegionId,
                                 MI_U32 *pu32MapBorderSize)
{
    MI_U32 u32LibBufferSize;
    MI_S32 s32Index;
    LDC_EPTZ_MapBorderInfo_t *pstMapBorderInfo;
    MI_S32 s32Ret = MI_SUCCESS;
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;

    DBG_ENTER();
    if (m == NULL)
    {
        DBG_ERR("not inited\n");
        return MI_ERR_LDC_FAIL;
    }
    pstMapBorderInfo = ((LDC_EPTZ_MapBorderHandle_t *)m->hMapBorder)->pMapBorderInfo;
    _LDC_EPTZ_SetMapBorderPara(pstChnInfo, pstMapBorderInfo, u32RegionId);

    u32LibBufferSize = mi_eptz_get_pf_buffer_info(&pstMapBorderInfo->stMapBouderConf);
    if (pstMapBorderInfo->stLibBuf.u32BufSize < u32LibBufferSize)
    {
        MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, &pstMapBorderInfo->stLibBuf);
        pstMapBorderInfo->stLibBuf.u32BufSize = u32LibBufferSize;
        if (MI_LDC_AllocLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, (MI_U8 *)"map-border-lib-workbuf",
                                   &pstMapBorderInfo->stLibBuf, u32LibBufferSize)
            != MI_SUCCESS)
        {
            s32Ret = MI_ERR_LDC_NOMEM;
            DBG_ERR("fail to alloc memory, size=[%d]\n", u32LibBufferSize);
            goto EXIT;
        }
    }
    pstMapBorderInfo->pEptzHandle =
        mi_eptz_runtime_pf_init(pstMapBorderInfo->stLibBuf.pUsrVirAddr, u32LibBufferSize, &pstMapBorderInfo->stMapBouderConf);
    if (pstMapBorderInfo->pEptzHandle == NULL)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("EPTZ init error\n");
        goto EXIT;
    }
    *pu32MapBorderSize = 0;
    for (s32Index = 0; s32Index < 4; s32Index++)
    {
        *pu32MapBorderSize += pstMapBorderInfo->stMapBouderConf.pf_buffer.edgePointNum[s32Index];
    }

EXIT:
    _LDC_EPTZ_ReleaseMapBorderPara(pstMapBorderInfo);
    if (s32Ret != MI_SUCCESS)
    {
        MI_LDC_FreeLdcImplBuf(pstChnInfo->u8DevId, pstChnInfo->u16ChnId, &pstMapBorderInfo->stLibBuf);
    }
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_EPTZ_GenMapBorderData(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, MI_U32 u32RegionId,
                                 MI_LDC_Point_t *pMapBorderData)
{
    mi_eptz_err errState;
    LDC_EPTZ_MapBorderInfo_t *pstMapBorderInfo;
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER();
    if (m == NULL)
    {
        DBG_ERR("not inited\n");
        return MI_ERR_LDC_FAIL;
    }
    pstMapBorderInfo = ((LDC_EPTZ_MapBorderHandle_t *)m->hMapBorder)->pMapBorderInfo;
    if (pstMapBorderInfo == NULL)
    {
        DBG_ERR("The information of MapBorder is NULL\n");
        return MI_ERR_LDC_FAIL;
    }
    _LDC_EPTZ_SetMapBorderPara(pstChnInfo, pstMapBorderInfo, u32RegionId);
    errState = mi_eptz_runtime_pf_point(pstMapBorderInfo->pEptzHandle, &pstMapBorderInfo->stMapBouderConf, pMapBorderData, NULL);
    if (errState != MI_EPTZ_ERR_NONE)
    {
        s32Ret = MI_ERR_LDC_FAIL;
        DBG_ERR("[MI EPTZ ERR] =  %d !! \n", errState);
    }
    _LDC_EPTZ_ReleaseMapBorderPara(pstMapBorderInfo);
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_EPTZ_DeInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle)
{
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;

    DBG_ENTER();
    if (m->s32Magic != LDC_EPTZ_MAGIC)
    {
        DBG_WRN("not init\n");
        return MI_SUCCESS;
    }
    _LDC_EPTZ_DeInitEnv(pstChnInfo, &m->stViewCfg);
    _LDC_EPTZ_ReleaseCfg(&m->stViewCfg);
    CamOsMemRelease(m);
    DBG_EXIT();
    return MI_SUCCESS;
}

MI_S32 LDC_EPTZ_Init(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t *phandle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr,
                     LDC_GENBIN_Param_t *pstParam)
{
    MI_S32 s32Ret;
    MI_BOOL bUpdateScreen = FALSE;
    LDC_EPTZ_ModInfo_t *m;
    LDC_EPTZ_ViewConfig_t stViewCfg = {{0}};

    DBG_ENTER();
    m = CamOsMemCalloc(1, sizeof(LDC_EPTZ_ModInfo_t));
    if (m == NULL)
    {
        DBG_ERR("failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }
    s32Ret = _LDC_EPTZ_ParseCfg(pstSetChnAttr, &stViewCfg, &bUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_EXIT();
        goto EXIT;
    }
    s32Ret = _LDC_EPTZ_InitEnv(pstChnInfo, &stViewCfg, stViewCfg.stEptzCfg.pstLibParamList);
    if (s32Ret != MI_SUCCESS)
    {
        _LDC_EPTZ_ReleaseCfg(&stViewCfg);
        DBG_EXIT();
        goto EXIT;
    }
    m->stViewCfg = stViewCfg;
    m->s32Magic = LDC_EPTZ_MAGIC;
    *phandle = (LDC_EPTZ_Handle_t)m;
    DBG_EXIT();
    return MI_SUCCESS;

EXIT:
    CamOsMemRelease(m);
    return s32Ret;
}

MI_S32 LDC_EPTZ_UpdateCfg(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr,
                          LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret;
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)handle;
    LDC_EPTZ_ViewConfig_t stViewCfg = {{0}};

    DBG_ENTER();
    if (m->s32Magic != LDC_EPTZ_MAGIC)
    {
        DBG_WRN("not init\n");
        return MI_SUCCESS;
    }
    s32Ret = _LDC_EPTZ_ParseCfg(pstSetChnAttr, &stViewCfg, pbUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_EXIT();
        return s32Ret;
    }
    if (m->stViewCfg.stEptzCfg.stLibWorkBuf.phyAddr != 0)
    {
        _LDC_EPTZ_PassWorkBuf(pstChnInfo, &stViewCfg, &m->stViewCfg);
    }
    s32Ret = _LDC_EPTZ_GenBinsByCfg(pstChnInfo, pstSetChnAttr, &stViewCfg, pstParam, ppstCfg, ps32CfgNum);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("GetBin err\n");
        _LDC_EPTZ_DeInitEnv(pstChnInfo, &stViewCfg);
        _LDC_EPTZ_ReleaseCfg(&stViewCfg);
        DBG_EXIT();
        return s32Ret;
    }
    _LDC_EPTZ_ReleaseCfg(&m->stViewCfg);
    m->stViewCfg = stViewCfg;
    return MI_SUCCESS;
}

MI_S32 LDC_EPTZ_GetBoundaryParam(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT phandle, MI_LDC_BoundaryParam_t *pstBoundaryParam)
{
    LDC_EPTZ_ModInfo_t *m = (LDC_EPTZ_ModInfo_t *)phandle;
    boundary_info stBoundaryInfo = {0};
    mi_eptz_err errState;

    errState = mi_get_map_boundary(m->stViewCfg.stEptzCfg.hLib, &stBoundaryInfo);
    if (errState != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR("[mi_get_map_boundary ERR] =  %d !! ", errState);
        return MI_ERR_LDC_FAIL;
    }
    if (stBoundaryInfo.min_x >= stBoundaryInfo.max_x || stBoundaryInfo.min_y >= stBoundaryInfo.max_y)
    {
        DBG_ERR("[mi_get_map_boundary result ill: min_x[%d], max_x[%d], min_y[%d], max_y[%d]!!", stBoundaryInfo.min_x,
                stBoundaryInfo.max_x, stBoundaryInfo.min_y, stBoundaryInfo.max_y);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstBoundaryParam->s32BoundaryRight = stBoundaryInfo.max_x;
    pstBoundaryParam->s32BoundaryDown = stBoundaryInfo.max_y;
    pstBoundaryParam->s32BoundaryLeft = stBoundaryInfo.min_x;
    pstBoundaryParam->s32BoundaryUp = stBoundaryInfo.min_y;
    pstBoundaryParam->s32BoundaryWidth = stBoundaryInfo.map_w;
    pstBoundaryParam->s32BoundaryHeight = stBoundaryInfo.map_h;
    return MI_SUCCESS;
}
