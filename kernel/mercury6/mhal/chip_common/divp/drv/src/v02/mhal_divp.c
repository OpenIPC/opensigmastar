#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_divp_datatype.h"
#include "../../inc/v02/drv_divp.h"
#include "cam_os_wrapper.h"
#include "../../inc/v02/linux/divp_dbg.h"
#include "../../../hal/common/v02/hal_divp_common.h"
#include "../../inc/v02/drv_divp_os.h"
#include <linux/string.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MHAL_SUCCESS 0
#define MHAL_FAILURE (-1)

#define DIVP_MAX_CHN_NUM 34
#define DIVP_CHIP_CAPS   0x7

#define DIVP_ERR(fmt, args...) CamOsPrintf("\033[1;31m" fmt "\033[0m", ##args)

#define DIVP_CHECK_DEVID(id)                                                  \
    do                                                                        \
    {                                                                         \
        if (DRV_DIVP_CheckDevId((DRV_DIVP_DevId_e)(id)) == FALSE)             \
        {                                                                     \
            DIVP_ERR("[%s] Dev Id <%s> not support!\n", __FUNCTION__, (id));  \
            return MHAL_FAILURE;                                              \
        }                                                                     \
    } while (0)

#define DIVP_CHECK_POINTER(ptr)                                               \
    do                                                                        \
    {                                                                         \
        if ((ptr) == NULL)                                                    \
        {                                                                     \
            DIVP_ERR("Null pointer : " #ptr " = %p .\n", (ptr));              \
            return MHAL_FAILURE;                                              \
        }                                                                     \
    } while (0)

#define DIVP_MHAL_BPP(fmt)                                                                          \
    (((fmt) == E_MHAL_PIXEL_FRAME_YUV422_YUYV || (fmt) == E_MHAL_PIXEL_FRAME_RGB565                \
      || (fmt) == E_MHAL_PIXEL_FRAME_YUV422_UYVY || (fmt) == E_MHAL_PIXEL_FRAME_YUV422_YVYU        \
      || (fmt) == E_MHAL_PIXEL_FRAME_YUV422_VYUY)                                                   \
         ? 2                                                                                        \
         : (((fmt) == E_MHAL_PIXEL_FRAME_ARGB8888 || (fmt) == E_MHAL_PIXEL_FRAME_ABGR8888) ? 4 : 1))

static inline DRV_DIVP_Format_e _MHAL_DIVP_TransFormat(MHalPixelFormat_e inFmt);
static inline void _MHAL_DIVP_TransInst(DRV_DIVP_InstInfo_t *pDivpInst, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps);
MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx);
MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx);
MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);
MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void);
MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId);
MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum);

MS_U32 gDivpDbgLvl;
DRV_DIVP_DevInfo_t gstDivpRes[1];
static char _gCtxName[32] = "DIVP_Ctx";

static inline DRV_DIVP_Format_e _MHAL_DIVP_TransFormat(MHalPixelFormat_e inFmt)
{
    DRV_DIVP_Format_e outFmt;

    switch (inFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            outFmt = E_DRV_DIVP_FMT_YUV422_YUYV;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            outFmt = E_DRV_DIVP_FMT_YUV422_YVYU;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            outFmt = E_DRV_DIVP_FMT_YUV422_UYVY;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            outFmt = E_DRV_DIVP_FMT_YUV422_VYUY;
            break;
        case E_MHAL_PIXEL_FRAME_RGB565:
            outFmt = E_DRV_DIVP_FMT_RGB565;
            break;
        case E_MHAL_PIXEL_FRAME_ARGB8888:
            outFmt = E_DRV_DIVP_FMT_ARGB8888;
            break;
        case E_MHAL_PIXEL_FRAME_ABGR8888:
            outFmt = E_DRV_DIVP_FMT_ABGR8888;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            outFmt = E_DRV_DIVP_FMT_YUV420_SP;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            outFmt = E_DRV_DIVP_FMT_YUV420_SP_VU;
            break;
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264:
            outFmt = E_DRV_DIVP_FMT_YUV420_TILE;
            break;
        default:
            outFmt = E_DRV_DIVP_FMT_MAX;
            break;
    }

    return outFmt;
}

