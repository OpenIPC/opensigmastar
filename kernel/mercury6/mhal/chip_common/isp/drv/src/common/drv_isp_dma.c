#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/mercury6/pub/hal_isp.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

static int DrvIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId);
int DrvIsp_RawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing);
int DrvIsp_RawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);
int DrvIsp_RawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_RawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, u32 nMiuAddr, u32 nIsCompressed, u32 nIsRing, u32 nPitch, u32 nStartX);
int DrvIsp_RawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);
int DrvIsp_RawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);
int DrvIsp_RawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);
int DrvIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_RawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, u16 nFenceID);
u16 DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);
int DrvIsp_SetDebugFenceID(ISP_DRV_HANDLE handle, u16 id, u16 nFenceID);
u16 DrvIsp_GetDebugFenceID(ISP_DRV_HANDLE handle, u16 id);
int DrvIsp_RdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel);
int DrvIsp_RdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, u16 u16FrameIdx);
int DrvIsp_RdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);
int DrvIsp_WdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel);
int DrvIsp_WdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, u16 u16FrameIdx);
int DrvIsp_WdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);
inline int DrvIsp_IsExtWdma420(void);
inline int DrvIsp_IsExtWdma2(void);
int DrvIsp_ExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int DrvIsp_ExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);
MS_BOOL DrvIsp_IsExtWdmaActEnable(ISP_DRV_HANDLE handle);
int DrvIsp_DMA_RingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIsp_DMA_RingBufferSetSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);
int DrvIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIsp_DMA_FbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIsp_DMA_WdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode);
int DrvIsp_DMA_FbcVsyncSelection(ISP_DRV_HANDLE handle, IspWdmaFbcVsyncSelection eSelection);
int DrvIsp_DMA_FbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width);
int DrvIsp_DMA_FbcInit(ISP_DRV_HANDLE handle, ISP_DATAPRECISION eDataPrecision);
int DrvIsp_DMA_DoubleBuffEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

static int DrvIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId)
{
    switch (nCh)
    {
    case 0:
    default:
        *peIspDmaId = ISP_DMA_PIPE0;
        *peIspPipeId = ISP_PIPE_0;
        break;
    case 1:
        *peIspDmaId = ISP_DMA_PIPE1;
        *peIspPipeId = ISP_PIPE_1;
        break;
    case 2:
        *peIspDmaId = ISP_DMA_PIPE2;
        *peIspPipeId = ISP_PIPE_2;
        break;
    case 3:
        *peIspDmaId = ISP_DMA_PIPE3;
        *peIspPipeId = ISP_PIPE_MAX;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        *peIspDmaId = nCh;
        *peIspPipeId = ISP_PIPE_0;
        break;
    }

    return 0;
}

int DrvIsp_RawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;
    unsigned int eDataPrecision = eIspDataPrecision;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    if (nIsCompressed)
    {
        if (eDataPrecision == ISP_DATAPRECISION_10 || eDataPrecision == ISP_DATAPRECISION_12)
            eDataPrecision = ISP_DATAPRECISION_FBC_12;
    }

    DrvIsp_DMA_FbcEnable(handle, eIspDmaId, eDataPrecision == ISP_DATAPRECISION_FBC_12);

    if (nIsHeadTail)
    {
        switch (eDataPrecision)
        {
        case ISP_DATAPRECISION_8:
            eDataPrecision = ISP_DATAPRECISION_1T4P_8;
            break;
        case ISP_DATAPRECISION_10:
            eDataPrecision = ISP_DATAPRECISION_1T4P_10;
            break;
        case ISP_DATAPRECISION_12:
            eDataPrecision = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_FBC_12:
            break;
        case ISP_DATAPRECISION_16:
        default:
            eDataPrecision = ISP_DATAPRECISION_1T4P_16;
            break;
        }

        if (eDataPrecision == ISP_DATAPRECISION_1T4P_8 || eDataPrecision == ISP_DATAPRECISION_1T4P_10
            || eDataPrecision == ISP_DATAPRECISION_1T4P_12 || eDataPrecision == ISP_DATAPRECISION_FBC_12)
        {
            nIsHeadTail = 1;
        }
        else
        {
            nIsHeadTail = 0;
        }
    }

    ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, nIsHeadTail);

    ISP_WDMASetPitch(hal, eIspDmaId, nWidth, nHeight, eDataPrecision);
    ISP_SenDataPrecision(hal, eIspDmaId, eDataPrecision);

    if (nIsRing)
    {
        DrvIsp_WdmaSetFrameIndexMode(handle, eIspDmaId, 1);
        DrvIsp_WdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 0);
        DrvIsp_WdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 1);
    }
    else
    {
        DrvIsp_WdmaSetFrameIndexMode(handle, eIspDmaId, 0);
        DrvIsp_RawStorePipeUpdateAddr(handle, eIspDmaId, nMiuAddr);
        DrvIsp_DMA_RingBufferEnable(handle, eIspDmaId, FALSE);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawStorePitchAddrConfig);

