#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../vpe/drv/pub/mhal_vpe_common.h"
#include "../../pub/mhal_vpe_isp.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_io.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../../ispalgo/hal/infinity6b0/pub/mi_isp_iq_datatype.h"

typedef struct
{
    unsigned int uCropX;
    unsigned int uCropY;
    unsigned int uImgW;
    unsigned int uImgH;
    MHalVpeTopInputMode_e eMode;
    MHalPixelFormat_e ePixelFmt;
    MHalDataPrecision_e eDataPrecision;
    MHalAllocPhyMem_t MemAlloc;
    MHalHDRType_e eHDRMode;
    unsigned int uIspCh;
    unsigned int u3DNRLevel;
    MHalVpeIspRotationType_e eRotationType;
    MhalVpeIspSensorEarlyInitParam_t tIspSnrEarlyInitParam;
    unsigned int uSensorBindID;
    unsigned char u8ForceIspSclAckEnable;
    unsigned int u32DmaFbcEnable;
} MHalVpeCtx_t;

unsigned char MHalVpeCreateIspInstance(const MHalAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);
unsigned char MHalVpeDestroyIspInstance(void *pCtx);
CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalVpeTopInputMode_e eMode, unsigned int u32DmaFbcEn);
CameraBayerID_e _MHalVpeIspPixelFormatToBayerID(MHalPixelFormat_e eFmt);
CameraYuvOrder_e _MHalVpeIspPixelFormatToYuvOrder(MHalPixelFormat_e eFmt);
unsigned char _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
unsigned char _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
unsigned char _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
inline unsigned char _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
unsigned char MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
unsigned char MHalVpeIspDbgLevel(void *p);
unsigned char MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);
unsigned char MHalVpeIspGetIrqNum(unsigned int *piIrqNum);
unsigned char MHalVpeIspEnableIrq(MHalVpeIspIrqMode_e eMode, unsigned int u32Enable);
unsigned char MHalVpeIspClearIrq(MHalVpeIspIrqMode_e eMode);
MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHalVpeIspIrqMode_e eMode);
unsigned char MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
unsigned char MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg);
unsigned char _MHalIspInit(void *pCtx, MHalVpeTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, unsigned int nWidth, unsigned int nHeight);
unsigned char MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);
int MHalVpeGetISPApiData(unsigned int nChannel, unsigned int nCtlID, void *pData, unsigned int u32DataLen);
unsigned char MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap);
long long unsigned int _MHalVpeIspGetSystemTimeStamp(void);
unsigned char MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer);
int MHalIspApiSet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData);
int MHalIspApiGet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData);
unsigned char MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
unsigned char MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);
unsigned char MHalVpeIspInit(void);
unsigned char MHalVpeIspDeInit(void);

unsigned char gbIspDbgLevel;

static DrvIspInitType_e gVpeIspInit;

void *gpVpeIoBase;

CamOsMutex_t g_MhalIspMutexLock;
unsigned int g_nIsMhalIspMutexInitedCounter;

#define VPEISP_IS_ROT_90_270(eRot) ((eRot) == E_MHAL_ISP_ROTATION_90 || (eRot) == E_MHAL_ISP_ROTATION_270 \
                                    || (eRot) == E_MHAL_ISP_ROTATION_90_MIRROR || (eRot) == E_MHAL_ISP_ROTATION_270_MIRROR)

