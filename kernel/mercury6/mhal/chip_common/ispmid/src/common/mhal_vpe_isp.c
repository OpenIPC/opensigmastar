#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../pub/mhal_vpe_isp.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../../ispalgo/hal/mercury6/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../pub/libcamera_io.h"
typedef struct
{
    MHAL_ISP_DEV nDevId;
    MS_U32 uCropX;
    MS_U32 uCropY;
    MS_U32 uImgW;
    MS_U32 uImgH;
    MHalIspTopInputMode_e eMode;
    MHalPixelFormat_e ePixelFmt;
    MHalDataPrecision_e eDataPrecision;
    MHalIspAllocPhyMem_t MemAlloc;
    MHalHDRType_e eHDRMode;
    MS_U32 uIspCh;
    MS_U32 u3DNRLevel;
    MHalVpeIspRotationType_e eRotationType;
    MhalVpeIspSensorEarlyInitParam_t tIspSnrEarlyInitParam;
    MS_U32 uSensorBindID;
    MS_U32 uWdmaBindID;
    MS_U8 u8ForceIspSclAckEnable;
    MS_U32 u32IsDmaFbcEnable;
    MS_U32 nHdrBufAddrByMI;
    MS_U32 nEnIspHdrIMI;
    MS_U32 nChGroupID;
    MS_U32 nChSync3AType;
} MHalVpeCtx_t;

MS_BOOL MHalVpeCreateIspInstance(const MHalIspAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);
MS_BOOL MHalVpeDestroyIspInstance(void *pCtx);
CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalIspTopInputMode_e eMode, MS_U32 u32DmaFbcEn);
CameraBayerID_e _MHalVpeIspPixelFormatToBayerID(MHalPixelFormat_e eFmt);
CameraYuvOrder_e _MHalVpeIspPixelFormatToYuvOrder(MHalPixelFormat_e eFmt);
inline MS_BOOL _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
inline MS_BOOL _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspDbgLevel(void *p);
MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);
MS_BOOL MHalVpeIspGetIrqNum(MHAL_ISP_DEV DevId, unsigned int *piIrqNum);
MS_BOOL MHalVpeIspEnableIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable);
MS_BOOL MHalVpeIspClearIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);
MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);
inline MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg);
MS_BOOL _MHalIspInit(void *pCtx, MHalIspTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, MS_U32 nWidth, MS_U32 nHeight);
MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);
void MHalVpeIspInputClose(void *pCtx);
MS_BOOL MHalVpeIspConfigAckTie1(void *pCtx, MS_BOOL bEn);
MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap);
MS_U64 _MHalVpeIspGetSystemTimeStamp(void);
MS_BOOL MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer);
MS_S32 MHalIspApiSet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_S32 MHalIspApiGet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);
MS_BOOL MHalVpeIspInit(void);
MS_BOOL MHalVpeIspDeInit(void);

MS_BOOL gbIspDbgLevel;

static DrvIspInitType_e gVpeIspInit;

void *gpVpeIoBase;

CamOsMutex_t g_MhalIspMutexLock;
unsigned int g_nIsMhalIspMutexInitedCounter;

#define VPEISP_IS_ROT_90_270(eRot) ((eRot) == E_MHAL_ISP_ROTATION_90 || (eRot) == E_MHAL_ISP_ROTATION_270 \
                                    || (eRot) == E_MHAL_ISP_ROTATION_90_MIRROR || (eRot) == E_MHAL_ISP_ROTATION_270_MIRROR)

MS_BOOL MHalVpeCreateIspInstance(const MHalIspAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *pMHalVpeCtx;

    *pCtx = CamOsMemAlloc(sizeof(MHalVpeCtx_t));
    memset(*pCtx, 0, sizeof(MHalVpeCtx_t));
    if (!gpVpeIoBase)
        gpVpeIoBase = (void *)0xFD000000;

    pMHalVpeCtx = (MHalVpeCtx_t *)*pCtx;
    pMHalVpeCtx->eRotationType = E_MHAL_ISP_ROTATION_Off;
    pMHalVpeCtx->uIspCh = pstCfg->eIspCh;
    pMHalVpeCtx->nDevId = pstCfg->DevId;
    pMHalVpeCtx->MemAlloc = *pstAlloc;

    if (g_nIsMhalIspMutexInitedCounter == 0)
        CamOsMutexInit(&g_MhalIspMutexLock);
    g_nIsMhalIspMutexInitedCounter++;

    return bRet;
}

