/* Iford reports how much of a file came even if the connection broke. */
#include "../../infinity6c/libmi_iqserver/iqserver_net_fun.c"

#define RECV_TRY_TIMES 500

/* The file gets everything behind the 16 byte head, which goes back to the caller. */
MI_S32 mst_NoBlock_Recv_WriteTo_File(MI_S32 Sock, char *pRcvBuf, MI_S32 BufSize, MI_S32 RcvSize)
{
    FILE *fp = NULL;
    MI_S32 ret = 0;
    MI_U32 TryTime = 0;
    MI_S32 Received = 0;
    MI_BOOL bHead = TRUE;
    char HeaderData[16] = {0};

    if (Sock <= 0 || pRcvBuf == NULL || BufSize <= 0 || RcvSize <= 0)
        return -1;

    fp = fopen(RAW_DATA_FILE, "wb");
    if (fp == NULL)
    {
        printf("file open %s fail\n", RAW_DATA_FILE);
        return -1;
    }

    while (Received < RcvSize)
    {
        memset(pRcvBuf, 0, BufSize);
        ret = recv(Sock, pRcvBuf, BufSize, 0);
        if (ret == 0)
            break;
        if (ret < 0)
        {
            if ((errno != EAGAIN && errno != EINTR) || TryTime >= RECV_TRY_TIMES)
                break;
            TryTime++;
            usleep(10 * 1000);
            continue;
        }

        Received += ret;
        TryTime = 0;
        if (bHead)
        {
            if (ret <= sizeof(HeaderData))
                break;
            memcpy(HeaderData, pRcvBuf, sizeof(HeaderData));
            if (fwrite(pRcvBuf + sizeof(HeaderData), ret - sizeof(HeaderData), 1, fp) != 1)
                break;
            bHead = FALSE;
        }
        else if (fwrite(pRcvBuf, ret, 1, fp) != 1)
        {
            printf("write %s fail, errno is %d, desc=%s\n", RAW_DATA_FILE, errno, strerror(errno));
            break;
        }
    }
    fclose(fp);

    if (ret > 0 && Received == RcvSize)
        memcpy(pRcvBuf, HeaderData, sizeof(HeaderData));
    else if (remove(RAW_DATA_FILE) != 0)
        printf("remove %s fail.\n", RAW_DATA_FILE);

    return Received;
}
