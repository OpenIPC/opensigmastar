#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "mi_ai.h"
#include "ai_ioctl.h"

#define MI_AI_CHN_NUM_MAX (8)

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

#define MI_SYSCALL(request, arg)                     \
    ({                                               \
        MI_S32 _rval;                                \
        MI_DEVICE_Context_t _env;                    \
        MI_DEVICE_WrapperFunction_t _func;           \
        memset(&_env, 0, sizeof(_env));              \
        _func = MI_DEVICE_WrapperFunction(request);  \
        _rval = _func(&_env, arg);                   \
        if (_env.pstMutex)                           \
            CamOsMutexUnlock(_env.pstMutex);         \
        _rval;                                       \
    })

#define MI_AI_CHECK_DEVID(line, AiDevId)                                                                      \
    if ((AiDevId) < 0 || (AiDevId) >= _MI_AI_GetDevNumOfChip())                                               \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, line, AiDevId,  \
                _MI_AI_GetDevNumOfChip() - 1);                                                                \
        return MI_AI_ERR_INVALID_DEVID;                                                                       \
    }

#define MI_AI_CHECK_CHNID(line, AiDevId, AiChn)                                                               \
    if (0 == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)                                                  \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] device[%d] has not set device attr.\n", __func__, line, AiDevId);              \
        return MI_AI_ERR_INVALID_CHNID;                                                                       \
    }                                                                                                         \
    if ((AiChn) < 0 || (AiChn) >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)                             \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] invalid channel id[%d], support device id[0, %d].\n", __func__, line, AiChn,   \
                _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt - 1);                                          \
        return MI_AI_ERR_INVALID_CHNID;                                                                       \
    }

#define MI_AI_CHECK_POINTER(line, ptr)                                \
    if (NULL == (ptr))                                                \
    {                                                                 \
        DBG_ERR(line, "[%s:%d] null pointer.\n", __func__, line);     \
        return MI_AI_ERR_NULL_PTR;                                    \
    }

struct _MI_AI_ChanInfoUsr_s
{
    MI_BOOL bChanEnable;
    MI_SYS_BUF_HANDLE hBufHandle;
    void *pVirBufAddr;
    CamOsRwsem_t stChnBaseRwSem;
    MI_U32 u32Seq;
};

typedef struct _MI_AI_ChanInfoUsr_s _MI_AI_ChanInfoUsr_t;

struct _MI_AI_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AI_ChanInfoUsr_t astChanInfo[MI_AI_CHN_NUM_MAX];
    MI_U64 u64PhyBufAddr;
    CamOsRwsem_t stDevRwSem;
};

typedef struct _MI_AI_DevInfoUsr_s _MI_AI_DevInfoUsr_t;

static MI_U8 _MI_AI_GetDevNumOfChip(void);

static MI_U8 u8ChipDevNum;
static _MI_AI_DevInfoUsr_t *_gastAiDevInfoUsr;
static MI_BOOL bInitLock;

static MI_S32 _MI_AI_InitGlobalData(void)
{
    MI_U32 u32DeviceNum = 0;

    if (NULL == _gastAiDevInfoUsr)
    {
        u32DeviceNum      = _MI_AI_GetDevNumOfChip();
        _gastAiDevInfoUsr = (_MI_AI_DevInfoUsr_t *)CamOsMemAlloc(sizeof(_MI_AI_DevInfoUsr_t) * u32DeviceNum);
        if (NULL == _gastAiDevInfoUsr)
        {
            DBG_ERR(391, "Failed to alloc memory for AI global data.\n");
            return MI_AI_ERR_NOMEM;
        }

        memset(_gastAiDevInfoUsr, 0, sizeof(_MI_AI_DevInfoUsr_t) * u32DeviceNum);
    }

    return MI_SUCCESS;
}

static MI_U8 _MI_AI_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChipDevNum_t stGetChipDevNum;

    if (0 == u8ChipDevNum)
    {
        memset(&stGetChipDevNum, 0, sizeof(stGetChipDevNum));
        s32Ret = MI_SYSCALL(MI_AI_GET_CHIP_DEV_NUM, &stGetChipDevNum);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(607, "Can not get AI dev num of this chip!!!\n");
            u8ChipDevNum = 0;
        }
        else
        {
            u8ChipDevNum = stGetChipDevNum.u8ChipDevNum;
        }
    }

    return u8ChipDevNum;
}

