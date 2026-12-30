#include "../pub/hal_dma.h"
#include "../pub/vif_datatype.h"
#include "../../../drv/inc/vif_log.h"
#include "cam_os_wrapper.h"
#include "../../../drv/inc/vif_common.h"

void HalDmaSetBaseAddr(void);
void HalDma_Uninit(void);
int HalDma_GlobalEnable(void);
int HalDma_EnableGroup(unsigned int uGroup);
int HalDma_DisableGroup(unsigned int uGroup);
int HalDma_ConfigGroup(unsigned int uGroup, unsigned int uMaxChns);
int HalDma_Config(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBaseY, unsigned int uMiuBaseC);
int HalDma_ConfigSub(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBaseY, unsigned int uMiuBaseC);
int HalDma_Trigger(unsigned int uCh, WdmaTrigMode_e eMode);
int HalDma_TriggerSub(unsigned int uCh, WdmaTrigMode_e eMode);
int HalDma_EnableIrq(unsigned int nCh);
int HalDma_DmaMaskEnable(unsigned int nCh, unsigned char enable);
int HalDma_DisableIrq(unsigned int nCh);
int HalDma_DmaDoneCmdQEnableIrq(unsigned int nCh);
int HalDma_DmaDoneCmdQDisableIrq(unsigned int nCh);
int HalDma_MaskOutput(unsigned int uCh, unsigned char uMask);
int HalDma_MaskOutputSub(unsigned int uCh, unsigned char uMask);
int HalDma_SetOutputAddr(unsigned int uCh, unsigned int uOutAddrY, unsigned int uOutAddrC, unsigned int uPitch);
int HalDma_SetOutputAddrSub(unsigned int uCh, unsigned int uOutAddrY, unsigned int uOutAddrC, unsigned int uPitch);
unsigned char HalDma_LineCntIrqFinalStatus(VIF_CHANNEL_e ch);
void HalDma_LineCntIrqMask(VIF_CHANNEL_e ch, unsigned char mask, unsigned char on_off);
void HalDma_LineCntIrqClr(VIF_CHANNEL_e ch, unsigned char mask);
void HalDma_SetDmaLineCnt(VIF_CHANNEL_e ch, short unsigned int cntY, short unsigned int cntC, short unsigned int cnty, short unsigned int cntc);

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

int HalDma_GlobalEnable(void)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x68);
    return 0;
}

int HalDma_EnableGroup(unsigned int uGroup)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x85);
    return 0;
}

int HalDma_DisableGroup(unsigned int uGroup)
{
    return 0;
}

int HalDma_ConfigGroup(unsigned int uGroup, unsigned int uMaxChns)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xb6);
    return 0;
}

int HalDma_Config(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBaseY, unsigned int uMiuBaseC)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x123);
    return 0;
}

int HalDma_ConfigSub(unsigned int uCh, WdmaCropParam_t *ptCrop, unsigned int uMiuBaseY, unsigned int uMiuBaseC)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x145);
    return 0;
}

int HalDma_Trigger(unsigned int uCh, WdmaTrigMode_e eMode)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x183);
    return 0;
}

int HalDma_TriggerSub(unsigned int uCh, WdmaTrigMode_e eMode)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x1b5);
    return 0;
}

int HalDma_EnableIrq(unsigned int nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x1e8);
    return 0;
}

int HalDma_DmaMaskEnable(unsigned int nCh, unsigned char enable)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x20f);
    return 0;
}

int HalDma_DisableIrq(unsigned int nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x21e);
    return 0;
}

int HalDma_DmaDoneCmdQEnableIrq(unsigned int nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x22a);
    return 0;
}

int HalDma_DmaDoneCmdQDisableIrq(unsigned int nCh)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x236);
    return 0;
}

int HalDma_MaskOutput(unsigned int uCh, unsigned char uMask)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x244);
    return 0;
}

int HalDma_MaskOutputSub(unsigned int uCh, unsigned char uMask)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,600);
    return 0;
}

int HalDma_SetOutputAddr(unsigned int uCh, unsigned int uOutAddrY, unsigned int uOutAddrC, unsigned int uPitch)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x26c);
    return 0;
}

int HalDma_SetOutputAddrSub(unsigned int uCh, unsigned int uOutAddrY, unsigned int uOutAddrC, unsigned int uPitch)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x27a) ;
    return 0;
}

unsigned char HalDma_LineCntIrqFinalStatus(VIF_CHANNEL_e ch)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,0x288);
    return 0;
}

void HalDma_LineCntIrqMask(VIF_CHANNEL_e ch, unsigned char mask, unsigned char on_off)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2b9);
        return;
    }
}

void HalDma_LineCntIrqClr(VIF_CHANNEL_e ch, unsigned char mask)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2fb);
        return;
    }
}

void HalDma_SetDmaLineCnt(VIF_CHANNEL_e ch, short unsigned int cntY, short unsigned int cntC, short unsigned int cnty, short unsigned int cntc)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x32d);
        return;
    }
}

