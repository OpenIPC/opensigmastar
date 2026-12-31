#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_device.h"
#include "mi_sys_internal.h"
#include "AudioSRCProcess.h"
#include "AudioProcess.h"
#include "AudioAecProcess.h"
#include "AudioAedProcess.h"
#include "AudioSslProcess.h"
#include "AudioBfProcess.h"
#include "g726.h"
#include "ai_ioctl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(MI_U32 u32Request);
MI_S32 mi_sys_ChnOutputPortGetBufPa(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);
MI_S32 mi_sys_ChnOutputPortPutBufPa(MI_SYS_BUF_HANDLE BufHandle);

#define MI_AI_USR_MAX_DEV_NUM       (6)
#define MI_AI_MAX_CHN_NUM           (8)
#define MI_AI_AED_MIN_THRESHOLD     (-80)
#define MI_AI_AED_MAX_THRESHOLD     (0)
#define MI_AI_AED_MIN_POINT         (-10)
#define MI_AI_AED_MAX_POINT         (10)
#define MI_AI_CHECK_DEVID(AiDevId)        BUG_ON((AiDevId) < 0 || (AiDevId) >= _MI_AI_GetDevNumOfChip())
#define MI_AI_CHECK_CHNID(AiDevId, AiChn) BUG_ON((AiChn) < 0 || (AiChn) >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
#define MI_AI_LOCK_DEV(DevId)                                                \
    do                                                                       \
    {                                                                        \
        MI_AI_CHECK_DEVID(DevId);                                             \
        CamOsMutexLock(&_gastAiDevInfoUsr[DevId].stDevMutex);                 \
    } while (0)
#define MI_AI_UNLOCK_DEV(DevId)                                              \
    do                                                                       \
    {                                                                        \
        MI_AI_CHECK_DEVID(DevId);                                             \
        CamOsMutexUnlock(&_gastAiDevInfoUsr[DevId].stDevMutex);               \
    } while (0)
#define MI_AI_LOCK_CHN(DevId, Chn)                                           \
    do                                                                       \
    {                                                                        \
        MI_AI_CHECK_DEVID(DevId);                                             \
        MI_AI_CHECK_CHNID(DevId, Chn);                                        \
        CamOsMutexLock(&_gastAiDevInfoUsr[DevId].astChanInfo[Chn].stChnMutex);\
    } while (0)
#define MI_AI_UNLOCK_CHN(DevId, Chn)                                         \
    do                                                                       \
    {                                                                        \
        MI_AI_CHECK_DEVID(DevId);                                             \
        MI_AI_CHECK_CHNID(DevId, Chn);                                        \
        CamOsMutexUnlock(&_gastAiDevInfoUsr[DevId].astChanInfo[Chn].stChnMutex); \
    } while (0)
#define MI_AI_CHECK_POINTER(ptr)          BUG_ON(NULL == (ptr))
#define MI_AI_TRANS_BITWIDTH_TO_BYTE(line, eBitwidth, u32Byte)                                                           \
    do                                                                                                                   \
    {                                                                                                                    \
        switch (eBitwidth)                                                                                               \
        {                                                                                                                \
            case E_MI_AUDIO_BIT_WIDTH_16:                                                                                \
                u32Byte = 2;                                                                                             \
                break;                                                                                                   \
            case E_MI_AUDIO_BIT_WIDTH_24:                                                                                \
                u32Byte = 4;                                                                                             \
                break;                                                                                                   \
            default:                                                                                                     \
                u32Byte = 0;                                                                                             \
                DBG_ERR(line, "BitWidth is illegal = %u.\n", eBitwidth);                                                 \
                break;                                                                                                   \
        }                                                                                                                \
    } while (0)
#define MI_AI_TRANS_EMODE_TO_CHAN(line, eSoundmode, u16Chan)          \
    do                                                                \
    {                                                                 \
        switch (eSoundmode)                                           \
        {                                                             \
            case E_MI_AUDIO_SOUND_MODE_MONO:                          \
            case E_MI_AUDIO_SOUND_MODE_QUEUE:                         \
                u16Chan = 1;                                          \
                break;                                                \
            case E_MI_AUDIO_SOUND_MODE_STEREO:                        \
                u16Chan = 2;                                          \
                break;                                                \
            default:                                                  \
                u16Chan = 0;                                          \
                DBG_ERR(line, "eSoundmode is illegal = %u.\n", eSoundmode); \
                break;                                                \
        }                                                             \
    } while (0)
#define MI_SYSCALL(request, arg)                     \
    ({                                               \
        MI_S32 _rval;                                \
        MI_DEVICE_Context_t _env = {0};              \
        MI_DEVICE_WrapperFunction_t _func;           \
        _func = MI_DEVICE_WrapperFunction(request);  \
        _rval = _func(&_env, arg);                   \
        if (_env.pstMutex)                           \
            mutex_unlock(_env.pstMutex);             \
        _rval;                                       \
    })

struct _MI_AI_QueueInfo_s
{
    MI_S32 s32Front;
    MI_S32 s32Rear;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U8 *pu8Buff;
};
typedef struct _MI_AI_QueueInfo_s _MI_AI_QueueInfo_t;