MI_S32 _MI_AI_InitModule(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32DevIdx = 0, u32ChnIdx = 0, u32DevNum = 0;

    s32Ret = _MI_AI_InitGlobalData();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    if (FALSE == bInitLock)
    {
        u32DevNum = _MI_AI_GetDevNumOfChip();
        for (u32DevIdx = 0; u32DevIdx < u32DevNum; u32DevIdx++)
        {
            CamOsRwsemInit(&_gastAiDevInfoUsr[u32DevIdx].stDevRwSem);
            for (u32ChnIdx = 0; u32ChnIdx < MI_AI_CHN_NUM_MAX; u32ChnIdx++)
            {
                CamOsRwsemInit(&_gastAiDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnBaseRwSem);
            }
        }
        bInitLock = TRUE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_AI_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetPubAttr_t stSetPubAttr;

    s32Ret = _MI_AI_InitModule();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    MI_AI_CHECK_DEVID(651, AiDevId);
    MI_AI_CHECK_POINTER(652, pstAttr);

    CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    stSetPubAttr.AiDevId = AiDevId;
    memcpy(&stSetPubAttr.stAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    s32Ret = MI_SYSCALL(MI_AI_SET_PUB_ATTR, &stSetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = TRUE;
        memcpy(&_gastAiDevInfoUsr[AiDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(667, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetPubAttr_t stGetPubAttr;

    s32Ret = _MI_AI_InitModule();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    MI_AI_CHECK_DEVID(682, AiDevId);
    MI_AI_CHECK_POINTER(683, pstAttr);

    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    memset(&stGetPubAttr, 0, sizeof(stGetPubAttr));
    stGetPubAttr.AiDevId = AiDevId;
    s32Ret = MI_SYSCALL(MI_AI_GET_PUB_ATTR, &stGetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstAttr, &stGetPubAttr.stAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(695, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;

    MI_AI_CHECK_DEVID(709, AiDevId);

    CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    s32Ret = MI_SYSCALL(MI_AI_ENABLE, &AiDevId);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].bDevEnable = TRUE;

        for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
        }
    }
    else
    {
        DBG_ERR(725, "Dev%d failed to enable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;

    MI_AI_CHECK_DEVID(738, AiDevId);

    CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    s32Ret = MI_SYSCALL(MI_AI_DISABLE, &AiDevId);
    if (MI_SUCCESS == s32Ret)
    {
        for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
        {
            CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnBaseRwSem);
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bChanEnable = FALSE;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq      = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hBufHandle  = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pVirBufAddr = NULL;
            CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnBaseRwSem);
        }

        _gastAiDevInfoUsr[AiDevId].bDevEnable = FALSE;
    }
    else
    {
        DBG_ERR(763, "Dev%d failed to disable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableChn_t stEnableChn;

    MI_AI_CHECK_DEVID(782, AiDevId);
    MI_AI_CHECK_CHNID(785, AiDevId, AiChn);

    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    stEnableChn.AiDevId = AiDevId;
    stEnableChn.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_ENABLE_CHN, &stEnableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = TRUE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq      = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle  = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirBufAddr = NULL;
    }
    else
    {
        DBG_ERR(829, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_DupChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_AI_InitModule();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    MI_AI_CHECK_DEVID(847, AiDevId);

    if (FALSE == _gastAiDevInfoUsr[AiDevId].bDevAttrSet)
    {
        s32Ret = MI_AI_GetPubAttr(AiDevId, &_gastAiDevInfoUsr[AiDevId].stDevAttr);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = TRUE;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_AI_Enable(AiDevId);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
    }

    s32Ret = MI_AI_EnableChn(AiDevId, AiChn);

    return s32Ret;
}

MI_S32 MI_AI_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableChn_t stDisableChn;

    MI_AI_CHECK_DEVID(874, AiDevId);
    MI_AI_CHECK_CHNID(877, AiDevId, AiChn);

    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    stDisableChn.AiDevId = AiDevId;
    stDisableChn.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_DISABLE_CHN, &stDisableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = FALSE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq      = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle  = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirBufAddr = NULL;
    }
    else
    {
        DBG_ERR(910, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_GetFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm,
                      MI_S32 s32MilliSec)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MI_U32 u32ChnIndex      = 0;
    MI_U32 u32BufIndex      = 0;
    MI_U32 u32CopySize      = 0;
    MI_U32 u32MiChnCopySize = 0;
    MI_U32 u32SrcChnCnt     = 0;
    MI_SYS_BufInfo_t stAiBufInfo;
    MI_SYS_BUF_HANDLE hAiHandle = 0;
    MI_SYS_ChnPort_t stAiChnOutputPort0;
    MI_BOOL bMute = FALSE;
    MI_AI_GetChnMuteStatus_t stGetMuteStatus;
    MI_U32 u32MicChnCnt = 0;
    MI_AI_GetChnDataInfo_t stGetChnDataInfo;

    MI_AI_CHECK_DEVID(943, AiDevId);
    MI_AI_CHECK_CHNID(946, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(949, pstFrm);

    if (s32MilliSec < -1)
    {
        DBG_ERR(954, "Dev%d Chn%d invalid paramter s32MilliSec[%d]!!!\n", AiDevId, AiChn, s32MilliSec);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(pstFrm, 0, sizeof(MI_AUDIO_Frame_t));
    stAiChnOutputPort0.eModId    = E_MI_MODULE_ID_AI;
    stAiChnOutputPort0.u32DevId  = AiDevId;
    stAiChnOutputPort0.u32ChnId  = AiChn;
    stAiChnOutputPort0.u32PortId = 0;

    s32Ret = mi_sys_ChnOutputPortGetBufPa(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle, 0);
    if (-1 == s32MilliSec)
    {
        while (MI_SUCCESS != s32Ret)
        {
            CamOsMsSleep(5);
            s32Ret = mi_sys_ChnOutputPortGetBufPa(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle, 0);
        }
    }
    else if (0 != s32MilliSec)
    {
        if (MI_SUCCESS != s32Ret)
        {
            CamOsMsSleep(s32MilliSec);
            s32Ret = mi_sys_ChnOutputPortGetBufPa(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle, 0);
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        s32Ret = MI_AI_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }

    stAiBufInfo.stRawData.pVirAddr = mi_sys_Vmap(stAiBufInfo.stRawData.phyAddr, stAiBufInfo.stRawData.u32BufSize, FALSE);
    if (NULL == stAiBufInfo.stRawData.pVirAddr)
    {
        DBG_ERR(1082, "Dev%d Chn%d failed to vmap buffer.\n", AiDevId, AiChn);
        mi_sys_ChnOutputPortPutBuf(hAiHandle);
        s32Ret = MI_AI_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirBufAddr = stAiBufInfo.stRawData.pVirAddr;

    stGetMuteStatus.AiDevId = AiDevId;
    stGetMuteStatus.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_MUTE_STATUS, &stGetMuteStatus);
    if (MI_SUCCESS == s32Ret)
    {
        bMute = stGetMuteStatus.bMute;
    }
    else
    {
        DBG_ERR(1102, "Dev%d Chn%d failed to get mute status of channel.\n", AiDevId, AiChn);
    }

    memset(&stGetChnDataInfo, 0, sizeof(stGetChnDataInfo));
    stGetChnDataInfo.AiDevId = AiDevId;
    stGetChnDataInfo.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_DATA_INFO, &stGetChnDataInfo);
    if (MI_SUCCESS == s32Ret)
    {
        u32MicChnCnt = stGetChnDataInfo.u32MicDataChnCnt;
        u32SrcChnCnt = stGetChnDataInfo.u32SrcDataChnCnt;
    }
    else
    {
        DBG_ERR(1116, "Dev%d Chn%d failed to get data info of channel.\n", AiDevId, AiChn);
    }

    if ((MI_SUCCESS != s32Ret) || (0 == u32MicChnCnt + u32SrcChnCnt))
    {
        mi_sys_UnVmap(stAiBufInfo.stRawData.pVirAddr);
        mi_sys_ChnOutputPortPutBufPa(hAiHandle);
        if (MI_SUCCESS == s32Ret)
        {
            s32Ret = MI_AI_ERR_NOBUF;
        }
        goto UNLOCK_AND_RETURN;
    }

    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = hAiHandle;
    u32BufIndex = stAiBufInfo.stRawData.u64SeqNum;
    if (u32BufIndex != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq)
    {
        DBG_WRN(1123, "Dev%d Chn%d Buffer(s) is lost due to slow fetching!!!\n", AiDevId, AiChn);
        DBG_WRN(1124, "Current buf index[%d], recording buf index[%d].\n", u32BufIndex,
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = u32BufIndex;
    }

    pstFrm->eBitwidth    = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    pstFrm->eSoundmode   = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    pstFrm->u64TimeStamp = stAiBufInfo.u64Pts;
    pstFrm->u32Seq       = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;

    for (u32ChnIndex = 0; u32ChnIndex < MI_AI_CHN_NUM_MAX; u32ChnIndex++)
    {
        pstFrm->apVirAddr[u32ChnIndex]       = NULL;
        pstFrm->apSrcPcmVirAddr[u32ChnIndex] = NULL;
    }
    pstFrm->u32Len[0]       = 0;
    pstFrm->u32SrcPcmLen[0] = 0;

    u32CopySize = stAiBufInfo.stRawData.u32BufSize / (u32MicChnCnt + u32SrcChnCnt);

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode))
    {
        u32MiChnCopySize = u32CopySize * u32MicChnCnt;

        pstFrm->apVirAddr[0]       = stAiBufInfo.stRawData.pVirAddr;
        pstFrm->apSrcPcmVirAddr[0] = stAiBufInfo.stRawData.pVirAddr;
        pstFrm->u32Len[0]          = u32MiChnCopySize;
        pstFrm->u32SrcPcmLen[0]    = u32MiChnCopySize;

        if (TRUE == bMute)
        {
            memset(pstFrm->apVirAddr[0], 0, u32MiChnCopySize);
            memset(pstFrm->apSrcPcmVirAddr[0], 0, u32MiChnCopySize);
        }

    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        for (u32ChnIndex = 0; u32ChnIndex < u32MicChnCnt; u32ChnIndex++)
        {
            pstFrm->apVirAddr[u32ChnIndex]       = (MI_U8 *)stAiBufInfo.stRawData.pVirAddr + u32ChnIndex * u32CopySize;
            pstFrm->u32Len[u32ChnIndex]          = u32CopySize;
            pstFrm->apSrcPcmVirAddr[u32ChnIndex] = pstFrm->apVirAddr[u32ChnIndex];
            pstFrm->u32SrcPcmLen[u32ChnIndex]    = u32CopySize;

            if (TRUE == bMute)
            {
                memset(pstFrm->apVirAddr[u32ChnIndex], 0, u32CopySize);
                memset(pstFrm->apSrcPcmVirAddr[u32ChnIndex], 0, u32CopySize);
            }
        }
    }

    if (NULL != pstAecFrm)
    {
        pstAecFrm->stRefFrame.eBitwidth    = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
        pstAecFrm->stRefFrame.eSoundmode   = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
        pstAecFrm->stRefFrame.u64TimeStamp = stAiBufInfo.u64Pts;
        pstAecFrm->stRefFrame.u32Seq       = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
        pstAecFrm->bValid                  = FALSE;

        for (u32ChnIndex = 0; u32ChnIndex < MI_AI_CHN_NUM_MAX; u32ChnIndex++)
        {
            pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = NULL;
            pstAecFrm->stRefFrame.u32Len[u32ChnIndex]    = 0;
        }

        if (0 != u32SrcChnCnt)
        {
            pstAecFrm->bValid = TRUE;

            if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode))
            {
                for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
                {
                    pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] =
                        (MI_U8 *)stAiBufInfo.stRawData.pVirAddr + (u32MicChnCnt + u32ChnIndex) * u32CopySize;
                    pstAecFrm->stRefFrame.u32Len[u32ChnIndex] = u32CopySize;
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
            {
                for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt / 2; u32ChnIndex++)
                {
                    pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] =
                        (MI_U8 *)stAiBufInfo.stRawData.pVirAddr + u32MicChnCnt * u32CopySize;
                    pstAecFrm->stRefFrame.u32Len[u32ChnIndex] = u32SrcChnCnt * u32CopySize;
                }
            }
        }
    }

    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq++;

UNLOCK_AND_RETURN:
    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_ReleaseFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm,
                          MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(1284, AiDevId);
    MI_AI_CHECK_CHNID(1285, AiDevId, AiChn);

    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    mi_sys_UnVmap(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirBufAddr);
    mi_sys_ChnOutputPortPutBufPa(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle);

UNLOCK_AND_RETURN:
    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetChnParam_t stSetChnParam;

    MI_AI_CHECK_POINTER(1341, pstChnParam);

    stSetChnParam.AiDevId = AiDevId;
    stSetChnParam.AiChn   = AiChn;
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AI_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_AI_SET_CHN_PARAM, &stSetChnParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1350, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnParam_t stGetChnParam;

    MI_AI_CHECK_POINTER(1361, pstChnParam);

    memset(&stGetChnParam, 0, sizeof(stGetChnParam));
    stGetChnParam.AiDevId = AiDevId;
    stGetChnParam.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_PARAM, &stGetChnParam);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AI_ChnParam_t));
    }
    else
    {
        DBG_ERR(1373, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1388, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1403, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn,
                        MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1423, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1438, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1453, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1468, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1483, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1498, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1513, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1528, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_AI_CLR_PUB_ATTR, &AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1541, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }
    else if (NULL != _gastAiDevInfoUsr)
    {
        CamOsRwsemDownWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = FALSE;
        memset(&_gastAiDevInfoUsr[AiDevId].stDevAttr, 0, sizeof(MI_AUDIO_Attr_t));
        CamOsRwsemUpWrite(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    }

    return s32Ret;
}

MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1556, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetVqeVolume_t stVqeVolume;

    stVqeVolume.AiDevId     = AiDevId;
    stVqeVolume.AiChn       = AiChn;
    stVqeVolume.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AI_SET_VQE_VOLUME, &stVqeVolume);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1574, "Dev%d Chn%d failed to set vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetVqeVolume_t stVqeVolume;

    MI_AI_CHECK_POINTER(1585, ps32VolumeDb);

    memset(&stVqeVolume, 0, sizeof(stVqeVolume));
    stVqeVolume.AiDevId = AiDevId;
    stVqeVolume.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_VQE_VOLUME, &stVqeVolume);
    if (MI_SUCCESS == s32Ret)
    {
        *ps32VolumeDb = stVqeVolume.s32VolumeDb;
    }
    else
    {
        DBG_ERR(1597, "Dev%d Chn%d failed to get vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_AI_InitGlobalData();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    return MI_SYSCALL(MI_AI_INIT, NULL);
}

MI_S32 MI_AI_DeInit(void)
{
    return MI_SYSCALL(MI_AI_DEINIT, NULL);
}

MI_S32 MI_AI_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1626, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1641, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1656, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1671, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetAedResult(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedResult_t *pstAedResult)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1686, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetExtAecChn_t stSetExtAecChn;

    stSetExtAecChn.AiDevId     = AiDevId;
    stSetExtAecChn.AiChn       = AiChn;
    stSetExtAecChn.AiAECSndChn = AiAECSndChn;
    s32Ret = MI_SYSCALL(MI_AI_SET_EXT_AEC_CHN, &stSetExtAecChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1703, "Dev%d Chn%d failed to set ext aec channel!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1718, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1733, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1748, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1763, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1778, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1793, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetSslDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32SslDoa)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1808, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1823, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1838, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1853, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_GetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1868, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1883, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1898, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetBfAngle(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfAngle)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1913, "Kernel mode not support!!!\n");

    return s32Ret;
}

MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_MuteChn_t stMuteChn;

    memset(&stMuteChn, 0, sizeof(stMuteChn));
    stMuteChn.AiDevId = AiDevId;
    stMuteChn.AiChn   = AiChn;
    stMuteChn.bMute   = bMute;
    s32Ret = MI_SYSCALL(MI_AI_MUTE_CHN, &stMuteChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1934, "Dev%d Chn%d failed to mute channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnMuteStatus_t stGetMuteStatus;

    stGetMuteStatus.AiDevId = AiDevId;
    stGetMuteStatus.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_MUTE_STATUS, &stGetMuteStatus);
    if (MI_SUCCESS == s32Ret)
    {
        *pbMute = stGetMuteStatus.bMute;
    }
    else
    {
        DBG_ERR(1955, "Dev%d Chn%d failed to get channel mute status!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_InitDev(MI_AI_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_AI_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

EXPORT_SYMBOL(MI_AI_InitDev);
EXPORT_SYMBOL(MI_AI_DeInitDev);
EXPORT_SYMBOL(MI_AI_SetPubAttr);
EXPORT_SYMBOL(MI_AI_GetPubAttr);
EXPORT_SYMBOL(MI_AI_Enable);
EXPORT_SYMBOL(MI_AI_Disable);
EXPORT_SYMBOL(MI_AI_EnableChn);
EXPORT_SYMBOL(MI_AI_DisableChn);
EXPORT_SYMBOL(MI_AI_GetFrame);
EXPORT_SYMBOL(MI_AI_ReleaseFrame);
EXPORT_SYMBOL(MI_AI_SetChnParam);
EXPORT_SYMBOL(MI_AI_GetChnParam);
EXPORT_SYMBOL(MI_AI_Init);
EXPORT_SYMBOL(MI_AI_DeInit);
EXPORT_SYMBOL(MI_AI_ClrPubAttr);
EXPORT_SYMBOL(MI_AI_SetVqeVolume);
EXPORT_SYMBOL(MI_AI_GetVqeVolume);
EXPORT_SYMBOL(MI_AI_SetExtAecChn);
EXPORT_SYMBOL(MI_AI_EnableReSmp);
EXPORT_SYMBOL(MI_AI_DisableReSmp);
EXPORT_SYMBOL(MI_AI_SetVqeAttr);
EXPORT_SYMBOL(MI_AI_GetVqeAttr);
EXPORT_SYMBOL(MI_AI_EnableVqe);
EXPORT_SYMBOL(MI_AI_DisableVqe);
EXPORT_SYMBOL(MI_AI_SaveFile);
EXPORT_SYMBOL(MI_AI_SetAencAttr);
EXPORT_SYMBOL(MI_AI_GetAencAttr);
EXPORT_SYMBOL(MI_AI_EnableAenc);
EXPORT_SYMBOL(MI_AI_DisableAenc);
EXPORT_SYMBOL(MI_AI_SetAedAttr);
EXPORT_SYMBOL(MI_AI_GetAedAttr);
EXPORT_SYMBOL(MI_AI_EnableAed);
EXPORT_SYMBOL(MI_AI_DisableAed);
EXPORT_SYMBOL(MI_AI_GetAedResult);
EXPORT_SYMBOL(MI_AI_SetSslInitAttr);
EXPORT_SYMBOL(MI_AI_GetSslInitAttr);
EXPORT_SYMBOL(MI_AI_SetSslConfigAttr);
EXPORT_SYMBOL(MI_AI_GetSslConfigAttr);
EXPORT_SYMBOL(MI_AI_EnableSsl);
EXPORT_SYMBOL(MI_AI_DisableSsl);
EXPORT_SYMBOL(MI_AI_GetSslDoa);
EXPORT_SYMBOL(MI_AI_SetBfInitAttr);
EXPORT_SYMBOL(MI_AI_GetBfInitAttr);
EXPORT_SYMBOL(MI_AI_SetBfConfigAttr);
EXPORT_SYMBOL(MI_AI_GetBfConfigAttr);
EXPORT_SYMBOL(MI_AI_EnableBf);
EXPORT_SYMBOL(MI_AI_DisableBf);
EXPORT_SYMBOL(MI_AI_SetBfAngle);
EXPORT_SYMBOL(MI_AI_SetMute);
EXPORT_SYMBOL(MI_AI_GetMute);
