#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>

#include "mi_sys.h"
#include "mi_vif.h"
#include "mi_isp.h"
#include "mi_isp_cus3a_api.h"
#include "mi_scl.h"
#include "mi_venc.h"

#include "iqserver_type.h"
#include "iqserver_common.h"
#include "iqserver_picture.h"

#define IQSERVER_ALIGN_UP(val, alignment) ((((val) + (alignment)-1) / (alignment)) * (alignment))
#define IQSERVER_JPEG_DEV 8
#define IQSERVER_JPEG_CHN 7
#define IQSERVER_VENC_DEV_NUM 10
#define IQSERVER_VENC_CHN_NUM 8
#define IQSERVER_LDC_CHN_NUM 16
#define IQSERVER_SCL_DEV_NUM 3
#define IQSERVER_SCL_CHN_NUM 16
#define IQSERVER_SCL_PORT_NUM 3

MI_S32 MI_SYS_GetChnOutputPortDepth(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth,
                                    MI_U32 *pu32BufQueueDepth);

static MI_S32 g_ispPort1Enable = -1;

static void _MI_IQSERVER_Convert12BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize,
                                  unsigned long *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[0] << 4) + (pInbuf[1] << 12);
    pOutbuf[1] = (pInbuf[1] & 0xF0) + (pInbuf[2] << 8);
    pOutbuf[2] = (pInbuf[3] << 4) + (pInbuf[4] << 12);
    pOutbuf[3] = (pInbuf[4] & 0xF0) + (pInbuf[5] << 8);
    *pu32InSize = 6;
    *pu32OutSize = 4;
}

static void _MI_IQSERVER_Convert10BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize,
                                  unsigned long *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[0] << 6) + (pInbuf[1] << 14);
    pOutbuf[1] = ((pInbuf[1] & 0xFC) << 4) + (pInbuf[2] << 12);
    pOutbuf[2] = ((pInbuf[2] & 0xF0) << 2) + (pInbuf[3] << 10);
    pOutbuf[3] = (pInbuf[3] & 0xC0) + (pInbuf[4] << 8);
    *pu32InSize = 5;
    *pu32OutSize = 4;
}

static void _MI_IQSERVER_Convert8BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize,
                                 unsigned long *pu32OutSize)
{
    pOutbuf[0] = pInbuf[0] << 8;
    pOutbuf[1] = pInbuf[1] << 8;
    pOutbuf[2] = pInbuf[2] << 8;
    pOutbuf[3] = pInbuf[3] << 8;
    *pu32InSize = 4;
    *pu32OutSize = 4;
}

static void _MI_IQSERVER_ConvertOneLineTo16Bits(unsigned char *pbufin, unsigned short *pbufout, unsigned long ulinbufsize,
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
            _MI_IQSERVER_Convert12BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 10)
        {
            _MI_IQSERVER_Convert10BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 8)
        {
            _MI_IQSERVER_Convert8BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else
        {
            IQSERVER_ERR("unsupport bit width:%hu\n", usbitwidth);
            return;
        }

        pbufin += u32InSize;
        pbufout += u32OutSize;
        InCnt += u32InSize;
        OutCnt += u32OutSize;
    }
}

void MI_IQSERVER_ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned short u16Width, unsigned short u16Height,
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
        _MI_IQSERVER_ConvertOneLineTo16Bits(pbufin, pbufout, buf_size_in, buf_size_out, bitwidth);
        pbufin += bReverse ? -buf_size_in : buf_size_in;
        pbufout += bReverse ? -buf_size_out : buf_size_out;
    }
}

