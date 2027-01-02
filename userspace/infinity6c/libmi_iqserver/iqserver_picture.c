#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>

#include "iqserver_type.h"
#include "iqserver_common.h"
#include "iqserver_mi_api.h"
#include "iqserver_picture.h"
#ifdef CHIP_IFORD
#include "mi_iqserver_datatype.h"
#endif

#define IQSERVER_ALIGN_UP(val, alignment) ((((val) + (alignment)-1) / (alignment)) * (alignment))
#define IQSERVER_JPEG_DEV 8
#ifndef IQSERVER_VENC_CHN_NUM
#define IQSERVER_VENC_CHN_NUM 32
#endif
#define IQSERVER_JPEG_CHN (IQSERVER_VENC_CHN_NUM - 1)
#define IQSERVER_SCL_CHN_NUM 32
#ifdef CHIP_IFORD
#define IQSERVER_VENC_DEV_NUM 1
#define IQSERVER_SCL_DEV_NUM 2
#define IQSERVER_SCL_PORT_NUM 3
#define IQSERVER_LDC_CHN_NUM 16
#define IQSERVER_VIF_DEV_NUM 8
#else
#define IQSERVER_VENC_DEV_NUM 9
#define IQSERVER_SCL_DEV_NUM 3
#define IQSERVER_SCL_PORT_NUM 4
#define IQSERVER_LDC_CHN_NUM 1
#define IQSERVER_VIF_DEV_NUM 9
#endif
#define IQSERVER_VIF_INFO_NUM 4

/* Iford answers with its own codes where the others have plain numbers. */
#ifdef CHIP_IFORD
#define IQSERVER_RAW_ERR_ADDR(old) MI_ERR_IQSERVER_NULL_PTR
#define IQSERVER_RAW_ERR_SIZE MI_ERR_IQSERVER_NOBUF
#define IQSERVER_RAW_ERR_MEM MI_ERR_IQSERVER_NOMEM
#define IQSERVER_STREAM_HDR_MASK u8ExposureMask
#else
#define IQSERVER_RAW_ERR_ADDR(old) old
#define IQSERVER_RAW_ERR_SIZE 1
#define IQSERVER_RAW_ERR_MEM 3
#define IQSERVER_STREAM_HDR_MASK MI_IQSERVER_GetHdrExposureMask()
#endif

static int g_IspPort1Enable = -1;

static void Convert12BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize,
                                  unsigned long *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[0] << 4) + (pInbuf[1] << 12);
    pOutbuf[1] = (pInbuf[1] & 0xF0) + (pInbuf[2] << 8);
    pOutbuf[2] = (pInbuf[3] << 4) + (pInbuf[4] << 12);
    pOutbuf[3] = (pInbuf[4] & 0xF0) + (pInbuf[5] << 8);
    *pu32InSize = 6;
    *pu32OutSize = 4;
}

static void Convert10BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize,
                                  unsigned long *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[0] << 6) + (pInbuf[1] << 14);
    pOutbuf[1] = ((pInbuf[1] & 0xFC) << 4) + (pInbuf[2] << 12);
    pOutbuf[2] = ((pInbuf[2] & 0xF0) << 2) + (pInbuf[3] << 10);
    pOutbuf[3] = (pInbuf[3] & 0xC0) + (pInbuf[4] << 8);
    *pu32InSize = 5;
    *pu32OutSize = 4;
}

static void Convert8BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize,
                                 unsigned long *pu32OutSize)
{
    pOutbuf[0] = pInbuf[0] << 8;
    pOutbuf[1] = pInbuf[1] << 8;
    pOutbuf[2] = pInbuf[2] << 8;
    pOutbuf[3] = pInbuf[3] << 8;
    *pu32InSize = 4;
    *pu32OutSize = 4;
}

void ConvertOneLineTo16Bits(unsigned char *pbufin, unsigned short *pbufout, unsigned long ulinbufsize,
                            unsigned long uloutbufsize, unsigned short usbitwidth)
{
    unsigned long u32InSize, u32OutSize;
    unsigned long InCnt = 0;
    unsigned long OutCnt = 0;

    memset(pbufout, 0, uloutbufsize);

    while ((InCnt < ulinbufsize) && (OutCnt < uloutbufsize))
    {
        if (usbitwidth == 12)
        {
            Convert12BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 10)
        {
            Convert10BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 8)
        {
            Convert8BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else
        {
            IQSERVER_ERR("unsupport bit width:%d\n", usbitwidth);
            return;
        }

        pbufin += u32InSize;
        pbufout += u32OutSize;
        InCnt += u32InSize;
        OutCnt += u32OutSize;
    }
}

void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned short u16Width, unsigned short u16Height,
                             MI_SYS_DataPrecision_e eBitDepth, MI_BOOL bReverse)
{
    unsigned char *pbufin = (unsigned char *)pBufin;
    unsigned short *pbufout = (unsigned short *)pBufout;
    unsigned long buf_size_in, buf_size_out;
    unsigned long linecnt;
    unsigned short bitwidth;

    if (eBitDepth == E_MI_SYS_DATA_PRECISION_8BPP)
    {
        buf_size_in = ((u16Width + 15) / 16) * 16;
        bitwidth = 8;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_10BPP)
    {
        buf_size_in = ((u16Width + 63) / 64) * 80;
        bitwidth = 10;
    }
    else if (eBitDepth == E_MI_SYS_DATA_PRECISION_12BPP)
    {
        buf_size_in = ((u16Width + 31) / 32) * 48;
        bitwidth = 12;
    }
    else
    {
        IQSERVER_ERR("Error! Don't need to convert image!!!eBitDepth = %d\n", eBitDepth);
        return;
    }

    buf_size_out = ((u16Width + 7) >> 3) << 3;
    if (bReverse)
    {
        pbufin += buf_size_in * (u16Height - 1);
        pbufout += buf_size_out * (u16Height - 1);
    }

    for (linecnt = 0; linecnt < u16Height; linecnt++)
    {
        ConvertOneLineTo16Bits(pbufin, pbufout, buf_size_in, buf_size_out, bitwidth);
        pbufin += bReverse ? -buf_size_in : buf_size_in;
        pbufout += bReverse ? -buf_size_out : buf_size_out;
    }
}

