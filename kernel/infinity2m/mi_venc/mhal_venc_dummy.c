#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include "mhal_common.h"
#include "mhal_venc.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mhal_venc_dummy.h"

struct MHAL_VENC_DummyInstance_s
{
    MS_U32 u32LastSize;
    MS_U32 u32FrameId;
    MS_BOOL bUsed;
};

typedef struct MHAL_VENC_DummyInstance_s MHAL_VENC_DummyInstance_t;

struct MHAL_VENC_Dummy_Res_s
{
    MHAL_VENC_DummyInstance_t astInst[16];
};

typedef struct MHAL_VENC_Dummy_Res_s MHAL_VENC_Dummy_Dev_t;

MS_S32 MHAL_VENC_DummyCreateDevice(MS_U32 u32CoreId, MHAL_VENC_DEV_HANDLE *phDev);
inline MS_S32 MHAL_VENC_DummyGetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX type, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_DummyDestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
inline MS_S32 MHAL_VENC_DummyCreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_VENC_DummyDestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_VENC_DummyQueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstSize);
MS_S32 MHAL_VENC_DummySetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX type, MHAL_VENC_Param_t *pstParam);
inline MS_S32 MHAL_VENC_DummyGetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX type, MHAL_VENC_Param_t *pstParam);
static MS_S32 _MHAL_VENC_DummyCheckParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf);
static MS_S32 _MHAL_VENC_DummyGetInOutAddr(MHAL_VENC_InOutBuf_t *pInOutBuf, void **pIn, void **pOut);
inline MS_S32 MHAL_VENC_DummyEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf);
MS_S32 MHAL_VENC_DummyMfeEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf);
MS_S32 MHAL_VENC_DummyMheEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf);
MS_S32 MHAL_VENC_DummyJpegEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf);
MS_S32 MHAL_VENC_DummyEncodeDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pEncRet);
MS_S32 MHAL_VENC_DummyIsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_VENC_DummyWaitCmdQ(MHAL_VENC_INST_HANDLE hInst, void *pCmdQ);

MS_S32 MHAL_VENC_DummyCreateDevice(MS_U32 u32CoreId, MHAL_VENC_DEV_HANDLE *phDev)
{
    if (!phDev)
        return -1;

    *phDev = NULL;
    return 0;
}

inline MS_S32 MHAL_VENC_DummyGetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX type, MHAL_VENC_Param_t *pstParam)
{
    MHAL_VENC_ParamInt_t *pstParamInt = (MHAL_VENC_ParamInt_t *)pstParam;

    if (!hDev)
        return -1;

    switch (type)
    {
        case E_MHAL_VENC_HW_IRQ_NUM:
            if (pstParamInt->stVerCtl.u32Size != sizeof(MHAL_VENC_ParamInt_t) || pstParamInt->stVerCtl.u32Version != 1)
                return -2;
            pstParamInt->u32Val = 10000;
            break;
        case E_MHAL_VENC_HW_CMDQ_BUF_LEN:
            if (pstParamInt->stVerCtl.u32Size != sizeof(MHAL_VENC_ParamInt_t) || pstParamInt->stVerCtl.u32Version != 1)
                return -2;
            pstParamInt->u32Val = 0;
            break;
        case E_MHAL_VENC_HW_RESOLUTION_ALIGN:
            break;
        default:
            return -3;
    }

    return 0;
}

MS_S32 MHAL_VENC_DummyDestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    if (!hDev)
        return -1;

    return 0;
}

inline MS_S32 MHAL_VENC_DummyCreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    MHAL_VENC_Dummy_Dev_t *pstDev = (MHAL_VENC_Dummy_Dev_t *)hDev;
    int i;

    if (!hDev || !phInst)
        return -1;

    for (i = 0; i < 16; i++)
    {
        if (!pstDev->astInst[i].bUsed)
        {
            *phInst = &pstDev->astInst[i];
            pstDev->astInst[i].u32FrameId = 0;
            pstDev->astInst[i].u32LastSize = 0;
            pstDev->astInst[i].bUsed = TRUE;
            return 0;
        }
    }

    return -3;
}

MS_S32 MHAL_VENC_DummyDestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    MHAL_VENC_DummyInstance_t *pstInst = (MHAL_VENC_DummyInstance_t *)hInst;

    if (!hInst)
        return -1;

    pstInst->bUsed = FALSE;
    return 0;
}

