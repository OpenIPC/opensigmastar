#ifndef _MHAL_CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_CTX_H_
#define _MHAL_CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_CTX_H_

#include "../../../hal/infinity6b0/pub/hal_disp.h"
#include "../../../hal/pub/hal_disp_st.h"

typedef enum
{
    E_DISP_CTX_TYPE_DEVICE = 0,
    E_DISP_CTX_TYPE_VIDLAYER = 1,
    E_DISP_CTX_TYPE_INPUTPORT = 2,
    E_DISP_CTX_TYPE_DMA = 3,
    E_DISP_CTX_TYPE_MAX = 4,
} DrvDispCtxType_e;

typedef long int (*pDispCtxMemAlloc)(unsigned char *, long unsigned int, long long unsigned int *);

typedef long int (*pDispCtxMemFree)(long long unsigned int);

typedef struct
{
    pDispCtxMemAlloc alloc;
    pDispCtxMemFree free;
} DrvDispCtxMemAllocConfig_t;

typedef struct
{
    unsigned char bUsed;
    long unsigned int u32PortId;
    unsigned char bEnable;
    unsigned char bDisplay;
    unsigned char bBeginEnd;
    HalDispVideoFrameData_t stFrameData;
    HalDispInputPortAttr_t stAttr;
    HalDispVidWinRect_t stCrop;
    HalDispInputPortRotate_t stRot;
    HalDispRingBuffAttr_t stRingBuffAttr;
    void *pstVidLayerContain;
    short unsigned int u16FlipFrontPorchCnt;
} DrvDispCtxInputPortContain_t;

typedef struct
{
    long unsigned int u32VidLayerId;
    void *pstDevCtx;
    unsigned char bEnable;
    HalDispVideoLayerAttr_t stAttr;
    HalDispVideoLayerCompressAttr_t stCompress;
    long unsigned int u32Priority;
    DrvDispCtxInputPortContain_t *pstInputPortContain[1];
} DrvDispCtxVideoLayerContain_t;

typedef struct
{
    long unsigned int u32DmaId;
    HalDispDmaInputConfig_t stInputCfg;
    HalDispDmaOutputConfig_t stOutputCfg;
    HalDispDmaBufferAttrConfig_t stBufferAttrCfg;
    void *pSrcDevContain;
    void *pDestDevContain;
} DrvDispCtxDmaContain_t;

typedef struct
{
    long unsigned int u32DevId;
    unsigned char bEnable;
    long unsigned int u32BgColor;
    long unsigned int u32BindVideoLayerNum;
    long unsigned int u32Interface;
    HalDispDeviceTimingConfig_t stDevTimingCfg;
    HalDispCvbsParam_t stCvbsParam;
    HalDispHdmiParam_t stHdmiParam;
    HalDispVgaParam_t stVgaParam;
    HalDispLcdParam_t stLcdParam;
    HalDispGammaParam_t stGammaParam;
    HalDispColorTemp_t stColorTemp;
    HalDispTimeZoneConfig_t stTimeZoeCfg;
    DrvDispCtxVideoLayerContain_t *pstVidLayeCtx[1];
    DrvDispCtxDmaContain_t *pstDmaContain[0];
    void *pstDevAttachSrc;
} DrvDispCtxDeviceContain_t;

typedef struct
{
    unsigned char bDevUsed[1];
    unsigned char bVidLayerUsed[1];
    unsigned char bInputPortUsed[1];
    unsigned char bDmaUsed[0];
    DrvDispCtxDeviceContain_t *pstDevContain[1];
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain[1];
    DrvDispCtxInputPortContain_t *pstInputPortContain[1];
    DrvDispCtxDmaContain_t *pstDmaContain[0];
    DrvDispCtxMemAllocConfig_t stMemAllcCfg;
    HalDispHwContain_t *pstHalHwContain;
} DrvDispCtxContain_t;

typedef struct
{
    DrvDispCtxType_e enCtxType;
    long unsigned int u32Idx;
    DrvDispCtxContain_t *pstCtxContain;
} DrvDispCtxConfig_t;

typedef struct
{
    DrvDispCtxType_e enType;
    long unsigned int u32Id;
    DrvDispCtxConfig_t *pstBindCtx;
    DrvDispCtxMemAllocConfig_t stMemAllcCfg;
} DrvDispCtxAllocConfig_t;

unsigned char DrvDispCtxInit(void);

unsigned char DrvDispCtxDeInit(void);

unsigned char DrvDispCtxAllocate(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx);

unsigned char DrvDispCtxFree(DrvDispCtxConfig_t *pCtx);

unsigned char DrvDispCtxIsAllFree(void);

unsigned char DrvDispCtxSetCurCtx(DrvDispCtxConfig_t *pCtx, long unsigned int u32Idx);

unsigned char DrvDispCtxGetCurCtx(DrvDispCtxType_e enCtxType, long unsigned int u32Idx, DrvDispCtxConfig_t **pCtx);

#endif
