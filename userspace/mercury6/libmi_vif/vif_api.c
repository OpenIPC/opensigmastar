#define MI_MODULE_NAME "vif"

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "vif_ioctl.h"

static int _MI_WRAPPER_DEVICE_Open(void)
{
    if (stDeviceAttr.midev_fd == -1 || stDeviceAttr.mipid != getpid())
    {
        int flags;

        stDeviceAttr.midev_fd = open(MI_DEVICE_OPEN_PATH, O_RDWR);
        stDeviceAttr.mipid = getpid();
        flags = fcntl(stDeviceAttr.midev_fd, F_GETFD);
        fcntl(stDeviceAttr.midev_fd, F_SETFD, flags | FD_CLOEXEC);
    }
    if (stDeviceAttr.midev_fd < 0)
        printf("[%s] failed to open %s!(%s)\n", MI_MODULE_NAME, MI_DEVICE_SHOW_PATH, strerror(errno));

    return stDeviceAttr.midev_fd;
}

static MI_VIF_Ioctl_ModuleAttr_t g_stVifModuleinfo;

MI_S32 MI_VIF_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t stGroupDevAttr;

    stGroupDevAttr.GroupId = GroupId;
    memcpy(&stGroupDevAttr.stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_CREATE_DEV_GROUP, &stGroupDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        g_stVifModuleinfo.u16GroupUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CreateDevGroupExt(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GroupExtAttr_t *pstGroupOptionExtAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevExtAttr_t stGroupDevExtAttr;

    stGroupDevExtAttr.GroupId = GroupId;
    memcpy(&stGroupDevExtAttr.stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    memcpy(&stGroupDevExtAttr.stGroupExtAttr, pstGroupOptionExtAttr, sizeof(MI_VIF_GroupExtAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_CREATE_DEV_GROUP_EXT, &stGroupDevExtAttr);
    if (s32Ret == MI_SUCCESS)
    {
        g_stVifModuleinfo.u16GroupUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_VIF_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret;
    MI_VIF_DestroyGroup_t stDestroyGroup;

    stDestroyGroup.GroupId = GroupId;
    s32Ret = MI_SYSCALL(MI_VIF_DESTROY_DEV_GROUP, &stDestroyGroup);
    if (s32Ret == MI_SUCCESS)
    {
        g_stVifModuleinfo.u16GroupUseCnt--;
    }

    if (g_stVifModuleinfo.u16GroupUseCnt == 0)
    {
        s32Ret = MI_SYSCALL_CLOSE();
    }

    return s32Ret;
}

MI_S32 MI_VIF_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t stGetDevGroupAttr;

    memset(&stGetDevGroupAttr.stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    stGetDevGroupAttr.GroupId = GroupId;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_GROUP_ATTR, &stGetDevGroupAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstGroupAttr, &stGetDevGroupAttr.stGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_SetDevAttr_t stSetDevAttr;

    stSetDevAttr.u32VifDev = u32VifDev;
    memcpy(&stSetDevAttr.stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_SET_DEV_ATTR, &stSetDevAttr);

    return s32Ret;
}

MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t stGetDevAttr;

    memset(&stGetDevAttr.stDevAttr, 0, sizeof(MI_VIF_DevAttr_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_ATTR, &stGetDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstDevAttr, &stGetDevAttr.stDevAttr, sizeof(MI_VIF_DevAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_EnableDev_t stEnableDev;

    stEnableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_ENABLE_DEV, &stEnableDev);

    return s32Ret;
}

MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t stDisableDev;

    stDisableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_DISABLE_DEV, &stDisableDev);

    return s32Ret;
}

MI_S32 MI_VIF_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t stDev2SnrPad;

    memcpy(&stDev2SnrPad.pstVifDevStatus, pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    stDev2SnrPad.u32Vifdev = u32Vifdev;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_STATUS, &stDev2SnrPad);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVifDevStatus, &stDev2SnrPad.pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    }

    return s32Ret;
}

MI_S32 MI_VIF_ConfigDevAnadecAttr(MI_VIF_DEV DevId, MI_VIF_Anadec_SrcAttr_t *pstDevAnadecAttr)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t stSetOutputPortAttr;

    stSetOutputPortAttr.u32VifDev = DevId;
    stSetOutputPortAttr.u32PortId = PortId;
    memcpy(&stSetOutputPortAttr.stAttr, pstAttr, sizeof(MI_VIF_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_SET_OUTPUT_PORT_ATTR, &stSetOutputPortAttr);

    return s32Ret;
}

MI_S32 MI_VIF_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr.stAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    stGetOutputPortAttr.u32VifDev = DevId;
    stGetOutputPortAttr.u32PortId = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetOutputPortAttr.stAttr, sizeof(MI_VIF_OutputPortAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VIF_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t stEnableChnPort;

    stEnableChnPort.u32VifDev = DevId;
    stEnableChnPort.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_ENABLE_OUTPUT_PORT, &stEnableChnPort);

    return s32Ret;
}

MI_S32 MI_VIF_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t stDisableChnPort;

    stDisableChnPort.u32VifDev = DevId;
    stDisableChnPort.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_DISABLE_OUTPUT_PORT, &stDisableChnPort);

    return s32Ret;
}

MI_S32 MI_VIF_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t stQuery;

    memset(&stQuery.stStat, 0, sizeof(MI_VIF_DevPortStat_t));
    stQuery.u32VifDev = DevId;
    stQuery.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStat, &stQuery.stStat, sizeof(MI_VIF_DevPortStat_t));
    }

    return s32Ret;
}

MI_S32 MI_VIF_CallBackTask_Register(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    printf("[%s] kernel mode support\n", __FUNCTION__);

    return s32Ret;
}

MI_S32 MI_VIF_CallBackTask_UnRegister(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    printf("[%s] kernel mode support\n", __FUNCTION__);

    return s32Ret;
}
