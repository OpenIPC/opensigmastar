#ifndef _MI_SYS_PROC_FS_INTERNAL_H_
#define _MI_SYS_PROC_FS_INTERNAL_H_

#include <linux/wait.h>
#include <linux/fs.h>
#include "mi_common_datatype.h"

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
};

typedef struct MI_COMMON_PollFile_s MI_COMMON_PollFile_t;

typedef struct
{
    MI_COMMON_PollFile_t *pstPollFile;
    wait_queue_head_t stPollHead;
    struct file *filp;
} MI_COMMON_PollFileWrapper_t;

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t *pstPollFile);
MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile,
                            MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                            void (*fRelease)(MI_COMMON_PollFile_t *));
int MI_COMMON_PollRelease(MI_COMMON_PollFile_t **ppstPollFile);
int MI_COMMON_Release(struct inode *inode, struct file *filp);
int MI_COMMON_CreatePollDev(void);
void MI_COMMON_DestoryPollDev(void);

#endif