MS_S32 MHAL_VENC_DummyQueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstSize)
{
    if (!hInst || !pstSize)
        return -1;

    pstSize->u32IntrAlBufSize = 100;
    pstSize->u32IntrRefBufSize = 200;
    return 0;
}

MS_S32 MHAL_VENC_DummySetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX type, MHAL_VENC_Param_t *pstParam)
{
    if (!hInst)
        return -1;

    switch (type)
    {
        case E_MHAL_VENC_264_RESOLUTION:
        case E_MHAL_VENC_265_RESOLUTION:
        case E_MHAL_VENC_JPEG_RESOLUTION:
            break;
        case E_MHAL_VENC_264_RC:
        case E_MHAL_VENC_265_RC:
            break;
        case E_MHAL_VENC_IDX_STREAM_ON:
        {
            MHAL_VENC_InternalBuf_t *pstInternalBuf = (MHAL_VENC_InternalBuf_t *)pstParam;

            if (pstInternalBuf->stVerCtl.u32Size != sizeof(MHAL_VENC_InternalBuf_t) || pstInternalBuf->stVerCtl.u32Version != 1)
                return -2;
            break;
        }
        case E_MHAL_VENC_IDX_STREAM_OFF:
            break;
        default:
            return -3;
    }

    return 0;
}

inline MS_S32 MHAL_VENC_DummyGetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX type, MHAL_VENC_Param_t *pstParam)
{
    if (!hInst)
        return -1;

    switch (type)
    {
        case E_MHAL_VENC_264_ROI:
        {
            MHAL_VENC_RoiCfg_t *pstRoiCfg = (MHAL_VENC_RoiCfg_t *)pstParam;

            if (pstRoiCfg->stVerCtl.u32Size != sizeof(MHAL_VENC_RoiCfg_t) || pstRoiCfg->stVerCtl.u32Version != 2)
                return -2;
            pstRoiCfg->stAttrRoiArea.bEnable = FALSE;
            break;
        }
        case E_MHAL_VENC_IDX_STREAM_OFF:
            break;
        default:
            return -3;
    }

    return 0;
}

static MS_S32 _MHAL_VENC_DummyCheckParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    if (!hInst || !pInOutBuf)
        return -1;

    if (pInOutBuf->pCmdQ)
        return -3;

    return 0;
}

static MS_S32 _MHAL_VENC_DummyGetInOutAddr(MHAL_VENC_InOutBuf_t *pInOutBuf, void **pIn, void **pOut)
{
    MS_BOOL bMap = FALSE;

    if (!pInOutBuf)
        return -14;

    *pIn = (void *)(uintptr_t)pInOutBuf->phyInputYUVBuf2;
    *pOut = (void *)(uintptr_t)pInOutBuf->phyInputYUVBuf3;

    if (!*pIn || !*pOut)
    {
        bMap = TRUE;
        *pIn = mi_sys_Vmap(pInOutBuf->phyInputYUVBuf1, 128, FALSE);
        if (!*pIn)
            return -4;

        *pOut = mi_sys_Vmap(pInOutBuf->phyOutputBuf, 128, FALSE);
        if (!*pOut)
        {
            mi_sys_UnVmap(*pIn);
            return -6;
        }
    }

    return bMap;
}

inline MS_S32 MHAL_VENC_DummyEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MS_S32 s32Ret;
    char *szYuv;
    char *szEs;
    char *szEsTmp;
    MHAL_VENC_DummyInstance_t *pstInst = (MHAL_VENC_DummyInstance_t *)hInst;
    const char *szPrefix = "dumy";
    size_t nLen = strlen(szPrefix);

    DBG_ENTER(316);

    s32Ret = _MHAL_VENC_DummyCheckParam(hInst, pInOutBuf);
    if (s32Ret)
        return s32Ret;

    s32Ret = _MHAL_VENC_DummyGetInOutAddr(pInOutBuf, (void **)&szYuv, (void **)&szEs);
    if (s32Ret < 0)
        return s32Ret;

    strcpy(szEs, szPrefix);
    szEsTmp = szEs + nLen;
    szEsTmp[0] = '0' + (pstInst->u32FrameId % 100) / 10;
    szEsTmp[1] = '0' + pstInst->u32FrameId % 10;
    szEsTmp[2] = '\0';
    pstInst->u32LastSize = nLen + 3;

    if (s32Ret == TRUE)
    {
        mi_sys_UnVmap(szYuv);
        mi_sys_UnVmap(szEs);
        DBG_EXIT_OK(338);
    }

    return -101;
}

