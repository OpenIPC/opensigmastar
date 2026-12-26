#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#include "ive_api.h"

#define HW_TIMEOUT_MS  5000
#define DEBUG_RECORDS  8

MI_MODULE_DEFINE()

struct ive_slot
{
    struct mve_handle *     mve;
    MI_IVE_UserDebugInfo_t *debug;
    int                     poll_fd;
    int                     busy;
};

static struct ive_slot slots[IVE_HANDLE_COUNT];
static pthread_mutex_t slots_lock = PTHREAD_MUTEX_INITIALIZER;

static MI_S32 ioctl_result(int ret)
{
    return ret == -1 ? MI_IVE_ERR_FAILED : ret;
}

static MI_S32 open_poll_fd(MI_IVE_HANDLE handle, int *poll_fd)
{
    MI_IVE_GetPollData_t data = {.hHandle = handle};
    MI_S32               ret;
    int                  fd;

    fd = open("/dev/mi_poll", O_RDWR | O_CLOEXEC);
    if (fd < 0)
    {
        DBG_ERR("cannot open /dev/mi_poll: %s\n", strerror(errno));
        return MI_IVE_ERR_FAILED;
    }

    data.s32Fd = fd;
    ret        = ioctl_result(MI_SYSCALL(0, IVE_CMD_GET_POLL_DATA, &data));
    if (!ret && ioctl(fd, 0, data.pPrivateData))
    {
        DBG_ERR("cannot set up the poll device: %s\n", strerror(errno));
        ret = MI_IVE_ERR_FAILED;
    }
    if (ret)
    {
        close(fd);
        return ret;
    }
    *poll_fd = fd;
    return MI_SUCCESS;
}

static MI_S32 create(MI_IVE_HANDLE handle)
{
    MI_IVE_CreateData_t data = {.hHandle = handle};
    struct ive_slot *   slot = &slots[handle];
    MI_S32              ret;

    ret = ioctl_result(MI_SYSCALL(0, IVE_CMD_CREATE, &data));
    if (ret)
    {
        DBG_ERR("cannot create handle %d, ret=%x\n", handle, ret);
        return ret;
    }

    ret = open_poll_fd(handle, &slot->poll_fd);
    if (!ret)
    {
        slot->mve = MI_MVE_Init();
        if (!slot->mve)
        {
            close(slot->poll_fd);
            ret = MI_IVE_ERR_FAILED;
        }
    }
    if (ret)
    {
        MI_SYSCALL(0, IVE_CMD_DESTROY, &handle);
        return ret;
    }

    slot->busy  = 0;
    slot->debug = data.pDebugMemUsrVa;
    if (slot->debug)
    {
        slot->debug->u8NextRecoedIdx = 0;
        memset(slot->debug->u8RecordOpArr, MI_IVE_DEBUG_OP_MAX, sizeof(slot->debug->u8RecordOpArr));
    }
    return MI_SUCCESS;
}

static MI_S32 destroy(MI_IVE_HANDLE handle)
{
    struct ive_slot *slot = &slots[handle];

    MI_MVE_Uninit(slot->mve);
    close(slot->poll_fd);
    slot->mve   = NULL;
    slot->debug = NULL;
    return ioctl_result(MI_SYSCALL(0, IVE_CMD_DESTROY, &handle));
}

static MI_IVE_HANDLE create_free(MI_IVE_HANDLE first, MI_IVE_HANDLE end, MI_S32 *ret)
{
    MI_IVE_HANDLE handle;

    for (handle = first; handle < end; handle++)
    {
        if (!slots[handle].mve)
        {
            *ret = create(handle);
            return handle;
        }
    }
    DBG_ERR("all handles are in use\n");
    *ret = MI_IVE_ERR_NOBUF;
    return end;
}

MI_IVE_HANDLE MI_IVE_Create_Handle(void)
{
    MI_IVE_HANDLE handle;
    MI_S32        ret;

    pthread_mutex_lock(&slots_lock);
    handle = create_free(0, MI_IVE_HANDLE_MAX, &ret);
    pthread_mutex_unlock(&slots_lock);
    return ret ? MI_IVE_HANDLE_MAX : handle;
}