MS_BOOL MHalVpeDestroyIspInstance(void *pCtx)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    MhalCameraClose(ctx->uIspCh);
    CamOsMemRelease(ctx);
    if (g_nIsMhalIspMutexInitedCounter)
    {
        g_nIsMhalIspMutexInitedCounter--;
        if (g_nIsMhalIspMutexInitedCounter == 0)
            CamOsMutexDestroy(&g_MhalIspMutexLock);
    }

    return bRet;
}

CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalIspTopInputMode_e eMode, MS_U32 u32DmaFbcEn)
{
    CameraPixelFormat_e eRet;

    switch (eFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            eRet = eCameraPixelFormat_YUYV;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            eRet = eCameraPixelFormat_NV12;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
        case E_MHAL_PIXEL_FRAME_RGBIR_R0:
        case E_MHAL_PIXEL_FRAME_RGBIR_G0:
        case E_MHAL_PIXEL_FRAME_RGBIR_B0:
        case E_MHAL_PIXEL_FRAME_RGBIR_G1:
        case E_MHAL_PIXEL_FRAME_RGBIR_G2:
        case E_MHAL_PIXEL_FRAME_RGBIR_I0:
        case E_MHAL_PIXEL_FRAME_RGBIR_G3:
        case E_MHAL_PIXEL_FRAME_RGBIR_I1:
            switch (eDataPrecision)
            {
                case E_MHAL_DATA_PRECISION_8BPP:
                    eRet = eCameraPixelFormat_Bayer8BPP;
                    break;
                case E_MHAL_DATA_PRECISION_10BPP:
                    eRet = eCameraPixelFormat_Bayer10BPP;
                    break;
                case E_MHAL_DATA_PRECISION_12BPP:
                    eRet = eCameraPixelFormat_Bayer12BPP;
                    break;
                case E_MHAL_DATA_PRECISION_14BPP:
                case E_MHAL_DATA_PRECISION_16BPP:
                    eRet = eCameraPixelFormat_Bayer16BPP;
                    break;
                default:
                    eRet = eCameraPixelFormat_Bayer8BPP;
                    break;
            }
            break;
        default:
            eRet = eCameraPixelFormat_Invalid;
            break;
    }

    if (u32DmaFbcEn && eMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE
        && (eRet == eCameraPixelFormat_Bayer10BPP || eRet == eCameraPixelFormat_Bayer12BPP))
        eRet = eCameraPixelFormat_BayerFbc12;

    return eRet;
}

CameraBayerID_e _MHalVpeIspPixelFormatToBayerID(MHalPixelFormat_e eFmt)
{
    CameraPixelFormat_e eRet;

    switch (eFmt)
    {
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
            eRet = eCamerBayerID_RG;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
            eRet = eCamerBayerID_GR;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
            eRet = eCamerBayerID_BG;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
            eRet = eCamerBayerID_GB;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_R0:
            eRet = eCameraRGBIRID_R0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G0:
            eRet = eCameraRGBIRID_G0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_B0:
            eRet = eCameraRGBIRID_B0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G1:
            eRet = eCameraRGBIRID_G1;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G2:
            eRet = eCameraRGBIRID_G2;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_I0:
            eRet = eCameraRGBIRID_I0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G3:
            eRet = eCameraRGBIRID_G3;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_I1:
            eRet = eCameraRGBIRID_I1;
            break;
        default:
            eRet = eCamerBayerID_Invalid;
            break;
    }

    return (CameraBayerID_e)eRet;
}

CameraYuvOrder_e _MHalVpeIspPixelFormatToYuvOrder(MHalPixelFormat_e eFmt)
{
    CameraYuvOrder_e eRet;

    switch (eFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            eRet = E_CAMERA_YUV422_UYVY;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            eRet = E_CAMERA_YUV422_YVYU;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            eRet = E_CAMERA_YUV422_VYUY;
            break;
        default:
            eRet = E_CAMERA_YUV422_YUYV;
            break;
    }

    return eRet;
}

