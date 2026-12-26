#ifndef _IMPL_DEBUG_MI_DEBUG_UTIL_H_
#define _IMPL_DEBUG_MI_DEBUG_UTIL_H_

#include <linux/bug.h>
#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_debug.h"
#include "mi_module_define.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"

typedef struct
{
    const char *szName;
    CamProcReadCb pfnShow;
    CamProcWriteCb pfnWrite;
} MI_DEBUG_ProcFile_t;

typedef struct
{
    const MI_DEBUG_ProcFile_t *pstFiles;
    MI_U32 u32FileNum;
    CamProcEntry_t *pstDir;
} MI_DEBUG_ProcDir_t;

typedef struct
{
    const char *szName;
    const char *szUsage;
    MI_U32 u32MinArgs;
    MI_S32 (*pfnRun)(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
} MI_DEBUG_Cmd_t;

#define DBG_BANNER_WIDTH(handle, width, fill, fmt, ...)                                          \
    do                                                                                           \
    {                                                                                            \
        char szBanner_[(width) + 2];                                                             \
        MI_S32 s32Len_;                                                                          \
                                                                                                 \
        CamOsMemset(szBanner_, fill, width);                                                     \
        s32Len_ = CamOsSnprintf(szBanner_, width, fmt, ##__VA_ARGS__);                           \
        if (s32Len_ > 0 && s32Len_ < (width))                                                    \
        {                                                                                        \
            szBanner_[s32Len_] = fill;                                                           \
            szBanner_[s32Len_ + ((width)-s32Len_) / 2] = 0;                                      \
            (handle).OnPrintOut(handle, "\n%s%s\n", &szBanner_[s32Len_], szBanner_);             \
        }                                                                                        \
    } while (0)

#define DBG_CONT(fmt, args...) \
    MI_SYS_PROC_Print(4, 0, KERN_CONT KERN_DEBUG, NULL, fmt, MI_PRINT_MATCH_NAME(EXTRA_MODULE_NAME), "", "", "", ##args)

#define DBG_BANNER(handle, fill, fmt, ...) DBG_BANNER_WIDTH(handle, 98, fill, fmt, ##__VA_ARGS__)

#define MI_DEBUG_PIXEL_NAME_LEN 20

#define MI_DEBUG_MODDEV_MAGIC    0x4d535953
#define MI_DEBUG_DEVCHN_MAGIC    0x4d43484e
#define MI_DEBUG_CHNPASS_MAGIC   0x4d434153
#define MI_DEBUG_INPUTPORT_MAGIC 0x4d5f494e
#define MI_DEBUG_CHUNK_MAGIC     0x48454150
#define MI_DEBUG_BUFINFO_MAGIC   0x4d4e
#define MI_DEBUG_BUFINFO_IS_CHN  0x400000

#define MI_DEBUG_BUFINFO_ID(v2Private)     ((MI_U16)(v2Private))
#define MI_DEBUG_BUFINFO_MODDEV(v2Private) ((MI_SYS_IMPL_ModDev_t *)(MI_VIRT)((v2Private) >> 32))

#define MI_DEBUG_NAME(names, value) MI_DEBUG_GetName(names, ARRAY_SIZE(names), value)

#define MI_DEBUG_PROC_DIR(files)                          \
    {                                                     \
        .pstFiles = files, .u32FileNum = ARRAY_SIZE(files) \
    }

void MI_DEBUG_CreateFiles(MI_DEBUG_ProcDir_t *pstProc, CamProcEntry_t *pstDir);

void MI_DEBUG_RemoveFiles(MI_DEBUG_ProcDir_t *pstProc);

void MI_DEBUG_CopyLine(char *szDst, MI_U32 u32Size, const char *pBuf, MI_S32 s32Len);

MI_U32 MI_DEBUG_SplitLine(char *szLine, char **pszArgs, MI_U32 u32MaxArgs);

MI_BOOL MI_DEBUG_ParseNum(const char *szText, MI_U32 u32Max, MI_U32 *pu32Val);

MI_BOOL MI_DEBUG_ParseHex(const char *szText, MI_U32 u32Max, MI_U32 *pu32Val);

MI_BOOL MI_DEBUG_ParseInt(const char *szText, MI_S32 s32Min, MI_S32 s32Max, MI_S32 *ps32Val);

MI_BOOL MI_DEBUG_ParseOnOff(const char *szText, MI_BOOL *pbOn);

MI_BOOL MI_DEBUG_ReadNum(const char *pBuf, MI_S32 s32Len, MI_U32 u32Max, MI_U32 *pu32Val);

MI_BOOL MI_DEBUG_ParseNums(MI_U8 **argv, MI_U32 u32Num, const MI_U32 *pu32Max, MI_U32 *pu32Val);

const char *MI_DEBUG_GetName(const char *const *apcName, MI_U32 u32Num, MI_U32 u32Val);

void MI_DEBUG_PixelName(MI_SYS_PixelFormat_e ePixel, char *szName);

const char *MI_DEBUG_BindTypeName(MI_SYS_BindType_e eBindType);

MI_BOOL MI_DEBUG_CopyPath(char *szDst, MI_U32 u32Size, const char *szPath);

MI_S32 MI_DEBUG_RunCmd(const MI_DEBUG_Cmd_t *pstCmds, MI_U32 u32Num, mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv,
                       void *pUsrData);

void MI_DEBUG_RegisterModule(MI_ModuleId_e eModuleId, const char *szName, const mi_sys_ModuleDevProcfsOps_t *pstOps, void ***pppParam);

#endif
