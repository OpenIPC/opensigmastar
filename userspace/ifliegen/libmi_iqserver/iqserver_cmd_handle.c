#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>

#include "mi_sys.h"

#include "iqserver_type.h"
#include "iqserver_common.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_iq.h"
#include "iqserver_net_fun.h"
#include "iqserver_picture.h"
#include "iqserver_uart_func.h"

#define IQSERVER_ALIGN_UP(val, alignment) ((((val) + (alignment)-1) / (alignment)) * (alignment))
#define RAW_DATA_FILE "/tmp/raw_data.raw"

CustFunc gp_custFunc = NULL;

MI_S32 MI_IQSERVER_DownloadFile(MI_IQSERVER_Buff_t *pCmdBuf, MI_IQSERVER_Buff_t *pGetBuf)
{
    MI_S32 ret = -1;
    MI_U8 *pCmdData = (MI_U8 *)pCmdBuf->stBuffArray.pBufAddr;
    MI_U16 apiId = *(MI_U16 *)pCmdData;
    MI_U16 paramNum = 1;
    MI_U32 *paramOffset = (MI_U32 *)(pCmdData + 4);
    MI_U32 diff = 0;
    struct timeval start, end;

    gettimeofday(&start, NULL);

    if (pGetBuf->stBuffArray.pBufAddr == NULL)
        return -1;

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

            ret = MI_IQSERVER_CheckBuffSize(&pGetBuf->stBuffArray, IQSERVER_ALIGN_UP(data_size + 8, 64));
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
    IQSERVER_INFO("ID = %5u, cost time(us) = %7u\n", apiId, diff);

    return ret;
}

MI_S32 MI_IQSERVER_UploadFile(MI_IQSERVER_Buff_t *pCmdBuf)
{
    MI_S32 ret = -1;
    MI_U16 data_type = *(MI_U16 *)pCmdBuf->stBuffArray.pBufAddr;
    MI_U32 length = *(MI_U32 *)(pCmdBuf->stBuffArray.pBufAddr + 4);
    MI_U32 file_size = MI_IQSERVER_GetFileSize(RAW_DATA_FILE);

    if (length != file_size)
    {
        IQSERVER_ERR("data length(%u) is not equal to buff content size(%u)\n", length, file_size);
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

static MI_S32 _MI_IQSERVER_DefCustFunc(MI_U16 data_type, MI_U32 length, MI_U8 *data)
{
    IQSERVER_WARN("please call MI_IQSERVER_SetCustFunc() to set custom function\n");

    return 0;
}

MI_S32 MI_IQSERVER_SetInternalCustFunc(CustFunc pCustFun)
{
    gp_custFunc = pCustFun;

    return 0;
}

MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, MI_IQSERVER_Buff_t *pCmdData,
                              MI_IQSERVER_Buff_t *pGetBuf, MI_IQSERVER_Buff_t *pISPBuf)
{
    MI_S32 ret = -1;
    MI_U32 u32Dev = 0;
    MI_U32 u32Chn = 0;

    if (pGetBuf == NULL)
    {
        if (CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_MODE || CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_PIC
            || CmdHeader.CmdType == E_MI_IQSERVER_CMD_GET_API || CmdHeader.CmdType == E_MI_IQSERVER_CMD_DOWNLOAD_FILE)
            return -1;
    }
    else
    {
        pGetBuf->u32Type = E_MI_IQSERVER_BUFF_IQ;
        pGetBuf->stBuffArray.u32ContentSize = 0;
    }

    u32Dev = MI_IQSERVER_GetIspDevice();
    u32Chn = MI_IQSERVER_GetIspChannel();

    switch (CmdHeader.CmdType)
    {
        case E_MI_IQSERVER_CMD_CUST_DEF:
        {
            MI_U16 data_type = *(MI_U16 *)pCmdData->stBuffArray.pBufAddr;
            MI_U32 length = *(MI_U32 *)(pCmdData->stBuffArray.pBufAddr + 4);
            MI_U8 *addr = (MI_U8 *)pCmdData->stBuffArray.pBufAddr + 16;

            if (length != pCmdData->stBuffArray.u32ContentSize - 16)
            {
                IQSERVER_ERR("data length(%u) is not equal to buff content size(%u)\n", length,
                             pCmdData->stBuffArray.u32ContentSize - 16);
                if (pCmdData->stBuffArray.u32ContentSize < 16 || length > pCmdData->stBuffArray.u32ContentSize - 16)
                    break;
            }
            if (gp_custFunc == NULL)
                gp_custFunc = _MI_IQSERVER_DefCustFunc;
            ret = gp_custFunc(data_type, length, addr);
            break;
        }
        case E_MI_IQSERVER_CMD_SET_MODE:
            ret = 0;
            break;
        case E_MI_IQSERVER_CMD_GET_MODE:
            ret = MI_IQSERVER_GetCameraMode(pCmdData, pGetBuf);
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
            ret = MI_IQSERVER_DownloadFile(pCmdData, pGetBuf);
            break;
        case E_MI_IQSERVER_CMD_UPLOAD_FILE:
            ret = MI_IQSERVER_UploadFile(pCmdData);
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
            ret = MI_IQSERVER_MstNoBlockSend(Sock, (char *)&CmdResponse, sizeof(MI_IQSERVER_CmdResponse_t));
            break;
        case E_MI_IQSERVER_PROTOCOL_UART:
            ret = MI_IQSERVER_MstUartWrite(Sock, (char *)&CmdResponse, sizeof(MI_IQSERVER_CmdResponse_t));
            break;
        default:
            IQSERVER_ERR("not support %d protocol.", ProtocolType);
            return -1;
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
                u32Ret = MI_IQSERVER_MstNoBlockSend(Sock, p->pVirAddr, p->u32ContentSize);
            }
            else
            {
                switch (u32DataType)
                {
                    case E_MI_IQSERVER_BUFF_RAW:
                    case E_MI_IQSERVER_BUFF_ISP_OUT:
                    case E_MI_IQSERVER_BUFF_SCL_OUT:
                    case E_MI_IQSERVER_BUFF_RAW_STREAM:
                        u32Ret = MI_IQSERVER_MstNoBlockSend(Sock, p->pVirAddr, p->u32ContentSize);
                        break;
                    default:
                        u32Ret = MI_IQSERVER_MstNoBlockSend(Sock, p->pBufAddr, p->u32ContentSize);
                        break;
                }
            }
            usleep(1000);
        }
        else if (ProtocolType == E_MI_IQSERVER_PROTOCOL_UART)
        {
            if (p->u32MemType == E_MI_IQSERVER_MEM_MMA)
            {
                u32Ret = MI_IQSERVER_MstUartWrite(Sock, p->pVirAddr, p->u32ContentSize);
            }
            else
            {
                switch (u32DataType)
                {
                    case E_MI_IQSERVER_BUFF_RAW:
                    case E_MI_IQSERVER_BUFF_ISP_OUT:
                    case E_MI_IQSERVER_BUFF_SCL_OUT:
                    case E_MI_IQSERVER_BUFF_RAW_STREAM:
                        u32Ret = MI_IQSERVER_MstUartWrite(Sock, p->pVirAddr, p->u32ContentSize);
                        break;
                    default:
                        u32Ret = MI_IQSERVER_MstUartWrite(Sock, p->pBufAddr, p->u32ContentSize);
                        break;
                }
            }
        }
        u32Length += u32Ret;
        IQSERVER_INFO("send buff size:%u\n", u32Ret);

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
        IQSERVER_ERR("already send length:[%u], total:[%u]\n", u32Length, u32DataLen);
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
