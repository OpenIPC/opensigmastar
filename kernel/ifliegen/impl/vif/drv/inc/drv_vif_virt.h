#ifndef _DRV_VIF_VIRT_H_
#define _DRV_VIF_VIRT_H_

struct CamOsListHead_t;

#include "cam_os_wrapper.h"

typedef struct
{
    struct CamOsListHead_t cmd_list_head;
    u64 cmd_hash;
} switch_cmds_t;

s32 DRV_VIF_VirtInit(void);

void DRV_VIF_VirtDeInit(void);

s32 DRV_VIF_VirtAddInputMapItem(u32 virt_input_id, u32 phyInputId);

s32 DRV_VIF_VirtAddGpioSwitchItem(u32 virtChId, u32 gpio_no, u32 gpio_value);

s32 DRV_VIF_VirtAddFifoMuxSwitchItem(u32 virtChId, u32 afifo_id, u32 afifo_sel);

s32 DRV_VIF_VirtCheckListAddExternalCmd(u32 virtChId, u32 phyChId);

s32 DRV_VIF_VirtCheckListAddFifoMuxCmd(u32 phy_chn_id, u32 afifo_id);

s32 DRV_VIF_VirtSwitchRealtimeWorkCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId);

s32 DRV_VIF_VirtGetNextRealtimeChn(u32 cur_ch_id, u32 *next_ch_id);

s32 DRV_VIF_VirtGetPrevRealtimeChn(u32 cur_ch_id, u32 *prev_ch_id);

u32 DRV_VIF_VirtGetCurRealtimeChn(u32 phyChId);

u32 DRV_VIF_VirtInputIdTransToPhyId(u32 input_id);

u32 DRV_VIF_VirtChnIdTransToPhyId(u32 chn_id);

u32 DRV_VIF_VirtOutputIdTransToPhyId(u32 output_id);

u32 DRV_VIF_ChnIdTransToFirstVirtChId(u32 phy_chn_id);

#endif