MI_IVE_HANDLE MI_IVE_CreateEx(MI_IVE_PaddingMode_e ePaddingMode)
{
    MI_IVE_HANDLE handle;
    MI_S32        ret;

    if (ePaddingMode < MI_IVE_PADDING_MODE_INPUT_REFLECT || ePaddingMode > MI_IVE_PADDING_MODE_OUTPUT)
    {
        DBG_ERR("err padding mode=%d\n", ePaddingMode);
        return IVE_HANDLE_COUNT;
    }

    pthread_mutex_lock(&slots_lock);
    handle = create_free(MI_IVE_HANDLE_MAX, IVE_HANDLE_COUNT, &ret);
    if (!ret)
        MI_MVE_ConfigPadding(slots[handle].mve, ePaddingMode);
    pthread_mutex_unlock(&slots_lock);
    return ret ? IVE_HANDLE_COUNT : handle;
}

MI_S32 MI_IVE_Create(MI_IVE_HANDLE hHandle)
{
    MI_S32 ret = MI_IVE_ERR_INVALID_CHNID;

    pthread_mutex_lock(&slots_lock);
    if (hHandle < 0 || hHandle >= MI_IVE_HANDLE_MAX)
        DBG_ERR("err handle=%d.\n", hHandle);
    else if (slots[hHandle].mve)
        DBG_ERR("handle(%d) had been created.\n", hHandle);
    else
        ret = create(hHandle);
    pthread_mutex_unlock(&slots_lock);
    return ret;
}

MI_S32 MI_IVE_Destroy(MI_IVE_HANDLE hHandle)
{
    MI_S32 ret = ive_check_handle(hHandle);

    if (ret)
        return ret;

    pthread_mutex_lock(&slots_lock);
    if (!slots[hHandle].mve)
    {
        DBG_ERR("handle(%d) had not been created.\n", hHandle);
        ret = MI_IVE_ERR_INVALID_CHNID;
    }
    else if (slots[hHandle].busy)
    {
        DBG_ERR("handle(%d) is in use.\n", hHandle);
        ret = MI_IVE_ERR_BUSY;
    }
    else
    {
        ret = destroy(hHandle);
    }
    pthread_mutex_unlock(&slots_lock);
    return ret;
}

MI_S32 MI_IVE_DestroyEx(MI_IVE_HANDLE hHandle)
{
    return MI_IVE_Destroy(hHandle);
}

MI_S32 ive_check_handle(MI_IVE_HANDLE handle)
{
    if (handle >= 0 && handle < IVE_HANDLE_COUNT)
        return MI_SUCCESS;
    DBG_ERR("err handle=%d.\n", handle);
    return MI_IVE_ERR_INVALID_CHNID;
}

MI_S32 ive_begin(struct ive_call *call, MI_IVE_HANDLE handle, MI_IVE_DEBUG_Op_e op, const MI_IVE_Image_t *image)
{
    struct ive_slot *slot = &slots[handle];
    MI_S32           ret  = MI_SUCCESS;

    pthread_mutex_lock(&slots_lock);
    if (!slot->mve)
        ret = MI_IVE_ERR_INVALID_CHNID;
    else if (slot->busy)
        ret = MI_IVE_ERR_NOT_PERM;
    else
        slot->busy = 1;
    pthread_mutex_unlock(&slots_lock);
    if (ret)
    {
        DBG_ERR("handle(%d) %s\n", handle, ret == MI_IVE_ERR_NOT_PERM ? "is in use" : "had not been created");
        return ret;
    }

    call->handle = handle;
    call->op     = op;
    call->mve    = slot->mve;
    if (slot->debug)
    {
        CamOsGetMonotonicTime(&slot->debug->stApiStart);
        slot->debug->eCurOp       = op;
        slot->debug->u16CurWidth  = image->u16Width;
        slot->debug->u16CurHeight = image->u16Height;
    }
    return MI_SUCCESS;
}

static int debug_record(MI_IVE_UserDebugInfo_t *debug, MI_IVE_DEBUG_Op_e op)
{
    int i;

    for (i = 0; i < DEBUG_RECORDS; i++)
    {
        if (debug->u8RecordOpArr[i] == op)
            return i;
    }

    i                            = debug->u8NextRecoedIdx++ % DEBUG_RECORDS;
    debug->u8RecordOpArr[i]      = op;
    debug->u32HwCallTimes[i]     = 0;
    debug->u32SwCallTimes[i]     = 0;
    debug->u32HwSwitchSwTimes[i] = 0;
    debug->u32ApiTimeCostNs[i]   = 0;
    return i;
}

