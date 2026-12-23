#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../pub/mhal_vpe_isp.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../../ispalgo/hal/infinity6c/pub/mi_isp_iq_datatype.h"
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
    MS_U8 bForce3AEnable;
    MHalIspRdmaY2bCfg_t tRdmaY2bCfg;
    MS_U32 nRdmaHwStartOffsetX;
    u32 u32MhalRotMaxFps;
    MS_BOOL bMhalRotExtraEn;
} MHalVpeCtx_t;

static inline int _PutProcessCmdqIntoPool(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQHandle);
static inline int _FreeProcessCmdqFromPool(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQHandle);
MS_BOOL MHalVpeCreateIspInstance(const MHalIspAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);
MS_BOOL MHalVpeDestroyIspInstance(void *pCtx);
CameraPixelFormat_e _MHalVpeIspPixelFormatToBPP(MHalPixelFormat_e eFmt, MHalDataPrecision_e eDataPrecision, MHalIspTopInputMode_e eMode, MS_U32 u32DmaFbcEn);
inline CameraBayerID_e _MHalVpeIspPixelFormatToBayerID(MHalPixelFormat_e eFmt);
CameraYuvOrder_e _MHalVpeIspPixelFormatToYuvOrder(MHalPixelFormat_e eFmt, MS_BOOL *pSwapYC, MS_BOOL *pSwapUV);
inline MS_BOOL _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL _MHalVpeIspProcessBayer(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
inline MS_BOOL _MHalVpeIspProcessYUV420(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspProcessWaitDone(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcWaitDoneInfo_t *pstEventInfo);
MS_BOOL MHalVpeIspDbgLevel(void *p);
MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);
MS_BOOL MHalVpeIspDatagenConfig(void *pCtx, MHalVpeIspDatagenConfig_t *pCfg);
MS_BOOL MHalVpeIspGetIrqNum(MHAL_ISP_DEV DevId, unsigned int *piIrqNum);
MS_BOOL MHalVpeIspEnableIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable);
MS_BOOL MHalVpeIspClearIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);
MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode);
inline MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, MHalExtWdmaNode_e eWdmaNode, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg);
MS_BOOL _MHalIspInit(void *pCtx, MHalIspTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, MS_U32 nWidth, MS_U32 nHeight);
MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);
void MHalVpeIspInputClose(void *pCtx);
MS_BOOL MHalVpeIspConfigAckTie1(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_BOOL bEn);
MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap);
MS_U64 _MHalVpeIspGetSystemTimeStamp(void);
MS_BOOL MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer);
MS_S32 MHalIspApiSet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_S32 MHalIspApiGet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);
MS_BOOL MHalVpeIspInit(MHAL_ISP_DEV DevId);
MS_BOOL MHalVpeIspDeInit(MHAL_ISP_DEV DevId);

#define ISP_DEV_MAX             1
#define ISP_PROCESS_CMDQ_POOL_NUM 2
#define ISP_RDMA_HW_START_OFFSET_MAX 64
#define ISP_METADATA_BUFFER_SIZE 0x1B00

#define VPEISP_IS_ROT_90_270(eRot) ((eRot) == E_MHAL_ISP_ROTATION_90 || (eRot) == E_MHAL_ISP_ROTATION_270 \
                                    || (eRot) == E_MHAL_ISP_ROTATION_90_MIRROR || (eRot) == E_MHAL_ISP_ROTATION_270_MIRROR)

#define VPEISP_IS_REALTIME(eIn) ((eIn) == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE || (eIn) == E_MHAL_ISP_INPUT_MODE_REALTIME_MULTICAM_MODE)

MS_BOOL gbIspDbgLevel;

static DrvIspInitType_e gVpeIspInit[ISP_DEV_MAX];

CamOsMutex_t g_MhalIspMutexLock[ISP_DEV_MAX];
unsigned int g_nIsMhalIspMutexInitedCounter[ISP_DEV_MAX];
CamOsMutex_t g_MhalIspInputConfigMutex;
unsigned int g_nIsMhalIspInputConfigMutexInitedCounter;

static u64 g_u64IspProcessCmdqPool[ISP_DEV_MAX][ISP_PROCESS_CMDQ_POOL_NUM];

static inline int _PutProcessCmdqIntoPool(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQHandle)
{
    MS_BOOL bRet = 0;
    u32 nIdx, nUnusedIdx = 0;
    MS_BOOL bAvailFlag = 0;
    u64 u64NewCmdqHndAddr = (u64)(unsigned long)pstCmdQHandle;

    if (!pstCmdQHandle)
    {
        ISPMID_ERR("[%s][%d] Error! New CmdQ Handle is NULL!!\n", __FUNCTION__, nDevId);
        return 0;
    }

    for (nIdx = 0; nIdx < ISP_PROCESS_CMDQ_POOL_NUM; nIdx++)
    {
        if (g_u64IspProcessCmdqPool[nDevId][nIdx] == 0)
        {
            if (!bAvailFlag)
            {
                bAvailFlag = 1;
                nUnusedIdx = nIdx;
            }
        }
        else if (g_u64IspProcessCmdqPool[nDevId][nIdx] == u64NewCmdqHndAddr)
        {
            ISPMID_ERR("[%s][%d] Error! Need wait done before next isp process...\n", __FUNCTION__, nDevId);
            return 0;
        }
    }

    if (bAvailFlag)
    {
        g_u64IspProcessCmdqPool[nDevId][nUnusedIdx] = u64NewCmdqHndAddr;
        bRet = 1;
    }
    else
    {
        ISPMID_ERR("[%s][%d] Error! CmdQ Pool is full, Total Num = %d\n", __FUNCTION__, nDevId, ISP_PROCESS_CMDQ_POOL_NUM);
    }

    return bRet;
}

