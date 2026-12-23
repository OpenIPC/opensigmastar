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
#include "../mi_ldc_impl_datatype.h"
#include "../inc/mi_ldc_bin_cfg.h"
#include "../mi_ldc_blending.h"
#include "../mi_ldc_pass.h"
#include "../mi_ldc_genbin.h"
#include "../mi_ldc_debug.h"
#include "../inc/ldc_dbin.h"
#include "../mi_ldc_common.h"

#define LDC_DBIN_MAGIC       0x56784322
#define LDC_DBIN_BIN_MAGIC   0x66666666
#define LDC_DBIN_MAX_BIN_NUM 16

struct LDC_DBIN_CfgBinHeader_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32BinType;
    MI_U32 u32BufSize;
    MI_U16 u16BinCount;
    MI_U16 u16BinIndex;
};

typedef struct LDC_DBIN_CfgBinHeader_s LDC_DBIN_CfgBinHeader_t;

struct LDC_DBIN_InitParam_s
{
    MI_LDC_IMPL_MmaBuf_t stConfigBuf;
};

typedef struct LDC_DBIN_InitParam_s LDC_DBIN_InitParam_t;

struct LDC_DBIN_ViewConfig_s
{
    LDC_DBIN_InitParam_t stInitParam;
};

typedef struct LDC_DBIN_ViewConfig_s LDC_DBIN_ViewConfig_t;

struct LDC_DBIN_ModInfo_s
{
    MI_S32 s32Magic;
    LDC_DBIN_ViewConfig_t stViewCfg;
};

typedef struct LDC_DBIN_ModInfo_s LDC_DBIN_ModInfo_t;

static inline MI_S32 _LDC_DBIN_ParseCfg(MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr, LDC_DBIN_ViewConfig_t *pstViewCfg, MI_BOOL *pbUpdateScreen)
{
    MI_S32                   index;
    MI_S32                   s32BinCount;
    MI_U32                   u32BufSize   = 0;
    MI_U32                   u32TotalSize = pstInerChnAttr->stConfigBuf.u32BufSize;
    LDC_DBIN_CfgBinHeader_t *pstheader    = (LDC_DBIN_CfgBinHeader_t *)pstInerChnAttr->stConfigBuf.pVirAddr;

    if (pstheader == NULL || u32TotalSize < sizeof(LDC_DBIN_CfgBinHeader_t))
    {
        return MI_ERR_LDC_FAIL;
    }

    if (pstheader->u32MagicNumber != LDC_DBIN_BIN_MAGIC || pstheader->u16BinCount > LDC_DBIN_MAX_BIN_NUM)
    {
        return MI_ERR_LDC_FAIL;
    }

    s32BinCount = pstheader->u16BinCount;
    for (index = 0; index < pstheader->u16BinCount; index++)
    {
        if (u32TotalSize - u32BufSize < sizeof(LDC_DBIN_CfgBinHeader_t))
        {
            return MI_ERR_LDC_FAIL;
        }
        pstheader = (LDC_DBIN_CfgBinHeader_t *)((char *)pstInerChnAttr->stConfigBuf.pVirAddr + u32BufSize);
        if (pstheader->u32MagicNumber != LDC_DBIN_BIN_MAGIC || pstheader->u16BinCount > LDC_DBIN_MAX_BIN_NUM)
        {
            return MI_ERR_LDC_FAIL;
        }
        if (pstheader->u32BufSize > u32TotalSize - u32BufSize - sizeof(LDC_DBIN_CfgBinHeader_t))
        {
            return MI_ERR_LDC_FAIL;
        }
        u32BufSize += pstheader->u32BufSize + sizeof(LDC_DBIN_CfgBinHeader_t);
    }

    if (index < s32BinCount || (u32TotalSize != u32BufSize && u32TotalSize - 1 != u32BufSize))
    {
        return MI_ERR_LDC_FAIL;
    }

    pstViewCfg->stInitParam.stConfigBuf = pstInerChnAttr->stConfigBuf;
    *pbUpdateScreen                     = TRUE;
    return MI_SUCCESS;
}

