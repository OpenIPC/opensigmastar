#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../../mhal/include/common/mhal_common.h"
#include "../../../mhal/include/common/mhal_cmdq.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "../../../mhal/include/ldc/mhal_ldc.h"
#include "../../../interface/include/ldc/mi_eptz_linux.h"
#include "../mi_ldc_impl_datatype.h"
#include "../mi_ldc_blending.h"
#include "../mi_ldc_pass.h"
#include "../mi_ldc_genbin.h"
#include "../mi_ldc_debug.h"
#include "../inc/ldc_cvlib.h"
#include "../../../interface/include/ldc/mi_cv.h"
#include "../mi_ldc_common.h"

#define LDC_CVLIB_MAGIC      0x56784323
#define LDC_CVLIB_MEM_MAGIC  0x83b674f1
#define LDC_CVLIB_MEM_HEAD   sizeof(LDC_CVLIB_MemInfo_t)
#define LDC_CVLIB_KMALLOC_SZ 4096

struct LDC_CVLIB_Res_s
{
    void *hLib;
};

typedef struct LDC_CVLIB_Res_s LDC_CVLIB_Res_t;

struct LDC_CVLIB_InitParam_s
{
    MI_LDC_IMPL_MmaBuf_t stConfigBuf;
};

typedef struct LDC_CVLIB_InitParam_s LDC_CVLIB_InitParam_t;

struct LDC_CVLIB_ViewConfig_s
{
    LDC_CVLIB_InitParam_t stInitParam;
    LDC_CVLIB_Res_t stCvlibCfg;
    MI_CV_Map_Gen_Conf stMapGenCfg;
};

typedef struct LDC_CVLIB_ViewConfig_s LDC_CVLIB_ViewConfig_t;

struct LDC_CVLIB_ModInfo_s
{
    MI_S32 s32Magic;
    LDC_CVLIB_ViewConfig_t stViewCfg;
};

typedef struct LDC_CVLIB_ModInfo_s LDC_CVLIB_ModInfo_t;

struct LDC_CVLIB_MemInfo_s
{
    MI_S32 u32MagicNumber;
    MI_S32 u32DevId;
} __attribute__((aligned(32)));

typedef struct LDC_CVLIB_MemInfo_s LDC_CVLIB_MemInfo_t;

char g_buffName[64] = "cvlib-workbuf";

static MI_CV_RetCode_e _LDC_CVLIB_Malloc(MI_CV_BufBlock_t *pstBufBlock)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_LDC_IMPL_MmaBuf_t  stBuf          = {0};
    LDC_CVLIB_MemInfo_t * pstMemInfoHead = NULL;
    MI_LDC_IMPL_ModRes_t *pstModRes      = MI_LDC_COMMON_GetLdcModRes();

    LDC_IMPL_BUGON(65, pstBufBlock == NULL);
    LDC_IMPL_BUGON(66, pstBufBlock->u32BufSz == 0);

    if (pstBufBlock->u32BufSz < LDC_CVLIB_KMALLOC_SZ)
    {
        pstBufBlock->pBufAddr = CamOsMemAlloc(pstBufBlock->u32BufSz);
        if (pstBufBlock->pBufAddr == NULL)
        {
            LDC_IMPL_ERR(73, "alloc mem %d fail\n", pstBufBlock->u32BufSz);
            return E_MI_CV_ERROR;
        }
        pstBufBlock->phyAddr = 0;
    }
    else
    {
        MI_U32                 u32DevId;
        MI_LDC_IMPL_DevInfo_t *pDevInfo     = NULL;
        MI_S32                 s32AllocSize = pstBufBlock->u32BufSz + LDC_CVLIB_MEM_HEAD;

        for (u32DevId = 0; u32DevId < 1; u32DevId++)
        {
            MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pDevInfo);
            if (pDevInfo)
            {
                break;
            }
        }

        s32Ret = MI_LDC_COMMON_MmaAlloc(pDevInfo, (MI_U8 *)g_buffName, &stBuf, s32AllocSize, TRUE, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_IMPL_ERR(95, "buffer allocate error: size %d\n", pstBufBlock->u32BufSz);
            return E_MI_CV_ERROR;
        }

        pstMemInfoHead                 = (LDC_CVLIB_MemInfo_t *)stBuf.pVirAddr;
        pstMemInfoHead->u32MagicNumber = LDC_CVLIB_MEM_MAGIC;
        pstMemInfoHead->u32DevId       = u32DevId;
        pstBufBlock->pBufAddr          = (char *)stBuf.pVirAddr + LDC_CVLIB_MEM_HEAD;
        pstBufBlock->phyAddr           = stBuf.phyAddr + LDC_CVLIB_MEM_HEAD;
    }

    pstModRes->u32CvCurMalloc += pstBufBlock->u32BufSz;
    pstModRes->u32CvPeakMalloc = pstModRes->u32CvPeakMalloc >= pstModRes->u32CvCurMalloc ? pstModRes->u32CvPeakMalloc : pstModRes->u32CvCurMalloc;
    return E_MI_CV_SUCCESS;
}

