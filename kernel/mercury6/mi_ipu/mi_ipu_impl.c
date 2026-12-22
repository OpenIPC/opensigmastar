#include <linux/device.h>
#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/kmod.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/proc_fs.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/sysfs.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_common.h"
#include "mi_ipu_internal.h"
#include "ccif_common.h"
#include "ccif_message.h"
#include "mdrv_ipu.h"
#include "mi_ipu_impl.h"

#define MI_IPU_DRV_VERSION          "T_0.0.1_210525"
#define MI_IPU_INVALID_CHN          -1
#define MI_IPU_INVOKE_RETRY_TIMES   3
#define MI_IPU_LOG_BUF_SIZE         0x2000
#define MI_IPU_LOG_SIZE             0xffc
#define MI_IPU_MIU_CLIENT_DLA_R     0x71
#define MI_IPU_MIU_CLIENT_DLA_W     0x72

extern dev_ccif ccif_client_dev;

static dev_ccif *p_ccif_client_dev = &ccif_client_dev;

static MI_BOOL chnBeUsed[MI_IPU_CHN_MAX];
static MI_IPU_Channel_t *g_channel[MI_IPU_CHN_MAX];
static CamOsMutex_t chnId_mutex;
CamOsSpinlock_t ccif_irq_lock;

static MI_BOOL bForceOnlineMode;

static device_lock_struct deviceLock;
static MI_BOOL deviceIsAlive;
static MI_S32 device_cnt;
static MI_IPU_FirmwareAttr_t firmwareMem;

static MI_SYS_DRV_HANDLE hSysDrvHandle;
static MI_IPU_Device_Task_t device_task;

MI_IPU_FreeRTOS_Info_t g_stFreeRTOS_Info;
static MI_IPU_LibVer_t stIpuLibVer;

static int dla_power, auto_power_on_off = 1;

static void _MI_IPU_GetDlaPwrSts(void)
{
    dla_power = MDRV_IPU_GET_DLAPowerSts();
}

static void dla_poweron(void)
{
    if (auto_power_on_off)
    {
        dla_power = 1;
        MDRV_IPU_DLA_PowerOn();
    }
}

static void dla_poweroff(void)
{
    if (auto_power_on_off)
    {
        dla_power = 0;
        MDRV_IPU_DLA_PowerOff();
    }
}

static MI_S32 _MI_IPU_IMPL_HandShake(void)
{
    return drv_ccif_handshake();
}

