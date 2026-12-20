#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_vdec version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181454
#define MI_MODULE_NAME "vdec"

#include <stdlib.h>
#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_vdec_datatype.h"
#include "vdec_ioctl.h"
#include "mi_print.h"
#include "vdec_framing.h"

#define VDEC_FRAMING_BUF_SIZE (512 * 1024)
#define VDEC_MAX_CHN_NUM 33

typedef struct MI_VDEC_FramingParams_s
{
    MI_U8 *pu8FramingBuf;
    MI_U32 u32RemainSize;
    MI_U32 u32FramingBufSize;
    MI_BOOL bStart;
    MI_VDEC_CodecType_e eCodecType;
    MI_VDEC_VideoMode_e eVideoMode;
} MI_VDEC_FramingParams_t;

MI_MODULE_DEFINE()

static MI_VDEC_FramingParams_t _astFramingParams[VDEC_MAX_CHN_NUM];

MI_S32 MI_VDEC_CreateDev(MI_VDEC_DEV VdecDev, MI_VDEC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_InitDev_t stInitDev;

    memcpy(&stInitDev.stInitParam, pstInitParam, sizeof(MI_VDEC_InitParam_t));

    s32Ret = MI_SYSCALL(MI_VDEC_INIT_DEV, &stInitDev);

    return s32Ret;
}

MI_S32 MI_VDEC_DestroyDev(MI_VDEC_DEV VdecDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Value = 0;
    s32Ret = MI_SYSCALL(MI_VDEC_DEINIT_DEV, &u16Value);

    return s32Ret;
}

