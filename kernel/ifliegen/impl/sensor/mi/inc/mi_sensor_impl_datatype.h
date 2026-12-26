#ifndef _MI_SENSOR_IMPL_DATATYPE_H_
#define _MI_SENSOR_IMPL_DATATYPE_H_

typedef struct MI_SENSOR_IMPL_AttrLvds_s MI_SENSOR_IMPL_AttrLvds_t;
typedef struct MI_SENSOR_IMPL_LVDSPadInfo_s MI_SENSOR_IMPL_LVDSPadInfo_t;
typedef struct MI_SENSOR_IMPL_ModDbgParams_s MI_SENSOR_IMPL_ModDbgParams_t;
typedef struct MI_SENSOR_IMPL_ModuleCtlAttr_s MI_SENSOR_IMPL_ModuleCtlAttr_t;
typedef struct MI_SENSOR_IMPL_PMBackupParam_s MI_SENSOR_IMPL_PMBackupParam_t;
typedef struct MI_SENSOR_IMPL_PWMInfo_s MI_SENSOR_IMPL_PWMInfo_t;
typedef struct MI_SENSOR_IMPL_PadInfo_s MI_SENSOR_IMPL_PadInfo_t;
typedef struct MI_SENSOR_IMPL_PlaneInfo_s MI_SENSOR_IMPL_PlaneInfo_t;
typedef struct MI_SENSOR_IMPL_ProcfsOps_s MI_SENSOR_IMPL_ProcfsOps_t;
typedef struct MI_SENSOR_IMPL_TriggerDv_s MI_SENSOR_IMPL_TriggerDv_t;
typedef struct MI_SNR_Anadec_SrcAttr_s MI_SNR_Anadec_SrcAttr_t;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SNR_Res_s MI_SNR_Res_t;

#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct MI_SENSOR_IMPL_TriggerDv_s
{
    MI_SNR_PADID eSnrPadId;
    MI_BOOL bTriggerDv;
    MI_U64 u64TriggerCnt;
    MI_U32 u32RandomTimeMin;
    MI_U32 u32RandomTimeMax;
    MI_U32 u32RandomTimeCur;
    CamOsThread hTriggerDvThread;
};

typedef struct MI_SENSOR_IMPL_TriggerDv_s MI_SENSOR_IMPL_TriggerDv_t;

struct MI_SENSOR_IMPL_PlaneInfo_s
{
    MI_SNR_PlaneInfo_t stPlaneInfo;
    MI_SNR_Anadec_SrcAttr_t stBT656SrcAttr;
};

typedef struct MI_SENSOR_IMPL_PlaneInfo_s MI_SENSOR_IMPL_PlaneInfo_t;

struct MI_SENSOR_IMPL_AttrLvds_s
{
    MI_U32 u32LaneNum;
    MI_U32 u32DataFormat;
    MI_U32 u32HsyncMode;
    MI_U32 u32SamplingDelay;
    MI_SNR_HDRType_e eHdrHWmode;
    MI_U32 u32HdrVirChnNum;
};

typedef struct MI_SENSOR_IMPL_AttrLvds_s MI_SENSOR_IMPL_AttrLvds_t;

typedef union
{
    MI_SENSOR_IMPL_AttrLvds_t stLvdsAttr;
} MI_SENSOR_IMPL_INTF_ATTR_U;

struct MI_SENSOR_IMPL_LVDSPadInfo_s
{
    MI_U32 u32PlaneCount;
    MI_SNR_IntfMode_e eIntfMode;
    MI_SNR_HDRType_e eHDRMode;
    MI_SENSOR_IMPL_INTF_ATTR_U unIntfAttr;
    MI_BOOL bEarlyInit;
};

typedef struct MI_SENSOR_IMPL_LVDSPadInfo_s MI_SENSOR_IMPL_LVDSPadInfo_t;

struct MI_SENSOR_IMPL_PWMInfo_s
{
    MI_BOOL bUsed;
    MI_U32 u32PadId;
    MI_S32 s32PwmGpio;
    MI_S32 s32IsrTrigType;
    MI_S32 s32GpioIrqNum;
};

typedef struct MI_SENSOR_IMPL_PWMInfo_s MI_SENSOR_IMPL_PWMInfo_t;

struct MI_SENSOR_IMPL_PadInfo_s
{
    MI_BOOL bEnable;
    MI_U32 u32Fps;
    MI_SENSOR_IMPL_PlaneInfo_t stPlane[4];
    MI_SNR_PADInfo_t stPadInfo;
    MI_U32 u32ResCount;
    MI_SNR_Res_t stCurRes __attribute__((aligned(4)));
    MI_U8 u8CurResIndex;
    MI_U8 u8SetResIndex;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_BOOL bPlaneMode;
    MI_SENSOR_IMPL_LVDSPadInfo_t stPadInfoImpl;
    MI_SENSOR_IMPL_TriggerDv_t stTriggerDv;
    MI_SENSOR_IMPL_PWMInfo_t stPwmInfo;
} __attribute__((aligned(8)));

typedef struct MI_SENSOR_IMPL_PadInfo_s MI_SENSOR_IMPL_PadInfo_t;