static inline int _FreeProcessCmdqFromPool(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQHandle)
{
    MS_BOOL bRet = 0;
    u32 nIdx;
    u64 u64FreeCmdqHndAddr = (u64)(unsigned long)pstCmdQHandle;

    if (!pstCmdQHandle)
    {
        ISPMID_ERR("[%s][%d] Error! Free CmdQ Handle is NULL!!\n", __FUNCTION__, nDevId);
        return 0;
    }

    for (nIdx = 0; nIdx < ISP_PROCESS_CMDQ_POOL_NUM; nIdx++)
    {
        if (g_u64IspProcessCmdqPool[nDevId][nIdx] == u64FreeCmdqHndAddr)
        {
            g_u64IspProcessCmdqPool[nDevId][nIdx] = 0;
            bRet = 1;
            break;
        }
    }

    if (!bRet)
        ISPMID_ERR("[%s][%d] Error! Free CmdQ Handle failed!!\n", __FUNCTION__, nDevId);

    return bRet;
}

MS_BOOL MHalVpeCreateIspInstance(const MHalIspAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *pMHalVpeCtx;
    CameraCreate_t stCreateCfg = {0};

    if (pstCfg->DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, pstCfg->DevId);
        return 0;
    }

    *pCtx = CamOsMemAlloc(sizeof(MHalVpeCtx_t));
    if (!*pCtx)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) allocate failed!\n", __FUNCTION__, pstCfg->DevId);
        return 0;
    }
    memset(*pCtx, 0, sizeof(MHalVpeCtx_t));

    pMHalVpeCtx = (MHalVpeCtx_t *)*pCtx;
    pMHalVpeCtx->eRotationType = E_MHAL_ISP_ROTATION_Off;
    pMHalVpeCtx->u32MhalRotMaxFps = 30;
    pMHalVpeCtx->bMhalRotExtraEn = 1;
    pMHalVpeCtx->uIspCh = pstCfg->eIspCh;
    pMHalVpeCtx->nDevId = pstCfg->DevId;
    if (pstAlloc)
        pMHalVpeCtx->MemAlloc = *pstAlloc;
    pMHalVpeCtx->bForce3AEnable = 0;

    if (pstCfg->eSensorBind == E_MHAL_VPE_SENSOR_INVALID)
    {
        pMHalVpeCtx->uSensorBindID = -1;
    }
    else if (pstCfg->eSensorBind >= E_MHAL_VPE_SENSOR_3A_STATS_ONLY)
    {
        pMHalVpeCtx->uSensorBindID = -1;
        pMHalVpeCtx->bForce3AEnable = 1;
    }
    else
    {
        pMHalVpeCtx->uSensorBindID = pstCfg->eSensorBind - E_MHAL_VPE_SENSOR0;
    }

    stCreateCfg.nDevId = pMHalVpeCtx->nDevId;
    stCreateCfg.nIspCh = pMHalVpeCtx->uIspCh;
    stCreateCfg.nSensorId = pMHalVpeCtx->uSensorBindID;
    bRet = (CameraCreateIspInstance(&stCreateCfg) == 0);

    if (g_nIsMhalIspMutexInitedCounter[pMHalVpeCtx->nDevId] == 0)
        CamOsMutexInit(&g_MhalIspMutexLock[pMHalVpeCtx->nDevId]);
    g_nIsMhalIspMutexInitedCounter[pMHalVpeCtx->nDevId]++;

    if (g_nIsMhalIspInputConfigMutexInitedCounter == 0)
        CamOsMutexInit(&g_MhalIspInputConfigMutex);
    g_nIsMhalIspInputConfigMutexInitedCounter++;

    return bRet;
}

MS_BOOL MHalVpeDestroyIspInstance(void *pCtx)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 281);
        return 0;
    }

    bRet = (MhalCameraClose(ctx->nDevId, ctx->uIspCh) == 0);

    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
    {
        g_nIsMhalIspMutexInitedCounter[ctx->nDevId]--;
        if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId] == 0)
            CamOsMutexDestroy(&g_MhalIspMutexLock[ctx->nDevId]);
    }

    if (g_nIsMhalIspInputConfigMutexInitedCounter)
    {
        g_nIsMhalIspInputConfigMutexInitedCounter--;
        if (g_nIsMhalIspInputConfigMutexInitedCounter == 0)
            CamOsMutexDestroy(&g_MhalIspInputConfigMutex);
    }

    CamOsMemRelease(ctx);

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

    if (u32DmaFbcEn && (eMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE || eMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DSP_MODE)
        && (eRet == eCameraPixelFormat_Bayer10BPP || eRet == eCameraPixelFormat_Bayer12BPP))
        eRet = eCameraPixelFormat_BayerFbc12;

    return eRet;
}