MS_S32 MHAL_VENC_DummyMfeEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MS_S32 s32Ret;
    char *szYuv;
    char *szEs;
    char *szEsTmp;
    MHAL_VENC_DummyInstance_t *pstInst = (MHAL_VENC_DummyInstance_t *)hInst;
    const char *szPrefix = "h264";
    size_t nLen = strlen(szPrefix);

    DBG_ENTER(356);

    s32Ret = _MHAL_VENC_DummyCheckParam(hInst, pInOutBuf);
    if (s32Ret)
        return s32Ret;

    s32Ret = _MHAL_VENC_DummyGetInOutAddr(pInOutBuf, (void **)&szYuv, (void **)&szEs);
    if (s32Ret < 0)
        return s32Ret;

    strcpy(szEs, szPrefix);
    szEsTmp = szEs + nLen;
    szEsTmp[0] = '0' + (pstInst->u32FrameId % 100) / 10;
    szEsTmp[1] = '0' + pstInst->u32FrameId % 10;
    szEsTmp[2] = '\0';
    pstInst->u32LastSize = nLen + 3;

    if (s32Ret == TRUE)
    {
        mi_sys_UnVmap(szYuv);
        mi_sys_UnVmap(szEs);
    }

    return MI_SUCCESS;
}

MS_S32 MHAL_VENC_DummyMheEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MS_S32 s32Ret;
    char *szYuv;
    char *szEs;
    char *szEsTmp;
    MHAL_VENC_DummyInstance_t *pstInst = (MHAL_VENC_DummyInstance_t *)hInst;
    const char *szPrefix = "h265";
    size_t nLen = strlen(szPrefix);

    DBG_ENTER(395);

    s32Ret = _MHAL_VENC_DummyCheckParam(hInst, pInOutBuf);
    if (s32Ret)
        return s32Ret;

    s32Ret = _MHAL_VENC_DummyGetInOutAddr(pInOutBuf, (void **)&szYuv, (void **)&szEs);
    if (s32Ret < 0)
        return s32Ret;

    strcpy(szEs, szPrefix);
    szEsTmp = szEs + nLen;
    szEsTmp[0] = '0' + (pstInst->u32FrameId % 100) / 10;
    szEsTmp[1] = '0' + pstInst->u32FrameId % 10;
    szEsTmp[2] = '\0';
    pstInst->u32LastSize = nLen + 3;

    if (s32Ret == TRUE)
    {
        mi_sys_UnVmap(szYuv);
        mi_sys_UnVmap(szEs);
    }

    return MI_SUCCESS;
}

MS_S32 MHAL_VENC_DummyJpegEncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MS_S32 s32Ret;
    char *szYuv;
    char *szEs;
    char *szEsTmp;
    MHAL_VENC_DummyInstance_t *pstInst = (MHAL_VENC_DummyInstance_t *)hInst;
    const char *szPrefix = "jpeg";
    size_t nLen = strlen(szPrefix);

    DBG_ENTER(434);

    s32Ret = _MHAL_VENC_DummyCheckParam(hInst, pInOutBuf);
    if (s32Ret)
        return s32Ret;

    s32Ret = _MHAL_VENC_DummyGetInOutAddr(pInOutBuf, (void **)&szYuv, (void **)&szEs);
    if (s32Ret < 0)
        return s32Ret;

    strcpy(szEs, szPrefix);
    szEsTmp = szEs + nLen;
    szEsTmp[0] = '0' + (pstInst->u32FrameId % 100) / 10;
    szEsTmp[1] = '0' + pstInst->u32FrameId % 10;
    szEsTmp[2] = '\0';
    pstInst->u32LastSize = nLen + 3;

    if (s32Ret == TRUE)
    {
        mi_sys_UnVmap(szYuv);
        mi_sys_UnVmap(szEs);
    }

    return MI_SUCCESS;
}

MS_S32 MHAL_VENC_DummyEncodeDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pEncRet)
{
    MHAL_VENC_DummyInstance_t *pstInst = (MHAL_VENC_DummyInstance_t *)hInst;

    if (!hInst || !pEncRet)
        return -1;

    pEncRet->u32OutputBufUsed = pstInst->u32LastSize;
    pstInst->u32FrameId++;
    return 0;
}

MS_S32 MHAL_VENC_DummyIsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    return 0;
}