struct _MI_AI_ChanInfoUsr_s
{
    MI_BOOL bChanEnable;
    MI_BOOL bPortEnable;
    MI_S32 s32ChnId;
    MI_S32 s32OutputPortId;
    MI_S32 s32VolumeDb;
    MI_AUDIO_SaveFileInfo_t stSaveFileInfo;
    MI_SYS_BUF_HANDLE hBufHandle;
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
    void *pVirbk;
    SRC_HANDLE hSrcHandleForVqeAiIn;
    void *pSrcWorkingBufForVqeAiIn;
    _MI_AI_QueueInfo_t stSrcQueueForVqeAiIn;
    SRC_HANDLE hSrcHandleForVqeAoIn;
    void *pSrcWorkingBufForVqeAoIn;
    _MI_AI_QueueInfo_t stSrcQueueForVqeAoIn;
    MI_BOOL bResampleEnableForVqe;
    SRC_HANDLE hSrcHandle;
    void *pSrcWorkingBuf;
    MI_BOOL bResampleEnable;
    MI_AUDIO_SampleRate_e eOutResampleRate;
    MI_BOOL bVqeEnable;
    MI_BOOL bVqeAttrSet;
    MI_AI_VqeConfig_t stAiVqeConfig;
    APC_HANDLE hApcHandle;
    void *pApcWorkingBuf;
    AEC_HANDLE hAecHandle;
    void *pAecWorkingBuf;
    MI_BOOL bAencAttrSet;
    MI_BOOL bAencEnable;
    MI_AI_AencConfig_t stAiAencConfig;
    MI_AED_HANDLE hAedHandle;
    MI_BOOL bAedAttrSet;
    MI_BOOL bAedEnable;
    MI_AI_AedConfig_t stAiAedConfig;
    MI_BOOL bAcousticEventDetected;
    MI_BOOL bLoudSoundDetected;
    MI_BOOL bSslInitAttrSet;
    MI_BOOL bSslConfigAttrSet;
    MI_BOOL bSslEnable;
    MI_AI_SslInitAttr_t stSslInitAttr;
    MI_AI_SslConfigAttr_t stSslConfigAttr;
    SSL_HANDLE hSslHandle;
    void *pSslWorkingBuf;
    MI_U32 u32SslFrameIndex;
    MI_S32 s32SslDoa;
    MI_BOOL bBfInitAttrSet;
    MI_BOOL bBfConfigAttrSet;
    MI_BOOL bBfEnable;
    MI_AI_BfInitAttr_t stBfInitAttr;
    MI_AI_BfConfigAttr_t stBfConfigAttr;
    BF_HANDLE hBfHandle;
    void *pBfWorkingBuf;
    MI_BOOL bSetBfDoa;
    MI_S32 s32BfDoa;
    _MI_AI_QueueInfo_t stSrcQueue;
    _MI_AI_QueueInfo_t stAecQueue;
    _MI_AI_QueueInfo_t stAecRefQueue;
    _MI_AI_QueueInfo_t stApcQuque;
    _MI_AI_QueueInfo_t stAencQueue;
    _MI_AI_QueueInfo_t stAedQueue;
    _MI_AI_QueueInfo_t stSslQueue;
    _MI_AI_QueueInfo_t stBfQueue;
    _MI_AI_QueueInfo_t stChnQueue;
    _MI_AI_QueueInfo_t stGarbageQueue;
    g726_state_t *hG726Handle;
    MI_U8 *pu8InputBuff;
    MI_U8 *pu8OutputBuff;
    MI_U8 *pu8ChnBuff;
    MI_U32 u32FileSize;
    CamOsMutex_t stChnMutex;
    MI_U32 u32Seq;
    MI_BOOL bMute;
};
typedef struct _MI_AI_ChanInfoUsr_s _MI_AI_ChanInfoUsr_t;

struct _MI_AI_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AI_ChanInfoUsr_t astChanInfo[MI_AI_MAX_CHN_NUM];
    MI_U64 u64PhyBufAddr;
    CamOsMutex_t stDevMutex;
};
typedef struct _MI_AI_DevInfoUsr_s _MI_AI_DevInfoUsr_t;

static MI_U8 u8ChipDevNum = 0;
static const MI_U32 u32AiSrcPointNumber = 256;
static _MI_AI_DevInfoUsr_t _gastAiDevInfoUsr[MI_AI_USR_MAX_DEV_NUM] = {{0}, {0, 0, 1}, {0, 0, 2}, {0, 0, 3}, {0, 0, 4}, {0, 0, 5}};

static inline MI_BOOL MI_AI_USER_CHECK_DEV_ENABLE(void)
{
    MI_S32 s32DevIdIdx;

    for (s32DevIdIdx = 0; s32DevIdIdx < MI_AI_USR_MAX_DEV_NUM; s32DevIdIdx++)
    {
        if (_gastAiDevInfoUsr[s32DevIdIdx].bDevEnable && _gastAiDevInfoUsr[s32DevIdIdx].bDevAttrSet)
        {
            DBG_WRN(879, "AiDevId[%d] is enable!!!", s32DevIdIdx);
            return TRUE;
        }
    }

    return FALSE;
}

static MI_U8 _MI_AI_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChipDevNum_t stGetChipDevNum;

    if (0 == u8ChipDevNum)
    {
        memset(&stGetChipDevNum, 0, sizeof(MI_AI_GetChipDevNum_t));
        s32Ret = MI_SYSCALL(MI_AI_GET_CHIP_DEV_NUM, &stGetChipDevNum);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(895, "Can not get AI dev num of this chip!!!\n");
            u8ChipDevNum = 0;
        }
        else
        {
            u8ChipDevNum = stGetChipDevNum.u8ChipDevNum;
        }
    }

    return u8ChipDevNum;
}

