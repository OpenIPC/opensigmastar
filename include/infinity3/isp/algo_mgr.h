#ifndef _ALGO_MGR_H_
#define _ALGO_MGR_H_

#include "hal_ms_isp.h"
#include "drv_cam_iq.h"
#include "drv_cam_autowhitebalance.h"
#include "drv_cam_autoexposure.h"
#include "MsTypes.h"

typedef struct
{
    s32 i4XVector;
    u32 u4XConf;
    s32 i4YVector;
    u32 u4YConf;
    u32 u4SAD;
} AlgoMV;

typedef struct
{
    IQ_BLK_ENUM ip_ind;
    IQ_PARA_CODE mod;
} ALGOIQ;

typedef struct
{
    u8 uAvgR;
    u8 uAvgG;
    u8 uAvgB;
} AlgoAvgRGB;

typedef enum
{
    eALGO3A_AE = 0,
    eALGO3A_AWB = 1,
    eALGO3A_AF = 2,
} Algo3A;

u32 AlgoMgr_GetAEWin(ISP_AEAWB_WIN *pWIN);
u32 AlgoMgr_GetGain(u32 *, bool *);
u32 AlgoMgr_GetExpoValue(u32 *u4FNx10, u32 *u4SenosrGain, u32 *u4ISPGain, u32 *u4US);
u16 AlgoMgr_GetIRReference();
u32 AlgoMgr_GetWBGains(u32 *u4RGain, u32 *u4GGain, u32 *u4BGain);
s32 AlgoMgr_GetBV(void);
u32 AlgoMgr_SetAEScene(AE_SCENE);
u8 AlgoMgr_GetAEHistMaxY();
u32 AlgoMgr_GetMV(AlgoMV *);
u32 AlgoMgr_GetColorTemp();
s32 AlgoMgr_GetDayNightSwitchIndex();
u32 AlgoMgr_SetAWBApiMode(AWB_API_MODE);
u32 AlgoMgr_GetModuleFN(u32 *);
u32 AlgoMgr_GetIQIsoInd(void);
u32 AlgoMgr_SetIQIsoInd(u8);
u32 AlgoMgr_PQTOOL_IQTrigger(ALGOIQ);
u32 AlgoMgr_IQApiReset(IQ_OMX_ENUM);
u32 AlgoMgr_GetAvgRGB(AlgoAvgRGB *);
u32 AlgoMgr_GetAE_WDRRatio(u32 *);
bool AlgoMgr_Check3ATrigger(Algo3A);

#endif
