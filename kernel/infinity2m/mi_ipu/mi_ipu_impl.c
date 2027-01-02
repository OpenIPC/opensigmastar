#include <linux/mutex.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <asm/div64.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "drv_ccif_client.h"
#include "mi_ipu_impl.h"
#include "rpc_client.h"

#define IPU_RESPONSE_TIMEOUT        0x400
#define IPU_STOP_TIMEOUT            1000
#define MI_IPU_INVOKE_RETRY_TIMES   3

/* 16 bit registers of the chip, one in every 32 bit word */
#define CHIP_REG(bank, reg)         (g_VirtRiuBaseChipTop + (bank) * 0x200 + (reg) * 4)
#define IPU_REG(offset)             (g_VirtRiuBaseIPU + (offset))
#define WRITE_BYTE(reg, val)        (*(volatile u8 *)(reg) = (val))
#define WRITE_WORD(reg, val)        (*(volatile u16 *)(reg) = (val))
#define WRITE_LONG(reg, val)        (*(volatile u32 *)(reg) = (val))
#define READ_LONG(reg)              (*(volatile u32 *)(reg))

u32 g_VirtRiuBaseIPU;
u32 g_VirtRiuBaseChipTop;
/* without it no register of the unit may be touched: its addresses give a bus error */
MI_BOOL g_bUnitFound;

static dev_ccif *p_ccif_client_dev = &ccif_client_dev;

static MI_BOOL chnBeUsed[MI_IPU_CHN_MAX];
static MI_IPU_Channel_t *g_channel[MI_IPU_CHN_MAX];

static struct
{
    MI_BOOL bReady;
    MI_U32 u32Calls;
} channel_use[MI_IPU_CHN_MAX];
static DEFINE_MUTEX(channel_use_mutex);
static DECLARE_WAIT_QUEUE_HEAD(channel_use_wait);
static CamOsMutex_t chnId_mutex;
static CamOsMutex_t chn_mutex;
CamOsMutex_t ccif_send_mutex;
static unsigned int mapping_offset;
static MI_BOOL bForceOnlineMode;

static CamOsMutex_t device_mutex;
static void *device_owner;
static MI_BOOL deviceIsAlive;
static MI_BOOL firmwareStarted;
static MI_S32 device_cnt;
static MI_IPU_FirmwareAttr_t firmwareMem;

