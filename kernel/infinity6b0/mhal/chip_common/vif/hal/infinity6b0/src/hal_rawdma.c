#include "../pub/hal_dma.h"
#include "../../../drv/inc/vif_log.h"
#include "cam_os_wrapper.h"
#include "../../../drv/inc/vif_common.h"

int HalRawDma_GlobalEnable(void);
int HalRawDma_GroupReset(unsigned int uGroup);
int HalRawDma_GroupEnable(unsigned int uGroup);
int HalRawDma_GroupDisable(unsigned int uGroup);
int HalRawDma_Config(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBase);
int HalRawDma_Trigger(unsigned int uCh, WdmaTrigMode_e eMode);

int HalRawDma_GlobalEnable(void)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x1b);
    return 0;
}

int HalRawDma_GroupReset(unsigned int uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x37);
    return 0;
}

int HalRawDma_GroupEnable(unsigned int uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x5d);
    return 0;
}

int HalRawDma_GroupDisable(unsigned int uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xa3);
    return 0;
}

int HalRawDma_Config(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBase)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xce);
    return 0;
}

int HalRawDma_Trigger(unsigned int uCh, WdmaTrigMode_e eMode)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xf5);
    return 0;
}

