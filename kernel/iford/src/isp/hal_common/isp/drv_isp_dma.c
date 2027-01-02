#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "isp/mhal_vpe_isp.h"
#include "../drv_ms_isp_general.h"
#include "../iford/hal_isp.h"
#include "../iford/hal_isp_private.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../isplog.h"

static int _DRV_ISP_DMA_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId);
int DRV_ISP_DMA_RawStorePitchAddrConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, ss_miu_addr_t nMiuAddr, unsigned int nIsCompressed, u32 nRingHeight);
int DRV_ISP_DMA_RawStorePipeConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);
int DRV_ISP_DMA_RawStorePipeDisable(DRV_ISP_HANDLE handle, unsigned int nChannel);
int DRV_ISP_DMA_RawStorePipeEnable(DRV_ISP_HANDLE handle, unsigned int nChannel);
int DRV_ISP_DMA_RawFetchPitchAddrConfig(DRV_ISP_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, ss_miu_addr_t nMiuAddr, u32 nIsCompressed, u32 nRingHeight, u32 nPitch, u32 nStartX);
int DRV_ISP_DMA_RawFetchPipeConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);
int DRV_ISP_DMA_RawFetchPipeDisable(DRV_ISP_HANDLE handle, unsigned int nChannel);
int DRV_ISP_DMA_RawFetchPipeEnable(DRV_ISP_HANDLE handle, unsigned int nChannel);
int DRV_ISP_DMA_RawStorePipeUpdateAddr(DRV_ISP_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);
int DRV_ISP_DMA_RawFetchPipeUpdateAddr(DRV_ISP_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);
int DRV_ISP_DMA_RawStorePipeTrigger(DRV_ISP_HANDLE handle, unsigned int nChannel);
int DRV_ISP_DMA_RawFetchPipeTrigger(DRV_ISP_HANDLE handle, unsigned int nChannel);
int DRV_ISP_DMA_RdmaMiuSel(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel);
int DRV_ISP_DMA_RdmaUpdateBaseAddrEx(DRV_ISP_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);
int DRV_ISP_DMA_RdmaSetFrameIndexMode(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);
int DRV_ISP_DMA_WdmaMiuSel(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel);
int DRV_ISP_DMA_WdmaUpdateBaseAddrEx(DRV_ISP_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);
int DRV_ISP_DMA_WdmaSetFrameIndexMode(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);
int DRV_ISP_DMA_IsExtWdma420(void);
int DRV_ISP_DMA_IsSegExtDma(void);
int DRV_ISP_DMA_ExtWdmaActConfig(DRV_ISP_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int DRV_ISP_DMA_ExtWdmaActDisable(DRV_ISP_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);
MS_BOOL DRV_ISP_DMA_IsExtWdmaActEnable(DRV_ISP_HANDLE handle);
int DRV_ISP_DMA_SegResetById(DRV_ISP_HANDLE handle, u32 nSegId);
int DRV_ISP_DMA_SegExtRdmaConfig(DRV_ISP_HANDLE handle, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg);
int DRV_ISP_DMA_SegExtRdmaRawFetchBaseAddr(DRV_ISP_HANDLE handle, EXTRDMA_PATH eNode, ss_miu_addr_t raw_addr);
int DRV_ISP_DMA_SetSegEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DRV_ISP_DMA_SetSegWidthHeight(DRV_ISP_HANDLE handle, u32 nSegId, u32 nWidth, u32 nHeight);
int DRV_ISP_DMA_SegRawFetchMode(DRV_ISP_HANDLE handle, u32 nSegId, u32 nEn);
int DRV_ISP_DMA_SetSegBayerFmt(DRV_ISP_HANDLE handle, u32 nSegId, SEN_BAYER bayer);
int DRV_ISP_DMA_SetSegRgbirFmt(DRV_ISP_HANDLE handle, u32 nSegId, SEN_RGBIR RGBIR_ID);
int DRV_ISP_DMA_SetSegOutputLineCountInt(DRV_ISP_HANDLE handle, u32 nSegId, u32 Line);
int DRV_ISP_DMA_SetSegRdma2StaEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DRV_ISP_DMA_FpnSetRdmaConfig(DRV_ISP_HANDLE handle, u16 u16Width, u16 u16Height, ss_miu_addr_t u32Buffer, MS_BOOL bEnable);
int DRV_ISP_DMA_WdmaSwResetByPipe(DRV_ISP_HANDLE handle, IspDmaId_e eIspDmaId, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DRV_ISP_DMA_DmaRingBufferEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DRV_ISP_DMA_DmaSetRingBufferSize(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nSize);
int DRV_ISP_DMA_DmaFetchRingBufferEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DRV_ISP_DMA_DmaFetchSetRingBufferSize(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nSize);
int DRV_ISP_DMA_DmaFbcEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DRV_ISP_DMA_DmaFbdEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);
int DRV_ISP_DMA_DmaWdmaFifoConfig(DRV_ISP_HANDLE handle, MS_BOOL bHdrRtMode);
int DRV_ISP_DMA_DmaFbcVsyncSelection(DRV_ISP_HANDLE handle, IspWdmaFbcVsyncSelection eSelection);
int DRV_ISP_DMA_DmaFbdFrameWidth(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int width);
int DRV_ISP_DMA_DmaFbcInit(DRV_ISP_HANDLE handle, ISP_DATAPRECISION eDataPrecision);
int DRV_ISP_DMA_DmaDoubleBuffEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

static int _DRV_ISP_DMA_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId)
{
    if (((nCh == 2) || (nCh == 3)) || (nCh == 1))
    {
        *peIspDmaId = nCh;
        *peIspPipeId = nCh;
    }
    else
    {
        *peIspDmaId = E_ISP_DMA_PIPE0;
        *peIspPipeId = E_ISP_PIPE_0;
    }
    return 0;
}

