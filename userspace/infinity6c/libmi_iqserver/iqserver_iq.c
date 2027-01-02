#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>

#include "iqserver_common.h"
#include "iqserver_iq.h"
#include "iqserver_mi_api.h"
#include "iqserver_picture.h"
#include "iqserver_type.h"
#include "isp/mi_isp_api_id.h"

#define ISP_API_XML_FILE "isp_api.xml"
#define NIR_API_XML_FILE "nir_api.xml"
#define CHIP_MACHINE_FILE "/sys/devices/soc0/machine"
#define CHIP_FAMILY_FILE "/sys/devices/soc0/family"
#define API_PARAM_MAX_NUM 6
#define UART_ESCAPE_PREFIX 0x7E
#define UART_ESCAPE_MATCH_LEN 10

#define IQSERVER_PACK_API(pBuf, id, num, offset, data, len)                  \
    do                                                                       \
    {                                                                        \
        if ((len) + 8 > (pBuf)->stBuffArray.u32BuffSize)                     \
        {                                                                    \
            IQSERVER_ERR("api %d answer is too big, len = %d\n", id, len);   \
            return -1;                                                       \
        }                                                                    \
        (pBuf)->stBuffArray.u32ContentSize = 8 + (len);                      \
        memcpy((pBuf)->stBuffArray.pBufAddr, &(id), sizeof(MI_U16));         \
        memcpy((pBuf)->stBuffArray.pBufAddr + 2, &(num), sizeof(MI_U16));    \
        memcpy((pBuf)->stBuffArray.pBufAddr + 4, &(offset), sizeof(MI_U32)); \
        memcpy((pBuf)->stBuffArray.pBufAddr + 8, data, len);                 \
    } while (0)

static inline MI_S32 findSubIndexOf(MI_U8 *source, MI_U8 prefix, MI_U8 match, MI_U32 len)
{
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_U8 found = 0;
    MI_U32 search_limit = 0;

    if (len < UART_ESCAPE_MATCH_LEN)
        return -1;

    search_limit = len - UART_ESCAPE_MATCH_LEN;
    for (i = 0; i < search_limit; i++)
    {
        found = 1;
        for (j = 0; j < UART_ESCAPE_MATCH_LEN; j += 2)
        {
            if (source[i + j] != prefix || source[i + j + 1] != match)
            {
                found = 0;
                break;
            }
        }

        if (found)
            return i;
    }

    return -1;
}

static inline void strim_special_character(MI_U8 *str, MI_U8 match, MI_U32 *data_len)
{
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_U32 len = *data_len;

    while (i < len)
    {
        if (i + 1 < len && str[i] == UART_ESCAPE_PREFIX && str[i + 1] == match)
        {
            str[j++] = match;
            i += 2;
        }
        else
        {
            str[j++] = str[i++];
        }
    }

    *data_len = j;
}

#ifdef CHIP_IFORD
/* The machine file starts with the chip's name, the family file holds nothing else. */
static MI_U32 MI_IQSERVER_GetChipID(MI_U32 type)
{
    static const struct
    {
        const char *name;
        MI_U32 id;
    } astChip[] = {{"SOUFFLE", ID_CHIP_SOUFFLE}, {"IFORD", ID_CHIP_IFORD}, {"PCUPID", ID_CHIP_PCUPID}};
    char platform[32] = {0};
    char chipname[32] = {0};
    char buffer[1024] = {0};
    const char *name = type ? buffer : platform;
    size_t bytes_read = 0;
    MI_U32 id = 0;
    MI_U32 i = 0;
    FILE *fp = fopen(type ? CHIP_FAMILY_FILE : CHIP_MACHINE_FILE, "r");

    if (fp == NULL)
    {
        IQSERVER_ERR("open chip id file fail.\n");
        return 0;
    }

    bytes_read = fread(buffer, 1, sizeof(buffer), fp);
    if (bytes_read != 0 && bytes_read != sizeof(buffer))
    {
        buffer[buffer[bytes_read - 1] == '\n' ? bytes_read - 1 : bytes_read] = '\0';
        if (type == 0)
        {
            sscanf(buffer, "%31s %31s", platform, chipname);
            printf("%s %s\n", platform, chipname);
        }
        for (i = 0; i < sizeof(astChip) / sizeof(astChip[0]); i++)
        {
            if (strcasecmp(astChip[i].name, name) == 0)
            {
                id = astChip[i].id;
                break;
            }
        }
    }
    fclose(fp);

    return id;
}
#endif

