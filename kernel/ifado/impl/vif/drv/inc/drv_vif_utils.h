#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_UTILS_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_UTILS_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "../pub/drv_vif_datatype.h"
#include "cam_os_wrapper.h"

int vif_inirq(void);

void *vif_module_get_clk_hd(u32 core_id, enum vif_clk_type clk_type);

int vif_irq_of_parse_and_map(int cnt);

int vif_request_irq(unsigned int virq, const char *name, void *dev);

void vif_free_irq(unsigned int virq, void *dev);

int vif_devnode_init(void);

int vif_register_misc_device(void);

void vif_unregister_misc_device(void);

u8 VifRegBitShift(u16 nBitmask);

int DRV_VIF_ClkCtrl(u32 core_id, enum vif_clk_type clk_type, u8 enable);

int DRV_VIF_ClkSetRate(u32 core_id, enum vif_clk_type clk_type, u32 rate);

int DRV_VIF_ClkGetPreRate(u32 core_id, enum vif_clk_type clk_type, u32 *prate);

s32 DRV_VIF_ClkSetPreRate(u32 core_id, enum vif_clk_type clk_type, u32 rate);

s32 DRV_VIF_ClkGetNodeRate(u32 core_id, enum vif_clk_type clk_type, u32 *pu32Rate);

u32 DRV_VIF_CLK_GetRateByIdx(u32 core_id, enum vif_clk_type clk_type, u32 idx);

u32 DRV_VIF_CLK_GetClkDfs(u32 core_id, enum vif_clk_type clk_type, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator);

s32 DRV_VIF_SwIdMappingPhyId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits);

s32 DRV_VIF_PhyIdMappingSwId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits);

u64 DRV_VIF_GetUsTimeStamp(void);

void DRV_VIF_FrameCalculatePts(DRV_VIF_FrameInfoList_t *frame_list, u64 pts_before, u64 pts_after);

#endif
