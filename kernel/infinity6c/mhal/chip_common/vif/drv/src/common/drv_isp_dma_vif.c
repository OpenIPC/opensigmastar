#include "../../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../../hal/infinity6c/pub/hal_isp_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/drv_isp_private_vif.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/infinity6c/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../../hal/infinity6c/pub/hal_vif.h"

extern CamOsSpinlock_t g_stSelSpinLock;

#define VIF_ISP_SEL_LOCK()                         \
    do                                             \
    {                                              \
        if (in_irq())                              \
            CamOsSpinLock(&g_stSelSpinLock);       \
        else                                       \
            CamOsSpinLockIrqSave(&g_stSelSpinLock); \
    } while (0)
#define VIF_ISP_SEL_UNLOCK()                            \
    do                                                  \
    {                                                   \
        if (in_irq())                                   \
            CamOsSpinUnlock(&g_stSelSpinLock);          \
        else                                            \
            CamOsSpinUnlockIrqRestore(&g_stSelSpinLock); \
    } while (0)

static inline int _DrvVifIspGetDmaIspPipeIdByCh(unsigned int nCh, VifIspWdmaId_e *peIspDmaId, VifIspPipe_e *peIspPipeId);
int DrvVifIspWdmaDisable(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIspWdmaUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr, u8 u8Skip);
int DrvVifIspWdmaUpdateFieldAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr, u8 u8Skip);
void DrvVifIspWdmaFifoPush(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIspWdmaReset(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIspAfifoWdmaReset(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIspAfifoReset(ISP_DRV_HANDLE handle, unsigned int channel);
int DrvVifIspAfifoClkEnable(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int enable);
int DrvVifIspWdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int channel, VifIspWdmaFrameIndex_e frame_index_mode);
void DrvVifIspWdmaInit(ISP_DRV_HANDLE handle);
s32 DrvVifIspWdmaConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, ss_miu_addr_t raw_addr);
s32 DrvVifIspWdmaEnable(ISP_DRV_HANDLE handle, u32 channel, u8 enable);
s32 DrvVifIspWdmaUpdatePitch(ISP_DRV_HANDLE handle, u32 channel, u32 pitch);
s32 DrvVifIspGetWdmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);
s32 DrvVifIspGetSubWdmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);
int DrvVifIspWdmaFbcEnable(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL bEn);
int DrvVifIspWdmaFbcConfig(ISP_DRV_HANDLE handle, u32 channel, u32 Width);
int DrvVifIspWdmaGetInfo(ISP_DRV_HANDLE handle, u32 channel, u8 sel, IspDmaInfo_u *info);
int DrvVifIspWdmaBaseUpModeEnable(ISP_DRV_HANDLE handle, u32 channel, MS_BOOL bEn);
int DrvVifIspWdma2FieldTrigEnable(ISP_DRV_HANDLE handle, u32 channel, MS_BOOL bEn, MS_BOOL bIrqEn);
int DrvVifIspWdmaGetEvent(ISP_DRV_HANDLE handle, u32 channel, u8 *event);
int DrvVifIspWdmaEventClr(ISP_DRV_HANDLE handle, u32 channel, VifIspWdmaEvent_e event);
int DrvVifIspWdmaReqBustNum(ISP_DRV_HANDLE handle, u32 channel, int num);
int DrvVifIspGetWdmaReqBustNum(ISP_DRV_HANDLE handle, u32 channel, int *num);
int DrvVifIspWdmaReqThd(ISP_DRV_HANDLE handle, u32 channel, int thd);
int DrvVifIspGetWdmaAReqThd(ISP_DRV_HANDLE handle, u32 channel, int *thd);
int DrvVifIspWdmaSetCrcMode(ISP_DRV_HANDLE handle, u32 channel, MHalCrcMode_e CrcMode);
int DrvVifIsp_WDMASetLineCntHit(ISP_DRV_HANDLE handle, u32 channel, u32 LineCnt);
int DrvVifIspWdmaWffStart(ISP_DRV_HANDLE handle, u32 channel, u16 u16WffStart);
int DrvVifIspWdmaWffSize(ISP_DRV_HANDLE handle, unsigned int channel, u16 u16WffSize);
int DrvVifIspWdmaWffAlloc(ISP_DRV_HANDLE handle, u32 u32Pipe, u16 u16WffSize, u16 *u16WffStart);

