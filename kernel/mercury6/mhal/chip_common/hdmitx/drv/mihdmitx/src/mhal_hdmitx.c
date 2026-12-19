#include "../../../hal/pub/hdmitx_debug.h"
#include "../pub/mhal_hdmitx_datatype.h"
#include "../../hdmitx/inc/drv_hdmitx_if.h"
#include "cam_os_wrapper.h"

#define PRINT_NONE "\33[m"
#define PRINT_RED  "\33[1;31m"

#define HDMITX_ERR(_fmt, _args...)                          \
    do                                                      \
    {                                                       \
        CamOsPrintf(PRINT_RED _fmt PRINT_NONE, ##_args);    \
    } while (0)

MhalHdmitxRet_e MhalHdmitxCreateInstance(void **pCtx, u32 u32Id);
MhalHdmitxRet_e MhalHdmitxGetInstance(void **pCtx, u32 u32Id);
MhalHdmitxRet_e MhalHdmitxDestroyInstance(void *pCtx);
MhalHdmitxRet_e MhalHdmitxSetAttrBegin(void *pCtx);
MhalHdmitxRet_e MhalHdmitxSetAttr(void *pCtx, MhalHdmitxAttrConfig_t *pstAttrCfg);
MhalHdmitxRet_e MhalHdmitxSetAttrEnd(void *pCtx);
MhalHdmitxRet_e MhalHdmitxSetMute(void *pCtx, MhalHdmitxMuteConfig_t *pstMuteCfg);
MhalHdmitxRet_e MhalHdmitxSetSignal(void *pCtx, MhalHdmitxSignalConfig_t *pstSignalCfg);
MhalHdmitxRet_e MhalHdmitxGetSinkInfo(void *pCtx, MhalHdmitxSinkInfoConfig_t *pstSinkInfoCfg);
MhalHdmitxRet_e MhalHdmitxSetInfoFrame(void *pCtx, MhalHdmitxInfoFrameConfig_t *pstInfoFrameCfg);
MhalHdmitxRet_e MhalHdmitxSetAnalogDrvCur(void *pCtx, MhalHdmitxAnaloDrvCurConfig_t *pstDrvCurCfg);
MhalHdmitxRet_e MhalHdmitxSetDebugLevel(void *pCtx, u32 u32DbgLevel);
MhalHdmitxRet_e MhalHdmitxSetHpdConfig(void *pCtx, MhalHdmitxHpdConfig_t *pstHpdCfg);

MhalHdmitxRet_e MhalHdmitxCreateInstance(void **pCtx, u32 u32Id)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 72);
    }
    else
    {
        enRet = DrvHdmitxIfCreateInstance(pCtx, u32Id);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxGetInstance(void **pCtx, u32 u32Id)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 89);
    }
    else
    {
        enRet = DrvHdmitxIfGetInstance(pCtx, u32Id);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxDestroyInstance(void *pCtx)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 107);
    }
    else
    {
        enRet = DrvHdmitxIfDestoryInstance(pCtx);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetAttrBegin(void *pCtx)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 124);
    }
    else
    {
        enRet = DrvHdmitxIfSetAttrBegin(pCtx);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetAttr(void *pCtx, MhalHdmitxAttrConfig_t *pstAttrCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstAttrCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 141);
    }
    else
    {
        enRet = DrvHdmitxIfSetAttr(pCtx, pstAttrCfg);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetAttrEnd(void *pCtx)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 158);
    }
    else
    {
        enRet = DrvHdmitxIfSetAttrEnd(pCtx);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetMute(void *pCtx, MhalHdmitxMuteConfig_t *pstMuteCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstMuteCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 175);
    }
    else
    {
        enRet = DrvHdmitxIfSetMute(pCtx, pstMuteCfg);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetSignal(void *pCtx, MhalHdmitxSignalConfig_t *pstSignalCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstSignalCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 192);
    }
    else
    {
        enRet = DrvHdmitxIfSetSignal(pCtx, pstSignalCfg);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxGetSinkInfo(void *pCtx, MhalHdmitxSinkInfoConfig_t *pstSinkInfoCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstSinkInfoCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 210);
    }
    else
    {
        enRet = DrvHdmitxIfGetSinkInfo(pCtx, pstSinkInfoCfg);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetInfoFrame(void *pCtx, MhalHdmitxInfoFrameConfig_t *pstInfoFrameCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstInfoFrameCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 228);
    }
    else
    {
        enRet = DrvHdmitxIfSetInfoFrame(pCtx, pstInfoFrameCfg);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetAnalogDrvCur(void *pCtx, MhalHdmitxAnaloDrvCurConfig_t *pstDrvCurCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstDrvCurCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 246);
    }
    else
    {
        enRet = DrvHdmitxIfSetAnalogDrvCur(pCtx, pstDrvCurCfg);
    }

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetDebugLevel(void *pCtx, u32 u32DbgLevel)
{
    MhalHdmitxRet_e enRet;

    enRet = DrvHdmitxIfSetDebugLevel(pCtx, u32DbgLevel);

    return enRet;
}

MhalHdmitxRet_e MhalHdmitxSetHpdConfig(void *pCtx, MhalHdmitxHpdConfig_t *pstHpdCfg)
{
    MhalHdmitxRet_e enRet;

    if (pCtx == NULL || pstHpdCfg == NULL)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param NULL\n", __FUNCTION__, 273);
    }
    else
    {
        enRet = DrvHdmitxIfSetHpdConfig(pCtx, pstHpdCfg);
    }

    return enRet;
}
