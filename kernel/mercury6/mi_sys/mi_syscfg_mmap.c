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

static inline MI_S32 MI_SYSCFG_SetMmap(const char *buf, MI_U64 off, MI_S32 v);
static inline MI_S32 MI_SYSCFG_ShowMmap(char *buf, MI_U64 off, MI_S32 v);
static inline void MI_SYSCFG_ReleaseMmap(void);
static MI_S32 MI_SYSCFG_SetMemory(MI_SYS_DEBUG_HANDLE_t handle, const char **args, MI_S32 count);
static MI_S32 MI_SYSCFG_ShowMemory(MI_SYS_DEBUG_HANDLE_t handle);
void MI_SYSCFG_SetupMmapLoader(void);
void MI_SYSCFG_MmapLoaderExit(void);
void MI_SYSCFG_CmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline void MI_SYSCFG_CmdqFreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
void MI_SYSCFG_InitCmdqMmapInfo(void);
void MI_SYSCFG_ExitCmdqMmapInfo(void);
inline MI_BOOL MI_SYSCFG_GetMmapInfo(const char *name, const MI_SYSCFG_MmapInfo_t **ppstMmap);
MI_BOOL MI_SYSCFG_GetMemoryInfo(const MI_SYSCFG_MemoryInfo_t **ppstMem);

#define MI_SYSCFG_MMAP_ITEM_MAX 24

static MI_SYSCFG_MemoryInfo_t g_stMemoryInfo;

static struct
{
    const char *name;
    MI_SYSCFG_MmapInfo_t mmapInfo;
} g_stMmapInfo[MI_SYSCFG_MMAP_ITEM_MAX];

int cmdQBufSize = 1024;
static MHAL_CMDQ_Mmap_Info_t g_stCmdqMmap;

module_param(cmdQBufSize, int, 0644);
MODULE_PARM_DESC(cmdQBufSize, "set KBytes size of mma buf:\"CmdQ-Buffer\"");

static inline MI_S32 MI_SYSCFG_SetMmap(const char *buf, MI_U64 off, MI_S32 v)
{
    char name[32];
    MI_U32 u32[8];

    if (off >= g_stMemoryInfo.u32MmapItemsNum)
    {
        printk("in %s:%d  \n", __FUNCTION__, 52);
        return -ENOKEY;
    }
    sscanf(buf, "%31s%u%u%u%u%u%u%u%u", name, &u32[0], &u32[1], &u32[2], &u32[3], &u32[4], &u32[5], &u32[6], &u32[7]);
    g_stMmapInfo[off].name = kstrdup(name, GFP_KERNEL);
    g_stMmapInfo[off].mmapInfo.u8Gid = u32[0];
    g_stMmapInfo[off].mmapInfo.u32Addr = u32[1];
    g_stMmapInfo[off].mmapInfo.u32Size = u32[2];
    g_stMmapInfo[off].mmapInfo.u8Layer = u32[3];
    g_stMmapInfo[off].mmapInfo.u32Align = u32[4];
    g_stMmapInfo[off].mmapInfo.u32MemoryType = u32[5];
    g_stMmapInfo[off].mmapInfo.u8MiuNo = u32[6];
    g_stMmapInfo[off].mmapInfo.u8CMAHid = u32[7];
    return v;
}

static inline MI_S32 MI_SYSCFG_ShowMmap(char *buf, MI_U64 off, MI_S32 v)
{
    if (off >= g_stMemoryInfo.u32MmapItemsNum)
    {
        printk("in %s:%d\n", __FUNCTION__, 74);
        return -ENOKEY;
    }
    if (v <= 0)
        return 0;
    snprintf(buf, v, "%s:GID=%d,Addr=0x%x,Size=0x%x,Layer=%d,Align=0x%x,MemoryType=0x%x,MiuNo=%d,CMAID=%d\n",
            g_stMmapInfo[off].name, g_stMmapInfo[off].mmapInfo.u8Gid, g_stMmapInfo[off].mmapInfo.u32Addr,
            g_stMmapInfo[off].mmapInfo.u32Size, g_stMmapInfo[off].mmapInfo.u8Layer, g_stMmapInfo[off].mmapInfo.u32Align,
            g_stMmapInfo[off].mmapInfo.u32MemoryType, g_stMmapInfo[off].mmapInfo.u8MiuNo, g_stMmapInfo[off].mmapInfo.u8CMAHid);
    return v;
}

