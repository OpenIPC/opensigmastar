#define _DRV_DISP_IF_C_

#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../hal/pub/hal_disp_st.h"
#include "../../../hal/mercury6/pub/hal_disp.h"
#include "../inc/drv_disp_ctx.h"
#include "../../../hal/pub/hal_disp_if.h"
#include "../../../hal/pub/disp_debug.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_disp_irq.h"
#include "../inc/drv_disp_os.h"

#define HAL_DISP_CLK_NUM 4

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

typedef struct
{
    unsigned char               bValid;
    HalDispDeviceTiming_e       enDevTimingType;
    HalDispDeviceTimingConfig_t stDevTiming;
} DrvDispIfTimingData_t;

typedef struct
{
    long unsigned int      u32DataSize;
    DrvDispIfTimingData_t *pstData;
} DrvDispIfTimingConfig_t;

inline HalDispDeviceTiming_e __DrvDispIfTransDevTimingTypeToHal(MHAL_DISP_DeviceTiming_e eMhalTiming);
inline HalDispCscmatrix_e __DrvDispIfTransCscMatrixToHal(MHAL_DISP_CscMattrix_e eMhalCscMatrixType);
inline MHAL_DISP_CscMattrix_e __DrvDispIfTransCscMatrixToMhal(HalDispCscmatrix_e eHalCscMatrixType);
inline HalDispPixelCompressMode_e __DrvDispIfTransCompressToHal(MHAL_DISP_PixelCompressMode_e eMhalCompress);
inline HalDispTileMode_e __DrvDispIfTransTileModeToHal(MHAL_DISP_TileMode_e eMhalTile);
inline HalDispPixelFormat_e __DrvDispIfTransPixelFormatToHal(MHalPixelFormat_e eMhalPixelFormat);
inline HalDispDmaPixelFormat_e __DrvDispIfTransDmaPixelFmtToHal(MHalPixelFormat_e eMhalPixelFormat);
HalDispDeviceTimingConfig_t *__DrvDispIfGetTimingFromTbl(HalDispDeviceTiming_e enHalTiminId);
unsigned char _DrvDispIfTransDeviceOutpuTimingInfoToHal(MHAL_DISP_DeviceTimingInfo_t *pstMhalCfg, HalDispDeviceTimingInfo_t *pstHalCfg);
void _DrvDispIfTransDeviceCvbsParamToHal(MHAL_DISP_CvbsParam_t *pstMhalCfg, HalDispCvbsParam_t *pstHalCfg);
void _DrvDispIfTransDeviceVgaParamToHal(MHAL_DISP_VgaParam_t *pstMhalCfg, HalDispVgaParam_t *pstHalCfg);
void _DrvDispIfTransDeviceVgaParamToMhal(MHAL_DISP_VgaParam_t *pstMhalCfg, HalDispVgaParam_t *pstHalCfg);
void _DrvDispIfTransDeviceHdmiParamToHal(MHAL_DISP_HdmiParam_t *pstMhalCfg, HalDispHdmiParam_t *pstHalCfg);
void _DrvDispIfTransDeviceHdmiParamToMhal(MHAL_DISP_HdmiParam_t *pstMhalCfg, HalDispHdmiParam_t *pstHalCfg);
void _DrvDispIfTransDeviceLcdParamToHal(MHAL_DISP_LcdParam_t *pstMhalCfg, HalDispLcdParam_t *pstHalCfg);
void _DrvDispIfTransDeviceLcdParamToMhal(MHAL_DISP_LcdParam_t *pstMhalCfg, HalDispLcdParam_t *pstHalCfg);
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
void _DrvDispIfTransDeviceConfigToHal(MHAL_DISP_DeviceConfig_t *pMhalCfg, HalDispInternalConfig_t *pstHalCfg);
void _DrvDispIfTransDeviceConfigToMHal(MHAL_DISP_DeviceConfig_t *pMhalCfg, HalDispInternalConfig_t *pstHalCfg);
unsigned char _DrvDispIfSetClkOn(void *pCtx);
unsigned char _DrvDispIfSetClkOff(void *pCtx);
unsigned char _DrvDispIfExecuteQueryWithoutCtx(HalDispQueryConfig_t *pstQueryCfg);
inline unsigned char _DrvDispIfExecuteQuery(void *pCtx, HalDispQueryConfig_t *pstQueryCfg);
inline unsigned char DrvDispIfGetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);
inline unsigned char DrvDispIfSetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);
unsigned char DrvDispIfInitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, unsigned char u8Size);
unsigned char DrvDispIfSetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg);
unsigned char DrvDispIfSetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegFlipCfg);
unsigned char DrvDispIfSetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg);
unsigned char DrvDispIfSetCmdqInterfaceConfig(long unsigned int u32DevId, MHAL_DISP_CmdqInfConfig_t *pstCmdqInfCfg);
unsigned char DrvDispIfDeviceCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DeviceId, void **pDevCtx);
unsigned char DrvDispIfDeviceDestroyInstance(void *pDevCtx);
unsigned char DrvDispIfDeviceEnable(void *pDevCtx, unsigned char bEnable);
unsigned char DrvDispIfDeviceSetBackGroundColor(void *pDevCtx, long unsigned int u32BgColor);
unsigned char DrvDispIfDeviceAddOutInterface(void *pDevCtx, long unsigned int u32Interface);
unsigned char DrvDispIfDeviceSetOutputTiming(void *pDevCtx, long unsigned int u32Interface, MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo);
unsigned char DrvDispIfDeviceSetColortemp(void *pDevCtx, MHAL_DISP_ColorTempeture_t *pstcolorTemp);
unsigned char DrvDispIfDeviceSetCvbsParam(void *pDevCtx, MHAL_DISP_CvbsParam_t *pstCvbsInfo);
unsigned char DrvDispIfDeviceSetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo);
unsigned char DrvDispIfDeviceGetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo);
unsigned char DrvDispIfDeviceSetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo);
unsigned char DrvDispIfDeviceGetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo);
unsigned char DrvDispIfDeviceSetGammaParam(void *pDevCtx, MHAL_DISP_GammaParam_t *pstGammaInfo);
unsigned char DrvDispIfDeviceSetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo);
unsigned char DrvDispIfDeviceGetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo);
unsigned char DrvDispIfDeviceAttach(void *pSrcDevCtx, void *pDstDevCtx);
unsigned char DrvDispIfDeviceDetach(void *pSrcDevCtx, void *pDstDevCtx);
unsigned char DrvDispIfDeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone);
unsigned char DrvDispIfDeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg);
unsigned char DrvDispIfDeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);
unsigned char DrvDispIfDeviceGetInstance(long unsigned int u32DeviceId, void **pDevCtx);
unsigned char DrvDispIfDeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg);
unsigned char DrvDispIfDeviceGetHwCount(long unsigned int *pu32Count);
unsigned char DrvDispIfSetDeviceConfig(long unsigned int u32DevId, MHAL_DISP_DeviceConfig_t *pstDevCfg);
unsigned char DrvDispIfGetDeviceConfig(long unsigned int u32DevId, MHAL_DISP_DeviceConfig_t *pstDevCfg);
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
unsigned char DrvDispIfVideoLayerGetHwCount(long unsigned int *pu32Count);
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
unsigned char DrvDispIfInputPortGetHwCount(long unsigned int u32VidLayerId, long unsigned int *pu32Count);
unsigned char DrvDispIfInputPortSetImiAddr(void *pInputPortCtx, long unsigned int u32ImiAddr);
unsigned char DrvDispIfSetDbgLevel(void *p);
unsigned char DrvDispIfDmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DmaId, void **pDmaCtx);
unsigned char DrvDispIfDmaDestoryInstance(void *pDmaCtx);
unsigned char DrvDispIfDmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
unsigned char DrvDispIfDmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
unsigned char DrvDispIfDmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg);
unsigned char DrvDispIfDmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg);
unsigned char DrvDispIfClkOn(void);
unsigned char DrvDispIfClkOff(void);

DrvDispIfTimingConfig_t gstDispDevTimingCfg = {0, NULL};

long unsigned int _gu32DispDbgLevel = 0;

