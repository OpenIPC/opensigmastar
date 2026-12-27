#include "isp_api_ioctl.h"
#include "mi_sys_env.h"
#include "cus3a_os.h"
#include "mi_isp_cus3a_api.h"
#include "isp_cus3a_if.h"
#include "isp_sgs3a_ext.h"

int CUS3A_EnableUserspaceAE(u32 nDev, u32 nCh, u8 bEn);
int CUS3A_EnableUserspaceAWB(u32 nDev, u32 nCh, u8 bEn);
int CUS3A_EnableUserspaceAF(u32 nDev, u32 nCh, u8 bEn);

#define MI_ISP_CUS3A_ALGO_NUM  4
#define MI_ISP_CUS3A_WAIT_TIME 1000

static u8 g_bIspUnbindCus3aStatus;

MI_S32 MI_ISP_UnbindUserspace3A(MI_U8 bUnbindEn)
{
    g_bIspUnbindCus3aStatus = bUnbindEn;

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_EnableKernel3A(MI_U32 Dev, MI_U32 Channel, MI_BOOL bEnable)
{
    MI_ISP_IoctlCus3AChEn_t tChEn = {0};

    tChEn.DevId = Dev;
    tChEn.ChnId = Channel;
    tChEn.bEn   = bEnable;
    MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_ENABLE_AE, &tChEn);
    MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_ENABLE_AWB, &tChEn);

    return MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_ENABLE_AF, &tChEn);
}

MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_S32                      s32Ret         = MI_SUCCESS;
    MI_SYS_RunEnv_e             eRunEnv        = E_MI_SYS_RUN_ENV_INVALID;
    MI_ISP_IoctlCus3ACondWait_t tCus3ACondWait = {0};
    MI_U32                      u32AlgoType;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    printf("[%s][Dev%d][Ch%d] BindCus3a=%d\n", __FUNCTION__, Dev, Channel, g_bIspUnbindCus3aStatus);
    if (g_bIspUnbindCus3aStatus == 1)
        return MI_SUCCESS;

    if (eRunEnv == E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
    {
        MI_ISP_RegisterIspApiAgent(Dev, Channel, (MI_ISP_API_AGENT_FP)Cus3A_SetIspApiData,
                                   (MI_ISP_API_AGENT_FP)Cus3A_GetIspApiData);
        CUS3A_EnableUserspaceAE(Dev, Channel, 1);
        CUS3A_EnableUserspaceAWB(Dev, Channel, 1);
        CUS3A_EnableUserspaceAF(Dev, Channel, 1);
        return MI_ERR_ISP_BUSY;
    }

    tCus3ACondWait.DevId       = Dev;
    tCus3ACondWait.ChnId       = Channel;
    tCus3ACondWait.u32TimeWait = MI_ISP_CUS3A_WAIT_TIME;
    _MI_ISP_EnableKernel3A(Dev, Channel, TRUE);
    for (u32AlgoType = 0; u32AlgoType < MI_ISP_CUS3A_ALGO_NUM; u32AlgoType++)
    {
        tCus3ACondWait.u32AlgoType = u32AlgoType;
        MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_COND_ENABLE, &tCus3ACondWait);
    }

    tCus3ACondWait.bEnable = TRUE;
    for (u32AlgoType = 0; u32AlgoType < MI_ISP_CUS3A_ALGO_NUM; u32AlgoType++)
    {
        tCus3ACondWait.u32AlgoType = u32AlgoType;
        MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_COND_ARM, &tCus3ACondWait);
    }

    for (u32AlgoType = 0; u32AlgoType < MI_ISP_CUS3A_ALGO_NUM; u32AlgoType++)
    {
        tCus3ACondWait.u32AlgoType = u32AlgoType;
        s32Ret                     = MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_COND_WAIT, &tCus3ACondWait);
        if (s32Ret < 0)
            printf("[%s][Dev%d][Ch%d] wait type:%u event TIMEOUT!!!\n", __FUNCTION__, Dev, Channel, u32AlgoType);
        else
            printf("[%s][Dev%d][Ch%d] wait type:%u event pass\n", __FUNCTION__, Dev, Channel, u32AlgoType);
    }

    return s32Ret;
}

MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    printf("[%s][Dev%d][Ch%d] UnbindCus3a=%d\n", __FUNCTION__, Dev, Channel, g_bIspUnbindCus3aStatus);
    if (g_bIspUnbindCus3aStatus == 1)
        return MI_SUCCESS;

    if (eRunEnv == E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
    {
        CUS3A_EnableUserspaceAE(Dev, Channel, 0);
        CUS3A_EnableUserspaceAWB(Dev, Channel, 0);
        CUS3A_EnableUserspaceAF(Dev, Channel, 0);
        MI_ISP_RegisterIspApiAgent(Dev, Channel, NULL, NULL);
        return MI_ERR_ISP_BUSY;
    }

    return _MI_ISP_EnableKernel3A(Dev, Channel, FALSE);
}