static MI_S32 _MI_IQSERVER_GetVencJpegDevIsRealtimeModeBind(void)
{
    MI_U8 i = 0;
    MI_S32 ret = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType;

    for (i = 0; i < IQSERVER_VENC_CHN_NUM; i++)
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

static MI_S32 _MI_IQSERVER_GetSclPortBindType(MI_U32 nSclDev, MI_U32 nSclChn, MI_U32 nSclPort,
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
        if (nDev != 0 && nDev != IQSERVER_JPEG_DEV && nDev != 9)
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

static MI_S32 _MI_IQSERVER_GetSclPort(MI_U32 nSclDev, MI_U32 nSclChn, MI_U32 *nSclPort,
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
            bindType = _MI_IQSERVER_GetSclPortBindType(nSclDev, nSclChn, i, pVencModInfo);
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
        IQSERVER_INFO("jpeg scl port is %u\n", i);
        return E_MI_IQSERVER_IDLE_SCL_PORT;
    }

    return -1;
}

static void _MI_IQSERVER_EnableScl(MI_U32 sclDevId, MI_U32 sclChn, MI_U32 sclPort, MI_IQSERVER_PictureType_e type)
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
        IQSERVER_INFO("Scl Port %u is not enable!\n", sclPort);
        stSclOutputParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        stSclOutputParam.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        stSclOutputParam.bMirror = FALSE;
        stSclOutputParam.bFlip = FALSE;

        u32SendorPad = MI_IQSERVER_GetSensorPad();
        if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(u32SendorPad, &u32VifDevId, NULL))
        {
            IQSERVER_ERR("can't get vif device by %u sensorpad.\n", u32SendorPad);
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

static MI_S32 _MI_IQSERVER_JudgeISPBindVenc(MI_U32 nIspDev, MI_U32 nIspChn, MI_IQSERVER_ModInfo_t *pVencModInfo,
                                            MI_U32 *pIspPort)
{
    MI_S32 ret = 0;
    MI_U32 nDev = 0;
    MI_U32 nChn = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    for (nDev = 0; nDev <= IQSERVER_JPEG_DEV; nDev++)
    {
        if (nDev != 0 && nDev != IQSERVER_JPEG_DEV)
        {
            continue;
        }

        for (nChn = 0; nChn < IQSERVER_VENC_CHN_NUM; nChn++)
        {
            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_VENC;
            stDestChnPort.u32DevId = nDev;
            stDestChnPort.u32ChnId = nChn;
            stDestChnPort.u32PortId = 0;
            ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
            if (ret == MI_SUCCESS && stSrcChnPort.eModId == E_MI_MODULE_ID_ISP && stSrcChnPort.u32DevId == nIspDev
                && stSrcChnPort.u32ChnId == nIspChn)
            {
                pVencModInfo->u32Dev = stDestChnPort.u32DevId;
                pVencModInfo->u32Chn = stDestChnPort.u32ChnId;
                *pIspPort = stSrcChnPort.u32PortId;
                IQSERVER_INFO("isp bind venc device is %u, channel is %u\n", pVencModInfo->u32Dev,
                              pVencModInfo->u32Chn);
                return 1;
            }
        }
    }

    return 0;
}

static MI_S32 _MI_IQSERVER_JudgeISPBindLdc(MI_U32 nIspDev, MI_U32 nIspChn, MI_IQSERVER_ModInfo_t *pLdcModInfo)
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
                IQSERVER_INFO("isp bind ldc device is %u, channel is %u\n", pLdcModInfo->u32Dev, pLdcModInfo->u32Chn);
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

static MI_S32 _MI_IQSERVER_GetSclModInfoByIsp(MI_U32 nIspDev, MI_U32 nIspChn, MI_IQSERVER_ModInfo_t *pSclModInfo,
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
    if (_MI_IQSERVER_JudgeISPBindLdc(nIspDev, nIspChn, &stLdcModInfo))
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
                IQSERVER_INFO("bind scl device is %u, channel is %u\n", pSclModInfo->u32Dev, pSclModInfo->u32Chn);
                ret = _MI_IQSERVER_GetSclPort(pSclModInfo->u32Dev, pSclModInfo->u32Chn, &pSclModInfo->u32Port,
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

MI_S32 MI_IQSERVER_GetHdrImageCount(MI_U32 u32HDRExposureMask)
{
    MI_S32 s32Count = 0;
    MI_U32 i = 0;

    for (i = 0; i < 5; i++)
    {
        if (u32HDRExposureMask & (1 << i))
        {
            s32Count++;
        }
    }

    return s32Count ? s32Count : 2;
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
                pImageInfo->u32Height =
                    pImageInfo->u32Height / MI_IQSERVER_GetHdrImageCount(pImageInfo->u32HDRExposureMask);
            }
            IQSERVER_INFO("width:%u, height:%u, hdr:%u, count:%u\n", pImageInfo->u32Width, pImageInfo->u32Height,
                          pImageInfo->u32HdrMode, pImageInfo->u32Count);
            ret = 0;
            break;
        default:
            break;
    }

    return ret;
}

static MI_U32 _MI_IQSERVER_TransferCompressType(MI_U32 u32SysCompress)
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
            IQSERVER_WARN("compress mode %u not support.\n", u32SysCompress);
            break;
    }

    return u32CompressMode;
}

static MI_S32 _MI_IQSERVER_JudgeSysBuffer(MI_SYS_BUF_HANDLE hHandle, MI_SYS_BufInfo_t *pBufInfo)
{
    if (!hHandle)
    {
        IQSERVER_ERR("output port buffer handle NULL.\n");
        return -1;
    }
    else if (NULL == pBufInfo->stFrameData.pVirAddr[0])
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

static MI_S32 _MI_IQSERVER_GetSensorRawData_ByWDMA(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32ExposureType,
                                                   MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_PHY miuAddr[2] = {0, 0};
    MI_PHY physAddr[2] = {0, 0};
    void *pVirAddr = NULL;
    void *pHdrAddr = NULL;
    MI_U32 u32BufferSize = 0;
    MI_U32 hdrMode = 0;
    MI_U8 u8HDRExposureMask = 0;
    MI_U8 u8HDRFusionType = 0;
    CameraRawStoreNode_e eNode = eRawStoreNode_P0TAIL;
    CusISPOutImage_t tispOutImage;
    CusHdrRawImage_t thdrRawImage;
    CusImageResolution_t timageResolution;
    MI_IQSERVER_ImageInfo_t stImageInfo;

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return MI_ERR_IQSERVER_NULL_PTR;
    }

    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    hdrMode = MI_IQSERVER_GetHdrMode(&u8HDRExposureMask, &u8HDRFusionType);
    IQSERVER_INFO("hdr:%u\n", hdrMode);
    if (hdrMode && u32ExposureType != 0)
    {
        eNode = eRawStoreNode_P1HEAD;
    }

    IQSERVER_INFO("hdr:%u\n", hdrMode);
    if (hdrMode)
    {
        u32ExposureType ^= 1;
        MI_IQSERVER_SetExposureMode(u32ExposureType);
    }

    memset(&timageResolution, 0, sizeof(CusImageResolution_t));
    timageResolution.u32Node = eNode;
    MI_ISP_CUS3A_GetImageResolution(u32IspDev, u32IspChn, &timageResolution);
    timageResolution.u32image_width = IQSERVER_ALIGN_UP(timageResolution.u32image_width, 4);
    IQSERVER_INFO("Image width=%u, height=%u, depth=%u\n", timageResolution.u32image_width,
                  timageResolution.u32image_height, timageResolution.u32PixelDepth);

    u32BufferSize = IQSERVER_ALIGN_UP(timageResolution.u32image_width, 8) * timageResolution.u32image_height * 2;
    IQSERVER_INFO("BUFFER SIZE %u \n", u32BufferSize);
    if (u32BufferSize == 0)
    {
        IQSERVER_ERR("Error! Buffer size is 0.\n");
        return MI_ERR_IQSERVER_NOBUF;
    }

    pVirAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &physAddr[0], &miuAddr[0], FALSE);
    if (pVirAddr == NULL)
    {
        IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
        return MI_ERR_IQSERVER_NOMEM;
    }

    if (eNode == eRawStoreNode_P1HEAD)
    {
        pHdrAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &physAddr[1], &miuAddr[1], FALSE);
        if (pHdrAddr == NULL)
        {
            IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
            MI_IQSERVER_FreeDmaBuffer(miuAddr[0], pVirAddr, u32BufferSize);
            return MI_ERR_IQSERVER_NOMEM;
        }

        memset(&thdrRawImage, 0, sizeof(CusHdrRawImage_t));
        thdrRawImage.u64physical_address[1] = miuAddr[1];
        thdrRawImage.u16NodeMask = 1 << eRawStoreNode_P1HEAD;
        MI_ISP_CUS3A_CaptureHdrRawImage(u32IspDev, u32IspChn, &thdrRawImage);

        if (timageResolution.u32PixelDepth != E_MI_SYS_DATA_PRECISION_16BPP)
        {
            MI_IQSERVER_ConvertRawImageTo16Bits(pHdrAddr, pVirAddr, timageResolution.u32image_width,
                                                timageResolution.u32image_height, timageResolution.u32PixelDepth,
                                                TRUE);
        }
        MI_IQSERVER_FreeDmaBuffer(miuAddr[1], pHdrAddr, u32BufferSize);
    }
    else
    {
        tispOutImage.u32enable = 1;
        tispOutImage.u32image_width = timageResolution.u32image_width;
        tispOutImage.u32image_height = timageResolution.u32image_height;
        tispOutImage.u64physical_address = physAddr[0];
        tispOutImage.u32Node = eRawStoreNode_P0TAIL;
        MI_ISP_CUS3A_EnableISPOutImage(u32IspDev, u32IspChn, &tispOutImage);
    }

    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_RAW;
    pGetBuf->u32Size = u32BufferSize;
    pGetBuf->stBuffArray.pVirAddr = pVirAddr;
    pGetBuf->stBuffArray.u32ContentSize = u32BufferSize;
    pGetBuf->stBuffArray.u64Handle = miuAddr[0];
    pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_MMA;

    stImageInfo.u32Width = timageResolution.u32image_width;
    stImageInfo.u32Height = timageResolution.u32image_height;
    stImageInfo.u32Count = 1;
    stImageInfo.u32HdrMode = hdrMode;
    stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
    stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW;
    stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_REALTIME;
    if (hdrMode)
    {
        stImageInfo.u32HDRExposureMask = u8HDRExposureMask;
    }
    MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);

    return MI_SUCCESS;
}

