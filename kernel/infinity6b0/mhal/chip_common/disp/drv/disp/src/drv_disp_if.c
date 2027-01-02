#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../hal/pub/hal_disp_st.h"
#include "../../../hal/infinity6b0/pub/hal_disp.h"
#include "../inc/drv_disp_ctx.h"
#include "cam_os_wrapper.h"
#include "../../../hal/pub/hal_disp_if.h"
#include "../inc/drv_disp_os.h"
#include "../inc/drv_disp_irq.h"
#include "../../../hal/pub/disp_debug.h"

typedef struct
{
    unsigned char bValid;
    HalDispDeviceTiming_e enDevTimingType;
    HalDispDeviceTimingConfig_t stDevTiming;
} DrvDispIfTimingTblConfig_t;

#define _DRV_DISP_IF_C_

#define HAL_DISP_CLK_NUM 1

#define CLK_MHZ(x)                 (x * 1000000)
#define HAL_DISP_CLK_MOP_RATE      CLK_MHZ(384)
#define HAL_DISP_CLK_DISP_432_RATE CLK_MHZ(432)
#define HAL_DISP_CLK_DISP_216_RATE CLK_MHZ(216)

#define HAL_DISP_CLK_GET_ON_SETTING(idx)  1
#define HAL_DISP_CLK_GET_OFF_SETTING(idx) 0

#define HAL_DISP_CLK_GET_RATE_ON_SETTING(idx)                     \
    ((idx) == 0   ? HAL_DISP_CLK_MOP_RATE                         \
     : (idx) == 1 ? HAL_DISP_CLK_MOP_RATE                         \
     : (idx) == 2 ? HAL_DISP_CLK_DISP_432_RATE                    \
                  : HAL_DISP_CLK_DISP_216_RATE)
#define HAL_DISP_CLK_GET_RATE_OFF_SETTING(idx) HAL_DISP_CLK_GET_RATE_ON_SETTING(idx)

#define HAL_DISP_DMA_PIX_FMT_PLANE_MAX 3

enum
{
    E_MHAL_DISP_PQ_FLAG_NONE       = 0x0000,
    E_MHAL_DISP_PQ_FLAG_LOAD_BIN   = 0x0001,
    E_MHAL_DISP_PQ_FLAG_SET_SRC_ID = 0x0002,
    E_MHAL_DISP_PQ_FLAG_PROCESS    = 0x0003,
};

HalDispDeviceTiming_e __DrvDispIfTransDevTimingTypeToHal(MHAL_DISP_DeviceTiming_e eMhalTiming);
HalDispCscmatrix_e __DrvDispIfTransCscMatrixToHal(MHAL_DISP_CscMattrix_e eMhalCscMatrixType);
HalDispPixelCompressMode_e __DrvDispIfTransCompressToHal(MHAL_DISP_PixelCompressMode_e eMhalCompress);
HalDispTileMode_e __DrvDispIfTransTileModeToHal(MHAL_DISP_TileMode_e eMhalTile);
HalDispPixelFormat_e __DrvDispIfTransPixelFormatToHal(MHalPixelFormat_e eMhalPixelFormat);
HalDispDmaPixelFormat_e __DrvDispIfTransDmaPixelFmtToHal(MHalPixelFormat_e eMhalPixelFormat);
HalDispDeviceTimingConfig_t *__DrvDispIfGetTimingFromTbl(HalDispDeviceTiming_e enHalTiminId);
unsigned char _DrvDispIfTransDeviceOutpuTimingInfoToHal(MHAL_DISP_DeviceTimingInfo_t *pstMhalCfg, HalDispDeviceTimingInfo_t *pstHalCfg);
void _DrvDispIfTransDeviceCvbsParamToHal(MHAL_DISP_CvbsParam_t *pstMhalCfg, HalDispCvbsParam_t *pstHalCfg);
void _DrvDispIfTransDeviceVgaParamToHal(MHAL_DISP_VgaParam_t *pstMhalCfg, HalDispVgaParam_t *pstHalCfg);
void _DrvDispIfTransDeviceHdmiParamToHal(MHAL_DISP_HdmiParam_t *pstMhalCfg, HalDispHdmiParam_t *pstHalCfg);
void _DrvDispIfTransDeviceLcdParamToHal(MHAL_DISP_LcdParam_t *pstMhalCfg, HalDispLcdParam_t *pstHalCfg);
void _DrvDispIfTransdeviceGammaParamToHal(MHAL_DISP_GammaParam_t *pstMhalCfg, HalDispGammaParam_t *pstHalCfg);
void _DrvDispIfTransDeviceColorTempToHal(MHAL_DISP_ColorTempeture_t *pstMhalCfg, HalDispColorTemp_t *pstHalCfg);
void _DrvDispIfTransVidLayerAttrToHal(MHAL_DISP_VideoLayerAttr_t *pstMhalCfg, HalDispVideoLayerAttr_t *pstHalCfg);
void _DrvDispIfTransDeviceTimeZoneToMhal(MHAL_DISP_TimeZone_t *pstMhalCfg, HalDispTimeZone_t *pstHalCfg);
void _DrvDispIfTransDeviceTimeZoneCfgToHal(MHAL_DISP_TimeZoneConfig_t *pstMhalCfg, HalDispTimeZoneConfig_t *pstHalCfg);
void _DrvDispIfTransDeviceDisplayInfoToMhal(MHAL_DISP_DisplayInfo_t *pstMhalCfg, HalDispDisplayInfo_t *pstHalCfg);
void _DrvDispIfTransVidLayerCompressToHal(MHAL_DISP_CompressAttr_t *pstMhalCfg, HalDispVideoLayerCompressAttr_t *pstHalCfg);
void _DrvDispIfTransInputPortFrameDataToHal(MHAL_DISP_VideoFrameData_t *pstMhalCfg, HalDispVideoFrameData_t *pstHalCfg);
void _DrvDispIfTransInputPortRingBufAttrToHal(MHAL_DISP_RingBufferAttr_t *pstMhalCfg, HalDispRingBuffAttr_t *pstHalCfg);
void _DrvDispIfTransInputPortRotateToHal(MHAL_DISP_RotateConfig_t *pstMhalCfg, HalDispInputPortRotate_t *pstHalCfg);
void _DrvDispIfTransInputPortAttrToHal(MHAL_DISP_InputPortAttr_t *pMhalCfg, HalDispInputPortAttr_t *pstHalCfg);
void _DrvDispIfTransInputPortCropAttrToHal(MHAL_DISP_VidWinRect_t *pMhalCfg, HalDispVidWinRect_t *pstHalCfg);
void _DrvDispIfTransRegAccessToHal(MHAL_DISP_RegAccessConfig_t *pMhalCfg, HalDispRegAccessConfig_t *pstHalCfg);
void _DrvDispIfTransRegFlipToHal(MHAL_DISP_RegFlipConfig_t *pMhalCfg, HalDispRegFlipConfig_t *pstHalCfg);
void _DrvDispIfTransRegWaitDoneToHal(MHAL_DISP_RegWaitDoneConfig_t *pMhalCfg, HalDispRegWaitDoneConfig_t *pstHalCfg);
void _DrvDispIfTransPqCfgToHal(MHAL_DISP_PqConfig_t *pstMhalCfg, HalDispPqConfig_t *pstHalCfg);
inline void _DrvDispIfTransDmaBindToHal(MHAL_DISP_DmaBindConfig_t *pstMhalCfg, HalDispDmaBindConfig_t *pstHalCfg);
void _DrvDispIfTransDmaAttrToHal(MHAL_DISP_DmaAttrConfig_t *pstMhalCfg, HalDispDmaAttrConfig_t *pstHalCfg);
void _DrvDispIfTransDmaBufferAttrToHal(MHAL_DISP_DmaBufferAttrConfig_t *pstMhalCfg, HalDispDmaBufferAttrConfig_t *pstHalCfg);
unsigned char _DrvDispIfExecuteQuery(void *pCtx, HalDispQueryConfig_t *pstQueryCfg);
unsigned char DrvDispIfGetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);
unsigned char DrvDispIfSetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);
unsigned char DrvDispIfInitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, unsigned char u8Size);
unsigned char DrvDispIfSetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg);
unsigned char DrvDispIfSetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegFlipCfg);
unsigned char DrvDispIfSetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg);
unsigned char DrvDispIfDeviceCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DeviceId, void **pDevCtx);
unsigned char DrvDispIfDeviceDestroyInstance(void *pDevCtx);
unsigned char DrvDispIfDeviceEnable(void *pDevCtx, unsigned char bEnable);
unsigned char DrvDispIfDeviceSetBackGroundColor(void *pDevCtx, long unsigned int u32BgColor);
unsigned char DrvDispIfDeviceAddOutInterface(void *pDevCtx, long unsigned int u32Interface);
unsigned char DrvDispIfDeviceSetOutputTiming(void *pDevCtx, long unsigned int u32Interface, MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo);
unsigned char DrvDispIfDeviceSetColortemp(void *pDevCtx, MHAL_DISP_ColorTempeture_t *pstcolorTemp);
unsigned char DrvDispIfDeviceSetCvbsParam(void *pDevCtx, MHAL_DISP_CvbsParam_t *pstCvbsInfo);
unsigned char DrvDispIfDeviceSetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo);
unsigned char DrvDispIfDeviceSetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo);
unsigned char DrvDispIfDeviceSetGammaParam(void *pDevCtx, MHAL_DISP_GammaParam_t *pstGammaInfo);
unsigned char DrvDispIfDeviceSetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo);
unsigned char DrvDispIfDeviceAttach(void *pSrcDevCtx, void *pDstDevCtx);
unsigned char DrvDispIfDeviceDetach(void *pSrcDevCtx, void *pDstDevCtx);
unsigned char DrvDispIfDeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone);
unsigned char DrvDispIfDeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg);
unsigned char DrvDispIfDeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);
unsigned char DrvDispIfDeviceGetInstance(long unsigned int u32DeviceId, void **pDevCtx);
unsigned char DrvDispIfDeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg);
unsigned char DrvDispIfVideoLayerCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32LayerId, void **pVidLayerCtx);
unsigned char DrvDispIfVideoLayerDestoryInstance(void *pVidLayerCtx);
unsigned char DrvDispIfVideoLayerEnable(void *pVidLayerCtx, unsigned char bEnable);
unsigned char DrvDispIfVideoLayerBind(void *pVidLayerCtx, void *pDevCtx);
unsigned char DrvDispIfVideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx);
unsigned char DrvDispIfVideoLayerSetAttr(void *pVidLayerCtx, MHAL_DISP_VideoLayerAttr_t *pstAttr);
unsigned char DrvDispIfVideoLayerBufferFire(void *pVidLayerCtx);
unsigned char DrvDispIfVideoLayerCheckBufferFired(void *pVidLayerCtx);
unsigned char DrvDispIfVideoLayerSetCompress(void *pVidLayerCtx, MHAL_DISP_CompressAttr_t *pstCompressAttr);
unsigned char DrvDispIfVideoLayerSetPriority(void *pVidLayerCtx, long unsigned int u32Priority);
unsigned char DrvDispIfInputPortCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, void *pVidLayerCtx, long unsigned int u32PortId, void **pCtx);
unsigned char DrvDispIfInputPortDestroyInstance(void *pInputPortCtx);
unsigned char DrvDispIfInputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg);
unsigned char DrvDispIfInputPortSetCropAttr(void *pInputPortCtx, MHAL_DISP_VidWinRect_t *pstCropAttr);
unsigned char DrvDispIfInputPortFlip(void *pInputPortCtx, MHAL_DISP_VideoFrameData_t *pstVideoFrameData);
unsigned char DrvDispIfInputPortSetRingBuffAttr(void *pInputPortCtx, MHAL_DISP_RingBufferAttr_t *pstRingBufAttr);
unsigned char DrvDispIfInputPortEnable(void *pInputPortCtx, unsigned char bEnable);
unsigned char DrvDispIfInputPortSetAttr(void *pInputPortCtx, MHAL_DISP_InputPortAttr_t *pstAttr);
unsigned char DrvDispIfInputPortShow(void *pInputPortCtx);
unsigned char DrvDispIfInputPortHide(void *pInputPortCtx);
unsigned char DrvDispIfInputPortAttrBegin(void *pVidLayerCtx);
unsigned char DrvDispIfInputPortAttrEnd(void *pVidLayerCtx);
unsigned char DrvDispIfSetDbgLevel(void *p);
unsigned char DrvDispIfDmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DmaId, void **pDmaCtx);
unsigned char DrvDispIfDmaDestoryInstance(void *pDmaCtx);
unsigned char DrvDispIfDmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
unsigned char DrvDispIfDmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
unsigned char DrvDispIfDmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg);
unsigned char DrvDispIfDmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg);