MI_S32 MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = 0;
    MI_BOOL hdrMode = FALSE;
    int *CmdData = pCmdBuf->stBuffArray.pBufAddr;
    int *GetData = pGetBuf->stBuffArray.pBufAddr;
#ifdef CHIP_IFORD
    MI_U8 *pu8Answer = pGetBuf->stBuffArray.pBufAddr;
    MI_U8 u8ExposureMask = 0;
#endif

    if (CmdData == NULL || GetData == NULL)
        return 0;

    if (*CmdData != E_MI_IQSERVER_MODE_HDR)
    {
        IQSERVER_ERR("Error parameter mode failed \n");
        return 0;
    }

#ifdef CHIP_IFORD
    hdrMode = MI_IQSERVER_GetHdrMode(&u8ExposureMask) != E_MI_VIF_HDR_TYPE_OFF;
    pu8Answer[0] = hdrMode;
    pu8Answer[1] = hdrMode ? MI_IQSERVER_GetHdrImageCount(u8ExposureMask) : 0;
    IQSERVER_INFO("hdrMode: %d, count: %d\n", pu8Answer[0], pu8Answer[1]);
    pGetBuf->stBuffArray.u32ContentSize = 2;
    pGetBuf->u32Size = 2;
#else
    hdrMode = MI_IQSERVER_GetHdrMode() != E_MI_VIF_HDR_TYPE_OFF;
    IQSERVER_INFO("hdrMode:%d\n", hdrMode);
    *GetData = hdrMode;
    pGetBuf->stBuffArray.u32ContentSize = 1;
    pGetBuf->u32Size = 1;
#endif
    MI_IQSERVER_SetExposureMode(0);

    return ret;
}

