#include <poll.h>
#include <string.h>
#include <sys/ioctl.h>
#include "mdrv_hvsp_io_i3.h"
#include "mdrv_scldma_io_i3.h"
#include "omx_comp_debug_levels.h"
#include "omx_videosrc_hvsp.h"

#define VERCHK_MAGIC 0x4d530000
#define VERCHK(cfg, version) \
    do \
    { \
        (cfg)->VerChk_Version = VERCHK_MAGIC | (version); \
        (cfg)->VerChk_Size = sizeof(*(cfg)); \
    } while (0)
#define ACTIVE_INDEX_INVALID 4
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define FRAME_SIZE_MIN (128 * 96)
#define FRAME_SIZE_MAX (3840 * 2160)

static const OMX2SCLDMA_COLORTYPE g_SupportedColorTable[] = {
    {OMX_COLOR_FormatYCbYCr, E_IOCTL_SCLDMA_COLOR_YUV422, 16},
    {OMX_COLOR_FormatYCrYCb, E_IOCTL_SCLDMA_COLOR_YUV422, 16},
    {OMX_COLOR_FormatYUV420SemiPlanar, E_IOCTL_SCLDMA_COLOR_YUV420, 12},
    {OMX_COLOR_FormatMstarSensor16bitYC, E_IOCTL_SCLDMA_COLOR_NUM, 16},
    {OMX_COLOR_FormatMstarSensor16bitRaw, E_IOCTL_SCLDMA_COLOR_NUM, 16},
};

static const OMX2SCLDMA_MEMTYPE g_SupportedMemOutTable[] = {
    {OMX_VIDEOSRC_SCLDMA_MEM_FRM, E_IOCTL_SCLDMA_MEM_FRM},
    {OMX_VIDEOSRC_SCLDMA_MEM_SNP, E_IOCTL_SCLDMA_MEM_SNP},
    {OMX_VIDEOSRC_SCLDMA_MEM_FRM2, E_IOCTL_SCLDMA_MEM_FRM2},
    {OMX_VIDEOSRC_SCLDMA_MEM_IMI, E_IOCTL_SCLDMA_MEM_IMI},
};

static const OMX2SCLDMA_BUFFMD g_SupportedBuffMdTable[] = {
    {120, E_IOCTL_SCLDMA_BUFFER_MD_SINGLE},
    {171, E_IOCTL_SCLDMA_BUFFER_MD_RING},
};

static const OMX2HVSP_COLORTYPE g_stHvspSupportedColorTable[] = {
    {OMX_COLOR_FormatYCbYCr, E_IOCTL_HVSP_COLOR_YUV422, 16},
    {OMX_COLOR_FormatYCrYCb, E_IOCTL_HVSP_COLOR_YUV422, 16},
    {OMX_COLOR_FormatYUV420SemiPlanar, E_IOCTL_HVSP_COLOR_YUV420, 12},
    {OMX_COLOR_FormatMstarSensor16bitYC, E_IOCTL_HVSP_COLOR_NUM, 16},
    {OMX_COLOR_FormatMstarSensor16bitRaw, E_IOCTL_HVSP_COLOR_NUM, 16},
};

static const OMX2HVSP_SOURCETYPE g_stHvspSupportedSourceTable[] = {
    {OMX_VIDEO_SOURCE_ISP, E_IOCTL_HVSP_SRC_ISP},
    {OMX_VIDEO_SOURCE_BT656, E_IOCTL_HVSP_SRC_BT656},
    {OMX_VIDEO_SOURCE_DRAM, E_IOCTL_HVSP_SRC_DRAM},
    {OMX_VIDEO_SOURCE_HVSP, E_IOCTL_HVSP_SRC_HVSP},
    {OMX_VIDEO_SOURCE_DBGPAT, E_IOCTL_HVSP_SRC_PAT_TGEN},
};

OMX_ERRORTYPE ConvertInputCfgOmxToHvsp(const OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstOmxsource, ST_IOCTL_HVSP_INPUT_CONFIG *pstHvspInputDest);
OMX_ERRORTYPE ConvertOutputCfgOmxToHvsp(const OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstOmxsource, ST_IOCTL_HVSP_OUTPUT_CONFIG *pstHvspOutputDest);
OMX_ERRORTYPE ConvertScalingCfgOmxToHvsp(const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstOmxsource, ST_IOCTL_HVSP_SCALING_CONFIG *pstHvspScalingDest);
OMX_ERRORTYPE ConvertBufferCfgOmxToSCLDMA(const OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstOmxsource, ST_IOCTL_SCLDMA_BUFFER_CONFIG *pstDmaOutDest);
OMX_ERRORTYPE MapMemTypeOmxToSCLDMA(OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemType, EN_IOCTL_SCLDMA_MEM_TYPE *peDmaOutMemType);
OMX_ERRORTYPE MapColorFormatOmxToSCLDMA(OMX_COLOR_FORMATTYPE eOmxColorFormat, EN_IOCTL_SCLDMA_COLOR_TYPE *pSclDMAColorFormat);
OMX_ERRORTYPE MapBuffMdOmxToSCLDMA(OMX_U16 eOmxBufMd, EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE *peDmaOutBuffMd);
OMX_ERRORTYPE MapColorFormatOmxToHvsp(OMX_COLOR_FORMATTYPE eOmxColorFormat, EN_IOCTL_HVSP_COLOR_TYPE *pHvspColorFormat);
OMX_ERRORTYPE MapVideoSourceOmxToHvsp(OMX_VIDEO_SOURCETYPE eOmxVideosource, EN_IOCTL_HVSP_SRC_TYPE *pHvspVideoSrc);
int CheckDmaOutMemoryLayout(const ST_IOCTL_SCLDMA_BUFFER_CONFIG *pstDmaOutCfg);

