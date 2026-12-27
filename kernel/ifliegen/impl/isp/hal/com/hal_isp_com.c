#include "isp_macros.h"

bool HAL_ISP_IsModuleAfterRot(ISP_PipeModule_e module)
{
    switch (module)
    {
        case E_ISP_PIPE_MODULE_DNR:
        case E_ISP_PIPE_MODULE_WDR:
        case E_ISP_PIPE_MODULE_CI:
        case E_ISP_PIPE_MODULE_YUV:
        case E_ISP_PIPE_MODULE_TNR:
        case E_ISP_PIPE_MODULE_DMA420:
        case E_ISP_PIPE_MODULE_MLOAD:
        case E_ISP_PIPE_MODULE_STATS:
            return true;
        default:
            return false;
    }
}

bool HAL_ISP_IsRealTimeMode(ISP_InputMode_e mode)
{
    return mode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || mode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
}

u32 HAL_ISP_HdrCalBufSize(ISP_DataPrecision_e precision, u32 width, u32 height, bool fbcdMode)
{
    if (fbcdMode && (precision == E_ISP_DATA_PRECISION_10BPP || precision == E_ISP_DATA_PRECISION_12BPP))
    {
        precision = E_ISP_DATA_PRECISION_8BPP;
    }
    switch (precision)
    {
        case E_ISP_DATA_PRECISION_8BPP:
            return ((width + 15) & ~15) * height;
        case E_ISP_DATA_PRECISION_10BPP:
            return ((width + 63) >> 6) * 80 * height;
        case E_ISP_DATA_PRECISION_12BPP:
            return ((width + 31) >> 5) * 48 * height;
        case E_ISP_DATA_PRECISION_16BPP:
            return ((width + 7) >> 3) * 16 * height;
        default:
            return 0;
    }
}

u32 HAL_ISP_UdmaCalWidthPixel(ISP_PipeModule_e module, u32 width, ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode)
{
    if (compressMode == E_ISP_COMPRESS_MODE_NONE)
    {
        if (module != E_ISP_PIPE_MODULE_WDMA)
        {
            return width;
        }
        width = (width + 3) >> 2;
        return width;
    }
    if (compressMode == E_ISP_COMPRESS_MODE_TO_8BIT)
    {
        width = (width + 7) >> 3;
        return width;
    }
    ISP_ERR(124, "not support other compress mode:%d\n", compressMode);
    return 0;
}

u32 HAL_ISP_UdmaCalPitch(ISP_PipeModule_e module, u32 width, ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode)
{
    if (compressMode == E_ISP_COMPRESS_MODE_TO_8BIT)
    {
        if (precision != E_ISP_DATA_PRECISION_10BPP && precision != E_ISP_DATA_PRECISION_12BPP)
        {
            ISP_ERR(166, "not support other data precision:%d in fbcd mode\n", precision);
            return 0;
        }
        precision = E_ISP_DATA_PRECISION_8BPP;
    }
    else if (compressMode != E_ISP_COMPRESS_MODE_NONE)
    {
        ISP_ERR(172, "not support other compress mode:%d\n", compressMode);
        return 0;
    }
    switch (precision)
    {
        case E_ISP_DATA_PRECISION_8BPP:
            return (width + 15) >> 4;
        case E_ISP_DATA_PRECISION_10BPP:
            return ((width + 63) >> 6) * 5;
        case E_ISP_DATA_PRECISION_12BPP:
            return ((width + 31) >> 5) * 3;
        case E_ISP_DATA_PRECISION_16BPP:
            return (width + 7) >> 3;
        default:
            ISP_ERR(153, "not support this data precision:%d\n", precision);
            return 0;
    }
}