static MI_CV_RetCode_e _LDC_CVLIB_Free(MI_CV_BufBlock_t *pstBufBlock)
{
    MI_S32                 s32Ret         = MI_SUCCESS;
    MI_LDC_IMPL_MmaBuf_t   stBuf          = {0};
    LDC_CVLIB_MemInfo_t *  pstMemInfoHead = NULL;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo     = NULL;
    MI_LDC_IMPL_ModRes_t * pstModRes      = MI_LDC_COMMON_GetLdcModRes();

    if (pstBufBlock->pBufAddr == NULL)
    {
        return E_MI_CV_SUCCESS;
    }

    LDC_IMPL_BUGON(125, pstBufBlock->u32BufSz == 0);

    if (pstBufBlock->u32BufSz < LDC_CVLIB_KMALLOC_SZ)
    {
        CamOsMemRelease(pstBufBlock->pBufAddr);
        pstBufBlock->pBufAddr     = NULL;
        pstModRes->u32CvCurMalloc = pstModRes->u32CvCurMalloc > pstBufBlock->u32BufSz ? pstModRes->u32CvCurMalloc - pstBufBlock->u32BufSz : 0;
        pstBufBlock->u32BufSz     = 0;
    }
    else if (pstBufBlock->phyAddr)
    {
        pstMemInfoHead = (LDC_CVLIB_MemInfo_t *)((char *)pstBufBlock->pBufAddr - LDC_CVLIB_MEM_HEAD);
        if (pstMemInfoHead->u32MagicNumber != LDC_CVLIB_MEM_MAGIC)
        {
            LDC_IMPL_WARN(142, "mem managementer magic err\n");
            return E_MI_CV_SUCCESS;
        }

        s32Ret = MI_LDC_COMMON_GetLdcDevInfo(pstMemInfoHead->u32DevId, NULL, &pstDevInfo);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_LDC_FAIL;
        }

        stBuf.phyAddr    = pstBufBlock->phyAddr - LDC_CVLIB_MEM_HEAD;
        stBuf.pVirAddr   = pstMemInfoHead;
        stBuf.u32BufSize = pstBufBlock->u32BufSz + LDC_CVLIB_MEM_HEAD;
        s32Ret           = MI_LDC_COMMON_MmaFree(pstDevInfo, &stBuf, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            return E_MI_CV_ERROR;
        }
        pstModRes->u32CvCurMalloc = pstModRes->u32CvCurMalloc > pstBufBlock->u32BufSz ? pstModRes->u32CvCurMalloc - pstBufBlock->u32BufSz : 0;
    }
    else
    {
        LDC_IMPL_WARN(162, "pstBufBlock->phyAddr NULL, addr:%llu, size:%u\n", pstBufBlock->pBufAddr, pstBufBlock->u32BufSz);
    }

    return E_MI_CV_SUCCESS;
}

static MI_CV_RetCode_e _LDC_CVLIB_Flush(MI_CV_BufBlock_t *pstBufBlock)
{
    return E_MI_CV_SUCCESS;
}