int hw_hvsp_req_mem(int fd, ST_IOCTL_HVSP_REQ_MEM_CONFIG *pstHvspReqMem)
{
    int err;

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }
    if (pstHvspReqMem == NULL)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid argument \r\n", __func__);
        return -1;
    }

    VERCHK(pstHvspReqMem, IOCTL_HVSP_VERSION);
    err = ioctl(fd, IOCTL_HVSP_REQ_MEM_CONFIG, pstHvspReqMem);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, IOCTL_HVSP_REQ_MEM_CONFIG failed \r\n", __func__);
    }

    return err;
}

int hw_hvsp_input(int fd, ST_IOCTL_HVSP_INPUT_CONFIG *pstInputCfg)
{
    int err;

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }
    if (pstInputCfg == NULL)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid argument \r\n", __func__);
        return -1;
    }

    VERCHK(pstInputCfg, IOCTL_HVSP_VERSION);
    err = ioctl(fd, IOCTL_HVSP_SET_IN_CONFIG, pstInputCfg);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, IOCTL_HVSP_SET_IN_CONFIG failed \r\n", __func__);
    }

    return err;
}

int hw_hvsp_output(int fd, ST_IOCTL_HVSP_OUTPUT_CONFIG *pstOutputCfg)
{
    int err;

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }
    if (pstOutputCfg == NULL)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid argument \r\n", __func__);
        return -1;
    }

    VERCHK(pstOutputCfg, IOCTL_HVSP_VERSION);
    err = ioctl(fd, IOCTL_HVSP_SET_OUT_CONFIG, pstOutputCfg);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, IOCTL_HVSP_SET_OUT_CONFIG failed \r\n", __func__);
    }

    return err;
}

int hw_hvsp_scaling(int fd, ST_IOCTL_HVSP_SCALING_CONFIG *pstScalingCfg, int timeout)
{
    struct pollfd poll_fd;
    int err, ret;

    if (fd < 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }
    if (pstScalingCfg == NULL)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid argument \r\n", __func__);
        return -1;
    }

    VERCHK(pstScalingCfg, IOCTL_HVSP_VERSION);
    err = ioctl(fd, IOCTL_HVSP_SET_SCALING_CONFIG, pstScalingCfg);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, IOCTL_HVSP_SET_SCALING_CONFIG failed \r\n", __func__);
        return err;
    }

    if (timeout != 0)
    {
        poll_fd.fd = fd;
        poll_fd.events = POLLIN;
        poll_fd.revents = 0;
        ret = poll(&poll_fd, 1, timeout);
        if (ret > 0)
            err = (poll_fd.revents & POLLIN) ? 0 : ret;
    }

    return err;
}

int hw_scldma_output_buffer(int fd, ST_IOCTL_SCLDMA_BUFFER_CONFIG *pstOutputBufferCfg)
{
    int err;

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }
    if (pstOutputBufferCfg == NULL)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid argument \r\n", __func__);
        return -1;
    }
    if (pstOutputBufferCfg->enColorType >= E_IOCTL_SCLDMA_COLOR_NUM)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid color type %d \r\n", __func__, pstOutputBufferCfg->enColorType);
        return -1;
    }
    if (CheckDmaOutMemoryLayout(pstOutputBufferCfg) != 0)
        return -1;

    VERCHK(pstOutputBufferCfg, IOCTL_SCLDMA_VERSION);
    err = ioctl(fd, IOCTL_SCLDMA_SET_OUT_BUFFER_CONFIG, pstOutputBufferCfg);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, IOCTL_SCLDMA_SET_OUT_BUFFER_CONFIG failed \r\n", __func__);
    }

    return err;
}

