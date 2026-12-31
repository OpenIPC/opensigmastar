#define MI_MODULE_NAME "vdec"

#include <stdlib.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdec_datatype.h"
#include "mi_vdec.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "vdec_framing.h"
#include "vdec_ioctl.h"

typedef struct MI_VDEC_FramingParams_s
{
    MI_U8 *pu8FramingBuf;
    MI_U32 u32RemainSize;
    MI_U32 u32FramingBufSize;
    MI_BOOL bStart;
    MI_VDEC_CodecType_e eCodecType;
    MI_VDEC_VideoMode_e eVideoMode;
} MI_VDEC_FramingParams_t;

static MI_VDEC_FramingParams_t _astFramingParams[33];

MI_MODULE_DEFINE()

MI_S32 MI_VDEC_InitDev(MI_VDEC_InitParam_t *pstVdecInitParam)
{
    MI_S32 s32Ret = MI_ERR_VDEC_FAILED;
    MI_VDEC_InitDev_t stInitDev;

    memset(&stInitDev, 0, sizeof(MI_VDEC_InitDev_t));
    stInitDev.stInitParam.bDisableLowLatency = pstVdecInitParam->bDisableLowLatency;
    s32Ret = MI_SYSCALL(MI_VDEC_INIT_DEV, &stInitDev);
    return s32Ret;
}

MI_S32 MI_VDEC_DeInitDev(void)
{
    MI_S32 s32Ret = MI_ERR_VDEC_FAILED;
    MI_U16 u16Value = 0;

    s32Ret = MI_SYSCALL(MI_VDEC_DE_INIT_DEV, &u16Value);
    return s32Ret;
}

MI_S32 MI_VDEC_CreateChn(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_CreateChn_t stCreateChn;

    memset(&stCreateChn, 0, sizeof(MI_VDEC_CreateChn_t));
    stCreateChn.VdecChn = VdecChn;
    memcpy(&stCreateChn.stChnAttr, pstChnAttr, sizeof(MI_VDEC_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_VDEC_CREATE_CHN, &stCreateChn);
    _astFramingParams[VdecChn].eVideoMode = pstChnAttr->eVideoMode;
    if (s32Ret == MI_SUCCESS && _astFramingParams[VdecChn].eVideoMode == E_MI_VDEC_VIDEO_MODE_STREAM)
    {
        _astFramingParams[VdecChn].u32FramingBufSize = 0x80000;
        if (_astFramingParams[VdecChn].pu8FramingBuf == NULL)
        {
            _astFramingParams[VdecChn].pu8FramingBuf = malloc(_astFramingParams[VdecChn].u32FramingBufSize);
            _astFramingParams[VdecChn].eCodecType = pstChnAttr->eCodecType;
        }
    }
    return s32Ret;
}

MI_S32 MI_VDEC_DestroyChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_DESTROY_CHN, &VdecChn);
    return s32Ret;
}

MI_S32 MI_VDEC_GetChnAttr(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_CreateChn_t stCreateChn;

    memset(&stCreateChn, 0, sizeof(MI_VDEC_CreateChn_t));
    stCreateChn.VdecChn = VdecChn;
    s32Ret = MI_SYSCALL(MI_VDEC_GET_CHN_ATTR, &stCreateChn);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnAttr, &stCreateChn.stChnAttr, sizeof(MI_VDEC_ChnAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VDEC_StartChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_START_CHN, &VdecChn);
    if (s32Ret == MI_SUCCESS)
    {
        _astFramingParams[VdecChn].bStart = 1;
        _astFramingParams[VdecChn].u32RemainSize = 0;
    }
    return s32Ret;
}

MI_S32 MI_VDEC_StopChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_STOP_CHN, &VdecChn);
    if (s32Ret == MI_SUCCESS)
    {
        _astFramingParams[VdecChn].bStart = 0;
    }
    return s32Ret;
}

MI_S32 MI_VDEC_GetChnStat(MI_U32 VdecChn, MI_VDEC_ChnStat_t *pstChnStat)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetChnStat_t stGetChnStat;

    memset(&stGetChnStat, 0, sizeof(MI_VDEC_GetChnStat_t));
    stGetChnStat.VdecChn = VdecChn;
    s32Ret = MI_SYSCALL(MI_VDEC_GET_CHN_STAT, &stGetChnStat);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnStat, &stGetChnStat.stChnStat, sizeof(MI_VDEC_ChnStat_t));
    }
    return s32Ret;
}

