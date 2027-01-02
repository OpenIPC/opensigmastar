#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../hal_disp_st.h"
#include "../hal_disp_irq.h"
#include "hal_disp_color.h"
#include "hal_disp.h"
#include "hal_disp_picture.h"
#include "../disp_debug.h"
#include "../drv_disp_ctx.h"
#include "hal_disp_util.h"
#include "../drv_disp_os.h"



static void _HAL_DISP_IRQ_EnableIsr(HAL_DISP_IRQ_Type_e enType, MI_U8 *pbEn)
{
    MI_U16 u16Val;
    MI_U16 u16Mask;

    if ((enType & E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC) == E_HAL_DISP_IRQ_TYPE_NONE)
    {
        u16Val = 0;
        u16Mask = 0;
    }
    else
    {
        u16Mask = 0x20;
        if (*pbEn == 0)
        {
            u16Val = 0x20;
        }
        else
            u16Val = 0;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cd0,u16Val,u16Mask);
}

static void _HAL_DISP_IRQ_GetFlag(HAL_DISP_IRQ_Type_e enType, MI_U32 *pu32Flag)
{
    MI_U16 u16Flag;

    *pu32Flag = 0;
    u16Flag = *(volatile u16 *)0xFD2479AC;
    (void)*(volatile u16 *)0xFD2479A0;
    if ((int)(enType << 0x1f) < 0)
        *pu32Flag = (u16Flag & 0x3f) >> 5;
}

static void _HAL_DISP_IRQ_Clear(HAL_DISP_IRQ_Type_e enType)
{
    MI_U16 u16Val;

    DRV_DISP_OS_GetSystemTimeStamp();
    if ((enType & E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC) == E_HAL_DISP_IRQ_TYPE_NONE)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x20;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cd4,u16Val,u16Val);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cd4,0,u16Val);
}

static void _HAL_DISP_IRQ_GetId(MI_U8 *pu8Id)
{
    *pu8Id = 0;
}

void HAL_DISP_IRQ_SetDevIntClr(MI_U32 u32DevId, MI_U16 val)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cd4,val,0xfc00);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cd6,1,1);
}

MI_U8 HAL_DISP_IRQ_IoCtl(HAL_DISP_IRQ_IoctlConfig_t *pCfg)
{
    MI_U8 MVar1;

    MVar1 = 0;
    if (pCfg->pDispCtx != NULL)
    {
        switch (pCfg->enIoctlType)
        {
            case E_HAL_DISP_IRQ_IOCTL_ENABLE:
                _HAL_DISP_IRQ_EnableIsr(pCfg->enIrqType,pCfg->pParam);
                break;
            case E_HAL_DISP_IRQ_IOCTL_GET_FLAG:
                _HAL_DISP_IRQ_GetFlag(pCfg->enIrqType,pCfg->pParam);
                break;
            case E_HAL_DISP_IRQ_IOCTL_CLEAR:
                _HAL_DISP_IRQ_Clear(pCfg->enIrqType);
                break;
            case E_HAL_DISP_IRQ_IOCTL_GET_ID:
                _HAL_DISP_IRQ_GetId(pCfg->pParam);
                break;
            case E_HAL_DISP_IRQ_IOCTL_LCD_ENABLE:
            case E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG:
            case E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR:
            case E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID:
                break;
            default:
                return 0;
        }
        MVar1 = 1;
    }
    return MVar1;
}

void HAL_DISP_IRQ_Init(void)
{
}