int DRV_ISP_DMA_RawStorePipeConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg)
{
    MS_BOOL enable;
    ISP_DATAPRECISION stISPDATAPRECISION;
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    if (ptWdmaCfg->nIsHeadTail == 0)
    {
        enable = 0;
        goto next2;
    }
    switch (ptWdmaCfg->eIspDataPrecision)
    {
    case ISP_DATAPRECISION_8:
        stISPDATAPRECISION = ISP_DATAPRECISION_1T4P_8;
        break;
    case ISP_DATAPRECISION_10:
        stISPDATAPRECISION = ISP_DATAPRECISION_1T4P_10;
        break;
    case ISP_DATAPRECISION_12:
        stISPDATAPRECISION = ISP_DATAPRECISION_1T4P_12;
        break;
    default:
        stISPDATAPRECISION = ISP_DATAPRECISION_1T4P_16;
        break;
    case ISP_DATAPRECISION_FBC_12:
        goto next;
    }
    ptWdmaCfg->eIspDataPrecision = stISPDATAPRECISION;
next:
    if ((ptWdmaCfg->eIspDataPrecision - ISP_DATAPRECISION_1T4P_8 < 2) ||
        ((ptWdmaCfg->eIspDataPrecision & ~ISP_DATAPRECISION_12) == ISP_DATAPRECISION_1T4P_12))
    {
        enable = 0x01;
    }
    else
    {
        enable = 0;
    }
next2:
    HalIsp4PixelDataPakAtMsbToWdma(hnd, eIspDmaId, enable);
    HalIspWdmaEnable(((DrvIspHandle_t *)handle)->hHalIspHnd, eIspDmaId, 0, 0);
    if (eIspDmaId == E_ISP_DMA_PIPE1)
    {
        HalIspWdmaReset(hnd, E_ISP_DMA_PIPE1, 3);
    }
    HalIspWdmaSetFifoSize(hnd, eIspDmaId);
    HalIspWdmaSetPitch(hnd, eIspDmaId, ptWdmaCfg->u32Width, ptWdmaCfg->u32Height,
                       ptWdmaCfg->eIspDataPrecision);
    HalIspRawStoreMode(hnd, eIspDmaId, (u32)(ptWdmaCfg->nIsHeadTail == 0), 1);
    HalIspSenDataPrecision(hnd, eIspDmaId, ptWdmaCfg->eIspDataPrecision);
    HalIspWdmaSetHighPri(hnd, eIspDmaId, 0);
    HalIspWdmaReqThd(hnd, eIspDmaId, (u32)ptWdmaCfg->u8MiuReqThrd);
    HalIspWdmaReqHighPriThd(hnd, eIspDmaId, 15);
    HalIspWdmaReqBustNum(hnd, eIspDmaId, (u32)ptWdmaCfg->u8MiuReqMax);
    HalIspWdmaAuto(hnd, eIspDmaId, ptWdmaCfg->nIsRawStoreAutoMode);
    HalIspWdmaStatusClear(hnd, eIspDmaId);
    return 0;
}