unsigned char MHalVpeCreateIspInstance(const MHalAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx)
{
    void *pvVar1;
    MHalAllocPhyMem_t *pMVar2;
    MHalVpeSensorID_e MVar4;
    int iVar5;
    u32 *puVar6;
    void **pp_Var3;

    pvVar1 = CamOsMemAlloc(0x94);
    *pCtx = pvVar1;
    __memzero(pvVar1,0x94);
    if (gpVpeIoBase == NULL)
    {
        gpVpeIoBase = (void *)0xfd000000;
    }
    pvVar1 = *pCtx;
    *(u32 *)((int)pvVar1 + 0x3c) = 0;
    *(MHalVpeIspChannel_e *)((int)pvVar1 + 0x34) = pstCfg->eIspCh;
    MVar4 = pstCfg->eSensorBind;
    if (MVar4 == E_MHAL_VPE_SENSOR_INVALID)
    {
        iVar5 = -1;
    }
    else
    {
        if (E_MHAL_VPE_SENSOR3 < MVar4)
        {
            *(u32 *)((int)pvVar1 + 0x88) = 0;
            goto LAB_0003d83e;
        }
        iVar5 = MVar4 - E_MHAL_VPE_SENSOR0;
    }
    *(int *)((int)pvVar1 + 0x88) = iVar5;
LAB_0003d83e:
    pMVar2 = pstAlloc;
    puVar6 = (u32 *)((int)pvVar1 + 0x1c);
    do
    {
        pp_Var3 = &pMVar2->free;
        *puVar6 = pMVar2->alloc;
        pMVar2 = (MHalAllocPhyMem_t *)pp_Var3;
        puVar6 = puVar6 + 1;
    } while ((MHalAllocPhyMem_t *)pp_Var3 != pstAlloc + 1);
    *(MS_BOOL *)((int)pvVar1 + 0x8c) = pstCfg->bForceIspSclAckEnable;
    if (g_nIsMhalIspMutexInitedCounter == 0)
    {
        CamOsMutexInit(&g_MhalIspMutexLock);
    }
    g_nIsMhalIspMutexInitedCounter = g_nIsMhalIspMutexInitedCounter + 1;
    return 1;
}

unsigned char MHalVpeDestroyIspInstance(void *pCtx)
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

CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalVpeTopInputMode_e eMode, unsigned int u32DmaFbcEn)
{
    static const s8 s8Bpp[4] = {1, 2, 3, 3};
    CameraPixelFormat_e CVar1;

    if (eFmt < E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264)
    {
        if ((E_MHAL_PIXEL_FRAME_YUV_MST_420 < eFmt) || (eFmt == E_MHAL_PIXEL_FRAME_YUV422_YUYV))
        {
            CVar1 = eCameraPixelFormat_YUYV;
            goto LAB_0003d8d4;
        }
        if (eFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            CVar1 = eCameraPixelFormat_NV12;
            goto LAB_0003d8d4;
        }
    }
    else if (eFmt - E_MHAL_PIXEL_FRAME_RGB_BAYER_RG < 0xc)
    {
        if (eDataPrecision - E_MHAL_DATA_PRECISION_10BPP < 4)
        {
            CVar1 = (CameraPixelFormat_e)s8Bpp[eDataPrecision - E_MHAL_DATA_PRECISION_10BPP];
        }
        else
        {
            CVar1 = eCameraPixelFormat_Bayer8BPP;
        }
        goto LAB_0003d8d4;
    }
    CVar1 = eCameraPixelFormat_Invalid;
LAB_0003d8d4:
    if (((u32DmaFbcEn != 0) && (eMode == E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE)) && ((u32)(CVar1 + eCameraPixelFormat_Invalid) < 2))
    {
        CVar1 = eCameraPixelFormat_BayerFbc12;
    }
    return CVar1;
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

unsigned char _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    u8 uVar1;
    u32 uVar2;
    int iVar3;
    u32 u32PhyAddr;

    if ((pCtx == NULL) || (pstDmaCfg == NULL))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] line: %d, Ctx=%p, Cfg=%p\n",__FUNCTION__,0x12d,pCtx, pstDmaCfg);
        }
    }
    else
    {
        uVar1 = CameraIspCheckExtDmaRequestFromTool(*(u32 *)((int)pCtx + 0x34),&u32PhyAddr);
        if (uVar1 != 0)
        {
            pstDmaCfg->enFormat = E_MHAL_PIXEL_FRAME_YUV422_YUYV;
            pstDmaCfg->bDmaPortEn = 1;
            *(u32 *)pstDmaCfg->u64PhyAddr = u32PhyAddr;
            *(u32 *)((int)pstDmaCfg->u64PhyAddr + 4) = 0;
            *(u32 *)(pstDmaCfg->u64PhyAddr + 1) = u32PhyAddr;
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
    }
    return 0;
}

