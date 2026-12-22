#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_impl_datatype.h"
#include "isp_ioctl.h"
#include "mi_isp_impl.h"
#include "mi_print.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

MI_S32 MI_ISP_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_SetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_GetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_AllocIQDataBuf(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_FreeIQDataBuf(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_SetIQApiData(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_GetIQApiData(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_CallBackTaskUnregister(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_SkipFrame(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_LoadPortZoomTable(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_StartPortZoom(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_StopPortZoom(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_ISP_IOCTL_GetPortCurZoomAttr(MI_DEVICE_Context_t *env, void *ptr);
MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
MI_DEVICE_Object_t *MI_DEVICE_Instance(void);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str);
MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);
static ssize_t ispproc_file_write(struct file *filp, const char *buf, size_t size, loff_t *off);
static ssize_t MI_ISP_IOCTL_ProcFileRead(struct file *fp, char *buf, size_t size, loff_t *ppos);
static int MI_ISP_IOCTL_ProcFileOpen(struct inode *inode, struct file *fp);
static inline void MI_ISP_IOCTL_Insmod(const char *name);
static void MI_ISP_IOCTL_ProcessInit(MI_COMMON_Client_t *client);
static void MI_ISP_IOCTL_ProcessExit(MI_COMMON_Client_t *client);

static CamOsMutex_t mutex;

MI_S32 MI_ISP_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevAttr_t *pstCreateDev = (MI_ISP_IoctlDevAttr_t *)ptr;
    MI_ISP_DEV devId = pstCreateDev->DevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_CreateDevice(devId, &pstCreateDev->stDevAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_DEV devId = *(MI_ISP_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_DestoryDevice(devId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnAttr_t *pstCreateChn = (MI_ISP_IoctlChnAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_CreateChannel(pstCreateChn->DevId, pstCreateChn->ChnId, &pstCreateChn->stChAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t *pstDevChn = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_DestroyChannel(pstDevChn->DevId, pstDevChn->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t *pstIspInputCrop = (MI_ISP_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_SetInputPortCrop(pstIspInputCrop->DevId, pstIspInputCrop->ChnId, &pstIspInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t *pstIspInputCrop = (MI_ISP_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_GetInputPortCrop(pstIspInputCrop->DevId, pstIspInputCrop->ChnId, &pstIspInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t *pstIspChnParam = (MI_ISP_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_SetChnParam(pstIspChnParam->DevId, pstIspChnParam->ChnId, &pstIspChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t *pstIspChnParam = (MI_ISP_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_GetChnParam(pstIspChnParam->DevId, pstIspChnParam->ChnId, &pstIspChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t *pstIspDevChnId = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_StartChannel(pstIspDevChnId->DevId, pstIspDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t *pstIspDevChnId = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_StopChannel(pstIspDevChnId->DevId, pstIspDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t *pstIspOutputParam = (MI_ISP_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_SetOutputPortParam(pstIspOutputParam->stDevChnPortId.DevId, pstIspOutputParam->stDevChnPortId.ChnId,
                                            pstIspOutputParam->stDevChnPortId.PortId, &pstIspOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t *pstIspOutputParam = (MI_ISP_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_GetOutputPortParam(pstIspOutputParam->stDevChnPortId.DevId, pstIspOutputParam->stDevChnPortId.ChnId,
                                            pstIspOutputParam->stDevChnPortId.PortId, &pstIspOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t *pstIspDevChnPortId = (MI_ISP_DevChnPortId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_EnableOutputPort(pstIspDevChnPortId->DevId, pstIspDevChnPortId->ChnId, pstIspDevChnPortId->PortId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t *pstIspDevChnPortId = (MI_ISP_DevChnPortId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_DisableOutputPort(pstIspDevChnPortId->DevId, pstIspDevChnPortId->ChnId, pstIspDevChnPortId->PortId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_AllocIQDataBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_AllocIQApiData_t *pstIspDataBuf = (MI_ISP_AllocIQApiData_t *)ptr;
    MI_U32 u32Size = pstIspDataBuf->u32Size;
    void *pVirAddr = NULL;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_AllocIQDataBuf(u32Size, &pVirAddr);
    pstIspDataBuf->pUserVirAddr = pVirAddr;

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_FreeIQDataBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_FreeIQApiData_t *pstIspFreeData = (MI_ISP_FreeIQApiData_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_FreeIQDataBuf(pstIspFreeData->pUserVirAddr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetIQApiData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t *pstSetIspData = (MI_ISP_IoctlIQApiData_t *)ptr;
    MI_U8 *pVirData = (MI_U8 *)pstSetIspData->pVirData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_SetIQApiData(&pstSetIspData->stIQApiDataHeader, pVirData);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetIQApiData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t *pstGetIspData = (MI_ISP_IoctlIQApiData_t *)ptr;
    void *pvirData = pstGetIspData->pVirData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_GetIQApiData(&pstGetIspData->stIQApiDataHeader, pvirData);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_CallBackRegister_t *pstCallBackParam = (MI_ISP_CallBackRegister_t *)ptr;
    MI_ISP_IMPL_CallBackParam_t stInternalCBParam;

    memset(&stInternalCBParam, 0, sizeof(MI_ISP_IMPL_CallBackParam_t));
    AUTO_LOCK(env, mutex);
    memcpy(&stInternalCBParam.stCallBackParam, &pstCallBackParam->stCBParam, sizeof(MI_ISP_CallBackParam_t));
    s32Ret = MI_ISP_IMPL_CallBackTaskRegister(pstCallBackParam->DevId, &stInternalCBParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CallBackTaskUnregister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_CallBackRegister_t *pstCallBackParam = (MI_ISP_CallBackRegister_t *)ptr;
    MI_ISP_IMPL_CallBackParam_t stInternalCBParam;

    memset(&stInternalCBParam, 0, sizeof(MI_ISP_IMPL_CallBackParam_t));
    AUTO_LOCK(env, mutex);
    memcpy(&stInternalCBParam.stCallBackParam, &pstCallBackParam->stCBParam, sizeof(MI_ISP_CallBackParam_t));
    s32Ret = MI_ISP_IMPL_CallBackTaskUnregister(pstCallBackParam->DevId, &stInternalCBParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SkipFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_SkipFrame_t *pstIspSkipFrame = (MI_ISP_SkipFrame_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_SkipFrame(pstIspSkipFrame->DevId, pstIspSkipFrame->ChnId, pstIspSkipFrame->u32SkipFrameNum);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_LoadPortZoomTable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_LoadZoomTable_t *pstLoadZoomtable = (MI_ISP_LoadZoomTable_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_LoadPortZoomTable(pstLoadZoomtable->DevId, pstLoadZoomtable->ChnId, pstLoadZoomtable->pVirTableAddr,
                                           pstLoadZoomtable->u32EntryNum);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StartPortZoom(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t *pstStartPortZoom = (MI_ISP_ZoomTableAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_StartPortZoom(pstStartPortZoom->DevId, pstStartPortZoom->ChnId, &pstStartPortZoom->stZoomAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StopPortZoom(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t *pstStopPortZoom = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_StopPortZoom(pstStopPortZoom->DevId, pstStopPortZoom->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetPortCurZoomAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t *pstGetZoomAttr = (MI_ISP_ZoomTableAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_ISP_IMPL_GetPortCurZoomAttr(pstGetZoomAttr->DevId, pstGetZoomAttr->ChnId, &pstGetZoomAttr->stZoomAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetOverlapAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_IoctlOverlapAttr_t *pstArg = (MI_ISP_IoctlOverlapAttr_t *)ptr;

    AUTO_LOCK(env, mutex);

    return MI_ISP_IMPL_SetOverlapAttr(pstArg->DevId, pstArg->ChnId, pstArg->eOverlap);
}

MI_S32 MI_ISP_IOCTL_GetOverlapAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_IoctlOverlapAttr_t *pstArg = (MI_ISP_IoctlOverlapAttr_t *)ptr;

    AUTO_LOCK(env, mutex);

    return MI_ISP_IMPL_GetOverlapAttr(pstArg->DevId, pstArg->ChnId, &pstArg->eOverlap);
}

MI_S32 MI_ISP_IOCTL_GetAllSubChnId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_IoctlAllSubChnId_t *pstArg = (MI_ISP_IoctlAllSubChnId_t *)ptr;

    AUTO_LOCK(env, mutex);

    return MI_ISP_IMPL_GetAllSubChnId(pstArg->DevId, pstArg->ChnId, &pstArg->u32SubChnNum, pstArg->au32SubChnId);
}

MI_S32 MI_ISP_IOCTL_GetSubChnId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_IoctlSubChnId_t *pstArg = (MI_ISP_IoctlSubChnId_t *)ptr;

    AUTO_LOCK(env, mutex);

    return MI_ISP_IMPL_GetSubChnId(pstArg->DevId, pstArg->ChnId, pstArg->u32SensorBindId, &pstArg->u32SubChnId);
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[E_MI_ISP_CMD_MAX] = {
    [E_MI_ISP_CMD_CREATE_DEVICE] = MI_ISP_IOCTL_CreateDevice,
    [E_MI_ISP_CMD_DESTROY_DEVICE] = MI_ISP_IOCTL_DestoryDevice,
    [E_MI_ISP_CMD_CREATE_CHANNEL] = MI_ISP_IOCTL_CreateChannel,
    [E_MI_ISP_CMD_DESTROY_CHANNEL] = MI_ISP_IOCTL_DestroyChannel,
    [E_MI_ISP_CMD_SET_INPUT_CROP] = MI_ISP_IOCTL_SetInputPortCrop,
    [E_MI_ISP_CMD_GET_INPUT_CROP] = MI_ISP_IOCTL_GetInputPortCrop,
    [E_MI_ISP_CMD_SET_CHANNEL_PARAM] = MI_ISP_IOCTL_SetChnParam,
    [E_MI_ISP_CMD_GET_CHANNEL_PARAM] = MI_ISP_IOCTL_GetChnParam,
    [E_MI_ISP_CMD_START_CHANNEL] = MI_ISP_IOCTL_StartChannel,
    [E_MI_ISP_CMD_STOP_CHANNEL] = MI_ISP_IOCTL_StopChannel,
    [E_MI_ISP_CMD_SET_OUTPUT_PARAM] = MI_ISP_IOCTL_SetOutputPortParam,
    [E_MI_ISP_CMD_GET_OUTPUT_PARAM] = MI_ISP_IOCTL_GetOutputPortParam,
    [E_MI_ISP_CMD_ENABLE_OUTPUT_PORT] = MI_ISP_IOCTL_EnableOutputPort,
    [E_MI_ISP_CMD_DISABLE_OUTPUT_PORT] = MI_ISP_IOCTL_DisableOutputPort,
    [E_MI_ISP_CMD_ALLOC_IQDATA_BUFF] = MI_ISP_IOCTL_AllocIQDataBuf,
    [E_MI_ISP_CMD_FREE_IQDATA_BUFF] = MI_ISP_IOCTL_FreeIQDataBuf,
    [E_MI_ISP_CMD_SET_IQAPI_DATA] = MI_ISP_IOCTL_SetIQApiData,
    [E_MI_ISP_CMD_GET_IQAPI_DATA] = MI_ISP_IOCTL_GetIQApiData,
    [E_MI_ISP_CMD_CALLBACK_REGISTER] = MI_ISP_IOCTL_CallBackTaskRegister,
    [E_MI_ISP_CMD_CALLBACK_UNREGISTER] = MI_ISP_IOCTL_CallBackTaskUnregister,
    [E_MI_ISP_CMD_SKIP_FRAME] = MI_ISP_IOCTL_SkipFrame,
    [E_MI_ISP_CMD_LOAD_PORT_ZOOMTABLE] = MI_ISP_IOCTL_LoadPortZoomTable,
    [E_MI_ISP_CMD_START_PORT_ZOOM] = MI_ISP_IOCTL_StartPortZoom,
    [E_MI_ISP_CMD_STOP_PORT_ZOOM] = MI_ISP_IOCTL_StopPortZoom,
    [E_MI_ISP_CMD_GET_CUR_ZOOMATTR] = MI_ISP_IOCTL_GetPortCurZoomAttr,
    [E_MI_ISP_CMD_SET_OVERLAP_ATTR] = MI_ISP_IOCTL_SetOverlapAttr,
    [E_MI_ISP_CMD_GET_OVERLAP_ATTR] = MI_ISP_IOCTL_GetOverlapAttr,
    [E_MI_ISP_CMD_GET_ALL_SUBCHNID] = MI_ISP_IOCTL_GetAllSubChnId,
    [E_MI_ISP_CMD_GET_SUBCHNID] = MI_ISP_IOCTL_GetSubChnId,
};

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "isp",
    .minor = 0,
    .ioctl_table = g_ioctlTable,
    .table_size = E_MI_ISP_CMD_MAX,
    .connected = MI_ISP_IOCTL_ProcessInit,
    .disconnected = MI_ISP_IOCTL_ProcessExit,
};

static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;
static char debug_file[256];
static char debug_func[256];
module_param(debug_level, uint, 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);

static struct proc_dir_entry *debug_level_file;
static struct proc_dir_entry *debug_file_file;
static struct proc_dir_entry *debug_func_file;
static struct proc_dir_entry *module_version_file;

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)
{
    const char *p;

    if (!debug_file[0])
        return FALSE;
    p = strrchr(str, '/');
    if (p)
        str = p + 1;
    return strstr(debug_file, str) ? TRUE : FALSE;
}

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)
{
    if (!debug_func[0])
        return FALSE;
    return strstr(debug_func, str) ? TRUE : FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < E_MI_ISP_CMD_MAX)
        return g_ioctlTable[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_isp", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_isp version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181456");
    MI_ISP_IOCTL_Insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit EXTRA_MODULE_NAME__module_exit(void)
{
    remove_proc_subtree(EXTRA_MODULE_NAME__midevice.name, NULL);
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(EXTRA_MODULE_NAME__module_init);
module_exit(EXTRA_MODULE_NAME__module_exit);

static ssize_t ispproc_file_write(struct file *filp, const char *buf, size_t size, loff_t *off)
{
    char cmd[32];
    char *kbuf;
    char param[4][128];

    memset(param, 0, sizeof(param));
    kbuf = vmalloc(size);
    if (copy_from_user(kbuf, buf, size))
    {
        MI_COMMON_Print("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(kbuf);
        return 0;
    }

    sscanf(kbuf, "%s %s %s %s %s", cmd, param[0], param[1], param[2], param[3]);
    vfree(kbuf);

    return size;
}

static ssize_t MI_ISP_IOCTL_ProcFileRead(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static int MI_ISP_IOCTL_ProcFileOpen(struct inode *inode, struct file *fp)
{
    return 0;
}

static const struct file_operations ISPPROC_FOPS = {
    .owner = THIS_MODULE,
    .open = MI_ISP_IOCTL_ProcFileOpen,
    .read = MI_ISP_IOCTL_ProcFileRead,
    .write = ispproc_file_write,
};

static inline void MI_ISP_IOCTL_Insmod(const char *name)
{
    struct proc_dir_entry *ispprocDir;

    ispprocDir = proc_mkdir(name, NULL);
    proc_create("isp_debug", 0644, ispprocDir, &ISPPROC_FOPS);
    MI_COMMON_Print("module [%s] init\n", name);
}

static void MI_ISP_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_ISP_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void MI_ISP_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_ISP_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}