int DRV_ISP_DMA_RawStorePipeDisable(DRV_ISP_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaEnable(hal, eIspDmaId, 0, 0);
    HalIspWdmaReqThd(hal, eIspDmaId, 0x10);
    HalIspWdmaReqBustNum(hal, eIspDmaId, 0x20);
    HalIspRawStoreMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 0);

    return 0;
}

int DRV_ISP_DMA_RawStorePipeEnable(DRV_ISP_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaEnable(hal, eIspDmaId, 1, 0);

    return 0;
}

int DRV_ISP_DMA_RawFetchPipeConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg)
{
    int s32Val;
    MS_BOOL enable;
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    if (hnd == (HAL_ISP_HANDLE)0)
    {
        s32Val = -1;
    }
    else
    {
        _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
        HalIspRdmaEnable(hnd, eIspDmaId, 0);
        HalIspRdmaSetFifoSize(hnd, eIspDmaId);
        HalIspRdmaSetPitch(hnd, eIspDmaId, ptRdmaCfg->u32Width, ptRdmaCfg->u32Height,
                           ptRdmaCfg->eIspDataPrecision, ptRdmaCfg->u32Pitch, (u16)ptRdmaCfg->u32StartX);
        HalIspRdmaBypassDe(hnd, eIspDmaId, ptRdmaCfg->eCompressMode != E_MI_SYS_COMPRESS_MODE_TO_6BIT);
        HalIspRdmaSetCrcMode(hnd, eIspDmaId, ptRdmaCfg->eCrcMode);
        HalIspRawFetchMode(hnd, eIspDmaId, (u32)(ptRdmaCfg->nIsHeadTail == 0), 1);
        HalIspSenBayerFmt(hnd, eIspPipeId, ptRdmaCfg->eBayerId);
        HalIspSenDataType(hnd, eIspPipeId, ptRdmaCfg->eColorSpace);
        if (ptRdmaCfg->eColorSpace == ISP_COLOR_SPACE_YUV)
        {
            HalIspSenYcOrder(hnd, eIspPipeId, ptRdmaCfg->eYuvOrder);
        }
        if (ptRdmaCfg->u8MiuReqThrd != 0)
        {
            HalIspRdmaReqThd(hnd, eIspDmaId, (u32)ptRdmaCfg->u8MiuReqThrd);
        }
        if (ptRdmaCfg->u8MiuReqMax != 0)
        {
            HalIspRdmaReqBustNum(hnd, eIspDmaId, (u32)ptRdmaCfg->u8MiuReqMax);
        }
        HalIspRdmaAuto(hnd, eIspDmaId, ptRdmaCfg->nIsRawFetchAutoMode);
        HalIspWdmaGenVsyncLineToRdma(hnd, eIspDmaId, (u16)(ptRdmaCfg->tPipeExtCfg).nWdmaGenVsyncLineToRdma);
        HalIspRdmaVsyncFromLineOrExt(hnd, eIspDmaId, (u16)(ptRdmaCfg->tPipeExtCfg).nRdmaVsyncFromLineOrExt);
        if (ptRdmaCfg->nIsRawFetchAutoMode != 0)
        {
            HalIspRdmaAutoTriggerModeSelect(hnd, eIspDmaId, (u16)(ptRdmaCfg->tPipeExtCfg).nRdmaAutoTriggerModeSelect);
        }
        if (((ptRdmaCfg->tY2bCfg).bY2bEnable == 0) || ((int)eIspDmaId != E_ISP_PIPE_0))
        {
            enable = 0;
        }
        else
        {
            HalIspRdma0Y2BDiEnable(hnd, (ptRdmaCfg->tY2bCfg).bDiEnable);
            HalIspRdma0Y2BSwapYC(hnd, (ptRdmaCfg->tY2bCfg).bSwapYC);
            HalIspRdma0Y2BSwapUV(hnd, (ptRdmaCfg->tY2bCfg).bSwapUV);
            HalIspRdma0Y2B422to444Mode(hnd, (ptRdmaCfg->tY2bCfg).eMode);
            enable = 0x01;
        }
        HalIspRdma0Y2BEnable(hnd, enable);
        HalIspInterfaceClkEnable(hnd, eIspDmaId, 0x01);
        s32Val = 0;
    }
    return s32Val;
}

