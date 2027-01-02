#include <stddef.h>
#include "ai_ioctl.h"
#include "cam_os_wrapper.h"
#include "mi_print.h"
#include "mi_syscall.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(CamOsRwsem_t, 36);
CHECK_OFF(CamOsRwsem_t, nPriv, 0);
CHECK_SIZE(CamOsMutex_t, 32);
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_AI_SetPubAttr_s, 56);
CHECK_OFF(struct MI_AI_SetPubAttr_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_SetPubAttr_s, stAttr, 4);
CHECK_SIZE(MI_AI_SetPubAttr_t, 56);
CHECK_OFF(MI_AI_SetPubAttr_t, AiDevId, 0);
CHECK_OFF(MI_AI_SetPubAttr_t, stAttr, 4);
CHECK_SIZE(struct MI_AI_GetPubAttr_s, 56);
CHECK_OFF(struct MI_AI_GetPubAttr_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_GetPubAttr_s, stAttr, 4);
CHECK_SIZE(MI_AI_GetPubAttr_t, 56);
CHECK_OFF(MI_AI_GetPubAttr_t, AiDevId, 0);
CHECK_OFF(MI_AI_GetPubAttr_t, stAttr, 4);
CHECK_SIZE(struct MI_AI_EnableChn_s, 8);
CHECK_OFF(struct MI_AI_EnableChn_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_EnableChn_s, AiChn, 4);
CHECK_SIZE(MI_AI_EnableChn_t, 8);
CHECK_OFF(MI_AI_EnableChn_t, AiDevId, 0);
CHECK_OFF(MI_AI_EnableChn_t, AiChn, 4);
CHECK_SIZE(struct MI_AI_DisableChn_s, 8);
CHECK_OFF(struct MI_AI_DisableChn_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_DisableChn_s, AiChn, 4);
CHECK_SIZE(MI_AI_DisableChn_t, 8);
CHECK_OFF(MI_AI_DisableChn_t, AiDevId, 0);
CHECK_OFF(MI_AI_DisableChn_t, AiChn, 4);
CHECK_SIZE(struct MI_AI_SetChnParam_s, 20);
CHECK_OFF(struct MI_AI_SetChnParam_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_SetChnParam_s, AiChn, 4);
CHECK_OFF(struct MI_AI_SetChnParam_s, stChnParam, 8);
CHECK_SIZE(MI_AI_SetChnParam_t, 20);
CHECK_OFF(MI_AI_SetChnParam_t, AiDevId, 0);
CHECK_OFF(MI_AI_SetChnParam_t, AiChn, 4);
CHECK_OFF(MI_AI_SetChnParam_t, stChnParam, 8);
CHECK_SIZE(struct MI_AI_GetChnParam_s, 20);
CHECK_OFF(struct MI_AI_GetChnParam_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_GetChnParam_s, AiChn, 4);
CHECK_OFF(struct MI_AI_GetChnParam_s, stChnParam, 8);
CHECK_SIZE(MI_AI_GetChnParam_t, 20);
CHECK_OFF(MI_AI_GetChnParam_t, AiDevId, 0);
CHECK_OFF(MI_AI_GetChnParam_t, AiChn, 4);
CHECK_OFF(MI_AI_GetChnParam_t, stChnParam, 8);
CHECK_SIZE(struct MI_AI_SetVqeVolume_s, 12);
CHECK_OFF(struct MI_AI_SetVqeVolume_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_SetVqeVolume_s, AiChn, 4);
CHECK_OFF(struct MI_AI_SetVqeVolume_s, s32VolumeDb, 8);
CHECK_SIZE(MI_AI_SetVqeVolume_t, 12);
CHECK_OFF(MI_AI_SetVqeVolume_t, AiDevId, 0);
CHECK_OFF(MI_AI_SetVqeVolume_t, AiChn, 4);
CHECK_OFF(MI_AI_SetVqeVolume_t, s32VolumeDb, 8);
CHECK_SIZE(struct MI_AI_GetVqeVolume_s, 12);
CHECK_OFF(struct MI_AI_GetVqeVolume_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_GetVqeVolume_s, AiChn, 4);
CHECK_OFF(struct MI_AI_GetVqeVolume_s, s32VolumeDb, 8);
CHECK_SIZE(MI_AI_GetVqeVolume_t, 12);
CHECK_OFF(MI_AI_GetVqeVolume_t, AiDevId, 0);
CHECK_OFF(MI_AI_GetVqeVolume_t, AiChn, 4);
CHECK_OFF(MI_AI_GetVqeVolume_t, s32VolumeDb, 8);
CHECK_SIZE(struct MI_AI_SetExtAecChn_s, 12);
CHECK_OFF(struct MI_AI_SetExtAecChn_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_SetExtAecChn_s, AiChn, 4);
CHECK_OFF(struct MI_AI_SetExtAecChn_s, AiAECSndChn, 8);
CHECK_SIZE(MI_AI_SetExtAecChn_t, 12);
CHECK_OFF(MI_AI_SetExtAecChn_t, AiDevId, 0);
CHECK_OFF(MI_AI_SetExtAecChn_t, AiChn, 4);
CHECK_OFF(MI_AI_SetExtAecChn_t, AiAECSndChn, 8);
CHECK_SIZE(struct MI_AI_GetChipDevNum_s, 1);
CHECK_OFF(struct MI_AI_GetChipDevNum_s, u8ChipDevNum, 0);
CHECK_SIZE(MI_AI_GetChipDevNum_t, 1);
CHECK_OFF(MI_AI_GetChipDevNum_t, u8ChipDevNum, 0);
CHECK_SIZE(struct MI_AI_MuteChn_s, 12);
CHECK_OFF(struct MI_AI_MuteChn_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_MuteChn_s, AiChn, 4);
CHECK_OFF(struct MI_AI_MuteChn_s, bMute, 8);
CHECK_SIZE(MI_AI_MuteChn_t, 12);
CHECK_OFF(MI_AI_MuteChn_t, AiDevId, 0);
CHECK_OFF(MI_AI_MuteChn_t, AiChn, 4);
CHECK_OFF(MI_AI_MuteChn_t, bMute, 8);
CHECK_SIZE(struct MI_AI_GetChnMuteStatus_s, 12);
CHECK_OFF(struct MI_AI_GetChnMuteStatus_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_GetChnMuteStatus_s, AiChn, 4);
CHECK_OFF(struct MI_AI_GetChnMuteStatus_s, bMute, 8);
CHECK_SIZE(MI_AI_GetChnMuteStatus_t, 12);
CHECK_OFF(MI_AI_GetChnMuteStatus_t, AiDevId, 0);
CHECK_OFF(MI_AI_GetChnMuteStatus_t, AiChn, 4);
CHECK_OFF(MI_AI_GetChnMuteStatus_t, bMute, 8);
CHECK_SIZE(struct MI_AI_GetChnDataInfo_s, 16);
CHECK_OFF(struct MI_AI_GetChnDataInfo_s, AiDevId, 0);
CHECK_OFF(struct MI_AI_GetChnDataInfo_s, AiChn, 4);
CHECK_OFF(struct MI_AI_GetChnDataInfo_s, u32MicDataChnCnt, 8);
CHECK_OFF(struct MI_AI_GetChnDataInfo_s, u32SrcDataChnCnt, 12);
CHECK_SIZE(MI_AI_GetChnDataInfo_t, 16);
CHECK_OFF(MI_AI_GetChnDataInfo_t, AiDevId, 0);
CHECK_OFF(MI_AI_GetChnDataInfo_t, AiChn, 4);
CHECK_OFF(MI_AI_GetChnDataInfo_t, u32MicDataChnCnt, 8);
CHECK_OFF(MI_AI_GetChnDataInfo_t, u32SrcDataChnCnt, 12);
}
