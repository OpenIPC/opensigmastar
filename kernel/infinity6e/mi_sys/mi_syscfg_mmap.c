#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kmod.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_syscfg_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_syscfg.h"
#include "mi_sys_debug.h"

extern char *default_config_path;
MI_S32 MI_COMMON_SetupDebugFile(const char *name, MI_S32 (*write)(MI_SYS_DEBUG_HANDLE_t, const char **, int), MI_S32 (*read)(MI_SYS_DEBUG_HANDLE_t));
MI_S32 MI_COMMON_UnloadDebugFile(const char *name);
MI_S32 MI_COMMON_SetupDebugRawFile(const char *name, MI_S32 (*write)(const char *, MI_U64, size_t), MI_S32 (*read)(char *, MI_U64, size_t));
MI_S32 MI_COMMON_UnloadDebugRawFile(const char *name);

static MI_S32 MI_SYSCFG_SetMmap(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_ShowMmap(char *buf, MI_U64 off, MI_S32 v);
static void MI_SYSCFG_ReleaseMmap(void);
static MI_S32 MI_SYSCFG_SetMemory(MI_SYS_DEBUG_HANDLE_t handle, const char **args, MI_S32 count);
static MI_S32 MI_SYSCFG_ShowMemory(MI_SYS_DEBUG_HANDLE_t handle);
void MI_SYSCFG_SetupMmapLoader(void);
void MI_SYSCFG_MmapLoaderExit(void);
void MI_SYSCFG_CmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
void MI_SYSCFG_CmdqFreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
void MI_SYSCFG_InitCmdqMmapInfo(void);
void MI_SYSCFG_ExitCmdqMmapInfo(void);
MI_BOOL MI_SYSCFG_GetMmapInfo(const char *name, const MI_SYSCFG_MmapInfo_t **ppstMmap);
MI_BOOL MI_SYSCFG_GetMemoryInfo(const MI_SYSCFG_MemoryInfo_t **ppstMem);

#define MI_SYSCFG_MMAP_ITEM_MAX 24

static MI_SYSCFG_MemoryInfo_t _stMemoryInfo;

static struct
{
    const char *name;
    MI_SYSCFG_MmapInfo_t mmapInfo;
} _stMmapInfo[MI_SYSCFG_MMAP_ITEM_MAX];

int cmdQBufSize = 1024;
static MHAL_CMDQ_Mmap_Info_t gstCmdqMmap;

module_param(cmdQBufSize, int, 0644);
MODULE_PARM_DESC(cmdQBufSize, "set KBytes size of mma buf:\"CmdQ-Buffer\"");

static MI_S32 MI_SYSCFG_SetMmap(const char *buf, MI_U64 off, MI_S32 v)
{
    char name[32];
    MI_U32 u32[8];

    if (off >= _stMemoryInfo.u32MmapItemsNum)
    {
        printk("in %s:%d  \n", __FUNCTION__, 78);
        return -ENOKEY;
    }
    sscanf(buf, "%s%u%u%u%u%u%u%u%u", name, &u32[0], &u32[1], &u32[2], &u32[3], &u32[4], &u32[5], &u32[6], &u32[7]);
    _stMmapInfo[off].name = kstrdup(name, GFP_KERNEL);
    _stMmapInfo[off].mmapInfo.u8Gid = u32[0];
    _stMmapInfo[off].mmapInfo.u32Addr = u32[1];
    _stMmapInfo[off].mmapInfo.u32Size = u32[2];
    _stMmapInfo[off].mmapInfo.u8Layer = u32[3];
    _stMmapInfo[off].mmapInfo.u32Align = u32[4];
    _stMmapInfo[off].mmapInfo.u32MemoryType = u32[5];
    _stMmapInfo[off].mmapInfo.u8MiuNo = u32[6];
    _stMmapInfo[off].mmapInfo.u8CMAHid = u32[7];
    return v;
}

static MI_S32 MI_SYSCFG_ShowMmap(char *buf, MI_U64 off, MI_S32 v)
{
    if (off >= _stMemoryInfo.u32MmapItemsNum)
    {
        printk("in %s:%d\n", __FUNCTION__, 99);
        return -ENOKEY;
    }
    sprintf(buf, "%s:GID=%d,Addr=0x%x,Size=0x%x,Layer=%d,Align=0x%x,MemoryType=0x%x,MiuNo=%d,CMAID=%d\n",
            _stMmapInfo[off].name, _stMmapInfo[off].mmapInfo.u8Gid, _stMmapInfo[off].mmapInfo.u32Addr,
            _stMmapInfo[off].mmapInfo.u32Size, _stMmapInfo[off].mmapInfo.u8Layer, _stMmapInfo[off].mmapInfo.u32Align,
            _stMmapInfo[off].mmapInfo.u32MemoryType, _stMmapInfo[off].mmapInfo.u8MiuNo, _stMmapInfo[off].mmapInfo.u8CMAHid);
    return v;
}

static void MI_SYSCFG_ReleaseMmap(void)
{
    MI_U64 off;

    for (off = 0; off < _stMemoryInfo.u32MmapItemsNum; off++)
    {
        if (_stMmapInfo[off].name)
        {
            kfree(_stMmapInfo[off].name);
            memset(&_stMmapInfo[off], 0, sizeof(_stMmapInfo[off]));
        }
    }
}

static MI_S32 MI_SYSCFG_SetMemory(MI_SYS_DEBUG_HANDLE_t handle, const char **args, MI_S32 count)
{
    if (count != 7)
        return -EINVAL;
    {
        MI_U32 u32;

        kstrtou32(args[0], 0, &u32);
        _stMemoryInfo.u32TotalSize = u32;
        kstrtou32(args[1], 0, &u32);
        _stMemoryInfo.u32Miu0Size = u32;
        kstrtou32(args[2], 0, &u32);
        _stMemoryInfo.u32Miu1Size = u32;
        kstrtou32(args[3], 0, &u32);
        _stMemoryInfo.u32MiuBoundary = u32;
        kstrtou32(args[4], 0, &u32);
        _stMemoryInfo.u32MmapItemsNum = u32;
        kstrtou32(args[5], 0, &u32);
        _stMemoryInfo.bIs4kAlign = u32;
        kstrtou32(args[6], 0, &u32);
        _stMemoryInfo.bMiu1Enable = u32;
    }
    return count;
}

static MI_S32 MI_SYSCFG_ShowMemory(MI_SYS_DEBUG_HANDLE_t handle)
{
    if (!_stMemoryInfo.u32MmapItemsNum)
        return -ENOKEY;
    return handle.OnPrintOut(handle, "u32TotalSize:0x%x\nu32Miu0Size:0x%x\nu32Miu1Size:0x%x\nu32MiuBoundary:0x%x\nu32MmapItemsNum:%u\nbIs4kAlign:%d\nbMiu1Enable:%d\n",
                             _stMemoryInfo.u32TotalSize, _stMemoryInfo.u32Miu0Size, _stMemoryInfo.u32Miu1Size,
                             _stMemoryInfo.u32MiuBoundary, _stMemoryInfo.u32MmapItemsNum, _stMemoryInfo.bIs4kAlign,
                             _stMemoryInfo.bMiu1Enable);
}

void MI_SYSCFG_CmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MI_S32 eRet;
    void *pVirtPtr;
    MI_PHY u64PhysAddr = 0;
    MI_U32 cmdQBufSizeTmp;

    if (cmdQBufSize)
    {
        cmdQBufSizeTmp = cmdQBufSize * 1024;
        eRet = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"CMDMEM", cmdQBufSizeTmp, &u64PhysAddr);
        MI_SYS_BUG_ON(231, eRet != MI_SUCCESS);
        pVirtPtr = mi_sys_Vmap(u64PhysAddr, cmdQBufSizeTmp, FALSE);
        MI_SYS_BUG_ON(234, !pVirtPtr);
        pCmdqMmapInfo->u32CmdqMmapSize = cmdQBufSizeTmp;
        pCmdqMmapInfo->u32CmdqMmapPhyAddr = u64PhysAddr;
        pCmdqMmapInfo->u32CmdqMmapVirAddr = (MS_U32)pVirtPtr;
        memset(pVirtPtr, 0, cmdQBufSizeTmp);
    }
}