MI_S32 LDC_DBIN_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t *phandle, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam)
{
    MI_S32                s32Ret        = MI_SUCCESS;
    MI_BOOL               bUpdateScreen = FALSE;
    LDC_DBIN_ModInfo_t *  m             = NULL;
    LDC_DBIN_ViewConfig_t stViewCfg     = {{{0}}};

    LDC_IMPL_BUGON(123, pstChnInfo == NULL);
    LDC_IMPL_BUGON(124, pstSetChnAttr == NULL);
    LDC_IMPL_BUGON(125, pstParam == NULL);
    LDC_IMPL_BUGON(126, phandle == NULL);

    m = CamOsMemCalloc(1, sizeof(LDC_DBIN_ModInfo_t));
    if (m == NULL)
    {
        LDC_IMPL_ERR(131, "failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }

    s32Ret = _LDC_DBIN_ParseCfg(pstSetChnAttr, &stViewCfg, &bUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsMemRelease(m);
        return s32Ret;
    }

    m->s32Magic  = LDC_DBIN_MAGIC;
    m->stViewCfg = stViewCfg;
    *phandle     = (LDC_DBIN_Handle_t)m;
    return s32Ret;
}

MI_S32 LDC_DBIN_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle)
{
    LDC_DBIN_ModInfo_t *m = (LDC_DBIN_ModInfo_t *)handle;

    LDC_IMPL_BUGON(159, pstChnInfo == NULL);
    LDC_IMPL_BUGON(160, m == NULL);

    if (m->s32Magic != LDC_DBIN_MAGIC)
    {
        LDC_IMPL_WARN(164, "not init\n");
        return MI_SUCCESS;
    }

    CamOsMemRelease(m);
    return MI_SUCCESS;
}

static MI_S32 _LDC_DBIN_FreeViewBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBinCfg)
{
    if (pstBinCfg->phyAddr)
    {
        MI_LDC_COMMON_MemFree(pstChnInfo, pstBinCfg, TRUE);
    }
    memset(pstBinCfg, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
    return MI_SUCCESS;
}

static inline MI_S32 _LDC_DBIN_GenViewBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_ViewConfig_t *pstViewCfg, MI_LDC_GENBIN_Param_t *pstParam, MI_U32 u32ViewIndex, MI_LDC_GENBIN_Bin_t *pstCfgs, MI_BOOL bUpdate)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_S32                   s32Index;
    MI_U32                   u32BinOffset = 0;
    LDC_DBIN_CfgBinHeader_t *pstheader    = (LDC_DBIN_CfgBinHeader_t *)pstViewCfg->stInitParam.stConfigBuf.pVirAddr;
    MI_S32                   s32ViewNum   = pstheader->u16BinCount;

    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        pstheader = (LDC_DBIN_CfgBinHeader_t *)((char *)pstViewCfg->stInitParam.stConfigBuf.pVirAddr + u32BinOffset);
        if (pstheader->u16BinIndex == u32ViewIndex)
        {
            void *pCopyStart = pstheader + 1;

            if (pstheader->u32BinType == 0 && pstheader->u32BufSize)
            {
                pstCfgs->eType = E_MI_LDC_GENBIN_TYPE_LDC_MAPXY;
                s32Ret         = MI_LDC_COMMON_MemAlloc(pstChnInfo, "ldc-loadbin", &pstCfgs->stBuf, pstheader->u32BufSize, TRUE, FALSE);
            }
            else if (pstheader->u32BinType == 1 && pstheader->u32BufSize > sizeof(MI_LDC_BIN_Header_t))
            {
                pstCfgs->eType            = E_MI_LDC_GENBIN_TYPE_ST_REGION;
                pstCfgs->stBuf.u32Private = 0x201;
                pstCfgs->stBuf.u32BufSize = pstheader->u32BufSize - sizeof(MI_LDC_BIN_Header_t);
                s32Ret                    = MI_LDC_COMMON_MemAlloc(pstChnInfo, "ldc-regionbin", &pstCfgs->stBuf, pstCfgs->stBuf.u32BufSize, TRUE, FALSE);
            }
            else if (pstheader->u32BinType == 2 && pstheader->u32BufSize)
            {
                pstCfgs->eType            = E_MI_LDC_GENBIN_TYPE_ST_REGION;
                pstCfgs->stBuf.u32Private = 0x203;
                pstCfgs->stBuf.u32BufSize = pstheader->u32BufSize;
                s32Ret                    = MI_LDC_COMMON_MemAlloc(pstChnInfo, "ldc-regionbin", &pstCfgs->stBuf, pstCfgs->stBuf.u32BufSize, TRUE, FALSE);
            }
            else if (pstheader->u32BinType == 3 && pstheader->u32BufSize)
            {
                pstCfgs->eType            = E_MI_LDC_GENBIN_TYPE_LDC_MAPX;
                pstCfgs->stBuf.u32BufSize = pstheader->u32BufSize;
                s32Ret                    = MI_LDC_COMMON_MemAlloc(pstChnInfo, "ldc-loadbinX", &pstCfgs->stBuf, pstCfgs->stBuf.u32BufSize, TRUE, FALSE);
            }
            else
            {
                LDC_IMPL_ERR(248, "unKnown bin type:%d or size:%d \n", pstheader->u32BinType, pstheader->u32BufSize);
                return MI_ERR_LDC_FAIL;
            }

            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(253, "[MI DBIN ERR] =  %d !! \n", s32Ret);
                return MI_ERR_LDC_NOMEM;
            }

            memcpy(pstCfgs->stBuf.pVirAddr, pCopyStart, pstCfgs->stBuf.u32BufSize);
            return MI_SUCCESS;
        }
        u32BinOffset += pstheader->u32BufSize + sizeof(LDC_DBIN_CfgBinHeader_t);
    }

    return MI_ERR_LDC_FAIL;
}