static MI_S32 MI_IQSERVER_GetVencJpegDevIsRealtimeModeBind(void)
{
    MI_U8 i = 0;
    MI_S32 ret = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType;

#ifdef CHIP_IFORD
    for (i = 0; i < IQSERVER_VENC_CHN_NUM; i++)
#else
    for (i = 0; i < IQSERVER_JPEG_CHN; i++)
#endif
    {
        memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
        bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        stDestChnPort.eModId = E_MI_MODULE_ID_VENC;
        stDestChnPort.u32DevId = IQSERVER_JPEG_DEV;
        stDestChnPort.u32ChnId = i;
        stDestChnPort.u32PortId = 0;
        ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
        if (ret == MI_SUCCESS && bindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            return 1;
        }
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetSclPortBindType(MI_U32 nSclDev, MI_U32 nSclChn, MI_U32 nSclPort,
                                      MI_IQSERVER_ModInfo_t *pVencModInfo)
{
    MI_S32 ret = 0;
    MI_U32 nDev = 0;
    MI_U32 nChn = 0;
    MI_U8 u8FindScl = 0;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    for (nDev = 0; nDev < IQSERVER_VENC_DEV_NUM; nDev++)
    {
        if (nDev != 0 && nDev != IQSERVER_JPEG_DEV)
        {
            continue;
        }

        for (nChn = 0; nChn < IQSERVER_VENC_CHN_NUM; nChn++)
        {
            bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_VENC;
            stDestChnPort.u32DevId = nDev;
            stDestChnPort.u32ChnId = nChn;
            stDestChnPort.u32PortId = 0;
            ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
            if (ret == MI_SUCCESS && stSrcChnPort.eModId == E_MI_MODULE_ID_SCL && stSrcChnPort.u32DevId == nSclDev
                && stSrcChnPort.u32ChnId == nSclChn && stSrcChnPort.u32PortId == nSclPort)
            {
                if (bindType == E_MI_SYS_BIND_TYPE_REALTIME && pVencModInfo != NULL)
                {
                    pVencModInfo->u32Dev = nDev;
                    pVencModInfo->u32Chn = nChn;
                    pVencModInfo->u32Port = 0;
                }
                u8FindScl = 1;
                break;
            }
        }

        if (u8FindScl)
        {
            break;
        }
    }

    return bindType;
}

static MI_S32 MI_IQSERVER_GetSclPort(MI_U32 nSclDev, MI_U32 nSclChn, MI_U32 *nSclPort,
                                     MI_IQSERVER_ModInfo_t *pVencModInfo)
{
    MI_U32 i = 0;
    MI_S32 ret = 0;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_S32 bindType = 0;

    for (i = 0; i < IQSERVER_SCL_PORT_NUM; i++)
    {
        memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
        ret = MI_SCL_GetOutputPortParam(nSclDev, nSclChn, i, &stSclOutputParam);
        if (ret == MI_SUCCESS && stSclOutputParam.stSCLOutputSize.u16Width
            && stSclOutputParam.stSCLOutputSize.u16Height)
        {
            bindType = MI_IQSERVER_GetSclPortBindType(nSclDev, nSclChn, i, pVencModInfo);
            if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                *nSclPort = i;
                return E_MI_IQSERVER_EXIST_JPEG;
            }
            else if (bindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                continue;
            }
        }

        *nSclPort = i;
        IQSERVER_INFO("jpeg scl port is %d\n", i);
        return E_MI_IQSERVER_IDLE_SCL_PORT;
    }

    return -1;
}

void MI_IQSERVER_EnableScl(MI_U32 sclDevId, MI_U32 sclChn, MI_U32 sclPort, MI_IQSERVER_PictureType_e type)
{
    MI_U32 u32SendorPad = 0;
    MI_U32 u32VifDevId = 0;
    MI_U32 u32Width = 0;
    MI_U32 u32Height = 0;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_VIF_OutputPortAttr_t stVifOutputPortAttr;

    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    memset(&stVifOutputPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    MI_SCL_GetOutputPortParam(sclDevId, sclChn, sclPort, &stSclOutputParam);
    if (stSclOutputParam.stSCLOutputSize.u16Width == 0 || stSclOutputParam.stSCLOutputSize.u16Height == 0)
    {
        IQSERVER_INFO("Scl Port %d is not enable!\n", sclPort);
        stSclOutputParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        stSclOutputParam.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        stSclOutputParam.bMirror = FALSE;
        stSclOutputParam.bFlip = FALSE;

        u32SendorPad = MI_IQSERVER_GetSensorPad();
        if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(u32SendorPad, &u32VifDevId, NULL))
        {
            IQSERVER_ERR("can't get vif device by %d sensorpad.\n", u32SendorPad);
            return;
        }

        if (MI_SUCCESS == MI_VIF_GetOutputPortAttr(u32VifDevId, 0, &stVifOutputPortAttr))
        {
            u32Width = stVifOutputPortAttr.stDestSize.u16Width;
            u32Height = stVifOutputPortAttr.stDestSize.u16Height;
        }
        else
        {
            u32Width = 1920;
            u32Height = 1080;
        }

        if (type == E_MI_IQSERVER_PICTURE_JPEG)
        {
            stSclOutputParam.stSCLOutputSize.u16Width = IQSERVER_ALIGN_UP(u32Width, 16);
            stSclOutputParam.stSCLOutputSize.u16Height = IQSERVER_ALIGN_UP(u32Height, 2);
        }
        else
        {
            stSclOutputParam.stSCLOutputSize.u16Width = u32Width;
            stSclOutputParam.stSCLOutputSize.u16Height = u32Height;
        }

        stSclOutputParam.stSCLOutCropRect.u16X = 0;
        stSclOutputParam.stSCLOutCropRect.u16Y = 0;
        stSclOutputParam.stSCLOutCropRect.u16Width = 0;
        stSclOutputParam.stSCLOutCropRect.u16Height = 0;

        MI_SCL_SetOutputPortParam(sclDevId, sclChn, sclPort, &stSclOutputParam);
    }

    MI_SCL_EnableOutputPort(sclDevId, sclChn, sclPort);
}

static MI_S32 MI_IQSERVER_JudgeISPBindLdc(MI_U32 nIspDev, MI_U32 nIspChn, MI_IQSERVER_ModInfo_t *pLdcModInfo)
{
    MI_S32 ret = 0;
    MI_U32 nDev = 0;
    MI_U32 nChn = 0;
    MI_U8 nFound = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    for (nDev = 0; nDev < 1; nDev++)
    {
        for (nChn = 0; nChn < IQSERVER_LDC_CHN_NUM; nChn++)
        {
            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_LDC;
            stDestChnPort.u32DevId = nDev;
            stDestChnPort.u32ChnId = nChn;
            stDestChnPort.u32PortId = 0;
            ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
            if (ret == MI_SUCCESS && stSrcChnPort.eModId == E_MI_MODULE_ID_ISP && stSrcChnPort.u32DevId == nIspDev
                && stSrcChnPort.u32ChnId == nIspChn)
            {
                pLdcModInfo->u32Dev = stDestChnPort.u32DevId;
                pLdcModInfo->u32Chn = stDestChnPort.u32ChnId;
                nFound = 1;
                IQSERVER_INFO("isp bind ldc device is %d, channel is %d\n", pLdcModInfo->u32Dev, pLdcModInfo->u32Chn);
                break;
            }
        }
        if (nFound)
        {
            break;
        }
    }

    return nFound;
}

static MI_S32 MI_IQSERVER_GetSclModInfoByIsp(MI_U32 nIspDev, MI_U32 nIspChn, MI_IQSERVER_ModInfo_t *pSclModInfo,
                                             MI_IQSERVER_ModInfo_t *pVencModInfo)
{
    MI_S32 ret = -1;
    MI_U32 nDev = 0;
    MI_U32 nChn = 0;
    MI_U8 nFound = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_U32 nSrcDev = nIspDev;
    MI_U32 nSrcChn = nIspChn;
    MI_IQSERVER_ModInfo_t stLdcModInfo;
    MI_ModuleId_e eSrcModId = E_MI_MODULE_ID_ISP;

    memset(&stLdcModInfo, 0, sizeof(MI_IQSERVER_ModInfo_t));
    if (MI_IQSERVER_JudgeISPBindLdc(nIspDev, nIspChn, &stLdcModInfo))
    {
        eSrcModId = E_MI_MODULE_ID_LDC;
        nSrcDev = stLdcModInfo.u32Dev;
        nSrcChn = stLdcModInfo.u32Chn;
    }

    for (nDev = 0; nDev < IQSERVER_SCL_DEV_NUM; nDev++)
    {
        for (nChn = 0; nChn < IQSERVER_SCL_CHN_NUM; nChn++)
        {
            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_SCL;
            stDestChnPort.u32DevId = nDev;
            stDestChnPort.u32ChnId = nChn;
            stDestChnPort.u32PortId = 0;
            ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
            if (ret != MI_SUCCESS)
            {
                continue;
            }

            if (stSrcChnPort.eModId == eSrcModId && stSrcChnPort.u32DevId == nSrcDev
                && stSrcChnPort.u32ChnId == nSrcChn)
            {
                pSclModInfo->u32Dev = stDestChnPort.u32DevId;
                pSclModInfo->u32Chn = stDestChnPort.u32ChnId;
                IQSERVER_INFO("bind scl device is %d, channel is %d\n", pSclModInfo->u32Dev, pSclModInfo->u32Chn);
                ret = MI_IQSERVER_GetSclPort(pSclModInfo->u32Dev, pSclModInfo->u32Chn, &pSclModInfo->u32Port,
                                             pVencModInfo);
                if (ret >= 0)
                {
                    nFound = 1;
                    break;
                }
            }
            else
            {
                ret = -1;
            }
        }

        if (nFound)
        {
            break;
        }
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetResolution(MI_U32 type, MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    MI_S32 ret = -1;

    switch (type)
    {
        case CAMERA_MODE_SCL_OUT:
        case CAMERA_MODE_ISP_RAW_STRM:
        case CAMERA_MODE_ISP_RAW:
        case CAMERA_MODE_ISP_OUT:
        case CAMERA_MODE_ENC_JPEG:
            MI_IQSERVER_GetCapturePictureInfo(pImageInfo);
            if ((pImageInfo->u32ImageType == E_MI_IQSERVER_BUFF_RAW
                 || pImageInfo->u32ImageType == E_MI_IQSERVER_BUFF_RAW_STREAM)
                && pImageInfo->u32HdrMode && pImageInfo->u32BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
            {
                pImageInfo->u32Height /= IQSERVER_HDR_COUNT(pImageInfo->u32HDRExposureMask);
            }
            IQSERVER_INFO("width:%d, height:%d, hdr:%d, count:%d\n", pImageInfo->u32Width, pImageInfo->u32Height,
                          pImageInfo->u32HdrMode, pImageInfo->u32Count);
            ret = 0;
            break;
        default:
            break;
    }

    return ret;
}

static MI_U32 MI_IQSERVER_TransferCompressType(MI_U32 u32SysCompress)
{
    MI_U32 u32CompressMode = E_MI_IQSERVER_COMPRESS_NONE;

    switch (u32SysCompress)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            u32CompressMode = E_MI_IQSERVER_COMPRESS_NONE;
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
            u32CompressMode = E_MI_IQSERVER_COMPRESS_FBC;
            break;
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            u32CompressMode = E_MI_IQSERVER_COMPRESS_VFC;
            break;
        default:
            IQSERVER_WARN("compress mode %d not support.\n", u32SysCompress);
            break;
    }

    return u32CompressMode;
}

static MI_S32 MI_IQSERVER_JudgeSysBuffer(MI_SYS_BufInfo_t *pBufInfo)
{
    if (NULL == pBufInfo->stFrameData.pVirAddr[0])
    {
        IQSERVER_ERR("unable to read buffer. Addr is NULL\n");
        return -1;
    }
    else if (0 == pBufInfo->stFrameData.u32BufSize)
    {
        IQSERVER_ERR("unable to read buffer. buffer size is 0\n");
        return -1;
    }

    return 0;
}

static MI_S32 MI_IQSERVER_GetSensorRawData_ByWDMA(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32ExposureType,
                                                  MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_PHY miuAddr = 0;
    MI_PHY physAddr = 0;
    MI_U32 u32timeout = 0;
    void *pVirAddr = NULL;
    MI_S32 ret = 0;
    MI_U32 u32BufferSize = 0;
    MI_U32 u32isp_out_image_count = 0;
    MI_U32 hdrMode = 0;
    CameraRawStoreNode_e eNode = eRawStoreNode_P0TAIL;
    CusISPOutImage_t tisp_out_image;
    CusHdrRawImage_t thdr_raw_image;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    CusImageResolution_t timage_resolution;
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_16BPP;
#ifdef CHIP_IFORD
    MI_U8 u8ExposureMask = 0;
    MI_PHY hdrMiuAddr = 0;
    MI_PHY hdrPhysAddr = 0;
    void *pHdrVirAddr = NULL;
#endif

    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return IQSERVER_RAW_ERR_ADDR(-1);
    }

#ifdef CHIP_IFORD
    hdrMode = MI_IQSERVER_GetHdrMode(&u8ExposureMask);
#else
    hdrMode = MI_IQSERVER_GetHdrMode();
#endif
    if (hdrMode)
    {
        if (u32ExposureType == 0)
        {
            eNode = eRawStoreNode_P1HEAD;
        }
        else
        {
            eNode = eRawStoreNode_P0TAIL;
        }
    }
    else
    {
        eNode = eRawStoreNode_P0TAIL;
    }

    IQSERVER_INFO("hdr:%d\n", hdrMode);
    if (hdrMode)
    {
        u32ExposureType ^= 1;
        MI_IQSERVER_SetExposureMode(u32ExposureType);
    }

    timage_resolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(u32IspDev, u32IspChn, &timage_resolution);
    timage_resolution.u32image_width = IQSERVER_ALIGN_UP(timage_resolution.u32image_width, 4);
    IQSERVER_INFO("Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width,
                  timage_resolution.u32image_height, timage_resolution.u32PixelDepth);

    u32BufferSize = IQSERVER_ALIGN_UP(timage_resolution.u32image_width, 8) * timage_resolution.u32image_height * 2;
    IQSERVER_INFO("BUFFER SIZE %d \n", u32BufferSize);
    if (u32BufferSize == 0)
    {
        IQSERVER_ERR("Error! Buffer size is 0.\n");
        return IQSERVER_RAW_ERR_SIZE;
    }

    pVirAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &physAddr, &miuAddr, FALSE);
    if (pVirAddr == NULL)
    {
        IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
        return IQSERVER_RAW_ERR_MEM;
    }

    if (eNode == eRawStoreNode_P1HEAD)
    {
#ifdef CHIP_IFORD
        pHdrVirAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &hdrPhysAddr, &hdrMiuAddr, FALSE);
        if (pHdrVirAddr == NULL)
        {
            IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
            MI_IQSERVER_FreeDmaBuffer(miuAddr, pVirAddr, u32BufferSize);
            return MI_ERR_IQSERVER_NOMEM;
        }
#endif
        thdr_raw_image.u32enable = 1;
        thdr_raw_image.u32image_width = timage_resolution.u32image_width;
        thdr_raw_image.u32image_height = timage_resolution.u32image_height;
#ifdef CHIP_IFORD
        thdr_raw_image.u64physical_address = hdrMiuAddr;
#else
        thdr_raw_image.u64physical_address = miuAddr;
#endif
        thdr_raw_image.u32Node = eNode;
        thdr_raw_image.u32PixelDepth = timage_resolution.u32PixelDepth;
        MI_ISP_CUS3A_CaptureHdrRawImage(u32IspDev, u32IspChn, &thdr_raw_image);

        u32timeout = 100;
        do
        {
            usleep(10 * 1000);
            MI_ISP_CUS3A_GetISPOutImageCount(u32IspDev, u32IspChn, &u32isp_out_image_count);
        } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
        IQSERVER_INFO("HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

        thdr_raw_image.u32enable = 0;
        MI_ISP_CUS3A_CaptureHdrRawImage(u32IspDev, u32IspChn, &thdr_raw_image);

        if (thdr_raw_image.u32PixelDepth != 2)
        {
            if (thdr_raw_image.u32PixelDepth == 0)
            {
                ePrecision = E_MI_SYS_DATA_PRECISION_8BPP;
            }
            else if (thdr_raw_image.u32PixelDepth == 1)
            {
                ePrecision = E_MI_SYS_DATA_PRECISION_10BPP;
            }
            else if (thdr_raw_image.u32PixelDepth == 3)
            {
                ePrecision = E_MI_SYS_DATA_PRECISION_12BPP;
            }

#ifdef CHIP_IFORD
            ConvertRawImageTo16Bits(pHdrVirAddr, pVirAddr, thdr_raw_image.u32image_width, thdr_raw_image.u32image_height,
                                    ePrecision, TRUE);
#else
            ConvertRawImageTo16Bits(pVirAddr, pVirAddr, thdr_raw_image.u32image_width, thdr_raw_image.u32image_height,
                                    ePrecision, TRUE);
#endif
        }
#ifdef CHIP_IFORD
        MI_IQSERVER_FreeDmaBuffer(hdrMiuAddr, pHdrVirAddr, u32BufferSize);
#endif
    }
    else
    {
        tisp_out_image.u32enable = 1;
        tisp_out_image.u32image_width = timage_resolution.u32image_width;
        tisp_out_image.u32image_height = timage_resolution.u32image_height;
        tisp_out_image.u64physical_address = physAddr;
        tisp_out_image.u32Node = eNode;
        MI_ISP_CUS3A_EnableISPOutImage(u32IspDev, u32IspChn, &tisp_out_image);

        u32timeout = 100;
        do
        {
            usleep(10 * 1000);
            MI_ISP_CUS3A_GetISPOutImageCount(u32IspDev, u32IspChn, &u32isp_out_image_count);
        } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
        IQSERVER_INFO("sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

        tisp_out_image.u32enable = 0;
        MI_ISP_CUS3A_EnableISPOutImage(u32IspDev, u32IspChn, &tisp_out_image);
    }

    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_RAW;
    pGetBuf->u32Size = u32BufferSize;
    pGetBuf->stBuffArray.pVirAddr = pVirAddr;
    pGetBuf->stBuffArray.u32ContentSize = u32BufferSize;
    pGetBuf->stBuffArray.u64Handle = miuAddr;
    pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_MMA;

    stImageInfo.u32Width = timage_resolution.u32image_width;
    stImageInfo.u32Height = timage_resolution.u32image_height;
    stImageInfo.u32Count = 1;
    IQSERVER_SET_HDR(stImageInfo, hdrMode, 0);
    stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
    stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW;
    stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_REALTIME;
    MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);

    return ret;
}
#ifdef CHIP_IFORD
MI_U8 MI_IQSERVER_MultiPlaneGetVif(MI_U32 nSensorPad, MI_U32 *vifDevId, MI_U32 *vifGroupId)
{
    MI_U8 i = 0;
    MI_U8 j = 0;
    MI_U8 u8PadCount = 0;
    MI_VIF_DevStatus_t stVifDev[IQSERVER_VIF_DEV_NUM];
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(stVifDev, 0, sizeof(stVifDev));
    for (i = 0; i < IQSERVER_VIF_DEV_NUM; i++)
    {
        MI_VIF_GetDevStatus(i, &stVifDev[i]);
    }

    for (i = 0; i < IQSERVER_VIF_DEV_NUM; i++)
    {
        if (stVifDev[i].bDevEn == TRUE && stVifDev[i].eSensorPadID == nSensorPad)
        {
            u8PadCount = 1;
            break;
        }
    }

    /* A device that stitches two or more sensors, whatever its own pad is. */
    if (u8PadCount == 0)
    {
        for (i = 0; i < IQSERVER_VIF_DEV_NUM; i++)
        {
            if (stVifDev[i].bDevEn)
            {
                memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
                MI_VIF_GetDevGroupAttr(stVifDev[i].GroupId, &stGroupAttr);
                if (stGroupAttr.u32GroupStitchMask != 0)
                {
                    break;
                }
            }
        }

        if (i == IQSERVER_VIF_DEV_NUM)
        {
            return 0;
        }

        for (j = 0; j < 8 && u8PadCount < 2; j++)
        {
            u8PadCount += (stGroupAttr.u32GroupStitchMask >> j) & 1;
        }
        if (u8PadCount < 2)
        {
            return u8PadCount;
        }
    }

    *vifDevId = i;
    *vifGroupId = stVifDev[i].GroupId;
    IQSERVER_INFO("vif dev is %d, enable is %d, sensorpad is %d, groupid is %d\n", i, stVifDev[i].bDevEn,
                  stVifDev[i].eSensorPadID, stVifDev[i].GroupId);

    return u8PadCount;
}
#elif !defined(CHIP_IFADO)
MI_U8 MI_IQSERVER_MultiPlaneGetVif(MI_U32 nSensorPad, MI_IQSERVER_VifDevStatus_t *vifStatus)
{
    MI_U8 i = 0;
    MI_U8 j = 0;
    MI_U8 u8PadCount = 0;
    MI_U32 u32StitchMask = 0;
    MI_VIF_DevStatus_t stVifDev[IQSERVER_VIF_DEV_NUM];
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(stVifDev, 0, sizeof(stVifDev));
    for (i = 0; i < IQSERVER_VIF_DEV_NUM; i++)
    {
        MI_VIF_GetDevStatus(i, &stVifDev[i]);
    }

    for (i = 0; i < IQSERVER_VIF_DEV_NUM; i++)
    {
        if (stVifDev[i].bDevEn == 1)
        {
            memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
            MI_VIF_GetDevGroupAttr(stVifDev[i].GroupId, &stGroupAttr);
            if (stGroupAttr.u32GroupStitchMask != 0)
            {
                u32StitchMask = stGroupAttr.u32GroupStitchMask;
                break;
            }
        }
    }

    if (u32StitchMask == 0)
    {
        return 0;
    }

    for (j = 0; j < 8 && u32StitchMask; j++)
    {
        if (u32StitchMask & 1)
        {
            u8PadCount++;
            if (u8PadCount > 1)
            {
                break;
            }
        }
        u32StitchMask >>= 1;
    }

    if (u8PadCount > 1)
    {
        if (vifStatus->u32Num >= IQSERVER_VIF_INFO_NUM)
        {
            IQSERVER_WARN("vif dev exceed iqserver define.\n");
        }
        else
        {
            vifStatus->stVifInfo[vifStatus->u32Num].u32SnrPad = nSensorPad;
            vifStatus->stVifInfo[vifStatus->u32Num].u32VifDev = i;
            vifStatus->stVifInfo[vifStatus->u32Num].u32VifGroupId = stVifDev[i].GroupId;
            vifStatus->u32Num++;
        }
    }
    else
    {
        for (; i < IQSERVER_VIF_DEV_NUM; i++)
        {
            if (stVifDev[i].bDevEn == 1 && stVifDev[i].eSensorPadID == nSensorPad)
            {
                if (vifStatus->u32Num >= IQSERVER_VIF_INFO_NUM)
                {
                    IQSERVER_WARN("vif dev exceed iqserver define.\n");
                    break;
                }
                vifStatus->stVifInfo[vifStatus->u32Num].u32SnrPad = nSensorPad;
                vifStatus->stVifInfo[vifStatus->u32Num].u32VifDev = i;
                vifStatus->stVifInfo[vifStatus->u32Num].u32VifGroupId = stVifDev[i].GroupId;
                vifStatus->u32Num++;
            }
        }
    }

    if (i < IQSERVER_VIF_DEV_NUM)
    {
        IQSERVER_INFO("vif dev is %d, enable is %d, sensorpad is %d, groupid is %d\n", i, stVifDev[i].bDevEn,
                      stVifDev[i].eSensorPadID, stVifDev[i].GroupId);
    }

    return u8PadCount;
}
#endif
static MI_S32 MI_IQSERVER_GetMultiPlaneRaw(MI_U32 u32PixelPrecision,
                                           MI_SYS_FrameDataMultiPlane_t *pFrameDataMultiPlane,
                                           MI_IQSERVER_Buff_t *pGetBuf, MI_U32 *u32CompressType)
{
    MI_S32 ret = -1;
    MI_U8 u8Idx = 0;
    MI_U16 u16PlaneIdx = 0;
    MI_VIF_DevStatus_t stVifDev[IQSERVER_VIF_DEV_NUM];

    memset(stVifDev, 0, sizeof(stVifDev));
    for (u8Idx = 0; u16PlaneIdx < pFrameDataMultiPlane->u8SubPlaneNum && u8Idx < IQSERVER_VIF_DEV_NUM; u8Idx++)
    {
        MI_VIF_GetDevStatus(u8Idx, &stVifDev[u8Idx]);
        if (stVifDev[u8Idx].bDevEn == 1)
        {
            IQSERVER_INFO("i:%d, curPlane:%d, sensorpad:%d \n", u8Idx, u16PlaneIdx, stVifDev[u8Idx].eSensorPadID);
            if (stVifDev[u8Idx].eSensorPadID == MI_IQSERVER_GetSensorPad())
            {
                if (NULL == pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].pVirAddr[0])
                {
                    IQSERVER_ERR("MultiPlane buf is null.\n");
                    return -1;
                }

                *u32CompressType =
                    MI_IQSERVER_TransferCompressType(pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].eCompressMode);
                pGetBuf->u32Size = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u32BufSize;
                pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
                pGetBuf->stBuffArray.u32ContentSize = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u32BufSize;
                pGetBuf->stBuffArray.stPictureInfo.u32Width = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u16Width;
                pGetBuf->stBuffArray.stPictureInfo.u32Height =
                    pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u16Height;
                pGetBuf->stBuffArray.pVirAddr = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].pVirAddr[0];
                ret = 0;
                break;
            }
            u16PlaneIdx++;
        }
    }

    return ret;
}

