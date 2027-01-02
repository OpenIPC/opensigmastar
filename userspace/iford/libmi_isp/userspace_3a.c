#define MI_MODULE_NAME "isp"

#include <stdio.h>

#include "mi_common_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_syscall.h"
#include "mi_sys_env.h"
#include "isp_cus3a_if.h"
#include "isp_cmd.h"

#define MI_ISP_CUS3A_ALGO_NUM  3
#define MI_ISP_CUS3A_WAIT_TIME 1000

MI_MODULE_DEFINE()

static MI_U8 gbIspUnbindCus3aStatus;

MI_S32 MI_ISP_UnbindUserspace3A(MI_U8 bUnbindEn)
{
    gbIspUnbindCus3aStatus = bUnbindEn;

    return 0;
}

/* Switch the three algorithms on and wait until each has run once. */
static MI_S32 _MI_ISP_EnableRtos3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;
    MI_ISP_IoctlCus3AChEn_t stEnable = {Dev, Channel, TRUE};
    MI_ISP_IoctlCus3ACondWait_t stWait = {Dev, Channel, 0, FALSE, MI_ISP_CUS3A_WAIT_TIME};

    MI_SYSCALL(0, MI_ISP_CUS3A_ENABLE_AE, &stEnable);
    MI_SYSCALL(0, MI_ISP_CUS3A_ENABLE_AWB, &stEnable);
    MI_SYSCALL(0, MI_ISP_CUS3A_ENABLE_AF, &stEnable);
    for (i = 0; i < MI_ISP_CUS3A_ALGO_NUM; i++)
    {
        stWait.u32AlgoType = i;
        MI_SYSCALL(0, MI_ISP_CUS3A_COND_ENABLE, &stWait);
    }
    stWait.bEnable = TRUE;
    for (i = 0; i < MI_ISP_CUS3A_ALGO_NUM; i++)
    {
        stWait.u32AlgoType = i;
        MI_SYSCALL(0, MI_ISP_CUS3A_COND_ARM, &stWait);
    }
    for (i = 0; i < MI_ISP_CUS3A_ALGO_NUM; i++)
    {
        stWait.u32AlgoType = i;
        s32Ret = MI_SYSCALL(0, MI_ISP_CUS3A_COND_WAIT, &stWait);
        if (s32Ret < 0)
            printf("[%s][Dev%d][Ch%d] wait type:%u event TIMEOUT!!!\n", "MI_ISP_EnableUserspace3A", Dev, Channel, i);
        else
            printf("[%s][Dev%d][Ch%d] wait type:%u event pass\n", "MI_ISP_EnableUserspace3A", Dev, Channel, i);
    }

    return s32Ret;
}

/* On Linux alone both functions answer MI_ERR_ISP_BUSY although they do their work. */
MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    printf("[%s][Dev%d][Ch%d] UnbindCus3a=%d\n", __FUNCTION__, Dev, Channel, gbIspUnbindCus3aStatus);
    if (gbIspUnbindCus3aStatus == 1)
        return MI_SUCCESS;
    if (eRunEnv != E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
        return _MI_ISP_EnableRtos3A(Dev, Channel);

    MI_ISP_RegisterIspApiAgent(Dev, Channel, Cus3A_SetIspApiData, Cus3A_GetIspApiData);
    CUS3A_EnableUserspaceAE(Dev, Channel, 1);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 1);
    CUS3A_EnableUserspaceAF(Dev, Channel, 1);

    return MI_ERR_ISP_BUSY;
}

MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    printf("[%s][Dev%d][Ch%d] UnbindCus3a=%d\n", __FUNCTION__, Dev, Channel, gbIspUnbindCus3aStatus);
    if (gbIspUnbindCus3aStatus == 1)
        return MI_SUCCESS;
    if (eRunEnv != E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
    {
        MI_ISP_IoctlCus3AChEn_t stEnable = {Dev, Channel, FALSE};

        MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_ENABLE_AE, &stEnable);
        MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_ENABLE_AWB, &stEnable);

        return MI_SYSCALL(MI_SOC_ID(Dev), MI_ISP_CUS3A_ENABLE_AF, &stEnable);
    }

    CUS3A_EnableUserspaceAE(Dev, Channel, 0);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 0);
    CUS3A_EnableUserspaceAF(Dev, Channel, 0);
    MI_ISP_RegisterIspApiAgent(Dev, Channel, NULL, NULL);

    return MI_ERR_ISP_BUSY;
}