MI_S32 MI_IPU_IMPL_DeviceLock(void)
{
    CamOsTsemDown(&deviceLock.deviceTsem);
    deviceLock.pid = current->tgid;

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_DeviceUnlock(void)
{
    deviceLock.pid = 0;
    CamOsTsemUp(&deviceLock.deviceTsem);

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

static void _MI_IPU_InitDeviceRecord(void)
{
    device_cnt = 0;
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

static MI_IPU_FirmwareSize_t gstFirmwareSize;

static MI_S32 _MI_IPU_SetMiuProtectMMa(int enable)
{
    MI_S32 s32Ret;
    MI_U8 mmaName[128];
    MI_U32 au32ClientId[2] = {MI_IPU_MIU_CLIENT_DLA_R, MI_IPU_MIU_CLIENT_DLA_W};

    s32Ret = mi_sys_GetModuleMMaHeapName(hSysDrvHandle, mmaName, sizeof(mmaName), gstFirmwareSize.codeSize + gstFirmwareSize.dataSize);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to get ipu mma heap name when %s miu protection\n", enable ? "enable" : "disable");
        return s32Ret;
    }

    s32Ret = mi_sys_setMiuProtectMMa(mmaName, au32ClientId, 2, enable);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("fail to %s ipu mma miu protection\n", enable ? "enable" : "disable");

    return s32Ret;
}

static MI_S32 _MI_IPU_EnableMiuProtection(void)
{
    return _MI_IPU_SetMiuProtectMMa(1);
}

static MI_S32 _MI_IPU_DisableMiuProtection(void)
{
    return _MI_IPU_SetMiuProtectMMa(0);
}

static void pack_rpc_msg(IPU_info_t *info, ccif_message *msg, ccif_context *ctx, ccif_procedure *pcd, IPU_Operation op, MI_U32 channel)
{
    int i;

    for (i = 0; i < info->count; i++)
        msg->invkmsg.package_buffer[i] = info->info[i];
    ctx->channel_id = channel;
    pcd->pid = op;
    pcd->token = 1;
}

static int exec_rpc(ccif_context *ctx, ccif_procedure *pcd, int msg_size, void *msg_content, ccif_message *msg, unsigned int *rds, int *rd,
                    message_data_type_t type)
{
    if (rpc_client_invoke(ctx, pcd, msg_size, msg_content, type))
        return E_IPU_ERR_SEND_REQUEST;

    return rpc_client_get_response(ctx, pcd, rds, rd);
}

static MI_S32 _MI_IPU_IMPL_OPS(IPU_info_t *info, IPU_Operation op, message_data_type_t type, MI_U32 channel)
{
    ccif_context ctx;
    ccif_procedure procedure;
    ccif_message msg;
    unsigned int return_data_size;
    int ret, package_buffer[CCIF_PACKAGE_BUFFER_LEN];

    pack_rpc_msg(info, &msg, &ctx, &procedure, op, channel);
    ret = exec_rpc(&ctx, &procedure, info->count * sizeof(unsigned int), (void *)msg.invkmsg.package_buffer, &msg, &return_data_size,
                   package_buffer, type);
    if (ret)
        return ret;

    return package_buffer[0];
}

static MI_S32 _MI_IPU_IMPL_OPS_PKG(IPU_info_t *info, IPU_Operation op, message_data_type_t type, MI_U32 channel, int *package_buffer,
                                   unsigned int *data_size)
{
    ccif_context ctx;
    ccif_procedure procedure;
    ccif_message msg;
    int ret;

    pack_rpc_msg(info, &msg, &ctx, &procedure, op, channel);
    ret = exec_rpc(&ctx, &procedure, info->count * sizeof(unsigned int), (void *)msg.invkmsg.package_buffer, &msg, data_size, package_buffer,
                   type);
    if (ret)
        return ret;

    return package_buffer[0];
}

static int gIpuLogMode;
static MI_IPU_LogInstance_t stIpuLogInst;

static MI_S32 _MI_IPU_SetIPuLogMode(int mode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    IPU_info_t info;

    gIpuLogMode = mode;
    info.count = 1;
    info.info[0] = mode;
    if (MI_IPU_IMPL_DeviceIsAlive() == TRUE)
    {
        s32Ret = _MI_IPU_IMPL_OPS(&info, SET_IPU_LOG_MODE, E_DATA_TYPE_INVOKE, 0);
        if (s32Ret != MI_SUCCESS)
            CamOsPrintf("fail to set ipu mode=%u\n", mode);
    }

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_InitFirmware(MI_IPU_InitFirmware_t *pstInitFirmwareAttr)
{
    MHAL_IPU_InitFirmware_t firmwareInfo;

    memset(&firmwareInfo, 0, sizeof(firmwareInfo));
    memset(&g_stFreeRTOS_Info, 0, sizeof(g_stFreeRTOS_Info));

    _MI_IPU_EnableMiuProtection();
    dla_poweron();

    firmwareInfo.phyFirmware = pstInitFirmwareAttr->phyFirmware;
    firmwareInfo.firmware_heap_start = pstInitFirmwareAttr->firmware_heap_start;
    firmwareInfo.firmware_heap_end = pstInitFirmwareAttr->firmware_heap_end;

    MDRV_IPU_Init(&firmwareInfo);
    MDRV_IPU_Get_Full_Fw_Info((MHAL_IPU_InitFirmware_t *)&g_stFreeRTOS_Info.stFWInfo, &g_stFreeRTOS_Info.u32RiscPCReg,
                              &g_stFreeRTOS_Info.u32RiscLatestTargetReg);

    if (_MI_IPU_IMPL_HandShake())
    {
        dla_poweroff();
        _MI_IPU_DisableMiuProtection();
        return E_IPU_ERR_INIT_FIRMWARE;
    }

    memset(&chnId_mutex, 0, sizeof(chnId_mutex));
    CamOsMutexInit(&chnId_mutex);

    memset(&stIpuLogInst, 0, sizeof(stIpuLogInst));
    deviceIsAlive = TRUE;

    _MI_IPU_SetIPuLogMode(gIpuLogMode);

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_Shutdown_RISCV_IPU(void)
{
    return MDRV_IPU_Shutdown_RISCV_IPU();
}

static void _MI_IPU_Deinit_Log(void);

MI_S32 MI_IPU_IMPL_DestroyFirmware(void)
{
    MI_S32 s32Ret;

    s32Ret = _MI_IPU_Shutdown_RISCV_IPU();
    dla_poweroff();
    _MI_IPU_DisableMiuProtection();

    CamOsMutexDestroy(&chnId_mutex);
    deviceIsAlive = FALSE;
    CamOsPrintf("--------shutdown IPU----------\n");

    _MI_IPU_Deinit_Log();

    return s32Ret;
}

static void _MI_IPU_TaskDestroyDevice(void)
{
    if (MI_IPU_IMPL_DeviceIsAlive())
    {
        _MI_IPU_InitDeviceRecord();
        MI_IPU_IMPL_DestroyFirmware();
    }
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

static MI_S32 _MI_IPU_CheckChannel(MI_U32 channel)
{
    if (channel >= MI_IPU_CHN_MAX)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", channel, MI_IPU_CHN_MAX);
        return E_IPU_ERR_INVALID_CHNID;
    }

    if (!g_channel[channel])
    {
        CamOsPrintf("error: channel%u is not exist\n", channel);
        return E_IPU_ERR_CHNID_UNEXIST;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel);
static MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel);

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId)
{
    MI_S32 id;

    *ptChnId = E_IPU_ERR_NO_AVAILABLE_CHNID;
    CamOsMutexLock(&chnId_mutex);
    for (id = 0; id < MI_IPU_CHN_MAX; id++)
    {
        if (!chnBeUsed[id])
        {
            chnBeUsed[id] = TRUE;
            *ptChnId = id;
            _MI_IPU_Track_Get_CHN(id);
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
    _MI_IPU_Track_Put_CHN(*ptChnId);
    CamOsMutexUnlock(&chnId_mutex);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_CreateChannel(IPU_info_t *info)
{
    MI_S32 size, ret;
    MI_IPU_Channel_t *pstCHN;
    MI_U32 chn = info->info[0];
    MI_U8 buf_name[24];

    ret = _MI_IPU_CreateChannelCheck(chn);
    if (ret != MI_SUCCESS)
        return ret;

    pstCHN = (MI_IPU_Channel_t *)CamOsMemCalloc(1, sizeof(MI_IPU_Channel_t));
    if (!pstCHN)
    {
        CamOsPrintf("fail to allocate memory for channel%u in kernel\n", chn);
        return E_IPU_ERR_NOMEM;
    }
    g_channel[chn] = pstCHN;
    pstCHN->channel = chn;

    size = sizeof(MI_IPU_InOutTensorVector_t);
    snprintf((char *)buf_name, sizeof(buf_name), "IPU_Buffer_chn%u", chn);
    if (mi_sys_PrivateDevChnHeapAlloc(hSysDrvHandle, chn, NULL, buf_name, size, &pstCHN->inputOutputVectorPhyAddr, FALSE))
    {
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        CamOsPrintf("fail to allocate memory for inputOutputVectorPhyAddr\n");
        return E_IPU_ERR_NOMEM;
    }

    pstCHN->inputOutputVectorVirAddr = mi_sys_Vmap(pstCHN->inputOutputVectorPhyAddr, size, TRUE);
    if (!pstCHN->inputOutputVectorVirAddr)
    {
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, chn, pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        CamOsPrintf("fail to map inputOutputVectorPhyAddr to kernel space\n");
        return E_IPU_ERR_MAP;
    }

    p_ccif_client_dev->ptTsemComplete[chn] = (CamOsTsem_t *)CamOsMemCalloc(1, sizeof(CamOsTsem_t));
    if (!p_ccif_client_dev->ptTsemComplete[chn])
    {
        mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, chn, pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        return E_IPU_ERR_NOMEM;
    }
    CamOsTsemInit(p_ccif_client_dev->ptTsemComplete[chn], 0);

    pstCHN->package = (ccif_package_t *)CamOsMemCalloc(1, sizeof(ccif_package_t));
    if (!pstCHN->package)
    {
        CamOsMemRelease(p_ccif_client_dev->ptTsemComplete[chn]);
        p_ccif_client_dev->ptTsemComplete[chn] = NULL;
        mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, chn, pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
        return E_IPU_ERR_NOMEM;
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
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, chn, pstCHN->inputOutputVectorPhyAddr);
        CamOsMemRelease(pstCHN);
        g_channel[chn] = NULL;
    }
    mi_sys_EnableChannel(hSysDrvHandle, chn);

    return ret;
}

MI_S32 MI_IPU_IMPL_DestroyChannel(IPU_info_t *info)
{
    MI_S32 ret;
    MI_U32 chn = info->info[0];
    MI_IPU_Channel_t *pstCHN;

    ret = _MI_IPU_CheckChannel(chn);
    if (ret != MI_SUCCESS)
        goto __end;

    pstCHN = g_channel[chn];
    CamOsMutexDestroy(&pstCHN->invoke_mutex);
    mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
    mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, chn, pstCHN->inputOutputVectorPhyAddr);
    CamOsMemRelease(pstCHN);
    g_channel[chn] = NULL;

    ret = _MI_IPU_IMPL_OPS(info, DESTROY_CHANNEL, E_DATA_TYPE_INVOKE, chn);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_DESTROY_CHANNEL;

    CamOsMemRelease(p_ccif_client_dev->ptTsemComplete[chn]);
    p_ccif_client_dev->ptTsemComplete[chn] = NULL;
    CamOsMemRelease(p_ccif_client_dev->all_pkg[chn]);
    p_ccif_client_dev->all_pkg[chn] = NULL;
    mi_sys_DisableChannel(hSysDrvHandle, chn);

__end:
    return ret;
}

static void _MI_IPU_Print_IPU_Log(void)
{
    char *cmd = "cat /sys/dla/ipu_log >> /dev/console";
    char *argv[] = {"/bin/sh", "-c", cmd, NULL};
    char *envp[] = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

    if (gIpuLogMode)
    {
        printk("ipu log:\n");
        call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
    }
}

static void _MI_IPU_Show_FreeRTOS_Status(void)
{
    MI_IPU_FreeRTOS_Info_t *pstFreeRtosInfo = &g_stFreeRTOS_Info;
    FreeRTOS_StackType_t *sp;
    MI_U32 u32FreeRTOS_Text_Start, u32FreeRTOS_Text_End;
    MI_U32 pc, latest_target_address;

    if (pstFreeRtosInfo->u32Showed)
        return;
    pstFreeRtosInfo->u32Showed = 1;

    hal_notify_riscv_dump_stack(p_ccif_client_dev);
    CamOsMsSleep(50);

    pc = *(volatile MI_U32 *)pstFreeRtosInfo->u32RiscPCReg;
    latest_target_address = *(volatile MI_U32 *)pstFreeRtosInfo->u32RiscLatestTargetReg;
    CamOsPrintf("branch_address : %x      pc : %x \n", latest_target_address, pc);

    _MI_IPU_DisableMiuProtection();
    pstFreeRtosInfo->pVirAddr = mi_sys_Vmap(pstFreeRtosInfo->stFWInfo.phyFirmware,
                                            pstFreeRtosInfo->stFWInfo.firmware_code_size + pstFreeRtosInfo->stFWInfo.firmware_data_size, TRUE);
    if (!pstFreeRtosInfo->pVirAddr)
    {
        CamOsPrintf("fail to map firmware when dump IPU status\n");
        return;
    }

    if (pstFreeRtosInfo->TCBOffset < pstFreeRtosInfo->stFWInfo.firmware_code_size
        || pstFreeRtosInfo->TCBOffset > pstFreeRtosInfo->stFWInfo.firmware_code_size + pstFreeRtosInfo->stFWInfo.firmware_data_size)
    {
        CamOsPrintf("wrong TCB address: %x\n", pstFreeRtosInfo->TCBOffset);
        goto __end;
    }
    pstFreeRtosInfo->pstTaskTCB = (FreeRTOS_TCB_t *)(pstFreeRtosInfo->pVirAddr + pstFreeRtosInfo->TCBOffset);

    if ((MI_U32)pstFreeRtosInfo->pstTaskTCB->pxTopOfStack
            < pstFreeRtosInfo->stFWInfo.firmware_data_addr + pstFreeRtosInfo->stFWInfo.firmware_code_size
        || (MI_U32)pstFreeRtosInfo->pstTaskTCB->pxTopOfStack
               > pstFreeRtosInfo->stFWInfo.firmware_data_addr + pstFreeRtosInfo->stFWInfo.firmware_code_size
                     + pstFreeRtosInfo->stFWInfo.firmware_data_size)
    {
        CamOsPrintf("wrong top stack address: %p\n", pstFreeRtosInfo->pstTaskTCB->pxTopOfStack);
        goto __end;
    }
    pstFreeRtosInfo->pxTopOfStack = (FreeRTOS_StackType_t *)((MI_U32)pstFreeRtosInfo->pstTaskTCB->pxTopOfStack
                                                             - pstFreeRtosInfo->stFWInfo.firmware_data_addr + pstFreeRtosInfo->pVirAddr);

    if (pstFreeRtosInfo->EndOfStackOffset < pstFreeRtosInfo->stFWInfo.firmware_code_size
        || pstFreeRtosInfo->EndOfStackOffset > pstFreeRtosInfo->stFWInfo.firmware_code_size + pstFreeRtosInfo->stFWInfo.firmware_data_size)
    {
        CamOsPrintf("wrong end stack address: %x\n", pstFreeRtosInfo->EndOfStackOffset);
        goto __end;
    }
    pstFreeRtosInfo->pxEndOfStack = (FreeRTOS_StackType_t *)(pstFreeRtosInfo->pVirAddr + pstFreeRtosInfo->EndOfStackOffset);

    CamOsPrintf("Base=%p, TaskTCB=%p, TopStack0=%p, TopStack1=%p, EndStack=%p, TopStack2=%x\n", pstFreeRtosInfo->pVirAddr,
                pstFreeRtosInfo->pstTaskTCB, pstFreeRtosInfo->pstTaskTCB->pxTopOfStack, pstFreeRtosInfo->pxTopOfStack,
                pstFreeRtosInfo->pxEndOfStack, pstFreeRtosInfo->u32TopStack);

    sp = pstFreeRtosInfo->pxTopOfStack;
    u32FreeRTOS_Text_Start = pstFreeRtosInfo->stFWInfo.firmware_code_addr;
    u32FreeRTOS_Text_End = pstFreeRtosInfo->stFWInfo.firmware_code_addr + pstFreeRtosInfo->stFWInfo.firmware_code_size;

    CamOsPrintf("latest_target_address   : %x \n", latest_target_address);
    CamOsPrintf("Core Status----------------------------\n");
    CamOsPrintf("pc   : %x \n", pc);
    CamOsPrintf("sp   : %p \n", pstFreeRtosInfo->pstTaskTCB->pxTopOfStack);
    CamOsPrintf("Current task stack :\n");
    while (sp <= pstFreeRtosInfo->pxEndOfStack)
    {
        if (*sp >= u32FreeRTOS_Text_Start && *sp <= u32FreeRTOS_Text_End)
            CamOsPrintf("%x\n", *sp);
        sp++;
    }

__end:
    _MI_IPU_EnableMiuProtection();
    mi_sys_UnVmap(pstFreeRtosInfo->pVirAddr);
}

static void _MI_IPU_Show_Riscv_Status(void)
{
    _MI_IPU_Show_FreeRTOS_Status();
    _MI_IPU_Print_IPU_Log();
}

static void MI_IPU_WorkInvoke(MI_IPU_InvokeParam_t *invokeParam)
{
    int count = 0;
    IPU_info_t info;

    info.info[0] = invokeParam->inputOutputvectorPhyAddr;
    info.count = 1;
    do
    {
        invokeParam->invoke_result = _MI_IPU_IMPL_OPS(&info, INVOKE, E_DATA_TYPE_INVOKE, invokeParam->channel);
        if (invokeParam->invoke_result == IPU_RESPONSE_TIMEOUT)
        {
            _MI_IPU_Show_Riscv_Status();
            if (count == MI_IPU_INVOKE_RETRY_TIMES)
            {
                CamOsPrintf("IPU invoking failure after try %d times\n", count);
                break;
            }
            CamOsPrintf("IPU invoke timeout, try again\n");
            count++;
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

    ret = _MI_IPU_CheckChannel(chn);
    if (ret != MI_SUCCESS)
        return ret;

    pstCHN = g_channel[chn];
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
    mi_sys_VFlushInvCache(pstCHN->inputOutputVectorVirAddr, sizeof(MI_IPU_InOutTensorVector_t));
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

    return ret;
}

static MI_S32 _MI_IPU_Init_Log(IPU_info_t *info)
{
    MI_PHY phyaddr;
    void *viraddr;
    MI_IPU_LogInfo_t *pstLogInfo;

    if (mi_sys_PrivateDevChnHeapAlloc(hSysDrvHandle, MI_IPU_INVALID_CHN, NULL, (MI_U8 *)"IPU_log", MI_IPU_LOG_BUF_SIZE, &phyaddr, FALSE))
    {
        CamOsPrintf("fail to allocate memory for ipu log\n");
        return E_IPU_ERR_NOMEM;
    }

    viraddr = mi_sys_Vmap(phyaddr, MI_IPU_LOG_BUF_SIZE, TRUE);
    if (!viraddr)
    {
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, MI_IPU_INVALID_CHN, phyaddr);
        CamOsPrintf("fail to map log_ringbuffer_phyaddr to kernel space\n");
        return E_IPU_ERR_MAP;
    }

    stIpuLogInst.phy_base = phyaddr;
    stIpuLogInst.buf_base = viraddr;
    stIpuLogInst.log_base = viraddr + sizeof(MI_IPU_LogInfo_t);
    stIpuLogInst.size = MI_IPU_LOG_SIZE;
    pstLogInfo = (MI_IPU_LogInfo_t *)viraddr;
    pstLogInfo->read = 0;
    pstLogInfo->write = 0;
    mi_sys_VFlushInvCache(viraddr, sizeof(MI_IPU_LogInfo_t));
    info->info[info->count] = stIpuLogInst.phy_base;
    info->count++;
    info->info[info->count] = stIpuLogInst.size;
    info->count++;

    return MI_SUCCESS;
}

static void _MI_IPU_Deinit_Log(void)
{
    if (stIpuLogInst.phy_base)
    {
        mi_sys_UnVmap(stIpuLogInst.buf_base);
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, MI_IPU_INVALID_CHN, stIpuLogInst.phy_base);
        memset(&stIpuLogInst, 0, sizeof(stIpuLogInst));
    }
}

MI_S32 MI_IPU_IMPL_SetMallocRegion(IPU_info_t *info)
{
    MI_S32 ret;

    info->info[info->count] = MDRV_IPU_Get_MappingOffset();
    info->count++;

    ret = _MI_IPU_IMPL_OPS(info, SET_MALLOC_REGION, E_DATA_TYPE_INVOKE, 0);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_SET_MALLOC_REGION;

    return ret;
}

MI_S32 MI_IPU_IMPL_SetIpuParameter(IPU_info_t *info)
{
    MI_S32 ret;

    info->info[info->count] = MDRV_IPU_Get_FirmwareDataStart();
    info->count++;
    info->info[info->count] = MDRV_IPU_Get_FirmwareDataEnd();
    info->count++;
    info->info[info->count] = MDRV_IPU_Get_MappingOffset();
    info->count++;
    if (_MI_IPU_Init_Log(info) != MI_SUCCESS)
    {
        info->info[info->count] = 0;
        info->count++;
    }

    ret = _MI_IPU_IMPL_OPS(info, SET_IPU_PARAMETER, E_DATA_TYPE_INVOKE, 0);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_SET_IPU_PARAMETER;

    return ret;
}

MI_S32 MI_IPU_IMPL_GetIpuVersion(MI_IPU_Version_t *pstVersion)
{
    MI_S32 ret;
    IPU_info_t info;

    info.info[0] = pstVersion->phyAddr;
    info.info[1] = pstVersion->size;
    info.count = 2;
    ret = _MI_IPU_IMPL_OPS(&info, GET_IPU_VERSION, E_DATA_TYPE_INVOKE, 0);
    if (ret != MI_SUCCESS)
        ret = E_IPU_ERR_GET_IPU_VERSION;

    return ret;
}

MI_S32 MI_IPU_IMPL_GetIpuMmaName(MI_IPU_MmaName_t *pMmaName)
{
    return mi_sys_GetModuleMMaHeapName(hSysDrvHandle, pMmaName->name, sizeof(pMmaName->name),
                                       gstFirmwareSize.codeSize + gstFirmwareSize.dataSize);
}

static int fw_heap_size;
module_param(fw_heap_size, uint, 0644);

MI_S32 MI_IPU_IMPL_GetIpuFirmwareInfo(MI_IPU_FirmwareSize_t *pstFirmwareSize)
{
    MHAL_IPU_FirmwareSize_t stfFirmwareSize;

    MDRV_IPU_Get_Firmware_Info(&stfFirmwareSize);
    pstFirmwareSize->codeSize = stfFirmwareSize.codeSize;
    pstFirmwareSize->dataSize = stfFirmwareSize.dataSize;
    pstFirmwareSize->heapSize = fw_heap_size ? fw_heap_size : stfFirmwareSize.heapSize;
    gstFirmwareSize = *pstFirmwareSize;

    return MI_SUCCESS;
}

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer)
{
    memcpy(&stIpuLibVer, pstLibVer, sizeof(MI_IPU_LibVer_t));

    return MI_SUCCESS;
}

bool bShowDmaStatistic;

static void _sgs_IPUStatistics_Show(MI_SYS_DEBUG_HANDLE_t handle, ST_TF_IPUStatisticsMgr_t *IPUSt)
{
    int i;
    MI_U64 u64CpuRunTime = 0;
    MI_U64 u64IpuRunTime = 0;
    MI_U64 total;
    ST_TF_TimeStatistics_t *pstTime;

    if (IPUSt->bForceOnLineMode == TRUE)
        return;

    for (i = 0; i < IPUSt->s32TimeStCnt; i++)
    {
        pstTime = &IPUSt->astTime[i];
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

    handle.OnPrintOut(handle, "Total execute time : %lld - %lld duration: %lld\n", IPUSt->stExeTotolTime.u64Start, IPUSt->stExeTotolTime.u64End,
                      IPUSt->stExeTotolTime.u64End - IPUSt->stExeTotolTime.u64Start);
    total = IPUSt->stExeTotolTime.u64End - IPUSt->stExeTotolTime.u64Start;
    handle.OnPrintOut(handle, "IPU_execute_time : %lld(%lld%%), CPU_execute_time: %lld(%lld%%), IPU<=>CPU: %lld(%lld%%).\n", u64IpuRunTime,
                      u64IpuRunTime * 100 / total, u64CpuRunTime, u64CpuRunTime * 100 / total, total - (u64IpuRunTime + u64CpuRunTime),
                      (total - (u64IpuRunTime + u64CpuRunTime)) * 100 / total);
    if (bShowDmaStatistic)
        handle.OnPrintOut(handle, "IPU DMA Statistic : load access = %d bytes, store access = %d bytes, totol access = %d bytes\n",
                          IPUSt->stDmaStatistic.u32DmaLoadCount, IPUSt->stDmaStatistic.u32DmaStoreCount,
                          IPUSt->stDmaStatistic.u32DmaLoadCount + IPUSt->stDmaStatistic.u32DmaStoreCount);
}

MI_S32 MI_IPU_GetIPUStatistic(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_PHY IPUStatisticPhyAddr;
    ST_TF_IPUStatisticsMgr_t *pstIPUStatistic;
    IPU_info_t info;

    if (MI_IPU_IMPL_DeviceIsAlive() != TRUE)
    {
        handle.OnPrintOut(handle, "IPU is not alive\n");
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(hSysDrvHandle, MI_IPU_INVALID_CHN, NULL, (MI_U8 *)"IPU_Statistic", sizeof(ST_TF_IPUStatisticsMgr_t),
                                           &IPUStatisticPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate memory\n");
        return E_IPU_ERR_NOMEM;
    }

    pstIPUStatistic = (ST_TF_IPUStatisticsMgr_t *)mi_sys_Vmap(IPUStatisticPhyAddr, sizeof(ST_TF_IPUStatisticsMgr_t), TRUE);
    if (!pstIPUStatistic)
    {
        mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, MI_IPU_INVALID_CHN, IPUStatisticPhyAddr);
        CamOsPrintf("fail to map IPUStatisticPhyAddr to kernel space\n");
        return E_IPU_ERR_MAP;
    }

    memset(pstIPUStatistic, 0, sizeof(ST_TF_IPUStatisticsMgr_t));
    mi_sys_VFlushInvCache(pstIPUStatistic, sizeof(ST_TF_IPUStatisticsMgr_t));
    info.info[0] = IPUStatisticPhyAddr;
    info.count = 1;
    s32Ret = _MI_IPU_IMPL_OPS(&info, GET_IPU_STATISTIC, E_DATA_TYPE_INVOKE, 0);
    if (s32Ret == MI_SUCCESS)
        _sgs_IPUStatistics_Show(handle, pstIPUStatistic);
    else
        s32Ret = E_IPU_ERR_SET_IPU_PARAMETER;

    mi_sys_UnVmap(pstIPUStatistic);
    mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, MI_IPU_INVALID_CHN, IPUStatisticPhyAddr);

    return s32Ret;
}

MI_S32 MI_IPU_EnableDmaStatistic(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (MI_IPU_IMPL_DeviceIsAlive() != TRUE)
    {
        handle.OnPrintOut(handle, "IPU is not alive\n");
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    bShowDmaStatistic = true;
    handle.OnPrintOut(handle, "Enable dma statistics show!\n");

    return MI_SUCCESS;
}

MI_S32 MI_IPU_GetHeapStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret;
    IPU_info_t tInfo;
    int package_buffer[CCIF_PACKAGE_BUFFER_LEN];
    unsigned int data_size;

    if (MI_IPU_IMPL_DeviceIsAlive() != TRUE)
    {
        handle.OnPrintOut(handle, "IPU is not alive\n");
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    tInfo.count = 0;
    s32Ret = _MI_IPU_IMPL_OPS_PKG(&tInfo, GET_HEAP_STAT, E_DATA_TYPE_INVOKE, 0, package_buffer, &data_size);
    if (s32Ret != MI_SUCCESS || data_size < 3 * sizeof(int))
    {
        handle.OnPrintOut(handle, "fail to get heap statistic, error: 0x%x\n", s32Ret);
        return s32Ret;
    }
    handle.OnPrintOut(handle, "[IPU heap] Current Usage: 0x%x  Peak Usage: 0x%x\n", package_buffer[1], package_buffer[2]);

    return MI_SUCCESS;
}

MI_S32 MI_IPU_GetVersion(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char hal_ver[32] = {0};

    MDRV_IPU_Get_Hal_Ver(hal_ver, sizeof(hal_ver));
    handle.OnPrintOut(handle, "lib version: %s-%s\n", stIpuLibVer.lib_ver, stIpuLibVer.header_file_ver);
    handle.OnPrintOut(handle, "driver version: %s\n", MI_IPU_DRV_VERSION);
    handle.OnPrintOut(handle, "hal version: %s\n", hal_ver);

    return MI_SUCCESS;
}

int mi_ipu_register(void)
{
    extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
    extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_IPU;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 1;
    stModInfo.u32DevChnNum = MI_IPU_CHN_MAX;
    stModInfo.u32DevPassNum = 1;

    pstModuleProcfsOps.OnDumpDevAttr = NULL;
    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnHelp = NULL;

    hSysDrvHandle = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!hSysDrvHandle)
    {
        CamOsPrintf("mi_sys_RegisterDev error.\n");
        return -1;
    }

    mi_sys_RegistCommand((MI_U8 *)"ipu_statistic", 0, MI_IPU_GetIPUStatistic, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"time_statistic", 0, MI_IPU_GetIPUStatistic, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dma_statistic", 0, MI_IPU_EnableDmaStatistic, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"heap_stat", 0, MI_IPU_GetHeapStat, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"version", 0, MI_IPU_GetVersion, hSysDrvHandle);

    return 0;
}

int mi_ipu_unregister(void)
{
    if (hSysDrvHandle)
        mi_sys_UnRegisterDev(hSysDrvHandle);

    return 0;
}

int MI_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    return MDRV_IPU_Scaling_Freq(freq_mhz);
}
EXPORT_SYMBOL(MI_IPU_Scaling_Freq);

static ssize_t force_online_mode_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", bForceOnlineMode);
}

static ssize_t force_online_mode_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long val;

    if (kstrtoul(buf, 10, &val))
        return -EINVAL;
    if (val > 1)
        return -EINVAL;
    bForceOnlineMode = val;

    return n;
}

static struct kobj_attribute force_online_mode_attr = __ATTR(force_online_mode, 0644, force_online_mode_show, force_online_mode_store);

static MI_S32 _MI_IPU_ShowTaskCHN(char *buf)
{
    MI_S32 len = 0;
    MI_IPU_Task_t *task;
    MI_IPU_CHN_List_t *chn_list;

    CamOsMutexLock(&device_task.task_mutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &device_task.task_list_head, entry)
    {
        len += sprintf(buf + len, "process %d channels:\n", task->tgid);
        CamOsMutexLock(&task->chn_mutex);
        CAM_OS_LIST_FOR_EACH_ENTRY(chn_list, &task->chn_list_head, entry)
        {
            len += sprintf(buf + len, "channel%u\n", chn_list->channel);
        }
        CamOsMutexUnlock(&task->chn_mutex);
        len += sprintf(buf + len, "\n");
    }
    CamOsMutexUnlock(&device_task.task_mutex);

    return len;
}

static ssize_t task_channel_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return _MI_IPU_ShowTaskCHN(buf);
}
static struct kobj_attribute task_channel_attr = __ATTR(task_channel, 0444, task_channel_show, NULL);