static MI_S32 MI_IQSERVER_GetSensorRawData(MI_U32 u32VifDev, MI_U32 u32VifChn, MI_U32 u32GroupID,
                                           MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_S32 errCode = 0;
    MI_U32 u32HdrMode = 0;
    MI_U32 u32TryTimes = 70;
    MI_U32 u32BayerId = 0;
    MI_U32 u32PixelPrecision = 0;
    MI_U32 u32CompressType = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_VIF_OutputPortAttr_t stVifPortAttr;

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return -1;
    }

    IQSERVER_INFO("get raw vif device is %d, channel is %d\n", u32VifDev, u32VifChn);

    memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    memset(&stVifPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));

    if (MI_SUCCESS != MI_VIF_GetOutputPortAttr(u32VifDev, 0, &stVifPortAttr))
    {
        IQSERVER_ERR("raw get vif port attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_VIF_GetDevGroupAttr(u32GroupID, &stGroupAttr))
    {
        IQSERVER_ERR("raw get vif group attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetBayerIdAndPixPrecision(stVifPortAttr.ePixFormat, &u32BayerId, &u32PixelPrecision))
    {
        IQSERVER_ERR("get vif pixel precision fail.\n");
        return -1;
    }

    u32HdrMode = stGroupAttr.eHDRType;
    IQSERVER_INFO("vif out pixel format is %d, pixelprecision is %d\n", stVifPortAttr.ePixFormat, u32PixelPrecision);

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = u32VifDev;
    stChnPort.u32ChnId = u32VifChn;
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, 2, 4);

    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_RAW;
    while (u32TryTimes--)
    {
        memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
        errCode = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle);
        if (MI_SUCCESS == errCode)
        {
            if (stBufInfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                if (MI_SUCCESS
                    != MI_IQSERVER_GetMultiPlaneRaw(u32PixelPrecision, &stBufInfo.stFrameDataMultiPlane, pGetBuf,
                                                    &u32CompressType))
                {
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    return -1;
                }
            }
            else
            {
                if (!hHandle)
                {
                    IQSERVER_ERR("output port buffer handle NULL.\n");
                    continue;
                }

                if (MI_SUCCESS != MI_IQSERVER_JudgeSysBuffer(&stBufInfo))
                {
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    return -1;
                }

                u32CompressType = MI_IQSERVER_TransferCompressType(stBufInfo.stFrameData.eCompressMode);
                IQSERVER_INFO("compress mode %d\n", stBufInfo.stFrameData.eCompressMode);
                pGetBuf->stBuffArray.stPictureInfo.u32Width = stBufInfo.stFrameData.u16Width;
                pGetBuf->stBuffArray.stPictureInfo.u32Height = stBufInfo.stFrameData.u16Height;
                pGetBuf->u32Size = stBufInfo.stFrameData.u32BufSize;
                pGetBuf->stBuffArray.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                pGetBuf->stBuffArray.pVirAddr = stBufInfo.stFrameData.pVirAddr[0];
            }

            IQSERVER_INFO("sys buffer handler is %ld\n", (long)hHandle);
            pGetBuf->stBuffArray.u64Handle = hHandle;
            pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
            stImageInfo.u32Width = pGetBuf->stBuffArray.stPictureInfo.u32Width;
            stImageInfo.u32Height = pGetBuf->stBuffArray.stPictureInfo.u32Height;
            stImageInfo.u32Count = 1;
            IQSERVER_SET_HDR(stImageInfo, u32HdrMode, stGroupAttr.u8HDRExposureMask);
            stImageInfo.u32CompressType = u32CompressType;
            stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW;
            stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            stImageInfo.u32PixelPrecision = u32PixelPrecision;
            MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
            IQSERVER_INFO("size:%d, width:%d, height:%d\n", pGetBuf->u32Size, stImageInfo.u32Width,
                          stImageInfo.u32Height);
            ret = 0;
            break;
        }

        usleep(10 * 1000);
    }

    if (ret != 0 || u32TryTimes == 0)
    {
        IQSERVER_ERR("get raw data error:%x\n", errCode);
    }
    else
    {
        IQSERVER_INFO("get raw data success.\n");
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetRawDataCommon(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                    MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_U32 i = 0;
    MI_S32 index = -1;
    MI_S32 ret = 0;
    MI_U32 u32VifChn = 0;
    MI_U32 u32ExposureMode = 0;
    MI_U8 u8PadCount = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_IQSERVER_VifDevStatus_t stVifDevStatus;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifDevStatus, 0, sizeof(MI_IQSERVER_VifDevStatus_t));

    stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDestChnPort.u32DevId = u32IspDev;
    stDestChnPort.u32ChnId = u32IspChn;

    ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("get isp module bind type error:%0x!\n", ret);
        return ret;
    }

#ifdef CHIP_IFORD
    stVifDevStatus.u32Num = 1;
    u8PadCount = MI_IQSERVER_MultiPlaneGetVif(u32SensorPad, &stVifDevStatus.stVifInfo[0].u32VifDev,
                                              &stVifDevStatus.stVifInfo[0].u32VifGroupId);
#else
    u8PadCount = MI_IQSERVER_MultiPlaneGetVif(u32SensorPad, &stVifDevStatus);
#endif
    if (u8PadCount == 0)
    {
        IQSERVER_ERR("vif device not enable \n");
        return ret;
    }

    for (i = 0; i < stVifDevStatus.u32Num; i++)
    {
        if (stSrcChnPort.u32DevId == stVifDevStatus.stVifInfo[i].u32VifDev)
        {
            index = i;
            break;
        }
    }

#ifdef CHIP_IFORD
    if (u8PadCount > 1)
    {
        index = 0;
    }

#endif
    if (index < 0)
    {
        IQSERVER_ERR("vif device not match \n");
        return ret;
    }

    u32VifChn = stSrcChnPort.u32ChnId;
    IQSERVER_INFO("isp input port bindType is %d, source mod is %d, dev is %d, channel is %d\n", bindType,
                  stSrcChnPort.eModId, stSrcChnPort.u32DevId, stSrcChnPort.u32ChnId);

    if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        u32ExposureMode = MI_IQSERVER_GetExposureMode();
        ret = MI_IQSERVER_GetSensorRawData_ByWDMA(u32IspDev, u32IspChn, u32ExposureMode, pGetBuf);
    }
    else
    {
        ret = MI_IQSERVER_GetSensorRawData(stVifDevStatus.stVifInfo[index].u32VifDev, u32VifChn,
                                           stVifDevStatus.stVifInfo[index].u32VifGroupId, pGetBuf);
    }

    return ret;
}

