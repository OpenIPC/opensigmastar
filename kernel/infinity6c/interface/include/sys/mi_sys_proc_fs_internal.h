#ifndef _INTERFACE_INCLUDE_SYS_MI_SYS_PROC_FS_INTERNAL_H_
#define _INTERFACE_INCLUDE_SYS_MI_SYS_PROC_FS_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/wait.h>

typedef enum
{
    E_MI_COMMON_POLL_NOT_READY = 0,
    E_MI_COMMON_FRAME_READY_FOR_READ = 1,
    E_MI_COMMON_BUFFER_READY_FOR_WRITE = 2,
} MI_COMMON_PollFlag_e;

struct MI_COMMON_PollFile_s
{
    MI_COMMON_PollFlag_e (*fState)(struct MI_COMMON_PollFile_s *);
    void (*fRelease)(struct MI_COMMON_PollFile_s *);
    void *private;
    void *private1;
    struct list_head list;
};

typedef struct MI_COMMON_PollFile_s MI_COMMON_PollFile_t;

typedef struct
{
    MI_COMMON_PollFile_t *pstPollFile;
    wait_queue_head_t stPollHead;
    struct file *filp;
    CamOsMutex_t stPollMutex;
} MI_COMMON_PollFileWrapper_t;

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t *pstPollFile);

#endif