inline MS_BOOL _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 0;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    u32 u32PhyAddr;

    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[%s] line: %d, Ctx=%p, Cfg=%p\n", __FUNCTION__, 284, pCtx, pstDmaCfg);
        return 0;
    }

    if (CameraIspCheckExtDmaRequestFromTool(ctx->uIspCh, &u32PhyAddr))
    {
        pstDmaCfg->bDmaPortEn = 1;
        pstDmaCfg->enFormat = E_MHAL_PIXEL_FRAME_YUV422_YUYV;
        pstDmaCfg->u64PhyAddr[0] = u32PhyAddr;
        pstDmaCfg->u64PhyAddr[1] = u32PhyAddr;
        pstDmaCfg->stCropInfo.bCropEn = 0;
        pstDmaCfg->stCropInfo.stCropWin.u16X = 0;
        pstDmaCfg->stCropInfo.stCropWin.u16Y = 0;
        if (VPEISP_IS_ROT_90_270(ctx->eRotationType))
        {
            pstDmaCfg->u32Stride[0] = ctx->uImgH * 2;
            pstDmaCfg->u32Stride[1] = ctx->uImgH * 2;
            pstDmaCfg->stCropInfo.stCropWin.u16Width = ctx->uImgH;
            pstDmaCfg->stCropInfo.stCropWin.u16Height = ctx->uImgW;
        }
        else
        {
            pstDmaCfg->u32Stride[0] = ctx->uImgW * 2;
            pstDmaCfg->u32Stride[1] = ctx->uImgW * 2;
            pstDmaCfg->stCropInfo.stCropWin.u16Width = ctx->uImgW;
            pstDmaCfg->stCropInfo.stCropWin.u16Height = ctx->uImgH;
        }
        bRet = 1;
    }

    return bRet;
}

MS_BOOL _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 0;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawFetchCfg_t tCfg;
    MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(ctx->ePixelFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP(ctx->ePixelFmt, ctx->eDataPrecision, ctx->eMode, ctx->u32IsDmaFbcEnable);
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ctx->ePixelFmt);
    tCfg.nPitch = pstProcessCfg->stVidInfo.u32Stride[0];
    tCfg.nWidth = ctx->uImgW;
    tCfg.nHeight = ctx->uImgH;
    tCfg.nStartX = 0;
    tCfg.nPhysAddr = (u32)pstProcessCfg->stVidInfo.u64PhyAddr[0];
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.eHdrType = (CameraHDRType_e)ctx->eHDRMode;

    CameraChangeMhalCmdqIF(pstCmdQInfo, 0);
    if (CameraContextSwitch(ctx->uIspCh, pstProcessCfg->stVidInfo.u64MetaInfo))
        goto EXIT;

    if (pstProcessCfg->stIrDmaCfg.bDmaPortEn == 1)
        bRet = MHalVpeIspIrDmaPortConfig(pCtx, &pstProcessCfg->stIrDmaCfg);
    else
        bRet = 1;

    if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1 && CameraCheckExtWdma420())
    {
        bRet = MHalVpeIspExtDmaPortConfig(pCtx, &pstProcessCfg->stExtDmaCfg);
    }
    else if (CameraCheckExtWdma420())
    {
        memset(&tExtDmaCfg, 0, sizeof(tExtDmaCfg));
        if (_MHalIspCheckExtDmaRequestFromTool(pCtx, &tExtDmaCfg))
            bRet = MHalVpeIspExtDmaPortConfig(pCtx, &tExtDmaCfg);
    }

    switch (ctx->eHDRMode)
    {
        case E_MHAL_HDR_TYPE_OFF:
        case E_MHAL_HDR_TYPE_EMBEDDED:
        case E_MHAL_HDR_TYPE_MULTI_VC:
            CameraRawFetch(ctx->uIspCh, eRawFetchNode_P0HEAD, &tCfg);
            CameraRawFetchTrigger(ctx->uIspCh, eRawFetchNode_P0HEAD);
            break;
        case E_MHAL_HDR_TYPE_VC:
        case E_MHAL_HDR_TYPE_DOL:
            CameraRawFetch(ctx->uIspCh, eRawFetchNode_P0HEAD, &tCfg);
            CameraRawFetchTrigger(ctx->uIspCh, eRawFetchNode_P0HEAD);
            tCfg.nPhysAddr += tCfg.nHeight * pstProcessCfg->stVidInfo.u32Stride[0];
            CameraRawFetch(ctx->uIspCh, eRawFetchNode_P1HEAD, &tCfg);
            CameraRawFetchTrigger(ctx->uIspCh, eRawFetchNode_P1HEAD);
            break;
        default:
            bRet = 0;
            break;
    }

EXIT:
    CameraChangeMhalCmdqIF(NULL, 0);

    return bRet;
}

