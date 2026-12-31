#ifndef _ISP_CMD_LIST_H_
#define _ISP_CMD_LIST_H_

#include <pthread.h>
#include "MsTypes.h"
#include "List.h"

struct list_head;

typedef enum
{
    CMD_REQ_DONE = 0,
    CMD_REQ_WAIT = 1,
    CMD_REQ_TRIGGER = 2,
    CMD_REQ_EXPIRED = 3,
    CMD_REQ_TOO_MANY = 4,
    CMD_REQ_RETRY = 5,
    CMD_REQ_DATAERR = 6,
    CMD_OUT_OF_MEM = 7,
} CmdReqStatus;

typedef int (*CmdReqCB)(CmdReqStatus, void *);
typedef struct
{
    struct list_head entry;
    char *txt_msg;
    u64 FrameID;
    void *data;
    CmdReqCB cb;
} CmdReq;

CmdReqStatus cmd_list_put(struct list_head *, u64, CmdReqCB, void *);
void cmd_list_proc(struct list_head *);
void cmd_list_free(struct list_head *);
typedef struct
{
    struct list_head cmd_list;
    pthread_mutex_t lock;
    int n_elm;
} cmd_list_handle;

cmd_list_handle *GET_SCL_VE_CMD_LIST(void);
CmdReqStatus cmd_list_put_safe(cmd_list_handle *, u64, CmdReqCB, void *);
void cmd_list_proc_safe(cmd_list_handle *);
unsigned int cmd_list_size_safe(cmd_list_handle *);
void cmd_list_free_safe(cmd_list_handle *);
void cmd_list_free_all(void);

#endif
