#ifndef _MI_DISP_COMMON_H_
#define _MI_DISP_COMMON_H_

typedef struct MI_DISP_CvbsParam_s MI_DISP_CvbsParam_t;
typedef struct MI_DISP_HdmiParam_s MI_DISP_HdmiParam_t;
typedef struct MI_DISP_IMPL_DevRes_s MI_DISP_IMPL_DevRes_t;
typedef struct MI_DISP_IMPL_InputChnRes_s MI_DISP_IMPL_InputChnRes_t;
typedef struct MI_DISP_IMPL_LayerRes_s MI_DISP_IMPL_LayerRes_t;
typedef struct MI_DISP_IMPL_ModRefOpsParam_s MI_DISP_IMPL_ModRefOpsParam_t;
typedef struct MI_DISP_IMPL_ModRefOps_s MI_DISP_IMPL_ModRefOps_t;
typedef struct MI_DISP_IMPL_ModRes_s MI_DISP_IMPL_ModRes_t;
typedef struct MI_DISP_LcdParam_s MI_DISP_LcdParam_t;
typedef struct MI_DISP_MODPARAM_ModeInfo_s MI_DISP_MODPARAM_ModeInfo_t;
typedef struct MI_DISP_RotateConfig_s MI_DISP_RotateConfig_t;
typedef struct MI_DISP_VgaParam_s MI_DISP_VgaParam_t;
typedef struct MI_DISP_VidWin_Rect_s MI_DISP_VidWinRect_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;

#include "disp_debug.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "mi_sys_datatype.h"

extern MI_DISP_MODPARAM_ModeInfo_t g_stModuleParam;

extern MI_DISP_IMPL_ModRes_t g_stDispModRes;

extern MI_DISP_IMPL_MhalMemAllocConfig_t g_stDispHalAlloc;

struct MI_DISP_IMPL_ModRefOps_s
{
    MI_S32 (*SetInputPortHide)(MI_DISP_LAYER, MI_DISP_INPUTPORT);
    MI_S32 (*SetInputPortShow)(MI_DISP_LAYER, MI_DISP_INPUTPORT);
    MI_S32 (*SetInputPortPause)(MI_DISP_LAYER, MI_DISP_INPUTPORT);
    MI_S32 (*SetInputPortResume)(MI_DISP_LAYER, MI_DISP_INPUTPORT);
    MI_S32 (*SetInputPortStep)(MI_DISP_LAYER, MI_DISP_INPUTPORT);
    MI_S32 (*SetInputPortClear)(MI_DISP_LAYER, MI_DISP_INPUTPORT, MI_BOOL);
    MI_S32 (*SetInputPortDisable)(MI_DISP_IMPL_DevRes_t *, MI_DISP_IMPL_InputChnRes_t *);
    MI_S32 (*SetInputPortEnable)(MI_DISP_IMPL_DevRes_t *, MI_DISP_IMPL_InputChnRes_t *);
    MI_S32 (*SetInputPortCrop)(MI_DISP_LAYER, MI_DISP_INPUTPORT, MI_DISP_VidWinRect_t *);
    MI_S32 (*SetBindVideoLayer)(MI_DISP_LAYER, MI_DISP_DEV);
    MI_BOOL (*SetVideoLayerPriority)(void *, MI_U32);
    MI_S32 (*SetVideoLayerRotateMode)(MI_DISP_LAYER, MI_DISP_RotateConfig_t *);
    MI_S32 (*SetHdmiParam)(MI_DISP_DEV, MI_DISP_HdmiParam_t *);
    MI_S32 (*SetLcdParam)(MI_DISP_DEV, MI_DISP_LcdParam_t *);
    MI_S32 (*SetVgaParam)(MI_DISP_DEV, MI_DISP_VgaParam_t *);
    MI_S32 (*SetCvbsParam)(MI_DISP_DEV, MI_DISP_CvbsParam_t *);
    MI_S32 (*SetDeviceColorTempeture)(MI_DISP_DEV, MI_DISP_ColorTemperature_t *);
    MI_BOOL (*SetBackGroundColor)(void *, MI_U32);
    MI_DISP_IMPL_DevRes_t *(*GetDevRes)(MI_DISP_DEV);
    MI_DISP_IMPL_LayerRes_t *(*GetLayerRes)(MI_DISP_LAYER);
    MI_DISP_IMPL_LayerRes_t *(*CreatLayerRes)(MI_U32);
    MI_DISP_IMPL_InputChnRes_t *(*GetChnRes)(MI_DISP_LAYER, MI_DISP_INPUTPORT);
    MI_S32 (*GetInputPortBufConfig)(MI_DISP_IMPL_InputChnRes_t *, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*GetCvbsParam)(MI_DISP_DEV, MI_DISP_CvbsParam_t *);
    MI_S32 (*GetVgaParam)(MI_DISP_DEV, MI_DISP_VgaParam_t *);
    MI_S32 (*GetLcdParam)(MI_DISP_DEV, MI_DISP_LcdParam_t *);
    MI_S32 (*GetHdmiParam)(MI_DISP_DEV, MI_DISP_HdmiParam_t *);
    void (*DumpFrame)(MI_SYS_BufInfo_t *, MI_S8 *);
    void (*ShowPanelInfo)(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *);
    MI_U8 (*GetHalProcfsOps)(DRV_DISP_DEBUG_ProcfsOps_t **);
    void (*SetPqConfig)(MI_DISP_IMPL_DevRes_t *, MI_DISP_IMPL_MhalPqConfig_t *);
    void (*SetWakeUpMcu)(void *);
};

typedef struct MI_DISP_IMPL_ModRefOps_s MI_DISP_IMPL_ModRefOps_t;

struct MI_DISP_IMPL_ModRefOpsParam_s
{
    MI_DISP_IMPL_ModRes_t *pstModRes;
    MI_DISP_MODPARAM_ModeInfo_t *pstModuleParam;
    MI_DISP_IMPL_ModRefOps_t stDispProcfsOps;
};

typedef struct MI_DISP_IMPL_ModRefOpsParam_s MI_DISP_IMPL_ModRefOpsParam_t;

#endif
