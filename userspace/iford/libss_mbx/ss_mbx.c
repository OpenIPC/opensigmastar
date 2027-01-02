#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "ss_mbx.h"

typedef struct
{
    unsigned char    u8Class;
    SS_Mailbox_Msg_t stMsg;
    int              s32TimeoutMs;
} SS_Mailbox_Recv_t;

#define SS_MBX_DEV     "/dev/ss_mbx"
#define SS_MBX_ENABLE  _IOW('M', 0, unsigned char)
#define SS_MBX_DISABLE _IOW('M', 1, unsigned char)
#define SS_MBX_SEND    _IOW('M', 2, SS_Mailbox_Msg_t)
#define SS_MBX_RECV    _IOR('M', 3, SS_Mailbox_Recv_t)

struct
{
    int s32Fd;
} g_stMbxRes;

int SS_Mailbox_Init(void)
{
    int fd;

    if (g_stMbxRes.s32Fd)
        return SS_MBX_OK;

    fd = open(SS_MBX_DEV, O_WRONLY);
    if (fd < 0)
    {
        printf("open mbx dev %s error.\n", SS_MBX_DEV);
        return SS_MBX_E_OPEN;
    }

    g_stMbxRes.s32Fd = fd;
    return SS_MBX_OK;
}

int SS_Mailbox_Deinit(void)
{
    if (!g_stMbxRes.s32Fd)
    {
        printf("mbx not init.\n");
        return SS_MBX_E_NOINIT;
    }

    close(g_stMbxRes.s32Fd);
    g_stMbxRes.s32Fd = 0;
    return SS_MBX_OK;
}

int SS_Mailbox_Enable(unsigned char u8Class)
{
    if (!g_stMbxRes.s32Fd)
    {
        printf("mbx not init.\n");
        return SS_MBX_E_NOINIT;
    }

    return ioctl(g_stMbxRes.s32Fd, SS_MBX_ENABLE, &u8Class);
}

int SS_Mailbox_Disable(unsigned char u8Class)
{
    if (!g_stMbxRes.s32Fd)
    {
        printf("mbx not init.\n");
        return SS_MBX_E_NOINIT;
    }

    return ioctl(g_stMbxRes.s32Fd, SS_MBX_DISABLE, &u8Class);
}

int SS_Mailbox_SendMsg(SS_Mailbox_Msg_t *pstMsg)
{
    SS_Mailbox_Msg_t stMsg;

    if (!g_stMbxRes.s32Fd)
    {
        printf("mbx not init.\n");
        return SS_MBX_E_NOINIT;
    }

    stMsg = *pstMsg;
    return ioctl(g_stMbxRes.s32Fd, SS_MBX_SEND, &stMsg);
}

int SS_Mailbox_RecvMsg(unsigned char u8Class, SS_Mailbox_Msg_t *pstMsg, int s32TimeoutMs)
{
    SS_Mailbox_Recv_t stRecv = {0};
    int               ret;

    if (!g_stMbxRes.s32Fd)
    {
        printf("mbx not init.\n");
        return SS_MBX_E_NOINIT;
    }

    stRecv.u8Class      = u8Class;
    stRecv.s32TimeoutMs = s32TimeoutMs;
    ret                 = ioctl(g_stMbxRes.s32Fd, SS_MBX_RECV, &stRecv);
    if (!ret)
        *pstMsg = stRecv.stMsg;
    return ret;
}
