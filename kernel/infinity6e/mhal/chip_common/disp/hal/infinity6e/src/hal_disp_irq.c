#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_irq.h"
#include "../../pub/hal_disp_st.h"
#include "../../../drv/disp/inc/drv_disp_os.h"
#include "cam_os_wrapper.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"

inline void _HalDispIrqGetId(unsigned char *pu8Id);
inline void _HalDispIrqEnableTimeZoneIsr(HalDispIrqType_e enType, unsigned char *pbEn);
inline void _HalDispIrqGetTimeZoneFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag);
inline void _HalDispIrqClearTimeZone(HalDispIrqType_e enType);
void _HalDispIrqGetTimeZoneIsrStatus(HalDispIrqTimeZoneStatus_t *pstStatus);
unsigned char HalDispIrqIoCtl(HalDispIrqIoctlConfig_t *pCfg);
void HalDispIrqSetDacEn(unsigned char u8Val);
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

HalDispIrqTimeZoneStatus_t gstTimeZoneStatus[1];

static inline void _HalDispIrqEnable(HalDispIrqType_e enType, unsigned char *pbEn)
{
    u16 u16Msk = (enType & E_HAL_DISP_IRQ_TYPE_VSYNC) ? HAL_DISP_IRQ_VSYNC_POS : 0;
    u16 u16Val = (enType & E_HAL_DISP_IRQ_TYPE_VSYNC) ? (*pbEn ? 0 : HAL_DISP_IRQ_VSYNC_POS) : 0;

    REG_DISP_IRQ_MASK = (REG_DISP_IRQ_MASK & ~u16Msk) | (u16Val & u16Msk);
}

static inline void _HalDispIrqGetFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag)
{
    u16 u16Flag;

    *pu32Flag = 0;
    u16Flag = REG_DISP_IRQ_FLAG;
    DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, Flag:0x%x\n", __FUNCTION__, 109, u16Flag);

    if (enType & E_HAL_DISP_IRQ_TYPE_VSYNC)
    {
        *pu32Flag |= (u16Flag & HAL_DISP_IRQ_VSYNC_POS) >> 3;
    }
}

static inline void _HalDispIrqClear(HalDispIrqType_e enType)
{
    REG_DISP_IRQ_CLEAR |= (enType & E_HAL_DISP_IRQ_TYPE_VSYNC) ? HAL_DISP_IRQ_VSYNC_POS : 0;
}

inline void _HalDispIrqGetId(unsigned char *pu8Id)
{
    *pu8Id = 0;
}

static inline void _HalDispIrqSupportedTimeZonelIsr(unsigned char *pbEnable)
{
    *pbEnable = 1;
}

inline void _HalDispIrqEnableTimeZoneIsr(HalDispIrqType_e enType, unsigned char *pbEn)
{
    u16 u16Msk = 0;
    u16 u16Val = 0;

    if (enType & DISP_TZ_VSYNC_POS)
    {
        u16Msk |= HAL_DISP_IRQ_VSYNC_POS;
        u16Val |= *pbEn ? 0 : HAL_DISP_IRQ_VSYNC_POS;
    }
    if (enType & DISP_TZ_VDE_POS)
    {
        u16Msk |= HAL_DISP_IRQ_VDE_POS;
        u16Val |= *pbEn ? 0 : HAL_DISP_IRQ_VDE_POS;
    }
    if (enType & DISP_TZ_VDE_NEG)
    {
        u16Msk |= HAL_DISP_IRQ_VDE_NEG;
        u16Val |= *pbEn ? 0 : HAL_DISP_IRQ_VDE_NEG;
    }

    REG_DISP_IRQ_MASK = (REG_DISP_IRQ_MASK & ~u16Msk) | (u16Val & u16Msk);
}

inline void _HalDispIrqGetTimeZoneFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag)
{
    u64 u64Time;
    u16 u16Flag;

    u64Time = DrvDispOsGetSystemTimeStamp();
    u16Flag = REG_DISP_IRQ_FLAG;
    (void)REG_DISP_IRQ_MASK;
    *pu32Flag = 0;

    if ((enType & DISP_TZ_VSYNC_POS) && (u16Flag & HAL_DISP_IRQ_VSYNC_POS))
    {
        *pu32Flag |= DISP_TZ_VSYNC_POS;
        gstTimeZoneStatus[0].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE] = u64Time;
    }
    if ((enType & DISP_TZ_VDE_POS) && (u16Flag & HAL_DISP_IRQ_VDE_POS))
    {
        *pu32Flag |= DISP_TZ_VDE_POS;
        gstTimeZoneStatus[0].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE] = u64Time;
    }
    if ((enType & DISP_TZ_VDE_NEG) && (u16Flag & HAL_DISP_IRQ_VDE_NEG))
    {
        *pu32Flag |= DISP_TZ_VDE_NEG;
        gstTimeZoneStatus[0].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE] = u64Time;
    }
    gstTimeZoneStatus[0].u32IrqFlags = *pu32Flag;
}