MI_S32 MI_VDEC_FlushChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = MI_ERR_VDEC_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_FLUSH_CHN, &VdecChn);
    return s32Ret;
}

MI_S32 MI_VDEC_ResetChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_RESET_CHN, &VdecChn);
    return s32Ret;
}

MI_S32 MI_VDEC_SetChnParam(MI_U32 VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetChnParam_t stGetChnParam;

    memset(&stGetChnParam, 0, sizeof(MI_VDEC_GetChnParam_t));
    stGetChnParam.VdecChn = VdecChn;
    memcpy(&stGetChnParam.stChnParam, pstChnParam, sizeof(MI_VDEC_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_VDEC_SET_CHN_PARAM, &stGetChnParam);
    return s32Ret;
}

MI_S32 MI_VDEC_GetChnParam(MI_U32 VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetChnParam_t stGetChnParam;

    memset(&stGetChnParam, 0, sizeof(MI_VDEC_GetChnParam_t));
    stGetChnParam.VdecChn = VdecChn;
    s32Ret = MI_SYSCALL(MI_VDEC_GET_CHN_PARAM, &stGetChnParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_VDEC_ChnParam_t));
    }
    return s32Ret;
}

static MI_S32 _MI_VDEC_CopyEsbufferFromUser(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf,
                                            MI_U8 *pu8UsrAddr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_ChnEsBuf_t stEsbuffer;

    memset(&stEsbuffer, 0, sizeof(MI_VDEC_ChnEsBuf_t));
    stEsbuffer.VdecChn = pstChnPort->u32ChnId;
    stEsbuffer.stBufConf.u32BufSize = pstBufConf->stRawCfg.u32Size;
    stEsbuffer.stBufConf.u64TargetPts = pstBufConf->u64TargetPts;
    stEsbuffer.stBufConf.pu8UsrAddr = pu8UsrAddr;
    s32Ret = MI_SYSCALL(MI_VDEC_COPY_ESBUFFER_FROM_USER, &stEsbuffer);
    return s32Ret;
}

static MI_S32 _MI_VDEC_SendFrame(MI_U32 VdecChn, MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufConf_t stBufCfg;

    stChnPort.eModId = E_MI_MODULE_ID_VDEC;
    stChnPort.u32DevId = 0;
    stChnPort.u32ChnId = VdecChn;
    stChnPort.u32PortId = 0;
    stBufCfg.eBufType = E_MI_SYS_BUFDATA_RAW;
    stBufCfg.u64TargetPts = pstVideoStream->u64PTS;
    stBufCfg.stRawCfg.u32Size = pstVideoStream->u32Len;
    if (pstVideoStream->pu8Addr == NULL)
    {
        DBG_ERR(266, "Get Buffer Error, pstVideoStream->pu8Addr is NULL\n");
        return E_MI_ERR_FAILED;
    }
    s32Ret = _MI_VDEC_CopyEsbufferFromUser(&stChnPort, &stBufCfg, pstVideoStream->pu8Addr);
    return s32Ret;
}

static void _MI_VDEC_ForceToPanic(void)
{
    while (1)
    {
        DBG_ERR(320, "Need To Panic\n");
    }
}