static MI_S32 _MI_IQSERVER_GetMultiPlaneIndex(MI_U32 u32SensorPad)
{
    MI_U32 i = 0;
    MI_U32 j = 0;

    for (i = 0; i < IQSERVER_VIF_INFO_NUM; i++)
    {
        for (j = 0; j < g_stVifInfo[i].u32PadCount; j++)
        {
            if (g_stVifInfo[i].stPadID[j] == u32SensorPad)
            {
                return j;
            }
        }
    }

    return -1;
}

static MI_S32 _MI_IQSERVER_GetMultiPlaneRaw(MI_SYS_FrameDataMultiPlane_t *pFrameDataMultiPlane,
                                            MI_IQSERVER_Buff_t *pGetBuf, MI_U32 *u32CompressType)
{
    MI_U32 u32SensorPad = MI_IQSERVER_GetSensorPad();
    MI_S32 s32Index = _MI_IQSERVER_GetMultiPlaneIndex(u32SensorPad);
    MI_SYS_FrameDataSubPlane_t *pSubPlane = NULL;

    IQSERVER_INFO("sensorpad %u data in %d multiplane.\n", u32SensorPad, s32Index);
    if (s32Index < 0 || s32Index >= pFrameDataMultiPlane->u8SubPlaneNum)
    {
        IQSERVER_ERR("multiplane index exceed.\n");
        return -1;
    }

    pSubPlane = &pFrameDataMultiPlane->stSubPlanes[s32Index];
    if (NULL == pSubPlane->pVirAddr[0])
    {
        IQSERVER_ERR("multiplane buffer is null.\n");
        return -1;
    }

    *u32CompressType = _MI_IQSERVER_TransferCompressType(pSubPlane->eCompressMode);
    pGetBuf->u32Size = pSubPlane->u32BufSize;
    pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
    pGetBuf->stBuffArray.u32ContentSize = pSubPlane->u32BufSize;
    pGetBuf->stBuffArray.stPictureInfo.u32Width = pSubPlane->u16Width;
    pGetBuf->stBuffArray.stPictureInfo.u32Height = pSubPlane->u16Height;
    pGetBuf->stBuffArray.pVirAddr = pSubPlane->pVirAddr[0];
    IQSERVER_INFO("compress mode %u \n", *u32CompressType);

    return 0;
}