static ssize_t clk_rate_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return MDRV_IPU_Show_Freq(buf);
}
static ssize_t clk_rate_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long rate;

    if (kstrtoul(buf, 10, &rate))
        return -EINVAL;
    if (MI_IPU_Scaling_Freq(rate))
        return -EINVAL;

    return n;
}
static struct kobj_attribute clk_rate_attr = __ATTR(clk_rate, 0644, clk_rate_show, clk_rate_store);

static ssize_t ipu_log_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *log = stIpuLogInst.log_base;
    MI_U32 write;
    MI_U32 cnt = 0;
    MI_IPU_LogInfo_t *pstLogInfo = stIpuLogInst.buf_base;

    if (!stIpuLogInst.phy_base)
        return sprintf(buf, "IPU log is not inited\n");

    mi_sys_VFlushInvCache(stIpuLogInst.buf_base, stIpuLogInst.size + sizeof(MI_IPU_LogInfo_t));
    write = pstLogInfo->write;
    if (pstLogInfo->read == write)
        return 0;

    if (pstLogInfo->read < write)
    {
        while (pstLogInfo->read < write)
        {
            sprintf(buf + cnt, "%c", log[pstLogInfo->read]);
            cnt++;
            pstLogInfo->read++;
        }
    }
    else
    {
        while (pstLogInfo->read < stIpuLogInst.size)
        {
            sprintf(buf + cnt, "%c", log[pstLogInfo->read]);
            cnt++;
            pstLogInfo->read++;
        }
        pstLogInfo->read = 0;
        while (pstLogInfo->read < write)
        {
            sprintf(buf + cnt, "%c", log[pstLogInfo->read]);
            cnt++;
            pstLogInfo->read++;
        }
    }
    mi_sys_VFlushInvCache(pstLogInfo, sizeof(MI_IPU_LogInfo_t));

    return cnt;
}

