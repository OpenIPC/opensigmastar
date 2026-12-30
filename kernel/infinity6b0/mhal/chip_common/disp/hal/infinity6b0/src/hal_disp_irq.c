#include "../../pub/hal_disp_irq.h"
#include "../../pub/disp_debug.h"
#include "cam_os_wrapper.h"
#include "../../pub/hal_disp_st.h"
#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"

inline void _HalDispIrqEnableIsr(HalDispIrqType_e enType, unsigned char *pbEn);
inline void _HalDispIrqGetFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag);
inline void _HalDispIrqClear(HalDispIrqType_e enType);
inline void _HalDispIrqGetId(unsigned char *pu8Id);
inline void _HalDispIrqSupportedTimeZoneIsr(unsigned char *pbEnable);
inline void _HalDispIrqGetTimeZoneIsrDeviceIdx(unsigned char *pu8Id);
inline void _HalDispIrqGetTimeZOneIsrStatus(long unsigned int *pu32Status);
unsigned char HalDispIrqIoCtl(HalDispIrqIoctlConfig_t *pCfg);
#define _HAL_DISP_IRQ_C_

#define DISP_REG_U16(addr)        (*(volatile u16 *)(addr))
#define REG_DISP_IRQ_CLEAR        DISP_REG_U16(0xFD243044)
#define REG_DISP_IRQ_MASK         DISP_REG_U16(0xFD243154)
#define REG_DISP_IRQ_FLAG         DISP_REG_U16(0xFD243178)

#define HAL_DISP_IRQ_VSYNC_POS    0x0008
#define HAL_DISP_IRQ_VDE_POS      0x0010
#define HAL_DISP_IRQ_VDE_NEG      0x0020

#define DISP_TZ_VDE_NEG           E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE
#define DISP_TZ_VDE_POS           E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE
#define DISP_TZ_VSYNC_POS         E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE
#define DISP_TZ_VDE               (DISP_TZ_VDE_POS | DISP_TZ_VDE_NEG)
#define DISP_TZ_ALL               (DISP_TZ_VSYNC_POS | DISP_TZ_VDE)

#define HAL_DISP_IRQ_REPORT_CNT   150

#define PARSING_IRQ_IOCTL(x)                                            \
    (                                                                   \
        (x) == E_HAL_DISP_IRQ_IOCTL_ENABLE ? "ENABLE" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_GET_FLAG ? "GET_FLAG" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_CLEAR ? "CLEAR" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED ? "TIMEZONE_SUPPORTED" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID ? "TIMEZONE_GET_ID" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE ? "TIMEZONE_ENABLE" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG ? "TIMEZONE_GET_FLAG" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR ? "TIMEZONE_CLEAR" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_SUPPORTED ? "VGA_HPD_SUPPORTED" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_ID ? "VGA_HPD_GET_ID" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_ENABLE ? "VGA_HPD_ENABLE" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_FLAG ? "VGA_HPD_GET_FLAG" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_CLEAR ? "VGA_HPD_CLEAR" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE ? "DMA_ENABLE" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG ? "DMA_GET_FLAG" : \
        (x) == E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR ? "DMA_CLEAR" : \
        "UNKNOWN")