static MI_S32 _LDC_DBIN_GenBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_ViewConfig_t *pstViewCfg, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32ViewNum)
{
    MI_S32                   s32Ret     = MI_SUCCESS;
    MI_S32                   s32Index   = 0;
    MI_S32                   s32ViewNum = 0;
    MI_S32                   s32Array   = 0;
    MI_LDC_GENBIN_Bin_t *    pstTmpCfgs = NULL;
    LDC_DBIN_CfgBinHeader_t *pstheader  = NULL;

    LDC_IMPL_BUGON(281, pstChnInfo == NULL);
    LDC_IMPL_BUGON(282, pstViewCfg == NULL);

    MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stBinGenTotalTime, FALSE);

    pstheader  = (LDC_DBIN_CfgBinHeader_t *)pstViewCfg->stInitParam.stConfigBuf.pVirAddr;
    s32ViewNum = pstheader->u16BinCount;
    pstTmpCfgs = CamOsMemCalloc(s32ViewNum, sizeof(MI_LDC_GENBIN_Bin_t));
    if (pstTmpCfgs == NULL)
    {
        LDC_IMPL_ERR(293, "failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }

    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        s32Ret = _LDC_DBIN_GenViewBin(pstChnInfo, pstViewCfg, pstParam, s32Index, &pstTmpCfgs[s32Index], TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            goto FAIL;
        }
    }

    MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stBinGenTotalTime, TRUE);
    *ppstCfg     = pstTmpCfgs;
    *ps32ViewNum = s32Index;
    return MI_SUCCESS;

FAIL:
    for (s32Array = 0; s32Array < s32ViewNum; s32Array++)
    {
        _LDC_DBIN_FreeViewBin(pstChnInfo, &pstTmpCfgs[s32Array].stBuf);
    }
    if (pstTmpCfgs)
    {
        CamOsMemRelease(pstTmpCfgs);
    }
    return s32Ret;
}

MI_S32 LDC_DBIN_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    LDC_DBIN_ModInfo_t *  m         = (LDC_DBIN_ModInfo_t *)handle;
    LDC_DBIN_ViewConfig_t stViewCfg = {{{0}}};

    LDC_IMPL_BUGON(349, pstChnInfo == NULL);
    LDC_IMPL_BUGON(350, m == NULL);
    LDC_IMPL_BUGON(351, pstSetChnAttr == NULL);
    LDC_IMPL_BUGON(352, pstParam == NULL);
    LDC_IMPL_BUGON(353, ppstCfg == NULL);
    LDC_IMPL_BUGON(354, ps32CfgNum == NULL);
    LDC_IMPL_BUGON(355, pbUpdateScreen == NULL);

    if (m->s32Magic != LDC_DBIN_MAGIC)
    {
        LDC_IMPL_WARN(359, "not init\n");
        return MI_SUCCESS;
    }

    s32Ret = _LDC_DBIN_ParseCfg(pstSetChnAttr, &stViewCfg, pbUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _LDC_DBIN_GenBins(pstChnInfo, &stViewCfg, pstParam, ppstCfg, ps32CfgNum);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(373, "GetBin err\n");
        return s32Ret;
    }

    m->stViewCfg = stViewCfg;
    return s32Ret;
}

MI_S32 LDC_DBIN_GenBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    LDC_DBIN_ModInfo_t *m = (LDC_DBIN_ModInfo_t *)handle;

    LDC_IMPL_BUGON(400, pstChnInfo == NULL);
    LDC_IMPL_BUGON(401, m == NULL);
    LDC_IMPL_BUGON(402, pstParam == NULL);
    LDC_IMPL_BUGON(403, ppstCfg == NULL);
    LDC_IMPL_BUGON(404, ps32CfgNum == NULL);

    if (m->s32Magic != LDC_DBIN_MAGIC)
    {
        LDC_IMPL_WARN(408, "not init\n");
        return MI_SUCCESS;
    }

    return _LDC_DBIN_GenBins(pstChnInfo, &m->stViewCfg, pstParam, ppstCfg, ps32CfgNum);
}

MI_S32 LDC_DBIN_FreeBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum)
{
    LDC_DBIN_ModInfo_t * m = (LDC_DBIN_ModInfo_t *)handle;
    MI_S32               s32Index;
    MI_S32               s32ViewNum = s32CfgNum;
    MI_LDC_GENBIN_Bin_t *pstCfg     = NULL;

    LDC_IMPL_BUGON(430, pstChnInfo == NULL);
    LDC_IMPL_BUGON(431, m == NULL);
    LDC_IMPL_BUGON(432, ppstCfg == NULL);

    if (m->s32Magic != LDC_DBIN_MAGIC)
    {
        LDC_IMPL_WARN(436, "not init\n");
        return MI_SUCCESS;
    }

    if (s32ViewNum == 0)
    {
        return MI_SUCCESS;
    }

    pstCfg = *ppstCfg;
    for (s32Index = 0; s32Index < s32ViewNum; s32Index++)
    {
        _LDC_DBIN_FreeViewBin(pstChnInfo, &pstCfg[s32Index].stBuf);
    }

    CamOsMemRelease(*ppstCfg);
    *ppstCfg = NULL;
    return MI_SUCCESS;
}