static MI_S32 MI_IQSERVER_EnableIspOutput(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32Port)
{
    MI_S32 ret = 0;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;
    MI_U32 u32VifDev = 0;
    MI_ISP_ChnParam_t stIspChnAttr;
    MI_ISP_OutPortParam_t stIspOutputParam;
    MI_VIF_OutputPortAttr_t stVifOutputPortAttr;
    MI_SYS_PixelFormat_e ePixFormat;

    memset(&stIspChnAttr, 0, sizeof(MI_ISP_ChnParam_t));
    memset(&stIspOutputParam, 0, sizeof(MI_ISP_OutPortParam_t));
    memset(&stVifOutputPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    ret = MI_ISP_GetOutputPortParam(u32IspDev, u32IspChn, u32Port, &stIspOutputParam);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("get isp dev %d, chn %d, port %d param fail.\n", u32IspDev, u32IspChn, u32Port);
        return ret;
    }

    ePixFormat = stIspOutputParam.ePixelFormat;
    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(u32SensorPad, &u32VifDev, NULL))
    {
        IQSERVER_ERR("can't get vif device by %d sensorpad.\n", u32SensorPad);
        return -1;
    }

    ret = MI_VIF_GetOutputPortAttr(u32VifDev, 0, &stVifOutputPortAttr);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }

    ret = MI_ISP_GetChnParam(u32IspDev, u32IspChn, &stIspChnAttr);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }

    if (g_IspPort1Enable == -1)
    {
        if (stIspOutputParam.stCropRect.u16Width && stIspOutputParam.stCropRect.u16Height)
        {
            g_IspPort1Enable = 1;
        }
        else
        {
            g_IspPort1Enable = 0;
        }
    }

    if (stIspChnAttr.eRot == E_MI_SYS_ROTATE_90 || stIspChnAttr.eRot == E_MI_SYS_ROTATE_270)
    {
        u16Width = IQSERVER_ALIGN_UP(stVifOutputPortAttr.stDestSize.u16Height, 2);
        u16Height = IQSERVER_ALIGN_UP(stVifOutputPortAttr.stDestSize.u16Width, 2);
    }
    else
    {
        u16Width = IQSERVER_ALIGN_UP(stVifOutputPortAttr.stDestSize.u16Width, 2);
        u16Height = IQSERVER_ALIGN_UP(stVifOutputPortAttr.stDestSize.u16Height, 2);
    }

    if (stIspOutputParam.stCropRect.u16Width != u16Width || stIspOutputParam.stCropRect.u16Height != u16Height)
    {
        MI_ISP_DisableOutputPort(u32IspDev, u32IspChn, u32Port);
    }

    memset(&stIspOutputParam, 0, sizeof(MI_ISP_OutPortParam_t));
    stIspOutputParam.stCropRect.u16X = 0;
    stIspOutputParam.stCropRect.u16Y = 0;
    stIspOutputParam.stCropRect.u16Width = u16Width;
    stIspOutputParam.stCropRect.u16Height = u16Height;
    stIspOutputParam.ePixelFormat = ePixFormat;
    stIspOutputParam.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    ret = MI_ISP_SetOutputPortParam(u32IspDev, u32IspChn, u32Port, &stIspOutputParam);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }

    MI_ISP_EnableOutputPort(u32IspDev, u32IspChn, u32Port);

    return ret;
}

