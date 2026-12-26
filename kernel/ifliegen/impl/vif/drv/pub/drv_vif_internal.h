#ifndef _DRV_VIF_INTERNAL_H_
#define _DRV_VIF_INTERNAL_H_


#include "cam_os_wrapper.h"

typedef enum
{
    E_VIF_INPUT_MASK_CLIENT_MI = 0,
    E_VIF_INPUT_MASK_CLIENT_SENSORIF = 1,
} VifInputMaskClient_e;

typedef enum
{
    E_VIF_CRC_OFF = 0,
    E_VIF_CRC_FRM_LAST = 1,
    E_VIF_CRC_AFTER_FRM = 2,
    E_VIF_RGB_ONLY_CAL = 3,
} VifCrcMode_e;

s32 DRV_VIF_Dev2GroupId(u32 u8DevID, u32 *u8GroupID);

s32 DRV_VIF_Group2DevId(u8 u8GroupID, u8 *u8DevID);

s32 DRV_VIF_Dev2ChnId(u8 u8DevID, u8 *u8ChnID);

s32 DRV_VIF_GetDevIDByPipeID(u32 nVIFPipe, u32 *nVIFDev);

s32 DRV_VIF_SwitchRealtimeVifCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId, u32 type);

u32 DRV_VIF_CommonChnId2DevId(u32 nChnID);

u8 DRV_VIF_CommonTriggerMaskChange(u32 ch);

s32 DRV_VIF_CommonInputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

s32 DRV_VIF_CommonInputMask(u32 nVIFDev, u32 OnOff, VifInputMaskClient_e eClient);

s32 DRV_VIF_CommonGetInputMask(u32 ch);

u32 DRV_VIF_SetNucConfig(u32 nSNRPadID, u32 nWidth, u32 nHeight, u32 nH_Blank, u32 nV_Blank, u32 nF_Blank);

u32 DRV_VIF_SetNucSyncWord(u32 nSyncWordC0, u32 nSyncWordC1, u32 nSyncWordC2, u32 nSyncWordA, u32 nSyncWordB);

u32 DRV_VIF_SetNucClk(u8 nClkEn, u32 nDivRatio, u8 nClkInvEn);

u32 DRV_VIF_SetNucDeInit(void);

#endif
