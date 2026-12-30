#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_aio_datatype.h"
#include "mi_ai.h"
#include "mi_ao.h"
#include "mi_alsa_internal.h"
#include "mi_alsa_impl.h"

MI_S32 MI_AO_Init(void);
MI_S32 MI_AO_DeInit(void);
MI_S32 MI_AI_Init(void);
MI_S32 MI_AI_DeInit(void);

#define ALSA_ASSERT(line, expr)                                                                    \
    do                                                                                             \
    {                                                                                              \
        if (!(expr))                                                                               \
        {                                                                                          \
            printk(KERN_EMERG "assertion failed %s: %d: %s\n", __FILE__, line, #expr);             \
            BUG();                                                                                 \
        }                                                                                          \
    } while (0)

static alsa_module_t _alsa_module;
static int save_volume[DEV_COUNT_MAX];
static audioBuf_t *gAoBuf[PLAYBACK_DEV_COUNT_MAX];
static audioBuf_t *gAiBuf[CAPTURE_DEV_COUNT_MAX];

MI_S32 mi_alsa_impl_init(void)
{
    if (MI_ALSA_Register() < 0)
    {
        DBG_ERR(134, "ALSA IMPL: failed to setup alsa device.\n");
        return -1;
    }
    _alsa_module.bInited = true;
    return 0;
}

MI_S32 mi_alsa_impl_exit(void)
{
    if (MI_ALSA_UnRegister() < 0)
    {
        DBG_ERR(148, "ALSA IMPL: failed to setup alsa device. \n");
        return -1;
    }
    _alsa_module.bInited = false;
    return 0;
}

int mi_alsa_device_prepare(int card_num, int dev_num, int dir)
{
    MI_S32 s32Ret = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Volume;
    int dev_id = 0;

    DBG_INFO(165, "[%d] card%d dev%d\n", 165, card_num, dev_num);
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
        dev_id = dev_num + PLAYBACK_DEV_ID_LINE_OUT;
    else if (dir == SNDRV_PCM_STREAM_CAPTURE)
        dev_id = dev_num;
    s32Volume = save_volume[dev_id];
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
    {
        if (dev_num >= PLAYBACK_DEV_COUNT_MAX)
        {
            DBG_ERR(183, "No Support Playback Dev%d\n", dev_num);
            s32Ret = -1;
            goto END;
        }
        if (_alsa_module.bPlayDevInited[dev_num])
            return 0;
        s32Ret = MI_AO_Enable(dev_num);
        if (s32Ret != 0)
        {
            DBG_ERR(196, "failed to call MI_AO_Enable, err[0x%x].\n", s32Ret);
            goto END;
        }
        s32Ret = MI_AO_EnableChn(dev_num, 0);
        if (s32Ret != 0)
        {
            DBG_ERR(203, "failed to call MI_AO_EnableChn, err[0x%x].\n", s32Ret);
            goto END;
        }
        s32Ret = MI_AO_SetVolume(dev_num, s32Volume);
        if (s32Ret != 0)
        {
            DBG_ERR(210, "failed to call MI_AO_SetVolume, err[0x%x].\n", s32Ret);
            goto END;
        }
        _alsa_module.bPlayDevInited[dev_num] = true;
    }
    else if (dir == SNDRV_PCM_STREAM_CAPTURE)
    {
        if (dev_num >= CAPTURE_DEV_COUNT_MAX)
        {
            DBG_ERR(224, "No Support Capture Dev%d\n", dev_num);
            s32Ret = -1;
            goto END;
        }
        if (_alsa_module.bCapDevInited[dev_num])
            return 0;
        s32Ret = MI_AI_Enable(dev_num);
        if (s32Ret != 0)
        {
            DBG_ERR(237, "failed to call MI_AI_Enable, err[0x%x].\n", s32Ret);
            goto END;
        }
        s32Ret = MI_AI_SetVqeVolume(dev_num, 0, s32Volume);
        if (s32Ret != 0)
        {
            DBG_ERR(244, "failed to call MI_AI_SetVqeVolume, err[0x%x].\n", s32Ret);
            goto END;
        }
        s32Ret = MI_AI_EnableChn(dev_num, 0);
        if (s32Ret != 0)
        {
            DBG_ERR(251, "failed to call MI_AI_EnableChn, err[0x%x].\n", s32Ret);
            goto END;
        }
        stChnPort.eModId = E_MI_MODULE_ID_AI;
        stChnPort.u32DevId = dev_num;
        stChnPort.u32ChnId = 0;
        stChnPort.u32PortId = 0;
        s32Ret = mi_sys_SetChnOutputPortDepth(&stChnPort, 3, 20);
        if (s32Ret != 0)
        {
            DBG_ERR(263, "failed to call mi_sys_SetChnOutputPortDepth, err[0x%x].\n", s32Ret);
            goto END;
        }
        _alsa_module.bCapDevInited[dev_num] = true;
    }
END:
    if (s32Ret != 0)
        DBG_ERR(272, "s32Ret %x\n", s32Ret);
    return s32Ret;
}

int mi_alsa_device_open(int card_num, int dev_num, int dir)
{
    MI_S32 s32Ret = 0;

    DBG_INFO(280, "card%d dev%d\n", card_num, dev_num);
    mi_sys_Init();
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
        s32Ret = MI_AO_Init();
    else if (dir == SNDRV_PCM_STREAM_CAPTURE)
        s32Ret = MI_AI_Init();
    if (s32Ret != 0)
        DBG_ERR(296, "s32Ret 0x%x\n", s32Ret);
    return s32Ret;
}

int mi_alsa_device_close(int card_num, int dev_num, int dir)
{
    DBG_INFO(305, "card%d dev%d\n", card_num, dev_num);
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
    {
        if (gAoBuf[dev_num])
        {
            vfree(gAoBuf[dev_num]);
            gAoBuf[dev_num] = NULL;
        }
        if (_alsa_module.bPlayDevInited[dev_num])
        {
            MI_AO_DisableChn(dev_num, 0);
            MI_AO_Disable(dev_num);
        }
        MI_AO_DeInit();
        _alsa_module.bPlayDevInited[dev_num] = false;
    }
    else if (dir == SNDRV_PCM_STREAM_CAPTURE)
    {
        if (gAiBuf[dev_num])
        {
            vfree(gAiBuf[dev_num]);
            gAiBuf[dev_num] = NULL;
        }
        if (_alsa_module.bCapDevInited[dev_num])
        {
            MI_AI_DisableChn(dev_num, 0);
            MI_AI_Disable(dev_num);
        }
        MI_AI_DeInit();
        _alsa_module.bCapDevInited[dev_num] = false;
    }
    mi_sys_Exit();
    return 0;
}

int mi_alsa_device_pause(int card_num, int dev_num, int dir)
{
    MI_S32 s32Ret = 0;

    DBG_INFO(356, "card%d dev%d\n", card_num, dev_num);
    printk(KERN_DEBUG "[%d] card%d dev%d\n", 357, card_num, dev_num);
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
    {
        s32Ret = MI_AO_PauseChn(dev_num, 0);
        if (s32Ret != 0)
            DBG_ERR(366, "failed to call MI_AO_PauseChn, err[0x%x].\n", s32Ret);
    }
    return s32Ret;
}

int mi_alsa_device_resume(int card_num, int dev_num, int dir)
{
    MI_S32 s32Ret = 0;

    DBG_INFO(382, "card%d dev%d\n", card_num, dev_num);
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
    {
        s32Ret = MI_AO_ResumeChn(dev_num, 0);
        if (s32Ret != 0)
            DBG_ERR(391, "failed to call MI_AO_ResumeChn, err[0x%x].\n", s32Ret);
    }
    return s32Ret;
}

int mi_alsa_device_start(int card_num, int dev_num, int dir)
{
    DBG_INFO(408, "card%d dev%d\n", card_num, dev_num);
    return 0;
}

int mi_alsa_device_stop(int card_num, int dev_num, int dir)
{
    DBG_INFO(431, "card%d dev%d\n", card_num, dev_num);
    return 0;
}

uint mi_alsa_device_pointer(int card_num, int dev_num, int dir, uint count)
{
    audioBuf_t *pstBuf;
    char *ptr;

    DBG_INFO(451, "card%d dev%d count%u\n", card_num, dev_num, count);
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
    {
        MI_AUDIO_DEV AoDevId = dev_num;

        ALSA_ASSERT(459, gAoBuf[AoDevId]);
        pstBuf = gAoBuf[AoDevId];
        ptr = pstBuf->hw_ptr;
    }
    else if (dir == SNDRV_PCM_STREAM_CAPTURE)
    {
        MI_AUDIO_DEV AiDevId = dev_num;

        ALSA_ASSERT(473, gAiBuf[AiDevId]);
        pstBuf = gAiBuf[AiDevId];
        ptr = pstBuf->appl_ptr;
    }
    else
    {
        return count;
    }
    ptr += count;
    return (ptr - pstBuf->buf) % (pstBuf->length / 2);
}

s32 mi_alsa_device_hw_params(int card_num, int dev_num, int dir, struct snd_pcm_hw_params *hw_params)
{
    MI_S32 s32Ret = 0;
    MI_U32 u32BufSize;

    DBG_INFO(491, "card%d dev%d\n", card_num, dev_num);
    DBG_INFO(492, "params_access   = %u\n", params_access(hw_params));
    DBG_INFO(493, "params_format   = %u\n", params_format(hw_params));
    DBG_INFO(494, "params_rate     = %u\n", params_rate(hw_params));
    DBG_INFO(495, "params_channels = %u\n", params_channels(hw_params));
    DBG_INFO(496, "params width = %d\n", params_width(hw_params));
    DBG_INFO(497, "periods_size = %u\n", params_period_size(hw_params));
    DBG_INFO(498, "periods_bytes = %u\n", params_period_bytes(hw_params));
    DBG_INFO(499, "buffer_bytes = %u\n", params_buffer_bytes(hw_params));
    u32BufSize = params_buffer_bytes(hw_params);
    if (dir == SNDRV_PCM_STREAM_PLAYBACK)
    {
        MI_AUDIO_Attr_t stAoAttr;

        switch (params_width(hw_params))
        {
            case 16:
                stAoAttr.eBitwidth = E_MI_AUDIO_BIT_WIDTH_16;
                break;
            case 24:
                stAoAttr.eBitwidth = E_MI_AUDIO_BIT_WIDTH_24;
                break;
            default:
                break;
        }
        stAoAttr.eSamplerate = params_rate(hw_params);
        stAoAttr.eSoundmode = params_channels(hw_params) - 1;
        stAoAttr.eWorkmode = E_MI_AUDIO_MODE_I2S_MASTER;
        stAoAttr.u32FrmNum = 0;
        stAoAttr.u32ChnCnt = 1;
        stAoAttr.u32PtNumPerFrm = params_period_size(hw_params);
        stAoAttr.WorkModeSetting.stI2sConfig.eI2sBitWidth = E_MI_AUDIO_BIT_WIDTH_16;
        s32Ret = MI_AO_SetPubAttr(dev_num, &stAoAttr);
        if (s32Ret != 0)
        {
            DBG_ERR(539, "failed to call MI_AO_SetPubAttr, err[0x%x].\n", s32Ret);
            goto END;
        }
        u32BufSize = u32BufSize * 2 + sizeof(audioBuf_t);
        gAoBuf[dev_num] = (audioBuf_t *)vmalloc(u32BufSize);
        gAoBuf[dev_num]->length = u32BufSize - sizeof(audioBuf_t);
        gAoBuf[dev_num]->hw_ptr = gAoBuf[dev_num]->buf;
        gAoBuf[dev_num]->appl_ptr = gAoBuf[dev_num]->buf;
    }
    else if (dir == SNDRV_PCM_STREAM_CAPTURE)
    {
        MI_AUDIO_Attr_t stAiAttr;

        switch (params_width(hw_params))
        {
            case 16:
                stAiAttr.eBitwidth = E_MI_AUDIO_BIT_WIDTH_16;
                break;
            case 24:
                stAiAttr.eBitwidth = E_MI_AUDIO_BIT_WIDTH_24;
                break;
            default:
                break;
        }
        stAiAttr.eSamplerate = params_rate(hw_params);
        stAiAttr.eSoundmode = params_channels(hw_params) - 1;
        stAiAttr.eWorkmode = E_MI_AUDIO_MODE_I2S_MASTER;
        stAiAttr.u32FrmNum = 0;
        stAiAttr.u32ChnCnt = 1;
        stAiAttr.u32PtNumPerFrm = params_period_size(hw_params);
        stAiAttr.WorkModeSetting.stI2sConfig.eI2sBitWidth = E_MI_AUDIO_BIT_WIDTH_16;
        s32Ret = MI_AI_SetPubAttr(dev_num, &stAiAttr);
        if (s32Ret != 0)
        {
            DBG_ERR(580, "failed to call MI_AI_SetPubAttr, err[0x%x].\n", s32Ret);
            goto END;
        }
        u32BufSize = u32BufSize * 2 + sizeof(audioBuf_t);
        gAiBuf[dev_num] = (audioBuf_t *)vmalloc(u32BufSize);
        gAiBuf[dev_num]->length = u32BufSize - sizeof(audioBuf_t);
        gAiBuf[dev_num]->hw_ptr = gAiBuf[dev_num]->buf;
        gAiBuf[dev_num]->appl_ptr = gAiBuf[dev_num]->buf;
    }
END:
    if (s32Ret != 0)
        DBG_ERR(594, "s32Ret 0x%x\n", s32Ret);
    return s32Ret;
}

int mi_alsa_capture(int card_num, int dev_num, void *from, u32 length)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AiDevId = dev_num;
    MI_AUDIO_Attr_t stAiAttr;
    MI_AUDIO_Frame_t stAiFrame;
    audioBuf_t *pstBuf;
    long avail;
    int size;

    ALSA_ASSERT(611, gAiBuf[AiDevId]);
    pstBuf = gAiBuf[AiDevId];
    DBG_INFO(614, "dev%d length%u\n", dev_num, length);
    if (length > pstBuf->length)
    {
        DBG_ERR(619, "OverFlow!!! len%u get%u\n", gAoBuf[AiDevId]->length, length);
        return -EINVAL;
    }
    avail = pstBuf->hw_ptr - pstBuf->appl_ptr;
    DBG_INFO(625, "avail %ld length%u\n", avail, length);
    if (avail < 0)
        avail += pstBuf->length;
    if (avail < length)
    {
        s32Ret = MI_AI_GetPubAttr(AiDevId, &stAiAttr);
        if (s32Ret != 0)
        {
            DBG_ERR(640, "MI_AO_GetPubAttr failed 0x%x\n", s32Ret);
            return s32Ret;
        }
        DBG_INFO(643, "numperf%u chn%u\n", stAiAttr.u32PtNumPerFrm, stAiAttr.u32ChnCnt);
        s32Ret = MI_AI_GetFrame(AiDevId, 0, &stAiFrame, NULL, -1);
        if (s32Ret != 0)
        {
            DBG_ERR(648, "failed to call MI_AI_GetFrame, err[0x%x].\n", s32Ret);
            return s32Ret;
        }
        size = pstBuf->buf + pstBuf->length - pstBuf->hw_ptr;
        if (size > stAiFrame.u32Len)
            size = stAiFrame.u32Len;
        memcpy(pstBuf->hw_ptr, stAiFrame.apVirAddr[0], size);
        memcpy(pstBuf->buf, (char *)stAiFrame.apVirAddr[0] + size, stAiFrame.u32Len - size);
        pstBuf->hw_ptr += stAiFrame.u32Len;
        MI_AI_ReleaseFrame(AiDevId, 0, &stAiFrame, NULL);
    }
    size = pstBuf->buf + pstBuf->length - pstBuf->appl_ptr;
    if (size > length)
        size = length;
    if ((unsigned long)from >= PAGE_OFFSET)
    {
        memcpy(from, pstBuf->appl_ptr, size);
        memcpy((char *)from + size, pstBuf->buf, length - size);
    }
    else
    {
        CamOsCopyToUpperLayer(from, pstBuf->appl_ptr, size);
        CamOsCopyToUpperLayer((char *)from + size, pstBuf->buf, length - size);
    }
    pstBuf->appl_ptr += length;
    if (pstBuf->appl_ptr >= pstBuf->buf + pstBuf->length)
        pstBuf->appl_ptr -= pstBuf->length;
    if (pstBuf->hw_ptr >= pstBuf->buf + pstBuf->length)
        pstBuf->hw_ptr -= pstBuf->length;
    return length;
}

