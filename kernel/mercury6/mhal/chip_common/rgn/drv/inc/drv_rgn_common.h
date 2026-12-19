#ifndef _CHIP_COMMON_RGN_DRV_INC_DRV_RGN_COMMON_H_
#define _CHIP_COMMON_RGN_DRV_INC_DRV_RGN_COMMON_H_

#include "../../../../include/common/mhal_cmdq.h"

typedef enum
{
    E_DRV_RGN_VPE_CMDQ_ID_0 = 0,
    E_DRV_RGN_DIVP_CMDQ_ID_1 = 1,
    E_DRV_RGN_LDC_CMDQ_ID_2 = 2,
    E_DRV_RGN_DISP_CMDQ_ID_3 = 3,
    E_DRV_RGN_CMDQ_ID_NUM = 4,
} DrvRgnCmdqIdType_e;

typedef enum
{
    E_DRV_RGN_INIT_COVER = 1,
    E_DRV_RGN_INIT_GOP = 2,
    E_DRV_RGN_INIT_GOP_DISP = 4,
} DrvRgnInitType_e;

unsigned char DrvRgnInit(void);

unsigned char DrvRgnDeinit(void);

unsigned char DrvRgnUpdateReg(void);

unsigned char DrvRgnGetOsdBindGop(unsigned int *eGopNum);

unsigned char DrvRgnSetOsdBindGop(unsigned int eGopNum);

unsigned char DrvRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, DrvRgnCmdqIdType_e eCmdqId);

void DrvRgnUseCmdq(unsigned char bEn);

#endif