int DrvIsp_RawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    if (ptWdmaCfg->nIsHeadTail)
    {
        switch (ptWdmaCfg->eIspDataPrecision)
        {
        case ISP_DATAPRECISION_8:
            ptWdmaCfg->eIspDataPrecision = ISP_DATAPRECISION_1T4P_8;
            break;
        case ISP_DATAPRECISION_10:
            ptWdmaCfg->eIspDataPrecision = ISP_DATAPRECISION_1T4P_10;
            break;
        case ISP_DATAPRECISION_12:
            ptWdmaCfg->eIspDataPrecision = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_FBC_12:
            break;
        case ISP_DATAPRECISION_16:
        default:
            ptWdmaCfg->eIspDataPrecision = ISP_DATAPRECISION_1T4P_16;
            break;
        }

        if (ptWdmaCfg->eIspDataPrecision == ISP_DATAPRECISION_1T4P_8 || ptWdmaCfg->eIspDataPrecision == ISP_DATAPRECISION_1T4P_10
            || ptWdmaCfg->eIspDataPrecision == ISP_DATAPRECISION_1T4P_12 || ptWdmaCfg->eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
        {
            ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, TRUE);
        }
        else
        {
            ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, FALSE);
        }
    }
    else
    {
        ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(hal, eIspDmaId, FALSE);
    }

    ISP_WdmaEnable(isp->hal, eIspDmaId, FALSE, FALSE);
    if (eIspDmaId == ISP_DMA_PIPE1)
        ISP_WdmaReset(hal, eIspDmaId);

    ISP_WDMASetPitch(hal, eIspDmaId, ptWdmaCfg->u32Width, ptWdmaCfg->u32Height, ptWdmaCfg->eIspDataPrecision);

    ISP_RAW_Store_Mode(hal, eIspDmaId, ptWdmaCfg->nIsHeadTail ? ISP_DMA_POSITION_HEAD : ISP_DMA_POSITION_TAIL, 1);
    ISP_SenDataPrecision(hal, eIspDmaId, ptWdmaCfg->eIspDataPrecision);

    ISP_WDMASetHighPri(hal, eIspDmaId, FALSE);
    ISP_WDMAReqThd(hal, eIspDmaId, ptWdmaCfg->u8MiuReqThrd);
    ISP_WDMAReqHighPriThd(hal, eIspDmaId, 15);
    ISP_WDMAReqBustNum(hal, eIspDmaId, ptWdmaCfg->u8MiuReqMax);

    ISP_WDMAAuto(hal, eIspDmaId, ptWdmaCfg->nIsRawStoreAutoMode);

    ISP_WDMAStatusClear(hal, eIspDmaId);
    ISP_WdmaEnable(hal, eIspDmaId, TRUE, FALSE);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawStorePipeConfig);

int DrvIsp_RawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    ISP_WdmaEnable(hal, eIspDmaId, FALSE, FALSE);
    ISP_WDMAReqThd(hal, eIspDmaId, 0x10);
    ISP_WDMAReqBustNum(hal, eIspDmaId, 0x20);
    ISP_RAW_Store_Mode(hal, eIspDmaId, ISP_DMA_POSITION_HEAD, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawStorePipeDisable);

int DrvIsp_RawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, u32 nMiuAddr, u32 nIsCompressed, u32 nIsRing, u32 nPitch, u32 nStartX)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;
    unsigned int eDataPrecision = eIspDataPrecision;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    if (hal == NULL)
        return -1;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    if (nIsCompressed)
    {
        if (eDataPrecision == ISP_DATAPRECISION_10 || eDataPrecision == ISP_DATAPRECISION_12)
            eDataPrecision = ISP_DATAPRECISION_FBC_12;
    }

    DrvIsp_DMA_FbdEnable(handle, eIspDmaId, eDataPrecision == ISP_DATAPRECISION_FBC_12);

    ISP_RDMASetPitch(hal, eIspDmaId, nWidth, nHeight, eDataPrecision, nPitch, nStartX);

    DrvIsp_RdmaSetFrameIndexMode(handle, eIspDmaId, 1);
    DrvIsp_RdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 0);
    DrvIsp_RdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 1);

    if (nIsRing)
        DrvIsp_DMA_RingBufferSetSize(handle, eIspDmaId, ((nHeight + 7) >> 3) - 1);
    else
        DrvIsp_DMA_RingBufferSetSize(handle, eIspDmaId, nHeight - 1);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawFetchPitchAddrConfig);

