#include <stdio.h>

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_general.h"

MI_ISP_API_AGENT_FP g_fpGetIspApiData[2][16];
MI_ISP_API_AGENT_FP g_fpSetIspApiData[2][16];

MI_S32 MI_ISP_RegisterIspApiAgent(MI_U32 Dev, MI_U32 Channel, MI_ISP_API_AGENT_FP fpApiSet,
                                  MI_ISP_API_AGENT_FP fpApiGet)
{
    if (Channel < 16 && Dev < 2)
    {
        g_fpSetIspApiData[Dev][Channel] = fpApiSet;
        g_fpGetIspApiData[Dev][Channel] = fpApiGet;
        return 0;
    }

    printf("[%s] error , Channel %d out of range.\n", __FUNCTION__, Channel);
    return 6;
}

MI_S32 MI_ISP_GENERAL_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16
        && g_fpSetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel])
    {
        s32Ret = g_fpSetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel](pstIspDataHeader,
                                                                                             pVirData);
        if (s32Ret != MI_ERR_ISP_NOT_SUPPORT)
            return s32Ret;
    }

    return MI_ISP_SetIQApiData(pstIspDataHeader, pVirData);
}

MI_S32 MI_ISP_GENERAL_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16
        && g_fpGetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel])
    {
        s32Ret = g_fpGetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel](pstIspDataHeader,
                                                                                             pVirData);
        if (s32Ret != MI_ERR_ISP_NOT_SUPPORT)
            return s32Ret;
    }

    return MI_ISP_GetIQApiData(pstIspDataHeader, pVirData);
}