MI_S32 MI_VDEC_SendStream(MI_U32 VdecChn, MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32FrmBound;
    MI_U32 u32SendByte;
    MI_U8 *pu8CurPos;
    MI_VDEC_VideoStream_t stVideoStream;
    MI_S64 s64RemainLen;
    MI_U8 bBoundAlignStart;

    if (pstVideoStream == NULL)
    {
        return s32Ret;
    }
    if (pstVideoStream->u32Len == 0)
    {
        return s32Ret;
    }
    if (_astFramingParams[VdecChn].pu8FramingBuf != NULL &&
        _astFramingParams[VdecChn].eVideoMode == E_MI_VDEC_VIDEO_MODE_STREAM)
    {
        u32FrmBound = 0;
        u32SendByte = 0;
        pu8CurPos = NULL;
        s64RemainLen = 0;
        bBoundAlignStart = 0;
        if (_astFramingParams[VdecChn].u32RemainSize != 0)
        {
            MI_U32 u32CopyLen = 0;

            u32CopyLen = _astFramingParams[VdecChn].u32FramingBufSize - _astFramingParams[VdecChn].u32RemainSize;
            if (u32CopyLen == 0)
            {
                _MI_VDEC_ForceToPanic();
            }
            u32CopyLen = pstVideoStream->u32Len >= u32CopyLen ? u32CopyLen : pstVideoStream->u32Len;
            memcpy(&_astFramingParams[VdecChn].pu8FramingBuf[_astFramingParams[VdecChn].u32RemainSize],
                   pstVideoStream->pu8Addr, u32CopyLen);
            pu8CurPos = _astFramingParams[VdecChn].pu8FramingBuf;
        }
        s64RemainLen = pstVideoStream->u32Len + _astFramingParams[VdecChn].u32RemainSize;
        while (s64RemainLen >= 1)
        {
            if (_astFramingParams[VdecChn].bStart == 0)
            {
                _astFramingParams[VdecChn].u32RemainSize = 0;
                return s32Ret;
            }
            if (u32SendByte >= _astFramingParams[VdecChn].u32RemainSize)
            {
                pu8CurPos = &pstVideoStream->pu8Addr[u32SendByte - _astFramingParams[VdecChn].u32RemainSize];
            }
            if (pu8CurPos == NULL)
            {
                DBG_ERR(380, "Chn %d Cur pos is NULL.\n", VdecChn);
                return s32Ret;
            }
            u32FrmBound = get_next_frame_start_position(pu8CurPos, s64RemainLen, _astFramingParams[VdecChn].eCodecType,
                                                        &bBoundAlignStart);
            if (u32FrmBound != 0)
            {
                stVideoStream.u64PTS = pstVideoStream->u64PTS;
                stVideoStream.bEndOfFrame = 1;
                stVideoStream.bEndOfStream = 1;
                stVideoStream.pu8Addr = pu8CurPos;
                stVideoStream.u32Len = u32FrmBound;
                if (bBoundAlignStart)
                {
                    s32Ret = _MI_VDEC_SendFrame(VdecChn, &stVideoStream, s32MilliSec);
                }
                else
                {
                    DBG_ERR(398, "Chn(%d), eCodecType(%d), Start Pos Not Aligned Bound, Drop\n", VdecChn,
                            _astFramingParams[VdecChn].eCodecType);
                }
                if (s32Ret == MI_SUCCESS || !bBoundAlignStart)
                {
                    pu8CurPos += u32FrmBound;
                    u32SendByte += u32FrmBound;
                    s64RemainLen -= u32FrmBound;
                    continue;
                }
            }
            if (s64RemainLen >= _astFramingParams[VdecChn].u32FramingBufSize)
            {
                if (u32FrmBound == 0)
                {
                    DBG_ERR(415, "Framing Buffer Small, And Frame UnFound, Need To Panic\n");
                    _MI_VDEC_ForceToPanic();
                }
                DBG_WRN(419, "Framing Buffer Small, Need To Try Send Frame\n");
                s32MilliSec = 30;
            }
            else
            {
                if (u32SendByte >= _astFramingParams[VdecChn].u32RemainSize)
                {
                    memcpy(_astFramingParams[VdecChn].pu8FramingBuf, pu8CurPos, s64RemainLen);
                    _astFramingParams[VdecChn].u32RemainSize = s64RemainLen;
                }
                else
                {
                    MI_U8 *pu8TmpBuf = NULL;
                    MI_U32 u32FrmingBufLen = 0;

                    pu8TmpBuf = malloc(s64RemainLen);
                    if (pu8TmpBuf == NULL)
                    {
                        DBG_ERR(445, "Buffer Malloc Error\n");
                        return s32Ret;
                    }
                    u32FrmingBufLen = _astFramingParams[VdecChn].u32RemainSize - u32SendByte;
                    memcpy(pu8TmpBuf, pu8CurPos, u32FrmingBufLen);
                    memcpy(&pu8TmpBuf[u32FrmingBufLen], pstVideoStream->pu8Addr, s64RemainLen - u32FrmingBufLen);
                    memcpy(_astFramingParams[VdecChn].pu8FramingBuf, pu8TmpBuf, s64RemainLen);
                    _astFramingParams[VdecChn].u32RemainSize = s64RemainLen;
                    free(pu8TmpBuf);
                    pu8TmpBuf = NULL;
                }
                return MI_SUCCESS;
            }
        }
    }
    else
    {
        s32Ret = _MI_VDEC_SendFrame(VdecChn, pstVideoStream, s32MilliSec);
    }
    return s32Ret;
}

