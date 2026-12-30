#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../vpe/drv/pub/mhal_vpe_common.h"
#include "../../pub/mhal_vpe_isp.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../pub/mhal_vpe_isp_cusaf.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../pub/libcamera_io.h"
#include "../../../ispalgo/hal/infinity6e/pub/mi_isp_iq_datatype.h"

typedef struct
{
    MS_U32 uCropX;
    MS_U32 uCropY;
    MS_U32 uImgW;
    MS_U32 uImgH;
    MHalVpeTopInputMode_e eMode;
    MHalPixelFormat_e ePixelFmt;
    MHalDataPrecision_e eDataPrecision;
    MHalAllocPhyMem_t MemAlloc;
    MHalHDRType_e eHDRMode;
    MS_U32 uIspCh;
    MS_U32 u3DNRLevel;
    MHalVpeIspRotationType_e eRotationType;
    MhalVpeIspSensorEarlyInitParam_t tIspSnrEarlyInitParam;
    MS_U32 uSensorBindID;
    MS_U8 u8ForceIspSclAckEnable;
    MS_U32 u32DmaFbcEnable;
    MHalVpeIspChGroup_e eChGroupID;
    MhalVpeIspSync3AType_e eChSync3AType;
    MS_U32 bHdrDivModeEn;
    MhalIspHdrFrameType_e eHdrDivFrameType;
} MHalVpeCtx_t;

MS_BOOL MHalVpeCreateIspInstance(const MHalAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);
MS_BOOL MHalVpeDestroyIspInstance(void *pCtx);
CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalVpeTopInputMode_e eMode, MS_U32 u32DmaFbcEn);
CameraBayerID_e _MHalVpeIspPixelFormatToBayerID(MHalPixelFormat_e eFmt);
CameraYuvOrder_e _MHalVpeIspPixelFormatToYuvOrder(MHalPixelFormat_e eFmt);
MS_BOOL _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspDbgLevel(void *p);
MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);
MS_BOOL MHalVpeIspGetIrqNum(unsigned int *piIrqNum);
MS_BOOL MHalVpeIspEnableIrq(MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable);
MS_BOOL MHalVpeIspClearIrq(MHalVpeIspIrqMode_e eMode);
MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHalVpeIspIrqMode_e eMode);
MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg);
MS_BOOL _MHalIspInit(void *pCtx, MHalVpeTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, MS_U32 nWidth, MS_U32 nHeight);
MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);
MS_S32 MHalVpeGetISPApiData(MS_U32 nChannel, MS_U32 nCtlID, void *pData, MS_U32 u32DataLen);
MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap);
MS_U64 _MHalVpeIspGetSystemTimeStamp(void);
MS_BOOL MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer);
MS_S32 MHalIspApiSet(MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_S32 MHalIspApiGet(MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);
MS_BOOL MHalVpeIspInit(void);
MS_BOOL MHalVpeIspDeInit(void);
MS_S32 MHalIspCus3aGetAfStats(MS_U32 Channel, CusAFStats_t *data);
MS_S32 MHalIspCus3aSetAfWindow(MS_U32 Channel, CusAFWin_t *data);
MS_S32 MHalIspCus3aGetAfWindow(MS_U32 Channel, CusAFWin_t *data);
MS_S32 MHalIspCus3aSetAfFilter(MS_U32 Channel, CusAFFilter_t *data);
MS_S32 MHalIspCus3aGetAfFilter(MS_U32 Channel, CusAFFilter_t *data);
MS_S32 MHalIspCus3aSetAfFilterGeo(MS_U32 Channel, CusAFFilter_Geo_t *data);
MS_S32 MHalIspCus3aGetAfFilterGeo(MS_U32 Channel, CusAFFilter_Geo_t *data);
MS_S32 MHalIspCus3aSetAfFilterSq(MS_U32 Channel, CusAFFilterSq_t *data);
MS_S32 MHalIspCus3aGetAfFilterSq(MS_U32 Channel, CusAFFilterSq_t *data);
MS_S32 MHalIspCus3aSetAfRoiMode(MS_U32 Channel, CusAFRoiMode_t *data);
MS_S32 MHalIspCus3aGetAfRoiMode(MS_U32 Channel, CusAFRoiMode_t *data);
MS_S32 MHalIspCus3aGetAfStatus(MS_U32 Channel, CusAFInfo_t *data);
MS_S32 MHalIspCus3aSetAfParam(MS_U32 Channel, CusAfResult_t *data);
void *MHalIspRegisterCallback(MHalIspIrqID_e eId, MHalIspCallback_fp fp, void *pData);
void MHalIspUnRegisterCallback(void *pHnd);

MS_BOOL gbIspDbgLevel;

static DrvIspInitType_e gVpeIspInit;

void *gpVpeIoBase;

CamOsMutex_t g_MhalIspMutexLock;
unsigned int g_nIsMhalIspMutexInitedCounter;

#define VPEISP_IS_ROT_90_270(eRot) ((eRot) == E_MHAL_ISP_ROTATION_90 || (eRot) == E_MHAL_ISP_ROTATION_270 \
                                    || (eRot) == E_MHAL_ISP_ROTATION_90_MIRROR || (eRot) == E_MHAL_ISP_ROTATION_270_MIRROR)

