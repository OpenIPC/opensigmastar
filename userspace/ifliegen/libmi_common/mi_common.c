#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

#include "cam_os_wrapper.h"
#include "mi_common.h"
#include "mi_common_datatype.h"
#include "mi_device_attr.h"

#define MI_FD_TABLE_SIZE 47

static pthread_mutex_t g_miFdLock  = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t  g_miLockOnce = PTHREAD_ONCE_INIT;

int g_lastFdIndex = -1;
int g_miFdTable[MI_FD_TABLE_SIZE];

static void _MI_COMMON_InitFdLock(void)
{
    pthread_mutex_init(&g_miFdLock, NULL);
}

static void _MI_COMMON_PrepareFdLock(void)
{
    pthread_mutex_lock(&g_miFdLock);
}

static void _MI_COMMON_ParentFdLock(void)
{
    pthread_mutex_unlock(&g_miFdLock);
}

static void _MI_COMMON_Init(void)
{
    MI_S32 ret = pthread_atfork(_MI_COMMON_PrepareFdLock, _MI_COMMON_ParentFdLock, _MI_COMMON_InitFdLock);

    if (ret)
    {
        CamOsPrintf("init fd lock failed %d\n", ret);
    }
}

void MI_COMMON_Init(void)
{
    pthread_once(&g_miLockOnce, _MI_COMMON_Init);
}

MI_S32 MI_COMMON_CheckDevNum(const char *au8ModuleName)
{
    FILE *      fp = NULL;
    MI_U32      u32DevMajor, u32DevMinor;
    MI_U32      u32SysfsMajor, u32SysfsMinor;
    struct stat stFileStat;
    MI_S32      s32Ret = -1;
    char        au8DevPath[64];
    char        au8SysfsMiPath[2][128];
    MI_U8       i;

    if (!au8ModuleName)
    {
        return -1;
    }
    snprintf(au8DevPath, sizeof(au8DevPath), "/dev/%s", au8ModuleName);
    snprintf(au8SysfsMiPath[0], sizeof(au8SysfsMiPath[0]), "/sys/class/mi/%s/dev", au8ModuleName);
    snprintf(au8SysfsMiPath[1], sizeof(au8SysfsMiPath[1]), "/sys/class/dualos-adaptor/%s/dev", au8ModuleName);

    if (access(au8DevPath, F_OK) || stat(au8DevPath, &stFileStat))
    {
        return -1;
    }
    u32DevMajor = major(stFileStat.st_rdev);
    u32DevMinor = minor(stFileStat.st_rdev);

    for (i = 0; i < 2 && !fp; i++)
    {
        fp = fopen(au8SysfsMiPath[i], "r");
    }
    if (!fp)
    {
        return -1;
    }
    if (fscanf(fp, "%d:%d", &u32SysfsMajor, &u32SysfsMinor) == 2)
    {
        s32Ret = MI_SUCCESS;
    }
    if (fclose(fp))
    {
        CamOsPrintf("file close failed\n");
    }
    if (s32Ret == MI_SUCCESS && (u32SysfsMajor != u32DevMajor || u32SysfsMinor != u32DevMinor))
    {
        CamOsPrintf("device number does not match u32DevMajor:%u, u32SysfsMajor=%u, u32DevMinor:%u, u32SysfsMinor=%u\n",
                    u32DevMajor, u32SysfsMajor, u32DevMinor, u32SysfsMinor);
        s32Ret = -1;
    }

    return s32Ret;
}

int _MI_WRAPPER_DEVICE_Open(mi_device_attr_t *pstDeviceAttr)
{
    if (pstDeviceAttr->midev_fd == -1 || pstDeviceAttr->mipid != getpid())
    {
        char str[128] = {0};

        pthread_mutex_lock(&g_miFdLock);
        if (pstDeviceAttr->midev_fd == -1 || pstDeviceAttr->mipid != getpid())
        {
            int flags;

            CamOsSnprintf(str, sizeof(str), "mi_%s", pstDeviceAttr->moduleName);
            if (MI_COMMON_CheckDevNum(str) < 0)
            {
                CamOsSnprintf(str, sizeof(str), "[%s] the device number check fail\n", pstDeviceAttr->moduleName);
                CamOsPanic(str);
            }
            CamOsSnprintf(str, sizeof(str), "/dev/mi_%s", pstDeviceAttr->moduleName);
            pstDeviceAttr->midev_fd = open(str, O_RDWR);
            if (pstDeviceAttr->midev_fd > 0)
            {
                int tmpfd = pstDeviceAttr->midev_fd;

                if (g_lastFdIndex >= 0 && tmpfd < g_miFdTable[g_lastFdIndex])
                {
                    tmpfd = fcntl(pstDeviceAttr->midev_fd, F_DUPFD, g_miFdTable[g_lastFdIndex]);
                    close(pstDeviceAttr->midev_fd);
                }
                pstDeviceAttr->midev_fd = tmpfd < 0 ? -1 : tmpfd;
                if (tmpfd > 0 && g_lastFdIndex < MI_FD_TABLE_SIZE - 1)
                {
                    g_miFdTable[++g_lastFdIndex] = tmpfd;
                }
                else
                {
                    CamOsSnprintf(str, sizeof(str), "[%s] failed to add fd to table, fd:%d, last_fd_index:%d \n",
                                  pstDeviceAttr->moduleName, pstDeviceAttr->midev_fd, g_lastFdIndex);
                    CamOsPanic(str);
                }
            }
            pstDeviceAttr->mipid = getpid();
            flags = fcntl(pstDeviceAttr->midev_fd, F_GETFD);
            fcntl(pstDeviceAttr->midev_fd, F_SETFD, flags | FD_CLOEXEC);
        }
        pthread_mutex_unlock(&g_miFdLock);
    }

    if (pstDeviceAttr->midev_fd < 0)
    {
        CamOsPrintf("[%s] failed to open /dev/mi_%s!(%s)\n", pstDeviceAttr->moduleName, pstDeviceAttr->moduleName,
                    strerror(errno));
    }

    return pstDeviceAttr->midev_fd;
}

int _MI_WRAPPER_DEVICE_Close(mi_device_attr_t *pstDeviceAttr)
{
    int ret;

    pthread_mutex_lock(&g_miFdLock);
    if (pstDeviceAttr->midev_fd < 0 || pstDeviceAttr->mipid != getpid())
    {
        ret = -1;
        CamOsPrintf("[%s] failed to close /dev/mi_%s, fd is Invalid !\n", pstDeviceAttr->moduleName,
                    pstDeviceAttr->moduleName);
    }
    else
    {
        ret = close(pstDeviceAttr->midev_fd);
        if (ret == 0)
        {
            if (g_lastFdIndex >= 0 && g_miFdTable[g_lastFdIndex] == pstDeviceAttr->midev_fd)
            {
                g_miFdTable[g_lastFdIndex--] = -1;
            }
            pstDeviceAttr->midev_fd = -1;
        }
        else if (ret < 0)
        {
            CamOsPrintf("[%s] failed to close /dev/mi_%s!(%s)\n", pstDeviceAttr->moduleName, pstDeviceAttr->moduleName,
                        strerror(errno));
        }
    }
    pthread_mutex_unlock(&g_miFdLock);

    return ret;
}