MS_BOOL _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 0;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawFetchCfg_t tCfg;
    MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(ctx->ePixelFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP(ctx->ePixelFmt, ctx->eDataPrecision, ctx->eMode, ctx->u32IsDmaFbcEnable);
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ctx->ePixelFmt);
    tCfg.nPitch = pstProcessCfg->stVidInfo.u32Stride[0];
    tCfg.nWidth = ctx->uImgW;
    tCfg.nHeight = ctx->uImgH;
    tCfg.nStartX = 0;
    tCfg.nPhysAddr = (u32)pstProcessCfg->stVidInfo.u64PhyAddr[0];
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.eHdrType = (CameraHDRType_e)ctx->eHDRMode;

    CameraChangeMhalCmdqIF(pstCmdQInfo, 0);
    if (CameraContextSwitch(ctx->uIspCh, pstProcessCfg->stVidInfo.u64MetaInfo))
        goto EXIT;

    bRet = 1;
    if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1 && CameraCheckExtWdma420())
    {
        bRet = MHalVpeIspExtDmaPortConfig(pCtx, &pstProcessCfg->stExtDmaCfg);
    }
    else if (CameraCheckExtWdma420())
    {
        memset(&tExtDmaCfg, 0, sizeof(tExtDmaCfg));
        if (_MHalIspCheckExtDmaRequestFromTool(pCtx, &tExtDmaCfg))
            bRet = MHalVpeIspExtDmaPortConfig(pCtx, &tExtDmaCfg);
    }

    CameraRawFetch(ctx->uIspCh, eRawFetchNode_P0HEAD, &tCfg);
    CameraRawFetchTrigger(ctx->uIspCh, eRawFetchNode_P0HEAD);

EXIT:
    CameraChangeMhalCmdqIF(NULL, 0);

    return bRet;
}

inline MS_BOOL _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 1;

    return bRet;
}

MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (ctx->eMode == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        if (!pstProcessCfg->stExtDmaCfg.bDmaPortEn && !pstProcessCfg->stIrDmaCfg.bDmaPortEn)
            return bRet;

        CamOsMutexLock(&g_MhalIspMutexLock);
        CameraChangeMhalCmdqIF(pstCmdQInfo, 1);
        if (pstProcessCfg->stIrDmaCfg.bDmaPortEn == 1)
            bRet = MHalVpeIspIrDmaPortConfig(pCtx, &pstProcessCfg->stIrDmaCfg);
        if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1 && CameraCheckExtWdma420())
            bRet = MHalVpeIspExtDmaPortConfig(pCtx, &pstProcessCfg->stExtDmaCfg);
        CameraContextSwitch(ctx->uIspCh, pstProcessCfg->stVidInfo.u64MetaInfo);
        CamOsMutexUnlock(&g_MhalIspMutexLock);

        return bRet;
    }

    CamOsMutexLock(&g_MhalIspMutexLock);
    switch (ctx->ePixelFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            ISPMID_INFO("Input YUV422 mode");
            bRet = _MHalVpeIspProcessYUV422(pCtx, pstCmdQInfo, pstProcessCfg);
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            ISPMID_INFO("Input YUV420 mode");
            bRet = _MHalVpeIspProcessYUV420(pCtx, pstCmdQInfo, pstProcessCfg);
            break;
        case E_MHAL_PIXEL_FRAME_RGB565:
            ISPMID_ERR("Unknown input type");
            bRet = 0;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
        case E_MHAL_PIXEL_FRAME_RGBIR_R0:
        case E_MHAL_PIXEL_FRAME_RGBIR_G0:
        case E_MHAL_PIXEL_FRAME_RGBIR_B0:
        case E_MHAL_PIXEL_FRAME_RGBIR_G1:
        case E_MHAL_PIXEL_FRAME_RGBIR_G2:
        case E_MHAL_PIXEL_FRAME_RGBIR_I0:
        case E_MHAL_PIXEL_FRAME_RGBIR_G3:
        case E_MHAL_PIXEL_FRAME_RGBIR_I1:
            if (ctx->eMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
                bRet = _MHalVpeIspProcessBayer(pCtx, pstCmdQInfo, pstProcessCfg);
            break;
        default:
            break;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return bRet;
}

MS_BOOL MHalVpeIspDbgLevel(void *p)
{
    MS_BOOL bRet = 1;

    gbIspDbgLevel = *(MS_BOOL *)p;

    return bRet;
}

MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx || !pCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 577, (unsigned long)pCtx, (unsigned long)pCfg);
        return 0;
    }

    ctx->eRotationType = pCfg->enRotType;
    ISPMID_INFO("[VPEISP]%s Inst %hu Ret:%hhd enRot:%d RotationType:%d\n", __FUNCTION__, pCtx, bRet, pCfg->enRotType, ctx->eRotationType);

    return bRet;
}

MS_BOOL MHalVpeIspGetIrqNum(MHAL_ISP_DEV DevId, unsigned int *piIrqNum)
{
    MS_BOOL bRet = 1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIsp_GetIrqNum(piIrqNum))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 598);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    ISPMID_INFO("[VPEISP]%s IrqNum = %lu, Ret = %hhd\n", __FUNCTION__, *piIrqNum, bRet);

    return bRet;
}