MI_S32 MI_IQSERVER_SetApi(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                          MI_IQSERVER_Buff_t *pISPBuf)
{
    MI_S32 ret = 0;
    MI_U16 i = 0;
    MI_U32 bitSize = 0;
    MI_U32 rcAttrSize = 0;
    MI_U8 *paramArray[API_PARAM_MAX_NUM];
    MI_U16 apiId = 0;
    MI_U16 paramNum = 0;
    MI_U32 *paramOffset = NULL;
    MI_U32 diff = 0;
    struct timeval start, end;
    MI_U32 apiLen = 0;

    if (pCmdBuf->stBuffArray.pBufAddr == NULL || u32CmdLen <= 3)
    {
        IQSERVER_ERR("param error cmdlen=%d\n", u32CmdLen);
        return -1;
    }

    if (MI_IQSERVER_GetProtocolType() == E_MI_IQSERVER_PROTOCOL_UART)
    {
        if (pCmdBuf->stBuffArray.pBufAddr
            && findSubIndexOf(pCmdBuf->stBuffArray.pBufAddr, UART_ESCAPE_PREFIX, '2', u32CmdLen) != -1)
            strim_special_character(pCmdBuf->stBuffArray.pBufAddr, '2', &u32CmdLen);

        if (pCmdBuf->stBuffArray.pBufAddr
            && findSubIndexOf(pCmdBuf->stBuffArray.pBufAddr, UART_ESCAPE_PREFIX, '1', u32CmdLen) != -1)
            strim_special_character(pCmdBuf->stBuffArray.pBufAddr, '1', &u32CmdLen);
    }

    apiId = *(MI_U16 *)pCmdBuf->stBuffArray.pBufAddr;
    paramNum = *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2);
    paramOffset = (MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4);

    if (paramNum > API_PARAM_MAX_NUM || u32CmdLen < 4 + 4 * paramNum)
    {
        IQSERVER_ERR("error param \n");
        return -1;
    }

    if (paramNum > 0
        && (paramOffset[0] > u32CmdLen - 4 - 4 * paramNum
            || pCmdBuf->stBuffArray.u32ContentSize - 4 - 4 * paramNum - paramOffset[0]
                   > pISPBuf->stBuffArray.u32BuffSize))
    {
        IQSERVER_ERR("error param \n");
        return -1;
    }

    memset(paramArray, 0, sizeof(paramArray));
    for (i = 0; i < paramNum; i++)
    {
        paramArray[i] = pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum + paramOffset[i];
        memcpy(pISPBuf->stBuffArray.pBufAddr, paramArray[0],
               pCmdBuf->stBuffArray.u32ContentSize - (paramArray[0] - (MI_U8 *)pCmdBuf->stBuffArray.pBufAddr));
    }

    gettimeofday(&start, NULL);

    if (paramNum == 0)
    {
        IQSERVER_ERR("error param \n");
        return -1;
    }

    bitSize = (paramNum + 1) * sizeof(MI_U32);
    apiLen = u32CmdLen - bitSize;
    ret = MI_ISP_SetAll(u32IspDev, u32IspChn, apiId, apiLen, pISPBuf->stBuffArray.pBufAddr);

    switch (apiId)
    {
        case ID_API_MAINTOOL_BYPASS:
        {
            MI_ISP_IQ_ApiBypassType_t *stParam = NULL;

            if (u32CmdLen != bitSize + sizeof(MI_ISP_IQ_ApiBypassType_t))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            stParam = pISPBuf->stBuffArray.pBufAddr;
            stParam->bEnable = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum + 4);
            stParam->eAPIIndex = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            ret = MI_ISP_IQ_SetApiBypassMode(u32IspDev, u32IspChn, stParam);
            break;
        }
        case ID_API_COMMON_I2C_ACCESS:
        case ID_API_PLUGIN_I2C_ACCESS:
        case ID_API_CUS_I2C_ACCESS:
        {
            CusSensorI2cParam_t *stParam = NULL;

            if (!paramArray[0] || !paramArray[1] || !paramArray[2] || !paramArray[3] || !paramArray[4]
                || !paramArray[5] || u32CmdLen != bitSize + sizeof(CusSensorI2cParam_t))
            {
                IQSERVER_ERR("APIID : %d error param \n", apiId);
                ret = -1;
                break;
            }

            stParam = pISPBuf->stBuffArray.pBufAddr;
            IQSERVER_INFO("------> ID_API_PLUGIN_I2C_ACCESS = 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X\n",
                          stParam->u32SlaveAddr, stParam->u32RegLen, stParam->u32DataLen, stParam->u32I2cSpeed,
                          stParam->u32Reg, stParam->u32Data);
            ret = MI_ISP_WriteSensorData(u32IspDev, u32IspChn, stParam);
            break;
        }
        case ID_API_COMMON_CHANNEL_ID:
        {
            MI_U32 u32Chn = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            u32Chn = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            MI_IQSERVER_SetIspChannel(u32Chn);
            IQSERVER_INFO("APIID = %04d - Current Channel information = %d\n", apiId, u32Chn);
            ret = 0;
            break;
        }
        case ID_API_VIDEO_CHANNEL_ID:
        {
            MI_U32 u32VencChn = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            u32VencChn = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            MI_IQSERVER_SetVencChannel(u32VencChn);
            IQSERVER_INFO("APIID = %04d - Current Venc Channel information = %d\n", apiId, u32VencChn);
            ret = 0;
            break;
        }
        case ID_API_RAW_DATA_INFO:
        {
            MI_SYS_ChnPort_t stDestChnPort;
            MI_SYS_ChnPort_t stSrcChnPort;
            MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            MI_IQSERVER_RawDataInfo_t *pRawInfo = NULL;

            if (u32CmdLen != bitSize + sizeof(MI_IQSERVER_RawDataInfo_t))
            {
                IQSERVER_ERR("APIID:%d param error!\n", apiId);
                ret = -1;
                break;
            }

            memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDestChnPort.eModId = E_MI_MODULE_ID_ISP;
            stDestChnPort.u32DevId = u32IspDev;
            stDestChnPort.u32ChnId = u32IspChn;
            stDestChnPort.u32PortId = 0;
            ret = MI_SYS_GetBindbyDest(0, &stDestChnPort, &stSrcChnPort, &bindType);
            if (ret != 0)
            {
                IQSERVER_ERR("get isp module bind type error:%0x!\n", ret);
                ret = -1;
                break;
            }

            if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                IQSERVER_WARN("realtime not support inject raw data!\n");
                ret = -1;
                break;
            }

            pRawInfo = pISPBuf->stBuffArray.pBufAddr;
            if (pRawInfo)
            {
                MI_IQSERVER_SetRawInfo(pRawInfo->u32PicWidth, pRawInfo->u32PicHeight, pRawInfo->u32PixelFormat);
                IQSERVER_INFO("raw image width is %d, height is %d, format is %d\n", pRawInfo->u32PicWidth,
                              pRawInfo->u32PicHeight, pRawInfo->u32PixelFormat);
            }
            break;
        }
        case ID_API_RAW_DATA_INJECT_SWITCH:
        {
            MI_U32 on_off = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            on_off = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            IQSERVER_INFO("raw data switch is %d\n", on_off);
            if (on_off == 0)
                MI_IQSERVER_SetRawInputExitFlag(1);
            else
                MI_IQSERVER_SetRawInputExitFlag(0);
            ret = 0;
            break;
        }
        case ID_API_COMMON_DEVICE_ID:
        {
            MI_U32 u32Dev = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            u32Dev = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            MI_IQSERVER_SetIspDevice(u32Dev);
            IQSERVER_INFO("APIID = %04d - Current Device information = %d\n", apiId, u32Dev);
            ret = 0;
            break;
        }
        case ID_API_RAW_DATA_COUNT:
        {
            MI_U32 u32RawCount = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            u32RawCount = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            MI_IQSERVER_SetRawCount(u32RawCount);
            IQSERVER_INFO("frame count of raw is %d\n", u32RawCount);
            ret = 0;
            break;
        }
        case ID_API_RAW_SCL_INFO:
        {
            MI_IQSERVER_ModInfo_t *pSclModInfo = NULL;

            if (u32CmdLen != bitSize + sizeof(MI_IQSERVER_ModInfo_t))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            pSclModInfo = pISPBuf->stBuffArray.pBufAddr;
            if (pSclModInfo)
            {
                MI_IQSERVER_SetSclModInfo(pSclModInfo->u32Dev, pSclModInfo->u32Chn, pSclModInfo->u32Port);
                IQSERVER_INFO("Get Scl Output device is %d, channel is %d, port is %d\n", pSclModInfo->u32Dev,
                              pSclModInfo->u32Chn, pSclModInfo->u32Port);
                ret = 0;
            }
            break;
        }
        case ID_API_COMMON_SENSOR_ID:
        {
            MI_U32 u32SensorPad = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            u32SensorPad = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            MI_IQSERVER_SetSensorPad(u32SensorPad);
            IQSERVER_INFO("SensorPad ID is %d\n", u32SensorPad);
            ret = 0;
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_ATTR:
        {
            MI_VENC_RcAttr_t *pRcAttr = pISPBuf->stBuffArray.pBufAddr;
            MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();
            MI_VENC_ChnAttr_t stVencChnAttr;

            if (MI_VENC_GetChnAttr(0, u32VencChn, &stVencChnAttr) == 0)
            {
                stVencChnAttr.stRcAttr.eRcMode = pRcAttr->eRcMode;
                switch (stVencChnAttr.stRcAttr.eRcMode)
                {
                    case E_MI_VENC_RC_MODE_H264CBR:
                    case E_MI_VENC_RC_MODE_H265CBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Cbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264VBR:
                    case E_MI_VENC_RC_MODE_H265VBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Vbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264FIXQP:
                    case E_MI_VENC_RC_MODE_H265FIXQP:
                        rcAttrSize = sizeof(MI_VENC_AttrH264FixQp_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264AVBR:
                    case E_MI_VENC_RC_MODE_H265AVBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Avbr_t);
                        break;
                    default:
                        IQSERVER_INFO("not support %d type!\n", stVencChnAttr.stRcAttr.eRcMode);
                        break;
                }

                if (u32CmdLen != bitSize + sizeof(MI_VENC_RcMode_e) + rcAttrSize)
                {
                    IQSERVER_ERR("para len err, cmd len is %d, bit size is %d\n", u32CmdLen, rcAttrSize);
                    ret = -1;
                    break;
                }

                stVencChnAttr.stRcAttr = *pRcAttr;
                ret = MI_VENC_SetChnAttr(0, u32VencChn, &stVencChnAttr);
            }
            else
            {
                IQSERVER_ERR("get venc attribute fail!\n");
                ret = -1;
            }
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_PARAM:
        {
            MI_VENC_RcParam_t *pRcParam = pISPBuf->stBuffArray.pBufAddr;
            MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();
            MI_VENC_ChnAttr_t stVencChnAttr;
            MI_U32 u32RcExtendSize = sizeof(MI_VENC_RcParam_t) - sizeof(MI_VENC_ParamH264Avbr_t);

            if (MI_VENC_GetChnAttr(0, u32VencChn, &stVencChnAttr) == 0)
            {
                switch (stVencChnAttr.stRcAttr.eRcMode)
                {
                    case E_MI_VENC_RC_MODE_H264CBR:
                    case E_MI_VENC_RC_MODE_H265CBR:
                        rcAttrSize = sizeof(MI_VENC_ParamH264Cbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264VBR:
                    case E_MI_VENC_RC_MODE_H265VBR:
                        rcAttrSize = sizeof(MI_VENC_ParamH264Vbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264AVBR:
                    case E_MI_VENC_RC_MODE_H265AVBR:
                        rcAttrSize = sizeof(MI_VENC_ParamH264Avbr_t);
                        break;
                    default:
                        IQSERVER_INFO("not support %d type!\n", stVencChnAttr.stRcAttr.eRcMode);
                        break;
                }

                if (u32CmdLen != bitSize + u32RcExtendSize + rcAttrSize)
                {
                    IQSERVER_ERR("para len err, cmd len is %d, bit size is %d\n", u32CmdLen, rcAttrSize);
                    ret = -1;
                    break;
                }

                if (pRcParam)
                {
                    MI_VENC_SetRcParam(0, u32VencChn, pRcParam);
                    ret = 0;
                }
            }
            break;
        }
        default:
            break;
    }

    gettimeofday(&end, NULL);
    diff = 1000000 * (end.tv_sec - start.tv_sec) + end.tv_usec - start.tv_usec;
    IQSERVER_INFO("ID = %5d, cost time(us) = %7d\n", apiId, diff);

    return ret;
}

MI_S32 MI_IQSERVER_GetApi(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                          MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    MI_S32 ret = 0;
    MI_U16 apiId = 0;
    MI_U16 paramNum = 1;
    MI_U32 paramOffset[API_PARAM_MAX_NUM] = {0};
    struct timeval start, end;
    MI_U32 diff = 0;
    MI_U32 apiLen = 0;

    if (pCmdBuf == NULL || pGetBuf == NULL || pISPBuf == NULL)
    {
        IQSERVER_ERR("null point, pCmdBuf = %p, pGetBuf = %p, pISPBuf = %p\n", pCmdBuf, pGetBuf, pISPBuf);
        return -1;
    }

    if (pCmdBuf->stBuffArray.pBufAddr == NULL || pGetBuf->stBuffArray.pBufAddr == NULL
        || pISPBuf->stBuffArray.pBufAddr == NULL || u32CmdLen < 2)
    {
        IQSERVER_ERR("param error cmdlen = %d CmdBuf = %p GetBuf = %p, ISPBuf = %p\n", u32CmdLen,
                     pCmdBuf->stBuffArray.pBufAddr, pGetBuf->stBuffArray.pBufAddr, pISPBuf->stBuffArray.pBufAddr);
        return -1;
    }

    apiId = *(MI_U16 *)pCmdBuf->stBuffArray.pBufAddr;
    /* This "get" takes the address where the ISP writes the picture, and the buffer holds what the client sent before. */
    if (apiId == ID_API_CUS_ENABLE_ISP_OUT_IMAGE)
    {
        IQSERVER_ERR("APIID:%d is not for a client\n", apiId);
        return -1;
    }
    gettimeofday(&start, NULL);

    ret = MI_ISP_GetAll(u32IspDev, u32IspChn, apiId, &apiLen, pISPBuf->stBuffArray.pBufAddr);
    if (ret == 0)
        IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], pISPBuf->stBuffArray.pBufAddr, apiLen);

    switch (apiId)
    {
        case ID_API_MAINTOOL_BYPASS:
        {
            MI_ISP_IQ_ApiBypassType_t *stParam = NULL;

            if (u32CmdLen < 4)
            {
                IQSERVER_ERR("param error cmdlen = %d\n", u32CmdLen);
                ret = -1;
                break;
            }

            stParam = pISPBuf->stBuffArray.pBufAddr;
            paramNum = *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2);
            if (paramNum > API_PARAM_MAX_NUM || u32CmdLen < 4 + 4 * paramNum + sizeof(MI_U32))
            {
                IQSERVER_ERR("param error cmdlen = %d, paramNum = %d\n", u32CmdLen, paramNum);
                ret = -1;
                break;
            }
            stParam->bEnable = E_SS_BYPASS_OFF;
            stParam->eAPIIndex = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum);
            ret = MI_ISP_IQ_GetApiBypassMode(u32IspDev, u32IspChn, stParam);
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &stParam->bEnable, sizeof(MI_U32));
            pGetBuf->stBuffArray.u32ContentSize = 4 + 4 * paramNum + 4;
            break;
        }
        case ID_API_COMMON_I2C_ACCESS:
        case ID_API_PLUGIN_I2C_ACCESS:
        case ID_API_CUS_I2C_ACCESS:
        {
            CusSensorI2cParam_t *stParam = pISPBuf->stBuffArray.pBufAddr;
            MI_U32 *pParam;

            if (u32CmdLen < 4
                || u32CmdLen < 4 + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2) + 6 * sizeof(MI_U32))
            {
                IQSERVER_ERR("param error cmdlen = %d\n", u32CmdLen);
                ret = -1;
                break;
            }

            pParam = pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2);
            stParam->u32SlaveAddr = pParam[0];
            stParam->u32RegLen = pParam[1];
            stParam->u32DataLen = pParam[2];
            stParam->u32I2cSpeed = pParam[3];
            stParam->u32Reg = pParam[4];
            stParam->u32Data = pParam[5];
            ret = MI_ISP_ReadSensorData(u32IspDev, u32IspChn, stParam);
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &stParam->u32Data, sizeof(MI_U32));
            break;
        }
