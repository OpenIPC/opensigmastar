#include "../pub/hal_dma.h"
#include "../../../drv/inc/vif_common.h"
#include "../../../drv/inc/vif_log.h"
#include "cam_os_wrapper.h"

int HalRawDma_GlobalEnable(void);
int HalRawDma_GroupReset(u32 uGroup);
int HalRawDma_GroupEnable(u32 uGroup);
int HalRawDma_GroupDisable(u32 uGroup);
int HalRawDma_Config(u32 uCh, WdmaCropParam_t *ptCrop, u32 uMiuBase);
int HalRawDma_Trigger(u32 uCh, WdmaTrigMode_e eMode);

int HalRawDma_GlobalEnable(void)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x1b);
    return 0;
}

int HalRawDma_GroupReset(u32 uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x37);
    return 0;
}

int HalRawDma_GroupEnable(u32 uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x5d);
    return 0;
}

int HalRawDma_GroupDisable(u32 uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xa3);
    return 0;
}

int HalRawDma_Config(u32 uCh, WdmaCropParam_t *ptCrop, u32 uMiuBase)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xce);
    return 0;
}

int HalRawDma_Trigger(u32 uCh, WdmaTrigMode_e eMode)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xf5);
    return 0;
}

