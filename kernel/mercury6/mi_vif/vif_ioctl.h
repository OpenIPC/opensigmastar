#ifndef _VIF_IOCTL_H_
#define _VIF_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"
#include <linux/ioctl.h>

struct MI_VIF_GroupDevAttr_s
{
    MI_VIF_GROUP GroupId;
    MI_VIF_GroupAttr_t stGroupAttr;
};

typedef struct MI_VIF_GroupDevAttr_s MI_VIF_GroupDevAttr_t;

struct MI_VIF_GroupDevExtAttr_s
{
    MI_VIF_GROUP GroupId;
    MI_VIF_GroupAttr_t stGroupAttr;
    MI_VIF_GroupExtAttr_t stGroupExtAttr;
};

typedef struct MI_VIF_GroupDevExtAttr_s MI_VIF_GroupDevExtAttr_t;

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

struct MI_VIF_Ioctl_ModuleAttr_s
{
    MI_U16 u16GroupUseCnt;
};

typedef struct MI_VIF_Ioctl_ModuleAttr_s MI_VIF_Ioctl_ModuleAttr_t;

#define MI_VIF_CREATE_DEV_GROUP _IOW('i', 0, MI_VIF_GroupDevAttr_t)
#define MI_VIF_CREATE_DEV_GROUP_EXT _IOW('i', 1, MI_VIF_GroupDevExtAttr_t)
#define MI_VIF_DESTROY_DEV_GROUP _IOW('i', 2, MI_VIF_DestroyGroup_t)
#define MI_VIF_GET_DEV_GROUP_ATTR _IOWR('i', 3, MI_VIF_GroupDevAttr_t)
#define MI_VIF_SET_DEV_ATTR _IOW('i', 4, MI_VIF_SetDevAttr_t)
#define MI_VIF_GET_DEV_ATTR _IOWR('i', 5, MI_VIF_GetDevAttr_t)
#define MI_VIF_ENABLE_DEV _IOW('i', 6, MI_VIF_EnableDev_t)
#define MI_VIF_DISABLE_DEV _IOW('i', 7, MI_VIF_DisableDev_t)
#define MI_VIF_GET_DEV_STATUS _IOWR('i', 8, MI_VIF_GetDevStatus_t)
#define MI_VIF_SET_OUTPUT_PORT_ATTR _IOW('i', 9, MI_VIF_IoctlOutputPortAttr_t)
#define MI_VIF_GET_OUTPUT_PORT_ATTR _IOWR('i', 10, MI_VIF_IoctlOutputPortAttr_t)
#define MI_VIF_ENABLE_OUTPUT_PORT _IOW('i', 11, MI_VIF_DevPort_t)
#define MI_VIF_DISABLE_OUTPUT_PORT _IOW('i', 12, MI_VIF_DevPort_t)
#define MI_VIF_QUERY _IOWR('i', 13, MI_VIF_Query_t)
#define MI_VIF_CALLBACK_REGISTER _IOW('i', 14, MI_VIF_InternalCallBackParamCfg_t)
#define MI_VIF_CALLBACK_UNREGISTER _IOW('i', 15, MI_VIF_InternalCallBackParamCfg_t)
#define E_MI_VIF_CMD_MAX 16

#endif