unsigned char _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    u8 uVar1;
    u8 uVar2;
    int iVar3;
    MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg;
    CameraRawFetchNode_e eNode;
    u32 uVar4;
    MHalPixelFormat_e eFmt;
    CameraRawFetchCfg_t tCfg;
    MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

    eFmt = *(MHalPixelFormat_e *)((int)pCtx + 0x14);
    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(eFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP (eFmt,*(MHalDataPrecision_e *)((int)pCtx + 0x18), *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10),*(u32 *)((int)pCtx + 0x90));
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(eFmt);
    tCfg.nPitch = (pstProcessCfg->stVidInfo).u32Stride[0];
    uVar1 = 0;
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.nWidth = *(u32 *)((int)pCtx + 8);
    tCfg.nStartX = 0;
    tCfg.nHeight = *(u32 *)((int)pCtx + 0xc);
    tCfg.nPhysAddr = (u32)(pstProcessCfg->stVidInfo).u64PhyAddr[0];
    tCfg.eHdrType = *(CameraHDRType_e *)((int)pCtx + 0x30);
    CameraChangeMhalCmdqIF(pstCmdQInfo,0);
    iVar3 = CameraContextSwitch(*(u32 *)((int)pCtx + 0x34),(pstProcessCfg->stVidInfo).u64MetaInfo);
    if (iVar3 != 0) goto LAB_0003e02c;
    if ((pstProcessCfg->stIrDmaCfg).bDmaPortEn == 1)
    {
        uVar1 = MHalVpeIspIrDmaPortConfig(pCtx,&pstProcessCfg->stIrDmaCfg);
    }
    else
    {
        uVar1 = 1;
    }
    if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn == 1) && (iVar3 = CameraCheckExtWdma420(), iVar3 != 0))
    {
        pstDmaCfg = &pstProcessCfg->stExtDmaCfg;
LAB_0003dfc2:
        uVar1 = MHalVpeIspExtDmaPortConfig(pCtx,pstDmaCfg);
    }
    else
    {
        iVar3 = CameraCheckExtWdma420();
        if (iVar3 != 0)
        {
            __memzero(&tExtDmaCfg,0x48);
            uVar2 = _MHalIspCheckExtDmaRequestFromTool(pCtx,&tExtDmaCfg);
            if (uVar2 != 0)
            {
                pstDmaCfg = &tExtDmaCfg;
                goto LAB_0003dfc2;
            }
        }
    }
    if (*(u32 *)((int)pCtx + 0x30) < 6)
    {
        uVar4 = 1 << (*(u32 *)((int)pCtx + 0x30) & 0xff);
        if ((uVar4 & 0x29) == 0)
        {
            if ((uVar4 & 6) == 0)
            {
                uVar1 = 0;
                goto LAB_0003e02c;
            }
            CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD,&tCfg);
            CameraRawFetchTrigger(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD);
            tCfg.nPhysAddr = (pstProcessCfg->stVidInfo).u32Stride[0] * tCfg.nHeight + tCfg.nPhysAddr;
            CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P1HEAD,&tCfg);
            uVar4 = *(u32 *)((int)pCtx + 0x34);
            eNode = eRawFetchNode_P1HEAD;
        }
        else
        {
            CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD,&tCfg);
            uVar4 = *(u32 *)((int)pCtx + 0x34);
            eNode = eRawFetchNode_P0HEAD;
        }
        CameraRawFetchTrigger(uVar4,eNode);
    }
    else
    {
        uVar1 = 0;
    }
LAB_0003e02c:
    CameraChangeMhalCmdqIF(NULL,0);
    return uVar1;
}