ISP_DmaPackMode_e HAL_ISP_UdmaCalBitMode(ISP_PipeModule_e module, ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode)
{
    if (module >= E_ISP_PIPE_MODULE_FPN)
    {
        return E_ISP_DMA_PACK_MODE_INVALID;
    }
    if (compressMode != E_ISP_COMPRESS_MODE_NONE)
    {
        if (compressMode != E_ISP_COMPRESS_MODE_TO_8BIT)
        {
            ISP_ERR(250, "not support other compress mode:%d\n", compressMode);
            return E_ISP_DMA_PACK_MODE_INVALID;
        }
        if (precision == E_ISP_DATA_PRECISION_10BPP || precision == E_ISP_DATA_PRECISION_12BPP)
        {
            return E_ISP_DMA_PACK_MODE_64;
        }
        ISP_ERR(243, "not support other data precision:%d in fbcd mode\n", precision);
        return E_ISP_DMA_PACK_MODE_INVALID;
    }
    switch (precision)
    {
        case E_ISP_DATA_PRECISION_8BPP:
            if (module == E_ISP_PIPE_MODULE_WDMA)
            {
                return E_ISP_DMA_PACK_MODE_32;
            }
            return E_ISP_DMA_PACK_MODE_8;
        case E_ISP_DATA_PRECISION_10BPP:
            if (module == E_ISP_PIPE_MODULE_WDMA)
            {
                return E_ISP_DMA_PACK_MODE_40;
            }
            return E_ISP_DMA_PACK_MODE_10;
        case E_ISP_DATA_PRECISION_12BPP:
            if (module == E_ISP_PIPE_MODULE_WDMA)
            {
                return E_ISP_DMA_PACK_MODE_48;
            }
            return E_ISP_DMA_PACK_MODE_12;
        default:
            ISP_ERR(230, "not support this data precision:%d\n", precision);
            return E_ISP_DMA_PACK_MODE_INVALID;
        case E_ISP_DATA_PRECISION_16BPP:
            if (module == E_ISP_PIPE_MODULE_WDMA)
            {
                return E_ISP_DMA_PACK_MODE_64;
            }
            return E_ISP_DMA_PACK_MODE_16;
    }
}

u32 HAL_ISP_UdmaConvertTriggerMode(ISP_DmaTriggerMode_e mode)
{
    u32 triggerMode;

    if (mode - E_ISP_DMA_TRIGGER_MODE_SW < 3)
    {
        triggerMode = mode - E_ISP_DMA_TRIGGER_MODE_AUTO;
        return triggerMode;
    }
    return 0;
}

u32 HAL_ISP_UdmaConvertCrcMode(ISP_CrcMode_e mode)
{
    if (mode - E_ISP_CRC_MODE_INSIDE > 2)
    {
        mode = E_ISP_CRC_MODE_OFF;
    }
    return mode;
}

u32 HAL_ISP_UdmaConvertPackMode(ISP_DmaPackMode_e mode)
{
    u32 packMode;

    if (mode - E_ISP_DMA_PACK_MODE_10 < 9)
    {
        packMode = mode - E_ISP_DMA_PACK_MODE_8;
        return packMode;
    }
    return 0;
}