MS_BOOL MHalVpeIspEnableIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable)
{
    MS_BOOL bRet = 1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIspEnableIrq((CameraIrqMode_e)eMode, u32Enable))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 614);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    ISPMID_INFO("[VPEISP]%s@%d eMode = %lx, Enable = %lu, Ret:%hhd\n", __FUNCTION__, 619, eMode, u32Enable, bRet);

    return bRet;
}

MS_BOOL MHalVpeIspClearIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode)
{
    MS_BOOL bRet = 1;

    ISPMID_INFO("[VPEISP]%s Ret:%hhd\n", __FUNCTION__, bRet);

    return bRet;
}

MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode)
{
    CameraIrqStatus_e eIrqstat = E_CAMERA_IRQ_NONE;

    if (CameraIspCheckIrq((CameraIrqMode_e)eMode, &eIrqstat))
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 639);
    ISPMID_INFO("[VPEISP]%s eMode = %lx IrqStat = %d\n", __FUNCTION__, eMode, eIrqstat);

    return (MHalVpeIspIrqStatus_e)eIrqstat;
}

inline MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawStoreCfg_t tCfg;

    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 655, (unsigned long)pCtx, (unsigned long)pstDmaCfg);
        return 0;
    }

    ISPMID_INFO("[VPEISP]%s Ctx: %lx, PortEn: %d, Format:%d, Addr:(0x%lx, 0x%lx), Pitch:(0x%lx, 0x%lx), Crop: En: %d, (%d, %d, %d, %d)\n",
                __FUNCTION__, (unsigned long)pCtx, pstDmaCfg->bDmaPortEn, pstDmaCfg->enFormat,
                (unsigned long)(u32)pstDmaCfg->u64PhyAddr[0], (unsigned long)(u32)pstDmaCfg->u64PhyAddr[1],
                pstDmaCfg->u32Stride[0], pstDmaCfg->u32Stride[1], pstDmaCfg->stCropInfo.bCropEn,
                pstDmaCfg->stCropInfo.stCropWin.u16X, pstDmaCfg->stCropInfo.stCropWin.u16Y,
                pstDmaCfg->stCropInfo.stCropWin.u16Width, pstDmaCfg->stCropInfo.stCropWin.u16Height);

    tCfg.eBayerID = eCamerBayerID_RG;
    tCfg.u16DmaEn = pstDmaCfg->bDmaPortEn;
    if (pstDmaCfg->bDmaPortEn)
    {
        if (pstDmaCfg->stCropInfo.bCropEn)
        {
            MS_U32 u32ImageW, u32ImageH;

            tCfg.nWidth = pstDmaCfg->stCropInfo.stCropWin.u16Width;
            tCfg.nHeight = pstDmaCfg->stCropInfo.stCropWin.u16Height;
            if (VPEISP_IS_ROT_90_270(ctx->eRotationType))
            {
                u32ImageW = ctx->uImgH;
                u32ImageH = ctx->uImgW;
            }
            else
            {
                u32ImageW = ctx->uImgW;
                u32ImageH = ctx->uImgH;
            }
            if (pstDmaCfg->stCropInfo.stCropWin.u16X + pstDmaCfg->stCropInfo.stCropWin.u16Width > u32ImageW
                || pstDmaCfg->stCropInfo.stCropWin.u16Y + pstDmaCfg->stCropInfo.stCropWin.u16Height > u32ImageH)
            {
                ISPMID_ERR("[%s] DMA420 crop size is larger than ISP out max W/H(%d, %d), Crop: (%d, %d, %d, %d)\n",
                           __FUNCTION__, u32ImageW, u32ImageH,
                           pstDmaCfg->stCropInfo.stCropWin.u16X, pstDmaCfg->stCropInfo.stCropWin.u16Y,
                           pstDmaCfg->stCropInfo.stCropWin.u16Width, pstDmaCfg->stCropInfo.stCropWin.u16Height);
            }
        }
        else if (VPEISP_IS_ROT_90_270(ctx->eRotationType))
        {
            tCfg.nWidth = ctx->uImgH;
            tCfg.nHeight = ctx->uImgW;
        }
        else
        {
            tCfg.nWidth = ctx->uImgW;
            tCfg.nHeight = ctx->uImgH;
        }

        switch (pstDmaCfg->enFormat)
        {
            case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0x7))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 8 alignment with YUV422 format. width = %d\n",
                               __FUNCTION__, 733, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_PACK;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV420 format. width = %d\n",
                               __FUNCTION__, 743, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_NV12;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 SP format. width = %d\n",
                               __FUNCTION__, 753, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER;
                break;
            default:
                ISPMID_ERR("[VPEISP]%s@%d, Un-supported output format\n", __FUNCTION__, 760);
                return 0;
        }
    }

    tCfg.nPhysAddr[0] = (u32)pstDmaCfg->u64PhyAddr[0];
    tCfg.nPhysAddr[1] = (u32)pstDmaCfg->u64PhyAddr[1];
    tCfg.nPitch[0] = pstDmaCfg->u32Stride[0];
    tCfg.nPitch[1] = pstDmaCfg->u32Stride[1];
    tCfg.nIsRawStoreAutoMode = 1;
    tCfg.nIsRawStoreRingMode = 0;
    tCfg.u16CropEn = pstDmaCfg->stCropInfo.bCropEn;
    tCfg.tExtWdmaCrop.x = pstDmaCfg->stCropInfo.stCropWin.u16X;
    tCfg.tExtWdmaCrop.y = pstDmaCfg->stCropInfo.stCropWin.u16Y;
    tCfg.tExtWdmaCrop.width = pstDmaCfg->stCropInfo.stCropWin.u16Width;
    tCfg.tExtWdmaCrop.height = pstDmaCfg->stCropInfo.stCropWin.u16Height;
    if (CameraRawStore(ctx->uIspCh, eRawStoreNode_ISPOUT, &tCfg))
    {
        ISPMID_ERR("[VPEISP]%s@%d, ExtDmaPortConfig Fail\n", __FUNCTION__, 780);
        return 0;
    }

    return bRet;
}

