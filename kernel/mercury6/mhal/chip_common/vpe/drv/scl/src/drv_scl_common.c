#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/mercury6/scl/inc/hal_utility.h"

short unsigned int DrvSclIfRegR(unsigned int u32Bank);
void DrvSclIfRegWMsk(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, unsigned int u32Bank, short unsigned int u16Val, short unsigned int u16Mask);

short unsigned int DrvSclIfRegR(unsigned int u32Bank)
{
    return HalUtilityR2BYTEDirect(u32Bank);
}

void DrvSclIfRegWMsk(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, unsigned int u32Bank, short unsigned int u16Val, short unsigned int u16Mask)
{
    if (pstCmdQInfo == NULL || pstCmdQInfo->MHAL_CMDQ_WriteRegCmdq == NULL)
    {
        HalUtilityW2BYTEMSKDirect(u32Bank, u16Val, u16Mask);
    }
    else
    {
        pstCmdQInfo->MHAL_CMDQ_WriteRegCmdqMask(pstCmdQInfo, u32Bank, u16Val, u16Mask);
    }
}
