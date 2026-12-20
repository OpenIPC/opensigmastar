#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_HPQ_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_HPQ_H_


void HalDispHpqLoadBin(void *pCtx, void *pCfg);

void HalDispHqpLoadSetting(void *pCtx);

void HalDispHpqSetSrcId(void *pCtx, short unsigned int u16SrcId);

void HalDispHpqSetPnlId(void *pCtx, short unsigned int u16PnlId);

void HalDispHpqLoadData(void *pCtx, unsigned char *pu8Data, long unsigned int u32DataSize);

unsigned char HalDispHpqGetSourceIdx(void *pCtx, short unsigned int *pu16SrcIdx);

#endif
