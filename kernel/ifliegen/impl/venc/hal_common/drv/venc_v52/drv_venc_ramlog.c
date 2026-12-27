#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "hal_vcodec_common.h"
#include "drv_venc_dev.h"
#include "ss_rc_sw_util.h"
#include "drv_venc_ramlog.h"
#include "venc_macros.h"

#define VENC_RAMLOG_ENTRY_SIZE  128
#define VENC_RAMLOG_IDX_CHECK   126
#define VENC_RAMLOG_PARAM_NUM   8
#define VENC_RAMLOG_RETRY       3
#define VENC_RAMLOG_FILE_NAME   "ramlogbuffer.txt"

#define VENC_RAMLOG_PARAM(idx)                                                                             \
    (eParamSize[idx] == 0 ? 1 : eParamSize[idx] == E_DRV_RAMLOG_PARAM_SIZE_STR \
                                                           ? (uint32)pu8ParamPos[idx]                      \
                                                           : *(uint32 *)pu8ParamPos[idx])

#define VENC_RISC_MIU_BASE      0x10000000

typedef enum
{
    E_DRV_RAMLOG_STATUS_INIT   = 0,
    E_DRV_RAMLOG_STATUS_RUNING = 1,
    E_DRV_RAMLOG_STATUS_JOIN   = 2,
    E_DRV_RAMLOG_STATUS_DEINIT = 3,
} E_DRV_RAMLOG_STATUS;

typedef enum
{
    E_DRV_RAMLOG_PARAM_SIZE_4BYTE = 4,
    E_DRV_RAMLOG_PARAM_SIZE_STR = 255,
} E_DRV_RAMLOG_PARAM_SIZE;

typedef struct
{
    uint8                      u8DevId;
    uint16                     u16LastLogCnt;
    void *                     pStartAddr;
    void *                     pEndAddr;
    uint32                     u32Size;
    void *                     pCurAddr;
    HAL_VCODEC_COMMON_MMACB_t *pstMmaCb;
} DRV_VENC_RAMLOG_User_t;

typedef struct
{
    E_DRV_RAMLOG_STATUS    eRamlogRun;
    uint8                  u8RamlogUserCnt;
    CamOsThread            stCheckStatusThread;
    CamOsMutex_t           stRamlogMutex;
    DRV_VENC_RAMLOG_User_t g_stDrvVencRamlogUser[DRV_VENC_RAMLOG_USER_MAX];
    CamFsFd                pu8Fd;
    uint8                  u8DumpRamlog;
} DRV_VENC_RAMLOG_t;

typedef struct
{
    DRV_VENC_DEV_S_t *         pstDrvVencDev;
    E_DRV_RAMLOG_STATUS        eRamlogRun;
    CamOsThread                stDumpLogThread;
    ST_DUMP_LOG_ENTRY          stDumpLogEntry;
    ST_DUMP_LOG_ENTRY *        pstDumpLogHwEntry;
    HAL_VCODEC_COMMON_MMACB_t *pstMmaCb;
} DRV_VENC_DUMPLOG_t;

DRV_VENC_RAMLOG_t g_stDrvVencRamlog;

static CamOsMutex_t g_stRamlogCtrlMutex;