static inline int _DrvVifIspGetDmaIspPipeIdByCh(unsigned int nCh, VifIspWdmaId_e *peIspDmaId, VifIspPipe_e *peIspPipeId)
{
    return HalVifIspGetDmaIspPipeIdByCh(nCh, peIspDmaId, peIspPipeId);
}

int DrvVifIspWdmaDisable(ISP_DRV_HANDLE handle, unsigned int channel)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaEnable(hal, eIspDmaId, 0);
    HalVifIspWdmanofifoemptyirq(hal, eIspDmaId, 0);
    HalVifIspWdmaReset(hal, eIspDmaId);
    HalVifIspRawStoreMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 0);
    HalVifClearSwWdmaDoneStatus(eIspDmaId);

    return 0;
}

int DrvVifIspWdmaUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr, u8 u8Skip)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaBaseAddr(hal, eIspDmaId, raw_addr, u8Skip);

    return 0;
}

int DrvVifIspWdmaUpdateFieldAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr, u8 u8Skip)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaBase1Addr(hal, eIspDmaId, raw_addr, u8Skip);

    return 0;
}

void DrvVifIspWdmaFifoPush(ISP_DRV_HANDLE handle, unsigned int channel)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaFifoPush(hal, eIspDmaId);
}

int DrvVifIspWdmaReset(ISP_DRV_HANDLE handle, unsigned int channel)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;
    u32 u32VifPipe;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    if (DrvVifGetPipeByPhyChn(channel, &u32VifPipe) != 0)
    {
        return -1;
    }

    _DrvVifIspGetDmaIspPipeIdByCh(u32VifPipe, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaReset(hal, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvVifIspWdmaReset);

int DrvVifIspAfifoWdmaReset(ISP_DRV_HANDLE handle, unsigned int channel)
{
    u32 u32VifPipe;
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    if (DrvVifGetPipeByPhyChn(channel, &u32VifPipe) != 0 || u32VifPipe >= 4)
    {
        return -1;
    }

    _DrvVifIspGetDmaIspPipeIdByCh(u32VifPipe, &eIspDmaId, &eIspPipeId);

    if (DrvVifGetPipe2PortStatus(u32VifPipe, 0))
    {
        HalVifIspWdmaReset(hal, eIspDmaId);
    }

    HalVifIspAffReset(hal, channel / 4);

    return 0;
}
EXPORT_SYMBOL(DrvVifIspAfifoWdmaReset);

int DrvVifIspAfifoReset(ISP_DRV_HANDLE handle, unsigned int channel)
{
    u32 u32VifPipe;
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;
    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;
    u32 nVifGroup = 0;
    MHalHDRType_e eHdrType;
    HalVifInfo_t pHalInfo;
    MHal_VIF_WorkMode_e eWorkMode;

    if (HalVifDevId2GroupId(channel, &nVifGroup) != 0)
    {
        return -1;
    }

    eHdrType = DrvVifGetHdrMode(nVifGroup);
    eWorkMode = DrvVifGetWorkMode(channel);

    if (DrvVifGetPipeByPhyChn(channel, &u32VifPipe) != 0 || u32VifPipe >= 4)
    {
        return -1;
    }

    _DrvVifIspGetDmaIspPipeIdByCh(u32VifPipe, &eIspDmaId, &eIspPipeId);
    HalVifGetInfo(channel, &pHalInfo);

    HalVifIspAffReset(hal, nVifGroup);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL)
    {
        if (eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
        {
            HalVifIspAffReset(hal, nVifGroup + 2);
        }
        else if (eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE && pHalInfo.nCropW >= 2560)
        {
            HalVifIspAffReset(hal, nVifGroup + 1);
        }
    }

    return 0;
}

int DrvVifIspAfifoClkEnable(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int enable)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (channel != 16)
    {
        HalVifIspAffClkEnable(hal, channel / 4, enable);
    }

    return 0;
}

int DrvVifIspWdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int channel, VifIspWdmaFrameIndex_e frame_index_mode)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    return HalVifIspWdmaSetFrameIndexMode(hal, eIspDmaId, frame_index_mode);
}

void DrvVifIspWdmaInit(ISP_DRV_HANDLE handle)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;
    VifIspWdmaId_e eIspDmaId;

    for (eIspDmaId = E_ISP_DMA_PIPE_0; eIspDmaId < E_ISP_DMA_GENERAL; eIspDmaId++)
    {
        HalVifIspWdmaFBCVsyncSel(hal, eIspDmaId);
    }
}