ISP_YuvMode_e HAL_ISP_GetYuvMode(ISP_PixelFormat_e format)
{
    ISP_YuvMode_e mode;

    switch (format)
    {
        case E_ISP_PIXEL_FRAME_YUV422_YUYV:
        case E_ISP_PIXEL_FRAME_YUV422_UYVY:
        case E_ISP_PIXEL_FRAME_YUV422_YVYU:
        case E_ISP_PIXEL_FRAME_YUV422_VYUY:
            mode = E_ISP_YUV_MODE_422_PACK;
            break;
        case E_ISP_PIXEL_FRAME_ARGB8888:
            mode = E_ISP_YUV_MODE_ARGB;
            break;
        case E_ISP_PIXEL_FRAME_ABGR8888:
            mode = E_ISP_YUV_MODE_ABGR;
            break;
        case E_ISP_PIXEL_FRAME_BGRA8888:
            mode = E_ISP_YUV_MODE_BGRA;
            break;
        case E_ISP_PIXEL_FRAME_ARGB4444:
            mode = E_ISP_YUV_MODE_444_PACK;
            break;
        case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            mode = E_ISP_YUV_MODE_422_SEMI_PLANER;
            break;
        case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_ISP_PIXEL_FRAME_GRAY8:
            mode = E_ISP_YUV_MODE_420_SEMI_PLANER;
            break;
        case E_ISP_PIXEL_FRAME_YUV422_PLANAR:
            mode = E_ISP_YUV_MODE_422_PLANER;
            break;
        case E_ISP_PIXEL_FRAME_YUV420_PLANAR:
            mode = E_ISP_YUV_MODE_420_PLANER;
            break;
        case E_ISP_PIXEL_FRAME_RGB565:
        case E_ISP_PIXEL_FRAME_ARGB1555:
        case E_ISP_PIXEL_FRAME_I2:
        case E_ISP_PIXEL_FRAME_I4:
        case E_ISP_PIXEL_FRAME_I8:
        case E_ISP_PIXEL_FRAME_YUV_TILE_420:
        case E_ISP_PIXEL_FRAME_FBC_420:
        case E_ISP_PIXEL_FRAME_RGB_BAYER_BASE:
        case E_ISP_PIXEL_FRAME_RGB_BAYER_NUM:
        case E_ISP_PIXEL_FRAME_RGB888:
        case E_ISP_PIXEL_FRAME_BGR888:
        default:
            mode = E_ISP_YUV_MODE_NONE;
            break;
    }
    return mode;
}

int HAL_ISP_Dma420CalPitch(ISP_Dma420Attr_t *pAttr, u32 *pPitch)
{
    u32 pitch;
    u32 width = pAttr->width;

    pPitch[0] = 0;
    pPitch[1] = 0;
    pPitch[2] = 0;
    if (pAttr->compressMode == E_ISP_COMPRESS_MODE_TO_6BIT && !pAttr->swapYC && !pAttr->swapUV)
    {
        if (pAttr->yuvMode == E_ISP_YUV_MODE_420_SEMI_PLANER)
        {
            pitch = ((width + 63) >> 6) * 3;
        }
        else if (pAttr->yuvMode == E_ISP_YUV_MODE_422_PACK)
        {
            pitch = ((width + 31) >> 5) * 3;
        }
        else
        {
            return 0;
        }
        pPitch[0] = pitch;
        pPitch[1] = pitch;
        pPitch[2] = pitch;
        return 0;
    }
    switch (pAttr->yuvMode)
    {
        case E_ISP_YUV_MODE_420_SEMI_PLANER:
        case E_ISP_YUV_MODE_422_SEMI_PLANER:
            pPitch[0] = (width + 15) >> 4;
            pPitch[1] = (width + 15) >> 4;
            break;
        case E_ISP_YUV_MODE_420_PLANER:
            pPitch[0] = ((width + 31) >> 5) * 2;
            pPitch[1] = (width + 31) >> 5;
            pPitch[2] = (width + 31) >> 5;
            break;
        case E_ISP_YUV_MODE_422_PACK:
            pPitch[0] = (width + 7) >> 3;
            break;
        case E_ISP_YUV_MODE_422_PLANER:
            pPitch[0] = (width + 15) >> 4;
            pPitch[1] = (width + 31) >> 5;
            pPitch[2] = (width + 31) >> 5;
            break;
        case E_ISP_YUV_MODE_444_PACK:
        case E_ISP_YUV_MODE_ARGB:
        case E_ISP_YUV_MODE_ABGR:
        case E_ISP_YUV_MODE_BGRA:
            pPitch[0] = (width + 3) >> 2;
            break;
        default:
            break;
    }
    return 0;
}