inline HalDispDeviceTiming_e __DrvDispIfTransDevTimingTypeToHal(MHAL_DISP_DeviceTiming_e eMhalTiming)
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

inline HalDispCscmatrix_e __DrvDispIfTransCscMatrixToHal(MHAL_DISP_CscMattrix_e eMhalCscMatrixType)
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

inline MHAL_DISP_CscMattrix_e __DrvDispIfTransCscMatrixToMhal(HalDispCscmatrix_e eHalCscMatrixType)
{
    MHAL_DISP_CscMattrix_e eMhalCscMatrixType;

    eMhalCscMatrixType =
        eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_BYPASS            ? E_MHAL_DISP_CSC_MATRIX_BYPASS
        : eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_BT601_TO_BT709  ? E_MHAL_DISP_CSC_MATRIX_BT601_TO_BT709
        : eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_BT709_TO_BT601  ? E_MHAL_DISP_CSC_MATRIX_BT709_TO_BT601
        : eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC ? E_MHAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC
        : eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC ? E_MHAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC
        : eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC ? E_MHAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC
        : eHalCscMatrixType == E_HAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC ? E_MHAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC
                                                                     : E_MHAL_DISP_CSC_MATRIX_MAX;
    return eMhalCscMatrixType;
}

inline HalDispPixelCompressMode_e __DrvDispIfTransCompressToHal(MHAL_DISP_PixelCompressMode_e eMhalCompress)
{
    HalDispPixelCompressMode_e eHalCompress;

    eHalCompress = eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_NONE    ? E_HAL_DISP_COMPRESS_MODE_NONE
                   : eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_SEG   ? E_HAL_DISP_COMPRESS_MODE_SEG
                   : eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_LINE  ? E_HAL_DISP_COMPRESS_MODE_LINE
                   : eMhalCompress == E_MHAL_DISP_COMPRESS_MODE_FRAME ? E_HAL_DISP_COMPRESS_MODE_FRAME
                                                                      : E_HAL_DISP_COMPRESS_MODE_MAX;
    return eHalCompress;
}

inline HalDispTileMode_e __DrvDispIfTransTileModeToHal(MHAL_DISP_TileMode_e eMhalTile)
{
    HalDispTileMode_e eHalTile;

    eHalTile = eMhalTile == E_MHAL_DISP_TILE_MODE_16x16   ? E_HAL_DISP_TILE_MODE_16x16
               : eMhalTile == E_MHAL_DISP_TILE_MODE_16x32 ? E_HAL_DISP_TILE_MODE_16x32
               : eMhalTile == E_MHAL_DISP_TILE_MODE_32x16 ? E_HAL_DISP_TILE_MODE_32x16
               : eMhalTile == E_MHAL_DISP_TILE_MODE_32x32 ? E_HAL_DISP_TILE_MODE_32x32
                                                          : E_HAL_DISP_TILE_MODE_NONE;
    return eHalTile;
}

inline HalDispPixelFormat_e __DrvDispIfTransPixelFormatToHal(MHalPixelFormat_e eMhalPixelFormat)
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

inline HalDispDmaPixelFormat_e __DrvDispIfTransDmaPixelFmtToHal(MHalPixelFormat_e eMhalPixelFormat)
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
    long unsigned int            i;
    HalDispDeviceTimingConfig_t *pstTimingCfg  = NULL;
    DrvDispIfTimingData_t *      pstTimingData = NULL;

    for (i = 0; i < gstDispDevTimingCfg.u32DataSize; i++)
    {
        pstTimingData = &gstDispDevTimingCfg.pstData[i];
        if (pstTimingData->bValid && pstTimingData->enDevTimingType == enHalTiminId)
        {
            pstTimingCfg = &pstTimingData->stDevTiming;
            break;
        }
    }

    return pstTimingCfg;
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
            pstHalCfg->stDeviceTimingCfg.u16Htotal = pstMhalCfg->pstSyncInfo->u16Hpw + pstMhalCfg->pstSyncInfo->u16Hbb
                                                     + pstMhalCfg->pstSyncInfo->u16Hact
                                                     + pstMhalCfg->pstSyncInfo->u16Hfb;
            pstHalCfg->stDeviceTimingCfg.u16VsyncWidth     = pstMhalCfg->pstSyncInfo->u16Vpw;
            pstHalCfg->stDeviceTimingCfg.u16VsyncBackPorch = pstMhalCfg->pstSyncInfo->u16Vbb;
            pstHalCfg->stDeviceTimingCfg.u16Vactive        = pstMhalCfg->pstSyncInfo->u16Vact;
            pstHalCfg->stDeviceTimingCfg.u16Vstart = pstMhalCfg->pstSyncInfo->u16Vpw + pstMhalCfg->pstSyncInfo->u16Vbb;
            pstHalCfg->stDeviceTimingCfg.u16Vtotal = pstMhalCfg->pstSyncInfo->u16Vpw + pstMhalCfg->pstSyncInfo->u16Vbb
                                                     + pstMhalCfg->pstSyncInfo->u16Vact
                                                     + pstMhalCfg->pstSyncInfo->u16Vfb;
            pstHalCfg->stDeviceTimingCfg.u16Fps = pstMhalCfg->pstSyncInfo->u32FrameRate;

            u32Tmp = 1000000UL / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Fps;
            pstHalCfg->stDeviceTimingCfg.u32VSyncPeriod = u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vpw
                                                          / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
            pstHalCfg->stDeviceTimingCfg.u32VBackPorchPeriod =
                u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vbb
                / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
            pstHalCfg->stDeviceTimingCfg.u32VActivePeriod = u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vact
                                                            / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
            pstHalCfg->stDeviceTimingCfg.u32VFrontPorchPeriod =
                u32Tmp * (long unsigned int)pstMhalCfg->pstSyncInfo->u16Vfb
                / (long unsigned int)pstHalCfg->stDeviceTimingCfg.u16Vtotal;
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, SyncInfo is Null\n ", __FUNCTION__, 246);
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
            DISP_ERR("%s %d, Can't find Timing(%s) in Table\n", __FUNCTION__, 259,
                     PARSING_HAL_TMING_ID(pstHalCfg->eTimeType));
        }
    }
    return bRet;
}

void _DrvDispIfTransDeviceCvbsParamToHal(MHAL_DISP_CvbsParam_t *pstMhalCfg, HalDispCvbsParam_t *pstHalCfg)
{
    pstHalCfg->bEnable = pstMhalCfg->bEnable;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, En:%d\n", __FUNCTION__, 269, pstHalCfg->bEnable);
}

void _DrvDispIfTransDeviceVgaParamToHal(MHAL_DISP_VgaParam_t *pstMhalCfg, HalDispVgaParam_t *pstHalCfg)
{
    pstHalCfg->stCsc.eCscMatrix    = __DrvDispIfTransCscMatrixToHal(pstMhalCfg->stCsc.eCscMatrix);
    pstHalCfg->stCsc.u32Luma       = pstMhalCfg->stCsc.u32Luma;
    pstHalCfg->stCsc.u32Hue        = pstMhalCfg->stCsc.u32Hue;
    pstHalCfg->stCsc.u32Contrast   = pstMhalCfg->stCsc.u32Contrast;
    pstHalCfg->stCsc.u32Saturation = pstMhalCfg->stCsc.u32Saturation;

    pstHalCfg->u32Gain      = pstMhalCfg->u32Gain;
    pstHalCfg->u32Sharpness = pstMhalCfg->u32Sharpness;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat%ld, Gain:%ld Sharp:%ld\n",
             __FUNCTION__, 285, PARSING_HAL_CSC_MATRIX(pstHalCfg->stCsc.eCscMatrix), pstHalCfg->stCsc.u32Luma,
             pstHalCfg->stCsc.u32Hue, pstHalCfg->stCsc.u32Contrast, pstHalCfg->stCsc.u32Saturation, pstHalCfg->u32Gain,
             pstHalCfg->u32Sharpness);
}