s32 DrvVifIspWdmaConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, ss_miu_addr_t raw_addr)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    ISP_DATAPRECISION eOutPrec;
    IspWdmaCfg_t tWdmaCfg;

    switch (in_prec)
    {
        case ISP_DATAPRECISION_8:
            eOutPrec = ISP_DATAPRECISION_1T4P_8;
            break;
        case ISP_DATAPRECISION_10:
            eOutPrec = ISP_DATAPRECISION_1T4P_10;
            break;
        case ISP_DATAPRECISION_12:
            eOutPrec = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_FBC_12:
            eOutPrec = ISP_DATAPRECISION_FBC_12;
            break;
        case ISP_DATAPRECISION_CE:
            eOutPrec = ISP_DATAPRECISION_CE;
            break;
        case ISP_DATAPRECISION_16:
            eOutPrec = ISP_DATAPRECISION_1T4P_16;
            break;
        default:
            return -1;
    }

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmanofifoemptyirq(hal, eIspDmaId, 1);
    HalVifIspRawStoreMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 1);
    HalVifIspWdmaSetPitch(hal, eIspDmaId, width, height, eOutPrec);
    HalVifIspWdmaDataPrecision(hal, eIspDmaId, eOutPrec);
    HalVifIspSenDataPrecision(hal, eIspDmaId, in_prec);
    if (eOutPrec == ISP_DATAPRECISION_1T4P_8 || eOutPrec == ISP_DATAPRECISION_1T4P_10
        || eOutPrec == ISP_DATAPRECISION_1T4P_12 || eOutPrec == ISP_DATAPRECISION_FBC_12)
    {
        HalVifIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 1);
    }
    else
    {
        HalVifIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 0);
    }

    HalVifIspWdmaGetMiuReqParam(hal, eIspDmaId, &tWdmaCfg, width, height, eOutPrec);
    HalVifIspWdmaSetHighPri(hal, eIspDmaId, 0);
    HalVifIspWdmaReqThd(hal, eIspDmaId, tWdmaCfg.u8MiuReqThrd);
    HalVifIspWdmaReqHighPriThd(hal, eIspDmaId, 0xF);
    HalVifIspWdmaReqBustNum(hal, eIspDmaId, tWdmaCfg.u8MiuReqMax);
    HalVifIspWdmaStatusClear(hal, eIspDmaId);
    HalVifIspWdmaFifoBaseClr(hal, eIspDmaId);
    HalVifIspWdmaFieldModeConfig(hal, eIspDmaId, 2, 3);
    HalVifIspWdmaSetFifoStart(hal, eIspDmaId);
    HalVifIspWdmaTimerEnable(hal, eIspDmaId, 1);

    return 0;
}

s32 DrvVifIspWdmaEnable(ISP_DRV_HANDLE handle, u32 channel, u8 enable)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaEnable(hal, eIspDmaId, enable);

    return 0;
}

s32 DrvVifIspWdmaUpdatePitch(ISP_DRV_HANDLE handle, u32 channel, u32 pitch)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaUpdatePitch(hal, eIspDmaId, pitch);

    return 0;
}

s32 DrvVifIspGetWdmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspGetDmaInfo(hal, eIspDmaId, info);

    return 0;
}

s32 DrvVifIspGetSubWdmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspGetSubDmaInfo(hal, eIspDmaId, info);

    return 0;
}

int DrvVifIspWdmaFbcEnable(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL bEn)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaFbcEnable(hal, eIspDmaId, bEn);

    return 0;
}

int DrvVifIspWdmaFbcConfig(ISP_DRV_HANDLE handle, u32 channel, u32 Width)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaFbcWidth(hal, eIspDmaId, Width);

    return 0;
}

int DrvVifIspWdmaGetInfo(ISP_DRV_HANDLE handle, u32 channel, u8 sel, IspDmaInfo_u *info)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    VIF_ISP_SEL_LOCK();
    HalVifIspWdmaGetInfo(hal, eIspDmaId, sel, info);
    VIF_ISP_SEL_UNLOCK();

    return 0;
}

int DrvVifIspWdmaBaseUpModeEnable(ISP_DRV_HANDLE handle, u32 channel, MS_BOOL bEn)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaBaseUpmodeEnable(hal, eIspDmaId, bEn);

    return 0;
}