MS_BOOL MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawStoreCfg_t tCfg;

    memset(&tCfg, 0, sizeof(tCfg));
    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 797, (unsigned long)pCtx, (unsigned long)pstDmaCfg);
        return 0;
    }

    ISPMID_INFO("[VPEISP]%s Ctx: %lx, PortEn: %d, Addr:(0x%lx, 0x%lx), Pitch:(0x%lx, 0x%lx)\n",
                __FUNCTION__, (unsigned long)pCtx, pstDmaCfg->bDmaPortEn,
                (unsigned long)(u32)pstDmaCfg->u64PhyAddr[0], (unsigned long)(u32)pstDmaCfg->u64PhyAddr[1],
                pstDmaCfg->u32Stride[0], pstDmaCfg->u32Stride[1]);

    tCfg.eBayerID = eCamerBayerID_RG;
    tCfg.u16DmaEn = pstDmaCfg->bDmaPortEn;
    if (pstDmaCfg->bDmaPortEn)
    {
        if (VPEISP_IS_ROT_90_270(ctx->eRotationType))
        {
            tCfg.nWidth = ctx->uImgH;
            tCfg.nHeight = ctx->uImgW;
        }
        else
        {
            tCfg.nWidth = ctx->uImgW;
            tCfg.nHeight = ctx->uImgH;
        }
        tCfg.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
        tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_PACK;
    }

    tCfg.nPhysAddr[0] = (u32)pstDmaCfg->u64PhyAddr[0];
    tCfg.nPhysAddr[1] = (u32)pstDmaCfg->u64PhyAddr[1];
    tCfg.nPitch[0] = pstDmaCfg->u32Stride[0];
    tCfg.nPitch[1] = pstDmaCfg->u32Stride[1];
    tCfg.nIsRawStoreAutoMode = 0;
    tCfg.nIsRawStoreRingMode = 0;
    tCfg.u16CropEn = 0;
    tCfg.tExtWdmaCrop.x = 0;
    tCfg.tExtWdmaCrop.y = 0;
    tCfg.tExtWdmaCrop.width = tCfg.nWidth;
    tCfg.tExtWdmaCrop.height = tCfg.nHeight;
    if (CameraRawStore(ctx->uIspCh, eRawStoreNode_RGBIR_IR_ONLY, &tCfg))
    {
        ISPMID_ERR("[VPEISP]%s@%d, IrDmaPortConfig Fail\n", __FUNCTION__, 846);
        return 0;
    }

    return bRet;
}