MI_S32 MI_AI_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetPubAttr_t stSetPubAttr;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_POINTER(pstAttr);

    MI_AI_LOCK_DEV(AiDevId);

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_32000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != pstAttr->eSamplerate))
    {
        DBG_ERR(6316, "Invalid sample rate!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (E_MI_AUDIO_BIT_WIDTH_16 != pstAttr->eBitwidth)
    {
        DBG_ERR(6324, "Invalid bit width!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (pstAttr->eSoundmode >= E_MI_AUDIO_SOUND_MODE_MAX)
    {
        DBG_ERR(6334, "Invalid sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if ((0 == pstAttr->u32PtNumPerFrm) || (pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate))
    {
        DBG_ERR(6342, "Invalid PtNum!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (((2 == AiDevId) || (4 == AiDevId) || (5 == AiDevId)) && (pstAttr->eWorkmode >= E_MI_AUDIO_MODE_MAX))
    {
        DBG_ERR(6358, "Invalid I2S Mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(6367, "Dev%d is already enable!!!\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stSetPubAttr, 0, sizeof(MI_AI_SetPubAttr_t));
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
        DBG_ERR(6383, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_DEV(AiDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetPubAttr);

MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetPubAttr_t stGetPubAttr;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_POINTER(pstAttr);

    MI_AI_LOCK_DEV(AiDevId);

    memset(&stGetPubAttr, 0, sizeof(MI_AI_GetPubAttr_t));
    stGetPubAttr.AiDevId = AiDevId;
    s32Ret = MI_SYSCALL(MI_AI_GET_PUB_ATTR, &stGetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstAttr, &stGetPubAttr.stAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(6415, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    MI_AI_UNLOCK_DEV(AiDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetPubAttr);

MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AI_CHECK_DEVID(AiDevId);

    MI_AI_LOCK_DEV(AiDevId);

    if (MI_AI_USER_CHECK_DEV_ENABLE())
    {
        s32Ret = MI_AI_ERR_BUSY;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevAttrSet)
    {
        DBG_ERR(6445, "Dev%d has not be set pub attribute.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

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
        DBG_ERR(6486, "Dev%d failed to enable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_DEV(AiDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_Enable);

MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AI_CHECK_DEVID(AiDevId);

    MI_AI_LOCK_DEV(AiDevId);

    if (FALSE == _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIdx = 0; u32ChnIdx < MI_AI_MAX_CHN_NUM; u32ChnIdx++)
    {
        if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bChanEnable)
        {
            DBG_ERR(6529, "Dev%d Chn%d is enable.\n", AiDevId, u32ChnIdx);
            s32Ret = MI_AI_ERR_BUSY;
            goto UNLOCK_AND_RETURN;
        }
    }

    s32Ret = MI_SYSCALL(MI_AI_DISABLE, &AiDevId);
    if (MI_SUCCESS == s32Ret)
    {
        for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bMute  = FALSE;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
        }
        _gastAiDevInfoUsr[AiDevId].bDevEnable = FALSE;
    }
    else
    {
        DBG_ERR(6563, "Dev%d failed to disable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_DEV(AiDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_Disable);

MI_S32 MI_AI_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableChn_t stEnableChn;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if ((E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode) && (0 != AiChn))
    {
        DBG_ERR(6610, "Queue mode only support channel 0!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(6617, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stEnableChn, 0, sizeof(MI_AI_EnableChn_t));
    stEnableChn.AiDevId = AiDevId;
    stEnableChn.AiChn = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_ENABLE_CHN, &stEnableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = TRUE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnId = AiChn;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = TRUE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute = FALSE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = 0;
    }
    else
    {
        DBG_ERR(6742, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableChn);

MI_S32 MI_AI_DupChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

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

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(6806, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stDisableChn, 0, sizeof(MI_AI_DisableChn_t));
    stDisableChn.AiDevId = AiDevId;
    stDisableChn.AiChn = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_DISABLE_CHN, &stDisableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = FALSE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bPortEnable = FALSE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = 0;
    }
    else
    {
        DBG_ERR(6900, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableChn);

MI_S32 MI_AI_GetFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIndex;
    MI_U32 u32CopySize  = 0;
    MI_U32 u32SrcChnCnt = 0;
    MI_U32 u32ChnCnt    = 0;
    MI_SYS_BufInfo_t stAiBufInfo;
    MI_SYS_BUF_HANDLE hAiHandle = 0;
    MI_SYS_ChnPort_t stAiChnOutputPort0;
    MI_BOOL bApcEnable;
    MI_BOOL bAecEnable;
    MI_BOOL bResampleEnbale;
    MI_BOOL bVqeEnable;
    MI_BOOL bAencEnable;
    MI_BOOL bBfEnable;
    MI_BOOL bResampleForVqe;
    MI_U32 u32BufIndex;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstFrm);

    if (s32MilliSec < -1)
    {
        DBG_ERR(6984, "Invalid paramter s32MilliSec!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    MI_AI_LOCK_CHN(AiDevId, AiChn);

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


    bResampleEnbale = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable;
    bVqeEnable      = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable;
    bApcEnable      = (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAgcOpen || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAnrOpen
                  || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bEqOpen || _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bHpfOpen) && bVqeEnable;
    bAecEnable      = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.bAecOpen && bVqeEnable;
    bAencEnable     = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable;
    bBfEnable       = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable;
    bResampleForVqe = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe;

    memset(pstFrm, 0, sizeof(MI_AUDIO_Frame_t));
    stAiChnOutputPort0.eModId    = E_MI_MODULE_ID_AI;
    stAiChnOutputPort0.u32DevId  = AiDevId;
    stAiChnOutputPort0.u32ChnId  = AiChn;
    stAiChnOutputPort0.u32PortId = 0;

    s32Ret = mi_sys_ChnOutputPortGetBufPa(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle, 0);
    if (MI_SUCCESS != s32Ret)
    {
        s32Ret = MI_AI_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }

    stAiBufInfo.stRawData.pVirAddr = mi_sys_Vmap(stAiBufInfo.stRawData.phyAddr, stAiBufInfo.stRawData.u32BufSize, FALSE);
    if (NULL == stAiBufInfo.stRawData.pVirAddr)
    {
        DBG_ERR(7118, "Dev%d Chn%d failed to vmap buffer.\n", AiDevId, AiChn);
        mi_sys_ChnOutputPortPutBuf(hAiHandle);
        s32Ret = MI_AI_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }

    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirbk     = stAiBufInfo.stRawData.pVirAddr;
    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = hAiHandle;

    u32BufIndex = stAiBufInfo.stRawData.u64SeqNum;
    if (u32BufIndex != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq)
    {
        DBG_WRN(7132, "Dev%d Chn%d Buffer(s) is lost due to slow fetching!!!\n", AiDevId, AiChn);
        DBG_WRN(7134, "Current buf index[%d], recording buf index[%d].\n", u32BufIndex, _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = u32BufIndex;
    }

    pstFrm->eBitwidth         = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    pstFrm->eSoundmode        = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    pstFrm->u64TimeStamp      = stAiBufInfo.u64Pts;
    pstFrm->u32Seq            = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
    pstFrm->u32Len            = stAiBufInfo.stRawData.u32BufSize;
    pstFrm->u32SrcPcmLen      = stAiBufInfo.stRawData.u32BufSize;
    pstFrm->apVirAddr[0]      = stAiBufInfo.stRawData.pVirAddr;
    pstFrm->apSrcPcmVirAddr[0] = stAiBufInfo.stRawData.pVirAddr;

    for (u32ChnIndex = 1; u32ChnIndex < MI_AI_MAX_CHN_NUM; u32ChnIndex++)
    {
        pstFrm->apVirAddr[u32ChnIndex]       = NULL;
        pstFrm->apSrcPcmVirAddr[u32ChnIndex] = NULL;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode))
    {
        if (2 != AiDevId)
        {
            u32CopySize  = stAiBufInfo.stRawData.u32BufSize / 2;
            u32SrcChnCnt = 1;
        }
        else
        {
            u32CopySize  = stAiBufInfo.stRawData.u32BufSize;
            u32SrcChnCnt = 0;
        }
        u32ChnCnt = 1;

        if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute)
        {
            memset(pstFrm->apVirAddr[0], 0, u32CopySize);
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        if (2 != AiDevId)
        {
            if (1 == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
            {
                u32SrcChnCnt = 1;
            }
            else
            {
                u32SrcChnCnt = 2;
            }
            u32CopySize  = stAiBufInfo.stRawData.u32BufSize / (_gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt + u32SrcChnCnt);
        }
        else
        {
            u32CopySize  = stAiBufInfo.stRawData.u32BufSize / _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            u32SrcChnCnt = 0;
        }

        u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
        for (u32ChnIndex = 1; u32ChnIndex < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIndex++)
        {
            pstFrm->apVirAddr[u32ChnIndex]       = pstFrm->apVirAddr[0] + u32CopySize * u32ChnIndex;
            pstFrm->apSrcPcmVirAddr[u32ChnIndex] = pstFrm->apVirAddr[u32ChnIndex];

            if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute)
            {
                memset(pstFrm->apVirAddr[u32ChnIndex], 0, u32CopySize);
            }
        }
    }

    if (NULL != pstAecFrm)
    {
        pstAecFrm->stRefFrame.eBitwidth    = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
        pstAecFrm->stRefFrame.eSoundmode   = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
        pstAecFrm->stRefFrame.u64TimeStamp = stAiBufInfo.u64Pts;
        pstAecFrm->stRefFrame.u32Seq       = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;

        for (u32ChnIndex = 0; u32ChnIndex < MI_AI_MAX_CHN_NUM; u32ChnIndex++)
        {
            pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = NULL;
        }

        if (2 != AiDevId)
        {
            pstAecFrm->stRefFrame.u32Len = u32CopySize * u32SrcChnCnt;
            pstAecFrm->bValid            = TRUE;
            for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
            {
                pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] =
                    stAiBufInfo.stRawData.pVirAddr + stAiBufInfo.stRawData.u32BufSize / (u32ChnCnt + u32SrcChnCnt) * (u32ChnCnt + u32ChnIndex);
            }
        }
        else
        {
            pstAecFrm->stRefFrame.u32Len = 0;
            pstAecFrm->bValid            = FALSE;
        }
    }

    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq++;

    if ((FALSE == bAecEnable) && (FALSE == bApcEnable) && (FALSE == bResampleEnbale) && (FALSE == bAencEnable)
        && (FALSE == bBfEnable) && (FALSE == bResampleForVqe))
    {
        if (2 != AiDevId)
        {
            pstFrm->u32Len -= u32CopySize * u32SrcChnCnt;
        }
    }

    if (2 != AiDevId)
    {
        pstFrm->u32SrcPcmLen -= u32CopySize * u32SrcChnCnt;
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetFrame);

MI_S32 MI_AI_ReleaseFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32i;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstFrm);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if ((TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable) || (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable))
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    mi_sys_UnVmap(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirbk);
    mi_sys_ChnOutputPortPutBufPa(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle);

    for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
    {
        pstFrm->apVirAddr[u32i] = NULL;
    }
    pstFrm->u32Len = 0;

    if ((NULL != pstAecFrm) && (TRUE == pstAecFrm->bValid))
    {
        for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
        {
            pstAecFrm->stRefFrame.apVirAddr[u32i] = NULL;
        }
        pstAecFrm->stRefFrame.u32Len = 0;
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_ReleaseFrame);

MI_S32 MI_AI_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetChnParam_t stSetChnParam;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstChnParam);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(7901, "Device is not enable!!!\n");
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == pstChnParam->stChnGain.bEnableGainSet)
    {
        if ((pstChnParam->stChnGain.s16RearGain < -60) || (pstChnParam->stChnGain.s16RearGain > 30))
        {
            DBG_ERR(7912, "Rear Gain only support -60 ~ 30 dB!!!\n");
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }

        if ((0 == AiDevId) || (4 == AiDevId))
        {
            if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 21))
            {
                DBG_ERR(7923, "Amic Front Gain only support 0~21!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                goto UNLOCK_AND_RETURN;
            }
        }
        else if (3 == AiDevId)
        {
            if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 7))
            {
                DBG_ERR(7933, "Linein Front Gain only support 0~7!!!\n");
                s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                goto UNLOCK_AND_RETURN;
            }
        }
        else if (2 == AiDevId)
        {
            DBG_ERR(7940, "Device I2S Rx does not support gain setting!!!\n");
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }
    else if (FALSE == pstChnParam->stChnGain.bEnableGainSet)
    {
        DBG_ERR(7948, "No parameters need to be set!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stSetChnParam, 0, sizeof(MI_AI_SetChnParam_t));
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AI_ChnParam_t));
    stSetChnParam.AiDevId = AiDevId;
    stSetChnParam.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_SET_CHN_PARAM, &stSetChnParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(7960, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetChnParam);

MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnParam_t stGetChnParam;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstChnParam);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(7980, "Device is not enable!!!\n");
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stGetChnParam, 0, sizeof(MI_AI_GetChnParam_t));
    stGetChnParam.AiDevId = AiDevId;
    stGetChnParam.AiChn = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_PARAM, &stGetChnParam);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AI_ChnParam_t));
    }
    else
    {
        DBG_ERR(7995, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetChnParam);

MI_S32 MI_AI_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_SampleRate_e eInSampleRate;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    BUG_ON((E_MI_AUDIO_SAMPLE_RATE_8000 != eOutSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != eOutSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_32000 != eOutSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != eOutSampleRate));

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if ((TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable) && (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnableForVqe))
    {
        eInSampleRate = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate;
    }
    else
    {
        eInSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;
    }

    if (eInSampleRate == eOutSampleRate)
    {
        DBG_ERR(8041, "Don't need to resample!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(8048, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(8055, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable)
    {
        DBG_ERR(8062, "Dev%d Chn%d has been enable resample!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(8156, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableReSmp);

MI_S32 MI_AI_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(8196, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(8203, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bResampleEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(8270, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableReSmp);

MI_S32 MI_AI_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16ChanlNum;
    MI_U32 u32BitWidthByte;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstVqeConfig);
    BUG_ON((E_MI_AUDIO_SAMPLE_RATE_8000 != pstVqeConfig->s32WorkSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstVqeConfig->s32WorkSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_32000 != pstVqeConfig->s32WorkSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != pstVqeConfig->s32WorkSampleRate));

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(8366, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(8373, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    MI_AI_TRANS_EMODE_TO_CHAN(8379, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode, u16ChanlNum);
    if ((0 == pstVqeConfig->u32ChnNum) || (pstVqeConfig->u32ChnNum > u16ChanlNum))
    {
        DBG_ERR(8383, "Dev%d Chn%d illegal channel number[%d], sound mode channel number[%d]!!!\n", AiDevId, AiDevId, pstVqeConfig->u32ChnNum, u16ChanlNum);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (E_MI_AUDIO_SAMPLE_RATE_32000 == pstVqeConfig->s32WorkSampleRate)
    {
        DBG_ERR(8390, "Dev%d Chn%d Vqe does not support 32K!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == pstVqeConfig->bAecOpen)
    {
        if (2 == AiDevId)
        {
            DBG_ERR(8400, "Dev%d Chn%d I2S RX dose not support AEC!!!\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }

        if ((E_MI_AUDIO_SAMPLE_RATE_8000 != pstVqeConfig->s32WorkSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstVqeConfig->s32WorkSampleRate))
        {
            DBG_ERR(8408, "Dev%d Chn%d Aec only supports 8/16K.\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    if (TRUE == pstVqeConfig->bHpfOpen)
    {
        if ((E_MI_AUDIO_ALGORITHM_MODE_DEFAULT != pstVqeConfig->stHpfCfg.eMode) && (E_MI_AUDIO_ALGORITHM_MODE_USER != pstVqeConfig->stHpfCfg.eMode))
        {
            DBG_ERR(8422, "Dev%d Chn%d Hpf dose not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stHpfCfg.eMode);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }

        if ((E_MI_AUDIO_HPF_FREQ_80 != pstVqeConfig->stHpfCfg.eHpfFreq) && (E_MI_AUDIO_HPF_FREQ_120 != pstVqeConfig->stHpfCfg.eHpfFreq) && (E_MI_AUDIO_HPF_FREQ_150 != pstVqeConfig->stHpfCfg.eHpfFreq))
        {
            DBG_ERR(8432, "Dev%d Chn%d Hpf frequency only supports 80/120/150Hz, current HpfFreq is [%d]Hz.\n", AiDevId, AiChn, pstVqeConfig->stHpfCfg.eHpfFreq);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }

        if ((E_MI_AUDIO_SAMPLE_RATE_8000 != pstVqeConfig->s32WorkSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstVqeConfig->s32WorkSampleRate))
        {
            DBG_ERR(8440, "Dev%d Chn%d Hpf only supports 8/16K!!!\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    if (TRUE == pstVqeConfig->bAnrOpen)
    {
        if ((E_MI_AUDIO_ALGORITHM_MODE_DEFAULT != pstVqeConfig->stAnrCfg.eMode) && (E_MI_AUDIO_ALGORITHM_MODE_USER != pstVqeConfig->stAnrCfg.eMode) && (E_MI_AUDIO_ALGORITHM_MODE_MUSIC != pstVqeConfig->stAnrCfg.eMode))
        {
            DBG_ERR(8453, "Dev%d Chn%d Anr not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stAnrCfg.eMode);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }

        if ((E_MI_AUDIO_NR_SPEED_LOW != pstVqeConfig->stAnrCfg.eNrSpeed) && (E_MI_AUDIO_NR_SPEED_MID != pstVqeConfig->stAnrCfg.eNrSpeed) && (E_MI_AUDIO_NR_SPEED_HIGH != pstVqeConfig->stAnrCfg.eNrSpeed))
        {
            DBG_ERR(8463, "Dev%d Chn%d Anr speed only supports low/mid/high speed, current speed is [%d].\n", AiDevId, AiChn, pstVqeConfig->stAnrCfg.eNrSpeed);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    if (TRUE == pstVqeConfig->bAgcOpen)
    {
        if ((E_MI_AUDIO_ALGORITHM_MODE_DEFAULT != pstVqeConfig->stAgcCfg.eMode) && (E_MI_AUDIO_ALGORITHM_MODE_USER != pstVqeConfig->stAgcCfg.eMode) && (E_MI_AUDIO_ALGORITHM_MODE_MUSIC != pstVqeConfig->stAgcCfg.eMode))
        {
            DBG_ERR(8476, "Dev%d Chn%d Agc not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stAgcCfg.eMode);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    if (TRUE == pstVqeConfig->bEqOpen)
    {
        if ((E_MI_AUDIO_ALGORITHM_MODE_DEFAULT != pstVqeConfig->stEqCfg.eMode) && (E_MI_AUDIO_ALGORITHM_MODE_USER != pstVqeConfig->stEqCfg.eMode))
        {
            DBG_ERR(8490, "Dev%d Chn%d Eq not support this mode[%d].\n", AiDevId, AiChn, pstVqeConfig->stEqCfg.eMode);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet)
    {
        if (pstVqeConfig->s32WorkSampleRate != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.s32WorkSampleRate)
        {
            DBG_ERR(8502, "Dev%d Chn%d Vqe does not support to change sample rate.\nYou can reset sample rate after disable                 Vqe.\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }

        if (pstVqeConfig->u32ChnNum != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stAiVqeConfig.u32ChnNum)
        {
            DBG_ERR(8512, "Dev%d Chn%d Vqe does not support to change channel number.\nYou can reset sample rate after disable                 Vqe.\n", AiDevId, AiChn);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    MI_AI_TRANS_EMODE_TO_CHAN(8517, _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode, u16ChanlNum);
    MI_AI_TRANS_BITWIDTH_TO_BYTE(8518, _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    DBG_ERR(9010, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetVqeAttr);

MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstVqeConfig);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9033, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9051, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetVqeAttr);

MI_S32 MI_AI_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9079, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(9086, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet)
    {
        DBG_ERR(9093, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9135, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableVqe);

MI_S32 MI_AI_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9163, "Dev%d has not been enabled.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(9170, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeAttrSet)
    {
        DBG_ERR(9177, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9249, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableVqe);

MI_S32 MI_AI_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstAencConfig);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (pstAencConfig->eAencType >= E_MI_AUDIO_AENC_TYPE_INVALID)
    {
        DBG_ERR(9281, "Invalid AencType[%d], Dev[%d]Chn[%d]!!!\n", pstAencConfig->eAencType, AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9288, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(9295, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable)
    {
        DBG_ERR(9302, "Dev%d Chn%d has been enabled aenc.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9342, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetAencAttr);

MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstAencConfig);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9366, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9374, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetAencAttr);

MI_S32 MI_AI_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9409, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_WRN(9416, "Dev%d Chn%d is not enable\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet)
    {
        DBG_WRN(9423, "Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9518, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableAenc);

MI_S32 MI_AI_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9559, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_WRN(9566, "Dev%d Chn%d is not enable\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencAttrSet)
    {
        DBG_WRN(9573, "Dev%d Chn%d Aenc Attr is not set\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAencEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9619, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableAenc);

MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);

    MI_AI_LOCK_DEV(AiDevId);

    if (FALSE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9639, "Dev%d has been enable!!!\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    s32Ret = MI_SYSCALL(MI_AI_CLR_PUB_ATTR, &AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(9647, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_DEV(AiDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_ClrPubAttr);

MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstSaveFileInfo);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bVqeEnable)
    {
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg == (bool)pstSaveFileInfo->bCfg)
    {
        DBG_WRN(9686, "save file info function already %s.\n", _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stSaveFileInfo.bCfg ? "enable" : "disable");
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9763, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SaveFile);

MI_S32 MI_AI_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetVqeVolume_t stVqeVolume;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9791, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stVqeVolume, 0, sizeof(MI_AI_SetVqeVolume_t));
    stVqeVolume.AiDevId = AiDevId;
    stVqeVolume.AiChn = AiChn;
    stVqeVolume.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AI_SET_VQE_VOLUME, &stVqeVolume);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32VolumeDb = s32VolumeDb;
    }
    else
    {
        DBG_ERR(9820, "Dev%d Chn%d failed to set vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetVqeVolume);

MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(ps32VolumeDb);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9840, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    *ps32VolumeDb = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32VolumeDb;

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetVqeVolume);

MI_S32 MI_AI_Init(void)
{
    return MI_SYSCALL(MI_AI_INIT, NULL);
}
EXPORT_SYMBOL(MI_AI_Init);

MI_S32 MI_AI_DeInit(void)
{
    return MI_SYSCALL(MI_AI_DEINIT, NULL);
}
EXPORT_SYMBOL(MI_AI_DeInit);

MI_S32 MI_AI_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstAedConfig);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (pstAedConfig->eSensitivity >= E_MI_AUDIO_AED_SEN_INVALID)
    {
        DBG_WRN(9909, "eSensitivity is invalid!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if ((pstAedConfig->s32VadThresholdDb < MI_AI_AED_MIN_THRESHOLD) || (pstAedConfig->s32VadThresholdDb > MI_AI_AED_MAX_THRESHOLD) || (pstAedConfig->s32LsdThresholdDb < MI_AI_AED_MIN_THRESHOLD) || (pstAedConfig->s32LsdThresholdDb > MI_AI_AED_MAX_THRESHOLD))
    {
        DBG_WRN(9921, "ThresholdDb is out of range!!!!ThresholdDb[%d,%d].\n", MI_AI_AED_MIN_THRESHOLD, MI_AI_AED_MAX_THRESHOLD);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if ((pstAedConfig->s32OperatingPoint < MI_AI_AED_MIN_POINT) || (pstAedConfig->s32OperatingPoint > MI_AI_AED_MAX_POINT))
    {
        DBG_WRN(9930, "Operating point is out of range!!!!Operating point[%d,%d].\n", MI_AI_AED_MIN_POINT, MI_AI_AED_MAX_POINT);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(9937, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(9944, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        DBG_ERR(9951, "Dev%d Chn%d has been enabled aed.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(9988, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetAedAttr);

MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstAedConfig);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10012, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10021, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetAedAttr);

MI_S32 MI_AI_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10056, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10063, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet)
    {
        DBG_ERR(10070, "Dev%d Chn%d has not been set aed attr.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10165, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableAed);

MI_S32 MI_AI_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10207, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10214, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet)
    {
        DBG_ERR(10221, "Dev%d Chn%d has not been set aed attribute.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10286, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableAed);

MI_S32 MI_AI_GetAedResult(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedResult_t *pstAedResult)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstAedResult);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10310, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10317, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedAttrSet)
    {
        DBG_ERR(10324, "Dev%d Chn%d Aed attr is not set!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        DBG_ERR(10331, "Dev%d Chn%d Aed is not enable!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10340, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetAedResult);

MI_S32 MI_AI_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if ((AiAECSndChn < 0) || (AiAECSndChn >= MI_AI_MAX_CHN_NUM) || (AiAECSndChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt))
    {
        DBG_ERR(10364, "AiAECSndChn is invalid! AiAECSndChn = %u.\n", AiAECSndChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (AiChn >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)
    {
        DBG_ERR(10372, "AiAECSndChn or AiChn is invalid!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        DBG_ERR(10379, "Ext Aec function only support mono mode!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10386, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10393, "Dev%d Chn%d is enable, not support Ext Aec!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    s32Ret = MI_AI_ERR_NOT_SUPPORT;
    DBG_ERR(10409, "Kernel mode not support!!!\n");

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetExtAecChn);

MI_S32 MI_AI_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstSslInitAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (0 == pstSslInitAttr->u32MicDistance)
    {
        DBG_ERR(10460, "SSL: Dev%d Chn%d mic distance is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10467, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10474, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        DBG_ERR(10481, "Dev%d Chn%d has been enabled ssl.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10504, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetSslInitAttr);

MI_S32 MI_AI_GetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstSslInitAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10528, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10537, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetSslInitAttr);

MI_S32 MI_AI_SetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstSslConfigAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if ((0 != (pstSslConfigAttr->s32DirectionFrameNum % 50)) || (0 == pstSslConfigAttr->s32DirectionFrameNum))
    {
        DBG_ERR(10593, "SSL: illeagl direction frame num!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10600, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10607, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10666, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetSslConfigAttr);

MI_S32 MI_AI_GetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstSslConfigAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10694, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10737, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetSslConfigAttr);

MI_S32 MI_AI_EnableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (E_MI_AUDIO_SOUND_MODE_STEREO != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        DBG_ERR(10771, "SSL: only support stereo sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10778, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10785, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet)
    {
        DBG_ERR(10792, "SSL: Dev%d Chn%d has not been set ssl init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet)
    {
        DBG_ERR(10799, "SSL: Dev%d Chn%d has not been set ssl config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(10900, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableSsl);

MI_S32 MI_AI_DisableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(10940, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(10947, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11021, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableSsl);

MI_S32 MI_AI_GetSslDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32SslDoa)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(ps32SslDoa);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11045, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(11052, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslInitAttrSet)
    {
        DBG_ERR(11059, "SSL: Dev%d Chn%d has not been set ssl init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet)
    {
        DBG_ERR(11066, "SSL: Dev%d Chn%d has not been set ssl config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        DBG_ERR(11073, "Dev%d Chn%d has not been enabled ssl.\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11081, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetSslDoa);

MI_S32 MI_AI_SetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstBfInitAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (0 == pstBfInitAttr->u32MicDistance)
    {
        DBG_ERR(11134, "BF: Dev%d Chn%d mic distance is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (2 != pstBfInitAttr->u32ChanCnt)
    {
        DBG_ERR(11141, "BF: Dev%d Chn%d channel count is illegal!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11148, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(11155, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11179, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetBfInitAttr);

MI_S32 MI_AI_GetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstBfInitAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11203, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11211, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetBfInitAttr);

MI_S32 MI_AI_SetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstBfConfigAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if ((pstBfConfigAttr->s32NoiseSupressionMode < 0) || (pstBfConfigAttr->s32NoiseSupressionMode > 15))
    {
        DBG_ERR(11267, "BF: Dev%d Chn%d noise supression mode is illegal!!! It must be (0 ~ 15).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if ((pstBfConfigAttr->s32NoiseEstimation < 0) || (pstBfConfigAttr->s32NoiseEstimation > 1))
    {
        DBG_ERR(11274, "BF: Dev%d Chn%d noise estimation is illegal!!! It must be (0 ~ 1).\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11290, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(11297, "SSL: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11360, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetBfConfigAttr);

MI_S32 MI_AI_GetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);
    MI_AI_CHECK_POINTER(pstBfConfigAttr);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11389, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11434, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetBfConfigAttr);

MI_S32 MI_AI_EnableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (E_MI_AUDIO_SOUND_MODE_STEREO != _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        DBG_ERR(11469, "Bf: only support stereo sound mode!!!\n");
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11476, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(11483, "BF: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfInitAttrSet)
    {
        DBG_ERR(11490, "BF: Dev%d Chn%d has not been set bf init attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet)
    {
        DBG_ERR(11497, "Bf: Dev%d Chn%d has not been set bf config attr!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11609, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_EnableBf);

MI_S32 MI_AI_DisableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11649, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(11656, "BF: Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bBfEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(11733, "Kernel mode not support!!!\n");
    s32Ret = MI_AI_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_DisableBf);

MI_S32 MI_AI_SetBfAngle(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfAngle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetBfDoa_t stSetBfDoa;

    MI_AI_CHECK_DEVID(AiDevId);
    MI_AI_CHECK_CHNID(AiDevId, AiChn);

    if ((s32BfAngle < -180) || (s32BfAngle > 180))
    {
        DBG_ERR(11771, "s32BfDoa[%d] only supports -180~180 currently.\n", s32BfAngle);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        DBG_ERR(11781, "Dev%d has not been enable.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(11788, "Dev%d Chn%d has not been enabled!!!\n", AiDevId, AiChn);
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stSetBfDoa, 0, sizeof(MI_AI_SetBfDoa_t));
    stSetBfDoa.AiDevId = AiDevId;
    stSetBfDoa.AiChn = AiChn;
    stSetBfDoa.s32BfDoa = s32BfAngle;
    s32Ret = MI_SYSCALL(MI_AI_SET_BF_DOA, &stSetBfDoa);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bSetBfDoa = TRUE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32BfDoa  = s32BfAngle;
    }
    else
    {
        DBG_ERR(11806, "Dev%d Chn%d failed to set bf doa!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetBfAngle);

MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_MuteChn_t stMuteChn;

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    memset(&stMuteChn, 0, sizeof(MI_AI_MuteChn_t));
    stMuteChn.AiDevId = AiDevId;
    stMuteChn.AiChn = AiChn;
    stMuteChn.bMute = bMute;
    s32Ret = MI_SYSCALL(MI_AI_MUTE_CHN, &stMuteChn);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute = bMute;
    }

    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_SetMute);

MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_LOCK_CHN(AiDevId, AiChn);

    *pbMute = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bMute;

    MI_AI_UNLOCK_CHN(AiDevId, AiChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AI_GetMute);
