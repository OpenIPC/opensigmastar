#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/infinity6c/pub/hal_isp.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../inc/isplog.h"

#define ISP_DRV_LOG(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x1)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_IS_1T4P_PAK(prec) ((prec) == ISP_DATAPRECISION_1T4P_8 || (prec) == ISP_DATAPRECISION_1T4P_10 || (prec) == ISP_DATAPRECISION_1T4P_12 || (prec) == ISP_DATAPRECISION_FBC_12)

static int _DrvIspGetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId);
int DrvIspRawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, ss_miu_addr_t nMiuAddr, unsigned int nIsCompressed, u32 nRingHeight);
int DrvIspRawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);
int DrvIspRawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIspRawStorePipeEnable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIspRawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, ss_miu_addr_t nMiuAddr, u32 nIsCompressed, u32 nRingHeight, u32 nPitch, u32 nStartX);
int DrvIspRawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);
int DrvIspRawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIspRawFetchPipeEnable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIspRawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);
int DrvIspRawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);
int DrvIspRawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIspRawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIspSetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, u16 nFenceID);
u16 DrvIspGetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);
int DrvIspSetDebugFenceID(ISP_DRV_HANDLE handle, u16 id, u16 nFenceID);
u16 DrvIspGetDebugFenceID(ISP_DRV_HANDLE handle, u16 id);
int DrvIspRdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel);
int DrvIspRdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);
int DrvIspRdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);
int DrvIspWdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel);
int DrvIspWdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);
int DrvIspWdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);
inline int DrvIspIsExtWdma420(void);
inline int DrvIspIsSegExtDma(void);
int DrvIspExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int DrvIspExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);
MS_BOOL DrvIspIsExtWdmaActEnable(ISP_DRV_HANDLE handle);
int DrvIspSegResetById(ISP_DRV_HANDLE handle, u32 nSegId);
int DrvIspSegExtRdmaConfig(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg);
int DrvIspSegExtRdmaRawFetchBaseAddr(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode, ss_miu_addr_t raw_addr);
int DrvIspSegExtRdmaRawFetchTrigger(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode);
inline int DrvIspSetSegEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DrvIspSetSegWidthHeight(ISP_DRV_HANDLE handle, u32 nSegId, u32 nWidth, u32 nHeight);
inline int DrvIspSegRawFetchMode(ISP_DRV_HANDLE handle, u32 nSegId, u32 nEn);
int DrvIspSetSegBayerFmt(ISP_DRV_HANDLE handle, u32 nSegId, SEN_BAYER bayer);
int DrvIspSetSegRgbirFmt(ISP_DRV_HANDLE handle, u32 nSegId, SEN_RGBIR RGBIR_ID);
int DrvIspSetSegOutputLineCountInt(ISP_DRV_HANDLE handle, u32 nSegId, u32 Line);
int DrvIspSetSegRdma2StaEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DrvIspWdmaSwResetByPipe(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DrvIspDmaRingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIspDmaSetRingBufferSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);
int DrvIspDmaFetchRingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIspDmaFetchSetRingBufferSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);
int DrvIspDmaFbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIspDmaFbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DrvIspDmaWdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode);
int DrvIspDmaFbcVsyncSelection(ISP_DRV_HANDLE handle, IspWdmaFbcVsyncSelection eSelection);
int DrvIspDmaFbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width);
inline int DrvIspDmaFbcInit(ISP_DRV_HANDLE handle, ISP_DATAPRECISION eDataPrecision);
int DrvIspDmaDoubleBuffEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

static int _DrvIspGetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId)
{
    switch (nCh)
    {
    case 0:
    default:
        *peIspDmaId = E_ISP_DMA_PIPE0;
        *peIspPipeId = E_ISP_PIPE_0;
        break;
    case 1:
        *peIspDmaId = E_ISP_DMA_PIPE1;
        *peIspPipeId = E_ISP_PIPE_1;
        break;
    case 2:
        *peIspDmaId = E_ISP_DMA_PIPE2;
        *peIspPipeId = E_ISP_PIPE_2;
        break;
    case 3:
        *peIspDmaId = E_ISP_DMA_PIPE3;
        *peIspPipeId = E_ISP_PIPE_MAX;
        break;
    }

    return 0;
}

int DrvIspRawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, ss_miu_addr_t nMiuAddr, unsigned int nIsCompressed, u32 nRingHeight)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;
    unsigned int eDataPrecision = eIspDataPrecision;

    if (hal == NULL)
        return -1;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    if (nIsCompressed)
    {
        if (eDataPrecision == ISP_DATAPRECISION_10 || eDataPrecision == ISP_DATAPRECISION_12)
            eDataPrecision = ISP_DATAPRECISION_FBC_12;
    }

    DrvIspDmaFbcEnable(handle, eIspDmaId, eDataPrecision == ISP_DATAPRECISION_FBC_12);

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

        if (ISP_IS_1T4P_PAK(eDataPrecision))
            HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 1);
        else
            HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 0);
    }
    else
    {
        HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 0);
    }

    ISP_DRV_LOG("[%s]w=%d,h=%d,r=%d,d=(%d,%d)\n", __FUNCTION__, nWidth, nHeight, nRingHeight, eDataPrecision, eIspDataPrecision);

    HalIspWdmaEnable(hal, eIspDmaId, 0, 0);
    HalIspWdmaReset(hal, eIspDmaId);
    HalIspWdmaSetPitch(hal, eIspDmaId, nWidth, nHeight, eDataPrecision);
    HalIspSenDataPrecision(hal, eIspDmaId, eDataPrecision);

    if (nRingHeight)
    {
        DrvIspWdmaSetFrameIndexMode(handle, eIspDmaId, 1);
        DrvIspDmaSetRingBufferSize(handle, eIspDmaId, nRingHeight - 1);
        DrvIspDmaRingBufferEnable(handle, eIspDmaId, 1);
        DrvIspWdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 0);
        DrvIspWdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 1);
    }
    else
    {
        DrvIspWdmaSetFrameIndexMode(handle, eIspDmaId, 0);
        DrvIspDmaRingBufferEnable(handle, eIspDmaId, 0);
        DrvIspRawStorePipeUpdateAddr(handle, eIspDmaId, nMiuAddr);
    }

    DrvIspRawStorePipeEnable(handle, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawStorePitchAddrConfig);

int DrvIspRawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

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

        if (ISP_IS_1T4P_PAK(ptWdmaCfg->eIspDataPrecision))
            HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 1);
        else
            HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 0);
    }
    else
    {
        HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 0);
    }

    HalIspWdmaEnable(isp->hal, eIspDmaId, 0, 0);
    if (eIspDmaId == E_ISP_DMA_PIPE1)
        HalIspWdmaReset(hal, eIspDmaId);

    if (eIspDmaId == E_ISP_DMA_PIPE0 || eIspDmaId == E_ISP_DMA_PIPE1)
        HalIspWdmaSetFifoSize(hal, eIspDmaId, 3);

    HalIspWdmaSetPitch(hal, eIspDmaId, ptWdmaCfg->u32Width, ptWdmaCfg->u32Height, ptWdmaCfg->eIspDataPrecision);
    HalIspRawStoreMode(hal, eIspDmaId, ptWdmaCfg->nIsHeadTail ? E_ISP_DMA_POSITION_HEAD : E_ISP_DMA_POSITION_TAIL, 1);
    HalIspSenDataPrecision(hal, eIspDmaId, ptWdmaCfg->eIspDataPrecision);
    HalIspWdmaSetHighPri(hal, eIspDmaId, 0);
    if (ptWdmaCfg->u8MiuReqThrd)
        HalIspWdmaReqThd(hal, eIspDmaId, ptWdmaCfg->u8MiuReqThrd);
    HalIspWdmaReqHighPriThd(hal, eIspDmaId, 15);
    if (ptWdmaCfg->u8MiuReqMax)
        HalIspWdmaReqBustNum(hal, eIspDmaId, ptWdmaCfg->u8MiuReqMax);
    HalIspWdmaAuto(hal, eIspDmaId, ptWdmaCfg->nIsRawStoreAutoMode);
    HalIspWdmaStatusClear(hal, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawStorePipeConfig);

int DrvIspRawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaEnable(hal, eIspDmaId, 0, 0);
    HalIspWdmaReqThd(hal, eIspDmaId, 0x10);
    HalIspWdmaReqBustNum(hal, eIspDmaId, 0x20);
    HalIspRawStoreMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawStorePipeDisable);