int DRV_ISP_DMA_RawFetchPipeDisable(DRV_ISP_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspRdmaEnable(hal, eIspDmaId, 0);
    HalIspRawFetchMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 0);

    return 0;
}

int DRV_ISP_DMA_RawFetchPipeEnable(DRV_ISP_HANDLE handle, unsigned int nChannel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    if (eIspDmaId == E_ISP_DMA_PIPE1)
        HalIspRawFetchMode(hal, eIspDmaId, E_ISP_DMA_POSITION_HEAD, 1);
    HalIspRdmaEnable(hal, eIspDmaId, 1);

    return 0;
}

int DRV_ISP_DMA_RawStorePipeUpdateAddr(DRV_ISP_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    HalIspWdmaBaseAddr(hal, eIspDmaId, raw_addr);

    return 0;
}

int DRV_ISP_DMA_RawFetchPipeUpdateAddr(DRV_ISP_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(channel, &eIspDmaId, &eIspPipeId);
    HalIspRdmaBaseAddr(hal, eIspDmaId, raw_addr);

    return 0;
}

int DRV_ISP_DMA_RawFetchPipeTrigger(DRV_ISP_HANDLE handle, unsigned int nChannel)
{
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    HalIspRdmaSwTrig(hnd, eIspDmaId);
    return 0;
}

int DRV_ISP_DMA_RdmaMiuSel(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspRdmaMiuSel(hal, eIspDmaId, u16RdmaMiuSel);
}

int DRV_ISP_DMA_RdmaUpdateBaseAddrEx(DRV_ISP_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspRdmaBaseAddrEx(hal, eIspDmaId, nAddr, u16FrameIdx);
}

int DRV_ISP_DMA_RdmaSetFrameIndexMode(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspRdmaSetFrameIndexMode(hal, eIspDmaId, u16FrameIdxMode);
}

int DRV_ISP_DMA_WdmaMiuSel(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspWdmaMiuSel(hal, eIspDmaId, u16WdmaMiuSel);
}

int DRV_ISP_DMA_WdmaUpdateBaseAddrEx(DRV_ISP_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspWdmaBaseAddrEx(hal, eIspDmaId, nAddr, u16FrameIdx);
}

int DRV_ISP_DMA_WdmaSetFrameIndexMode(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspWdmaSetFrameIndexMode(hal, eIspDmaId, u16FrameIdxMode);
}

int DRV_ISP_DMA_IsExtWdma420(void)
{
    return HalIspIsExtWdma420();
}

