#include <linux/module.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_ldc.h"
#include "../../../hal/common/pub/hal_ldc_def_all.h"
#include "../../pub/drv_ldc.h"

long unsigned int DRV_LDC_GetFileSize(void *pfp);

MS_S32 MHAL_LDC_CreateDevice(MS_U32 u32DevId, MHAL_LDC_DEV_HANDLE *ppDevHandle);
MS_S32 MHAL_LDC_DestroyDevice(MHAL_LDC_DEV_HANDLE pDevHandle);
MS_S32 MHAL_LDC_GetDevConfig(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, void *pvParam);
MS_S32 MHAL_LDC_CreateInstance(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_LDC_INST_HANDLE *ppInstHandle);
MS_S32 MHAL_LDC_DestroyInstance(MHAL_LDC_INST_HANDLE pInstHandle);
MS_S32 MHAL_LDC_SetFrmAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
MS_S32 MHAL_LDC_SetBlkAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_BLK_CONFIG_T *pstBlkCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
MS_S32 MHAL_LDC_SetWDmaAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
MS_S32 MHAL_LDC_SetBlkFence(MHAL_LDC_INST_HANDLE pInstHandle, MS_U32 u32Fence);
MS_S32 MHAL_LDC_Trigger(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
MS_S32 MHAL_LDC_ReTrigger(MHAL_LDC_INST_HANDLE pInstHandle);
MS_S32 MHAL_LDC_IsrProc(MHAL_LDC_DEV_HANDLE pDevHandle);

EXPORT_SYMBOL(MHAL_LDC_CreateDevice);
EXPORT_SYMBOL(MHAL_LDC_DestroyDevice);
EXPORT_SYMBOL(MHAL_LDC_GetDevConfig);
EXPORT_SYMBOL(MHAL_LDC_CreateInstance);
EXPORT_SYMBOL(MHAL_LDC_DestroyInstance);
EXPORT_SYMBOL(MHAL_LDC_SetFrmAttr);
EXPORT_SYMBOL(MHAL_LDC_SetBlkAttr);
EXPORT_SYMBOL(MHAL_LDC_SetWDmaAttr);
EXPORT_SYMBOL(MHAL_LDC_SetBlkFence);
EXPORT_SYMBOL(MHAL_LDC_Trigger);
EXPORT_SYMBOL(MHAL_LDC_ReTrigger);
EXPORT_SYMBOL(MHAL_LDC_IsrProc);
EXPORT_SYMBOL(DRV_LDC_GetFileSize);