MS_BOOL MHalVpeCreateIspInstance(const MHalAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx)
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
    switch (pstCfg->eSensorBind)
    {
        case E_MHAL_VPE_SENSOR_INVALID:
            pMHalVpeCtx->uSensorBindID = -1;
            break;
        case E_MHAL_VPE_SENSOR0:
        case E_MHAL_VPE_SENSOR1:
        case E_MHAL_VPE_SENSOR2:
        case E_MHAL_VPE_SENSOR3:
            pMHalVpeCtx->uSensorBindID = pstCfg->eSensorBind - E_MHAL_VPE_SENSOR0;
            break;
        default:
            pMHalVpeCtx->uSensorBindID = 0;
            break;
    }
    pMHalVpeCtx->MemAlloc = *pstAlloc;
    pMHalVpeCtx->u8ForceIspSclAckEnable = pstCfg->bForceIspSclAckEnable;
    pMHalVpeCtx->eChGroupID = pstCfg->eChGroupID;
    pMHalVpeCtx->eChSync3AType = pstCfg->eChSync3AType;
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

CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalVpeTopInputMode_e eMode, MS_U32 u32DmaFbcEn)
{
    CameraPixelFormat_e ePixel = eCameraPixelFormat_Invalid;

    if (eFmt >= E_MHAL_PIXEL_FRAME_RGB_BAYER_RG && eFmt < E_MHAL_PIXEL_FRAME_RGB_BAYER_RG + 12)
    {
        switch (eDataPrecision)
        {
        case E_MHAL_DATA_PRECISION_10BPP:
            ePixel = eCameraPixelFormat_Bayer10BPP;
            break;
        case E_MHAL_DATA_PRECISION_12BPP:
            ePixel = eCameraPixelFormat_Bayer12BPP;
            break;
        case E_MHAL_DATA_PRECISION_14BPP:
        case E_MHAL_DATA_PRECISION_16BPP:
            ePixel = eCameraPixelFormat_Bayer16BPP;
            break;
        default:
            ePixel = eCameraPixelFormat_Bayer8BPP;
            break;
        }
    }
    else if (eFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        ePixel = eCameraPixelFormat_NV12;
    else if (eFmt < E_MHAL_PIXEL_FRAME_ARGB8888 || (eFmt >= E_MHAL_PIXEL_FRAME_YUV422_UYVY && eFmt < E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264))
        ePixel = eCameraPixelFormat_YUYV;
    if (u32DmaFbcEn != 0 && eMode == E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE && (ePixel == eCameraPixelFormat_Bayer10BPP || ePixel == eCameraPixelFormat_Bayer12BPP))
        ePixel = eCameraPixelFormat_BayerFbc12;
    return ePixel;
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

MS_BOOL _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    int iVar3;
    u32 local_14;

    if ((pCtx == NULL) || (pstDmaCfg == NULL))
    {
        ISPMID_LOG(ISP_LOG_ERR, "[%s] line: %d, Ctx=%p, Cfg=%p\n","_MHalIspCheckExtDmaRequestFromTool",0x134,pCtx, pstDmaCfg);
    }
    else if (CameraIspCheckExtDmaRequestFromTool(*(u32 *)((int)pCtx + 0x34),&local_14) != 0)
    {
        pstDmaCfg->enFormat = E_MHAL_PIXEL_FRAME_YUV422_YUYV;
        pstDmaCfg->bDmaPortEn = 1;
        *(u32 *)pstDmaCfg->u64PhyAddr = local_14;
        *(u32 *)((int)pstDmaCfg->u64PhyAddr + 4) = 0;
        *(u32 *)(pstDmaCfg->u64PhyAddr + 1) = local_14;
        *(u32 *)((int)pstDmaCfg->u64PhyAddr + 0xc) = 0;
        pstDmaCfg->u32Stride[0] = *(int *)((int)pCtx + 8) << 1;
        iVar3 = *(int *)((int)pCtx + 8);
        (pstDmaCfg->stCropInfo).bCropEn = 0;
        (pstDmaCfg->stCropInfo).stCropWin.u16X = 0;
        (pstDmaCfg->stCropInfo).stCropWin.u16Y = 0;
        pstDmaCfg->u32Stride[1] = iVar3 << 1;
        (pstDmaCfg->stCropInfo).stCropWin.u16Width = (MS_U16)*(u32 *)((int)pCtx + 8);
        (pstDmaCfg->stCropInfo).stCropWin.u16Height = (MS_U16)*(u32 *)((int)pCtx + 0xc);
        return 1;
    }
    return 0;
}

MS_BOOL _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL MVar1;
    MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg;
    CameraRawFetchNode_e eNode;
    MHalPixelFormat_e eFmt;
    CameraRawFetchCfg_t tCfg;
    MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

    eFmt = *(MHalPixelFormat_e *)((int)pCtx + 0x14);
    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(eFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP (eFmt,*(MHalDataPrecision_e *)((int)pCtx + 0x18), *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10),*(MS_U32 *)((int)pCtx + 0x90));
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(eFmt);
    tCfg.nPitch = (pstProcessCfg->stVidInfo).u32Stride[0];
    MVar1 = 0;
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.nWidth = *(u32 *)((int)pCtx + 8);
    tCfg.nStartX = 0;
    tCfg.nHeight = *(u32 *)((int)pCtx + 0xc);
    tCfg.nPhysAddr = (pstProcessCfg->stVidInfo).u64PhyAddr[0];
    tCfg.eHdrType = *(CameraHDRType_e *)((int)pCtx + 0x30);
    CameraChangeMhalCmdqIF(pstCmdQInfo,0);
    if (CameraContextSwitch(*(u32 *)((int)pCtx + 0x34), (((u64)(u32)(((pstProcessCfg->stVidInfo).u16CustomFlag & 0xc0) << 0x10 | *(u32 *)((int)&(pstProcessCfg->stVidInfo).u64MetaInfo + 4)) << 32) | (u32)((int)(pstProcessCfg->stVidInfo).u64MetaInfo))) != 0)
    {
        CameraChangeMhalCmdqIF(NULL,0);
        return MVar1;
    }
    MVar1 = ((pstProcessCfg->stIrDmaCfg).bDmaPortEn == 1) ? MHalVpeIspIrDmaPortConfig(pCtx,&pstProcessCfg->stIrDmaCfg) : 1;
    if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn == 1) && CameraCheckExtWdma420() != 0)
    {
        pstDmaCfg = &pstProcessCfg->stExtDmaCfg;
    LAB_00046830:
        MVar1 = MHalVpeIspExtDmaPortConfig(pCtx,pstDmaCfg);
    }
    else if (CameraCheckExtWdma420() != 0)
    {
        memset(&tExtDmaCfg,0,0x48);
        if (_MHalIspCheckExtDmaRequestFromTool(pCtx,&tExtDmaCfg) != 0)
        {
            pstDmaCfg = &tExtDmaCfg;
            goto LAB_00046830;
        }
    }
    switch (*(u32 *)((int)pCtx + 0x30))
    {
        case 0:
        case 3:
        case 5:
            CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD,&tCfg);
            eNode = eRawFetchNode_P0HEAD;
            break;
        case 1:
        case 2:
            CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD,&tCfg);
            CameraRawFetchTrigger(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD);
            tCfg.nPhysAddr = tCfg.nHeight * (pstProcessCfg->stVidInfo).u32Stride[0] + tCfg.nPhysAddr;
            CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P1HEAD,&tCfg);
            eNode = eRawFetchNode_P1HEAD;
            break;
        default:
            MVar1 = 0;
            CameraChangeMhalCmdqIF(NULL,0);
            return MVar1;
    }
    CameraRawFetchTrigger(*(u32 *)((int)pCtx + 0x34),eNode);
    CameraChangeMhalCmdqIF(NULL,0);
    return MVar1;
}

