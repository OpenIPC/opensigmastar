#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sensor_datatype.h"
#include "sensor_ioctl.h"
#include "mi_module.h"
#include "mi_print.h"
#include "mi_sensor_impl.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_SNR_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_Enable_t *pstSnrPadId = (MI_SNR_Enable_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSnrPadId->eSnrPadId;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_Enable(ePadId);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_Disable_t *pstSnrPadId = (MI_SNR_Disable_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSnrPadId->eSnrPadId;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_Disable(ePadId);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetPadInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetPadInfo_t *pstSnrGetPadInfo = (MI_SNR_GetPadInfo_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSnrGetPadInfo->eSnrPadId;
    MI_SNR_PADInfo_t *pstPadInfo = &pstSnrGetPadInfo->stPadInfo;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetPadInfo(ePadId, pstPadInfo);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetPlaneInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetPlaneInfo_t *pstSnrGetPlaneInfo = (MI_SNR_GetPlaneInfo_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSnrGetPlaneInfo->eSnrPadId;
    MI_U32 u32PlaneId = pstSnrGetPlaneInfo->u32PlaneId;
    MI_SNR_PlaneInfo_t *pstPlaneInfo = &pstSnrGetPlaneInfo->stPlaneInfo;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetPlaneInfo(ePadId, u32PlaneId, pstPlaneInfo);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetFps_t *pstSnrGetfps = (MI_SNR_GetFps_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSnrGetfps->eSnrPadId;
    MI_U32 *pu32fps = &pstSnrGetfps->u32Fps;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetFps(ePadId, pu32fps);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_SetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_SetFps_t *pstSnrSetfps = (MI_SNR_SetFps_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSnrSetfps->eSnrPadId;
    MI_U32 u32fps = pstSnrSetfps->u32Fps;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_SetFps(ePadId, u32fps);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetBT656SrcType(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetBT656SrcType_t *pstGetBT656SrcType = (MI_SNR_GetBT656SrcType_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstGetBT656SrcType->eSnrPadId;
    MI_U32 u32PlaneId = pstGetBT656SrcType->u32PlaneId;
    MI_SNR_Anadec_SrcType_e *pstSrcType = &pstGetBT656SrcType->stSrcType;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetBT656SrcType(ePadId, u32PlaneId, pstSrcType);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_QueryResCount(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_QueryResCount_t *pstQueryResCount = (MI_SNR_QueryResCount_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstQueryResCount->eSnrPadId;
    MI_U32 *pu32ResCount = &pstQueryResCount->u32ResCount;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_QueryResCount(ePadId, pu32ResCount);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetRes_t *pstGetRes = (MI_SNR_GetRes_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstGetRes->eSnrPadId;
    MI_U8 u8ResIndex = pstGetRes->u8ResIndex;
    MI_SNR_Res_t *pstRes = &pstGetRes->stSnrRes;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetRes(ePadId, u8ResIndex, pstRes);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetCurRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetCurRes_t *pstGetCurRes = (MI_SNR_GetCurRes_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstGetCurRes->eSnrPadId;
    MI_U8 *pu8CurResIndex = &pstGetCurRes->u8ResIndex;
    MI_SNR_Res_t *pstCurRes = &pstGetCurRes->stSnrRes;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetCurRes(ePadId, pu8CurResIndex, pstCurRes);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_SetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_SetRes_t *pstSetRes = (MI_SNR_SetRes_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSetRes->eSnrPadId;
    MI_U8 u8SetResIndex = pstSetRes->u8ResIndex;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_SetRes(ePadId, u8SetResIndex);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_SetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_SetOrien_t *pstSetOrien = (MI_SNR_SetOrien_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSetOrien->eSnrPadId;
    MI_BOOL bMirror = pstSetOrien->bMirror;
    MI_BOOL bFlip = pstSetOrien->bFlip;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_SetOrien(ePadId, bMirror, bFlip);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetOrien_t *pstSetOrien = (MI_SNR_GetOrien_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstSetOrien->eSnrPadId;
    MI_BOOL *pbMirror = &pstSetOrien->bMirror;
    MI_BOOL *pbFlip = &pstSetOrien->bFlip;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetOrien(ePadId, pbMirror, pbFlip);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_SetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_SetPlaneMode_t *pstPlaneMode = (MI_SNR_SetPlaneMode_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstPlaneMode->eSnrPadId;
    MI_BOOL bEnable = pstPlaneMode->bEnable;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_SetPlaneMode(ePadId, bEnable);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_GetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_GetPlaneMode_t *pstPlaneMode = (MI_SNR_GetPlaneMode_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstPlaneMode->eSnrPadId;
    MI_BOOL *pbmode = &pstPlaneMode->bEnable;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_GetPlaneMode(ePadId, pbmode);
    return s32Ret;
}

static MI_S32 MI_SNR_IOCTL_CustFunction(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SNR_CustFunc_t *pstCustFunc = (MI_SNR_CustFunc_t *)ptr;
    MI_SNR_PAD_ID_e ePadId = pstCustFunc->eSnrPadId;
    MI_U32 u32CmdId = pstCustFunc->u32CmdId;
    MI_U32 u32DataSize = pstCustFunc->u32DataSize;
    void *pCustData = pstCustFunc->pCustData;
    MI_SNR_CUST_DIR_e eDir = pstCustFunc->eDir;

    AUTO_LOCK(env, mutex);
    if ((MI_U32)ePadId >= E_MI_SNR_PAD_ID_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    s32Ret = MI_SNR_IMPL_CustFunction(ePadId, u32CmdId, u32DataSize, pCustData, eDir);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[] = {
    MI_SNR_IOCTL_Enable,
    MI_SNR_IOCTL_Disable,
    MI_SNR_IOCTL_GetPadInfo,
    MI_SNR_IOCTL_GetPlaneInfo,
    MI_SNR_IOCTL_GetFps,
    MI_SNR_IOCTL_SetFps,
    MI_SNR_IOCTL_GetBT656SrcType,
    MI_SNR_IOCTL_QueryResCount,
    MI_SNR_IOCTL_GetRes,
    MI_SNR_IOCTL_GetCurRes,
    MI_SNR_IOCTL_SetRes,
    MI_SNR_IOCTL_SetOrien,
    MI_SNR_IOCTL_GetOrien,
    MI_SNR_IOCTL_SetPlaneMode,
    MI_SNR_IOCTL_GetPlaneMode,
    MI_SNR_IOCTL_CustFunction,
};

#define MI_SNR_IOCTL_NUM (sizeof(g_ioctlTable) / sizeof(g_ioctlTable[0]))

static void mi_sensor_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_sensor_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SNR_IMPL_Init();
}

static void mi_sensor_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SNR_IMPL_DeInit();
}

MI_MODULE_DECLARE(sensor, "20220607095135", g_ioctlTable, MI_SNR_IOCTL_NUM, mi_sensor_insmod, mi_sensor_process_init, mi_sensor_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