int hw_scldma_output_trig(int fd, unsigned char bEnabled, EN_IOCTL_SCLDMA_MEM_TYPE eSCLDMAMem)
{
    ST_IOCTL_SCLDMA_TRIGGER_CONFIG stTrigCfg;
    int err;

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "%s(%d) invalid fd \r\n", __func__, __LINE__);
        return -1;
    }

    stTrigCfg.enMemType = eSCLDMAMem;
    stTrigCfg.bEn = bEnabled;
    VERCHK(&stTrigCfg, IOCTL_SCLDMA_VERSION);
    err = ioctl(fd, IOCTL_SCLDMA_SET_OUT_TRIGGER_CONFIG, &stTrigCfg);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "%s(%d) IOCTL_SCLDMA_SET_OUT_TRIGGER_CONFIG failed \r\n", __func__, __LINE__);
    }

    return err;
}

int hw_scldma_output_exchange_active_idx(int fd, EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemType, unsigned char u8ReadDoneIdx)
{
    ST_IOCTL_SCLDMA_ACTIVE_BUFFER_CONFIG stActiveBufferConfig = {0};

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }

    stActiveBufferConfig.enMemType = eDrvMemType;
    stActiveBufferConfig.u8ActiveBuffer = (u8ReadDoneIdx & 0x0f) | E_IOCTL_SCLDMA_ACTIVE_BUFFER_OMX;
    VERCHK(&stActiveBufferConfig, IOCTL_SCLDMA_VERSION);
    if (ioctl(fd, IOCTL_SCLDMA_GET_OUT_ACTIVE_BUFFER_CONFIG, &stActiveBufferConfig) != 0)
        return -1;

    return stActiveBufferConfig.u8ActiveBuffer;
}

int hw_scldma_output_get_active_index(int fd, EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemType, unsigned char *pu8FrmCount, void *pFrmDoneTimestamp)
{
    ST_IOCTL_SCLDMA_ACTIVE_BUFFER_CONFIG stActiveBufferConfig = {0};

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }

    stActiveBufferConfig.enMemType = eDrvMemType;
    VERCHK(&stActiveBufferConfig, IOCTL_SCLDMA_VERSION);
    if (ioctl(fd, IOCTL_SCLDMA_GET_OUT_ACTIVE_BUFFER_CONFIG, &stActiveBufferConfig) != 0)
    {
        if (pu8FrmCount)
            *pu8FrmCount = 0;
        if (pFrmDoneTimestamp)
            *(OMX_U32 *)pFrmDoneTimestamp = 0;
        return -1;
    }

    if (pu8FrmCount)
        *pu8FrmCount = stActiveBufferConfig.u8ISPcount;
    if (pFrmDoneTimestamp)
        *(OMX_U64 *)pFrmDoneTimestamp = stActiveBufferConfig.u64FRMDoneTime;

    return stActiveBufferConfig.u8ActiveBuffer;
}

int hw_hvsp_misc(int fd, unsigned int u32CmdBufStart, unsigned int u32CmdBufSize)
{
    ST_IOCTL_HVSP_MISC_CONFIG stHvspMiscCfg;
    int err;

    if (fd == -1)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid fd \r\n", __func__);
        return -1;
    }
    if (u32CmdBufStart == 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, invalid command buffer \r\n", __func__);
        return -1;
    }

    stHvspMiscCfg.u8Cmd = 0;
    stHvspMiscCfg.u32Size = u32CmdBufSize;
    stHvspMiscCfg.u32Addr = u32CmdBufStart;
    DEBUG(DEB_LEV_SIMPLE_SEQ, "In %s, cmd_size %d \r\n", __func__, u32CmdBufSize);
    err = ioctl(fd, IOCTL_HVSP_SET_MISC_CONFIG, &stHvspMiscCfg);
    if (err != 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s, IOCTL_HVSP_SET_MISC_CONFIG failed \r\n", __func__);
    }

    return err;
}

static int _hw_hvsp_trigger_privacy_mask(int fd, int enable)
{
    ST_IOCTL_HVSP_PRIMASK_TRIGGER_CONFIG stTrigger;

    if (fd < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s(%d) invalid fd \r\n", __func__, __LINE__);
        return -1;
    }

    stTrigger.bEn = enable;
    VERCHK(&stTrigger, IOCTL_HVSP_VERSION);
    if (ioctl(fd, IOCTL_HVSP_PRIMASK_TRIGGER_CONFIG, &stTrigger) < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s(%d) IOCTL_HVSP_PRIMASK_TRIGGER_CONFIG err!\r\n", __func__, __LINE__);
        return -1;
    }

    return 0;
}

static int _hw_hvsp_config_privacy_mask(int fd, ST_IOCTL_HVSP_PRIMASK_CONFIG *pstPRICfg)
{
    VERCHK(pstPRICfg, IOCTL_HVSP_VERSION);
    if (ioctl(fd, IOCTL_HVSP_SET_PRIMASK_CONFIG, pstPRICfg) < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s(%d) IOCTL_HVSP_SET_PRIMASK_CONFIG err!\r\n", __func__, __LINE__);
        return -1;
    }

    return 0;
}