int DrvVifIspWdma2FieldTrigEnable(ISP_DRV_HANDLE handle, u32 channel, MS_BOOL bEn, MS_BOOL bIrqEn)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdma2FieldTrigEnable(hal, eIspDmaId, bEn, bIrqEn);

    return 0;
}

int DrvVifIspWdmaGetEvent(ISP_DRV_HANDLE handle, u32 channel, u8 *event)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaGetEvent(hal, eIspDmaId, event);

    return 0;
}

int DrvVifIspWdmaEventClr(ISP_DRV_HANDLE handle, u32 channel, VifIspWdmaEvent_e event)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaEventClr(hal, eIspDmaId, event);

    return 0;
}

int DrvVifIspWdmaReqBustNum(ISP_DRV_HANDLE handle, u32 channel, int num)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaReqBustNum(hal, eIspDmaId, num);

    return 0;
}
EXPORT_SYMBOL(DrvVifIspWdmaReqBustNum);

int DrvVifIspGetWdmaReqBustNum(ISP_DRV_HANDLE handle, u32 channel, int *num)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaGetReqBustNum(hal, eIspDmaId, num);

    return 0;
}
EXPORT_SYMBOL(DrvVifIspGetWdmaReqBustNum);

int DrvVifIspWdmaReqThd(ISP_DRV_HANDLE handle, u32 channel, int thd)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaReqThd(hal, eIspDmaId, thd);

    return 0;
}
EXPORT_SYMBOL(DrvVifIspWdmaReqThd);

int DrvVifIspGetWdmaAReqThd(ISP_DRV_HANDLE handle, u32 channel, int *thd)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaGetReqThd(hal, eIspDmaId, thd);

    return 0;
}
EXPORT_SYMBOL(DrvVifIspGetWdmaAReqThd);

int DrvVifIspWdmaSetCrcMode(ISP_DRV_HANDLE handle, u32 channel, MHalCrcMode_e CrcMode)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaSetCrcMode(hal, eIspDmaId, CrcMode);

    return 0;
}

int DrvVifIsp_WDMASetLineCntHit(ISP_DRV_HANDLE handle, u32 channel, u32 LineCnt)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaSetLineCntHit(hal, eIspDmaId, LineCnt);

    return 0;
}

int DrvVifIspWdmaWffStart(ISP_DRV_HANDLE handle, u32 channel, u16 u16WffStart)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaWffStart(hal, eIspDmaId, u16WffStart);

    return 0;
}

int DrvVifIspWdmaWffSize(ISP_DRV_HANDLE handle, unsigned int channel, u16 u16WffSize)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    _DrvVifIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);

    HalVifIspWdmaWffSize(hal, eIspDmaId, u16WffSize);

    return 0;
}

int DrvVifIspWdmaWffAlloc(ISP_DRV_HANDLE handle, u32 u32Pipe, u16 u16WffSize, u16 *u16WffStart)
{
    DrvVifIspHandle_t *isp = handle;
    ISP_HAL_HANDLE hal = isp->hal;
    u16 u16WffSizeTemp = 0;
    u16 u16WffStartTemp = 0;
    u8 u8ValidMask = 0xF;
    u8 u8Bit, u8Shift;
    u8 i;
    u32 u32TmpPipe;

    VifIspWdmaId_e eIspDmaId = E_ISP_DMA_PIPE_0;
    VifIspPipe_e eIspPipeId = E_ISP_PIPE_0;

    for (i = 0; i < 2; i++)
    {
        u32TmpPipe = (u32Pipe / 2) * 2 + i;
        if (u32TmpPipe != u32Pipe && DrvVifGetPipe2PortStatus(u32TmpPipe, 0))
        {
            _DrvVifIspGetDmaIspPipeIdByCh(u32TmpPipe, &eIspDmaId, &eIspPipeId);
            HalVifIspWdmaWffGetStart(hal, eIspDmaId, &u16WffStartTemp);
            HalVifIspWdmaWffGetSize(hal, eIspDmaId, &u16WffSizeTemp);
            u8Bit = (1 << (u16WffSizeTemp / 128)) - 1;
            u8Shift = u16WffStartTemp / 128;
            u8ValidMask &= ~(u8Bit << u8Shift);
        }
    }

    u8Bit = (1 << (u16WffSize / 128)) - 1;
    for (i = 0; i < 2; i++)
    {
        if ((u8ValidMask & (u8Bit << i)) == (u8Bit << i))
        {
            *u16WffStart = i * 128;
            return 0;
        }
    }

    return -1;
}
