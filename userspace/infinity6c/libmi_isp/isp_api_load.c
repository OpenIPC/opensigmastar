#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_iq.h"
#include "mi_isp_general.h"
#include "isp/mi_isp_api_id.h"

#define MI_CALI_SETAPI(DevId, Channel, ApiFuncId, u32Len, pData)   \
    {                                                              \
        MI_ISP_IQApiHeader_t stIspApiHeader;                       \
                                                                   \
        stIspApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t); \
        stIspApiHeader.u32DataLen = u32Len;                        \
        stIspApiHeader.u32CtrlID = ApiFuncId;                      \
        stIspApiHeader.u32DevId = DevId;                           \
        stIspApiHeader.u32Channel = Channel;                       \
        stIspApiHeader.s32Ret = 0;                                 \
        return MI_ISP_GENERAL_SetIspApiData(&stIspApiHeader, pData); \
    }

MI_U32 MI_ISP_IQ_ApiCrc32(MI_U8 *data, MI_U32 len)
{
    MI_U32 i;
    MI_U32 crc = 0xFFFFFFFF;

    for (i = 0; i < len; i++)
        crc -= data[i];

    return ~crc;
}

void MI_ISP_IQ_ApiDumpParam(MI_ISP_IQ_ApiParam_t param)
{
}

MI_S32 MI_ISP_IQ_ApiExecuteCmd(MI_U32 DevId, MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf)
{
    MI_S32 ret = MI_SUCCESS;
    MI_ISP_IQ_ExcuteCmdArray_t *sCmd = g_ispCmdTbl;
    MI_U16 u16ApiId = *(MI_U16 *)param_buf;
    MI_U16 u16ParamNum = *(MI_U16 *)(param_buf + sizeof(MI_U16));
    MI_U32 *pParamOffset = (MI_U32 *)(param_buf + sizeof(MI_U16) * 2);
    MI_U8 *pParamArray[6] = {NULL};
    MI_U16 i;

    if (u16ParamNum > 6)
        return -1;

    for (i = 0; i < u16ParamNum; i++)
        pParamArray[i] = param_buf + (4 + 4 * u16ParamNum) + pParamOffset[i];

    while (sCmd->callback != NULL)
    {
        if (sCmd->u32CmdType == cmd_type && sCmd->u16APIID == u16ApiId)
        {
            ret = sCmd->callback(DevId, Channel, pParamArray, u16ParamNum);
            if (ret == -1)
                printf("\nFailed !! API ID = %d ret = %d\n", sCmd->u16APIID, ret);
        }
        sCmd++;
    }

    return ret;
}

MI_S32 MI_ISP_IQ_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 user_key)
{
    MI_S32 ret = MI_SUCCESS;
    MI_ISP_IQ_ApiBinFile_t sBinFile;
    MI_U8 *pPacket;
    MI_U32 magicKey;
    MI_U32 datalen;
    MI_U32 checksumVer;
    MI_U32 ispVersion;
    MI_ISP_IQ_VersionInfoType_t sISPVersion;
    MI_ISP_IQ_VersionInfoType_t sSDKVersion;
    MI_ISP_IQ_ApiParam_t sParam;

    memset(&sParam, 0, sizeof(MI_ISP_IQ_ApiParam_t));

    memcpy(&sBinFile, bindata_buf, sizeof(MI_ISP_IQ_ApiBinFile_t));
    ispVersion = sBinFile.u32ISPVer;
    sISPVersion.stParaAPI.u32Major = ispVersion >> 16;
    sISPVersion.stParaAPI.u32Minor = ispVersion & 0xFFFF;
    magicKey = sBinFile.u32MagicKey;
    datalen = sBinFile.u32DataLen;
    checksumVer = sBinFile.u32Reserved[1] & 0xFF;
    pPacket = bindata_buf + sizeof(MI_ISP_IQ_ApiBinFile_t);

    if (checksumVer != 0 && sBinFile.u32Checksum != MI_ISP_IQ_ApiCrc32(pPacket, datalen))
    {
        printf("Checksum Version : 0x%2X\n", checksumVer);
        printf("Failed to Compare Checksum : 0x%8X\n", sBinFile.u32Checksum);
        return -1;
    }

    ret = MI_ISP_IQ_GetVersionInfo(DevId, Channel, &sSDKVersion);
    printf("[MAJOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Major,
           sISPVersion.stParaAPI.u32Major);
    printf("[MINOR]: ispversion(%d) in sdk, ispversion(%d) in binfile.\n", sSDKVersion.stParaAPI.u32Minor,
           sISPVersion.stParaAPI.u32Minor);

    if (sISPVersion.stParaAPI.u32Major != sSDKVersion.stParaAPI.u32Major)
    {
        printf("ooooops,SDK & iqbinfile major version is not match.\n");
        ret = -1;
    }

    if (sISPVersion.stParaAPI.u32Minor != sSDKVersion.stParaAPI.u32Minor)
        printf("warning warning!!!SDK & iqbinfile minor version is not match.\n");

    if (user_key != 0 && magicKey != user_key)
    {
        printf("Key check failed!\n");
        printf("Magic_key = 0x%x, User_key = 0x%x\n", magicKey, user_key);
        ret = -1;
    }

    if (ret == MI_SUCCESS)
    {
#ifdef ID_API_ISP_IQ_GROUP_HOLD
        MI_ISP_IQ_Bool_e GroupHold = E_SS_IQ_TRUE;

        MI_ISP_IQ_SetGroupHold(DevId, Channel, &GroupHold);
#endif
        while (datalen > 0)
        {
            memcpy(&sParam, pPacket, sizeof(MI_ISP_IQ_ApiParam_t));
            MI_ISP_IQ_ApiDumpParam(sParam);

            if (sParam.u32MagicKey != magicKey)
            {
                printf("Failed to Compare magic key : 0x%x\n", magicKey);
                ret = -1;
                break;
            }
            else
            {
                if (datalen < sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t)
                    || (MI_U32)sParam.sCmdheader.CmdLen > datalen - sizeof(MI_U32) - sizeof(MI_ISP_IQ_CmdHeader_t))
                {
                    ret = -1;
                    break;
                }

                ret = MI_ISP_IQ_ApiExecuteCmd(DevId, Channel, sParam.sCmdheader.CmdType,
                                              pPacket + sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t));
                datalen -= sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t) + sParam.sCmdheader.CmdLen;
                pPacket += sizeof(MI_U32) + sizeof(MI_ISP_IQ_CmdHeader_t) + sParam.sCmdheader.CmdLen;
            }
        }
