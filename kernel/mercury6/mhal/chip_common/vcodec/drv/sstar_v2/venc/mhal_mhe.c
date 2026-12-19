#include "../../common/inc/drv_venc_module.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../inc/drv_venc_wrapper.h"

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

#define CHECK_DISABLE_MHE(line)                                                                     \
    do                                                                                             \
    {                                                                                              \
        if (g_disable_mhe)                                                                         \
        {                                                                                          \
            CamOsPrintf("[ven-e]%s:%d disable mhe. g_disable_mhe=0x%x.\n", __FUNCTION__, line, g_disable_mhe); \
            return E_MHAL_ERR_NOT_SUPPORT;                                                         \
        }                                                                                          \
    } while (0)

extern uint8 g_disable_mhe;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_DEFAULT;

MS_S32 MHAL_MHE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev)
{
    g_disable_mhe = 0;
    CHECK_DISABLE_MHE(158);

    return MHAL_VENC_Wrapper_CreateDevice(u32DevId, phDev);
}

MS_S32 MHAL_MHE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    CHECK_DISABLE_MHE(165);
    return MHAL_VENC_Wrapper_DestroyDevice(hDev);
}

MS_S32 MHAL_MHE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_DISABLE_MHE(172);
    return MHAL_VENC_Wrapper_SetDevConfig(hDev, eType, pstParam);
}

MS_S32 MHAL_MHE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;

    g_disable_mhe = 0;
    CHECK_DISABLE_MHE(180);

    if (eType == E_MHAL_VENC_DEV_SUPPORT)
    {
        if (pstParam == NULL)
            return E_MHAL_ERR_NULL_PTR;
        if (CHECK_VERSION((MHAL_VCODEC_DevSupport_t *)pstParam, MHAL_VCODEC_DevSupport_t))
        {
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        ((MHAL_VCODEC_DevSupport_t *)pstParam)->bDevSupport = 1;
        return eError;
    }

    return MHAL_VENC_Wrapper_GetDevConfig(hDev, eType, pstParam);
}

MS_S32 MHAL_MHE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    CHECK_DISABLE_MHE(199);
    return MHAL_VENC_Wrapper_CreateInstance(hDev, phInst, E_MHAL_VENC_MOD_TYPE_265E);
}

MS_S32 MHAL_MHE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    CHECK_DISABLE_MHE(206);
    return MHAL_VENC_Wrapper_DestoryInstance(hInst);
}

MS_S32 MHAL_MHE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_DISABLE_MHE(213);
    return MHAL_VENC_Wrapper_SetParam(hInst, eType, pstParam);
}

MS_S32 MHAL_MHE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_DISABLE_MHE(220);
    return MHAL_VENC_Wrapper_GetParam(hInst, eType, pstParam);
}

MS_S32 MHAL_MHE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    CHECK_DISABLE_MHE(227);
    return MHAL_VENC_Wrapper_EncodeOneFrame(hInst, pstInOutBuf);
}

MS_S32 MHAL_MHE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    CHECK_DISABLE_MHE(234);
    return MHAL_VENC_Wrapper_EncodeFrameDone(hInst, pstEncRet);
}

MS_S32 MHAL_MHE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    CHECK_DISABLE_MHE(241);
    return MHAL_VENC_Wrapper_QueryBufSize(hInst, pstParam);
}

MS_S32 MHAL_MHE_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    CHECK_DISABLE_MHE(249);
    VLOG_ERR("MHAL_MHE_IsrProc not support now!!!! Replace with MHAL_MHE_GetEngStatus\n");
    return 0;
}

MS_S32 MHAL_MHE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    CHECK_DISABLE_MHE(257);
    return MHAL_VENC_Wrapper_GetEngStatus(hDev, pstParam);
}

MS_S32 MHAL_MHE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    CHECK_DISABLE_MHE(264);
    return MHAL_VENC_Wrapper_EncodeAddOutBuff(hDev, pstAddOutBuf);
}

MS_S32 MHAL_MHE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    CHECK_DISABLE_MHE(271);
    return MHAL_VENC_Wrapper_EncodeCancel(hInst);
}

MS_S32 MHAL_MHE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    CHECK_DISABLE_MHE(278);
    return MHAL_VENC_Wrapper_CheckInstanceStatus(hInst, penStatus);
}