static MI_S32 _LDC_CVLIB_ParseCfg(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr, LDC_CVLIB_ViewConfig_t *pstViewCfg, MI_BOOL *pbUpdateScreen)
{
    MI_CV_RetCode_e  eRet        = E_MI_CV_SUCCESS;
    MI_CV_Handle_t   hcv         = NULL;
    MI_CV_InitPara_t stInitParam = {{NULL}};
    MI_CV_BufBlock_t stInJsonBuf = {NULL};

    stInitParam.stCVCb.CVMalloc = _LDC_CVLIB_Malloc;
    stInitParam.stCVCb.CVFree   = _LDC_CVLIB_Free;
    stInitParam.stCVCb.CVFlush  = _LDC_CVLIB_Flush;

    eRet = MI_CV_Init(&hcv, &stInitParam);
    if (eRet != E_MI_CV_SUCCESS)
    {
        LDC_IMPL_ERR(189, "failed to MI_CV_Init:%d\n", eRet);
        return MI_ERR_LDC_FAIL;
    }

    stInJsonBuf.eBufType = E_MI_CV_BUFTYPE_CONTINUED;
    stInJsonBuf.pBufAddr = pstInerChnAttr->stConfigBuf.pVirAddr;
    stInJsonBuf.phyAddr  = pstInerChnAttr->stConfigBuf.phyAddr;
    stInJsonBuf.u32BufSz = pstInerChnAttr->stConfigBuf.u32BufSize;

    eRet = MI_CV_ParseStaticPara(&stInJsonBuf, &pstViewCfg->stMapGenCfg);
    if (eRet != E_MI_CV_SUCCESS)
    {
        LDC_IMPL_ERR(199, "failed to MI_CV_ParseStaticPara:%d\n", eRet);
        MI_CV_Deinit(hcv);
        return MI_ERR_LDC_FAIL;
    }

    pstViewCfg->stInitParam.stConfigBuf = pstInerChnAttr->stConfigBuf;
    pstViewCfg->stCvlibCfg.hLib         = hcv;
    *pbUpdateScreen                     = TRUE;
    return MI_SUCCESS;
}

