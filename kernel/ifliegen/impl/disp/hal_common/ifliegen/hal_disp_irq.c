#include "hal_disp_irq.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp.h"
#include "hal_disp_outpath_if.h"
#include "hal_disp_utility.h"

#define REG_DISP_IRQ_MASK (*(volatile MI_U16 *)(0xFD000000 + (0x123CD0 << 1)))
#define REG_DISP_IRQ_FLAG (*(volatile MI_U16 *)(0xFD000000 + (0x123CD6 << 1)))

MI_U8 g_u8DvContinue = 0;
MI_U32 g_u32VgaHpdIsrStatus = 0;

static void _HAL_DISP_IRQ_EnableIsr(HAL_DISP_IRQ_Type_e enType, MI_U8 *pbEn, MI_U32 u32DevId)
{
    MI_U16 u16Val = 0, u16Msk = 0;
    MI_U8 bEnable = *pbEn;

    DISP_DBG(73, DISP_DBG_LEVEL_IRQ, ", Type:%x, En:%d\n", enType, bEnable);
    if (enType & E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC)
    {
        u16Msk |= 0x0004;
        u16Val |= bEnable ? 0 : 0x0004;
    }
    if (bEnable == 0)
    {
        u16Val |= 0x1000;
        u16Msk |= 0x1000;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123CD0, u16Val, u16Msk, NULL);
}

static void _HAL_DISP_IRQ_GetFlag(HAL_DISP_IRQ_Type_e enType, MI_U32 *pu32Flag, MI_U32 u32DevId)
{
    MI_U16 u16Val, u16IrqMsk;

    *pu32Flag = 0;
    u16IrqMsk = REG_DISP_IRQ_MASK;
    u16Val = REG_DISP_IRQ_FLAG;
    if (enType & E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC)
    {
        *pu32Flag |= u16Val & 0x0004 ? E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC : 0;
    }
    if (enType & E_HAL_DISP_IRQ_TYPE_VS1_BY_FIELD)
    {
        *pu32Flag |= u16Val & 0x1000 ? E_HAL_DISP_IRQ_TYPE_VS1_BY_FIELD : 0;
    }
    DISP_DBG(110, DISP_DBG_LEVEL_IRQ, ", enType:%x, Flag:%x (%04x %04x)\n", enType, *pu32Flag, u16IrqMsk, u16Val);
}

static void _HAL_DISP_IRQ_Clear(HAL_DISP_IRQ_Type_e enType, MI_U32 u32DevId)
{
    MI_U16 u16Val = 0, u16Msk = 0;
    MI_U64 u64Time = DRV_DISP_OS_GetSystemTimeStamp();

    DISP_DBG(121, DISP_DBG_LEVEL_IRQ, ", enType:%x\n", enType);
    if (enType & E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC)
    {
        u16Msk |= 0x0004;
        u16Val |= 0x0004;
        g_stDispIrqHist.stWorkingHist.stDevHist[u32DevId].u64VsCnt++;
        g_stDispIrqHist.stWorkingHist.stDevHist[u32DevId].u64TimeStamp = u64Time;
    }
    if (enType & E_HAL_DISP_IRQ_TYPE_VS1_BY_FIELD)
    {
        u16Msk |= 0x1000;
        u16Val |= 0x1000;
        g_stDispIrqHist.stWorkingHist.stDevHist[u32DevId].u64VsCnt++;
        g_stDispIrqHist.stWorkingHist.stDevHist[u32DevId].u64TimeStamp = u64Time;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123CD4, u16Val, u16Msk, NULL);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123CD4, 0, u16Msk, NULL);
}

static void _HAL_DISP_IRQ_GetId(MI_U8 *pu8Id, MI_U32 u32DevId)
{
    *pu8Id = 0;
}

static void _HAL_DISP_IRQ_SupportedTimeZoneIsr(MI_U8 *pbSupported, MI_U32 u32DevId)
{
    *pbSupported = 0;
}

static void _HAL_DISP_IRQ_GetTimeZoneIsrIdx(MI_U8 *pu8Id, MI_U32 u32DevId)
{
    *pu8Id = 1;
}

static void _HAL_DISP_IRQ_EnableTimeZoneIsr(HAL_DISP_IRQ_Type_e enType, MI_U8 *pbEn)
{
    MI_U16 u16Val = 0, u16Msk = 0;
    MI_U32 u32ClrReg = 0x123CD4;
    MI_U32 u32MskReg = 0x123CD0;
    MI_U8 bEnable = *pbEn;

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
    {
        u16Msk |= 0x0010;
        u16Val |= bEnable ? 0 : 0x0010;
    }
    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VS_POSITIVE)
    {
        u16Msk |= 0x0004;
        u16Val |= bEnable ? 0 : 0x0004;
    }
    if (bEnable)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(u32ClrReg, u16Msk, u16Msk, NULL);
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(u32MskReg, u16Val, u16Msk, NULL);
}