MI_S32 MI_VDEC_GetUserData(MI_U32 VdecChn, MI_VDEC_UserData_t *pstUserData, MI_S32 s32MilliSec)
{
    static MI_VDEC_GetUserData_t stGetUserData;
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    memset(&stGetUserData, 0, sizeof(MI_VDEC_GetUserData_t));
    stGetUserData.VdecChn = VdecChn;
    stGetUserData.u16DataLen = 2048;
    stGetUserData.s32MilliSec = s32MilliSec;
    s32Ret = MI_SYSCALL(MI_VDEC_GET_USER_DATA, &stGetUserData);
    if (s32Ret == MI_SUCCESS && stGetUserData.u16DataLen != 0)
    {
        pstUserData->pu8Addr = &stGetUserData.au8UserData[0];
        pstUserData->u32Len = stGetUserData.u16DataLen;
        pstUserData->bValid = stGetUserData.bValid;
    }
    else
    {
        pstUserData->pu8Addr = NULL;
        pstUserData->bValid = 0;
        pstUserData->u32Len = 0;
    }
    return s32Ret;
}

MI_S32 MI_VDEC_ReleaseUserData(MI_U32 VdecChn, MI_VDEC_UserData_t *pstUserData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = 0;
    return s32Ret;
}

MI_S32 MI_VDEC_SetDisplayMode(MI_U32 VdecChn, MI_VDEC_DisplayMode_e eDisplayMode)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetDisplayMode_t stGetDisplayMode;

    memset(&stGetDisplayMode, 0, sizeof(MI_VDEC_GetDisplayMode_t));
    stGetDisplayMode.VdecChn = VdecChn;
    stGetDisplayMode.eDisplayMode = eDisplayMode;
    s32Ret = MI_SYSCALL(MI_VDEC_SET_DISPLAY_MODE, &stGetDisplayMode);
    return s32Ret;
}

MI_S32 MI_VDEC_GetDisplayMode(MI_U32 VdecChn, MI_VDEC_DisplayMode_e *peDisplayMode)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetDisplayMode_t stGetDisplayMode;

    memset(&stGetDisplayMode, 0, sizeof(MI_VDEC_GetDisplayMode_t));
    stGetDisplayMode.VdecChn = VdecChn;
    s32Ret = MI_SYSCALL(MI_VDEC_GET_DISPLAY_MODE, &stGetDisplayMode);
    if (s32Ret == MI_SUCCESS)
    {
        *peDisplayMode = stGetDisplayMode.eDisplayMode;
    }
    return s32Ret;
}

MI_S32 MI_VDEC_SetOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(MI_VDEC_GetOutputPortAttr_t));
    stGetOutputPortAttr.VdecChn = VdecChn;
    memcpy(&stGetOutputPortAttr.stOutputPortAttr, pstOutputPortAttr, sizeof(MI_VDEC_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_VDEC_SET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    return s32Ret;
}

MI_S32 MI_VDEC_GetOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(MI_VDEC_GetOutputPortAttr_t));
    stGetOutputPortAttr.VdecChn = VdecChn;
    s32Ret = MI_SYSCALL(MI_VDEC_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr, sizeof(MI_VDEC_OutputPortAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VDEC_SetOutputPortLayoutMode(MI_VDEC_OutbufLayoutMode_e eBufTileMode)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetOutbufLayoutMode_t stGetBufTileMode;

    memset(&stGetBufTileMode, 0, sizeof(MI_VDEC_GetOutbufLayoutMode_t));
    stGetBufTileMode.eBufTileMode = eBufTileMode;
    s32Ret = MI_SYSCALL(MI_VDEC_SET_OUTPUT_PORT_LAYOUT_MODE, &stGetBufTileMode);
    return s32Ret;
}

MI_S32 MI_VDEC_GetOutputPortLayoutMode(MI_VDEC_OutbufLayoutMode_e *peBufTileMode)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_VDEC_GetOutbufLayoutMode_t stGetBufTileMode;

    memset(&stGetBufTileMode, 0, sizeof(MI_VDEC_GetOutbufLayoutMode_t));
    s32Ret = MI_SYSCALL(MI_VDEC_GET_OUTPUT_PORT_LAYOUT_MODE, &stGetBufTileMode);
    if (s32Ret == MI_SUCCESS)
    {
        *peBufTileMode = stGetBufTileMode.eBufTileMode;
    }
    return s32Ret;
}
