/*
 * Ifado differs from infinity6c in two answers: the camera mode has a second
 * byte with the number of exposures of an HDR picture, and the tool can ask for
 * the HDR fusion type.
 */
#include "iqserver_iq.h"

#pragma GCC visibility push(hidden)

MI_S32 MI_IQSERVER_GetCommonCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_GetCommonApi(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                                MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf);

#pragma GCC visibility pop

#define MI_IQSERVER_GetCameraMode MI_IQSERVER_GetCommonCameraMode
#define MI_IQSERVER_GetApi MI_IQSERVER_GetCommonApi
#include "../../infinity6c/libmi_iqserver/iqserver_iq.c"
#undef MI_IQSERVER_GetCameraMode
#undef MI_IQSERVER_GetApi

/* Exposures of one HDR picture, 0 without HDR. */
static MI_U8 _MI_IQSERVER_GetHdrExposures(void)
{
    MI_U32 u32GroupId = 0;
    MI_U32 u32Count = 0;
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(&stGroupAttr, 0, sizeof(stGroupAttr));
    if (MI_IQSERVER_GetVifBySensorPadID(MI_IQSERVER_GetSensorPad(), NULL, &u32GroupId) != 0)
    {
        IQSERVER_ERR("vif device not enable \n");
        return 0;
    }
    if (MI_VIF_GetDevGroupAttr(u32GroupId, &stGroupAttr) != 0)
    {
        IQSERVER_ERR("vif group attr fail.\n");
        return 0;
    }
    if (stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
        return 0;

    u32Count = __builtin_popcount(stGroupAttr.u8HDRExposureMask & 0x1F);

    return u32Count ? u32Count : 2;
}

MI_S32 MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 *ps32Mode = pCmdBuf->stBuffArray.pBufAddr;
    MI_U8 *pu8Answer = pGetBuf->stBuffArray.pBufAddr;

    if (ps32Mode == NULL || pu8Answer == NULL)
        return 0;

    if (*ps32Mode != E_MI_IQSERVER_MODE_HDR)
    {
        IQSERVER_ERR("Error parameter mode failed \n");
        return 0;
    }

    pu8Answer[1] = _MI_IQSERVER_GetHdrExposures();
    pu8Answer[0] = pu8Answer[1] != 0;
    IQSERVER_INFO("hdrMode: %d, count: %d\n", pu8Answer[0], pu8Answer[1]);
    pGetBuf->stBuffArray.u32ContentSize = 2;
    pGetBuf->u32Size = 2;
    MI_IQSERVER_SetExposureMode(0);

    return 0;
}

MI_S32 MI_IQSERVER_GetApi(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                          MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    MI_S32 ret = MI_IQSERVER_GetCommonApi(u32IspDev, u32IspChn, pCmdBuf, u32CmdLen, pGetBuf, pISPBuf);
    MI_U16 apiId = 0;
    MI_U16 paramNum = 1;
    MI_U32 paramOffset = 0;
    MI_ISP_ChnParam_t stChnParam;

    if (pCmdBuf == NULL || pGetBuf == NULL || pISPBuf == NULL || pCmdBuf->stBuffArray.pBufAddr == NULL
        || pGetBuf->stBuffArray.pBufAddr == NULL || pISPBuf->stBuffArray.pBufAddr == NULL || u32CmdLen < 2)
        return ret;

    apiId = *(MI_U16 *)pCmdBuf->stBuffArray.pBufAddr;
    if (apiId != ID_API_HDR_FUSION_TYPE)
        return ret;

    memset(&stChnParam, 0, sizeof(stChnParam));
    ret = MI_ISP_GetChnParam(u32IspDev, u32IspChn, &stChnParam);
    if (ret == 0)
    {
        IQSERVER_INFO("isp hdr fusion %d\n", stChnParam.eHDRFusionType);
        IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset, &stChnParam.eHDRFusionType, sizeof(MI_U32));
        pGetBuf->u32Size = pGetBuf->stBuffArray.u32ContentSize;
    }

    return ret;
}
