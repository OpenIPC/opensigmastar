#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../common/inc/drv_venc_module.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_venc.h"
#include "../inc/drv_venc_wrapper.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define CHECK_VERSION(ptr, type)                                                                              \
    ({                                                                                                        \
        MS_U32 _u32Val = 0;                                                                                   \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != 1)                       \
        {                                                                                                     \
            VEN_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n",                      \
                    (ptr)->stVerCtl.u32Size, sizeof(type), (ptr)->stVerCtl.u32Version, 1);                    \
            _u32Val = 1;                                                                                      \
        }                                                                                                     \
        _u32Val;                                                                                              \
    })

#define CHECK_DISABLE_MHE(line)                                                                               \
    do                                                                                                        \
    {                                                                                                         \
        if (g_bDisableMhe)                                                                                    \
        {                                                                                                     \
            CamOsPrintf("[ven-e]%s:%d disable mhe. g_bDisableMhe=0x%x.\n", __FUNCTION__, line, g_bDisableMhe); \
            return E_MHAL_ERR_NOT_SUPPORT;                                                                    \
        }                                                                                                     \
    } while (0)

extern uint8 g_bDisableMhe;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_DEFAULT;

MS_S32 MHAL_MHE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    CHECK_DISABLE_MHE(156);
    return MHAL_VENC_Wrapper_CreateDevice(u32DevId, ppstDevHandle);
}

MS_S32 MHAL_MHE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    CHECK_DISABLE_MHE(163);
    return MHAL_VENC_Wrapper_DestroyDevice(pstDevHandle);
}

MS_S32 MHAL_MHE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_DISABLE_MHE(169);
    return MHAL_VENC_Wrapper_SetDevConfig(pstDevHandle, eType, pstParam);
}

MS_S32 MHAL_MHE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    if (eType == E_MHAL_VENC_DEV_SUPPORT)
    {
        MHAL_VENC_DevSupport_t *pstDevSupport = (MHAL_VENC_DevSupport_t *)pstParam;

        if (pstDevSupport == NULL)
            return E_MHAL_ERR_NULL_PTR;

        if (CHECK_VERSION(pstDevSupport, MHAL_VENC_DevSupport_t))
            return E_MHAL_ERR_ILLEGAL_PARAM;

        pstDevSupport->bDevSupport = !g_bDisableMhe;
        return 0;
    }

    CHECK_DISABLE_MHE(190);
    return MHAL_VENC_Wrapper_GetDevConfig(pstDevHandle, eType, pstParam);
}

MS_S32 MHAL_MHE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle)
{
    CHECK_DISABLE_MHE(196);
    return MHAL_VENC_Wrapper_CreateInstance(pstDevHandle, ppstInstHandle, E_MHAL_VENC_MOD_TYPE_265E);
}

MS_S32 MHAL_MHE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    CHECK_DISABLE_MHE(202);
    return MHAL_VENC_Wrapper_DestoryInstance(pstInstHandle);
}

MS_S32 MHAL_MHE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_DISABLE_MHE(208);
    return MHAL_VENC_Wrapper_SetParam(pstInstHandle, eType, pstParam);
}

MS_S32 MHAL_MHE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    CHECK_DISABLE_MHE(214);
    return MHAL_VENC_Wrapper_GetParam(pstInstHandle, eType, pstParam);
}

MS_S32 MHAL_MHE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    CHECK_DISABLE_MHE(220);
    return MHAL_VENC_Wrapper_EncodeOneFrame(pstInstHandle, pstInOutBuf);
}

MS_S32 MHAL_MHE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet)
{
    CHECK_DISABLE_MHE(226);
    return MHAL_VENC_Wrapper_EncodeFrameDone(pstInstHandle, pstEncRet);
}

MS_S32 MHAL_MHE_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam)
{
    CHECK_DISABLE_MHE(232);
    return MHAL_VENC_Wrapper_QueryBufSize(pstInstHandle, pstParam);
}

MS_S32 MHAL_MHE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam)
{
    CHECK_DISABLE_MHE(238);
    return MHAL_VENC_Wrapper_GetEngStatus(pstDevHandle, pstParam);
}

MS_S32 MHAL_MHE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    CHECK_DISABLE_MHE(244);
    return MHAL_VENC_Wrapper_EncodeAddOutBuff(pstDevHandle, pstAddOutBuf);
}

MS_S32 MHAL_MHE_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    CHECK_DISABLE_MHE(250);
    return MHAL_VENC_Wrapper_EncodeCancel(pstInstHandle);
}

MS_S32 MHAL_MHE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *penStatus)
{
    CHECK_DISABLE_MHE(256);
    return MHAL_VENC_Wrapper_CheckInstanceStatus(pstInstHandle, penStatus);
}