#define PARSING_IRQ_TYPE(x)                                             \
    (                                                                   \
        (x) == E_HAL_DISP_IRQ_TYPE_NONE ? "NONE" : \
        (x) == E_HAL_DISP_IRQ_TYPE_VSYNC ? "VSYNC" : \
        (x) == E_HAL_DISP_IRQ_TYPE_VDE ? "VDE" : \
        (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE ? "TIMEZONE_VDE_NEGATIVE" : \
        (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE ? "TIMEZONE_VDE_POSITIVE" : \
        (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_NEGATIVE ? "TIMEZONE_VSYNC_NEGATIVE" : \
        (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE ? "TIMEZONE_VSYNC_POSITIVE" : \
        (x) == DISP_TZ_VDE ? "TIMEZONE_TIME_ZONE" : \
        (x) == E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON ? "TIMEZONE_VGP_HPD_ON" : \
        (x) == E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF ? "TIMEZONE_VGP_HPD_OFF" : \
        (x) == E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON ? "DMA_ACTIVE_ON" : \
        (x) == E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF ? "DMA_ACTIVE_OFF" : \
        "UNKNOWN")

#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE 0
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE   2
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE   3

inline void _HalDispIrqEnableIsr(HalDispIrqType_e enType, unsigned char *pbEn)
{
    u16 uVar1;
    u16 uVar2;

    if ((enType & E_HAL_DISP_IRQ_TYPE_VSYNC) == E_HAL_DISP_IRQ_TYPE_NONE)
    {
        uVar2 = 0;
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x10;
        if (*pbEn == 0)
        {
            uVar2 = 0x10;
        }
        else
        {
            uVar2 = 0;
        }
    }
    (*(volatile u16 *)0xFD243124) = uVar2 & uVar1 | (*(volatile u16 *)0xFD243124) & ~uVar1;
}

inline void _HalDispIrqGetFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag)
{
    u16 u16Status;

    *pu32Flag = 0;
    u16Status = *(volatile u16 *)0xFD243148;
    if (enType & 0x1)
        *pu32Flag = (u16Status & 0x1f) >> 4;
}

inline void _HalDispIrqClear(HalDispIrqType_e enType)
{
    u16 uVar1;

    if ((enType & E_HAL_DISP_IRQ_TYPE_VSYNC) == E_HAL_DISP_IRQ_TYPE_NONE)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x10;
    }
    (*(volatile u16 *)0xFD243044) = (*(volatile u16 *)0xFD243044) | uVar1;
}

inline void _HalDispIrqGetId(unsigned char *pu8Id)
{
    *pu8Id = 0;
}

inline void _HalDispIrqSupportedTimeZoneIsr(unsigned char *pbEnable)
{
    *pbEnable = 0;
}

inline void _HalDispIrqGetTimeZoneIsrDeviceIdx(unsigned char *pu8Id)
{
    *pu8Id = 1;
}

inline void _HalDispIrqGetTimeZOneIsrStatus(long unsigned int *pu32Status)
{
    *pu32Status = 0;
}

unsigned char HalDispIrqIoCtl(HalDispIrqIoctlConfig_t *pCfg)
{
    u16 uVar1;
    HalDispIrqType_e HVar2;
    char *pcVar3;
    u32 *puVar4;
    int a2;
    u16 uVar5;
    HalDispIrqIoCtlType_e HVar6;
    char *pcVar7;

    if ((int)(_gu32DispDbgLevel << 0x1a) < 0)
    {
        HVar6 = pCfg->enIoctlType;
        if (HVar6 == E_HAL_DISP_IRQ_IOCTL_ENABLE)
        {
            pcVar7 = "ENABLE";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_GET_FLAG)
        {
            pcVar7 = "GET_FLAG";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_CLEAR)
        {
            pcVar7 = "CLEAR";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED)
        {
            pcVar7 = "TIMEZONE_SUPPORTED";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID)
        {
            pcVar7 = "TIMEZONE_GET_ID";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE)
        {
            pcVar7 = "TIMEZONE_ENABLE";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG)
        {
            pcVar7 = "TIMEZONE_GET_FLAG";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR)
        {
            pcVar7 = "TIMEZONE_CLEAR";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_SUPPORTED)
        {
            pcVar7 = "VGA_HPD_SUPPORTED";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_ID)
        {
            pcVar7 = "VGA_HPD_GET_ID";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_ENABLE)
        {
            pcVar7 = "VGA_HPD_ENABLE";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_FLAG)
        {
            pcVar7 = "VGA_HPD_GET_FLAG";
        }
        else if (HVar6 == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_CLEAR)
        {
            pcVar7 = "VGA_HPD_CLEAR";
        }
        else
            pcVar7 = (HVar6 == E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE) ? "DMA_ENABLE" : (HVar6 == E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG) ? "DMA_GET_FLAG" : (HVar6 == E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR) ? "DMA_CLEAR" : "UNKNOWN";
        HVar2 = pCfg->enIrqType;
        if (HVar2 == E_HAL_DISP_IRQ_TYPE_NONE)
        {
            pcVar3 = "NONE";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_VSYNC)
        {
            pcVar3 = "VSYNC";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_VDE)
        {
            pcVar3 = "VDE";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
        {
            pcVar3 = "TIMEZONE_VDE_NEGATIVE";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE)
        {
            pcVar3 = "TIMEZONE_VDE_POSITIVE";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_NEGATIVE)
        {
            pcVar3 = "TIMEZONE_VSYNC_NEGATIVE";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE)
        {
            pcVar3 = "TIMEZONE_VSYNC_POSITIVE";
        }
        else if (HVar2 == (E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE| E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE| E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE))
        {
            pcVar3 = "TIMEZONE_TIME_ZONE";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON)
        {
            pcVar3 = "TIMEZONE_VGP_HPD_ON";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF)
        {
            pcVar3 = "TIMEZONE_VGP_HPD_OFF";
        }
        else if (HVar2 == (E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF|E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON))
        {
            pcVar3 = "TIMEZONE_VGA_HPD_ON_OFF";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON)
        {
            pcVar3 = "DMA_ACTIVE_ON";
        }
        else if (HVar2 == E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF)
        {
            pcVar3 = "DMA_ACTIVE_OFF";
        }
        else
            pcVar3 = "UNKNOWN";
        CamOsPrintf("%s %d, Ioctl:%s, IrqType:%x\n", __FUNCTION__, 0x87, pcVar7, (u32)pcVar3);
    }
    pcVar7 = (char *)pCfg->enIoctlType;
    switch ((int)pcVar7)
    {
        case 0:
            if ((pCfg->enIrqType & E_HAL_DISP_IRQ_TYPE_VSYNC) == E_HAL_DISP_IRQ_TYPE_NONE)
            {
                uVar1 = 0;
                uVar5 = 0;
            }
            else
            {
                uVar5 = 0x10;
                if (*(char *)pCfg->pParam == 0)
                {
                    uVar1 = 0x10;
                }
                else
                    uVar1 = 0;
            }
            (*(volatile u16 *)0xFD243124) = uVar5 & uVar1 | (*(volatile u16 *)0xFD243124) & ~uVar5;
            break;
        case 0x1:
            puVar4 = pCfg->pParam;
            HVar2 = pCfg->enIrqType;
            *puVar4 = 0;
            uVar1 = *(volatile u16 *)0xFD243148;
            if ((int)(HVar2 << 0x1f) < 0)
                *puVar4 = (uVar1 & 0x1f) >> 4;
            break;
        case 0x2:
            if ((pCfg->enIrqType & E_HAL_DISP_IRQ_TYPE_VSYNC) == E_HAL_DISP_IRQ_TYPE_NONE)
            {
                uVar1 = 0;
            }
            else
                uVar1 = 0x10;
            (*(volatile u16 *)0xFD243044) = (*(volatile u16 *)0xFD243044) | uVar1;
            break;
        case 0x3:
        case 0x8:
            *(u8 *)pCfg->pParam = 0;
            break;
        case 0x9:
            *(u8 *)pCfg->pParam = 1;
            return 1;
        case 0xa:
        case 0xb:
        case 0xc:
            if (pcVar7 == (char *)0xa)
            {
                pcVar7 = "TIMEZONE_ENABLE";
            }
            else if (pcVar7 == (char *)0xb)
            {
                pcVar7 = "TIMEZONE_GET_FLAG";
            }
            else
                pcVar7 = "TIMEZONE_CLEAR";
            pcVar3 = "\x1b[1;31m%s %d, Not Support Irq Iocl:%s\n\x1b[m";
            a2 = 0xa6;
            CamOsPrintf(pcVar3,__FUNCTION__,a2,(int)pcVar7);
            return 0;
        case 0xd:
            *(u32 *)pCfg->pParam = 0;
            break;
        default:
            pcVar3 = "\x1b[1;31m%s %d, UnKnown Irq Iocl:%d\n\x1b[m";
            a2 = 0xaf;
            CamOsPrintf(pcVar3,__FUNCTION__,a2,(int)pcVar7);
            return 0;
    }
    return 1;
}