MS_BOOL _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL MVar1;
    MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg;
    MHalPixelFormat_e eFmt;
    CameraRawFetchCfg_t tCfg;
    MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

    eFmt = *(MHalPixelFormat_e *)((int)pCtx + 0x14);
    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(eFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP (eFmt,*(MHalDataPrecision_e *)((int)pCtx + 0x18), *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10),*(MS_U32 *)((int)pCtx + 0x90));
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(eFmt);
    tCfg.nPitch = (pstProcessCfg->stVidInfo).u32Stride[0];
    MVar1 = 0;
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.nWidth = *(u32 *)((int)pCtx + 8);
    tCfg.nStartX = 0;
    tCfg.nHeight = *(u32 *)((int)pCtx + 0xc);
    tCfg.nPhysAddr = (pstProcessCfg->stVidInfo).u64PhyAddr[0];
    tCfg.eHdrType = *(CameraHDRType_e *)((int)pCtx + 0x30);
    CameraChangeMhalCmdqIF(pstCmdQInfo,0);
    if (CameraContextSwitch(*(u32 *)((int)pCtx + 0x34), (((u64)(u32)(((pstProcessCfg->stVidInfo).u16CustomFlag & 0xc0) << 0x10 | *(u32 *)((int)&(pstProcessCfg->stVidInfo).u64MetaInfo + 4)) << 32) | (u32)((int)(pstProcessCfg->stVidInfo).u64MetaInfo))) != 0)
    {
        CameraChangeMhalCmdqIF(NULL,0);
        return MVar1;
    }
    if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn == 1) && CameraCheckExtWdma420() != 0)
    {
        pstDmaCfg = &pstProcessCfg->stExtDmaCfg;
    LAB_0004666c:
        MVar1 = MHalVpeIspExtDmaPortConfig(pCtx,pstDmaCfg);
    }
    else
    {
        if (CameraCheckExtWdma420() != 0)
        {
            memset(&tExtDmaCfg,0,0x48);
            MVar1 = _MHalIspCheckExtDmaRequestFromTool(pCtx,&tExtDmaCfg);
            if (MVar1 != 0)
            {
                pstDmaCfg = &tExtDmaCfg;
                goto LAB_0004666c;
            }
        }
        MVar1 = 1;
    }
    CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD,&tCfg);
    CameraRawFetchTrigger(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD);
    CameraChangeMhalCmdqIF(NULL,0);
    return MVar1;
}

