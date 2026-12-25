#include "cam_os_wrapper.h"
#include "../../pub/drv_vif_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "../../inc/drv_vif_devtree.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_link.h"
#include "../../inc/drv_vif_virtual.h"

inline s32 DRV_VIF_COMMON_InputMask(u32 nVIFDev, u32 OnOff, VIF_InputMaskClient_e eClient);

s32 DRV_VIF_Group2DevId(u8 u8GroupID, u8 *u8DevID)
{
    *u8DevID = u8GroupID * 4;
    return 0;
}

s32 DRV_VIF_Dev2ChnId(u8 u8DevID, u8 *u8ChnID)
{
    *u8ChnID = u8DevID;
    return 0;
}

s32 DRV_VIF_GetDevIDByPipeID(u32 nVIFPipe, u32 *nVIFDev)
{
    VifSubdev_t *chn_sd;

    if (nVIFPipe > 2)
        return -1;

    chn_sd = DRV_VIF_FindSrcSubdevByDestSubdev(DRV_VIF_LinkGetSubdevByOutputId(DRV_VIF_PhyIdMappingSwId(nVIFPipe, 1, 2, 3)));
    if (!chn_sd)
    {
        *nVIFDev = 0xFF;
        return -1;
    }
    *nVIFDev = chn_sd->subdev_id;
    return 0;
}

s32 DRV_VIF_SwitchRealtimeVifCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId)
{
    return DRV_VIF_VirtSwitchRealtimeWorkCh(IspDevId, pCmdqIfHnd, ispPipeId, VifChnId);
}

u32 DRV_VIF_COMMON_ChnId2DevId(u32 nChnID)
{
    return nChnID;
}

s32 DRV_VIF_COMMON_InputMaskFrameSync(u32 ch, u32 OnOff, VIF_InputMaskClient_e eClient)
{
    return DRV_VIF_COMMON_InputMask(ch, OnOff, eClient);
}

u8 DRV_VIF_COMMON_TriggerMaskChange(u32 ch)
{
    return 0;
}

inline s32 DRV_VIF_COMMON_InputMask(u32 nVIFDev, u32 OnOff, VIF_InputMaskClient_e eClient)
{
    return -1;
}

s32 DRV_VIF_COMMON_GetInputMask(u32 ch)
{
    return -1;
}

s32 DRV_VIF_Dev2GroupId(u32 u8DevID, u32 *u8GroupID)
{
    *u8GroupID = u8DevID / 4;
    return 0;
}

u32 DRV_VIF_SetNucConfig(u32 nSNRPadID, u32 nWidth, u32 nHeight, u32 nH_Blank, u32 nV_Blank, u32 nF_Blank)
{
    return 0;
}

u32 DRV_VIF_SetNucSyncWord(u32 nSyncWordC0, u32 nSyncWordC1, u32 nSyncWordC2, u32 nSyncWordA, u32 nSyncWordB)
{
    return 0;
}

u32 DRV_VIF_SetNucClk(u8 nClkEn, u32 nDivRatio, u8 nClkInvEn)
{
    return 0;
}

u32 DRV_VIF_SetNucDeInit(void)
{
    return 0;
}