inline CameraBayerID_e _MHalVpeIspPixelFormatToBayerID(MHalPixelFormat_e eFmt)
{
    CameraBayerID_e eRet;

    switch (eFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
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

    return eRet;
}

CameraYuvOrder_e _MHalVpeIspPixelFormatToYuvOrder(MHalPixelFormat_e eFmt, MS_BOOL *pSwapYC, MS_BOOL *pSwapUV)
{
    CameraYuvOrder_e eRet;

    switch (eFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            eRet = E_CAMERA_YUV422_UYVY;
            *pSwapYC = 0;
            *pSwapUV = 0;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            eRet = E_CAMERA_YUV422_YVYU;
            *pSwapYC = 1;
            *pSwapUV = 1;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            eRet = E_CAMERA_YUV422_VYUY;
            *pSwapYC = 0;
            *pSwapUV = 1;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        default:
            eRet = E_CAMERA_YUV422_YUYV;
            *pSwapYC = 1;
            *pSwapUV = 0;
            break;
    }

    return eRet;
}

inline MS_BOOL _MHalIspCheckExtDmaRequestFromTool(void *pCtx, MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 0;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    ss_miu_addr_t u32PhyAddr;

    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[%s] line: %d, Ctx=%p, Cfg=%p\n", __FUNCTION__, 471, pCtx, pstDmaCfg);
        return 0;
    }

    if (CameraIspCheckExtDmaRequestFromTool(ctx->nDevId, ctx->uIspCh, &u32PhyAddr))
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
    CameraRawFetchCfg_t tCfg;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    MHalPixelFormat_e eInFmt;
    MHalDataPrecision_e eInPrec;
    u16 u16SegStart = 0, u16SegEnd = 0;
    CameraRawFetchNode_e eFetchNode = eRawFetchNode_P0HEAD;
    MS_BOOL bSwapYC = 0, bSwapUV = 0;
    MS_U32 nDmaFbcEnable;

    if (pstProcessCfg->stVidInfo.u64PhyAddr[0] == 0)
    {
        ISPMID_ERR("[%s]Invalid Rdma address = 0x%llx\n", __FUNCTION__, pstProcessCfg->stVidInfo.u64PhyAddr[0]);
        return 0;
    }

    eInFmt = ctx->ePixelFmt;
    eInPrec = ctx->eDataPrecision;
    nDmaFbcEnable = ctx->u32IsDmaFbcEnable;

    memset(&tCfg, 0, sizeof(tCfg));
    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(eInFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP(eInFmt, eInPrec, ctx->eMode, nDmaFbcEnable);
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(eInFmt, &bSwapYC, &bSwapUV);
    tCfg.nPitch = pstProcessCfg->stVidInfo.u32Stride[0];
    tCfg.nStartX = ctx->nRdmaHwStartOffsetX;
    tCfg.nWidth = ctx->uImgW + tCfg.nStartX;
    tCfg.nHeight = ctx->uImgH;
    tCfg.nPhysAddr = pstProcessCfg->stVidInfo.u64PhyAddr[0];
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.eHdrType = (CameraHDRType_e)ctx->eHDRMode;
    tCfg.eCompressMode = pstProcessCfg->stVidInfo.eMHalCompressMode;
    tCfg.eCrcMode = pstProcessCfg->stVidInfo.eCrcMode;

    CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 0);
    if (CameraContextSwitch(ctx->nDevId, ctx->uIspCh, pstProcessCfg->stVidInfo.u64MetaInfo, u16SegStart, u16SegEnd))
        goto EXIT;

    if (pstProcessCfg->stIrDmaCfg.bDmaPortEn == 1)
        bRet = MHalVpeIspIrDmaPortConfig(pCtx, &pstProcessCfg->stIrDmaCfg);
    else
        bRet = 1;

    if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1 && CameraCheckExtWdma420())
    {
        bRet = MHalVpeIspExtDmaPortConfig(pCtx, E_MHAL_ISP_WDMA_ISPOUT, &pstProcessCfg->stExtDmaCfg);
    }
    else if (CameraCheckExtWdma420())
    {
        MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

        memset(&tExtDmaCfg, 0, sizeof(tExtDmaCfg));
        if (_MHalIspCheckExtDmaRequestFromTool(pCtx, &tExtDmaCfg))
            bRet = MHalVpeIspExtDmaPortConfig(pCtx, E_MHAL_ISP_WDMA_ISPOUT, &tExtDmaCfg);
    }

    switch (ctx->eHDRMode)
    {
        case E_MHAL_HDR_TYPE_OFF:
        case E_MHAL_HDR_TYPE_EMBEDDED:
            CameraRawFetch(ctx->nDevId, ctx->uIspCh, eFetchNode, &tCfg);
            CameraRawFetchTrigger(ctx->nDevId, ctx->uIspCh, eFetchNode, u16SegStart, u16SegEnd);
            break;
        case E_MHAL_HDR_TYPE_VC:
        case E_MHAL_HDR_TYPE_DOL:
        case E_MHAL_HDR_TYPE_DCG:
            CameraRawFetch(ctx->nDevId, ctx->uIspCh, eRawFetchNode_P0HEAD, &tCfg);
            CameraRawFetchTrigger(ctx->nDevId, ctx->uIspCh, eRawFetchNode_P0HEAD, u16SegStart, u16SegEnd);
            tCfg.nPhysAddr += tCfg.nHeight * pstProcessCfg->stVidInfo.u32Stride[0];
            CameraRawFetch(ctx->nDevId, ctx->uIspCh, eRawFetchNode_P1HEAD, &tCfg);
            CameraRawFetchTrigger(ctx->nDevId, ctx->uIspCh, eRawFetchNode_P1HEAD, u16SegStart, u16SegEnd);
            break;
        default:
            bRet = 0;
            break;
    }

EXIT:
    CameraChangeMhalCmdqIF(ctx->nDevId, NULL, 0);

    return bRet;
}