static MI_S32 _MI_IQSERVER_GetSensorRawData(MI_U32 u32VifDev, MI_U32 u32VifChn, MI_U32 u32GroupID,
                                           MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_S32 errCode = 0;
    MI_U32 u32HdrMode = 0;
    MI_U32 u32TryTimes = 70;
    MI_U32 u32BayerId = 0;
    MI_U32 u32PixelPrecision = 0;
    MI_U32 u32CompressType = 0;
    MI_U32 u32UserFrameDepth = 0;
    MI_U32 u32BufQueueDepth = 0;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle = 0;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_VIF_OutputPortAttr_t stVifPortAttr;

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return -1;
    }

    IQSERVER_INFO("get raw vif device is %u, channel is %u\n", u32VifDev, u32VifChn);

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
    IQSERVER_INFO("vif out pixel format is %d, pixelprecision is %u\n", stVifPortAttr.ePixFormat, u32PixelPrecision);

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = u32VifDev;
    stChnPort.u32ChnId = u32VifChn;
    MI_SYS_GetChnOutputPortDepth(0, &stChnPort, &u32UserFrameDepth, &u32BufQueueDepth);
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
                    != _MI_IQSERVER_GetMultiPlaneRaw(&stBufInfo.stFrameDataMultiPlane, pGetBuf, &u32CompressType))
                {
                    goto exit_and_put;
                }
            }
            else
            {
                if (MI_SUCCESS != _MI_IQSERVER_JudgeSysBuffer(hHandle, &stBufInfo))
                {
                    goto exit_and_put;
                }

                u32CompressType = _MI_IQSERVER_TransferCompressType(stBufInfo.stFrameData.eCompressMode);
                IQSERVER_INFO("compress mode %d\n", stBufInfo.stFrameData.eCompressMode);
                pGetBuf->stBuffArray.stPictureInfo.u32Width = stBufInfo.stFrameData.u16Width;
                pGetBuf->stBuffArray.stPictureInfo.u32Height = stBufInfo.stFrameData.u16Height;
                pGetBuf->u32Size = stBufInfo.stFrameData.u32BufSize;
                pGetBuf->stBuffArray.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                pGetBuf->stBuffArray.pVirAddr = stBufInfo.stFrameData.pVirAddr[0];
            }

            IQSERVER_INFO("sys buffer handler is %llu\n", (unsigned long long)hHandle);
            pGetBuf->stBuffArray.u64Handle = hHandle;
            pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
            stImageInfo.u32Width = pGetBuf->stBuffArray.stPictureInfo.u32Width;
            stImageInfo.u32Height = pGetBuf->stBuffArray.stPictureInfo.u32Height;
            stImageInfo.u32Count = 1;
            stImageInfo.u32HdrMode = u32HdrMode;
            stImageInfo.u32CompressType = u32CompressType;
            stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW;
            stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            stImageInfo.u32PixelPrecision = u32PixelPrecision;
            if (stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                stImageInfo.u32HDRExposureMask = stGroupAttr.u8HDRExposureMask;
            }
            MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
            IQSERVER_INFO("size:%u, width:%u, height:%u\n", pGetBuf->u32Size, stImageInfo.u32Width,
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

    goto exit_and_restore;

exit_and_put:
    ret = -1;
    if (hHandle)
    {
        MI_SYS_ChnOutputPortPutBuf(hHandle);
    }
exit_and_restore:
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32UserFrameDepth, u32BufQueueDepth);

    return ret;
}

MI_S32 MI_IQSERVER_GetRawDataCommon(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                    MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = 0;
    MI_U32 u32VifDev = 0;
    MI_U32 u32VifGroupId = 0;
    MI_U32 u32VifChn = 0;
    MI_U32 u32ExposureMode = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDestChnPort.u32DevId = u32IspDev;
    stDestChnPort.u32ChnId = u32IspChn;

    ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("get isp module bind type error:%0x!\n", ret);
        return ret;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(u32SensorPad, &u32VifDev, &u32VifGroupId))
    {
        IQSERVER_ERR("vif device not enable \n");
        return ret;
    }

    if (stSrcChnPort.u32DevId != u32VifDev)
    {
        IQSERVER_ERR("vif device not match \n");
        return ret;
    }

    u32VifChn = stSrcChnPort.u32ChnId;
    IQSERVER_INFO("isp input port bindType is %d, source mod is %d, dev is %u, channel is %u\n", bindType,
                  stSrcChnPort.eModId, stSrcChnPort.u32DevId, stSrcChnPort.u32ChnId);

    if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        u32ExposureMode = MI_IQSERVER_GetExposureMode();
        ret = _MI_IQSERVER_GetSensorRawData_ByWDMA(u32IspDev, u32IspChn, u32ExposureMode, pGetBuf);
    }
    else
    {
        ret = _MI_IQSERVER_GetSensorRawData(u32VifDev, u32VifChn, u32VifGroupId, pGetBuf);
    }

    return ret;
}

static MI_S32 _MI_IQSERVER_EnableIspOutput(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32Port)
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
        IQSERVER_ERR("get isp dev %u, chn %u, port %u param fail.\n", u32IspDev, u32IspChn, u32Port);
        return ret;
    }

    ePixFormat = stIspOutputParam.ePixelFormat;
    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(u32SensorPad, &u32VifDev, NULL))
    {
        IQSERVER_ERR("can't get vif device by %u sensorpad.\n", u32SensorPad);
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

    if (g_ispPort1Enable == -1)
    {
        if (stIspOutputParam.stCropRect.u16Width && stIspOutputParam.stCropRect.u16Height)
        {
            g_ispPort1Enable = 1;
        }
        else
        {
            g_ispPort1Enable = 0;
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
    MI_U32 u32UserFrameDepth = 0;
    MI_U32 u32BufQueueDepth = 0;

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

    ret = _MI_IQSERVER_EnableIspOutput(u32SensorPad, u32IspDev, u32IspChn, u32Port);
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

    MI_SYS_GetChnOutputPortDepth(0, &stChnPort, &u32UserFrameDepth, &u32BufQueueDepth);
    if (g_ispPort1Enable == 0)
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
                ret = _MI_IQSERVER_JudgeSysBuffer(handle, &stBufInfo);
                if (MI_SUCCESS == ret)
                {
                    pGetBuf->u32Type = E_MI_IQSERVER_BUFF_ISP_OUT;
                    pGetBuf->stBuffArray.u64Handle = handle;
                    pGetBuf->stBuffArray.u32MemType = E_MI_IQSERVER_MEM_SYS;
                    pGetBuf->u32Size = stBufInfo.stFrameData.u32BufSize;
                    pGetBuf->stBuffArray.u32ContentSize = stBufInfo.stFrameData.u32BufSize;
                    pGetBuf->stBuffArray.pVirAddr = stBufInfo.stFrameData.pVirAddr[0];
                    IQSERVER_INFO("isp output size is %u\n", stBufInfo.stFrameData.u32BufSize);

                    stImageInfo.u32Width = stBufInfo.stFrameData.u16Width;
                    stImageInfo.u32Height = stBufInfo.stFrameData.u16Height;
                    stImageInfo.u32Count = 1;
                    stImageInfo.u32HdrMode = 0;
                    stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
                    stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_ISP_OUT;
                    stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                    MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
                }
                else if (handle)
                {
                    MI_SYS_ChnOutputPortPutBuf(handle);
                }
                break;
            }
        }
    }

    MI_SYS_CloseFd(s32Fd);