MI_S32 LDC_CVLIB_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_Handle_t *phandle, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam)
{
    MI_S32                 s32Ret        = MI_SUCCESS;
    MI_BOOL                bUpdateScreen = FALSE;
    LDC_CVLIB_ModInfo_t *  m             = NULL;
    LDC_CVLIB_ViewConfig_t stViewCfg;

    memset(&stViewCfg, 0, sizeof(LDC_CVLIB_ViewConfig_t));

    LDC_IMPL_BUGON(225, pstChnInfo == NULL);
    LDC_IMPL_BUGON(226, pstSetChnAttr == NULL);
    LDC_IMPL_BUGON(227, pstParam == NULL);
    LDC_IMPL_BUGON(228, phandle == NULL);

    m = CamOsMemCalloc(1, sizeof(LDC_CVLIB_ModInfo_t));
    if (m == NULL)
    {
        LDC_IMPL_ERR(233, "failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }

    s32Ret = _LDC_CVLIB_ParseCfg(pstSetChnAttr, &stViewCfg, &bUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsMemRelease(m);
        return s32Ret;
    }

    m->s32Magic = LDC_CVLIB_MAGIC;
    memcpy(&m->stViewCfg, &stViewCfg, sizeof(LDC_CVLIB_ViewConfig_t));
    *phandle = (LDC_CVLIB_Handle_t)m;
    return s32Ret;
}

MI_S32 LDC_CVLIB_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_Handle_t handle)
{
    MI_CV_RetCode_e      eRet = E_MI_CV_SUCCESS;
    LDC_CVLIB_ModInfo_t *m    = (LDC_CVLIB_ModInfo_t *)handle;

    LDC_IMPL_BUGON(262, pstChnInfo == NULL);
    LDC_IMPL_BUGON(263, m == NULL);

    if (m->s32Magic != LDC_CVLIB_MAGIC)
    {
        LDC_IMPL_WARN(267, "not init\n");
        return MI_SUCCESS;
    }

    eRet = MI_CV_Deinit(m->stViewCfg.stCvlibCfg.hLib);
    CamOsMemRelease(m);
    return eRet;
}

static inline MI_S32 _LDC_CVLIB_FreeViewBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBinCfg)
{
    if (pstBinCfg->phyAddr)
    {
        MI_LDC_COMMON_MemFree(pstChnInfo, pstBinCfg, TRUE);
        memset(pstBinCfg, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    }
    return MI_SUCCESS;
}

static inline MI_BOOL _LDC_CVLIB_IsParamNoChanged(LDC_CVLIB_ViewConfig_t *pstCurViewCfg, LDC_CVLIB_ViewConfig_t *pstSetViewCfg, MI_LDC_GENBIN_Param_t *pstParam)
{
    MI_CV_Map_Gen_Conf *pstSetCfg  = pstSetViewCfg ? &pstSetViewCfg->stMapGenCfg : NULL;
    MI_CV_Map_Gen_Conf *pstCurCfg  = &pstCurViewCfg->stMapGenCfg;
    MI_BOOL             bNoChanged = TRUE;

    if (pstCurCfg == NULL)
    {
        return FALSE;
    }

    if (pstSetCfg)
    {
        bNoChanged &= pstCurCfg->moduleType == pstSetCfg->moduleType;
        bNoChanged &= pstCurCfg->imgWidth == pstSetCfg->imgWidth;
        bNoChanged &= pstCurCfg->imgHeight == pstSetCfg->imgHeight;
        bNoChanged &= pstCurCfg->gridSize == pstSetCfg->gridSize;
        bNoChanged &= pstCurCfg->cropwidth == pstSetCfg->cropwidth;
        bNoChanged &= pstCurCfg->cropheight == pstSetCfg->cropheight;
        bNoChanged &= pstCurCfg->offx == pstSetCfg->offx;
        bNoChanged &= pstCurCfg->offy == pstSetCfg->offy;
        bNoChanged &= pstCurCfg->rotationtype == pstSetCfg->rotationtype;
        bNoChanged &= pstCurCfg->crop_En == pstSetCfg->crop_En;
        bNoChanged &= pstCurCfg->correctAlpha == pstSetCfg->correctAlpha;
        bNoChanged &= pstCurCfg->correctBeta == pstSetCfg->correctBeta;
        bNoChanged &= memcmp(pstCurCfg->arrIntr, pstSetCfg->arrIntr, sizeof(pstCurCfg->arrIntr)) == 0;
        bNoChanged &= memcmp(pstCurCfg->arrExtr[0].R, pstSetCfg->arrExtr[0].R, sizeof(pstCurCfg->arrExtr[0].R)) == 0;
        bNoChanged &= memcmp(pstCurCfg->arrExtr[0].T, pstSetCfg->arrExtr[0].T, sizeof(pstCurCfg->arrExtr[0].T)) == 0;
    }

    if (pstParam)
    {
        bNoChanged &= pstCurCfg->cropwidth == pstParam->stCropRect.u16Width && pstCurCfg->cropwidth != 0;
        bNoChanged &= pstCurCfg->cropheight == pstParam->stCropRect.u16Height;
        bNoChanged &= pstCurCfg->offx == pstParam->stCropRect.u16X;
        bNoChanged &= pstCurCfg->offy == pstParam->stCropRect.u16Y;
        bNoChanged &= pstCurCfg->rotationtype == pstParam->eRotType;
    }

    return bNoChanged;
}

static inline MI_S32 _LDC_CVLIB_SetParam(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_ViewConfig_t *pstViewCfg, MI_LDC_GENBIN_Param_t *pstParam)
{
    MI_S32              s32Ret = MI_SUCCESS;
    MI_CV_RetCode_e     eRet   = E_MI_CV_SUCCESS;
    MI_CV_Map_Gen_Conf *pstCfg = &pstViewCfg->stMapGenCfg;
    MI_CV_Map_Gen_Conf  stCfgTmp;

    memcpy(&stCfgTmp, pstCfg, sizeof(MI_CV_Map_Gen_Conf));

    if (pstParam->stCropRect.u16Width && pstParam->stCropRect.u16Height)
    {
        pstCfg->cropwidth    = pstParam->stCropRect.u16Width;
        pstCfg->cropheight   = pstParam->stCropRect.u16Height;
        pstCfg->offx         = pstParam->stCropRect.u16X;
        pstCfg->offy         = pstParam->stCropRect.u16Y;
        pstCfg->rotationtype = pstParam->eRotType;
    }

    eRet = MI_CV_GenMap(pstViewCfg->stCvlibCfg.hLib, pstCfg);
    if (eRet != E_MI_CV_SUCCESS)
    {
        LDC_IMPL_ERR(393, "failed to MI_CV_GenMap:%d\n", eRet);
        memcpy(pstCfg, &stCfgTmp, sizeof(MI_CV_Map_Gen_Conf));
        s32Ret = eRet;
    }

    return s32Ret;
}

static inline MI_S32 _LDC_CVLIB_GenMapXBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_ViewConfig_t *pstViewCfg, MI_LDC_GENBIN_Bin_t **pstCfgs, MI_S32 *ps32ViewNum, MI_BOOL bUpdate)
{
    MI_S32               s32Ret     = MI_SUCCESS;
    MI_CV_RetCode_e      eRet       = E_MI_CV_SUCCESS;
    MI_CV_BufBlock_t     stDeltaMap = {NULL};
    MI_LDC_IMPL_MmaBuf_t stWorkBuf  = {0};
    MI_LDC_GENBIN_Bin_t *pstTmpCfgs = NULL;

    pstTmpCfgs = CamOsMemCalloc(1, sizeof(MI_LDC_GENBIN_Bin_t));
    if (pstTmpCfgs == NULL)
    {
        LDC_IMPL_ERR(555, "failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }

    eRet = MI_CV_GenBIN(pstViewCfg->stCvlibCfg.hLib, &stDeltaMap);
    if (eRet != E_MI_CV_SUCCESS)
    {
        LDC_IMPL_ERR(561, "failed to MI_CV_GenStitchInfo:%d\n", eRet);
        s32Ret = MI_ERR_LDC_FAIL;
        goto FAIL;
    }

    s32Ret = MI_LDC_COMMON_MemAlloc(pstChnInfo, "ldc-mapx-buf", &stWorkBuf, stDeltaMap.u32BufSz, TRUE, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(577, "failed to alloc mem\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto FAIL;
    }

    LDC_IMPL_BUGON(581, stDeltaMap.pBufAddr == NULL);
    memcpy(stWorkBuf.pVirAddr, stDeltaMap.pBufAddr, stDeltaMap.u32BufSz);
    pstTmpCfgs->stBuf = stWorkBuf;
    pstTmpCfgs->eType = E_MI_LDC_GENBIN_TYPE_LDC_MAPX;
    MI_CV_FreeBufBlock(&stDeltaMap);
    *ps32ViewNum = 1;
    *pstCfgs     = pstTmpCfgs;
    return MI_SUCCESS;

FAIL:
    if (stDeltaMap.pBufAddr)
    {
        MI_CV_FreeBufBlock(&stDeltaMap);
    }
    if (pstTmpCfgs->stBuf.pVirAddr)
    {
        MI_LDC_COMMON_MemFree(pstChnInfo, &pstTmpCfgs->stBuf, TRUE);
    }
    CamOsMemRelease(pstTmpCfgs);
    LDC_IMPL_ERR(620, "exit: 0x%x\n", s32Ret);
    return s32Ret;
}

static MI_S32 _LDC_CVLIB_GenBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_ViewConfig_t *pstViewCfg, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32ViewNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    LDC_IMPL_BUGON(631, pstChnInfo == NULL);
    LDC_IMPL_BUGON(632, pstViewCfg == NULL);

    MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stBinGenTotalTime, FALSE);

    s32Ret = _LDC_CVLIB_SetParam(pstChnInfo, pstViewCfg, pstParam);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _LDC_CVLIB_GenMapXBin(pstChnInfo, pstViewCfg, ppstCfg, ps32ViewNum, TRUE);

    MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stBinGenTotalTime, TRUE);
    return s32Ret;
}