inline void _HalDispIrqClearTimeZone(HalDispIrqType_e enType)
{
    u16 u16Val = 0;

    if (enType & DISP_TZ_VSYNC_POS)
    {
        u16Val |= HAL_DISP_IRQ_VSYNC_POS;
    }
    if (enType & DISP_TZ_VDE_POS)
    {
        u16Val |= HAL_DISP_IRQ_VDE_POS;
    }
    if (enType & DISP_TZ_VDE_NEG)
    {
        u16Val |= HAL_DISP_IRQ_VDE_NEG;
    }
    REG_DISP_IRQ_CLEAR = u16Val;
}

static inline void _HalDispIrqCountTimeZone(u32 u32Flag)
{
    static unsigned char u8Num[8];
    static unsigned char u8Cnt;

    if (u32Flag == DISP_TZ_VSYNC_POS)
    {
        u8Num[0]++;
    }
    else if (u32Flag == DISP_TZ_VDE_POS)
    {
        u8Num[1]++;
    }
    else if (u32Flag == DISP_TZ_VDE_NEG)
    {
        u8Num[2]++;
    }
    else if (u32Flag == (DISP_TZ_VSYNC_POS | DISP_TZ_VDE_POS))
    {
        u8Num[3]++;
    }
    else if (u32Flag == (DISP_TZ_VSYNC_POS | DISP_TZ_VDE_NEG))
    {
        u8Num[4]++;
    }
    else if (u32Flag == DISP_TZ_VDE)
    {
        u8Num[5]++;
    }
    else if (u32Flag == DISP_TZ_ALL)
    {
        u8Num[6]++;
    }
    else
    {
        u8Num[7]++;
    }

    u8Cnt++;
    if (u8Cnt == HAL_DISP_IRQ_REPORT_CNT)
    {
        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                 "%s %d:: VsP:%d, VdeP:%d VdeN:%d, VsPVdeP:%d, VsPVdeN:%d, VdePVdeN:%d VsPVdePVdeN:%d Unknown:%d\n",
                 "_HalDispIrqGetFlag", 156, u8Num[0], u8Num[1], u8Num[2], u8Num[3], u8Num[4], u8Num[5], u8Num[6],
                 u8Num[7]);
        u8Cnt = 0;
        memset(u8Num, 0, sizeof(u8Num));
    }
}

void _HalDispIrqGetTimeZoneIsrStatus(HalDispIrqTimeZoneStatus_t *pstStatus)
{
    *pstStatus = gstTimeZoneStatus[0];
}

unsigned char HalDispIrqIoCtl(HalDispIrqIoctlConfig_t *pCfg)
{
    long unsigned int u32Flag;
    unsigned char bRet = 1;

    DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, Ioctl:%s, IrqType:%s\n", __FUNCTION__, 347,
             PARSING_IRQ_IOCTL(pCfg->enIoctlType), PARSING_IRQ_TYPE(pCfg->enIrqType));

    switch (pCfg->enIoctlType)
    {
        case E_HAL_DISP_IRQ_IOCTL_ENABLE:
            _HalDispIrqEnable(pCfg->enIrqType, (unsigned char *)pCfg->pParam);
            _HalDispIrqEnableTimeZoneIsr(DISP_TZ_VDE, (unsigned char *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_GET_FLAG:
            _HalDispIrqGetFlag(pCfg->enIrqType, (long unsigned int *)pCfg->pParam);
            _HalDispIrqGetTimeZoneFlag(DISP_TZ_ALL, &u32Flag);
            _HalDispIrqClearTimeZone(u32Flag);
            _HalDispIrqCountTimeZone(u32Flag);
            break;

        case E_HAL_DISP_IRQ_IOCTL_CLEAR:
            _HalDispIrqClear(pCfg->enIrqType);
            break;

        case E_HAL_DISP_IRQ_IOCTL_GET_ID:
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED:
            _HalDispIrqGetId((unsigned char *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID:
            _HalDispIrqSupportedTimeZonelIsr((unsigned char *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE:
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG:
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR:
            bRet = 0;
            DISP_ERR("%s %d, Not Support Irq Iocl:%s\n", __FUNCTION__, 379, PARSING_IRQ_IOCTL(pCfg->enIoctlType));
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_STATUS:
            _HalDispIrqGetTimeZoneIsrStatus((HalDispIrqTimeZoneStatus_t *)pCfg->pParam);
            break;

        default:
            bRet = 0;
            DISP_ERR("%s %d, UnKnown Irq Iocl:%d\n", __FUNCTION__, 389, pCfg->enIoctlType);
            break;
    }

    return bRet;
}

void HalDispIrqSetDacEn(unsigned char u8Val)
{

}
