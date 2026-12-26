#ifdef MI_SCL_IMPL_C

#include "cam_fs_wrapper.h"
#include "drv_clock.h"

#define MI_SCL_INQUIRE_TBL_SIZE        8000
#define MI_SCL_PATGEN_DEFAULT_WIDTH    1280
#define MI_SCL_PATGEN_DEFAULT_HEIGHT   720
#define MI_SCL_PATGEN_MAX_SIZE         8192
#define MI_SCL_HVSP_PORT_NUM           3
#define MI_SCL_HVSP_FILTER_TBL_NUM     14
#define MI_SCL_HVSP_FILTER_HOR_OFFSET  (MI_SCL_HVSP_FILTER_TBL_NUM / 2)
#define MI_SCL_HVSP_FILTER_TBL_LEN     320
#define MI_SCL_HVSP_FILTER_TBL_LEN_2LV 640
#define MI_SCL_HVSP_TBL_STRING_LEN     16

#define MI_SCL_FILTER_TBL_NEED_BYPASS_UPDATE 0x1
#define MI_SCL_FILTER_TBL_USER               0x2
#define MI_SCL_FILTER_TBL_REG_UPDATE         0x4
#define MI_SCL_FILTER_TBL_CHN_UPDATE         0x8

#define MI_SCL_GET_HAL_INMODE(enInputMode, enInputDevNum)                                                                            \
    ((enInputMode) == E_MHAL_SCL_INPUT_MODE_ISP                                                                                      \
         ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0 ? E_HAL_SCL_COMMON_INMODE_ISP : E_HAL_SCL_COMMON_INMODE_MAX)                 \
         : (enInputMode) == E_MHAL_SCL_INPUT_MODE_VIF                                                                                \
               ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0 ? E_HAL_SCL_COMMON_INMODE_VIF : E_HAL_SCL_COMMON_INMODE_MAX)           \
               : (enInputMode) == E_MHAL_SCL_INPUT_MODE_RDMA                                                                         \
                     ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0                                                                 \
                            ? E_HAL_SCL_COMMON_INMODE_RDMA                                                                           \
                            : (enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_1 ? E_HAL_SCL_COMMON_INMODE_RDMA1 : E_HAL_SCL_COMMON_INMODE_MAX) \
                     : E_HAL_SCL_COMMON_INMODE_MAX)

typedef struct
{
    MI_U32 u32StrCnt;
    char **ppszStr;
} MI_SCL_DRVCFG_SplitStr_t;

MI_S32 MI_SCL_DRVCFG_Process(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bRegFlip);
void MI_SCL_DRVCFG_ClkSetEnable(MI_SCL_IMPL_ClkType_e eClkType, MI_BOOL bEn);

void MI_SCL_DRVCFG_TsemInit(void)
{
    CamOsMemset(&g_stSclModRes.stDrvCfgSemaphore, 0, sizeof(g_stSclModRes.stDrvCfgSemaphore));
    CamOsTsemInit(&g_stSclModRes.stDrvCfgSemaphore, 1);
}

void MI_SCL_DRVCFG_TsemDeInit(void)
{
    CamOsTsemDeinit(&g_stSclModRes.stDrvCfgSemaphore);
    CamOsMemset(&g_stSclModRes.stDrvCfgSemaphore, 0, sizeof(g_stSclModRes.stDrvCfgSemaphore));
}

void MI_SCL_DRVCFG_TsemDown(void)
{
    CamOsTsemDown(&g_stSclModRes.stDrvCfgSemaphore);
}

void MI_SCL_DRVCFG_TsemUp(void)
{
    CamOsTsemUp(&g_stSclModRes.stDrvCfgSemaphore);
}

MI_S32 MI_SCL_DRVCFG_GetRingLineCnt(MI_U16 u16RingLineCnt, MI_SYS_RAM_e eRam, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16PortBufHeight,
                                    MI_U16 *pu16RingBufHeight)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        *pu16RingBufHeight = eRam == E_MI_SYS_SRAM ? 16 : u16PortBufHeight;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu16RingBufHeight = eRam == E_MI_SYS_SRAM ? 16 : u16PortBufHeight;
    }
    else
    {
        DBG_ERR(71, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (u16RingLineCnt != 0xffff)
    {
        *pu16RingBufHeight = u16RingLineCnt;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_DRVCFG_CalcSwCropYCShift(MI_SYS_WindowRect_t *pstCropRect, MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo, MI_U32 *pu32YShift,
                                               MI_U32 *pu32UShift, MI_U32 *pu32VShift)
{
    MI_SYS_PixelFormat_e ePixelFormat = pstBuffInfo->ePixelFormat;
    MI_U32 *pu32Stride = pstBuffInfo->stPlaneBuffInfo[0].u32Stride;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32UShift = pu32Stride[1] * (pstCropRect->u16Y / 2) + pstCropRect->u16X;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32UShift = *pu32YShift;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X * 2;
        *pu32UShift = 0;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X * 4;
        *pu32UShift = 0;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32UShift = pu32Stride[1] * pstCropRect->u16Y + pstCropRect->u16X / 2;
        *pu32VShift = pu32Stride[2] * pstCropRect->u16Y + pstCropRect->u16X / 2;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32UShift = pu32Stride[1] * (pstCropRect->u16Y / 2) + pstCropRect->u16X / 2;
        *pu32VShift = pu32Stride[2] * (pstCropRect->u16Y / 2) + pstCropRect->u16X / 2;
    }

    return MI_SUCCESS;
}

static MI_SCL_IMPL_LastType_e _MI_SCL_DRVCFG_IsLastChn(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U16 u16AllChnCnt = 0;
    MI_U16 u16DevChnCnt = 0;
    MI_U32 DevId;
    MI_U32 ChnId;

    for (DevId = 0; DevId < MI_SCL_DEV_MAX_NUM; DevId++)
    {
        if (g_stSclModRes.stDevRes[DevId].bCreate)
        {
            for (ChnId = 0; ChnId < sizeof(g_stSclModRes.stDevRes[DevId].pstChnRes) / sizeof(g_stSclModRes.stDevRes[DevId].pstChnRes[0]); ChnId++)
            {
                if (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate)
                {
                    u16AllChnCnt++;
                    if (DevId == pstChnRes->devId)
                    {
                        u16DevChnCnt++;
                    }
                }
            }
        }
    }

    return u16AllChnCnt == 1 ? E_MI_SCL_IMPL_LAST_TYPE_ALL : u16DevChnCnt == 1 ? E_MI_SCL_IMPL_LAST_TYPE_ONE : E_MI_SCL_IMPL_LAST_TYPE_NONE;
}

static MI_S32 _MI_SCL_DRVCFG_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    return CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);
}

static void _MI_SCL_DRVCFG_CalcVsyncDiffDoneTime(MI_SCL_IMPL_IrqStat_t *pIrqSt, MI_U64 u64CurTime)
{
    pIrqSt->u64CurVsyncDiffDoneTime = u64CurTime - pIrqSt->u64VsyncTime;
    pIrqSt->u64AccVsyncDiffDoneTime += pIrqSt->u64CurVsyncDiffDoneTime;
    if (pIrqSt->u16IrqCnt[E_MI_SCL_IMPL_IRQ_DONE] % 10 == 0)
    {
        pIrqSt->u16HwFps100x = pIrqSt->u64AccVsyncDiffDoneTime < 10 ? 24412 : 100000000ULL / (pIrqSt->u64AccVsyncDiffDoneTime / 10);
        pIrqSt->u64AccVsyncDiffDoneTime = 0;
    }
}

static MI_S32 _MI_SCL_DRVCFG_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf,
                               MI_SYS_WindowRect_t *pstSrcRect)
{
    return g_mi_sys_internal_apis.mi_sys_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}

