#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_INTERFACE_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_INTERFACE_H_

#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "../../../../../include/vpe/mhal_vpe_common.h"

unsigned char DrvSclIfSendSwMessage(void *pvScHandler, MHalVpeSclMessage_t *pCfg);

unsigned char DrvSclIfReceiveSwMessage(void *pvScHandler, MHalVpeSclMessage_t *pCfg);

unsigned char DrvSclIfMirrorFlipConfig(void *pvScHandler, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);

unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg);

unsigned char DrvSclIfSetWaitDone(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);

unsigned char DrvSclIfDmaPortConfig(void *pvScHandler, const MHalVpeSclDmaConfig_t *pstDmaCfg);

unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);

unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);

unsigned char DrvSclIfProcess(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);

unsigned char DrvSclIfReset(void *pvScHandler);

unsigned char DrvSclIfDetachSclInstance(void *pvScHandler);

unsigned char DrvSclIfAttachSclInstance(const MHalVpeSclAttach_t *pstCreateCfg, void *ppvScHandler);

unsigned char DrvSclIfCreateSclInstance(void **ppvScHandler);

unsigned char DrvSclIfDestroySclInstance(void *pvScHandler);

void DrvSclModuleClkInit(void);

void DrvSclModuleClkDeInit(void);

void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

void DrvSclIfDeInit(void);

unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram);

MHalVpeIrqStatus_e DrvSclIfCheckIrq(unsigned int u32InputMode, unsigned int u32Num);

unsigned char DrvSclIfEnableIrq(MHalVpeSclIrq_t *pCfg);

unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

unsigned int DrvSclIfGetIrqNum(unsigned int u32InputMode, unsigned int u32Num);

short unsigned int DrvSclIfRegR(unsigned int u32Bank);

void DrvSclIfRegWMsk(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, unsigned int u32Bank, short unsigned int u16Val, short unsigned int u16Mask);

#endif