MI_S32 MI_VDEC_CreateChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_CreateChn_t stCreateChn;

    if (VdecChn < 0 || VdecChn >= VDEC_MAX_CHN_NUM)
    {
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    stCreateChn.VdecChn = VdecChn;
    memcpy(&stCreateChn.stChnAttr, pstChnAttr, sizeof(MI_VDEC_ChnAttr_t));

    s32Ret = MI_SYSCALL(MI_VDEC_CREATE_CHN, &stCreateChn);

    _astFramingParams[VdecChn].eVideoMode = pstChnAttr->eVideoMode;
    if ((MI_SUCCESS == s32Ret) && (E_MI_VDEC_VIDEO_MODE_STREAM == pstChnAttr->eVideoMode))
    {
        _astFramingParams[VdecChn].u32FramingBufSize = VDEC_FRAMING_BUF_SIZE;
        if (NULL == _astFramingParams[VdecChn].pu8FramingBuf)
        {
            _astFramingParams[VdecChn].pu8FramingBuf = (MI_U8 *)malloc(_astFramingParams[VdecChn].u32FramingBufSize);
        }
        _astFramingParams[VdecChn].eCodecType = pstChnAttr->eCodecType;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_DestroyChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_DESTROY_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_GetChnAttr(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_CreateChn_t stCreateChn;

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    stCreateChn.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_CHN_ATTR, &stCreateChn);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnAttr, &stCreateChn.stChnAttr, sizeof(MI_VDEC_ChnAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_StartChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (VdecChn < 0 || VdecChn >= VDEC_MAX_CHN_NUM)
    {
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    s32Ret = MI_SYSCALL(MI_VDEC_START_CHN, &VdecChn);
    if (MI_SUCCESS == s32Ret)
    {
        _astFramingParams[VdecChn].bStart = TRUE;
        _astFramingParams[VdecChn].u32RemainSize = 0;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_StopChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (VdecChn < 0 || VdecChn >= VDEC_MAX_CHN_NUM)
    {
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    s32Ret = MI_SYSCALL(MI_VDEC_STOP_CHN, &VdecChn);
    if (MI_SUCCESS == s32Ret)
    {
        _astFramingParams[VdecChn].bStart = FALSE;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_GetChnStat(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnStat_t *pstChnStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetChnStat_t stGetChnStat;

    memset(&stGetChnStat, 0, sizeof(stGetChnStat));
    stGetChnStat.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_CHN_STAT, &stGetChnStat);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnStat, &stGetChnStat.stChnStat, sizeof(MI_VDEC_ChnStat_t));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_FlushChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_FLUSH_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_ResetChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_RESET_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_SetChnParam(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetChnParam_t stGetChnParam;

    memset(&stGetChnParam, 0, sizeof(stGetChnParam));
    stGetChnParam.VdecChn = VdecChn;

    memcpy(&stGetChnParam.stChnParam, pstChnParam, sizeof(MI_VDEC_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_VDEC_SET_CHN_PARAM, &stGetChnParam);

    return s32Ret;
}

MI_S32 MI_VDEC_GetChnParam(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetChnParam_t stGetChnParam;

    memset(&stGetChnParam, 0, sizeof(stGetChnParam));
    stGetChnParam.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_CHN_PARAM, &stGetChnParam);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_VDEC_ChnParam_t));
    }

    return s32Ret;
}

static MI_S32 _MI_VDEC_SendStream(MI_VDEC_CHN VdecChn, MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_ChnVideoStream_t stChnVideoStrm;

    if (NULL == pstVideoStream->pu8Addr)
    {
        DBG_ERR(234, "VdecChn %d video stream data is null.\n", VdecChn);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }

    memset(&stChnVideoStrm, 0, sizeof(stChnVideoStrm));
    stChnVideoStrm.VdecChn = VdecChn;
    memcpy(&stChnVideoStrm.stVideoStream, pstVideoStream, sizeof(MI_VDEC_VideoStream_t));
    stChnVideoStrm.s32MilliSec = s32MilliSec;
    s32Ret = MI_SYSCALL(MI_VDEC_SEND_STREAM, &stChnVideoStrm);

    return s32Ret;
}

MI_S32 MI_VDEC_SendStream(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_ERR_VDEC_FAILED;
    MI_S32 s32TimeoutMs = s32MilliSec;

    if (VdecChn < 0 || VdecChn >= VDEC_MAX_CHN_NUM)
    {
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    if (NULL == pstVideoStream)
    {
        return s32Ret;
    }

    if (0 == pstVideoStream->u32Len)
    {
        return s32Ret;
    }

    if ((NULL != _astFramingParams[VdecChn].pu8FramingBuf)
        && (E_MI_VDEC_VIDEO_MODE_STREAM == _astFramingParams[VdecChn].eVideoMode))
    {
        MI_U32 u32FrmBound = 0;
        MI_U32 u32SendByte = 0;
        MI_U8 *pu8CurPos = NULL;
        MI_VDEC_VideoStream_t stVideoStream;
        MI_S64 s64RemainLen = 0;
        MI_U8 bBoundAlignStart = 0;
        MI_U32 u32BufValid = 0;
        MI_S64 s64SearchLen = 0;

        if (_astFramingParams[VdecChn].u32RemainSize > 0)
        {
            MI_U32 u32CopyLen = 0;
            u32CopyLen = _astFramingParams[VdecChn].u32FramingBufSize - _astFramingParams[VdecChn].u32RemainSize;
            if (0 == u32CopyLen)
            {
                DBG_ERR(251, "Need To Panic\n");
                _astFramingParams[VdecChn].u32RemainSize = 0;
                return MI_ERR_VDEC_FAILED;
            }

            u32CopyLen = (pstVideoStream->u32Len >= u32CopyLen) ? u32CopyLen : pstVideoStream->u32Len;
            memcpy(_astFramingParams[VdecChn].pu8FramingBuf + _astFramingParams[VdecChn].u32RemainSize, pstVideoStream->pu8Addr, u32CopyLen);
            pu8CurPos = _astFramingParams[VdecChn].pu8FramingBuf;
            u32BufValid = _astFramingParams[VdecChn].u32RemainSize + u32CopyLen;
        }

        s64RemainLen = _astFramingParams[VdecChn].u32RemainSize + pstVideoStream->u32Len;
        while (s64RemainLen > 0)
        {
            if (FALSE == _astFramingParams[VdecChn].bStart)
            {
                _astFramingParams[VdecChn].u32RemainSize = 0;
                break;
            }

            if (u32SendByte >= _astFramingParams[VdecChn].u32RemainSize)
            {
                pu8CurPos = pstVideoStream->pu8Addr + (u32SendByte - _astFramingParams[VdecChn].u32RemainSize);
            }

            if (NULL == pu8CurPos)
            {
                DBG_ERR(311, "Chn %d Cur pos is NULL.\n", VdecChn);
                break;
            }

            s64SearchLen = s64RemainLen;
            if (u32SendByte < _astFramingParams[VdecChn].u32RemainSize && s64SearchLen > u32BufValid - u32SendByte)
            {
                s64SearchLen = u32BufValid - u32SendByte;
            }

            u32FrmBound = get_next_frame_start_position(pu8CurPos, s64SearchLen, _astFramingParams[VdecChn].eCodecType, &bBoundAlignStart);
            if (u32FrmBound > 0)
            {
                stVideoStream.u64PTS = pstVideoStream->u64PTS;
                stVideoStream.bEndOfFrame = TRUE;
                stVideoStream.bEndOfStream = TRUE;
                stVideoStream.pu8Addr = pu8CurPos;
                stVideoStream.u32Len = u32FrmBound;
                if (bBoundAlignStart)
                {
                    s32Ret = _MI_VDEC_SendStream(VdecChn, &stVideoStream, s32MilliSec);
                }
                else
                {
                    DBG_ERR(329, "Chn(%d), eCodecType(%d), Start Pos Not Aligned Bound, Drop\n", VdecChn, _astFramingParams[VdecChn].eCodecType);
                }

                if ((MI_SUCCESS == s32Ret) || (!bBoundAlignStart))
                {
                    pu8CurPos += u32FrmBound;
                    u32SendByte += u32FrmBound;
                    s64RemainLen -= u32FrmBound;
                    continue;
                }
            }

            if (s64RemainLen >= _astFramingParams[VdecChn].u32FramingBufSize)
            {
                if (0 == u32FrmBound && u32SendByte > 0 && s64SearchLen < s64RemainLen)
                {
                    MI_U32 u32Keep = _astFramingParams[VdecChn].u32RemainSize - u32SendByte;
                    MI_U32 u32CopyLen = _astFramingParams[VdecChn].u32FramingBufSize - u32Keep;

                    u32CopyLen = (pstVideoStream->u32Len >= u32CopyLen) ? u32CopyLen : pstVideoStream->u32Len;
                    memmove(_astFramingParams[VdecChn].pu8FramingBuf, pu8CurPos, u32Keep);
                    memcpy(_astFramingParams[VdecChn].pu8FramingBuf + u32Keep, pstVideoStream->pu8Addr, u32CopyLen);
                    _astFramingParams[VdecChn].u32RemainSize = u32Keep;
                    u32BufValid = u32Keep + u32CopyLen;
                    u32SendByte = 0;
                    pu8CurPos = _astFramingParams[VdecChn].pu8FramingBuf;
                    continue;
                }

                if (0 == u32FrmBound)
                {
                    DBG_ERR(346, "Framing Buffer Small, And Frame UnFound, Need To Panic\n");
                    _astFramingParams[VdecChn].u32RemainSize = 0;
                    s32Ret = MI_ERR_VDEC_FAILED;
                    break;
                }
                else if (s32TimeoutMs >= 0)
                {
                    _astFramingParams[VdecChn].u32RemainSize = 0;
                    break;
                }
                else
                {
                    DBG_WRN(350, "Framing Buffer Small, Need To Try Send Frame\n");
                    s32MilliSec = 30;
                    continue;
                }
            }

            if (u32SendByte >= _astFramingParams[VdecChn].u32RemainSize)
            {
                memcpy(_astFramingParams[VdecChn].pu8FramingBuf, pu8CurPos, s64RemainLen);
                _astFramingParams[VdecChn].u32RemainSize = s64RemainLen;
            }
            else
            {
                MI_U8 *pu8TmpBuf = NULL;
                MI_U32 u32FrmingBufLen = 0;

                pu8TmpBuf = (MI_U8 *)malloc(s64RemainLen);
                if (NULL == pu8TmpBuf)
                {
                    DBG_ERR(376, "Buffer Malloc Error\n");
                    break;
                }

                u32FrmingBufLen = _astFramingParams[VdecChn].u32RemainSize - u32SendByte;
                memcpy(pu8TmpBuf, pu8CurPos, u32FrmingBufLen);
                memcpy(pu8TmpBuf + u32FrmingBufLen, pstVideoStream->pu8Addr, s64RemainLen - u32FrmingBufLen);
                memcpy(_astFramingParams[VdecChn].pu8FramingBuf, pu8TmpBuf, s64RemainLen);
                _astFramingParams[VdecChn].u32RemainSize = s64RemainLen;
                free(pu8TmpBuf);
            }

            s32Ret = MI_SUCCESS;
            break;
        }
    }
    else
    {
        s32Ret = _MI_VDEC_SendStream(VdecChn, pstVideoStream, s32MilliSec);
    }

    return s32Ret;
}

MI_S32 MI_VDEC_PauseChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_PAUSE_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_RefreshChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_REFRESH_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_ResumeChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_RESUME_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_StepChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_VDEC_STEP_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_GetUserData(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_UserData_t *pstUserData, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    static MI_VDEC_GetUserData_t astGetUserData[VDEC_MAX_CHN_NUM];
    MI_VDEC_GetUserData_t *pstGetUserData;

    if (VdecChn < 0 || VdecChn >= VDEC_MAX_CHN_NUM)
    {
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    pstGetUserData = &astGetUserData[VdecChn];
    memset(pstGetUserData, 0, sizeof(*pstGetUserData));
    pstGetUserData->VdecChn = VdecChn;
    pstGetUserData->u16DataLen = sizeof(pstGetUserData->au8UserData);
    pstGetUserData->s32MilliSec = s32MilliSec;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_USER_DATA, pstGetUserData);
    if ((MI_SUCCESS == s32Ret) && (pstGetUserData->u16DataLen > 0))
    {
        pstUserData->pu8Addr = pstGetUserData->au8UserData;
        pstUserData->u32Len = pstGetUserData->u16DataLen;
        pstUserData->bValid = pstGetUserData->bValid;
    }
    else
    {
        pstUserData->pu8Addr = NULL;
        pstUserData->bValid = FALSE;
        pstUserData->u32Len = 0;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_ReleaseUserData(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_UserData_t *pstUserData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VDEC_SetDisplayMode(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_DisplayMode_e eDisplayMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDisplayMode_t stGetDisplayMode;

    memset(&stGetDisplayMode, 0, sizeof(stGetDisplayMode));
    stGetDisplayMode.VdecChn = VdecChn;
    stGetDisplayMode.eDisplayMode = eDisplayMode;

    s32Ret = MI_SYSCALL(MI_VDEC_SET_DISPLAY_MODE, &stGetDisplayMode);

    return s32Ret;
}

MI_S32 MI_VDEC_GetDisplayMode(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_DisplayMode_e *peDisplayMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDisplayMode_t stGetDisplayMode;

    memset(&stGetDisplayMode, 0, sizeof(stGetDisplayMode));
    stGetDisplayMode.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_DISPLAY_MODE, &stGetDisplayMode);
    if (MI_SUCCESS == s32Ret)
    {
        *peDisplayMode = stGetDisplayMode.eDisplayMode;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetOutputPortAttr(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(stGetOutputPortAttr));
    stGetOutputPortAttr.VdecChn = VdecChn;

    memcpy(&stGetOutputPortAttr.stOutputPortAttr, pstOutputPortAttr, sizeof(MI_VDEC_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_VDEC_SET_OUTPUTPORT_ATTR, &stGetOutputPortAttr);

    return s32Ret;
}

MI_S32 MI_VDEC_GetOutputPortAttr(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(stGetOutputPortAttr));
    stGetOutputPortAttr.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_OUTPUTPORT_ATTR, &stGetOutputPortAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr, sizeof(MI_VDEC_OutputPortAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetOutputPortLayoutMode(MI_VDEC_DEV VdecDev, MI_VDEC_OutbufLayoutMode_e eBufTileMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutbufLayoutMode_t stGetBufTileMode;

    memset(&stGetBufTileMode, 0, sizeof(stGetBufTileMode));
    stGetBufTileMode.eBufTileMode = eBufTileMode;

    s32Ret = MI_SYSCALL(MI_VDEC_SET_OUTBUF_LAYOUT_MODE, &stGetBufTileMode);

    return s32Ret;
}

MI_S32 MI_VDEC_GetOutputPortLayoutMode(MI_VDEC_DEV VdecDev, MI_VDEC_OutbufLayoutMode_e *peBufTileMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutbufLayoutMode_t stGetBufTileMode;

    memset(&stGetBufTileMode, 0, sizeof(stGetBufTileMode));

    s32Ret = MI_SYSCALL(MI_VDEC_GET_OUTBUF_LAYOUT_MODE, &stGetBufTileMode);
    if (MI_SUCCESS == s32Ret)
    {
        *peBufTileMode = stGetBufTileMode.eBufTileMode;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetDestCrop(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDestCrop_t stGetDestCrop;

    memset(&stGetDestCrop, 0, sizeof(stGetDestCrop));
    stGetDestCrop.VdecChn = VdecChn;
    memcpy(&stGetDestCrop.stCropCfg, pstCropCfg, sizeof(MI_VDEC_CropCfg_t));

    s32Ret = MI_SYSCALL(MI_VDEC_SET_DEST_CROP, &stGetDestCrop);

    return s32Ret;
}

MI_S32 MI_VDEC_GetDestCrop(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDestCrop_t stGetDestCrop;

    memset(&stGetDestCrop, 0, sizeof(stGetDestCrop));
    stGetDestCrop.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(MI_VDEC_GET_DEST_CROP, &stGetDestCrop);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstCropCfg, &stGetDestCrop.stCropCfg, sizeof(MI_VDEC_CropCfg_t));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetChnErrHandlePolicy(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ErrHandlePolicy_t *pstErrHandlePolicy)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_SetChnErrHandlePolicy_t stErrHandlePolicy;

    memset(&stErrHandlePolicy, 0, sizeof(stErrHandlePolicy));
    stErrHandlePolicy.VdecChn = VdecChn;
    stErrHandlePolicy.stErrHandlePolicy.bUseCusPolicy = pstErrHandlePolicy->bUseCusPolicy;
    stErrHandlePolicy.stErrHandlePolicy.u8ErrMBPercentThreshold = pstErrHandlePolicy->u8ErrMBPercentThreshold;

    s32Ret = MI_SYSCALL(MI_VDEC_SET_CHN_ERR_HANDLEPOLICY, &stErrHandlePolicy);

    return s32Ret;
}