DrvDispIfTimingTblConfig_t gstDevTimingTbl[31];

long unsigned int _gu32DispDbgLevel;

HalDispDeviceTiming_e __DrvDispIfTransDevTimingTypeToHal(MHAL_DISP_DeviceTiming_e eMhalTiming)
{
    HalDispDeviceTiming_e eHalTiming;

    eHalTiming = eMhalTiming == E_MHAL_DISP_OUTPUT_PAL              ? E_HAL_DISP_OUTPUT_PAL
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_NTSC           ? E_HAL_DISP_OUTPUT_NTSC
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_960H_PAL       ? E_HAL_DISP_OUTPUT_960H_PAL
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_960H_NTSC      ? E_HAL_DISP_OUTPUT_960H_NTSC
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080P24        ? E_HAL_DISP_OUTPUT_1080P24
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080P25        ? E_HAL_DISP_OUTPUT_1080P25
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080P30        ? E_HAL_DISP_OUTPUT_1080P30
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_720P50         ? E_HAL_DISP_OUTPUT_720P50
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_720P60         ? E_HAL_DISP_OUTPUT_720P60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080I50        ? E_HAL_DISP_OUTPUT_1080I50
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080I60        ? E_HAL_DISP_OUTPUT_1080I60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080P50        ? E_HAL_DISP_OUTPUT_1080P50
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1080P60        ? E_HAL_DISP_OUTPUT_1080P60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_576P50         ? E_HAL_DISP_OUTPUT_576P50
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_480P60         ? E_HAL_DISP_OUTPUT_480P60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_640x480_60     ? E_HAL_DISP_OUTPUT_640x480_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_800x600_60     ? E_HAL_DISP_OUTPUT_800x600_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1024x768_60    ? E_HAL_DISP_OUTPUT_1024x768_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1280x1024_60   ? E_HAL_DISP_OUTPUT_1280x1024_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1366x768_60    ? E_HAL_DISP_OUTPUT_1366x768_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1440x900_60    ? E_HAL_DISP_OUTPUT_1440x900_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1280x800_60    ? E_HAL_DISP_OUTPUT_1280x800_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1680x1050_60   ? E_HAL_DISP_OUTPUT_1680x1050_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1920x2160_30   ? E_HAL_DISP_OUTPUT_1920x2160_30
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1600x1200_60   ? E_HAL_DISP_OUTPUT_1600x1200_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_1920x1200_60   ? E_HAL_DISP_OUTPUT_1920x1200_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_2560x1440_30   ? E_HAL_DISP_OUTPUT_2560x1440_30
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_2560x1600_60   ? E_HAL_DISP_OUTPUT_2560x1600_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_3840x2160_30   ? E_HAL_DISP_OUTPUT_3840x2160_30
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_3840x2160_60   ? E_HAL_DISP_OUTPUT_3840x2160_60
                 : eMhalTiming == E_MHAL_DISP_OUTPUT_USER           ? E_HAL_DISP_OUTPUT_USER
                                                                    : E_HAL_DISP_OUTPUT_MAX;
    return eHalTiming;
}

HalDispCscmatrix_e __DrvDispIfTransCscMatrixToHal(MHAL_DISP_CscMattrix_e eMhalCscMatrixType)
{
    HalDispCscmatrix_e eHalCscMatrixType;

    eHalCscMatrixType =
        eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_BYPASS            ? E_HAL_DISP_CSC_MATRIX_BYPASS
        : eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_BT601_TO_BT709  ? E_HAL_DISP_CSC_MATRIX_BT601_TO_BT709
        : eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_BT709_TO_BT601  ? E_HAL_DISP_CSC_MATRIX_BT709_TO_BT601
        : eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC ? E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC
        : eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC ? E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC
        : eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC ? E_HAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC
        : eMhalCscMatrixType == E_MHAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC ? E_HAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC
                                                                       : E_HAL_DISP_CSC_MATRIX_MAX;
    return eHalCscMatrixType;
}

HalDispPixelCompressMode_e __DrvDispIfTransCompressToHal(MHAL_DISP_PixelCompressMode_e eMhalCompress)
{
    HalDispPixelCompressMode_e eHalCompress;

    eHalCompress = eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_NONE    ? E_HAL_DISP_COMPRESS_MODE_NONE
                   : eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_SEG   ? E_HAL_DISP_COMPRESS_MODE_SEG
                   : eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_LINE  ? E_HAL_DISP_COMPRESS_MODE_LINE
                   : eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_FRAME ? E_HAL_DISP_COMPRESS_MODE_FRAME
                                                                      : E_HAL_DISP_COMPRESS_MODE_MAX;
    return eHalCompress;
}

HalDispTileMode_e __DrvDispIfTransTileModeToHal(MHAL_DISP_TileMode_e eMhalTile)
{
    HalDispTileMode_e eHalTile;

    eHalTile = eMhalTile == E_MHAL_DISP_TILE_MODE_16x16   ? E_HAL_DISP_TILE_MODE_16x16
               : eMhalTile == E_MHAL_DISP_TILE_MODE_16x32 ? E_HAL_DISP_TILE_MODE_16x32
               : eMhalTile == E_MHAL_DISP_TILE_MODE_32x16 ? E_HAL_DISP_TILE_MODE_32x16
               : eMhalTile == E_MHAL_DISP_TILE_MODE_32x32 ? E_HAL_DISP_TILE_MODE_32x32
                                                          : E_HAL_DISP_TILE_MODE_NONE;
    return eHalTile;
}

HalDispPixelFormat_e __DrvDispIfTransPixelFormatToHal(MHalPixelFormat_e eMhalPixelFormat)
{
    HalDispPixelFormat_e eHalPixelFormat;

    eHalPixelFormat =
        eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV          ? E_HAL_DISP_PIXEL_FRAME_YUV422_YUYV
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_ARGB8888           ? E_HAL_DISP_PIXEL_FRAME_ARGB8888
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_ABGR8888           ? E_HAL_DISP_PIXEL_FRAME_ABGR8888
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_BGRA8888           ? E_HAL_DISP_PIXEL_FRAME_BGRA8888
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_RGB565             ? E_HAL_DISP_PIXEL_FRAME_RGB565
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_ARGB1555           ? E_HAL_DISP_PIXEL_FRAME_ARGB1555
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_ARGB4444           ? E_HAL_DISP_PIXEL_FRAME_ARGB4444
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422 ? E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_422
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420 ? E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_420
        : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV_MST_420        ? E_HAL_DISP_PIXEL_FRAME_YUV_MST_420
                                                                    : E_HAL_DISP_PIXEL_FRAME_FORMAT_MAX;
    return eHalPixelFormat;
}

HalDispDmaPixelFormat_e __DrvDispIfTransDmaPixelFmtToHal(MHalPixelFormat_e eMhalPixelFormat)
{
    HalDispDmaPixelFormat_e eHalPixelFormat;

    eHalPixelFormat = eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV          ? E_HAL_DISP_DMA_PIX_FMT_YUV422
                      : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422 ? E_HAL_DISP_DMA_PIX_FMT_YCSep422
                      : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420 ? E_HAL_DISP_DMA_PIX_FMT_YUV420
                      : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_YUV_MST_420        ? E_HAL_DISP_DMA_PIX_FMT_YUV420
                      : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_ABGR8888           ? E_HAL_DISP_DMA_PIX_FMT_RGBA
                      : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_BGRA8888           ? E_HAL_DISP_DMA_PIX_FMT_ARGB
                      : eMhalPixelFormat == E_MHAL_PIXEL_FRAME_ARGB8888           ? E_HAL_DISP_DMA_PIX_FMT_BGRA
                                                                                  : E_HAL_DISP_DMA_PIX_FMT_NUM;
    return eHalPixelFormat;
}

HalDispDeviceTimingConfig_t *__DrvDispIfGetTimingFromTbl(HalDispDeviceTiming_e enHalTiminId)
{
    int iVar1;

    iVar1 = 0;
    while ((gstDevTimingTbl[iVar1].bValid == 0 || (gstDevTimingTbl[iVar1].enDevTimingType != enHalTiminId)))
    {
        iVar1 = iVar1 + 1;
        if (iVar1 == 0x1f)
        {
            return NULL;
        }
    }
    return &gstDevTimingTbl[iVar1].stDevTiming;
}

