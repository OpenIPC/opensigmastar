#ifndef _IMPL_VIF_DRV_PUB_DRV_VIF_INTERNAL_H_
#define _IMPL_VIF_DRV_PUB_DRV_VIF_INTERNAL_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_VIF_INPUT_MASK_CLIENT_MI = 0,
    E_VIF_INPUT_MASK_CLIENT_SENSORIF = 1,
} VIF_InputMaskClient_e;

s32 DRV_VIF_GetRealtimeWorkCh(u32 *u32VifCh);

s32 DRV_VIF_Group2DevId(u8 u8GroupID, u8 *u8DevID);

s32 DRV_VIF_Dev2ChnId(u8 u8DevID, u8 *u8ChnID);

s32 DRV_VIF_GetDevIDByPipeID(u32 nVIFPipe, u32 *nVIFDev);

s32 DRV_VIF_SwitchRealtimeVifCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId);

u32 DRV_VIF_COMMON_ChnId2DevId(u32 nChnID);

s32 DRV_VIF_COMMON_InputMaskFrameSync(u32 ch, u32 OnOff, VIF_InputMaskClient_e eClient);

u8 DRV_VIF_COMMON_TriggerMaskChange(u32 ch);

s32 DRV_VIF_COMMON_InputMask(u32 nVIFDev, u32 OnOff, VIF_InputMaskClient_e eClient);

s32 DRV_VIF_COMMON_GetInputMask(u32 ch);

s32 DRV_VIF_Dev2GroupId(u32 u8DevID, u32 *u8GroupID);

u32 DRV_VIF_SetNucConfig(u32 nSNRPadID, u32 nWidth, u32 nHeight, u32 nH_Blank, u32 nV_Blank, u32 nF_Blank);

u32 DRV_VIF_SetNucSyncWord(u32 nSyncWordC0, u32 nSyncWordC1, u32 nSyncWordC2, u32 nSyncWordA, u32 nSyncWordB);

u32 DRV_VIF_SetNucClk(u8 nClkEn, u32 nDivRatio, u8 nClkInvEn);

u32 DRV_VIF_SetNucDeInit(void);

#endif
