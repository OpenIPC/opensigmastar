#ifndef _IMPL_SYS_MI_SYS_LOCAL_H_
#define _IMPL_SYS_MI_SYS_LOCAL_H_

#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_sys

#define __MI_SYS_MAGIC_NUM__           0x4d535953
#define __MI_SYS_DEVCHN_MAGIC_NUM__    0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__   0x4d434153
#define __MI_SYS_DEVPASS_MAGIC_NUM__   0x4d504153
#define __MI_SYS_OUTPORT_MAGIC_NUM__   0x4d4f5554
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e
#define __MI_SYS_BUF_REF_MAGIC_NUM__   0x42554652
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_CMDQ_MAGIC_NUM__      0x434d4451
#define __MI_SYS_CHUNK_MAGIC_NUM__     0x48454150

#define MI_SYS_BUG_ON(line, exp) MI_BUG_ON(line, exp)
#define MI_SYS_BUG(line)         MI_SYS_Proc_BugOn(line)
#define MI_SYS_ASSERT(line, exp) MI_BUG_ON(line, !(exp))

#define MI_SYS_CHUNK_ASSERT_MAGIC(line, ptr, type)                                                  \
    do                                                                                              \
    {                                                                                               \
        if (!(ptr))                                                                                 \
        {                                                                                           \
            CamOsPrintf("%s %d \n", __FUNCTION__, line);                                            \
            MI_SYS_BUG(line);                                                                       \
        }                                                                                           \
        if ((ptr)->magic != __MI_SYS_CHUNK_MAGIC_NUM__)                                             \
        {                                                                                           \
            CamOsPrintf("Magic '%s' = '0x%08x'\n", #type, __MI_SYS_CHUNK_MAGIC_NUM__);              \
            CamOsPrintf("     current magic is '0x%08x\n", (ptr)->magic);                           \
            MI_SYS_BUG(line);                                                                       \
        }                                                                                           \
    } while (0)

#define MI_SYS_CHECK_MAGIC(line, ptr, num) MI_BUG_ON(line, (ptr)->magic != (num))

#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e
#define MI_SYS_BUFINFO_MAGIC(x)      ((MI_U16)(x))
#define MI_SYS_BUFINFO_MODDEV(x)     ((MI_SYS_ModDev_t *)(MI_U32)((x) >> 32))

#define MI_SYS_FILL_LINE_NUM(line, ptr, size)                      \
    do                                                             \
    {                                                              \
        int cur_size = size;                                       \
        long unsigned int *local_ptr = (long unsigned int *)(ptr); \
        while (cur_size > 0)                                       \
        {                                                          \
            *local_ptr++ = line;                                   \
            cur_size -= sizeof(*local_ptr);                        \
        }                                                          \
    } while (0)

extern MI_SYS_DRV_HANDLE gp_hSysDrv;

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);

MI_S32 MI_SYS_GetPid(void);

#endif
