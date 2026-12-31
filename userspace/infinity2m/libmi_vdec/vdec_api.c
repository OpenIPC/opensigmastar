#define MI_MODULE_NAME "vdec"

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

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
    volatile MI_BOOL bStart;
    MI_VDEC_CodecType_e eCodecType;
    MI_VDEC_VideoMode_e eVideoMode;
} MI_VDEC_FramingParams_t;

#define VDEC_CHN_NUM 33
/* the longest start code with its type that can be cut by the end of the data */
#define VDEC_START_CODE_LEN 5

static MI_VDEC_FramingParams_t _astFramingParams[VDEC_CHN_NUM];
static pthread_mutex_t _aFramingLock[VDEC_CHN_NUM] = {[0 ... VDEC_CHN_NUM - 1] = PTHREAD_MUTEX_INITIALIZER};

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
    if (s32Ret == MI_SUCCESS && VdecChn < VDEC_CHN_NUM)
    {
        MI_VDEC_FramingParams_t *pstFraming = &_astFramingParams[VdecChn];

        pthread_mutex_lock(&_aFramingLock[VdecChn]);
        pstFraming->eVideoMode = pstChnAttr->eVideoMode;
        pstFraming->eCodecType = pstChnAttr->eCodecType;
        pstFraming->u32RemainSize = 0;
        if (pstFraming->eVideoMode == E_MI_VDEC_VIDEO_MODE_STREAM)
        {
            pstFraming->u32FramingBufSize = 0x80000;
            if (pstFraming->pu8FramingBuf == NULL)
            {
                pstFraming->pu8FramingBuf = malloc(pstFraming->u32FramingBufSize);
            }
            if (pstFraming->pu8FramingBuf == NULL)
            {
                s32Ret = MI_ERR_VDEC_NOMEM;
            }
        }
        pthread_mutex_unlock(&_aFramingLock[VdecChn]);
        if (s32Ret != MI_SUCCESS)
        {
            MI_VDEC_DestroyChn(VdecChn);
        }
    }
    return s32Ret;
}

MI_S32 MI_VDEC_DestroyChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_DESTROY_CHN, &VdecChn);
    if (s32Ret == MI_SUCCESS && VdecChn < VDEC_CHN_NUM)
    {
        _astFramingParams[VdecChn].bStart = 0;
        pthread_mutex_lock(&_aFramingLock[VdecChn]);
        free(_astFramingParams[VdecChn].pu8FramingBuf);
        _astFramingParams[VdecChn].pu8FramingBuf = NULL;
        _astFramingParams[VdecChn].u32RemainSize = 0;
        pthread_mutex_unlock(&_aFramingLock[VdecChn]);
    }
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
    if (s32Ret == MI_SUCCESS && VdecChn < VDEC_CHN_NUM && _astFramingParams[VdecChn].bStart == 0)
    {
        pthread_mutex_lock(&_aFramingLock[VdecChn]);
        _astFramingParams[VdecChn].u32RemainSize = 0;
        _astFramingParams[VdecChn].bStart = 1;
        pthread_mutex_unlock(&_aFramingLock[VdecChn]);
    }
    return s32Ret;
}

MI_S32 MI_VDEC_StopChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    s32Ret = MI_SYSCALL(MI_VDEC_STOP_CHN, &VdecChn);
    if (s32Ret == MI_SUCCESS && VdecChn < VDEC_CHN_NUM)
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

/*
 * Cuts the stream into frames; what follows the last frame start stays in the framing buffer for the next call. The
 * data is taken also when a frame in it must be dropped: callers send it again after an error.
 */