unsigned char _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    u8 uVar1;
    int iVar2;
    MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg;
    MHalPixelFormat_e eFmt;
    CameraRawFetchCfg_t tCfg;
    MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

    eFmt = *(MHalPixelFormat_e *)((int)pCtx + 0x14);
    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(eFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP (eFmt,*(MHalDataPrecision_e *)((int)pCtx + 0x18), *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10),*(u32 *)((int)pCtx + 0x90));
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(eFmt);
    tCfg.nPitch = (pstProcessCfg->stVidInfo).u32Stride[0];
    uVar1 = 0;
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.nWidth = *(u32 *)((int)pCtx + 8);
    tCfg.nStartX = 0;
    tCfg.nHeight = *(u32 *)((int)pCtx + 0xc);
    tCfg.nPhysAddr = (u32)(pstProcessCfg->stVidInfo).u64PhyAddr[0];
    tCfg.eHdrType = *(CameraHDRType_e *)((int)pCtx + 0x30);
    CameraChangeMhalCmdqIF(pstCmdQInfo,0);
    iVar2 = CameraContextSwitch(*(u32 *)((int)pCtx + 0x34),(pstProcessCfg->stVidInfo).u64MetaInfo);
    if (iVar2 != 0) goto LAB_0003de28;
    if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn == 1) && (iVar2 = CameraCheckExtWdma420(), iVar2 != 0))
    {
        pstDmaCfg = &pstProcessCfg->stExtDmaCfg;
LAB_0003de08:
        uVar1 = MHalVpeIspExtDmaPortConfig(pCtx,pstDmaCfg);
    }
    else
    {
        iVar2 = CameraCheckExtWdma420();
        if (iVar2 != 0)
        {
            __memzero(&tExtDmaCfg,0x48);
            uVar1 = _MHalIspCheckExtDmaRequestFromTool(pCtx,&tExtDmaCfg);
            if (uVar1 != 0)
            {
                pstDmaCfg = &tExtDmaCfg;
                goto LAB_0003de08;
            }
        }
        uVar1 = 1;
    }
    CameraRawFetch(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD,&tCfg);
    CameraRawFetchTrigger(*(u32 *)((int)pCtx + 0x34),eRawFetchNode_P0HEAD);
LAB_0003de28:
    CameraChangeMhalCmdqIF(NULL,0);
    return uVar1;
}

inline unsigned char _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 1;

    return bRet;
}

unsigned char MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    u8 uVar1;
    int iVar2;
    u32 uVar3;

    if (*(int *)((int)pCtx + 0x10) == 3)
    {
        if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn != 0) || ((pstProcessCfg->stIrDmaCfg).bDmaPortEn != 0))
        {
            CamOsMutexLock(&g_MhalIspMutexLock);
            CameraChangeMhalCmdqIF(pstCmdQInfo,1);
            if ((pstProcessCfg->stIrDmaCfg).bDmaPortEn == 1)
            {
                uVar1 = MHalVpeIspIrDmaPortConfig(pCtx,&pstProcessCfg->stIrDmaCfg);
            }
            else
            {
                uVar1 = 1;
            }
            if (((pstProcessCfg->stExtDmaCfg).bDmaPortEn == 1) && (iVar2 = CameraCheckExtWdma420(), iVar2 != 0))
            {
                uVar1 = MHalVpeIspExtDmaPortConfig(pCtx,&pstProcessCfg->stExtDmaCfg);
            }
            CameraContextSwitch(*(u32 *)((int)pCtx + 0x34),(pstProcessCfg->stVidInfo).u64MetaInfo);
            CamOsMutexUnlock(&g_MhalIspMutexLock);
            return uVar1;
        }
    }
    else
    {
        uVar3 = *(u32 *)((int)pCtx + 0x14);
        if (uVar3 < 0x11)
        {
            if (0xd < uVar3)
            {
LAB_0003e0c6:
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1c) < 0)
                {
                    CamOsPrintf("Input YUV422 mode");
                }
                uVar1 = _MHalVpeIspProcessYUV422(pCtx,pstCmdQInfo,pstProcessCfg);
                return uVar1;
            }
            if (uVar3 == 4)
            {
                uVar3 = IspLogGetEn();
                if ((uVar3 & 2) == 0)
                {
                    return 0;
                }
                CamOsPrintf("Unknown input type");
                return 0;
            }
            if (uVar3 == 0xb)
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1c) < 0)
                {
                    CamOsPrintf("Input YUV420 mode");
                }
            }
            else if (uVar3 == 0) goto LAB_0003e0c6;
        }
        else if ((uVar3 - 0x28 < 0xc) && (*(int *)((int)pCtx + 0x10) == 2))
        {
            _MHalVpeIspProcessBayer(pCtx,pstCmdQInfo,pstProcessCfg);
        }
    }
    return 1;
}