int DrvIsp_RawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    if (hal == NULL)
        return -1;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    ISP_RDMAEnable(hal, eIspDmaId, FALSE);

    ISP_RDMASetPitch(hal, eIspDmaId, ptRdmaCfg->u32Width, ptRdmaCfg->u32Height, ptRdmaCfg->eIspDataPrecision, ptRdmaCfg->u32Pitch, ptRdmaCfg->u32StartX);

    ISP_RAW_Fetch_Mode(hal, eIspDmaId, ptRdmaCfg->nIsHeadTail ? ISP_DMA_POSITION_HEAD : ISP_DMA_POSITION_TAIL, 1);

    ISP_SenBayerFmt(hal, eIspPipeId, ptRdmaCfg->eBayerId);

    ISP_SenDataType(hal, eIspPipeId, ptRdmaCfg->eColorSpace);

    if (ptRdmaCfg->eColorSpace == ISP_COLOR_SPACE_YUV)
        ISP_SenYCOrder(hal, eIspPipeId, ptRdmaCfg->eYuvOrder);

    if (ptRdmaCfg->u8MiuReqThrd)
        ISP_RDMAReqThd(hal, eIspDmaId, ptRdmaCfg->u8MiuReqThrd);
    if (ptRdmaCfg->u8MiuReqMax)
        ISP_RDMAReqBustNum(hal, eIspDmaId, ptRdmaCfg->u8MiuReqMax);

    ISP_RMUXSrc(hal, eIspDmaId, ISP_RMUX_SIF);

    ISP_RDMAAuto(hal, eIspDmaId, ptRdmaCfg->nIsRawFetchAutoMode);

    ISP_WdmaGenVsyncLineToRdma(hal, eIspDmaId, ptRdmaCfg->tPipeExtCfg.nWdmaGenVsyncLineToRdma);
    ISP_RdmaVsyncFromLineOrExt(hal, eIspDmaId, ptRdmaCfg->tPipeExtCfg.nRdmaVsyncFromLineOrExt);

    if (ptRdmaCfg->nIsRawFetchAutoMode)
        ISP_RdmaAutoTriggerModeSelect(hal, eIspDmaId, ptRdmaCfg->tPipeExtCfg.nRdmaAutoTriggerModeSelect);

    ISP_InterfaceClkEnable(hal, eIspDmaId, TRUE);

    ISP_RDMAEnable(hal, eIspDmaId, TRUE);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawFetchPipeConfig);

int DrvIsp_RawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    ISP_RDMAEnable(hal, eIspDmaId, FALSE);

    ISP_RAW_Fetch_Mode(hal, eIspDmaId, ISP_DMA_POSITION_HEAD, 0);

    ISP_RMUXSrc(hal, eIspPipeId, ISP_RMUX_SIF);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawFetchPipeDisable);

int DrvIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    ISP_WDMABaseAddr(hal, eIspDmaId, raw_addr);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawStorePipeUpdateAddr);

int DrvIsp_RawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    ISP_RDMABaseAddr(hal, eIspDmaId, raw_addr);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawFetchPipeUpdateAddr);

int DrvIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    ISP_WDMASwTrig(hal, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawStorePipeTrigger);

int DrvIsp_RawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    ISP_RDMASwTrig(hal, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RawFetchPipeTrigger);

int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, u16 nFenceID)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_SetRdmaFenceID(hal, eIspDmaId, nFenceID);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_SetRdmaFenceID);

u16 DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetRdmaFenceID(hal, eIspDmaId);
}
EXPORT_SYMBOL(DrvIsp_GetRdmaFenceID);

int DrvIsp_SetDebugFenceID(ISP_DRV_HANDLE handle, u16 id, u16 nFenceID)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_SetDebugFenceID(hal, id, nFenceID);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_SetDebugFenceID);

u16 DrvIsp_GetDebugFenceID(ISP_DRV_HANDLE handle, u16 id)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetDebugFenceID(hal, id);
}
EXPORT_SYMBOL(DrvIsp_GetDebugFenceID);

