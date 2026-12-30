#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/infinity6b0/pub/hal_isp.h"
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
int DrvIsp_RawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing, unsigned int nPitch, unsigned int nStartX);
int DrvIsp_RawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);
int DrvIsp_RawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);
int DrvIsp_RawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);
int DrvIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_RawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, short unsigned int nFenceID);
short unsigned int DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);
int DrvIsp_SetDebugFenceID(ISP_DRV_HANDLE handle, short unsigned int id, short unsigned int nFenceID);
short unsigned int DrvIsp_GetDebugFenceID(ISP_DRV_HANDLE handle, short unsigned int id);
int DrvIsp_RdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16RdmaMiuSel);
int DrvIsp_RdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, short unsigned int u16FrameIdx);
int DrvIsp_RdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16FrameIdxMode);
int DrvIsp_WdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16WdmaMiuSel);
int DrvIsp_WdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, short unsigned int u16FrameIdx);
int DrvIsp_WdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16FrameIdxMode);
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

static int DrvIsp_GetDmaIspPipeIdByCh(unsigned int nCh, IspDmaId_e *peIspDmaId, ISP_PIPE_e *peIspPipeId)
{
    if (((nCh == 2) || (nCh == 3)) || (nCh == 1))
    {
        *peIspDmaId = nCh;
        *peIspPipeId = nCh;
    }
    else
    {
        *peIspDmaId = ISP_DMA_PIPE0;
        *peIspPipeId = ISP_PIPE_0;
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
        nIsHeadTail = (eDataPrecision == ISP_DATAPRECISION_1T4P_8 || eDataPrecision == ISP_DATAPRECISION_1T4P_10 || eDataPrecision == ISP_DATAPRECISION_1T4P_12 || eDataPrecision == ISP_DATAPRECISION_FBC_12) ? 1 : 0;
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

int DrvIsp_RawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing, unsigned int nPitch, unsigned int nStartX)
{
    int iVar1;
    u32 nSize;
    ISP_HAL_HANDLE hnd;
    IspDmaId_e eIspDmaId;
    ISP_PIPE_e eIspPipeId;

    hnd = *(ISP_HAL_HANDLE *)handle;
    eIspDmaId = ISP_DMA_PIPE0;
    eIspPipeId = ISP_PIPE_0;
    if (hnd == (ISP_HAL_HANDLE)0x0)
    {
        iVar1 = -1;
    }
    else
    {
        DrvIsp_GetDmaIspPipeIdByCh(nChannel,&eIspDmaId,&eIspPipeId);
        if ((nIsCompressed != 0) && ((eIspDataPrecision & 0xfffffffd) == 1))
        {
            eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
        }
        DrvIsp_DMA_FbdEnable(handle,eIspDmaId,eIspDataPrecision == ISP_DATAPRECISION_FBC_12);
        ISP_RDMASetPitch(hnd,eIspDmaId,nWidth,nHeight,eIspDataPrecision,nPitch,(u16)nStartX);
        DrvIsp_RdmaSetFrameIndexMode(handle,eIspDmaId,1);
        DrvIsp_RdmaUpdateBaseAddrEx(handle,eIspDmaId,nMiuAddr,0);
        DrvIsp_RdmaUpdateBaseAddrEx(handle,eIspDmaId,nMiuAddr,1);
        nSize = nHeight - 1;
        if (nIsRing != 0)
        {
            nSize = nSize >> 3;
        }
        DrvIsp_DMA_RingBufferSetSize(handle,eIspDmaId,nSize);
        iVar1 = 0;
    }
    return iVar1;
}

int DrvIsp_RawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg)
{
    int iVar1;
    ISP_HAL_HANDLE hnd;
    IspDmaId_e local_18;
    ISP_PIPE_e local_14;

    hnd = *(ISP_HAL_HANDLE *)handle;
    local_18 = ISP_DMA_PIPE0;
    local_14 = ISP_PIPE_0;
    if (hnd == (ISP_HAL_HANDLE)0x0)
    {
        iVar1 = -1;
    }
    else
    {
        DrvIsp_GetDmaIspPipeIdByCh(nChannel,&local_18,&local_14);
        ISP_RDMAEnable(hnd,local_18,0);
        ISP_RDMASetPitch(hnd,local_18,ptRdmaCfg->u32Width,ptRdmaCfg->u32Height, ptRdmaCfg->eIspDataPrecision,ptRdmaCfg->u32Pitch,(u16)ptRdmaCfg->u32StartX);
        ISP_RAW_Fetch_Mode(hnd,local_18,(u32)(ptRdmaCfg->nIsHeadTail == 0),1);
        ISP_SenBayerFmt(hnd,local_14,ptRdmaCfg->eBayerId);
        ISP_SenDataType(hnd,local_14,ptRdmaCfg->eColorSpace);
        if (ptRdmaCfg->eColorSpace == ISP_COLOR_SPACE_YUV)
        {
            ISP_SenYCOrder(hnd,local_14,ptRdmaCfg->eYuvOrder);
        }
        ISP_RDMAReqThd(hnd,local_18,(u32)ptRdmaCfg->u8MiuReqThrd);
        ISP_RDMAReqBustNum(hnd,local_18,(u32)ptRdmaCfg->u8MiuReqMax);
        ISP_RMUXSrc(hnd,local_18,ISP_RMUX_SIF);
        ISP_RDMAAuto(hnd,local_18,(MS_BOOL)ptRdmaCfg->nIsRawFetchAutoMode);
        ISP_WdmaGenVsyncLineToRdma(hnd,local_18,(u16)(ptRdmaCfg->tPipeExtCfg).nWdmaGenVsyncLineToRdma);
        ISP_RdmaVsyncFromLineOrExt(hnd,local_18,(u16)(ptRdmaCfg->tPipeExtCfg).nRdmaVsyncFromLineOrExt);
        if (ptRdmaCfg->nIsRawFetchAutoMode != 0)
        {
            ISP_RdmaAutoTriggerModeSelect (hnd,local_18,(u16)(ptRdmaCfg->tPipeExtCfg).nRdmaAutoTriggerModeSelect);
        }
        ISP_InterfaceClkEnable(hnd,local_18,1);
        ISP_RDMAEnable(hnd,local_18,1);
        iVar1 = 0;
    }
    return iVar1;
}

