#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_INTERFACE_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_INTERFACE_H_

#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "../../../../../include/vpe/mhal_vpe_common.h"

unsigned char DrvSclIfMirrorFlipConfig(void *pvScHandler, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);

unsigned char DrvSclIfSetWaitDone(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);

unsigned char DrvSclIfDmaPortConfig(void *pvScHandler, const MHalVpeSclDmaConfig_t *pstDmaCfg);

unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg);

unsigned char DrvSclIfInputConfig(void *pvScHandler, const MHalVpeSclInputSizeConfig_t *pstInputCfg);

unsigned char DrvSclIfCropConfig(void *pvScHandler, const MHalVpeSclCropConfig_t *pstCropCfg);

unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);

unsigned char DrvSclIfProcess(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);

unsigned char DrvSclIfReset(void *pvScHandler);

unsigned char DrvSclIfDestroySclInstance(void *pvScHandler);

unsigned char DrvSclIfCreateSclInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclCreate_t *pstCreateCfg, void **ppvScHandler);

void DrvSclModuleClkInit(void);

void DrvSclModuleClkDeInit(void);

void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

void DrvSclIfDeInit(void);

unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, long unsigned int *pu32QpHistogram);

MHalVpeIrqStatus_e DrvSclIfCheckIrq(long unsigned int u32MhalIrqMode);

unsigned char DrvSclIfEnableIrq(MHalVpeSclIrq_t *pCfg);

unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

long unsigned int DrvSclIfGetIrqNum(long unsigned int u32MhalIrqMode);

#endif