int HAL_ISP_Dma420CalChnHeight(ISP_Dma420Attr_t *pAttr, u32 *pHeight)
{
    u32 height = pAttr->height;

    pHeight[0] = 0;
    pHeight[1] = 0;
    pHeight[2] = 0;
    switch (pAttr->yuvMode)
    {
        case E_ISP_YUV_MODE_420_SEMI_PLANER:
            pHeight[0] = height;
            pHeight[1] = (height + 1) >> 1;
            break;
        case E_ISP_YUV_MODE_420_PLANER:
            pHeight[0] = height;
            pHeight[1] = (height + 1) >> 1;
            pHeight[2] = (height + 1) >> 1;
            break;
        case E_ISP_YUV_MODE_422_SEMI_PLANER:
            pHeight[0] = height;
            pHeight[1] = height;
            break;
        case E_ISP_YUV_MODE_422_PLANER:
            pHeight[0] = height;
            pHeight[1] = height;
            pHeight[2] = height;
            break;
        case E_ISP_YUV_MODE_422_PACK:
        case E_ISP_YUV_MODE_444_PACK:
        case E_ISP_YUV_MODE_ARGB:
        case E_ISP_YUV_MODE_ABGR:
        case E_ISP_YUV_MODE_BGRA:
            pHeight[0] = height;
            break;
        default:
            break;
    }
    return 0;
}

int HAL_ISP_Dma420CheckAlign(ISP_Dma420Attr_t *pAttr)
{
    int ret = 0;
    u32 align;
    bool supportCompress;

    switch (pAttr->format)
    {
        case E_ISP_PIXEL_FRAME_YUV422_YUYV:
            align = 8;
            supportCompress = true;
            break;
        case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_ISP_PIXEL_FRAME_GRAY8:
            align = 16;
            supportCompress = true;
            break;
        case E_ISP_PIXEL_FRAME_YUV422_UYVY:
        case E_ISP_PIXEL_FRAME_YUV422_YVYU:
        case E_ISP_PIXEL_FRAME_YUV422_VYUY:
        case E_ISP_PIXEL_FRAME_ARGB8888:
        case E_ISP_PIXEL_FRAME_ABGR8888:
        case E_ISP_PIXEL_FRAME_BGRA8888:
            align = 8;
            supportCompress = false;
            break;
        case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_ISP_PIXEL_FRAME_YUV422_PLANAR:
        case E_ISP_PIXEL_FRAME_YUV420_PLANAR:
            align = 16;
            supportCompress = false;
            break;
        default:
            ISP_ERR(546, "don't support the output pixel format:%d\n", pAttr->format);
            return -1;
    }
    if (!supportCompress && pAttr->compressMode == E_ISP_COMPRESS_MODE_TO_6BIT)
    {
        ISP_ERR(552, "the format:%d don't support compress mode ce\n", pAttr->format);
        ret = -1;
    }
    if (pAttr->crop && pAttr->width & 1)
    {
        ISP_ERR(558, "width:%d should be align to %d\n", pAttr->width, align);
        ret = -1;
    }
    if (pAttr->stride[0] % align != 0 || pAttr->stride[1] % align != 0)
    {
        ISP_ERR(564, "stride:%d,%d should be align to %d\n", pAttr->stride[0], pAttr->stride[1], align);
        ret = -1;
    }
    return ret;
}

ISP_CmdqIf_t *HAL_ISP_CmdqChangeInterface(HAL_ISP_HANDLE hnd, ISP_CmdqIf_t *pNewIf)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_CmdqIf_t *pOld;

    pOld = handle->pHalRegCmdq;
    handle->pHalRegCmdq = pNewIf;
    return pOld;
}

int HAL_ISP_StaGetHdrCurrentIdx(const ISP_SwapBufIndex_t *pSwapBufIndex, const ISP_HdrData_t *pHdrData)
{
    return pSwapBufIndex->swap2Idx;
}

bool __attribute__((weak)) HAL_ISP_TnrIsEnable(HAL_ISP_HANDLE hnd, u32 level)
{
    return level != 0;
}