static MI_S32 _MI_VDEC_SendByFrame(MI_U32 VdecChn, MI_VDEC_FramingParams_t *pstFraming,
                                   MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32SendRet;
    MI_U8 *pu8In = pstVideoStream->pu8Addr;
    MI_U32 u32InLen = pstVideoStream->u32Len;
    MI_U8 *pu8CurPos;
    MI_U32 u32CurLen;
    MI_U32 u32FrmBound;
    MI_U8 bBoundAlignStart;
    MI_VDEC_VideoStream_t stVideoStream;

    if (pu8In == NULL)
    {
        DBG_ERR(380, "Chn %d Cur pos is NULL.\n", VdecChn);
        return E_MI_ERR_FAILED;
    }
    while (pstFraming->u32RemainSize + u32InLen != 0)
    {
        if (pstFraming->bStart == 0)
        {
            pstFraming->u32RemainSize = 0;
            return E_MI_ERR_FAILED;
        }
        if (pstFraming->u32RemainSize != 0)
        {
            u32CurLen = pstFraming->u32FramingBufSize - pstFraming->u32RemainSize;
            u32CurLen = u32InLen < u32CurLen ? u32InLen : u32CurLen;
            memcpy(&pstFraming->pu8FramingBuf[pstFraming->u32RemainSize], pu8In, u32CurLen);
            u32CurLen += pstFraming->u32RemainSize;
            pu8CurPos = pstFraming->pu8FramingBuf;
        }
        else
        {
            u32CurLen = u32InLen;
            pu8CurPos = pu8In;
        }
        s32SendRet = MI_SUCCESS;
        u32FrmBound = get_next_frame_start_position(pu8CurPos, u32CurLen, pstFraming->eCodecType, &bBoundAlignStart);
        if (u32FrmBound != 0 && bBoundAlignStart)
        {
            stVideoStream.u64PTS = pstVideoStream->u64PTS;
            stVideoStream.bEndOfFrame = 1;
            stVideoStream.bEndOfStream = 1;
            stVideoStream.pu8Addr = pu8CurPos;
            stVideoStream.u32Len = u32FrmBound;
            s32SendRet = _MI_VDEC_SendFrame(VdecChn, &stVideoStream, s32MilliSec);
            if (s32SendRet == MI_ERR_VDEC_BUF_FULL &&
                pstFraming->u32RemainSize + u32InLen >= pstFraming->u32FramingBufSize)
            {
                DBG_WRN(419, "Framing Buffer Small, Need To Try Send Frame\n");
                while (s32SendRet == MI_ERR_VDEC_BUF_FULL && pstFraming->bStart != 0)
                {
                    usleep(1000);
                    s32SendRet = _MI_VDEC_SendFrame(VdecChn, &stVideoStream, s32MilliSec);
                }
                if (s32SendRet == MI_ERR_VDEC_BUF_FULL)
                {
                    continue;
                }
            }
        }
        else if (u32FrmBound != 0)
        {
            DBG_ERR(398, "Chn(%d), eCodecType(%d), Start Pos Not Aligned Bound, Drop\n", VdecChn,
                    pstFraming->eCodecType);
        }
        else if (u32CurLen >= pstFraming->u32FramingBufSize)
        {
            DBG_ERR(415, "Chn(%d), no frame start in %u bytes, Drop\n", VdecChn, u32CurLen);
            u32FrmBound = u32CurLen - VDEC_START_CODE_LEN;
        }
        if (u32FrmBound == 0 || s32SendRet == MI_ERR_VDEC_BUF_FULL)
        {
            if (pstFraming->u32RemainSize == 0)
            {
                memcpy(pstFraming->pu8FramingBuf, pu8CurPos, u32CurLen);
            }
            pstFraming->u32RemainSize = u32CurLen;
            return MI_SUCCESS;
        }
        if (s32SendRet != MI_SUCCESS)
        {
            DBG_ERR(425, "Chn(%d), frame of %u bytes refused (0x%x), Drop\n", VdecChn, u32FrmBound, s32SendRet);
        }
        if (u32FrmBound < pstFraming->u32RemainSize)
        {
            pstFraming->u32RemainSize -= u32FrmBound;
            memmove(pstFraming->pu8FramingBuf, &pstFraming->pu8FramingBuf[u32FrmBound], pstFraming->u32RemainSize);
        }
        else
        {
            pu8In += u32FrmBound - pstFraming->u32RemainSize;
            u32InLen -= u32FrmBound - pstFraming->u32RemainSize;
            pstFraming->u32RemainSize = 0;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_SendStream(MI_U32 VdecChn, MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    if (pstVideoStream == NULL)
    {
        return s32Ret;
    }
    if (pstVideoStream->u32Len == 0)
    {
        return s32Ret;
    }
    if (VdecChn < VDEC_CHN_NUM && _astFramingParams[VdecChn].eVideoMode == E_MI_VDEC_VIDEO_MODE_STREAM)
    {
        pthread_mutex_lock(&_aFramingLock[VdecChn]);
        if (_astFramingParams[VdecChn].pu8FramingBuf != NULL)
        {
            s32Ret = _MI_VDEC_SendByFrame(VdecChn, &_astFramingParams[VdecChn], pstVideoStream, s32MilliSec);
            pthread_mutex_unlock(&_aFramingLock[VdecChn]);
            return s32Ret;
        }
        pthread_mutex_unlock(&_aFramingLock[VdecChn]);
    }
    s32Ret = _MI_VDEC_SendFrame(VdecChn, pstVideoStream, s32MilliSec);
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