MI_S32 MI_IQSERVER_GetISPOutput(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32Port,
                                MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = 0;
    fd_set read_fds;
    MI_S32 s32Fd = 0;
    MI_U32 u32TryTimes = 3;
    struct timeval TimeoutVal;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_SYS_BUF_HANDLE handle = 0;

    if (pGetBuf == NULL)
    {
        IQSERVER_ERR("null point\n");
        return -1;
    }

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("param error\n");
        return -1;
    }

    ret = MI_IQSERVER_EnableIspOutput(u32SensorPad, u32IspDev, u32IspChn, u32Port);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }

    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_ISP;
    stChnPort.u32DevId = u32IspDev;
    stChnPort.u32ChnId = u32IspChn;
    stChnPort.u32PortId = u32Port;

    if (g_IspPort1Enable == 0)
    {
        IQSERVER_INFO("isp port1 not enable.\n");
        ret = MI_SYS_SetChnOutputPortDepth(0, &stChnPort, 1, 2);
    }
    else
    {
        IQSERVER_INFO("isp port1 enable.\n");
        ret = MI_SYS_SetChnOutputPortDepth(0, &stChnPort, 1, 4);
    }

    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("set output buffer depth error is %0x", ret);
        goto exit_and_disable;
    }

    ret = MI_SYS_GetFd(&stChnPort, &s32Fd);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("MI_SYS_GetFd error %d\n", ret);
        goto exit_and_disable;
    }

    while (u32TryTimes--)
    {
        FD_ZERO(&read_fds);
        FD_SET(s32Fd, &read_fds);
        TimeoutVal.tv_sec = 1;
        TimeoutVal.tv_usec = 0;
        ret = select(s32Fd + 1, &read_fds, NULL, NULL, &TimeoutVal);
        if (ret < 0)
        {
            usleep(10 * 1000);
            continue;
        }
        else if (ret == 0)
        {
            continue;
        }

        if (FD_ISSET(s32Fd, &read_fds))
        {
            ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &handle);
            if (MI_SUCCESS == ret)
            {
                if (!handle)
                {
                    IQSERVER_ERR("output port buffer handle NULL.\n");
                    continue;
                }

                ret = MI_IQSERVER_JudgeSysBuffer(&stBufInfo);
                if (MI_SUCCESS == ret)
                {
                    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_ISP_OUT;
                    pGetBuf->stBuffArray.u64Handle = handle;
                    pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
                    pGetBuf->u32Size = stBufInfo.stFrameData.u32BufSize;
                    pGetBuf->stBuffArray.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                    pGetBuf->stBuffArray.pVirAddr = stBufInfo.stFrameData.pVirAddr[0];
                    IQSERVER_INFO("isp output size is %d\n", stBufInfo.stFrameData.u32BufSize);

                    stImageInfo.u32Width = stBufInfo.stFrameData.u16Width;
                    stImageInfo.u32Height = stBufInfo.stFrameData.u16Height;
                    stImageInfo.u32Count = 1;
                    stImageInfo.u32HdrMode = 0;
                    stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
                    stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_ISP_OUT;
                    stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                    MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
                }
                else
                {
                    MI_SYS_ChnOutputPortPutBuf(handle);
                }
                break;
            }
        }
    }

    MI_SYS_CloseFd(s32Fd);
exit_and_disable:
    if (g_IspPort1Enable == 0)
    {
        MI_ISP_DisableOutputPort(u32IspDev, u32IspChn, u32Port);
    }
    IQSERVER_INFO("ret is %0x, TryTimes is %d\n", ret, u32TryTimes);

    return ret;
}