MS_BOOL _MHalIspInit(void *pCtx, MHalIspTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, MS_U32 nWidth, MS_U32 nHeight)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraOpenAttr_t tAttr;

    memset(&tAttr, 0, sizeof(tAttr));
    tAttr.nDevId = ctx->nDevId;
    tAttr.nCropWidth = nWidth;
    tAttr.nCropHeight = nHeight;
    tAttr.eBayerID = _MHalVpeIspPixelFormatToBayerID(ePixelFmt);
    tAttr.ePixelFmt = _MHalVpeIspPixelFormatToBPP(ePixelFmt, eDataPrecision, eMode, ctx->u32IsDmaFbcEnable);
    tAttr.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ePixelFmt);
    tAttr.ptMemAlloc = (CameraMemAlloctor_t *)&ctx->MemAlloc;
    tAttr.nSerialCh = ctx->uIspCh;
    tAttr.nOutWidth = nWidth;
    tAttr.nOutHeight = nHeight;
    tAttr.nOutCropWidth = nWidth;
    tAttr.nOutCropHeight = nHeight;
    tAttr.nSensorID = ctx->uSensorBindID;
    tAttr.nWdmaID = ctx->uWdmaBindID;
    tAttr.n3DNRLevel = ctx->u3DNRLevel;
    tAttr.eRotationType = (CameraRotationType_e)ctx->eRotationType;
    tAttr.eHdrType = (CameraHDRType_e)ctx->eHDRMode;
    tAttr.u8ForceIspSclAckEnable = ctx->u8ForceIspSclAckEnable;
    tAttr.nChGroupID = ctx->nChGroupID;
    tAttr.nChSync3AType = ctx->nChSync3AType;
    memcpy(&tAttr.tIspSnrEarlyInitParam, &ctx->tIspSnrEarlyInitParam, sizeof(tAttr.tIspSnrEarlyInitParam));

    if (tAttr.ePixelFmt == eCameraPixelFormat_Invalid)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 909);
        return 0;
    }

    CamOsMutexLock(&g_MhalIspMutexLock);
    switch (eMode)
    {
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE:
            if (ctx->eHDRMode == E_MHAL_HDR_TYPE_OFF || ctx->eHDRMode == E_MHAL_HDR_TYPE_EMBEDDED)
                tAttr.eMode = eFrameModeNoHDR;
            else
                tAttr.eMode = eFrameModeHDR;
            break;
        case E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE:
            switch (ctx->eHDRMode)
            {
                case E_MHAL_HDR_TYPE_OFF:
                case E_MHAL_HDR_TYPE_EMBEDDED:
                    tAttr.eMode = eRealTimeModeNoHDR;
                    break;
                case E_MHAL_HDR_TYPE_VC:
                case E_MHAL_HDR_TYPE_DOL:
                case E_MHAL_HDR_TYPE_LI:
                    tAttr.eMode = eRealTimeModeHDR;
                    tAttr.nEnIspHdrIMI = ctx->nEnIspHdrIMI;
                    tAttr.nHdrBufAddrByMI = 0;
                    break;
                default:
                    ISPMID_ERR("HDR mode %d not supported.\n", ctx->eHDRMode);
                    bRet = 0;
                    goto EXIT;
            }
            break;
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE:
            tAttr.eMode = eFrameModeYUV;
            break;
        default:
            bRet = 0;
            goto EXIT;
    }
    bRet = (MhalCameraOpen(&tAttr) == 0);

EXIT:
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return bRet;
}

MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 999);
        return 0;
    }

    if (pCfg->eInput == E_MHAL_ISP_INPUT_MODE_INVALID)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1005);
        return 0;
    }

    ctx->uCropX = 0;
    ctx->uCropY = 0;
    ctx->uImgW = pCfg->u32Width;
    ctx->uImgH = pCfg->u32Height;
    ctx->ePixelFmt = pCfg->ePixelFormat;
    ctx->eDataPrecision = pCfg->eDataPrecision;
    ctx->eMode = pCfg->eInput;
    ctx->eHDRMode = pCfg->eHDRMode;
    ctx->u3DNRLevel = pCfg->u323DNRLevel;
    ctx->u32IsDmaFbcEnable = pCfg->u32DmaFbcEnable;
    if (pCfg->eBindWdma >= E_MHAL_VPE_BIND_WDMA0 && pCfg->eBindWdma <= E_MHAL_VPE_BIND_WDMA15)
        ctx->uWdmaBindID = pCfg->eBindWdma - E_MHAL_VPE_BIND_WDMA0;
    else
        ctx->uWdmaBindID = -1;
    if (pCfg->eSensorBind == E_MHAL_VPE_SENSOR_INVALID)
        ctx->uSensorBindID = -1;
    else if (pCfg->eSensorBind < E_MHAL_VPE_SENSOR_MAX)
        ctx->uSensorBindID = pCfg->eSensorBind - E_MHAL_VPE_SENSOR0;
    else
        ctx->uSensorBindID = 0;
    ctx->u8ForceIspSclAckEnable = pCfg->bForceIspSclAckEnable;
    ctx->nEnIspHdrIMI = pCfg->bEnHdrIMI;
    ctx->nChGroupID = pCfg->eChGroupID;
    ctx->nChSync3AType = pCfg->eChSync3AType;

    ISPMID_INFO("%s ImgW=%d, ImgH=%d eMode:%d\n", __FUNCTION__, ctx->uImgW, ctx->uImgH, ctx->eMode);

    switch (ctx->eMode)
    {
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE:
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE:
        case E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE:
            bRet = _MHalIspInit(pCtx, ctx->eMode, ctx->ePixelFmt, ctx->eDataPrecision, ctx->uImgW, ctx->uImgH);
            break;
        default:
            break;
    }

    return bRet;
}