MI_S32 ive_end(struct ive_call *call, MI_S32 ret)
{
    struct ive_slot *       slot  = &slots[call->handle];
    MI_IVE_UserDebugInfo_t *debug = slot->debug;

    if (debug)
    {
        CamOsGetMonotonicTime(&debug->stApiEnd);
        debug->u32ApiTimeCostNs[debug_record(debug, call->op)] =
            (MI_U32)(debug->stApiEnd.nSec - debug->stApiStart.nSec) * 1000000000u
            + (MI_U32)(debug->stApiEnd.nNanoSec - debug->stApiStart.nNanoSec);
        debug->eCurOp       = MI_IVE_DEBUG_OP_MAX;
        debug->u16CurWidth  = 0;
        debug->u16CurHeight = 0;
    }

    pthread_mutex_lock(&slots_lock);
    slot->busy = 0;
    pthread_mutex_unlock(&slots_lock);
    return ret;
}

void ive_use_cpu(struct ive_call *call, int instead_of_hw)
{
    MI_IVE_UserDebugInfo_t *debug = slots[call->handle].debug;
    int                     record;

    if (!debug)
        return;
    record = debug_record(debug, call->op);
    if (instead_of_hw)
        debug->u32HwSwitchSwTimes[record]++;
    else
        debug->u32SwCallTimes[record]++;
}

static int elapsed_ms(const struct timespec *start)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (now.tv_sec - start->tv_sec) * 1000 + (now.tv_nsec - start->tv_nsec) / 1000000;
}

static MI_S32 wait_hw(int fd)
{
    struct pollfd   event = {.fd = fd, .events = POLLIN};
    struct timespec start;
    int             left = HW_TIMEOUT_MS;
    int             ret;

    clock_gettime(CLOCK_MONOTONIC, &start);
    while ((ret = poll(&event, 1, left)) == -1 && errno == EINTR)
    {
        left = HW_TIMEOUT_MS - elapsed_ms(&start);
        if (left < 0)
            left = 0;
    }
    if (!ret)
    {
        DBG_ERR("the hardware did not finish\n");
        return MI_IVE_ERR_SYS_TIMEOUT;
    }
    if (ret < 0 || !(event.revents & POLLIN))
    {
        DBG_ERR("poll failed, ret=%d, events=%x\n", ret, event.revents);
        return MI_IVE_ERR_FAILED;
    }
    return MI_SUCCESS;
}

void ive_use_hw(struct ive_call *call)
{
    MI_IVE_UserDebugInfo_t *debug = slots[call->handle].debug;

    if (debug)
        debug->u32HwCallTimes[debug_record(debug, call->op)]++;
}

MI_S32 ive_hw_result(struct ive_call *call, int request_ret)
{
    MI_S32 ret = ioctl_result(request_ret);

    if (ret)
    {
        DBG_ERR("the driver refuses the operation, ret=%x\n", ret);
        return ret;
    }

    ret = wait_hw(slots[call->handle].poll_fd);
    if (ret)
    {
        MI_SYSCALL(0, IVE_CMD_DUMP_REGS, &call->handle);
        MI_SYSCALL(0, IVE_CMD_RESET, &call->handle);
    }
    return ret;
}

MI_S32 ive_cpu_result(MI_S32 mve_ret)
{
    MI_S32 ret;

    switch (mve_ret)
    {
        case MVE_OK:
            return MI_SUCCESS;
        case MVE_ERR_NULL_HANDLE:
            ret = MI_IVE_ERR_INVALID_CHNID;
            break;
        case MVE_ERR_ILLEGAL_PARAM:
        case MVE_ERR_NULL_PTR:
            ret = MI_IVE_ERR_ILLEGAL_PARAM;
            break;
        case MVE_ERR_NOT_ALLOCATED:
            ret = MI_IVE_ERR_NULL_PTR;
            break;
        case MVE_ERR_NOT_SUPPORTED:
            ret = MI_IVE_ERR_NOT_SUPPORT;
            break;
        case MVE_ERR_TIMEOUT:
            ret = MI_IVE_ERR_SYS_TIMEOUT;
            break;
        case MVE_ERR_BUSY:
            ret = MI_IVE_ERR_BUSY;
            break;
        case MVE_ERR_NO_MEMORY:
            ret = MI_IVE_ERR_BUF_EMPTY;
            break;
        default:
            ret = MI_IVE_ERR_FAILED;
            break;
    }
    DBG_ERR("mve return=%x\n", mve_ret);
    return ret;
}
