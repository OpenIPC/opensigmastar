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

#include "mi_isp.h"
#include "mi_isp_api_id.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_iq.h"
#include "mi_sys.h"
#include "mi_venc.h"
#include "mi_vif.h"

#include "iqserver_common.h"
#include "iqserver_iq.h"
#include "iqserver_picture.h"
#include "iqserver_type.h"

#define ISP_API_XML_FILE "isp_api.xml"
#define NIR_API_XML_FILE "nir_api.xml"
#define CHIP_MACHINE_FILE "/sys/devices/soc0/machine"
#define CHIP_FAMILY_FILE "/sys/devices/soc0/family"
#define VENC_PARA_CFG_FILE "/proc/mi_modules/mi_venc/debug_hal/ven_para_cfg"
#define VENC_CTX_INFO_FILE "/proc/mi_modules/mi_venc/debug_hal/ctx_info"
#define VENC_INFO_FILE "/proc/mi_modules/mi_venc/mi_venc0"
#define VENC_RC_PARA_READ_FILE "/tmp/VencRCPara_read.cfg"
#define VENC_RC_PARA_WRITE_FILE "/tmp/VencRCPara_write.cfg"
#define VENC_CMD_MAX_LEN 100
#define BOARD_INFO_BUFF_SIZE 0x800
#define CHIP_NAME_FILE_SIZE 1024
#define IQSERVER_GET_BUFF_SIZE (50 * 1024)
#define API_PARAM_MAX_NUM 6
#define UART_ESCAPE_PREFIX 0x7E
#define UART_ESCAPE_MATCH_LEN 10

#define IQSERVER_PACK_API(pBuf, id, num, offset, data, len)                  \
    do                                                                       \
    {                                                                        \
        (pBuf)->stBuffArray.u32ContentSize = 8 + (len);                      \
        memcpy((pBuf)->stBuffArray.pBufAddr, &(id), sizeof(MI_U16));         \
        memcpy((pBuf)->stBuffArray.pBufAddr + 2, &(num), sizeof(MI_U16));    \
        memcpy((pBuf)->stBuffArray.pBufAddr + 4, &(offset), sizeof(MI_U32)); \
        memcpy((pBuf)->stBuffArray.pBufAddr + 8, data, len);                 \
    } while (0)

static inline MI_S32 findSubIndexOf(char *source, MI_U8 prefix, MI_U8 match, MI_U32 len)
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

static inline void strim_special_character(char *str, MI_U8 match, MI_U32 *data_len)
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

static MI_S32 _MI_IQSERVER_GetChipID(int type)
{
    static const struct
    {
        const char *name;
        MI_S32 id;
    } stChipTable[] = {
        {"SOUFFLE", ID_CHIP_SOUFFLE},   {"IFORD", ID_CHIP_IFORD},     {"PCUPID", ID_CHIP_PCUPID},
        {"IFADO", ID_CHIP_IFADO},       {"IFACKEL", ID_CHIP_IFACKEL}, {"JAGUAR1", ID_CHIP_JAGUAR1},
        {"IFLIEGEN", ID_CHIP_IFLIEGEN},
    };
    FILE *fp = NULL;
    MI_S32 chipId = 0;
    MI_U32 i = 0;
    MI_S32 ret = 0;
    size_t bytes_read = 0;
    char buffer[CHIP_NAME_FILE_SIZE] = {0};
    char platform[32] = {0};
    char chipname[32] = {0};
    const char *name = chipname;

    fp = fopen(type == 0 ? CHIP_MACHINE_FILE : CHIP_FAMILY_FILE, "r");
    if (fp == NULL)
    {
        IQSERVER_WARN("open chip id file fail.\n");
        return 0;
    }

    bytes_read = fread(buffer, 1, sizeof(buffer), fp);
    if (bytes_read != 0 && bytes_read != sizeof(buffer))
    {
        if (buffer[bytes_read - 1] == '\n')
            buffer[bytes_read - 1] = '\0';
        else
            buffer[bytes_read] = '\0';

        if (type == 1)
        {
            name = buffer;
        }
        else
        {
            ret = sscanf(buffer, "%31s %31s", chipname, platform);
            if (ret <= 0)
                IQSERVER_WARN("Fail to read chipname and platform.\n");
            else
                IQSERVER_INFO("%s %s\n", chipname, platform);
        }

        for (i = 0; i < sizeof(stChipTable) / sizeof(stChipTable[0]); i++)
        {
            if (strcasecmp(stChipTable[i].name, name) == 0)
            {
                chipId = stChipTable[i].id;
                break;
            }
        }
    }

    if (fclose(fp) != 0)
        IQSERVER_WARN("fail to close file.\n");

    return chipId;
}