int DRV_ISP_DMA_IsSegExtDma(void)
{
    return HalIspIsSegExtDma();
}

int DRV_ISP_DMA_ExtWdmaActDisable(DRV_ISP_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;

    if (eExtWdmaPath == ISP_WDMA_ISP_OUT)
        HalIspExtWdmaEnable(hal, 0, bForceRiuEn);
    else
        HalIspWdmaEnable(hal, HalIspRgbIrDmaGetId(), 0, bForceRiuEn);

    return 0;
}

MS_BOOL DRV_ISP_DMA_IsExtWdmaActEnable(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspIsExtWdmaEnable(isp->hHalIspHnd);
}

int DRV_ISP_DMA_SegResetById(DRV_ISP_HANDLE handle, u32 nSegId)
{
    return 0;
}


int DRV_ISP_DMA_SegExtRdmaConfig(DRV_ISP_HANDLE handle, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg)
{
    return 0;
}

int DRV_ISP_DMA_SegExtRdmaRawFetchBaseAddr(DRV_ISP_HANDLE handle, EXTRDMA_PATH eNode, ss_miu_addr_t raw_addr)
{
    return 0;
}

inline int DRV_ISP_DMA_SetSegEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn)
{
    return 0;
}

int DRV_ISP_DMA_SetSegWidthHeight(DRV_ISP_HANDLE handle, u32 nSegId, u32 nWidth, u32 nHeight)
{
    return 0;
}

inline int DRV_ISP_DMA_SegRawFetchMode(DRV_ISP_HANDLE handle, u32 nSegId, u32 nEn)
{
    return 0;
}

int DRV_ISP_DMA_SetSegBayerFmt(DRV_ISP_HANDLE handle, u32 nSegId, SEN_BAYER bayer)
{
    return 0;
}


int DRV_ISP_DMA_SetSegRgbirFmt(DRV_ISP_HANDLE handle, u32 nSegId, SEN_RGBIR RGBIR_ID)
{
    return 0;
}


int DRV_ISP_DMA_SetSegOutputLineCountInt(DRV_ISP_HANDLE handle, u32 nSegId, u32 Line)
{
    return 0;
}


int DRV_ISP_DMA_SetSegRdma2StaEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn)
{
    return 0;
}


int DRV_ISP_DMA_FpnSetRdmaConfig(DRV_ISP_HANDLE handle, u16 u16Width, u16 u16Height, ss_miu_addr_t u32Buffer, MS_BOOL bEnable)
{
    return 0;
}

int DRV_ISP_DMA_WdmaSwResetByPipe(DRV_ISP_HANDLE handle, IspDmaId_e eIspDmaId, MS_BOOL bEn, MS_BOOL bForceRiuEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdmaSwReset(isp->hHalIspHnd, eIspDmaId, bEn, bForceRiuEn);

    return 0;
}

int DRV_ISP_DMA_DmaRingBufferEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    int iVar1;
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = *(HAL_ISP_HANDLE *)handle;
    eIspDmaId = E_ISP_DMA_PIPE0;
    eIspPipeId = E_ISP_PIPE_0;
    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
    iVar1 = HalIspDmaRingBufferEnable(hnd,eIspDmaId & E_ISP_DMA_PIPE1,bEn);
    return iVar1;
}

int DRV_ISP_DMA_DmaSetRingBufferSize(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nSize)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaSetRingBufferSize(hal, eIspDmaId, nSize);
}

int DRV_ISP_DMA_DmaFetchRingBufferEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    int iVar1;
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = *(HAL_ISP_HANDLE *)handle;
    eIspDmaId = E_ISP_DMA_PIPE0;
    eIspPipeId = E_ISP_PIPE_0;
    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
    iVar1 = HalIspDmaFetchRingBufferEnable(hnd,eIspDmaId & E_ISP_DMA_PIPE1,bEn);
    return iVar1;
}

