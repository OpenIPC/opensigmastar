#include <linux/string.h>
#include <linux/string.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "hal_common/disp_debug.h"
#include "mi_disp_common.h"
#include "mi_disp_log.h"



MI_BOOL MI_DISP_PLATFORM_SupportCmdq(void)
{
    return 1;
}

MI_BOOL MI_DISP_PLATFORM_SupportInterface(MI_DISP_Interface_e eInterface)
{
    MI_BOOL MVar1;

    switch (eInterface)
    {
        default:
            DBG_INFO(99, "invalid param interface: %d\n", eInterface);
            fallthrough;
        case E_MI_DISP_INTF_CVBS:
        case E_MI_DISP_INTF_VGA:
        case E_MI_DISP_INTF_BT1120:
        case E_MI_DISP_INTF_HDMI:
        case E_MI_DISP_INTF_MIPIDSI:
        case E_MI_DISP_INTF_MCU:
        case E_MI_DISP_INTF_MCU_NOFLM:
        case E_MI_DISP_INTF_BT601:
        case E_MI_DISP_INTF_BT1120_DDR:
        case E_MI_DISP_INTF_LVDS:
        case E_MI_DISP_INTF_LVDS1:
        case E_MI_DISP_INTF_DUAL_LVDS:
        case E_MI_DISP_INTF_MIPIDSI1:
            MVar1 = 0;
            break;
        case E_MI_DISP_INTF_BT656:
        case E_MI_DISP_INTF_TTL:
            MVar1 = 1;
    }
    return MVar1;
}

void MI_DISP_PLATFORM_SetSupportTiming(MI_DISP_Interface_e eInterface, MI_DISP_IMPL_InterfaceCapability_t *pstInterfaceCapability)
{
    if (eInterface != E_MI_DISP_INTF_BT1120)
    {
        if ((eInterface == E_MI_DISP_INTF_BT656) || (eInterface == E_MI_DISP_INTF_BT601))
        {
            pstInterfaceCapability->abSupportTiming[0x29] = 1;
            pstInterfaceCapability->abSupportTiming[0x2a] = 1;
            memcpy(pstInterfaceCapability->abSupportTiming + 6,"\x01\x01\x01\x01",4);
            pstInterfaceCapability->abSupportTiming[0xb] = 1;
            pstInterfaceCapability->abSupportTiming[0xc] = 1;
            pstInterfaceCapability->abSupportTiming[0x24] = 1;
            pstInterfaceCapability->abSupportTiming[0x25] = 1;
        }
        else if (eInterface != E_MI_DISP_INTF_TTL)
            return;
        pstInterfaceCapability->abSupportTiming[0x34] = 1;
    }
}
