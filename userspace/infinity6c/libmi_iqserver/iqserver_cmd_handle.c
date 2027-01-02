#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>

#include "iqserver_cmd_handle.h"
#include "iqserver_common.h"
#include "iqserver_iq.h"
#include "iqserver_mi_api.h"
#include "iqserver_net_fun.h"
#include "iqserver_picture.h"
#include "iqserver_type.h"
#include "iqserver_uart_func.h"

#define RAW_DATA_FILE "/tmp/raw_data.raw"
#define RAW_INPUT_FPS 30

IQSERVER_LOCAL_BEGIN

CustFunc g_CustFunc = NULL;

IQSERVER_LOCAL_END

static pthread_t threadVpeInput;
static int RawInputThreadExist = 0;

MI_S32 MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_U8 *pCmdData = pCmdBuf->stBuffArray.pBufAddr;
    MI_U16 apiId = *(MI_U16 *)pCmdData;
    MI_U16 paramNum = 1;
    MI_U32 *paramOffset = (MI_U32 *)(pCmdData + 4);
    MI_U32 diff = 0;
    struct timeval start, end;

    gettimeofday(&start, NULL);

#ifdef CHIP_IFORD
    if (pGetBuf->stBuffArray.pBufAddr == NULL)
        return -1;

#endif
    switch (apiId)
    {
        case E_ISP_XML_DATA:
        case E_NIR_XML_DATA:
        {
            MI_S32 data_size = 0;
            char *pData = NULL;
            char *pDataPath = MI_IQSERVER_GetIQDataPath();

            ret = MI_IQSERVER_LoadIQXml(apiId, pDataPath, &pData, &data_size);
            if (ret == -1)
            {
                IQSERVER_ERR("not found isp/nir api xml!\n");
                break;
            }

#ifdef CHIP_IFORD
            ret = MI_IQSERVER_CheckBuffSize(&pGetBuf->stBuffArray, (data_size + 8 + 31) / 32 * 32);
#else
            ret = MI_IQSERVER_CheckBuffSize(&pGetBuf->stBuffArray, data_size + 8);
#endif
            if (ret != -1)
            {
                pGetBuf->stBuffArray.u32ContentSize = data_size + 8;
                pGetBuf->u32Size = data_size + 8;
                paramOffset[0] = 0;
                memcpy(pGetBuf->stBuffArray.pBufAddr, &apiId, sizeof(MI_U16));
                memcpy(pGetBuf->stBuffArray.pBufAddr + 2, &paramNum, sizeof(MI_U16));
                memcpy(pGetBuf->stBuffArray.pBufAddr + 4, paramOffset, sizeof(MI_U32));
                memcpy(pGetBuf->stBuffArray.pBufAddr + 8, pData, data_size);
            }

            if (pData)
                free(pData);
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

#ifdef CHIP_IFORD
void *PutVpeRawDataThread(void *args)
#else
static void *PutVpeRawDataThread(void *args)
#endif
{
#ifdef CHIP_IFORD
    MI_S32 ret = 0;
#else
    MI_S32 ret = -1;
#endif
    MI_S32 src_fd = -1;
    time_t stTime = 0;
    MI_S32 s32RawSize = 0;
    MI_U32 u32FrameSize = 0;
    MI_U64 u64vifSideBandMsg = 0;
    MI_SYS_BUF_HANDLE hHandle = 0;
    MI_IQSERVER_RawDataInfo_t stRawInfo;
    MI_SYS_BindType_e bindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_U32 u32IspDev = 0;
    MI_U32 u32IspChn = 0;
    MI_SYS_BufConf_t stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BufInfo_t stVifBufInfo;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_SYS_ChnPort_t stIspChnInput;
    MI_SYS_ChnPort_t stVifChnOutput;
    MI_ISP_ChnParam_t stChannelIspParam;

    RawInputThreadExist = 1;
    pthread_detach(pthread_self());

    memset(&stBufConf, 0, sizeof(MI_SYS_BufConf_t));
    memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stIspChnInput, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifChnOutput, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stVifBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    memset(&stSrcChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    memset(&stDstChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    src_fd = open(RAW_DATA_FILE, O_RDONLY);
    if (src_fd < 0)
    {
        IQSERVER_ERR("open %s fail!\n", RAW_DATA_FILE);
        goto Thread_Exit;
    }

    s32RawSize = MI_IQSERVER_GetFileSize(RAW_DATA_FILE);
    if (s32RawSize < 0)
    {
        IQSERVER_ERR("get raw file size fail.\n");
        goto Thread_Exit;
    }

    MI_IQSERVER_GetRawInfo(&stRawInfo);
    u32IspDev = MI_IQSERVER_GetIspDevice();
    u32IspChn = MI_IQSERVER_GetIspChannel();

    stDstChnPort.eModId = E_MI_MODULE_ID_ISP;
    stDstChnPort.u32DevId = u32IspDev;
    stDstChnPort.u32ChnId = u32IspChn;
    stDstChnPort.u32PortId = 0;
    ret = MI_SYS_GetBindbyDest(0, &stDstChnPort, &stSrcChnPort, &bindType);
    if (ret != 0)
    {
        IQSERVER_ERR("get isp bind vif fail\n");
        goto Thread_Exit;
    }

    if (stSrcChnPort.eModId != E_MI_MODULE_ID_VIF)
        goto Thread_Exit;

    IQSERVER_INFO("isp bind mod is %d, dev is %d, chn is %d\n", stSrcChnPort.eModId, stSrcChnPort.u32DevId,
                  stSrcChnPort.u32ChnId);

    stVifChnOutput.eModId = E_MI_MODULE_ID_VIF;
    stVifChnOutput.u32DevId = stSrcChnPort.u32DevId;
    stVifChnOutput.u32ChnId = stSrcChnPort.u32ChnId;
    stVifChnOutput.u32PortId = stSrcChnPort.u32PortId;

    stIspChnInput.eModId = E_MI_MODULE_ID_ISP;
    stIspChnInput.u32DevId = u32IspDev;
    stIspChnInput.u32ChnId = u32IspChn;
    stIspChnInput.u32PortId = 0;

    memset(&stChannelIspParam, 0, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_GetChnParam(0, u32IspChn, &stChannelIspParam);

    stBufConf.eBufType = E_MI_SYS_BUFDATA_FRAME;
    stBufConf.u64TargetPts = time(&stTime);
    stBufConf.stFrameCfg.eFormat = stRawInfo.u32PixelFormat;
    stBufConf.stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    stBufConf.stFrameCfg.u16Width = stRawInfo.u32PicWidth;
    if (stChannelIspParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF)
    {
        IQSERVER_INFO("hdr type is %d\n", stChannelIspParam.eHDRType);
        stBufConf.stFrameCfg.u16Height = stRawInfo.u32PicHeight * 2;
    }
    else
    {
        stBufConf.stFrameCfg.u16Height = stRawInfo.u32PicHeight;
    }

    ret = MI_SYS_UnBindChnPort(0, &stSrcChnPort, &stDstChnPort);
    MI_SYS_SetChnOutputPortDepth(0, &stVifChnOutput, 1, 4);

    while (!MI_IQSERVER_GetRawInputExitFlag())
    {
        if (MI_SYS_ChnOutputPortGetBuf(&stVifChnOutput, &stVifBufInfo, &hHandle) == 0)
        {
            MI_SYS_ChnOutputPortPutBuf(hHandle);
            u64vifSideBandMsg = stVifBufInfo.u64SidebandMsg;

            if (MI_SYS_ChnInputPortGetBuf(&stIspChnInput, &stBufConf, &stBufInfo, &hHandle, 0) == 0)
            {
                u32FrameSize = stBufInfo.stFrameData.u32BufSize;
                stBufInfo.u64SidebandMsg = u64vifSideBandMsg;

                if (u32FrameSize == 0 || s32RawSize % u32FrameSize != 0)
                {
                    IQSERVER_ERR("raw data file size not match frame size.\n");
                    MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
                    break;
                }

                if (MI_IQSERVER_GetOneFrame(src_fd, stBufInfo.stFrameData.pVirAddr[0], u32FrameSize) == 1)
                {
                    MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, FALSE);
                }
                else
                {
                    IQSERVER_INFO("get frame fail, Drop \n");
                    MI_SYS_ChnInputPortPutBuf(hHandle, &stBufInfo, TRUE);
                }
            }
        }
        usleep(30 * 1000);
    }

Thread_Exit:
    if (src_fd >= 0)
        close(src_fd);
    remove(RAW_DATA_FILE);
    RawInputThreadExist = 0;
    if (ret == 0)
        MI_SYS_BindChnPort2(0, &stSrcChnPort, &stDstChnPort, RAW_INPUT_FPS, RAW_INPUT_FPS,
                            E_MI_SYS_BIND_TYPE_FRAME_BASE, 0);
    pthread_exit(NULL);
}

MI_S32 MI_IQSERVER_PutRawData(void)
{
    if (!RawInputThreadExist)
        pthread_create(&threadVpeInput, NULL, PutVpeRawDataThread, NULL);

    return 0;
}

#ifdef CHIP_IFORD
MI_S32 MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen)
#else
MI_S32 MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen, MI_IQSERVER_Buff_t *pGetBuf)
#endif
{
    MI_S32 ret = -1;
    MI_U16 data_type = *(MI_U16 *)pCmdBuf->stBuffArray.pBufAddr;
    MI_U32 length = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4);
    MI_U32 file_size = MI_IQSERVER_GetFileSize(RAW_DATA_FILE);

    if (length != file_size)
    {
        IQSERVER_ERR("data length(%d) is not equal to buff content size(%d)\n", length, file_size);
        return ret;
    }

    switch (data_type)
    {
        case E_RAW_DATA:
            ret = MI_IQSERVER_PutRawData();
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data)
{
    IQSERVER_WARN("please call MI_IQSERVER_SetCustFunc() to set custom function\n");

    return 0;
}

MI_S32 MI_IQSERVER_SetInternalCustFunc(CustFunc pCustFun)
{
    g_CustFunc = pCustFun;

    return 0;
}

MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, MI_IQSERVER_Buff_t *pCmdData,
                              MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    MI_S32 ret = -1;
    MI_U32 u32Dev = 0;
    MI_U32 u32Chn = 0;

    if (pGetBuf)
    {
        pGetBuf->u32Type = E_MI_IQSERVER_BUFF_IQ;
        pGetBuf->stBuffArray.u32ContentSize = 0;
    }
#ifdef CHIP_IFORD
    else if (CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_MODE || CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_PIC
             || CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_API || CmdHeader.CmdType == E_MI_IQSERVER_CMD_DOWNLOAD_FILE)
    {
        return -1;
    }
#endif

    u32Dev = MI_IQSERVER_GetIspDevice();
    u32Chn = MI_IQSERVER_GetIspChannel();

    switch (CmdHeader.CmdType)
    {
        case E_MI_IQSERVER_CMD_CUST_DEF:
        {
            MI_U16 data_type = *(MI_U16 *)pCmdData->stBuffArray.pBufAddr;
            MI_U32 length = *(MI_U32 *)(pCmdData->stBuffArray.pBufAddr + 4);
            MI_U8 *addr = pCmdData->stBuffArray.pBufAddr + 16;

            if (length != pCmdData->stBuffArray.u32ContentSize - 16)
            {
                IQSERVER_ERR("data length(%d) is not equal to buff content size(%d)\n", length,
                             pCmdData->stBuffArray.u32ContentSize - 16);
            }
            if (pCmdData->stBuffArray.u32ContentSize < 16 || length > pCmdData->stBuffArray.u32ContentSize - 16)
                break;
            if (g_CustFunc == NULL)
                g_CustFunc = _MI_IQSERVER_DefCustFunc;
            ret = g_CustFunc(data_type, length, addr);
            break;
        }
        case E_MI_IQSERVER_CMD_SET_MODE:
            ret = 0;
            break;
        case E_MI_IQSERVER_CMD_GET_MODE:
            MI_IQSERVER_GetCameraMode(pCmdData, CmdHeader.CmdLen, pGetBuf);
            ret = 0;
            break;
        case E_MI_IQSERVER_CMD_GET_PIC:
            ret = MI_IQSERVER_GetPicture(u32Dev, u32Chn, pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        case E_MI_IQSERVER_CMD_SET_API:
            ret = MI_IQSERVER_SetApi(u32Dev, u32Chn, pCmdData, CmdHeader.CmdLen, pISPBuf);
            break;
        case E_MI_IQSERVER_CMD_GET_API:
            ret = MI_IQSERVER_GetApi(u32Dev, u32Chn, pCmdData, CmdHeader.CmdLen, pGetBuf, pISPBuf);
            break;
        case E_MI_IQSERVER_CMD_DOWNLOAD_FILE:
            ret = MI_IQSERVER_DownloadFile(pCmdData, CmdHeader.CmdLen, pGetBuf);
            break;
        case E_MI_IQSERVER_CMD_UPLOAD_FILE:
#ifdef CHIP_IFORD
            ret = MI_IQSERVER_UploadFile(pCmdData, CmdHeader.CmdLen);
#else
            ret = MI_IQSERVER_UploadFile(pCmdData, CmdHeader.CmdLen, pGetBuf);
#endif
            break;
        default:
            IQSERVER_WARN("cmd type not support:%d\n", CmdHeader.CmdType);
            break;
    }

    return ret;
}

MI_S32 MI_IQSERVER_SendResponseHeader(void *pHandle, MI_IQSERVER_ResCode_e ResCode, MI_U32 DataLen,
                                      MI_IQSERVER_ProtocolType_e ProtocolType)
{
    MI_S32 ret = 0;
    MI_IQSERVER_CmdResponse_t CmdResponse;
    MI_S32 Sock = -1;

    if (pHandle == NULL)
        return -1;

    Sock = *(MI_S32 *)pHandle;
    CmdResponse.ResCode = ResCode;
    CmdResponse.DataLen = DataLen;

    switch (ProtocolType)
    {
        case E_MI_IQSERVER_PROTOCOL_NETWORK:
            ret = mst_NoBlock_Send(Sock, (char *)&CmdResponse, sizeof(MI_IQSERVER_CmdResponse_t));
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            ret = mst_UartWrite(Sock, (char *)&CmdResponse, sizeof(MI_IQSERVER_CmdResponse_t));
            break;
        default:
            IQSERVER_ERR("not support %d protocol.", ProtocolType);
            break;
    }

    if (ret != sizeof(MI_IQSERVER_CmdResponse_t))
        return -1;

    return 0;
}

MI_S32 MI_IQSERVER_SendResponseData(void *pHandle, MI_IQSERVER_Buff_t *pBuffer, MI_U32 u32DataLen,
                                    MI_IQSERVER_ProtocolType_e ProtocolType)
{
    MI_U32 u32Ret = 0;
    MI_U32 u32Length = 0;
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_BuffArray_t *pnext = NULL;
    MI_S32 Sock = -1;
    int u32DataType = 0;

    if (pHandle == NULL || pBuffer == NULL || u32DataLen == 0)
        return -1;

    Sock = *(MI_S32 *)pHandle;
    p = &pBuffer->stBuffArray;
    u32DataType = pBuffer->u32Type;

    while (1)
    {
        if (ProtocolType == E_MI_IQSERVER_PROTOCOL_NETWORK)
        {
            if (p->u32MemType == E_MI_IQSERVER_MEM_MMA)
            {
                u32Ret = mst_NoBlock_Send(Sock, p->pVirAddr, p->u32ContentSize);
            }
            else
            {
                switch (u32DataType)
                {
                    case E_MI_IQSERVER_BUFF_RAW:
                    case E_MI_IQSERVER_BUFF_ISP_OUT:
                    case E_MI_IQSERVER_BUFF_SCL_OUT:
                    case E_MI_IQSERVER_BUFF_RAW_STREAM:
                        u32Ret = mst_NoBlock_Send(Sock, p->pVirAddr, p->u32ContentSize);
                        break;
                    default:
                        u32Ret = mst_NoBlock_Send(Sock, p->pBufAddr, p->u32ContentSize);
                        break;
                }
            }
            usleep(1000);
        }
        else if (ProtocolType == E_MI_IQSERVER_PROTOCOL_UART)
        {
            if (p->u32MemType == E_MI_IQSERVER_MEM_MMA)
            {
                u32Ret = mst_UartWrite(Sock, p->pVirAddr, p->u32ContentSize);
            }
            else
            {
                switch (u32DataType)
                {
                    case E_MI_IQSERVER_BUFF_RAW:
                    case E_MI_IQSERVER_BUFF_ISP_OUT:
                    case E_MI_IQSERVER_BUFF_SCL_OUT:
                    case E_MI_IQSERVER_BUFF_RAW_STREAM:
                        u32Ret = mst_UartWrite(Sock, p->pVirAddr, p->u32ContentSize);
                        break;
                    default:
                        u32Ret = mst_UartWrite(Sock, p->pBufAddr, p->u32ContentSize);
                        break;
                }
            }
        }
        u32Length += u32Ret;
        IQSERVER_INFO("send buff size:%d\n", u32Ret);

        if (p->next == NULL)
            break;
        p = p->next;
    }

    while (p)
    {
        pnext = p->back;
        if (p->u32MemType == E_MI_IQSERVER_MEM_SYS)
        {
            if (p->u64Handle)
            {
                IQSERVER_INFO("free sys hanlder is %lld\n", p->u64Handle);
                MI_SYS_ChnOutputPortPutBuf(p->u64Handle);
            }
        }
        else if (p->u32MemType == E_MI_IQSERVER_MEM_MMA)
        {
            if (p->u64Handle)
                MI_IQSERVER_FreeDmaBuffer(p->u64Handle, p->pVirAddr, p->u32ContentSize);
        }

        if (&pBuffer->stBuffArray != p)
        {
            if (p->pBufAddr)
                free(p->pBufAddr);
            free(p);
            pnext->next = NULL;
        }
        p = pnext;
    }

    if (u32Length != u32DataLen)
    {
        IQSERVER_ERR("already send length:[%d], total:[%d]\n", u32Length, u32DataLen);
        return -1;
    }

    return 0;
}

void MI_IQSERVER_DestroyData(MI_IQSERVER_Buff_t *pBuffer)
{
    MI_IQSERVER_BuffArray_t *p = NULL;
    MI_IQSERVER_BuffArray_t *pHead = &pBuffer->stBuffArray;
    MI_IQSERVER_BuffArray_t *pNext = NULL;

    p = pHead->next;
    while (p)
    {
        if (p->u32MemType == E_MI_IQSERVER_MEM_SYS)
        {
            if (p->u64Handle)
                MI_SYS_ChnOutputPortPutBuf(p->u64Handle);
        }
        else if (p->u32MemType == E_MI_IQSERVER_MEM_MMA)
        {
            if (p->u64Handle)
                MI_IQSERVER_FreeDmaBuffer(p->u64Handle, p->pVirAddr, p->u32ContentSize);
        }

        pNext = p->next;
        pHead->next = pNext;
        if (p->pBufAddr)
            free(p->pBufAddr);
        free(p);
        p = pNext;
    }
}

/* Give back every picture a command left in the buffer, the first one too. */
void MI_IQSERVER_ReleaseData(MI_IQSERVER_Buff_t *pBuffer)
{
    MI_IQSERVER_BuffArray_t *pHead = &pBuffer->stBuffArray;

    if (pHead->u64Handle)
    {
        if (pHead->u32MemType == E_MI_IQSERVER_MEM_SYS)
            MI_SYS_ChnOutputPortPutBuf(pHead->u64Handle);
        else if (pHead->u32MemType == E_MI_IQSERVER_MEM_MMA)
            MI_IQSERVER_FreeDmaBuffer(pHead->u64Handle, pHead->pVirAddr, pHead->u32ContentSize);
    }
    MI_IQSERVER_DestroyData(pBuffer);

    pBuffer->u32Size = 0;
    pHead->u64Handle = 0;
    pHead->u32MemType = E_MI_IQSERVER_MEM_SYS;
    pHead->u32ContentSize = 0;
    pHead->pVirAddr = NULL;
}
