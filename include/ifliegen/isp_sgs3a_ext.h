#ifndef ISP_SIGMA3A_EXT_H
#define ISP_SIGMA3A_EXT_H

#include "cam_os_wrapper.h"
#include "mi_isp_datatype.h"

typedef struct ISP_ApiHeader_s
{
    u32 u32HeadSize;
    u32 u32DataLen;
    u32 u32CtrlID;
    u32 u32Channel;
    u32 u32DevId;
    u32 s32Ret;
} ISP_ApiHeader_t;

typedef struct
{
    u32 u32Dir;
    ISP_ApiHeader_t stApiHeader;
    void *pData;
} ISP_CtrlCmd_t;

typedef struct
{
    MI_U32 u32HeadSize;
    MI_U32 u32DataLen;
    MI_U32 u32CtrlID;
    MI_U32 u32Channel;
    MI_U32 u32Dir;
    MI_S32 s32Ret;
} MI_CUS3A_IspApiHeader_t;

typedef struct
{
    MI_CUS3A_IspApiHeader_t stHeader;
    MI_U8 u8Data[0];
} MI_CUS3A_IspApiCmd_t;

typedef struct
{
    MI_U32 u32Dir;
    MI_ISP_IQApiHeader_t stApiHeader;
    void *pData;
} MI_CUS3A_CtrlCmd_t;

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 Cus3A_GetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData);
MI_S32 Cus3A_SetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData);

#ifdef __cplusplus
}
#endif

#endif