static void *_DRV_VENC_RAMLOG_Thread(void *pArg)
{
    static uint8          au8Empty[4];
    DRV_VENC_RAMLOG_User_t *pstRamlogUser;
    int                   s32DevIdx, s32Retry = 0;
    short unsigned int    u16ThisLogIdx, u16ThisLogIdxCheck;

    while (1)
    {
        CamOsMsSleep(25);
        if (g_stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_INIT)
        {
            continue;
        }
        if (g_stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_JOIN)
        {
            return NULL;
        }
        CamOsMutexLock(&g_stDrvVencRamlog.stRamlogMutex);
        for (s32DevIdx = 0; s32DevIdx < g_stDrvVencRamlog.u8RamlogUserCnt; s32DevIdx++)
        {
            pstRamlogUser = &g_stDrvVencRamlog.g_stDrvVencRamlogUser[s32DevIdx];
            if (pstRamlogUser->pStartAddr == NULL)
            {
                continue;
            }
            do
            {
                if (pstRamlogUser->pstMmaCb->Flush != NULL)
                {
                    pstRamlogUser->pstMmaCb->Flush(pstRamlogUser->pCurAddr, VENC_RAMLOG_ENTRY_SIZE);
                }
                else
                {
                    CamOsMemFlush(pstRamlogUser->pCurAddr, VENC_RAMLOG_ENTRY_SIZE);
                }
                u16ThisLogIdx      = *(uint16 *)pstRamlogUser->pCurAddr;
                u16ThisLogIdxCheck = *(uint16 *)(pstRamlogUser->pCurAddr + VENC_RAMLOG_IDX_CHECK);
                if (u16ThisLogIdx && u16ThisLogIdxCheck == u16ThisLogIdx && pstRamlogUser->u16LastLogCnt < u16ThisLogIdx)
                {
                    uint8                   au8Entry[VENC_RAMLOG_ENTRY_SIZE];
                    uint8 *                 pu8ParamPos[VENC_RAMLOG_PARAM_NUM];
                    E_DRV_RAMLOG_PARAM_SIZE eParamSize[VENC_RAMLOG_PARAM_NUM];
                    int                     s32ParamIdx = 0;
                    int                     s32Pos      = 2;

                    pstRamlogUser->u16LastLogCnt = u16ThisLogIdx == 0xffff ? 0 : u16ThisLogIdx;
                    CamOsMemcpy(au8Entry, pstRamlogUser->pCurAddr, sizeof(au8Entry));
                    CamOsMemset(&au8Entry[VENC_RAMLOG_IDX_CHECK], 0, sizeof(au8Entry) - VENC_RAMLOG_IDX_CHECK);
                    CamOsMemset(pu8ParamPos, 0, sizeof(pu8ParamPos));
                    CamOsMemset(eParamSize, 0, sizeof(eParamSize));
                    for (; au8Entry[s32Pos]; s32Pos++)
                    {
                        if (au8Entry[s32Pos] == '%')
                        {
                            if (s32ParamIdx == VENC_RAMLOG_PARAM_NUM)
                            {
                                au8Entry[s32Pos] = 0;
                                break;
                            }
                            s32Pos++;
                            eParamSize[s32ParamIdx++] = au8Entry[s32Pos] == 's' ? E_DRV_RAMLOG_PARAM_SIZE_STR : E_DRV_RAMLOG_PARAM_SIZE_4BYTE;
                            if (!au8Entry[s32Pos])
                            {
                                break;
                            }
                        }
                    }
                    s32Pos++;
                    for (s32ParamIdx = 0; s32ParamIdx < VENC_RAMLOG_PARAM_NUM && eParamSize[s32ParamIdx] != 0; s32ParamIdx++)
                    {
                        if (s32Pos > VENC_RAMLOG_IDX_CHECK - 4)
                        {
                            pu8ParamPos[s32ParamIdx] = au8Empty;
                        }
                        else if (eParamSize[s32ParamIdx] == E_DRV_RAMLOG_PARAM_SIZE_STR)
                        {
                            pu8ParamPos[s32ParamIdx] = &au8Entry[s32Pos];
                            s32Pos += CamOsStrlen((char *)&au8Entry[s32Pos]) + 1;
                        }
                        else
                        {
                            pu8ParamPos[s32ParamIdx] = &au8Entry[s32Pos];
                            s32Pos += 4;
                        }
                    }
                    if (g_stDrvVencRamlog.u8DumpRamlog)
                    {
                        char  pu8Tempbuffer[VENC_RAMLOG_ENTRY_SIZE];
                        int32 s32WriteLen;
                        int32 s32LogLength;

                        s32LogLength = CamOsSnprintf(pu8Tempbuffer, sizeof(pu8Tempbuffer), (char *)&au8Entry[2], VENC_RAMLOG_PARAM(0), VENC_RAMLOG_PARAM(1), VENC_RAMLOG_PARAM(2),
                                                     VENC_RAMLOG_PARAM(3), VENC_RAMLOG_PARAM(4), VENC_RAMLOG_PARAM(5), VENC_RAMLOG_PARAM(6), VENC_RAMLOG_PARAM(7));
                        if (s32LogLength >= (int32)sizeof(pu8Tempbuffer))
                        {
                            s32LogLength = sizeof(pu8Tempbuffer) - 1;
                        }
                        pstRamlogUser->pCurAddr += VENC_RAMLOG_ENTRY_SIZE;
                        if (pstRamlogUser->pCurAddr >= pstRamlogUser->pEndAddr)
                        {
                            pstRamlogUser->pCurAddr -= pstRamlogUser->u32Size;
                        }
                        s32WriteLen = CamFsWrite(g_stDrvVencRamlog.pu8Fd, pu8Tempbuffer, s32LogLength);
                        if (s32WriteLen <= 0)
                        {
                            HAL_VCODEC_COMMON_VenLogE("write ramlog failed: s32WriteLen= %d,pVirtAddr=%px\n", s32WriteLen, pu8Tempbuffer);
                        }
                    }
                    else
                    {
                        CamOsPrintf((char *)&au8Entry[2], VENC_RAMLOG_PARAM(0), VENC_RAMLOG_PARAM(1), VENC_RAMLOG_PARAM(2), VENC_RAMLOG_PARAM(3), VENC_RAMLOG_PARAM(4), VENC_RAMLOG_PARAM(5),
                                    VENC_RAMLOG_PARAM(6), VENC_RAMLOG_PARAM(7));
                        pstRamlogUser->pCurAddr += VENC_RAMLOG_ENTRY_SIZE;
                        if (pstRamlogUser->pCurAddr >= pstRamlogUser->pEndAddr)
                        {
                            pstRamlogUser->pCurAddr -= pstRamlogUser->u32Size;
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
        CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
    }
}

E_CODEC_RET DRV_VENC_RAMLOG_Regist(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    uint8                 u8UserIdx;
    DRV_VENC_RAMLOG_User_t *pstRamlogUser;

    CamOsMutexLock(&g_stDrvVencRamlog.stRamlogMutex);
    if (g_stDrvVencRamlog.u8RamlogUserCnt >= DRV_VENC_RAMLOG_USER_MAX)
    {
        CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
        return E_CODEC_RET_FAIL;
    }
    u8UserIdx                           = g_stDrvVencRamlog.u8RamlogUserCnt++;
    pstRamlogUser                = &g_stDrvVencRamlog.g_stDrvVencRamlogUser[u8UserIdx];
    pstRamlogUser->u8DevId       = pstDrvVencDev->u8DevId;
    pstRamlogUser->pStartAddr    = pstDrvVencDev->stInitParam.stRamLogBuf.pVirtAddr;
    pstRamlogUser->pCurAddr      = pstDrvVencDev->stInitParam.stRamLogBuf.pVirtAddr;
    pstRamlogUser->u32Size       = pstDrvVencDev->stInitParam.stRamLogBuf.u32Size;
    pstRamlogUser->pEndAddr      = pstRamlogUser->pStartAddr + pstRamlogUser->u32Size;
    pstRamlogUser->u16LastLogCnt = 0;
    pstRamlogUser->pstMmaCb      = &pstDrvVencDev->stVencMmaCb;
    CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RAMLOG_UnRegist(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    uint8                 u8UserIdx;
    DRV_VENC_RAMLOG_User_t *pstRamlogUser;

    CamOsMutexLock(&g_stDrvVencRamlog.stRamlogMutex);
    for (u8UserIdx = 0; u8UserIdx < DRV_VENC_RAMLOG_USER_MAX; u8UserIdx++)
    {
        pstRamlogUser = &g_stDrvVencRamlog.g_stDrvVencRamlogUser[u8UserIdx];
        if (pstRamlogUser->pStartAddr != NULL && pstRamlogUser->u8DevId == pstDrvVencDev->u8DevId)
        {
            CamOsMemset(pstRamlogUser, 0, sizeof(DRV_VENC_RAMLOG_User_t));
            g_stDrvVencRamlog.u8RamlogUserCnt--;
            break;
        }
    }
    CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RAMLOG_Init(void)
{
    CamOsMutexInit(&g_stDrvVencRamlog.stRamlogMutex);
    CamOsMutexInit(&g_stRamlogCtrlMutex);
    g_stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_INIT;
    g_stDrvVencRamlog.pu8Fd      = NULL;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_RAMLOG_StartThread(uint8 *u8Path)
{
    int                   s32DevIdx;
    DRV_VENC_RAMLOG_User_t *pstRamlogUser;
    char                  u8RamlogPth[128];

    CamOsMutexLock(&g_stDrvVencRamlog.stRamlogMutex);
    for (s32DevIdx = 0; s32DevIdx < DRV_VENC_RAMLOG_USER_MAX && s32DevIdx < g_stDrvVencRamlog.u8RamlogUserCnt; s32DevIdx++)
    {
        pstRamlogUser           = &g_stDrvVencRamlog.g_stDrvVencRamlogUser[s32DevIdx];
        pstRamlogUser->pCurAddr = pstRamlogUser->pStartAddr;
    }
    g_stDrvVencRamlog.u8DumpRamlog = 0;
    if (g_stDrvVencRamlog.pu8Fd != NULL)
    {
        CamFsClose(g_stDrvVencRamlog.pu8Fd);
        g_stDrvVencRamlog.pu8Fd = NULL;
    }
    if (u8Path != NULL)
    {
        CamOsSnprintf(u8RamlogPth, sizeof(u8RamlogPth), "%s%s", u8Path, VENC_RAMLOG_FILE_NAME);
        if (CamFsOpen(&g_stDrvVencRamlog.pu8Fd, u8RamlogPth, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_APPEND, 0644) != CAM_FS_OK)
        {
            HAL_VCODEC_COMMON_VenLogE("Open %s FAILED\n", u8RamlogPth);
            g_stDrvVencRamlog.pu8Fd = NULL;
            CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
            return E_CODEC_RET_FAIL;
        }
        g_stDrvVencRamlog.u8DumpRamlog = 1;
    }
    if (g_stDrvVencRamlog.eRamlogRun != E_DRV_RAMLOG_STATUS_RUNING)
    {
        g_stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_INIT;
        if (CamOsThreadCreate(&g_stDrvVencRamlog.stCheckStatusThread, NULL, _DRV_VENC_RAMLOG_Thread, NULL) != CAM_OS_OK)
        {
            HAL_VCODEC_COMMON_VenLogE("Creat Ramlog Thread Fail\n");
            CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
            return E_CODEC_RET_FAIL;
        }
        g_stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_RUNING;
    }
    CamOsMutexUnlock(&g_stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RAMLOG_Thread(uint8 *u8Path)
{
    E_CODEC_RET eRet;

    CamOsMutexLock(&g_stRamlogCtrlMutex);
    eRet = _DRV_VENC_RAMLOG_StartThread(u8Path);
    CamOsMutexUnlock(&g_stRamlogCtrlMutex);
    return eRet;
}

void DRV_VENC_RAMLOG_StopThread(void)
{
    CamOsMutexLock(&g_stRamlogCtrlMutex);
    if (g_stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_RUNING)
    {
        g_stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_JOIN;
        CamOsThreadJoin(g_stDrvVencRamlog.stCheckStatusThread);
        g_stDrvVencRamlog.stCheckStatusThread = NULL;
        g_stDrvVencRamlog.eRamlogRun          = E_DRV_RAMLOG_STATUS_DEINIT;
        HAL_VCODEC_COMMON_VenLogOut("Deinit Ramlog Thread Done\n");
    }
    if (g_stDrvVencRamlog.pu8Fd)
    {
        CamFsClose(g_stDrvVencRamlog.pu8Fd);
        g_stDrvVencRamlog.pu8Fd = NULL;
    }
    g_stDrvVencRamlog.u8DumpRamlog = 0;
    CamOsMutexUnlock(&g_stRamlogCtrlMutex);
}

E_CODEC_RET DRV_VENC_RAMLOG_DeInit(void)
{
    if (g_stDrvVencRamlog.u8RamlogUserCnt)
    {
        HAL_VCODEC_COMMON_VenLogW("DRV_VENC_RAMLOG_DeInit with user:%d\n", g_stDrvVencRamlog.u8RamlogUserCnt);
    }
    DRV_VENC_RAMLOG_StopThread();
    CamOsMutexDestroy(&g_stDrvVencRamlog.stRamlogMutex);
    CamOsMutexDestroy(&g_stRamlogCtrlMutex);
    return E_CODEC_RET_SUCCESS;
}

DRV_VENC_DUMPLOG_t g_stDrvVencDumplog;

void DRV_VENC_RAMLOG_DumplogCtrl(uint8 u8UartEn, uint8 u8DumpLogEn)
{
    g_stDrvVencDumplog.stDumpLogEntry.u32UartLogEn = u8UartEn;
    g_stDrvVencDumplog.stDumpLogEntry.u32DumpLogEn = u8DumpLogEn;
    g_stDrvVencDumplog.stDumpLogEntry.u32LogLevel  = g_u32VenLogLevel;
}

char g_charFloatStr[5][64];

static uint32 _DRV_VENC_RAMLOG_RiscStr(uint32 u32Addr, int s32CharBaseAddr, uint32 u32Size)
{
    if (u32Addr - VENC_RISC_MIU_BASE < u32Size)
    {
        return u32Addr + s32CharBaseAddr;
    }
    return (uint32) "?";
}

static void _DRV_VENC_RAMLOG_FixStrParam(const char *pFmt, uint32 *pu32Param, int s32CharBaseAddr, uint32 u32Size)
{
    int s32Arg = -2;

    for (; *pFmt && s32Arg < VENC_RAMLOG_PARAM_NUM; pFmt++)
    {
        if (*pFmt != '%')
        {
            continue;
        }
        for (pFmt++; *pFmt && !(*pFmt >= 'a' && *pFmt <= 'z' && *pFmt != 'l' && *pFmt != 'h' && *pFmt != 'z') && *pFmt != 'X' && *pFmt != '%'; pFmt++)
        {
        }
        if (!*pFmt)
        {
            return;
        }
        if (*pFmt == '%')
        {
            continue;
        }
        if (*pFmt == 's' && s32Arg >= 0)
        {
            pu32Param[s32Arg] = _DRV_VENC_RAMLOG_RiscStr(pu32Param[s32Arg], s32CharBaseAddr, u32Size);
        }
        s32Arg++;
    }
}

static void _DRV_VENC_RAMLOG_DumpLogThread(void *args)
{
    ST_DUMP_LOG_ENTRY *pstDumpLogEntry = &g_stDrvVencDumplog.stDumpLogEntry;
    int                pu8CharBaseAddr = (int)g_stDrvVencDumplog.pstDrvVencDev->stInitParam.stTopRiscBuf.pVirtAddr - VENC_RISC_MIU_BASE;
    uint32             u32RiscSize     = g_stDrvVencDumplog.pstDrvVencDev->stInitParam.stTopRiscBuf.u32Size;

    while (pstDumpLogEntry->u32DumpLogEn)
    {
        pstDumpLogEntry->u32WritePtr      = g_stDrvVencDumplog.pstDumpLogHwEntry->u32WritePtr - VENC_RISC_MIU_BASE;
        pstDumpLogEntry->u32LaterWritePtr = g_stDrvVencDumplog.pstDumpLogHwEntry->u32LaterWritePtr - VENC_RISC_MIU_BASE;
        if (pstDumpLogEntry->u32WritePtr == pstDumpLogEntry->u32ReadPtr)
        {
            CamOsMsSleep(20);
        }
        else
        {
            while (pstDumpLogEntry->u32ReadPtr != pstDumpLogEntry->u32WritePtr)
            {
                ST_DUMP_LOG_FORMAT *pstDumpLogFormat;
                uint32              u32Param[VENC_RAMLOG_PARAM_NUM];
                const char *        pFmt;
                const char *        pFunc;

                if (pstDumpLogEntry->u32ReadPtr >= pstDumpLogEntry->u32LaterWritePtr)
                {
                    pstDumpLogEntry->u32ReadPtr = pstDumpLogEntry->u32BaseAddr;
                }
                pstDumpLogFormat = (ST_DUMP_LOG_FORMAT *)((char *)pstDumpLogEntry->pVirBaseAddr + (pstDumpLogEntry->u32ReadPtr - pstDumpLogEntry->u32BaseAddr));
                pFmt  = (const char *)_DRV_VENC_RAMLOG_RiscStr((uint32)pstDumpLogFormat->pu8Fmt, pu8CharBaseAddr, u32RiscSize);
                pFunc = (const char *)_DRV_VENC_RAMLOG_RiscStr((uint32)pstDumpLogFormat->pu8Func, pu8CharBaseAddr, u32RiscSize);
                CamOsMemcpy(u32Param, pstDumpLogFormat->u32Param, sizeof(u32Param));
                _DRV_VENC_RAMLOG_FixStrParam(pFmt, u32Param, pu8CharBaseAddr, u32RiscSize);
                CamOsPrintf(pFmt, pFunc, pstDumpLogFormat->u32Line, u32Param[0], u32Param[1], u32Param[2], u32Param[3], u32Param[4], u32Param[5],
                            u32Param[6], u32Param[7],
                            FCONVERTItoS(pstDumpLogFormat->u32FloatParam[0], g_charFloatStr[0], 64), FCONVERTItoS(pstDumpLogFormat->u32FloatParam[1], g_charFloatStr[1], 64),
                            FCONVERTItoS(pstDumpLogFormat->u32FloatParam[2], g_charFloatStr[2], 64), FCONVERTItoS(pstDumpLogFormat->u32FloatParam[3], g_charFloatStr[3], 64),
                            FCONVERTItoS(pstDumpLogFormat->u32FloatParam[4], g_charFloatStr[4], 64));
                pstDumpLogEntry->u32ReadPtr += sizeof(ST_DUMP_LOG_FORMAT);
                g_stDrvVencDumplog.pstDumpLogHwEntry->u32ReadPtr = pstDumpLogEntry->u32ReadPtr + VENC_RISC_MIU_BASE;
                if (g_stDrvVencDumplog.eRamlogRun == E_DRV_RAMLOG_STATUS_JOIN)
                {
                    return;
                }
            }
        }
        if (g_stDrvVencDumplog.eRamlogRun == E_DRV_RAMLOG_STATUS_JOIN)
        {
            return;
        }
    }
}

E_CODEC_RET DRV_VENC_RAMLOG_DumplogInit(DRV_VENC_DEV_S_t *pstDrvVencDev, ST_VENC_BUF *pstTopRiscDumpLogBuf)
{
    g_stDrvVencDumplog.pstDrvVencDev                   = pstDrvVencDev;
    g_stDrvVencDumplog.pstDumpLogHwEntry               = pstTopRiscDumpLogBuf->pVirtAddr;
    g_stDrvVencDumplog.stDumpLogEntry.pVirBaseAddr     = (char *)pstTopRiscDumpLogBuf->pVirtAddr + sizeof(ST_DUMP_LOG_ENTRY);
    g_stDrvVencDumplog.stDumpLogEntry.u32BaseAddr      = (uint32)pstTopRiscDumpLogBuf->u64PhyAddr + sizeof(ST_DUMP_LOG_ENTRY) + VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32EndAddr       = (uint32)pstTopRiscDumpLogBuf->u64PhyAddr + pstTopRiscDumpLogBuf->u32Size + VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32ReadPtr       = g_stDrvVencDumplog.stDumpLogEntry.u32BaseAddr + VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32WritePtr      = g_stDrvVencDumplog.stDumpLogEntry.u32BaseAddr + VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32LaterWritePtr = g_stDrvVencDumplog.stDumpLogEntry.u32EndAddr + VENC_RISC_MIU_BASE;
    CamOsMemcpy(g_stDrvVencDumplog.pstDumpLogHwEntry, &g_stDrvVencDumplog.stDumpLogEntry, sizeof(ST_DUMP_LOG_ENTRY));
    VENC_MEM_FLUSH(pstDrvVencDev, g_stDrvVencDumplog.pstDumpLogHwEntry, sizeof(ST_DUMP_LOG_ENTRY));
    g_stDrvVencDumplog.pstMmaCb = &pstDrvVencDev->stVencMmaCb;
    g_stDrvVencDumplog.stDumpLogEntry.u32BaseAddr -= VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32EndAddr -= VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32ReadPtr -= VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32WritePtr -= VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogEntry.u32LaterWritePtr -= VENC_RISC_MIU_BASE;
    g_stDrvVencDumplog.stDumpLogThread = NULL;
    g_stDrvVencDumplog.eRamlogRun      = E_DRV_RAMLOG_STATUS_RUNING;
    if (g_stDrvVencDumplog.stDumpLogEntry.u32DumpLogEn)
    {
        if (CamOsThreadCreate(&g_stDrvVencDumplog.stDumpLogThread, NULL, (void *)_DRV_VENC_RAMLOG_DumpLogThread, NULL) != CAM_OS_OK)
        {
            HAL_VCODEC_COMMON_VenLogE("Creat Ramlog Thread Fail\n");
            g_stDrvVencDumplog.stDumpLogThread = NULL;
            return E_CODEC_RET_FAIL;
        }
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RAMLOG_DumplogDeInit(void)
{
    if (g_stDrvVencDumplog.stDumpLogThread != NULL)
    {
        g_stDrvVencDumplog.eRamlogRun = E_DRV_RAMLOG_STATUS_JOIN;
        CamOsThreadJoin(g_stDrvVencDumplog.stDumpLogThread);
        g_stDrvVencDumplog.stDumpLogThread = NULL;
        g_stDrvVencDumplog.eRamlogRun      = E_DRV_RAMLOG_STATUS_DEINIT;
        HAL_VCODEC_COMMON_VenLogOut("Deinit Ramlog Thread Done\n");
    }
    if (g_stDrvVencDumplog.pstDumpLogHwEntry != NULL)
    {
        g_stDrvVencDumplog.pstDumpLogHwEntry->u32DumpLogEn = 0;
        g_stDrvVencDumplog.pstDumpLogHwEntry               = NULL;
    }
    HAL_VCODEC_COMMON_VenLogOut("DRV_VENC_RAMLOG_DumplogDeInit DRV_VENC_RAMLOG_DumplogDeInit\n");
    return E_CODEC_RET_SUCCESS;
}