MS_BOOL _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 1;

    return bRet;
}

MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL MVar1;
    u32 uVar3;

    if (*(int *)((int)pCtx + 0x10) == 3)
    {
        if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn != 0) || ((pstProcessCfg->stIrDmaCfg).bDmaPortEn != 0))
        {
            CamOsMutexLock(&g_MhalIspMutexLock);
            CameraChangeMhalCmdqIF(pstCmdQInfo,1);
            MVar1 = ((pstProcessCfg->stIrDmaCfg).bDmaPortEn == 1) ? MHalVpeIspIrDmaPortConfig(pCtx,&pstProcessCfg->stIrDmaCfg) : 1;
            if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn == 1) && CameraCheckExtWdma420() != 0)
                MVar1 = MHalVpeIspExtDmaPortConfig(pCtx,&pstProcessCfg->stExtDmaCfg);
            CameraContextSwitch(*(u32 *)((int)pCtx + 0x34),(pstProcessCfg->stVidInfo).u64MetaInfo);
            CamOsMutexUnlock(&g_MhalIspMutexLock);
            return MVar1;
        }
    }
    else
    {
        uVar3 = *(u32 *)((int)pCtx + 0x14);
        if (uVar3 == 0xb)
        {
            ISPMID_LOG(ISP_LOG_INFO, "Input YUV420 mode");
        }
        else if (uVar3 >= 0xc)
        {
            if (uVar3 < 0x11)
            {
                if (0xd < uVar3)
                {
                    ISPMID_LOG(ISP_LOG_INFO, "Input YUV422 mode");
                    return _MHalVpeIspProcessYUV422(pCtx,pstCmdQInfo,pstProcessCfg);
                }
            }
            else if ((uVar3 - 0x28 < 0xc) && (*(int *)((int)pCtx + 0x10) == 2))
                _MHalVpeIspProcessBayer(pCtx,pstCmdQInfo,pstProcessCfg);
        }
        else
        {
            if (uVar3 == 0)
            {
                ISPMID_LOG(ISP_LOG_INFO, "Input YUV422 mode");
                return _MHalVpeIspProcessYUV422(pCtx,pstCmdQInfo,pstProcessCfg);
            }
            if (uVar3 == 4)
            {
                ISPMID_LOG(ISP_LOG_ERR, "Unknown input type");
                return 0;
            }
        }
    }
    return 1;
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
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 585, (unsigned long)pCtx, (unsigned long)pCfg);
        return 0;
    }

    ctx->eRotationType = pCfg->enRotType;
    ISPMID_INFO("[VPEISP]%s Inst %hu Ret:%hhd enRot:%d RotationType:%d\n", __FUNCTION__, pCtx, bRet, pCfg->enRotType, ctx->eRotationType);

    return bRet;
}