#ifdef CHIP_IFADO
        case ID_API_CUS_AWB_HW_AVG_STATS_SHORT:
#endif
        case ID_API_CUS_AWB_HW_AVG_STATS:
        {
            MI_ISP_AWB_HW_STATISTICS_t *pAwbHwAvgStats = pISPBuf->stBuffArray.pBufAddr;
            MI_U32 u32SkipLen = sizeof(MI_U32) * 2;
            MI_U32 u32DataLen = sizeof(MI_ISP_AWB_HW_STATISTICS_t) - u32SkipLen;

#ifdef CHIP_IFADO
            if (apiId == ID_API_CUS_AWB_HW_AVG_STATS_SHORT)
                ret = MI_ISP_AWB_GetAwbHwAvgStatsShort(u32IspDev, u32IspChn, pAwbHwAvgStats);
            else
#endif
                ret = MI_ISP_AWB_GetAwbHwAvgStats(u32IspDev, u32IspChn, pAwbHwAvgStats);
            if (ret == 0)
            {
                IQSERVER_INFO("awb hw stats len is %d\n", u32DataLen);
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], (void *)pAwbHwAvgStats + u32SkipLen,
                                  u32DataLen);
            }
            break;
        }
        case ID_API_COMMON_CHANNEL_ID:
        {
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = pISPBuf->stBuffArray.pBufAddr;

            stParam->u32ChannelID = u32IspChn;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t));
            ret = 0;
            break;
        }
        case ID_API_COMMON_FileID:
        {
            MI_U32 file_id = 0;
#ifdef CHIP_IFORD
            file_id = MI_IQSERVER_GetChipID(0);
            if (file_id == 0)
                file_id = MI_IQSERVER_GetChipID(1);
#elif defined(IQSERVER_CHIP)
            char family[32] = {0};
            FILE *fp = fopen(CHIP_FAMILY_FILE, "r");

            if (fp)
            {
                if (fscanf(fp, "%31s", family) == 1 && strcasecmp(family, IQSERVER_CHIP) == 0)
                    file_id = IQSERVER_CHIP_ID;
                fclose(fp);
            }
#else
            FILE *fp = NULL;
            char buffer[1024] = {0};
            size_t bytes_read = 0;
            char *match = NULL;

            fp = fopen(CHIP_MACHINE_FILE, "r");
            if (fp)
            {
                bytes_read = fread(buffer, 1, sizeof(buffer), fp);
                if (bytes_read == 0 || bytes_read == sizeof(buffer))
                {
                    ret = -1;
                }
                else
                {
                    char platform[32] = {0};
                    char chipname[32] = {0};

                    buffer[bytes_read] = '\0';
                    match = strstr(buffer, "INFINITY");
                    if (match == NULL)
                        match = strstr(buffer, "MERCURY");
                    if (match == NULL)
                        match = strstr(buffer, "PIONEER");

                    if (match != NULL)
                        sscanf(match, "%31s %31s", platform, chipname);
                    printf("%s %s\n", platform, chipname);

                    if (strcmp("INFINITY", platform) == 0)
                        file_id = ID_CHIP_I1;
                    if (strcmp("INFINITY3", platform) == 0)
                        file_id = ID_CHIP_I3;
                    if (strcmp("INFINITY2", platform) == 0)
                        file_id = ID_CHIP_I2;
                    if (strcmp("INFINITY5", platform) == 0)
                        file_id = ID_CHIP_I5;
                    if (strcmp("INFINITY6", platform) == 0)
                        file_id = ID_CHIP_I6;
                    if (strcmp("INFINITY6E", platform) == 0)
                        file_id = ID_CHIP_I6E;
                    if (strcmp("INFINITY6B0", platform) == 0)
                        file_id = ID_CHIP_I6B0;
                    if (strcmp("INFINITY7", platform) == 0)
                        file_id = ID_CHIP_I7;
                    if (strcmp("MERCURY6", platform) == 0)
                        file_id = ID_CHIP_M6;
                    if (strcmp("PIONEER3", platform) == 0)
                        file_id = ID_CHIP_P3;
                    if (strcmp("MERCURY6P", platform) == 0)
                        file_id = ID_CHIP_M6P;
                    if (strcmp("INFINITY6C", platform) == 0)
                        file_id = ID_CHIP_I6C;
                }
                fclose(fp);
            }
#endif

            if (file_id == 0)
            {
                IQSERVER_ERR("get chip id fail.\n");
                break;
            }

            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &file_id, sizeof(MI_U32));
            ret = 0;
            break;
        }
        case ID_API_MAINTOOL_QUERY_SENSOR_INFO:
        {
            MI_U32 u32BayerId = 0;
            MI_U32 u32VifDevId = 0;
            MI_U32 u32SensorPad = 0;
            MI_U32 u32PixlPrecision = 0;
            MI_IQSERVER_SensorInfo_t stSensorInfo;
            MI_VIF_OutputPortAttr_t stVifOutputPortAttr;

            memset(&stSensorInfo, 0, sizeof(MI_IQSERVER_SensorInfo_t));
            memset(&stVifOutputPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

            u32SensorPad = MI_IQSERVER_GetSensorPad();
            if (MI_IQSERVER_GetVifBySensorPadID(u32SensorPad, &u32VifDevId, NULL) != 0)
            {
                IQSERVER_ERR("can't get vif device by %d sensorpad.\n", u32SensorPad);
                ret = -1;
                break;
            }

            if (MI_VIF_GetOutputPortAttr(u32VifDevId, 0, &stVifOutputPortAttr) != 0)
                break;

            if (MI_IQSERVER_GetBayerIdAndPixPrecision(stVifOutputPortAttr.ePixFormat, &u32BayerId, &u32PixlPrecision)
                != 0)
                break;

            stSensorInfo.u32Width = stVifOutputPortAttr.stDestSize.u16Width;
            stSensorInfo.u32Height = stVifOutputPortAttr.stDestSize.u16Height;
            stSensorInfo.bayer_id = u32BayerId;
            stSensorInfo.precision = u32PixlPrecision;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &stSensorInfo,
                              sizeof(MI_IQSERVER_SensorInfo_t));
            IQSERVER_INFO("size:%3d, width:%4u, height:%4u, bayer_id:%2d, precision:%2d\n",
                          sizeof(MI_IQSERVER_SensorInfo_t), stSensorInfo.u32Width, stSensorInfo.u32Height,
                          stSensorInfo.bayer_id, stSensorInfo.precision);
            ret = 0;
            break;
        }
        case ID_API_RAW_DATA_COMPRESS:
        {
            MI_IQSERVER_ImageInfo_t stImageInfo;
            MI_U32 *stParam = pISPBuf->stBuffArray.pBufAddr;

            memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
            MI_IQSERVER_GetCapturePictureInfo(&stImageInfo);
            *stParam = stImageInfo.u32CompressType;
            IQSERVER_INFO("raw compress is %d\n", stImageInfo.u32CompressType);
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            ret = 0;
            break;
        }
        case ID_API_COMMON_SENSOR_ID:
        {
            MI_U32 u32SensorPad = MI_IQSERVER_GetSensorPad();
            MI_U32 *stParam = pISPBuf->stBuffArray.pBufAddr;

            *stParam = u32SensorPad;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            ret = 0;
            break;
        }
        case ID_API_VIDEO_CHANNEL_ID:
        {
            MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = pISPBuf->stBuffArray.pBufAddr;

            stParam->u32ChannelID = u32VencChn;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t));
            ret = 0;
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_ATTR:
        {
            MI_U32 u32VencChn = 0;
            MI_VENC_ChnAttr_t stVencChnAttr;

            memset(&stVencChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
            u32VencChn = MI_IQSERVER_GetVencChannel();
            if (MI_VENC_GetChnAttr(0, u32VencChn, &stVencChnAttr) == 0)
            {
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &stVencChnAttr.stRcAttr,
                                  sizeof(MI_VENC_RcAttr_t));
                ret = 0;
            }
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_PARAM:
        {
            MI_U32 u32VencChn = 0;
            MI_VENC_RcParam_t stRcParam;

            memset(&stRcParam, 0, sizeof(MI_VENC_RcParam_t));
            u32VencChn = MI_IQSERVER_GetVencChannel();
            if (MI_VENC_GetRcParam(0, u32VencChn, &stRcParam) == 0)
            {
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &stRcParam, sizeof(MI_VENC_RcParam_t));
                ret = 0;
            }
            break;
        }
        case ID_API_COMMON_DEVICE_ID:
        {
            MI_ISP_API_DEVICE_ID_TYPE_t *stParam = pISPBuf->stBuffArray.pBufAddr;

            stParam->u32DeviceID = u32IspDev;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_ISP_API_DEVICE_ID_TYPE_t));
            ret = 0;
            break;
        }
        case ID_API_COMMON_IMAGE_RESOLUTION_ID:
        {
            MI_IQSERVER_ImageInfo_t image_info;
            MI_U32 image_type;

            if (u32CmdLen < 4
                || u32CmdLen < 4 + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2) + sizeof(MI_U32))
            {
                IQSERVER_ERR("param error cmdlen = %d\n", u32CmdLen);
                ret = -1;
                break;
            }

            image_type = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4
                                     + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2));
            memset(&image_info, 0, sizeof(MI_IQSERVER_ImageInfo_t));
            ret = MI_IQSERVER_GetResolution(image_type, &image_info);
            if (ret == 0)
            {
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], &image_info,
                                  sizeof(MI_IQSERVER_ImageInfo_t));
                IQSERVER_INFO("width:%4u, height:%4u, compress:%4u\n", image_info.u32Width, image_info.u32Height,
                              image_info.u32CompressType);
            }
            break;
        }