void MI_SYSCFG_CmdqFreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MI_S32 eRet;

    MI_SYS_BUG_ON(258, pCmdqMmapInfo->u32CmdqMmapVirAddr == NULL);
    mi_sys_UnVmap((void *)pCmdqMmapInfo->u32CmdqMmapVirAddr);
    MI_SYS_BUG_ON(261, pCmdqMmapInfo->u32CmdqMmapPhyAddr == NULL);
    eRet = mi_sys_MMA_Free(pCmdqMmapInfo->u32CmdqMmapPhyAddr);
    MI_SYS_BUG_ON(263, eRet != MI_SUCCESS);
}

void MI_SYSCFG_InitCmdqMmapInfo(void)
{
    memset(&gstCmdqMmap, 0, sizeof(gstCmdqMmap));
    MI_SYSCFG_CmdqAllocateBuffer(&gstCmdqMmap);
    MHAL_CMDQ_InitCmdqMmapInfo(&gstCmdqMmap);
}

void MI_SYSCFG_ExitCmdqMmapInfo(void)
{
    MI_S32 ret;

    ret = MHAL_CMDQ_DeinitCmdqMmapInfo();
    MI_SYS_BUG_ON(281, ret != MI_SUCCESS);
    MI_SYSCFG_CmdqFreeBuffer(&gstCmdqMmap);
    memset(&gstCmdqMmap, 0, sizeof(gstCmdqMmap));
}