unsigned char _DrvDispIfTransDeviceOutpuTimingInfoToHal(MHAL_DISP_DeviceTimingInfo_t *pstMhalCfg,
                                                        HalDispDeviceTimingInfo_t *   pstHalCfg)
{
    unsigned char                bRet               = 1;
    HalDispDeviceTimingConfig_t *pstDeviceTimingCfg = NULL;
    long unsigned int            u32Tmp;
    pstHalCfg->eTimeType = __DrvDispIfTransDevTimingTypeToHal(pstMhalCfg->eTimeType);
    if (pstHalCfg->eTimeType == E_HAL_DISP_OUTPUT_USER)
    {
        if (pstMhalCfg->pstSyncInfo)
        {
            pstHalCfg->stDeviceTimingCfg.u16HsyncWidth     = pstMhalCfg->pstSyncInfo->u16Hpw;
            pstHalCfg->stDeviceTimingCfg.u16HsyncBackPorch = pstMhalCfg->pstSyncInfo->u16Hbb;
            pstHalCfg->stDeviceTimingCfg.u16Hactive        = pstMhalCfg->pstSyncInfo->u16Hact;
            pstHalCfg->stDeviceTimingCfg.u16Hstart = pstMhalCfg->pstSyncInfo->u16Hpw + pstMhalCfg->pstSyncInfo->u16Hbb;
            pstHalCfg->stDeviceTimingCfg.u16Htotal = pstMhalCfg->pstSyncInfo->u16Hpw + pstMhalCfg->pstSyncInfo->u16Hbb + pstMhalCfg->pstSyncInfo->u16Hact + pstMhalCfg->pstSyncInfo->u16Hfb;
            pstHalCfg->stDeviceTimingCfg.u16VsyncWidth     = pstMhalCfg->pstSyncInfo->u16Vpw;
            pstHalCfg->stDeviceTimingCfg.u16VsyncBackPorch = pstMhalCfg->pstSyncInfo->u16Vbb;
            pstHalCfg->stDeviceTimingCfg.u16Vactive        = pstMhalCfg->pstSyncInfo->u16Vact;
            pstHalCfg->stDeviceTimingCfg.u16Vstart = pstMhalCfg->pstSyncInfo->u16Vpw + pstMhalCfg->pstSyncInfo->u16Vbb;
            pstHalCfg->stDeviceTimingCfg.u16Vtotal = pstMhalCfg->pstSyncInfo->u16Vpw + pstMhalCfg->pstSyncInfo->u16Vbb + pstMhalCfg->pstSyncInfo->u16Vact + pstMhalCfg->pstSyncInfo->u16Vfb;
            pstHalCfg->stDeviceTimingCfg.u16Fps = pstMhalCfg->pstSyncInfo->u32FrameRate;
            u32Tmp = 1000000UL / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Fps;
            pstHalCfg->stDeviceTimingCfg.u32VSyncPeriod = u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vpw / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
            pstHalCfg->stDeviceTimingCfg.u32VBackPorchPeriod = u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vbb / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
            pstHalCfg->stDeviceTimingCfg.u32VActivePeriod = u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vact / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
            pstHalCfg->stDeviceTimingCfg.u32VFrontPorchPeriod = u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vfb / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, SyncInfo is Null\n ", __FUNCTION__, 223);
        }
    }
    else
    {
        pstDeviceTimingCfg = __DrvDispIfGetTimingFromTbl(pstHalCfg->eTimeType);
        if (pstDeviceTimingCfg)
        {
            memcpy(&pstHalCfg->stDeviceTimingCfg, pstDeviceTimingCfg, sizeof(HalDispDeviceTimingConfig_t));
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Can't find Timing(%s) in Table\n", __FUNCTION__, 237, PARSING_HAL_TMING_ID(pstHalCfg->eTimeType));
        }
    }
    return bRet;
}

void _DrvDispIfTransDeviceCvbsParamToHal(MHAL_DISP_CvbsParam_t *pstMhalCfg, HalDispCvbsParam_t *pstHalCfg)
{
    u8 bVar1;

    bVar1 = pstMhalCfg->bEnable;
    pstHalCfg->bEnable = bVar1;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
    {
        CamOsPrintf("%s %d, En:%d\n", __FUNCTION__, 0xf7, (u32)bVar1);
        return;
    }
}

