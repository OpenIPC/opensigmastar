/*
 * Tuning over USB. The application owns the USB gadget and hands the control
 * transfers over:
 *   SetCmdData(LEN)   length of the next command, header included
 *   PutBuf            the command, in as many pieces as needed
 *   SetCmdData(TYPE)  what GetBuf reads: 1 the 32 byte answer, 0 the data
 *   GetBuf            the answer or the data, in as many pieces as needed
 */
#include <stdlib.h>
#include <string.h>

#include "iqserver_cmd_handle.h"
#include "iqserver_common.h"
#include "iqserver_mi_api.h"
#include "iqserver_type.h"
#include "iqserver_usb.h"
#include "mi_iqserver.h"

#define USB_CMD_BUF_SIZE (50 * 1024)
#ifdef CHIP_IFORD
#define USB_DATA_BUF_SIZE g_UsbBufSize

extern MI_U32 g_UsbBufSize;
#else
#define USB_DATA_BUF_SIZE (150 * 1024)
#endif
#define USB_RESPONSE_SIZE 32

/* What GetBuf reads. Other values are ignored. */
enum
{
    USB_READ_DATA,
    USB_READ_RESPONSE,
};

static struct
{
    MI_BOOL bOpen;
    MI_U16 u16CmdLen;
    MI_U16 u16CmdPos;
    MI_U16 u16ReadType;
    MI_U32 u32DataPos;
    MI_U8 *pCmdBuf; /* the command, then its answer */
    MI_IQSERVER_Buff_t stData;
    MI_IQSERVER_Buff_t stIspBuf;
} g_stUsb;

/* Read from a buffer of u32Size bytes. Returns the bytes copied, fewer than asked at its end. */
static MI_U32 _MI_IQSERVER_UsbCopy(void *pDst, MI_U32 u32Len, const void *pSrc, MI_U32 u32Pos, MI_U32 u32Size)
{
    if (pSrc == NULL || u32Pos >= u32Size)
        return 0;

    if (u32Len > u32Size - u32Pos)
        u32Len = u32Size - u32Pos;
    memcpy(pDst, (const char *)pSrc + u32Pos, u32Len);

    return u32Len;
}

/* Read from the last picture, or from all pictures of a raw stream one after the other. */
static void _MI_IQSERVER_UsbCopyPictures(char *pDst, MI_U32 u32Len)
{
    MI_U32 u32Pos = g_stUsb.u32DataPos;
    MI_U32 u32Copy = 0;
    MI_IQSERVER_BuffArray_t *p = NULL;

    for (p = &g_stUsb.stData.stBuffArray; p != NULL && u32Len > 0; p = p->next)
    {
        if (u32Pos >= p->u32ContentSize)
        {
            u32Pos -= p->u32ContentSize;
            continue;
        }
        u32Copy = _MI_IQSERVER_UsbCopy(pDst, u32Len, p->pVirAddr != NULL ? p->pVirAddr : p->pBufAddr, u32Pos,
                                       p->u32ContentSize);
        pDst += u32Copy;
        u32Len -= u32Copy;
        u32Pos = 0;
    }
}

/* Give back a picture that the last command left for GetBuf. */
static void _MI_IQSERVER_UsbReleasePicture(void)
{
    MI_IQSERVER_BuffArray_t *pHead = &g_stUsb.stData.stBuffArray;

    if (g_stUsb.stData.u32Type == E_MI_IQSERVER_BUFF_IQ)
        return;

    if (pHead->u64Handle)
    {
        if (pHead->u32MemType == E_MI_IQSERVER_MEM_SYS)
            MI_SYS_ChnOutputPortPutBuf(pHead->u64Handle);
        else if (pHead->u32MemType == E_MI_IQSERVER_MEM_MMA)
            MI_IQSERVER_FreeDmaBuffer(pHead->u64Handle, pHead->pVirAddr, pHead->u32ContentSize);
    }
    MI_IQSERVER_DestroyData(&g_stUsb.stData);

    g_stUsb.stData.u32Size = 0;
    pHead->u64Handle = 0;
    pHead->u32MemType = E_MI_IQSERVER_MEM_SYS;
    pHead->u32ContentSize = 0;
    pHead->pVirAddr = NULL;
}

void MI_IQSERVER_UsbClose(void)
{
    _MI_IQSERVER_UsbReleasePicture();
    if (g_stUsb.stIspBuf.stBuffArray.pBufAddr != NULL)
        MI_ISP_Free_IQDataBuf(g_stUsb.stIspBuf.stBuffArray.pBufAddr);
    free(g_stUsb.pCmdBuf);
    free(g_stUsb.stData.stBuffArray.pBufAddr);
    memset(&g_stUsb, 0, sizeof(g_stUsb));
}

