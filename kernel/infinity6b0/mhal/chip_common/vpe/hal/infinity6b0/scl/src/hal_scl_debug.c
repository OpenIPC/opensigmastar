#include "../inc/hal_scl_st.h"
#include "../inc/hal_scl.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_utility.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPort);
short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPort);
short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPort);

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPort)
{
    u16 uVar1;
    int iVar2;

    if (enPort == E_HAL_SCL_OUTPUT_PORT0)
    {
        iVar2 = 0;
    }
    else if (enPort == E_HAL_SCL_OUTPUT_PORT2)
    {
        iVar2 = 0xc;
    }
    else if (enPort == E_HAL_SCL_OUTPUT_PORT1)
    {
        iVar2 = 4;
    }
    else
    {
        iVar2 = 8;
    }
    uVar1 = HalSclGetRegVal(iVar2 + 0x121942);
    return uVar1;
}

short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPort)
{
    u16 uVar1;
    int iVar2;

    iVar2 = 0;
    if (enPort != E_HAL_SCL_OUTPUT_PORT0)
    {
        if (enPort == E_HAL_SCL_OUTPUT_PORT2)
        {
            iVar2 = 0xc;
        }
        else if (enPort == E_HAL_SCL_OUTPUT_PORT1)
        {
            iVar2 = 4;
        }
        else
        {
            iVar2 = 8;
        }
    }
    uVar1 = HalSclGetRegVal(iVar2 + 0x121940);
    return uVar1;
}

short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPort)
{
    u16 uVar1;
    int iVar2;

    iVar2 = 0;
    if (enPort != E_HAL_SCL_OUTPUT_PORT0)
    {
        if (enPort == E_HAL_SCL_OUTPUT_PORT2)
        {
            iVar2 = 10;
        }
        else if (enPort == E_HAL_SCL_OUTPUT_PORT1)
        {
            iVar2 = 6;
        }
        else
        {
            iVar2 = 8;
        }
    }
    uVar1 = HalSclGetRegVal(iVar2 + 0x121520);
    return uVar1;
}

