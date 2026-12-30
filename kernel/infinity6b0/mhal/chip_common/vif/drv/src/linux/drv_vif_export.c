#include <linux/module.h>
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../inc/drv_vif.h"
#include "../../inc/vif_log.h"
#include "../../../hal/infinity6b0/pub/hal_vif.h"
#include "../../pub/bufptr.h"
unsigned int DrvVif_GetDev2SNRPadID(unsigned char, unsigned char *, unsigned char *);
int DrvVif_Dev2ChnID(unsigned char, unsigned char *);
long long unsigned int DrvVif_GetSensorFrmCnt64(unsigned int u32VifChn);

BufPtr_t *DrvVifGetRtHdrBufHandle(void);
s32 DrvVif_EnableInterrupt(VIF_CHANNEL_e ch, unsigned char en);
u32 DrvVif_ChnID2DevID(u32 nChnID);
s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara);
u8 DrvVif_IsUseDefaultPadMap(void);
void DrvVif_RegisterLineCntCbTest(VIF_CHANNEL_e ch, void *CallBack);
s32 DrvVif_DmaEnable(VIF_CHANNEL_e ch, unsigned char en);
s32 DrvVif_RawStore(VIF_CHANNEL_e ch, u32 uMiuBase, u32 ImgW, u32 ImgH);
s32 DrvVif_ContinueRawStore(VIF_CHANNEL_e ch, u32 uMiuBase, u32 ImgW, u32 ImgH, u8 bEn);
void DrvVif_SetDmaLineCntInt(VIF_CHANNEL_e ch, u8 en);
void DrvVif_SetDmaLineCnt(VIF_CHANNEL_e ch, u16 cnt);
s32 DrvVif_SNRPad2DevID(u8 u8SNRPadID, u8 *u8DevID, u8 *u8PlaneID);

EXPORT_SYMBOL(DrvVif_DoVifFrameEndCb);
EXPORT_SYMBOL(DrvVifGetRtHdrBufHandle);
EXPORT_SYMBOL(DrvVif_EnableInterrupt);
EXPORT_SYMBOL(DrvVif_InputMask);
EXPORT_SYMBOL(DrvVif_GetDev2SNRPadID);
EXPORT_SYMBOL(DrvVif_ChnID2DevID);
EXPORT_SYMBOL(DrvVif_Dev2ChnID);
EXPORT_SYMBOL(DrvVif_SetMclk);
EXPORT_SYMBOL(DrvVif_QueryMCLK);
EXPORT_SYMBOL(DrvVif_SensorReset);
EXPORT_SYMBOL(DrvVif_SensorPdwn);
EXPORT_SYMBOL(DrvVif_GetSensorFrmCnt64);
EXPORT_SYMBOL(DrvVif_SetUseDefaultPadMap);
EXPORT_SYMBOL(DrvVif_SetDev2SNRPadMap);
EXPORT_SYMBOL(DrvVif_SetIOPad);
EXPORT_SYMBOL(DrvVif_IsUseDefaultPadMap);
EXPORT_SYMBOL(DrvVif_InputMaskFrameSync);
EXPORT_SYMBOL(DrvVif_CheckInputMask);
EXPORT_SYMBOL(DrvVif_RegisterLineCntCbTest);
EXPORT_SYMBOL(DrvVif_DmaEnable);
EXPORT_SYMBOL(DrvVif_RawStore);
EXPORT_SYMBOL(DrvVif_ContinueRawStore);
EXPORT_SYMBOL(DrvVif_SetDmaLineCntInt);
EXPORT_SYMBOL(DrvVif_SetDmaLineCnt);
EXPORT_SYMBOL(DrvVif_SNRPad2DevID);
