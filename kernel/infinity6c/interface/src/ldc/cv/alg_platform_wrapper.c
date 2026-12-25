#include <linux/fcntl.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "alg_cv.h"

#define ALG_VERSION_OFFSET 10

static char ms_version[] = "MVX1##I6C#07a557d5b2#libcvsys.a#\0\0\0\0\0\0\0\0\0\0\0\0\0\0#XVM";

MI_CV_CallBack_t g_memCallBacks = {
    .CVMalloc = default_MemAlloc,
    .CVFree   = default_MemFree,
    .CVFlush  = default_MemFlush,
};

int GetStrLen(const char *pszStr, char cEnd)
{
    int s32Len = 0;

    while (*pszStr++ != cEnd)
    {
        s32Len++;
    }
    return s32Len;
}

int MI_CV_GetVersion(char *pszVersion, int s32Size)
{
    int s32Len = GetStrLen(ms_version + ALG_VERSION_OFFSET, '#');
    int s32Copy;

    if (s32Len >= s32Size - 3)
    {
        s32Len = s32Size - 4;
    }
    if (s32Size <= 3)
    {
        return -1;
    }
    s32Copy = strlen(ms_version) + 1;
    memcpy(pszVersion, ms_version, s32Copy < s32Size ? s32Copy : s32Size);
    memcpy(pszVersion + 3, ms_version + ALG_VERSION_OFFSET, s32Len);
    pszVersion[s32Len + 3] = '\0';
    return s32Len;
}

MI_CV_RetCode_e default_MemAlloc(MI_CV_BufBlock_t *pstBufBlock)
{
    void *pBuf = NULL;

    if (pstBufBlock == NULL)
    {
        ALG_ERR(90, "Invalid parameter %s\n", "pstBufBlock");
        return E_MI_CV_INVALID_PARA;
    }

    pBuf = CamOsMemAlloc(pstBufBlock->u32BufSz);
    if (pBuf == NULL)
    {
        ALG_ERR(104, "Malloc failed, size = %d.\n", pstBufBlock->u32BufSz);
        return E_MI_CV_ERROR;
    }

    pstBufBlock->pBufAddr = pBuf;
    pstBufBlock->phyAddr  = 0;
    return E_MI_CV_SUCCESS;
}

MI_CV_RetCode_e default_MemFree(MI_CV_BufBlock_t *pstBufBlock)
{
    if (pstBufBlock == NULL)
    {
        ALG_ERR(114, "Invalid parameter %s\n", "pstBufBlock");
        return E_MI_CV_INVALID_PARA;
    }
    if (pstBufBlock->phyAddr)
    {
        ALG_ERR(116, "This default function can not handle PHYSICAL address.\n");
    }
    if (pstBufBlock->pBufAddr)
    {
        CamOsMemRelease(pstBufBlock->pBufAddr);
        pstBufBlock->pBufAddr = NULL;
        pstBufBlock->phyAddr  = 0;
        pstBufBlock->u32BufSz = 0;
    }
    return E_MI_CV_SUCCESS;
}

MI_CV_RetCode_e default_MemFlush(MI_CV_BufBlock_t *pstBufBlock)
{
    return E_MI_CV_SUCCESS;
}

void *ALG_Malloc(MI_CV_U32 u32Size)
{
    MI_CV_BufBlock_t stBufBlock;

    memset(&stBufBlock, 0, sizeof(stBufBlock));
    stBufBlock.u32BufSz = u32Size + sizeof(MI_CV_BufBlock_t);
    stBufBlock.eBufType = E_MI_CV_BUFTYPE_CONTINUED;

    if (g_memCallBacks.CVMalloc(&stBufBlock) != E_MI_CV_SUCCESS)
    {
        return NULL;
    }
    memcpy(stBufBlock.pBufAddr, &stBufBlock, sizeof(stBufBlock));
    return (char *)stBufBlock.pBufAddr + sizeof(MI_CV_BufBlock_t);
}

void ALG_Free(void *pBuf)
{
    MI_CV_BufBlock_t stBufBlock;

    if (pBuf == NULL)
    {
        return;
    }
    memcpy(&stBufBlock, (char *)pBuf - sizeof(MI_CV_BufBlock_t), sizeof(stBufBlock));
    if (g_memCallBacks.CVFree(&stBufBlock) != E_MI_CV_SUCCESS)
    {
        ALG_ERR(196, "CV Free failed.\n");
    }
}

int dumpBufToFile(const char *fileName, const void *pBuf, int s32Size)
{
    CamFsFd tFd     = NULL;
    int     s32Ret  = 0;
    int     callRet = 0;

    if (fileName == NULL)
    {
        ALG_ERR(206, "Invalid parameter %s\n", "fileName");
        return -1;
    }
    if (pBuf == NULL)
    {
        ALG_ERR(207, "Invalid parameter %s\n", "pBuf");
        return -1;
    }

    if (CamFsOpen(&tFd, fileName, O_WRONLY | O_CREAT, 0777) != 0)
    {
        ALG_ERR(209, "Open file %s failed.\n", fileName);
        s32Ret = -1;
    }
    else
    {
        callRet = CamFsWrite(tFd, pBuf, s32Size);
        if (callRet != s32Size)
        {
            ALG_ERR(211, "Write file %s failed. callRet = %d, expected size = %d\n", fileName, callRet, s32Size);
            s32Ret = -1;
        }
    }

    if (tFd)
    {
        CamFsClose(tFd);
    }
    return s32Ret;
}
