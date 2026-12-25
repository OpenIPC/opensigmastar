#ifndef _IMPL_SYS_MI_SYS_MMA_H_
#define _IMPL_SYS_MI_SYS_MMA_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../common/hal_common/mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_Mma_ConfigDevChnPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);

MI_S32 MI_SYS_Mma_ConfigPrivatePool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_PHY phyAddr);

MI_S32 MI_SYS_Mma_AllocByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

MI_S32 MI_SYS_Mma_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 MI_SYS_Mma_Free(MI_PHY phyAddr);

MI_S32 MI_SYS_Mma_AllocSubHeap(MI_SYS_ModDev_t *pstModDev, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

MI_BOOL MI_SYS_Mma_PhyAddrIsInMmaHeapRange(MI_PHY phyAddr, MI_U32 u32Size);

MI_S32 MI_SYS_Mma_ConfigChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);

MI_S32 MI_SYS_Mma_ConfigEarlyInitPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);

MI_S32 MI_SYS_Mma_ConfigEarlyInitChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port);

MI_S32 MI_SYS_Mma_ConfigModDevRingPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U8 *u8MMAHeapName, MI_BOOL bCreate, MI_U16 u16MaxWidth, MI_U16 u16MaxHeight, MI_U16 u16RingLine);

#endif