static MI_S32 _MI_SCL_DRVCFG_EnableIrq(MHalVpeSclIrq_t *pCfg)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = MI_SCL_GET_HAL_INMODE(pCfg->enInputMode, pCfg->enInputDevNum);
    MI_SCL_IMPL_IrqInfo_t *pstIrqInfo;
    MI_SCL_IMPL_IrqType_e enIrq;
    MI_U64 u64Bit = 0;
    MI_BOOL bEn;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_MAX)
    {
        DBG_ERR(226, "SCL get_hal_inmode fail\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstIrqInfo = &g_stSclModRes.astIrqInfo[enHalInMode];
    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        if (pCfg->u8En)
        {
            if (pstIrqInfo->bIrqEn)
            {
                return MI_SUCCESS;
            }
            pstIrqInfo->enIrqMode = pCfg->enIrqMode;
            pstIrqInfo->bIrqEn = TRUE;
            for (enIrq = E_MI_SCL_IMPL_IRQ_VSYNC; enIrq < E_MI_SCL_IMPL_IRQ_MAX; enIrq++)
            {
                if (HAL_SCL_IRQ_GetIrqBit(enIrq, enHalInMode, &u64Bit))
                {
                    if ((pstIrqInfo->enIrqMode & E_MHAL_SCL_IRQ_MULTIINT_MODE) || enIrq == E_MI_SCL_IMPL_IRQ_DONE || enIrq == E_MI_SCL_IMPL_IRQ_CRC_FAIL)
                    {
                        pstIrqInfo->u64CheckBit |= u64Bit;
                        bEn = TRUE;
                    }
                    else
                    {
                        pstIrqInfo->u64CheckBit &= ~u64Bit;
                        bEn = FALSE;
                    }
                    HAL_SCL_IRQ_SetIrqMask(bEn, u64Bit, enHalInMode);
                    HAL_SCL_IRQ_SetIrqClear(enHalInMode, u64Bit);
                }
            }
        }
        else
        {
            pstIrqInfo->enIrqMode = 0;
            pstIrqInfo->bIrqEn = FALSE;
            for (enIrq = E_MI_SCL_IMPL_IRQ_VSYNC; enIrq < E_MI_SCL_IMPL_IRQ_MAX; enIrq++)
            {
                if (HAL_SCL_IRQ_GetIrqBit(enIrq, enHalInMode, &u64Bit))
                {
                    HAL_SCL_IRQ_SetIrqMask(FALSE, u64Bit, enHalInMode);
                    HAL_SCL_IRQ_SetIrqClear(enHalInMode, u64Bit);
                }
            }
        }
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (pCfg->u8En)
        {
            if (pstIrqInfo->bIrqEn)
            {
                return MI_SUCCESS;
            }
            pstIrqInfo->bIrqEn = TRUE;
            HAL_SCL_DIP_SetIrqMask(TRUE, enHalInMode);
        }
        else
        {
            pstIrqInfo->bIrqEn = FALSE;
            HAL_SCL_DIP_SetIrqMask(FALSE, enHalInMode);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, CamOsIrqHandler pfnIsr)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MHalVpeSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;
    MHalVpeIrqEnableMode_e eIrqMode;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ROT;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_MAP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME1)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_2;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_HVP_REALTIME0)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_HVP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else
    {
        DBG_ERR(369, "Source select %d, no support \n", eSrcSelect);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstMhalIrqCfg->enIrqMode = pstDevDbgAttr->u32IrqMode ? pstDevDbgAttr->u32IrqMode : eIrqMode;
    pstMhalIrqCfg->u8En = TRUE;
    pstMhalIrqCfg->enOutputPort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    pstMhalIrqCfg->enMatchlinePort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    if (pstSclIsrAttr->u32IrqNum == 0)
    {
        if (((pstMhalIrqCfg->enInputMode == E_MHAL_SCL_INPUT_MODE_ISP || pstMhalIrqCfg->enInputMode == E_MHAL_SCL_INPUT_MODE_VIF)
             && pstMhalIrqCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)
            || (pstMhalIrqCfg->enInputMode == E_MHAL_SCL_INPUT_MODE_RDMA && pstMhalIrqCfg->enInputDevNum <= E_MHAL_SCL_INPUT_DEVICE_1))
        {
            pstSclIsrAttr->u32IrqNum =
                g_stSclModRes.pstSclPlatformAttr->au32SclIrqId[MI_SCL_GET_HAL_INMODE(pstMhalIrqCfg->enInputMode, pstMhalIrqCfg->enInputDevNum)];
        }
        pstSclIsrAttr->devId = pstDevRes->devId;
        if (_MI_SCL_DRVCFG_RequestIrq(pstSclIsrAttr->u32IrqNum, pfnIsr, "SCL-IRQ", pstSclIsrAttr) < 0)
        {
            DBG_ERR(402, "SCL Fail to request_irq: %d.\n", pstSclIsrAttr->u32IrqNum);
        }
    }
    DBG_KMSG(406, "dev %d sorce %d _MI_SCL_DRVCFG_EnableIrq inputmode %d irqmode 0x%x, portmode 0x%x, bEn %d \n", pstDevRes->devId, eSrcSelect,
             pstMhalIrqCfg->enInputMode, pstMhalIrqCfg->enIrqMode, pstMhalIrqCfg->enOutputPort, pstMhalIrqCfg->u8En);
    _MI_SCL_DRVCFG_EnableIrq(pstMhalIrqCfg);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalVpeSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;

    pstMhalIrqCfg->u8En = FALSE;
    DBG_KMSG(422, "Dev %d, srcselect %d, EnableIrq irqmode0x%x, portmode 0x%0x, bEn %d \n", pstDevRes->devId, eSrcSelect,
             pstMhalIrqCfg->enIrqMode, pstMhalIrqCfg->enOutputPort, pstMhalIrqCfg->u8En);
    _MI_SCL_DRVCFG_EnableIrq(pstMhalIrqCfg);
    _MI_SCL_DRVCFG_FreeIrq(pstSclIsrAttr->u32IrqNum, pstSclIsrAttr);
    pstSclIsrAttr->u32IrqNum = 0;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
    MHalVpeSclIrq_t *pstMhalSclIrqRes = &g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg;
    HAL_SCL_COMMON_InModeType_e enHalInMode;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U32 i;

    if (pstDevDbgAttr->stPatGenAttr.bPatternEn == TRUE)
    {
        u16Width = pstDevDbgAttr->stPatGenAttr.stPatSize.u16Width;
        u16Height = pstDevDbgAttr->stPatGenAttr.stPatSize.u16Height;
        pstChnRes->stHalTopRes.stPatCfg.bEnable = TRUE;
        pstChnRes->stHalTopRes.stPatCfg.eType = pstDevDbgAttr->stPatGenAttr.u32PatternMode;
        pstChnRes->stHalTopRes.u16PatToggle = 1;
        pstChnRes->stHalTopRes.bPatChange = TRUE;
    }
    else
    {
        u16Width = MI_SCL_PATGEN_DEFAULT_WIDTH;
        u16Height = MI_SCL_PATGEN_DEFAULT_HEIGHT;
        pstChnRes->stHalTopRes.stPatCfg.bEnable = FALSE;
        pstChnRes->stHalTopRes.stPatCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN;
        pstChnRes->stHalTopRes.u16PatToggle = 1;
        pstChnRes->stHalTopRes.bPatChange = FALSE;
    }
    DBG_KMSG(465, "chn%d, MI_SCL_DRVCFG_ChnAttachScl inputmode %d, inputdevnum %d, outputmode %d\n", pstChnRes->chnId,
             pstMhalSclIrqRes->enInputMode, pstMhalSclIrqRes->enInputDevNum, pstChnRes->u32NeedUseHWOutPortMask);

    enHalInMode = MI_SCL_GET_HAL_INMODE(pstMhalSclIrqRes->enInputMode, pstMhalSclIrqRes->enInputDevNum);
    if (pstChnRes->stHalTopRes.eHalInMode != enHalInMode)
    {
        pstChnRes->stHalTopRes.eHalInMode = enHalInMode;
        pstChnRes->stHalTopRes.bInModeChange = TRUE;
    }
    pstChnRes->stHalTopRes.eOutMode = pstChnRes->u32NeedUseHWOutPortMask;
    if (pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1)
    {
        pstChnRes->stHalTopRes.eOutMode |= 1 << E_MHAL_SCL_INPUT_PORT;
    }
    u16Width = u16Width < MI_SCL_PATGEN_MAX_SIZE ? u16Width : MI_SCL_PATGEN_MAX_SIZE;
    u16Height = u16Height < MI_SCL_PATGEN_MAX_SIZE ? u16Height : MI_SCL_PATGEN_MAX_SIZE;
    for (i = 0; i < E_MHAL_SCL_PORT_MAX; i++)
    {
        CamOsMemset(&pstChnRes->astHalPipeRes[i].stAttr, 0, sizeof(MI_SCL_IMPL_PipeAttr_t));
        pstChnRes->astHalPipeRes[i].stAttr.stPreCrop.u16Width = u16Width;
        pstChnRes->astHalPipeRes[i].stAttr.stPreCrop.u16Height = u16Height;
        pstChnRes->astHalPipeRes[i].stAttr.stSize.u16Width = u16Width;
        pstChnRes->astHalPipeRes[i].stAttr.stSize.u16Height = u16Height;
        pstChnRes->astHalPipeRes[i].stAttr.eFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    }
    if ((pstChnRes->stHalTopRes.eOutMode & E_MHAL_SCL_OUTPUT_MODE_PORT2) && pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        pstChnRes->stHalTopRes.bVdaChange = TRUE;
        pstChnRes->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.bEn = pstDevDbgAttr->bEnable2LVScalingdown;
    }
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_CreateChannel(pstChnRes);
    MI_SCL_DRVCFG_TsemUp();
    MI_SCL_DRVCFG_Process(pstChnRes, FALSE);
    pstChnRes->bAttach = TRUE;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_LastType_e eLastType;
    MI_U32 i;

    if (pstChnRes->bAttach == TRUE)
    {
        DBG_KMSG(522, "chn%d, MI_SCL_DRVCFG_ChnDetachScl \n", pstChnRes->chnId);
        eLastType = _MI_SCL_DRVCFG_IsLastChn(pstChnRes);
        if (eLastType == E_MI_SCL_IMPL_LAST_TYPE_ONE || eLastType == E_MI_SCL_IMPL_LAST_TYPE_ALL)
        {
            MI_SCL_DRVCFG_TsemDown();
            if (pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
            {
                HAL_SCL_IRQ_ForceCmdqIrqEn(TRUE, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
                HAL_SCL_CHIP_WaitCmdqIdle(pstChnRes);
                HAL_SCL_IRQ_ForceCmdqIrqEn(FALSE, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            }
            HAL_SCL_CHIP_HwClose(pstChnRes);
            if (eLastType == E_MI_SCL_IMPL_LAST_TYPE_ALL)
            {
                HAL_SCL_CHIP_SwReset(TRUE, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            }
            MI_SCL_DRVCFG_TsemUp();
        }
        CamOsMemset(pstChnRes->stHalTopRes.pvInquireTbl, 0, MI_SCL_INQUIRE_TBL_SIZE);
        pstChnRes->stHalTopRes.u32TblCnt = 0;
        pstChnRes->bAttach = FALSE;
        for (i = 0; i < E_MHAL_SCL_PORT_MAX; i++)
        {
            CamOsMemset(&pstChnRes->astHalPipeRes[i].stAttr, 0, sizeof(MI_SCL_IMPL_PipeAttr_t));
        }
    }
    else
    {
        DBG_ERR(557, "chn%d, not attach \n", pstChnRes->chnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_InputConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT];
    MHalVpeSclCrcMode_e eCrc = pstInputBuffInfo->bCrcCheck ? E_MHAL_VPE_SCL_CRC_AFTER_FRM : E_MHAL_VPE_SCL_CRC_NONE;
    MHalVpeWDMAType_e eDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MI_SYS_PixelFormat_e ePixelFormat;

    MI_SCL_TRANS_BindModeToDmaType(pstInputRes->stBindSetting.u16BindMode, &pstInputRes->stBindModeInfo, pstInputBuffInfo->eRam, 0,
                                   pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eBufType, &eDmaType);
    ePixelFormat = pstInputBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8 ? E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                                                                                : pstInputBuffInfo->ePixelFormat;

    if (HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE
        && (pstPipeRes->stAttr.eFormat != ePixelFormat || pstPipeRes->stAttr.eCompress != pstInputBuffInfo->eCompressMode
            || pstPipeRes->stAttr.eWdmaType != eDmaType || pstPipeRes->stAttr.eCrc != eCrc))
    {
        if (eDmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC && pstPipeRes->stAttr.eWdmaType != E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC)
        {
            pstPipeRes->stAttr.bLdcFirstInit = TRUE;
        }
        pstPipeRes->stAttr.eFormat = ePixelFormat;
        pstPipeRes->stAttr.eCompress = pstInputBuffInfo->eCompressMode;
        pstPipeRes->stAttr.eWdmaType = eDmaType;
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstInputRes->stBindModeInfo.u8DevId, pstInputRes->stBindModeInfo.eModId);
        pstPipeRes->stAttr.eCrc = eCrc;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(654, "dev%d chn %d input DmaPortConfig: eCompressMode: %d, ePixelFormat: %d, dmatype %d, enEncDevNum %d, enCrc %d\n",
                 pstChnRes->devId, pstChnRes->chnId, pstPipeRes->stAttr.eCompress, pstPipeRes->stAttr.eFormat, pstPipeRes->stAttr.eWdmaType,
                 pstPipeRes->stAttr.eEncDevNum, pstPipeRes->stAttr.eCrc);
    }
    if (pstPipeRes->stAttr.stSize.u16Width != pstInputRes->stInputRect.u16Width
        || pstPipeRes->stAttr.stSize.u16Height != pstInputRes->stInputRect.u16Height)
    {
        pstPipeRes->stAttr.stSize.u16Width = pstInputRes->stInputRect.u16Width;
        pstPipeRes->stAttr.stSize.u16Height = pstInputRes->stInputRect.u16Height;
        pstPipeRes->stAttr.eMhalFilterType = E_MHAL_VPE_SCL_FILTER_AUTO;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(668, "dev%d chn %d PortSizeConfig input:  res: %u*%u, filter type: %d \n", pstChnRes->devId, pstChnRes->chnId,
                 pstPipeRes->stAttr.stSize.u16Width, pstPipeRes->stAttr.stSize.u16Height, pstPipeRes->stAttr.eMhalFilterType);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_PreOutputDmaConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes,
                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId = pstOutputPortRes->OutputPortId;
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[pstOutputPortRes->eMhalDmaPortId];
    MHalVpeWDMAType_e eDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;

    if (MI_SCL_TRANS_BindModeToDmaType(pstOutputPortRes->stBindSetting.u16BindMode, &pstOutputPortRes->stBindModeInfo, pstOutputTask->eRam,
                                       pstOutputTask->au32LowLatenyParam[portId], pstOutputPortRes->stOutputBufferInfo.ePhylayoutType,
                                       E_MI_SYS_BUFDATA_FRAME, &eDmaType)
        != MI_SUCCESS)
    {
        DBG_ERR(707, "Dev%d, chn%d, outport%d, bindmode %d, eRAM %d, lowlatency %d, get dmatype err \n", pstChnRes->devId,
                pstOutputTask->u16ChnId, portId, pstOutputPortRes->stBindSetting.u16BindMode, pstOutputTask->eRam,
                pstOutputTask->au32LowLatenyParam[portId]);
    }
    if (pstOutputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPipeRes->stAttr.eWdmaType != eDmaType
        && (eDmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI || eDmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI))
    {
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstOutputPortRes->stBindModeInfo.u8DevId, pstOutputPortRes->stBindModeInfo.eModId);
        DBG_KMSG(718, "Dev%d chn %d output %d ClearScl2JpeLineCnt: sclid: %d, enEncDevNum %d\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 portId, pstOutputPortRes->eMhalDmaPortId, pstPipeRes->stAttr.eEncDevNum);
        MI_SCL_DRVCFG_TsemDown();
        HAL_SCL_CHIP_ClearScl2JpeLineCnt(pstOutputPortRes->eMhalDmaPortId, pstChnRes);
        MI_SCL_DRVCFG_TsemUp();
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_OutputAttrConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes,
                                      mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId = pstOutputPortRes->OutputPortId;
    MHalVpeDmaPort_e eMhalPort = pstOutputPortRes->eMhalDmaPortId;
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[eMhalPort];
    MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo = &pstOutputPortRes->stOutputBufferInfo;
    MHalVpeWDMAType_e eDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MHalVpeSclCrcMode_e eCrc;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SCL_IMPL_ChnRes_t *pstOtherChnRes;
    MI_U16 u16Width = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
    MI_U16 u16Height = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
    MI_U32 u32MatchLine;
    MI_U32 i;

    if (pstOutputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_HW_RING && !gp_stSclModDbgParams->pstModuleDbgAttr->bEnableMultiRing)
    {
        u16Height = pstBuffInfo->u16RingBufRealTotalHeight;
    }
    if (MI_SCL_TRANS_BindModeToDmaType(pstOutputPortRes->stBindSetting.u16BindMode, &pstOutputPortRes->stBindModeInfo, pstOutputTask->eRam,
                                       pstOutputTask->au32LowLatenyParam[portId], pstBuffInfo->ePhylayoutType, E_MI_SYS_BUFDATA_FRAME, &eDmaType)
        != MI_SUCCESS)
    {
        DBG_ERR(770, "Dev%d, chn%d, outport%d, bindmode %d, eRAM %d, lowlatency %d, get dmatype err \n", pstChnRes->devId,
                pstOutputTask->u16ChnId, portId, pstOutputPortRes->stBindSetting.u16BindMode, pstOutputTask->eRam,
                pstOutputTask->au32LowLatenyParam[portId]);
    }
    eCrc = pstBuffInfo->bCrcCheck ? E_MHAL_VPE_SCL_CRC_AFTER_FRM : E_MHAL_VPE_SCL_CRC_NONE;
    ePixelFormat = pstBuffInfo->ePixelFormat;
    if (pstOutputPortRes->bEnableTileMode == TRUE && ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_TILE_420;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    }

    u32MatchLine = pstOutputTask->au32LowLatenyParam[portId];
    if (pstPipeRes->stAttr.eFormat != ePixelFormat || pstPipeRes->stAttr.eWdmaType != eDmaType || pstPipeRes->stAttr.u16MatchLine != u32MatchLine
        || pstPipeRes->stAttr.eCompress != pstBuffInfo->eCompressMode || pstPipeRes->stAttr.eCrc != eCrc)
    {
        if (u32MatchLine > u16Height)
        {
            DBG_ERR(799, "port%d MatchLine is %d >  height %d\n", portId, pstOutputTask->au32LowLatenyParam[portId], u16Height);
            return MI_SUCCESS;
        }
        pstPipeRes->stAttr.eFormat = ePixelFormat;
        pstPipeRes->stAttr.eWdmaType = eDmaType;
        pstPipeRes->stAttr.u16MatchLine = u32MatchLine;
        pstPipeRes->stAttr.eCompress = pstBuffInfo->eCompressMode;
        pstPipeRes->stAttr.eCrc = eCrc;
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstOutputPortRes->stBindModeInfo.u8DevId, pstOutputPortRes->stBindModeInfo.eModId);
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(812,
                 "Dev%d chn %d outputDmaPortConfig: sclid: %d, enCompress: %d, enFormat: %d, dmatype %d, MatchLine %d, enEncDevNum %d, ,enCrc "
                 "%d\n",
                 pstChnRes->devId, pstOutputTask->u16ChnId, eMhalPort, pstPipeRes->stAttr.eCompress, pstPipeRes->stAttr.eFormat,
                 pstPipeRes->stAttr.eWdmaType, pstPipeRes->stAttr.u16MatchLine, pstPipeRes->stAttr.eEncDevNum, pstPipeRes->stAttr.eCrc);
    }

    if (pstPipeRes->stAttr.stSize.u16Width != u16Width || pstPipeRes->stAttr.stSize.u16Height != u16Height
        || pstPipeRes->stAttr.u16HStart != pstOutputPortRes->stByteWriteInfo.u16PixelOffset
        || pstPipeRes->stAttr.bByteWriteEn != pstOutputPortRes->stByteWriteInfo.u8Enable
        || pstPipeRes->stAttr.eMhalFilterType != pstOutputPortRes->eMhalFilterType)
    {
        pstPipeRes->stAttr.stSize.u16Width = u16Width;
        pstPipeRes->stAttr.stSize.u16Height = u16Height;
        pstPipeRes->stAttr.u16HStart = pstOutputPortRes->stByteWriteInfo.u16PixelOffset;
        pstPipeRes->stAttr.bByteWriteEn = pstOutputPortRes->stByteWriteInfo.u8Enable;
        pstPipeRes->stAttr.eMhalFilterType = pstOutputPortRes->eMhalFilterType;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(831, "Dev%d chn %d PortSizeConfig: sclid: %d, u16Width: %u, u16Height: %d, bytewrite(%d,%d), filter %d\n", pstChnRes->devId,
                 pstOutputTask->u16ChnId, eMhalPort, pstPipeRes->stAttr.stSize.u16Width, pstPipeRes->stAttr.stSize.u16Height,
                 pstPipeRes->stAttr.u16HStart, pstPipeRes->stAttr.bByteWriteEn, pstPipeRes->stAttr.eMhalFilterType);
    }

    if (eMhalPort != E_MHAL_SCL_OUTPUT_PORTROT
        && (pstPipeRes->stAttr.stPreCrop.u16X != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X
            || pstPipeRes->stAttr.stPreCrop.u16Y != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y
            || pstPipeRes->stAttr.stPreCrop.u16Width != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width
            || pstPipeRes->stAttr.stPreCrop.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height || !pstPipeRes->stAttr.bCropEn))
    {
        pstPipeRes->stAttr.bCropEn = TRUE;
        CamOsMemcpy(&pstPipeRes->stAttr.stPreCrop, &pstOutputPortRes->stOutPutParam.stSCLOutCropRect, sizeof(MI_SYS_WindowRect_t));
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(851, "Dev%d chn %d, PreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 eMhalPort, pstPipeRes->stAttr.bCropEn, pstPipeRes->stAttr.stPreCrop.u16X, pstPipeRes->stAttr.stPreCrop.u16Y,
                 pstPipeRes->stAttr.stPreCrop.u16Width, pstPipeRes->stAttr.stPreCrop.u16Height);
    }

    if (pstPipeRes->stAttr.bMirror != pstOutputPortRes->stOutPutParam.bMirror || pstPipeRes->stAttr.bFlip != pstOutputPortRes->stOutPutParam.bFlip)
    {
        pstPipeRes->stAttr.bMirror = pstOutputPortRes->stOutPutParam.bMirror;
        pstPipeRes->stAttr.bFlip = pstOutputPortRes->stOutPutParam.bFlip;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(863, "Dev%d chn %d, PortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 eMhalPort, pstPipeRes->stAttr.bMirror, pstPipeRes->stAttr.bFlip);
    }

    if (pstPipeRes->stAttr.bCropEn == TRUE)
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstPipeRes->stAttr.stPreCrop.u16Width;
        pstOutputPortRes->stHVSPInSize.u16Height = pstPipeRes->stAttr.stPreCrop.u16Height;
    }
    else
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
        pstOutputPortRes->stHVSPInSize.u16Height = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
    }

    if (g_stSclModRes.au32FilterTblState[eMhalPort] & MI_SCL_FILTER_TBL_CHN_UPDATE)
    {
        for (i = 0; i < 6; i++)
        {
            pstOtherChnRes = g_stSclModRes.stDevRes[pstChnRes->devId].pstChnRes[i];
            if (pstOtherChnRes && pstOtherChnRes->bCreate && pstOtherChnRes->astHalPipeRes[eMhalPort].bPortEn)
            {
                pstOtherChnRes->astHalPipeRes[eMhalPort].bChange = TRUE;
                DBG_KMSG(901, "dev%d chn %d, port %d, update FilterTbl 0x%x\n", pstChnRes->devId, i, eMhalPort,
                         g_stSclModRes.au32FilterTblState[eMhalPort]);
            }
        }
        g_stSclModRes.au32FilterTblState[eMhalPort] &= ~MI_SCL_FILTER_TBL_CHN_UPDATE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_InputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MHalVpeSclOutputPortBufferConfig_t *pstCfg;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_U32 u32YShift;
    MI_U32 u32UShift;
    MI_U32 u32VShift;
    MI_U32 u32FrameIdx;
    MI_U16 u16BindMode;

    if (HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE && pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP)
    {
        u32YShift = 0;
        u32UShift = 0;
        u32VShift = 0;
        u32FrameIdx = 0;
        pstCfg = &pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT];
        pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
        HAL_SCL_PLATFORM_GetFrameIndex(pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eWdmaType, pstInputBuffInfo->u32SequenceNumber,
                                       &u32FrameIdx);
        u16BindMode = pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode;
        if (u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE || u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            _MI_SCL_DRVCFG_CalcSwCropYCShift(&pstChnRes->stInputPortRes[0].stInputRect, pstInputBuffInfo, &u32YShift, &u32UShift, &u32VShift);
        }
        else if (u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (pstInputBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstInputBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
            {
                pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u16RingBufHeight =
                    pstInputBuffInfo->u32BufSize / pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
            }
            else if (pstInputBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u16RingBufHeight =
                    pstInputBuffInfo->u32BufSize * 2 / 3 / pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
            }
            else
            {
                DBG_ERR(983, "pixel %d no support\n", pstInputBuffInfo->ePixelFormat);
                return MI_ERR_SCL_ILLEGAL_PARAM;
            }
        }
        else
        {
            DBG_ERR(992, "Dev %d, chnId %d, SrcSelect %d  bindmode %d, nosupport \n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                    pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
        }
        pstCfg->bEn = TRUE;
        pstCfg->stBufferInfo.u64PhyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32YShift;
        pstCfg->stBufferInfo.u64PhyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[1] + u32UShift;
        pstCfg->stBufferInfo.u64PhyAddr[2] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[2] + u32VShift;
        pstCfg->stBufferInfo.u16FrameIdx = u32FrameIdx + pstDevDbgAttr->u32BaseFrameIdx;
        CamOsMemcpy(pstCfg->stBufferInfo.u32Stride, pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, sizeof(pstCfg->stBufferInfo.u32Stride));
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnProcess(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    mi_rgn_PathContext_t stRgnCtx;
    MHalVpeDmaPort_e eMhalPort;
    MI_U32 i;

    if (pstInputTask->pastInputPortBufInfo[0])
    {
        CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
        stRgnCmd.stChnPortAttr.bEnable = TRUE;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Width = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Height = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
        stRgnCmd.stChnPortAttr.stWindowSize.u32Width = stRgnCmd.stChnPortAttr.stScreenSize.u32Width;
        stRgnCmd.stChnPortAttr.stWindowSize.u32Height = stRgnCmd.stChnPortAttr.stScreenSize.u32Height;
        stRgnCmd.stChnPortAttr.stWindowPoint.u32X = 0;
        stRgnCmd.stChnPortAttr.stWindowPoint.u32Y = 0;
        MI_SCL_TRANS_SclSrcSelectToRgnSrcType(pstChnRes->eSrcSelect, &stRgnCmd.stChnPortAttr.enType);
        stRgnCmd.stChnPortAttr.s32ProcessSourceId = 0;
        stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
        stRgnCmd.stChnPort.s32ChnId = pstInputTask->u16ChnId;
        stRgnCmd.stChnPort.s32PortId = 0;
        stRgnCmd.stChnPort.s32DevId = pstDevRes->mainDevId;
        stRgnCmd.stChnPort.bInputPort = TRUE;
        if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())
                ->fpOnline(&stRgnCmd.stChnPort, stRgnCmd.stChnPortAttr.enType, stRgnCmd.stChnPortAttr.s32ProcessSourceId, pstMHALCMDQ)
            != MI_SUCCESS)
        {
            DBG_ERR(1049, " mi_rgn_Online failed.\n");
        }
        CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
        stRgnCtx.pTask = pstInputTask;
        if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpProcess(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
        {
            DBG_ERR(1056, "mi_rgn_VpeProcess failed.\n");
        }
    }

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i])
        {
            eMhalPort = pstChnRes->stOutputPortRes[i].eMhalDmaPortId;
            CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            stRgnCmd.stChnPortAttr.stWindowPoint.u32X = 0;
            stRgnCmd.stChnPortAttr.stWindowPoint.u32Y = 0;
            if (pstChnRes->stInputPortRes[0].stInputRect.u16Width && pstChnRes->stInputPortRes[0].stInputRect.u16Height)
            {
                stRgnCmd.stChnPortAttr.stInputSize.u32Width = pstChnRes->stInputPortRes[0].stInputRect.u16Width;
                stRgnCmd.stChnPortAttr.stInputSize.u32Height = pstChnRes->stInputPortRes[0].stInputRect.u16Height;
            }
            else
            {
                stRgnCmd.stChnPortAttr.stInputSize.u32Width = pstChnRes->stInputPortRes[0].stOrgInputRect.u16Width;
                stRgnCmd.stChnPortAttr.stInputSize.u32Height = pstChnRes->stInputPortRes[0].stOrgInputRect.u16Height;
            }
            stRgnCmd.stChnPortAttr.stScreenSize.u32Width = pstChnRes->astHalPipeRes[eMhalPort].stAttr.stSize.u16Width;
            stRgnCmd.stChnPortAttr.stScreenSize.u32Height = pstChnRes->astHalPipeRes[eMhalPort].stAttr.stSize.u16Height;
            stRgnCmd.stChnPortAttr.stWindowSize.u32Width = stRgnCmd.stChnPortAttr.stScreenSize.u32Width;
            stRgnCmd.stChnPortAttr.stWindowSize.u32Height = stRgnCmd.stChnPortAttr.stScreenSize.u32Height;
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_SCL;
            MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstChnRes->stOutputPortRes[i].eMhalDmaPortId, &stRgnCmd.stChnPortAttr.s32ProcessSourceId);
            stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u16ChnId;
            stRgnCmd.stChnPort.s32PortId = i;
            stRgnCmd.stChnPort.s32DevId = pstDevRes->mainDevId;
            stRgnCmd.stChnPort.bInputPort = FALSE;
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())
                    ->fpOnline(&stRgnCmd.stChnPort, E_MI_RGN_SRC_TYPE_SCL, stRgnCmd.stChnPortAttr.s32ProcessSourceId, pstMHALCMDQ)
                != MI_SUCCESS)
            {
                DBG_ERR(1100, " mi_rgn_Online failed.\n");
            }
            CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
            stRgnCtx.pTask = pstOutputTask;
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpProcess(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
            {
                DBG_ERR(1107, "mi_rgn_VpeProcess failed.\n");
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnBarrier(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    mi_rgn_ProcessSourceType_e eRgnSrcType;
    MI_RGN_ChnPort_t stRgnChnPort;
    MI_S32 s32RgnSclId = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i])
        {
            CamOsMemset(&stRgnChnPort, 0, sizeof(stRgnChnPort));
            stRgnChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnChnPort.s32ChnId = pstOutputTask->u16ChnId;
            stRgnChnPort.s32PortId = i;
            stRgnChnPort.s32DevId = pstDevRes->mainDevId;
            stRgnChnPort.bInputPort = FALSE;
            MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstChnRes->stOutputPortRes[i].eMhalDmaPortId, &s32RgnSclId);
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpOffline(&stRgnChnPort, E_MI_RGN_SRC_TYPE_SCL, s32RgnSclId, pstMHALCMDQ)
                != MI_SUCCESS)
            {
                DBG_ERR(1146, " mi_rgn_Offline failed.\n");
            }
        }
    }

    if (pstInputTask->pastInputPortBufInfo[0])
    {
        eRgnSrcType = E_MI_RGN_SRC_TYPE_MAX;
        stRgnChnPort.eModId = E_MI_MODULE_ID_SCL;
        stRgnChnPort.s32ChnId = pstInputTask->u16ChnId;
        stRgnChnPort.s32PortId = 0;
        stRgnChnPort.s32DevId = pstDevRes->mainDevId;
        stRgnChnPort.bInputPort = TRUE;
        MI_SCL_TRANS_SclSrcSelectToRgnSrcType(pstChnRes->eSrcSelect, &eRgnSrcType);
        if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpOffline(&stRgnChnPort, eRgnSrcType, 0, pstMHALCMDQ) != MI_SUCCESS)
        {
            DBG_ERR(1161, " mi_rgn_Offline failed.\n");
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnNotifyDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    mi_rgn_PathContext_t stRgnCtx;
    MI_U32 i;

    if (pstOutputTask)
    {
        for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i])
            {
                CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
                stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
                stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u16ChnId;
                stRgnCmd.stChnPort.s32PortId = i;
                stRgnCmd.stChnPort.s32DevId = pstDevRes->mainDevId;
                stRgnCmd.stChnPort.bInputPort = FALSE;
                stRgnCmd.stChnPortAttr.bEnable = TRUE;
                stRgnCmd.stChnPortAttr.bReset = FALSE;
                stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_SCL;
                MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstChnRes->stOutputPortRes[i].eMhalDmaPortId, &stRgnCmd.stChnPortAttr.s32ProcessSourceId);
                CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
                stRgnCtx.pTask = pstOutputTask;
                stRgnCtx.u8TaskDepth = 0;
                if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpNotifyFrameDone(&stRgnCmd, &stRgnCtx) != MI_SUCCESS)
                {
                    DBG_ERR(1207, " mi_rgn_NotifyFenceDone failed.\n");
                }
            }
        }
    }

    if (pstInputTask && pstInputTask->pastInputPortBufInfo[0])
    {
        CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
        stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
        stRgnCmd.stChnPort.s32ChnId = pstInputTask->u16ChnId;
        stRgnCmd.stChnPort.s32PortId = 0;
        stRgnCmd.stChnPort.s32DevId = pstDevRes->mainDevId;
        stRgnCmd.stChnPort.bInputPort = TRUE;
        stRgnCmd.stChnPortAttr.bEnable = TRUE;
        stRgnCmd.stChnPortAttr.bReset = FALSE;
        MI_SCL_TRANS_SclSrcSelectToRgnSrcType(pstChnRes->eSrcSelect, &stRgnCmd.stChnPortAttr.enType);
        stRgnCmd.stChnPortAttr.s32ProcessSourceId = 0;
        CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
        stRgnCtx.pTask = pstInputTask;
        stRgnCtx.u8TaskDepth = 0;
        if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpNotifyFrameDone(&stRgnCmd, &stRgnCtx) != MI_SUCCESS)
        {
            DBG_ERR(1229, " mi_rgn_NotifyFenceDone failed.\n");
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnSuspend(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32RgnSclId = 0;
    mi_rgn_ProcessSourceType_e eRgnSrcType;
    MI_U32 ChnId;
    MI_U32 i;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            MI_SCL_TRANS_SclSrcSelectToRgnSrcType(g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->eSrcSelect, &eRgnSrcType);
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpSuspend(eRgnSrcType, 0) != MI_SUCCESS)
            {
                DBG_ERR(1258, " mi_rgn_Suspend failed.\n");
            }
        }
    }
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
            {
                if (g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].bEnable)
                {
                    MI_SCL_TRANS_MhalDmaPortToRgnSclId(
                        g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].eMhalDmaPortId, &s32RgnSclId);
                    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpSuspend(E_MI_RGN_SRC_TYPE_SCL, s32RgnSclId) != MI_SUCCESS)
                    {
                        DBG_ERR(1278, " mi_rgn_Suspend failed.\n");
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnResume(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32RgnSclId = 0;
    mi_rgn_ProcessSourceType_e eRgnSrcType;
    MI_U32 ChnId;
    MI_U32 i;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            MI_SCL_TRANS_SclSrcSelectToRgnSrcType(g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->eSrcSelect, &eRgnSrcType);
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpResume(eRgnSrcType, 0) != MI_SUCCESS)
            {
                DBG_ERR(1303, " mi_rgn_Resume failed.\n");
            }
        }
    }
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
            {
                if (g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].bEnable)
                {
                    MI_SCL_TRANS_MhalDmaPortToRgnSclId(
                        g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].eMhalDmaPortId, &s32RgnSclId);
                    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpResume(E_MI_RGN_SRC_TYPE_SCL, s32RgnSclId) != MI_SUCCESS)
                    {
                        DBG_ERR(1323, " mi_rgn_Resume failed.\n");
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnPassDeinit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    MI_U32 i;

    CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
    stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stRgnCmd.stChnPort.s32DevId = pstChnRes->devId;
    stRgnCmd.stChnPort.s32ChnId = pstChnRes->chnId;
    stRgnCmd.stChnPort.s32PortId = 0;
    stRgnCmd.stChnPort.bInputPort = TRUE;
    stRgnCmd.stChnPortAttr.s32ProcessSourceId = 0;
    MI_SCL_TRANS_SclSrcSelectToRgnSrcType(pstChnRes->eSrcSelect, &stRgnCmd.stChnPortAttr.enType);
    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpPassDeinit(&stRgnCmd, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1348, " [%d][%d] mi_rgn_PassDeinit failed.\n", pstChnRes->devId, pstChnRes->chnId);
    }

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstChnRes->stOutputPortRes[i].eMhalDmaPortId < E_MHAL_SCL_PORT_MAX)
        {
            CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
            stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnCmd.stChnPort.s32DevId = pstChnRes->devId;
            stRgnCmd.stChnPort.s32ChnId = pstChnRes->chnId;
            stRgnCmd.stChnPort.s32PortId = i;
            stRgnCmd.stChnPort.bInputPort = FALSE;
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_SCL;
            MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstChnRes->stOutputPortRes[i].eMhalDmaPortId, &stRgnCmd.stChnPortAttr.s32ProcessSourceId);
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpPassDeinit(&stRgnCmd, NULL) != MI_SUCCESS)
            {
                DBG_ERR(1366, " [%d][%d] mi_rgn_PassDeinit failed.\n", pstChnRes->devId, pstChnRes->chnId);
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_OsdUpdateWmFbInfo(MI_SYS_ChnPort_t *pstChnPort, MI_SCL_DirectOsdBuf_t *pstOsdBuf)
{
    mi_rgn_WindowManger_t stWinManger;
    MI_RGN_ChnPort_t stRgnChnPort;
    MI_RGN_ChnPortParam_t stChnPortParam;
    mi_rgn_BufInfo_t stFrontBufInfo;
    MI_SCL_DirectOsdInfo_t *pstOsdInfo;
    MI_S32 s32Ret;
    MI_U8 i;

    CamOsMemset(&stWinManger, 0, sizeof(stWinManger));
    CamOsMemset(&stRgnChnPort, 0, sizeof(stRgnChnPort));
    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpGetWinInstance(&stWinManger) != MI_SUCCESS)
    {
        DBG_ERR(1389, "Get Rgn Window Manger Fail!\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    stRgnChnPort.eModId = pstChnPort->eModId;
    stRgnChnPort.s32DevId = pstChnPort->u32DevId;
    stRgnChnPort.s32ChnId = pstChnPort->u32ChnId;
    stRgnChnPort.s32PortId = pstChnPort->u32PortId;
    for (i = 0; i < pstOsdBuf->u8OsdBufCnt; i++)
    {
        pstOsdInfo = &pstOsdBuf->astOsdBuf[i];
        CamOsMemset(&stChnPortParam, 0, sizeof(stChnPortParam));
        CamOsMemset(&stFrontBufInfo, 0, sizeof(stFrontBufInfo));
        stChnPortParam.bShow = TRUE;
        stChnPortParam.stOsdChnPort.stPoint.u32X = pstOsdInfo->u32X;
        stChnPortParam.stOsdChnPort.stPoint.u32Y = pstOsdInfo->u32Y;
        stChnPortParam.u32Layer = 0;
        stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode = (MI_RGN_AlphaMode_e)pstOsdInfo->stOsdAlphaAttr.eAlphaMode;
        if (pstOsdInfo->stOsdAlphaAttr.eAlphaMode == E_MI_SCL_DIRECT_BUF_OSD_PIXEL_ALPHA)
        {
            if (pstOsdBuf->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ARGB1555)
            {
                DBG_ERR(1428, "Alpha Mode: %d,not support pixel %d \n", pstOsdInfo->stOsdAlphaAttr.eAlphaMode, pstOsdBuf->ePixelFormat);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
            stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha =
                pstOsdInfo->stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha;
            stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha =
                pstOsdInfo->stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha;
        }
        else if (pstOsdInfo->stOsdAlphaAttr.eAlphaMode == E_MI_SCL_DIRECT_BUF_OSD_CONSTANT_ALPHT)
        {
            stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha = pstOsdInfo->stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha;
        }
        else
        {
            DBG_ERR(1442, "Error Alpha Mode: %d\n", pstOsdInfo->stOsdAlphaAttr.eAlphaMode);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        stFrontBufInfo.phyAddr = pstOsdInfo->phyAddr;
        stFrontBufInfo.stSize.u32Width = pstOsdInfo->u32Width;
        stFrontBufInfo.stSize.u32Height = pstOsdInfo->u32Height;
        stFrontBufInfo.u32Stride = pstOsdInfo->u32Stride;
        MI_SCL_TRANS_SysPixelToRgnPixel(pstOsdBuf->ePixelFormat, &stFrontBufInfo.eFmt);
        DBG_INFO(1454, "OsdBufCnt %d, OsdBufNum %d, Pixel %d, ChnPort(%d,%d,%d,%d)\n", pstOsdBuf->u8OsdBufCnt, i, pstOsdBuf->ePixelFormat,
                 stRgnChnPort.eModId, stRgnChnPort.s32DevId, stRgnChnPort.s32ChnId, stRgnChnPort.s32PortId);
        DBG_INFO(1457, "ChnPortParam(show %d,stPoint[%d,%d],Layer %d,AlphaMode %d,Argb1555Alpha[%d,%d],AlphaAttr %d,)\n", stChnPortParam.bShow,
                 stChnPortParam.stOsdChnPort.stPoint.u32X, stChnPortParam.stOsdChnPort.stPoint.u32Y, stChnPortParam.u32Layer,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha);
        DBG_INFO(1462, "FrontBufInfo(phyAddr 0x%llx,stSize [%d,%d],u32Stride %d, eFmt %d)\n", stFrontBufInfo.phyAddr, stFrontBufInfo.stSize.u32Width,
                 stFrontBufInfo.stSize.u32Height, stFrontBufInfo.u32Stride, stFrontBufInfo.eFmt);
        s32Ret = stWinManger.fpUpdateFbInfo(i, &stRgnChnPort, &stChnPortParam, &stFrontBufInfo);
        if (s32Ret == MI_ERR_RGN_ILLEGAL_PARAM)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        else if (s32Ret == MI_ERR_RGN_NOT_SUPPORT)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_OsdClearWmFbInfo(MI_SYS_ChnPort_t *pstChnPort, MI_SCL_DirectOsdBuf_t *pstOsdBuf)
{
    mi_rgn_WindowManger_t stWinManger;
    MI_RGN_ChnPort_t stRgnChnPort;
    MI_S32 s32Ret;
    MI_U8 i;

    CamOsMemset(&stWinManger, 0, sizeof(stWinManger));
    CamOsMemset(&stRgnChnPort, 0, sizeof(stRgnChnPort));
    stRgnChnPort.eModId = pstChnPort->eModId;
    stRgnChnPort.s32DevId = pstChnPort->u32DevId;
    stRgnChnPort.s32ChnId = pstChnPort->u32ChnId;
    stRgnChnPort.s32PortId = pstChnPort->u32PortId;
    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpGetWinInstance(&stWinManger) != MI_SUCCESS)
    {
        DBG_ERR(1507, "Get Rgn Window Manger Fail!\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    for (i = 0; i < pstOsdBuf->u8OsdBufCnt; i++)
    {
        s32Ret = stWinManger.fpClearFbInfo(i, &stRgnChnPort);
        if (s32Ret == MI_ERR_RGN_ILLEGAL_PARAM)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        else if (s32Ret == MI_ERR_RGN_NOT_SUPPORT)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

static void _MI_SCL_DRVCFG_SetProcessHandShakeCfg(MHalVpeSclOutputPortBufferConfig_t *pstCfg, MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo,
                                                  MI_U16 u16FrameIdx, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32YSize = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1] - pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
    MI_U32 u32CSize = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + pstBuffInfo->u32BufSize - pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1];

    pstCfg->stBufferInfo.u16FrameIdx = u16FrameIdx;
    pstCfg->stBufferInfo.u16RingBufHeight = pstBuffInfo->stBufferRect.u16Height;
    pstCfg->stBufferInfo.u64PhyRingStartAddr[0] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
    pstCfg->stBufferInfo.u64PhyEndAddr[0] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32YSize;
    pstCfg->stBufferInfo.u64PhyRingStartAddr[1] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
    pstCfg->stBufferInfo.u64PhyEndAddr[1] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1] + u32CSize;
    pstCfg->stBufferInfo.u16ChnIdx = pstChnRes->chnId;
    pstCfg->stBufferInfo.u64HeaderBaseAddr[0] = pstBuffInfo->phyFbcTableAddr[0];
    pstCfg->stBufferInfo.u64HeaderBaseAddr[1] = pstBuffInfo->phyFbcTableAddr[1];
    pstCfg->stBufferInfo.u64HeaderBaseAddr[2] = 0;
    pstCfg->stBufferInfo.u64HeaderSize[0] = pstBuffInfo->u32FbcTableSize[0];
    pstCfg->stBufferInfo.u64HeaderSize[1] = pstBuffInfo->u32FbcTableSize[1];
    pstCfg->stBufferInfo.u64HeaderSize[2] = 0;
}

MI_S32 MI_SCL_DRVCFG_OutputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    CamOsTimespec_t stTime;
    MI_U32 u32FrameIdx;
    MI_U16 u16RingLineCnt;
    MI_U8 u8MhalPort;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        pstBuffInfo = &pstOutputRes->stOutputBufferInfo;
        u8MhalPort = pstOutputRes->eMhalDmaPortId;
        u32FrameIdx = 0;
        u16RingLineCnt = 0;
        if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i])
        {
            pstChnRes->bUseDMA = TRUE;
            if (u8MhalPort >= E_MHAL_SCL_PORT_MAX)
            {
                MI_SYS_Proc_BugOn(1602);
            }
            HAL_SCL_PLATFORM_GetFrameIndex(pstChnRes->astHalPipeRes[u8MhalPort].stAttr.eWdmaType,
                                           pstOutputTask->pastOutputPortBufInfo[i]->u32SequenceNumber, &u32FrameIdx);
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].bEn = TRUE;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u16FrameIdx = u32FrameIdx;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u32Stride[0] = pstBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u32Stride[1] = pstBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u32Stride[2] = pstBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u64PhyAddr[0] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u64PhyAddr[1] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u64PhyAddr[2] = pstBuffInfo->stPlaneBuffInfo[0].phyAddr[2];
            if (pstOutputRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MI_SCL_DRVCFG_GetRingLineCnt(pstOutputRes->u16RingLineCnt, pstBuffInfo->eRam, pstBuffInfo->ePixelFormat,
                                             pstBuffInfo->stBufferRect.u16Height, &u16RingLineCnt);
                pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u16RingBufHeight = u16RingLineCnt;
                if (pstOutputTask->eRam == E_MI_SYS_NONE)
                {
                    DBG_ERR(1631, "scl %d, realtime mode not sram addr \n", i);
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].bEn = FALSE;
                }
            }
            else
            {
                if (pstChnRes->astHalPipeRes[u8MhalPort].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                {
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u16RingBufStartLine = 0;
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort].stBufferInfo.u16RingBufHeight = pstBuffInfo->stBufferRect.u16Height;
                }
                _MI_SCL_DRVCFG_SetProcessHandShakeCfg(&pstChnRes->pstSclOutBuffConfig->stCfg[u8MhalPort], pstBuffInfo, u32FrameIdx, pstChnRes);
            }
            pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
            CamOsGetMonotonicTime(&stTime);
            if (pstOutputRes->eMhalDmaPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_RING, 1653,
                           "[%llu] dev%d, chn%d, frmidx 0x%x, ringbuf[0x%llx, 0x%llx], size 0x%x\n",
                           (MI_U64)stTime.nSec * 1000000 + stTime.nNanoSec / 1000, pstChnRes->devId, pstChnRes->chnId, u32FrameIdx,
                           pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0], pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1], pstBuffInfo->u32BufSize);
            }
        }
        else if (u8MhalPort < E_MHAL_SCL_PORT_MAX && !pstOutputRes->bEnable && pstChnRes->astHalPipeRes[u8MhalPort].stAttr.bCropEn == TRUE)
        {
            pstChnRes->astHalPipeRes[u8MhalPort].stAttr.bCropEn = FALSE;
            DBG_KMSG(1672, "Dev%d chn %d, PreCropConfig mhalport%d realcrop enable %d\n", pstChnRes->devId, pstOutputTask->u16ChnId, u8MhalPort,
                     pstChnRes->astHalPipeRes[u8MhalPort].stAttr.bCropEn);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_SetDevSquenceNumber(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_SendMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalVpeSclMessageType_e eMsgType)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_WaitDone(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_WaitDone(pstChnRes);
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

MI_U16 MI_SCL_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Fence = 0;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Fence);
    DBG_INFO(1760, "pstCmdq %lu, fence %u\n", (unsigned long)cmdinf, u16Fence);

    return u16Fence;
}

