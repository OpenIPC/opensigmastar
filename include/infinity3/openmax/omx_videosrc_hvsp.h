#ifndef _OMX_VIDEOSRC_HVSP_H_
#define _OMX_VIDEOSRC_HVSP_H_

#include "omx_videosrc_component.h"
#include "omx_mst_private.h"
#include "mdrv_scldma_io_i3_st.h"
#include "mdrv_hvsp_io_i3_st.h"
#include "OMX_Video.h"
#include "OMX_Types.h"
#include "OMX_IVCommon.h"
#include "OMX_Core.h"

struct OMX2SCLDMA_MEMTYPE
{
    OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxDmaMemType;
    EN_IOCTL_SCLDMA_MEM_TYPE eDrvDmaMemType;
};

typedef struct OMX2SCLDMA_MEMTYPE OMX2SCLDMA_MEMTYPE;

struct OMX2SCLDMA_BUFFMD
{
    OMX_U16 eOmxMd;
    EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE eDrvMd;
};

typedef struct OMX2SCLDMA_BUFFMD OMX2SCLDMA_BUFFMD;

struct OMX2HVSP_SOURCETYPE
{
    OMX_VIDEO_SOURCETYPE eOmxType;
    EN_IOCTL_HVSP_SRC_TYPE eHvspType;
};

typedef struct OMX2HVSP_SOURCETYPE OMX2HVSP_SOURCETYPE;

struct OMX2SCLDMA_COLORTYPE
{
    OMX_COLOR_FORMATTYPE eOmxColor;
    EN_IOCTL_SCLDMA_COLOR_TYPE eSCLDMAColor;
    unsigned char bpp;
};

typedef struct OMX2SCLDMA_COLORTYPE OMX2SCLDMA_COLORTYPE;

struct OMX2HVSP_COLORTYPE
{
    OMX_COLOR_FORMATTYPE eOmxColorFormat;
    EN_IOCTL_HVSP_COLOR_TYPE eHvspColorFmt;
    unsigned char bpp;
};

typedef struct OMX2HVSP_COLORTYPE OMX2HVSP_COLORTYPE;

struct OMXSCLDMA_FRAMESIZE
{
    OMX_U32 nWidth;
    OMX_U32 nHeight;
};

typedef struct OMXSCLDMA_FRAMESIZE OMXSCLDMA_FRAMESIZE;

OMX_ERRORTYPE omx_set_privacy_mask(int fd, const OMX_CONFIG_PRIVACYMASK *pstPrivacyMask);
OMX_ERRORTYPE omx_set_mask_scaler(int fd, OMX_BOOL bEnabled);
OMX_ERRORTYPE omx_req_hvsp_mem(int fd, unsigned short u16Pitch, unsigned short u16VSize);
OMX_ERRORTYPE omx_set_input_tgen(int fd, OMX_BOOL bOnOff);
OMX_ERRORTYPE omx_set_hvsp_input(int fd, const OMX_VIDEOSRC_HVSP_INPUT_TYPE *pOmxHvspInput);
OMX_ERRORTYPE omx_set_hvsp_output(int fd, const OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pOmxHvspOutput);
OMX_ERRORTYPE omx_init_hvsp_scale(int fd, const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pOmxHvspScale);
OMX_ERRORTYPE omx_set_hvsp_scale(int fd, const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pOmxHvspScale);
OMX_ERRORTYPE omx_set_scldma_output(int fd, const OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pOmxDmaOut);
OMX_ERRORTYPE omx_set_scldma_trig(int fd, OMX_BOOL bEnabled, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat);
OMX_U64 omx_get_scldma_active_buffer_timestamp(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 *pu8FrameCount);
OMX_U32 omx_get_scldma_output_buffer_index(const OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstSourceCfg, const MST_KMA *pKmaInfo);
OMX_U8 omx_get_scldma_active_buffer_index_with_timestamp(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 *pu8FrameCount, void *pFrmDoneTimestamp);
OMX_U8 omx_exchange_scldma_active_buffer_index(int fd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eOmxMemFormat, OMX_U8 u8BufIndex);
OMX_ERRORTYPE CheckSupportedColorFormat(OMX_COLOR_FORMATTYPE eColorFormat);
OMX_ERRORTYPE CheckSupportedFramesize(OMX_U32 nFrameSize);
OMX_ERRORTYPE CheckSupportedInputCropWindow(const OMX_CONFIG_RECTTYPE *pstCropRect, const OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstCaptureRect);
OMX_U32 CalculateBufferSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_COLOR_FORMATTYPE eOmxColorFormat);

#endif