#ifdef ID_API_ISP_IQ_GROUP_HOLD
        GroupHold = E_SS_IQ_FALSE;
        MI_ISP_IQ_SetGroupHold(DevId, Channel, &GroupHold);
#endif
    }

    return ret;
}

MI_S32 MI_ISP_IQ_ApiDisableAll(MI_U32 DevId, MI_U32 Channel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_ISP_IQ_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_U8 *bindata_buf, MI_U32 BIN_BUF_MAX_LEN,
                                    MI_ISP_IQ_CaliItem_e eCaliItem)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IQ_ApiCaliFile_t sCaliFile;
    MI_U8 checksumVersion;
    MI_U32 u32Crc = 0;
    MI_BOOL bSizeValid;

    if (BIN_BUF_MAX_LEN < sizeof(MI_ISP_IQ_ApiCaliFile_t))
        return -1;

    memcpy(&sCaliFile, bindata_buf, sizeof(MI_ISP_IQ_ApiCaliFile_t));
    checksumVersion = (sCaliFile.u32CaliVer >> 8) & 0xFF;
    bSizeValid =
        sCaliFile.u32DataSize >= sizeof(MI_ISP_IQ_ApiCaliFile_t) && sCaliFile.u32DataSize <= BIN_BUF_MAX_LEN;
    if (bSizeValid)
        u32Crc = MI_ISP_IQ_ApiCrc32(bindata_buf + sizeof(MI_ISP_IQ_ApiCaliFile_t),
                                    sCaliFile.u32DataSize - sizeof(MI_ISP_IQ_ApiCaliFile_t));

    if ((sCaliFile.u32CaliVer & 0xFF) < 4)
    {
        printf("[%s] Calibration data - Version = 0x%08X, Data size = NA, Checksum = NA\n", __FUNCTION__,
               sCaliFile.u32CaliVer);
        printf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X, Reserved[2] = 0x%08X, "
               "Reserved[3] = 0x%08X\n",
               __FUNCTION__, sCaliFile.u32DataSize, sCaliFile.u32Checksum, sCaliFile.u32Reserved[0],
               sCaliFile.u32Reserved[1]);
    }
    else
    {
        printf("[%s] Calibration data - Version = 0x%08X, Data size = 0x%08X, Checksum = 0x%08X(0x%08X)\n",
               __FUNCTION__, sCaliFile.u32CaliVer, sCaliFile.u32DataSize, sCaliFile.u32Checksum, u32Crc);
        printf("[%s] Calibration data - Reserved[0] = 0x%08X, Reserved[1] = 0x%08X\n", __FUNCTION__,
               sCaliFile.u32Reserved[0], sCaliFile.u32Reserved[1]);
    }

    if (checksumVersion == 0 || (bSizeValid && u32Crc == sCaliFile.u32Checksum))
    {
        printf("[%s] Input calibration success - Checksum correct! Cali Item = %s\n", __FUNCTION__,
               (eCaliItem == E_SS_CALI_ITEM_AWB)      ? " AWB"
               : (eCaliItem == E_SS_CALI_ITEM_OBC)    ? " OBC"
               : (eCaliItem == E_SS_CALI_ITEM_SDC)    ? " SDC"
               : (eCaliItem == E_SS_CALI_ITEM_LSC)    ? " LSC"
               : (eCaliItem == E_SS_CALI_ITEM_ALSC)   ? "ALSC"
               : (eCaliItem == E_SS_CALI_ITEM_AWB_EX) ? "AWB_EX"
               : (eCaliItem == E_SS_CALI_ITEM_FPN)    ? "FPN"
               : (eCaliItem == E_SS_CALI_ITEM_NE)     ? "NE"
                                                      : "UNKNOWN");

        switch (eCaliItem)
        {
            case E_SS_CALI_ITEM_AWB:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyAWB, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_OBC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyOBC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_SDC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplySDC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_ALSC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyALSC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_LSC:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyLSC, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_AWB_EX:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_40_ApplyAWB, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_FPN:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyFPN, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            case E_SS_CALI_ITEM_NE:
                MI_CALI_SETAPI(DevId, Channel, ID_API_CALIBRATION_30_ApplyNE, BIN_BUF_MAX_LEN, bindata_buf);
                break;
            default:
                printf("[%s:%d] eCaliItem is not support!\n", __FUNCTION__, __LINE__);
                return -1;
        }
    }
    else
    {
        s32Ret = -1;
        printf("[%s] Input calibration data - Checksum error!\n", __FUNCTION__);
    }

    return s32Ret;
}