#ifdef CHIP_IFORD
        case ID_API_HDR_FUSION_TYPE:
        {
            MI_ISP_ChnParam_t stChnParam;
            MI_U32 *stParam = pISPBuf->stBuffArray.pBufAddr;

            memset(&stChnParam, 0, sizeof(MI_ISP_ChnParam_t));
            ret = MI_ISP_GetChnParam(u32IspDev, u32IspChn, &stChnParam);
            if (ret == 0)
            {
                *stParam = stChnParam.eHDRFusionType;
                IQSERVER_INFO("isp hdr fusion %d\n", stChnParam.eHDRFusionType);
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            }
            break;
        }
#endif
        default:
            break;
    }

    if (pGetBuf->stBuffArray.u32ContentSize)
        pGetBuf->u32Size = pGetBuf->stBuffArray.u32ContentSize;

    gettimeofday(&end, NULL);
    diff = 1000000 * (end.tv_sec - start.tv_sec) + end.tv_usec - start.tv_usec;
    IQSERVER_INFO("ID = %5d, cost time(us) = %7d\n", apiId, diff);

    return ret;
}

MI_S32 MI_IQSERVER_LoadIQXml(FILE_TRANSFER_Type_e eType, char *pDataPath, char **pData, MI_S32 *data_size)
{
    MI_S32 fd = -1;
    MI_S32 ret = 0;
    char filepath[128] = {0};
    char *xml_data_buf = NULL;
    struct stat stat_p;

    if (pDataPath == NULL || pData == NULL)
    {
        IQSERVER_ERR("load iq xml param error.\n");
        return -1;
    }

    if (eType == E_NIR_XML_DATA)
        snprintf(filepath, sizeof(filepath), "%s%s", pDataPath, NIR_API_XML_FILE);
    else
        snprintf(filepath, sizeof(filepath), "%s%s", pDataPath, ISP_API_XML_FILE);

    IQSERVER_INFO("ISP_API_XML .path=%s\n\n", filepath);

#ifndef CHIP_IFORD
    ret = access(filepath, F_OK);
    if (ret != 0)
        return -1;
#endif

    fd = open(filepath, O_RDONLY);
    if (fd == -1)
    {
        printf("Unable to open file:%s\n", filepath);
        return ret;
    }

    if (stat(filepath, &stat_p) == -1)
    {
        printf("file: stat error\n");
        close(fd);
        return ret;
    }

    xml_data_buf = mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd, 0);
    if (xml_data_buf == MAP_FAILED)
    {
        printf("mmap error\n");
        close(fd);
        return ret;
    }

    *pData = malloc(stat_p.st_size);
    if (*pData == NULL)
    {
        IQSERVER_ERR("malloc buffer failed\n");
        munmap(xml_data_buf, stat_p.st_size);
        close(fd);
        return -1;
    }

    *data_size = stat_p.st_size;
    printf("[%s]:data_size=%d\n", __FUNCTION__, *data_size);
    memcpy(*pData, xml_data_buf, stat_p.st_size);
    munmap(xml_data_buf, stat_p.st_size);
    close(fd);

    return ret;
}