void _DrvDispIfTransDeviceVgaParamToMhal(MHAL_DISP_VgaParam_t *pstMhalCfg, HalDispVgaParam_t *pstHalCfg)
{
    pstMhalCfg->stCsc.eCscMatrix    = __DrvDispIfTransCscMatrixToMhal(pstHalCfg->stCsc.eCscMatrix);
    pstMhalCfg->stCsc.u32Luma       = pstHalCfg->stCsc.u32Luma;
    pstMhalCfg->stCsc.u32Hue        = pstHalCfg->stCsc.u32Hue;
    pstMhalCfg->stCsc.u32Contrast   = pstHalCfg->stCsc.u32Contrast;
    pstMhalCfg->stCsc.u32Saturation = pstHalCfg->stCsc.u32Saturation;

    pstMhalCfg->u32Gain      = pstHalCfg->u32Gain;
    pstMhalCfg->u32Sharpness = pstHalCfg->u32Sharpness;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat%ld, Gain:%ld Sharp:%ld\n",
             __FUNCTION__, 303, PARSING_HAL_CSC_MATRIX(pstHalCfg->stCsc.eCscMatrix), pstHalCfg->stCsc.u32Luma,
             pstHalCfg->stCsc.u32Hue, pstHalCfg->stCsc.u32Contrast, pstHalCfg->stCsc.u32Saturation, pstHalCfg->u32Gain,
             pstHalCfg->u32Sharpness);
}

void _DrvDispIfTransDeviceHdmiParamToHal(MHAL_DISP_HdmiParam_t *pstMhalCfg, HalDispHdmiParam_t *pstHalCfg)
{
    pstHalCfg->stCsc.eCscMatrix    = __DrvDispIfTransCscMatrixToHal(pstMhalCfg->stCsc.eCscMatrix);
    pstHalCfg->stCsc.u32Luma       = pstMhalCfg->stCsc.u32Luma;
    pstHalCfg->stCsc.u32Hue        = pstMhalCfg->stCsc.u32Hue;
    pstHalCfg->stCsc.u32Contrast   = pstMhalCfg->stCsc.u32Contrast;
    pstHalCfg->stCsc.u32Saturation = pstMhalCfg->stCsc.u32Saturation;
    pstHalCfg->u32Sharpness        = pstMhalCfg->u32Sharpness;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat:%ld, Sharp:%ld\n", __FUNCTION__, 319,
             PARSING_HAL_CSC_MATRIX(pstHalCfg->stCsc.eCscMatrix), pstHalCfg->stCsc.u32Luma, pstHalCfg->stCsc.u32Hue,
             pstHalCfg->stCsc.u32Contrast, pstHalCfg->stCsc.u32Saturation, pstHalCfg->u32Sharpness);
}

void _DrvDispIfTransDeviceHdmiParamToMhal(MHAL_DISP_HdmiParam_t *pstMhalCfg, HalDispHdmiParam_t *pstHalCfg)
{
    pstMhalCfg->stCsc.eCscMatrix    = __DrvDispIfTransCscMatrixToMhal(pstHalCfg->stCsc.eCscMatrix);
    pstMhalCfg->stCsc.u32Luma       = pstHalCfg->stCsc.u32Luma;
    pstMhalCfg->stCsc.u32Hue        = pstHalCfg->stCsc.u32Hue;
    pstMhalCfg->stCsc.u32Contrast   = pstHalCfg->stCsc.u32Contrast;
    pstMhalCfg->stCsc.u32Saturation = pstHalCfg->stCsc.u32Saturation;
    pstMhalCfg->u32Sharpness        = pstHalCfg->u32Sharpness;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat:%ld, Sharp:%ld\n", __FUNCTION__, 336,
             PARSING_HAL_CSC_MATRIX(pstHalCfg->stCsc.eCscMatrix), pstHalCfg->stCsc.u32Luma, pstHalCfg->stCsc.u32Hue,
             pstHalCfg->stCsc.u32Contrast, pstHalCfg->stCsc.u32Saturation, pstHalCfg->u32Sharpness);
}

void _DrvDispIfTransDeviceLcdParamToHal(MHAL_DISP_LcdParam_t *pstMhalCfg, HalDispLcdParam_t *pstHalCfg)
{
    pstHalCfg->stCsc.eCscMatrix    = __DrvDispIfTransCscMatrixToHal(pstMhalCfg->stCsc.eCscMatrix);
    pstHalCfg->stCsc.u32Luma       = pstMhalCfg->stCsc.u32Luma;
    pstHalCfg->stCsc.u32Hue        = pstMhalCfg->stCsc.u32Hue;
    pstHalCfg->stCsc.u32Contrast   = pstMhalCfg->stCsc.u32Contrast;
    pstHalCfg->stCsc.u32Saturation = pstMhalCfg->stCsc.u32Saturation;

    pstHalCfg->u32Sharpness = pstMhalCfg->u32Sharpness;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat%ld, Sharp:%ld\n", __FUNCTION__, 354,
             PARSING_HAL_CSC_MATRIX(pstHalCfg->stCsc.eCscMatrix), pstHalCfg->stCsc.u32Luma, pstHalCfg->stCsc.u32Hue,
             pstHalCfg->stCsc.u32Contrast, pstHalCfg->stCsc.u32Saturation, pstHalCfg->u32Sharpness);
}

void _DrvDispIfTransDeviceLcdParamToMhal(MHAL_DISP_LcdParam_t *pstMhalCfg, HalDispLcdParam_t *pstHalCfg)
{
    pstMhalCfg->stCsc.eCscMatrix    = __DrvDispIfTransCscMatrixToMhal(pstHalCfg->stCsc.eCscMatrix);
    pstMhalCfg->stCsc.u32Luma       = pstHalCfg->stCsc.u32Luma;
    pstMhalCfg->stCsc.u32Hue        = pstHalCfg->stCsc.u32Hue;
    pstMhalCfg->stCsc.u32Contrast   = pstHalCfg->stCsc.u32Contrast;
    pstMhalCfg->stCsc.u32Saturation = pstHalCfg->stCsc.u32Saturation;

    pstMhalCfg->u32Sharpness = pstHalCfg->u32Sharpness;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Csc:%s, Luma:%ld, Hue:%ld, Con:%ld, Sat%ld, Sharp:%ld\n", __FUNCTION__, 371,
             PARSING_HAL_CSC_MATRIX(pstHalCfg->stCsc.eCscMatrix), pstHalCfg->stCsc.u32Luma, pstHalCfg->stCsc.u32Hue,
             pstHalCfg->stCsc.u32Contrast, pstHalCfg->stCsc.u32Saturation, pstHalCfg->u32Sharpness);
}

void _DrvDispIfTransdeviceGammaParamToHal(MHAL_DISP_GammaParam_t *pstMhalCfg, HalDispGammaParam_t *pstHalCfg)
{
    pstHalCfg->bEn         = pstMhalCfg->bEn;
    pstHalCfg->u16EntryNum = pstMhalCfg->u16EntryNum;
    pstHalCfg->pu8ColorR   = pstMhalCfg->pu8ColorR;
    pstHalCfg->pu8ColorG   = pstMhalCfg->pu8ColorG;
    pstHalCfg->pu8ColorB   = pstMhalCfg->pu8ColorB;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, En:%d, EntryNum:%d\n", __FUNCTION__, 386, pstHalCfg->bEn,
             pstHalCfg->u16EntryNum);
}