MI_S32 MI_SCL_DRVCFG_GetActiveBuff(MHalVpeSclOutputBufferConfig_t *pstSclOutBuffConfig)
{
    MI_SCL_DRVCFG_TsemDown();
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

static void _MI_SCL_DRVCFG_ResumeSwInitial(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 ChnId;
    MI_U32 i;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            pstDevRes->pstChnRes[ChnId]->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.bLdcFirstInit = TRUE;
        }
    }
    for (i = 0; i < MI_SCL_HVSP_PORT_NUM; i++)
    {
        g_stSclModRes.au32FilterTblState[i] |= MI_SCL_FILTER_TBL_REG_UPDATE | MI_SCL_FILTER_TBL_CHN_UPDATE;
    }
    HAL_SCL_CHIP_ModuResParamCfg();
}

MI_BOOL MI_SCL_DRVCFG_Reset(void *pvCtx)
{
    HAL_SCL_CHIP_SwReset(FALSE, pvCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    return TRUE;
}

MI_S32 MI_SCL_DRVCFG_ResetDev(MI_SCL_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 ChnId;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        CamOsRwsemDownRead(pstDevRes->pstChnnRwMutex[ChnId]);
    }
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        pstChnRes = pstDevRes->pstChnRes[ChnId];
        if (pstChnRes)
        {
            if (pstChnRes->eSrcSelect != eSrcSelect)
            {
                DBG_WRN(1821, "Dev%d srcselect %d reset\n", pstDevRes->devId, pstChnRes->eSrcSelect);
                if (pstMHALCMDQ)
                {
                    pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
                }
                MI_SCL_DRVCFG_Reset(pstChnRes);
                eSrcSelect = pstChnRes->eSrcSelect;
            }
            pstChnRes->u32ResetDropCnt = CamOsAtomicRead(&pstChnRes->stAtomTask);
        }
    }
    _MI_SCL_DRVCFG_ResumeSwInitial(pstDevRes);
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        CamOsRwsemUpRead(pstDevRes->pstChnnRwMutex[ChnId]);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_DRVCFG_SetMultiringStatus(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MHalVideoBufferInfo_t *pstBufInfo;

    if (pstChnRes->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT0].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        pstBufInfo = &pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_OUTPUT_PORT0].stBufferInfo;
        if (gp_stSclModDbgParams->pstModuleDbgAttr->u64MringStartAddr != pstBufInfo->u64PhyAddr[0]
            || gp_stSclModDbgParams->pstModuleDbgAttr->u64MringEndAddr != pstBufInfo->u64PhyEndAddr[0])
        {
            gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[E_MHAL_SCL_OUTPUT_PORT0] = TRUE;
            gp_stSclModDbgParams->pstModuleDbgAttr->u64MringStartAddr = pstBufInfo->u64PhyAddr[0];
            gp_stSclModDbgParams->pstModuleDbgAttr->u64MringEndAddr = pstBufInfo->u64PhyEndAddr[0];
        }
    }
    else if (!gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[E_MHAL_SCL_OUTPUT_PORT0])
    {
        gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[E_MHAL_SCL_OUTPUT_PORT0] = TRUE;
        gp_stSclModDbgParams->pstModuleDbgAttr->u64MringStartAddr = 0;
        gp_stSclModDbgParams->pstModuleDbgAttr->u64MringEndAddr = 0;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_Process(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bRegFlip)
{
    MHalVpeDmaPort_e i;

    MI_SCL_DRVCFG_TsemDown();
    for (i = E_MHAL_SCL_OUTPUT_PORT0; i < E_MHAL_SCL_PORT_MAX; i++)
    {
        if ((pstChnRes->stHalTopRes.eOutMode & (1 << i)) && pstChnRes->astHalPipeRes[i].bChange)
        {
            MI_SCL_TRANS_GetPlaneNum(pstChnRes->astHalPipeRes[i].stAttr.eFormat, pstChnRes->astHalPipeRes[i].stAttr.eCompress,
                                     &pstChnRes->astHalPipeRes[i].u16Plane);
            MI_SCL_DRVGETCFG_GetDdaCfg(i, pstChnRes);
            MI_SCL_DRVGETCFG_GetHvspCfg(i, pstChnRes);
            HAL_SCL_CHIP_MirFlip(i, pstChnRes);
            HAL_SCL_CHIP_Dma(i, pstChnRes);
            HAL_SCL_CHIP_Size(i, pstChnRes);
            if (bRegFlip == TRUE && i < MI_SCL_HVSP_PORT_NUM && (g_stSclModRes.au32FilterTblState[i] & MI_SCL_FILTER_TBL_REG_UPDATE))
            {
                HAL_SCL_CHIP_UpdateHvspSramTbl(i, pstChnRes, i + E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0);
                DBG_KMSG(1946, "dev%d chn %d, port %d, update FilterTbl 0x%x\n", pstChnRes->devId, pstChnRes->chnId, i,
                         g_stSclModRes.au32FilterTblState[i]);
                g_stSclModRes.au32FilterTblState[i] &= ~MI_SCL_FILTER_TBL_REG_UPDATE;
            }
            pstChnRes->astHalPipeRes[i].bChange = FALSE;
        }
        MI_SCL_DRVGETCFG_GetBufCfg(i, pstChnRes);
    }
    if (!bRegFlip || pstChnRes->stHalTopRes.bPatChange == TRUE)
    {
        HAL_SCL_CHIP_SetPatGen(pstChnRes);
        pstChnRes->stHalTopRes.bPatChange = FALSE;
    }
    if (pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_OUTPUT_PORT0].bEn)
    {
        _MI_SCL_DRVCFG_SetMultiringStatus(pstChnRes);
    }
    HAL_SCL_CHIP_Process(pstChnRes, bRegFlip);
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

MHalVpeIrqStatus_e MI_SCL_DRVCFG_CheckIrq(MHalVpeSclIrq_t *pCfg)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = MI_SCL_GET_HAL_INMODE(pCfg->enInputMode, pCfg->enInputDevNum);
    MI_SCL_IMPL_IrqInfo_t *pstIrqInfo;
    MHalVpeIrqStatus_e eStatus = E_MHAL_SCL_IRQ_NONE;
    MI_SCL_IMPL_IrqType_e enIrq;
    MI_U64 u64Bit = 0;
    MI_U64 u64ClearBit = 0;
    MI_U64 u64Flag;
    MI_U64 u64CurTime;
    MI_U16 u16Flag;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u16Flag = HAL_SCL_DIP_GetIrqFlag(enHalInMode) & HAL_SCL_DIP_GetIrqBit(enHalInMode);
        if (u16Flag)
        {
            HAL_SCL_DIP_SetIrqClear();
            eStatus = E_MHAL_SCL_IRQ_FRAMEDONE;
        }
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        pstIrqInfo = &g_stSclModRes.astIrqInfo[enHalInMode];
        u64CurTime = HAL_SCL_UTILITY_GetTimeStamp();
        u64Flag = HAL_SCL_IRQ_GetFlag(enHalInMode);
        for (enIrq = E_MI_SCL_IMPL_IRQ_VSYNC; enIrq < E_MI_SCL_IMPL_IRQ_MAX; enIrq++)
        {
            if (HAL_SCL_IRQ_GetIrqBit(enIrq, enHalInMode, &u64Bit) && (pstIrqInfo->u64CheckBit & u64Flag & u64Bit))
            {
                u64ClearBit |= pstIrqInfo->u64CheckBit & u64Flag;
                eStatus |= enIrq == E_MI_SCL_IMPL_IRQ_VSYNC ? E_MHAL_SCL_IRQ_VSYNC
                                                            : enIrq == E_MI_SCL_IMPL_IRQ_DONE ? E_MHAL_SCL_IRQ_FRAMEDONE : E_MHAL_SCL_IRQ_CRC_FAIL;
                pstIrqInfo->stIrqSt.u16IrqCnt[enIrq]++;
                if (enIrq == E_MI_SCL_IMPL_IRQ_VSYNC)
                {
                    pstIrqInfo->stIrqSt.u64CurVsyncDiffVsyncTime = u64CurTime - pstIrqInfo->stIrqSt.u64VsyncTime;
                    pstIrqInfo->stIrqSt.u64VsyncTime = u64CurTime;
                    pstIrqInfo->stIrqSt.u64CurDoneDiffVsyncTime =
                        pstIrqInfo->stIrqSt.u64CurVsyncDiffVsyncTime - pstIrqInfo->stIrqSt.u64CurVsyncDiffDoneTime;
                }
                else if (enIrq == E_MI_SCL_IMPL_IRQ_DONE)
                {
                    _MI_SCL_DRVCFG_CalcVsyncDiffDoneTime(&g_stSclModRes.astIrqInfo[E_HAL_SCL_COMMON_INMODE_ISP].stIrqSt, u64CurTime);
                }
            }
        }
        HAL_SCL_IRQ_SetIrqClear(enHalInMode, u64ClearBit);
    }

    return eStatus;
}

