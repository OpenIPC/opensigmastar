#ifndef _MI_DUMMY_IMPL_H_
#define _MI_DUMMY_IMPL_H_

typedef struct MI_DUMMY_IMPL_InitParam_s MI_DUMMY_IMPL_InitParam_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct mi_dummy_ChnParams_s mi_dummy_ChnParams_t;
typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;

#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_DUMMY_IMPL_Insmod(void);

MI_S32 MI_DUMMY_IMPL_MsDelay(MI_U32 ms);

MI_S32 MI_DUMMY_IMPL_GetPoll(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate, MI_S32 s32Fd);

MI_S32 MI_DUMMY_IMPL_GetStream(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32ChnId);

MI_S32 MI_DUMMY_IMPL_CreateChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid);

MI_S32 MI_DUMMY_IMPL_DestroyChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid);

MI_S32 MI_DUMMY_IMPL_StartChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid);

MI_S32 MI_DUMMY_IMPL_StopChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid);

MI_S32 MI_DUMMY_IMPL_SetChnParam(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, mi_dummy_ChnParams_t *pstChnParams);

MI_S32 MI_DUMMY_IMPL_SetMiuProtect(MI_U8 *pu8MmaHeapName, MI_U32 *pu32ClientId, MI_U32 u32ClientIdNum, MI_S32 flag);

MI_S32 MI_DUMMY_IMPL_Init(void);

MI_S32 MI_DUMMY_IMPL_DeInit(void);

MI_S32 MI_DUMMY_IMPL_InitDev(MI_DUMMY_IMPL_InitParam_t *pstInitParam);

MI_S32 MI_DUMMY_IMPL_DeInitDev(MI_ModuleId_e eModuleId, MI_U8 u8DevId);

MI_S32 MI_DUMMY_IMPL_InitDevRel(MI_DUMMY_IMPL_InitParam_t *pstInitParam);

MI_S32 MI_DUMMY_IMPL_GetModuleHeapName(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

MI_S32 MI_DUMMY_IMPL_PrivateAllocBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, mi_sys_AllocInfo_t *pstAllocInfo);

MI_S32 MI_DUMMY_IMPL_PrivateFreeBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_PHY phyAddr);

MI_S32 MI_DUMMY_IMPL_SetInputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf);

MI_S32 MI_DUMMY_IMPL_SetOutputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf);

MI_S32 MI_DUMMY_IMPL_ConfigCmdqTimeoutTag(MI_S32 s32CmdqTimeoutGapConfig, MI_S32 s32EventCmdConfig);

MI_S32 MI_DUMMY_IMPL_GetInputPortFrameRate(MI_ModuleId_e eModuleId, MI_U8 u32DevId, MI_U16 u16ChnId, MI_U32 u32PortId, mi_sys_FrameRate_t *pstFrameRate);

MI_S32 MI_DUMMY_IMPL_GetOutputPortFrameRate(MI_ModuleId_e eModuleId, MI_U8 u32DevId, MI_U16 u16ChnId, MI_U32 u32PortId, mi_sys_FrameRate_t *pstFrameRate);

#endif