MS_BOOL _MHalVpeIspProcessYUV422(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg)
{
    MS_BOOL bRet = 0;
    CameraRawFetchCfg_t tCfg;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    MS_BOOL bSwapYC = 0, bSwapUV = 0;

    memset(&tCfg, 0, sizeof(tCfg));
    tCfg.eBayerID = _MHalVpeIspPixelFormatToBayerID(ctx->ePixelFmt);
    tCfg.ePixelFmt = _MHalVpeIspPixelFormatToBPP(ctx->ePixelFmt, ctx->eDataPrecision, ctx->eMode, ctx->u32IsDmaFbcEnable);
    tCfg.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ctx->ePixelFmt, &bSwapYC, &bSwapUV);
    tCfg.nPitch = pstProcessCfg->stVidInfo.u32Stride[0];
    tCfg.nStartX = ctx->nRdmaHwStartOffsetX;
    tCfg.nWidth = ctx->uImgW + tCfg.nStartX;
    tCfg.nHeight = ctx->uImgH;
    tCfg.nPhysAddr = pstProcessCfg->stVidInfo.u64PhyAddr[0];
    tCfg.nIsRawFetchAutoMode = 0;
    tCfg.nIsRawFetchRingMode = 0;
    tCfg.eHdrType = (CameraHDRType_e)ctx->eHDRMode;
    tCfg.tY2bCfg.bY2bEnable = ctx->tRdmaY2bCfg.bY2bEnable;
    tCfg.tY2bCfg.bDiEnable = ctx->tRdmaY2bCfg.bDiEnable;
    tCfg.tY2bCfg.bSwapYC = bSwapYC;
    tCfg.tY2bCfg.bSwapUV = bSwapUV;
    tCfg.tY2bCfg.eMode = eYuv422To444_LPF7x3;
    tCfg.eCompressMode = pstProcessCfg->stVidInfo.eMHalCompressMode;
    tCfg.eCrcMode = pstProcessCfg->stVidInfo.eCrcMode;

    CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 0);
    if (CameraContextSwitch(ctx->nDevId, ctx->uIspCh, pstProcessCfg->stVidInfo.u64MetaInfo, 0, 0))
        goto EXIT;

    bRet = 1;
    if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1 && CameraCheckExtWdma420())
    {
        bRet = MHalVpeIspExtDmaPortConfig(pCtx, E_MHAL_ISP_WDMA_ISPOUT, &pstProcessCfg->stExtDmaCfg);
    }
    else if (CameraCheckExtWdma420())
    {
        MHalVpeIspExtDmaBufferConfig_t tExtDmaCfg;

        memset(&tExtDmaCfg, 0, sizeof(tExtDmaCfg));
        if (_MHalIspCheckExtDmaRequestFromTool(pCtx, &tExtDmaCfg))
            bRet = MHalVpeIspExtDmaPortConfig(pCtx, E_MHAL_ISP_WDMA_ISPOUT, &tExtDmaCfg);
    }

    CameraRawFetch(ctx->nDevId, ctx->uIspCh, eRawFetchNode_P0HEAD, &tCfg);
    CameraRawFetchTrigger(ctx->nDevId, ctx->uIspCh, eRawFetchNode_P0HEAD, 0, 0);

EXIT:
    CameraChangeMhalCmdqIF(ctx->nDevId, NULL, 0);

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

    CamOsMutexLock(&g_MhalIspInputConfigMutex);
    CamOsMutexUnlock(&g_MhalIspInputConfigMutex);

    CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);

    if (!_PutProcessCmdqIntoPool(ctx->nDevId, pstCmdQInfo))
    {
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);
        return 0;
    }

    if (VPEISP_IS_REALTIME(ctx->eMode))
    {
        CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 1);
        if (pstProcessCfg->stIrDmaCfg.bDmaPortEn == 1)
            bRet = MHalVpeIspIrDmaPortConfig(pCtx, &pstProcessCfg->stIrDmaCfg);
        if (pstProcessCfg->stExtDmaCfg.bDmaPortEn == 1 && CameraCheckExtWdma420())
            bRet = MHalVpeIspExtDmaPortConfig(pCtx, E_MHAL_ISP_WDMA_ISPOUT, &pstProcessCfg->stExtDmaCfg);
        CameraContextSwitch(ctx->nDevId, ctx->uIspCh, pstProcessCfg->stVidInfo.u64MetaInfo, 0, 0);
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

        return bRet;
    }

    switch (ctx->ePixelFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            bRet = _MHalVpeIspProcessYUV422(pCtx, pstCmdQInfo, pstProcessCfg);
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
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
    CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

    return bRet;
}

MS_BOOL MHalVpeIspProcessWaitDone(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcWaitDoneInfo_t *pstEventInfo)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);

    if (!_FreeProcessCmdqFromPool(ctx->nDevId, pstCmdQInfo))
    {
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);
        return 0;
    }

    if (VPEISP_IS_REALTIME(ctx->eMode))
    {
        CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 1);
        if (pstEventInfo->eWaitNode & E_MHAL_ISP_EVENT_NODE_IR)
            CameraRawStoreWaitDone(ctx->nDevId, ctx->uIspCh, eRawStoreNode_RGBIR_IR_ONLY);
        if (pstEventInfo->eWaitNode & E_MHAL_ISP_EVENT_NODE_ISPOUT)
            CameraRawStoreWaitDone(ctx->nDevId, ctx->uIspCh, eRawStoreNode_ISPOUT);
        if (pstEventInfo->eWaitNode == E_MHAL_ISP_EVENT_NODE_NONE)
            CameraRawStoreWaitDone(ctx->nDevId, ctx->uIspCh, eRawStoreNode_WDMA_NONE);
    }
    else
    {
        u16 u16SegStart = 0, u16SegEnd = 0;
        CameraRawFetchNode_e eFetchNode;

        if (ctx->eHDRMode == E_MHAL_HDR_TYPE_VC || ctx->eHDRMode == E_MHAL_HDR_TYPE_DOL || ctx->eHDRMode == E_MHAL_HDR_TYPE_DCG)
            eFetchNode = eRawFetchNode_P1HEAD;
        else
            eFetchNode = eRawFetchNode_P0HEAD;

        CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 0);
        CameraRawFetchWaitDone(ctx->nDevId, ctx->uIspCh, eFetchNode, u16SegStart, u16SegEnd, 1);
        CameraChangeMhalCmdqIF(ctx->nDevId, NULL, 0);
    }

    CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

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
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%p, Cfg=%p\n", __FUNCTION__, 1015, pCtx, pCfg);
        return 0;
    }

    ctx->eRotationType = pCfg->enRotType;
    ISPMID_INFO(KERN_WARNING "[VPEISP]%s Inst %hu Ret:%hhd enRot:%d RotationType:%d\n", __FUNCTION__, pCtx, bRet, pCfg->enRotType, ctx->eRotationType);

    if (pCfg->u32MaxFps >= 1 && pCfg->u32MaxFps <= 2000)
        ctx->u32MhalRotMaxFps = pCfg->u32MaxFps;
    ctx->bMhalRotExtraEn = pCfg->u32ExtraEn ? 1 : 0;

    return bRet;
}

