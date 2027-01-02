#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/kernel.h>

#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_log_impl.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"

#define MI_ERR_SYS_FAILED MI_DEF_ERR(E_MI_MODULE_ID_SYS, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *func);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *file);
MI_S32 MI_COMMON_Print(const char *fmt, ...);

#define DBG_ON(lvl) \
    (MI_DEVICE_GetDebugLevel() >= (lvl) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) || MI_DEVICE_IsDebugFileMatch(__FILE__))
#define DBG_ERR(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_ERR)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define DBG_WRN(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_WRN)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define DBG_INFO(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_INFO)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define MI_SYS_BUG_ON(line, cond) \
    do { if (cond) { MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __PRETTY_FUNCTION__, line, #cond); BUG(); } } while (0)
#define SYS_ERR(line, fmt, args...) \
    do { CamOsPrintf("\033[0;31m[SYS_ERR]:%s[%d]: ", __FUNCTION__, line); CamOsPrintf(fmt, ##args); CamOsPrintf(ASCII_COLOR_END); } while (0)

inline MI_S32 MI_SYS_LOG_IMPL_WriteBuf(MI_U8 *pu8Buf, MI_U32 u32MsgLen, MI_U32 u32UserOrKer);
int LogUdiskWriteThread(void *pArg);
inline MI_S32 _MI_SYS_LOG_IMPL_LogUdiskInit(const MI_U8 *pUdiskFolder);

typedef struct MI_SYS_LogBuffer_s
{
    void *pStartVirAddr;
    MI_PHY phyStartPhyAddr;
    MI_U32 u32Size;
} MI_SYS_LogBuffer_t;

char *g_debugLevelName[9] = {
    "NONE", "ERR", "WRN", "KMSG", "API", "INFO", "DEBUG", "TRACE", "ALL",
};

int logBufSize = 1024;
char *default_config_path = "ABABABABABABABABABAB";

module_param(logBufSize, int, 0644);
MODULE_PARM_DESC(logBufSize, "set KBytes size of mma buf:\"sys-logBuffer\"");

module_param(default_config_path, charp, 0644);
MODULE_PARM_DESC(default_config_path, "set config path");
EXPORT_SYMBOL(default_config_path);

static MI_SYS_LogConfigInfo_t *g_pstLogConfigInfo;
static MI_SYS_LogBufferInfo_t g_stLogBufferInfo;
static MI_SYS_LogBuffer_t g_stLogBuffer;
static CamOsThread g_pLogUdiskTask;
static MI_U8 g_u8LogInit;
static MI_BOOL g_bNeedLogBuffer;
static MI_BOOL g_bSetLogFileFlag;
static char g_szPathBuf[128];
static char *g_udiskLogFile = g_szPathBuf;
static char g_szStorePathBuf[128] = "/mnt";
char *g_storePath = g_szStorePathBuf;

static CamOsTsem_t g_logFileMutex;
static CamOsSpinlock_t g_logFileLock;

struct file *FileOpen(const MI_S8 *ps8FileName, MI_S32 s32Flags)
{
    struct file *pFile = NULL;

    if (NULL == ps8FileName)
        return NULL;

    if (s32Flags == 0)
        s32Flags = O_RDONLY;
    else
        s32Flags = O_WRONLY | O_CREAT | O_APPEND;

    pFile = filp_open((const char *)ps8FileName, s32Flags | O_LARGEFILE, 0644);

    return IS_ERR(pFile) ? NULL : pFile;
}

void FileClose(struct file *pFile)
{
    if (NULL == pFile)
        return;

    filp_close(pFile, NULL);
}

MI_S32 FileRead(struct file *pFile, MI_U8 *ps8Buf, MI_U32 u32Len)
{
    MI_S32 s32ReadLen = 0;
    mm_segment_t stOld_FS;

    if (pFile == NULL || NULL == ps8Buf)
        return -ENOENT;

    if (pFile->f_flags & O_RDWR)
        return -EACCES;

    stOld_FS = get_fs();
    set_fs(KERNEL_DS);

    s32ReadLen = vfs_read(pFile, (char __user *)ps8Buf, u32Len, &pFile->f_pos);

    set_fs(stOld_FS);

    return s32ReadLen;
}

MI_S32 FileWrite(struct file *pFile, MI_S8 *ps8Buf, MI_U32 u32Len, MI_BOOL bFlag)
{
    MI_S32 s32WriteLen = 0;
    mm_segment_t stOld_FS;

    if (pFile == NULL || ps8Buf == NULL)
        return -ENOENT;

    if (!(pFile->f_flags & (O_WRONLY | O_RDWR)))
        return -EACCES;

    stOld_FS = get_fs();
    set_fs(KERNEL_DS);

    if (bFlag)
        vfs_llseek(pFile, 0, SEEK_SET);

    s32WriteLen = vfs_write(pFile, (const char __user *)ps8Buf, u32Len, &pFile->f_pos);

    set_fs(stOld_FS);

    return s32WriteLen;
}

MI_S32 FileLseek(struct file *pFile, MI_S32 s32Offset, MI_S32 s32Whence)
{
    MI_S32 s32Ret;
    loff_t res = vfs_llseek(pFile, s32Offset, s32Whence);

    s32Ret = res;
    if (res != (loff_t)s32Ret)
        s32Ret = -EOVERFLOW;

    return s32Ret;
}

static inline int SeperateString(char *s, char **left, char **right)
{
    char *p = s;

    while (*p != '\0' && *p++ != '=')
        ;

    if (*--p != '=')
        return -1;

    *p++ = '\0';
    *left = s;
    *right = p;
    return 0;
}

static inline int SearchMod(char *s)
{
    int i;

    for (i = 0; i < E_MI_MODULE_ID_MAX; i++)
    {
        if (!strncasecmp((char *)g_pstLogConfigInfo[i].u8ModName, s, sizeof(g_pstLogConfigInfo[i].u8ModName)))
            return i;
    }
    return -1;
}

static inline char *StripString(char *s, char *d)
{
    char *p = d;

    do
    {
        if (*s == '\n')
            *s = '\0';
        if (*s != ' ')
            *p++ = *s;
    } while (*s++ != '\0');

    return d;
}

static char *strlwr(char *s)
{
    char *str = s;

    while (*str != '\0')
    {
        if (*str >= 'A' && *str <= 'Z')
            *str += 'a' - 'A';
        str++;
    }
    return s;
}

MI_DBG_LEVEL_e GetModuleLevel(MI_U8 *szProcName)
{
    MI_DBG_LEVEL_e eLevel;
    char path[256];
    struct file *pFile;
    MI_S8 s8buf = 0;
    MI_S32 s32Len;

    CamOsSnprintf(path, sizeof(path), "/sys/module/%s/parameters/debug_level", strlwr((char *)szProcName));

    pFile = FileOpen((MI_S8 *)path, 0);
    if (pFile)
    {
        s32Len = FileRead(pFile, (MI_U8 *)&s8buf, 1);
        FileClose(pFile);
        if (s32Len == 1)
            return s8buf - '0';
    }
    eLevel = MI_DBG_WRN;

    return eLevel;
}

MI_S32 SetModuleLevel(MI_U8 *szProcName, int level)
{
    char path[256];
    struct file *pFile;
    MI_S8 s8buf = 0;

    CamOsSnprintf(path, sizeof(path), "/sys/module/%s/parameters/debug_level", strlwr((char *)szProcName));
    pFile = FileOpen((MI_S8 *)path, 1);
    if (pFile)
    {
        s8buf = level + '0';
        FileWrite(pFile, &s8buf, 1, TRUE);
        FileClose(pFile);
        return 0;
    }

    return -1;
}

inline MI_S32 _MI_RingBufferResetPos(RingBufferInfo_t *pstRingBufInfo, int rwflag)
{
    MI_SYS_BUG_ON(383, !pstRingBufInfo);

    switch (rwflag)
    {
        case 0:
            pstRingBufInfo->u32ReadAddr = 0;
            break;
        case 1:
            pstRingBufInfo->u32WriteAddr = 0;
            break;
        case 2:
            pstRingBufInfo->u32ReadAddr = 0;
            pstRingBufInfo->u32WriteAddr = 0;
            break;
        default:
            SYS_ERR(398, "unkown rwflag=%d", rwflag);
            break;
    }

    return MI_SUCCESS;
}

inline void _MI_RingBufferInit(RingBufferInfo_t *pstRingBufInfo, MI_U32 bufSize, MI_U8 *addr)
{
    MI_SYS_BUG_ON(406, !bufSize);
    MI_SYS_BUG_ON(407, !addr);

    memset(pstRingBufInfo, 0, sizeof(RingBufferInfo_t));

    pstRingBufInfo->pu8StartAddrVir = addr;
    pstRingBufInfo->u32BufSize = bufSize;
    _MI_RingBufferResetPos(pstRingBufInfo, 2);
}

inline MI_BOOL _MI_RingBufferIsFull(RingBufferInfo_t *pstRingBufInfo)
{
    MI_SYS_BUG_ON(418, !pstRingBufInfo);
    MI_SYS_BUG_ON(419, !pstRingBufInfo->u32BufSize);
    return ((pstRingBufInfo->u32WriteAddr + 1) % pstRingBufInfo->u32BufSize) == pstRingBufInfo->u32ReadAddr;
}

inline MI_BOOL _MI_RingBufferIsEmpty(RingBufferInfo_t *pstRingBufInfo)
{
    MI_SYS_BUG_ON(425, !pstRingBufInfo);
    return pstRingBufInfo->u32WriteAddr == pstRingBufInfo->u32ReadAddr;
}

inline MI_BOOL _MI_RingBufferIsReWind(RingBufferInfo_t *pstRingBufInfo)
{
    MI_SYS_BUG_ON(431, !pstRingBufInfo);
    return pstRingBufInfo->u32WriteAddr < pstRingBufInfo->u32ReadAddr;
}

MI_S32 _MI_RingBuffer_WriteBuf(RingBufferInfo_t *pstRingBufInfo, MI_U8 *pu8Buf, MI_U32 u32MsgLen, MI_U32 u32UserOrKer)
{
    MI_U32 u32CopyLen[2] = {0};
    int i;
    int pos = 0;

    MI_SYS_BUG_ON(440, !pstRingBufInfo);
    MI_SYS_BUG_ON(441, !pstRingBufInfo->u32BufSize);

    if (_MI_RingBufferIsFull(pstRingBufInfo))
        return MI_ERR_SYS_NOBUF;

    if (!_MI_RingBufferIsReWind(pstRingBufInfo))
    {
        if (pstRingBufInfo->u32WriteAddr + u32MsgLen <= pstRingBufInfo->u32BufSize)
        {
            u32CopyLen[0] = u32MsgLen;
        }
        else
        {
            u32CopyLen[0] = pstRingBufInfo->u32BufSize - pstRingBufInfo->u32WriteAddr;
            u32CopyLen[1] = pstRingBufInfo->u32WriteAddr + u32MsgLen - pstRingBufInfo->u32BufSize;
        }
    }
    else
    {
        if (pstRingBufInfo->u32WriteAddr + u32MsgLen < pstRingBufInfo->u32ReadAddr)
        {
            u32CopyLen[0] = u32MsgLen;
        }
        else
        {
            if (pstRingBufInfo->u32WriteAddr + u32MsgLen < pstRingBufInfo->u32BufSize)
                pstRingBufInfo->u32ReadAddr = pstRingBufInfo->u32WriteAddr + u32MsgLen + 1;
            else
                pstRingBufInfo->u32ReadAddr = pstRingBufInfo->u32WriteAddr + u32MsgLen + 1 - pstRingBufInfo->u32BufSize;
            return MI_ERR_SYS_NOBUF;
        }
    }

    for (i = 0; i < 2; i++)
    {
        if (u32CopyLen[i])
        {
            if (u32UserOrKer == 1)
            {
                memcpy(pstRingBufInfo->pu8StartAddrVir + pstRingBufInfo->u32WriteAddr, pu8Buf + pos, u32CopyLen[i]);
            }
            else
            {
                if (CamOsCopyFromUpperLayer(pstRingBufInfo->pu8StartAddrVir + pstRingBufInfo->u32WriteAddr, pu8Buf + pos, u32CopyLen[i]))
                {
                    SYS_ERR(503, "copy_from_user error\n");
                    return MI_ERR_SYS_NOBUF;
                }
            }
            pos = u32CopyLen[i];
            pstRingBufInfo->u32WriteAddr = (pstRingBufInfo->u32WriteAddr + u32CopyLen[i]) % pstRingBufInfo->u32BufSize;
            pstRingBufInfo->u64WriteCount += u32CopyLen[i];
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_RingBuffer_ReadBuf(RingBufferInfo_t *pstRingBufInfo, MI_U8 *pu8Buf, MI_U32 u32BufLen, MI_U32 *pu32CopyLen, MI_BOOL bKernelCopy)
{
    MI_U32 u32DataLen[2] = {0};
    int i;
    int pos = 0;

    MI_SYS_BUG_ON(522, !pstRingBufInfo);
    MI_SYS_BUG_ON(523, !pstRingBufInfo->u32BufSize);
    MI_SYS_BUG_ON(524, !pu32CopyLen);

    if (!_MI_RingBufferIsReWind(pstRingBufInfo)
        || pstRingBufInfo->u32ReadAddr + u32BufLen <= pstRingBufInfo->u32BufSize)
    {
        u32DataLen[0] = min(pstRingBufInfo->u32WriteAddr - pstRingBufInfo->u32ReadAddr, u32BufLen);
        *pu32CopyLen = u32DataLen[0];
    }
    else
    {
        u32DataLen[0] = min(pstRingBufInfo->u32BufSize - pstRingBufInfo->u32ReadAddr, u32BufLen);
        u32DataLen[1] = min(pstRingBufInfo->u32WriteAddr, u32BufLen - u32DataLen[0]);
        *pu32CopyLen = u32DataLen[0] + u32DataLen[1];
    }

    for (i = 0; i < 2; i++)
    {
        if (u32DataLen[i])
        {
            if (!bKernelCopy)
            {
                if (CamOsCopyToUpperLayer(pu8Buf + pos, pstRingBufInfo->pu8StartAddrVir + pstRingBufInfo->u32ReadAddr, u32DataLen[i]))
                {
                    SYS_ERR(558, "copy_to_user error\n");
                    return MI_ERR_SYS_FAILED;
                }
            }
            else
            {
                memcpy(pu8Buf + pos, pstRingBufInfo->pu8StartAddrVir + pstRingBufInfo->u32ReadAddr, u32DataLen[i]);
            }
            pos = u32DataLen[i];
            pstRingBufInfo->u32ReadAddr = (pstRingBufInfo->u32ReadAddr + u32DataLen[i]) % pstRingBufInfo->u32BufSize;
            pstRingBufInfo->u64ReadCount += u32DataLen[i];
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_LOG_IMPL_Snprintf(MI_U8 *pu8Str, MI_U32 u32Len, const MI_U8 *pszFormat, ...)
{
    MI_S32 s32Len;
    va_list stArgs;

    va_start(stArgs, pszFormat);
    s32Len = vsnprintf((char *)pu8Str, u32Len, (const char *)pszFormat, stArgs);
    va_end(stArgs);

    return s32Len;
}

inline MI_S32 MI_SYS_LOG_IMPL_Vnprintf(MI_U8 *pszStr, MI_U32 ulLen, const MI_U8 *pszFormat, va_list stVAList)
{
    return vsnprintf((char *)pszStr, ulLen, (const char *)pszFormat, stVAList);
}

MI_S32 _MI_SYS_LOG_IMPL_ConfigInfoInit(void)
{
    int moduleIdx;
    int ret;

    ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"sys-logConfig", sizeof(MI_SYS_LogConfigInfo_t) * E_MI_MODULE_ID_MAX,
                           &g_stLogBuffer.phyStartPhyAddr);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(612, "mma alloc fail\n");
        return MI_ERR_SYS_FAILED;
    }

    g_stLogBuffer.pStartVirAddr = mi_sys_Vmap(g_stLogBuffer.phyStartPhyAddr, sizeof(MI_SYS_LogConfigInfo_t) * E_MI_MODULE_ID_MAX, FALSE);
    if (g_stLogBuffer.pStartVirAddr == NULL)
    {
        DBG_ERR(619, "call mi_sys_Vmap fail\n");
        return MI_ERR_SYS_FAILED;
    }

    memset(g_stLogBuffer.pStartVirAddr, 0, sizeof(MI_SYS_LogConfigInfo_t) * E_MI_MODULE_ID_MAX);

    g_pstLogConfigInfo = g_stLogBuffer.pStartVirAddr;

    for (moduleIdx = 0; moduleIdx < E_MI_MODULE_ID_MAX; moduleIdx++)
    {
        g_pstLogConfigInfo[moduleIdx].eLogLevel = MI_DBG_WRN;
        g_pstLogConfigInfo[moduleIdx].eLogPrintPos = E_MI_SYS_LOG_OUTPUT_SERIAL;
        MI_SYS_LOG_IMPL_Snprintf(g_pstLogConfigInfo[moduleIdx].u8ModName, sizeof(g_pstLogConfigInfo[moduleIdx].u8ModName),
                                 (const MI_U8 *)"modulemax");
    }

    return ret;
}

MI_S32 _MI_SYS_LOG_IMPL_LogBufferInit(void)
{
    MI_U32 bufSize;
    MI_U8 *addrVir;

    memset(&g_stLogBufferInfo, 0, sizeof(g_stLogBufferInfo));
    bufSize = ALIGN(logBufSize * 1024, 4096);

    if (bufSize >= 1024 * 1024)
        bufSize = 1024 * 1024;

    CamOsConditionInit(&g_stLogBufferInfo.wqNoData);
    CamOsTsemInit(&g_stLogBufferInfo.semWrite, 1);
    if (mi_sys_MMA_Alloc(NULL, (MI_U8 *)"sys-logBuffer", bufSize, &g_stLogBufferInfo.phyStartAddrPhy))
    {
        SYS_ERR(655, "mma alloc fail\n");
        return MI_ERR_SYS_FAILED;
    }

    addrVir = mi_sys_Vmap(g_stLogBufferInfo.phyStartAddrPhy, bufSize, FALSE);
    if (!addrVir)
    {
        SYS_ERR(662, "call mi_sys_Vmap fail\n");
        return MI_ERR_SYS_FAILED;
    }

    _MI_RingBufferInit(&g_stLogBufferInfo.stRingBufInfo, bufSize, addrVir);
    return MI_SUCCESS;
}

inline MI_S32 LogUdiskSave(const MI_S8 *pFileName, MI_S8 *pData, MI_U32 u32DataLen)
{
    MI_S32 s32WriteLen = 0;
    struct file *pFile = NULL;

    pFile = FileOpen(pFileName, 1);
    if (NULL == pFile)
    {
        DBG_ERR(679, "FileOpen %s failure..............\n", pFileName);
        return MI_ERR_SYS_FAILED;
    }

    s32WriteLen = FileWrite(pFile, pData, u32DataLen, FALSE);
    FileClose(pFile);

    return MI_SUCCESS;
}

static inline MI_SYS_LogOutputPos_e GetLogPrintMode(void)
{
    if (g_bSetLogFileFlag == TRUE)
        return E_MI_SYS_LOG_OUTPUT_UDISK;

    return E_MI_SYS_LOG_OUTPUT_SERIAL;
}

MI_U32 GetTimeMs(void)
{
    CamOsTimespec_t tv;

    CamOsGetMonotonicTime(&tv);
    return tv.nSec * 1000 + tv.nNanoSec / 1000000;
}

static MI_S32 MI_SYS_LOG_IMPL_PrintLogToBuf(const char *format, ...)
{
    char logStr[256] = {0};
    MI_U32 msgLen;
    va_list args;

    if (!g_u8LogInit)
    {
        DBG_ERR(731, "log device not init!\n");
        return MI_ERR_SYS_FAILED;
    }

    va_start(args, format);
    msgLen = MI_SYS_LOG_IMPL_Vnprintf((MI_U8 *)logStr, sizeof(logStr) - 1, (const MI_U8 *)format, args);
    va_end(args);

    if (msgLen >= sizeof(logStr) - 1)
    {
        logStr[255] = '\0';
        logStr[254] = '\n';
        logStr[253] = '.';
        logStr[252] = '.';
        logStr[251] = '.';
    }

    return MI_SYS_LOG_IMPL_WriteBuf((MI_U8 *)logStr, msgLen, 1);
}

void MI_SYS_LOG_IMPL_PrintLog(const char *format, ...)
{
    va_list args;
    MI_U32 u32MsgLen;
    char log_str[256] = {'a'};

    log_str[255] = 'b';
    log_str[254] = 'c';

    va_start(args, format);
    u32MsgLen = MI_SYS_LOG_IMPL_Vnprintf((MI_U8 *)log_str, sizeof(log_str), (const MI_U8 *)format, args);
    va_end(args);

    if (u32MsgLen >= sizeof(log_str))
    {
        log_str[255] = '\0';
        log_str[254] = '\n';
        log_str[253] = '.';
        log_str[252] = '.';
        log_str[251] = '.';
    }

    if (g_u8LogInit && GetLogPrintMode() == E_MI_SYS_LOG_OUTPUT_UDISK)
    {
        if (g_bNeedLogBuffer)
            MI_SYS_LOG_IMPL_PrintLogToBuf("%s", log_str);
    }
    else
    {
        MI_COMMON_Print("%s", log_str);
    }
}
EXPORT_SYMBOL(MI_SYS_LOG_IMPL_PrintLog);

inline MI_S32 MI_SYS_LOG_IMPL_WriteBuf(MI_U8 *pu8Buf, MI_U32 u32MsgLen, MI_U32 u32UserOrKer)
{
    int ret;

    if (0 == g_stLogBufferInfo.stRingBufInfo.u32BufSize)
    {
        SYS_ERR(812, "0 == g_stLogBufferInfo.stRingBufInfo.u32BufSize\n");
        return MI_SUCCESS;
    }

    CamOsSpinLockIrqSave(&g_logFileLock);
    ret = _MI_RingBuffer_WriteBuf(&g_stLogBufferInfo.stRingBufInfo, pu8Buf, u32MsgLen, u32UserOrKer);
    CamOsSpinUnlockIrqRestore(&g_logFileLock);

    CamOsConditionWakeUpAll(&g_stLogBufferInfo.wqNoData);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_LOG_IMPL_ReadBuf(MI_U8 *pu8Buf, MI_U32 u32BufLen, MI_U32 *pu32CopyLen, MI_BOOL bKernelCopy)
{
    int ret;
    RingBufferInfo_t stCurRingBufInfo;

    if (0 == g_stLogBufferInfo.stRingBufInfo.u32BufSize)
    {
        SYS_ERR(837, "Log Buffer size is 0, Please confige the Buffer size\n");
        return MI_ERR_SYS_FAILED;
    }

    CamOsSpinLockIrqSave(&g_logFileLock);
    stCurRingBufInfo = g_stLogBufferInfo.stRingBufInfo;
    CamOsSpinUnlockIrqRestore(&g_logFileLock);

    ret = _MI_RingBuffer_ReadBuf(&stCurRingBufInfo, pu8Buf, u32BufLen, pu32CopyLen, bKernelCopy);
    if (ret != MI_SUCCESS)
    {
        SYS_ERR(848, "ReadBuf fial ret=%d\n", ret);
    }

    CamOsSpinLockIrqSave(&g_logFileLock);
    g_stLogBufferInfo.stRingBufInfo.u32ReadAddr = stCurRingBufInfo.u32ReadAddr;
    g_stLogBufferInfo.stRingBufInfo.u64ReadCount = stCurRingBufInfo.u64ReadCount;
    CamOsSpinUnlockIrqRestore(&g_logFileLock);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_LOG_IMPL_LogAddModule(const MI_U8 *szProcName, MI_ModuleId_e eModuleID)
{
    if (!g_pstLogConfigInfo || eModuleID >= E_MI_MODULE_ID_MAX)
        return MI_ERR_SYS_FAILED;

    MI_SYS_LOG_IMPL_Snprintf(g_pstLogConfigInfo[eModuleID].u8ModName, sizeof(g_pstLogConfigInfo[eModuleID].u8ModName),
                             (const MI_U8 *)"%s", szProcName);
    g_pstLogConfigInfo[eModuleID].eLogLevel =
        GetModuleLevel((MI_U8 *)strlwr((char *)g_pstLogConfigInfo[eModuleID].u8ModName));

    return MI_SUCCESS;
}

MI_S32 MI_SYS_LOG_IMPL_LogRemoveModule(MI_ModuleId_e eModuleID)
{
    if (!g_pstLogConfigInfo || eModuleID >= E_MI_MODULE_ID_MAX)
        return MI_ERR_SYS_FAILED;

    g_pstLogConfigInfo[eModuleID].eLogLevel = MI_DBG_WRN;
    MI_SYS_LOG_IMPL_Snprintf(g_pstLogConfigInfo[eModuleID].u8ModName, sizeof(g_pstLogConfigInfo[eModuleID].u8ModName),
                             (const MI_U8 *)"ModuleMax");

    return MI_SUCCESS;
}

MI_S32 MI_SYS_LOG_IMPL_Init(void)
{
    MI_U32 u32ModuleId;
    MI_U8 u8ModuleName[10] = {0};

    CamOsSpinInit(&g_logFileLock);
    CamOsTsemInit(&g_logFileMutex, 1);
    _MI_SYS_LOG_IMPL_ConfigInfoInit();

    g_bNeedLogBuffer = (logBufSize > 0) ? TRUE : FALSE;
    if (g_bNeedLogBuffer)
    {
        _MI_SYS_LOG_IMPL_LogBufferInit();
        _MI_SYS_LOG_IMPL_LogUdiskInit((const MI_U8 *)g_udiskLogFile);
    }

    for (u32ModuleId = 0; u32ModuleId < E_MI_MODULE_ID_MAX; u32ModuleId++)
    {
        _MI_SYS_IMPL_ModuleIdToPrefixName(u32ModuleId, (char *)u8ModuleName);

        MI_SYS_LOG_IMPL_LogAddModule(u8ModuleName, u32ModuleId);
    }

    g_u8LogInit = 1;

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_LOG_IMPL_LogBufferExit(void)
{
    if (g_stLogBufferInfo.stRingBufInfo.pu8StartAddrVir)
    {
        mi_sys_UnVmap(g_stLogBufferInfo.stRingBufInfo.pu8StartAddrVir);
        mi_sys_MMA_Free(g_stLogBufferInfo.phyStartAddrPhy);
        g_stLogBufferInfo.stRingBufInfo.pu8StartAddrVir = NULL;
        g_stLogBufferInfo.phyStartAddrPhy = 0;
    }
    CamOsTsemDeinit(&g_stLogBufferInfo.semWrite);

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_LOG_IMPL_ConfigInfoExit(void)
{
    if (g_stLogBuffer.pStartVirAddr)
    {
        mi_sys_UnVmap(g_stLogBuffer.pStartVirAddr);
        mi_sys_MMA_Free(g_stLogBuffer.phyStartPhyAddr);
        g_stLogBuffer.pStartVirAddr = NULL;
        g_stLogBuffer.phyStartPhyAddr = 0;
        g_pstLogConfigInfo = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_LOG_IMPL_Exit(void)
{
    MI_U32 u32ModuleId;
    MI_U8 u8ModuleName[10] = {0};

    for (u32ModuleId = 0; u32ModuleId < E_MI_MODULE_ID_MAX; u32ModuleId++)
    {
        _MI_SYS_IMPL_ModuleIdToPrefixName(u32ModuleId, (char *)u8ModuleName);
        MI_SYS_LOG_IMPL_LogRemoveModule(u32ModuleId);
    }

    if (g_pLogUdiskTask)
    {
        CamOsThreadStop(g_pLogUdiskTask);
        g_pLogUdiskTask = NULL;
    }
    g_u8LogInit = 0;

    if (g_bNeedLogBuffer)
        _MI_SYS_LOG_IMPL_LogBufferExit();

    _MI_SYS_LOG_IMPL_ConfigInfoExit();
    CamOsTsemDeinit(&g_logFileMutex);

    return MI_SUCCESS;
}

int MI_SYS_LOG_IMPL_ProcRead(struct seq_file *s, void *pArg)
{
    MI_U32 i;
    MI_U8 u8Level;

    if (!g_u8LogInit)
    {
        seq_printf(s, "    Log module not init\n");
        return 0;
    }

    seq_printf(s, "---------------- Log Path ------------------------\n");
    seq_printf(s, "log path:  %s\n", g_udiskLogFile);

    seq_printf(s, "---------------- Store Path ----------------------\n");
    seq_printf(s, "store path:  %s\n", g_storePath);

    seq_printf(s, "---------------- Module Log Level ----------------\n");
    seq_printf(s, "Log module\t  Level\n");
    seq_printf(s, "--------------------------\n");
    for (i = 0; i < E_MI_MODULE_ID_MAX; i++)
    {
        if (strcmp((char *)g_pstLogConfigInfo[i].u8ModName, "modulemax"))
        {
            g_pstLogConfigInfo[i].eLogLevel = GetModuleLevel(g_pstLogConfigInfo[i].u8ModName);
            u8Level = g_pstLogConfigInfo[i].eLogLevel;
            seq_printf(s, "%-16s  %d(%s)\n", g_pstLogConfigInfo[i].u8ModName, u8Level, g_debugLevelName[u8Level]);
        }
    }

    seq_printf(s, "\nhelp example:\n");
    seq_printf(s, "echo mi_sys=2 > /proc/mi_modules/mi_log_info \n");
    seq_printf(s, "echo mi_vdisp=1 > /proc/mi_modules/mi_log_info \n");
    seq_printf(s, "echo log=/mnt > /proc/mi_modules/mi_log_info \n");
    seq_printf(s, "echo storepath=/mnt > /proc/mi_modules/mi_log_info \n");

    return 0;
}

ssize_t MI_SYS_LOG_IMPL_ProcWrite(struct file *file, const char *buf, size_t count, loff_t *ppos)
{
    char m[128 + 1] = {0};
    char d[sizeof(m)] = {0};
    size_t len;
    char *left;
    char *right;
    int idx;
    int level;
    int nRet;

    if (*ppos >= sizeof(m) - 1)
        return -EFBIG;

    len = min(count, sizeof(m) - 1);
    if (copy_from_user(m, buf, len))
        return -EFAULT;

    if (!g_u8LogInit)
    {
        DBG_ERR(1037, "    Log module not init!\n");
        goto out;
    }

    StripString(m, d);

    if (!strncasecmp("help", m, 4))
    {
        printk("To modify the level, use command line in shell: \n");
        printk("    echo module_name = level_number > /proc/msp/log\n");
        printk("    level_number: 0-fatal, 1-error, 2-warning, 3-info\n");
        printk("    example: 'echo HI_DEMUX=3 > /proc/msp/log'\n");
        printk("    will change log levle of module \"HI_DEMUX\" to 3, then, \n");
        printk("all message with level higher than \"info\" will be printed.\n");
        printk("Use 'echo \"all = x\" > /proc/msp/log' to change all modules.\n");

        printk("\n\nTo modify the log path, use command line in shell: \n");
        printk("Use 'echo \"log = x\" > /proc/msp/log' to set log path.\n");
        printk("Use 'echo \"log = /dev/null\" > /proc/msp/log' to close log udisk output.\n");
        printk("    example: 'echo log=/home > /proc/msp/log'\n");

        printk("\n\nTo modify the debug file store path, use command line in shell: \n");
        printk("Use 'echo \"storepath = x\" > /proc/msp/log' to set debug file path.\n");
        printk("    example: 'echo storepath=/tmp > /proc/msp/log'\n");
    }

    if (SeperateString(d, &left, &right))
    {
        DBG_WRN(1066, "string is unkown!\n");
        goto out;
    }

    if (!strncasecmp("log", left, 4))
    {
        if (strlen(right) >= sizeof(g_szPathBuf))
        {
            DBG_ERR(1074, "    Log path length is over than %d!\n", (int)sizeof(g_szPathBuf));
            goto out;
        }

        CamOsTsemDownInterruptible(&g_logFileMutex);

        memset(g_szPathBuf, 0, sizeof(g_szPathBuf));
        memcpy(g_szPathBuf, right, strlen(right));

        if (memcmp(g_szPathBuf, "/dev/null", 9))
            g_bSetLogFileFlag = TRUE;
        else
            g_bSetLogFileFlag = FALSE;

        g_pstLogConfigInfo->u8UdiskFlag = g_bSetLogFileFlag;

        g_udiskLogFile = g_szPathBuf;

        CamOsTsemUp(&g_logFileMutex);

        DBG_INFO(1098, "set log path is g_szPathBuf = %s\n", g_udiskLogFile);
    }
    else if (!strncasecmp("storepath", left, 10))
    {
        if (strlen(right) >= sizeof(g_szStorePathBuf))
        {
            DBG_ERR(1106, "    Store path length is over than %d!\n", (int)sizeof(g_szStorePathBuf));
            goto out;
        }

        CamOsTsemDownInterruptible(&g_logFileMutex);

        memset(g_szStorePathBuf, 0, sizeof(g_szStorePathBuf));
        memcpy(g_szStorePathBuf, right, strlen(right));

        g_storePath = g_szStorePathBuf;

        CamOsTsemUp(&g_logFileMutex);

        DBG_ERR(1119, "set log path is StorePath = %s\n", g_szStorePathBuf);
    }
    else
    {
        level = CamOsStrtol(right, NULL, 10);
        if (!level && *right != '0')
        {
            DBG_WRN(1128, "invalid value!\n");
            goto out;
        }

        if (!strncasecmp("all", left, 4))
        {
            int i;

            for (i = 0; i < E_MI_MODULE_ID_MAX; i++)
            {
                g_pstLogConfigInfo[i].eLogLevel = level;
                SetModuleLevel((MI_U8 *)strlwr((char *)g_pstLogConfigInfo[i].u8ModName), level);
            }
        }
        else
        {
            idx = SearchMod(left);
            if (-1 == idx)
            {
                DBG_WRN(1146, "%s not found in array!\n", left);
                return count;
            }

            g_pstLogConfigInfo[idx].eLogLevel = level;
            nRet = SetModuleLevel((MI_U8 *)strlwr((char *)g_pstLogConfigInfo[idx].u8ModName), level);
            if (nRet != 0)
                return count;
        }
    }

out:
    *ppos = len;
    return len;
}

int LogUdiskWriteThread(void *pArg)
{
    MI_U8 *szBuf = NULL;
    MI_U32 szLen = 96 * 1024;
    MI_U32 u32ReadLen = 0;
    MI_U32 s32Ret;
    MI_BOOL bSetFileFlag;
    MI_U8 szFileName[128] = {0};

    while (1)
    {
        CamOsTsemDownInterruptible(&g_logFileMutex);

        bSetFileFlag = g_bSetLogFileFlag;

        MI_SYS_LOG_IMPL_Snprintf(szFileName, sizeof(szFileName) - 1, (const MI_U8 *)"%s/mi.log", g_udiskLogFile);

        CamOsTsemUp(&g_logFileMutex);

        if (CamOsThreadShouldStop() == CAM_OS_OK)
            break;

        if (!bSetFileFlag)
        {
            if (szBuf)
            {
                CamOsMemRelease(szBuf);
            }

            CamOsMsSleep(10);
            szBuf = NULL;
            continue;
        }

        if (!szBuf)
        {
            szBuf = CamOsMemAlloc(szLen);
            MI_SYS_BUG_ON(1206, !szBuf);
        }

        CamOsConditionTimedWait(&g_stLogBufferInfo.wqNoData, !_MI_RingBufferIsEmpty(&g_stLogBufferInfo.stRingBufInfo), 100);

        s32Ret = MI_SYS_LOG_IMPL_ReadBuf(szBuf, szLen - 1, &u32ReadLen, TRUE);
        szBuf[u32ReadLen] = '\0';
        if (s32Ret == MI_SUCCESS)
        {
            LogUdiskSave((const MI_S8 *)szFileName, (MI_S8 *)szBuf, u32ReadLen);
        }
    }

    if (szBuf)
    {
        CamOsMemRelease(szBuf);
    }

    return 0;
}

inline MI_S32 _MI_SYS_LOG_IMPL_LogUdiskInit(const MI_U8 *pUdiskFolder)
{
    CamOsRet_e eRet;
    CamOsThreadAttrb_t tAttr;

    memset(&tAttr, 0, sizeof(tAttr));

    if (!pUdiskFolder)
        return MI_ERR_SYS_NOT_PERM;

    if (!g_pLogUdiskTask)
    {
        tAttr.nPriority = 1;
        tAttr.nStackSize = 2048;
        tAttr.szName = "mi_log";

        eRet = CamOsThreadCreate(&g_pLogUdiskTask, &tAttr, (void *)LogUdiskWriteThread, (void *)pUdiskFolder);
        if (eRet != CAM_OS_OK)
        {
            DBG_ERR(1250, "create log Udisk write thread failed\n");
            return MI_ERR_SYS_FAILED;
        }

        CamOsThreadWakeUp(g_pLogUdiskTask);
    }

    return MI_SUCCESS;
}