int DrvIspRawStorePipeEnable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaEnable(hal, eIspDmaId, 1, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawStorePipeEnable);

int DrvIspRawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, ss_miu_addr_t nMiuAddr, u32 nIsCompressed, u32 nRingHeight, u32 nPitch, u32 nStartX)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;
    unsigned int eDataPrecision = eIspDataPrecision;

    if (hal == NULL)
        return -1;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    if (nIsCompressed)
    {
        if (eDataPrecision == ISP_DATAPRECISION_10 || eDataPrecision == ISP_DATAPRECISION_12)
            eDataPrecision = ISP_DATAPRECISION_FBC_12;
    }

    DrvIspDmaFbdEnable(handle, eIspDmaId, eDataPrecision == ISP_DATAPRECISION_FBC_12);

    ISP_DRV_LOG("[%s]w=%d,h=%d,r=%d,d=(%d,%d)\n", __FUNCTION__, nWidth, nHeight, nRingHeight, eDataPrecision, eIspDataPrecision);

    HalIspRdmaEnable(hal, eIspDmaId, 0);
    HalIspRdmaReset(hal, eIspDmaId);
    HalIspRdmaSetPitch(hal, eIspDmaId, nWidth, nHeight, eDataPrecision, nPitch, nStartX);

    if (nRingHeight)
    {
        DrvIspRdmaSetFrameIndexMode(handle, eIspDmaId, 1);
        DrvIspDmaFetchSetRingBufferSize(handle, eIspDmaId, nRingHeight - 1);
        DrvIspDmaFetchRingBufferEnable(handle, eIspDmaId, 1);
        DrvIspRdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 0);
        DrvIspRdmaUpdateBaseAddrEx(handle, eIspDmaId, nMiuAddr, 1);
    }
    else
    {
        DrvIspRdmaSetFrameIndexMode(handle, eIspDmaId, 0);
        DrvIspDmaFetchRingBufferEnable(handle, eIspDmaId, 0);
        DrvIspRawFetchPipeUpdateAddr(handle, eIspDmaId, nMiuAddr);
    }

    DrvIspRawFetchPipeEnable(handle, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawFetchPitchAddrConfig);

int DrvIspRawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    if (hal == NULL)
        return -1;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);

    HalIspRdmaEnable(hal, eIspDmaId, 0);

    if (eIspDmaId == E_ISP_DMA_PIPE0)
    {
        HalIspRdmaSetFifoSize(hal, eIspDmaId, 2);
    }
    else if (eIspDmaId == E_ISP_DMA_PIPE1)
    {
        if (ptRdmaCfg->nIsRawFetchAutoMode)
            HalIspRdmaSetFifoSize(hal, eIspDmaId, 3);
        else
            HalIspRdmaSetFifoSize(hal, eIspDmaId, 2);
    }

    HalIspRdmaSetPitch(hal, eIspDmaId, ptRdmaCfg->u32Width, ptRdmaCfg->u32Height, ptRdmaCfg->eIspDataPrecision, ptRdmaCfg->u32Pitch, ptRdmaCfg->u32StartX);
    HalIspRdmaBypassDe(hal, eIspDmaId, ptRdmaCfg->eCompressMode != E_MHAL_COMPRESS_MODE_TO_6BIT);
    HalIspRdmaSetCrcMode(hal, eIspDmaId, ptRdmaCfg->eCrcMode);
    HalIspRawFetchMode(hal, eIspDmaId, ptRdmaCfg->nIsHeadTail ? E_ISP_DMA_POSITION_HEAD : E_ISP_DMA_POSITION_TAIL, 1);
    HalIspSenBayerFmt(hal, eIspPipeId, ptRdmaCfg->eBayerId);
    HalIspSenDataType(hal, eIspPipeId, ptRdmaCfg->eColorSpace);

    if (ptRdmaCfg->eColorSpace == ISP_COLOR_SPACE_YUV)
        HalIspSenYcOrder(hal, eIspPipeId, ptRdmaCfg->eYuvOrder);

    if (ptRdmaCfg->u8MiuReqThrd)
        HalIspRdmaReqThd(hal, eIspDmaId, ptRdmaCfg->u8MiuReqThrd);
    if (ptRdmaCfg->u8MiuReqMax)
        HalIspRdmaReqBustNum(hal, eIspDmaId, ptRdmaCfg->u8MiuReqMax);

    HalIspRdmaAuto(hal, eIspDmaId, ptRdmaCfg->nIsRawFetchAutoMode);
    HalIspWdmaGenVsyncLineToRdma(hal, eIspDmaId, ptRdmaCfg->tPipeExtCfg.nWdmaGenVsyncLineToRdma);
    HalIspRdmaVsyncFromLineOrExt(hal, eIspDmaId, ptRdmaCfg->tPipeExtCfg.nRdmaVsyncFromLineOrExt);

    if (ptRdmaCfg->nIsRawFetchAutoMode)
        HalIspRdmaAutoTriggerModeSelect(hal, eIspDmaId, ptRdmaCfg->tPipeExtCfg.nRdmaAutoTriggerModeSelect);

    if (ptRdmaCfg->tY2bCfg.bY2bEnable && eIspDmaId == E_ISP_DMA_PIPE0)
    {
        HalIspRdma0Y2BDiEnable(hal, ptRdmaCfg->tY2bCfg.bDiEnable);
        HalIspRdma0Y2BSwapYC(hal, ptRdmaCfg->tY2bCfg.bSwapYC);
        HalIspRdma0Y2BSwapUV(hal, ptRdmaCfg->tY2bCfg.bSwapUV);
        HalIspRdma0Y2B422to444Mode(hal, ptRdmaCfg->tY2bCfg.eMode);
        HalIspRdma0Y2BEnable(hal, 1);
    }
    else
    {
        HalIspRdma0Y2BEnable(hal, 0);
    }

    HalIspInterfaceClkEnable(hal, eIspDmaId, 1);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawFetchPipeConfig);

int DrvIspRawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspRdmaEnable(hal, eIspDmaId, 0);
    HalIspRawFetchMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawFetchPipeDisable);

int DrvIspRawFetchPipeEnable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    if (eIspDmaId == E_ISP_DMA_PIPE1)
        HalIspRawFetchMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 1);
    HalIspRdmaEnable(hal, eIspDmaId, 1);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawFetchPipeEnable);

int DrvIspRawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaBaseAddr(hal, eIspDmaId, raw_addr);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawStorePipeUpdateAddr);

int DrvIspRawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    HalIspRdmaBaseAddr(hal, eIspDmaId, raw_addr);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawFetchPipeUpdateAddr);

int DrvIspRawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaSwTrig(hal, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawStorePipeTrigger);

int DrvIspRawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspRdmaSwTrig(hal, eIspDmaId);

    return 0;
}
EXPORT_SYMBOL(DrvIspRawFetchPipeTrigger);

int DrvIspSetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, u16 nFenceID)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspSetRdmaFenceID(isp->hal, eIspDmaId, nFenceID);

    return 0;
}
EXPORT_SYMBOL(DrvIspSetRdmaFenceID);

u16 DrvIspGetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetRdmaFenceID(isp->hal, eIspDmaId);
}
EXPORT_SYMBOL(DrvIspGetRdmaFenceID);

int DrvIspSetDebugFenceID(ISP_DRV_HANDLE handle, u16 id, u16 nFenceID)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspSetDebugFenceID(isp->hal, id, nFenceID);

    return 0;
}
EXPORT_SYMBOL(DrvIspSetDebugFenceID);

u16 DrvIspGetDebugFenceID(ISP_DRV_HANDLE handle, u16 id)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetDebugFenceID(isp->hal, id);
}
EXPORT_SYMBOL(DrvIspGetDebugFenceID);

int DrvIspRdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspRdmaMiuSel(hal, eIspDmaId, u16RdmaMiuSel);
}
EXPORT_SYMBOL(DrvIspRdmaMiuSel);

int DrvIspRdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspRdmaBaseAddrEx(hal, eIspDmaId, nAddr, u16FrameIdx);
}
EXPORT_SYMBOL(DrvIspRdmaUpdateBaseAddrEx);

int DrvIspRdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspRdmaSetFrameIndexMode(hal, eIspDmaId, u16FrameIdxMode);
}
EXPORT_SYMBOL(DrvIspRdmaSetFrameIndexMode);

int DrvIspWdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspWdmaMiuSel(hal, eIspDmaId, u16WdmaMiuSel);
}
EXPORT_SYMBOL(DrvIspWdmaMiuSel);

int DrvIspWdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspWdmaBaseAddrEx(hal, eIspDmaId, nAddr, u16FrameIdx);
}
EXPORT_SYMBOL(DrvIspWdmaUpdateBaseAddrEx);

int DrvIspWdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspWdmaSetFrameIndexMode(hal, eIspDmaId, u16FrameIdxMode);
}
EXPORT_SYMBOL(DrvIspWdmaSetFrameIndexMode);

inline int DrvIspIsExtWdma420(void)
{
    return HalIspIsExtWdma420();
}
EXPORT_SYMBOL(DrvIspIsExtWdma420);

inline int DrvIspIsSegExtDma(void)
{
    return HalIspIsSegExtDma();
}
EXPORT_SYMBOL(DrvIspIsSegExtDma);

int DrvIspExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret = 0;

    if (HalIspIsSegExtDma() && tIspExtWdmaAttr.eExtWdmaPath >= ISP_WDMA_HDROUT && tIspExtWdmaAttr.eExtWdmaPath <= ISP_WDMA_BF_RGB2YUV)
    {
        return ret;
    }
    else if (HalIspIsExtWdma420() && tIspExtWdmaAttr.eExtWdmaPath == ISP_WDMA_ISP_OUT)
    {
        HalIspExtWdmaActConfig(hal, tIspExtWdmaAttr);
    }
    else
    {
        IspDmaId_e eIspDmaId = HalIspRgbIrDmaGetId();

        if (tIspExtWdmaAttr.eExtWdmaPath == ISP_WDMA_RGBIR_IN)
        {
            HalIspWdmaSetPitch(hal, eIspDmaId, tIspExtWdmaAttr.width, tIspExtWdmaAttr.height, ISP_DATAPRECISION_8);
            HalIspSenDataPrecision(hal, eIspDmaId, ISP_DATAPRECISION_16);
            HalIsp4PixelDataPakAtMsbToWdma(hal, eIspDmaId, 0);
            HalIspRgbirSetMonitorEnable(hal);
            HalIspRgbirStatsEnable(hal, 1);
        }
        else
        {
            HalIspWdmaSetPitch(hal, eIspDmaId, tIspExtWdmaAttr.width, tIspExtWdmaAttr.height, ISP_DATAPRECISION_16);
        }

        switch (tIspExtWdmaAttr.eExtWdmaPath)
        {
        case ISP_WDMA_ISP:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_ISP);
            break;
        case ISP_WDMA_ISPDS:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_ISPDS);
            break;
        case ISP_WDMA_ISPSWAPYC:
        case ISP_WDMA_DEFAULT_YC:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_ISPSWAPYC);
            break;
        case ISP_WDMA_VDOS:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_VDOS);
            break;
        case ISP_WDMA_ISP_GREY:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_ISP_GREY);
            break;
        case ISP_WDMA_ISP_OUT:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_ISP_OUT);
            break;
        case ISP_WDMA_RGBIR_IN:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_RGBIR_IN);
            break;
        default:
            HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_SIF);
            break;
        }

        HalIspWdmaSetLineCnt(hal, eIspDmaId, tIspExtWdmaAttr.height - 1);
        HalIspRawStoreMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 1);
        HalIspWdmaSetHighPri(hal, eIspDmaId, 1);
        HalIspWdmaReqThd(hal, eIspDmaId, 11);
        HalIspWdmaReqHighPriThd(hal, eIspDmaId, 15);
        HalIspWdmaReqBustNum(hal, eIspDmaId, 32);
        HalIspWdmaAuto(hal, eIspDmaId, tIspExtWdmaAttr.bStoreAutoMode);
        HalIspWdmaBaseAddr(hal, eIspDmaId, tIspExtWdmaAttr.nExtWdmaMiuAddr[0]);
        HalIspWdmaEnable(hal, eIspDmaId, 1, 0);
        HalIspWdmaSwTrig(hal, eIspDmaId);
    }

    return ret;
}
EXPORT_SYMBOL(DrvIspExtWdmaActConfig);

int DrvIspExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (eExtWdmaPath == ISP_WDMA_ISP_OUT)
        HalIspExtWdmaEnable(hal, 0, bForceRiuEn);
    else
        HalIspWdmaEnable(hal, HalIspRgbIrDmaGetId(), 0, bForceRiuEn);

    return 0;
}
EXPORT_SYMBOL(DrvIspExtWdmaActDisable);

MS_BOOL DrvIspIsExtWdmaActEnable(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspIsExtWdmaEnable(isp->hal);
}
EXPORT_SYMBOL(DrvIspIsExtWdmaActEnable);

int DrvIspSegResetById(ISP_DRV_HANDLE handle, u32 nSegId)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSegResetById);

int DrvIspSegExtRdmaConfig(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSegExtRdmaConfig);

int DrvIspSegExtRdmaRawFetchBaseAddr(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode, ss_miu_addr_t raw_addr)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSegExtRdmaRawFetchBaseAddr);

int DrvIspSegExtRdmaRawFetchTrigger(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSegExtRdmaRawFetchTrigger);

inline int DrvIspSetSegEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSetSegEnable);

int DrvIspSetSegWidthHeight(ISP_DRV_HANDLE handle, u32 nSegId, u32 nWidth, u32 nHeight)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSetSegWidthHeight);

inline int DrvIspSegRawFetchMode(ISP_DRV_HANDLE handle, u32 nSegId, u32 nEn)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSegRawFetchMode);

int DrvIspSetSegBayerFmt(ISP_DRV_HANDLE handle, u32 nSegId, SEN_BAYER bayer)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSetSegBayerFmt);

int DrvIspSetSegRgbirFmt(ISP_DRV_HANDLE handle, u32 nSegId, SEN_RGBIR RGBIR_ID)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSetSegRgbirFmt);

int DrvIspSetSegOutputLineCountInt(ISP_DRV_HANDLE handle, u32 nSegId, u32 Line)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSetSegOutputLineCountInt);

int DrvIspSetSegRdma2StaEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspSetSegRdma2StaEnable);

int DrvIspWdmaSwResetByPipe(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, MS_BOOL bEn, MS_BOOL bForceRiuEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdmaSwReset(isp->hal, eIspDmaId, bEn, bForceRiuEn);

    return 0;
}

int DrvIspDmaRingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaRingBufferEnable(hal, eIspDmaId & 1, bEn);
}
EXPORT_SYMBOL(DrvIspDmaRingBufferEnable);

int DrvIspDmaSetRingBufferSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaSetRingBufferSize(hal, eIspDmaId, nSize);
}
EXPORT_SYMBOL(DrvIspDmaSetRingBufferSize);

int DrvIspDmaFetchRingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFetchRingBufferEnable(hal, eIspDmaId & 1, bEn);
}
EXPORT_SYMBOL(DrvIspDmaFetchRingBufferEnable);

int DrvIspDmaFetchSetRingBufferSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFetchSetRingBufferSize(hal, eIspDmaId, nSize);
}
EXPORT_SYMBOL(DrvIspDmaFetchSetRingBufferSize);

int DrvIspDmaFbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFbcEnable(hal, eIspDmaId, bEn);
}
EXPORT_SYMBOL(DrvIspDmaFbcEnable);

int DrvIspDmaFbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFbdEnable(hal, eIspDmaId, bEn);
}
EXPORT_SYMBOL(DrvIspDmaFbdEnable);

int DrvIspDmaWdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdmaFifoConfig(isp->hal, bHdrRtMode);
}
EXPORT_SYMBOL(DrvIspDmaWdmaFifoConfig);

int DrvIspDmaFbcVsyncSelection(ISP_DRV_HANDLE handle, IspWdmaFbcVsyncSelection eSelection)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspDmaFbcVsyncSelection(isp->hal, eSelection);
}

int DrvIspDmaFbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFbdFrameWidth(hal, eIspDmaId, width);
}
EXPORT_SYMBOL(DrvIspDmaFbdFrameWidth);

inline int DrvIspDmaFbcInit(ISP_DRV_HANDLE handle, ISP_DATAPRECISION eDataPrecision)
{
    return 0;
}

int DrvIspDmaDoubleBuffEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DrvIspGetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaDbfEnable(hal, eIspDmaId, bEn);
}
EXPORT_SYMBOL(DrvIspDmaDoubleBuffEnable);
