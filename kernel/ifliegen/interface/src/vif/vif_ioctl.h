#ifndef _VIF_IOCTL_H_
#define _VIF_IOCTL_H_

typedef struct MI_VIF_CallBackParam_s MI_VIF_CallBackParam_t;
typedef struct MI_VIF_CustFunc_s MI_VIF_CustFunc_t;
typedef struct MI_VIF_DestroyGroup_s MI_VIF_DestroyGroup_t;
typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef struct MI_VIF_DevPortStat_s MI_VIF_DevPortStat_t;
typedef struct MI_VIF_DevPort_s MI_VIF_DevPort_t;
typedef struct MI_VIF_VIFDevStatus_s MI_VIF_DevStatus_t;
typedef struct MI_VIF_DisableDev_s MI_VIF_DisableDev_t;
typedef struct MI_VIF_EnableDev_s MI_VIF_EnableDev_t;
typedef struct MI_VIF_GetDevAttr_s MI_VIF_GetDevAttr_t;
typedef struct MI_VIF_GetDevStatus_s MI_VIF_GetDevStatus_t;
typedef struct MI_VIF_GroupAttr_s MI_VIF_GroupAttr_t;
typedef struct MI_VIF_GroupDevAttr_s MI_VIF_GroupDevAttr_t;
typedef struct MI_VIF_InternalCallBackParamCfg_s MI_VIF_InternalCallBackParamCfg_t;
typedef struct MI_VIF_IoctlOutputPortAttr_s MI_VIF_IoctlOutputPortAttr_t;
typedef struct MI_VIF_OutputPortAttr_s MI_VIF_OutputPortAttr_t;
typedef struct MI_VIF_Query_s MI_VIF_Query_t;
typedef struct MI_VIF_SetDevAttr_s MI_VIF_SetDevAttr_t;

#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

struct MI_VIF_GroupDevAttr_s
{
    MI_VIF_GROUP GroupId;
    MI_VIF_GroupAttr_t stGroupAttr;
};

typedef struct MI_VIF_GroupDevAttr_s MI_VIF_GroupDevAttr_t;

struct MI_VIF_DestroyGroup_s
{
    MI_VIF_GROUP GroupId;
};

typedef struct MI_VIF_DestroyGroup_s MI_VIF_DestroyGroup_t;

struct MI_VIF_SetDevAttr_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_DevAttr_t stDevAttr;
};

typedef struct MI_VIF_SetDevAttr_s MI_VIF_SetDevAttr_t;

struct MI_VIF_GetDevAttr_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_DevAttr_t stDevAttr;
};

typedef struct MI_VIF_GetDevAttr_s MI_VIF_GetDevAttr_t;

struct MI_VIF_EnableDev_s
{
    MI_VIF_DEV u32VifDev;
};

typedef struct MI_VIF_EnableDev_s MI_VIF_EnableDev_t;

struct MI_VIF_DisableDev_s
{
    MI_VIF_DEV u32VifDev;
};

typedef struct MI_VIF_DisableDev_s MI_VIF_DisableDev_t;

struct MI_VIF_IoctlOutputPortAttr_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32PortId;
    MI_VIF_OutputPortAttr_t stAttr;
};

typedef struct MI_VIF_IoctlOutputPortAttr_s MI_VIF_IoctlOutputPortAttr_t;

struct MI_VIF_DevPort_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32ChnPort;
};

typedef struct MI_VIF_DevPort_s MI_VIF_DevPort_t;

struct MI_VIF_Query_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_DevPortStat_t stStat;
};

typedef struct MI_VIF_Query_s MI_VIF_Query_t;

struct MI_VIF_CustFunc_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_CustCmd_e eCmdId;
    MI_U32 u32DataSize;
    void *pCustData;
};

typedef struct MI_VIF_CustFunc_s MI_VIF_CustFunc_t;

struct MI_VIF_GetDevStatus_s
{
    MI_VIF_DEV u32Vifdev;
    MI_VIF_DevStatus_t pstVifDevStatus;
};

typedef struct MI_VIF_GetDevStatus_s MI_VIF_GetDevStatus_t;

struct MI_VIF_InternalCallBackParamCfg_s
{
    MI_VIF_DEV u32Vifdev;
    MI_VIF_CallBackParam_t *stCallBackParam;
};

typedef struct MI_VIF_InternalCallBackParamCfg_s MI_VIF_InternalCallBackParamCfg_t;

#endif