int DRV_ISP_DMA_DmaFetchSetRingBufferSize(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nSize)
{
    int iVar1;
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = *(HAL_ISP_HANDLE *)handle;
    eIspDmaId = E_ISP_DMA_PIPE0;
    eIspPipeId = E_ISP_PIPE_0;
    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
    iVar1 = HalIspDmaFetchSetRingBufferSize(hnd,eIspDmaId,nSize);
    return iVar1;
}

int DRV_ISP_DMA_DmaFbcEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFbcEnable(hal, eIspDmaId, bEn);
}

int DRV_ISP_DMA_RawStorePitchAddrConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, ss_miu_addr_t nMiuAddr, unsigned int nIsCompressed, u32 nRingHeight)
{
    static const u8 CSWTCH_142[] = {5, 6, 8, 7, 7, 7, 7, 7, 7, 7, 10};
    DrvIspHandle_t *isp = (void *)handle;
    u32 uVar1;
    int iVar2;
    MS_BOOL enable;
    IspHalHandle_t *hnd;
    ISP_DATAPRECISION pitch;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = isp->hHalIspHnd;
    eIspDmaId = E_ISP_DMA_PIPE0;
    eIspPipeId = E_ISP_PIPE_0;
    if (hnd == NULL)
    {
        iVar2 = -1;
    }
    else
    {
        _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
        pitch = eIspDataPrecision;
        if ((nIsCompressed != 0) && (eIspDataPrecision - 1 < 2))
            pitch = ISP_DATAPRECISION_FBC_12;
        DRV_ISP_DMA_DmaFbcEnable(isp,eIspDmaId,pitch == ISP_DATAPRECISION_FBC_12);
        if (nIsHeadTail == 0)
        {
            enable = 0;
        }
        else
        {
            if (pitch < (ISP_DATAPRECISION_FBC_12|ISP_DATAPRECISION_10))
            {
                pitch = (ISP_DATAPRECISION)(u8)CSWTCH_142[pitch];
            }
            else
                pitch = ISP_DATAPRECISION_1T4P_16;
            if ((pitch - ISP_DATAPRECISION_1T4P_8 < 2) || ((pitch & ~ISP_DATAPRECISION_12) == ISP_DATAPRECISION_1T4P_12))
            {
                enable = 1;
            }
            else
                enable = 0;
        }
        HalIsp4PixelDataPakAtMsbToWdma(hnd,eIspDmaId,enable);
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("[%s]w=%d,h=%d,r=%d,d=(%d,%d)\n","DRV_ISP_DMA_RawStorePitchAddrConfig",nWidth, nHeight,nRingHeight,pitch,eIspDataPrecision);
        HalIspWdmaEnable(hnd,eIspDmaId,0,0);
        HalIspWdmaReset(hnd,eIspDmaId,3);
        HalIspWdmaSetPitch(hnd,eIspDmaId,nWidth,nHeight,pitch);
        HalIspSenDataPrecision(hnd,eIspDmaId,pitch);
        if (nRingHeight == 0)
        {
            DRV_ISP_DMA_WdmaSetFrameIndexMode(isp,eIspDmaId,0);
            DRV_ISP_DMA_DmaRingBufferEnable(isp,eIspDmaId,0);
            DRV_ISP_DMA_RawStorePipeUpdateAddr(isp,eIspDmaId,nMiuAddr);
        }
        else
        {
            DRV_ISP_DMA_WdmaSetFrameIndexMode(isp,eIspDmaId,1);
            DRV_ISP_DMA_DmaSetRingBufferSize(isp,eIspDmaId,nRingHeight - 1);
            DRV_ISP_DMA_DmaRingBufferEnable(isp,eIspDmaId,1);
            DRV_ISP_DMA_WdmaUpdateBaseAddrEx(isp,eIspDmaId,nMiuAddr,0);
            DRV_ISP_DMA_WdmaUpdateBaseAddrEx(isp,eIspDmaId,nMiuAddr,1);
        }
        DRV_ISP_DMA_RawStorePipeEnable(isp,eIspDmaId);
        iVar2 = 0;
    }
    return iVar2;
}

