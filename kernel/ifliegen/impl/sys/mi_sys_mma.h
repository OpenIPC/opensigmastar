#ifndef _MI_SYS_MMA_H_
#define _MI_SYS_MMA_H_

typedef struct MI_SYS_GlobalPrivPoolConfig_s MI_SYS_GlobalPrivPoolConfig_t;
typedef struct MI_SYS_IMPL_ModDev_s MI_SYS_IMPL_ModDev_t;
typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;

#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"

MI_S32 MI_SYS_MMA_ConfigDevChnPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);

MI_S32 MI_SYS_MMA_ConfigPrivatePool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller);

MI_S32 MI_SYS_MMA_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, mi_sys_AllocInfo_t *pstAllocInfo);

MI_S32 MI_SYS_MMA_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, mi_sys_AllocInfo_t *pstAllocInfo);

MI_S32 MI_SYS_MMA_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr);

MI_S32 MI_SYS_MMA_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_PHY phyAddr);

MI_S32 MI_SYS_MMA_AllocByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, mi_sys_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

MI_S32 MI_SYS_Mma_Free(MI_PHY phyAddr);

MI_S32 MI_SYS_MMA_AllocSubHeap(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

#endif