int DrvIsp_RdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_RDMAMiuSel(hal, eIspDmaId, u16RdmaMiuSel);
}
EXPORT_SYMBOL(DrvIsp_RdmaMiuSel);

int DrvIsp_RdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, u16 u16FrameIdx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_RDMABaseAddrEx(hal, eIspDmaId, nAddr, u16FrameIdx);
}
EXPORT_SYMBOL(DrvIsp_RdmaUpdateBaseAddrEx);

int DrvIsp_RdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_RDMASetFrameIndexMode(hal, eIspDmaId, u16FrameIdxMode);
}
EXPORT_SYMBOL(DrvIsp_RdmaSetFrameIndexMode);

int DrvIsp_WdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_WDMAMiuSel(hal, eIspDmaId, u16WdmaMiuSel);
}
EXPORT_SYMBOL(DrvIsp_WdmaMiuSel);

int DrvIsp_WdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, u16 u16FrameIdx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_WDMABaseAddrEx(hal, eIspDmaId, nAddr, u16FrameIdx);
}
EXPORT_SYMBOL(DrvIsp_WdmaUpdateBaseAddrEx);

int DrvIsp_WdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_WDMASetFrameIndexMode(hal, eIspDmaId, u16FrameIdxMode);
}
EXPORT_SYMBOL(DrvIsp_WdmaSetFrameIndexMode);

inline int DrvIsp_IsExtWdma420(void)
{
    return ISP_IsExtWdam420();
}
EXPORT_SYMBOL(DrvIsp_IsExtWdma420);

inline int DrvIsp_IsExtWdma2(void)
{
    return ISP_IsExtWdam2();
}
EXPORT_SYMBOL(DrvIsp_IsExtWdma2);

int DrvIsp_ExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_CROP_WIN tIspCropWin;
    WDMA_PATH eExtWdmaPath = tIspExtWdmaAttr.eExtWdmaPath;
    IspDmaId_e id = ISP_ExtWdmaGetId();

    if ((DrvIsp_IsExtWdma420() && eExtWdmaPath == ISP_WDMA_ISP_OUT)
        || (DrvIsp_IsExtWdma2() && eExtWdmaPath == ISP_WDMA_ISP_OUT))
    {
        HalIsp_ExtWdmaActConfig(hal, tIspExtWdmaAttr);
        return 0;
    }

    ISP_WDMABaseAddr(hal, id, tIspExtWdmaAttr.nExtWdmaMiuAddr[0]);

    ISP_WDMASetLineCnt(hal, id, tIspExtWdmaAttr.height - 1);

    if (eExtWdmaPath != ISP_WDMA_DEFAULT_SIF && eExtWdmaPath != ISP_WDMA_DEFAULT_YC)
    {
        tIspCropWin.x_start = tIspExtWdmaAttr.x;
        tIspCropWin.y_start = tIspExtWdmaAttr.y;
        tIspCropWin.width = tIspExtWdmaAttr.width;
        tIspCropWin.height = tIspExtWdmaAttr.height;
        ISP_SetWDMACrop(hal, ISP_PIPE_0, tIspCropWin);
    }
    else
    {
        if (eExtWdmaPath == ISP_WDMA_DEFAULT_SIF)
        {
            ISP_GetISPCrop(hal, ISP_PIPE_0, &tIspCropWin);
            ISP_SetWDMACrop(hal, ISP_PIPE_0, tIspCropWin);
        }
        else
        {
            ISP_GetISPCrop(hal, ISP_PIPE_0, &tIspCropWin);
            tIspCropWin.x_start = 0;
            tIspCropWin.y_start = 0;
            ISP_SetWDMACrop(hal, ISP_PIPE_0, tIspCropWin);
        }
    }

    if (eExtWdmaPath == ISP_WDMA_ISPDS)
    {
        ISP_EnableRawDNWDMAClk(hal, ISP_PIPE_0, TRUE);
    }
    else
    {
        ISP_EnableRawDNWDMAClk(hal, ISP_PIPE_0, FALSE);
    }

    if (eExtWdmaPath == ISP_WDMA_RGBIR_IN)
    {
        ISP_WDMASetPitch(hal, id, tIspCropWin.width, tIspCropWin.height, ISP_DATAPRECISION_8);
        ISP_RGBIR_SetMonitorEnable(hal);
    }
    else
    {
        ISP_WDMASetPitch(hal, id, tIspCropWin.width, tIspCropWin.height, ISP_DATAPRECISION_16);
    }

    ISP_RAW_Store_Mode(hal, id, ISP_DMA_POSITION_HEAD, 1);

    switch (eExtWdmaPath)
    {
    case ISP_WDMA_ISP:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISP);
        break;
    case ISP_WDMA_ISPDS:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISPDS);
        break;
    case ISP_WDMA_ISPSWAPYC:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISPSWAPYC);
        break;
    case ISP_WDMA_VDOS:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_VDOS);
        break;
    case ISP_WDMA_ISP_GREY:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISP_GREY);
        break;
    case ISP_WDMA_ISP_OUT:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISP_OUT);
        break;
    case ISP_WDMA_RGBIR_IN:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_RGBIR_IN);
        break;
    case ISP_WDMA_DEFAULT_SIF:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_SIF);
        break;
    case ISP_WDMA_DEFAULT_YC:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISPSWAPYC);
        break;
    default:
        ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_SIF);
        break;
    }

    ISP_WDMASetHighPri(hal, id, TRUE);
    ISP_WDMAReqThd(hal, id, 11);
    ISP_WDMAReqHighPriThd(hal, id, 15);
    ISP_WDMAReqBustNum(hal, id, 32);

    ISP_WDMAAuto(hal, id, tIspExtWdmaAttr.bStoreAutoMode);

    ISP_WdmaEnable(hal, id, TRUE, FALSE);

    ISP_WDMASwTrig(hal, id);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_ExtWdmaActConfig);