int DRV_ISP_DMA_DmaFbdEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFbdEnable(hal, eIspDmaId, bEn);
}

int DRV_ISP_DMA_RawFetchPitchAddrConfig(DRV_ISP_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, ss_miu_addr_t nMiuAddr, u32 nIsCompressed, u32 nRingHeight, u32 nPitch, u32 nStartX)
{
    u32 uVar1;
    int iVar2;
    ISP_DATAPRECISION prec;
    IspHalHandle_t *hnd;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    eIspDmaId = E_ISP_DMA_PIPE0;
    eIspPipeId = E_ISP_PIPE_0;
    if (hnd == NULL)
    {
        iVar2 = -1;
    }
    else
    {
        _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
        prec = eIspDataPrecision;
        if ((nIsCompressed != 0) && (eIspDataPrecision - 1 < 2))
            prec = ISP_DATAPRECISION_FBC_12;
        DRV_ISP_DMA_DmaFbdEnable(isp,eIspDmaId,prec == ISP_DATAPRECISION_FBC_12);
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("[%s]w=%d,h=%d,r=%d,d=(%d,%d)\n","DRV_ISP_DMA_RawFetchPitchAddrConfig",nWidth, nHeight,nRingHeight,prec,eIspDataPrecision);
        HalIspRdmaEnable(hnd,eIspDmaId,0);
        HalIspRdmaReset(hnd,eIspDmaId,3);
        HalIspRdmaSetPitch(hnd,eIspDmaId,nWidth,nHeight,prec,nPitch,(u16)nStartX);
        if (nRingHeight == 0)
        {
            DRV_ISP_DMA_RdmaSetFrameIndexMode(isp,eIspDmaId,0);
            DRV_ISP_DMA_DmaFetchRingBufferEnable(isp,eIspDmaId,0);
            DRV_ISP_DMA_RawFetchPipeUpdateAddr(isp,eIspDmaId,nMiuAddr);
        }
        else
        {
            DRV_ISP_DMA_RdmaSetFrameIndexMode(isp,eIspDmaId,1);
            DRV_ISP_DMA_DmaFetchSetRingBufferSize(isp,eIspDmaId,nRingHeight - 1);
            DRV_ISP_DMA_DmaFetchRingBufferEnable(isp,eIspDmaId,1);
            DRV_ISP_DMA_RdmaUpdateBaseAddrEx(isp,eIspDmaId,nMiuAddr,0);
            DRV_ISP_DMA_RdmaUpdateBaseAddrEx(isp,eIspDmaId,nMiuAddr,1);
        }
        DRV_ISP_DMA_RawFetchPipeEnable(isp,eIspDmaId);
        iVar2 = 0;
    }
    return iVar2;
}

int DRV_ISP_DMA_RawStorePipeTrigger(DRV_ISP_HANDLE handle, unsigned int nChannel)
{
    HAL_ISP_HANDLE hnd;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = *(HAL_ISP_HANDLE *)handle;
    eIspDmaId = E_ISP_DMA_PIPE0;
    eIspPipeId = E_ISP_PIPE_0;
    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
    HalIspWdmaSwTrig(hnd,eIspDmaId);
    return 0;
}

int DRV_ISP_DMA_DmaWdmaFifoConfig(DRV_ISP_HANDLE handle, MS_BOOL bHdrRtMode)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdmaFifoConfig(isp->hHalIspHnd, bHdrRtMode);
}

int DRV_ISP_DMA_DmaFbcVsyncSelection(DRV_ISP_HANDLE handle, IspWdmaFbcVsyncSelection eSelection)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspDmaFbcVsyncSelection(isp->hHalIspHnd, eSelection);
}