static ssize_t ipu_log_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long mode;

    if (kstrtoul(buf, 10, &mode))
        return -EINVAL;
    if (mode > 2)
        return -EINVAL;
    if (mode != gIpuLogMode)
        _MI_IPU_SetIPuLogMode(mode);

    return n;
}

static struct kobj_attribute ipu_log_attr = __ATTR(ipu_log, 0644, ipu_log_show, ipu_log_store);

static ssize_t power_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "current dla power status: %s\n0 - power off\n1 - power on\n", dla_power ? "on" : "off");
}

static ssize_t power_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long val;

    if (kstrtoul(buf, 10, &val))
        return -EINVAL;
    if (val > 1)
        return -EINVAL;

    if (val != dla_power)
    {
        dla_power = val;
        if (dla_power)
            dla_poweron();
        else
            dla_poweroff();
    }

    return n;
}
static struct kobj_attribute power_attr = __ATTR(power, 0644, power_show, power_store);

static ssize_t auto_power_on_off_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "current dla auto power on/off status: %s\n0 - close\n1 - open\n", auto_power_on_off ? "open" : "close");
}

static ssize_t auto_power_on_off_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long val;

    if (kstrtoul(buf, 10, &val))
        return -EINVAL;
    if (val > 1)
        return -EINVAL;
    if (val != auto_power_on_off)
        auto_power_on_off = val;

    return n;
}
static struct kobj_attribute auto_power_on_off_attr = __ATTR(auto_power_on_off, 0644, auto_power_on_off_show, auto_power_on_off_store);

