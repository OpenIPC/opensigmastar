#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../common/inc/drv_venc_sys.h"
#include "../../hal/i6e/common/inc/mhve_def.h"
#include "../../hal/i6e/fwVPU_if.h"
#include "vdi/vdi.h"
#include "vpuapi/vpuapi.h"
#include "../../hal/i6e/mhve_ios.h"
#include "../common/inc/drv_codec_module.h"
#include "../common/inc/drv_venc_module.h"
#include "inc/drv_venc_wrapper.h"

MS_S32 MHAL_MFE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev);
MS_S32 MHAL_MFE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_MFE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_MFE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_MFE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_MFE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_MFE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_MFE_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_MFE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_MFE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_MFE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_MFE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);

#define VEN_LOG_LEVEL_ERR 0

#define VLOG_ERR(fmt, ...)                                                                             \
    do                                                                                                 \
    {                                                                                                  \
        if (ven_log_filters[ven_log_tag].log_level >= VEN_LOG_LEVEL_ERR)                              \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__);     \
    } while (0)

#define CHECK_VERSION(ptr, type)                                                                              \
    ({                                                                                                        \
        MS_U32 _rval = 0;                                                                                     \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != 1)                       \
        {                                                                                                     \
            VLOG_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", (ptr)->stVerCtl.u32Size, \
                     sizeof(type), (ptr)->stVerCtl.u32Version, 1);                                            \
            _rval = 1;                                                                                        \
        }                                                                                                     \
        _rval;                                                                                                \
    })

#define CHECK_SUPPORT(line)                                                        \
    do                                                                             \
    {                                                                              \
        if (g_disable_mfe)                                                         \
        {                                                                          \
            CamOsPrintf("[ven-e]%s:%d H264 not support.\n", __FUNCTION__, line);  \
            return E_MHAL_ERR_NOT_SUPPORT;                                         \
        }                                                                          \
    } while (0)

extern uint8 g_disable_mfe;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MFE_DEFAULT;

MS_S32 MHAL_MFE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev)
{
    CHECK_SUPPORT(145);
    return MHAL_VENC_Wrapper_CreateDevice(u32DevId, phDev);
}

MS_S32 MHAL_MFE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    CHECK_SUPPORT(151);
    return MHAL_VENC_Wrapper_DestroyDevice(hDev);
}

MS_S32 MHAL_MFE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_SUPPORT(156);
    return MHAL_VENC_Wrapper_SetDevConfig(hDev, eType, pstParam);
}

MS_S32 MHAL_MFE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    if (eType == E_MHAL_VENC_DEV_SUPPORT)
    {
        MHAL_VENC_DevSupport_t *pstSupport = (MHAL_VENC_DevSupport_t *)pstParam;

        if (pstSupport == NULL)
            return E_MHAL_ERR_NULL_PTR;
        if (CHECK_VERSION(pstSupport, MHAL_VENC_DevSupport_t))
            return E_MHAL_ERR_ILLEGAL_PARAM;
        pstSupport->bSupport = !g_disable_mfe;
        return 0;
    }
    CHECK_SUPPORT(177);
    return MHAL_VENC_Wrapper_GetDevConfig(hDev, eType, pstParam);
}

MS_S32 MHAL_MFE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    CHECK_SUPPORT(184);
    return MHAL_VENC_Wrapper_CreateInstance(hDev,phInst,E_MHAL_VENC_MOD_TYPE_264E);
}

MS_S32 MHAL_MFE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    CHECK_SUPPORT(190);
    return MHAL_VENC_Wrapper_DestoryInstance(hInst);
}

MS_S32 MHAL_MFE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_SUPPORT(196);
    return MHAL_VENC_Wrapper_SetParam(hInst, eType, pstParam);
}

MS_S32 MHAL_MFE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_SUPPORT(203);
    return MHAL_VENC_Wrapper_GetParam(hInst, eType, pstParam);
}

MS_S32 MHAL_MFE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    CHECK_SUPPORT(210);
    return MHAL_VENC_Wrapper_EncodeOneFrame(hInst, pstInOutBuf);
}

MS_S32 MHAL_MFE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    CHECK_SUPPORT(217);
    return MHAL_VENC_Wrapper_EncodeFrameDone(hInst, pstEncRet);
}

MS_S32 MHAL_MFE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    CHECK_SUPPORT(224);
    return MHAL_VENC_Wrapper_QueryBufSize(hInst, pstParam);
}

MS_S32 MHAL_MFE_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    if (-1 < ven_log_filters[1].log_level)
    {
        CamOsPrintf("[ven-e][%s] MHAL_MFE_IsrProc not support now!!!! Replace with MHAL_MFE_GetEngStatus\n", ven_log_filters[1].tag_str);
        return 0;
    }
    return 0;
}

MS_S32 MHAL_MFE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    CHECK_SUPPORT(237);
    return MHAL_VENC_Wrapper_GetEngStatus(hDev, pstParam);
}

MS_S32 MHAL_MFE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    CHECK_SUPPORT(243);
    return MHAL_VENC_Wrapper_EncodeAddOutBuff(hDev, pstAddOutBuf);
}

MS_S32 MHAL_MFE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    CHECK_SUPPORT(249);
    return MHAL_VENC_Wrapper_EncodeCancel(hInst);
}

MS_S32 MHAL_MFE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    CHECK_SUPPORT(255);
    return MHAL_VENC_Wrapper_CheckInstanceStatus(hInst, penStatus);
}