int hw_mask_scaler(int fd, ST_IOCTL_HVSP_OSD_CONFIG *pstOSDcfg)
{
    if (ioctl(fd, IOCTL_HVSP_SET_OSD_CONFIG, pstOSDcfg) < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s(%d) IOCTL_HVSP_SET_PRIMASK_CONFIG err!\r\n", __func__, __LINE__);
        return -1;
    }

    return 0;
}

OMX_ERRORTYPE omx_set_mask_scaler(int fd, OMX_BOOL bEnabled)
{
    ST_IOCTL_HVSP_OSD_CONFIG stOSDcfg;

    stOSDcfg.bEn = 1;
    stOSDcfg.enOSD_loc = E_IOCTL_HVSP_OSD_LOC_AFTER;
    stOSDcfg.bOSDBypass = bEnabled == OMX_TRUE;
    stOSDcfg.bWTMBypass = 0;
    VERCHK(&stOSDcfg, IOCTL_HVSP_VERSION);
    if (hw_mask_scaler(fd, &stOSDcfg) < 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_req_hvsp_mem(int fd, unsigned short u16Pitch, unsigned short u16VSize)
{
    ST_IOCTL_HVSP_REQ_MEM_CONFIG stHvspReqMemCfg = {0};
    OMX_ERRORTYPE err;

    stHvspReqMemCfg.u16Pitch = u16Pitch;
    stHvspReqMemCfg.u16Vsize = u16VSize;
    stHvspReqMemCfg.u32MemSize = u16Pitch * u16VSize * 4;
    err = hw_hvsp_req_mem(fd, &stHvspReqMemCfg) ? OMX_ErrorHardware : OMX_ErrorNone;
    DEBUG(DEB_LEV_FULL_SEQ, "[SCL.IPM] pitch %u, memsize %lu omx_err 0x%x \r\n", stHvspReqMemCfg.u16Pitch, stHvspReqMemCfg.u32MemSize, err);

    return err;
}

OMX_ERRORTYPE omx_set_privacy_mask(int fd, const OMX_CONFIG_PRIVACYMASK *pstPrivacyMask)
{
    ST_IOCTL_HVSP_PRIMASK_CONFIG stPRICfg;

    if (fd < 0)
    {
        DEBUG(DEFAULT_MESSAGES, "%s (%d) fd invalid! \r\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }

    if (_hw_hvsp_trigger_privacy_mask(fd, 0) < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s (%d) _hw_hvsp_trigger_privacy_mask() err! \r\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pstPrivacyMask == NULL)
        return OMX_ErrorNone;

    stPRICfg.u8idx = pstPrivacyMask->nIdx;
    stPRICfg.bMask = pstPrivacyMask->bMask;
    stPRICfg.stMaskWin.u16X = pstPrivacyMask->nOffsetX;
    stPRICfg.stMaskWin.u16Y = pstPrivacyMask->nOffsetY;
    stPRICfg.stMaskWin.u16Width = pstPrivacyMask->nWidth;
    stPRICfg.stMaskWin.u16Height = pstPrivacyMask->nHeight;
    if (_hw_hvsp_config_privacy_mask(fd, &stPRICfg) < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s (%d) _hw_hvsp_config_privacy_mask() err! \r\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (_hw_hvsp_trigger_privacy_mask(fd, 1) < 0)
    {
        DEBUG(DEB_LEV_ERR, "%s (%d) _hw_hvsp_trigger_privacy_mask() err! \r\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_set_input_tgen(int fd, OMX_BOOL bOnOff)
{
    static const unsigned char input_tgen_buf_off[] = {
        0x18, 0x12, 0x80, 0x00, 0xff, 0x18, 0x12, 0x81, 0x00, 0xff,
        0x18, 0x12, 0x88, 0x20, 0xff, 0x18, 0x12, 0xe0, 0x00, 0xff,
    };

    if (bOnOff)
    {
        DEBUG(DEB_LEV_SIMPLE_SEQ, "<OMX_VSRC> input pattern ON !\r\n");
    }
    else
    {
        DEBUG(DEB_LEV_SIMPLE_SEQ, "<OMX_VSRC> input pattern OFF.\r\n");
        hw_hvsp_misc(fd, (unsigned int)input_tgen_buf_off, sizeof(input_tgen_buf_off));
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_set_hvsp_input(int fd, const OMX_VIDEOSRC_HVSP_INPUT_TYPE *pOmxHvspInput)
{
    ST_IOCTL_HVSP_INPUT_CONFIG stDrvHvspInput = {0};

    if (pOmxHvspInput == NULL)
        return OMX_ErrorBadParameter;

    ConvertInputCfgOmxToHvsp(pOmxHvspInput, &stDrvHvspInput);
    if (hw_hvsp_input(fd, &stDrvHvspInput) != 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_set_hvsp_output(int fd, const OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pOmxHvspOutput)
{
    ST_IOCTL_HVSP_OUTPUT_CONFIG stDrvHvspOutput = {0};

    if (pOmxHvspOutput == NULL)
        return OMX_ErrorBadParameter;

    ConvertOutputCfgOmxToHvsp(pOmxHvspOutput, &stDrvHvspOutput);
    if (hw_hvsp_output(fd, &stDrvHvspOutput) != 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_init_hvsp_scale(int fd, const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pOmxHvspScale)
{
    ST_IOCTL_HVSP_SCALING_CONFIG stDrvHvspScaling = {0};

    if (pOmxHvspScale == NULL)
        return OMX_ErrorBadParameter;

    ConvertScalingCfgOmxToHvsp(pOmxHvspScale, &stDrvHvspScaling);
    if (hw_hvsp_scaling(fd, &stDrvHvspScaling, 0) != 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_set_hvsp_scale(int fd, const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pOmxHvspScale)
{
    ST_IOCTL_HVSP_SCALING_CONFIG stDrvHvspScaling = {0};

    if (pOmxHvspScale == NULL)
        return OMX_ErrorBadParameter;

    ConvertScalingCfgOmxToHvsp(pOmxHvspScale, &stDrvHvspScaling);
    if (hw_hvsp_scaling(fd, &stDrvHvspScaling, -1) != 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_set_scldma_output(int fd, const OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pOmxDmaOut)
{
    ST_IOCTL_SCLDMA_BUFFER_CONFIG stDrvDmaOutCfg;

    if (pOmxDmaOut == NULL)
        return OMX_ErrorBadParameter;

    memset(&stDrvDmaOutCfg, 0, sizeof(stDrvDmaOutCfg));
    ConvertBufferCfgOmxToSCLDMA(pOmxDmaOut, &stDrvDmaOutCfg);
    if (hw_scldma_output_buffer(fd, &stDrvDmaOutCfg) != 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_set_scldma_trig(int fd, OMX_BOOL bEnabled, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat)
{
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemFormat;

    MapMemTypeOmxToSCLDMA(eOmxMemFormat, &eDrvMemFormat);
    if (hw_scldma_output_trig(fd, bEnabled, eDrvMemFormat) != 0)
        return OMX_ErrorHardware;

    return OMX_ErrorNone;
}

OMX_U8 omx_exchange_scldma_active_buffer_index(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 u8BufIndex)
{
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemFormat;
    OMX_U8 nBufIndex;

    MapMemTypeOmxToSCLDMA(eOmxMemFormat, &eDrvMemFormat);
    nBufIndex = hw_scldma_output_exchange_active_idx(fd, eDrvMemFormat, u8BufIndex & 0x0f);
    if (nBufIndex == 0xff)
        nBufIndex = ACTIVE_INDEX_INVALID;

    return nBufIndex;
}

OMX_U64 omx_get_scldma_active_buffer_timestamp(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 *pu8FrameCount)
{
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemFormat;
    OMX_U64 nFrmDoneTimestamp = 0;

    MapMemTypeOmxToSCLDMA(eOmxMemFormat, &eDrvMemFormat);
    hw_scldma_output_get_active_index(fd, eDrvMemFormat, pu8FrameCount, &nFrmDoneTimestamp);

    return nFrmDoneTimestamp;
}

OMX_U8 omx_get_scldma_active_buffer_index_with_timestamp(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 *pu8FrameCount, void *pFrmDoneTimestamp)
{
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemFormat;
    OMX_U8 nBufIndex;

    MapMemTypeOmxToSCLDMA(eOmxMemFormat, &eDrvMemFormat);
    nBufIndex = hw_scldma_output_get_active_index(fd, eDrvMemFormat, pu8FrameCount, pFrmDoneTimestamp);
    if (nBufIndex == 0xff)
        nBufIndex = ACTIVE_INDEX_INVALID;

    return nBufIndex;
}

OMX_U8 omx_get_scldma_active_buffer_index(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 *pu8FrameCount)
{
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemFormat;
    OMX_U8 nBufIndex;

    MapMemTypeOmxToSCLDMA(eOmxMemFormat, &eDrvMemFormat);
    nBufIndex = hw_scldma_output_get_active_index(fd, eDrvMemFormat, pu8FrameCount, NULL);
    if (nBufIndex == 0xff)
        nBufIndex = ACTIVE_INDEX_INVALID;

    return nBufIndex;
}

OMX_U32 omx_get_scldma_output_buffer_index(const OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstSourceCfg, const MST_KMA *pKmaInfo)
{
    OMX_U32 nBufIndex;

    if (pstSourceCfg == NULL)
        return ACTIVE_INDEX_INVALID;

    for (nBufIndex = 0; nBufIndex < pstSourceCfg->u16BufNum; nBufIndex++)
    {
        if (pstSourceCfg->stMemPair[nBufIndex].u32Base_Y == (OMX_U32)pKmaInfo->pPhys + pKmaInfo->offset)
            break;
    }
    if (nBufIndex == pstSourceCfg->u16BufNum)
        nBufIndex = ACTIVE_INDEX_INVALID;

    return nBufIndex;
}

OMX_ERRORTYPE ConvertInputCfgOmxToHvsp(const OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstOmxsource, ST_IOCTL_HVSP_INPUT_CONFIG *pstHvspInputDest)
{
    EN_IOCTL_HVSP_SRC_TYPE eHvspVideosource;
    EN_IOCTL_HVSP_COLOR_TYPE eHvspColorFormat;
    OMX_ERRORTYPE err;

    err = MapColorFormatOmxToHvsp(pstOmxsource->eOmxVideoColor, &eHvspColorFormat);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "In %s invalid color format %d \r\n", __func__, pstOmxsource->eOmxVideoColor);
        return err;
    }
    err = MapVideoSourceOmxToHvsp(pstOmxsource->eOmxVideoInput, &eHvspVideosource);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "In %s invalid source type %d \r\n", __func__, pstOmxsource->eOmxVideoInput);
        return err;
    }

    pstHvspInputDest->enSrcType = eHvspVideosource;
    pstHvspInputDest->enColor = eHvspColorFormat;
    pstHvspInputDest->stCaptureWin.u16X = pstOmxsource->stCaptureWin.u16X;
    pstHvspInputDest->stCaptureWin.u16Y = pstOmxsource->stCaptureWin.u16Y;
    pstHvspInputDest->stCaptureWin.u16Width = pstOmxsource->stCaptureWin.u16Width;
    pstHvspInputDest->stCaptureWin.u16Height = pstOmxsource->stCaptureWin.u16Height;
    pstHvspInputDest->stTimingCfg.bInterlace = pstOmxsource->stVideoTiming.bInterlaced;
    pstHvspInputDest->stTimingCfg.u16Htotal = pstOmxsource->stVideoTiming.u16Htotal;
    pstHvspInputDest->stTimingCfg.u16Vtotal = pstOmxsource->stVideoTiming.u16Vtotal;
    pstHvspInputDest->stTimingCfg.u16Vfrequency = pstOmxsource->stVideoTiming.u16Vfrequency;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE ConvertOutputCfgOmxToHvsp(const OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstOmxsource, ST_IOCTL_HVSP_OUTPUT_CONFIG *pstHvspOutputDest)
{
    EN_IOCTL_HVSP_COLOR_TYPE eHvspColorFormat;
    OMX_ERRORTYPE err;

    err = MapColorFormatOmxToHvsp(pstOmxsource->eOmxVideoColor, &eHvspColorFormat);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "In %s invalid color format %d \r\n", __func__, pstOmxsource->eOmxVideoColor);
        return err;
    }

    pstHvspOutputDest->enColor = eHvspColorFormat;
    pstHvspOutputDest->stDisplayWin.u16X = pstOmxsource->stDisplayWin.u16X;
    pstHvspOutputDest->stDisplayWin.u16Y = pstOmxsource->stDisplayWin.u16Y;
    pstHvspOutputDest->stDisplayWin.u16Width = pstOmxsource->stDisplayWin.u16Width;
    pstHvspOutputDest->stDisplayWin.u16Height = pstOmxsource->stDisplayWin.u16Height;
    pstHvspOutputDest->stTimingCfg.bInterlace = pstOmxsource->stVideoTiming.bInterlaced;
    pstHvspOutputDest->stTimingCfg.u16Htotal = pstOmxsource->stVideoTiming.u16Htotal;
    pstHvspOutputDest->stTimingCfg.u16Vtotal = pstOmxsource->stVideoTiming.u16Vtotal;
    pstHvspOutputDest->stTimingCfg.u16Vfrequency = pstOmxsource->stVideoTiming.u16Vfrequency;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE ConvertScalingCfgOmxToHvsp(const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstOmxsource, ST_IOCTL_HVSP_SCALING_CONFIG *pstHvspScalingDest)
{
    pstHvspScalingDest->u16Src_Width = pstOmxsource->u16CapWidth;
    pstHvspScalingDest->u16Src_Height = pstOmxsource->u16CapHeight;
    pstHvspScalingDest->u16Dsp_Width = pstOmxsource->u16DispWidth;
    pstHvspScalingDest->u16Dsp_Height = pstOmxsource->u16DispHeight;
    pstHvspScalingDest->bCropEn = pstOmxsource->bCropEn;
    pstHvspScalingDest->stCropWin.u16X = pstOmxsource->stCropWin.u16X;
    pstHvspScalingDest->stCropWin.u16Y = pstOmxsource->stCropWin.u16Y;
    pstHvspScalingDest->stCropWin.u16Width = pstOmxsource->stCropWin.u16Width;
    pstHvspScalingDest->stCropWin.u16Height = pstOmxsource->stCropWin.u16Height;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE ConvertBufferCfgOmxToSCLDMA(const OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstOmxsource, ST_IOCTL_SCLDMA_BUFFER_CONFIG *pstDmaOutDest)
{
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvMemFormat;
    EN_IOCTL_SCLDMA_COLOR_TYPE eDrvColor;
    EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE eDrvBuffMd;
    OMX_ERRORTYPE err;
    OMX_U8 i;

    err = MapColorFormatOmxToSCLDMA(pstOmxsource->eColor, &eDrvColor);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "In %s invalid color format %d \r\n", __func__, pstOmxsource->eColor);
        return err;
    }
    err = MapMemTypeOmxToSCLDMA(pstOmxsource->eMemType, &eDrvMemFormat);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "In %s invalid memory type %d \r\n", __func__, pstOmxsource->eMemType);
        return err;
    }
    err = MapBuffMdOmxToSCLDMA(pstOmxsource->u16BufMd, &eDrvBuffMd);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "In %s invalid buffer mode %d \r\n", __func__, pstOmxsource->u16BufMd);
        return err;
    }

    pstDmaOutDest->enMemType = eDrvMemFormat;
    pstDmaOutDest->enColorType = eDrvColor;
    pstDmaOutDest->enBufMDType = eDrvBuffMd;
    pstDmaOutDest->u16BufNum = pstOmxsource->u16BufNum;
    pstDmaOutDest->u16Width = pstOmxsource->u16Width;
    pstDmaOutDest->u16Height = pstOmxsource->u16Height;
    pstDmaOutDest->u8Flag = (1 << pstOmxsource->u16BufNum) - 1;
    for (i = 0; i < pstOmxsource->u16BufNum; i++)
    {
        pstDmaOutDest->u32Base_Y[i] = pstOmxsource->stMemPair[i].u32Base_Y;
        pstDmaOutDest->u32Base_C[i] = pstOmxsource->stMemPair[i].u32Base_C;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE MapColorFormatOmxToSCLDMA(OMX_COLOR_FORMATTYPE eOmxColorFormat, EN_IOCTL_SCLDMA_COLOR_TYPE *pSclDMAColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedColorTable); i++)
    {
        if (g_SupportedColorTable[i].eOmxColor == eOmxColorFormat)
        {
            *pSclDMAColorFormat = g_SupportedColorTable[i].eSCLDMAColor;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapColorFormatSCLDMAToOmx(EN_IOCTL_SCLDMA_COLOR_TYPE eSclDMAColorFormat, OMX_COLOR_FORMATTYPE *pOmxColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedColorTable); i++)
    {
        if (g_SupportedColorTable[i].eSCLDMAColor == eSclDMAColorFormat)
        {
            *pOmxColorFormat = g_SupportedColorTable[i].eOmxColor;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapMemTypeOmxToSCLDMA(OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemType, EN_IOCTL_SCLDMA_MEM_TYPE *peDmaOutMemType)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedMemOutTable); i++)
    {
        if (g_SupportedMemOutTable[i].eOmxDmaMemType == eOmxMemType)
        {
            *peDmaOutMemType = g_SupportedMemOutTable[i].eDrvDmaMemType;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapMemTypeSCLDMAToOmx(EN_IOCTL_SCLDMA_MEM_TYPE eDmaOutMemType, OMX_VIDEOSRC_SCLDMA_MEMTYPE *pOmxMemType)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedMemOutTable); i++)
    {
        if (g_SupportedMemOutTable[i].eDrvDmaMemType == eDmaOutMemType)
        {
            *pOmxMemType = g_SupportedMemOutTable[i].eOmxDmaMemType;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapBuffMdOmxToSCLDMA(OMX_U16 eOmxBufMd, EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE *peDmaOutBuffMd)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedBuffMdTable); i++)
    {
        if (g_SupportedBuffMdTable[i].eOmxMd == eOmxBufMd)
        {
            *peDmaOutBuffMd = g_SupportedBuffMdTable[i].eDrvMd;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapColorFormatOmxToHvsp(OMX_COLOR_FORMATTYPE eOmxColorFormat, EN_IOCTL_HVSP_COLOR_TYPE *pHvspColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_stHvspSupportedColorTable); i++)
    {
        if (g_stHvspSupportedColorTable[i].eOmxColorFormat == eOmxColorFormat)
        {
            *pHvspColorFormat = g_stHvspSupportedColorTable[i].eHvspColorFmt;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapColorFormatHvspToOmx(EN_IOCTL_HVSP_COLOR_TYPE eHvspColorFormat, OMX_COLOR_FORMATTYPE *pOmxColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_stHvspSupportedColorTable); i++)
    {
        if (g_stHvspSupportedColorTable[i].eHvspColorFmt == eHvspColorFormat)
        {
            *pOmxColorFormat = g_stHvspSupportedColorTable[i].eOmxColorFormat;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapVideoSourceOmxToHvsp(OMX_VIDEO_SOURCETYPE eOmxVideosource, EN_IOCTL_HVSP_SRC_TYPE *pHvspVideoSrc)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_stHvspSupportedSourceTable); i++)
    {
        if (g_stHvspSupportedSourceTable[i].eOmxType == eOmxVideosource)
        {
            *pHvspVideoSrc = g_stHvspSupportedSourceTable[i].eHvspType;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE MapVideoSourceHvspToOmx(EN_IOCTL_HVSP_SRC_TYPE eHvspVideoSrc, OMX_VIDEO_SOURCETYPE *pOmxVideosource)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_stHvspSupportedSourceTable); i++)
    {
        if (g_stHvspSupportedSourceTable[i].eHvspType == eHvspVideoSrc)
        {
            *pOmxVideosource = g_stHvspSupportedSourceTable[i].eOmxType;
            return OMX_ErrorNone;
        }
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE CheckSupportedColorFormat(OMX_COLOR_FORMATTYPE eColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedColorTable); i++)
    {
        if (g_SupportedColorTable[i].eOmxColor == eColorFormat)
            return OMX_ErrorNone;
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE CheckSupportedMemoryType(OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxDmaMemType)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedMemOutTable); i++)
    {
        if (g_SupportedMemOutTable[i].eOmxDmaMemType == eOmxDmaMemType)
            return OMX_ErrorNone;
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE CheckSupportedHvspColorFormat(OMX_COLOR_FORMATTYPE eColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_stHvspSupportedColorTable); i++)
    {
        if (g_stHvspSupportedColorTable[i].eOmxColorFormat == eColorFormat)
            return OMX_ErrorNone;
    }

    return OMX_ErrorUnsupportedSetting;
}

OMX_ERRORTYPE CheckSupportedVideoSource(OMX_VIDEO_SOURCETYPE eVideosource)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_stHvspSupportedSourceTable); i++)
    {
        if (g_stHvspSupportedSourceTable[i].eOmxType == eVideosource)
            return OMX_ErrorNone;
    }

    return OMX_ErrorUnsupportedSetting;
}

int CheckDmaOutMemoryLayout(const ST_IOCTL_SCLDMA_BUFFER_CONFIG *pstDmaOutCfg)
{
    unsigned long u32Base_Y, u32Limit_Y;
    int err = 0;
    int i;

    for (i = 0; i < pstDmaOutCfg->u16BufNum; i++)
    {
        u32Base_Y = pstDmaOutCfg->u32Base_Y[i];
        if (pstDmaOutCfg->enColorType == E_IOCTL_SCLDMA_COLOR_YUV422)
        {
            if (pstDmaOutCfg->u32Base_C[i] != u32Base_Y + 0x10)
                err = -1;
        }
        else if (pstDmaOutCfg->enColorType == E_IOCTL_SCLDMA_COLOR_YUV420)
        {
            u32Limit_Y = u32Base_Y + pstDmaOutCfg->u16Width * pstDmaOutCfg->u16Height;
            if (pstDmaOutCfg->u32Base_C[i] > u32Base_Y && pstDmaOutCfg->u32Base_C[i] < u32Limit_Y)
                err = -1;
        }
        if (err != 0)
        {
            DEBUG(DEB_LEV_ERR, "In %s, invalid memory layout[%d]: Y 0x%lx C 0x%lx \r\n", __func__, i, u32Base_Y, pstDmaOutCfg->u32Base_C[i]);
            return err;
        }
    }

    return err;
}

OMX_U32 CalculateBufferSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_COLOR_FORMATTYPE eOmxColorFormat)
{
    OMX_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_SupportedColorTable); i++)
    {
        if (g_SupportedColorTable[i].eOmxColor == eOmxColorFormat)
            return (nWidth * nHeight * g_SupportedColorTable[i].bpp + 7) / 8;
    }

    return 0;
}

OMX_ERRORTYPE CheckSupportedFramesize(OMX_U32 nFrameSize)
{
    if (nFrameSize < FRAME_SIZE_MIN || nFrameSize > FRAME_SIZE_MAX)
        return OMX_ErrorUnsupportedSetting;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE CheckSupportedInputCropWindow(const OMX_CONFIG_RECTTYPE *pstCropRect, const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstCaptureRect)
{
    OMX_ERRORTYPE err;

    if (pstCropRect->nLeft + pstCropRect->nWidth > pstCaptureRect->u16CapWidth)
    {
        DEBUG(DEB_LEV_ERR, "%s (line %d) input crop width overflow \r\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pstCropRect->nTop + pstCropRect->nHeight > pstCaptureRect->u16CapHeight)
    {
        DEBUG(DEB_LEV_ERR, "%s (line %d) input crop height overflow \r\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }

    err = CheckSupportedFramesize(pstCropRect->nWidth * pstCropRect->nHeight);
    if (err != OMX_ErrorNone)
    {
        DEBUG(DEB_LEV_ERR, "%s (line %d): Supported Frame Size Check failed!\n", __func__, __LINE__);
    }

    return err;
}
