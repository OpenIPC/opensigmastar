#ifndef _MI_ISP_GENERAL_H_
#define _MI_ISP_GENERAL_H_

#include "cam_os_wrapper.h"
#include "mi_common.h"
#include "mi_common_macro.h"
#include "mi_isp.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_sys.h"

#ifdef CAM_OS_LINUX_USER
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif

#define MI_ISP_MSG(fmt, args...) CamOsPrintf(fmt, ##args)
#define MI_ISP_EMSG(fmt, args...) CamOsPrintf(fmt, ##args)
#define MI_ISP_DMSG(args...) do { } while (0)
#define MI_ISP_VMSG(args...) do { } while (0)
#define MI_ISP_CALLOC CamOsMemCalloc
#define MI_ISP_FREE CamOsMemRelease

#define MI_ISP_API_HEADER(name, dev, chn, id, len) \
    MI_ISP_IQApiHeader_t name;                     \
    name.u32HeadSize = sizeof(name);               \
    name.u32DataLen = (len);                       \
    name.u32CtrlID = (id);                         \
    name.u32DevId = (dev);                         \
    name.u32Channel = (chn);                       \
    name.s32Ret = 0

#define MI_GETAPI(DevId, Channel, APIFuncID, PARAM_t, PtrData)                              \
    MI_ISP_API_HEADER(stIspApiHeader, DevId, Channel, APIFuncID, sizeof(PARAM_t));          \
    MI_S32 s32Ret = MI_ISP_GENERAL_GetIspApiData(&stIspApiHeader, PtrData);                 \
    return s32Ret;

#define MI_SETAPI(DevId, Channel, APIFuncID, PARAM_t, PtrData)                              \
    MI_ISP_API_HEADER(stIspApiHeader, DevId, Channel, APIFuncID, sizeof(PARAM_t));          \
    MI_S32 s32Ret = MI_ISP_GENERAL_SetIspApiData(&stIspApiHeader, PtrData);                 \
    return s32Ret;

#define MI_CALI_SETAPI(DevId, Channel, APIFuncID, PARAM_t, DataSize, PtrData)               \
    MI_ISP_API_HEADER(stIspApiHeader, DevId, Channel, APIFuncID, DataSize);                 \
    s32Ret = stIspApiHeader.s32Ret = MI_ISP_GENERAL_SetIspApiData(&stIspApiHeader, PtrData);

#define MI_ISP_SET(APIFunc, PARAM_t)                                                        \
    if (ApiLen != sizeof(PARAM_t)) {                                                        \
        MI_ISP_MSG("%s: API %d: wrong parameter size\n", __func__, ApiId);                  \
        break;                                                                              \
    }                                                                                       \
    ret = APIFunc(DevId, Channel, (PARAM_t *)pApiBuf);

#define MI_ISP_GET(APIFunc, PARAM_t) \
    *ApiLen = sizeof(PARAM_t);       \
    ret = APIFunc(DevId, Channel, (PARAM_t *)pApiBuf);

#define MI_ISP_ALLOC_PARAM(PARAM_t)                                                         \
    MI_S32 s32Ret = MI_ISP_OK;                                                              \
    PARAM_t *stParam = (PARAM_t *)MI_ISP_CALLOC(1, sizeof(PARAM_t));                        \
    if (!stParam) {                                                                         \
        MI_ISP_MSG("%s: no memory for %u bytes\n", __func__, (unsigned int)sizeof(PARAM_t)); \
        return MI_ISP_FAILURE;                                                              \
    }

#define MI_CALL_SETAPI(APIFunc, PARAM_t)                                                    \
    MI_ISP_ALLOC_PARAM(PARAM_t)                                                             \
    CamOsMemcpy(stParam, param_ary[0], sizeof(PARAM_t));                                    \
    s32Ret = APIFunc(DevId, Channel, stParam);                                              \
    UNUSED(param_num);                                                                      \
    MI_ISP_FREE(stParam);                                                                   \
    return s32Ret;

#define MI_RESET_API(APIFunc, PARAM_t)                                                      \
    MI_ISP_ALLOC_PARAM(PARAM_t)                                                             \
    CamOsMemset(stParam, 0, sizeof(PARAM_t));                                               \
    s32Ret = APIFunc(DevId, Channel, stParam);                                              \
    UNUSED(s32Ret);                                                                         \
    MI_ISP_FREE(stParam);

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_ISP_GENERAL_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GENERAL_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

#ifdef __cplusplus
}
#endif

#endif
