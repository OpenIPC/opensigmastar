#ifndef _IMPL_SYS_MI_SYS_MMA_H_
#define _IMPL_SYS_MI_SYS_MMA_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../mhal/include/common/mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_Mma_ConfigDevChnPrivateHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize);

MI_S32 MI_SYS_Mma_ConfigPrivatePool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr);

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr);

MI_S32 MI_SYS_Mma_AllocByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

MI_S32 MI_SYS_Mma_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 MI_SYS_Mma_Free(MI_PHY phyAddr);

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig);

MI_S32 MI_SYS_Mma_AllocSubHeap(MI_SYS_ModDev_t *pstModDev, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

MI_BOOL MI_SYS_Mma_PhyAddrIsInMmaHeapRange(MI_PHY phyAddr, MI_U32 u32Size);

#endif