int DRV_ISP_DMA_DmaFbdFrameWidth(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int width)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaFbdFrameWidth(hal, eIspDmaId, width);
}

int DRV_ISP_DMA_DmaFbcInit(DRV_ISP_HANDLE handle, ISP_DATAPRECISION eDataPrecision)
{
    return 0;
}

int DRV_ISP_DMA_DmaDoubleBuffEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    IspDmaId_e eIspDmaId = E_ISP_DMA_PIPE0;
    ISP_PIPE_e eIspPipeId = E_ISP_PIPE_0;

    _DRV_ISP_DMA_GetDmaIspPipeIdByCh(nChannel, &eIspDmaId, &eIspPipeId);
    return HalIspDmaDbfEnable(hal, eIspDmaId, bEn);
}

int DRV_ISP_DMA_ExtWdmaActConfig(DRV_ISP_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    HAL_ISP_HANDLE hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    IspDmaId_e id;
    ISP_WMUX_e src;

    if (DRV_ISP_DMA_IsExtWdma420() && tIspExtWdmaAttr.eExtWdmaPath == ISP_WDMA_ISP_OUT)
    {
        HalIspExtWdmaActConfig(hnd, tIspExtWdmaAttr);
        return 0;
    }
    id = HalIspRgbIrDmaGetId();
    if (tIspExtWdmaAttr.eExtWdmaPath == ISP_WDMA_RGBIR_IN)
    {
        HalIspWdmaSetPitch(hnd, id, tIspExtWdmaAttr.width, tIspExtWdmaAttr.height, ISP_DATAPRECISION_8);
        HalIspSenDataPrecision(hnd, id, ISP_DATAPRECISION_12);
        HalIsp4PixelDataPakAtMsbToWdma(hnd, id, 0);
        HalIspRgbirSetMonitorEnable(hnd, 1);
        HalIspRgbirStatsEnable(hnd, 1);
        src = E_ISP_WMUX_RGBIR_IN;
    }
    else
    {
        HalIspWdmaSetPitch(hnd, id, tIspExtWdmaAttr.width, tIspExtWdmaAttr.height, ISP_DATAPRECISION_16);
        switch (tIspExtWdmaAttr.eExtWdmaPath)
        {
        case ISP_WDMA_ISP:
            src = E_ISP_WMUX_ISP;
            break;
        case ISP_WDMA_ISPDS:
            src = E_ISP_WMUX_ISPDS;
            break;
        case ISP_WDMA_ISPSWAPYC:
        case ISP_WDMA_DEFAULT_YC:
            src = E_ISP_WMUX_ISPSWAPYC;
            break;
        case ISP_WDMA_VDOS:
            src = E_ISP_WMUX_VDOS;
            break;
        case ISP_WDMA_ISP_GREY:
            src = E_ISP_WMUX_ISP_GREY;
            break;
        case ISP_WDMA_ISP_OUT:
            src = E_ISP_WMUX_ISP_OUT;
            break;
        default:
            src = E_ISP_WMUX_SIF;
            break;
        }
    }
    HalIspWmuxSrc(hnd, E_ISP_PIPE_0, src);
    HalIspWdmaSetLineCnt(hnd, id, tIspExtWdmaAttr.height - 1);
    HalIspRawStoreMode(hnd, id, E_ISP_DMA_POSITION_HEAD, 1);
    HalIspWdmaSetHighPri(hnd, id, 1);
    HalIspWdmaReqThd(hnd, id, 11);
    HalIspWdmaReqHighPriThd(hnd, id, 15);
    HalIspWdmaReqBustNum(hnd, id, 32);
    HalIspWdmaAuto(hnd, id, tIspExtWdmaAttr.bStoreAutoMode);
    HalIspWdmaBaseAddr(hnd, id, tIspExtWdmaAttr.nExtWdmaMiuAddr[0]);
    HalIspWdmaEnable(hnd, id, 1, 0);
    HalIspWdmaSwTrig(hnd, id);
    return 0;
}