static void _HAL_DISP_IRQ_PrintDeviceStatus(MI_U32 u32DevId, HAL_DISP_IRQ_DeviceStatus_t *pstDevStatus)
{
    if (g_stDispIrqHist.stWorkingStatus.stVgaStatus.u8DacSwEn
        && u32DevId == g_stDispIrqHist.stWorkingStatus.stVgaStatus.u32DacBindDev)
    {
        DRV_DISP_OS_Printf(DISP_DBG_LEVEL_IRQ_INTERNAL, "\001" "7     Dac Aff st:%hx\n", pstDevStatus->u16DacAffStatus);
    }
}

static void _HAL_DISP_IRQ_GetDeviceStatus(HAL_DISP_IRQ_DeviceStatus_t *pstDevStatus) {}

MI_U32 HAL_DISP_IRQ_SetFps(MI_U64 u64Time, MI_U64 u64OriTime, MI_U32 u32DoneCount)
{
    MI_U32 u32Temp;
    MI_U32 u32Fps = 0;

    if (u32DoneCount)
    {
        u32Temp = (MI_U32)(u64Time - u64OriTime) / u32DoneCount;
        if (u32Temp)
        {
            u32Fps = 10000000 / u32Temp;
        }
    }
    return u32Fps;
}

void HAL_DISP_IRQ_SetDevIntClr(MI_U32 u32DevId, MI_U16 val)
{
    MI_U32 u32ClrReg = 0x123CD4;

    HAL_DISP_UTILITY_W2BYTEMSKDirect(u32ClrReg, val, 0xFC00, NULL);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123CD6, 0x0001, 0x0001, NULL);
}

static void _HAL_DISP_IRQ_GetTimeZoneFlag(HAL_DISP_IRQ_Type_e enType, MI_U32 *pu32Flag, MI_U32 u32DevId)
{
    MI_U16 u16Val, u16MskVal, u16ClrVal;
    HAL_DISP_IRQ_DeviceStatus_t stDeviceStatus;
    MI_U64 u64CurTime = DRV_DISP_OS_GetSystemTimeStamp();
    MI_U32 u32ClrReg = 0x123CD4, u32FlgReg, u32MskReg;
    MI_U32 u32VDeDoneCnt;

    CamOsMemset(&stDeviceStatus, 0, sizeof(HAL_DISP_IRQ_DeviceStatus_t));
    u16Val = REG_DISP_IRQ_FLAG;
    u16MskVal = REG_DISP_IRQ_MASK;
    *pu32Flag = 0;
    u16ClrVal = u16Val & ~u16MskVal;
    _HAL_DISP_IRQ_GetDeviceStatus(&stDeviceStatus);
    DISP_DBG(260, DISP_DBG_LEVEL_IRQ_INTERNAL, ", Id:%d, enType:%x, Msk:%04x, Val:%04x @%llu\n", u32DevId, enType,
             u16MskVal, u16Val, u64CurTime);
    _HAL_DISP_IRQ_PrintDeviceStatus(u32DevId, &stDeviceStatus);
    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VS_POSITIVE)
    {
        if (u16Val & 0x0004)
        {
            g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64VSCnt++;
            g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp[1] = u64CurTime;
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_TIMEZONE_VS_POSITIVE;
        }
    }
    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
    {
        if (u16Val & 0x0010)
        {
            u32VDeDoneCnt = g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64VDeDoneCnt;
            if (u32VDeDoneCnt % 1000 == 0)
            {
                g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64fps =
                    HAL_DISP_IRQ_SetFps(g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp[0],
                                        g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp_Vde0, 1000);
                g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp_Vde0 = u64CurTime;
            }
            g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp[0] = u64CurTime;
            g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64VDeDoneCnt++;
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
            HAL_DISP_SetTimeGenStartFlag(1, NULL, u32DevId);
        }
    }
    g_stDispIrqHist.stWorkingStatus.stTimeZoneStatus[u32DevId].u32IrqFlags = *pu32Flag;
    HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(u32ClrReg, u16ClrVal, 0xFFFF);
}

static void _HAL_DISP_IRQ_ClearTimeZone(HAL_DISP_IRQ_Type_e enType, MI_U32 u32DevId) {}

static void _HAL_DISP_IRQ_GetTimeZoneStatus(HAL_DISP_IRQ_TimeZoneStatus_t *pstStatus, MI_U32 u32DevId)
{
    MI_U64 u64Time;

    pstStatus->u32IrqFlags = g_stDispIrqHist.stWorkingStatus.stTimeZoneStatus[u32DevId].u32IrqFlags;
    pstStatus->u64TimeStamp[3] = g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp[0];
    u64Time = g_stDispIrqHist.stWorkingHist.stTimeZoneHist[u32DevId].u64TimeStamp[1];
    pstStatus->u64TimeStamp[0] = u64Time;
    pstStatus->u64TimeStamp[1] = u64Time;
    pstStatus->u64TimeStamp[2] = u64Time;
}

