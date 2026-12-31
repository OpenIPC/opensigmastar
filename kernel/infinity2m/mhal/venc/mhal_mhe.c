#include "mhal_venc.h"
#include "mhve_def.h"

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_HAL;

MS_S32 MHAL_MHE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev)
{
    VEN_ERR("MHAL_MHE_CreateDevice not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    VEN_ERR("MHAL_MHE_DestroyDevice not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    VEN_ERR("MHAL_MHE_SetDevConfig not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    VEN_ERR("MHAL_MHE_GetDevConfig not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    VEN_ERR("MHAL_MHE_CreateInstance not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    VEN_ERR("MHAL_MHE_DestroyInstance not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    VEN_ERR("MHAL_MHE_SetParam not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    VEN_ERR("MHAL_MHE_GetParam not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    VEN_ERR("MHAL_MHE_EncodeOneFrame not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    VEN_ERR("MHAL_MHE_EncodeFrameDone not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    VEN_ERR("MHAL_MHE_QueryBufSize not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    VEN_ERR("MHAL_MHE_IsrProc not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    VEN_ERR("MHAL_MHE_GetEngStatus not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    VEN_ERR("MHAL_MHE_EncodeAddOutBuff not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    VEN_ERR("MHAL_MHE_EncodeCancel not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_MHE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    VEN_ERR("MHAL_MHE_CheckInstanceStatus not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}