MI_S32 MI_ISP_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, char *filepath, MI_U32 user_key)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 binBufMaxLen;
    char *binDataBuf;
    FILE *iqfp;

    iqfp = fopen(filepath, "rb");
    if (iqfp == NULL)
    {
        printf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, __FUNCTION__, filepath);
        return -1;
    }

    fseek(iqfp, 0, SEEK_END);
    binBufMaxLen = ftell(iqfp);
    binDataBuf = calloc(binBufMaxLen, 1);
    if (binDataBuf == NULL)
    {
        fclose(iqfp);
        return -1;
    }
    fseek(iqfp, 0, SEEK_SET);
    memset(binDataBuf, 0, binBufMaxLen);
    fread(binDataBuf, 1, binBufMaxLen, iqfp);

    if (binBufMaxLen < sizeof(MI_ISP_IQ_ApiBinFile_t)
        || ((MI_ISP_IQ_ApiBinFile_t *)binDataBuf)->u32DataLen > binBufMaxLen - sizeof(MI_ISP_IQ_ApiBinFile_t))
    {
        free(binDataBuf);
        fclose(iqfp);
        return -1;
    }

    MI_ISP_IQ_ApiDisableAll(DevId, Channel);
    s32Ret = MI_ISP_IQ_ApiCmdLoadBinFile(DevId, Channel, (MI_U8 *)binDataBuf, user_key);
    if (s32Ret != MI_SUCCESS)
        printf("******************** Load api bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    else
        printf("******************** Load api bin Success - %s ********************\n", filepath);

    free(binDataBuf);
    fclose(iqfp);

    return s32Ret;
}

MI_S32 MI_ISP_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CaliItem_e eCaliItem, char *filepath)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 binBufMaxLen;
    char *binDataBuf;
    FILE *iqfp;

    iqfp = fopen(filepath, "rb");
    if (iqfp == NULL)
    {
        printf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, __FUNCTION__, filepath);
        return -1;
    }

    fseek(iqfp, 0, SEEK_END);
    binBufMaxLen = ftell(iqfp);
    binDataBuf = calloc(binBufMaxLen, 1);
    if (binDataBuf == NULL)
    {
        fclose(iqfp);
        return -1;
    }
    fseek(iqfp, 0, SEEK_SET);
    memset(binDataBuf, 0, binBufMaxLen);
    fread(binDataBuf, 1, binBufMaxLen, iqfp);

    s32Ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, (MI_U8 *)binDataBuf, binBufMaxLen, eCaliItem);
    if (s32Ret != MI_SUCCESS)
        printf("******************** Load calibration bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    else
        printf("******************** Load calibration bin Success - %s  ********************\n", filepath);

    free(binDataBuf);
    fclose(iqfp);

    return s32Ret;
}