MI_S32 MI_IQSERVER_VencCfgRunCmd(char *device, char *cmd)
{
    MI_S32 ret = 0;
    int fd = open(device, O_WRONLY);

    if (fd == -1)
    {
        IQSERVER_ERR("open %s fail.\n", device);
        return -1;
    }

    if (write(fd, cmd, strlen(cmd)) == -1)
        ret = -1;
    close(fd);

    return ret;
}

MI_S32 MI_IQSERVER_GetBoardInfo(MI_U16 apiId, char **buffer)
{
    FILE *fp = NULL;
    char *file = NULL;
    char *pNew = NULL;
    MI_U32 bufSize = BOARD_INFO_BUFF_SIZE;
    MI_U32 pos = 0;
    MI_U32 len = 0;
    char line[BOARD_INFO_BUFF_SIZE];

    if (apiId == ID_API_CTX_INFO_LOG)
    {
        file = VENC_CTX_INFO_FILE;
    }
    else if (apiId == ID_API_VENC_INFO_LOG)
    {
        file = VENC_INFO_FILE;
    }
    else
    {
        char cmd[VENC_CMD_MAX_LEN] = {0};
        MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();

        IQSERVER_INFO("venc device id is:%d, channel id is:%d\n", g_vencDev, u32VencChn);
        snprintf(cmd, sizeof(cmd), "output_path %s %d %d ", VENC_RC_PARA_READ_FILE, g_vencDev, u32VencChn);
        if (remove(VENC_RC_PARA_READ_FILE) == 0)
            IQSERVER_INFO("delete old cfg\n");
        if (MI_IQSERVER_VencCfgRunCmd(VENC_PARA_CFG_FILE, cmd) != 0)
            return -1;
        file = VENC_RC_PARA_READ_FILE;
    }

    IQSERVER_INFO("get file content, file path:%s\n", file);
    fp = fopen(file, "r");
    if (fp == NULL)
    {
        IQSERVER_ERR("open file %s fail\n", file);
        return -1;
    }

    *buffer = malloc(bufSize);
    if (*buffer == NULL)
    {
        IQSERVER_ERR("malloc buffer fail\n");
        goto exit;
    }
    (*buffer)[0] = '\0';

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        len = strlen(line);
        if (pos + len + 1 > bufSize)
        {
            bufSize *= 2;
            pNew = realloc(*buffer, bufSize);
            if (pNew == NULL)
            {
                IQSERVER_ERR("realloc buffer fail\n");
                free(*buffer);
                *buffer = NULL;
                goto exit;
            }
            *buffer = pNew;
        }
        memcpy(*buffer + pos, line, len + 1);
        pos += len;
    }

    if (fclose(fp) != 0)
    {
        IQSERVER_ERR("close file %s fail\n", file);
        return -1;
    }

    return 0;

exit:
    if (fclose(fp) != 0)
        IQSERVER_ERR("close file %s fail\n", file);

    return -1;
}

