#define MI_MODULE_NAME "vif"

#include "mi_common_datatype.h"
#include "mi_sys.h"
#include "mi_vif_datatype.h"
#include "vif_ioctl.h"
#include "mi_sys_env.h"
#include "mi_syscall.h"

#define MI_VIF_CREATE_DEV_GROUP      _IOW('i', 0, MI_VIF_GroupDevAttr_t)
#define MI_VIF_DESTROY_DEV_GROUP     _IOW('i', 1, MI_VIF_DestroyGroup_t)
#define MI_VIF_GET_DEV_GROUP_ATTR    _IOWR('i', 2, MI_VIF_GroupDevAttr_t)
#define MI_VIF_SET_DEV_ATTR          _IOW('i', 4, MI_VIF_SetDevAttr_t)
#define MI_VIF_GET_DEV_ATTR          _IOWR('i', 5, MI_VIF_GetDevAttr_t)
#define MI_VIF_ENABLE_DEV            _IOW('i', 6, MI_VIF_EnableDev_t)
#define MI_VIF_DISABLE_DEV           _IOW('i', 7, MI_VIF_DisableDev_t)
#define MI_VIF_GET_DEV_STATUS        _IOWR('i', 8, MI_VIF_GetDevStatus_t)
#define MI_VIF_SET_OUTPUT_PORT_ATTR  _IOW('i', 9, MI_VIF_IoctlOutputPortAttr_t)
#define MI_VIF_GET_OUTPUT_PORT_ATTR  _IOWR('i', 10, MI_VIF_IoctlOutputPortAttr_t)
#define MI_VIF_ENABLE_OUTPUT_PORT    _IOW('i', 11, MI_VIF_DevPort_t)
#define MI_VIF_DISABLE_OUTPUT_PORT   _IOW('i', 12, MI_VIF_DevPort_t)
#define MI_VIF_QUERY                 _IOWR('i', 13, MI_VIF_Query_t)
#define MI_VIF_SET_DEV_GROUP_ATTR    _IOW('i', 3, MI_VIF_GroupDevAttr_t)
#define MI_VIF_CUST_FUNCTION         _IOWR('i', 14, MI_VIF_CustFunc_t)

MI_MODULE_DEFINE()

static MI_U16 u16GroupCount;

static void _MI_VIF_FixGroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr)
{
    switch (pstGroupAttr->eHDRType)
    {
        case E_MI_VIF_HDR_TYPE_OFF:
            break;
        case E_MI_VIF_HDR_TYPE_DOL:
        case E_MI_VIF_HDR_TYPE_COMP:
        case E_MI_VIF_HDR_TYPE_LI:
        case E_MI_VIF_HDR_TYPE_DCG:
            pstGroupAttr->eHDRFusionTpye = E_MI_VIF_HDR_FUSION_TYPE_NONE;
            break;
        default:
            if (pstGroupAttr->eHDRFusionTpye == E_MI_VIF_HDR_FUSION_TYPE_2T1)
            {
                pstGroupAttr->u8HDRExposureMask = E_MI_VIF_HDR_EXPOSURE_TYPE_SHORT | E_MI_VIF_HDR_EXPOSURE_TYPE_LONG;
            }
            else if (pstGroupAttr->eHDRFusionTpye == E_MI_VIF_HDR_FUSION_TYPE_3T1)
            {
                pstGroupAttr->u8HDRExposureMask = E_MI_VIF_HDR_EXPOSURE_TYPE_SHORT | E_MI_VIF_HDR_EXPOSURE_TYPE_MEDIUM
                                                  | E_MI_VIF_HDR_EXPOSURE_TYPE_LONG;
            }
            break;
    }
}

MI_S32 MI_VIF_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t stCreateDevGroup;

    stCreateDevGroup.GroupId = GroupId;
    stCreateDevGroup.stGroupAttr = *pstGroupAttr;
    _MI_VIF_FixGroupAttr(&stCreateDevGroup.stGroupAttr);
    s32Ret = MI_SYSCALL(0, MI_VIF_CREATE_DEV_GROUP, &stCreateDevGroup);
    if (s32Ret == MI_SUCCESS)
    {
        u16GroupCount++;
    }
    return s32Ret;
}

MI_S32 MI_VIF_SetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_GroupDevAttr_t stSetDevGroupAttr;

    stSetDevGroupAttr.GroupId = GroupId;
    stSetDevGroupAttr.stGroupAttr = *pstGroupAttr;
    if (pstGroupAttr->eHDRType != E_MI_VIF_HDR_TYPE_OFF
        && (pstGroupAttr->eHDRFusionTpye == E_MI_VIF_HDR_FUSION_TYPE_NONE
            || pstGroupAttr->eHDRFusionTpye == E_MI_VIF_HDR_FUSION_TYPE_2T1))
    {
        stSetDevGroupAttr.stGroupAttr.eHDRFusionTpye    = E_MI_VIF_HDR_FUSION_TYPE_2T1;
        stSetDevGroupAttr.stGroupAttr.u8HDRExposureMask = E_MI_VIF_HDR_EXPOSURE_TYPE_SHORT | E_MI_VIF_HDR_EXPOSURE_TYPE_LONG;
    }
    return MI_SYSCALL(0, MI_VIF_SET_DEV_GROUP_ATTR, &stSetDevGroupAttr);
}