MI_BOOL MI_SYSCFG_GetMmapInfo(const char *name, const MI_SYSCFG_MmapInfo_t **ppstMmap)
{
    int i;

    for (i = 0; i < _stMemoryInfo.u32MmapItemsNum; i++)
    {
        if (!strcmp(name, _stMmapInfo[i].name))
        {
            *ppstMmap = &_stMmapInfo[i].mmapInfo;
            return TRUE;
        }
    }
    return FALSE;
}
EXPORT_SYMBOL(MI_SYSCFG_GetMmapInfo);

MI_BOOL MI_SYSCFG_GetMemoryInfo(const MI_SYSCFG_MemoryInfo_t **ppstMem)
{
    if (_stMemoryInfo.u32MmapItemsNum)
    {
        *ppstMem = &_stMemoryInfo;
        return TRUE;
    }
    return FALSE;
}
EXPORT_SYMBOL(MI_SYSCFG_GetMemoryInfo);

void MI_SYSCFG_SetupMmapLoader(void)
{
    char strPath[50] = "\0";
    char argv1[50] = {0};
    char argv2[50] = "\0";
    char *argv[] = {argv1, argv2, NULL};
    static char *envp[] = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

    MI_COMMON_SetupDebugRawFile("mmap_info", (MI_S32 (*)(const char *, MI_U64, size_t))MI_SYSCFG_SetMmap,
                                (MI_S32 (*)(char *, MI_U64, size_t))MI_SYSCFG_ShowMmap);
    MI_COMMON_SetupDebugFile("memory_info", MI_SYSCFG_SetMemory, MI_SYSCFG_ShowMemory);

    if (strcmp(default_config_path, "ABABABABABABABABABAB"))
        memcpy(strPath, default_config_path, strlen(default_config_path) + 1);
    else
        memcpy(strPath, "/config", strlen("/config") + 1);
    memcpy(argv1, strPath, strlen(strPath) + 1);
    memcpy(argv2, strPath, strlen(strPath) + 1);
    strcat(strPath, "/config_tool");
    strcat(argv1, "/load_mmap");
    strcat(argv2, "/mmap.ini");

    printk(KERN_NOTICE "MI_SYSCFG_SetupMmapLoader default_config_path:%s, argv1:%s,argv2:%s\n", strPath, argv1, argv2);
    call_usermodehelper(strPath, argv, envp, UMH_WAIT_PROC);
}

void MI_SYSCFG_MmapLoaderExit(void)
{
    MI_COMMON_UnloadDebugRawFile("mmap_info");
    MI_COMMON_UnloadDebugFile("memory_info");
    MI_SYSCFG_ReleaseMmap();
}