void _DrvDispIfTransDeviceColorTempToHal(MHAL_DISP_ColorTempeture_t *pstMhalCfg, HalDispColorTemp_t *pstHalCfg)
{
    pstHalCfg->u16RedColor    = pstMhalCfg->u16RedColor;
    pstHalCfg->u16GreenColor  = pstMhalCfg->u16GreenColor;
    pstHalCfg->u16BlueColor   = pstMhalCfg->u16BlueColor;
    pstHalCfg->u16RedOffset   = pstMhalCfg->u16RedOffset;
    pstHalCfg->u16GreenOffset = pstMhalCfg->u16GreenOffset;
    pstHalCfg->u16BlueOffset  = pstMhalCfg->u16BlueOffset;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Color(%d %d %d), Offset(%d %d %d)\n", __FUNCTION__, 402,
             pstHalCfg->u16RedColor, pstHalCfg->u16GreenColor, pstHalCfg->u16BlueColor, pstHalCfg->u16RedOffset,
             pstHalCfg->u16GreenOffset, pstHalCfg->u16BlueOffset);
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

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Pixel:%s, Disp(%d %d %d %d) Size(%ld %ld)\n", __FUNCTION__, 420,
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
    pstMhalCfg->u16Htotal      = pstHalCfg->u16Htotal;
    pstMhalCfg->u16Vtotal      = pstHalCfg->u16Vtotal;
    pstMhalCfg->u16HdeStart    = pstHalCfg->u16HdeStart;
    pstMhalCfg->u16VdeStart    = pstHalCfg->u16VdeStart;
    pstMhalCfg->u16Width       = pstHalCfg->u16Width;
    pstMhalCfg->u16Height      = pstHalCfg->u16Height;
    pstMhalCfg->bInterlaceMode = pstHalCfg->bInterlace;
    pstMhalCfg->bYuvOutput     = pstHalCfg->bYuvOutput;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d: Htt:%d, Vtt:%d, Hst:%d Vst:%d, Interlace:%d, Yuv:%d\n", __FUNCTION__, 463,
             pstMhalCfg->u16Htotal, pstMhalCfg->u16Vtotal, pstMhalCfg->u16HdeStart, pstMhalCfg->u16VdeStart,
             pstMhalCfg->bInterlaceMode, pstMhalCfg->bYuvOutput);
}

void _DrvDispIfTransVidLayerCompressToHal(MHAL_DISP_CompressAttr_t *pstMhalCfg, HalDispVideoLayerCompressAttr_t *pstHalCfg)
{
    pstHalCfg->bEnbale = pstMhalCfg->bEnbale;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, bEn:%d\n", __FUNCTION__, 475, pstHalCfg->bEnbale);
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

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Pixel:%s, Compress:%s, Title:%s, (%llx, %llx, %llx), (%ld %ld %ld)\n",
             __FUNCTION__, 491, PARSING_HAL_PIXEL_FMT(pstHalCfg->ePixelFormat),
             PARSING_HAL_COMPRESS_MD(pstHalCfg->eCompressMode), PARSING_HAL_TILE_MD(pstHalCfg->eTileMode),
             pstHalCfg->au64PhyAddr[0], pstHalCfg->au64PhyAddr[1], pstHalCfg->au64PhyAddr[2], pstHalCfg->au32Stride[0],
             pstHalCfg->au32Stride[1], pstHalCfg->au32Stride[2]);
}

void _DrvDispIfTransInputPortRingBufAttrToHal(MHAL_DISP_RingBufferAttr_t *pstMhalCfg, HalDispRingBuffAttr_t *pstHalCfg)
{
    pstHalCfg->bEn              = pstMhalCfg->bEn;
    pstHalCfg->u16BuffHeight    = pstMhalCfg->u16BuffHeight;
    pstHalCfg->u16BuffStartLine = pstMhalCfg->u16BuffStartLine;

    pstHalCfg->eAccessType = pstMhalCfg->eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_EMI   ? E_HAL_DISP_DMA_ACCESS_TYPE_EMI
                             : pstMhalCfg->eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_IMI ? E_HAL_DISP_DMA_ACCESS_TYPE_IMI
                                                                                          : E_HAL_DISP_DMA_ACCESS_TYPE_NUM;
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, En:%d, BuffHeight:%d, StartLine:%d, Access:%s\n", __FUNCTION__, 510,
             pstHalCfg->bEn, pstHalCfg->u16BuffHeight, pstHalCfg->u16BuffStartLine,
             PARSING_HAL_DMA_ACCESS_TYPE(pstHalCfg->eAccessType));
}

void _DrvDispIfTransInputPortRotateToHal(MHAL_DISP_RotateConfig_t *pstMhalCfg, HalDispInputPortRotate_t *pstHalCfg)
{
    pstHalCfg->enRotate = pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_NONE  ? E_HAL_DISP_ROTATE_NONE
                          : pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_90  ? E_HAL_DISP_ROTATE_90
                          : pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_180 ? E_HAL_DISP_ROTATE_180
                          : pstMhalCfg->enRotate == E_MHAL_DISP_ROTATE_270 ? E_HAL_DISP_ROTATE_270
                                                                           : E_HAL_DISP_ROTATE_NUM;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Rotate:%s\n", __FUNCTION__, 525, PARSING_HAL_ROTATE(pstHalCfg->enRotate));
}

void _DrvDispIfTransInputPortAttrToHal(MHAL_DISP_InputPortAttr_t *pMhalCfg, HalDispInputPortAttr_t *pstHalCfg)
{
    pstHalCfg->stDispWin.u16X      = pMhalCfg->stDispWin.u16X;
    pstHalCfg->stDispWin.u16Y      = pMhalCfg->stDispWin.u16Y;
    pstHalCfg->stDispWin.u16Width  = pMhalCfg->stDispWin.u16Width;
    pstHalCfg->stDispWin.u16Height = pMhalCfg->stDispWin.u16Height;
    pstHalCfg->u16SrcHeight        = pMhalCfg->u16SrcHeight;
    pstHalCfg->u16SrcWidth         = pMhalCfg->u16SrcWidth;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Rect(%d %d %d %d) Src(%d %d)\n", __FUNCTION__, 539, pstHalCfg->stDispWin.u16X,
             pstHalCfg->stDispWin.u16Y, pstHalCfg->stDispWin.u16Width, pstHalCfg->stDispWin.u16Height,
             pstHalCfg->u16SrcWidth, pstHalCfg->u16SrcHeight);
}

void _DrvDispIfTransInputPortCropAttrToHal(MHAL_DISP_VidWinRect_t *pMhalCfg, HalDispVidWinRect_t *pstHalCfg)
{
    pstHalCfg->u16X      = pMhalCfg->u16X;
    pstHalCfg->u16Y      = pMhalCfg->u16Y;
    pstHalCfg->u16Width  = pMhalCfg->u16Width;
    pstHalCfg->u16Height = pMhalCfg->u16Height;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, crop Rect(%d %d %d %d)\n", __FUNCTION__, 553, pstHalCfg->u16X,
             pstHalCfg->u16Y, pstHalCfg->u16Width, pstHalCfg->u16Height);
}

void _DrvDispIfTransRegAccessToHal(MHAL_DISP_RegAccessConfig_t *pMhalCfg, HalDispRegAccessConfig_t *pstHalCfg)
{
    pstHalCfg->enType   = pMhalCfg->enType == E_MHAL_DISP_REG_ACCESS_CPU    ? E_HAL_DISP_REG_ACCESS_CPU
                          : pMhalCfg->enType == E_MHAL_DISP_REG_ACCESS_CMDQ ? E_HAL_DISP_REG_ACCESS_CMDQ
                                                                            : E_HAL_DISP_REG_ACCESS_NUM;
    pstHalCfg->pCmdqInf = (void *)pMhalCfg->pCmdqInf;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Access:%s, CmdqIntf:%p \n", __FUNCTION__, 566,
             PARSING_HAL_REG_ACCESS_TYPE(pstHalCfg->enType), pstHalCfg->pCmdqInf);
}

void _DrvDispIfTransRegFlipToHal(MHAL_DISP_RegFlipConfig_t *pMhalCfg, HalDispRegFlipConfig_t *pstHalCfg)
{
    pstHalCfg->bEnable  = pMhalCfg->bEnable;
    pstHalCfg->pCmdqInf = (void *)pMhalCfg->pCmdqInf;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Enable:%d, CmdqIntf:%p \n", __FUNCTION__, 576, pstHalCfg->bEnable,
             pstHalCfg->pCmdqInf);
}

void _DrvDispIfTransRegWaitDoneToHal(MHAL_DISP_RegWaitDoneConfig_t *pMhalCfg, HalDispRegWaitDoneConfig_t *pstHalCfg)
{
    pstHalCfg->u32WaitType = pMhalCfg->u32WaitType;
    pstHalCfg->pCmdqInf    = (void *)pMhalCfg->pCmdqInf;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, WaitType:%lx, CmdqIntf:%p \n", __FUNCTION__, 586, pstHalCfg->u32WaitType,
             pstHalCfg->pCmdqInf);
}

