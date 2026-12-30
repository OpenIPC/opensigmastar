#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_VIRTUAL_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_VIRTUAL_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "cam_os_wrapper.h"
#include "drv_vif_common.h"
#include "drv_vif_subdev.h"

#define VIF_VIRT_CHN_MAX 12
#define VIF_VIRT_INPUT_MAX 3

typedef enum
{
    E_VIF_VIRT_SWITCH_GPIO = 0,
    E_VIF_VIRT_SWITCH_FIFO_MUX = 1,
} VifVirtSwitchType_e;

typedef struct
{
    u32 id;
    u32 value;
} VifVirtSwitchCmd_t;

typedef struct
{
    struct CamOsListHead_t list_node;
    VifVirtSwitchType_e type;
    VifVirtSwitchCmd_t cmd;
} VifVirtSwitchItem_t;

typedef struct
{
    struct CamOsListHead_t list_node;
    u32 chn_id;
} VifVirtChnItem_t;

s32 DRV_VIF_VirtInit(void);

void DRV_VIF_VirtDeInit(void);

s32 DRV_VIF_VirtAddChSwitchListItem(u32 chn_id);

s32 DRV_VIF_VirtAddInputMapItem(u32 virt_input_id, u32 phy_input_id);

s32 DRV_VIF_VirtAddGpioSwitchItem(u32 virt_chn_id, u32 gpio, u32 level);

s32 DRV_VIF_VirtAddFifoMuxSwitchItem(u32 virt_chn_id, u32 afifo_id, u32 phy_chn_id);

s32 DRV_VIF_VirtCheckListAddExternalCmd(u32 virt_chn_id, u32 phy_chn_id);

s32 DRV_VIF_VirtCheckListAddFifoMuxCmd(u32 phy_chn_id, u32 afifo_id);

u32 DRV_VIF_VirtGetCurRealtimeChn(u32 phy_chn_id);

s32 DRV_VIF_VirtGetNextRealtimeChn(u32 virt_chn_id, u32 *next_chn_id);

u32 DRV_VIF_VirtInputIdTransToPhyId(u32 virt_input_id);

u32 DRV_VIF_InputIdTransToFristVirtId(u32 phy_input_id);

u32 DRV_VIF_VirtChnIdTransToPhyId(u32 virt_chn_id);

u32 DRV_VIF_ChnIdTransToFristVirtChId(u32 phy_chn_id);

u32 DRV_VIF_VirtOutputIdTransToPhyId(u32 virt_output_id);

s32 DRV_VIF_VirtSwitchRealtimeWorkCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId);

#endif
