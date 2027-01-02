#ifndef _VIF_IOCTL_H_
#define _VIF_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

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

struct MI_VIF_DevMclk_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_MclkSource_e eMclk;
};

typedef struct MI_VIF_DevMclk_s MI_VIF_DevMclk_t;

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

struct MI_VIF_ChnCfgAttr_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_CHN u32VifChn;
    MI_VIF_ChnAttr_t stAttr;
};

typedef struct MI_VIF_ChnCfgAttr_s MI_VIF_ChnCfgAttr_t;

struct MI_VIF_SetChnPortAttr_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnPortAttr_t stAttr;
};

typedef struct MI_VIF_SetChnPortAttr_s MI_VIF_SetChnPortAttr_t;

struct MI_VIF_GetChnPortAttr_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnPortAttr_t stAttr;
};

typedef struct MI_VIF_GetChnPortAttr_s MI_VIF_GetChnPortAttr_t;

struct MI_VIF_EnableChnPort_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
};

typedef struct MI_VIF_EnableChnPort_s MI_VIF_EnableChnPort_t;

struct MI_VIF_DisableChnPort_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
};

typedef struct MI_VIF_DisableChnPort_s MI_VIF_DisableChnPort_t;

struct MI_VIF_Query_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnPortStat_t stStat;
};

typedef struct MI_VIF_Query_s MI_VIF_Query_t;

struct MI_VIF_Dev2SnrPadMux_s
{
    MI_U8 u8Length;
    MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap;
};

typedef struct MI_VIF_Dev2SnrPadMux_s MI_VIF_Dev2SnrPadMux_t;

struct MI_VIF_GetDevStatus_s
{
    MI_VIF_DEV u32Vifdev;
    MI_VIF_DevStatus_t pstVifDevStatus;
};

typedef struct MI_VIF_GetDevStatus_s MI_VIF_GetDevStatus_t;

struct MI_VIF_InternalCallBackParamCfg_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_CallBackParam_t *stCallBackParam;
};

typedef struct MI_VIF_InternalCallBackParamCfg_s MI_VIF_InternalCallBackParamCfg_t;

struct MI_VIF_ChnCustInfocfg_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnCustInfo_t pstCustInfo;
};

typedef struct MI_VIF_ChnCustInfocfg_s MI_VIF_ChnCustInfocfg_t;

#define MI_VIF_CMD_SET_DEV_ATTR               _IOW('i', 0, MI_VIF_SetDevAttr_t)
#define MI_VIF_CMD_GET_DEV_ATTR               _IOWR('i', 1, MI_VIF_GetDevAttr_t)
#define MI_VIF_CMD_ENABLE_DEV                 _IOW('i', 2, MI_VIF_EnableDev_t)
#define MI_VIF_CMD_DISABLE_DEV                _IOW('i', 3, MI_VIF_DisableDev_t)
#define MI_VIF_CMD_SET_CHN_PORT_ATTR          _IOW('i', 4, MI_VIF_SetChnPortAttr_t)
#define MI_VIF_CMD_GET_CHN_PORT_ATTR          _IOWR('i', 5, MI_VIF_GetChnPortAttr_t)
#define MI_VIF_CMD_ENABLE_CHN_PORT            _IOW('i', 6, MI_VIF_EnableChnPort_t)
#define MI_VIF_CMD_DISABLE_CHN_PORT           _IOW('i', 7, MI_VIF_DisableChnPort_t)
#define MI_VIF_CMD_QUERY                      _IOWR('i', 8, MI_VIF_Query_t)
#define MI_VIF_CMD_SET_DEV2_SNR_PAD_MUX       _IOW('i', 9, MI_VIF_Dev2SnrPadMux_t)
#define MI_VIF_CMD_GET_DEV_STATUS             _IOWR('i', 10, MI_VIF_GetDevStatus_t)
#define MI_VIF_CMD_SET_DEV_MCLK               _IOW('i', 11, MI_VIF_DevMclk_t)
#define MI_VIF_CMD_GET_DEV_MCLK               _IOWR('i', 12, MI_VIF_DevMclk_t)
#define MI_VIF_CMD_SET_CHN_ATTR               _IOW('i', 13, MI_VIF_ChnCfgAttr_t)
#define MI_VIF_CMD_GET_CHN_ATTR               _IOWR('i', 14, MI_VIF_ChnCfgAttr_t)
#define MI_VIF_CMD_CALL_BACK_TASK_REGISTER    _IOW('i', 15, MI_VIF_InternalCallBackParamCfg_t)
#define MI_VIF_CMD_CALL_BACK_TASK_UN_REGISTER _IOW('i', 16, MI_VIF_InternalCallBackParamCfg_t)
#define MI_VIF_CMD_SET_CHN_PORT_CUST_INFO     _IOW('i', 17, MI_VIF_ChnCustInfocfg_t)

#endif