static inline void _MHAL_DIVP_TransInst(DRV_DIVP_InstInfo_t *pDivpInst, MHAL_DIVP_InputInfo_t *pstDivpInputInfo,
                                        MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    pDivpInst->stAttr.stCropWin.u16X = pstDivpInputInfo->stCropWin.u16X;
    pDivpInst->stAttr.stCropWin.u16Y = pstDivpInputInfo->stCropWin.u16Y;
    pDivpInst->stAttr.stCropWin.u16Width = pstDivpInputInfo->stCropWin.u16Width;
    pDivpInst->stAttr.stCropWin.u16Height = pstDivpInputInfo->stCropWin.u16Height;

    pDivpInst->stDiprInfo.u16Width = pstDivpInputInfo->u16InputWidth;
    pDivpInst->stDiprInfo.u16Height = pstDivpInputInfo->u16InputHeight;
    pDivpInst->stDiprInfo.u16Pitch = pstDivpInputInfo->u16Stride[0] / DIVP_MHAL_BPP(pstDivpInputInfo->ePxlFmt);
    pDivpInst->stDiprInfo.u32YAddr = pstDivpInputInfo->u64BufAddr[0];
    pDivpInst->stDiprInfo.u32UAddr = pstDivpInputInfo->u64BufAddr[1];
    pDivpInst->stDiprInfo.u32VAddr = pstDivpInputInfo->u64BufAddr[2];
    pDivpInst->stDiprInfo.eFmt = _MHAL_DIVP_TransFormat(pstDivpInputInfo->ePxlFmt);

    pDivpInst->stDipwInfo.u16Width = pstDivpOutputInfo->u16OutputWidth;
    pDivpInst->stDipwInfo.u16Height = pstDivpOutputInfo->u16OutputHeight;
    pDivpInst->stDipwInfo.u16Pitch = pstDivpOutputInfo->u16Stride[0] / DIVP_MHAL_BPP(pstDivpOutputInfo->ePxlFmt);
    pDivpInst->stDipwInfo.u32YAddr = pstDivpOutputInfo->u64BufAddr[0];
    pDivpInst->stDipwInfo.u32UAddr = pstDivpOutputInfo->u64BufAddr[1];
    pDivpInst->stDipwInfo.u32VAddr = pstDivpOutputInfo->u64BufAddr[2];
    pDivpInst->stDipwInfo.eFmt = _MHAL_DIVP_TransFormat(pstDivpOutputInfo->ePxlFmt);

    pDivpInst->pstCmdq = pstCmdQInfo;
}

MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId)
{
    DIVP_CHECK_DEVID(eDevId);

    gstDivpRes[eDevId].bInit = TRUE;
    gstDivpRes[eDevId].u16ClearIsrCnt = 0;

    DRV_DIVP_OS_Init();
    DRV_DIVP_OS_ClkOn();
    DRV_DIVP_Init();

    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId)
{
    DIVP_CHECK_DEVID(eDevId);

    DRV_DIVP_DeInit();
    DRV_DIVP_OS_ClkOff();
    DRV_DIVP_OS_DeInit();

    gstDivpRes[eDevId].bInit = FALSE;

    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps)
{
    DIVP_CHECK_DEVID(eDevId);
    DIVP_CHECK_POINTER(pu32Caps);

    *pu32Caps = DIVP_CHIP_CAPS;
    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc,
                                PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx)
{
    DRV_DIVP_InstInfo_t *pDivpInst;
    DRV_DIVP_DevInfo_t *dev;

    DIVP_CHECK_DEVID(eDevId);

    pDivpInst = CamOsMemAlloc(sizeof(DRV_DIVP_InstInfo_t));
    if (pDivpInst == NULL)
    {
        DIVP_ERR("[%s] Malloc error, pDivpInst == NULL\n", __FUNCTION__);
        return MHAL_FAILURE;
    }

    memset(pDivpInst, 0, sizeof(DRV_DIVP_InstInfo_t));
    pDivpInst->eDevId = (DRV_DIVP_DevId_e)eDevId;
    pDivpInst->u16MaxWidth = u16MaxWidth;
    pDivpInst->u16MaxHeight = u16MaxHeight;

    if (pfAlloc)
    {
        pDivpInst->pfAlloc = pfAlloc;
    }
    if (pfFree)
    {
        pDivpInst->pfFree = pfFree;
    }

    dev = &gstDivpRes[eDevId];
    dev->u8NumOpening++;
    CamOsSnprintf(pDivpInst->pCtxString, sizeof(pDivpInst->pCtxString), "%s%d", _gCtxName, dev->u8NumOpening);

    pDivpInst->u8ChannelId = 0;
    while (dev->ctx[pDivpInst->u8ChannelId] != NULL)
    {
        pDivpInst->u8ChannelId++;
        if (pDivpInst->u8ChannelId >= DIVP_MAX_CHN_NUM)
        {
            DIVP_ERR("[%s] Open too many channels!!!!\n", __FUNCTION__);
            CamOsMemRelease(pDivpInst);
            return MHAL_FAILURE;
        }
    }

    dev->ctx[pDivpInst->u8ChannelId] = pDivpInst;
    *ppCtx = pDivpInst;

    return DRV_DIVP_CreateInstance(pDivpInst->u8ChannelId) ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx)
{
    DRV_DIVP_InstInfo_t *pDivpInst = (DRV_DIVP_InstInfo_t *)pCtx;
    DRV_DIVP_DevInfo_t *dev;
    MS_U8 u8ChannelId;

    if (pDivpInst == NULL)
    {
        DIVP_ERR("[%s] Free memory error, pDivpInst == NULL\n", __FUNCTION__);
        return MHAL_FAILURE;
    }

    dev = &gstDivpRes[pDivpInst->eDevId];
    dev->ctx[pDivpInst->u8ChannelId] = NULL;

    if (dev->u8NumOpening)
        dev->u8NumOpening--;
    if (dev->u8NumOpening == 0)
    {
        DRV_DIVP_DeInit();
    }

    if (pDivpInst->pfAlloc)
    {
        pDivpInst->pfAlloc = NULL;
    }
    if (pDivpInst->pfFree)
    {
        pDivpInst->pfFree = NULL;
    }

    u8ChannelId = pDivpInst->u8ChannelId;
    CamOsMemRelease(pDivpInst);

    return DRV_DIVP_DestroyInstance(u8ChannelId) ? MHAL_SUCCESS : MHAL_FAILURE;
}

MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    DIVP_ERR("[%s] Not support!\n", __FUNCTION__);
    return MHAL_FAILURE;
}

MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo,
                                 MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    DRV_DIVP_InstInfo_t *pDivpInst = (DRV_DIVP_InstInfo_t *)pCtx;
    DRV_DIVP_DevInfo_t *dev;
    MS_BOOL ret;

    dev = &gstDivpRes[pDivpInst->eDevId];
    dev->u8FinalChnId = pDivpInst->u8ChannelId;

    _MHAL_DIVP_TransInst(pDivpInst, pstDivpInputInfo, pstDivpOutputInfo, pstCmdQInfo);
    ret = DRV_DIVP_Process(pDivpInst);

    return ret ? MHAL_SUCCESS : 0xFF;
}

MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    DRV_DIVP_InstInfo_t *pDivpInst = (DRV_DIVP_InstInfo_t *)pCtx;

    if (pDivpInst == NULL)
    {
        DIVP_ERR("[%s] pDivpInst = NULL\n", __FUNCTION__);
        return MHAL_FAILURE;
    }

    switch (eAttrType)
    {
        case E_MHAL_DIVP_ATTR_TNR:
            pDivpInst->stAttr.eTnrLevel = *(const DRV_DIVP_TnrLevel_e *)pAttrParam;
            if (pDivpInst->stAttr.eTnrLevel != E_DRV_DIVP_TNR_LEVEL_OFF)
            {
                DIVP_ERR("[%s] E_MHAL_DIVP_ATTR_TNR is not support .\n", __FUNCTION__);
                return MHAL_FAILURE;
            }
            break;
        case E_MHAL_DIVP_ATTR_DI:
            pDivpInst->stAttr.eDiType = *(const DRV_DIVP_DiType_e *)pAttrParam;
            if (pDivpInst->stAttr.eDiType != E_DRV_DIVP_DI_TYPE_OFF)
            {
                DIVP_ERR("[%s] E_MHAL_DIVP_ATTR_DI is not support .\n", __FUNCTION__);
                return MHAL_FAILURE;
            }
            break;
        case E_MHAL_DIVP_ATTR_ROTATE:
            pDivpInst->stAttr.stMirror.bHMirror ^= (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_180);
            pDivpInst->stAttr.stMirror.bVMirror ^= (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_180);
            pDivpInst->stAttr.eRotateType = *(const DRV_DIVP_Rotate_e *)pAttrParam;
            pDivpInst->stAttr.stMirror.bHMirror ^= (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_180);
            pDivpInst->stAttr.stMirror.bVMirror ^= (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_180);
            pDivpInst->bRot = (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_90
                               || pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_270)
                                  ? TRUE
                                  : FALSE;
            break;
        case E_MHAL_DIVP_ATTR_CROP:
            break;
        case E_MHAL_DIVP_ATTR_MIRROR:
            pDivpInst->stAttr.stMirror.bHMirror = ((const MHAL_DIVP_Mirror_t *)pAttrParam)->bHMirror;
            pDivpInst->stAttr.stMirror.bVMirror = ((const MHAL_DIVP_Mirror_t *)pAttrParam)->bVMirror;
            pDivpInst->stAttr.stMirror.bHMirror ^= (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_180);
            pDivpInst->stAttr.stMirror.bVMirror ^= (pDivpInst->stAttr.eRotateType == E_DRV_DIVP_ROTATE_180);
            break;
        case E_MHAL_DIVP_ATTR_INPUTSRC:
            pDivpInst->stAttr.eInputSrc = *(const DRV_DIVP_InputSrc_e *)pAttrParam;
            break;
        default:
            DIVP_ERR("[%s] Unkonwn parameter type !!!!\n", __FUNCTION__);
            return MHAL_FAILURE;
    }

    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable)
{
    DRV_DIVP_EnableFrameDoneIsr(bEnable);

    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void)
{
    gstDivpRes[0].u16ClearIsrCnt++;
    DRV_DIVP_CleanFrameDoneIsr(NULL);

    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId)
{
    if (eEventId == E_MHAL_CMDQEVE_DIP_TRIG)
    {
        pstCmdQInfo->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInfo, E_MHAL_CMDQEVE_DIP_TRIG);
    }
    else
    {
        DIVP_ERR("[%s] Unkonwn CmdQ event ID!!!!\n", __FUNCTION__);
        return MHAL_FAILURE;
    }

    DRV_DIVP_CleanFrameDoneIsr(pstCmdQInfo);

    return MHAL_SUCCESS;
}

MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum)
{
    return DRV_DIVP_OS_GetIrqNum(pu32IrqNum) ? MHAL_SUCCESS : MHAL_FAILURE;
}