int mi_alsa_playback(int card_num, int dev_num, void *to, u32 length)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AoDevId = dev_num;
    MI_AUDIO_Attr_t stAoAttr;
    MI_AUDIO_Frame_t stAoFrame;
    audioBuf_t *pstBuf;

    ALSA_ASSERT(705, gAoBuf[AoDevId]);
    pstBuf = gAoBuf[AoDevId];
    DBG_INFO(708, "dev%d length%u addr%p\n", dev_num, length, pstBuf->buf);
    if (length > gAoBuf[AoDevId]->length)
    {
        DBG_ERR(712, "OverFlow!!! len%u get%u\n", gAoBuf[AoDevId]->length, length);
        return -EINVAL;
    }
    s32Ret = MI_AO_GetPubAttr(AoDevId, &stAoAttr);
    if (s32Ret < 0)
    {
        DBG_ERR(718, "MI_AO_GetPubAttr failed 0x%x\n", s32Ret);
        return s32Ret;
    }
    stAoFrame.eBitwidth = stAoAttr.eBitwidth;
    stAoFrame.eSoundmode = stAoAttr.eSoundmode;
    stAoFrame.u32Len = length;
    stAoFrame.apVirAddr[0] = pstBuf->buf;
    stAoFrame.apVirAddr[1] = NULL;
    if ((unsigned long)to >= PAGE_OFFSET)
        memcpy(pstBuf->buf, to, length);
    else
        CamOsCopyFromUpperLayer(pstBuf->buf, to, length);
    do
    {
        s32Ret = MI_AO_SendFrame(AoDevId, 0, &stAoFrame, -1);
        if (s32Ret != 0)
            DBG_ERR(745, "failed to call MI_AO_SendFrame, err[0x%x].", s32Ret);
    } while (s32Ret != 0);
    pstBuf->hw_ptr += length;
    if (pstBuf->hw_ptr >= pstBuf->buf + pstBuf->length)
        pstBuf->hw_ptr -= pstBuf->length;
    return s32Ret;
}

