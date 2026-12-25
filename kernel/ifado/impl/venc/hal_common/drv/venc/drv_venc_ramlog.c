#include "inc/drv_venc_ramlog.h"

#define VENC_RAMLOG_ENTRY_SIZE  64
#define VENC_RAMLOG_IDX_CHECK   62
#define VENC_RAMLOG_PARAM_NUM   8
#define VENC_RAMLOG_RETRY       3
#define VENC_RAMLOG_FILE_NAME   "ramlogbuffer.txt"

#define VENC_RAMLOG_PARAM(idx)                                                                             \
    (eParamSize[idx] == E_DRV_RAMLOG_PARAM_SIZE_NONE ? 1 : eParamSize[idx] == E_DRV_RAMLOG_PARAM_SIZE_STRING \
                                                           ? (uint32)pu8ParamPos[idx]                      \
                                                           : *(uint32 *)pu8ParamPos[idx])

ST_DrvVencRamlog stDrvVencRamlog;

static void *_DrvVencRamlogThread(void *pArg)
{
    ST_DrvVencRamlogUser *pstDrvVencRamlogUser;
    int                   s32DevIdx, s32Retry = 0;
    short unsigned int    u16ThisLogIdx, u16ThisLogIdxCheck;

    while (1)
    {
        CamOsMsSleep(25);
        if (stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_INIT)
        {
            continue;
        }
        if (stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_JOIN)
        {
            stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_DEINIT;
            return NULL;
        }
        CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
        for (s32DevIdx = 0; s32DevIdx < stDrvVencRamlog.u8RamlogUserCnt; s32DevIdx++)
        {
            pstDrvVencRamlogUser = &stDrvVencRamlog.stDrvVencRamlogUser[s32DevIdx];
            if (pstDrvVencRamlogUser->pStartAddr == NULL)
            {
                continue;
            }
            do
            {
                if (pstDrvVencRamlogUser->pstMmaCb->Flush != NULL)
                {
                    pstDrvVencRamlogUser->pstMmaCb->Flush(pstDrvVencRamlogUser->pCurAddr, VENC_RAMLOG_ENTRY_SIZE);
                }
                else
                {
                    CamOsMemFlush(pstDrvVencRamlogUser->pCurAddr, VENC_RAMLOG_ENTRY_SIZE);
                }
                u16ThisLogIdx      = *(uint16 *)pstDrvVencRamlogUser->pCurAddr;
                u16ThisLogIdxCheck = *(uint16 *)(pstDrvVencRamlogUser->pCurAddr + VENC_RAMLOG_IDX_CHECK);
                if (u16ThisLogIdx && u16ThisLogIdxCheck == u16ThisLogIdx && pstDrvVencRamlogUser->u16LastLogCnt < u16ThisLogIdx)
                {
                    uint8 *                 pu8LogPos;
                    uint8 *                 pu8ParamPos[VENC_RAMLOG_PARAM_NUM];
                    E_DRV_RAMLOG_PARAM_SIZE eParamSize[VENC_RAMLOG_PARAM_NUM];
                    int                     s32ParamIdx;

                    pstDrvVencRamlogUser->u16LastLogCnt = u16ThisLogIdx == 0xffff ? 0 : u16ThisLogIdx;
                    pu8LogPos                           = pstDrvVencRamlogUser->pCurAddr + 2;
                    CamOsMemset(pu8ParamPos, 0, sizeof(pu8ParamPos));
                    CamOsMemset(eParamSize, 0, sizeof(eParamSize));
                    s32ParamIdx = 0;
                    while (*pu8LogPos)
                    {
                        if (*pu8LogPos == '%')
                        {
                            pu8LogPos++;
                            eParamSize[s32ParamIdx++] = *pu8LogPos == 's' ? E_DRV_RAMLOG_PARAM_SIZE_STRING : E_DRV_RAMLOG_PARAM_SIZE_4BYTE;
                        }
                        pu8LogPos++;
                    }
                    pu8LogPos++;
                    for (s32ParamIdx = 0; s32ParamIdx < VENC_RAMLOG_PARAM_NUM; s32ParamIdx++)
                    {
                        if (eParamSize[s32ParamIdx] == E_DRV_RAMLOG_PARAM_SIZE_STRING)
                        {
                            pu8ParamPos[s32ParamIdx] = pu8LogPos;
                            while (*pu8LogPos++)
                                ;
                        }
                        else if (eParamSize[s32ParamIdx] == E_DRV_RAMLOG_PARAM_SIZE_8BYTE)
                        {
                            pu8ParamPos[s32ParamIdx] = pu8LogPos;
                            pu8LogPos += 8;
                        }
                        else if (eParamSize[s32ParamIdx] == E_DRV_RAMLOG_PARAM_SIZE_4BYTE)
                        {
                            pu8ParamPos[s32ParamIdx] = pu8LogPos;
                            pu8LogPos += 4;
                        }
                        else
                        {
                            break;
                        }
                    }
                    if (stDrvVencRamlog.u8DumpRamlog)
                    {
                        char  pu8Tempbuffer[VENC_RAMLOG_ENTRY_SIZE];
                        int32 s32WriteLen;
                        int32 s32LogLength;

                        s32LogLength = CamOsSnprintf(pu8Tempbuffer, sizeof(pu8Tempbuffer), pstDrvVencRamlogUser->pCurAddr + 2, VENC_RAMLOG_PARAM(0), VENC_RAMLOG_PARAM(1), VENC_RAMLOG_PARAM(2),
                                                     VENC_RAMLOG_PARAM(3), VENC_RAMLOG_PARAM(4), VENC_RAMLOG_PARAM(5), VENC_RAMLOG_PARAM(6), VENC_RAMLOG_PARAM(7));
                        pstDrvVencRamlogUser->pCurAddr += VENC_RAMLOG_ENTRY_SIZE;
                        if (pstDrvVencRamlogUser->pCurAddr >= pstDrvVencRamlogUser->pEndAddr)
                        {
                            pstDrvVencRamlogUser->pCurAddr -= pstDrvVencRamlogUser->u32Size;
                        }
                        s32WriteLen = CamFsWrite(stDrvVencRamlog.pu8Fd, pu8Tempbuffer, s32LogLength);
                        if (s32WriteLen <= 0)
                        {
                            VenLogE("write ramlog failed: s32WriteLen= %d,pVirtAddr=%px\n", s32WriteLen, pu8Tempbuffer);
                        }
                    }
                    else
                    {
                        CamOsPrintf(pstDrvVencRamlogUser->pCurAddr + 2, VENC_RAMLOG_PARAM(0), VENC_RAMLOG_PARAM(1), VENC_RAMLOG_PARAM(2), VENC_RAMLOG_PARAM(3), VENC_RAMLOG_PARAM(4), VENC_RAMLOG_PARAM(5),
                                    VENC_RAMLOG_PARAM(6), VENC_RAMLOG_PARAM(7));
                        pstDrvVencRamlogUser->pCurAddr += VENC_RAMLOG_ENTRY_SIZE;
                        if (pstDrvVencRamlogUser->pCurAddr >= pstDrvVencRamlogUser->pEndAddr)
                        {
                            pstDrvVencRamlogUser->pCurAddr -= pstDrvVencRamlogUser->u32Size;
                        }
                    }
                    s32Retry = 0;
                }
                else
                {
                    s32Retry++;
                }
            } while (s32Retry <= VENC_RAMLOG_RETRY);
        }
        CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    }
}

