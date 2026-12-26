#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_common_modparam.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"
#include "hal_scl_irq.h"
#include "hal_scl_chip.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "cam_fs_wrapper.h"
#include "drv_clock.h"
#include "mi_scl_trans.h"
#include "mi_scl_check.h"
#include "mi_scl_drvcfg.h"
#include "mi_scl_drvgetcfg.h"
#include "mi_scl_modparam.h"
#include "mi_scl_pass.h"
#include "scl_macros.h"

#define MI_SCL_INQUIRE_TBL_SIZE        8000
#define MI_SCL_PATGEN_DEFAULT_WIDTH    1280
#define MI_SCL_PATGEN_DEFAULT_HEIGHT   720
#define MI_SCL_PATGEN_MAX_SIZE         8192
#define MI_SCL_HVSP_PORT_NUM           3
#define MI_SCL_HVSP_FILTER_TBL_LEN     320

#define MI_SCL_FILTER_TBL_NEED_BYPASS_UPDATE 0x1
#define MI_SCL_FILTER_TBL_USER               0x2
#define MI_SCL_FILTER_TBL_REG_UPDATE         0x4
#define MI_SCL_FILTER_TBL_CHN_UPDATE         0x8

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

MI_S32 MI_SCL_DRVCFG_GetRingLineCnt(MI_U16 u16RingLineCnt, HAL_SCL_CHIP_RamType_e eRam, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16PortBufHeight,
                                    MI_U16 *pu16RingBufHeight)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        *pu16RingBufHeight = eRam == E_HAL_SCL_RAM_TYPE_IMI ? 16 : u16PortBufHeight;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu16RingBufHeight = eRam == E_HAL_SCL_RAM_TYPE_IMI ? 16 : u16PortBufHeight;
    }
    else
    {
        DBG_ERR(81, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (u16RingLineCnt != 0xffff)
    {
        *pu16RingBufHeight = u16RingLineCnt;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_GetRealRingLineCnt(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SYS_FrameData_t *pstFrameData, MI_SCL_PORT u8PortId,
                                        MI_U16 u16BufVAlignment, MI_U16 *pu16RingBufHeight)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MI_U32 u32RingBufHeight = 0;

    switch (pstFrameData->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            u32RingBufHeight = pstDevRes->au16RingLineCnt[u8PortId] * pstDevRes->au16RingMaxWidth[u8PortId] / pstFrameData->u32Stride[0];
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            u32RingBufHeight = pstDevRes->au16RingLineCnt[u8PortId] * pstDevRes->au16RingMaxWidth[u8PortId] * 2 / pstFrameData->u32Stride[0];
            break;
        default:
            DBG_ERR(112, "unsupport pixfmt %d\n", pstFrameData->ePixelFormat);
            s32Ret = 3;
            goto EXIT;
    }
    if (u32RingBufHeight > 0xffff)
    {
        DBG_ERR(119, "u32RingBufHeight overflow\n");
        s32Ret = 3;
        goto EXIT;
    }
    *pu16RingBufHeight = u32RingBufHeight;
    if (u16BufVAlignment)
    {
        *pu16RingBufHeight = *pu16RingBufHeight / u16BufVAlignment * u16BufVAlignment;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_GetRingMaxWidth(MI_U16 u16RingMaxWidth, MI_SCL_HWSclId_e eHWSclId, MI_U16 *pu16RingBufWidth)
{
    HAL_SCL_PLATFORM_GetOutputMaxWidth(eHWSclId, E_MI_SYS_COMPRESS_MODE_NONE, pu16RingBufWidth);
    if (u16RingMaxWidth != 0xffff)
    {
        *pu16RingBufWidth = u16RingMaxWidth;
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
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB565 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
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

static MI_SCL_IMPL_LastType_e _MI_SCL_DRVCFG_IsLastChn(MI_SCL_IMPL_ChnRes_t *pstCurChnRes)
{
    MI_U16 u16AllChnCnt             = 0;
    MI_U32 u32DevIdx                = 0, u32ChnIdx = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_U16 u16CurDevChnCnt[E_HAL_SCL_COMMON_INMODE_MAX];

    CamOsMemset(u16CurDevChnCnt, 0, sizeof(u16CurDevChnCnt));
    for (u32DevIdx = 0; u32DevIdx < MI_SCL_DEV_MAX_NUM; u32DevIdx++)
    {
        pstDevRes = &g_stSclModRes.stDevRes[u32DevIdx];
        if (!pstDevRes->bCreate)
        {
            continue;
        }
        for (u32ChnIdx = 0; u32ChnIdx < MI_SCL_CHN_MAX_NUM; u32ChnIdx++)
        {
            pstChnRes = pstDevRes->pstChnRes[u32ChnIdx];
            if (!pstChnRes || !pstChnRes->bCreate)
            {
                continue;
            }
            u16AllChnCnt++;
            if (pstCurChnRes->devId == u32DevIdx && pstCurChnRes->stHalTopRes.eHalInMode == pstChnRes->stHalTopRes.eHalInMode)
            {
                u16CurDevChnCnt[pstCurChnRes->stHalTopRes.eHalInMode]++;
            }
        }
    }
    if (u16AllChnCnt == 1)
    {
        return E_MI_SCL_IMPL_LAST_TYPE_ALL;
    }

    return u16CurDevChnCnt[pstCurChnRes->stHalTopRes.eHalInMode] == 1 ? E_MI_SCL_IMPL_LAST_TYPE_ONE : E_MI_SCL_IMPL_LAST_TYPE_NONE;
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
    return g_miSysInternalApis.mi_sys_BufBlitPa(pstDstBuf, pstDstRect, pstSrcBuf, pstSrcRect);
}

static MI_S32 _MI_SCL_DRVCFG_EnableIrq(MHalSclIrq_t *pCfg)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = MI_SCL_GET_HAL_INMODE(pCfg->enInputMode, pCfg->enInputDevNum);
    MI_SCL_IMPL_IrqType_e enIrq             = E_MI_SCL_IMPL_IRQ_VSYNC;
    MI_U64 u64Bit                           = 0;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_MAX)
    {
        DBG_ERR(299, "SCL get_hal_inmode fail\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP || enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF || enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (pCfg->u8En)
        {
            if (g_stSclModRes.astIrqInfo[enHalInMode].bIrqEn)
            {
                return MI_SUCCESS;
            }
            g_stSclModRes.astIrqInfo[enHalInMode].enIrqMode = pCfg->enIrqMode;
            g_stSclModRes.astIrqInfo[enHalInMode].bIrqEn    = TRUE;
            for (enIrq = E_MI_SCL_IMPL_IRQ_VSYNC; enIrq < E_MI_SCL_IMPL_IRQ_MAX; enIrq++)
            {
                if (HAL_SCL_IRQ_GetIrqBit(enIrq, enHalInMode, &u64Bit))
                {
                    if ((g_stSclModRes.astIrqInfo[enHalInMode].enIrqMode & E_MHAL_SCL_IRQ_MULTIINT_MODE) || enIrq == E_MI_SCL_IMPL_IRQ_DONE
                        || enIrq == E_MI_SCL_IMPL_IRQ_CRC_FAIL || enIrq == E_MI_SCL_IMPL_IRQ_DOUBLE_VSYNC)
                    {
                        g_stSclModRes.astIrqInfo[enHalInMode].u64CheckBit |= u64Bit;
                        HAL_SCL_IRQ_SetIrqMask(TRUE, u64Bit, enHalInMode);
                    }
                    else
                    {
                        g_stSclModRes.astIrqInfo[enHalInMode].u64CheckBit &= ~u64Bit;
                        HAL_SCL_IRQ_SetIrqMask(FALSE, u64Bit, enHalInMode);
                    }
                    HAL_SCL_IRQ_SetIrqClear(enHalInMode, u64Bit);
                }
            }
        }
        else
        {
            g_stSclModRes.astIrqInfo[enHalInMode].enIrqMode = 0;
            g_stSclModRes.astIrqInfo[enHalInMode].bIrqEn    = FALSE;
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

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, CamOsIrqHandler pfnIsr)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MHalSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;
    MHalSclIrqEnableMode_e eIrqMode;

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
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_VDEC)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_VDEC;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else
    {
        DBG_ERR(476, "Source select %d, no support \n", eSrcSelect);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstMhalIrqCfg->enIrqMode = pstDevDbgAttr->u32IrqMode ? pstDevDbgAttr->u32IrqMode : eIrqMode;
    pstMhalIrqCfg->u8En = TRUE;
    pstMhalIrqCfg->enOutputPort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    pstMhalIrqCfg->enMatchlinePort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    if (pstSclIsrAttr->u32IrqNum == 0)
    {
        MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;

        if (MI_SCL_GET_HAL_INMODE(pstMhalIrqCfg->enInputMode, pstMhalIrqCfg->enInputDevNum) != E_HAL_SCL_COMMON_INMODE_MAX)
        {
            pstSclIsrAttr->u32IrqNum =
                pstSclPlatformAttr->au32SclIrqId[MI_SCL_GET_HAL_INMODE(pstMhalIrqCfg->enInputMode, pstMhalIrqCfg->enInputDevNum)];
        }
        pstSclIsrAttr->devId = pstDevRes->devId;
        if (_MI_SCL_DRVCFG_RequestIrq(pstSclIsrAttr->u32IrqNum, pfnIsr, "SCL-IRQ", pstSclIsrAttr) < 0)
        {
            DBG_ERR(509, "SCL Fail to request_irq: %d.\n", pstSclIsrAttr->u32IrqNum);
        }
    }
    DBG_KMSG(513, "dev %d sorce %d _MI_SCL_DRVCFG_EnableIrq inputmode %d irqmode 0x%x, portmode 0x%x, bEn %d \n", pstDevRes->devId, eSrcSelect,
             pstMhalIrqCfg->enInputMode, pstMhalIrqCfg->enIrqMode, pstMhalIrqCfg->enOutputPort, pstMhalIrqCfg->u8En);
    _MI_SCL_DRVCFG_EnableIrq(pstMhalIrqCfg);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;

    pstMhalIrqCfg->u8En = FALSE;
    DBG_KMSG(529, "Dev %d, srcselect %d, EnableIrq irqmode0x%x, portmode 0x%0x, bEn %d \n", pstDevRes->devId, eSrcSelect,
             pstMhalIrqCfg->enIrqMode, pstMhalIrqCfg->enOutputPort, pstMhalIrqCfg->u8En);
    _MI_SCL_DRVCFG_EnableIrq(pstMhalIrqCfg);
    _MI_SCL_DRVCFG_FreeIrq(pstSclIsrAttr->u32IrqNum, pstSclIsrAttr);
    pstSclIsrAttr->u32IrqNum = 0;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr    = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalSclIrq_t *pstMhalSclIrqRes          = &pstSclIsrAttr->stMhalIrqCfg;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
    MHalSclPatgenConfig_t stPtgenCfg;
    MI_U32 u16PortId       = 0;
    MI_U16 u16DefaultWidth = 0, u16DefaultHeight = 0;
    HAL_SCL_COMMON_InModeType_e eHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;

    CamOsMemset(&stPtgenCfg, 0, sizeof(MHalSclPatgenConfig_t));
    if (pstDevDbgAttr->stPatternCfg.bEnable == TRUE)
    {
        u16DefaultWidth    = pstDevDbgAttr->stPatternCfg.u16Width;
        u16DefaultHeight   = pstDevDbgAttr->stPatternCfg.u16Height;
        stPtgenCfg.eType   = pstDevDbgAttr->stPatternCfg.eType;
        stPtgenCfg.bEnable = TRUE;
    }
    else
    {
        u16DefaultWidth    = MI_SCL_PATGEN_DEFAULT_WIDTH;
        u16DefaultHeight   = MI_SCL_PATGEN_DEFAULT_HEIGHT;
        stPtgenCfg.eType   = E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN;
        stPtgenCfg.bEnable = FALSE;
    }
    DBG_KMSG(572, "chn%d, MI_SCL_DRVCFG_ChnAttachScl inputmode %d, inputdevnum %d, outputmode %d\n", pstChnRes->chnId, pstMhalSclIrqRes->enInputMode,
             pstMhalSclIrqRes->enInputDevNum, pstChnRes->u32NeedUseHWOutPortMask);
    eHalInMode = MI_SCL_GET_HAL_INMODE(pstMhalSclIrqRes->enInputMode, pstMhalSclIrqRes->enInputDevNum);
    if (pstChnRes->stHalTopRes.eHalInMode != eHalInMode)
    {
        pstChnRes->stHalTopRes.eHalInMode    = eHalInMode;
        pstChnRes->stHalTopRes.bDipSrcChange = TRUE;
    }
    pstChnRes->stHalTopRes.eOutMode = pstChnRes->u32NeedUseHWOutPortMask;
    if (pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1
        || pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ROT)
    {
        pstChnRes->stHalTopRes.eOutMode |= 1 << E_MHAL_SCL_INPUT_PORT;
    }
    for (u16PortId = 0; u16PortId < E_MHAL_SCL_PORT_MAX; u16PortId++)
    {
        CamOsMemset(&pstChnRes->astHalPipeRes[u16PortId].stAttr, 0, sizeof(MI_SCL_IMPL_PipeAttr_t));
        pstChnRes->astHalPipeRes[u16PortId].stAttr.stPreCrop.u16Width  = u16DefaultWidth;
        pstChnRes->astHalPipeRes[u16PortId].stAttr.stPreCrop.u16Height = u16DefaultHeight;
        pstChnRes->astHalPipeRes[u16PortId].stAttr.stSize.u16Width     = u16DefaultWidth;
        pstChnRes->astHalPipeRes[u16PortId].stAttr.stSize.u16Height    = u16DefaultHeight;
        pstChnRes->astHalPipeRes[u16PortId].stAttr.eFormat             = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    }
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_CreateChannel(pstChnRes);
    MI_SCL_DRVCFG_TsemUp();
    MI_SCL_DRVCFG_Process(pstChnRes, FALSE);
    pstChnRes->bAttach = TRUE;
    if (pstChnRes->devId != MI_SCL_VIRTUAL_DEV_ID)
    {
        MI_SCL_DRVCFG_PatgenConfig(pstChnRes, &stPtgenCfg);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_LastType_e eLastType;
    MI_U32 i;

    if (pstChnRes->bAttach == TRUE)
    {
        DBG_KMSG(648, "chn%d, MI_SCL_DRVCFG_ChnDetachScl \n", pstChnRes->chnId);
        eLastType = _MI_SCL_DRVCFG_IsLastChn(pstChnRes);
        if (eLastType == E_MI_SCL_IMPL_LAST_TYPE_ONE || eLastType == E_MI_SCL_IMPL_LAST_TYPE_ALL)
        {
            MI_SCL_DRVCFG_TsemDown();
            HAL_SCL_IRQ_ForceCmdqIrqEn(TRUE, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_CHIP_WaitCmdqIdle(pstChnRes);
            HAL_SCL_IRQ_ForceCmdqIrqEn(FALSE, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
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
        DBG_ERR(703, "chn%d, not attach \n", pstChnRes->chnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChangeMultiChnSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_CompressMode_e eCompressMode, MI_SYS_Rotate_e eRot)
{
    MI_S32 s32Ret                         = MI_SUCCESS;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_RDMA0;
    MHalSclDmaPort_e eMhalDmaPortId       = pstChnRes->stOutputPortRes[0].eMhalDmaPortId;

    if (eRot != E_MI_SYS_ROTATE_NONE && eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
    {
        DBG_ERR(725, "Dev %d chn %d, can not support rot %d, compress %d, sametime \n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->stSclChnParam.eRot,
                eCompressMode);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (eRot != E_MI_SYS_ROTATE_NONE)
    {
        eSrcSelect     = E_MI_SCL_SRC_FROM_RDMA_ROT;
        eMhalDmaPortId = E_MHAL_SCL_OUTPUT_PORT0;
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
    {
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_MAP;
    }
    else
    {
        eSrcSelect     = E_MI_SCL_SRC_FROM_RDMA0;
        eMhalDmaPortId = E_MHAL_SCL_OUTPUT_PORT0;
    }
    if (CamOsAtomicRead(&pstChnRes->stAtomTask))
    {
        DBG_WRN(748, "Dev %d, chn %d, changeSrc atom %d, have buffer no done \n", pstChnRes->devId, pstChnRes->chnId,
                CamOsAtomicRead(&pstChnRes->stAtomTask));
    }
    MI_SCL_DRVCFG_ChnDetachScl(pstChnRes);
    pstChnRes->eSrcSelect                        = eSrcSelect;
    pstChnRes->stOutputPortRes[0].eMhalDmaPortId = eMhalDmaPortId;
    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes, eSrcSelect);

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_InputConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT];
    MHalSclCrcMode_e eCrc = pstInputBuffInfo->bCrcCheck ? E_MHAL_SCL_CRC_AFTER_FRM : E_MHAL_SCL_CRC_NONE;
    MHalSclWDMAType_e eDmaType = E_MHAL_SCL_WDMA_TYPE_NORMAL;

    MI_SCL_TRANS_BindModeToDmaType(pstInputRes->stBindSetting.u16BindMode, &pstInputRes->stBindModeInfo, 0,
                                   pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eBufType, &eDmaType);

    if (HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE
        && (pstPipeRes->stAttr.eFormat != pstInputBuffInfo->ePixelFormat || pstPipeRes->stAttr.eCompress != pstInputBuffInfo->eCompressMode
            || pstPipeRes->stAttr.eWdmaType != eDmaType || pstPipeRes->stAttr.eCrc != eCrc))
    {
        if (eDmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC && pstPipeRes->stAttr.eWdmaType != E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC)
        {
            pstPipeRes->stAttr.bLdcFirstInit = TRUE;
        }
        pstPipeRes->stAttr.eFormat = pstInputBuffInfo->ePixelFormat;
        pstPipeRes->stAttr.eCompress = pstInputBuffInfo->eCompressMode;
        pstPipeRes->stAttr.eWdmaType = eDmaType;
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstInputRes->stBindModeInfo.u8DevId, pstInputRes->stBindModeInfo.eModId);
        pstPipeRes->stAttr.eCrc = eCrc;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(793, "dev%d chn %d input DmaPortConfig: eCompressMode: %d, ePixelFormat: %d, dmatype %d, enEncDevNum %d, enCrc %d\n",
                 pstChnRes->devId, pstChnRes->chnId, pstPipeRes->stAttr.eCompress, pstPipeRes->stAttr.eFormat, pstPipeRes->stAttr.eWdmaType,
                 pstPipeRes->stAttr.eEncDevNum, pstPipeRes->stAttr.eCrc);
    }
    if (pstPipeRes->stAttr.stSize.u16Width != pstInputRes->stInputRect.u16Width
        || pstPipeRes->stAttr.stSize.u16Height != pstInputRes->stInputRect.u16Height)
    {
        pstPipeRes->stAttr.stSize.u16Width = pstInputRes->stInputRect.u16Width;
        pstPipeRes->stAttr.stSize.u16Height = pstInputRes->stInputRect.u16Height;
        pstPipeRes->stAttr.eMhalFilterType = E_MHAL_SCL_FILTER_AUTO;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(807, "dev%d chn %d PortSizeConfig input:  res: %u*%u, filter type: %d \n", pstChnRes->devId, pstChnRes->chnId,
                 pstPipeRes->stAttr.stSize.u16Width, pstPipeRes->stAttr.stSize.u16Height, pstPipeRes->stAttr.eMhalFilterType);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_PreOutputDmaConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes,
                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId = pstOutputPortRes->OutputPortId;
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[pstOutputPortRes->eMhalDmaPortId];
    MHalSclWDMAType_e eDmaType = E_MHAL_SCL_WDMA_TYPE_NORMAL;

    if (MI_SCL_TRANS_BindModeToDmaType(pstOutputPortRes->stBindSetting.u16BindMode, &pstOutputPortRes->stBindModeInfo,
                                       pstOutputTask->au32LowLatenyParam[portId], pstOutputPortRes->stOutputBufferInfo.ePhylayoutType,
                                       E_MI_SYS_BUFDATA_FRAME, &eDmaType)
        != MI_SUCCESS)
    {
        DBG_ERR(852, "Dev%d, chn%d, outport%d, bindmode %d, lowlatency %d, get dmatype err \n", pstChnRes->devId,
                pstOutputTask->u16ChnId, portId, pstOutputPortRes->stBindSetting.u16BindMode,
                pstOutputTask->au32LowLatenyParam[portId]);
    }
    if (pstOutputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPipeRes->stAttr.eWdmaType != eDmaType
        && eDmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI)
    {
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstOutputPortRes->stBindModeInfo.u8DevId, pstOutputPortRes->stBindModeInfo.eModId);
        DBG_KMSG(863, "Dev%d chn %d output %d ClearScl2JpeLineCnt: sclid: %d, enEncDevNum %d\n", pstChnRes->devId, pstOutputTask->u16ChnId,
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
    MHalSclDmaPort_e eMhalPort = pstOutputPortRes->eMhalDmaPortId;
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[eMhalPort];
    MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo = &pstOutputPortRes->stOutputBufferInfo;
    MHalSclWDMAType_e eDmaType = E_MHAL_SCL_WDMA_TYPE_NORMAL;
    MHalSclCrcMode_e eCrc;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U16 u16Width = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
    MI_U16 u16Height = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;

    if (pstOutputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_HW_RING && !gp_stSclModDbgParams->pstModuleDbgAttr->bEnableMultiRing)
    {
        u16Height = pstBuffInfo->u16RingBufRealTotalHeight;
    }
    if (MI_SCL_TRANS_BindModeToDmaType(pstOutputPortRes->stBindSetting.u16BindMode, &pstOutputPortRes->stBindModeInfo,
                                       pstOutputTask->au32LowLatenyParam[portId], pstBuffInfo->ePhylayoutType, E_MI_SYS_BUFDATA_FRAME, &eDmaType)
        != MI_SUCCESS)
    {
        DBG_ERR(912, "Dev%d, chn%d, outport%d, bindmode %d, lowlatency %d, get dmatype err \n", pstChnRes->devId,
                pstOutputTask->u16ChnId, portId, pstOutputPortRes->stBindSetting.u16BindMode,
                pstOutputTask->au32LowLatenyParam[portId]);
    }
    eCrc = pstBuffInfo->bCrcCheck ? E_MHAL_SCL_CRC_AFTER_FRM : E_MHAL_SCL_CRC_NONE;
    ePixelFormat = pstBuffInfo->ePixelFormat;
    if (pstOutputPortRes->bEnableTileMode == TRUE && ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_TILE_420;
    }

    if (pstPipeRes->stAttr.eFormat != ePixelFormat || pstPipeRes->stAttr.eWdmaType != eDmaType || pstPipeRes->stAttr.u16MatchLine != pstOutputTask->au32LowLatenyParam[portId]
        || pstPipeRes->stAttr.eCompress != pstBuffInfo->eCompressMode || pstPipeRes->stAttr.eCrc != eCrc)
    {
        if (pstOutputTask->au32LowLatenyParam[portId] > u16Height)
        {
            DBG_ERR(936, "port%d MatchLine is %d >  height %d\n", portId, pstOutputTask->au32LowLatenyParam[portId], u16Height);
            return MI_SUCCESS;
        }
        if (eDmaType == E_MHAL_SCL_WDMA_TYPE_NO_HANDSHAKE_HW_AUTOSYNC)
        {
            pstPipeRes->stAttr.bLowLatencyDispInit = TRUE;
        }
        pstPipeRes->stAttr.eWdmaType = eDmaType;
        pstPipeRes->stAttr.u16MatchLine = pstOutputTask->au32LowLatenyParam[portId];
        pstPipeRes->stAttr.eCompress = pstBuffInfo->eCompressMode;
        pstPipeRes->stAttr.eCrc = eCrc;
        pstPipeRes->stAttr.eFormat = pstOutputPortRes->bEnableTileMode == TRUE && pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                                         ? E_MI_SYS_PIXEL_FRAME_YUV_TILE_420
                                         : pstBuffInfo->ePixelFormat;
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstOutputPortRes->stBindModeInfo.u8DevId, pstOutputPortRes->stBindModeInfo.eModId);
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(963,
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
        DBG_KMSG(982, "Dev%d chn %d PortSizeConfig: sclid: %d, u16Width: %u, u16Height: %d, bytewrite(%d,%d), filter %d\n", pstChnRes->devId,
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
        DBG_KMSG(1002, "Dev%d chn %d, PreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 eMhalPort, pstPipeRes->stAttr.bCropEn, pstPipeRes->stAttr.stPreCrop.u16X, pstPipeRes->stAttr.stPreCrop.u16Y,
                 pstPipeRes->stAttr.stPreCrop.u16Width, pstPipeRes->stAttr.stPreCrop.u16Height);
    }

    if (pstPipeRes->stAttr.bMirror != pstOutputPortRes->stOutPutParam.bMirror || pstPipeRes->stAttr.bFlip != pstOutputPortRes->stOutPutParam.bFlip)
    {
        pstPipeRes->stAttr.bMirror = pstOutputPortRes->stOutPutParam.bMirror;
        pstPipeRes->stAttr.bFlip = pstOutputPortRes->stOutPutParam.bFlip;
        pstPipeRes->bChange = TRUE;
        DBG_KMSG(1014, "Dev%d chn %d, PortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 eMhalPort, pstPipeRes->stAttr.bMirror, pstPipeRes->stAttr.bFlip);
    }

    pstOutputPortRes->stHVSPInSize.u16Width = pstPipeRes->stAttr.stPreCrop.u16Width;
    pstOutputPortRes->stHVSPInSize.u16Height = pstPipeRes->stAttr.stPreCrop.u16Height;

    if (pstOutputPortRes->stOutPutParam.stFilterTableAttr.bEnable != pstPipeRes->stDdaHvspCfg.bFTblEn
        || pstOutputPortRes->stOutPutParam.stFilterTableAttr.u8TableId != pstPipeRes->stDdaHvspCfg.u8TblId
        || (g_stSclModRes.au32FilterTblState[eMhalPort] & MI_SCL_FILTER_TBL_CHN_UPDATE))
    {
        MI_U32 u32ChnIdx;
        MI_U32 u32PortIdx;
        MI_SCL_IMPL_ChnRes_t *pstChn;
        MI_SCL_IMPL_OutputRes_t *pstOutputPort;

        for (u32ChnIdx = 0; u32ChnIdx < MI_SCL_FILTER_TABLE_MAX_NUM; u32ChnIdx++)
        {
            pstChn = g_stSclModRes.stDevRes[pstChnRes->devId].pstChnRes[u32ChnIdx];
            if (pstChn && pstChn->bCreate)
            {
                for (u32PortIdx = 0; u32PortIdx < MI_SCL_OUTPUT_PORT_MAX_NUM; u32PortIdx++)
                {
                    pstOutputPort = &g_stSclModRes.stDevRes[pstChnRes->devId].pstChnRes[u32ChnIdx]->stOutputPortRes[u32PortIdx];
                    if (pstOutputPort && pstOutputPort->bEnable && pstOutputPort->eMhalDmaPortId == eMhalPort)
                    {
                        pstChn->astHalPipeRes[eMhalPort].bChange = TRUE;
                        DBG_KMSG(1067, "Dev%d chn %d, enOutPort:%d,update FilterTbl 0x%x\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                                 eMhalPort, g_stSclModRes.au32FilterTblState[eMhalPort]);
                    }
                }
            }
        }
        pstPipeRes->stDdaHvspCfg.bFTblEn = pstOutputPortRes->stOutPutParam.stFilterTableAttr.bEnable;
        pstPipeRes->stDdaHvspCfg.u8TblId = pstOutputPortRes->stOutPutParam.stFilterTableAttr.u8TableId;
        if (pstOutputPortRes->stOutPutParam.stFilterTableAttr.bEnable == TRUE)
        {
            g_stSclModRes.au32FilterTblState[eMhalPort] &= ~1;
            g_stSclModRes.au32FilterTblState[eMhalPort] |= 2;
        }
        else
        {
            g_stSclModRes.au32FilterTblState[eMhalPort] &= ~2;
            g_stSclModRes.au32FilterTblState[eMhalPort] |= 1;
        }
        DBG_KMSG(1089, "Dev%d chn %d, enOutPort:%d,update FilterTbl 0x%x, tableid %d, bEn %d \n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 eMhalPort, g_stSclModRes.au32FilterTblState[eMhalPort], pstOutputPortRes->stOutPutParam.stFilterTableAttr.u8TableId,
                 pstOutputPortRes->stOutPutParam.stFilterTableAttr.bEnable);
        g_stSclModRes.au32FilterTblState[eMhalPort] &= ~MI_SCL_FILTER_TBL_CHN_UPDATE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_InputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MHalSclOutputPortBufferConfig_t *stCfg = &pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT];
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
                DBG_ERR(1168, "pixel %d no support\n", pstInputBuffInfo->ePixelFormat);
                return MI_ERR_SCL_ILLEGAL_PARAM;
            }
        }
        else
        {
            DBG_ERR(1177, "Dev %d, chnId %d, SrcSelect %d  bindmode %d, nosupport \n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                    pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
        }
        stCfg->bEn = TRUE;
        stCfg->stBufferInfo.u64PhyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32YShift;
        stCfg->stBufferInfo.u64PhyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[1] + u32UShift;
        stCfg->stBufferInfo.u64PhyAddr[2] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[2] + u32VShift;
        stCfg->stBufferInfo.u16FrameIdx = u32FrameIdx;
        CamOsMemcpy(stCfg->stBufferInfo.u32Stride, pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, sizeof(stCfg->stBufferInfo.u32Stride));
    }
    stCfg->stBufferInfo.u16TaskFence = pstInputBuffInfo->u16TaskFence;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnProcess(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    mi_rgn_PathContext_t stRgnCtx;
    MHalSclDmaPort_e eMhalPort;
    MI_U32 i;

    if (pstInputTask->pastInputPortBufInfo[0])
    {
        CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
        stRgnCmd.stChnPortAttr.bEnable = TRUE;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Width = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Height = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
        stRgnCmd.stChnPortAttr.stWindowSize.u32Width = stRgnCmd.stChnPortAttr.stScreenSize.u32Width;
        stRgnCmd.stChnPortAttr.stWindowSize.u32Height = stRgnCmd.stChnPortAttr.stScreenSize.u32Height;
        stRgnCmd.stChnPortAttr.stWindowPoint.s32X = 0;
        stRgnCmd.stChnPortAttr.stWindowPoint.s32Y = 0;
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
            DBG_ERR(1236, " mi_rgn_Online failed.\n");
        }
        CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
        stRgnCtx.pTask = pstInputTask;
        if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpProcess(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
        {
            DBG_ERR(1242, "mi_rgn_VpeProcess failed.\n");
        }
    }

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i])
        {
            eMhalPort = pstChnRes->stOutputPortRes[i].eMhalDmaPortId;
            CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            stRgnCmd.stChnPortAttr.stWindowPoint.s32X = 0;
            stRgnCmd.stChnPortAttr.stWindowPoint.s32Y = 0;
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
            MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstChnRes->stOutputPortRes[i].eMhalDmaPortId, &stRgnCmd.stChnPortAttr.s32ProcessSourceId);
            if (pstChnRes->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT4].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_DISP)
            {
                stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_SCL_DISP;
                stRgnCmd.stChnPortAttr.s32ProcessSourceId = 0;
            }
            else
            {
                stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_SCL;
            }
            stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u16ChnId;
            stRgnCmd.stChnPort.s32PortId = i;
            stRgnCmd.stChnPort.s32DevId = pstDevRes->mainDevId;
            stRgnCmd.stChnPort.bInputPort = FALSE;
            if (pstChnRes->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT4].stAttr.eWdmaType != E_MHAL_SCL_WDMA_TYPE_DISP
                && ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())
                    ->fpOnline(&stRgnCmd.stChnPort, E_MI_RGN_SRC_TYPE_SCL, stRgnCmd.stChnPortAttr.s32ProcessSourceId, pstMHALCMDQ)
                != MI_SUCCESS)
            {
                DBG_ERR(1297, " mi_rgn_Online failed.\n");
            }
            CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
            stRgnCtx.pTask = pstOutputTask;
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpProcess(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
            {
                DBG_ERR(1304, "mi_rgn_VpeProcess failed.\n");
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
            if (pstChnRes->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT4].stAttr.eWdmaType != E_MHAL_SCL_WDMA_TYPE_DISP
                && ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpOffline(&stRgnChnPort, E_MI_RGN_SRC_TYPE_SCL, s32RgnSclId, pstMHALCMDQ)
                != MI_SUCCESS)
            {
                DBG_ERR(1346, " mi_rgn_Offline failed.\n");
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
            DBG_ERR(1362, " mi_rgn_Offline failed.\n");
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
                    DBG_ERR(1409, " mi_rgn_NotifyFenceDone failed.\n");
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
            DBG_ERR(1431, " mi_rgn_NotifyFenceDone failed.\n");
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnSuspend(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32RgnSclId = 0;
    mi_rgn_ProcessSourceType_e eRgnSrcType = E_MI_RGN_SRC_TYPE_MAX;
    MI_U32 ChnId;
    MI_U32 i;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            MI_SCL_TRANS_SclSrcSelectToRgnSrcType(g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->eSrcSelect, &eRgnSrcType);
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpSuspend(eRgnSrcType, 0) != MI_SUCCESS)
            {
                DBG_ERR(1463, " mi_rgn_Suspend failed.\n");
            }
        }
    }
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
            {
                if (g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].eMhalDmaPortId < E_MHAL_SCL_PORT_MAX)
                {
                    MI_SCL_TRANS_MhalDmaPortToRgnSclId(
                        g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].eMhalDmaPortId, &s32RgnSclId);
                    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpSuspend(E_MI_RGN_SRC_TYPE_SCL, s32RgnSclId) != MI_SUCCESS)
                    {
                        DBG_ERR(1482, " mi_rgn_Suspend failed.\n");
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
    mi_rgn_ProcessSourceType_e eRgnSrcType = E_MI_RGN_SRC_TYPE_MAX;
    MI_U32 ChnId;
    MI_U32 i;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            MI_SCL_TRANS_SclSrcSelectToRgnSrcType(g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->eSrcSelect, &eRgnSrcType);
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpResume(eRgnSrcType, 0) != MI_SUCCESS)
            {
                DBG_ERR(1515, " mi_rgn_Resume failed.\n");
            }
        }
    }
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
            {
                if (g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].eMhalDmaPortId < E_MHAL_SCL_PORT_MAX)
                {
                    MI_SCL_TRANS_MhalDmaPortToRgnSclId(
                        g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[ChnId]->stOutputPortRes[i].eMhalDmaPortId, &s32RgnSclId);
                    if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpResume(E_MI_RGN_SRC_TYPE_SCL, s32RgnSclId) != MI_SUCCESS)
                    {
                        DBG_ERR(1534, " mi_rgn_Resume failed.\n");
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
    MHalSclDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstChnRes->stHalTopRes.eOutMode & (1 << (MI_U8)enPortId))
        {
            HAL_SCL_CHIP_SetPortClkEn(enPortId, TRUE, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
    }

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
        DBG_ERR(1573, " [%d][%d] mi_rgn_PassDeinit failed.\n", pstChnRes->devId, pstChnRes->chnId);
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
                DBG_ERR(1591, " [%d][%d] mi_rgn_PassDeinit failed.\n", pstChnRes->devId, pstChnRes->chnId);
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
        DBG_ERR(1618, "Get Rgn Window Manger Fail!\n");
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
        stChnPortParam.stOsdChnPort.stPoint.s32X = pstOsdInfo->u32X;
        stChnPortParam.stOsdChnPort.stPoint.s32Y = pstOsdInfo->u32Y;
        stChnPortParam.u32Layer = 0;
        stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode = (MI_RGN_AlphaMode_e)pstOsdInfo->stOsdAlphaAttr.eAlphaMode;
        if (pstOsdInfo->stOsdAlphaAttr.eAlphaMode == E_MI_SCL_DIRECT_BUF_OSD_PIXEL_ALPHA)
        {
            if (pstOsdBuf->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ARGB1555)
            {
                DBG_ERR(1657, "Alpha Mode: %d,not support pixel %d \n", pstOsdInfo->stOsdAlphaAttr.eAlphaMode, pstOsdBuf->ePixelFormat);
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
            DBG_ERR(1671, "Error Alpha Mode: %d\n", pstOsdInfo->stOsdAlphaAttr.eAlphaMode);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        stFrontBufInfo.phyAddr = pstOsdInfo->phyAddr;
        stFrontBufInfo.stSize.u32Width = pstOsdInfo->u32Width;
        stFrontBufInfo.stSize.u32Height = pstOsdInfo->u32Height;
        stFrontBufInfo.u32Stride = pstOsdInfo->u32Stride;
        MI_SCL_TRANS_SysPixelToRgnPixel(pstOsdBuf->ePixelFormat, &stFrontBufInfo.eFmt);
        DBG_INFO(1683, "OsdBufCnt %d, OsdBufNum %d, Pixel %d, ChnPort(%d,%d,%d,%d)\n", pstOsdBuf->u8OsdBufCnt, i, pstOsdBuf->ePixelFormat,
                 stRgnChnPort.eModId, stRgnChnPort.s32DevId, stRgnChnPort.s32ChnId, stRgnChnPort.s32PortId);
        DBG_INFO(1686, "ChnPortParam(show %d,stPoint[%d,%d],Layer %d,AlphaMode %d,Argb1555Alpha[%d,%d],AlphaAttr %d,)\n", stChnPortParam.bShow,
                 stChnPortParam.stOsdChnPort.stPoint.s32X, stChnPortParam.stOsdChnPort.stPoint.s32Y, stChnPortParam.u32Layer,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha,
                 stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha);
        DBG_INFO(1691, "FrontBufInfo(phyAddr 0x%llx,stSize [%d,%d],u32Stride %d, eFmt %d)\n", stFrontBufInfo.phyAddr, stFrontBufInfo.stSize.u32Width,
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
        DBG_ERR(1736, "Get Rgn Window Manger Fail!\n");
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

static void _MI_SCL_DRVCFG_SetProcessHandShakeCfg(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_U8 u8SclId, MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo,
                                                  MI_U16 u16FrameIdx)
{
    MI_SCL_IMPL_PlaneBuffInfo_t *pstPlaneBuffInfo = &pstOutputBuffInfo->stPlaneBuffInfo[0];
    MI_U32 u32YBufferSize = pstPlaneBuffInfo->phyAddr[1] - pstPlaneBuffInfo->phyAddr[0];
    MI_U32 u32UVBufferSize = pstPlaneBuffInfo->phyAddr[0] + pstOutputBuffInfo->u32BufSize - pstPlaneBuffInfo->phyAddr[1];
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MHalVideoBufferInfo_t *pVideoBufIno = &pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo;

    pVideoBufIno->u16FrameIdx = u16FrameIdx;
    pVideoBufIno->u16RingBufHeight = pstOutputBuffInfo->stBufferRect.u16Height;
    pVideoBufIno->u64PhyRingStartAddr[0] = pstPlaneBuffInfo->phyAddr[0];
    pVideoBufIno->u64PhyEndAddr[0] = pstPlaneBuffInfo->phyAddr[0] + u32YBufferSize;
    pVideoBufIno->u64PhyRingStartAddr[1] = pstPlaneBuffInfo->phyAddr[1];
    pVideoBufIno->u64PhyEndAddr[1] = pstPlaneBuffInfo->phyAddr[1] + u32UVBufferSize;
    pVideoBufIno->u16ChnIdx = pstChnRes->chnId;
    pVideoBufIno->u64HeaderBaseAddr[0] = pstOutputBuffInfo->phyFbcTableAddr[0];
    pVideoBufIno->u64HeaderBaseAddr[1] = pstOutputBuffInfo->phyFbcTableAddr[1];
    pVideoBufIno->u64HeaderBaseAddr[2] = 0;
    pVideoBufIno->u64HeaderSize[0] = pstOutputBuffInfo->u32FbcTableSize[0];
    pVideoBufIno->u64HeaderSize[1] = pstOutputBuffInfo->u32FbcTableSize[1];
    pVideoBufIno->u64HeaderSize[2] = 0;
    if (pstChnRes->astHalPipeRes[u8SclId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        pstModuleDbgAttr->au64PhyRingStartAddr[0] = pVideoBufIno->u64PhyRingStartAddr[0];
        pstModuleDbgAttr->au32RingBufSize[0] = u32YBufferSize;
        pstModuleDbgAttr->au32FrameSize[0] = pstPlaneBuffInfo->u32Stride[0] * pstOutputBuffInfo->stBufferRect.u16Height;
        pstModuleDbgAttr->au64PhyRingStartAddr[1] = pVideoBufIno->u64PhyRingStartAddr[1];
        pstModuleDbgAttr->au32RingBufSize[1] = u32UVBufferSize;
        pstModuleDbgAttr->au32FrameSize[1] = pstModuleDbgAttr->au32FrameSize[0] / 2;
        pstModuleDbgAttr->u8MultiringRunPort = u8SclId;
    }
}

MI_S32 MI_SCL_DRVCFG_OutputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
        MI_U8 u8SclId = pstOutputPortRes->eMhalDmaPortId;
        MI_U32 u32FrameIndex = 0;

        if (pstOutputTask->pastOutputPortBufInfo[portId] && !pstOutputTask->bRewindOutputPortBuf[portId])
        {
            MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo = &pstOutputPortRes->stOutputBufferInfo;

            pstChnRes->bUseDMA = TRUE;
            if (u8SclId >= E_MHAL_SCL_PORT_MAX)
            {
                MI_SYS_PROC_BugOn(1855);
            }
            HAL_SCL_PLATFORM_GetFrameIndex(pstChnRes->astHalPipeRes[u8SclId].stAttr.eWdmaType,
                                           pstOutputTask->pastOutputPortBufInfo[portId]->u32SequenceNumber, &u32FrameIndex);
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = TRUE;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16FrameIdx = u32FrameIndex;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16GlobalIdx =
                pstOutputTask->pastOutputPortBufInfo[portId]->u32GlobalSequenceNumber;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[2];
            if (pstOutputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME
                && pstOutputPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VENC)
            {
                MI_U16 u16RingHeight = 0;
                MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData;

                MI_SCL_DRVCFG_GetRealRingLineCnt(pstDevRes, pstFrameData, portId, pstOutputPortRes->stOutputSizeBufAlign.u16BufVAlignment, &u16RingHeight);
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufHeight = u16RingHeight;
                if (pstChnRes->astHalPipeRes[u8SclId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING
                    && HAL_SCL_PLATFORM_SupportRealtimeH26x())
                {
                    _MI_SCL_DRVCFG_SetProcessHandShakeCfg(pstChnRes, u8SclId, pstOutputBuffInfo, u32FrameIndex);
                }
            }
            else
            {
                if (pstChnRes->astHalPipeRes[u8SclId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI)
                {
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufStartLine = 0;
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufHeight = pstOutputBuffInfo->stBufferRect.u16Height;
                }
                _MI_SCL_DRVCFG_SetProcessHandShakeCfg(pstChnRes, u8SclId, pstOutputBuffInfo, u32FrameIndex);
            }
            {
                MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
                MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
                MI_U16 u16Hwfence = MI_SCL_DRVCFG_ReadFence(pstDevRes->pstCmdQInf);
                MI_U64 u64SclProcessTime;
                CamOsTimespec_t stTime1;

                CamOsGetMonotonicTime(&stTime1);
                u64SclProcessTime = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
                MI_SCL_DBG(1913, pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_RING,
                           "t:%llu Pro Dev%d, chn:%d,SFidx: 0x%x, Hfs: %d, Sfs: %d, Phy: 0x%llx Sz:0x%x\n", u64SclProcessTime,
                           pstChnRes->devId, pstChnRes->chnId, u32FrameIndex, u16Hwfence, pstOutputTask->u16TaskFence,
                           pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0], pstOutputBuffInfo->u32BufSize);
            }
        }
        else if (u8SclId < E_MHAL_SCL_PORT_MAX && !pstOutputPortRes->bEnable && pstChnRes->astHalPipeRes[u8SclId].stAttr.bCropEn == TRUE)
        {
            pstChnRes->astHalPipeRes[u8SclId].stAttr.bCropEn = FALSE;
            DBG_KMSG(1931, "Dev%d chn %d, PreCropConfig mhalport%d realcrop enable %d\n", pstChnRes->devId, pstOutputTask->u16ChnId, u8SclId,
                     pstChnRes->astHalPipeRes[u8SclId].stAttr.bCropEn);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_SetDevSquenceNumber(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_SendMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalSclMessageType_e eMsgType)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_WaitDone(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_DRVCFG_TsemDown();
    if (!pstChnRes->bBlockBase)
    {
        HAL_SCL_CHIP_WaitDone(pstChnRes);
    }
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

MI_U16 MI_SCL_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    if (cmdinf)
    {
        cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);
        DBG_INFO(2024, "pstCmdq %lu, fence %u\n", (unsigned long)cmdinf, u16Value);
    }

    return u16Value;
}

MI_S32 MI_SCL_DRVCFG_GetActiveBuff(MHalSclOutputBufferConfig_t *pstSclOutBuffConfig, MHalSclDmaPort_e enPortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_GetActiveBuf(pstSclOutBuffConfig, enPortId);
    MI_SCL_DRVCFG_TsemUp();

    return s32Ret;
}

static void _MI_SCL_DRVCFG_ResumeSwInitial(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 ChnId;
    MI_U16 u16PortId;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            pstDevRes->pstChnRes[ChnId]->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.bLdcFirstInit = TRUE;
        }
    }
    for (u16PortId = 0; u16PortId < E_MHAL_SCL_PORT_MAX; u16PortId++)
    {
        if (g_stSclModRes.au32FilterTblState[u16PortId] & MI_SCL_FILTER_TBL_USER)
        {
            g_stSclModRes.au32FilterTblState[u16PortId] |= MI_SCL_FILTER_TBL_REG_UPDATE | MI_SCL_FILTER_TBL_CHN_UPDATE;
        }
    }
    HAL_SCL_CHIP_ModuResParamCfg();
}

MI_BOOL MI_SCL_DRVCFG_Reset(void *pvCtx)
{
    MI_SCL_DRVCFG_TsemDown();
    MI_SCL_DRVCFG_ClearDvFifo(NULL, pvCtx);
    HAL_SCL_CHIP_SwReset(FALSE, pvCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_TsemUp();

    return TRUE;
}

MI_S32 MI_SCL_DRVCFG_ResetDev(MI_SCL_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 ChnId;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        CamOsRwsemDownWrite(pstDevRes->pstChnnRwMutex[ChnId]);
    }
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        pstChnRes = pstDevRes->pstChnRes[ChnId];
        if (pstChnRes)
        {
            if (pstChnRes->eSrcSelect != eSrcSelect)
            {
                MI_SCL_DRVCFG_Reset(pstChnRes);
                eSrcSelect = pstChnRes->eSrcSelect;
            }
            pstChnRes->u32ResetDropCnt = CamOsAtomicRead(&pstChnRes->stAtomTask);
        }
    }
    _MI_SCL_DRVCFG_ResumeSwInitial(pstDevRes);
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        CamOsRwsemUpWrite(pstDevRes->pstChnnRwMutex[ChnId]);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_DRVCFG_SetMultiringStatus(MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalSclDmaPort_e enPortId)
{
    MI_SCL_IMPL_PipeAttr_t *pstPortAttr = &pstChnRes->astHalPipeRes[enPortId].stAttr;
    MHalVideoBufferInfo_t *pstBufInfo = &pstChnRes->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo;

    if (pstPortAttr->eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        if (gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastPhyAddr != pstBufInfo->u64PhyAddr[0]
            || gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastEndPhyAddr != pstBufInfo->u64PhyEndAddr[0])
        {
            gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[enPortId] = TRUE;
            gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastPhyAddr = pstBufInfo->u64PhyAddr[0];
            gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastEndPhyAddr = pstBufInfo->u64PhyEndAddr[0];
        }
    }
    else if (!gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[enPortId])
    {
        gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[enPortId] = TRUE;
        gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastPhyAddr = 0;
        gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastEndPhyAddr = 0;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_Process(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bRegFlip)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
    MHalSclDmaPort_e enPort;
    MI_U16 u16OutPortCnt = MI_SCL_OUTPUT_PORT_MAX_NUM;
    MHalSclDdaHvspConfig_t *pstSize;
    MI_BOOL abNeedUpdate[MI_SCL_OUTPUT_PORT_MAX_NUM] = {0};
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr;

    MI_SCL_DRVCFG_TsemDown();
    if (pstChnRes->stPtsInfo[pstChnRes->stHalTopRes.eHalInMode].bEnable && HAL_SCL_PLATFORM_SupportPtsFifo())
    {
        HAL_SCL_CHIP_CmdqWriteDelay(pstChnRes, 500);
        HAL_SCL_CHIP_PtsSetSrc(pstChnRes, FALSE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        HAL_SCL_CHIP_PtsSetFrameId(pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    for (enPort = E_MHAL_SCL_OUTPUT_PORT0; enPort < E_MHAL_SCL_PORT_MAX; enPort++)
    {
        if (pstChnRes->stHalTopRes.eOutMode & (1 << (MI_U8)enPort))
        {
            if (pstChnRes->astHalPipeRes[enPort].bChange)
            {
                MI_SCL_TRANS_GetPlaneNum(pstChnRes->astHalPipeRes[enPort].stAttr.eFormat, pstChnRes->astHalPipeRes[enPort].stAttr.eCompress,
                                         &pstChnRes->astHalPipeRes[enPort].u16Plane);
                CamOsMemset(&pstChnRes->astBlockCfg[enPort], 0, sizeof(pstChnRes->astBlockCfg[enPort]));
                MI_SCL_DRVGETCFG_GetDdaCfg(enPort, pstChnRes);
                MI_SCL_DRVGETCFG_GetHvspCfg(enPort, pstChnRes);
                HAL_SCL_CHIP_MirFlip(enPort, pstChnRes);
                HAL_SCL_CHIP_Dma(enPort, pstChnRes);
                HAL_SCL_CHIP_Size(enPort, pstChnRes);
                pstSize = &pstChnRes->astHalPipeRes[enPort].stDdaHvspCfg;
                if (bRegFlip == TRUE && enPort < E_MHAL_SCL_OUTPUT_PORT3
                    && (pstModRes->au32FilterTblState[enPort] & MI_SCL_FILTER_TBL_REG_UPDATE)
                    && ((!pstSize->bHvspVFixedTblEn && pstSize->bHvspVBicubicEn == TRUE)
                        || (!pstSize->bHvspHFixedTblEn && pstSize->bHvspHBicubicEn == TRUE)))
                {
                    abNeedUpdate[enPort] = TRUE;
                }
                pstChnRes->astHalPipeRes[enPort].bChange = FALSE;
            }
            if (enPort < E_MHAL_SCL_OUTPUT_PORT3)
            {
                MI_U16 u16TaskFence = pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u16TaskFence & 0xFF;

                HAL_SCL_CHIP_DvFifoWrite(u16TaskFence, enPort, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            }
            MI_SCL_DRVGETCFG_GetBufCfg(enPort, pstChnRes);
        }
    }
    for (enPort = E_MHAL_SCL_OUTPUT_PORT0; enPort < E_MHAL_SCL_OUTPUT_PORT8; enPort++)
    {
        if (pstChnRes->pstSclOutBuffConfig->stCfg[enPort].bEn && HAL_SCL_PLATFORM_SupportOutputRing(enPort))
        {
            _MI_SCL_DRVCFG_SetMultiringStatus(pstChnRes, enPort);
        }
    }
    HAL_SCL_CHIP_Process(pstChnRes, bRegFlip);
    for (enPort = E_MHAL_SCL_OUTPUT_PORT0; enPort < u16OutPortCnt; enPort++)
    {
        if (abNeedUpdate[enPort] == TRUE)
        {
            abNeedUpdate[enPort] = FALSE;
            pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[enPort];
            if (pstHWSclDbgAttr->abTableEn[pstModRes->u8UpdateTableId] == TRUE)
            {
                HAL_SCL_CHIP_UpdateHvspSramTbl(pstChnRes, enPort, pstModRes->u8UpdateTableId, enPort + E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0);
                DBG_KMSG(2320, "dev%d chn %d, port %d, update FilterTbl 0x%x\n", pstChnRes->devId, pstChnRes->chnId, enPort,
                         pstModRes->au32FilterTblState[enPort]);
            }
            pstModRes->au32FilterTblState[enPort] &= ~MI_SCL_FILTER_TBL_REG_UPDATE;
        }
    }
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_SetTrigger(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_SetTrigger(pstChnRes);
    MI_SCL_DRVCFG_TsemUp();

    return MI_SUCCESS;
}

MHalSclIrqStatus_e MI_SCL_DRVCFG_CheckIrq(MHalSclIrq_t *pCfg)
{
    MHalSclIrqStatus_e eIrqStat = E_MHAL_SCL_IRQ_NONE;
    MI_U64 u64Time;
    HAL_SCL_COMMON_InModeType_e enHalInMode = MI_SCL_GET_HAL_INMODE(pCfg->enInputMode, pCfg->enInputDevNum);
    MI_SCL_IMPL_IrqType_e enIrqType;
    MI_U64 u64Bit = 0;
    MI_U64 u64ClrBit = 0;
    MI_U64 u64Flag;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP || enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF || enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u64Time = HAL_SCL_UTILITY_GetTimeStamp();
        u64Flag = HAL_SCL_IRQ_GetFlag(enHalInMode);
        for (enIrqType = E_MI_SCL_IMPL_IRQ_VSYNC; enIrqType < E_MI_SCL_IMPL_IRQ_MAX; enIrqType++)
        {
            if (HAL_SCL_IRQ_GetIrqBit(enIrqType, enHalInMode, &u64Bit) && (g_stSclModRes.astIrqInfo[enHalInMode].u64CheckBit & u64Flag & u64Bit))
            {
                u64ClrBit |= g_stSclModRes.astIrqInfo[enHalInMode].u64CheckBit & u64Flag;
                eIrqStat |= enIrqType == E_MI_SCL_IMPL_IRQ_VSYNC          ? E_MHAL_SCL_IRQ_VSYNC
                            : enIrqType == E_MI_SCL_IMPL_IRQ_DONE         ? E_MHAL_SCL_IRQ_FRAMEDONE
                            : enIrqType == E_MI_SCL_IMPL_IRQ_CRC_FAIL     ? E_MHAL_SCL_IRQ_CRC_FAIL
                            : enIrqType == E_MI_SCL_IMPL_IRQ_DOUBLE_VSYNC ? E_MHAL_SCL_IRQ_DOUBLE_VSYNC
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_0  ? E_MHAL_SCL_IRQ_MATCHLINE_0
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_1  ? E_MHAL_SCL_IRQ_MATCHLINE_1
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_2  ? E_MHAL_SCL_IRQ_MATCHLINE_2
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_3  ? E_MHAL_SCL_IRQ_MATCHLINE_3
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_4  ? E_MHAL_SCL_IRQ_MATCHLINE_4
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_5  ? E_MHAL_SCL_IRQ_MATCHLINE_5
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_6  ? E_MHAL_SCL_IRQ_MATCHLINE_6
                            : enIrqType == E_MI_SCL_IMPL_IRQ_MATCHLINE_7  ? E_MHAL_SCL_IRQ_MATCHLINE_7
                                                                          : E_MHAL_SCL_IRQ_MATCHLINE_8;
                g_stSclModRes.astIrqInfo[enHalInMode].stIrqSt.u16IrqCnt[enIrqType]++;
                if (enIrqType == E_MI_SCL_IMPL_IRQ_VSYNC)
                {
                    g_stSclModRes.astIrqInfo[enHalInMode].stIrqSt.u64VsyncTime = u64Time;
                }
                else if (enIrqType == E_MI_SCL_IMPL_IRQ_DONE)
                {
                    _MI_SCL_DRVCFG_CalcVsyncDiffDoneTime(&g_stSclModRes.astIrqInfo[enHalInMode].stIrqSt, u64Time);
                }
            }
        }
        HAL_SCL_CHIP_SetFclkGate(FALSE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_IRQ_SetIrqClear(enHalInMode, u64ClrBit);
        HAL_SCL_CHIP_SetFclkGate(TRUE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }

    return eIrqStat;
}

MI_BOOL MI_SCL_DRVCFG_PatgenConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, const MHalSclPatgenConfig_t *pPtgenCfg)
{
    MI_SCL_DRVCFG_TsemDown();
    if (pstChnRes->stHalTopRes.stPatCfg.bEnable != pPtgenCfg->bEnable)
    {
        pstChnRes->stHalTopRes.bPatChange = TRUE;
    }
    CamOsMemcpy(&pstChnRes->stHalTopRes.stPatCfg, pPtgenCfg, sizeof(MHalSclPatgenConfig_t));
    if (!pstChnRes->stHalTopRes.stPatCfg.stSize.u16Width || !pstChnRes->stHalTopRes.stPatCfg.stSize.u16Height)
    {
        CamOsMemcpy(&pstChnRes->stHalTopRes.stPatCfg.stSize, &pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize,
                    sizeof(MI_SYS_WindowSize_t));
    }
    HAL_SCL_CHIP_SetPatGen(pstChnRes, &pstChnRes->stHalTopRes.stPatCfg);
    MI_SCL_DRVCFG_TsemUp();

    return TRUE;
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
            for (i = 0; i < E_MI_SCL_SRC_FROM_MAX; i++)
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

MI_BOOL MI_SCL_DRVCFG_Resume(MI_SCL_IMPL_ModuleRes_t *pstModRes, MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 u32BindCnt;

    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_McgEnCltr(FALSE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    if (pstModRes->u32DevCreateCnt == 0)
    {
        HAL_SCL_IRQ_Init();
        _MI_SCL_DRVCFG_SetDevIrqEn(TRUE);
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1, TRUE);
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
        HAL_SCL_CHIP_HwInit();
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
    }
    MI_SCL_DRVCFG_ClearDvFifo(pstDevRes, NULL);
    _MI_SCL_DRVCFG_ResumeSwInitial(pstDevRes);
    for (u32BindCnt = 0; u32BindCnt < pstDevRes->u32BindMringH26x; u32BindCnt++)
    {
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
    }
    HAL_SCL_CHIP_McgEnCltr(TRUE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    if (pstModRes->u32DevCreateCnt == 0 && pstModRes->u32BindHwAutoSyncLdc)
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

MI_S32 MI_SCL_DRVCFG_PtsEnable(MI_SCL_IMPL_ChnRes_t *pstChnRes, const MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SCL_DRVCFG_TsemDown();
    if (!HAL_SCL_PLATFORM_SupportPtsFifo() && !HAL_SCL_PLATFORM_SupportVencEntryPts())
    {
        goto EXIT;
    }
    if (!pstChnRes)
    {
        s32Ret = MI_ERR_SCL_NULL_PTR;
        goto EXIT;
    }
    if (bEnable)
    {
        HAL_SCL_CHIP_PtsEn(pstChnRes, TRUE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        pstChnRes->stPtsInfo[pstChnRes->stHalTopRes.eHalInMode].bEnable = TRUE;
    }
    else
    {
        HAL_SCL_CHIP_PtsEn(pstChnRes, FALSE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_CHIP_PtsClr(pstChnRes, TRUE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_CHIP_PtsClr(pstChnRes, FALSE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        pstChnRes->stPtsInfo[pstChnRes->stHalTopRes.eHalInMode].bEnable = FALSE;
    }

EXIT:
    MI_SCL_DRVCFG_TsemUp();
    DBG_KMSG(2783, "En [%d]\n", bEnable);

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_GetPtsInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_PtsType_e ePtsType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CurrentPtsCnt;
    MI_U32 u32ItemPtsCnt;
    MI_U8 u8FrameId;
    MI_U64 u64SclCheckInTime;
    MI_U64 u64DiffTime;
    MI_U64 u64DiffConter;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    MI_SCL_IMPL_PtsFifo_t *pstPtsFifo = &pstDevRes->stPtsFifo;
    int i;
    int cnt = 100;

    {
        CamOsTimespec_t stTime1;

        CamOsGetMonotonicTime(&stTime1);
        u64SclCheckInTime = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    }
    MI_SCL_DRVCFG_TsemDown();
    if (!pstChnRes->stPtsInfo[pstChnRes->stHalTopRes.eHalInMode].bEnable)
    {
        s32Ret = MI_ERR_SCL_NOTREADY;
        goto EXIT;
    }
    if (ePtsType == E_MI_SCL_PTS_SOURCE && HAL_SCL_PLATFORM_SupportPtsFifo())
    {
        {
            CamOsTimespec_t stTime1;

            CamOsGetMonotonicTime(&stTime1);
            u64SclCheckInTime = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
        }
        HAL_SCL_CHIP_PtsSetSrc(pstChnRes, TRUE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        u32CurrentPtsCnt = HAL_SCL_CHIP_PtsGetCnt();
        HAL_SCL_CHIP_PtsSetSrc(pstChnRes, FALSE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        while (HAL_SCL_CHIP_PtsFifoEmpty() != TRUE)
        {
            u32ItemPtsCnt = HAL_SCL_CHIP_PtsGetCnt();
            u8FrameId = HAL_SCL_CHIP_PtsGetFrameId();
            HAL_SCL_CHIP_PtsPop(pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            MI_SCL_DBG(2832, pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_PTS, "hw read fenceid %d, pts %d \n", u8FrameId, u32ItemPtsCnt);
            for (i = 0; i < 4; i++)
            {
                if (pstPtsFifo->stPts[i].u32Pts == 0)
                {
                    pstPtsFifo->stPts[i].u32Pts = u32ItemPtsCnt;
                    pstPtsFifo->stPts[i].u8Fenceid = u8FrameId;
                    MI_SCL_DBG(2842, pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_PTS, "fenceid %d, pts %d add to list node %d\n", u8FrameId,
                               u32ItemPtsCnt, i);
                    break;
                }
            }
            if (i == 4)
            {
                MI_SCL_DBG(2850, pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_PTS, "pts fifo sw list is full\n");
            }
            cnt--;
            if (cnt == 0)
            {
                MI_SCL_DBG(2855, pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_PTS, "over flow!\n");
                break;
            }
        }
        for (i = 0; i < 4; i++)
        {
            if ((MI_U8)pstInputTask->u16TaskFence == pstPtsFifo->stPts[i].u8Fenceid)
            {
                u32ItemPtsCnt = pstPtsFifo->stPts[i].u32Pts;
                MI_SCL_DBG(2865, pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_PTS, "fenceid %d,pts %d pop from list node%d\n",
                           pstPtsFifo->stPts[i].u8Fenceid, u32ItemPtsCnt, i);
                pstPtsFifo->stPts[i].u32Pts = 0;
                u64DiffConter = u32CurrentPtsCnt > u32ItemPtsCnt ? u32CurrentPtsCnt - u32ItemPtsCnt : 0xFFFFFFFF - u32ItemPtsCnt + u32CurrentPtsCnt;
                u64DiffTime = u64DiffConter * 256 * 1000000 / 12000000;
                MI_SCL_DBG(2874, pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_PTS,
                           " current count %d,diff conter: %llu, curTime: %llu, difftime: %llu, doneftime: %llu\n", u32CurrentPtsCnt,
                           u64DiffConter, u64SclCheckInTime, u64DiffTime, u64SclCheckInTime - u64DiffTime);
                break;
            }
        }
        if (i == 4)
        {
            DBG_KMSG(2884, " fence %d,lost pts, may happen overflow\n", (MI_U8)pstInputTask->u16TaskFence);
        }
    }
    else if ((ePtsType == E_MI_SCL_PTS_VENC0_ENTRY || ePtsType == E_MI_SCL_PTS_VENC1_ENTRY) && HAL_SCL_PLATFORM_SupportVencEntryPts())
    {
        MI_U8 u8EntryId;
        MI_U8 u8PtsId;

        for (u8EntryId = 0; u8EntryId < 4; u8EntryId++)
        {
            for (u8PtsId = 0; u8PtsId < 3; u8PtsId++)
            {
                {
                    CamOsTimespec_t stTime1;

                    CamOsGetMonotonicTime(&stTime1);
                    u64SclCheckInTime = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
                }
                HAL_SCL_CHIP_PtsSetSrc(pstChnRes, TRUE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
                u32CurrentPtsCnt = HAL_SCL_CHIP_PtsGetCnt();
                HAL_SCL_CHIP_PtsSetVencSrc(pstChnRes, u8EntryId * 4 + u8PtsId, ePtsType, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
                u32ItemPtsCnt = HAL_SCL_CHIP_PtsGetCnt();
                u64DiffConter = u32CurrentPtsCnt > u32ItemPtsCnt ? u32CurrentPtsCnt - u32ItemPtsCnt : 0xFFFFFFFF - u32ItemPtsCnt + u32CurrentPtsCnt;
                u64DiffTime = u64DiffConter * 256 * 1000000 / 12000000;
                DBG_KMSG(2915, "venc%d, entryId: %d, ptsid:%d, diff conter: %llu, curTime: %llu, difftime: %llu, ptstime: %llu\n",
                         ePtsType == E_MI_SCL_PTS_VENC0_ENTRY ? 0 : 1, u8EntryId, u8PtsId, u64DiffConter, u64SclCheckInTime, u64DiffTime,
                         u64SclCheckInTime - u64DiffTime);
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

EXIT:
    MI_SCL_DRVCFG_TsemUp();

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_UpdateAndKickOffPriCmdq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_U16 u16TaskFence)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChnInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes->stHalTopRes.u32TblCnt = 0;
    pstChnRes->stHalTopRes.pvInquireTbl = CamOsMemAlloc(MI_SCL_INQUIRE_TBL_SIZE);
    if (!pstChnRes->stHalTopRes.pvInquireTbl)
    {
        DBG_ERR(2961, "alloc %d fail\n", MI_SCL_INQUIRE_TBL_SIZE);
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstChnRes->stHalTopRes.pvInquireTbl, 0, MI_SCL_INQUIRE_TBL_SIZE);
    pstChnRes->stHalTopRes.bHvsp1Swap = TRUE;
    pstChnRes->stHalTopRes.bSCL2DIPWdma = FALSE;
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
    HAL_SCL_CHIP_McgEnCltr(FALSE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_Init();
    HAL_SCL_IRQ_Init();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1, TRUE);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
    HAL_SCL_CHIP_HwInit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
    MI_SCL_DRVCFG_ClearDvFifo(NULL, NULL);
    HAL_SCL_CHIP_McgEnCltr(TRUE, E_MHAL_SCL_PORT_MAX, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_CHIP_BindMuxInit(NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    {
        MHalSclDmaPort_e enPortId;
        MI_U8 u8TblId;
        MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
        MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr;

        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
        {
            pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[enPortId];
            HAL_SCL_CHIP_SetPortClkEn(enPortId, TRUE, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            for (u8TblId = 0; u8TblId < MI_SCL_FILTER_TABLE_NUM; u8TblId++)
            {
                if (pstHWSclDbgAttr->abTableEn[u8TblId] == TRUE)
                {
                    HAL_SCL_CHIP_UpdateHvspSramTbl(NULL, enPortId, u8TblId, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
                }
            }
            if (pstModRes->au32FilterTblState[enPortId] & MI_SCL_FILTER_TBL_REG_UPDATE)
            {
                pstModRes->au32FilterTblState[enPortId] &= ~MI_SCL_FILTER_TBL_REG_UPDATE;
            }
        }
        pstModRes->u8UpdateTableId = 0xFF;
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
    HAL_SCL_CHIP_PtsDeInit(NULL);
    CamOsMemset(g_stSclModRes.astIrqInfo, 0, sizeof(g_stSclModRes.astIrqInfo));

    return MI_SUCCESS;
}

static void _MI_SCL_DRVCFG_ClkDescriptDeInit(void)
{
    MI_SCL_IMPL_ClkType_e eClkType;
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;

    for (eClkType = E_MI_SCL_IMPL_CLKTYPE_FCLK1; eClkType < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM; eClkType++)
    {
        MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript = &pstSclPlatformAttr->stSclClkDescript[eClkType];

        if (pstSclClkDescript->pSclClkHandle)
        {
            drv_clk_put(pstSclClkDescript->pSclClkHandle);
            pstSclClkDescript->pSclClkHandle = NULL;
        }
    }
}

static MI_U8 _MI_SCL_DRVCFG_AllocPlatformAttr(void)
{
    MI_U8 u8Ret = 0;
    MI_SCL_IMPL_ClkType_e eClkType;
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr;

    if (g_stSclModRes.pstSclPlatformAttr)
    {
        return u8Ret;
    }
    pstSclPlatformAttr = CamOsMemAlloc(sizeof(MI_SCL_IMPL_PlatformAttr_t));
    g_stSclModRes.pstSclPlatformAttr = pstSclPlatformAttr;
    if (!pstSclPlatformAttr)
    {
        DBG_ERR(3076, "alloc %d fail\n", (MI_U32)sizeof(MI_SCL_IMPL_PlatformAttr_t));
        u8Ret = 1;
        goto EXIT;
    }
    CamOsMemset(pstSclPlatformAttr, 0, sizeof(MI_SCL_IMPL_PlatformAttr_t));
    pstSclPlatformAttr->pDevNodeHandle = HAL_SCL_MODULE_GetDevNodeHandle();
    if (!pstSclPlatformAttr->pDevNodeHandle)
    {
        DBG_ERR(3087, "Get device node fail\n");
        u8Ret = 1;
        goto EXIT;
    }
    for (eClkType = E_MI_SCL_IMPL_CLKTYPE_FCLK1; eClkType < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM; eClkType++)
    {
        if (HAL_SCL_PLATFORM_SupportClk(eClkType) == TRUE)
        {
            MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript = &pstSclPlatformAttr->stSclClkDescript[eClkType];

            pstSclClkDescript->pSclClkHandle = drv_clk_get(pstSclPlatformAttr->pDevNodeHandle, eClkType);
            if (!pstSclClkDescript->pSclClkHandle)
            {
                DBG_ERR(3104, "Get Clk Handle fail\n");
                u8Ret = 1;
                goto EXIT;
            }
        }
    }

    return u8Ret;

EXIT:
    if (g_stSclModRes.pstSclPlatformAttr)
    {
        _MI_SCL_DRVCFG_ClkDescriptDeInit();
        CamOsMemRelease(g_stSclModRes.pstSclPlatformAttr);
        g_stSclModRes.pstSclPlatformAttr = NULL;
    }

    return u8Ret;
}

static void _MI_SCL_DRVCFG_ReleasePlatformAttr(void)
{
    CamOsMemRelease(g_stSclModRes.pstSclPlatformAttr);
    g_stSclModRes.pstSclPlatformAttr = NULL;
}

static void _MI_SCL_DRVCFG_IrqCfgInit(void)
{
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;

    HAL_SCL_MODULE_MatchIrqID(pstSclPlatformAttr->pDevNodeHandle, pstSclPlatformAttr->au32SclIrqId);
}

static void _MI_SCL_DRVCFG_IrqCfgDeInit(void)
{
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;

    CamOsMemset(pstSclPlatformAttr->au32SclIrqId, 0, sizeof(pstSclPlatformAttr->au32SclIrqId));
}

static void _MI_SCL_DRVCFG_ClkDescriptInit(void)
{
    MI_U32 u32ClkId;
    MI_SCL_IMPL_ClkType_e eClkType;
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    for (eClkType = E_MI_SCL_IMPL_CLKTYPE_FCLK1; eClkType < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM; eClkType++)
    {
        MI_U32 u32DefaultClkID = eClkType == E_MI_SCL_IMPL_CLKTYPE_DIP ? 0xFF : 0;
        MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript = &pstSclPlatformAttr->stSclClkDescript[eClkType];
        MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg = &pstSclClkDescript->stSclClkCfg;

        if (HAL_SCL_PLATFORM_SupportClk(eClkType) == TRUE)
        {
            pstSclClkDescript->u32MaxClkIdx = drv_clk_get_num_parents(pstSclClkDescript->pSclClkHandle);
            if (pstSclClkDescript->u32MaxClkIdx > 8)
            {
                DBG_ERR(3161, "eClkType %d MaxClkIdx %d, over range %d\n", eClkType, pstSclClkDescript->u32MaxClkIdx, 8);
                pstSclClkDescript->u32MaxClkIdx = 8;
            }
            for (u32ClkId = 0; u32ClkId < pstSclClkDescript->u32MaxClkIdx; u32ClkId++)
            {
                void *pClkparent = drv_clk_get_parent_by_index(pstSclClkDescript->pSclClkHandle, u32ClkId);

                if (!pClkparent)
                {
                    DBG_ERR(3171, "pClkHandle NULL pointer! Set max to [%d]\n", u32ClkId);
                    pstSclClkDescript->u32MaxClkIdx = u32ClkId;
                    break;
                }
                pstSclClkDescript->au32ClkRateHz[u32ClkId] = drv_clk_get_rate(pClkparent);
            }
            if (eClkType == E_MI_SCL_IMPL_CLKTYPE_FCLK1)
            {
                MI_S32 s32ODClkID = drv_clk_get_od_shift(pstSclClkDescript->pSclClkHandle);

                if (s32ODClkID < 0 || s32ODClkID >= pstSclClkDescript->u32MaxClkIdx)
                {
                    DBG_WRN(3185, "eClkType %d ,get_od_shift fail \n", eClkType);
                }
                else
                {
                    drv_clk_set_max_rate(pstSclClkDescript->pSclClkHandle, pstSclClkDescript->au32ClkRateHz[s32ODClkID]);
                }
            }
            pstSclClkCfg->u32CurClkRateHz = pstSclClkDescript->au32ClkRateHz[u32DefaultClkID];
            pstSclClkDescript->u32CurClkSourceRateHz = pstSclClkCfg->u32CurClkRateHz;
        }
    }
    if (pstModuleDbgAttr->stFclk1Cfg.u32CurClkRateHz)
    {
        MI_SCL_DRVCFG_SetClkCfg(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &pstModuleDbgAttr->stFclk1Cfg);
    }
}

MI_U8 MI_SCL_DRVCFG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstSclClkDescript)
{
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;

    *ppstSclClkDescript = pstSclPlatformAttr && eClkType < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM ? &pstSclPlatformAttr->stSclClkDescript[eClkType] : NULL;

    return 0;
}

MI_U32 MI_SCL_DRVCFG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg)
{
    MI_U32 u32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript = NULL;
    void *pClkparent;

    if (HAL_SCL_PLATFORM_SupportClk(eClkType) != TRUE)
    {
        DBG_ERR(3237, "no support clk type %d \n", eClkType);
        u32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    MI_SCL_DRVCFG_GetClkDescript(eClkType, &pstSclClkDescript);
    if (!pstSclClkDescript)
    {
        u32Ret = MI_ERR_SCL_NOTREADY;
        goto EXIT;
    }
    if (pstSclClkDescript->bEn == TRUE)
    {
        DBG_WRN(3246, "ClkType %d,is running ,set rate need Idle\n", eClkType);
        u32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (drv_clk_set_rate(pstSclClkDescript->pSclClkHandle, pstSclClkCfg->u32CurClkRateHz))
    {
        DBG_ERR(3253, "ClkType %d,set rate %u fail,cur rate %d\n", eClkType, pstSclClkCfg->u32CurClkRateHz,
                pstSclClkDescript->stSclClkCfg.u32CurClkRateHz);
        u32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    pClkparent = drv_clk_get_parent(pstSclClkDescript->pSclClkHandle);
    pstSclClkDescript->u32CurClkSourceRateHz = drv_clk_get_rate(pClkparent);
    if (pstSclClkCfg->u32CurClkRateHz != pstSclClkDescript->u32CurClkSourceRateHz)
    {
        if (HAL_SCL_PLATFORM_SupportDfsClk())
        {
            drv_clk_get_dfs_config(pstSclClkDescript->pSclClkHandle, &pstSclClkDescript->u8ExtClkNumerator, &pstSclClkDescript->u8ExtClkDenominator);
        }
        else
        {
            DBG_WRN(3267, "Clk %u not support Dfs, self-adaption clk %u\n", pstSclClkCfg->u32CurClkRateHz, pstSclClkDescript->u32CurClkSourceRateHz);
            pstSclClkCfg->u32CurClkRateHz = pstSclClkDescript->u32CurClkSourceRateHz;
        }
    }
    DBG_INFO(3279, "type %d dest %u = %u * %u / %u \n", eClkType, pstSclClkCfg->u32CurClkRateHz, pstSclClkDescript->u32CurClkSourceRateHz,
             pstSclClkDescript->u8ExtClkNumerator, pstSclClkDescript->u8ExtClkDenominator);
    pstSclClkDescript->stSclClkCfg.u32CurClkRateHz = pstSclClkCfg->u32CurClkRateHz;

EXIT:
    return u32Ret;
}

void MI_SCL_DRVCFG_ClkSetEnable(MI_SCL_IMPL_ClkType_e eClkType, MI_BOOL bEn)
{
    MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript = NULL;

    MI_SCL_DRVCFG_GetClkDescript(eClkType, &pstSclClkDescript);
    if (!pstSclClkDescript || HAL_SCL_PLATFORM_SupportClk(eClkType) != TRUE)
    {
        DBG_KMSG(3297, "no support clk type %d \n", eClkType);
        return;
    }
    if (bEn)
    {
        if (eClkType != E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF)
        {
            MI_SCL_DRVCFG_SetClkCfg(eClkType, &pstSclClkDescript->stSclClkCfg);
        }
        drv_clk_prepare_enable(pstSclClkDescript->pSclClkHandle);
    }
    else
    {
        drv_clk_disable_unprepare(pstSclClkDescript->pSclClkHandle);
    }
    pstSclClkDescript->bEn = bEn;
    DBG_INFO(3318, "eClkType %d,CurClk %u,bEn %d\n", eClkType, pstSclClkDescript->stSclClkCfg.u32CurClkRateHz, bEn);
}

void MI_SCL_DRVCFG_PlatformInit(void)
{
    if (_MI_SCL_DRVCFG_AllocPlatformAttr())
    {
        return;
    }
    _MI_SCL_DRVCFG_IrqCfgInit();
    _MI_SCL_DRVCFG_ClkDescriptInit();
}

void MI_SCL_DRVCFG_PlatformDeInit(void)
{
    MI_SCL_IMPL_PlatformAttr_t *pstSclPlatformAttr = g_stSclModRes.pstSclPlatformAttr;

    if (pstSclPlatformAttr)
    {
        _MI_SCL_DRVCFG_ClkDescriptDeInit();
        _MI_SCL_DRVCFG_IrqCfgDeInit();
        _MI_SCL_DRVCFG_ReleasePlatformAttr();
    }
}

void MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(MI_BOOL bEn)
{
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_SetFclkGate(!bEn, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_TsemUp();
}

MI_U32 MI_SCL_DRVCFG_GetDvFifoFence(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_U16 *pu16DvFence)
{
    MI_U32 u32Ret = MI_ERR_SCL_BUF_EMPTY;
    MI_U16 u16GetDvFence = 0xFFFF;
    MHalSclDmaPort_e enPort;

    MI_SCL_DRVCFG_TsemDown();
    for (enPort = E_MHAL_SCL_OUTPUT_PORT0; enPort < E_MHAL_SCL_PORT_MAX; enPort++)
    {
        MI_U16 u16CurDvFence;
        MI_BOOL bIsBindOutputPort = (pstChnRes->stHalTopRes.eOutMode & (1 << (MI_U8)enPort)) ? TRUE : FALSE;

        if (bIsBindOutputPort && enPort < E_MHAL_SCL_OUTPUT_PORT3 && HAL_SCL_CHIP_DvFifoEmpty(enPort) != TRUE)
        {
            u16CurDvFence = HAL_SCL_CHIP_DvFifoRead(enPort);
            if (u16GetDvFence == 0xFFFF || u16CurDvFence == u16GetDvFence)
            {
                HAL_SCL_CHIP_DvFifoPop(enPort);
                u16GetDvFence = u16CurDvFence;
                u32Ret = MI_SUCCESS;
            }
        }
    }
    MI_SCL_DRVCFG_TsemUp();
    if (u32Ret == MI_SUCCESS)
    {
        *pu16DvFence = u16GetDvFence;
    }

    return u32Ret;
}

void MI_SCL_DRVCFG_ClearDvFifo(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U8 u8SclId;

    for (u8SclId = 0; u8SclId < 3; u8SclId++)
    {
        MI_SCL_HWSclId_e eHwSclId = 1 << u8SclId;
        MHalSclDmaPort_e enPortId = E_MHAL_SCL_PORT_MAX;

        if ((!pstChnRes || (pstChnRes->u32NeedUseHWOutPortMask & eHwSclId))
            && (!pstDevRes || (pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & eHwSclId)))
        {
            MI_SCL_TRANS_MISclIdToMhalDmaPort(eHwSclId, &enPortId);
            if (enPortId >= E_MHAL_SCL_OUTPUT_PORT3)
            {
                DBG_ERR(3412, "mhal port %d over range %d\n", enPortId, E_MHAL_SCL_OUTPUT_PORT3);
            }
            else
            {
                HAL_SCL_CHIP_DvFifoClear(enPortId, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            }
        }
    }
}

void MI_SCL_DRVCFG_SplitString(MI_U8 *pStr, MI_SCL_IMPL_StringCfg_t *pstStrCfg, MI_U32 u32SafeSize)
{
    MI_U8 au8Del[2] = " ";
    MI_U8 *pCur = pStr;
    MI_U8 *pToken;
    MI_U32 u32Cnt = 0;

    while (pCur && CamOsStrlen((char *)pCur) && u32Cnt != u32SafeSize)
    {
        pToken = (MI_U8 *)CamOsStrsep((char **)&pCur, (char *)au8Del);
        pstStrCfg->argv[u32Cnt] = pToken;
        u32Cnt++;
    }
    pstStrCfg->argc = u32Cnt;
}

static CamFsRet_e _MI_SCL_DRVCFG_OpenFile(MI_U8 *pu8Path, MI_U32 u32Flag, MI_U32 u32Mode, CamFsFd *pfp)
{
    CamFsRet_e bRet = CamFsOpen(pfp, (char *)pu8Path, u32Flag, u32Mode);

    if (bRet != CAM_FS_OK)
    {
        DBG_ERR(3442, "Fail : %s\n", pu8Path);
    }

    return bRet;
}

static CamFsRet_e _MI_SCL_DRVCFG_CloseFile(CamFsFd fp)
{
    CamFsRet_e bRet = CamFsClose(fp);

    if (bRet != CAM_FS_OK)
    {
        DBG_ERR(3453, "FsClose Fail\n");
    }

    return bRet;
}

static CamFsRet_e _MI_SCL_DRVCFG_ReadFile(CamFsFd fp, MI_U8 *buf, MI_U32 u32ReadLen)
{
    MI_S32 s32RetLen = CamFsRead(fp, buf, u32ReadLen);
    CamFsRet_e bRet = CAM_FS_OK;

    if (s32RetLen != u32ReadLen)
    {
        DBG_ERR(3465, "Fail : readlen=0x%x, retLen=0x%x\n", u32ReadLen, s32RetLen);
        bRet = CAM_FS_FAIL;
    }

    return bRet;
}

static MI_U32 _MI_SCL_DRVCFG_GetSize(CamFsFd fp)
{
    MI_U32 u32Cur = CamFsSeek(fp, 0, CAM_FS_SEEK_CUR);
    MI_U32 u32End = CamFsSeek(fp, 0, CAM_FS_SEEK_END);

    CamFsSeek(fp, 0, CAM_FS_SEEK_SET);

    return u32End - u32Cur;
}

static void _MI_SCL_DRVCFG_StringTransFilterTblVal(MI_SCL_IMPL_StringCfg_t *pstStrCfg, MI_U32 u32TblSize, MI_U8 **ppu8FilterTbl)
{
    MI_U32 u32Byte;
    MI_U32 u32Value;

    for (u32Byte = 0; u32Byte < u32TblSize && u32Byte < pstStrCfg->argc; u32Byte++)
    {
        if (CamOsStrncmp((char *)pstStrCfg->argv[u32Byte], "", 2) == 0)
        {
            DBG_WRN(3494, "NULL pointer at [%d]\n", u32Byte);
            continue;
        }
        u32Value = CamOsStrtol((char *)pstStrCfg->argv[u32Byte], NULL, 16);
        (*ppu8FilterTbl)[u32Byte] = u32Value;
    }
}

static void _MI_SCL_DRVCFG_ContiguousMemReleaseUnmap(MI_U32 u32Len, MI_PHY *phyAddr, MI_U8 **ppu8Addr)
{
    if (*ppu8Addr)
    {
        CamOsMemUnmap(*ppu8Addr, u32Len);
        *ppu8Addr = NULL;
    }
    if (*phyAddr)
    {
        CamOsContiguousMemRelease(*phyAddr);
        *phyAddr = 0;
    }
}

static MI_U32 _MI_SCL_DRVCFG_ContiguousMemAllocMmap(MI_U32 u32Len, MI_PHY *phyAddr, MI_U8 **ppu8Addr)
{
    MI_U32 u32Ret = MI_SUCCESS;

    *phyAddr = CamOsContiguousMemAlloc(u32Len);
    if (!*phyAddr)
    {
        u32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    *ppu8Addr = CamOsMemMap(*phyAddr, u32Len, FALSE);
    if (!*ppu8Addr)
    {
        u32Ret = MI_ERR_SCL_NOBUF;
        goto EXIT;
    }

    return u32Ret;

EXIT:
    _MI_SCL_DRVCFG_ContiguousMemReleaseUnmap(u32Len, phyAddr, ppu8Addr);

    return u32Ret;
}

static MI_U32 _MI_SCL_DRVCFG_TransFileFilterTbl(MI_U8 *pu8FileName, MI_U32 u32TblSize, MI_U8 **ppu8FilterTbl)
{
    MI_U32 u32Ret = MI_SUCCESS;
    CamFsFd stReadFile;
    MI_SCL_IMPL_StringCfg_t stStrCfg;
    MI_U32 u32FileSize;
    MI_U8 *pu8FileBuf = NULL;
    MI_PHY phyAddr = 0;

    if (_MI_SCL_DRVCFG_OpenFile(pu8FileName, CAM_FS_O_RDONLY, 0, &stReadFile) != CAM_FS_OK)
    {
        DBG_ERR(3555, "open file fail \n");
        u32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto FILE_OPEN_FAIL;
    }
    CamOsMemset(&stStrCfg, 0, sizeof(stStrCfg));
    stStrCfg.argv = CamOsMemAlloc(u32TblSize * sizeof(MI_U8 *));
    if (!stStrCfg.argv)
    {
        DBG_ERR(3564, "Alloc fail \n");
        u32Ret = MI_ERR_SCL_NOMEM;
        goto STRINGCFG_ALLOC_FAIL;
    }
    u32FileSize = _MI_SCL_DRVCFG_GetSize(stReadFile);
    u32Ret = _MI_SCL_DRVCFG_ContiguousMemAllocMmap(u32FileSize + 1, &phyAddr, &pu8FileBuf);
    if (u32Ret)
    {
        DBG_ERR(3574, "AllocMmap fail %d\n", u32Ret);
        goto FILEBUF_ALLOC_FAIL;
    }
    if (_MI_SCL_DRVCFG_ReadFile(stReadFile, pu8FileBuf, u32FileSize) != CAM_FS_OK)
    {
        DBG_ERR(3580, "ReadFile fail \n");
        u32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto FILE_READ_FAIL;
    }
    pu8FileBuf[u32FileSize] = 0;
    MI_SCL_DRVCFG_SplitString(pu8FileBuf, &stStrCfg, u32TblSize);
    if (stStrCfg.argc < u32TblSize)
    {
        DBG_WRN(3590, "strCnt %u less than need table size %u \n", stStrCfg.argc, u32TblSize);
    }
    _MI_SCL_DRVCFG_StringTransFilterTblVal(&stStrCfg, u32TblSize, ppu8FilterTbl);

FILE_READ_FAIL:
    _MI_SCL_DRVCFG_ContiguousMemReleaseUnmap(u32FileSize + 1, &phyAddr, &pu8FileBuf);
FILEBUF_ALLOC_FAIL:
    CamOsMemRelease(stStrCfg.argv);
STRINGCFG_ALLOC_FAIL:
    _MI_SCL_DRVCFG_CloseFile(stReadFile);
FILE_OPEN_FAIL:
    return u32Ret;
}

static void _MI_SCL_DRVCFG_ReleaseFilterTbl(MI_U16 u16Port, MI_BOOL bH, MI_U8 u8TableId)
{
    MHALSclHvspSramDumpType_e enType = bH ? E_MHAL_SCL_HVSP_SRAM_DUMP_0_H : E_MHAL_SCL_HVSP_SRAM_DUMP_0_V;
    MI_U16 u16Idx = enType + u16Port + u8TableId;
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHwSclDbgAttr;

    if (g_stSclModRes.apvFilterTbl[u16Idx])
    {
        pstHwSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[u16Port];
        MI_SCL_DRVCFG_TsemDown();
        CamOsMemRelease(g_stSclModRes.apvFilterTbl[u16Idx]);
        g_stSclModRes.au32FilterTblState[u16Port] = MI_SCL_FILTER_TBL_NEED_BYPASS_UPDATE | MI_SCL_FILTER_TBL_REG_UPDATE | MI_SCL_FILTER_TBL_CHN_UPDATE;
        g_stSclModRes.apvFilterTbl[u16Idx] = NULL;
        pstHwSclDbgAttr->abTableEn[u8TableId] = FALSE;
        MI_SCL_DRVCFG_TsemUp();
    }
}

static MI_S32 _MI_SCL_DRVCFG_AllocFilterTbl(MI_U16 u16Port, MI_BOOL bH, MI_U32 u32TblSize, MI_U8 **ppvBuf, MI_U8 u8TableId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHALSclHvspSramDumpType_e enType = bH ? E_MHAL_SCL_HVSP_SRAM_DUMP_0_H : E_MHAL_SCL_HVSP_SRAM_DUMP_0_V;
    MI_U16 u16Idx = enType + u16Port + u8TableId;

    if (!g_stSclModRes.apvFilterTbl[u16Idx])
    {
        MI_SCL_DRVCFG_TsemDown();
        g_stSclModRes.apvFilterTbl[u16Idx] = CamOsMemAlloc(u32TblSize);
        MI_SCL_DRVCFG_TsemUp();
    }
    *ppvBuf = g_stSclModRes.apvFilterTbl[u16Idx];

    return s32Ret;
}

static MI_S32 _MI_SCL_DRVCFG_LoadHvspFilterTbl(MI_U16 u16Port, MI_BOOL bUp, MI_U32 u32TblSize, MI_U8 *pu8FilterTblH, MI_U8 *pu8FilterTblV,
                                               MI_U8 u8TableId)
{
    MI_BOOL bIsH = TRUE;
    MI_BOOL bIsV = FALSE;
    MI_U8 *pu8HandleFilterTblV = NULL;
    MI_U8 *pu8HandleFilterTblH = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHwSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[u16Port];

    if (u8TableId >= MI_SCL_FILTER_TABLE_NUM)
    {
        DBG_ERR(3663, "filter table id %d exceed maximum value %d \n", u8TableId, MI_SCL_FILTER_TABLE_NUM - 1);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    _MI_SCL_DRVCFG_AllocFilterTbl(u16Port, bIsH, u32TblSize, &pu8HandleFilterTblH, u8TableId);
    if (!pu8HandleFilterTblH)
    {
        DBG_ERR(3671, "alloc fail\n");
        s32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    _MI_SCL_DRVCFG_AllocFilterTbl(u16Port, bIsV, u32TblSize, &pu8HandleFilterTblV, u8TableId);
    if (!pu8HandleFilterTblV)
    {
        DBG_ERR(3679, "alloc fail\n");
        _MI_SCL_DRVCFG_ReleaseFilterTbl(u16Port, bIsH, u8TableId);
        s32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    MI_SCL_DRVCFG_TsemDown();
    CamOsMemcpy(pu8HandleFilterTblH, pu8FilterTblH, u32TblSize);
    CamOsMemcpy(pu8HandleFilterTblV, pu8FilterTblV, u32TblSize);
    g_stSclModRes.au32FilterTblState[u16Port] = MI_SCL_FILTER_TBL_USER | MI_SCL_FILTER_TBL_REG_UPDATE | MI_SCL_FILTER_TBL_CHN_UPDATE;
    g_stSclModRes.abForceUp[u16Port] = bUp;
    pstHwSclDbgAttr->abTableEn[u8TableId] = TRUE;
    g_stSclModRes.u8UpdateTableId = u8TableId;
    MI_SCL_DRVCFG_TsemUp();

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_RemoveHvspFilterTbl(void)
{
    MI_U8 u8Idx;
    MI_U8 u8TblId = 0;

    for (u8Idx = 0; u8Idx < MI_SCL_FILTER_TABLE_MAX_NUM; u8Idx++)
    {
        if (g_stSclModRes.apvFilterTbl[u8Idx])
        {
            MI_U16 u16Port = u8Idx >= E_MHAL_SCL_HVSP_SRAM_DUMP_0_H ? u8Idx - E_MHAL_SCL_HVSP_SRAM_DUMP_0_H : u8Idx;
            MI_BOOL bH = u8Idx >= E_MHAL_SCL_HVSP_SRAM_DUMP_0_H ? TRUE : FALSE;

            if (u16Port < 3)
            {
                _MI_SCL_DRVCFG_ReleaseFilterTbl(u16Port, bH, u8TblId);
            }
        }
    }

    return MI_SUCCESS;
}

void MI_SCL_DRVCFG_ReadHvspFilterTblByPath(MI_U32 u32HvspId, MI_BOOL bUp, MI_U8 *pu8HsptablePath, MI_U8 *pu8VsptablePath, MI_U8 u8TableId)
{
    MI_BOOL bIsH = TRUE;
    MI_BOOL bIsV = FALSE;
    MI_U16 u16DIPSclCnt = 0;
    MI_U8 *pu8FilterTblV = NULL;
    MI_U8 *pu8FilterTblH = NULL;

    if (u32HvspId >= 3 + u16DIPSclCnt)
    {
        DBG_ERR(3748, "Port [%d] can't larger than [%d + %d]!\n", u32HvspId, 3, u16DIPSclCnt);
        goto EXIT;
    }
    if (CamOsStrncmp((char *)pu8VsptablePath, "NULL", CamOsStrlen("NULL")) == 0
        || CamOsStrncmp((char *)pu8HsptablePath, "NULL", CamOsStrlen("NULL")) == 0)
    {
        _MI_SCL_DRVCFG_ReleaseFilterTbl(u32HvspId, bIsH, u8TableId);
        _MI_SCL_DRVCFG_ReleaseFilterTbl(u32HvspId, bIsV, u8TableId);
    }
    else
    {
        MI_U32 u32Ret = MI_SUCCESS;
        MI_U32 u32TblSize = MI_SCL_HVSP_FILTER_TBL_LEN;

        pu8FilterTblV = CamOsMemAlloc(u32TblSize);
        pu8FilterTblH = CamOsMemAlloc(u32TblSize);
        if (!pu8FilterTblV || !pu8FilterTblH)
        {
            DBG_ERR(3774, "alloc fail\n");
            goto EXIT;
        }
        u32Ret |= _MI_SCL_DRVCFG_TransFileFilterTbl(pu8HsptablePath, u32TblSize, &pu8FilterTblH);
        u32Ret |= _MI_SCL_DRVCFG_TransFileFilterTbl(pu8VsptablePath, u32TblSize, &pu8FilterTblV);
        if (u32Ret)
        {
            goto EXIT;
        }
        _MI_SCL_DRVCFG_LoadHvspFilterTbl(u32HvspId, bUp, u32TblSize, pu8FilterTblH, pu8FilterTblV, u8TableId);
    }

EXIT:
    if (pu8FilterTblV)
    {
        CamOsMemRelease(pu8FilterTblV);
    }
    if (pu8FilterTblH)
    {
        CamOsMemRelease(pu8FilterTblH);
    }
}

MI_BOOL MI_SCL_DRVCFG_GopDoctorCfg(MI_SCL_IMPL_GopDoctorCfg_t *pstGopDoctorCfg)
{
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_SetGopDoctorCfg(pstGopDoctorCfg);
    MI_SCL_DRVCFG_TsemUp();

    return TRUE;
}