MI_S32 MI_IQSERVER_GetJpeg(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 s32Type = 0;
    MI_S32 ret = 0;
    MI_U32 u32TryTimes = 70;
    MI_U32 nTimeoutRetry = 10;
    MI_VENC_Stream_t stStream;
    MI_VENC_Pack_t stPack[2];
    MI_VENC_ChnAttr_t stChnAttr;
    MI_SYS_ChnPort_t stSclChnPort;
    MI_SYS_ChnPort_t stVencChnPort;
    MI_VENC_InitParam_t stInitParam;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_U32 nPortEnable = 1;
    MI_S32 s32Fd = -1;
    fd_set read_fds;
    struct timeval stTimeoutVal;
    MI_IQSERVER_ModInfo_t stSclModInfo;
    MI_IQSERVER_ModInfo_t stVencModInfo;
    MI_U32 u32VencChn = IQSERVER_JPEG_CHN;
    MI_U32 u32VencDevId = IQSERVER_JPEG_DEV;
    MI_PHY miuAddr = 0;
    MI_PHY physAddr = 0;
    void *pVirAddr = NULL;
    MI_U32 u32MemType = 0;

    memset(&stStream, 0, sizeof(MI_VENC_Stream_t));
    memset(&stChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
    memset(&stSclModInfo, 0, sizeof(MI_IQSERVER_ModInfo_t));
    memset(&stVencModInfo, 0, sizeof(MI_IQSERVER_ModInfo_t));
    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    memset(&stInitParam, 0, sizeof(MI_VENC_InitParam_t));
    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    memset(&stSclChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVencChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return -1;
    }

    s32Type = MI_IQSERVER_GetSclModInfoByIsp(u32IspDev, u32IspChn, &stSclModInfo, &stVencModInfo);
    if (s32Type < 0)
    {
        return -1;
    }

    MI_IQSERVER_SetSclModInfo(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port);
    if (s32Type == E_MI_IQSERVER_IDLE_SCL_PORT)
    {
        if (MI_IQSERVER_GetVencJpegDevIsRealtimeModeBind() == 1)
        {
            IQSERVER_ERR("jpeg venc deivcie is already realtime mode bind!\n");
            return -1;
        }

        MI_SCL_GetOutputPortParam(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port, &stSclOutputParam);
        if (stSclOutputParam.stSCLOutputSize.u16Width && stSclOutputParam.stSCLOutputSize.u16Height)
        {
            nPortEnable = 1;
        }
        else
        {
            nPortEnable = 0;
        }

        MI_IQSERVER_EnableScl(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port,
                              E_MI_IQSERVER_PICTURE_JPEG);
        MI_SCL_GetOutputPortParam(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port, &stSclOutputParam);

        stChnAttr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
        stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth = stSclOutputParam.stSCLOutputSize.u16Width;
        stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight = stSclOutputParam.stSCLOutputSize.u16Height;
        stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth = stSclOutputParam.stSCLOutputSize.u16Width;
        stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight = stSclOutputParam.stSCLOutputSize.u16Height;
        stChnAttr.stVeAttr.stAttrJpeg.bByFrame = TRUE;
        stChnAttr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
        stChnAttr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = 30;
        stChnAttr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
        stChnAttr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = 90;

        stInitParam.u32MaxWidth = stSclOutputParam.stSCLOutputSize.u16Width;
        stInitParam.u32MaxHeight = stSclOutputParam.stSCLOutputSize.u16Height;
        ret = MI_VENC_CreateDev(u32VencDevId, &stInitParam);
        if (ret != MI_SUCCESS)
        {
            IQSERVER_ERR("create jpeg device failed:0x%x\n", ret);
            goto exit_and_disable;
        }

        ret = MI_VENC_CreateChn(u32VencDevId, u32VencChn, &stChnAttr);
        if (ret != MI_SUCCESS)
        {
            IQSERVER_ERR("jpeg failed:0x%x\n", ret);
            goto exit_and_destroy_dev;
        }

        stSclChnPort.eModId = E_MI_MODULE_ID_SCL;
        stSclChnPort.u32DevId = stSclModInfo.u32Dev;
        stSclChnPort.u32ChnId = stSclModInfo.u32Chn;
        stSclChnPort.u32PortId = stSclModInfo.u32Port;

        stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
        stVencChnPort.u32DevId = u32VencDevId;
        stVencChnPort.u32ChnId = u32VencChn;
        stVencChnPort.u32PortId = 0;

        ret = MI_SYS_BindChnPort2(0, &stSclChnPort, &stVencChnPort, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
        if (ret != MI_SUCCESS)
        {
            IQSERVER_ERR("bind scl port:%d to jpeg failed:0x%x\n", stSclModInfo.u32Port, ret);
            goto exit_and_destroy;
        }

        ret = MI_VENC_StartRecvPic(u32VencDevId, u32VencChn);
        if (ret != MI_SUCCESS)
        {
            IQSERVER_ERR("start jpeg failed:0x%x\n", ret);
            goto exit_and_unbind;
        }
    }
    else
    {
        u32VencDevId = stVencModInfo.u32Dev;
        u32VencChn = stVencModInfo.u32Chn;
    }

    IQSERVER_INFO("venc device is %d, channel is %d\n", u32VencDevId, u32VencChn);
    s32Fd = MI_VENC_GetFd(u32VencDevId, u32VencChn);
    if (s32Fd <= 0)
    {
        IQSERVER_ERR("MI_SYS_GetFd error.\n");
        ret = -1;
        if (s32Type == E_MI_IQSERVER_EXIST_JPEG)
        {
            return ret;
        }
        goto exit_and_stop;
    }

    while (u32TryTimes--)
    {
        FD_ZERO(&read_fds);
        FD_SET(s32Fd, &read_fds);
        stTimeoutVal.tv_sec = 1;
        stTimeoutVal.tv_usec = 0;
        ret = select(s32Fd + 1, &read_fds, NULL, NULL, &stTimeoutVal);
        if (ret <= 0)
        {
            if (nTimeoutRetry == 0)
            {
                ret = -1;
                IQSERVER_WARN("jpeg fd retry timeout.\n");
                goto exit_and_close;
            }
            nTimeoutRetry--;
            usleep(10 * 1000);
            IQSERVER_INFO("jpeg fd timeout retry is %d\n", nTimeoutRetry);
            continue;
        }

        if (FD_ISSET(s32Fd, &read_fds))
        {
            MI_VENC_ChnStat_t stStat;

            memset(&stStat, 0, sizeof(MI_VENC_ChnStat_t));
            ret = MI_VENC_Query(u32VencDevId, u32VencChn, &stStat);
            if (ret != MI_SUCCESS || stStat.u32CurPacks == 0 || stStat.u32LeftStreamFrames == 0)
            {
                usleep(10 * 1000);
                continue;
            }

            if (stStat.u32CurPacks > sizeof(stPack) / sizeof(stPack[0]))
            {
                IQSERVER_ERR("jpeg pack count %d not support\n", stStat.u32CurPacks);
                ret = -1;
                goto exit_and_close;
            }

            memset(stPack, 0, sizeof(stPack));
            stStream.pstPack = stPack;
            stStream.u32PackCount = stStat.u32CurPacks;
            ret = MI_VENC_GetStream(u32VencDevId, u32VencChn, &stStream, 40);
            if (MI_SUCCESS == ret)
            {
                int i = 0;
                int size = 0;
                int offset = 0;

                for (i = 0; i < stStat.u32CurPacks; i++)
                {
                    size += stStream.pstPack[i].u32Len;
                }
                IQSERVER_INFO("JPEG size:%d\n", size);

                u32MemType = MI_IQSERVER_GetPictureMemType(size);
                if (u32MemType == E_MI_IQSERVER_MEM_SYS)
                {
                    ret = MI_IQSERVER_CheckBuffSize(&pGetBuf->stBuffArray, size);
                    if (ret == 0)
                    {
                        pGetBuf->u32Type = E_MI_IQSERVER_BUFF_JPEG_OUT;
                        pGetBuf->u32Size = size;
                        pGetBuf->stBuffArray.u64Handle = 0;
                        pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
                        pGetBuf->stBuffArray.u32ContentSize = size;
                        for (i = 0; i < stStat.u32CurPacks; i++)
                        {
                            memcpy(pGetBuf->stBuffArray.pBufAddr + offset, stStream.pstPack[i].pu8Addr,
                                   stStream.pstPack[i].u32Len);
                            offset += stStream.pstPack[i].u32Len;
                        }
                    }
                }
                else if (u32MemType == E_MI_IQSERVER_MEM_MMA)
                {
                    pVirAddr = MI_IQSERVER_pAllocDmaBuffer(size, &physAddr, &miuAddr, FALSE);
                    if (pVirAddr != NULL)
                    {
                        for (i = 0; i < stStat.u32CurPacks; i++)
                        {
                            memcpy(pVirAddr + offset, stStream.pstPack[i].pu8Addr, stStream.pstPack[i].u32Len);
                            offset += stStream.pstPack[i].u32Len;
                        }
                        pGetBuf->u32Type = E_MI_IQSERVER_BUFF_JPEG_OUT;
                        pGetBuf->u32Size = size;
                        pGetBuf->stBuffArray.u64Handle = miuAddr;
                        pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_MMA;
                        pGetBuf->stBuffArray.u32ContentSize = size;
                        pGetBuf->stBuffArray.pVirAddr = pVirAddr;
                    }
                }

                ret = MI_VENC_ReleaseStream(u32VencDevId, u32VencChn, &stStream);
                break;
            }
        }
    }

    if (ret == MI_SUCCESS)
    {
        ret = MI_VENC_GetChnAttr(u32VencDevId, u32VencChn, &stChnAttr);
        if (ret == MI_SUCCESS && stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
        {
            stImageInfo.u32Width = stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
            stImageInfo.u32Height = stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
            stImageInfo.u32Count = 1;
            stImageInfo.u32HdrMode = 0;
            stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
            stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_JPEG_OUT;
            stImageInfo.u32BindType = 0;
            MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
            IQSERVER_INFO("jpeg w:%d, h:%d\n", stImageInfo.u32Width, stImageInfo.u32Height);
        }
    }

exit_and_close:
    IQSERVER_INFO("ret is %0x, TryTimes is %d\n", ret, u32TryTimes);
    MI_VENC_CloseFd(u32VencDevId, u32VencChn);
    if (s32Type == E_MI_IQSERVER_EXIST_JPEG)
    {
        return ret;
    }
exit_and_stop:
    MI_VENC_StopRecvPic(u32VencDevId, u32VencChn);
exit_and_unbind:
#ifdef CHIP_IFORD
    ret = MI_SYS_UnBindChnPort(0, &stSclChnPort, &stVencChnPort);
#else
    MI_SYS_UnBindChnPort(0, &stSclChnPort, &stVencChnPort);
#endif
exit_and_destroy:
    MI_VENC_DestroyChn(u32VencDevId, u32VencChn);
exit_and_destroy_dev:
    MI_VENC_DestroyDev(u32VencDevId);
exit_and_disable:
    if (!nPortEnable)
    {
        MI_SCL_DisableOutputPort(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port);
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetSCLOutput(MI_U32 u32SclDev, MI_U32 u32SclChn, MI_U32 u32SclPort, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 s32Fd = 0;
    fd_set read_fds;
    MI_U32 u32TryTimes = 3;
    struct timeval TimeoutVal;
    MI_S32 ret = 0;
    MI_U8 u8PortEnable = 0;
    MI_S32 u32BindType = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_SYS_BUF_HANDLE handle = 0;

    if (pGetBuf == NULL)
    {
        IQSERVER_ERR("null point\n");
        return -1;
    }

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("param error\n");
        return -1;
    }

    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    memset(&stSclOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));

    ret = MI_SCL_GetOutputPortParam(u32SclDev, u32SclChn, u32SclPort, &stSclOutputParam);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }

    u32BindType = MI_IQSERVER_GetSclPortBindType(u32SclDev, u32SclChn, u32SclPort, NULL);
    if (u32BindType == E_MI_SYS_BIND_TYPE_REALTIME || u32BindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        IQSERVER_ERR("Scl Device %d, Channle %d, Port %d is Realtime or Ring.\n", u32SclDev, u32SclChn, u32SclPort);
        return -1;
    }

    if (stSclOutputParam.stSCLOutputSize.u16Width && stSclOutputParam.stSCLOutputSize.u16Height)
    {
        u8PortEnable = 1;
    }
    else
    {
        u8PortEnable = 0;
    }

    MI_IQSERVER_EnableScl(u32SclDev, u32SclChn, u32SclPort, E_MI_IQSERVER_PICTURE_SCL);

    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = u32SclDev;
    stChnPort.u32ChnId = u32SclChn;
    stChnPort.u32PortId = u32SclPort;
    ret = MI_SYS_SetChnOutputPortDepth(0, &stChnPort, 1, 4);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("set output buffer depth error is %0x", ret);
        goto exit_and_disable;
    }

    ret = MI_SYS_GetFd(&stChnPort, &s32Fd);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("MI_SYS_GetFd error %d\n", ret);
        goto exit_and_disable;
    }

    while (u32TryTimes--)
    {
        FD_ZERO(&read_fds);
        FD_SET(s32Fd, &read_fds);
        TimeoutVal.tv_sec = 1;
        TimeoutVal.tv_usec = 0;
        ret = select(s32Fd + 1, &read_fds, NULL, NULL, &TimeoutVal);
        if (ret < 0)
        {
            usleep(10 * 1000);
            continue;
        }
        else if (ret == 0)
        {
            continue;
        }

        if (FD_ISSET(s32Fd, &read_fds))
        {
            ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &handle);
            if (MI_SUCCESS == ret)
            {
                if (!handle)
                {
                    IQSERVER_ERR("output port buffer handle NULL.\n");
                    continue;
                }

                ret = MI_IQSERVER_JudgeSysBuffer(&stBufInfo);
                if (MI_SUCCESS == ret)
                {
                    IQSERVER_INFO("Scl Output size:%d\n", stBufInfo.stFrameData.u32BufSize);
                    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_SCL_OUT;
                    pGetBuf->u32Size = stBufInfo.stFrameData.u32BufSize;
                    pGetBuf->stBuffArray.u64Handle = handle;
                    pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
                    pGetBuf->stBuffArray.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                    pGetBuf->stBuffArray.pVirAddr = stBufInfo.stFrameData.pVirAddr[0];

                    stImageInfo.u32Width = stBufInfo.stFrameData.u16Width;
                    stImageInfo.u32Height = stBufInfo.stFrameData.u16Height;
                    stImageInfo.u32Count = 1;
                    stImageInfo.u32HdrMode = 0;
                    stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
                    stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_SCL_OUT;
                    stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                    MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
                }
                else
                {
                    MI_SYS_ChnOutputPortPutBuf(handle);
                }
                break;
            }
        }
    }

    MI_SYS_CloseFd(s32Fd);
exit_and_disable:
    if (!u8PortEnable)
    {
        MI_SCL_DisableOutputPort(u32SclDev, u32SclChn, u32SclPort);
    }
    IQSERVER_INFO("ret is %0x, TryTimes is %d\n", ret, u32TryTimes);

    return ret;
}