E_CODEC_RET DrvVencRamlogRegist(ST_DrvVencDev *pstDrvVencDev)
{
    uint8                 u8UserIdx;
    ST_DrvVencRamlogUser *pstDrvVencRamlogUser;

    CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
    u8UserIdx                           = stDrvVencRamlog.u8RamlogUserCnt++;
    pstDrvVencRamlogUser                = &stDrvVencRamlog.stDrvVencRamlogUser[u8UserIdx];
    pstDrvVencRamlogUser->u8DevId       = pstDrvVencDev->u32DevId;
    pstDrvVencRamlogUser->pStartAddr    = pstDrvVencDev->stRamLogBuf.pVirtAddr;
    pstDrvVencRamlogUser->pCurAddr      = pstDrvVencDev->stRamLogBuf.pVirtAddr;
    pstDrvVencRamlogUser->u32Size       = pstDrvVencDev->stRamLogBuf.u32Size;
    pstDrvVencRamlogUser->pEndAddr      = pstDrvVencRamlogUser->pStartAddr + pstDrvVencRamlogUser->u32Size;
    pstDrvVencRamlogUser->u16LastLogCnt = 0;
    pstDrvVencRamlogUser->pstMmaCb      = &pstDrvVencDev->stVencMmaCb;
    CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencRamlogUnRegist(ST_DrvVencDev *pstDrvVencDev)
{
    uint8                 u8UserIdx;
    ST_DrvVencRamlogUser *pstDrvVencRamlogUser;

    CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
    for (u8UserIdx = 0; u8UserIdx < DRV_VENC_RAMLOG_USER_MAX; u8UserIdx++)
    {
        pstDrvVencRamlogUser = &stDrvVencRamlog.stDrvVencRamlogUser[u8UserIdx];
        if (pstDrvVencRamlogUser->u8DevId == pstDrvVencDev->u32DevId)
        {
            CamOsMemset(pstDrvVencRamlogUser, 0, sizeof(ST_DrvVencRamlogUser));
            stDrvVencRamlog.u8RamlogUserCnt--;
            break;
        }
    }
    CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencRamlogInit(void)
{
    CamOsMutexInit(&stDrvVencRamlog.stRamlogMutex);
    stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_INIT;
    stDrvVencRamlog.pu8Fd      = NULL;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencStarRamlogthread(uint8 *u8Path)
{
    int                   s32DevIdx;
    ST_DrvVencRamlogUser *pstDrvVencRamlogUser;
    char                  u8RamlogPth[128];

    CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
    for (s32DevIdx = 0; s32DevIdx < DRV_VENC_RAMLOG_USER_MAX && s32DevIdx < stDrvVencRamlog.u8RamlogUserCnt; s32DevIdx++)
    {
        pstDrvVencRamlogUser           = &stDrvVencRamlog.stDrvVencRamlogUser[s32DevIdx];
        pstDrvVencRamlogUser->pCurAddr = pstDrvVencRamlogUser->pStartAddr;
    }
    if (u8Path != NULL)
    {
        CamOsSnprintf(u8RamlogPth, sizeof(u8RamlogPth), "%s%s", u8Path, VENC_RAMLOG_FILE_NAME);
        stDrvVencRamlog.u8DumpRamlog = 1;
        if (u8RamlogPth[0] == 0)
        {
            VenLogE("File path NULL\n");
            CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
            return E_CODEC_RET_FAIL;
        }
        if (CamFsOpen(&stDrvVencRamlog.pu8Fd, u8RamlogPth, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_APPEND, 0644) != CAM_FS_OK)
        {
            VenLogE("Open %s FAILED\n", u8RamlogPth);
            CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
            return E_CODEC_RET_FAIL;
        }
    }
    else
    {
        stDrvVencRamlog.u8DumpRamlog = 0;
    }
    if (CamOsThreadCreate(&stDrvVencRamlog.stCheckStatusThread, NULL, _DrvVencRamlogThread, NULL) != CAM_OS_OK)
    {
        VenLogE("Creat Ramlog Thread Fail\n");
        return E_CODEC_RET_FAIL;
    }
    stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_RUNING;
    CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencRamlogDeInit(void)
{
    if (stDrvVencRamlog.u8RamlogUserCnt)
    {
        VenLogW("DrvVencRamlogDeInit with user:%d\n", stDrvVencRamlog.u8RamlogUserCnt);
    }
    if (stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_RUNING)
    {
        stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_JOIN;
        do
        {
            CamOsMsSleep(20);
        } while (stDrvVencRamlog.eRamlogRun != E_DRV_RAMLOG_STATUS_DEINIT);
        VenLogOut("Deinit Ramlog Thread Done\n");
    }
    if (stDrvVencRamlog.u8DumpRamlog == 1)
    {
        if (stDrvVencRamlog.pu8Fd)
        {
            CamFsClose(stDrvVencRamlog.pu8Fd);
            stDrvVencRamlog.pu8Fd = NULL;
        }
        stDrvVencRamlog.u8DumpRamlog = 0;
    }
    CamOsMutexDestroy(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}