static ssize_t version_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    int n = 0;
    char hal_ver[32] = {0};

    MDRV_IPU_Get_Hal_Ver(hal_ver, sizeof(hal_ver));
    n += sprintf(buf + n, "lib version: %s-%s\n", stIpuLibVer.lib_ver, stIpuLibVer.header_file_ver);
    n += sprintf(buf + n, "driver version: %s\n", MI_IPU_DRV_VERSION);
    n += sprintf(buf + n, "hal version: %s\n", hal_ver);

    return n;
}
static struct kobj_attribute version_attr = __ATTR(version, 0444, version_show, NULL);

static struct attribute *dla_g[] = {
    &force_online_mode_attr.attr,
    &task_channel_attr.attr,
    &clk_rate_attr.attr,
    &ipu_log_attr.attr,
    &power_attr.attr,
    &auto_power_on_off_attr.attr,
    &version_attr.attr,
    NULL,
};

static struct attribute_group dla_attr_group = {
    .attrs = dla_g,
};
struct kobject *dla_kobj;

MI_S32 MI_IPU_SysFsInit(void)
{
    dla_kobj = kobject_create_and_add("dla", NULL);
    if (!dla_kobj)
        return -ENOMEM;

    return sysfs_create_group(dla_kobj, &dla_attr_group);
}