int DrvIsp_RawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel)
{
    ISP_HAL_HANDLE hnd;
    IspDmaId_e local_18;
    ISP_PIPE_e local_14;

    hnd = *(ISP_HAL_HANDLE *)handle;
    local_18 = ISP_DMA_PIPE0;
    local_14 = ISP_PIPE_0;
    DrvIsp_GetDmaIspPipeIdByCh(nChannel,&local_18,&local_14);
    ISP_RDMAEnable(hnd,local_18,0);
    ISP_RAW_Fetch_Mode(hnd,local_18,ISP_DMA_POSITION_HEAD,0);
    ISP_RDMAReqThd(hnd,local_18,0x20);
    ISP_RDMAReqBustNum(hnd,local_18,0x20);
    ISP_RMUXSrc(hnd,local_14,ISP_RMUX_SIF);
    return 0;
}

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

int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, short unsigned int nFenceID)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_SetRdmaFenceID(hal, eIspDmaId, nFenceID);
    return 0;
}

short unsigned int DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetRdmaFenceID(hal, eIspDmaId);
}

int DrvIsp_SetDebugFenceID(ISP_DRV_HANDLE handle, short unsigned int id, short unsigned int nFenceID)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_SetDebugFenceID(hal, id, nFenceID);
    return 0;
}

short unsigned int DrvIsp_GetDebugFenceID(ISP_DRV_HANDLE handle, short unsigned int id)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetDebugFenceID(hal, id);
}