MI_S32 LDC_CVLIB_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_Handle_t handle, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    LDC_CVLIB_ModInfo_t *  m      = (LDC_CVLIB_ModInfo_t *)handle;
    LDC_CVLIB_ViewConfig_t stViewCfg;

    memset(&stViewCfg, 0, sizeof(LDC_CVLIB_ViewConfig_t));

    LDC_IMPL_BUGON(674, pstChnInfo == NULL);
    LDC_IMPL_BUGON(675, m == NULL);
    LDC_IMPL_BUGON(676, pstSetChnAttr == NULL);
    LDC_IMPL_BUGON(677, pstParam == NULL);
    LDC_IMPL_BUGON(678, ppstCfg == NULL);
    LDC_IMPL_BUGON(679, ps32CfgNum == NULL);
    LDC_IMPL_BUGON(680, pbUpdateScreen == NULL);

    if (m->s32Magic != LDC_CVLIB_MAGIC)
    {
        LDC_IMPL_WARN(684, "not init\n");
        return MI_SUCCESS;
    }

    s32Ret = _LDC_CVLIB_ParseCfg(pstSetChnAttr, &stViewCfg, pbUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    if (_LDC_CVLIB_IsParamNoChanged(&m->stViewCfg, &stViewCfg, NULL))
    {
        LDC_IMPL_WARN(698, "Param No Changed\n");
        MI_CV_Deinit(stViewCfg.stCvlibCfg.hLib);
        *ps32CfgNum = 0;
        return MI_SUCCESS;
    }

    s32Ret = _LDC_CVLIB_GenBins(pstChnInfo, &stViewCfg, pstParam, ppstCfg, ps32CfgNum);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(707, "GetBin err\n");
        MI_CV_Deinit(stViewCfg.stCvlibCfg.hLib);
        return s32Ret;
    }

    MI_CV_Deinit(m->stViewCfg.stCvlibCfg.hLib);
    memcpy(&m->stViewCfg, &stViewCfg, sizeof(LDC_CVLIB_ViewConfig_t));
    return s32Ret;
}