exit_and_disable:
    if (g_ispPort1Enable == 0)
    {
        MI_ISP_DisableOutputPort(u32IspDev, u32IspChn, u32Port);
    }
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32UserFrameDepth, u32BufQueueDepth);
    IQSERVER_INFO("ret is %0x, TryTimes is %u\n", ret, u32TryTimes);

    return ret;
}

static void _MI_IQSERVER_SetJpegAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_InitParam_t *pstInitParam, MI_U32 u32Width,
                                     MI_U32 u32Height)
{
    pstChnAttr->stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
    pstChnAttr->stVeAttr.stAttrJpeg.u32PicWidth = u32Width;
    pstChnAttr->stVeAttr.stAttrJpeg.u32PicHeight = u32Height;
    pstChnAttr->stVeAttr.stAttrJpeg.u32MaxPicWidth = u32Width;
    pstChnAttr->stVeAttr.stAttrJpeg.u32MaxPicHeight = u32Height;
    pstChnAttr->stVeAttr.stAttrJpeg.bByFrame = TRUE;
    pstChnAttr->stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
    pstChnAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = 30;
    pstChnAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
    pstChnAttr->stRcAttr.stAttrMjpegFixQp.u32Qfactor = 90;

    pstInitParam->u32MaxWidth = u32Width;
    pstInitParam->u32MaxHeight = u32Height;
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
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stVencChnPort;
    MI_VENC_InitParam_t stInitParam;
    MI_IQSERVER_ImageInfo_t stImageInfo;
    MI_SCL_OutPortParam_t stSclOutputParam;
    MI_ISP_OutPortParam_t stIspOutputParam;
    MI_U32 u32IspPort = 0;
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
    memset(&stIspOutputParam, 0, sizeof(MI_ISP_OutPortParam_t));
    memset(&stInitParam, 0, sizeof(MI_VENC_InitParam_t));
    memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVencChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return -1;
    }

    if (_MI_IQSERVER_JudgeISPBindVenc(u32IspDev, u32IspChn, &stVencModInfo, &u32IspPort))
    {
        if (_MI_IQSERVER_GetVencJpegDevIsRealtimeModeBind() == 1)
        {
            IQSERVER_ERR("jpeg venc deivcie is already realtime mode bind!\n");
            return -1;
        }

        MI_VENC_GetChnAttr(stVencModInfo.u32Dev, stVencModInfo.u32Chn, &stChnAttr);
        if (stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
        {
            s32Type = E_MI_IQSERVER_EXIST_JPEG;
            u32VencDevId = stVencModInfo.u32Dev;
            u32VencChn = stVencModInfo.u32Chn;
        }
        else
        {
            memset(&stChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
            MI_ISP_GetOutputPortParam(u32IspDev, u32IspChn, u32IspPort, &stIspOutputParam);
            _MI_IQSERVER_SetJpegAttr(&stChnAttr, &stInitParam, stIspOutputParam.stCropRect.u16Width,
                                     stIspOutputParam.stCropRect.u16Height);
            IQSERVER_INFO("isp bind venc width:%u, height:%u\n", stIspOutputParam.stCropRect.u16Width,
                          stIspOutputParam.stCropRect.u16Height);
            ret = MI_VENC_CreateDev(u32VencDevId, &stInitParam);
            if (ret != MI_SUCCESS)
            {
                IQSERVER_ERR("create jpeg device failed:0x%x\n", ret);
                return ret;
            }

            ret = MI_VENC_CreateChn(u32VencDevId, u32VencChn, &stChnAttr);
            if (ret != MI_SUCCESS)
            {
                IQSERVER_ERR("jpeg failed:0x%x\n", ret);
                goto exit_and_destroy_dev;
            }

            stSrcChnPort.eModId = E_MI_MODULE_ID_ISP;
            stSrcChnPort.u32DevId = u32IspDev;
            stSrcChnPort.u32ChnId = u32IspChn;
            stSrcChnPort.u32PortId = 1;
            stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
            stVencChnPort.u32DevId = u32VencDevId;
            stVencChnPort.u32ChnId = u32VencChn;
            stVencChnPort.u32PortId = 0;
            IQSERVER_INFO("Isp device %u,chn %u,port %u Bind Venc device %u,chn %u\n", stSrcChnPort.u32DevId,
                          stSrcChnPort.u32ChnId, stSrcChnPort.u32PortId, stVencChnPort.u32DevId,
                          stVencChnPort.u32ChnId);
            ret = MI_SYS_BindChnPort(0, &stSrcChnPort, &stVencChnPort, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
            if (ret != MI_SUCCESS)
            {
                IQSERVER_ERR("bind isp port to jpeg failed:0x%x\n", ret);
                goto exit_and_destroy;
            }

            ret = MI_VENC_StartRecvPic(u32VencDevId, u32VencChn);
            if (ret != MI_SUCCESS)
            {
                IQSERVER_ERR("start jpeg failed:0x%x\n", ret);
                goto exit_and_unbind;
            }
        }
    }
    else
    {
        s32Type = _MI_IQSERVER_GetSclModInfoByIsp(u32IspDev, u32IspChn, &stSclModInfo, &stVencModInfo);
        if (s32Type < 0)
        {
            return -1;
        }

        MI_IQSERVER_SetSclModInfo(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port);
        if (s32Type == E_MI_IQSERVER_IDLE_SCL_PORT)
        {
            MI_SCL_GetOutputPortParam(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port, &stSclOutputParam);
            if (stSclOutputParam.stSCLOutputSize.u16Width && stSclOutputParam.stSCLOutputSize.u16Height)
            {
                nPortEnable = 1;
            }
            else
            {
                nPortEnable = 0;
            }

            _MI_IQSERVER_EnableScl(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port,
                                  E_MI_IQSERVER_PICTURE_JPEG);
            MI_SCL_GetOutputPortParam(stSclModInfo.u32Dev, stSclModInfo.u32Chn, stSclModInfo.u32Port, &stSclOutputParam);

            _MI_IQSERVER_SetJpegAttr(&stChnAttr, &stInitParam, stSclOutputParam.stSCLOutputSize.u16Width,
                                     stSclOutputParam.stSCLOutputSize.u16Height);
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

            stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
            stSrcChnPort.u32DevId = stSclModInfo.u32Dev;
            stSrcChnPort.u32ChnId = stSclModInfo.u32Chn;
            stSrcChnPort.u32PortId = stSclModInfo.u32Port;

            stVencChnPort.eModId = E_MI_MODULE_ID_VENC;
            stVencChnPort.u32DevId = u32VencDevId;
            stVencChnPort.u32ChnId = u32VencChn;
            stVencChnPort.u32PortId = 0;

            ret = MI_SYS_BindChnPort(0, &stSrcChnPort, &stVencChnPort, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
            if (ret != MI_SUCCESS)
            {
                IQSERVER_ERR("bind scl port:%u to jpeg failed:0x%x\n", stSclModInfo.u32Port, ret);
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
    }

    IQSERVER_INFO("venc device is %u, channel is %u\n", u32VencDevId, u32VencChn);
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
            IQSERVER_INFO("jpeg fd timeout retry is %u\n", nTimeoutRetry);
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
                IQSERVER_ERR("jpeg pack count %u not support\n", stStat.u32CurPacks);
                ret = -1;
                goto exit_and_close;
            }

            memset(stPack, 0, sizeof(stPack));
            stStream.pstPack = stPack;
            stStream.u32PackCount = stStat.u32CurPacks;
            ret = MI_VENC_GetStream(u32VencDevId, u32VencChn, &stStream, 40);
            if (MI_SUCCESS == ret)
            {
                MI_U32 i = 0;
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
                            memcpy((char *)pVirAddr + offset, stStream.pstPack[i].pu8Addr, stStream.pstPack[i].u32Len);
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
            IQSERVER_INFO("jpeg w:%u, h:%u\n", stImageInfo.u32Width, stImageInfo.u32Height);
        }
    }

exit_and_close:
    IQSERVER_INFO("ret is %0x, TryTimes is %u\n", ret, u32TryTimes);
    MI_VENC_CloseFd(u32VencDevId, u32VencChn);
    if (s32Type == E_MI_IQSERVER_EXIST_JPEG)
    {
        return ret;
    }
exit_and_stop:
    MI_VENC_StopRecvPic(u32VencDevId, u32VencChn);
exit_and_unbind:
    MI_SYS_UnBindChnPort(0, &stSrcChnPort, &stVencChnPort);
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
    MI_U32 u32UserFrameDepth = 0;
    MI_U32 u32BufQueueDepth = 0;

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

    u32BindType = _MI_IQSERVER_GetSclPortBindType(u32SclDev, u32SclChn, u32SclPort, NULL);
    if (u32BindType == E_MI_SYS_BIND_TYPE_REALTIME || u32BindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        IQSERVER_ERR("Scl Device %u, Channle %u, Port %u is Realtime or Ring.\n", u32SclDev, u32SclChn, u32SclPort);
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

    _MI_IQSERVER_EnableScl(u32SclDev, u32SclChn, u32SclPort, E_MI_IQSERVER_PICTURE_SCL);

    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = u32SclDev;
    stChnPort.u32ChnId = u32SclChn;
    stChnPort.u32PortId = u32SclPort;
    MI_SYS_GetChnOutputPortDepth(0, &stChnPort, &u32UserFrameDepth, &u32BufQueueDepth);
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
                ret = _MI_IQSERVER_JudgeSysBuffer(handle, &stBufInfo);
                if (MI_SUCCESS == ret)
                {
                    IQSERVER_INFO("Scl Output size:%u\n", stBufInfo.stFrameData.u32BufSize);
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
                else if (handle)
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
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32UserFrameDepth, u32BufQueueDepth);
    IQSERVER_INFO("ret is %0x, TryTimes is %u\n", ret, u32TryTimes);

    return ret;
}

static MI_S32 _MI_IQSERVER_GetMultiPlaneRawStream(MI_SYS_FrameDataMultiPlane_t *pFrameDataMultiPlane,
                                                  MI_U32 *u32CompressType, MI_IQSERVER_BuffArray_t *pAddr)
{
    MI_U32 u32SensorPad = MI_IQSERVER_GetSensorPad();
    MI_S32 s32Index = _MI_IQSERVER_GetMultiPlaneIndex(u32SensorPad);
    MI_SYS_FrameDataSubPlane_t *pSubPlane = NULL;

    IQSERVER_INFO("sensorpad %u data in %d multiplane.\n", u32SensorPad, s32Index);
    if (s32Index < 0 || s32Index >= pFrameDataMultiPlane->u8SubPlaneNum)
    {
        IQSERVER_ERR("multiplane index exceed.\n");
        return -1;
    }

    pSubPlane = &pFrameDataMultiPlane->stSubPlanes[s32Index];
    if (NULL == pSubPlane->pVirAddr[0])
    {
        IQSERVER_ERR("multiplane buffer is null.\n");
        return -1;
    }

    *u32CompressType = _MI_IQSERVER_TransferCompressType(pSubPlane->eCompressMode);
    pAddr->u32ContentSize = pSubPlane->u32BufSize;
    pAddr->stPictureInfo.u32Width = pSubPlane->u16Width;
    pAddr->stPictureInfo.u32Height = pSubPlane->u16Height;
    pAddr->pVirAddr = pSubPlane->pVirAddr[0];
    IQSERVER_INFO("compress mode %u \n", *u32CompressType);

    return 0;
}

static MI_S32 _MI_IQSERVER_GetSensorRawStream(MI_U32 u32VifDev, MI_U32 u32VifChn, MI_U32 u32GroupID, MI_U32 u32RawCount,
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
    MI_U32 u32UserFrameDepth = 0;
    MI_U32 u32BufQueueDepth = 0;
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
    IQSERVER_INFO("get raw vif device is %u, channel is %u\n", u32VifDev, u32VifChn);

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
    IQSERVER_INFO("vif out pixel format is %d, pixelprecision is %u, hdrMode:%d, stitchMask: %d\n",
                  stVifPortAttr.ePixFormat, u32PixelPrecision, hdrMode, stGroupAttr.u32GroupStitchMask);

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    stChnPort.eModId = E_MI_MODULE_ID_VIF;
    stChnPort.u32DevId = u32VifDev;
    stChnPort.u32ChnId = u32VifChn;

    MI_SYS_GetChnOutputPortDepth(0, &stChnPort, &u32UserFrameDepth, &u32BufQueueDepth);
    MI_IQSERVER_GetDepth(hdrMode, &u32UserDepth, &u32SysDepth);
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32UserDepth, u32SysDepth);
    IQSERVER_INFO("set vif depth to (%u,%u)\n", u32UserDepth, u32SysDepth);

    if (hdrMode)
    {
        u32MaxFrameCount = u32RawCount / MI_IQSERVER_GetHdrImageCount(stGroupAttr.u8HDRExposureMask);
    }
    IQSERVER_INFO("max frame count is %u\n", u32MaxFrameCount);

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
                    != _MI_IQSERVER_GetMultiPlaneRawStream(&stBufInfo.stFrameDataMultiPlane, &u32CompressType, p))
                {
                    if (hHandle)
                    {
                        MI_SYS_ChnOutputPortPutBuf(hHandle);
                    }
                    if (p != &pGetBuf->stBuffArray)
                    {
                        free(p);
                    }
                    IQSERVER_ERR("_MI_IQSERVER_GetMultiPlaneRawStream failed\n");
                    ret = -1;
                    break;
                }
            }
            else
            {
                if (MI_SUCCESS != _MI_IQSERVER_JudgeSysBuffer(hHandle, &stBufInfo))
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
                u32CompressType = _MI_IQSERVER_TransferCompressType(stBufInfo.stFrameData.eCompressMode);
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
                stImageInfo.u32HdrMode = hdrMode;
                stImageInfo.u32CompressType = u32CompressType;
                stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW_STREAM;
                stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                stImageInfo.u32PixelPrecision = u32PixelPrecision;
                stImageInfo.u32HDRExposureMask =
                    (stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF) ? stGroupAttr.u8HDRExposureMask : 0;
                MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
                ret = 0;
                goto exit_and_restore;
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

exit_and_restore:
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32UserFrameDepth, u32BufQueueDepth);

    return ret;
}

static MI_S32 _MI_IQSERVER_GetSensorRawStreamByWDMA(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32ExposureType,
                                                    MI_U32 u32RawCount, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_BOOL hdrMode = FALSE;
    MI_PHY miuAddr[2] = {0, 0};
    MI_PHY physAddr[2] = {0, 0};
    MI_U8 u8HDRExposureMask = 0;
    MI_U8 u8HDRFusionType = 0;
    MI_U32 u32BufferSize = 0;
    MI_U32 u32FrameCount = 0;
    void *pVirAddr = NULL;
    void *pHdrAddr = NULL;
    CusImageResolution_t timageResolution;
    CusISPOutImage_t tispOutImage;
    CusHdrRawImage_t thdrRawImage;
    CameraRawStoreNode_e eNode = eRawStoreNode_P0TAIL;
    MI_IQSERVER_BuffArray_t *ptail = NULL;
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_ImageInfo_t stImageInfo;

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
    {
        return MI_ERR_IQSERVER_NULL_PTR;
    }

    if (u32RawCount == 0)
    {
        IQSERVER_ERR("raw count is 0\n");
        return MI_ERR_IQSERVER_NOBUF;
    }

    hdrMode = MI_IQSERVER_GetHdrMode(&u8HDRExposureMask, &u8HDRFusionType);
    pGetBuf->u32Size = 0;
    ptail = &pGetBuf->stBuffArray;

    while (1)
    {
        memset(physAddr, 0, sizeof(physAddr));
        memset(miuAddr, 0, sizeof(miuAddr));

        eNode = eRawStoreNode_P0TAIL;
        if (hdrMode)
        {
            if (u32ExposureType != 0)
            {
                eNode = eRawStoreNode_P1HEAD;
            }
            u32ExposureType ^= 1;
        }

        IQSERVER_INFO("hdr:%d\n", hdrMode);
        if (hdrMode)
        {
            MI_IQSERVER_SetExposureMode(u32ExposureType);
        }

        memset(&timageResolution, 0, sizeof(CusImageResolution_t));
        timageResolution.u32Node = eNode;
        MI_ISP_CUS3A_GetImageResolution(u32IspDev, u32IspChn, &timageResolution);
        timageResolution.u32image_width = IQSERVER_ALIGN_UP(timageResolution.u32image_width, 4);
        IQSERVER_INFO("Image width=%u, height=%u, depth=%u\n", timageResolution.u32image_width,
                      timageResolution.u32image_height, timageResolution.u32PixelDepth);

        u32BufferSize = IQSERVER_ALIGN_UP(timageResolution.u32image_width, 8) * timageResolution.u32image_height * 2;
        IQSERVER_INFO("BUFFER SIZE %u \n", u32BufferSize);
        if (u32BufferSize == 0)
        {
            IQSERVER_ERR("Error! Buffer size is 0.\n");
            return MI_ERR_IQSERVER_NOBUF;
        }

        pVirAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &physAddr[0], &miuAddr[0], FALSE);
        if (pVirAddr == NULL)
        {
            IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
            return MI_ERR_IQSERVER_NOMEM;
        }

        if (eNode == eRawStoreNode_P1HEAD)
        {
            pHdrAddr = MI_IQSERVER_pAllocDmaBuffer(u32BufferSize, &physAddr[1], &miuAddr[1], FALSE);
            if (pHdrAddr == NULL)
            {
                IQSERVER_ERR("Error! Allocate buffer Error!!!\n");
                MI_IQSERVER_FreeDmaBuffer(miuAddr[0], pVirAddr, u32BufferSize);
                return MI_ERR_IQSERVER_NOMEM;
            }

            memset(&thdrRawImage, 0, sizeof(CusHdrRawImage_t));
            thdrRawImage.u64physical_address[1] = miuAddr[1];
            thdrRawImage.u16NodeMask = 1 << eRawStoreNode_P1HEAD;
            MI_ISP_CUS3A_CaptureHdrRawImage(u32IspDev, u32IspChn, &thdrRawImage);

            if (timageResolution.u32PixelDepth != E_MI_SYS_DATA_PRECISION_16BPP)
            {
                MI_IQSERVER_ConvertRawImageTo16Bits(pHdrAddr, pVirAddr, timageResolution.u32image_width,
                                                    timageResolution.u32image_height, timageResolution.u32PixelDepth,
                                                    TRUE);
            }
            MI_IQSERVER_FreeDmaBuffer(miuAddr[1], pHdrAddr, u32BufferSize);
        }
        else
        {
            tispOutImage.u32enable = 1;
            tispOutImage.u32image_width = timageResolution.u32image_width;
            tispOutImage.u32image_height = timageResolution.u32image_height;
            tispOutImage.u64physical_address = miuAddr[0];
            tispOutImage.u32Node = eRawStoreNode_P0TAIL;
            MI_ISP_CUS3A_EnableISPOutImage(u32IspDev, u32IspChn, &tispOutImage);
        }

        pGetBuf->u32Type = E_MI_IQSERVER_BUFF_RAW_STREAM;
        if (pGetBuf->stBuffArray.pVirAddr == NULL)
        {
            pGetBuf->stBuffArray.u64Handle = miuAddr[0];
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
                MI_IQSERVER_FreeDmaBuffer(miuAddr[0], pVirAddr, u32BufferSize);
                break;
            }

            memset(p, 0, sizeof(MI_IQSERVER_BuffArray_t));
            p->u64Handle = miuAddr[0];
            p->u32MemType = E_MI_IQSERVER_MEM_MMA;
            p->u32ContentSize = u32BufferSize;
            p->pVirAddr = pVirAddr;
            ptail->next = p;
            p->back = ptail;
            ptail = p;
        }

        pGetBuf->u32Size += u32BufferSize;
        u32FrameCount++;
        if (u32FrameCount >= u32RawCount)
        {
            memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
            stImageInfo.u32Width = timageResolution.u32image_width;
            stImageInfo.u32Height = timageResolution.u32image_height;
            stImageInfo.u32Count = u32FrameCount;
            stImageInfo.u32HdrMode = hdrMode;
            stImageInfo.u32CompressType = E_MI_IQSERVER_COMPRESS_NONE;
            stImageInfo.u32ImageType = E_MI_IQSERVER_BUFF_RAW_STREAM;
            stImageInfo.u32BindType = E_MI_SYS_BIND_TYPE_REALTIME;
            if (hdrMode)
            {
                stImageInfo.u32HDRExposureMask = u8HDRExposureMask;
            }
            MI_IQSERVER_SetCapturePictureInfo(&stImageInfo);
            break;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_IQSERVER_GetRawStreamCommon(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                      MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = 0;
    MI_U32 u32VifDev = 0;
    MI_U32 u32VifGroupId = 0;
    MI_U32 u32VifChn = 0;
    MI_U32 u32RawCount = 0;
    MI_U32 u32ExposureMode = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDestChnPort;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    memset(&stDestChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDestChnPort.u32DevId = u32IspDev;
    stDestChnPort.u32ChnId = u32IspChn;

    ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
    if (ret != MI_SUCCESS)
    {
        IQSERVER_ERR("get isp module bind type error:%0x!\n", ret);
        return ret;
    }

    if (MI_SUCCESS != MI_IQSERVER_GetVifBySensorPadID(u32SensorPad, &u32VifDev, &u32VifGroupId))
    {
        IQSERVER_ERR("vif device not enable \n");
        return ret;
    }

    if (stSrcChnPort.u32DevId != u32VifDev)
    {
        IQSERVER_ERR("vif device not match \n");
        return ret;
    }

    u32VifChn = stSrcChnPort.u32ChnId;
    u32RawCount = MI_IQSERVER_GetRawCount();
    IQSERVER_INFO("isp input port bindType is %d, source mod is %d, dev is %u, channel is %u\n", bindType,
                  stSrcChnPort.eModId, stSrcChnPort.u32DevId, stSrcChnPort.u32ChnId);

    if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        u32ExposureMode = MI_IQSERVER_GetExposureMode();
        ret = _MI_IQSERVER_GetSensorRawStreamByWDMA(u32IspDev, u32IspChn, u32ExposureMode, u32RawCount, pGetBuf);
    }
    else
    {
        ret = _MI_IQSERVER_GetSensorRawStream(u32VifDev, u32VifChn, u32VifGroupId, u32RawCount, pGetBuf);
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