unsigned char MHalVpeIspDbgLevel(void *p)
{
    MS_BOOL bRet = 1;

    gbIspDbgLevel = *(MS_BOOL *)p;

    return bRet;
}

unsigned char MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx || !pCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 580, (unsigned long)pCtx, (unsigned long)pCfg);
        return 0;
    }

    ctx->eRotationType = pCfg->enRotType;
    ISPMID_INFO("[VPEISP]%s Inst %hu Ret:%hhd enRot:%d RotationType:%d\n", __FUNCTION__, pCtx, bRet, pCfg->enRotType, ctx->eRotationType);

    return bRet;
}

unsigned char MHalVpeIspGetIrqNum(unsigned int *piIrqNum)
{
    MS_BOOL bRet = 1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    if (CameraIsp_GetIrqNum(piIrqNum))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 599);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    ISPMID_INFO("[VPEISP]%s IrqNum = %lu, Ret = %hhd\n", __FUNCTION__, *piIrqNum, bRet);

    return bRet;
}

unsigned char MHalVpeIspEnableIrq(MHalVpeIspIrqMode_e eMode, unsigned int u32Enable)
{
    int iVar1;
    u32 uVar2;
    u8 uVar3;

    CamOsMutexLock(&g_MhalIspMutexLock);
    iVar1 = CameraIspEnableIrq(eMode,u32Enable);
    if (iVar1 == 0)
    {
        uVar3 = 1;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((uVar2 & 2) == 0)
        {
            uVar3 = 0;
        }
        else
        {
            uVar3 = 0;
            CamOsPrintf("[%s] %d Error!\n",__FUNCTION__,0x267);
        }
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1c) < 0)
    {
        CamOsPrintf("[VPEISP]%s@%d eMode = %lx, Enable = %lu, Ret:%hhd\n",__FUNCTION__,0x26d, eMode,u32Enable,uVar3);
    }
    return uVar3;
}

unsigned char MHalVpeIspClearIrq(MHalVpeIspIrqMode_e eMode)
{
    MS_BOOL bRet = 1;

    ISPMID_INFO("[VPEISP]%s Ret:%hhd\n", __FUNCTION__, bRet);

    return bRet;
}

MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHalVpeIspIrqMode_e eMode)
{
    CameraIrqStatus_e eIrqstat = E_CAMERA_IRQ_NONE;

    if (CameraIspCheckIrq((CameraIrqMode_e)eMode, &eIrqstat))
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 640);
    ISPMID_INFO("[VPEISP]%s eMode = %lx IrqStat = %d\n", __FUNCTION__, eMode, eIrqstat);

    return (MHalVpeIspIrqStatus_e)eIrqstat;
}

unsigned char MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawStoreCfg_t tCfg;

    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 658, (unsigned long)pCtx, (unsigned long)pstDmaCfg);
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
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 8 alignment with YUV422 format. width = %d\n", __FUNCTION__, 734, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_PACK;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1)) || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV420 format. width = %d\n", __FUNCTION__, 744, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_NV12;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1)) || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 SP format. width = %d\n", __FUNCTION__, 754, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER;
                break;
            default:
                ISPMID_ERR("[VPEISP]%s@%d, Un-supported output format\n", __FUNCTION__, 761);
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
        ISPMID_ERR("[VPEISP]%s@%d, ExtDmaPortConfig Fail\n", __FUNCTION__, 781);
        return 0;
    }
    return bRet;
}

unsigned char MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawStoreCfg_t tCfg;

    memset(&tCfg, 0, sizeof(tCfg));
    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%lx, Cfg=%lx\n", __FUNCTION__, 800, (unsigned long)pCtx, (unsigned long)pstDmaCfg);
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
        ISPMID_ERR("[VPEISP]%s@%d, IrDmaPortConfig Fail\n", __FUNCTION__, 847);
        return 0;
    }
    return bRet;
}

