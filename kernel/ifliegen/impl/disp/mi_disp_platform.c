#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_macros.h"
#include "mi_disp_platform.h"

MI_BOOL MI_DISP_PLATFORM_SupportCmdq(void)
{
    return TRUE;
}

MI_BOOL MI_DISP_PLATFORM_SupportInterface(MI_DISP_Interface_e eInterface)
{
    MI_BOOL bSupport;

    switch (eInterface)
    {
        case E_MI_DISP_INTF_CVBS:
        case E_MI_DISP_INTF_VGA:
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
            bSupport = FALSE;
            break;
        case E_MI_DISP_INTF_BT656:
        case E_MI_DISP_INTF_BT1120:
        case E_MI_DISP_INTF_TTL:
        case E_MI_DISP_INTF_SRGB:
            bSupport = TRUE;
            break;
        default:
            DBG_INFO(106, "invalid param interface: %d\n", eInterface);
            bSupport = FALSE;
            break;
    }
    return bSupport;
}

void MI_DISP_PLATFORM_SetSupportTiming(MI_DISP_Interface_e eInterface, MI_DISP_IMPL_InterfaceCapability_t *pstInterfaceCapability)
{
    if (eInterface == E_MI_DISP_INTF_BT1120)
    {
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P25] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P30] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_480P60] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_576P50] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P50] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P60] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1080P25] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1080P30] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1080P50] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1080P60] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1920x1080_5994] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1920x1080_2997] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1280x720_5994] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_USER] = TRUE;
    }
    else if (eInterface == E_MI_DISP_INTF_BT656 || eInterface == E_MI_DISP_INTF_BT601)
    {
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P25] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P30] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_480P60] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_576P50] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P50] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_720P60] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1080P25] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1080P30] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1920x1080_2997] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_1280x720_5994] = TRUE;
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_USER] = TRUE;
    }
    else if (eInterface == E_MI_DISP_INTF_BT1120_DDR)
    {
    }
    else if (eInterface == E_MI_DISP_INTF_MCU || eInterface == E_MI_DISP_INTF_MCU_NOFLM)
    {
    }
    else if (eInterface == E_MI_DISP_INTF_SRGB)
    {
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_USER] = TRUE;
    }
    else if (eInterface == E_MI_DISP_INTF_MIPIDSI || eInterface == E_MI_DISP_INTF_LVDS || eInterface == E_MI_DISP_INTF_LVDS1
             || eInterface == E_MI_DISP_INTF_DUAL_LVDS || eInterface == E_MI_DISP_INTF_MIPIDSI1)
    {
    }
    else if (eInterface == E_MI_DISP_INTF_TTL)
    {
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_USER] = TRUE;
    }
    else if (eInterface == E_MI_DISP_INTF_HDMI)
    {
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_USER] = TRUE;
    }
    else if (eInterface == E_MI_DISP_INTF_CVBS || eInterface == E_MI_DISP_INTF_VGA)
    {
        pstInterfaceCapability->abSupportTiming[E_MI_DISP_OUTPUT_USER] = TRUE;
    }
}