MS_BOOL MHalVpeIspGetIrqNum(unsigned int *piIrqNum)
{
    MS_BOOL bRet = 1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIsp_GetIrqNum(piIrqNum))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 606);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    ISPMID_INFO("[VPEISP]%s IrqNum = %lu, Ret = %hhd\n", __FUNCTION__, *piIrqNum, bRet);

    return bRet;
}

MS_BOOL MHalVpeIspEnableIrq(MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable)
{
    MS_BOOL bRet = 1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIspEnableIrq((CameraIrqMode_e)eMode, u32Enable))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 622);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    ISPMID_INFO("[VPEISP]%s@%d eMode = %lx, Enable = %lu, Ret:%hhd\n", __FUNCTION__, 627, eMode, u32Enable, bRet);

    return bRet;
}

MS_BOOL MHalVpeIspClearIrq(MHalVpeIspIrqMode_e eMode)
{
    MS_BOOL bRet = 1;

    ISPMID_INFO("[VPEISP]%s Ret:%hhd\n", __FUNCTION__, bRet);

    return bRet;
}

MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHalVpeIspIrqMode_e eMode)
{
    CameraIrqStatus_e eIrqstat = E_CAMERA_IRQ_NONE;

    if (CameraIspCheckIrq((CameraIrqMode_e)eMode, &eIrqstat))
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 647);
    ISPMID_INFO("[VPEISP]%s eMode = %lx IrqStat = %d\n", __FUNCTION__, eMode, eIrqstat);

    return (MHalVpeIspIrqStatus_e)eIrqstat;
}

MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawStoreCfg_t tCfg;

    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 663, (unsigned long)pCtx, (unsigned long)pstDmaCfg);
        return 0;
    }
    ISPMID_INFO("[VPEISP]%s Ctx: %lx, PortEn: %d, Format:%d, Addr:(0x%lx, 0x%lx), Pitch:(0x%lx, 0x%lx), Crop: En: %d, (%d, %d, %d, %d)\n", __FUNCTION__, (unsigned long)pCtx, pstDmaCfg->bDmaPortEn, pstDmaCfg->enFormat, (unsigned long)pstDmaCfg->u64PhyAddr[0], (unsigned long)pstDmaCfg->u64PhyAddr[1], pstDmaCfg->u32Stride[0], pstDmaCfg->u32Stride[1], pstDmaCfg->stCropInfo.bCropEn, pstDmaCfg->stCropInfo.stCropWin.u16X, pstDmaCfg->stCropInfo.stCropWin.u16Y, pstDmaCfg->stCropInfo.stCropWin.u16Width, pstDmaCfg->stCropInfo.stCropWin.u16Height);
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
            if (pstDmaCfg->stCropInfo.stCropWin.u16X + pstDmaCfg->stCropInfo.stCropWin.u16Width > u32ImageW || pstDmaCfg->stCropInfo.stCropWin.u16Y + pstDmaCfg->stCropInfo.stCropWin.u16Height > u32ImageH)
                ISPMID_ERR("[%s] DMA420 crop size is larger than ISP out max W/H(%d, %d), Crop: (%d, %d, %d, %d)\n", __FUNCTION__, u32ImageW, u32ImageH, pstDmaCfg->stCropInfo.stCropWin.u16X, pstDmaCfg->stCropInfo.stCropWin.u16Y, pstDmaCfg->stCropInfo.stCropWin.u16Width, pstDmaCfg->stCropInfo.stCropWin.u16Height);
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
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1)) || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0x7))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 8 alignment with YUV422 format. width = %d\n", __FUNCTION__, 741, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_PACK;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1)) || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV420 format. width = %d\n", __FUNCTION__, 751, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_NV12;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1)) || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 SP format. width = %d\n", __FUNCTION__, 761, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER;
                break;
            default:
                ISPMID_ERR("[VPEISP]%s@%d, Un-supported output format\n", __FUNCTION__, 768);
                return 0;
        }
    }
    tCfg.nPhysAddr[0] = pstDmaCfg->u64PhyAddr[0];
    tCfg.nPhysAddr[1] = pstDmaCfg->u64PhyAddr[1];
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
        ISPMID_ERR("[VPEISP]%s@%d, ExtDmaPortConfig Fail\n", __FUNCTION__, 788);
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
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 805, (unsigned long)pCtx, (unsigned long)pstDmaCfg);
        return 0;
    }
    ISPMID_INFO("[VPEISP]%s Ctx: %lx, PortEn: %d, Addr:(0x%lx, 0x%lx), Pitch:(0x%lx, 0x%lx)\n", __FUNCTION__, (unsigned long)pCtx, pstDmaCfg->bDmaPortEn, (unsigned long)pstDmaCfg->u64PhyAddr[0], (unsigned long)pstDmaCfg->u64PhyAddr[1], pstDmaCfg->u32Stride[0], pstDmaCfg->u32Stride[1]);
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
    tCfg.nPhysAddr[0] = pstDmaCfg->u64PhyAddr[0];
    tCfg.nPhysAddr[1] = pstDmaCfg->u64PhyAddr[1];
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
        ISPMID_ERR("[VPEISP]%s@%d, IrDmaPortConfig Fail\n", __FUNCTION__, 854);
        return 0;
    }
    return bRet;
}

