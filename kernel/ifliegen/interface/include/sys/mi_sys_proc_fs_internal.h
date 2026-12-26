#ifndef _MI_SYS_PROC_FS_INTERNAL_H_
#define _MI_SYS_PROC_FS_INTERNAL_H_

typedef struct mi_sys_PollFile_s mi_sys_PollFile_t;
struct CamOsListHead_t;

#include "cam_device_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MI_COMMON_POLL_NOT_READY = 0,
    E_MI_COMMON_FRAME_READY_FOR_READ = 1,
    E_MI_COMMON_BUFFER_READY_FOR_WRITE = 2,
} mi_sys_PollFlag_e;

struct mi_sys_PollFile_s
{
    struct CamOsListHead_t stListInGlobal;
    mi_sys_PollFlag_e (*fState)(struct mi_sys_PollFile_s *);
    void (*fRelease)(struct mi_sys_PollFile_s *);
    void *private;
    struct CamOsListHead_t stListOfFileWrapper;
};

typedef struct mi_sys_PollFile_s mi_sys_PollFile_t;

typedef struct
{
    mi_sys_PollFile_t *pstPollFile;
    struct CamOsListHead_t stListInPollfile;
    CamOsWait_t stPollWaitQueue;
} mi_sys_PollFileWrapper_t;

MI_S32 MI_SYS_POLL_GetPoll(mi_sys_PollFile_t **ppstPollFile, mi_sys_PollFlag_e (*fState)(mi_sys_PollFile_t *), void (*fRelease)(mi_sys_PollFile_t *), void *private, MI_S32 s32Fd);

MI_S32 MI_SYS_POLL_ReleasePollFd(mi_sys_PollFile_t **ppstPollFile);

MI_S32 MI_COMMON_WakeUpClient(mi_sys_PollFile_t **ppstPollFile);

#endif