MS_BOOL MHalVpeIspDatagenConfig(void *pCtx, MHalVpeIspDatagenConfig_t *pCfg)
{
    MS_BOOL bRet = 1;

    return bRet;
}

MS_BOOL MHalVpeIspGetIrqNum(MHAL_ISP_DEV DevId, unsigned int *piIrqNum)
{
    MS_BOOL bRet = 1;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return 0;
    }

    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexLock(&g_MhalIspMutexLock[DevId]);
    if (CameraIsp_GetIrqNum(DevId, piIrqNum))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 1127);
        bRet = 0;
    }
    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[DevId]);
    ISPMID_INFO(KERN_WARNING "[VPEISP]%s IrqNum = %lu, Ret = %hhd\n", __FUNCTION__, *piIrqNum, bRet);

    return bRet;
}

MS_BOOL MHalVpeIspEnableIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable)
{
    MS_BOOL bRet = 1;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return 0;
    }

    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexLock(&g_MhalIspMutexLock[DevId]);
    if (CameraIspEnableIrq(DevId, (CameraIrqMode_e)eMode, u32Enable))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 1157);
        bRet = 0;
    }
    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[DevId]);

    return bRet;
}

MS_BOOL MHalVpeIspClearIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode)
{
    MS_BOOL bRet = 1;

    return bRet;
}

MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHAL_ISP_DEV DevId, MHalVpeIspIrqMode_e eMode)
{
    CameraIrqStatus_e eIrqstat = E_CAMERA_IRQ_NONE;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return E_MHAL_ISP_IRQ_NONE;
    }

    if (CameraIspCheckIrq(DevId, (CameraIrqMode_e)eMode, &eIrqstat))
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 1204);

    return (MHalVpeIspIrqStatus_e)eIrqstat;
}

inline MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, MHalExtWdmaNode_e eWdmaNode, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    CameraRawStoreCfg_t tCfg;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraRawStoreNode_e eRawStoreNode = eRawStoreNode_ISPOUT;

    if (!ctx || !pstDmaCfg || eWdmaNode >= E_MHAL_ISP_WDMA_MAX)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%p, Cfg=%p\n", __FUNCTION__, 1221, pCtx, pstDmaCfg);
        return 0;
    }

    if (CameraCheckChDbgLv(ctx->nDevId, ctx->uIspCh, E_CAMERA_DBG_LV_5))
    {
        ISPMID_INFO(KERN_WARNING "[%s] Ctx: %p, Node: %d, PortEn: %d, Format:%d, Addr:(0x%llx, 0x%llx, 0x%llx), Pitch:(0x%lx, 0x%lx, 0x%lx), Crop: En: %d, (%d, %d, %d, %d)\n",
                    __FUNCTION__, pCtx, eWdmaNode, pstDmaCfg->bDmaPortEn, pstDmaCfg->enFormat,
                    pstDmaCfg->u64PhyAddr[0], pstDmaCfg->u64PhyAddr[1], pstDmaCfg->u64PhyAddr[2],
                    pstDmaCfg->u32Stride[0], pstDmaCfg->u32Stride[1], pstDmaCfg->u32Stride[2], pstDmaCfg->stCropInfo.bCropEn,
                    pstDmaCfg->stCropInfo.stCropWin.u16X, pstDmaCfg->stCropInfo.stCropWin.u16Y,
                    pstDmaCfg->stCropInfo.stCropWin.u16Width, pstDmaCfg->stCropInfo.stCropWin.u16Height);
    }

    if (IspmidLogFlagEnabled(2))
        ISPMID_DBG("[%s] enFmt=%d, DataPre=%d\n", __FUNCTION__, pstDmaCfg->enFormat, pstDmaCfg->eDataPrec);

    memset(&tCfg, 0, sizeof(tCfg));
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
                               __FUNCTION__, 1334, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_PACK;
                if (pstDmaCfg->enFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV)
                    tCfg.eYuvOrder = E_CAMERA_YUV422_YUYV;
                else if (pstDmaCfg->enFormat == E_MHAL_PIXEL_FRAME_YUV422_UYVY)
                    tCfg.eYuvOrder = E_CAMERA_YUV422_UYVY;
                else if (pstDmaCfg->enFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU)
                    tCfg.eYuvOrder = E_CAMERA_YUV422_YVYU;
                else if (pstDmaCfg->enFormat == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
                    tCfg.eYuvOrder = E_CAMERA_YUV422_VYUY;
                break;
            case E_MHAL_PIXEL_FRAME_YUV422_PLANAR:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 planar format. width = %d\n",
                               __FUNCTION__, 1356, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV_422_PLANNER;
                tCfg.eYuvOrder = E_CAMERA_YUV422_YUYV;
                break;
            case E_MHAL_PIXEL_FRAME_YUV420_PLANAR:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV420 planar format. width = %d\n",
                               __FUNCTION__, 1371, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV_420_PLANNER;
                tCfg.eYuvOrder = E_CAMERA_YUV422_YUYV;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV420 format. width = %d\n",
                               __FUNCTION__, 1389, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_NV12;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER;
                if (pstDmaCfg->enFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                    tCfg.eYuvOrder = E_CAMERA_YUV422_YUYV;
                else
                    tCfg.eYuvOrder = E_CAMERA_YUV422_YVYU;
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                if ((pstDmaCfg->stCropInfo.bCropEn && (pstDmaCfg->stCropInfo.stCropWin.u16Width & 0x1))
                    || (tCfg.nWidth & 0x1) || (pstDmaCfg->u32Stride[0] & 0xF) || (pstDmaCfg->u32Stride[1] & 0xF))
                {
                    ISPMID_ERR("[VPEISP]%s@%d, Pitch should be 16 alignment with YUV422 SP format. width = %d\n",
                               __FUNCTION__, 1407, pstDmaCfg->stCropInfo.stCropWin.u16Width);
                    return 0;
                }
                tCfg.ePixelFmt = eCameraPixelFormat_YUYV;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER;
                tCfg.eYuvOrder = E_CAMERA_YUV422_YUYV;
                break;
            case E_MHAL_PIXEL_FRAME_ARGB8888:
            case E_MHAL_PIXEL_FRAME_ABGR8888:
            case E_MHAL_PIXEL_FRAME_BGRA8888:
                tCfg.ePixelFmt = eCameraPixelFormat_ARGB8888;
                tCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_ARGB8888_PACK;
                break;
            default:
                ISPMID_ERR("[%s] Un-supported output format, fmt = %d\n", __FUNCTION__, pstDmaCfg->enFormat);
                return 0;
        }

        if (pstDmaCfg->eCompressMode == E_MHAL_COMPRESS_MODE_TO_6BIT)
        {
            if (!((tCfg.eExtWdmaFmtDomainMode == E_CAMERA_DOMAIN_YUV422_PACK || tCfg.eExtWdmaFmtDomainMode == E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER)
                  && tCfg.eYuvOrder == E_CAMERA_YUV422_YUYV))
                return 0;
        }
    }

    tCfg.nPhysAddr[0] = pstDmaCfg->u64PhyAddr[0];
    tCfg.nPhysAddr[1] = pstDmaCfg->u64PhyAddr[1];
    tCfg.nPhysAddr[2] = pstDmaCfg->u64PhyAddr[2];
    tCfg.nPitch[0] = pstDmaCfg->u32Stride[0];
    tCfg.nPitch[1] = pstDmaCfg->u32Stride[1];
    tCfg.nPitch[2] = pstDmaCfg->u32Stride[2];
    tCfg.nIsRawStoreAutoMode = 0;
    tCfg.nIsRawStoreRingMode = 0;
    tCfg.u16CropEn = pstDmaCfg->stCropInfo.bCropEn;
    tCfg.tExtWdmaCrop.x = pstDmaCfg->stCropInfo.stCropWin.u16X;
    tCfg.tExtWdmaCrop.y = pstDmaCfg->stCropInfo.stCropWin.u16Y;
    tCfg.tExtWdmaCrop.width = pstDmaCfg->stCropInfo.stCropWin.u16Width;
    tCfg.tExtWdmaCrop.height = pstDmaCfg->stCropInfo.stCropWin.u16Height;
    tCfg.eCompressMode = pstDmaCfg->eCompressMode;
    tCfg.eCrcMode = pstDmaCfg->eCrcMode;

    if (IspmidLogFlagEnabled(2))
        ISPMID_DBG("[%s][PixelFmt=%d, Domain=%d, YuvOrder=%d, Pitch=%d]\n", __FUNCTION__, tCfg.ePixelFmt, tCfg.eExtWdmaFmtDomainMode, tCfg.eYuvOrder, tCfg.nPitch[0]);

    if (CameraRawStore(ctx->nDevId, ctx->uIspCh, eRawStoreNode, &tCfg))
    {
        ISPMID_ERR("[VPEISP]%s@%d, ExtDmaPortConfig Fail\n", __FUNCTION__, 1499);
        return 0;
    }

    return bRet;
}