unsigned char _MHalIspInit(void *pCtx, MHalVpeTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, unsigned int nWidth, unsigned int nHeight)
{
    u8 uVar2;
    CameraPixelFormat_e CVar3;
    u32 uVar4;
    int iVar5;
    CameraOpenAttr_t tAttr;

    uVar2 = false;
    __memzero(&tAttr,0xa0);
    tAttr.nCropWidth = nWidth;
    tAttr.nCropX = 0;
    tAttr.nCropY = 0;
    tAttr.nCropHeight = nHeight;
    tAttr.eBayerID = _MHalVpeIspPixelFormatToBayerID(ePixelFmt);
    CVar3 = _MHalVpeIspPixelFormatToBPP(ePixelFmt,eDataPrecision,eMode,*(u32 *)((int)pCtx + 0x90));
    tAttr.ePixelFmt = CVar3;
    tAttr.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ePixelFmt);
    tAttr.ptMemAlloc = (CameraMemAlloctor_t *)((int)pCtx + 0x1c);
    tAttr.nSerialCh = *(u32 *)((int)pCtx + 0x34);
    tAttr.nOutCropWidth = nWidth;
    tAttr.nOutWidth = nWidth;
    tAttr.nSensorID = *(u32 *)((int)pCtx + 0x88);
    tAttr.nOutCropX = 0;
    tAttr.nOutCropY = 0;
    tAttr.n3DNRLevel = *(u32 *)((int)pCtx + 0x38);
    tAttr.nOutCropHeight = nHeight;
    tAttr.nOutHeight = nHeight;
    tAttr.eRotationType = *(CameraRotationType_e *)((int)pCtx + 0x3c);
    tAttr.eHdrType = *(CameraHDRType_e *)((int)pCtx + 0x30);
    tAttr.u8ForceIspSclAckEnable = *(u8 *)((int)pCtx + 0x8c);
    memcpy(&tAttr.tIspSnrEarlyInitParam,(void *)((int)pCtx + 0x40),0x48);
    if (CVar3 == eCameraPixelFormat_Invalid)
    {
        uVar4 = IspLogGetEn();
        uVar2 = (u8)(uVar4 & 2);
        if ((uVar4 & 2) != 0)
        {
            CamOsPrintf("[%s] line:%d!\n",__FUNCTION__,0x38c);
            uVar2 = 0;
        }
        goto LAB_0003e24e;
    }
    CamOsMutexLock(&g_MhalIspMutexLock);
    if (eMode == E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE)
    {
        if ((*(int *)((int)pCtx + 0x30) == 0) || (*(int *)((int)pCtx + 0x30) == 3))
        {
            tAttr.eMode = eFrameModeNoHDR;
        }
        else
        {
            tAttr.eMode = eFrameModeHDR;
        }
LAB_0003e220:
        iVar5 = MhalCameraOpen(&tAttr);
        uVar2 = iVar5 == 0;
    }
    else if (eMode == E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE)
    {
        if (*(u32 *)((int)pCtx + 0x30) < 5)
        {
            uVar4 = 1 << (*(u32 *)((int)pCtx + 0x30) & 0xff);
            if ((uVar4 & 0x16) == 0)
            {
                if ((uVar4 & 9) == 0) goto LAB_0003e22e;
                tAttr.eMode = eRealTimeModeNoHDR;
            }
            else
            {
                tAttr.eMode = eRealTimeModeHDR;
                tAttr.nHdrBufAddrByMI = 0;
            }
            goto LAB_0003e220;
        }
LAB_0003e22e:
        uVar4 = IspLogGetEn();
        if ((uVar4 & 2) == 0)
        {
            uVar2 = false;
        }
        else
        {
            uVar2 = false;
            CamOsPrintf("HDR mode %d not supported.\n",*(u32 *)((int)pCtx + 0x30));
        }
    }
    else if (eMode == E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE)
    {
        tAttr.eMode = eFrameModeYUV;
        goto LAB_0003e220;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
LAB_0003e24e:
    if (0)
    {
    }
    return uVar2;
}