MS_BOOL _MHalIspInit(void *pCtx, MHalVpeTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, MS_U32 nWidth, MS_U32 nHeight)
{
    CameraPixelFormat_e CVar1;
    CameraMode_e CVar4;
    bool bVar5;
    CameraOpenAttr_t tAttr;

    memset(&tAttr,0,0x58);
    tAttr.nCropWidth = nWidth;
    tAttr.nCropHeight = nHeight;
    tAttr.eBayerID = _MHalVpeIspPixelFormatToBayerID(ePixelFmt);
    CVar1 = _MHalVpeIspPixelFormatToBPP(ePixelFmt,eDataPrecision,eMode,*(MS_U32 *)((int)pCtx + 0x90));
    tAttr.ePixelFmt = CVar1;
    tAttr.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ePixelFmt);
    tAttr.ptMemAlloc = (CameraMemAlloctor_t *)((int)pCtx + 0x1c);
    tAttr.nSerialCh = *(u32 *)((int)pCtx + 0x34);
    tAttr.nOutCropWidth = nWidth;
    tAttr.nOutCropHeight = nHeight;
    tAttr.nOutWidth = nWidth;
    tAttr.nOutHeight = nHeight;
    tAttr.nSensorID = *(u32 *)((int)pCtx + 0x88);
    tAttr.n3DNRLevel = *(u32 *)((int)pCtx + 0x38);
    tAttr.eRotationType = *(CameraRotationType_e *)((int)pCtx + 0x3c);
    tAttr.eHdrType = *(CameraHDRType_e *)((int)pCtx + 0x30);
    tAttr.u8ForceIspSclAckEnable = *(u8 *)((int)pCtx + 0x8c);
    tAttr.eChGroupID = *(CameraChGroup_e *)((int)pCtx + 0x94);
    tAttr.eChSync3AType = *(CameraSync3AType_e *)((int)pCtx + 0x98);
    tAttr.bHdrDivModeEn = *(u32 *)((int)pCtx + 0x9c);
    tAttr.eHdrDivFrameType = *(CameraHdrFrameType_e *)((int)pCtx + 0xa0);
    memcpy(&tAttr.tIspSnrEarlyInitParam,(void *)((int)pCtx + 0x40),0x48);
    if (CVar1 == eCameraPixelFormat_Invalid)
    {
        ISPMID_LOG(ISP_LOG_ERR, "[%s] line:%d!\n",__FUNCTION__,0x397);
        return 0;
    }
    CamOsMutexLock(&g_MhalIspMutexLock);
    if (eMode == E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE)
    {
        tAttr.eMode = eFrameModeNoHDR;
        if ((*(int *)((int)pCtx + 0x30) != 0) && (*(int *)((int)pCtx + 0x30) != 3))
            tAttr.eMode = eFrameModeHDR;
    LAB_00046a8a:
        bVar5 = MhalCameraOpen(&tAttr) == 0;
    }
    else
    {
        if (eMode == E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE)
        {
            CVar4 = eRealTimeModeNoHDR;
            switch (*(u32 *)((int)pCtx + 0x30))
            {
                case 0:
                case 3:
                    tAttr.eMode = CVar4;
                    goto LAB_00046a8a;
                case 1:
                case 2:
                case 4:
                    tAttr.nHdrBufAddrByMI = 0;
                    tAttr.eMode = eRealTimeModeHDR;
                    goto LAB_00046a8a;
                default:
                    if ((IspLogGetEn() & 2) == 0)
                    {
                        bVar5 = false;
                        CamOsMutexUnlock(&g_MhalIspMutexLock);
                        return bVar5;
                    }
                    CamOsPrintf("HDR mode %d not supported.\n", *(u32 *)((int)pCtx + 0x30));
            }
        }
        else if (eMode == E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE)
        {
            CVar4 = eFrameModeYUV;
            tAttr.eMode = CVar4;
            goto LAB_00046a8a;
        }
        bVar5 = false;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return bVar5;
}

MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg)
{
    u32 uVar2;
    u32 uVar3;

    if (pCtx == NULL)
    {
        uVar2 = IspLogGetEn();
        if (!(uVar2 & 0x2))
            return 0;
        uVar3 = 0x3f0;
    }
    else
    {
        if (pCfg->eInput != E_MHAL_VPE_INPUT_MODE_INVALID)
        {
            *(u32 *)pCtx = 0;
            *(u32 *)((int)pCtx + 4) = 0;
            *(MS_S32 *)((int)pCtx + 8) = pCfg->u32Width;
            *(MS_S32 *)((int)pCtx + 0xc) = pCfg->u32Height;
            *(MHalPixelFormat_e *)((int)pCtx + 0x14) = pCfg->ePixelFormat;
            *(MHalDataPrecision_e *)((int)pCtx + 0x18) = pCfg->eDataPrecision;
            *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10) = pCfg->eInput;
            *(MHalHDRType_e *)((int)pCtx + 0x30) = pCfg->eHDRMode;
            *(MS_U32 *)((int)pCtx + 0x38) = pCfg->u323DNRLevel;
            *(MS_U32 *)((int)pCtx + 0x90) = pCfg->u32DmaFbcEnable;
            *(MS_U32 *)((int)pCtx + 0x9c) = pCfg->bHDRLinearCapModeEn;
            uVar2 = (pCfg->u32HDRLinearFrameID == 0) ? 2 : (pCfg->u32HDRLinearFrameID == 1);
            *(u32 *)((int)pCtx + 0xa0) = uVar2;
            ISPMID_LOG(ISP_LOG_INFO, "%s ImgW=%d, ImgH=%d eMode:%d\n",__FUNCTION__, *(u32 *)((int)pCtx + 8),*(u32 *)((int)pCtx + 0xc), *(u32 *)((int)pCtx + 0x10));
            if (2 >= *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10) - E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE)
                return _MHalIspInit(pCtx,*(MHalVpeTopInputMode_e *)((int)pCtx + 0x10), *(MHalPixelFormat_e *)((int)pCtx + 0x14), *(MHalDataPrecision_e *)((int)pCtx + 0x18),*(MS_U32 *)((int)pCtx + 8), *(MS_U32 *)((int)pCtx + 0xc));
            return 1;
        }
        uVar2 = IspLogGetEn();
        if (!(uVar2 & 0x2))
            return 0;
        uVar3 = 0x3f6;
    }
    CamOsPrintf("[%s] line:%d!\n", __FUNCTION__, uVar3);
    return 0;
}

MS_S32 MHalVpeGetISPApiData(MS_U32 nChannel, MS_U32 nCtlID, void *pData, MS_U32 u32DataLen)
{
    MS_U32 *pData_00;

    pData_00 = (MS_U32 *)CamOsMemAlloc(u32DataLen + 4);
    *pData_00 = u32DataLen;
    if (nCtlID == 0x2e0e)
    {
        memcpy(pData_00 + 1,pData,u32DataLen);
    }
    MHalIspApiGet(nChannel,nCtlID,u32DataLen,pData_00);
    memcpy(pData,pData_00 + 1,u32DataLen);
    CamOsMemRelease(pData_00);
    return 1;
}

MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap)
{
    MS_BOOL bRet = 1;

    if (!pCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1113);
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
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1143);
        return 0;
    }
    if (!pstMetaBuffer->MetaVal)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1149);
        return 0;
    }
    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIspAssignMetadataBuffer(ctx->uIspCh, (CameraMetadataBufferInfo_t *)pstMetaBuffer))
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1160);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return bRet;
}