MS_S32 MHAL_VENC_DummyWaitCmdQ(MHAL_VENC_INST_HANDLE hInst, void *pCmdQ)
{
    return 0;
}

MHAL_VENC_Drv_t stDrvDummy = {
    .CreateDevice = MHAL_VENC_DummyCreateDevice,
    .DestroyDevice = MHAL_VENC_DummyDestroyDevice,
    .GetDevConfig = MHAL_VENC_DummyGetDevConfig,
    .IsrProc = MHAL_VENC_DummyIsrProc,
    .CreateInstance = MHAL_VENC_DummyCreateInstance,
    .DestroyInstance = MHAL_VENC_DummyDestroyInstance,
    .SetParam = MHAL_VENC_DummySetParam,
    .GetParam = MHAL_VENC_DummyGetParam,
    .EncodeOneFrame = MHAL_VENC_DummyEncodeOneFrame,
    .EncodeDone = MHAL_VENC_DummyEncodeDone,
    .QueryBufSize = MHAL_VENC_DummyQueryBufSize,
};

MHAL_VENC_Drv_t stDrvMhe = {
    .CreateDevice = MHAL_MHE_CreateDevice,
    .DestroyDevice = MHAL_MHE_DestroyDevice,
    .SetDevConfig = MHAL_MHE_SetDevConfig,
    .GetDevConfig = MHAL_MHE_GetDevConfig,
    .IsrProc = MHAL_MHE_IsrProc,
    .CreateInstance = MHAL_MHE_CreateInstance,
    .DestroyInstance = MHAL_MHE_DestroyInstance,
    .SetParam = MHAL_MHE_SetParam,
    .GetParam = MHAL_MHE_GetParam,
    .EncodeOneFrame = MHAL_MHE_EncodeOneFrame,
    .EncodeDone = MHAL_MHE_EncodeFrameDone,
    .EncodeAddOutBuff = MHAL_MHE_EncodeAddOutBuff,
    .QueryBufSize = MHAL_MHE_QueryBufSize,
    .GetEngStatus = MHAL_MHE_GetEngStatus,
    .CheckInstanceStatus = MHAL_MHE_CheckInstanceStatus,
};

MHAL_VENC_Drv_t stDrvMfe = {
    .CreateDevice = MHAL_MFE_CreateDevice,
    .DestroyDevice = MHAL_MFE_DestroyDevice,
    .SetDevConfig = MHAL_MFE_SetDevConfig,
    .GetDevConfig = MHAL_MFE_GetDevConfig,
    .IsrProc = MHAL_MFE_IsrProc,
    .CreateInstance = MHAL_MFE_CreateInstance,
    .DestroyInstance = MHAL_MFE_DestroyInstance,
    .SetParam = MHAL_MFE_SetParam,
    .GetParam = MHAL_MFE_GetParam,
    .EncodeOneFrame = MHAL_MFE_EncodeOneFrame,
    .EncodeDone = MHAL_MFE_EncodeFrameDone,
    .EncodeAddOutBuff = MHAL_MFE_EncodeAddOutBuff,
    .QueryBufSize = MHAL_MFE_QueryBufSize,
    .GetEngStatus = MHAL_MFE_GetEngStatus,
    .CheckInstanceStatus = MHAL_MFE_CheckInstanceStatus,
};

MHAL_VENC_Drv_t stDrvJpe = {
    .CreateDevice = MHAL_JPE_CreateDevice,
    .DestroyDevice = MHAL_JPE_DestroyDevice,
    .GetDevConfig = MHAL_JPE_GetDevConfig,
    .IsrProc = MHAL_JPE_IsrProc,
    .CreateInstance = MHAL_JPE_CreateInstance,
    .DestroyInstance = MHAL_JPE_DestroyInstance,
    .SetParam = MHAL_JPE_SetParam,
    .GetParam = MHAL_JPE_GetParam,
    .EncodeOneFrame = MHAL_JPE_EncodeOneFrame,
    .EncodeDone = MHAL_JPE_EncodeFrameDone,
    .EncodeCancel = MHAL_JPE_EncodeCancel,
    .EncodeAddOutBuff = MHAL_JPE_EncodeAddOutBuff,
    .QueryBufSize = MHAL_JPE_QueryBufSize,
    .GetEngStatus = MHAL_JPE_GetEngStatus,
    .CheckInstanceStatus = MHAL_JPE_CheckInstanceStatus,
};