void MI_IPU_SysFsDeinit(void)
{
    if (!dla_kobj)
        return;

    sysfs_remove_group(dla_kobj, &dla_attr_group);
    kobject_put(dla_kobj);
    dla_kobj = NULL;
}

static MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel)
{
    MI_IPU_Task_t *task;
    MI_IPU_CHN_List_t *chn_list;

    CamOsMutexLock(&device_task.task_mutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &device_task.task_list_head, entry)
    {
        if (task->tgid == current->tgid)
        {
            CamOsMutexUnlock(&device_task.task_mutex);
            chn_list = (MI_IPU_CHN_List_t *)CamOsMemAlloc(sizeof(MI_IPU_CHN_List_t));
            if (!chn_list)
            {
                CamOsPrintf("no enough memory to allocate channel_list\n");
                return E_IPU_ERR_NOMEM;
            }
            chn_list->channel = channel;
            CamOsMutexLock(&task->chn_mutex);
            CAM_OS_LIST_ADD_TAIL(&chn_list->entry, &task->chn_list_head);
            CamOsMutexUnlock(&task->chn_mutex);
            return MI_SUCCESS;
        }
    }
    CamOsMutexUnlock(&device_task.task_mutex);
    CamOsPrintf("no find matched task_list when get channel, pid=%d\n", current->tgid);

    return E_IPU_ERR_FAILED;
}

static MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel)
{
    MI_IPU_Task_t *task;
    MI_IPU_CHN_List_t *chn_list;

    CamOsMutexLock(&device_task.task_mutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &device_task.task_list_head, entry)
    {
        if (task->tgid == current->tgid)
        {
            CamOsMutexUnlock(&device_task.task_mutex);
            CamOsMutexLock(&task->chn_mutex);
            CAM_OS_LIST_FOR_EACH_ENTRY(chn_list, &task->chn_list_head, entry)
            {
                if (chn_list->channel == channel)
                {
                    CAM_OS_LIST_DEL(&chn_list->entry);
                    CamOsMutexUnlock(&task->chn_mutex);
                    CamOsMemRelease(chn_list);
                    return MI_SUCCESS;
                }
            }
            CamOsMutexUnlock(&task->chn_mutex);
            CamOsPrintf("no find matched chn_list in task(%d) list\n", current->tgid);
            return E_IPU_ERR_FAILED;
        }
    }
    CamOsMutexUnlock(&device_task.task_mutex);
    CamOsPrintf("no find matched task_list when put channel, pid=%d\n", current->tgid);

    return E_IPU_ERR_FAILED;
}

static MI_S32 _MI_IPU_TaskDestroyCHN(MI_IPU_CHN channel)
{
    MI_S32 ret;
    IPU_info_t info;
    MI_IPU_Channel_t *pstCHN;

    ret = _MI_IPU_CheckChannel(channel);
    if (ret != MI_SUCCESS)
        goto __end;

    info.count = 1;
    info.info[0] = channel;
    pstCHN = g_channel[channel];
    CamOsMutexDestroy(&pstCHN->invoke_mutex);
    mi_sys_UnVmap(pstCHN->inputOutputVectorVirAddr);
    mi_sys_PrivateDevChnHeapFree(hSysDrvHandle, channel, pstCHN->inputOutputVectorPhyAddr);
    CamOsMemRelease(pstCHN);
    g_channel[channel] = NULL;

    ret = _MI_IPU_IMPL_OPS(&info, DESTROY_CHANNEL, E_DATA_TYPE_INVOKE, channel);

    CamOsMemRelease(p_ccif_client_dev->ptTsemComplete[channel]);
    p_ccif_client_dev->ptTsemComplete[channel] = NULL;
    CamOsMemRelease(p_ccif_client_dev->all_pkg[channel]);
    p_ccif_client_dev->all_pkg[channel] = NULL;
    mi_sys_DisableChannel(hSysDrvHandle, channel);

__end:
    CamOsMutexLock(&chnId_mutex);
    if (!chnBeUsed[channel])
    {
        CamOsMutexUnlock(&chnId_mutex);
        CamOsPrintf("channel%u is not exist\n", channel);
        return E_IPU_ERR_CHNID_UNEXIST;
    }
    chnBeUsed[channel] = FALSE;
    CamOsMutexUnlock(&chnId_mutex);

    return ret;
}