MI_S32 MI_IQSERVER_GetCameraMode(MI_IQSERVER_Buff_t *pCmdBuf, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_BOOL hdrMode = FALSE;
    MI_U8 u8HDRExposureMask = 0;
    MI_U8 u8HDRFusionType = 0;
    MI_S32 *CmdData = (MI_S32 *)pCmdBuf->stBuffArray.pBufAddr;
    MI_U8 *GetData = (MI_U8 *)pGetBuf->stBuffArray.pBufAddr;

    if (CmdData == NULL || GetData == NULL)
        return 0;

    if (*CmdData != E_MI_IQSERVER_MODE_HDR)
    {
        IQSERVER_ERR("Error parameter mode failed \n");
        return 0;
    }

    GetData[1] = 0;
    hdrMode = MI_IQSERVER_GetHdrMode(&u8HDRExposureMask, &u8HDRFusionType) != 0;
    if (hdrMode)
        GetData[1] = MI_IQSERVER_GetHdrImageCount(u8HDRExposureMask);
    IQSERVER_INFO("hdrMode: %u, count: %u\n", hdrMode, GetData[1]);
    GetData[0] = hdrMode;
    pGetBuf->stBuffArray.u32ContentSize = 2;
    pGetBuf->u32Size = 2;
    MI_IQSERVER_SetExposureMode(0);

    return 0;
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
    char *pParam = NULL;

    if (pCmdBuf->stBuffArray.pBufAddr == NULL || u32CmdLen <= 3)
    {
        IQSERVER_ERR("param error cmdlen=%u\n", u32CmdLen);
        return -1;
    }

    if (MI_IQSERVER_GetProtocolType() == E_MI_IQSERVER_PROTOCOL_UART)
    {
        printf("set api cmd len %u\n", u32CmdLen);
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
        paramArray[i] = (MI_U8 *)pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * paramNum + paramOffset[i];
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
    pParam = pCmdBuf->stBuffArray.pBufAddr + bitSize;
    ret = MI_ISP_SetAll(u32IspDev, u32IspChn, apiId, apiLen, (void *)pISPBuf->stBuffArray.pBufAddr);

    switch (apiId)
    {
        case ID_API_MAINTOOL_BYPASS:
        {
            MI_ISP_IQ_ApiBypassType_t *stParam = NULL;

            if (u32CmdLen != bitSize + sizeof(MI_ISP_IQ_ApiBypassType_t))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            stParam = (void *)pISPBuf->stBuffArray.pBufAddr;
            stParam->bEnable = *(MI_U32 *)(pParam + 4);
            stParam->eAPIIndex = *(MI_U32 *)pParam;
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
                IQSERVER_ERR("APIID : %hu error param \n", apiId);
                ret = -1;
                break;
            }

            stParam = (void *)pISPBuf->stBuffArray.pBufAddr;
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
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            u32Chn = *(MI_U32 *)pParam;
            MI_IQSERVER_SetIspChannel(u32Chn);
            IQSERVER_INFO("APIID = %04d - Current Channel information = %u\n", apiId, u32Chn);
            ret = 0;
            break;
        }
        case ID_API_VIDEO_CHANNEL_ID:
        {
            MI_U32 u32VencChn = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            u32VencChn = *(MI_U32 *)pParam;
            MI_IQSERVER_SetVencChannel(u32VencChn);
            IQSERVER_INFO("APIID = %04d - Current Venc Channel information = %u\n", apiId, u32VencChn);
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
                IQSERVER_ERR("APIID:%hu param error!\n", apiId);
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
                IQSERVER_ERR("get isp module bind type error:0x%x!\n", ret);
                ret = -1;
                break;
            }

            if (bindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                IQSERVER_WARN("realtime not support inject raw data!\n");
                ret = -1;
                break;
            }

            pRawInfo = (void *)pISPBuf->stBuffArray.pBufAddr;
            if (pRawInfo)
            {
                MI_IQSERVER_SetRawInfo(pRawInfo->u32PicWidth, pRawInfo->u32PicHeight, pRawInfo->u32PixelFormat);
                IQSERVER_INFO("raw image width is %u, height is %u, format is %u\n", pRawInfo->u32PicWidth,
                              pRawInfo->u32PicHeight, pRawInfo->u32PixelFormat);
            }
            break;
        }
        case ID_API_RAW_DATA_INJECT_SWITCH:
        {
            MI_U32 on_off = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            on_off = *(MI_U32 *)pParam;
            IQSERVER_INFO("raw data switch is %u\n", on_off);
            if (on_off == 0)
                MI_IQSERVER_SetRawInputExitFlag(1);
            else
                MI_IQSERVER_SetRawInputExitFlag(0);
            if (MI_IQSERVER_GetRawLocation() == E_RAW_LOCATION_BORAD)
                MI_IQSERVER_PutRawData();
            ret = 0;
            break;
        }
        case ID_API_RAW_DATA_LOCATION_INFO:
        {
            MI_IQSERVER_RAW_Location_t stRawLocation;

            if (u32CmdLen <= bitSize + 2 * sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            memset(&stRawLocation, 0, sizeof(MI_IQSERVER_RAW_Location_t));
            stRawLocation.raw_location = *(MI_U32 *)pParam;
            stRawLocation.u32PathSize = *(MI_U32 *)(pParam + 4);
            if (stRawLocation.u32PathSize >= sizeof(stRawLocation.stFilePath)
                || stRawLocation.u32PathSize > u32CmdLen - bitSize - 2 * sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }
            strncpy(stRawLocation.stFilePath, pParam + 8, stRawLocation.u32PathSize);
            IQSERVER_INFO("raw location %d, path size %u, path %s\n", stRawLocation.raw_location,
                          stRawLocation.u32PathSize, stRawLocation.stFilePath);
            MI_IQSERVER_SetRawLocation(stRawLocation.raw_location, stRawLocation.stFilePath);
            ret = 0;
            break;
        }
        case ID_API_COMMON_DEVICE_ID:
        {
            MI_U32 u32Dev = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            u32Dev = *(MI_U32 *)pParam;
            MI_IQSERVER_SetIspDevice(u32Dev);
            IQSERVER_INFO("APIID = %04d - Current Device information = %u\n", apiId, u32Dev);
            ret = 0;
            break;
        }
        case ID_API_RAW_DATA_COUNT:
        {
            MI_U32 u32RawCount = 0;

            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            u32RawCount = *(MI_U32 *)pParam;
            MI_IQSERVER_SetRawCount(u32RawCount);
            IQSERVER_INFO("frame count of raw is %u\n", u32RawCount);
            ret = 0;
            break;
        }
        case ID_API_RAW_SCL_INFO:
        {
            MI_IQSERVER_ModInfo_t *pSclModInfo = NULL;

            if (u32CmdLen != bitSize + sizeof(MI_IQSERVER_ModInfo_t))
            {
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            pSclModInfo = (void *)pISPBuf->stBuffArray.pBufAddr;
            if (pSclModInfo)
            {
                MI_IQSERVER_SetSclModInfo(pSclModInfo->u32Dev, pSclModInfo->u32Chn, pSclModInfo->u32Port);
                IQSERVER_INFO("Get Scl Output device is %u, channel is %u, port is %u\n", pSclModInfo->u32Dev,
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
                IQSERVER_ERR("APIID:%hu error param \n", apiId);
                ret = -1;
                break;
            }

            u32SensorPad = *(MI_U32 *)pParam;
            MI_IQSERVER_SetSensorPad(u32SensorPad);
            IQSERVER_INFO("SensorPad ID is %u\n", u32SensorPad);
            ret = 0;
            break;
        }
        case ID_API_VIDEO_DEVICE_ID:
        {
            if (u32CmdLen != bitSize + sizeof(MI_U32))
            {
                IQSERVER_ERR("APIID:%d error param \n", apiId);
                ret = -1;
                break;
            }

            g_vencDev = *(MI_U32 *)pParam;
            IQSERVER_INFO("APIID = %04d - Current Venc Device information = %d\n", apiId, g_vencDev);
            ret = 0;
            break;
        }
        case ID_API_VENC_ALG_PARAM:
        {
            FILE *fp = NULL;
            MI_U32 u32CfgSize = 0;
            MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();
            char cmd[VENC_CMD_MAX_LEN] = {0};

            IQSERVER_INFO("venc device id is:%d, channel id is:%d\n", g_vencDev, u32VencChn);
            snprintf(cmd, sizeof(cmd), "update_path %s %d %d ", VENC_RC_PARA_WRITE_FILE, g_vencDev, u32VencChn);
            if (remove(VENC_RC_PARA_WRITE_FILE) == 0)
                IQSERVER_INFO("delete old cfg\n");

            u32CfgSize = strnlen(pCmdBuf->stBuffArray.pBufAddr + 8, u32CmdLen - 8);
            IQSERVER_INFO("cfg buffer size is:%d\n", u32CfgSize);
            fp = fopen(VENC_RC_PARA_WRITE_FILE, "wb");
            if (fp == NULL)
            {
                IQSERVER_ERR("VencRCPara write to cfg fail\n");
                ret = -1;
            }
            else
            {
                fwrite(pCmdBuf->stBuffArray.pBufAddr + 8, 1, u32CfgSize, fp);
                if (fclose(fp) != 0)
                {
                    IQSERVER_ERR("close file %s fail\n", VENC_RC_PARA_WRITE_FILE);
                    return -1;
                }
                IQSERVER_INFO("VencRCPara write to cfg success, file path:%s\n", VENC_RC_PARA_WRITE_FILE);
                ret = 0;
            }

            if (MI_IQSERVER_VencCfgRunCmd(VENC_PARA_CFG_FILE, cmd) != 0)
                return -1;
            break;
        }
        case ID_API_VIDEO_RATE_CONTROL_ATTR:
        {
            MI_VENC_RcAttr_t *pRcAttr = (void *)pISPBuf->stBuffArray.pBufAddr;
            MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();
            MI_VENC_ChnAttr_t stVencChnAttr;

            if (MI_VENC_GetChnAttr(0, u32VencChn, &stVencChnAttr) == 0)
            {
                stVencChnAttr.stRcAttr.eRcMode = pRcAttr->eRcMode;
                switch (stVencChnAttr.stRcAttr.eRcMode)
                {
                    case E_MI_VENC_RC_MODE_H264CBR:
                    case E_MI_VENC_RC_MODE_H265CBR:
                    case E_MI_VENC_RC_MODE_CBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Cbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264VBR:
                    case E_MI_VENC_RC_MODE_H265VBR:
                    case E_MI_VENC_RC_MODE_VBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Vbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264AVBR:
                    case E_MI_VENC_RC_MODE_H265AVBR:
                    case E_MI_VENC_RC_MODE_AVBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Avbr_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264FIXQP:
                    case E_MI_VENC_RC_MODE_H265FIXQP:
                    case E_MI_VENC_RC_MODE_FIXQP:
                        rcAttrSize = sizeof(MI_VENC_AttrH264FixQp_t);
                        break;
                    case E_MI_VENC_RC_MODE_H264UBR:
                    case E_MI_VENC_RC_MODE_H265UBR:
                    case E_MI_VENC_RC_MODE_UBR:
                        rcAttrSize = sizeof(MI_VENC_AttrH264Ubr_t);
                        break;
                    default:
                        IQSERVER_INFO("not support %d type!\n", stVencChnAttr.stRcAttr.eRcMode);
                        break;
                }

                if (u32CmdLen != bitSize + sizeof(MI_VENC_RcMode_e) + rcAttrSize)
                {
                    IQSERVER_ERR("para len err, cmd len is %u, bit size is %u\n", u32CmdLen, rcAttrSize);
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
            MI_VENC_RcParam_t *pRcParam = (void *)pISPBuf->stBuffArray.pBufAddr;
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
                    IQSERVER_ERR("para len err, cmd len is %u, bit size is %u\n", u32CmdLen, rcAttrSize);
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
    IQSERVER_INFO("ID = %5hu, cost time(us) = %7u\n", apiId, diff);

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
    MI_U32 apiLen;

    if (pCmdBuf == NULL || pGetBuf == NULL || pISPBuf == NULL)
    {
        IQSERVER_ERR("null point, pCmdBuf = %p, pGetBuf = %p, pISPBuf = %p\n", pCmdBuf, pGetBuf, pISPBuf);
        return -1;
    }

    if (pCmdBuf->stBuffArray.pBufAddr == NULL || pGetBuf->stBuffArray.pBufAddr == NULL
        || pISPBuf->stBuffArray.pBufAddr == NULL || u32CmdLen < 2)
    {
        IQSERVER_ERR("param error cmdlen = %u CmdBuf = %p GetBuf = %p, ISPBuf = %p\n", u32CmdLen,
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

    ret = MI_ISP_GetAll(u32IspDev, u32IspChn, apiId, &apiLen, (void *)pISPBuf->stBuffArray.pBufAddr);
    if (ret == 0)
        IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], pISPBuf->stBuffArray.pBufAddr, apiLen);

    switch (apiId)
    {
        case ID_API_MAINTOOL_BYPASS:
        {
            MI_ISP_IQ_ApiBypassType_t *stParam = NULL;

            if (u32CmdLen < 4)
            {
                IQSERVER_ERR("param error cmdlen = %u\n", u32CmdLen);
                ret = -1;
                break;
            }

            stParam = (void *)pISPBuf->stBuffArray.pBufAddr;
            paramNum = *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2);
            if (paramNum > API_PARAM_MAX_NUM || u32CmdLen < 4 + 4 * paramNum + sizeof(MI_U32))
            {
                IQSERVER_ERR("param error cmdlen = %u, paramNum = %d\n", u32CmdLen, paramNum);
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
            CusSensorI2cParam_t *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;
            MI_U32 *pParam;

            if (u32CmdLen < 4
                || u32CmdLen < 4 + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2) + 6 * sizeof(MI_U32))
            {
                IQSERVER_ERR("param error cmdlen = %u\n", u32CmdLen);
                ret = -1;
                break;
            }

            pParam = (void *)pCmdBuf->stBuffArray.pBufAddr + 4 + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2);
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
        case ID_API_CUS_AWB_HW_AVG_STATS:
        {
            ret = MI_ISP_AWB_GetAwbHwAvgStats(u32IspDev, u32IspChn, (void *)pISPBuf->stBuffArray.pBufAddr);
            if (ret == 0)
            {
                MI_U32 u32DataLen = sizeof(MI_ISP_AWB_HW_STATISTICS_t);

                IQSERVER_INFO("awb hw stats len is %u\n", u32DataLen);
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], pISPBuf->stBuffArray.pBufAddr, u32DataLen);
            }
            break;
        }
        case ID_API_CUS_AWB_HW_AVG_STATS_SHORT:
        {
            ret = MI_ISP_AWB_GetAwbHwAvgStatsShort(u32IspDev, u32IspChn, (void *)pISPBuf->stBuffArray.pBufAddr);
            if (ret == 0)
            {
                MI_U32 u32SkipLen = sizeof(MI_U32) * 2;
                MI_U32 u32DataLen = sizeof(MI_ISP_AWB_HW_STATISTICS_t) - u32SkipLen;

                IQSERVER_INFO("awb hw stats len is %u\n", u32DataLen);
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0],
                                  pISPBuf->stBuffArray.pBufAddr + u32SkipLen, u32DataLen);
            }
            break;
        }
        case ID_API_COMMON_CHANNEL_ID:
        {
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

            stParam->u32ChannelID = u32IspChn;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_ISP_API_CHANNEL_ID_TYPE_t));
            ret = 0;
            break;
        }
        case ID_API_COMMON_FileID:
        {
            MI_S32 file_id = _MI_IQSERVER_GetChipID(0);

            if (file_id == 0)
                file_id = _MI_IQSERVER_GetChipID(1);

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
            MI_IQSERVER_GetVifInfo();
            if (MI_IQSERVER_GetVifBySensorPadID(u32SensorPad, &u32VifDevId, NULL) != 0)
            {
                IQSERVER_ERR("can't get vif device by %u sensorpad.\n", u32SensorPad);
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
            MI_U32 *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

            memset(&stImageInfo, 0, sizeof(MI_IQSERVER_ImageInfo_t));
            MI_IQSERVER_GetCapturePictureInfo(&stImageInfo);
            *stParam = stImageInfo.u32CompressType;
            IQSERVER_INFO("raw compress is %u\n", stImageInfo.u32CompressType);
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            ret = 0;
            break;
        }
        case ID_API_COMMON_SENSOR_ID:
        {
            MI_U32 u32SensorPad = MI_IQSERVER_GetSensorPad();
            MI_U32 *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

            *stParam = u32SensorPad;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            ret = 0;
            break;
        }
        case ID_API_VIDEO_CHANNEL_ID:
        {
            MI_U32 u32VencChn = MI_IQSERVER_GetVencChannel();
            MI_ISP_API_CHANNEL_ID_TYPE_t *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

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
            MI_ISP_API_DEVICE_ID_TYPE_t *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

            stParam->u32DeviceID = u32IspDev;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_ISP_API_DEVICE_ID_TYPE_t));
            ret = 0;
            break;
        }
        case ID_API_VENC_ALG_PARAM:
        case ID_API_VENC_INFO_LOG:
        case ID_API_CTX_INFO_LOG:
        {
            MI_U32 u32InfoLen = 0;
            char *pBoardInfo = NULL;

            ret = MI_IQSERVER_GetBoardInfo(apiId, &pBoardInfo);
            if (ret == 0)
            {
                u32InfoLen = strlen(pBoardInfo);
                if (u32InfoLen > IQSERVER_GET_BUFF_SIZE - 8)
                    u32InfoLen = IQSERVER_GET_BUFF_SIZE - 8;
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], pBoardInfo, u32InfoLen);
            }
            free(pBoardInfo);
            break;
        }
        case ID_API_VIDEO_DEVICE_ID:
        {
            MI_U32 *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

            *stParam = g_vencDev;
            IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            ret = 0;
            break;
        }
        case ID_API_HDR_FUSION_TYPE:
        {
            MI_ISP_ChnParam_t stIspChnParam;
            MI_U32 *stParam = (void *)pISPBuf->stBuffArray.pBufAddr;

            memset(&stIspChnParam, 0, sizeof(MI_ISP_ChnParam_t));
            ret = MI_ISP_GetChnParam(u32IspDev, u32IspChn, &stIspChnParam);
            if (ret == 0)
            {
                *stParam = stIspChnParam.eHDRFusionType;
                IQSERVER_INFO("isp hdr funsion %d\n", *stParam);
                IQSERVER_PACK_API(pGetBuf, apiId, paramNum, paramOffset[0], stParam, sizeof(MI_U32));
            }
            break;
        }
        case ID_API_COMMON_IMAGE_RESOLUTION_ID:
        {
            MI_IQSERVER_ImageInfo_t image_info;
            MI_U32 image_type;

            if (u32CmdLen < 4
                || u32CmdLen < 4 + 4 * *(MI_U16 *)(pCmdBuf->stBuffArray.pBufAddr + 2) + sizeof(MI_U32))
            {
                IQSERVER_ERR("param error cmdlen = %u\n", u32CmdLen);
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
        default:
            break;
    }

    if (pGetBuf->stBuffArray.u32ContentSize)
        pGetBuf->u32Size = pGetBuf->stBuffArray.u32ContentSize;

    gettimeofday(&end, NULL);
    diff = 1000000 * (end.tv_sec - start.tv_sec) + end.tv_usec - start.tv_usec;
    IQSERVER_INFO("ID = %5hu, cost time(us) = %7u\n", apiId, diff);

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

    if (snprintf(filepath, sizeof(filepath), "%s%s", pDataPath,
                 eType == E_NIR_XML_DATA ? NIR_API_XML_FILE : ISP_API_XML_FILE)
        >= sizeof(filepath))
        IQSERVER_WARN("snprintf failed or string was truncated.\n");

    IQSERVER_INFO("ISP_API_XML .path=%s\n\n", filepath);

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
        printf("malloc xml buffer fail\n");
        munmap(xml_data_buf, stat_p.st_size);
        close(fd);
        return 0;
    }

    *data_size = stat_p.st_size;
    printf("[%s]:data_size=%d\n", __FUNCTION__, *data_size);
    memcpy(*pData, xml_data_buf, stat_p.st_size);
    munmap(xml_data_buf, stat_p.st_size);
    close(fd);

    return ret;
}