void _DrvDispIfTransDeviceVgaParamToHal(MHAL_DISP_VgaParam_t *pstMhalCfg, HalDispVgaParam_t *pstHalCfg)
{
    unsigned long uVar1;
    HalDispCscmatrix_e HVar2;
    MS_U32 MVar3;
    MS_U32 MVar4;
    char *pcVar5;
    MS_U32 MVar6;
    MS_U32 MVar7;
    MS_U32 MVar8;
    MS_U32 MVar9;

    HVar2 = __DrvDispIfTransCscMatrixToHal((pstMhalCfg->stCsc).eCscMatrix);
    (pstHalCfg->stCsc).eCscMatrix = HVar2;
    uVar1 = _gu32DispDbgLevel;
    MVar8 = (pstMhalCfg->stCsc).u32Luma;
    (pstHalCfg->stCsc).u32Luma = MVar8;
    MVar9 = (pstMhalCfg->stCsc).u32Hue;
    (pstHalCfg->stCsc).u32Hue = MVar9;
    MVar3 = (pstMhalCfg->stCsc).u32Contrast;
    (pstHalCfg->stCsc).u32Contrast = MVar3;
    MVar7 = (pstMhalCfg->stCsc).u32Saturation;
    (pstHalCfg->stCsc).u32Saturation = MVar7;
    MVar6 = pstMhalCfg->u32Gain;
    pstHalCfg->u32Gain = MVar6;
    MVar4 = pstMhalCfg->u32Sharpness;
    pstHalCfg->u32Sharpness = MVar4;
    if ((int)(uVar1 << 0x1f) < 0)
    {
        if (HVar2 == E_HAL_DISP_CSC_MATRIX_BYPASS)
        {
            pcVar5 = "BYPASS";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT601_TO_BT709)
        {
            pcVar5 = "BT601_TO_BT709 ";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT709_TO_BT601)
        {
            pcVar5 = "BT709_TO_BT601 ";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC)
        {
            pcVar5 = "BT601_TO_RGB_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
        {
            pcVar5 = "BT709_TO_RGB_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC)
        {
            pcVar5 = "RGB_TO_BT601_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC)
        {
            pcVar5 = "RGB_TO_BT709_PC";
        }
        else
            pcVar5 = "UNKNOWN";
        CamOsPrintf("%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat%ld, Gain:%ld Sharp:%ld\n", __FUNCTION__, 0x10a, pcVar5, MVar8, MVar9, MVar3, MVar7, MVar6, MVar4);
    }
}

void _DrvDispIfTransDeviceHdmiParamToHal(MHAL_DISP_HdmiParam_t *pstMhalCfg, HalDispHdmiParam_t *pstHalCfg)
{
    unsigned long uVar1;
    HalDispCscmatrix_e HVar2;
    MS_U32 MVar3;
    MS_U32 MVar4;
    char *pcVar5;
    MS_U32 MVar6;
    MS_U32 MVar7;
    MS_U32 MVar8;

    HVar2 = __DrvDispIfTransCscMatrixToHal((pstMhalCfg->stCsc).eCscMatrix);
    (pstHalCfg->stCsc).eCscMatrix = HVar2;
    uVar1 = _gu32DispDbgLevel;
    MVar8 = (pstMhalCfg->stCsc).u32Luma;
    (pstHalCfg->stCsc).u32Luma = MVar8;
    MVar3 = (pstMhalCfg->stCsc).u32Hue;
    (pstHalCfg->stCsc).u32Hue = MVar3;
    MVar7 = (pstMhalCfg->stCsc).u32Contrast;
    (pstHalCfg->stCsc).u32Contrast = MVar7;
    MVar6 = (pstMhalCfg->stCsc).u32Saturation;
    (pstHalCfg->stCsc).u32Saturation = MVar6;
    MVar4 = pstMhalCfg->u32Sharpness;
    pstHalCfg->u32Sharpness = MVar4;
    if ((int)(uVar1 << 0x1f) < 0)
    {
        if (HVar2 == E_HAL_DISP_CSC_MATRIX_BYPASS)
        {
            pcVar5 = "BYPASS";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT601_TO_BT709)
        {
            pcVar5 = "BT601_TO_BT709 ";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT709_TO_BT601)
        {
            pcVar5 = "BT709_TO_BT601 ";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC)
        {
            pcVar5 = "BT601_TO_RGB_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
        {
            pcVar5 = "BT709_TO_RGB_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC)
        {
            pcVar5 = "RGB_TO_BT601_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC)
        {
            pcVar5 = "RGB_TO_BT709_PC";
        }
        else
            pcVar5 = "UNKNOWN";
        CamOsPrintf("%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat:%ld, Sharp:%ld\n", __FUNCTION__, 0x11b, pcVar5, MVar8, MVar3, MVar7, MVar6, MVar4);
    }
}

void _DrvDispIfTransDeviceLcdParamToHal(MHAL_DISP_LcdParam_t *pstMhalCfg, HalDispLcdParam_t *pstHalCfg)
{
    unsigned long uVar1;
    HalDispCscmatrix_e HVar2;
    MS_U32 MVar3;
    MS_U32 MVar4;
    char *pcVar5;
    MS_U32 MVar6;
    MS_U32 MVar7;
    MS_U32 MVar8;

    HVar2 = __DrvDispIfTransCscMatrixToHal((pstMhalCfg->stCsc).eCscMatrix);
    (pstHalCfg->stCsc).eCscMatrix = HVar2;
    uVar1 = _gu32DispDbgLevel;
    MVar8 = (pstMhalCfg->stCsc).u32Luma;
    (pstHalCfg->stCsc).u32Luma = MVar8;
    MVar3 = (pstMhalCfg->stCsc).u32Hue;
    (pstHalCfg->stCsc).u32Hue = MVar3;
    MVar7 = (pstMhalCfg->stCsc).u32Contrast;
    (pstHalCfg->stCsc).u32Contrast = MVar7;
    MVar6 = (pstMhalCfg->stCsc).u32Saturation;
    (pstHalCfg->stCsc).u32Saturation = MVar6;
    MVar4 = pstMhalCfg->u32Sharpness;
    pstHalCfg->u32Sharpness = MVar4;
    if ((int)(uVar1 << 0x1f) < 0)
    {
        if (HVar2 == E_HAL_DISP_CSC_MATRIX_BYPASS)
        {
            pcVar5 = "BYPASS";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT601_TO_BT709)
        {
            pcVar5 = "BT601_TO_BT709 ";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT709_TO_BT601)
        {
            pcVar5 = "BT709_TO_BT601 ";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC)
        {
            pcVar5 = "BT601_TO_RGB_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
        {
            pcVar5 = "BT709_TO_RGB_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC)
        {
            pcVar5 = "RGB_TO_BT601_PC";
        }
        else if (HVar2 == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC)
        {
            pcVar5 = "RGB_TO_BT709_PC";
        }
        else
            pcVar5 = "UNKNOWN";
        CamOsPrintf("%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat%ld, Sharp:%ld\n", __FUNCTION__, 300, pcVar5, MVar8, MVar3, MVar7, MVar6, MVar4);
    }
}

void _DrvDispIfTransdeviceGammaParamToHal(MHAL_DISP_GammaParam_t *pstMhalCfg, HalDispGammaParam_t *pstHalCfg)
{
    u8 bVar1;
    u16 uVar2;

    bVar1 = pstMhalCfg->bEn;
    pstHalCfg->bEn = bVar1;
    uVar2 = pstMhalCfg->u16EntryNum;
    pstHalCfg->u16EntryNum = uVar2;
    pstHalCfg->pu8ColorR = pstMhalCfg->pu8ColorR;
    pstHalCfg->pu8ColorG = pstMhalCfg->pu8ColorG;
    pstHalCfg->pu8ColorB = pstMhalCfg->pu8ColorB;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, En:%d, EntryNum:%d\n", __FUNCTION__, 0x139, (u32)bVar1, (u32)uVar2);
}

void _DrvDispIfTransDeviceColorTempToHal(MHAL_DISP_ColorTempeture_t *pstMhalCfg, HalDispColorTemp_t *pstHalCfg)
{
    MS_U16 MVar1;
    MS_U16 MVar2;
    MS_U16 MVar3;
    MS_U16 MVar4;
    MS_U16 MVar5;
    MS_U16 MVar6;

    MVar1 = pstMhalCfg->u16RedColor;
    pstHalCfg->u16RedColor = MVar1;
    MVar2 = pstMhalCfg->u16GreenColor;
    pstHalCfg->u16GreenColor = MVar2;
    MVar3 = pstMhalCfg->u16BlueColor;
    pstHalCfg->u16BlueColor = MVar3;
    MVar4 = pstMhalCfg->u16RedOffset;
    pstHalCfg->u16RedOffset = MVar4;
    MVar5 = pstMhalCfg->u16GreenOffset;
    pstHalCfg->u16GreenOffset = MVar5;
    MVar6 = pstMhalCfg->u16BlueOffset;
    pstHalCfg->u16BlueOffset = MVar6;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, Color(%d %d %d), Offset(%d %d %d)\n", __FUNCTION__, 0x14a, MVar1, MVar2, MVar3, MVar4, MVar5, MVar6);
}

void _DrvDispIfTransVidLayerAttrToHal(MHAL_DISP_VideoLayerAttr_t *pstMhalCfg, HalDispVideoLayerAttr_t *pstHalCfg)
{
    pstHalCfg->stVidLayerDispWin.u16X      = pstMhalCfg->stVidLayerDispWin.u16X;
    pstHalCfg->stVidLayerDispWin.u16Y      = pstMhalCfg->stVidLayerDispWin.u16Y;
    pstHalCfg->stVidLayerDispWin.u16Width  = pstMhalCfg->stVidLayerDispWin.u16Width;
    pstHalCfg->stVidLayerDispWin.u16Height = pstMhalCfg->stVidLayerDispWin.u16Height;

    pstHalCfg->stVidLayerSize.u32Height = pstMhalCfg->stVidLayerSize.u32Height;
    pstHalCfg->stVidLayerSize.u32Width  = pstMhalCfg->stVidLayerSize.u32Width;

    pstHalCfg->ePixFormat = __DrvDispIfTransPixelFormatToHal(pstMhalCfg->ePixFormat);

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Pixel:%s, Disp(%d %d %d %d) Size(%ld %ld)\n", __FUNCTION__, 350,
             PARSING_HAL_PIXEL_FMT(pstHalCfg->ePixFormat), pstHalCfg->stVidLayerDispWin.u16X,
             pstHalCfg->stVidLayerDispWin.u16Y, pstHalCfg->stVidLayerDispWin.u16Width,
             pstHalCfg->stVidLayerDispWin.u16Height, pstHalCfg->stVidLayerSize.u32Width,
             pstHalCfg->stVidLayerSize.u32Height);
}

void _DrvDispIfTransDeviceTimeZoneToMhal(MHAL_DISP_TimeZone_t *pstMhalCfg, HalDispTimeZone_t *pstHalCfg)
{
    pstMhalCfg->enType = pstHalCfg->enType == E_HAL_DISP_TIMEZONE_SYNC         ? E_MHAL_DISP_TIMEZONE_SYNC
                         : pstHalCfg->enType == E_HAL_DISP_TIMEZONE_BACKPORCH  ? E_MHAL_DISP_TIMEZONE_BACKPORCH
                         : pstHalCfg->enType == E_HAL_DISP_TIMEZONE_ACTIVE     ? E_MHAL_DISP_TIMEZONE_ACTIVE
                         : pstHalCfg->enType == E_HAL_DISP_TIMEZONE_FRONTPORCH ? E_MHAL_DISP_TIMEZONE_FRONTPORCH
                                                                               : E_MHAL_DISP_TIMEZONE_UNKONWN;
}

void _DrvDispIfTransDeviceTimeZoneCfgToHal(MHAL_DISP_TimeZoneConfig_t *pstMhalCfg, HalDispTimeZoneConfig_t *pstHalCfg)
{
    unsigned char i;

    for (i = 0; i < E_MHAL_DISP_TIMEZONE_NUM; i++)
    {
        pstHalCfg->u16InvalidArea[i] = pstMhalCfg->u16InvalidArea[i];
    }
}

void _DrvDispIfTransDeviceDisplayInfoToMhal(MHAL_DISP_DisplayInfo_t *pstMhalCfg, HalDispDisplayInfo_t *pstHalCfg)
{
    MS_BOOL MVar1;
    MS_BOOL MVar2;
    MS_U16 MVar3;
    MS_U16 MVar4;
    MS_U16 MVar5;
    MS_U16 MVar6;

    MVar3 = pstHalCfg->u16Htotal;
    pstMhalCfg->u16Htotal = MVar3;
    MVar4 = pstHalCfg->u16Vtotal;
    pstMhalCfg->u16Vtotal = MVar4;
    MVar5 = pstHalCfg->u16HdeStart;
    pstMhalCfg->u16HdeStart = MVar5;
    MVar6 = pstHalCfg->u16VdeStart;
    pstMhalCfg->u16VdeStart = MVar6;
    pstMhalCfg->u16Width = pstHalCfg->u16Width;
    pstMhalCfg->u16Height = pstHalCfg->u16Height;
    MVar1 = pstHalCfg->bInterlace;
    pstMhalCfg->bInterlaceMode = MVar1;
    MVar2 = pstHalCfg->bYuvOutput;
    pstMhalCfg->bYuvOutput = MVar2;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d: Htt:%d, Vtt:%d, Hst:%d Vst:%d, Interlace:%d, Yuv:%d\n", __FUNCTION__, 0x188, MVar3, MVar4, MVar5, MVar6, MVar1, MVar2);
}

void _DrvDispIfTransVidLayerCompressToHal(MHAL_DISP_CompressAttr_t *pstMhalCfg, HalDispVideoLayerCompressAttr_t *pstHalCfg)
{
    u8 bVar1;

    bVar1 = pstMhalCfg->bEnbale;
    pstHalCfg->bEnbale = bVar1;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
    {
        CamOsPrintf("%s %d, bEn:%d\n", __FUNCTION__, 400, (u32)bVar1);
        return;
    }
}

void _DrvDispIfTransInputPortFrameDataToHal(MHAL_DISP_VideoFrameData_t *pstMhalCfg, HalDispVideoFrameData_t *pstHalCfg)
{
    pstHalCfg->ePixelFormat  = __DrvDispIfTransPixelFormatToHal(pstMhalCfg->ePixelFormat);
    pstHalCfg->eCompressMode = __DrvDispIfTransCompressToHal(pstMhalCfg->eCompressMode);
    pstHalCfg->eTileMode     = __DrvDispIfTransTileModeToHal(pstMhalCfg->eTileMode);
    pstHalCfg->au32Stride[0] = pstMhalCfg->au32Stride[0];
    pstHalCfg->au32Stride[1] = pstMhalCfg->au32Stride[1];
    pstHalCfg->au32Stride[2] = pstMhalCfg->au32Stride[2];
    pstHalCfg->au64PhyAddr[0] = pstMhalCfg->aPhyAddr[0];
    pstHalCfg->au64PhyAddr[1] = pstMhalCfg->aPhyAddr[1];
    pstHalCfg->au64PhyAddr[2] = pstMhalCfg->aPhyAddr[2];
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Pixel:%s, Compress:%s, Title:%s, (%llx, %llx, %llx), (%ld %ld %ld)\n", __FUNCTION__, 422, PARSING_HAL_PIXEL_FMT(pstHalCfg->ePixelFormat), PARSING_HAL_COMPRESS_MD(pstHalCfg->eCompressMode), PARSING_HAL_TILE_MD(pstHalCfg->eTileMode), pstHalCfg->au64PhyAddr[0], pstHalCfg->au64PhyAddr[1], pstHalCfg->au64PhyAddr[2], pstHalCfg->au32Stride[0], pstHalCfg->au32Stride[1], pstHalCfg->au32Stride[2]);
}

void _DrvDispIfTransInputPortRingBufAttrToHal(MHAL_DISP_RingBufferAttr_t *pstMhalCfg, HalDispRingBuffAttr_t *pstHalCfg)
{
    MS_BOOL MVar1;
    MS_U16 MVar2;
    MS_U16 MVar3;
    HalDispDmaAccessType_e HVar4;
    char *pcVar5;

    MVar1 = pstMhalCfg->bEn;
    pstHalCfg->bEn = MVar1;
    MVar2 = pstMhalCfg->u16BuffHeight;
    pstHalCfg->u16BuffHeight = MVar2;
    MVar3 = pstMhalCfg->u16BuffStartLine;
    pstHalCfg->u16BuffStartLine = MVar3;
    HVar4 = E_HAL_DISP_DMA_ACCESS_TYPE_EMI;
    if (pstMhalCfg->eAccessType != E_MHAL_DISP_DMA_ACCESS_TYPE_EMI)
    {
        if (pstMhalCfg->eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_IMI)
        {
            HVar4 = E_HAL_DISP_DMA_ACCESS_TYPE_IMI;
        }
        else
            HVar4 = E_HAL_DISP_DMA_ACCESS_TYPE_NUM;
    }
    pstHalCfg->eAccessType = HVar4;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
    {
        if (HVar4 == E_HAL_DISP_DMA_ACCESS_TYPE_EMI)
        {
            pcVar5 = "EMI";
        }
        else if (HVar4 == E_HAL_DISP_DMA_ACCESS_TYPE_IMI)
        {
            pcVar5 = "IMI";
        }
        else
            pcVar5 = "UNKNOWN";
        CamOsPrintf("%s %d, En:%d, BuffHeight:%d, StartLine:%d, Access:%s\n", __FUNCTION__, 0x1b6, MVar1, MVar2, MVar3, pcVar5);
    }
}

void _DrvDispIfTransInputPortRotateToHal(MHAL_DISP_RotateConfig_t *pstMhalCfg, HalDispInputPortRotate_t *pstHalCfg)
{
    pstHalCfg->enRotate = pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_NONE ? E_HAL_DISP_ROTATE_NONE : pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_90   ? E_HAL_DISP_ROTATE_90 : pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_180  ? E_HAL_DISP_ROTATE_180 : pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_270  ? E_HAL_DISP_ROTATE_270 : E_HAL_DISP_ROTATE_NUM;
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Rotate:%s\n", __FUNCTION__, 450, PARSING_HAL_ROTATE(pstHalCfg->enRotate));
}

void _DrvDispIfTransInputPortAttrToHal(MHAL_DISP_InputPortAttr_t *pMhalCfg, HalDispInputPortAttr_t *pstHalCfg)
{
    MS_U16 MVar1;
    MS_U16 MVar2;
    MS_U16 MVar3;
    MS_U16 MVar4;
    MS_U16 MVar5;
    MS_U16 MVar6;

    MVar1 = (pMhalCfg->stDispWin).u16X;
    (pstHalCfg->stDispWin).u16X = MVar1;
    MVar2 = (pMhalCfg->stDispWin).u16Y;
    (pstHalCfg->stDispWin).u16Y = MVar2;
    MVar3 = (pMhalCfg->stDispWin).u16Width;
    (pstHalCfg->stDispWin).u16Width = MVar3;
    MVar4 = (pMhalCfg->stDispWin).u16Height;
    (pstHalCfg->stDispWin).u16Height = MVar4;
    MVar5 = pMhalCfg->u16SrcHeight;
    pstHalCfg->u16SrcHeight = MVar5;
    MVar6 = pMhalCfg->u16SrcWidth;
    pstHalCfg->u16SrcWidth = MVar6;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, Rect(%d %d %d %d) Src(%d %d)\n", __FUNCTION__, 0x1d4, MVar1, MVar2, MVar3, MVar4, MVar6, MVar5);
}

void _DrvDispIfTransInputPortCropAttrToHal(MHAL_DISP_VidWinRect_t *pMhalCfg, HalDispVidWinRect_t *pstHalCfg)
{
    MS_U16 MVar1;
    MS_U16 MVar2;
    MS_U16 MVar3;
    MS_U16 MVar4;

    MVar1 = pMhalCfg->u16X;
    pstHalCfg->u16X = MVar1;
    MVar2 = pMhalCfg->u16Y;
    pstHalCfg->u16Y = MVar2;
    MVar3 = pMhalCfg->u16Width;
    pstHalCfg->u16Width = MVar3;
    MVar4 = pMhalCfg->u16Height;
    pstHalCfg->u16Height = MVar4;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, crop Rect(%d %d %d %d)\n", __FUNCTION__, 0x1e1, MVar1, MVar2, MVar3, MVar4);
}

void _DrvDispIfTransRegAccessToHal(MHAL_DISP_RegAccessConfig_t *pMhalCfg, HalDispRegAccessConfig_t *pstHalCfg)
{
    MHAL_CMDQ_CmdqInterface_t *a4;
    HalDispRegAccessType_e HVar1;
    char *a3;

    HVar1 = E_HAL_DISP_REG_ACCESS_CPU;
    if (pMhalCfg->enType != E_MHAL_DISP_REG_ACCESS_CPU)
    {
        if (pMhalCfg->enType == E_MHAL_DISP_REG_ACCESS_CMDQ)
        {
            HVar1 = E_HAL_DISP_REG_ACCESS_CMDQ;
        }
        else
            HVar1 = E_HAL_DISP_REG_ACCESS_NUM;
    }
    pstHalCfg->enType = HVar1;
    a4 = pMhalCfg->pCmdqInf;
    pstHalCfg->pCmdqInf = a4;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
    {
        if (HVar1 == E_HAL_DISP_REG_ACCESS_CPU)
        {
            a3 = "CPU";
        }
        else
        {
            a3 = "CMDQ";
            if (HVar1 != E_HAL_DISP_REG_ACCESS_CMDQ)
                a3 = "UNKNOWN";
        }
        CamOsPrintf("%s %d, Access:%s, CmdqIntf:%p \n", __FUNCTION__, 0x1ed, a3, a4);
    }
}

void _DrvDispIfTransRegFlipToHal(MHAL_DISP_RegFlipConfig_t *pMhalCfg, HalDispRegFlipConfig_t *pstHalCfg)
{
    u8 bVar1;
    MHAL_CMDQ_CmdqInterface_t *a4;

    bVar1 = pMhalCfg->bEnable;
    pstHalCfg->bEnable = bVar1;
    a4 = pMhalCfg->pCmdqInf;
    pstHalCfg->pCmdqInf = a4;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, Enable:%d, CmdqIntf:%p \n", __FUNCTION__, 0x1f7, (u32)bVar1, a4);
}

void _DrvDispIfTransRegWaitDoneToHal(MHAL_DISP_RegWaitDoneConfig_t *pMhalCfg, HalDispRegWaitDoneConfig_t *pstHalCfg)
{
    MHAL_CMDQ_CmdqInterface_t *a4;
    u32 a3;

    a3 = pMhalCfg->u32WaitType;
    pstHalCfg->u32WaitType = a3;
    a4 = pMhalCfg->pCmdqInf;
    pstHalCfg->pCmdqInf = a4;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, WaitType:%x, CmdqIntf:%p \n", __FUNCTION__, 0x201, a3, a4);
}

void _DrvDispIfTransPqCfgToHal(MHAL_DISP_PqConfig_t *pstMhalCfg, HalDispPqConfig_t *pstHalCfg)
{
    void *pvVar1;
    MS_U32 MVar2;
    MS_U32 MVar3;

    MVar2 = pstMhalCfg->u32PqFlags;
    pstHalCfg->u32PqFlags = MVar2;
    MVar3 = pstMhalCfg->u32DataSize;
    pstHalCfg->u32DataSize = MVar3;
    pvVar1 = pstMhalCfg->pData;
    pstHalCfg->pData = pvVar1;
    if ((int)(_gu32DispDbgLevel << 0x1f) < 0)
        CamOsPrintf("%s %d, PqFlag=%x, Size=%d, pData=%p \n", __FUNCTION__, 0x20b, MVar2, MVar3, pvVar1);
}

inline void _DrvDispIfTransDmaBindToHal(MHAL_DISP_DmaBindConfig_t *pstMhalCfg, HalDispDmaBindConfig_t *pstHalCfg)
{
    pstHalCfg->pSrcDevCtx  = pstMhalCfg->pSrcDevCtx;
    pstHalCfg->pDestDevCtx = pstMhalCfg->pDestDevCtx;
}

void _DrvDispIfTransDmaAttrToHal(MHAL_DISP_DmaAttrConfig_t *pstMhalCfg, HalDispDmaAttrConfig_t *pstHalCfg)
{
    pstHalCfg->stInputCfg.eType = pstMhalCfg->stInputCfg.eType == E_MHAL_DISP_DMA_INPUT_DEVICE_FRONT  ? E_HAL_DISP_DMA_INPUT_DEVICE_FRONT : pstMhalCfg->stInputCfg.eType == E_MHAL_DISP_DMA_INPUT_DEVICE_BACK ? E_HAL_DISP_DMA_INPUT_DEVICE_BACK : E_HAL_DISP_DMA_INPUT_NUM;
    pstHalCfg->stInputCfg.ePixelFormat  = __DrvDispIfTransDmaPixelFmtToHal(pstMhalCfg->stInputCfg.ePixelFormat);
    pstHalCfg->stInputCfg.eCompressMode = __DrvDispIfTransCompressToHal(pstMhalCfg->stInputCfg.eCompressMode);
    pstHalCfg->stInputCfg.u16Width  = pstMhalCfg->stInputCfg.u16Width;
    pstHalCfg->stInputCfg.u16Height = pstMhalCfg->stInputCfg.u16Height;
    pstHalCfg->stOutputCfg.eAccessType = pstMhalCfg->stOutputCfg.eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_EMI   ? E_HAL_DISP_DMA_ACCESS_TYPE_EMI : pstMhalCfg->stOutputCfg.eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_IMI ? E_HAL_DISP_DMA_ACCESS_TYPE_IMI : E_HAL_DISP_DMA_ACCESS_TYPE_NUM;
    pstHalCfg->stOutputCfg.eMode = pstMhalCfg->stOutputCfg.eMode == E_MHAL_DISP_DMA_OUTPUT_MODE_FRAME  ? E_HAL_DISP_DMA_OUTPUT_MODE_FRAME : pstMhalCfg->stOutputCfg.eMode == E_MHAL_DISP_DMA_OUTPUT_MODE_RING ? E_HAL_DISP_DMA_OUTPUT_MODE_RING : E_HAL_DISP_DMA_OUTPUT_MODE_NUM;
    pstHalCfg->stOutputCfg.ePixelFormat  = __DrvDispIfTransDmaPixelFmtToHal(pstMhalCfg->stOutputCfg.ePixelFormat);
    pstHalCfg->stOutputCfg.eCompressMode = __DrvDispIfTransCompressToHal(pstMhalCfg->stOutputCfg.eCompressMode);
    pstHalCfg->stOutputCfg.u16Width  = pstMhalCfg->stOutputCfg.u16Width;
    pstHalCfg->stOutputCfg.u16Height = pstMhalCfg->stOutputCfg.u16Height;
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, IN: Type:%s, PixFmt%s, Compress%s, Size(%d %d)\n", __FUNCTION__, 568, PARSING_HAL_DMA_INPUT_TYPE(pstHalCfg->stInputCfg.eType), PARSING_HAL_DMA_PIXEL_FMT(pstHalCfg->stInputCfg.ePixelFormat), PARSING_HAL_COMPRESS_MD(pstHalCfg->stInputCfg.eCompressMode), pstHalCfg->stInputCfg.u16Width, pstHalCfg->stInputCfg.u16Height);
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, OUT:Access:%s, Mode:%s, PixFmt:%s, Compress:%s, Width:%d, Heigh:%d\n", __FUNCTION__, 576, PARSING_HAL_DMA_ACCESS_TYPE(pstHalCfg->stOutputCfg.eAccessType), PARSING_HAL_DMA_OUTPUT_MODE(pstHalCfg->stOutputCfg.eMode), PARSING_HAL_DMA_PIXEL_FMT(pstHalCfg->stOutputCfg.ePixelFormat), PARSING_HAL_COMPRESS_MD(pstHalCfg->stOutputCfg.eCompressMode), pstHalCfg->stOutputCfg.u16Width, pstHalCfg->stOutputCfg.u16Height);
}

void _DrvDispIfTransDmaBufferAttrToHal(MHAL_DISP_DmaBufferAttrConfig_t *pstMhalCfg, HalDispDmaBufferAttrConfig_t *pstHalCfg)
{
    unsigned char j;

    pstHalCfg->bEn = pstMhalCfg->bEn;
    for (j = 0; j < HAL_DISP_DMA_PIX_FMT_PLANE_MAX; j++)
    {
        pstHalCfg->u64PhyAddr[j] = pstMhalCfg->u64PhyAddr[j];
        pstHalCfg->u32Stride[j]  = pstMhalCfg->u32Stride[j];
    }
    pstHalCfg->u16RingBuffHeight = pstMhalCfg->u16RingBuffHeight;
    pstHalCfg->u16RingStartLine  = pstMhalCfg->u16RingStartLine;
    pstHalCfg->u16FrameIdx       = pstMhalCfg->u16FrameIdx;
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Port_%d, PhyAddr(%llx %llx %llx), Stride(%ld %ld %ld), RingBufHeight:%d, RingStartLine:%d FrameIdx:%d\n", __FUNCTION__, 0x259, pstHalCfg->u64PhyAddr[0], pstHalCfg->u64PhyAddr[1], pstHalCfg->u64PhyAddr[2], pstHalCfg->u32Stride[0], pstHalCfg->u32Stride[1], pstHalCfg->u32Stride[2], pstHalCfg->u16RingBuffHeight, pstHalCfg->u16RingStartLine, pstHalCfg->u16FrameIdx);
}

unsigned char _DrvDispIfExecuteQuery(void *pCtx, HalDispQueryConfig_t *pstQueryCfg)
{
    unsigned char bRet = 1;

    if (HalDispIfQuery(pCtx, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_OK || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
        }
        else if (pstQueryCfg->stOutCfg.enQueryRet != E_HAL_DISP_QUERY_RET_IMPLICIT_ERR)
        {
            bRet = 0;
            DISP_ERR("%s %d, Query:%s, Ret:%s\n", __FUNCTION__, 629, PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType), PARSING_HAL_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
        }
        else
            bRet = 0;
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Query Fail\n", __FUNCTION__, 635);
    }
    return bRet;
}

unsigned char DrvDispIfGetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum)
{
    HalDispQueryConfig_t stQueryCfg;
    HalDispClkConfig_t stHalClkCfg;
    unsigned char bRet = 1;
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CLK_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(stHalClkCfg);
    stQueryCfg.stInCfg.pInCfg = &stHalClkCfg;
    if (_DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg))
    {
        if (stHalClkCfg.u32Num == u32ClkNum)
        {
            memcpy(pu32ClkRate, stHalClkCfg.u32Rate, sizeof(stHalClkCfg.u32Rate));
            memcpy(pbEn, stHalClkCfg.bEn, sizeof(stHalClkCfg.bEn));
            bRet = 1;
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 667);
    }
    return bRet;
}

unsigned char DrvDispIfSetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum)
{
    HalDispQueryConfig_t stQueryCfg;
    HalDispClkConfig_t stHalClkCfg;

    if ( sizeof(stHalClkCfg.u32Rate) != sizeof(u32)*u32ClkNum || sizeof(stHalClkCfg.bEn) != sizeof(bool)*u32ClkNum)
    {
        DISP_ERR("%s %d, Clk Num is not correct: Rate:%d != %ld, En:%d != %ld", __FUNCTION__, 685, sizeof(stHalClkCfg.u32Rate), sizeof(u32)*u32ClkNum, sizeof(stHalClkCfg.bEn), sizeof(bool)*u32ClkNum);
        return 0;
    }
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CLK_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispClkConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkCfg;
    stHalClkCfg.u32Num = u32ClkNum;
    memcpy(stHalClkCfg.u32Rate, pu32ClkRate, sizeof(u32)*u32ClkNum);
    memcpy(stHalClkCfg.bEn, pbEn, sizeof(bool)*u32ClkNum);
    return _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
}

unsigned char DrvDispIfInitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, unsigned char u8Size)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar5;
    MHAL_DISP_PanelConfig_t *pMVar7;
    u32 uVar8;
    u32 uVar9;
    u32 b;
    DrvDispIfTimingTblConfig_t *pDVar10;
    u64 uVar11;

    if (u8Size >= 0x20)
    {
        CamOsPrintf("\x1b[1;31m%s %d, The size (%d) is bigger than %d\n\x1b[m", __FUNCTION__, 0x2ce, u8Size, 0x1f);
        return 0;
    }
    if (_gu32DispDbgLevel & 0x1)
        CamOsPrintf("%s %d, u8Size:%d\n", __FUNCTION__, 0x2d2, u8Size);
    pMVar7 = pstPanelConfig + (short)u8Size;
    pDVar10 = gstDevTimingTbl;
    for (; pMVar7 != pstPanelConfig; pstPanelConfig = pstPanelConfig + 1)
    {
        pDVar10->bValid = pstPanelConfig->bValid;
        pDVar10->enDevTimingType = __DrvDispIfTransDevTimingTypeToHal(pstPanelConfig->eTiming);
        (pDVar10->stDevTiming).u16HsyncWidth = (pstPanelConfig->stPanelAttr).m_ucPanelHSyncWidth;
        (pDVar10->stDevTiming).u16HsyncBackPorch = (pstPanelConfig->stPanelAttr).m_ucPanelHSyncBackPorch;
        (pDVar10->stDevTiming).u16Hstart = (pstPanelConfig->stPanelAttr).m_wPanelHStart;
        (pDVar10->stDevTiming).u16Hactive = (pstPanelConfig->stPanelAttr).m_wPanelWidth;
        (pDVar10->stDevTiming).u16Htotal = (pstPanelConfig->stPanelAttr).m_wPanelHTotal;
        uVar1 = (pstPanelConfig->stPanelAttr).m_ucPanelVSyncWidth;
        (pDVar10->stDevTiming).u16VsyncWidth = uVar1;
        uVar2 = (pstPanelConfig->stPanelAttr).m_ucPanelVBackPorch;
        (pDVar10->stDevTiming).u16VsyncBackPorch = uVar2;
        (pDVar10->stDevTiming).u16Vstart = (pstPanelConfig->stPanelAttr).m_wPanelVStart;
        uVar3 = (pstPanelConfig->stPanelAttr).m_wPanelHeight;
        (pDVar10->stDevTiming).u16Vactive = uVar3;
        uVar5 = (pstPanelConfig->stPanelAttr).m_wPanelVTotal;
        b = uVar5;
        (pDVar10->stDevTiming).u16Vtotal = uVar5;
        uVar9 = (u32)(pstPanelConfig->stPanelAttr).m_dwPanelDCLK * 1000000;
        uVar8 = (u32)(pstPanelConfig->stPanelAttr).m_wPanelVTotal * (u32)(pstPanelConfig->stPanelAttr).m_wPanelHTotal;
        uVar11 = (((u64)((u32)(uVar9) % (u32)(uVar8)) << 32) | ((u32)(uVar9) / (u32)(uVar8)));
        uVar5 = uVar11;
        if (uVar8 >> 1 < (u32)(uVar11 >> 0x20))
        {
            uVar8 = ((u32)((uVar9 + uVar8) - 1) / (u32)(uVar8));
            uVar5 = uVar8;
        }
        (pDVar10->stDevTiming).u16Fps = uVar5;
        (pDVar10->stDevTiming).u16SscSpan = (pstPanelConfig->stPanelAttr).m_wSpreadSpectrumSpan;
        (pDVar10->stDevTiming).u16SscStep = (pstPanelConfig->stPanelAttr).m_wSpreadSpectrumStep;
        uVar8 = ((u32)(1000000) / (u32)(uVar5));
        uVar9 = ((u32)(uVar1 * uVar8) / (u32)(b));
        (pDVar10->stDevTiming).u32VSyncPeriod = uVar9;
        uVar9 = ((u32)(uVar8 * uVar2) / (u32)(b));
        (pDVar10->stDevTiming).u32VBackPorchPeriod = uVar9;
        uVar9 = ((u32)(uVar8 * uVar3) / (u32)(b));
        (pDVar10->stDevTiming).u32VActivePeriod = uVar9;
        uVar8 = ((u32)(uVar8 * (((b - uVar1) - uVar2) - uVar3 & 0xffff)) / (u32)(b));
        (pDVar10->stDevTiming).u32VFrontPorchPeriod = uVar8;
        pDVar10 = pDVar10 + 1;
    }
    return 1;
}

unsigned char DrvDispIfSetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg)
{
    unsigned char            bRet = 1;
    HalDispQueryConfig_t     stQueryCfg;
    HalDispRegAccessConfig_t stHalRegAccessCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_REG_ACCESS;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispRegAccessConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalRegAccessCfg;

        _DrvDispIfTransRegAccessToHal(pstRegAccessCfg, &stHalRegAccessCfg);
        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfSetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegFlipCfg)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispRegFlipConfig_t stHalRegFlipCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_REG_FLIP;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispRegFlipConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalRegFlipCfg;

        _DrvDispIfTransRegFlipToHal(pstRegFlipCfg, &stHalRegFlipCfg);
        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfSetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg)
{
    unsigned char              bRet = 1;
    HalDispQueryConfig_t       stQueryCfg;
    HalDispRegWaitDoneConfig_t stHalRegWaitDoneCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_REG_WAITDONE;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispRegWaitDoneConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalRegWaitDoneCfg;

        _DrvDispIfTransRegWaitDoneToHal(pstRegWaitDoneCfg, &stHalRegWaitDoneCfg);
        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DeviceId, void **pDevCtx)
{
    u8 uVar1;
    bool bVar2;
    u8 *puVar3;
    u32 uVar4;
    u8 abClkEn[1];
    DrvDispCtxConfig_t *local_48;
    unsigned long au32ClkRate[1];
    DrvDispCtxAllocConfig_t stCtxAllocCfg;
    HalDispQueryConfig_t stQueryCfg;

    local_48 = NULL;
    DrvDispCtxInit();
    stCtxAllocCfg.stMemAllcCfg.alloc = (pDispCtxMemAlloc)pstAlloc->alloc;
    stCtxAllocCfg.stMemAllcCfg.free = (pDispCtxMemFree)pstAlloc->free;
    stCtxAllocCfg.enType = E_DISP_CTX_TYPE_DEVICE;
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.u32Id = u32DeviceId;
    uVar1 = DrvDispCtxAllocate(&stCtxAllocCfg,&local_48);
    if (uVar1 == 0)
    {
        *pDevCtx = NULL;
        uVar4 = 0x35f;
        puVar3 = "\x1b[1;31m%s %d, CreateInstance Fail\n\x1b[m";
    }
    else
    {
        abClkEn[0] = 1;
        au32ClkRate[0] = 320000000;
        *pDevCtx = local_48;
        bVar2 = DrvDispOsSetClkOn(au32ClkRate,1);
        if ((bVar2) || (uVar1 = DrvDispIfSetClk(local_48,abClkEn,au32ClkRate,1), uVar1 != 0))
        {
            __memzero(&stQueryCfg,0x14);
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_INIT;
            stQueryCfg.stInCfg.pInCfg = NULL;
            stQueryCfg.stInCfg.u32CfgSize = 0;
            uVar1 = _DrvDispIfExecuteQuery(local_48,&stQueryCfg);
            if (uVar1 != 0)
            {
                DrvDispCtxSetCurCtx(local_48,u32DeviceId);
                DrvDispIrqCreateInternalIsr(local_48);
                return 1;
            }
            puVar3 = "\x1b[1;31m%s %d:: Device Init Fail\n\x1b[m";
            uVar4 = 0x37f;
        }
        else
        {
            puVar3 = "\x1b[1;31m%s %d:: SetClk Fail\n\x1b[m";
            uVar4 = 0x36c;
        }
    }
    CamOsPrintf(puVar3,__FUNCTION__,uVar4);
    return 0;
}

