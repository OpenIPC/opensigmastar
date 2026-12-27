#ifndef _MI_DISP_COMMON_H_
#define _MI_DISP_COMMON_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_DISP_COMMON_MiscInfo_s MI_DISP_COMMON_MiscInfo_t;
typedef struct MI_DISP_COMMON_TimingParamInfo_s MI_DISP_COMMON_ParamInfo_t;
typedef struct MI_DISP_COMMON_PqInfo_s MI_DISP_COMMON_PqInfo_t;
typedef struct MI_DISP_CvbsParam_s MI_DISP_CvbsParam_t;
typedef struct MI_DISP_HdmiParam_s MI_DISP_HdmiParam_t;
typedef struct MI_DISP_IMPL_CapabilityConfig_s MI_DISP_IMPL_CapabilityConfig_t;
typedef struct MI_DISP_IMPL_DevRes_s MI_DISP_IMPL_DevRes_t;
typedef struct MI_DISP_IMPL_InputChnRes_s MI_DISP_IMPL_InputChnRes_t;
typedef struct MI_DISP_IMPL_LayerCapability_s MI_DISP_IMPL_LayerCapability_t;
typedef struct MI_DISP_IMPL_LayerRes_s MI_DISP_IMPL_LayerRes_t;
typedef struct MI_DISP_IMPL_ModRefOpsParam_s MI_DISP_IMPL_ModRefOpsParam_t;
typedef struct MI_DISP_IMPL_ModRefOps_s MI_DISP_IMPL_ModRefOps_t;
typedef struct MI_DISP_IMPL_ModRes_s MI_DISP_IMPL_ModRes_t;
typedef struct MI_DISP_IMPL_PerfStatInfo_s MI_DISP_IMPL_PerfStatInfo_t;
typedef struct MI_DISP_LcdParam_s MI_DISP_LcdParam_t;
typedef struct MI_DISP_MODPARAM_ModeInfo_s MI_DISP_MODPARAM_ModeInfo_t;
typedef struct MI_DISP_RotateConfig_s MI_DISP_RotateConfig_t;
typedef struct MI_DISP_VgaParam_s MI_DISP_VgaParam_t;
typedef struct MI_DISP_VidWin_Rect_s MI_DISP_VidWinRect_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct cJSON cJSON;

#include "cam_fs_wrapper.h"
#include "disp_debug.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "mi_sys_datatype.h"

extern MI_DISP_MODPARAM_ModeInfo_t g_stModuleParam;

extern MI_DISP_IMPL_ModRes_t g_stDispModRes;

extern MI_DISP_IMPL_MhalMemAllocConfig_t g_stDispHalAlloc;

struct MI_DISP_COMMON_MiscInfo_s
{
    MI_BOOL bColorMetrixIdValid;
    MI_U32 u32ColorMetrixId;
    MI_BOOL bGopDstIdValid;
    MI_U32 u32GopDstId;
};

typedef struct MI_DISP_COMMON_MiscInfo_s MI_DISP_COMMON_MiscInfo_t;

struct MI_DISP_COMMON_PqInfo_s
{
    MI_BOOL bEnable;
    char szPath[128];
    MI_S32 s32Size;
    MI_U8 *pu8Data;
};

typedef struct MI_DISP_COMMON_PqInfo_s MI_DISP_COMMON_PqInfo_t;

struct MI_DISP_COMMON_TimingParamInfo_s
{
    cJSON *pstDispNode;
    cJSON *pstRoot;
    MI_BOOL bPanelInfoEnable;
    MI_S32 s32PanelInfoCnt;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *apstPanelInfo;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *aapstPanelInfo[21][59];
    MI_BOOL bMiscInfoEnable;
    MI_S32 s32MiscInfoCnt;
    MI_DISP_COMMON_MiscInfo_t *apstMiscCfgInfo;
    MI_BOOL bPqInfoEnable;
    MI_DISP_COMMON_PqInfo_t stPqInfo;
};

typedef struct MI_DISP_COMMON_TimingParamInfo_s MI_DISP_COMMON_ParamInfo_t;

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

MI_U64 MI_DISP_COMMON_GetTimestamp(void);

void MI_DISP_COMMON_PrintPnlInfo(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPanelInfo);

MI_S32 MI_DISP_COMMON_LoadPanelInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, const char **apszPnlNameList, MI_S32 s32PnlListCnt);

MI_S32 MI_DISP_COMMON_LoadMiscInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo);

MI_S32 MI_DISP_COMMON_LoadPQInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo);

MI_S32 MI_DISP_COMMON_Init(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, const char **apszPnlNameList, MI_S32 s32PnlListCnt);

MI_S32 MI_DISP_COMMON_DeInit(MI_DISP_COMMON_ParamInfo_t *pstParamInfo);

MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *MI_DISP_COMMON_GetPanelInfo(MI_DISP_COMMON_ParamInfo_t *pstParamInfo, MI_DISP_Interface_e eIntfType, MI_DISP_OutputTiming_e eTiming);

MI_S32 MI_DISP_COMMON_ConvertTimingToRes(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_U16 *pu16Width, MI_U16 *pu16Height);

MI_DISP_IMPL_LayerCapability_t *MI_DISP_COMMON_GetLayerCapability(MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg, MI_U32 u32LayerId);

MI_S32 MI_DISP_COMMON_GetInputPortBufConfig(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_FrameBufExtraConfig_t *pstBufCfg);