void _DrvDispIfTransPqCfgToHal(MHAL_DISP_PqConfig_t *pstMhalCfg, HalDispPqConfig_t *pstHalCfg)
{
    pstHalCfg->u32PqFlags  = pstMhalCfg->u32PqFlags;
    pstHalCfg->u32DataSize = pstMhalCfg->u32DataSize;
    pstHalCfg->pData       = pstMhalCfg->pData;
    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, PqFlag=%lx, Size=%ld, pData=%p \n", __FUNCTION__, 596, pstHalCfg->u32PqFlags,
             pstHalCfg->u32DataSize, pstHalCfg->pData);
}

inline void _DrvDispIfTransDmaBindToHal(MHAL_DISP_DmaBindConfig_t *pstMhalCfg, HalDispDmaBindConfig_t *pstHalCfg)
{
    pstHalCfg->pSrcDevCtx  = pstMhalCfg->pSrcDevCtx;
    pstHalCfg->pDestDevCtx = pstMhalCfg->pDestDevCtx;
}

void _DrvDispIfTransDmaAttrToHal(MHAL_DISP_DmaAttrConfig_t *pstMhalCfg, HalDispDmaAttrConfig_t *pstHalCfg)
{
    pstHalCfg->stInputCfg.eType =
        pstMhalCfg->stInputCfg.eType == E_MHAL_DISP_DMA_INPUT_DEVICE_FRONT  ? E_HAL_DISP_DMA_INPUT_DEVICE_FRONT
        : pstMhalCfg->stInputCfg.eType == E_MHAL_DISP_DMA_INPUT_DEVICE_BACK ? E_HAL_DISP_DMA_INPUT_DEVICE_BACK
                                                                            : E_HAL_DISP_DMA_INPUT_NUM;

    pstHalCfg->stInputCfg.ePixelFormat  = __DrvDispIfTransDmaPixelFmtToHal(pstMhalCfg->stInputCfg.ePixelFormat);
    pstHalCfg->stInputCfg.eCompressMode = __DrvDispIfTransCompressToHal(pstMhalCfg->stInputCfg.eCompressMode);

    pstHalCfg->stInputCfg.u16Width  = pstMhalCfg->stInputCfg.u16Width;
    pstHalCfg->stInputCfg.u16Height = pstMhalCfg->stInputCfg.u16Height;

    pstHalCfg->stOutputCfg.eAccessType =
        pstMhalCfg->stOutputCfg.eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_EMI   ? E_HAL_DISP_DMA_ACCESS_TYPE_EMI
        : pstMhalCfg->stOutputCfg.eAccessType == E_MHAL_DISP_DMA_ACCESS_TYPE_IMI ? E_HAL_DISP_DMA_ACCESS_TYPE_IMI
                                                                                 : E_HAL_DISP_DMA_ACCESS_TYPE_NUM;
    pstHalCfg->stOutputCfg.eMode =
        pstMhalCfg->stOutputCfg.eMode == E_MHAL_DISP_DMA_OUTPUT_MODE_FRAME  ? E_HAL_DISP_DMA_OUTPUT_MODE_FRAME
        : pstMhalCfg->stOutputCfg.eMode == E_MHAL_DISP_DMA_OUTPUT_MODE_RING ? E_HAL_DISP_DMA_OUTPUT_MODE_RING
                                                                            : E_HAL_DISP_DMA_OUTPUT_MODE_NUM;

    pstHalCfg->stOutputCfg.ePixelFormat  = __DrvDispIfTransDmaPixelFmtToHal(pstMhalCfg->stOutputCfg.ePixelFormat);
    pstHalCfg->stOutputCfg.eCompressMode = __DrvDispIfTransCompressToHal(pstMhalCfg->stOutputCfg.eCompressMode);

    pstHalCfg->stOutputCfg.u16Width  = pstMhalCfg->stOutputCfg.u16Width;
    pstHalCfg->stOutputCfg.u16Height = pstMhalCfg->stOutputCfg.u16Height;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, IN: Type:%s, PixFmt%s, Compress%s, Size(%d %d)\n", __FUNCTION__, 638,
             PARSING_HAL_DMA_INPUT_TYPE(pstHalCfg->stInputCfg.eType),
             PARSING_HAL_DMA_PIXEL_FMT(pstHalCfg->stInputCfg.ePixelFormat),
             PARSING_HAL_COMPRESS_MD(pstHalCfg->stInputCfg.eCompressMode), pstHalCfg->stInputCfg.u16Width,
             pstHalCfg->stInputCfg.u16Height);

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, OUT:Access:%s, Mode:%s, PixFmt:%s, Compress:%s, Width:%d, Heigh:%d\n",
             __FUNCTION__, 645, PARSING_HAL_DMA_ACCESS_TYPE(pstHalCfg->stOutputCfg.eAccessType),
             PARSING_HAL_DMA_OUTPUT_MODE(pstHalCfg->stOutputCfg.eMode),
             PARSING_HAL_DMA_PIXEL_FMT(pstHalCfg->stOutputCfg.ePixelFormat),
             PARSING_HAL_COMPRESS_MD(pstHalCfg->stOutputCfg.eCompressMode), pstHalCfg->stOutputCfg.u16Width,
             pstHalCfg->stOutputCfg.u16Height);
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

    DISP_DBG(DISP_DBG_LEVEL_DRV,
             "%s %d, PhyAddr(%llx %llx %llx), Stride(%ld %ld %ld), RingBufHeight:%d, RingStartLine:%d FrameIdx:%d\n",
             __FUNCTION__, 670, pstHalCfg->u64PhyAddr[0], pstHalCfg->u64PhyAddr[1], pstHalCfg->u64PhyAddr[2],
             pstHalCfg->u32Stride[0], pstHalCfg->u32Stride[1], pstHalCfg->u32Stride[2], pstHalCfg->u16RingBuffHeight,
             pstHalCfg->u16RingStartLine, pstHalCfg->u16FrameIdx);
}

void _DrvDispIfTransDeviceConfigToHal(MHAL_DISP_DeviceConfig_t *pMhalCfg, HalDispInternalConfig_t *pstHalCfg)
{
    pstHalCfg->eType        = (HalDispInternalConfigType_e)pMhalCfg->eType;
    pstHalCfg->bBootlogoEn  = pMhalCfg->bBootlogoEn;
    pstHalCfg->u8ColorId    = pMhalCfg->u8ColorId;
    pstHalCfg->u8GopBlendId = pMhalCfg->u8GopBlendId;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Type:%x, Bootlogo:%d, ColorId:%d GopBlendId:%d\n", __FUNCTION__, 686,
             pstHalCfg->eType, pstHalCfg->bBootlogoEn, pstHalCfg->u8ColorId, pstHalCfg->u8GopBlendId);
}

void _DrvDispIfTransDeviceConfigToMHal(MHAL_DISP_DeviceConfig_t *pMhalCfg, HalDispInternalConfig_t *pstHalCfg)
{
    pMhalCfg->eType        = (MHAL_DISP_DeviceConfigType_e)pstHalCfg->eType;
    pMhalCfg->bBootlogoEn  = pstHalCfg->bBootlogoEn;
    pMhalCfg->u8ColorId    = pstHalCfg->u8ColorId;
    pMhalCfg->u8GopBlendId = pstHalCfg->u8GopBlendId;

    DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, Type:%x, Bootlogo:%d, ColorId:%d GopBlendId:%d\n", __FUNCTION__, 698,
             pstHalCfg->eType, pstHalCfg->bBootlogoEn, pstHalCfg->u8ColorId, pstHalCfg->u8GopBlendId);
}