unsigned char DrvDispIfDeviceDestroyInstance(void *pDevCtx)
{
    u8 uVar1;
    bool bVar2;
    int iVar3;
    u8 abClkEn;
    unsigned long au32ClkRate;
    HalDispQueryConfig_t stQueryCfg;

    uVar1 = DrvDispCtxSetCurCtx(pDevCtx,*(unsigned long *)((int)pDevCtx + 4));
    iVar3 = 0;
    if (uVar1 != 0)
    {
        memset(&stQueryCfg.stInCfg.pInCfg,0,0x14);
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_DEINIT;
        uVar1 = _DrvDispIfExecuteQuery(pDevCtx,&stQueryCfg);
        if (uVar1 != 0)
        {
            bVar2 = DrvDispOsSetClkOff();
            if (!bVar2)
            {
                au32ClkRate = 320000000;
                abClkEn = bVar2;
                uVar1 = DrvDispIfSetClk(pDevCtx,&abClkEn,&au32ClkRate,1);
                if (uVar1 == 0)
                    CamOsPrintf("\x1b[1;31m%s %d, Set Clk Off Fail\n\x1b[m", __FUNCTION__, 0x3a3);
            }
            iVar3 = DrvDispIrqDestroyInternalIsr(pDevCtx);
            if (iVar3 != 0 && (uVar1 = DrvDispCtxFree(pDevCtx), uVar1 != 0))
            {
                uVar1 = DrvDispCtxIsAllFree();
                if (uVar1 != 0)
                    DrvDispCtxDeInit();
            }
            else
            {
                iVar3 = 0;
                CamOsPrintf("\x1b[1;31m%s %d, DestroyInstance Fail\n\x1b[m", __FUNCTION__, 0x3b3);
            }
            return iVar3;
        }
        CamOsPrintf("\x1b[1;31m%s %d, DestroyInstance Fail\n\x1b[m", __FUNCTION__, 0x3b9);
        return 0;
    }
    return iVar3;
}