int DrvIsp_RdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16RdmaMiuSel)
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

int DrvIsp_RdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, short unsigned int u16FrameIdx)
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

int DrvIsp_RdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16FrameIdxMode)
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

int DrvIsp_WdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16WdmaMiuSel)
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

int DrvIsp_WdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, short unsigned int u16FrameIdx)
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

int DrvIsp_WdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16FrameIdxMode)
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

inline int DrvIsp_IsExtWdma420(void)
{
    return ISP_IsExtWdam420();
}

inline int DrvIsp_IsExtWdma2(void)
{
    return ISP_IsExtWdam2();
}

int DrvIsp_ExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_CROP_WIN tIspCropWin;
    WDMA_PATH eExtWdmaPath = tIspExtWdmaAttr.eExtWdmaPath;
    IspDmaId_e id = ISP_ExtWdmaGetId();

    if ((DrvIsp_IsExtWdma420() && eExtWdmaPath == ISP_WDMA_ISP_OUT) || (DrvIsp_IsExtWdma2() && eExtWdmaPath == ISP_WDMA_ISP_OUT))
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
    else if (eExtWdmaPath == ISP_WDMA_DEFAULT_SIF)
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
    if (eExtWdmaPath != ISP_WDMA_ISPDS)
    {
        ISP_EnableRawDNWDMAClk(hal, ISP_PIPE_0, FALSE);
    }
    else
        ISP_EnableRawDNWDMAClk(hal, ISP_PIPE_0, TRUE);
    if (eExtWdmaPath != ISP_WDMA_RGBIR_IN)
    {
        ISP_WDMASetPitch(hal, id, tIspCropWin.width, tIspCropWin.height, ISP_DATAPRECISION_16);
    }
    else
    {
        ISP_WDMASetPitch(hal, id, tIspCropWin.width, tIspCropWin.height, ISP_DATAPRECISION_8);
        ISP_RGBIR_SetMonitorEnable(hal);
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

MS_BOOL DrvIsp_IsExtWdmaActEnable(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIsp_IsExtWdamEnable(hal);
}

int DrvIsp_DMA_RingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    int iVar1;
    ISP_HAL_HANDLE hnd;
    IspDmaId_e local_18;
    ISP_PIPE_e IStack_14;
    u32 uStack_10;

    uStack_10 = (u32)bEn;
    hnd = *(ISP_HAL_HANDLE *)handle;
    local_18 = ISP_DMA_PIPE0;
    IStack_14 = ISP_PIPE_0;
    DrvIsp_GetDmaIspPipeIdByCh(nChannel,&local_18,&IStack_14);
    iVar1 = ISP_DMARingBufferEnable(hnd,local_18,bEn);
    return iVar1;
}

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

int DrvIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_DmaCompressEnable(hal, bEn);
}

int DrvIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    int iVar1;

    iVar1 = ISP_DmaFbcEnable(*(ISP_HAL_HANDLE *)handle,nChannel,bEn);
    return iVar1;
}

int DrvIsp_DMA_FbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn)
{
    int iVar1;

    iVar1 = ISP_DmaFbdEnable(*(ISP_HAL_HANDLE *)handle,nChannel,bEn);
    return iVar1;
}

int DrvIsp_DMA_WdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WdmaFifoConfig(hal, bHdrRtMode);
}

int DrvIsp_DMA_FbcVsyncSelection(ISP_DRV_HANDLE handle, IspWdmaFbcVsyncSelection eSelection)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_DmaFbcVsyncSelection(hal, eSelection);
}

int DrvIsp_DMA_FbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width)
{
    int iVar1;

    iVar1 = ISP_DmaFbdFrameWidth(*(ISP_HAL_HANDLE *)handle,nChannel,width);
    return iVar1;
}

int DrvIsp_DMA_FbcInit(ISP_DRV_HANDLE handle, ISP_DATAPRECISION eDataPrecision)
{
    return 0;
}

