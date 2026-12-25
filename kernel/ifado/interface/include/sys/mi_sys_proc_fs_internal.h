#ifndef _INTERFACE_INCLUDE_SYS_MI_SYS_PROC_FS_INTERNAL_H_
#define _INTERFACE_INCLUDE_SYS_MI_SYS_PROC_FS_INTERNAL_H_

#include "cam_device_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct CamOsListHead_t;

typedef enum
{
    E_MI_COMMON_POLL_NOT_READY = 0,
    E_MI_COMMON_FRAME_READY_FOR_READ = 1,
    E_MI_COMMON_BUFFER_READY_FOR_WRITE = 2,
} MI_COMMON_PollFlag_e;

struct MI_COMMON_PollFile_s
{
    struct CamOsListHead_t list_in_global;
    MI_COMMON_PollFlag_e (*fState)(struct MI_COMMON_PollFile_s *);
    void (*fRelease)(struct MI_COMMON_PollFile_s *);
    void *private;
    struct CamOsListHead_t list_of_filewrapper;
};

typedef struct MI_COMMON_PollFile_s MI_COMMON_PollFile_t;

typedef struct
{
    MI_COMMON_PollFile_t *pstPollFile;
    struct CamOsListHead_t list_in_pollfile;
    CamOsWait_t stPollWaitQueue;
    void *handle;
    struct CamOsListHead_t list_in_open;
} MI_COMMON_PollFileWrapper_t;

MI_S32 MI_COMMON_GetPoll(MI_COMMON_PollFile_t **ppstPollFile, MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *), void (*fRelease)(MI_COMMON_PollFile_t *), void *private, MI_S32 s32Fd);

MI_S32 MI_COMMON_ReleasePollFd(MI_COMMON_PollFile_t **ppstPollFile);

void *MI_SYS_FileGet(MI_S32 s32Fd);

void *MI_SYS_FilePrivGet(void *filp);

void MI_SYS_FilePut(void *filp);

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t **ppstPollFile);

#endif