unsigned char _DrvDispIfSetClkOn(void *pCtx)
{
    unsigned char      bRet               = 1;
    long unsigned int *pu32ClkDefaultRate = NULL;
    unsigned char *    pbClkDefaultEn     = NULL;
    long unsigned int *pu32ClkCurRate     = NULL;
    unsigned char *    pbClkCurEn         = NULL;
    unsigned char      i;

    if (HAL_DISP_CLK_NUM)
    {
        pu32ClkDefaultRate = DrvDispOsMemAlloc(sizeof(long unsigned int) * HAL_DISP_CLK_NUM);
        pbClkDefaultEn     = DrvDispOsMemAlloc(sizeof(unsigned char) * HAL_DISP_CLK_NUM);

        pu32ClkCurRate = DrvDispOsMemAlloc(sizeof(long unsigned int) * HAL_DISP_CLK_NUM);
        pbClkCurEn     = DrvDispOsMemAlloc(sizeof(unsigned char) * HAL_DISP_CLK_NUM);

        if (pu32ClkDefaultRate == NULL || pbClkDefaultEn == NULL || pu32ClkCurRate == NULL || pbClkCurEn == NULL)
        {
            bRet = 0;
            DISP_ERR("%s %s, Allocate Memory Fail\n", __FUNCTION__, 725);
        }
        else
        {
            for (i = 0; i < HAL_DISP_CLK_NUM; i++)
            {
                pbClkDefaultEn[i]     = HAL_DISP_CLK_GET_ON_SETTING(i);
                pu32ClkDefaultRate[i] = HAL_DISP_CLK_GET_RATE_ON_SETTING(i);
            }
            DrvDispIfGetClk(pCtx, pbClkCurEn, pu32ClkCurRate, HAL_DISP_CLK_NUM);

            if (DrvDispOsSetClkOn(pbClkCurEn, pu32ClkDefaultRate, HAL_DISP_CLK_NUM) == 0)
            {
                if (DrvDispIfSetClk(pCtx, pbClkDefaultEn, pu32ClkDefaultRate, HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR("%s %d:: SetClk Fail\n", __FUNCTION__, 740);
                    bRet = 0;
                }
                else
                {
                    bRet = 1;
                }
            }
            else
            {
                bRet = 1;
            }
        }
    }

    if (pu32ClkDefaultRate)
    {
        DrvDispOsMemRelease(pu32ClkDefaultRate);
    }
    if (pu32ClkCurRate)
    {
        DrvDispOsMemRelease(pu32ClkCurRate);
    }

    if (pbClkDefaultEn)
    {
        DrvDispOsMemRelease(pbClkDefaultEn);
    }

    if (pbClkCurEn)
    {
        DrvDispOsMemRelease(pbClkCurEn);
    }

    return bRet;
}

unsigned char _DrvDispIfSetClkOff(void *pCtx)
{
    unsigned char      bRet               = 1;
    long unsigned int *pu32ClkDefaultRate = NULL;
    unsigned char *    pbClkDefaultEn     = NULL;
    long unsigned int *pu32ClkCurRate     = NULL;
    unsigned char *    pbClkCurEn         = NULL;
    unsigned char      i;

    if (HAL_DISP_CLK_NUM)
    {
        pu32ClkDefaultRate = DrvDispOsMemAlloc(sizeof(long unsigned int) * HAL_DISP_CLK_NUM);
        pbClkDefaultEn     = DrvDispOsMemAlloc(sizeof(unsigned char) * HAL_DISP_CLK_NUM);

        pu32ClkCurRate = DrvDispOsMemAlloc(sizeof(long unsigned int) * HAL_DISP_CLK_NUM);
        pbClkCurEn     = DrvDispOsMemAlloc(sizeof(unsigned char) * HAL_DISP_CLK_NUM);

        if (pu32ClkDefaultRate == NULL || pbClkDefaultEn == NULL || pu32ClkCurRate == NULL || pbClkCurEn == NULL)
        {
            bRet = 0;
            DISP_ERR("%s %s, Allocate Memory Fail\n", __FUNCTION__, 798);
        }
        else
        {
            for (i = 0; i < HAL_DISP_CLK_NUM; i++)
            {
                pbClkDefaultEn[i]     = HAL_DISP_CLK_GET_OFF_SETTING(i);
                pu32ClkDefaultRate[i] = HAL_DISP_CLK_GET_RATE_OFF_SETTING(i);
            }
            DrvDispIfGetClk(pCtx, pbClkCurEn, pu32ClkCurRate, HAL_DISP_CLK_NUM);

            if (DrvDispOsSetClkOff(pbClkCurEn, pu32ClkDefaultRate, HAL_DISP_CLK_NUM) == 0)
            {
                if (DrvDispIfSetClk(pCtx, pbClkDefaultEn, pu32ClkDefaultRate, HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR("%s %d:: SetClk Fail\n", __FUNCTION__, 813);
                    bRet = 0;
                }
                else
                {
                    bRet = 1;
                }
            }
            else
            {
                bRet = 1;
            }
        }
    }

    if (pu32ClkDefaultRate)
    {
        DrvDispOsMemRelease(pu32ClkDefaultRate);
    }
    if (pu32ClkCurRate)
    {
        DrvDispOsMemRelease(pu32ClkCurRate);
    }

    if (pbClkDefaultEn)
    {
        DrvDispOsMemRelease(pbClkDefaultEn);
    }

    if (pbClkCurEn)
    {
        DrvDispOsMemRelease(pbClkCurEn);
    }

    return bRet;
}

unsigned char _DrvDispIfExecuteQueryWithoutCtx(HalDispQueryConfig_t *pstQueryCfg)
{
    unsigned char      bRet = 1;
    DrvDispCtxConfig_t stFakeDispCtxCfg;

    if (HalDispIfQuery(&stFakeDispCtxCfg, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(&stFakeDispCtxCfg, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_IMPLICIT_ERR)
        {
            bRet = 0;
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Query:%s, Ret:%s\n", __FUNCTION__, 872,
                     PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
                     PARSING_HAL_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Query Fail\n", __FUNCTION__, 881);
    }
    return bRet;
}

inline unsigned char _DrvDispIfExecuteQuery(void *pCtx, HalDispQueryConfig_t *pstQueryCfg)
{
    unsigned char bRet = 1;

    if (HalDispIfQuery(pCtx, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_QUERY_RET_IMPLICIT_ERR)
        {
            bRet = 0;
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Query:%s, Ret:%s\n", __FUNCTION__, 907,
                     PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
                     PARSING_HAL_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Query Fail\n", __FUNCTION__, 916);
    }
    return bRet;
}

inline unsigned char DrvDispIfGetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate,
                                     long unsigned int u32ClkNum)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispClkConfig_t   stHalClkCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    memset(&stHalClkCfg, 0, sizeof(HalDispClkConfig_t));
    stHalClkCfg.u32Num = u32ClkNum;

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CLK_GET;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(stHalClkCfg);
    stQueryCfg.stInCfg.pInCfg      = &stHalClkCfg;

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
        DISP_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 952);
    }
    return bRet;
}

inline unsigned char DrvDispIfSetClk(void *pDevCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate,
                                     long unsigned int u32ClkNum)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispClkConfig_t   stHalClkCfg;

    if (sizeof(stHalClkCfg.u32Rate) != sizeof(long unsigned int) * u32ClkNum
        || sizeof(stHalClkCfg.bEn) != sizeof(unsigned char) * u32ClkNum)
    {
        bRet = 0;
        DISP_ERR("%s %d, Clk Num is not correct: Rate:%d != %ld, En:%d != %ld", __FUNCTION__, 967,
                 sizeof(stHalClkCfg.u32Rate), sizeof(long unsigned int) * u32ClkNum, sizeof(stHalClkCfg.bEn),
                 sizeof(unsigned char) * u32ClkNum);
    }
    else
    {
        HalDispIfInit();

        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CLK_SET;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispClkConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalClkCfg;

        stHalClkCfg.u32Num = u32ClkNum;
        memcpy(stHalClkCfg.u32Rate, pu32ClkRate, sizeof(long unsigned int) * u32ClkNum);
        memcpy(stHalClkCfg.bEn, pbEn, sizeof(unsigned char) * u32ClkNum);

        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

unsigned char DrvDispIfInitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, unsigned char u8Size)
{
    unsigned char                i;
    unsigned char                bRet = 1;
    long unsigned int            u32Mod, u32HttVtt, u32DClkhz;
    long unsigned int            u32Tmp;
    short unsigned int           u16FrontPorch;
    HalDispDeviceTimingConfig_t *pstDevTiming  = NULL;
    DrvDispIfTimingData_t *      pstTimingData = NULL;

    if (u8Size > E_HAL_DISP_OUTPUT_MAX)
    {
        bRet = 0;
        DISP_ERR("%s %d, The size (%d) is bigger than %d\n", __FUNCTION__, 1005, u8Size, E_HAL_DISP_OUTPUT_MAX);
    }
    else
    {
        DISP_DBG(DISP_DBG_LEVEL_DRV, "%s %d, u8Size:%d\n", __FUNCTION__, 1009, u8Size);

        if (gstDispDevTimingCfg.pstData)
        {
            DrvDispOsMemRelease(gstDispDevTimingCfg.pstData);
            gstDispDevTimingCfg.pstData     = NULL;
            gstDispDevTimingCfg.u32DataSize = 0;
        }

        gstDispDevTimingCfg.pstData     = DrvDispOsMemAlloc(sizeof(DrvDispIfTimingData_t) * u8Size);
        gstDispDevTimingCfg.u32DataSize = u8Size;

        if (gstDispDevTimingCfg.pstData == NULL)
        {
            bRet = 0;
            DISP_ERR("%s %d, Allocate Memory Fail\n", __FUNCTION__, 1024);
        }
        else
        {
            for (i = 0; i < u8Size; i++)
            {
                pstTimingData                  = &gstDispDevTimingCfg.pstData[i];
                pstTimingData->bValid          = pstPanelConfig[i].bValid;
                pstTimingData->enDevTimingType = __DrvDispIfTransDevTimingTypeToHal(pstPanelConfig[i].eTiming);

                pstDevTiming                    = &pstTimingData->stDevTiming;
                pstDevTiming->u16HsyncWidth     = pstPanelConfig[i].stPanelAttr.m_ucPanelHSyncWidth;
                pstDevTiming->u16HsyncBackPorch = pstPanelConfig[i].stPanelAttr.m_ucPanelHSyncBackPorch;
                pstDevTiming->u16Hstart         = pstPanelConfig[i].stPanelAttr.m_wPanelHStart;
                pstDevTiming->u16Hactive        = pstPanelConfig[i].stPanelAttr.m_wPanelWidth;
                pstDevTiming->u16Htotal         = pstPanelConfig[i].stPanelAttr.m_wPanelHTotal;

                pstDevTiming->u16VsyncWidth     = pstPanelConfig[i].stPanelAttr.m_ucPanelVSyncWidth;
                pstDevTiming->u16VsyncBackPorch = pstPanelConfig[i].stPanelAttr.m_ucPanelVBackPorch;
                pstDevTiming->u16Vstart         = pstPanelConfig[i].stPanelAttr.m_wPanelVStart;
                pstDevTiming->u16Vactive        = pstPanelConfig[i].stPanelAttr.m_wPanelHeight;
                pstDevTiming->u16Vtotal         = pstPanelConfig[i].stPanelAttr.m_wPanelVTotal;

                u32HttVtt = ((long unsigned int)pstPanelConfig[i].stPanelAttr.m_wPanelHTotal
                             * (long unsigned int)pstPanelConfig[i].stPanelAttr.m_wPanelVTotal);
                u32DClkhz = pstPanelConfig[i].stPanelAttr.m_dwPanelDCLK;
                u32Mod    = u32DClkhz % u32HttVtt;

                if (u32Mod > (u32HttVtt / 2))
                {
                    pstDevTiming->u16Fps = (u32DClkhz + u32HttVtt - 1) / u32HttVtt;
                }
                else
                {
                    pstDevTiming->u16Fps = u32DClkhz / u32HttVtt;
                }

                pstDevTiming->u16SscSpan = pstPanelConfig[i].stPanelAttr.m_wSpreadSpectrumSpan;
                pstDevTiming->u16SscStep = pstPanelConfig[i].stPanelAttr.m_wSpreadSpectrumStep;

                u32Tmp        = 1000000UL / (long unsigned int)pstDevTiming->u16Fps;
                u16FrontPorch = (pstDevTiming->u16Vtotal - pstDevTiming->u16VsyncWidth - pstDevTiming->u16VsyncBackPorch
                                 - pstDevTiming->u16Vactive);
                pstDevTiming->u32VSyncPeriod =
                    u32Tmp * (long unsigned int)pstDevTiming->u16VsyncWidth / (long unsigned int)pstDevTiming->u16Vtotal;
                pstDevTiming->u32VBackPorchPeriod = u32Tmp * (long unsigned int)pstDevTiming->u16VsyncBackPorch
                                                    / (long unsigned int)pstDevTiming->u16Vtotal;
                pstDevTiming->u32VActivePeriod =
                    u32Tmp * (long unsigned int)pstDevTiming->u16Vactive / (long unsigned int)pstDevTiming->u16Vtotal;
                pstDevTiming->u32VFrontPorchPeriod =
                    u32Tmp * (long unsigned int)u16FrontPorch / (long unsigned int)pstDevTiming->u16Vtotal;
            }
        }
    }
    return bRet;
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

unsigned char DrvDispIfSetCmdqInterfaceConfig(long unsigned int u32DevId, MHAL_DISP_CmdqInfConfig_t *pstCmdqInfCfg)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispCmdqInfConfig_t stHalCmdqIfCfg;
    DrvDispCtxConfig_t     stDispCtxCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CMDQINF;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispCmdqInfConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalCmdqIfCfg;

    stHalCmdqIfCfg.pCmdqInf = pstCmdqInfCfg->pCmdqInf;
    stHalCmdqIfCfg.u32DevId = u32DevId;

    bRet = _DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

unsigned char DrvDispIfDeviceCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, long unsigned int u32DeviceId, void **pDevCtx)
{
    unsigned char           bRet = 1;
    DrvDispCtxAllocConfig_t stCtxAllocCfg;
    HalDispQueryConfig_t    stQueryCfg;
    DrvDispCtxConfig_t *    pstDispCtx = NULL;

    DrvDispCtxInit();

    stCtxAllocCfg.enType             = E_DISP_CTX_TYPE_DEVICE;
    stCtxAllocCfg.u32Id              = u32DeviceId;
    stCtxAllocCfg.pstBindCtx         = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = (pDispCtxMemAlloc)pstAlloc->alloc;
    stCtxAllocCfg.stMemAllcCfg.free  = (pDispCtxMemFree)pstAlloc->free;

    if (DrvDispCtxAllocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        bRet     = 0;
        *pDevCtx = NULL;
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 1192);
    }
    else
    {
        *pDevCtx = (void *)pstDispCtx;

        if (_DrvDispIfSetClkOn((void *)pstDispCtx))
        {
            memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_INIT;
            stQueryCfg.stInCfg.pInCfg      = NULL;
            stQueryCfg.stInCfg.u32CfgSize  = 0;

            if (_DrvDispIfExecuteQuery(pstDispCtx, &stQueryCfg))
            {
                DrvDispCtxSetCurCtx(pstDispCtx, u32DeviceId);
                DrvDispIrqCreateInternalIsr((void *)pstDispCtx);
            }
            else
            {
                DISP_ERR("%s %d:: Device Init Fail\n", __FUNCTION__, 1212);
                bRet = 0;
            }
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Set Clk On Fail\n", __FUNCTION__, 1219);
        }
    }

    return bRet;
}