static inline void MI_SYSCFG_ReleaseMmap(void)
{
    MI_U64 off;

    for (off = 0; off < g_stMemoryInfo.u32MmapItemsNum; off++)
    {
        if (g_stMmapInfo[off].name)
        {
            kfree(g_stMmapInfo[off].name);
            memset(&g_stMmapInfo[off], 0, sizeof(g_stMmapInfo[off]));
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
        g_stMemoryInfo.u32TotalSize = u32;
        kstrtou32(args[1], 0, &u32);
        g_stMemoryInfo.u32Miu0Size = u32;
        kstrtou32(args[2], 0, &u32);
        g_stMemoryInfo.u32Miu1Size = u32;
        kstrtou32(args[3], 0, &u32);
        g_stMemoryInfo.u32MiuBoundary = u32;
        kstrtou32(args[4], 0, &u32);
        g_stMemoryInfo.u32MmapItemsNum = min_t(MI_U32, u32, MI_SYSCFG_MMAP_ITEM_MAX);
        kstrtou32(args[5], 0, &u32);
        g_stMemoryInfo.bIs4kAlign = u32;
        kstrtou32(args[6], 0, &u32);
        g_stMemoryInfo.bMiu1Enable = u32;
    }
    return count;
}

static MI_S32 MI_SYSCFG_ShowMemory(MI_SYS_DEBUG_HANDLE_t handle)
{
    if (!g_stMemoryInfo.u32MmapItemsNum)
        return -ENOKEY;
    return handle.OnPrintOut(handle, "u32TotalSize:0x%x\nu32Miu0Size:0x%x\nu32Miu1Size:0x%x\nu32MiuBoundary:0x%x\nu32MmapItemsNum:%u\nbIs4kAlign:%d\nbMiu1Enable:%d\n",
                             g_stMemoryInfo.u32TotalSize, g_stMemoryInfo.u32Miu0Size, g_stMemoryInfo.u32Miu1Size,
                             g_stMemoryInfo.u32MiuBoundary, g_stMemoryInfo.u32MmapItemsNum, g_stMemoryInfo.bIs4kAlign,
                             g_stMemoryInfo.bMiu1Enable);
}

void MI_SYSCFG_SetupMmapLoader(void)
{
    char strPath[50] = "";
    char argv1[50] = {0};
    char argv2[50] = "";
    char *argv[] = {argv1, argv2, NULL};
    const char *pszPath;
    static char *envp[] = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib:/config/lib", NULL};

    MI_COMMON_SetupDebugRawFile("mmap_info", (MI_S32 (*)(const char *, MI_U64, size_t))MI_SYSCFG_SetMmap,
                                (MI_S32 (*)(char *, MI_U64, size_t))MI_SYSCFG_ShowMmap);
    MI_COMMON_SetupDebugFile("memory_info", MI_SYSCFG_SetMemory, MI_SYSCFG_ShowMemory);

    if (!strcmp(default_config_path, "ABABABABABABABABABAB"))
        pszPath = "/config";
    else
        pszPath = default_config_path;
    snprintf(strPath, sizeof(strPath), "%s/config_tool", pszPath);
    snprintf(argv1, sizeof(argv1), "%s/load_mmap", pszPath);
    snprintf(argv2, sizeof(argv2), "%s/mmap.ini", pszPath);

    memset(g_stMmapInfo, 0, sizeof(g_stMmapInfo));
    memset(&g_stMemoryInfo, 0, sizeof(g_stMemoryInfo));
    printk("MI_SYSCFG_SetupMmapLoader default_config_path:%s, argv1:%s,argv2:%s\n", strPath, argv1, argv2);
    call_usermodehelper(strPath, argv, envp, UMH_WAIT_PROC);
}

void MI_SYSCFG_MmapLoaderExit(void)
{
    MI_COMMON_UnloadDebugRawFile("mmap_info");
    MI_COMMON_UnloadDebugFile("memory_info");
    MI_SYSCFG_ReleaseMmap();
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
        MI_SYS_BUG_ON(202, eRet != MI_SUCCESS);
        pVirtPtr = mi_sys_Vmap(u64PhysAddr, cmdQBufSizeTmp, FALSE);
        MI_SYS_BUG_ON(205, !pVirtPtr);
        pCmdqMmapInfo->u32CmdqMmapPhyAddr = u64PhysAddr;
        pCmdqMmapInfo->u32CmdqMmapVirAddr = (MS_U32)pVirtPtr;
        pCmdqMmapInfo->u32CmdqMmapSize = cmdQBufSizeTmp;
        memset(pVirtPtr, 0, cmdQBufSizeTmp);
    }
}

inline void MI_SYSCFG_CmdqFreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MI_S32 eRet;

    MI_SYS_BUG_ON(229, pCmdqMmapInfo->u32CmdqMmapVirAddr == 0);
    mi_sys_UnVmap((void *)pCmdqMmapInfo->u32CmdqMmapVirAddr);
    MI_SYS_BUG_ON(232, pCmdqMmapInfo->u32CmdqMmapPhyAddr == 0);
    eRet = mi_sys_MMA_Free(pCmdqMmapInfo->u32CmdqMmapPhyAddr);
    MI_SYS_BUG_ON(234, eRet != MI_SUCCESS);
}

void MI_SYSCFG_InitCmdqMmapInfo(void)
{
    memset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
    MI_SYSCFG_CmdqAllocateBuffer(&g_stCmdqMmap);
    MHAL_CMDQ_InitCmdqMmapInfo(&g_stCmdqMmap);
}

void MI_SYSCFG_ExitCmdqMmapInfo(void)
{
    MI_S32 ret;

    ret = MHAL_CMDQ_DeinitCmdqMmapInfo();
    MI_SYS_BUG_ON(249, ret != MI_SUCCESS);
    if (g_stCmdqMmap.u32CmdqMmapVirAddr)
        MI_SYSCFG_CmdqFreeBuffer(&g_stCmdqMmap);
    memset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
}

inline MI_BOOL MI_SYSCFG_GetMmapInfo(const char *name, const MI_SYSCFG_MmapInfo_t **ppstMmap)
{
    int i;

    if (!name)
        return FALSE;
    for (i = 0; i < g_stMemoryInfo.u32MmapItemsNum; i++)
    {
        if (g_stMmapInfo[i].name && !strcmp(name, g_stMmapInfo[i].name))
        {
            *ppstMmap = &g_stMmapInfo[i].mmapInfo;
            return TRUE;
        }
    }
    return FALSE;
}
EXPORT_SYMBOL(MI_SYSCFG_GetMmapInfo);

MI_BOOL MI_SYSCFG_GetMemoryInfo(const MI_SYSCFG_MemoryInfo_t **ppstMem)
{
    if (g_stMemoryInfo.u32MmapItemsNum)
    {
        *ppstMem = &g_stMemoryInfo;
        return TRUE;
    }
    return FALSE;
}
EXPORT_SYMBOL(MI_SYSCFG_GetMemoryInfo);