MI_S32 _Init_RISCV_IPU(MI_IPU_InitFirmware_t *pstFirmwareAttr)
{
    MI_PHY phyAddr = pstFirmwareAttr->phyFirmware;
    MI_PHY code_addr = pstFirmwareAttr->firmware_code_addr;
    MI_PHY code_end = code_addr + pstFirmwareAttr->firmware_code_size;
    MI_PHY data_addr = pstFirmwareAttr->firmware_data_addr + pstFirmwareAttr->firmware_code_size;
    MI_PHY data_end = data_addr + pstFirmwareAttr->firmware_data_size;
    MI_PHY code_load_addr = phyAddr + code_addr;
    MI_PHY data_load_addr = phyAddr + data_addr;
    MI_PHY code_offset = code_load_addr - code_addr;
    MI_PHY data_offset = data_load_addr - data_addr;

    mapping_offset = code_offset;

    WRITE_LONG(CHIP_REG(0x1531, 0x33), 0x1000);
    WRITE_WORD(CHIP_REG(0x103c, 0x6d), 0x10);
    WRITE_WORD(CHIP_REG(0x1035, 0x62), 1);
    WRITE_WORD(CHIP_REG(0x1035, 0x11), 0x80);
    CamOsMsSleep(1);
    WRITE_WORD(CHIP_REG(0x1038, 0x31), 0x800);
    WRITE_WORD(CHIP_REG(0x1038, 0x50), 0);

    WRITE_LONG(CHIP_REG(0x1531, 0x20), 0x80);
    WRITE_LONG(CHIP_REG(0x1531, 0x20), 0);
    WRITE_LONG(CHIP_REG(0x1531, 0x37), 0x8004);
    WRITE_LONG(CHIP_REG(0x1531, 0x38), 1);

    WRITE_LONG(IPU_REG(0x420008), 0xff);

    WRITE_LONG(IPU_REG(0x624104), code_addr);
    WRITE_LONG(IPU_REG(0x624108), code_end);
    WRITE_LONG(IPU_REG(0x62410c), code_offset);
    WRITE_LONG(IPU_REG(0x624100), 1);

    WRITE_LONG(IPU_REG(0x624114), data_addr);
    WRITE_LONG(IPU_REG(0x624118), data_end);
    WRITE_LONG(IPU_REG(0x62411c), data_offset);
    WRITE_LONG(IPU_REG(0x624110), 1);

    WRITE_LONG(IPU_REG(0x420044), code_addr);
    WRITE_LONG(IPU_REG(0x4200c4), pstFirmwareAttr->firmware_heap_start + pstFirmwareAttr->firmware_data_addr);
    WRITE_LONG(IPU_REG(0x4200c8), pstFirmwareAttr->firmware_heap_end + pstFirmwareAttr->firmware_data_addr);
    WRITE_LONG(IPU_REG(0x42004c), 1);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_IPU_IMPL_HandShake(void)
{
    return drv_ccif_handshake();
}

MI_S32 MI_IPU_IMPL_DeviceLock(void *owner)
{
    CamOsMutexLock(&device_mutex);
    device_owner = owner;

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_DeviceUnlock(void *owner)
{
    if (device_owner == owner)
    {
        device_owner = NULL;
        CamOsMutexUnlock(&device_mutex);
    }

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_DeviceIsAlive(void)
{
    return deviceIsAlive;
}

MI_S32 MI_IPU_IMPL_CreateDeviceRecord(void)
{
    return ++device_cnt;
}

MI_S32 MI_IPU_IMPL_DestroyDeviceRecord(void)
{
    return --device_cnt;
}

MI_S32 MI_IPU_IMPL_SetFirmwareMem(MI_IPU_FirmwareAttr_t *firmMem)
{
    memcpy(&firmwareMem, firmMem, sizeof(MI_IPU_FirmwareAttr_t));

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_GetFirmwareMem(MI_IPU_FirmwareAttr_t *firmMem)
{
    memcpy(firmMem, &firmwareMem, sizeof(MI_IPU_FirmwareAttr_t));

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_InitFirmware(MI_IPU_InitFirmware_t *stInitFirmwareAttr)
{
    if (!g_bUnitFound)
        return E_IPU_ERR_INIT_FIRMWARE;

    firmwareStarted = TRUE;
    _Init_RISCV_IPU(stInitFirmwareAttr);

    if (_MI_IPU_IMPL_HandShake())
        return E_IPU_ERR_INIT_FIRMWARE;

    deviceIsAlive = TRUE;

    return MI_SUCCESS;
}

static void _MI_IPU_WaitStopped(u32 reg)
{
    int i;

    for (i = 0; i < IPU_STOP_TIMEOUT; i++)
    {
        if (READ_LONG(IPU_REG(reg)) & 1)
            return;
        CamOsMsSleep(1);
    }
    CamOsPrintf("ipu does not stop, reset it\n");
}

static MI_S32 _MI_IPU_Shutdown_RISCV_IPU(void)
{
    WRITE_LONG(IPU_REG(0x621020), 2);
    _MI_IPU_WaitStopped(0x621020);
    WRITE_LONG(IPU_REG(0x621120), 2);
    _MI_IPU_WaitStopped(0x621120);
    WRITE_LONG(IPU_REG(0x420008), 0);
    WRITE_BYTE(CHIP_REG(0x1531, 0x20), 0xff);
    WRITE_BYTE(CHIP_REG(0x1038, 0x50), 1);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_DestroyFirmware(void)
{
    MI_S32 s32Ret;

    if (!firmwareStarted)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    s32Ret = _MI_IPU_Shutdown_RISCV_IPU();
    firmwareStarted = FALSE;
    deviceIsAlive = FALSE;

    return s32Ret;
}

static void pack_rpc_msg(IPU_info_t *info, ccif_message *msg, ccif_context *ctx, ccif_procedure *pcd, IPU_Operation op, MI_U32 channel)
{
    int i;

    for (i = 0; i < info->count; i++)
        msg->pkg.package_buffer[i] = info->info[i];
    ctx->channel_id = channel;
    pcd->pid = op;
    pcd->token = 1;
}

static int exec_rpc(ccif_context *ctx, ccif_procedure *pcd, int msg_size, void *msg_content, unsigned int *msg_num, ccif_message *msg,
                    unsigned int *rds, int *rd, message_data_type_t type)
{
    int ret;

    ret = rpc_client_invoke(ctx, pcd, msg_size, msg_content, type);
    if (ret)
        return ret;

    return rpc_client_get_response(ctx, pcd, rds, rd);
}

static MI_S32 _MI_IPU_IMPL_OPS(IPU_info_t *info, IPU_Operation op, message_data_type_t type, MI_U32 channel)
{
    ccif_context ctx;
    ccif_procedure procedure;
    ccif_message msg;
    unsigned int msg_num;
    unsigned int return_data_size;
    int ret, package_buffer[CCIF_PACKAGE_BUFFER_LEN];

    if (info->count < 0 || info->count > ARRAY_SIZE(info->info))
        return E_IPU_ERR_FAILED;

    pack_rpc_msg(info, &msg, &ctx, &procedure, op, channel);
    ret = exec_rpc(&ctx, &procedure, info->count * sizeof(unsigned int), msg.invkmsg.package_buffer, &msg_num, &msg, &return_data_size,
                   package_buffer, type);
    if (ret)
        return IPU_RESPONSE_TIMEOUT;

    return package_buffer[0];
}

static MI_S32 _MI_IPU_CreateChannelCheck(MI_U32 channel)
{
    if (channel >= MI_IPU_CHN_MAX)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", channel, MI_IPU_CHN_MAX);
        return E_IPU_ERR_INVALID_CHNID;
    }

    if (g_channel[channel])
    {
        CamOsPrintf("error: channel%u exists\n", channel);
        return E_IPU_ERR_CHNID_EXIST;
    }

    return MI_SUCCESS;
}

/*
 * A channel takes calls from the end of its creation to the start of its
 * destruction, and is freed only when the calls that use it have ended.
 */
static MI_S32 _MI_IPU_GetChannel(MI_U32 channel, MI_IPU_Channel_t **ppstCHN, MI_BOOL bStop)
{
    MI_BOOL bReady;

    if (channel >= MI_IPU_CHN_MAX)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", channel, MI_IPU_CHN_MAX);
        return E_IPU_ERR_INVALID_CHNID;
    }

    mutex_lock(&channel_use_mutex);
    bReady = channel_use[channel].bReady;
    if (bReady)
    {
        *ppstCHN = g_channel[channel];
        if (bStop)
            channel_use[channel].bReady = FALSE;
        else
            channel_use[channel].u32Calls++;
    }
    mutex_unlock(&channel_use_mutex);
    if (!bReady)
    {
        CamOsPrintf("error: channel%u is not exist\n", channel);
        return E_IPU_ERR_CHNID_UNEXIST;
    }
    if (bStop)
        wait_event(channel_use_wait, READ_ONCE(channel_use[channel].u32Calls) == 0);

    return MI_SUCCESS;
}

static void _MI_IPU_PutChannel(MI_U32 channel)
{
    mutex_lock(&channel_use_mutex);
    channel_use[channel].u32Calls--;
    mutex_unlock(&channel_use_mutex);
    wake_up_all(&channel_use_wait);
}

static void _MI_IPU_ChannelReady(MI_U32 channel)
{
    mutex_lock(&channel_use_mutex);
    channel_use[channel].bReady = TRUE;
    mutex_unlock(&channel_use_mutex);
}

static void _MI_IPU_ForgetChannel(MI_U32 channel)
{
    mutex_lock(&channel_use_mutex);
    g_channel[channel] = NULL;
    mutex_unlock(&channel_use_mutex);
}

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId)
{
    MI_U32 id;

    *ptChnId = E_IPU_ERR_NO_AVAILABLE_CHNID;
    CamOsMutexLock(&chnId_mutex);
    for (id = 0; id < MI_IPU_CHN_MAX; id++)
    {
        if (!chnBeUsed[id])
        {
            chnBeUsed[id] = TRUE;
            *ptChnId = id;
            break;
        }
    }
    CamOsMutexUnlock(&chnId_mutex);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId)
{
    if (*ptChnId >= MI_IPU_CHN_MAX)
        return E_IPU_ERR_INVALID_CHNID;

    CamOsMutexLock(&chnId_mutex);
    if (!chnBeUsed[*ptChnId])
    {
        CamOsMutexUnlock(&chnId_mutex);
        CamOsPrintf("channel%u is not exist\n", *ptChnId);
        return E_IPU_ERR_CHNID_UNEXIST;
    }
    chnBeUsed[*ptChnId] = FALSE;
    CamOsMutexUnlock(&chnId_mutex);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_CreateChannel(IPU_info_t *info)
{
    MI_S32 size, ret;
    MI_IPU_Channel_t *pstCHN;
    MI_U32 chn = info->info[0];

    if (!deviceIsAlive)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    CamOsMutexLock(&chn_mutex);
    ret = _MI_IPU_CreateChannelCheck(chn);
    if (ret != MI_SUCCESS)
        goto __end;

    pstCHN = (MI_IPU_Channel_t *)CamOsMemAlloc(sizeof(MI_IPU_Channel_t));
    if (!pstCHN)
    {
        CamOsPrintf("fail to allocate memory for channel%u in kernel\n", chn);
        ret = E_IPU_ERR_NOMEM;
        goto __end;
    }
    g_channel[chn] = pstCHN;
    pstCHN->channel = chn;

    size = sizeof(MI_IPU_InOutTensorVector_t);
    ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"IPU_Buffer", size, &pstCHN->inputOutputVectorPhyAddr);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        CamOsPrintf("fail to allocate memory for inputOutputVectorPhyAddr\n");
        ret = E_IPU_ERR_NOMEM;
        goto __end;
    }

    pstCHN->inputOutputVectorVirAddr = mi_sys_Vmap(pstCHN->inputOutputVectorPhyAddr, size, FALSE);
    if (!pstCHN->inputOutputVectorVirAddr)
    {
        mi_sys_MMA_Free(pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        CamOsPrintf("fail to map inputOutputVectorPhyAddr to kernel space\n");
        ret = E_IPU_ERR_MAP;
        goto __end;
    }

    p_ccif_client_dev->ptTsemComplete[chn] = (CamOsTsem_t *)CamOsMemAlloc(sizeof(CamOsTsem_t));
    if (!p_ccif_client_dev->ptTsemComplete[chn])
    {
        mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
        mi_sys_MMA_Free(pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        ret = E_IPU_ERR_NOMEM;
        goto __end;
    }
    CamOsTsemInit(p_ccif_client_dev->ptTsemComplete[chn], 0);

    pstCHN->package = (ccif_package_t *)CamOsMemAlloc(sizeof(ccif_package_t));
    if (!pstCHN->package)
    {
        CamOsMemRelease(p_ccif_client_dev->ptTsemComplete[chn]);
        p_ccif_client_dev->ptTsemComplete[chn] = NULL;
        mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
        mi_sys_MMA_Free(pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        ret = E_IPU_ERR_NOMEM;
        goto __end;
    }
    p_ccif_client_dev->all_pkg[chn] = pstCHN->package;

    CAM_OS_INIT_LIST_HEAD(&pstCHN->invoke_tsk_list);
    CamOsMutexInit(&pstCHN->invoke_mutex);

    ret = _MI_IPU_IMPL_OPS(info, CREATE_CHANNEL, E_DATA_TYPE_INVOKE, chn);
    if (ret != MI_SUCCESS)
    {
        ret = E_IPU_ERR_CREATE_CHANNEL;
        CamOsMutexDestroy(&pstCHN->invoke_mutex);
        CamOsMemRelease(p_ccif_client_dev->all_pkg[chn]);
        p_ccif_client_dev->all_pkg[chn] = NULL;
        CamOsMemRelease(p_ccif_client_dev->ptTsemComplete[chn]);
        p_ccif_client_dev->ptTsemComplete[chn] = NULL;
        mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
        mi_sys_MMA_Free(pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        goto __end;
    }
    _MI_IPU_ChannelReady(chn);

__end:
    CamOsMutexUnlock(&chn_mutex);

    return ret;
}

MI_S32 MI_IPU_IMPL_DestroyChannel(IPU_info_t *info)
{
    MI_S32 ret;
    MI_U32 chn = info->info[0];
    MI_IPU_Channel_t *pstCHN;

    if (!deviceIsAlive)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    CamOsMutexLock(&chn_mutex);
    ret = _MI_IPU_GetChannel(chn, &pstCHN, TRUE);
    if (ret != MI_SUCCESS)
        goto __end;

    CamOsMutexDestroy(&pstCHN->invoke_mutex);
    mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
    mi_sys_MMA_Free(pstCHN->inputOutputVectorPhyAddr);
    CamOsMemRelease(pstCHN);

    ret = _MI_IPU_IMPL_OPS(info, DESTROY_CHANNEL, E_DATA_TYPE_INVOKE, chn);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_DESTROY_CHANNEL;

    CamOsMemRelease(p_ccif_client_dev->ptTsemComplete[chn]);
    p_ccif_client_dev->ptTsemComplete[chn] = NULL;
    CamOsMemRelease(p_ccif_client_dev->all_pkg[chn]);
    p_ccif_client_dev->all_pkg[chn] = NULL;
    _MI_IPU_ForgetChannel(chn);

__end:
    CamOsMutexUnlock(&chn_mutex);

    return ret;
}

static void MI_IPU_WorkInvoke(MI_IPU_InvokeParam_t *invokeParam)
{
    int count = 0;
    IPU_info_t info;

    info.count = 1;
    info.info[0] = invokeParam->inputOutputvectorPhyAddr;
    do
    {
        invokeParam->invoke_result = _MI_IPU_IMPL_OPS(&info, INVOKE, E_DATA_TYPE_INVOKE, invokeParam->channel);
        if (invokeParam->invoke_result == IPU_RESPONSE_TIMEOUT)
        {
            if (count >= MI_IPU_INVOKE_RETRY_TIMES)
            {
                CamOsPrintf("IPU invoking failure after try %d times\n", count);
                break;
            }
            count++;
            CamOsPrintf("IPU invoke timeout, try again\n");
        }
    } while (invokeParam->invoke_result == IPU_RESPONSE_TIMEOUT);
}

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *vector)
{
    MI_S32 ret;
    MI_U32 chn = vector->u32Chn;
    MI_IPU_InvokeParam_t param;
    MI_IPU_Channel_t *pstCHN;
    MI_IPU_InvokeList_t cur_task, *next_task;

    if (!deviceIsAlive)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    ret = _MI_IPU_GetChannel(chn, &pstCHN, FALSE);
    if (ret != MI_SUCCESS)
        return ret;

    memset(&cur_task, 0, sizeof(cur_task));
    CamOsTsemInit(&cur_task.tTsem, 0);

    CamOsMutexLock(&pstCHN->invoke_mutex);
    CAM_OS_LIST_ADD_TAIL(&cur_task.entry, &pstCHN->invoke_tsk_list);
    if (CAM_OS_LIST_FIRST_ENTRY(&pstCHN->invoke_tsk_list, MI_IPU_InvokeList_t, entry) != &cur_task)
    {
        CamOsMutexUnlock(&pstCHN->invoke_mutex);
        CamOsTsemDown(&cur_task.tTsem);
    }
    else
    {
        CamOsMutexUnlock(&pstCHN->invoke_mutex);
    }

    param.inputOutputvectorPhyAddr = pstCHN->inputOutputVectorPhyAddr;
    vector->bForceOnlineMode = bForceOnlineMode;
    memcpy(pstCHN->inputOutputVectorVirAddr, vector, sizeof(MI_IPU_InOutTensorVector_t));
    param.channel = chn;
    MI_IPU_WorkInvoke(&param);

    CamOsMutexLock(&pstCHN->invoke_mutex);
    CAM_OS_LIST_DEL(&cur_task.entry);
    if (CAM_OS_LIST_EMPTY(&pstCHN->invoke_tsk_list))
        next_task = NULL;
    else
        next_task = CAM_OS_LIST_FIRST_ENTRY(&pstCHN->invoke_tsk_list, MI_IPU_InvokeList_t, entry);
    CamOsMutexUnlock(&pstCHN->invoke_mutex);
    if (next_task)
        CamOsTsemUp(&next_task->tTsem);

    if (param.invoke_result != MI_SUCCESS)
        ret = param.invoke_result == IPU_RESPONSE_TIMEOUT ? E_IPU_ERR_SYS_TIMEOUT : E_IPU_ERR_INVOKE;

    _MI_IPU_PutChannel(chn);

    return ret;
}

MI_S32 MI_IPU_IMPL_SetMallocRegion(IPU_info_t *info)
{
    MI_S32 ret;

    if (!deviceIsAlive)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    if (info->count < 0 || info->count >= ARRAY_SIZE(info->info))
        return E_IPU_ERR_SET_MALLOC_REGION;

    info->info[info->count] = mapping_offset;
    info->count++;
    ret = _MI_IPU_IMPL_OPS(info, SET_MALLOC_REGION, E_DATA_TYPE_INVOKE, 0);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_SET_MALLOC_REGION;

    return ret;
}

MI_S32 MI_IPU_IMPL_SetIpuParameter(IPU_info_t *info)
{
    MI_S32 ret;

    if (!deviceIsAlive)
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;

    if (info->count < 0 || info->count >= ARRAY_SIZE(info->info))
        return E_IPU_ERR_SET_IPU_PARAMETER;

    info->info[info->count] = mapping_offset;
    info->count++;
    ret = _MI_IPU_IMPL_OPS(info, SET_IPU_PARAMETER, E_DATA_TYPE_INVOKE, 0);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_SET_IPU_PARAMETER;

    return ret;
}

static void _sgs_TimeStatistics_Show(MI_SYS_DEBUG_HANDLE_t handle, ST_TF_TimeStatisticsMgr_t *timeSt)
{
    int i;
    MI_U64 u64CpuRunTime = 0;
    MI_U64 u64IpuRunTime = 0;
    MI_U64 total, ipuTimeTemp, cpuTimeTemp, transTemp;
    ST_TF_TimeStatistics_t *pstTime;

    if (timeSt->bForceOnLineMode == TRUE)
        return;

    for (i = 0; i < timeSt->s32Cnt && i < ARRAY_SIZE(timeSt->astTime); i++)
    {
        pstTime = &timeSt->astTime[i];
        if (pstTime->bOffline == TRUE)
        {
            handle.OnPrintOut(handle, "[%d] Decoder%d Offline mode : start: %lld - %lld duration: %lld opName:%s\n", i, pstTime->s32DecoderId,
                              pstTime->u64Start, pstTime->u64End, pstTime->u64End - pstTime->u64Start, pstTime->name);
            u64IpuRunTime += pstTime->u64End - pstTime->u64Start;
        }
        else
        {
            handle.OnPrintOut(handle, "[%d] Decoder%d invoke by cpu: start: %lld - %lld duration: %lld opName:%s\n", i, pstTime->s32DecoderId,
                              pstTime->u64Start, pstTime->u64End, pstTime->u64End - pstTime->u64Start, pstTime->name);
            u64CpuRunTime += pstTime->u64End - pstTime->u64Start;
        }
    }

    handle.OnPrintOut(handle, "Total execute time : %lld - %lld duration: %lld\n", timeSt->stExeTotolTime.u64Start, timeSt->stExeTotolTime.u64End,
                      timeSt->stExeTotolTime.u64End - timeSt->stExeTotolTime.u64Start);
    total = timeSt->stExeTotolTime.u64End - timeSt->stExeTotolTime.u64Start;
    if (!total)
        return;
    ipuTimeTemp = u64IpuRunTime * 10000 / total;
    cpuTimeTemp = u64CpuRunTime * 10000 / total;
    transTemp = (total - (u64IpuRunTime + u64CpuRunTime)) * 10000 / total;
    handle.OnPrintOut(handle, "IPU_execute_time : %lld(%lld.%lld%%), CPU_execute_time: %lld(%lld.%lld%%), IPU<=>CPU: %lld(%lld.%lld%%).\n",
                      u64IpuRunTime, u64IpuRunTime * 100 / total, do_div(ipuTimeTemp, 100),
                      u64CpuRunTime, u64CpuRunTime * 100 / total, do_div(cpuTimeTemp, 100),
                      total - u64IpuRunTime - u64CpuRunTime, (total - u64IpuRunTime - u64CpuRunTime) * 100 / total, do_div(transTemp, 100));
}

MI_S32 MI_IPU_GetTimeStatistic(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_PHY timeStatisticPhyAddr;
    ST_TF_TimeStatisticsMgr_t *timeStatistic;
    IPU_info_t info;

    if (MI_IPU_IMPL_DeviceIsAlive() != TRUE)
    {
        handle.OnPrintOut(handle, "IPU is not alive\n");
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    s32Ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"IPU_timeStatistic", sizeof(ST_TF_TimeStatisticsMgr_t), &timeStatisticPhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate memory\n");
        return E_IPU_ERR_NOMEM;
    }
    timeStatistic = (ST_TF_TimeStatisticsMgr_t *)mi_sys_Vmap(timeStatisticPhyAddr, sizeof(ST_TF_TimeStatisticsMgr_t), FALSE);
    if (!timeStatistic)
    {
        mi_sys_MMA_Free(timeStatisticPhyAddr);
        CamOsPrintf("fail to map timeStatisticPhyAddr to kernel space\n");
        return E_IPU_ERR_MAP;
    }

    info.info[0] = timeStatisticPhyAddr;
    info.count = 1;
    s32Ret = _MI_IPU_IMPL_OPS(&info, GET_IPU_STATISTIC, E_DATA_TYPE_INVOKE, 0);
    if (s32Ret != MI_SUCCESS)
    {
        mi_sys_UnVmap(timeStatistic);
        mi_sys_MMA_Free(timeStatisticPhyAddr);
        return E_IPU_ERR_SET_IPU_PARAMETER;
    }
    _sgs_TimeStatistics_Show(handle, timeStatistic);

    mi_sys_UnVmap(timeStatistic);
    mi_sys_MMA_Free(timeStatisticPhyAddr);

    return s32Ret;
}

MI_S32 MI_IPU_init(void)
{
    memset(g_channel, 0, sizeof(g_channel));
    memset(channel_use, 0, sizeof(channel_use));

    CamOsMutexInit(&ccif_send_mutex);
    CamOsTsemInit(&p_ccif_client_dev->tTsemCommon, 0);

    device_cnt = 0;
    CamOsMutexInit(&device_mutex);
    CamOsMutexInit(&chnId_mutex);
    CamOsMutexInit(&chn_mutex);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_deinit(void)
{
    CamOsMutexDestroy(&chn_mutex);
    CamOsMutexDestroy(&chnId_mutex);
    CamOsMutexDestroy(&device_mutex);
    device_cnt = 0;
    CamOsTsemDeinit(&p_ccif_client_dev->tTsemCommon);
    CamOsMutexDestroy(&ccif_send_mutex);

    return MI_SUCCESS;
}