static MI_S32 MI_IQSERVER_GetMultiPlaneRawStream(MI_SYS_FrameDataMultiPlane_t *pFrameDataMultiPlane,
                                                 MI_U32 *u32CompressType, MI_IQSERVER_BuffArray_t **pAddr)
{
    MI_S32 ret = -1;
    MI_U8 u8Idx = 0;
    MI_U16 u16PlaneIdx = 0;
    MI_VIF_DevStatus_t stVifDev[IQSERVER_VIF_DEV_NUM];

    memset(stVifDev, 0, sizeof(stVifDev));
    for (u8Idx = 0; u16PlaneIdx < pFrameDataMultiPlane->u8SubPlaneNum && u8Idx < IQSERVER_VIF_DEV_NUM; u8Idx++)
    {
        MI_VIF_GetDevStatus(u8Idx, &stVifDev[u8Idx]);
        if (stVifDev[u8Idx].bDevEn == 1)
        {
            IQSERVER_INFO("i:%d, curPlane:%d, sensorpad:%d \n", u8Idx, u16PlaneIdx, stVifDev[u8Idx].eSensorPadID);
            if (stVifDev[u8Idx].eSensorPadID == MI_IQSERVER_GetSensorPad())
            {
                if (NULL == pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].pVirAddr[0])
                {
                    IQSERVER_ERR("MultiPlane buf is null.\n");
                    return -1;
                }

                IQSERVER_INFO("compress mode %d \n", pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].eCompressMode);
                *u32CompressType =
                    MI_IQSERVER_TransferCompressType(pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].eCompressMode);
                (*pAddr)->u32ContentSize = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u32BufSize;
                (*pAddr)->stPictureInfo.u32Width = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u16Width;
                (*pAddr)->stPictureInfo.u32Height = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].u16Height;
                (*pAddr)->pVirAddr = pFrameDataMultiPlane->stSubPlanes[u16PlaneIdx].pVirAddr[0];
                ret = 0;
                break;
            }
            u16PlaneIdx++;
        }
    }

    return ret;
}

