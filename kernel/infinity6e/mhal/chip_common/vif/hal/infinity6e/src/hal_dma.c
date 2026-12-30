#include "cam_os_wrapper.h"
#include "../pub/vif_datatype.h"
#include "../../../drv/inc/vif_common.h"
#include "../pub/hal_dma.h"
#include "../../../drv/inc/vif_log.h"

void HalDmaSetBaseAddr(void);
void HalDma_Uninit(void);
s32 HalDma_GlobalEnable(void);
s32 HalDma_EnableGroup(u32 uGroup);
s32 HalDma_DisableGroup(u32 uGroup);
s32 HalDma_ConfigGroup(u32 uGroup, u32 uMaxChns);
s32 HalDma_Config(u32 uCh, WdmaCropParam_t *ptCrop, u32 uMiuBaseY, u32 uMiuBaseC);
s32 HalDma_ConfigSub(u32 uCh, WdmaCropParam_t *ptCrop, u32 uMiuBaseY, u32 uMiuBaseC);
s32 HalDma_Trigger(u32 uCh, WdmaTrigMode_e eMode);
s32 HalDma_TriggerSub(u32 uCh, WdmaTrigMode_e eMode);
s32 HalDma_EnableIrq(u32 nCh);
s32 HalDma_DmaMaskEnable(u32 nCh, u8 enable);
s32 HalDma_DisableIrq(u32 nCh);
s32 HalDma_DmaDoneCmdQEnableIrq(u32 nCh);
s32 HalDma_DmaDoneCmdQDisableIrq(u32 nCh);
s32 HalDma_MaskOutput(u32 uCh, u8 uMask);
s32 HalDma_MaskOutputSub(u32 uCh, u8 uMask);
s32 HalDma_SetOutputAddr(u32 uCh, u32 uOutAddrY, u32 uOutAddrC, u32 uPitch);
s32 HalDma_SetOutputAddrSub(u32 uCh, u32 uOutAddrY, u32 uOutAddrC, u32 uPitch);
u8 HalDma_LineCntIrqFinalStatus(VIF_CHANNEL_e ch);
void HalDma_LineCntIrqMask(VIF_CHANNEL_e ch, u8 mask, u8 on_off);
void HalDma_LineCntIrqClr(VIF_CHANNEL_e ch, u8 mask);
void HalDma_SetDmaLineCnt(VIF_CHANNEL_e ch, u16 cntY, u16 cntC, u16 cnty, u16 cntc);

void HalDmaSetBaseAddr(void)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x1d);
        return;
    }
}

void HalDma_Uninit(void)
{
}

s32 HalDma_GlobalEnable(void)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x68);
    return 0;
}

s32 HalDma_EnableGroup(u32 uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x85);
    return 0;
}

s32 HalDma_DisableGroup(u32 uGroup)
{
    return 0;
}

s32 HalDma_ConfigGroup(u32 uGroup, u32 uMaxChns)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xb6);
    return 0;
}

s32 HalDma_Config(u32 uCh, WdmaCropParam_t *ptCrop, u32 uMiuBaseY, u32 uMiuBaseC)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x123);
    return 0;
}

s32 HalDma_ConfigSub(u32 uCh, WdmaCropParam_t *ptCrop, u32 uMiuBaseY, u32 uMiuBaseC)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x145);
    return 0;
}

s32 HalDma_Trigger(u32 uCh, WdmaTrigMode_e eMode)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x183);
    return 0;
}

s32 HalDma_TriggerSub(u32 uCh, WdmaTrigMode_e eMode)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x1b5);
    return 0;
}

s32 HalDma_EnableIrq(u32 nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x1e8);
    return 0;
}

s32 HalDma_DmaMaskEnable(u32 nCh, u8 enable)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x20f);
    return 0;
}

s32 HalDma_DisableIrq(u32 nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x21e);
    return 0;
}

s32 HalDma_DmaDoneCmdQEnableIrq(u32 nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x22a);
    return 0;
}

s32 HalDma_DmaDoneCmdQDisableIrq(u32 nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x236);
    return 0;
}

s32 HalDma_MaskOutput(u32 uCh, u8 uMask)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x244);
    return 0;
}

s32 HalDma_MaskOutputSub(u32 uCh, u8 uMask)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,600);
    return 0;
}

s32 HalDma_SetOutputAddr(u32 uCh, u32 uOutAddrY, u32 uOutAddrC, u32 uPitch)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x26c);
    return 0;
}

s32 HalDma_SetOutputAddrSub(u32 uCh, u32 uOutAddrY, u32 uOutAddrC, u32 uPitch)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x27a) ;
    return 0;
}

u8 HalDma_LineCntIrqFinalStatus(VIF_CHANNEL_e ch)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x288);
    return 0;
}

void HalDma_LineCntIrqMask(VIF_CHANNEL_e ch, u8 mask, u8 on_off)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2b9);
        return;
    }
}

void HalDma_LineCntIrqClr(VIF_CHANNEL_e ch, u8 mask)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2fb);
        return;
    }
}

void HalDma_SetDmaLineCnt(VIF_CHANNEL_e ch, u16 cntY, u16 cntC, u16 cnty, u16 cntc)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x32d);
        return;
    }
}