int DrvIsp_ExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e id = ISP_ExtWdmaGetId();

    if (eExtWdmaPath == ISP_WDMA_ISP_OUT)
    {
        HalIsp_ExtWdmaEnable(hal, FALSE, bForceRiuEn);
    }
    else
    {
        ISP_WdmaEnable(hal, id, FALSE, bForceRiuEn);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_ExtWdmaActDisable);

MS_BOOL DrvIsp_IsExtWdmaActEnable(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIsp_IsExtWdamEnable(hal);
}
EXPORT_SYMBOL(DrvIsp_IsExtWdmaActEnable);

int DrvIsp_DMA_RingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_DMARingBufferEnable(hal, eIspDmaId & 0x1, bEn);
}
EXPORT_SYMBOL(DrvIsp_DMA_RingBufferEnable);

int DrvIsp_DMA_RingBufferSetSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_DMASetRingBufferSize(hal, eIspDmaId, nSize);
}
EXPORT_SYMBOL(DrvIsp_DMA_RingBufferSetSize);

int DrvIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_DmaCompressEnable(hal, bEn);
}
EXPORT_SYMBOL(DrvIsp_DMA_CompressEnable);

int DrvIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_DmaFbcEnable(hal, eIspDmaId, bEn);
}
EXPORT_SYMBOL(DrvIsp_DMA_FbcEnable);

int DrvIsp_DMA_FbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_DmaFbdEnable(hal, eIspDmaId, bEn);
}
EXPORT_SYMBOL(DrvIsp_DMA_FbdEnable);

int DrvIsp_DMA_WdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WdmaFifoConfig(hal, bHdrRtMode);
}
EXPORT_SYMBOL(DrvIsp_DMA_WdmaFifoConfig);

int DrvIsp_DMA_FbcVsyncSelection(ISP_DRV_HANDLE handle, IspWdmaFbcVsyncSelection eSelection)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_DmaFbcVsyncSelection(hal, eSelection);
}
EXPORT_SYMBOL(DrvIsp_DMA_FbcVsyncSelection);

int DrvIsp_DMA_FbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_DmaFbdFrameWidth(hal, eIspDmaId, width);
}
EXPORT_SYMBOL(DrvIsp_DMA_FbdFrameWidth);

int DrvIsp_DMA_FbcInit(ISP_DRV_HANDLE handle, ISP_DATAPRECISION eDataPrecision)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal;

    if (eDataPrecision != ISP_DATAPRECISION_FBC_12)
    {
        hal = isp->hal;
        ISP_DmaCompressEnable(hal, FALSE);
        ISP_DmaFbcEnable(hal, ISP_DMA_PIPE0, FALSE);
        ISP_DmaFbcEnable(hal, ISP_DMA_PIPE1, FALSE);
        ISP_DmaFbcEnable(hal, ISP_DMA_PIPE2, FALSE);
        ISP_DmaFbcEnable(hal, ISP_DMA_PIPE3, FALSE);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_DMA_FbcInit);

int DrvIsp_DMA_DoubleBuffEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;

    DrvIsp_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return ISP_DMA_DBF_Enable(hal, eIspDmaId, bEn);
}
EXPORT_SYMBOL(DrvIsp_DMA_DoubleBuffEnable);