MI_BOOL MI_DISP_COMMON_IsValidLayerId(MI_U32 u32LayerId);

MI_S32 MI_DISP_COMMON_EnableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

void MI_DISP_COMMON_EnsureBufFired(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_U8 u8EnsureBufCnt);

MI_S32 MI_DISP_COMMON_SetChnRotateMode(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_DISP_RotateMode_e eRotateMode);

MI_S32 MI_DISP_COMMON_DisableInputPort(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

MI_S32 MI_DISP_COMMON_WaitCleanInputPortTaskDone(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

MI_U32 MI_DISP_COMMON_GetVideoLayerType(MI_U32 u32LayerId);

MI_DISP_IMPL_LayerRes_t *MI_DISP_COMMON_CreateVideoLayerRes(MI_U32 u32LayerId);

MI_U32 MI_DISP_COMMON_GetLayerPortCnt(MI_U32 u32LayerId);

MI_U32 MI_DISP_COMMON_CheckPreStreamStop(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

MI_BOOL MI_DISP_COMMON_CheckFrameBufIsValid(MI_SYS_BufInfo_t *pstInFrameBufInfo, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

MI_BOOL MI_DISP_COMMON_CheckChnTaskDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

void MI_DISP_COMMON_PortStatusToChnStatus(const MI_DISP_InputPortStatus_e ePortStatus, MI_DISP_IMPL_InputChnRes_t *pstChnRes);

MI_S32 MI_DISP_COMMON_PerfStatistics(MI_DISP_IMPL_PerfStatInfo_t *pstPerfStatInfo);

MI_DISP_IMPL_LayerRes_t *MI_DISP_COMMON_GetLayerRes(MI_DISP_LAYER u32LayerId);

MI_BOOL MI_DISP_COMMON_IsFrameSyncMode(MI_DISP_IMPL_DevRes_t *pstDevRes);

MI_BOOL MI_DISP_COMMON_IsLowLatencyMode(MI_U32 u32LayerType);

MI_S32 MI_DISP_COMMON_GetArraySize(cJSON *pstObj, const char *szKey, MI_S32 s32DefaultValue);

char *MI_DISP_COMMON_GetStr(cJSON *pstObj, const char *szKey, char *szDefault);

MI_S32 MI_DISP_COMMON_GetIntWithExist(cJSON *pstObj, const char *szKey, MI_S32 s32DefaultValue, MI_BOOL *pbExist);

MI_S32 MI_DISP_COMMON_GetFileSize(const char *path);

MI_S32 MI_DISP_COMMON_ReadFile(const char *path, MI_U8 *pu8OutBuf, MI_S32 s32BufSize);

void *MI_DISP_COMMON_ParseToIntArray(cJSON *pstCmdBuffNode, MI_S32 *pNums);

void *MI_DISP_COMMON_ParseToU8Array(cJSON *pstCmdBuffNode, MI_S32 *pNums);

void MI_DISP_COMMON_GetU8CmdBuffer(cJSON *pstObj, const char *szKey, MI_U8 **pu8CmdBuf, MI_U32 *u32CmdBufSize);

MI_S32 MI_DISP_COMMON_ParseMiscInfo(cJSON *pstMiscNode, MI_DISP_COMMON_MiscInfo_t *pstMiscCfgInfo);

MI_S32 MI_DISP_COMMON_ParsePQInfo(cJSON *pstDispNodeData, MI_DISP_COMMON_PqInfo_t *pstPqInfo);

MI_S32 MI_DISP_COMMON_GetPqDataSize(cJSON *pstDispNodeData);

MI_S32 MI_DISP_COMMON_GetPanelInfoCnt(cJSON *pstDispNodeData, const char **apszPnlNameList, MI_S32 s32PnlListCnt);

MI_S32 MI_DISP_COMMON_GetMiscInfoCnt(cJSON *pstDispNodeData);

MI_S32 MI_DISP_COMMON_InputVideoMute(MI_DISP_IMPL_InputChnRes_t *pstChnRes);

MI_S32 MI_DISP_COMMON_OpenFile(CamFsFd *ptFd, const char *pathname, MI_BOOL bOpenForWrite);

MI_S32 MI_DISP_COMMON_WriteFile(CamFsFd tFd, const void *pBuf, MI_U32 u32BufSize);

MI_S32 MI_DISP_COMMON_CloseFile(CamFsFd tFd);

void MI_DISP_COMMON_DumpFrameToFile(MI_SYS_BufInfo_t *pstBufInfo, MI_S8 *s8FilePath);

MI_BOOL MI_DISP_COMMON_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence);

MI_DISP_IMPL_DevRes_t *MI_DISP_COMMON_GetDevRes(MI_DISP_DEV u8DevId);

MI_DISP_IMPL_InputChnRes_t *MI_DISP_COMMON_GetChnRes(MI_DISP_LAYER u32LayerId, MI_DISP_INPUTPORT u32PortId);

MI_BOOL MI_DISP_COMMON_DeviceSetBackGroundColor(void *pDispDevObj, MI_U32 u32BgColor);

MI_BOOL MI_DISP_COMMON_VideoLayerSetPriority(void *pVideoLayerObj, MI_U32 u32Priority);

MI_DISP_IMPL_WbcRes_t *MI_DISP_COMMON_GetWbcDevRes(MI_DISP_DEV u8Devid);

#endif