unsigned char MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg)
{
    u8 uVar1;
    u32 uVar2;
    int a2;

    if (pCtx == NULL)
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
        {
            return 0;
        }
        a2 = 0x3e5;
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
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1c) < 0)
            {
                CamOsPrintf("%s ImgW=%d, ImgH=%d eMode:%d\n",__FUNCTION__,*(int *)((int)pCtx + 8) ,*(int *)((int)pCtx + 0xc),*(int *)((int)pCtx + 0x10));
            }
            if (2 < *(MHalVpeTopInputMode_e *)((int)pCtx + 0x10) - E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE )
            {
                return 1;
            }
            uVar1 = _MHalIspInit(pCtx,*(MHalVpeTopInputMode_e *)((int)pCtx + 0x10), *(MHalPixelFormat_e *)((int)pCtx + 0x14), *(MHalDataPrecision_e *)((int)pCtx + 0x18),*(u32 *)((int)pCtx + 8), *(u32 *)((int)pCtx + 0xc));
            return uVar1;
        }
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
        {
            return 0;
        }
        a2 = 0x3eb;
    }
    CamOsPrintf("[%s] line:%d!\n",__FUNCTION__,a2);
    return 0;
}

int MHalVpeGetISPApiData(unsigned int nChannel, unsigned int nCtlID, void *pData, unsigned int u32DataLen)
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

unsigned char MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap)
{
    MS_BOOL bRet = 1;

    if (!pCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1096);
        return 0;
    }

    pstCap->u32MetadataBufferSize = 0x1B00;

    return bRet;
}

long long unsigned int _MHalVpeIspGetSystemTimeStamp(void)
{
    CamOsTimespec_t stRes;
    MS_U64 u64TimeStamp;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = (MS_U64)stRes.nSec * 1000000 + stRes.nNanoSec / 1000;

    return u64TimeStamp;
}

unsigned char MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx || !pstMetaBuffer)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1126);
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
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1143);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return bRet;
}

int MHalIspApiSet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiSet(nChannel,nCtlID,nSize,pData);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

int MHalIspApiGet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData)
{
    s32 sVar1;

    CamOsMutexLock(&g_MhalIspMutexLock);
    sVar1 = MS_CAM_IspApiGet(nChannel,nCtlID,nSize,pData);
    CamOsMutexUnlock(&g_MhalIspMutexLock);
    return sVar1;
}

unsigned char MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo)
{
    MS_BOOL bRet = 1;
    CameraSetFramePts_t tSetFramePts;

    if (!pCtx || !pstFrameInfo)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1195);
        return 0;
    }

    CamOsMutexLock(&g_MhalIspMutexLock);
    tSetFramePts.u64NextPTS = pstFrameInfo->u64NextPTS;
    tSetFramePts.pTempMhalCmdQ = pstCmdQInfo;
    if (CameraIsp_SetNextFramePTS(&tSetFramePts))
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1207);
        bRet = 0;
    }
    CamOsMutexUnlock(&g_MhalIspMutexLock);

    return bRet;
}

unsigned char MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *pTempCtx = (MHalVpeCtx_t *)pCtx;

    if (!pTempCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1225);
        return 0;
    }
    if (!ptVpeIspSnrEarlyInitParam->u32Size)
    {
        memset(&pTempCtx->tIspSnrEarlyInitParam, 0, sizeof(MhalVpeIspSensorEarlyInitParam_t));
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1232);
        return 0;
    }
    memcpy(&pTempCtx->tIspSnrEarlyInitParam, ptVpeIspSnrEarlyInitParam, sizeof(MhalVpeIspSensorEarlyInitParam_t));
    return bRet;
}

unsigned char MHalVpeIspInit(void)
{
    MS_BOOL bRet = 1;

    if (gVpeIspInit == E_ISP_INIT_BY_CREATE)
        return bRet;

    if (CameraInit())
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 1249);
        bRet = 0;
    }
    ISPMID_INFO("[%s] Ret = %hhd\n", __FUNCTION__, bRet);
    gVpeIspInit = E_ISP_INIT_BY_CREATE;

    return bRet;
}

unsigned char MHalVpeIspDeInit(void)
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