unsigned char DrvDispIfDeviceEnable(void *pDevCtx, unsigned char bEnable)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_ENABLE;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(unsigned char);
        stQueryCfg.stInCfg.pInCfg      = (void *)&bEnable;

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetBackGroundColor(void *pDevCtx, long unsigned int u32BgColor)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(long unsigned int);
        stQueryCfg.stInCfg.pInCfg      = (void *)&u32BgColor;

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceAddOutInterface(void *pDevCtx, long unsigned int u32Interface)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_INTERFACE;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(long unsigned int);
        stQueryCfg.stInCfg.pInCfg      = (void *)&u32Interface;

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetOutputTiming(void *pDevCtx, long unsigned int u32Interface,
                                             MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo)
{
    unsigned char             bRet = 1;
    HalDispQueryConfig_t      stQueryCfg;
    HalDispDeviceTimingInfo_t stHalTimingIfo;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispDeviceTimingInfo_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalTimingIfo;

        if (_DrvDispIfTransDeviceOutpuTimingInfoToHal(pstTimingInfo, &stHalTimingIfo))
        {
            bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
        }
        else
        {
            bRet = 0;
        }
    }

    return bRet;
}

unsigned char DrvDispIfDeviceSetColortemp(void *pDevCtx, MHAL_DISP_ColorTempeture_t *pstcolorTemp)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispColorTemp_t   stHalColorTemp;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_COLORTEMP;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispColorTemp_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalColorTemp;

        _DrvDispIfTransDeviceColorTempToHal(pstcolorTemp, &stHalColorTemp);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetCvbsParam(void *pDevCtx, MHAL_DISP_CvbsParam_t *pstCvbsInfo)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispCvbsParam_t   stHalCvbsParam;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispCvbsParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalCvbsParam;

        _DrvDispIfTransDeviceCvbsParamToHal(pstCvbsInfo, &stHalCvbsParam);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispHdmiParam_t   stHalHdmiParam;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispHdmiParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalHdmiParam;

        _DrvDispIfTransDeviceHdmiParamToHal(pstHdmiInfo, &stHalHdmiParam);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispLcdParam_t    stHalLcdParam;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_LCD_PARAM;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispLcdParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalLcdParam;

        _DrvDispIfTransDeviceLcdParamToHal(pstLcdInfo, &stHalLcdParam);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetGammaParam(void *pDevCtx, MHAL_DISP_GammaParam_t *pstGammaInfo)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispGammaParam_t  stHalGammaaram;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispGammaParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalGammaaram;

        _DrvDispIfTransdeviceGammaParamToHal(pstGammaInfo, &stHalGammaaram);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispVgaParam_t    stHalVgaParam;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_VGA_PARAM;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispVgaParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalVgaParam;

        _DrvDispIfTransDeviceVgaParamToHal(pstVgaInfo, &stHalVgaParam);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceAttach(void *pSrcDevCtx, void *pDstDevCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pSrcDevCtx, ((DrvDispCtxConfig_t *)pSrcDevCtx)->u32Idx) == 0
        || DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDstDevCtx, ((DrvDispCtxConfig_t *)pDstDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_ATTACH;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(pDstDevCtx);
        stQueryCfg.stInCfg.pInCfg      = pDstDevCtx;

        bRet = _DrvDispIfExecuteQuery(pSrcDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceDetach(void *pSrcDevCtx, void *pDstDevCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pSrcDevCtx, ((DrvDispCtxConfig_t *)pSrcDevCtx)->u32Idx) == 0
        || DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDstDevCtx, ((DrvDispCtxConfig_t *)pDstDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_DETACH;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(pDstDevCtx);
        stQueryCfg.stInCfg.pInCfg      = pDstDevCtx;

        bRet = _DrvDispIfExecuteQuery(pSrcDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispTimeZone_t    stHalTimeZone;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_TIME_ZONE;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispTimeZone_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalTimeZone;

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);

        if (bRet)
        {
            _DrvDispIfTransDeviceTimeZoneToMhal(pstTimeZone, &stHalTimeZone);
        }
        else
        {
            pstTimeZone->enType = E_MHAL_DISP_TIMEZONE_UNKONWN;
        }
    }

    return bRet;
}

unsigned char DrvDispIfDeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg)
{
    unsigned char           bRet = 1;
    HalDispQueryConfig_t    stQueryCfg;
    HalDispTimeZoneConfig_t stTimeZoneCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDevCtx, ((DrvDispCtxConfig_t *)pDevCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispTimeZoneConfig_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stTimeZoneCfg;

        _DrvDispIfTransDeviceTimeZoneCfgToHal(pstTimeZoneCfg, &stTimeZoneCfg);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispDisplayInfo_t stHalDisplayInfo;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispDisplayInfo_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalDisplayInfo;

    bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);

    if (bRet)
    {
        _DrvDispIfTransDeviceDisplayInfoToMhal(pstDisplayInfo, &stHalDisplayInfo);
    }
    else
    {
        memset(pstDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    }

    return bRet;
}

unsigned char DrvDispIfDeviceGetInstance(long unsigned int u32DeviceId, void **pDevCtx)
{
    unsigned char       bRet       = 1;
    DrvDispCtxConfig_t *pstDispCtx = NULL;

    if (DrvDispCtxGetCurCtx(E_DISP_CTX_TYPE_DEVICE, u32DeviceId, &pstDispCtx))
    {
        *pDevCtx = (void *)pstDispCtx;
    }
    else
    {
        bRet     = 0;
        *pDevCtx = NULL;
    }
    return bRet;
}

unsigned char DrvDispIfDeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg)
{
    u8 uVar1;
    u8 uVar2;
    HalDispPqConfig_t stPqCfg;
    HalDispQueryConfig_t stQueryCfg;

    uVar1 = DrvDispCtxSetCurCtx(pDevCtx,*(unsigned long *)((int)pDevCtx + 4));
    uVar2 = 0;
    if (uVar1 != 0)
    {
        __memzero(&stQueryCfg,0x14);
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_SET;
        stQueryCfg.stInCfg.u32CfgSize = 0xc;
        stQueryCfg.stInCfg.pInCfg = &stPqCfg;
        _DrvDispIfTransPqCfgToHal(pstPqCfg,&stPqCfg);
        uVar2 = _DrvDispIfExecuteQuery(pDevCtx,&stQueryCfg);
    }
    return uVar2;
}

unsigned char DrvDispIfVideoLayerCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32LayerId,
                                                void **pVidLayerCtx)
{
    unsigned char           bRet = 1;
    DrvDispCtxAllocConfig_t stCtxAllocCfg;
    HalDispQueryConfig_t    stQueryCfg;
    DrvDispCtxConfig_t *    pstDispCtx = NULL;

    DrvDispCtxInit();
    stCtxAllocCfg.enType             = E_DISP_CTX_TYPE_VIDLAYER;
    stCtxAllocCfg.u32Id              = u32LayerId;
    stCtxAllocCfg.pstBindCtx         = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = NULL;
    stCtxAllocCfg.stMemAllcCfg.free  = NULL;
    if (DrvDispCtxAllocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        bRet          = 0;
        *pVidLayerCtx = NULL;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 1402);
    }
    else
    {
        *pVidLayerCtx = (void *)pstDispCtx;
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_INIT;
        stQueryCfg.stInCfg.pInCfg      = NULL;
        stQueryCfg.stInCfg.u32CfgSize  = 0;
        bRet                           = _DrvDispIfExecuteQuery(pstDispCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfVideoLayerDestoryInstance(void *pVidLayerCtx)
{
    unsigned char       bRet       = 1;
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pVidLayerCtx;

    if (DrvDispCtxFree(pstDispCtx))
    {
        if (DrvDispCtxIsAllFree())
        {
            DrvDispCtxDeInit();
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 1433);
    }

    return bRet;
}

unsigned char DrvDispIfVideoLayerEnable(void *pVidLayerCtx, unsigned char bEnable)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(unsigned char);
    stQueryCfg.stInCfg.pInCfg      = &bEnable;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerBind(void *pVidLayerCtx, void *pDevCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_BIND;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(pDevCtx);
    stQueryCfg.stInCfg.pInCfg      = pDevCtx;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(pDevCtx);
    stQueryCfg.stInCfg.pInCfg      = pDevCtx;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerSetAttr(void *pVidLayerCtx, MHAL_DISP_VideoLayerAttr_t *pstAttr)
{
    unsigned char           bRet = 1;
    HalDispQueryConfig_t    stQueryCfg;
    HalDispVideoLayerAttr_t stHalAttrCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_ATTR;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispVideoLayerAttr_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalAttrCfg;

    _DrvDispIfTransVidLayerAttrToHal(pstAttr, &stHalAttrCfg);

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerBufferFire(void *pVidLayerCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerCheckBufferFired(void *pVidLayerCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerSetCompress(void *pVidLayerCtx, MHAL_DISP_CompressAttr_t *pstCompressAttr)
{
    unsigned char                   bRet = 1;
    HalDispQueryConfig_t            stQueryCfg;
    HalDispVideoLayerCompressAttr_t stHalCompressCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispVideoLayerCompressAttr_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalCompressCfg;

    _DrvDispIfTransVidLayerCompressToHal(pstCompressAttr, &stHalCompressCfg);

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfVideoLayerSetPriority(void *pVidLayerCtx, long unsigned int u32Priority)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(long unsigned int);
    stQueryCfg.stInCfg.pInCfg      = &u32Priority;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, void *pVidLayerCtx,
                                               long unsigned int u32PortId, void **pCtx)
{
    unsigned char           bRet = 1;
    DrvDispCtxAllocConfig_t stCtxAllocCfg;
    HalDispQueryConfig_t    stQueryCfg;
    DrvDispCtxConfig_t *    pstDispCtx = NULL;

    DrvDispCtxInit();
    stCtxAllocCfg.enType             = E_DISP_CTX_TYPE_INPUTPORT;
    stCtxAllocCfg.u32Id              = u32PortId;
    stCtxAllocCfg.pstBindCtx         = (DrvDispCtxConfig_t *)pVidLayerCtx;
    stCtxAllocCfg.stMemAllcCfg.alloc = NULL;
    stCtxAllocCfg.stMemAllcCfg.free  = NULL;
    if (DrvDispCtxAllocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        bRet  = 0;
        *pCtx = NULL;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 1593);
    }
    else
    {
        *pCtx = (void *)pstDispCtx;
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_INIT;
        stQueryCfg.stInCfg.pInCfg      = NULL;
        stQueryCfg.stInCfg.u32CfgSize  = 0;
        bRet                           = _DrvDispIfExecuteQuery(pstDispCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfInputPortDestroyInstance(void *pInputPortCtx)
{
    unsigned char       bRet       = 1;
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pInputPortCtx;

    if (DrvDispCtxFree(pstDispCtx))
    {
        if (DrvDispCtxIsAllFree())
        {
            DrvDispCtxDeInit();
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 1625);
    }

    return bRet;
}

unsigned char DrvDispIfInputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg)
{
    u8 uVar1;
    HalDispInputPortRotate_t stRotate;
    HalDispQueryConfig_t stQueryCfg;

    __memzero(&stQueryCfg,0x14);
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_ROTATE;
    stQueryCfg.stInCfg.u32CfgSize = 4;
    stQueryCfg.stInCfg.pInCfg = &stRotate;
    _DrvDispIfTransInputPortRotateToHal(pstRotateCfg,&stRotate);
    uVar1 = _DrvDispIfExecuteQuery(pInputPortCtx,&stQueryCfg);
    return uVar1;
}

unsigned char DrvDispIfInputPortSetCropAttr(void *pInputPortCtx, MHAL_DISP_VidWinRect_t *pstCropAttr)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispVidWinRect_t  stHalCropAttr;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_CROP;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispVidWinRect_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalCropAttr;

    _DrvDispIfTransInputPortCropAttrToHal(pstCropAttr, &stHalCropAttr);

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortFlip(void *pInputPortCtx, MHAL_DISP_VideoFrameData_t *pstVideoFrameData)
{
    unsigned char           bRet = 1;
    HalDispQueryConfig_t    stQueryCfg;
    HalDispVideoFrameData_t stHalFrameData;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_FLIP;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispVideoFrameData_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalFrameData;

    _DrvDispIfTransInputPortFrameDataToHal(pstVideoFrameData, &stHalFrameData);

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortSetRingBuffAttr(void *pInputPortCtx, MHAL_DISP_RingBufferAttr_t *pstRingBufAttr)
{
    unsigned char         bRet = 1;
    HalDispQueryConfig_t  stQueryCfg;
    HalDispRingBuffAttr_t stRingBuffAttr;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_RING_BUFF_ATTR;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispRingBuffAttr_t);
    stQueryCfg.stInCfg.pInCfg      = &stRingBuffAttr;

    _DrvDispIfTransInputPortRingBufAttrToHal(pstRingBufAttr, &stRingBuffAttr);

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortEnable(void *pInputPortCtx, unsigned char bEnable)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_ENABLE;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(unsigned char);
    stQueryCfg.stInCfg.pInCfg      = &bEnable;

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortSetAttr(void *pInputPortCtx, MHAL_DISP_InputPortAttr_t *pstAttr)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispInputPortAttr_t stHalAttr;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_ATTR;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispInputPortAttr_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalAttr;

    _DrvDispIfTransInputPortAttrToHal(pstAttr, &stHalAttr);

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortShow(void *pInputPortCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_SHOW;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortHide(void *pInputPortCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_HIDE;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortAttrBegin(void *pVidLayerCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_BEGIN;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfInputPortAttrEnd(void *pVidLayerCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_END;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    bRet = _DrvDispIfExecuteQuery(pVidLayerCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvDispIfSetDbgLevel(void *p)
{
    _gu32DispDbgLevel = *((long unsigned int *)p);
    return 1;
}

unsigned char DrvDispIfDmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DmaId, void **pDmaCtx)
{
    unsigned char           bRet = 1;
    DrvDispCtxAllocConfig_t stCtxAllocCfg;
    HalDispQueryConfig_t    stQueryCfg;
    DrvDispCtxConfig_t *    pstDispCtx = NULL;

    DrvDispCtxInit();
    stCtxAllocCfg.enType             = E_DISP_CTX_TYPE_DMA;
    stCtxAllocCfg.u32Id              = u32DmaId;
    stCtxAllocCfg.pstBindCtx         = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = NULL;
    stCtxAllocCfg.stMemAllcCfg.free  = NULL;
    if (DrvDispCtxAllocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        bRet     = 0;
        *pDmaCtx = NULL;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 1827);
    }
    else
    {
        *pDmaCtx = (void *)pstDispCtx;
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DMA_INIT;
        stQueryCfg.stInCfg.pInCfg      = NULL;
        stQueryCfg.stInCfg.u32CfgSize  = 0;
        bRet                           = _DrvDispIfExecuteQuery(pstDispCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDmaDestoryInstance(void *pDmaCtx)
{
    unsigned char        bRet       = 1;
    DrvDispCtxConfig_t * pstDispCtx = (DrvDispCtxConfig_t *)pDmaCtx;
    HalDispQueryConfig_t stQueryCfg;
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DMA_DEINIT;
    stQueryCfg.stInCfg.pInCfg      = NULL;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    if (_DrvDispIfExecuteQuery(pstDispCtx, &stQueryCfg))
    {
        if (DrvDispCtxFree(pstDispCtx))
        {
            if (DrvDispCtxIsAllFree())
                DrvDispCtxDeInit();
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 1867);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Dma DeInit Fail\n", __FUNCTION__, 1873);
    }
    return bRet;
}

unsigned char DrvDispIfDmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispDmaBindConfig_t stDmaBindCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DMA_BIND;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispDmaBindConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stDmaBindCfg;

    _DrvDispIfTransDmaBindToHal(pstDmaBindCfg, &stDmaBindCfg);

    bRet = _DrvDispIfExecuteQuery(pDmaCtx, &stQueryCfg);
    return bRet;
}

unsigned char DrvDispIfDmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispDmaBindConfig_t stDmaBindCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DMA_UNBIND;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispDmaBindConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stDmaBindCfg;

    _DrvDispIfTransDmaBindToHal(pstDmaBindCfg, &stDmaBindCfg);

    bRet = _DrvDispIfExecuteQuery(pDmaCtx, &stQueryCfg);
    return bRet;
}

unsigned char DrvDispIfDmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispDmaAttrConfig_t stHalDmaAttrCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDmaCtx, ((DrvDispCtxConfig_t *)pDmaCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DMA_ATTR;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispDmaAttrConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalDmaAttrCfg;

        _DrvDispIfTransDmaAttrToHal(pstDmaAttrCfg, &stHalDmaAttrCfg);

        bRet = _DrvDispIfExecuteQuery(pDmaCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfDmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg)
{
    unsigned char                bRet = 1;
    HalDispQueryConfig_t         stQueryCfg;
    HalDispDmaBufferAttrConfig_t stHalDmaBufferAttrCfg;

    if (DrvDispCtxSetCurCtx((DrvDispCtxConfig_t *)pDmaCtx, ((DrvDispCtxConfig_t *)pDmaCtx)->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DMA_BUFFERATTR;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispDmaBufferAttrConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalDmaBufferAttrCfg;

        _DrvDispIfTransDmaBufferAttrToHal(pstDmaBufferAttrCfg, &stHalDmaBufferAttrCfg);

        bRet = _DrvDispIfExecuteQuery(pDmaCtx, &stQueryCfg);
    }
    return bRet;
}

