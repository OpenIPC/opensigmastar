#ifndef __MI_SYS_H__
#define __MI_SYS_H__

#include "mi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _SysConf_t
{
    U32 alignWidth;
} SysConf_t;

typedef struct _CustomID_t
{
    U8 id[5];
} CustomID_t;

#define VERSION_NAME_MAXLEN 64

typedef struct _SysVersion_t
{
    S8 version[VERSION_NAME_MAXLEN];
} SysVersion_t;

MI_RET MI_SYS_SetConf(const SysConf_t *pstSysConf);

MI_RET MI_SYS_GetConf(SysConf_t *pstSysConf);

MI_RET MI_SYS_Init();

MI_RET MI_SYS_Exit();

MI_RET MI_SYS_GetVersion(SysVersion_t *pstVersion);

void MI_SYS_PrintMeminfo(void);

MI_RET MI_SYS_Bind(Chn_t *pSrcChn, Chn_t *pDestChn);

MI_RET MI_SYS_UnBind(Chn_t *pSrcChn, Chn_t *pDestChn);

MI_RET MI_SYS_ResetToUboot();

MI_RET MI_SYS_SyncAVPts();

void *MI_SYS_MemcpyFast(void *dest, const void *src, size_t n);

MI_RET MI_SYS_SetCustomID(CustomID_t id);

MI_RET MI_SYS_Video_Init();
MI_RET MI_SYS_Video_Exit();

#ifdef __cplusplus
}
#endif

#endif