MS_BOOL MHalVpeIspIrDmaPortConfig(void *pCtx, const MHalVpeIspIrDmaBufferConfig_t *pstDmaCfg)
{
    MS_BOOL bRet = 1;
    CameraRawStoreCfg_t tCfg;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    memset(&tCfg, 0, sizeof(tCfg));
    if (!ctx || !pstDmaCfg)
    {
        ISPMID_ERR("[VPEISP]%s@%d, Input Data Empty, Ctx=%p, Cfg=%p\n", __FUNCTION__, 1515, pCtx, pstDmaCfg);
        return 0;
    }

    if (CameraCheckChDbgLv(ctx->nDevId, ctx->uIspCh, E_CAMERA_DBG_LV_5))
    {
        ISPMID_INFO(KERN_WARNING "[VPEISP]%s Ctx: %p, PortEn: %d, Addr:(0x%llx, 0x%llx), Pitch:(0x%lx, 0x%lx)\n",
                    __FUNCTION__, pCtx, pstDmaCfg->bDmaPortEn, pstDmaCfg->u64PhyAddr[0], pstDmaCfg->u64PhyAddr[1],
                    pstDmaCfg->u32Stride[0], pstDmaCfg->u32Stride[1]);
    }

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
    if (CameraRawStore(ctx->nDevId, ctx->uIspCh, eRawStoreNode_RGBIR_IR_ONLY, &tCfg))
    {
        ISPMID_ERR("[VPEISP]%s@%d, IrDmaPortConfig Fail\n", __FUNCTION__, 1567);
        return 0;
    }

    return bRet;
}