MS_S32 MHalIspApiSet(MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(nChannel,nCtlID,nSize,pData);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspApiGet(MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(nChannel,nCtlID,nSize,pData);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo)
{
    MS_BOOL bRet = 1;
    CameraSetFramePts_t tSetFramePts;

    if (!pCtx || !pstFrameInfo)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1212);
        return 0;
    }
    CamOsMutexLock(&g_MhalIspMutexLock);
    tSetFramePts.u64NextPTS = pstFrameInfo->u64NextPTS;
    tSetFramePts.pTempMhalCmdQ = pstCmdQInfo;
    if (CameraIsp_SetNextFramePTS(&tSetFramePts))
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1224);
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
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1242);
        return 0;
    }
    if (!ptVpeIspSnrEarlyInitParam->u32Size)
    {
        memset(&pTempCtx->tIspSnrEarlyInitParam, 0, sizeof(MhalVpeIspSensorEarlyInitParam_t));
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1249);
        return 0;
    }
    memcpy(&pTempCtx->tIspSnrEarlyInitParam, ptVpeIspSnrEarlyInitParam, sizeof(MhalVpeIspSensorEarlyInitParam_t));
    return bRet;
}

MS_BOOL MHalVpeIspInit(void)
{
    MS_BOOL bRet = 1;

    if (gVpeIspInit == E_ISP_INIT_BY_CREATE)
        return bRet;

    if (CameraInit())
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 1266);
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

MS_S32 MHalIspCus3aGetAfStats(MS_U32 Channel, CusAFStats_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(Channel,0x2e0d,0x1b00,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aSetAfWindow(MS_U32 Channel, CusAFWin_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(Channel,0x2e0e,0x14,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aGetAfWindow(MS_U32 Channel, CusAFWin_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(Channel,0x2e0e,0x14,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aSetAfFilter(MS_U32 Channel, CusAFFilter_t *data)
{
    MS_S32 MVar1;
    CusAFFilter_Geo_t strTmp;

    CamOsMutexLock(&g_MhalIspMutexLock);
    memcpy(&strTmp,data,0x54);
    MVar1 = MHalIspCus3aSetAfFilterGeo(Channel,&strTmp);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return MVar1;
}

MS_S32 MHalIspCus3aGetAfFilter(MS_U32 Channel, CusAFFilter_t *data)
{
    MS_S32 MVar1;
    CusAFFilter_Geo_t strTmp;

    CamOsMutexLock(&g_MhalIspMutexLock);
    MVar1 = MHalIspCus3aGetAfFilterGeo(Channel,&strTmp);
    memcpy(data,&strTmp,0x54);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return MVar1;
}

MS_S32 MHalIspCus3aSetAfFilterGeo(MS_U32 Channel, CusAFFilter_Geo_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(Channel,0x2e0f,0x8c,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aGetAfFilterGeo(MS_U32 Channel, CusAFFilter_Geo_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(Channel,0x2e0f,0x8c,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aSetAfFilterSq(MS_U32 Channel, CusAFFilterSq_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(Channel,0x2e10,0x34,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aGetAfFilterSq(MS_U32 Channel, CusAFFilterSq_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(Channel,0x2e10,0x34,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aSetAfRoiMode(MS_U32 Channel, CusAFRoiMode_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(Channel,0x2e11,8,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aGetAfRoiMode(MS_U32 Channel, CusAFRoiMode_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(Channel,0x2e11,8,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aGetAfStatus(MS_U32 Channel, CusAFInfo_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(Channel,0x2e20,0x10,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

MS_S32 MHalIspCus3aSetAfParam(MS_U32 Channel, CusAfResult_t *data)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(Channel,0x2e21,0xc,data);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

void *MHalIspRegisterCallback(MHalIspIrqID_e eId, MHalIspCallback_fp fp, void *pData)
{
    ISRCB_ID_e eID;

    if (eId == E_MHAL_ISP_CH0_FRAME_START)
    {
        eID = eISRCB_ID_ISP_VIF0_FRAME_START;
    }
    else if (eId == E_MHAL_ISP_CH1_FRAME_START)
    {
        eID = eISRCB_ID_ISP_VIF1_FRAME_START;
    }
    else if (eId == E_MHAL_ISP_CH0_FRAME_DONE)
    {
        eID = eISRCB_ID_ISP_VIF0_FRAME_END;
    }
    else if (eId != E_MHAL_ISP_CH1_FRAME_DONE)
    {
        if (eId != E_MHAL_ISP_AF_STATIS_DONE)
            return NULL;
        eID = eISRCB_ID_ISP_AF_DONE;
    }
    else
        eID = eISRCB_ID_ISP_VIF1_FRAME_END;
    return ISRCB_RegisterCallback(eID,fp,pData);
}

void MHalIspUnRegisterCallback(void *pHnd)
{
    ISRCB_UnRegisterCallback(pHnd);
}