MI_S32 MI_IQSERVER_UsbOpen(void)
{
    MI_S32 ret = 0;

    if (g_stUsb.bOpen)
        return MI_IQSERVER_OK;

    memset(&g_stUsb, 0, sizeof(g_stUsb));
    ret = MI_ISP_Alloc_IQDataBuf(USB_CMD_BUF_SIZE, &g_stUsb.stIspBuf.stBuffArray.pBufAddr);
    if (ret != 0)
    {
        IQSERVER_ERR("alloc isp buffer failed:%d\n", ret);
        g_stUsb.stIspBuf.stBuffArray.pBufAddr = NULL;
        return ret;
    }
    g_stUsb.stIspBuf.stBuffArray.u32BuffSize = USB_CMD_BUF_SIZE;

    g_stUsb.pCmdBuf = calloc(1, USB_CMD_BUF_SIZE + USB_RESPONSE_SIZE);
    g_stUsb.stData.stBuffArray.pBufAddr = calloc(1, USB_DATA_BUF_SIZE);
    if (g_stUsb.pCmdBuf == NULL || g_stUsb.stData.stBuffArray.pBufAddr == NULL)
    {
        IQSERVER_ERR("malloc buffer failed\n");
        MI_IQSERVER_UsbClose();
        return -1;
    }
    g_stUsb.stData.stBuffArray.u32BuffSize = USB_DATA_BUF_SIZE;
    g_stUsb.bOpen = TRUE;

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_SetCmdData(MI_IQSERVER_CMD_TYPE_e type, void *data, MI_U32 len)
{
    MI_U16 u16Value = 0;

    if (data == NULL || len < sizeof(u16Value))
    {
        IQSERVER_ERR("data is invalid.\n");
        return -1;
    }
    memcpy(&u16Value, data, sizeof(u16Value));

    switch (type)
    {
        case E_MI_IQSERVER_USB_CMD_LEN:
            _MI_IQSERVER_UsbReleasePicture();
            g_stUsb.u16ReadType = USB_READ_DATA;
            g_stUsb.u16CmdPos = 0;
            g_stUsb.u32DataPos = 0;
            g_stUsb.u16CmdLen = u16Value;
            break;
        case E_MI_IQSERVER_USB_CMD_TYPE:
            g_stUsb.u16ReadType = u16Value;
            break;
        default:
            IQSERVER_ERR("usb cmd type %d not support.\n", type);
            return -1;
    }

    return MI_IQSERVER_OK;
}

static void _MI_IQSERVER_UsbRunCmd(void)
{
    MI_S32 ret = -1;
    MI_IQSERVER_Buff_t stCmdData;
    MI_IQSERVER_CmdHeader_t stCmdHeader;
    MI_S32 as32Response[USB_RESPONSE_SIZE / sizeof(MI_S32)] = {0};

#ifndef CHIP_IFORD
    g_stUsb.stData.u32Size = 0;
#endif
    if (g_stUsb.u16CmdLen >= sizeof(stCmdHeader))
    {
        memset(&stCmdData, 0, sizeof(stCmdData));
        memcpy(&stCmdHeader, g_stUsb.pCmdBuf, sizeof(stCmdHeader));
        stCmdData.stBuffArray.pBufAddr = g_stUsb.pCmdBuf + sizeof(stCmdHeader);
        stCmdData.stBuffArray.u32ContentSize = g_stUsb.u16CmdLen - sizeof(stCmdHeader);
        if (stCmdHeader.CmdLen <= stCmdData.stBuffArray.u32ContentSize)
            ret = MI_IQSERVER_ProcessCmd(stCmdHeader, &stCmdData, &g_stUsb.stData, &g_stUsb.stIspBuf);
    }

    if (ret == 0)
    {
        as32Response[1] = g_stUsb.stData.u32Size;
    }
    else
    {
        IQSERVER_WARN("Process Command error or not support ret = 0x%x\n", ret);
        as32Response[0] = -1;
        g_stUsb.stData.u32Size = 0;
        if (g_stUsb.stData.stBuffArray.pBufAddr != NULL)
            memset(g_stUsb.stData.stBuffArray.pBufAddr, 0, g_stUsb.stData.stBuffArray.u32BuffSize);
    }
    memcpy(g_stUsb.pCmdBuf + g_stUsb.u16CmdPos, as32Response, USB_RESPONSE_SIZE);
}

MI_S32 MI_IQSERVER_PutBuf(void *data, MI_S32 len)
{
    if (len > USB_CMD_BUF_SIZE - g_stUsb.u16CmdPos)
    {
        IQSERVER_ERR("receive cmd len %d exceed max size %d\n", len, USB_CMD_BUF_SIZE);
        return -1;
    }

    if (g_stUsb.u16CmdPos >= g_stUsb.u16CmdLen)
        return MI_IQSERVER_OK;

    if (data == NULL || len < 0 || !g_stUsb.bOpen)
        return -1;

    memcpy(g_stUsb.pCmdBuf + g_stUsb.u16CmdPos, data, len);
    g_stUsb.u16CmdPos += len;
    if (g_stUsb.u16CmdPos >= g_stUsb.u16CmdLen)
        _MI_IQSERVER_UsbRunCmd();

    return MI_IQSERVER_OK;
}

MI_S32 MI_IQSERVER_GetBuf(void *data, MI_S32 len)
{
    MI_IQSERVER_BuffArray_t *pHead = &g_stUsb.stData.stBuffArray;

    if (data == NULL || len < 0)
        return -1;

    if (g_stUsb.u16ReadType > USB_READ_RESPONSE)
        return MI_IQSERVER_OK;

    /* What lies behind the end reads as zero. */
    memset(data, 0, len);
    if (g_stUsb.u16ReadType == USB_READ_RESPONSE)
    {
        _MI_IQSERVER_UsbCopy(data, len, g_stUsb.pCmdBuf, g_stUsb.u16CmdPos, USB_CMD_BUF_SIZE + USB_RESPONSE_SIZE);
        return MI_IQSERVER_OK;
    }

    if (g_stUsb.stData.u32Type == E_MI_IQSERVER_BUFF_IQ)
    {
#ifdef CHIP_IFORD
        if (g_stUsb.u32DataPos + len <= pHead->u32BuffSize)
#endif
            _MI_IQSERVER_UsbCopy(data, len, pHead->pBufAddr, g_stUsb.u32DataPos, pHead->u32BuffSize);
        g_stUsb.u32DataPos += len;
        return MI_IQSERVER_OK;
    }

    _MI_IQSERVER_UsbCopyPictures(data, len);
    g_stUsb.u32DataPos += len;
    if (g_stUsb.u32DataPos >= g_stUsb.stData.u32Size)
        _MI_IQSERVER_UsbReleasePicture();

    return MI_IQSERVER_OK;
}