MS_BOOL _MHalIspInit(void *pCtx, MHalIspTopInputMode_e eMode, MHalPixelFormat_e ePixelFmt, MHalDataPrecision_e eDataPrecision, MS_U32 nWidth, MS_U32 nHeight)
{
    MS_BOOL bRet = 1;
    CameraOpenAttr_t tAttr;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    MS_BOOL bSwapYC = 0, bSwapUV = 0;

    memset(&tAttr, 0, sizeof(tAttr));
    tAttr.nDevId = ctx->nDevId;
    tAttr.nCropX = 0;
    tAttr.nCropY = 0;
    tAttr.nCropWidth = nWidth;
    tAttr.nCropHeight = nHeight;
    tAttr.eBayerID = _MHalVpeIspPixelFormatToBayerID(ePixelFmt);
    tAttr.ePixelFmt = _MHalVpeIspPixelFormatToBPP(ePixelFmt, eDataPrecision, eMode, ctx->u32IsDmaFbcEnable);
    tAttr.eYuvOrder = _MHalVpeIspPixelFormatToYuvOrder(ePixelFmt, &bSwapYC, &bSwapUV);
    tAttr.ptMemAlloc = ctx->MemAlloc.alloc ? (CameraMemAlloctor_t *)&ctx->MemAlloc : NULL;
    tAttr.nSerialCh = ctx->uIspCh;
    tAttr.nOutWidth = nWidth;
    tAttr.nOutHeight = nHeight;
    tAttr.nOutCropX = 0;
    tAttr.nOutCropY = 0;
    tAttr.nOutCropWidth = nWidth;
    tAttr.nOutCropHeight = nHeight;
    tAttr.nWdmaID = ctx->uWdmaBindID;
    tAttr.n3DNRLevel = ctx->u3DNRLevel;
    tAttr.eRotationType = (CameraRotationType_e)ctx->eRotationType;
    tAttr.u32MhalRotMaxFps = ctx->u32MhalRotMaxFps;
    tAttr.bMhalRotExtraEn = ctx->bMhalRotExtraEn;
    tAttr.eHdrType = (CameraHDRType_e)ctx->eHDRMode;
    tAttr.u8ForceIspSclAckEnable = ctx->u8ForceIspSclAckEnable;
    tAttr.bForce3AEnable = ctx->bForce3AEnable;
    tAttr.tRdmaY2bCfg.bY2bEnable = ctx->tRdmaY2bCfg.bY2bEnable;
    tAttr.tRdmaY2bCfg.bDiEnable = ctx->tRdmaY2bCfg.bDiEnable;
    tAttr.tRdmaY2bCfg.bSwapYC = bSwapYC;
    tAttr.tRdmaY2bCfg.bSwapUV = bSwapUV;
    tAttr.tRdmaY2bCfg.eMode = eYuv422To444_LPF7x3;
    memcpy(&tAttr.tIspSnrEarlyInitParam, &ctx->tIspSnrEarlyInitParam, sizeof(tAttr.tIspSnrEarlyInitParam));

    if (tAttr.ePixelFmt == eCameraPixelFormat_Invalid)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1650);
        return 0;
    }

    CamOsMutexLock(&g_MhalIspInputConfigMutex);
    switch (eMode)
    {
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE:
            if (ctx->tRdmaY2bCfg.bY2bEnable)
                tAttr.eMode = eFrameModeNoHDR;
            else
                tAttr.eMode = eFrameModeYUV;
            break;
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
                case E_MHAL_HDR_TYPE_DCG:
                    tAttr.eMode = eRealTimeModeHDR;
                    tAttr.nHdrBufAddrByMI = 0;
                    break;
                default:
                    ISPMID_ERR("HDR mode %d not supported.\n", ctx->eHDRMode);
                    bRet = 0;
                    goto EXIT;
            }
            break;
        case E_MHAL_ISP_INPUT_MODE_REALTIME_MULTICAM_MODE:
            tAttr.eMode = eRealTimeMultiCam;
            break;
        default:
            bRet = 0;
            goto EXIT;
    }
    bRet = (MhalCameraOpen(ctx->nDevId, &tAttr) == 0);

EXIT:
    CamOsMutexUnlock(&g_MhalIspInputConfigMutex);

    return bRet;
}

MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1751);
        return 0;
    }

    CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);

    if (pCfg->eInput == E_MHAL_ISP_INPUT_MODE_INVALID)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1763);
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);
        return 0;
    }

    ctx->uCropX = 0;
    ctx->uCropY = 0;
    ctx->nRdmaHwStartOffsetX = (pCfg->u32RdmaHwStartOffsetX < ISP_RDMA_HW_START_OFFSET_MAX) ? pCfg->u32RdmaHwStartOffsetX : 0;
    ctx->uImgW = (pCfg->u32Width > ctx->nRdmaHwStartOffsetX) ? (pCfg->u32Width - ctx->nRdmaHwStartOffsetX) : 0;
    ctx->uImgH = pCfg->u32Height;
    ctx->ePixelFmt = pCfg->ePixelFormat;
    ctx->eDataPrecision = pCfg->eDataPrecision;
    ctx->eMode = pCfg->eInput;
    ctx->eHDRMode = pCfg->eHDRMode;
    ctx->u3DNRLevel = pCfg->u323DNRLevel;
    ctx->u32IsDmaFbcEnable = pCfg->u32DmaFbcEnable;
    if (pCfg->eBindWdma >= E_MHAL_VPE_BIND_WDMA0 && pCfg->eBindWdma < E_MHAL_VPE_BIND_WDMA_MAX)
        ctx->uWdmaBindID = pCfg->eBindWdma - E_MHAL_VPE_BIND_WDMA0;
    else
        ctx->uWdmaBindID = -1;
    ctx->u8ForceIspSclAckEnable = pCfg->bForceIspSclAckEnable;
    ctx->tRdmaY2bCfg.bY2bEnable = pCfg->tRdmaY2bCfg.bY2bEnable;
    ctx->tRdmaY2bCfg.bDiEnable = pCfg->tRdmaY2bCfg.bDiEnable;

    ISPMID_INFO(KERN_WARNING "%s ImgW=%d, ImgH=%d eMode:%d\n", __FUNCTION__, ctx->uImgW, ctx->uImgH, ctx->eMode);

    switch (ctx->eMode)
    {
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE:
        case E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE:
        case E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE:
        case E_MHAL_ISP_INPUT_MODE_REALTIME_MULTICAM_MODE:
            bRet = _MHalIspInit(pCtx, ctx->eMode, ctx->ePixelFmt, ctx->eDataPrecision, ctx->uImgW, ctx->uImgH);
            break;
        default:
            break;
    }

    CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

    return bRet;
}