MI_BOOL MI_SCL_DRVCFG_MapConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    return TRUE;
}

static void _MI_SCL_DRVCFG_SetDevIrqEn(MI_BOOL bEn)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_U32 DevId;
    MI_U32 i;

    for (DevId = 0; DevId < MI_SCL_DEV_MAX_NUM; DevId++)
    {
        pstDevRes = &g_stSclModRes.stDevRes[DevId];
        if (pstDevRes->bCreate == TRUE)
        {
            for (i = 0; i < MI_SCL_ISR_SRC_MAX_NUM; i++)
            {
                if (pstDevRes->u32SclSrcMask & (1 << i))
                {
                    g_stSclModRes.stSclIsrAttr[i].stMhalIrqCfg.u8En = bEn;
                    _MI_SCL_DRVCFG_EnableIrq(&g_stSclModRes.stSclIsrAttr[i].stMhalIrqCfg);
                }
            }
        }
    }
}

MI_BOOL MI_SCL_DRVCFG_Suspend(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 i;

    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_DIP_IrqDeInit();
    HAL_SCL_DIP_SetDIPInputSrc(TRUE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK2, FALSE);
    HAL_SCL_CHIP_McgEnCltr(FALSE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_CHIP_HwDeinit();
    _MI_SCL_DRVCFG_SetDevIrqEn(FALSE);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1, FALSE);
    for (i = 0; i < pstDevRes->u32BindMringH26x; i++)
    {
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
    }
    HAL_SCL_CHIP_McgEnCltr(TRUE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    if (g_stSclModRes.u32BindHwAutoSyncLdc)
    {
        HAL_SCL_CHIP_SetFclkGate(TRUE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
    MI_SCL_DRVCFG_TsemUp();

    return TRUE;
}

MI_BOOL MI_SCL_DRVCFG_Resume(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 DevId;
    MI_U32 ChnId;
    MI_U32 i;

    MI_SCL_DRVCFG_TsemDown();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK2, TRUE);
    HAL_SCL_DIP_Reset(NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_DIP_Init();
    for (DevId = 0; DevId < MI_SCL_DEV_MAX_NUM; DevId++)
    {
        for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
        {
            if (MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId))
            {
                g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->stHalTopRes.bInModeChange = TRUE;
            }
        }
    }
    HAL_SCL_CHIP_McgEnCltr(FALSE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_IRQ_Init();
    _MI_SCL_DRVCFG_SetDevIrqEn(TRUE);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1, TRUE);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
    HAL_SCL_CHIP_HwInit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
    _MI_SCL_DRVCFG_ResumeSwInitial(pstDevRes);
    for (i = 0; i < pstDevRes->u32BindMringH26x; i++)
    {
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
    }
    HAL_SCL_CHIP_McgEnCltr(TRUE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    if (g_stSclModRes.u32BindHwAutoSyncLdc)
    {
        HAL_SCL_CHIP_SetFclkGate(FALSE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
    MI_SCL_DRVCFG_TsemUp();

    return TRUE;
}

MI_S32 MI_SCL_DRVCFG_GetCMDQ(MI_SCL_DEV SubDevId, MI_BOOL bUseCmdq, MI_U32 u32CmdqBufSize, MI_S32 *ps32CmdqId, MHAL_CMDQ_CmdqInterface_t **pstCmdqInfo)
{
    *ps32CmdqId = 0;
    *pstCmdqInfo = NULL;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ReleaseCMDQ(MI_S32 s32CmdqId)
{
    return MI_SUCCESS;
}

MI_BOOL MI_SCL_DRVCFG_UpdateAndKickOffPriCmdq(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_S32 MI_SCL_DRVCFG_ChnInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes->stHalTopRes.u32TblCnt = 0;
    pstChnRes->stHalTopRes.pvInquireTbl = CamOsMemAlloc(MI_SCL_INQUIRE_TBL_SIZE);
    if (!pstChnRes->stHalTopRes.pvInquireTbl)
    {
        DBG_ERR(2397, "alloc %d fail\n", MI_SCL_INQUIRE_TBL_SIZE);
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstChnRes->stHalTopRes.pvInquireTbl, 0, MI_SCL_INQUIRE_TBL_SIZE);
    pstChnRes->stHalTopRes.bOneLevel = TRUE;
    pstChnRes->stHalTopRes.bVdaChange = FALSE;
    pstChnRes->stHalTopRes.eHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_ChnDeInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    if (pstChnRes->stHalTopRes.pvInquireTbl)
    {
        CamOsMemRelease(pstChnRes->stHalTopRes.pvInquireTbl);
        pstChnRes->stHalTopRes.pvInquireTbl = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_Init(void)
{
    MI_U32 i;

    HAL_SCL_CHIP_McgEnCltr(FALSE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_Init();
    HAL_SCL_IRQ_Init();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1, TRUE);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
    HAL_SCL_CHIP_HwInit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
    HAL_SCL_CHIP_McgEnCltr(TRUE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK2, TRUE);
    HAL_SCL_DIP_Reset(NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_DIP_Init();
    for (i = 0; i < MI_SCL_HVSP_PORT_NUM; i++)
    {
        HAL_SCL_CHIP_UpdateHvspSramTbl(i, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        g_stSclModRes.au32FilterTblState[i] &= ~MI_SCL_FILTER_TBL_REG_UPDATE;
        if (g_stSclModRes.au32FilterTblState[i] & MI_SCL_FILTER_TBL_USER)
        {
            g_stSclModRes.au32FilterTblState[i] |= MI_SCL_FILTER_TBL_CHN_UPDATE;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_DeInit(void)
{
    HAL_SCL_CHIP_McgEnCltr(FALSE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_CHIP_HwDeinit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1, FALSE);
    HAL_SCL_IRQ_Deinit();
    HAL_SCL_UTILITY_Deinit();
    HAL_SCL_CHIP_McgEnCltr(TRUE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_DIP_IrqDeInit();
    HAL_SCL_DIP_SetDIPInputSrc(TRUE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK2, FALSE);
    CamOsMemset(g_stSclModRes.astIrqInfo, 0, sizeof(g_stSclModRes.astIrqInfo));

    return MI_SUCCESS;
}

static void _MI_SCL_DRVCFG_ClkDescriptDeInit(void)
{
    MI_SCL_IMPL_PlatformAttr_t *pstPlatformAttr = g_stSclModRes.pstSclPlatformAttr;
    MI_U32 i;

    if (pstPlatformAttr)
    {
        for (i = 0; i < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM; i++)
        {
            if (pstPlatformAttr->astSclClkCfg[i].pSclClkHandle)
            {
                sstar_clk_put(pstPlatformAttr->astSclClkCfg[i].pSclClkHandle);
                pstPlatformAttr->astSclClkCfg[i].pSclClkHandle = NULL;
            }
        }
        CamOsMemRelease(pstPlatformAttr);
        g_stSclModRes.pstSclPlatformAttr = NULL;
    }
}

MI_U8 MI_SCL_DRVCFG_AllocPlatformAttr(void)
{
    MI_SCL_IMPL_PlatformAttr_t *pstPlatformAttr;
    MI_U32 i;

    if (g_stSclModRes.pstSclPlatformAttr)
    {
        return 0;
    }
    pstPlatformAttr = CamOsMemAlloc(sizeof(MI_SCL_IMPL_PlatformAttr_t));
    g_stSclModRes.pstSclPlatformAttr = pstPlatformAttr;
    if (!pstPlatformAttr)
    {
        DBG_ERR(2492, "alloc %d fail\n", (MI_U32)sizeof(MI_SCL_IMPL_PlatformAttr_t));
        return 1;
    }
    pstPlatformAttr->pDevNodeHandle = HAL_SCL_MODULE_GetDevNodeHandle();
    if (!pstPlatformAttr->pDevNodeHandle)
    {
        DBG_ERR(2503, "Get device node fail\n");
        goto FAIL;
    }
    for (i = 0; i < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM; i++)
    {
        if (HAL_SCL_PLATFORM_SupportClk(i) == TRUE)
        {
            pstPlatformAttr->astSclClkCfg[i].pSclClkHandle = sstar_clk_get(pstPlatformAttr->pDevNodeHandle, i);
            if (!pstPlatformAttr->astSclClkCfg[i].pSclClkHandle)
            {
                DBG_ERR(2520, "Get Clk Handle fail\n");
                goto FAIL;
            }
        }
    }

    return 0;

FAIL:
    _MI_SCL_DRVCFG_ClkDescriptDeInit();

    return 1;
}

static void _MI_SCL_DRVCFG_IrqCfgInit(void)
{
    HAL_SCL_MODULE_MatchIrqID(g_stSclModRes.pstSclPlatformAttr->pDevNodeHandle, g_stSclModRes.pstSclPlatformAttr->au32SclIrqId);
}

static void _MI_SCL_DRVCFG_IrqCfgDeInit(void)
{
    CamOsMemset(g_stSclModRes.pstSclPlatformAttr->au32SclIrqId, 0, sizeof(g_stSclModRes.pstSclPlatformAttr->au32SclIrqId));
}

static void _MI_SCL_DRVCFG_ClkDescriptInit(void)
{
    MI_SCL_IMPL_PlatformAttr_t *pstPlatformAttr = g_stSclModRes.pstSclPlatformAttr;
    void *pClk;
    MI_U32 i;
    MI_U32 j;

    for (i = 0; i < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM; i++)
    {
        if (HAL_SCL_PLATFORM_SupportClk(i) == TRUE)
        {
            if (i == E_MI_SCL_IMPL_CLKTYPE_FCLK1)
            {
                pstPlatformAttr->astSclClkCfg[E_MI_SCL_IMPL_CLKTYPE_FCLK1].u32ClkIdx = 3;
            }
            else if (i == E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF)
            {
                pstPlatformAttr->astSclClkCfg[E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF].u32ClkIdx = 2;
            }
            else
            {
                pstPlatformAttr->astSclClkCfg[E_MI_SCL_IMPL_CLKTYPE_FCLK2].u32ClkIdx = 4;
            }
            pstPlatformAttr->astSclClkCfg[i].u32MaxClkIdx = sstar_clk_get_num_parents(pstPlatformAttr->astSclClkCfg[i].pSclClkHandle);
            for (j = 0; j < pstPlatformAttr->astSclClkCfg[i].u32MaxClkIdx; j++)
            {
                pClk = sstar_clk_get_parent_by_index(pstPlatformAttr->astSclClkCfg[i].pSclClkHandle, j);
                if (!pClk)
                {
                    DBG_ERR(2607, "NULL pointer! Set max to [%d]\n", j);
                    pstPlatformAttr->astSclClkCfg[i].u32MaxClkIdx = j;
                    break;
                }
                pstPlatformAttr->astSclClkCfg[i].au32ClkRateHz[j] = sstar_clk_get_rate(pClk);
                if (pstPlatformAttr->astSclClkCfg[i].au32ClkRateHz[j] == gp_stSclModDbgParams->pstModuleDbgAttr->u32SclClk)
                {
                    pstPlatformAttr->astSclClkCfg[i].u32ClkIdx = j;
                }
            }
        }
    }
}

MI_SCL_IMPL_ClkConfig_t *MI_SCL_DRVCFG_GetClkCfg(MI_SCL_IMPL_ClkType_e eClkType)
{
    return eClkType < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM && g_stSclModRes.pstSclPlatformAttr ? &g_stSclModRes.pstSclPlatformAttr->astSclClkCfg[eClkType] : NULL;
}

MI_S32 MI_SCL_DRVCFG_SetClkGear(MI_SCL_IMPL_ClkType_e eClkType, MI_U32 u32ClkIdx)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = MI_SCL_DRVCFG_GetClkCfg(eClkType);

    if (!pstClkCfg || u32ClkIdx >= pstClkCfg->u32MaxClkIdx || !pstClkCfg->pSclClkHandle)
    {
        DBG_ERR(2636, "clock Type [%d] idx [%d], over max [%d] [%d]\n", eClkType, u32ClkIdx, E_MI_SCL_IMPL_CLKTYPE_MAX_NUM,
                pstClkCfg ? pstClkCfg->u32MaxClkIdx : 0);
        return 1;
    }
    if (HAL_SCL_PLATFORM_SupportClk(eClkType) != TRUE)
    {
        DBG_ERR(2644, "no support clk type %d \n", eClkType);
        return 1;
    }
    pstClkCfg->u32ClkIdx = u32ClkIdx;
    sstar_clk_set_rate(pstClkCfg->pSclClkHandle, pstClkCfg->au32ClkRateHz[u32ClkIdx]);

    return 0;
}

void MI_SCL_DRVCFG_ClkSetEnable(MI_SCL_IMPL_ClkType_e eClkType, MI_BOOL bEn)
{
    MI_SCL_IMPL_ClkConfig_t *pstClkCfg = MI_SCL_DRVCFG_GetClkCfg(eClkType);

    if (!pstClkCfg || HAL_SCL_PLATFORM_SupportClk(eClkType) != TRUE)
    {
        DBG_ERR(2662, "no support clk type %d \n", eClkType);
        return;
    }
    if (bEn)
    {
        if (eClkType != E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF)
        {
            MI_SCL_DRVCFG_SetClkGear(eClkType, pstClkCfg->u32ClkIdx);
        }
        sstar_clk_prepare_enable(pstClkCfg->pSclClkHandle);
    }
    else
    {
        sstar_clk_disable_unprepare(pstClkCfg->pSclClkHandle);
    }
}

void MI_SCL_DRVCFG_PlatformInit(void)
{
    if (MI_SCL_DRVCFG_AllocPlatformAttr())
    {
        return;
    }
    _MI_SCL_DRVCFG_IrqCfgInit();
    _MI_SCL_DRVCFG_ClkDescriptInit();
}

void MI_SCL_DRVCFG_PlatformDeInit(void)
{
    if (g_stSclModRes.pstSclPlatformAttr)
    {
        _MI_SCL_DRVCFG_IrqCfgDeInit();
        _MI_SCL_DRVCFG_ClkDescriptDeInit();
    }
}

void MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(MI_BOOL bEn)
{
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_SetFclkGate(!bEn, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_TsemUp();
}

static MI_S32 _MI_SCL_DRVCFG_OpenFile(const char *pszPath, CamFsFd *ptFd)
{
    MI_S32 s32Ret = CamFsOpen(ptFd, pszPath, CAM_FS_O_RDONLY, 0);

    if (s32Ret)
    {
        DBG_ERR(2732, "Fail : %s\n", pszPath);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_DRVCFG_CloseFile(CamFsFd tFd)
{
    MI_S32 s32Ret = CamFsClose(tFd);

    if (s32Ret)
    {
        DBG_ERR(2743, "FsClose Fail\n");
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_DRVCFG_ReadFile(CamFsFd tFd, void *pBuf, MI_U32 u32Size)
{
    MI_U32 u32ReadLen = CamFsRead(tFd, pBuf, u32Size);

    if (u32ReadLen != u32Size)
    {
        DBG_ERR(2755, "Fail : readlen=0x%x, retLen=0x%x\n", u32Size, u32ReadLen);
        return -1;
    }

    return 0;
}

static void _MI_SCL_DRVCFG_SplitString(char *pszStr, MI_SCL_DRVCFG_SplitStr_t *pstSplitStr, MI_U32 u32MaxCnt)
{
    char *pszCur = pszStr;
    char *pszTok;
    char szDelim[2] = " ";
    MI_U32 u32Cnt = 0;

    while (pszCur && CamOsStrlen(pszCur) && u32Cnt != u32MaxCnt)
    {
        pszTok = CamOsStrsep(&pszCur, szDelim);
        pstSplitStr->ppszStr[u32Cnt] = pszTok;
        u32Cnt++;
    }
    pstSplitStr->u32StrCnt = u32Cnt;
}

static MI_U32 _MI_SCL_DRVCFG_GetSize(CamFsFd tFd)
{
    MI_U32 u32Cur = CamFsSeek(tFd, 0, CAM_FS_SEEK_CUR);
    MI_U32 u32End = CamFsSeek(tFd, 0, CAM_FS_SEEK_END);

    CamFsSeek(tFd, 0, CAM_FS_SEEK_SET);

    return u32End - u32Cur;
}

static void _MI_SCL_DRVCFG_StringTransFilterTblVal(MI_SCL_DRVCFG_SplitStr_t *pstSplitStr, MI_U32 u32TblLen, MI_U8 **ppu8Tbl)
{
    MI_U32 i;

    for (i = 0; i < u32TblLen && i < pstSplitStr->u32StrCnt; i++)
    {
        if (CamOsStrncmp(pstSplitStr->ppszStr[i], "", 2) == 0)
        {
            DBG_WRN(2784, "NULL pointer at [%d]\n", i);
            continue;
        }
        (*ppu8Tbl)[i] = CamOsStrtol(pstSplitStr->ppszStr[i], NULL, 16);
    }
}

static void _MI_SCL_DRVCFG_ContiguousMemReleaseUnmap(MI_U32 u32Size, MI_PHY *pphyAddr, void **ppVirtAddr)
{
    if (*ppVirtAddr)
    {
        CamOsMemUnmap(*ppVirtAddr, u32Size);
        *ppVirtAddr = NULL;
    }
    if (*pphyAddr)
    {
        CamOsContiguousMemRelease(*pphyAddr);
        *pphyAddr = 0;
    }
}

static MI_S32 _MI_SCL_DRVCFG_ContiguousMemAllocMmap(MI_U32 u32Size, MI_PHY *pphyAddr, void **ppVirtAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    *pphyAddr = CamOsContiguousMemAlloc(u32Size);
    if (!*pphyAddr)
    {
        *ppVirtAddr = NULL;
        s32Ret = MI_ERR_SCL_NOMEM;
        goto FAIL;
    }
    *ppVirtAddr = CamOsMemMap(*pphyAddr, u32Size, FALSE);
    if (!*ppVirtAddr)
    {
        s32Ret = MI_ERR_SCL_NOBUF;
        goto FAIL;
    }

    return s32Ret;

FAIL:
    _MI_SCL_DRVCFG_ContiguousMemReleaseUnmap(u32Size, pphyAddr, ppVirtAddr);

    return s32Ret;
}

static MI_S32 _MI_SCL_DRVCFG_TransFileFilterTbl(const char *pszPath, MI_U32 u32TblLen, MI_U8 **ppu8Tbl)
{
    MI_SCL_DRVCFG_SplitStr_t stSplitStr;
    CamFsFd tFd;
    char *pszBuf = NULL;
    MI_PHY phyAddr = 0;
    MI_U32 u32Size;
    MI_S32 s32Ret;

    if (_MI_SCL_DRVCFG_OpenFile(pszPath, &tFd))
    {
        DBG_ERR(2845, "open file fail \n");
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    CamOsMemset(&stSplitStr, 0, sizeof(stSplitStr));
    stSplitStr.ppszStr = CamOsMemAlloc(u32TblLen * sizeof(char *));
    if (!stSplitStr.ppszStr)
    {
        DBG_ERR(2854, "Alloc fail \n");
        s32Ret = MI_ERR_SCL_NOMEM;
        goto CLOSE;
    }
    u32Size = _MI_SCL_DRVCFG_GetSize(tFd);
    s32Ret = _MI_SCL_DRVCFG_ContiguousMemAllocMmap(u32Size + 1, &phyAddr, (void **)&pszBuf);
    if (s32Ret)
    {
        DBG_ERR(2864, "AllocMmap fail %d\n", s32Ret);
        goto RELEASE;
    }
    if (_MI_SCL_DRVCFG_ReadFile(tFd, pszBuf, u32Size))
    {
        DBG_ERR(2870, "ReadFile fail \n");
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto UNMAP;
    }
    pszBuf[u32Size] = 0;
    _MI_SCL_DRVCFG_SplitString(pszBuf, &stSplitStr, u32TblLen);
    if (stSplitStr.u32StrCnt < u32TblLen)
    {
        DBG_WRN(2880, "strCnt %u less than need table size %u \n", stSplitStr.u32StrCnt, u32TblLen);
    }
    _MI_SCL_DRVCFG_StringTransFilterTblVal(&stSplitStr, u32TblLen, ppu8Tbl);

UNMAP:
    _MI_SCL_DRVCFG_ContiguousMemReleaseUnmap(u32Size + 1, &phyAddr, (void **)&pszBuf);
RELEASE:
    CamOsMemRelease(stSplitStr.ppszStr);
CLOSE:
    _MI_SCL_DRVCFG_CloseFile(tFd);

    return s32Ret;
}

static void _MI_SCL_DRVCFG_ReleaseFilterTbl(MI_U16 u16Port, MI_BOOL bHor)
{
    MI_U32 u32Idx = bHor ? u16Port + MI_SCL_HVSP_FILTER_HOR_OFFSET : u16Port;

    if (g_stSclModRes.apvFilterTbl[u32Idx])
    {
        MI_SCL_DRVCFG_TsemDown();
        CamOsMemRelease(g_stSclModRes.apvFilterTbl[u32Idx]);
        g_stSclModRes.apvFilterTbl[u32Idx] = NULL;
        g_stSclModRes.au32FilterTblState[u16Port] = MI_SCL_FILTER_TBL_NEED_BYPASS_UPDATE | MI_SCL_FILTER_TBL_REG_UPDATE | MI_SCL_FILTER_TBL_CHN_UPDATE;
        MI_SCL_DRVCFG_TsemUp();
    }
}

static MI_S32 _MI_SCL_DRVCFG_AllocFilterTbl(MI_U16 u16Port, MI_BOOL bHor, MI_U32 u32Size, void **ppvTbl)
{
    MI_U32 u32Idx = bHor ? u16Port + MI_SCL_HVSP_FILTER_HOR_OFFSET : u16Port;

    if (!g_stSclModRes.apvFilterTbl[u32Idx])
    {
        MI_SCL_DRVCFG_TsemDown();
        g_stSclModRes.apvFilterTbl[u32Idx] = CamOsMemAlloc(u32Size);
        MI_SCL_DRVCFG_TsemUp();
    }
    *ppvTbl = g_stSclModRes.apvFilterTbl[u32Idx];

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_DRVCFG_LoadHvspFilterTbl(MI_U16 u16Port, MI_BOOL bUp, MI_U32 u32Size, void *pvHorTbl, void *pvVerTbl)
{
    void *pvVer = NULL;
    void *pvHor = NULL;

    _MI_SCL_DRVCFG_AllocFilterTbl(u16Port, TRUE, u32Size, &pvHor);
    if (!pvHor)
    {
        DBG_ERR(2943, "alloc fail\n");
        return MI_ERR_SCL_NOMEM;
    }
    _MI_SCL_DRVCFG_AllocFilterTbl(u16Port, FALSE, u32Size, &pvVer);
    if (!pvVer)
    {
        DBG_ERR(2951, "alloc fail\n");
        _MI_SCL_DRVCFG_ReleaseFilterTbl(u16Port, TRUE);
        return MI_ERR_SCL_NOMEM;
    }
    MI_SCL_DRVCFG_TsemDown();
    CamOsMemcpy(pvHor, pvHorTbl, u32Size);
    CamOsMemcpy(pvVer, pvVerTbl, u32Size);
    g_stSclModRes.au32FilterTblState[u16Port] = MI_SCL_FILTER_TBL_USER | MI_SCL_FILTER_TBL_REG_UPDATE | MI_SCL_FILTER_TBL_CHN_UPDATE;
    g_stSclModRes.abForceUp[u16Port] = bUp;
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RemoveHvspFilterTbl(void)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_HVSP_FILTER_TBL_NUM; i++)
    {
        if (g_stSclModRes.apvFilterTbl[i])
        {
            if (i >= MI_SCL_HVSP_FILTER_HOR_OFFSET)
            {
                _MI_SCL_DRVCFG_ReleaseFilterTbl(i - MI_SCL_HVSP_FILTER_HOR_OFFSET, TRUE);
            }
            else
            {
                _MI_SCL_DRVCFG_ReleaseFilterTbl(i, FALSE);
            }
        }
    }

    return MI_SUCCESS;
}

void MI_SCL_DRVCFG_ReadHvspFilterTblByPath(MI_U16 u16Port, MI_BOOL bUp, const char *pszHorPath, const char *pszVerPath)
{
    void *pvVerTbl = NULL;
    void *pvHorTbl = NULL;
    MI_S32 s32Ret;
    MI_U32 u32Size;

    if (u16Port >= MI_SCL_HVSP_PORT_NUM)
    {
        DBG_ERR(3009, "Port [%d] can't larger than [%d + %d]!\n", u16Port, 2, 1);
        goto EXIT;
    }
    if (CamOsStrncmp(pszVerPath, "NULL", CamOsStrlen("NULL")) == 0 || CamOsStrncmp(pszHorPath, "NULL", CamOsStrlen("NULL")) == 0)
    {
        _MI_SCL_DRVCFG_ReleaseFilterTbl(u16Port, TRUE);
        _MI_SCL_DRVCFG_ReleaseFilterTbl(u16Port, FALSE);
        goto EXIT;
    }
    u32Size = u16Port == E_MHAL_SCL_OUTPUT_PORT2 ? MI_SCL_HVSP_FILTER_TBL_LEN_2LV : MI_SCL_HVSP_FILTER_TBL_LEN;
    pvVerTbl = CamOsMemAlloc(u32Size);
    pvHorTbl = CamOsMemAlloc(u32Size);
    if (!pvVerTbl || !pvHorTbl)
    {
        DBG_ERR(3035, "alloc fail\n");
        goto EXIT;
    }
    s32Ret = _MI_SCL_DRVCFG_TransFileFilterTbl(pszHorPath, u32Size, (MI_U8 **)&pvHorTbl);
    s32Ret |= _MI_SCL_DRVCFG_TransFileFilterTbl(pszVerPath, u32Size, (MI_U8 **)&pvVerTbl);
    if (s32Ret)
    {
        goto EXIT;
    }
    _MI_SCL_DRVCFG_LoadHvspFilterTbl(u16Port, bUp, u32Size, pvHorTbl, pvVerTbl);

EXIT:
    if (pvVerTbl)
    {
        CamOsMemRelease(pvVerTbl);
    }
    if (pvHorTbl)
    {
        CamOsMemRelease(pvHorTbl);
    }
}

#endif
