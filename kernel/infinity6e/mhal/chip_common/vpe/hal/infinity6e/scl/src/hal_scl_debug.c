#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "../../../common/inc/hal_scl_common_all.h"
#include "../inc/hal_utility.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPortId);
short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPortId);
short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPortId);

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPortId)
{
    int iVar2;

    iVar2 = 0;
    if (enPortId != E_HAL_SCL_OUTPUT_PORT0)
        iVar2 = (enPortId == E_HAL_SCL_OUTPUT_PORT1) ? 4 : (enPortId == E_HAL_SCL_OUTPUT_PORT2) ? 0xc : 8;
    return HalUtilityR2BYTEDirect(iVar2 + 0x121942);
}

short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPortId)
{
    unsigned int u32RegIdx;

    switch (enPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            u32RegIdx = 0;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            u32RegIdx = 4;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            u32RegIdx = 0xc;
            break;
        default:
            u32RegIdx = 8;
            break;
    }
    return HalUtilityR2BYTEDirect(0x121940 + u32RegIdx);
}

short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPortId)
{
    unsigned int u32RegIdx;

    switch (enPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            u32RegIdx = 0;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            u32RegIdx = 4;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            u32RegIdx = 6;
            break;
        case E_HAL_SCL_INPUT_PORT:
            u32RegIdx = 2;
            break;
        default:
            u32RegIdx = 8;
            break;
    }
    return HalUtilityR2BYTEDirect(0x121520 + u32RegIdx);
}