void MHalVpeIspInputClose(void *pCtx)
{
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);
    MhalCameraClose(ctx->nDevId, ctx->uIspCh);
    CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);
}

MS_BOOL MHalVpeIspConfigAckTie1(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MS_BOOL bEn)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;

    if (!ctx)
    {
        ISPMID_ERR("[%s] pCtx is NULL\n", __FUNCTION__);
        return 0;
    }

    if (ctx->nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, ctx->nDevId);
        return 0;
    }

    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
        CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);

    ISPMID_INFO(KERN_WARNING "[%s][%d][%d] AckTie = %d\n", __FUNCTION__, ctx->nDevId, ctx->uIspCh, bEn);

    if (VPEISP_IS_REALTIME(ctx->eMode))
    {
        CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 1);
        ctx->u8ForceIspSclAckEnable = bEn ? 1 : 0;
        bRet = (CameraIspConfigAckTie1(ctx->nDevId, ctx->uIspCh, ctx->u8ForceIspSclAckEnable) == 0);
    }
    else
    {
        CameraChangeMhalCmdqIF(ctx->nDevId, pstCmdQInfo, 0);
        ctx->u8ForceIspSclAckEnable = bEn ? 1 : 0;
        bRet = (CameraIspConfigAckTie1(ctx->nDevId, ctx->uIspCh, ctx->u8ForceIspSclAckEnable) == 0);
        CameraChangeMhalCmdqIF(ctx->nDevId, NULL, 0);
    }

    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

    return bRet;
}

MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap)
{
    MS_BOOL bRet = 1;

    if (!pCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 1965);
        return 0;
    }

    pstCap->u32MetadataBufferSize = ISP_METADATA_BUFFER_SIZE;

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
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 2002);
        return 0;
    }

    if (!pstMetaBuffer->MetaVal)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 2008);
        return 0;
    }

    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
        CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);
    if (CameraIspAssignMetadataBuffer(ctx->nDevId, ctx->uIspCh, (CameraMetadataBufferInfo_t *)pstMetaBuffer))
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 2019);
        bRet = 0;
    }
    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

    return bRet;
}

MS_S32 MHalIspApiSet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    MS_S32 nRet;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return -1;
    }

    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexLock(&g_MhalIspMutexLock[DevId]);
    nRet = MS_CAM_IspApiSet(DevId, nChannel, nCtlID, nSize, pData);
    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[DevId]);

    return nRet;
}

MS_S32 MHalIspApiGet(MHAL_ISP_DEV DevId, MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData)
{
    MS_S32 nRet;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return -1;
    }

    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexLock(&g_MhalIspMutexLock[DevId]);
    nRet = MS_CAM_IspApiGet(DevId, nChannel, nCtlID, nSize, pData);
    if (g_nIsMhalIspMutexInitedCounter[DevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[DevId]);

    return nRet;
}

MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *ctx = (MHalVpeCtx_t *)pCtx;
    CameraSetFramePts_t tSetFramePts;

    if (!ctx || !pstFrameInfo)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 2114);
        return 0;
    }

    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
        CamOsMutexLock(&g_MhalIspMutexLock[ctx->nDevId]);
    tSetFramePts.u64NextPTS = pstFrameInfo->u64NextPTS;
    tSetFramePts.pTempMhalCmdQ = pstCmdQInfo;
    if (CameraIsp_SetNextFramePTS(ctx->nDevId, ctx->uIspCh, &tSetFramePts))
    {
        ISPMID_ERR("[%s][%d][%d] error!\n", __FUNCTION__, ctx->nDevId, ctx->uIspCh);
        bRet = 0;
    }
    if (g_nIsMhalIspMutexInitedCounter[ctx->nDevId])
        CamOsMutexUnlock(&g_MhalIspMutexLock[ctx->nDevId]);

    return bRet;
}

MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam)
{
    MS_BOOL bRet = 1;
    MHalVpeCtx_t *pTempCtx = (MHalVpeCtx_t *)pCtx;

    if (!pTempCtx)
    {
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 2151);
        return 0;
    }

    if (ptVpeIspSnrEarlyInitParam->u32Size)
    {
        memcpy(&pTempCtx->tIspSnrEarlyInitParam, ptVpeIspSnrEarlyInitParam, sizeof(MhalVpeIspSensorEarlyInitParam_t));
    }
    else
    {
        memset(&pTempCtx->tIspSnrEarlyInitParam, 0, sizeof(MhalVpeIspSensorEarlyInitParam_t));
        ISPMID_ERR("[%s] line:%d!\n", __FUNCTION__, 2158);
        bRet = 0;
    }

    return bRet;
}

MS_BOOL MHalVpeIspInit(MHAL_ISP_DEV DevId)
{
    MS_BOOL bRet = 1;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return 0;
    }

    if (gVpeIspInit[DevId] == E_ISP_INIT_BY_CREATE)
        return bRet;

    if (CameraInit(DevId))
    {
        ISPMID_ERR("[%s] %d Error!\n", __FUNCTION__, 2187);
        bRet = 0;
    }
    ISPMID_INFO(KERN_WARNING "[%s] Ret = %hhd\n", __FUNCTION__, bRet);
    gVpeIspInit[DevId] = E_ISP_INIT_BY_CREATE;

    return bRet;
}

MS_BOOL MHalVpeIspDeInit(MHAL_ISP_DEV DevId)
{
    MS_BOOL bRet = 1;

    if (DevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, DevId);
        return 0;
    }

    if (gVpeIspInit[DevId] == E_ISP_INIT_BY_CREATE)
    {
        CameraDeInit(DevId);
        ISPMID_INFO(KERN_WARNING "[%s] Ret = %hhd\n", __FUNCTION__, bRet);
        gVpeIspInit[DevId] = E_ISP_INIT_DEINIT;
    }

    return bRet;
}
