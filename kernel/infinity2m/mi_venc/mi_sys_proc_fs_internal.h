#ifndef _MI_SYS_PROC_FS_INTERNAL_H_
#define _MI_SYS_PROC_FS_INTERNAL_H_


typedef enum
{
    E_MI_COMMON_POLL_NOT_READY = 0,
    E_MI_COMMON_FRAME_READY_FOR_READ = 1,
    E_MI_COMMON_BUFFER_READY_FOR_WRITE = 2,
} MI_COMMON_PollFlag_e;

struct MI_COMMON_PollFile_s
{
    void *private;
};

typedef struct MI_COMMON_PollFile_s MI_COMMON_PollFile_t;

struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

int MI_COMMON_PollRelease(MI_COMMON_PollFile_t **c);
void MI_COMMON_PollDetach(MI_COMMON_PollFile_t **c);

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t *pstPollFile);

MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **c, MI_COMMON_PollFlag_e (*pfnState)(MI_COMMON_PollFile_t *), void (*pfnRelease)(MI_COMMON_PollFile_t *));

#endif