void MHalVpeIspInputClose(void *pCtx)
{
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    CamOsMutexLock(&g_MhalIspMutexLock);
    MhalCameraClose(ctx->uIspCh);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
}

MS_BOOL MHalVpeIspConfigAckTie1(void *pCtx, MS_BOOL bEn)
{
    MS_BOOL bRet;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    ctx->u8ForceIspSclAckEnable = bEn ? 1 : 0;
    bRet = (CameraIspConfigAckTie1(ctx->uIspCh, bEn ? 1 : 0) == 0);

    return bRet;
}

MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap)
{
    MS_BOOL bRet = 1;

    if (!pCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1138);
        return 0;
    }

    pstCap->u32MetadataBufferSize = 0x1B00;

    return bRet;
}

MS_U64 _MHalVpeIspGetSystemTimeStamp(void)
{
    CamOsTimespec_t stRes;
    MS_U64 u64TimeStamp;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = (MS_U64)stRes.nSec * 1000000 + stRes.nNanoSec / 1000;

    return u64TimeStamp;
}

MS_BOOL MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx || !pstMetaBuffer)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1168);
        return 0;
    }

    if (!pstMetaBuffer->MetaVal)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1174);
        return 0;
    }

    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIspAssignMetadataBuffer(ctx->uIspCh, (CameraMetadataBufferInfo_t *)pstMetaBuffer))
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1185);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return bRet;
}

MS_S32 MHalIspApiSet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    MS_S32 nRet;

    CamOsMutexLock(&g_MhalIspMutexLock);
    nRet = MS_CAM_IspApiSet(DevId, nChannel, nCtlID, nSize, pData);
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return nRet;
}

MS_S32 MHalIspApiGet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    MS_S32 nRet;

    CamOsMutexLock(&g_MhalIspMutexLock);
    nRet = MS_CAM_IspApiGet(DevId, nChannel, nCtlID, nSize, pData);
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return nRet;
}

MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo)
{
    MS_BOOL bRet = 1;
    CameraSetFramePts_t tSetFramePts;

    if (!pCtx || !pstFrameInfo)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1237);
        return 0;
    }

    CamOsMutexLock(&g_MhalIspMutexLock);
    tSetFramePts.u64NextPTS = pstFrameInfo->u64NextPTS;
    tSetFramePts.pTempMhalCmdQ = pstCmdQInfo;
    if (CameraIsp_SetNextFramePTS(&tSetFramePts))
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1249);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return bRet;
}

MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *pTempCtx = (MHalVpeCtx_t *)pCtx;

    if (!pTempCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1267);
        return 0;
    }

    if (ptVpeIspSnrEarlyInitParam->u32Size)
    {
        memcpy(&pTempCtx->tIspSnrEarlyInitParam, ptVpeIspSnrEarlyInitParam, sizeof(MhalVpeIspSensorEarlyInitParam_t));
    }
    else
    {
        memset(&pTempCtx->tIspSnrEarlyInitParam, 0, sizeof(MhalVpeIspSensorEarlyInitParam_t));
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1274);
        bRet = 0;
    }

    return bRet;
}

MS_BOOL MHalVpeIspInit(void)
{
    MS_BOOL bRet = 1;

    if (gVpeIspInit == E_ISP_INIT_BY_CREATE)
        return bRet;

    if (CameraInit())
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 1291);
        bRet = 0;
    }
    ISPMID_INFO("[%s] Ret = %hhd\n", __FUNCTION__, bRet);
    gVpeIspInit = E_ISP_INIT_BY_CREATE;

    return bRet;
}

MS_BOOL MHalVpeIspDeInit(void)
{
    MS_BOOL bRet = 1;

    if (gVpeIspInit == E_ISP_INIT_BY_CREATE)
    {
        CameraDeInit();
        ISPMID_INFO("[%s] Ret = %hhd\n", __FUNCTION__, bRet);
        gVpeIspInit = E_ISP_INIT_DEINIT;
    }

    return bRet;
}