MI_S32 MI_IPU_TrackTaskInit(pid_t tgid)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_Task_t *task;

    task = (MI_IPU_Task_t *)CamOsMemCalloc(1, sizeof(MI_IPU_Task_t));
    if (task)
    {
        task->tgid = tgid;
        CAM_OS_INIT_LIST_HEAD(&task->chn_list_head);
        CamOsMutexInit(&task->chn_mutex);
    }
    else
    {
        CamOsPrintf("no enough memory to allocate track_task\n");
        s32Ret = E_IPU_ERR_NOMEM;
    }

    CamOsMutexLock(&device_task.task_mutex);
    if (device_task.tasks == 0)
        mi_ipu_register();
    device_task.tasks++;
    if (task)
        CAM_OS_LIST_ADD_TAIL(&task->entry, &device_task.task_list_head);
    CamOsMutexUnlock(&device_task.task_mutex);

    return s32Ret;
}

MI_S32 MI_IPU_TrackTaskExit(pid_t tgid)
{
    MI_IPU_Task_t *task, *tmp_task;
    MI_IPU_CHN_List_t *chn_list, *tmp;

    CamOsMutexLock(&device_task.task_mutex);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(task, tmp_task, &device_task.task_list_head, entry)
    {
        if (task->tgid == tgid)
        {
            CAM_OS_LIST_DEL(&task->entry);
            CamOsMutexUnlock(&device_task.task_mutex);

            CamOsMutexLock(&task->chn_mutex);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(chn_list, tmp, &task->chn_list_head, entry)
            {
                CamOsPrintf("collect channel%u's resource\n", chn_list->channel);
                _MI_IPU_TaskDestroyCHN(chn_list->channel);
                CAM_OS_LIST_DEL(&chn_list->entry);
                CamOsMemRelease(chn_list);
            }
            CamOsMutexUnlock(&task->chn_mutex);
            CamOsMemRelease(task);
            goto __exit_device;
        }
    }
    CamOsMutexUnlock(&device_task.task_mutex);

__exit_device:
    CamOsMutexLock(&device_task.task_mutex);
    device_task.tasks--;
    if (device_task.tasks == 0)
    {
        _MI_IPU_TaskDestroyDevice();
        mi_ipu_unregister();
    }

    if (deviceLock.pid == tgid)
        MI_IPU_IMPL_DeviceUnlock();
    CamOsMutexUnlock(&device_task.task_mutex);

    return MI_SUCCESS;
}

static struct device *ipu_opp_dev;

static MI_S32 MI_IPU_Parse_Freq_Vol_Table(void)
{
    MI_S32 s32Ret, opp_cnt, loop;
    unsigned long freq = 0;
    MI_U32 freq_mhz, voltage_mv;
    struct dev_pm_opp *opp;
    struct device_node *dev_node;
    struct platform_device *pdev;
    MHAL_Freq_Vol_t *ipu_opp_tb;

    dev_node = of_find_compatible_node(NULL, NULL, "sstar,ipu");
    if (!dev_node)
        return -1;

    pdev = of_find_device_by_node(dev_node);
    if (!pdev)
    {
        CamOsPrintf("fail to find ipu device node\n");
        return -1;
    }

    s32Ret = dev_pm_opp_of_add_table(&pdev->dev);
    if (s32Ret)
    {
        CamOsPrintf("fail to add ipu frequency table, err=%d\n", s32Ret);
        return -1;
    }
    ipu_opp_dev = &pdev->dev;

    opp_cnt = dev_pm_opp_get_opp_count(&pdev->dev);
    if (!opp_cnt)
    {
        CamOsPrintf("error: ipu didn't have opp table\n");
        return -1;
    }

    ipu_opp_tb = devm_kzalloc(&pdev->dev, opp_cnt * sizeof(MHAL_Freq_Vol_t), GFP_KERNEL);
    for (loop = 0; loop < opp_cnt; loop++)
    {
        rcu_read_lock();
        opp = dev_pm_opp_find_freq_ceil(&pdev->dev, &freq);
        if (IS_ERR(opp))
        {
            rcu_read_unlock();
            break;
        }
        freq_mhz = freq / 1000000;
        voltage_mv = dev_pm_opp_get_voltage(opp) ? dev_pm_opp_get_voltage(opp) / 1000 : 0;
        ipu_opp_tb[loop].freq_mhz = freq_mhz;
        ipu_opp_tb[loop].voltage_mv = voltage_mv;
        rcu_read_unlock();
        freq++;
    }
    MDRV_IPU_Set_OPP_TB(ipu_opp_tb, min(loop, opp_cnt));

    return MI_SUCCESS;
}

MI_S32 MI_IPU_init(void)
{
    memset(g_channel, 0, sizeof(g_channel));
    memset(&ccif_irq_lock, 0, sizeof(ccif_irq_lock));
    memset(&p_ccif_client_dev->tTsemCommon, 0, sizeof(p_ccif_client_dev->tTsemCommon));
    memset(&deviceLock, 0, sizeof(deviceLock));
    memset(&device_task, 0, sizeof(device_task));

    CamOsSpinInit(&ccif_irq_lock);
    CamOsTsemInit(&p_ccif_client_dev->tTsemCommon, 0);
    device_cnt = 0;

    MI_IPU_Parse_Freq_Vol_Table();

    deviceLock.pid = 0;
    CamOsTsemInit(&deviceLock.deviceTsem, 1);

    CamOsMutexInit(&device_task.task_mutex);
    CAM_OS_INIT_LIST_HEAD(&device_task.task_list_head);
    device_task.tasks = 0;

    if (MDRV_IPU_ClkInit())
        MDRV_IPU_Get_Clk_Rate();

    _MI_IPU_GetDlaPwrSts();

    return MI_SUCCESS;
}

MI_S32 MI_IPU_deinit(void)
{
    MDRV_IPU_ClkDeinit();
    if (ipu_opp_dev)
    {
        MDRV_IPU_Set_OPP_TB(NULL, 0);
        dev_pm_opp_of_remove_table(ipu_opp_dev);
        ipu_opp_dev = NULL;
    }

    device_task.tasks = 0;
    CamOsMutexDestroy(&device_task.task_mutex);

    CamOsTsemDeinit(&deviceLock.deviceTsem);
    deviceLock.pid = 0;
    device_cnt = 0;

    CamOsTsemDeinit(&p_ccif_client_dev->tTsemCommon);
    memset(&ccif_irq_lock, 0, sizeof(ccif_irq_lock));

    return MI_SUCCESS;
}
