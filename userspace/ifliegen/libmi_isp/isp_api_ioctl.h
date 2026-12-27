#ifndef _ISP_API_IOCTL_H_
#define _ISP_API_IOCTL_H_

#define MI_MODULE_NAME "isp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "isp_ioctl.h"
#include "mi_syscall.h"

typedef struct MI_ISP_IoctlCus3AChEn_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_BOOL        bEn;
} MI_ISP_IoctlCus3AChEn_t;

typedef struct MI_ISP_IoctlCus3ACondWait_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32         u32AlgoType;
    MI_U8          bEnable;
    MI_U32         u32TimeWait;
} MI_ISP_IoctlCus3ACondWait_t;

#define MI_ISP_CREATE_DEVICE       _IOW('i', 0, MI_ISP_IoctlDevAttr_t)
#define MI_ISP_DESTROY_DEVICE      _IOW('i', 1, MI_ISP_DEV)
#define MI_ISP_CREATE_CHANNEL      _IOW('i', 2, MI_ISP_IoctlChnAttr_t)
#define MI_ISP_DESTROY_CHANNEL     _IOW('i', 3, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_SET_INPUT_CROP      _IOW('i', 4, MI_ISP_IoctlInputPortCrop_t)
#define MI_ISP_GET_INPUT_CROP      _IOWR('i', 5, MI_ISP_IoctlInputPortCrop_t)
#define MI_ISP_SET_CHANNEL_PARAM   _IOW('i', 6, MI_ISP_IoctlChnParam_t)
#define MI_ISP_GET_CHANNEL_PARAM   _IOWR('i', 7, MI_ISP_IoctlChnParam_t)
#define MI_ISP_GET_SUBCHNID        _IOWR('i', 8, MI_ISP_GetSubChnId_t)
#define MI_ISP_START_CHANNEL       _IOW('i', 9, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_STOP_CHANNEL        _IOW('i', 10, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_SET_OUTPUT_PARAM    _IOW('i', 11, MI_ISP_IoctlSetOutputPortParam_t)
#define MI_ISP_GET_OUTPUT_PARAM    _IOWR('i', 12, MI_ISP_IoctlSetOutputPortParam_t)
#define MI_ISP_ENABLE_OUTPUT_PORT  _IOW('i', 13, MI_ISP_DevChnPortId_t)
#define MI_ISP_DISABLE_OUTPUT_PORT _IOW('i', 14, MI_ISP_DevChnPortId_t)
#define MI_ISP_ALLOC_IQDATA_BUFF   _IOWR('i', 15, MI_ISP_AllocIQApiData_t)
#define MI_ISP_FREE_IQDATA_BUFF    _IOW('i', 16, MI_ISP_AllocIQApiData_t)
#define MI_ISP_SET_IQAPI_DATA      _IOW('i', 17, MI_ISP_IoctlIQApiData_t)
#define MI_ISP_GET_IQAPI_DATA      _IOW('i', 18, MI_ISP_IoctlIQApiData_t)
#define MI_ISP_SKIP_FRAME          _IOW('i', 21, MI_ISP_SkipFrame_t)
#define MI_ISP_LOAD_PORT_ZOOMTABLE _IOW('i', 22, MI_ISP_LoadZoomTable_t)
#define MI_ISP_START_PORT_ZOOM     _IOW('i', 23, MI_ISP_ZoomTableAttr_t)
#define MI_ISP_STOP_PORT_ZOOM      _IOW('i', 24, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_GET_CUR_ZOOMATTR    _IOWR('i', 25, MI_ISP_ZoomTableAttr_t)
#define MI_ISP_SET_SUBCHN_PARAM    _IOW('i', 30, MI_ISP_IoctlSubChnParam_t)
#define MI_ISP_GET_SUBCHN_PARAM    _IOWR('i', 31, MI_ISP_IoctlSubChnParam_t)
#define MI_ISP_SET_CHN_OVERLAP     _IOWR('i', 33, MI_ISP_IoctlOverlap_t)
#define MI_ISP_GET_CHN_OVERLAP     _IOWR('i', 34, MI_ISP_IoctlOverlap_t)
#define MI_ISP_GET_ALL_MHALCHNID   _IOWR('i', 35, MI_ISP_IoctlGetAllMhalChnId_t)
#define MI_ISP_SET_LDC_ATTR        _IOW('i', 36, MI_ISP_IoctlChnLdcAttr_t)
#define MI_ISP_CUS3A_INIT          _IOW('i', 37, MI_ISP_DEV)
#define MI_ISP_CUS3A_RELEASE       _IOW('i', 38, MI_ISP_DEV)
#define MI_ISP_CUS3A_ENABLE_AE     _IOW('i', 39, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_ENABLE_AWB    _IOW('i', 40, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_ENABLE_AF     _IOW('i', 41, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_COND_ENABLE   _IOWR('i', 42, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_CUS3A_COND_WAIT     _IOWR('i', 43, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_CUS3A_COND_ARM      _IOWR('i', 44, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_SET_AIBNR_ATTR      _IOW('i', 45, MI_ISP_IoctlChnAiBnrAttr_t)
#define MI_ISP_GET_AIBNR_ATTR      _IOWR('i', 46, MI_ISP_IoctlChnAiBnrAttr_t)
#define MI_ISP_SET_AIBNR_MODEL     _IOW('i', 47, MI_ISP_IoctlChnAiBnrExtAttr_t)
#define MI_ISP_SET_AIWDR_ATTR      _IOW('i', 49, MI_ISP_IoctlChnAiWdrAttr_t)
#define MI_ISP_GET_AIWDR_ATTR      _IOWR('i', 50, MI_ISP_IoctlChnAiWdrAttr_t)
#define MI_ISP_SET_AIWDR_MODEL     _IOW('i', 51, MI_ISP_IoctlChnAiWdrExtAttr_t)
#define MI_ISP_GET_AIWDR_MODEL     _IOWR('i', 52, MI_ISP_IoctlChnAiWdrExtAttr_t)

#endif