struct MI_SENSOR_IMPL_ModuleCtlAttr_s
{
    MI_BOOL bEnMonitor[3];
    MI_U32 u32CsiClk[3];
    MI_U32 u32AiFpsLimit[3];
};

typedef struct MI_SENSOR_IMPL_ModuleCtlAttr_s MI_SENSOR_IMPL_ModuleCtlAttr_t;

struct MI_SENSOR_IMPL_ProcfsOps_s
{
    MI_S32 (*OnSENSOR_IMPL_GetRes)(MI_SNR_PADID, MI_U8, MI_SNR_Res_t *);
    MI_S32 (*OnSENSOR_IMPL_SetOrien)(MI_SNR_PADID, MI_BOOL, MI_BOOL);
    MI_S32 (*OnSENSOR_IMPL_GetOrien)(MI_SNR_PADID, MI_BOOL *, MI_BOOL *);
    MI_S32 (*OnSENSOR_IMPL_QueryResCount)(MI_SNR_PADID, MI_U32 *);
    MI_S32 (*OnSENSOR_IMPL_SetFps)(MI_SNR_PADID, MI_U32);
    MI_S32 (*OnSENSOR_IMPL_GetPadInfo)(MI_SNR_PADID, MI_SNR_PADInfo_t *);
    MI_S32 (*OnSENSOR_IMPL_GetCurRes)(MI_SNR_PADID, MI_U8 *, MI_SNR_Res_t *);
    MI_S32 (*OnSENSOR_IMPL_GetFps)(MI_SNR_PADID, MI_U32 *);
    MI_S32 (*OnSENSOR_IMPL_GetPlaneInfo)(MI_SNR_PADID, MI_U32, MI_SNR_PlaneInfo_t *);
    MI_S32 (*OnMHal_SNR_CustFunction)(MI_SNR_PADID, MS_U32, void *);
    MI_S32 (*OnMHal_SNR_SensorMonitor)(MI_SNR_PADID, MI_BOOL);
    MI_S32 (*OnSENSOR_DEBUG_GetCsiClk)(MI_U32, MI_U32 *, void *);
    MI_S32 (*OnSENSOR_DEBUG_SetCsiClk)(MI_U32, MI_U32);
    MI_U32 (*OnSENSOR_DEBUG_GetCsiClkRateByIdx)(MI_U32, MI_U32);
    MI_U32 (*OnSENSOR_DEBUG_GetCsiClkDfs)(MI_U32, MI_U8 *, MI_U8 *);
    MI_S32 (*OnSENSOR_DEBUG_GetCsiDbgMask)(void *);
    MI_S32 (*OnSENSOR_DEBUG_SetCsiDbgMask)(MI_U32, MI_U32);
    MI_S32 (*OnSENSOR_DEBUG_GetCsiRptMask)(void *);
    MI_S32 (*OnSENSOR_DEBUG_SetCsiRptMask)(MI_U32, MI_U32);
    MI_S32 (*OnSENSOR_DEBUG_GetCsiInts)(void *);
    MI_S32 (*OnSENSOR_DEBUG_SetCsiInts)(MI_U32);
    MI_S32 (*OnSENSOR_DEBUG_GetCsiInfo)(void *);
    MI_S32 (*OnSENSOR_DEBUG_SetCsiInfo)(MI_U32);
    MI_S32 (*OnSENSOR_DEBUG_GetSensorInfo)(void *);
    MI_S32 (*OnSENSOR_DEBUG_IrControl)(MI_U32, void *);
};

typedef struct MI_SENSOR_IMPL_ProcfsOps_s MI_SENSOR_IMPL_ProcfsOps_t;

struct MI_SENSOR_IMPL_ModDbgParams_s
{
    MI_SENSOR_IMPL_PadInfo_t (*pstSensorPadInfo)[3];
    MI_SENSOR_IMPL_ModuleCtlAttr_t *pstSensorModuleCtlAttr;
    MI_SENSOR_IMPL_ProcfsOps_t *pstSensorProcfsOps;
};

typedef struct MI_SENSOR_IMPL_ModDbgParams_s MI_SENSOR_IMPL_ModDbgParams_t;

struct MI_SENSOR_IMPL_PMBackupParam_s
{
    MI_U32 u32Planemode;
    MI_U32 u32ResIdx;
    MI_U32 u32PMStatus;
    MI_U32 u32Fps;
    MI_U32 u32HdrMode;
};

typedef struct MI_SENSOR_IMPL_PMBackupParam_s MI_SENSOR_IMPL_PMBackupParam_t;

typedef enum
{
    E_MI_SNR_PM_BACKUP_PLANEMODE = 0,
    E_MI_SNR_PM_BACKUP_RES_ID = 1,
    E_MI_SNR_PM_BACKUP_STR = 2,
    E_MI_SNR_PM_BACKUP_FPS = 3,
    E_MI_SNR_PM_BACKUP_HDRMODE = 4,
    E_MI_SNR_PM_BACKUP_MAX = 5,
} MI_SNR_PMBackupType_e;

#endif