int MI_ALSA_SetVolume(MI_ALSA_Ctl_DeviceId_e dev_id, long value)
{
    MI_S32 s32Ret = 0;
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_DEV AoDevId;

    if (dev_id <= CAPTURE_DEV_ID_MAX)
    {
        AiDevId = dev_id;
        switch (AiDevId)
        {
            case CAPTURE_DEV_ID_AMIC:
            case CAPTURE_DEV_ID_DMIC:
            case CAPTURE_DEV_ID_LINE_IN:
                if (_alsa_module.bCapDevInited[AiDevId])
                {
                    s32Ret = MI_AI_SetVqeVolume(AiDevId, 0, value);
                    if (s32Ret != 0)
                    {
                        DBG_ERR(826, "failed to call MI_AI_SetVqeVolume, err[0x%x].\n", s32Ret);
                        return s32Ret;
                    }
                }
                else
                {
                    save_volume[dev_id] = value;
                }
                break;
            default:
                break;
        }
    }
    else if (dev_id <= PLAYBACK_DEV_ID_MAX)
    {
        AoDevId = (dev_id == PLAYBACK_DEV_ID_I2S_TX) ? 1 : 0;
        if (_alsa_module.bPlayDevInited[AoDevId])
        {
            s32Ret = MI_AO_SetVolume(AoDevId, value);
            if (s32Ret != 0)
            {
                DBG_ERR(914, "failed to call MI_AO_SetVolume");
                return s32Ret;
            }
        }
        else
        {
            save_volume[dev_id] = value;
        }
    }
    return s32Ret;
}