MI_S32 MI_VIF_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret;
    MI_VIF_DestroyGroup_t stDestroyGroup;

    stDestroyGroup.GroupId = GroupId;
    s32Ret = MI_SYSCALL(0, MI_VIF_DESTROY_DEV_GROUP, &stDestroyGroup);
    if (s32Ret == MI_SUCCESS)
    {
        u16GroupCount--;
    }
    if (u16GroupCount == 0)
    {
        MI_S32 s32CloseRet = MI_SYSCALL_CLOSE();

        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = s32CloseRet;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t stGetDevGroupAttr;

    memset(&stGetDevGroupAttr.stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    stGetDevGroupAttr.GroupId = GroupId;
    s32Ret = MI_SYSCALL(0, MI_VIF_GET_DEV_GROUP_ATTR, &stGetDevGroupAttr);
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
    stSetDevAttr.stDevAttr = *pstDevAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(u32VifDev), MI_VIF_SET_DEV_ATTR, &stSetDevAttr);
    return s32Ret;
}

MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t stGetDevAttr;

    memset(&stGetDevAttr.stDevAttr, 0, sizeof(MI_VIF_DevAttr_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(u32VifDev), MI_VIF_GET_DEV_ATTR, &stGetDevAttr);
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
    s32Ret = MI_SYSCALL(MI_SOC_ID(u32VifDev), MI_VIF_ENABLE_DEV, &stEnableDev);
    return s32Ret;
}

MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t stDisableDev;

    stDisableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(u32VifDev), MI_VIF_DISABLE_DEV, &stDisableDev);
    return s32Ret;
}

MI_S32 MI_VIF_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t stDev2SnrPad;

    memcpy(&stDev2SnrPad.pstVifDevStatus, pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    stDev2SnrPad.u32Vifdev = u32Vifdev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(u32Vifdev), MI_VIF_GET_DEV_STATUS, &stDev2SnrPad);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVifDevStatus, &stDev2SnrPad.pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t stSetOutputPortAttr;

    stSetOutputPortAttr.u32VifDev = DevId;
    stSetOutputPortAttr.u32PortId = PortId;
    stSetOutputPortAttr.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VIF_SET_OUTPUT_PORT_ATTR, &stSetOutputPortAttr);
    return s32Ret;
}

MI_S32 MI_VIF_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr.stAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    stGetOutputPortAttr.u32VifDev = DevId;
    stGetOutputPortAttr.u32PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VIF_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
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
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VIF_ENABLE_OUTPUT_PORT, &stEnableChnPort);
    return s32Ret;
}

MI_S32 MI_VIF_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t stDisableChnPort;

    stDisableChnPort.u32VifDev = DevId;
    stDisableChnPort.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VIF_DISABLE_OUTPUT_PORT, &stDisableChnPort);
    return s32Ret;
}

MI_S32 MI_VIF_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t stQuery;

    memset(&stQuery.stStat, 0, sizeof(MI_VIF_DevPortStat_t));
    stQuery.u32VifDev = DevId;
    stQuery.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VIF_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStat, &stQuery.stStat, sizeof(MI_VIF_DevPortStat_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_CallBackTask_Register(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam)
{
    printf("[%s] kernel mode support\n", __FUNCTION__);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_CallBackTask_UnRegister(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam)
{
    printf("[%s] kernel mode support\n", __FUNCTION__);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_CustFunction(MI_VIF_DEV u32VifDev, MI_VIF_CustCmd_e eCmdId, MI_U32 u32DataSize, void *pCustData)
{
    MI_S32            s32Ret;
    MI_VIF_CustFunc_t stCustFunc;
    MI_SYS_RunEnv_e   eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
    {
        return MI_ERR_VIF_BUSY;
    }

    memset(&stCustFunc, 0, sizeof(stCustFunc));
    stCustFunc.u32VifDev = u32VifDev;
    stCustFunc.eCmdId    = eCmdId;
    if (eRunEnv <= E_MI_SYS_RUN_ON_RTOS_SIDE)
    {
        MI_PHY phyAddr         = 0;
        void * pAddr           = NULL;
        MI_U32 u32AlignDataSize = MI_CACHE_ALIGN(u32DataSize);

        if (MI_SYS_MMA_Alloc(0, NULL, u32AlignDataSize, &phyAddr) != MI_SUCCESS)
        {
            return MI_ERR_VIF_NOMEM;
        }
        if (MI_SYS_Mmap(phyAddr, u32AlignDataSize, &pAddr, TRUE) != MI_SUCCESS)
        {
            MI_SYS_MMA_Free(0, phyAddr);
            return MI_ERR_VIF_NOMEM;
        }
        memcpy(pAddr, pCustData, u32DataSize);
        MI_SYS_FlushInvCache(pAddr, u32AlignDataSize);
        stCustFunc.u32DataSize = u32AlignDataSize;
        stCustFunc.pCustData   = (void *)(unsigned long)phyAddr;
        s32Ret                 = MI_SYSCALL(MI_SOC_ID(u32VifDev), MI_VIF_CUST_FUNCTION, &stCustFunc);
        MI_SYS_Munmap(pAddr, u32AlignDataSize);
        MI_SYS_MMA_Free(0, phyAddr);
        return s32Ret;
    }

    stCustFunc.u32DataSize = u32DataSize;
    stCustFunc.pCustData   = pCustData;
    return MI_SYSCALL(MI_SOC_ID(u32VifDev), MI_VIF_CUST_FUNCTION, &stCustFunc);
}