unsigned char DrvDispIfDeviceDestroyInstance(void *pDevCtx)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    DrvDispCtxConfig_t * pstDispCtx = (DrvDispCtxConfig_t *)pDevCtx;

    if (DrvDispCtxSetCurCtx(pstDispCtx, pstDispCtx->u32Idx) == 0)
    {
        bRet = 0;
    }
    else
    {
        if (DrvDispIrqDestroyInternalIsr((void *)pstDispCtx))
        {
            memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_DEINIT;
            stQueryCfg.stInCfg.pInCfg      = NULL;
            stQueryCfg.stInCfg.u32CfgSize  = 0;

            if (_DrvDispIfExecuteQuery(pstDispCtx, &stQueryCfg))
            {
                if (_DrvDispIfSetClkOff(pDevCtx))
                {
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
                        DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 1259);
                    }
                }
                else
                {
                    bRet = 0;
                    DISP_ERR("%s %d, Set Clk Off Fail\n", __FUNCTION__, 1265);
                }
            }
            else
            {
                bRet = 0;
                DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 1271);
            }
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Desstory Inter Irq Fail\n", __FUNCTION__, 1277);
        }
    }
    return bRet;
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

unsigned char DrvDispIfDeviceGetHdmiParam(void *pDevCtx, MHAL_DISP_HdmiParam_t *pstHdmiInfo)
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
        memset(&stHalHdmiParam, 0, sizeof(HalDispHdmiParam_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispHdmiParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalHdmiParam;

        if (_DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DrvDispIfTransDeviceHdmiParamToMhal(pstHdmiInfo, &stHalHdmiParam);
        }
        else
        {
            bRet = 0;
        }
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

unsigned char DrvDispIfDeviceGetLcdParam(void *pDevCtx, MHAL_DISP_LcdParam_t *pstLcdInfo)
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
        memset(&stHalLcdParam, 0, sizeof(HalDispLcdParam_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_LCD_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispLcdParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalLcdParam;

        if (_DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DrvDispIfTransDeviceLcdParamToMhal(pstLcdInfo, &stHalLcdParam);
        }
        else
        {
            bRet = 0;
        }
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

unsigned char DrvDispIfDeviceGetVgaParam(void *pDevCtx, MHAL_DISP_VgaParam_t *pstVgaInfo)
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
        memset(&stHalVgaParam, 0, sizeof(HalDispVgaParam_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DEVICE_VGA_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispVgaParam_t);
        stQueryCfg.stInCfg.pInCfg      = (void *)&stHalVgaParam;

        if (_DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DrvDispIfTransDeviceVgaParamToMhal(pstVgaInfo, &stHalVgaParam);
        }
        else
        {
            bRet = 0;
        }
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
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;
    HalDispPqConfig_t    stPqCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_SET;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispPqConfig_t);
    stQueryCfg.stInCfg.pInCfg      = (void *)&stPqCfg;

    _DrvDispIfTransPqCfgToHal(pstPqCfg, &stPqCfg);

    if (pDevCtx == NULL
        && (stPqCfg.u32PqFlags == E_MHAL_DISP_PQ_FLAG_LOAD_BIN || stPqCfg.u32PqFlags == E_MHAL_DISP_PQ_FLAG_SET_SRC_ID))
    {
        HalDispIfInit();
        bRet = _DrvDispIfExecuteQueryWithoutCtx(&stQueryCfg);
    }
    else
    {
        bRet = _DrvDispIfExecuteQuery(pDevCtx, &stQueryCfg);
    }

    return bRet;
}

unsigned char DrvDispIfDeviceGetHwCount(long unsigned int *pu32Count)
{
    unsigned char         bRet = 1;
    HalDispQueryConfig_t  stQueryCfg;
    HalDispHwInfoConfig_t stHalHwInfoCfg;
    DrvDispCtxConfig_t    stDispCtxCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispHwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalHwInfoCfg;

    memset(&stHalHwInfoCfg, 0, sizeof(HalDispHwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_HW_INFO_DEVICE;

    if (_DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet       = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet       = 0;
    }
    return bRet;
}

unsigned char DrvDispIfSetDeviceConfig(long unsigned int u32DevId, MHAL_DISP_DeviceConfig_t *pstDevCfg)
{
    HalDispQueryConfig_t    stQueryCfg;
    HalDispInternalConfig_t stInterCfg;
    DrvDispCtxConfig_t      stDispCtxCfg;
    unsigned char           bRet;

    HalDispIfInit();

    memset(&stInterCfg, 0, sizeof(HalDispInternalConfig_t));
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INTERCFG_SET;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispInternalConfig_t);
    stQueryCfg.stInCfg.pInCfg      = (void *)&stInterCfg;

    stDispCtxCfg.u32Idx        = u32DevId;
    stDispCtxCfg.enCtxType     = E_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.pstCtxContain = NULL;
    _DrvDispIfTransDeviceConfigToHal(pstDevCfg, &stInterCfg);

    bRet = _DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

unsigned char DrvDispIfGetDeviceConfig(long unsigned int u32DevId, MHAL_DISP_DeviceConfig_t *pstDevCfg)
{
    HalDispQueryConfig_t    stQueryCfg;
    HalDispInternalConfig_t stInterCfg;
    DrvDispCtxConfig_t      stDispCtxCfg;
    unsigned char           bRet = 1;

    HalDispIfInit();

    memset(&stInterCfg, 0, sizeof(HalDispInternalConfig_t));
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INTERCFG_GET;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispInternalConfig_t);
    stQueryCfg.stInCfg.pInCfg      = (void *)&stInterCfg;

    stDispCtxCfg.u32Idx        = u32DevId;
    stDispCtxCfg.enCtxType     = E_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.pstCtxContain = NULL;

    if (_DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        _DrvDispIfTransDeviceConfigToMHal(pstDevCfg, &stInterCfg);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d Get Config Fail\n", __FUNCTION__, 1886);
    }
    return bRet;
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
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 1912);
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
        DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 1943);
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

unsigned char DrvDispIfVideoLayerGetHwCount(long unsigned int *pu32Count)
{
    unsigned char         bRet = 1;
    HalDispQueryConfig_t  stQueryCfg;
    HalDispHwInfoConfig_t stHalHwInfoCfg;
    DrvDispCtxConfig_t    stDispCtxCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispHwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalHwInfoCfg;

    memset(&stHalHwInfoCfg, 0, sizeof(HalDispHwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_HW_INFO_VIDEOLAYER;

    if (_DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet       = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet       = 0;
    }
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
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 2133);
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
        DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 2165);
    }

    return bRet;
}

unsigned char DrvDispIfInputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg)
{
    unsigned char            bRet = 1;
    HalDispQueryConfig_t     stQueryCfg;
    HalDispInputPortRotate_t stRotate;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_ROTATE;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispInputPortRotate_t);
    stQueryCfg.stInCfg.pInCfg      = &stRotate;

    _DrvDispIfTransInputPortRotateToHal(pstRotateCfg, &stRotate);

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

    return bRet;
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

unsigned char DrvDispIfInputPortGetHwCount(long unsigned int u32VidLayerId, long unsigned int *pu32Count)
{
    unsigned char         bRet = 1;
    HalDispQueryConfig_t  stQueryCfg;
    HalDispHwInfoConfig_t stHalHwInfoCfg;
    DrvDispCtxConfig_t    stDispCtxCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispHwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalHwInfoCfg;

    memset(&stHalHwInfoCfg, 0, sizeof(HalDispHwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_HW_INFO_INPUTPORT;
    stHalHwInfoCfg.u32Id = u32VidLayerId;

    if (_DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet       = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet       = 0;
    }
    return bRet;
}

unsigned char DrvDispIfInputPortSetImiAddr(void *pInputPortCtx, long unsigned int u32ImiAddr)
{
    unsigned char        bRet = 1;
    HalDispQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_INPUTPORT_IMIADDR;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(long unsigned int);
    stQueryCfg.stInCfg.pInCfg      = &u32ImiAddr;

    bRet = _DrvDispIfExecuteQuery(pInputPortCtx, &stQueryCfg);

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
        DISP_ERR("%s %d, CreateInstance Fail\n", __FUNCTION__, 2414);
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
            {
                DrvDispCtxDeInit();
            }
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, DestroyInstance Fail\n", __FUNCTION__, 2454);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Dma DeInit Fail\n", __FUNCTION__, 2460);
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

unsigned char DrvDispIfClkOn(void)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispClkInitConfig_t stHalClkInitCfg;
    DrvDispCtxConfig_t     stDispCtxCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CLK_INIT;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispClkInitConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalClkInitCfg;

    stHalClkInitCfg.bEn = 1;

    bRet = _DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

unsigned char DrvDispIfClkOff(void)
{
    unsigned char          bRet = 1;
    HalDispQueryConfig_t   stQueryCfg;
    HalDispClkInitConfig_t stHalClkInitCfg;
    DrvDispCtxConfig_t     stDispCtxCfg;

    HalDispIfInit();

    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_CLK_INIT;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalDispClkInitConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalClkInitCfg;

    stHalClkInitCfg.bEn = 0;

    bRet = _DrvDispIfExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}