static MI_S32 MI_IQSERVER_GetSensorRawStream(MI_U32 u32VifDev, MI_U32 u32VifChn, MI_U32 u32GroupID, MI_U32 u32RawCount,
                                             MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_S32 errCode = 0;
    MI_BOOL hdrMode = FALSE;
    MI_U32 u32TryTimes = 70;
    MI_U32 u32FrameCount = 0;
    MI_U32 u32BayerId = 0;
    MI_U32 u32SensorBit = 0;
    MI_U32 u32PixelPrecision = 0;
    MI_U32 u32UserDepth = u32RawCount;
    MI_U32 u32SysDepth = u32RawCount + 3;
    MI_U32 u32MaxFrameCount = u32RawCount;
    MI_U32 u32CompressType = 0;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_OutputPortAttr_t stVifPortAttr;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle = 0;
    MI_IQSERVER_BuffArray_t *ptail = NULL;
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_ImageInfo_t stImageInfo;

    memset(&stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    memset(&stVifPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    IQSERVER_INFO("get raw vif device is %d, channel is %d\n", u32VifDev, u32VifChn);

    if (MI_SUCCESS != MI_VIF_GetOutputPortAttr(u32VifDev, 0, &stVifPortAttr))
    {
        IQSERVER_ERR("raw get vif port attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_VIF_GetDevGroupAttr(u32GroupID, &stGroupAttr))
    {
        IQSERVER_ERR("raw get vif group attr fail.\n");
        return -1;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetBayerIdAndPixPrecision(stVifPortAttr.ePixFormat, &u32BayerId, &u32PixelPrecision))
    {
        IQSERVER_ERR("get vif pixel precision fail.\n");
        return -1;
    }

    hdrMode = stGroupAttr.eHDRType;
    u32SensorBit = u32PixelPrecision;
    IQSERVER_INFO("vif out pixel format is %d, pixelprecision is %d, hdrMode:%d, stitchMask: %d\n",
                  stVifPortAttr.ePixFormat, u32PixelPrecision, hdrMode, stGroupAttr.u32GroupStitchMask);

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = u32VifDev;
    stChnPort.u32ChnId = u32VifChn;

    MI_IQSERVER_GetDepth(hdrMode, &u32UserDepth, &u32SysDepth);
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32UserDepth, u32SysDepth);
    IQSERVER_INFO("set vif depth to (%d,%d)\n", u32UserDepth, u32SysDepth);

    if (hdrMode)
    {
        u32MaxFrameCount = u32RawCount / IQSERVER_HDR_COUNT(stGroupAttr.u8HDRExposureMask);
    }
    IQSERVER_INFO("max frame count is %d\n", u32MaxFrameCount);

    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_RAW_STREAM;
    pGetBuf->u32Size = 0;
    while (u32TryTimes--)
    {
        errCode = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hHandle);
        if (MI_SUCCESS == errCode)
        {
            if (pGetBuf->u32Size == 0)
            {
                p = &pGetBuf->stBuffArray;
            }
            else
            {
                p = (MI_IQSERVER_BuffArray_t *)calloc(sizeof(MI_IQSERVER_BuffArray_t), 1);
                if (p == NULL)
                {
                    IQSERVER_ERR("malloc size:%zu buff failed\n", sizeof(MI_IQSERVER_BuffArray_t));
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    break;
                }
            }

            if (stBufInfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                if (MI_SUCCESS
                    != MI_IQSERVER_GetMultiPlaneRawStream(&stBufInfo.stFrameDataMultiPlane, &u32CompressType, &p))
                {
                    MI_SYS_ChnOutputPortPutBuf(hHandle);
                    if (p != &pGetBuf->stBuffArray)
                    {
                        free(p);
                    }
                    IQSERVER_ERR("no plane for the sensor\n");
                    ret = -1;
                    break;
                }
            }
            else
            {
                if (MI_SUCCESS != MI_IQSERVER_JudgeSysBuffer(&stBufInfo))
                {
                    if (hHandle)
                    {
                        MI_SYS_ChnOutputPortPutBuf(hHandle);
                    }
                    if (p != &pGetBuf->stBuffArray)
                    {
                        free(p);
                    }
                    break;
                }

                IQSERVER_INFO("compress mode %d \n", stBufInfo.stFrameData.eCompressMode);
                u32CompressType = MI_IQSERVER_TransferCompressType(stBufInfo.stFrameData.eCompressMode);
                p->u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                p->stPictureInfo.u32Width = stBufInfo.stFrameData.u16Width;
                p->stPictureInfo.u32Height = stBufInfo.stFrameData.u16Height;
                p->pVirAddr = stBufInfo.stFrameData.pVirAddr[0];
            }

            p->u64Handle = hHandle;
            p->u32MemType = E_MI_IQSERVER_MEM_SYS;
            p->stPictureInfo.u32SensorBit = u32SensorBit;
            if (pGetBuf->u32Size == 0)
            {
                ptail = &pGetBuf->stBuffArray;
            }
            else
            {
                ptail->next = p;
                p->back = ptail;
                ptail = p;
            }

            pGetBuf->u32Size += p->u32ContentSize;
            u32FrameCount++;
            if (u32MaxFrameCount && u32FrameCount >= u32MaxFrameCount)
            {
                stImageInfo.u32Width = p->stPictureInfo.u32Width;
                stImageInfo.u32Height = p->stPictureInfo.u32Height;
                stImageInfo.u32Count = u32FrameCount;
                IQSERVER_SET_HDR(stImageInfo, hdrMode, stGroupAttr.u8HDRExposureMask);
                stImageInfo.u32CompressType = u32CompressType;
                stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW_STREAM;
                stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                stImageInfo.u32PixelPrecision = u32PixelPrecision;
                MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
                return 0;
            }

            ret = 0;
            u32TryTimes = 70;
        }

        usleep(10 * 1000);
    }

    if (u32TryTimes == 0)
    {
        IQSERVER_ERR("err:%x\n", errCode);
    }

    return ret;
}

static MI_S32 MI_IQSERVER_GetSensorRawStreamByWDMA(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                                   MI_U32 u32ExposureType, MI_U32 u32RawCount,
                                                   MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = 0;
    MI_BOOL hdrMode = FALSE;
    MI_U32 u32timeout = 0;
    MI_PHY miuAddr = 0;
    MI_PHY physAddr = 0;
    MI_U32 u32BufferSize = 0;
    MI_U32 u32FrameCount = 0;
    MI_U32 u32isp_out_image_count = 0;
    MI_U32 u32MaxFrameCount = u32RawCount;
    CusImageResolution_t timage_resolution;
    CusISPOutImage_t tisp_out_image;
    CusHdrRawImage_t thdr_raw_image;
    CameraRawStoreNode_e eNode = eRawStoreNode_P0TAIL;
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_16BPP;
#ifdef CHIP_IFORD
    MI_U8 u8ExposureMask = 0;
    MI_PHY hdrMiuAddr = 0;
    MI_PHY hdrPhysAddr = 0;
    void *pHdrVirAddr = NULL;
#endif
    MI_IQSERVER_BuffArray_t *ptail = NULL;
    void *pVirAddr = NULL;
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_ImageInfo_t stImageInfo;

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return IQSERVER_RAW_ERR_ADDR(2);
    }

    if (u32RawCount == 0)
    {
        IQSERVER_ERR("raw count is 0\n");
        return 1;
    }

#ifdef CHIP_IFORD
    hdrMode = MI_IQSERVER_GetHdrMode(&u8ExposureMask);
#else
    hdrMode = MI_IQSERVER_GetHdrMode();
#endif
    pGetBuf->u32Size = 0;
    ptail = &pGetBuf->stBuffArray;

    while (1)
    {
        physAddr = 0;
        miuAddr = 0;
        u32isp_out_image_count = 0;

        if (hdrMode)
        {
            if (u32ExposureType == 0)
            {
                eNode = eRawStoreNode_P1HEAD;
            }
            else
            {
                eNode = eRawStoreNode_P0TAIL;
            }
            u32ExposureType ^= 1;
            MI_IQSERVER_SetExposureMode(u32ExposureType);
        }
        else
        {
            eNode = eRawStoreNode_P0TAIL;
        }

        timage_resolution.u32Node = eNode;
        MI_ISP_CUS3A_GetImageResolution(u32IspDev, u32IspChn, &timage_resolution);
        timage_resolution.u32image_width = IQSERVER_ALIGN_UP(timage_resolution.u32image_width, 4);
        IQSERVER_INFO("Image width=%d, height=%d, depth=%u\n", timage_resolution.u32image_width,
                      timage_resolution.u32image_height, timage_resolution.u32PixelDepth);

        u32BufferSize = IQSERVER_ALIGN_UP(timage_resolution.u32image_width, 8) * timage_resolution.u32image_height * 2;
        IQSERVER_INFO("BUFFER SIZE %d \n", u32BufferSize);
        if (u32BufferSize == 0)
        {
            IQSERVER_ERR("Error! Buffer size is 0.\n");
            return IQSERVER_RAW_ERR_SIZE;
        }

        pVirAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &physAddr, &miuAddr, FALSE);
        if (pVirAddr == NULL)
        {
            IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
            return IQSERVER_RAW_ERR_MEM;
        }

        if (eNode == eRawStoreNode_P1HEAD)
        {
#ifdef CHIP_IFORD
            pHdrVirAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &hdrPhysAddr, &hdrMiuAddr, FALSE);
            if (pHdrVirAddr == NULL)
            {
                IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
                MI_IQSERVER_FreeDmaBuffer(miuAddr, pVirAddr, u32BufferSize);
                return MI_ERR_IQSERVER_NOMEM;
            }
#endif
            thdr_raw_image.u32enable = 1;
            thdr_raw_image.u32image_width = timage_resolution.u32image_width;
            thdr_raw_image.u32image_height = timage_resolution.u32image_height;
#ifdef CHIP_IFORD
            thdr_raw_image.u64physical_address = hdrMiuAddr;
#else
            thdr_raw_image.u64physical_address = miuAddr;
#endif
            thdr_raw_image.u32Node = eNode;
            thdr_raw_image.u32PixelDepth = timage_resolution.u32PixelDepth;
            MI_ISP_CUS3A_CaptureHdrRawImage(u32IspDev, u32IspChn, &thdr_raw_image);

            u32timeout = 100;
            do
            {
                usleep(10 * 1000);
                MI_ISP_CUS3A_GetISPOutImageCount(u32IspDev, u32IspChn, &u32isp_out_image_count);
            } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
            IQSERVER_INFO("HDR raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

            thdr_raw_image.u32enable = 0;
            MI_ISP_CUS3A_CaptureHdrRawImage(u32IspDev, u32IspChn, &thdr_raw_image);

            if (thdr_raw_image.u32PixelDepth != 2)
            {
                if (thdr_raw_image.u32PixelDepth == 0)
                {
                    ePrecision = E_MI_SYS_DATA_PRECISION_8BPP;
                }
                else if (thdr_raw_image.u32PixelDepth == 1)
                {
                    ePrecision = E_MI_SYS_DATA_PRECISION_10BPP;
                }
                else if (thdr_raw_image.u32PixelDepth == 3)
                {
                    ePrecision = E_MI_SYS_DATA_PRECISION_12BPP;
                }

#ifdef CHIP_IFORD
                ConvertRawImageTo16Bits(pHdrVirAddr, pVirAddr, thdr_raw_image.u32image_width,
                                        thdr_raw_image.u32image_height, ePrecision, TRUE);
#else
                ConvertRawImageTo16Bits(pVirAddr, pVirAddr, thdr_raw_image.u32image_width,
                                        thdr_raw_image.u32image_height, ePrecision, TRUE);
#endif
            }
#ifdef CHIP_IFORD
            MI_IQSERVER_FreeDmaBuffer(hdrMiuAddr, pHdrVirAddr, u32BufferSize);
#endif
        }
        else
        {
            tisp_out_image.u32enable = 1;
            tisp_out_image.u32image_width = timage_resolution.u32image_width;
            tisp_out_image.u32image_height = timage_resolution.u32image_height;
            tisp_out_image.u64physical_address = miuAddr;
            tisp_out_image.u32Node = eNode;
            MI_ISP_CUS3A_EnableISPOutImage(u32IspDev, u32IspChn, &tisp_out_image);

            u32timeout = 100;
            do
            {
                usleep(10 * 1000);
                MI_ISP_CUS3A_GetISPOutImageCount(u32IspDev, u32IspChn, &u32isp_out_image_count);
            } while ((u32isp_out_image_count < 2) && (--u32timeout > 0));
            IQSERVER_INFO("sensor raw image count:%d, time:%d ms.\n", u32isp_out_image_count, (100 - u32timeout) * 10);

            tisp_out_image.u32enable = 0;
            MI_ISP_CUS3A_EnableISPOutImage(u32IspDev, u32IspChn, &tisp_out_image);
        }

        pGetBuf->u32Type = E_MI_IQSERVER_BUFF_RAW_STREAM;
        if (pGetBuf->stBuffArray.pVirAddr == NULL)
        {
            pGetBuf->stBuffArray.u64Handle = miuAddr;
            pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_MMA;
            pGetBuf->stBuffArray.u32ContentSize = u32BufferSize;
            pGetBuf->stBuffArray.pVirAddr = pVirAddr;
        }
        else
        {
            p = (MI_IQSERVER_BuffArray_t *)malloc(sizeof(MI_IQSERVER_BuffArray_t));
            if (p == NULL)
            {
                IQSERVER_ERR("malloc size:%zu buff failed\n", sizeof(MI_IQSERVER_BuffArray_t));
                MI_IQSERVER_FreeDmaBuffer(miuAddr, pVirAddr, u32BufferSize);
                break;
            }

            memset(p, 0, sizeof(MI_IQSERVER_BuffArray_t));
            p->u64Handle = miuAddr;
            p->u32MemType = E_MI_IQSERVER_MEM_MMA;
            p->u32ContentSize = u32BufferSize;
            p->pVirAddr = pVirAddr;
            ptail->next = p;
            p->back = ptail;
            ptail = p;
        }

        pGetBuf->u32Size += u32BufferSize;
        u32FrameCount++;
        if (u32MaxFrameCount && u32FrameCount >= u32MaxFrameCount)
        {
            stImageInfo.u32Width = timage_resolution.u32image_width;
            stImageInfo.u32Height = timage_resolution.u32image_height;
            stImageInfo.u32Count = u32FrameCount;
            IQSERVER_SET_HDR(stImageInfo, hdrMode, IQSERVER_STREAM_HDR_MASK);
            stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
            stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW_STREAM;
            stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_REALTIME;
            stImageInfo.u32PixelPrecision = 0;
            MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
            break;
        }
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetRawStreamCommon(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                      MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_U32 i = 0;
    MI_S32 index = -1;
    MI_S32 ret = 0;
    MI_U32 u32VifChn = 0;
    MI_U32 u32ExposureMode = 0;
    MI_U32 u32RawCount = 0;
    MI_U8 u8PadCount = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_IQSERVER_VifDevStatus_t stVifDevStatus;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifDevStatus, 0, sizeof(MI_IQSERVER_VifDevStatus_t));

    stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDestChnPort.u32DevId = u32IspDev;
    stDestChnPort.u32ChnId = u32IspChn;

    ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("get isp module bind type error:%0x!\n", ret);
        return ret;
    }

#ifdef CHIP_IFORD
    stVifDevStatus.u32Num = 1;
    u8PadCount = MI_IQSERVER_MultiPlaneGetVif(u32SensorPad, &stVifDevStatus.stVifInfo[0].u32VifDev,
                                              &stVifDevStatus.stVifInfo[0].u32VifGroupId);
#else
    u8PadCount = MI_IQSERVER_MultiPlaneGetVif(u32SensorPad, &stVifDevStatus);
#endif
    if (u8PadCount == 0)
    {
        IQSERVER_ERR("vif device not enable \n");
        return ret;
    }

    for (i = 0; i < stVifDevStatus.u32Num; i++)
    {
        if (stSrcChnPort.u32DevId == stVifDevStatus.stVifInfo[i].u32VifDev)
        {
            index = i;
            break;
        }
    }

#ifdef CHIP_IFORD
    if (u8PadCount > 1)
    {
        index = 0;
    }

#endif
    if (index < 0)
    {
        IQSERVER_ERR("vif device not match \n");
        return ret;
    }

    u32VifChn = stSrcChnPort.u32ChnId;
    u32RawCount = MI_IQSERVER_GetRawCount();
    IQSERVER_INFO("isp input port bindType is %d, source mod is %d, dev is %d, channel is %d\n", bindType,
                  stSrcChnPort.eModId, stSrcChnPort.u32DevId, stSrcChnPort.u32ChnId);

    if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        u32ExposureMode = MI_IQSERVER_GetExposureMode();
        ret = MI_IQSERVER_GetSensorRawStreamByWDMA(u32SensorPad, u32IspDev, u32IspChn, u32ExposureMode, u32RawCount,
                                                   pGetBuf);
    }
    else
    {
        ret = MI_IQSERVER_GetSensorRawStream(stVifDevStatus.stVifInfo[index].u32VifDev, u32VifChn,
                                             stVifDevStatus.stVifInfo[index].u32VifGroupId, u32RawCount, pGetBuf);
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetPicture(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                              MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_U32 u32SensorPad = 0;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_U8 *pCmdData = (MI_U8 *)pCmdBuf->stBuffArray.pBufAddr;
    MI_U32 CmdLength = u32CmdLen;

    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    if (NULL == pCmdData || CmdLength < 8 || NULL == pGetBuf->stBuffArray.pBufAddr)
    {
        return -1;
    }

    if (pCmdData[0] > CAMERA_MODE_ENC_JPEG)
    {
        IQSERVER_ERR("Error parameter mode failed \n");
        return -1;
    }

    u32SensorPad = MI_IQSERVER_GetSensorPad();
    MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);

    if (pCmdData[0] == CAMERA_MODE_ISP_RAW)
    {
        ret = MI_IQSERVER_GetRawDataCommon(u32SensorPad, u32IspDev, u32IspChn, pGetBuf);
    }
    else if (pCmdData[0] == CAMERA_MODE_ISP_RAW_STRM)
    {
        ret = MI_IQSERVER_GetRawStreamCommon(u32SensorPad, u32IspDev, u32IspChn, pGetBuf);
    }
    else if (pCmdData[0] == CAMERA_MODE_ENC_JPEG)
    {
        ret = MI_IQSERVER_GetJpeg(u32IspDev, u32IspChn, pGetBuf);
    }
    else if (pCmdData[0] == CAMERA_MODE_SCL_OUT)
    {
        MI_IQSERVER_ModInfo_t stSclModInfo;

        MI_IQSERVER_GetSclModInfo(&stSclModInfo);
        ret = MI_IQSERVER_GetSCLOutput(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port, pGetBuf);
    }
    else if (pCmdData[0] == CAMERA_MODE_ISP_OUT)
    {
        ret = MI_IQSERVER_GetISPOutput(u32SensorPad, u32IspDev, u32IspChn, 1, pGetBuf);
    }

    return ret;
}