MI_S32 LDC_CVLIB_GenBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_Handle_t handle, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    LDC_CVLIB_ModInfo_t *m = (LDC_CVLIB_ModInfo_t *)handle;

    LDC_IMPL_BUGON(732, pstChnInfo == NULL);
    LDC_IMPL_BUGON(733, m == NULL);
    LDC_IMPL_BUGON(734, pstParam == NULL);
    LDC_IMPL_BUGON(735, ppstCfg == NULL);
    LDC_IMPL_BUGON(736, ps32CfgNum == NULL);

    if (m->s32Magic != LDC_CVLIB_MAGIC)
    {
        LDC_IMPL_WARN(740, "not init\n");
        return MI_SUCCESS;
    }

    if (_LDC_CVLIB_IsParamNoChanged(&m->stViewCfg, NULL, pstParam) && !pstChnInfo->stInternalChnAttr.bCfgUpdated)
    {
        *ps32CfgNum = 0;
        return MI_SUCCESS;
    }

    return _LDC_CVLIB_GenBins(pstChnInfo, &m->stViewCfg, pstParam, ppstCfg, ps32CfgNum);
}

MI_S32 LDC_CVLIB_FreeBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_Handle_t handle, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum)
{
    LDC_CVLIB_ModInfo_t *m = (LDC_CVLIB_ModInfo_t *)handle;
    MI_S32               s32Index;
    MI_S32               s32ViewNum = s32CfgNum;
    MI_LDC_GENBIN_Bin_t *pstCfg     = NULL;

    LDC_IMPL_BUGON(768, pstChnInfo == NULL);
    LDC_IMPL_BUGON(769, m == NULL);
    LDC_IMPL_BUGON(770, ppstCfg == NULL);

    if (m->s32Magic != LDC_CVLIB_MAGIC)
    {
        LDC_IMPL_WARN(774, "not init\n");
        return MI_SUCCESS;
    }

    if (s32ViewNum == 0)
    {
        return MI_SUCCESS;
    }

    pstCfg = *ppstCfg;
    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        _LDC_CVLIB_FreeViewBin(pstChnInfo, &pstCfg[s32Index].stBuf);
    }

    CamOsMemRelease(*ppstCfg);
    *ppstCfg = NULL;
    return MI_SUCCESS;
}

MI_BOOL LDC_CVLIB_CheckDynamicParam(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_CVLIB_Handle_t handle, MI_LDC_GENBIN_Param_t *pstCurParam)
{
    MI_BOOL              bRet = TRUE;
    LDC_CVLIB_ModInfo_t *m    = (LDC_CVLIB_ModInfo_t *)handle;
    MI_CV_Map_Gen_Conf * pstChnCfg;

    LDC_IMPL_BUGON(803, pstChnInfo == NULL);
    LDC_IMPL_BUGON(804, m == NULL);
    LDC_IMPL_BUGON(805, pstCurParam == NULL);

    pstChnCfg = &m->stViewCfg.stMapGenCfg;

    bRet &= pstChnCfg->imgWidth == pstCurParam->u16InImg_W;
    bRet &= pstChnCfg->imgHeight == pstCurParam->u16InImg_H;
    bRet &= pstCurParam->stCropRect.u16X + pstCurParam->stCropRect.u16Width <= pstChnCfg->imgWidth;
    bRet &= pstCurParam->stCropRect.u16Y + pstCurParam->stCropRect.u16Height <= pstChnCfg->imgHeight;

    if (!bRet)
    {
        LDC_IMPL_WARN(821, "dynamic param not match chn param, chn param(w:%d, h:%d), dynamic param(w:%d, h:%d, offx:%d, offy:%d, cropw:%d, croph:%d)\n", pstChnCfg->imgWidth, pstChnCfg->imgHeight, pstCurParam->u16InImg_W,
                      pstChnCfg->imgHeight, pstCurParam->stCropRect.u16X, pstCurParam->stCropRect.u16Y, pstCurParam->stCropRect.u16Width, pstCurParam->stCropRect.u16Height);
    }

    return bRet;
}