MI_U8 HAL_DISP_IRQ_IoCtl(HAL_DISP_IRQ_IoctlConfig_t *pCfg)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCfg->pDispCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_DmaContain_t *pstDmaContain;

    if (pstDispCtx == NULL)
    {
        DISP_ERR(334, ", Null DispCtx\n");
        return 0;
    }
    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
        DISP_DBG(342, DISP_DBG_LEVEL_IRQ, ", ContainId:%d, DevId:%d, Ioctl:%s, IrqType:%s\n", pstDispCtx->u32ContainIdx,
                 pstDevContain->u32DevId, PARSING_IRQ_IOCTL_TYPE(pCfg->enIoctlType), PARSING_IRQ_TYPE(pCfg->enIrqType));
    }
    else
    {
        pstDmaContain = pstDispCtx->pstCtxContain->pstDmaContain[pstDispCtx->u32ContainIdx];
        pstDevContain = pstDmaContain->pSrcDevContain;
        if (pstDevContain)
        {
            DISP_DBG(353, DISP_DBG_LEVEL_DMA, ", ContainId:%d, DmaId:%d, Ioctl:%s, IrqType:%s\n",
                     pstDispCtx->u32ContainIdx, pstDmaContain->u32DmaId, PARSING_IRQ_IOCTL_TYPE(pCfg->enIoctlType),
                     PARSING_IRQ_TYPE(pCfg->enIrqType));
        }
        else
        {
            DISP_ERR(359, ", Dma No Bind Src Device\n");
            return 0;
        }
    }
    switch (pCfg->enIoctlType)
    {
        case E_HAL_DISP_IRQ_IOCTL_ENABLE:
            _HAL_DISP_IRQ_EnableIsr(pCfg->enIrqType, (MI_U8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_GET_FLAG:
            _HAL_DISP_IRQ_GetFlag(pCfg->enIrqType, (MI_U32 *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_CLEAR:
            _HAL_DISP_IRQ_Clear(pCfg->enIrqType, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_GET_ID:
            _HAL_DISP_IRQ_GetId((MI_U8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED:
            _HAL_DISP_IRQ_SupportedTimeZoneIsr((MI_U8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID:
            _HAL_DISP_IRQ_GetTimeZoneIsrIdx((MI_U8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE:
            _HAL_DISP_IRQ_EnableTimeZoneIsr(pCfg->enIrqType, (MI_U8 *)pCfg->pParam);
            break;
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG:
            _HAL_DISP_IRQ_GetTimeZoneFlag(pCfg->enIrqType, (MI_U32 *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_STATUS:
            _HAL_DISP_IRQ_GetTimeZoneStatus((HAL_DISP_IRQ_TimeZoneStatus_t *)pCfg->pParam, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR:
            _HAL_DISP_IRQ_ClearTimeZone(pCfg->enIrqType, pstDevContain->u32DevId);
            break;
        case E_HAL_DISP_IRQ_IOCTL_LCD_ENABLE:
        case E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG:
        case E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR:
        case E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID:
            HAL_DISP_OUTPATH_LcdIrqIoCtl(pCfg);
            break;
        default:
            bRet = 0;
            DISP_ERR(424, ", UnKnown Irq Iocl:%d\n", pCfg->enIoctlType);
            break;
    }
    return bRet;
}

void HAL_DISP_IRQ_SetDmaTriggerCount(MI_U8 u8Reset, MI_U32 u32DevId)
{
    if (u8Reset)
    {
        g_stDispIrqHist.stWorkingHist.stDmaHist[u32DevId].u64FrTrigCnt = 0;
        g_stDispIrqHist.stWorkingHist.stDmaHist[u32DevId].u64TimeStamp[5] = 0;
    }
    else
    {
        g_stDispIrqHist.stWorkingHist.stDmaHist[u32DevId].u64FrTrigCnt++;
        g_stDispIrqHist.stWorkingHist.stDmaHist[u32DevId].u64TimeStamp[5] = DRV_DISP_OS_GetSystemTimeStamp();
    }
}

void HAL_DISP_IRQ_SetDacMute(MI_U8 u8Mute) {}

void HAL_DISP_IRQ_SetFpllEn(MI_U32 u32FpllId, MI_U8 u8bEn) {}

void HAL_DISP_IRQ_SetDacEn(MI_U32 u32DevId, MI_U8 u8bEn) {}

void HAL_DISP_IRQ_Init(void)
{
    g_stDispIrqHist.stWorkingStatus.stDmaStatus[0].u8bDmaIdle = 1;
    g_stDispIrqHist.stWorkingStatus.stDmaStatus[0].u8DmaBindDevSrc = 0xFF;
    g_stDispIrqHist.stWorkingStatus.stDmaStatus[0].u8DmaBindDevDst = 0xFF;
}
