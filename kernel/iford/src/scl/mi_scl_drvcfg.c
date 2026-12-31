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

MI_S32 MI_SCL_DRVCFG_Process(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bRegFlip, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ);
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
        DBG_ERR(0x42, "pixel %d no support\n", ePixelFormat);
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

static MI_S32 _MI_SCL_DRVCFG_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, void *pUserData)
{
    u32 uVar1;

    uVar1 = CamOsIrqRequest(u32IrqNum,pfnIsr,"SCL-IRQ",pUserData);
    return uVar1;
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
    MI_BOOL MVar1;
    MI_S32 MVar2;
    u32 uVar3;
    MHalSclInputPortMode_e MVar4;
    HAL_SCL_COMMON_InModeType_e eHalInMode;
    MI_SCL_IMPL_IrqType_e MVar5;
    u32 uVar6;
    MI_BOOL bVar7;
    MI_U64 u64Bit;

    MVar4 = pCfg->enInputMode;
    if (MVar4 == E_MHAL_SCL_INPUT_MODE_ISP)
    {
        eHalInMode = pCfg->enInputDevNum;
        bVar7 = eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP;
    }
    else
    {
        if (MVar4 != E_MHAL_SCL_INPUT_MODE_VIF)
        {
            if (MVar4 == E_MHAL_SCL_INPUT_MODE_RDMA)
            {
                if (pCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)
                {
                    eHalInMode = E_HAL_SCL_COMMON_INMODE_RDMA;
                }
                else if (pCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_1)
                {
                    eHalInMode = E_HAL_SCL_COMMON_INMODE_RDMA1;
                }
                else
                    eHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
            }
            else
                eHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
            goto LAB_6000199a;
        }
        bVar7 = pCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0;
        if (bVar7)
            eHalInMode = E_HAL_SCL_COMMON_INMODE_VIF;
    }
    if (!bVar7)
        eHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
LAB_6000199a:
    u64Bit = 0;
    if (eHalInMode == E_HAL_SCL_COMMON_INMODE_MAX)
    {
        DBG_ERR(221, "SCL get_hal_inmode fail\n");
        MVar2 = MI_ERR_SCL_NOT_SUPPORT;
    }
    else
    {
        if (pCfg->u8En == 0)
        {
            g_stSclModRes.astIrqInfo[eHalInMode].enIrqMode = 0;
            g_stSclModRes.astIrqInfo[eHalInMode].bIrqEn = 0;
            MVar5 = E_MI_SCL_IMPL_IRQ_VSYNC;
            do
            {
                MVar1 = HAL_SCL_IRQ_GetIrqBit(MVar5,eHalInMode,&u64Bit);
                if (MVar1 != 0)
                {
                    HAL_SCL_IRQ_SetIrqMask(0,u64Bit,eHalInMode);
                    HAL_SCL_IRQ_SetIrqClear(eHalInMode,u64Bit);
                }
                MVar5 = MVar5 + E_MI_SCL_IMPL_IRQ_DONE;
            } while (MVar5 != E_MI_SCL_IMPL_IRQ_MAX);
        }
        else if (g_stSclModRes.astIrqInfo[eHalInMode].bIrqEn == 0)
        {
            g_stSclModRes.astIrqInfo[eHalInMode].enIrqMode = pCfg->enIrqMode;
            g_stSclModRes.astIrqInfo[eHalInMode].bIrqEn = 1;
            MVar5 = E_MI_SCL_IMPL_IRQ_VSYNC;
            do
            {
                MVar1 = HAL_SCL_IRQ_GetIrqBit(MVar5,eHalInMode,&u64Bit);
                if (MVar1 != 0)
                {
                    uVar6 = (u32)g_stSclModRes.astIrqInfo[eHalInMode].u64CheckBit;
                    uVar3 = *(u32 *)((int)&g_stSclModRes.astIrqInfo[eHalInMode].u64CheckBit + 4);
                    if (((g_stSclModRes.astIrqInfo[eHalInMode].enIrqMode & E_MHAL_SCL_IRQ_MULTIINT_MODE) == 0) && (2 < MVar5 - E_MI_SCL_IMPL_IRQ_DONE))
                    {
                        *(u32 *)&g_stSclModRes.astIrqInfo[eHalInMode].u64CheckBit = uVar6 & ~(u32)u64Bit;
                        *(u32 *)((int)&g_stSclModRes.astIrqInfo[eHalInMode].u64CheckBit + 4) = uVar3 & ~*(u32 *)((char *)&u64Bit + 4);
                        MVar1 = 0;
                    }
                    else
                    {
                        MVar1 = 1;
                        *(u32 *)&g_stSclModRes.astIrqInfo[eHalInMode].u64CheckBit = uVar6 | (u32)u64Bit;
                        *(u32 *)((int)&g_stSclModRes.astIrqInfo[eHalInMode].u64CheckBit + 4) = uVar3 | *(u32 *)((char *)&u64Bit + 4);
                    }
                    HAL_SCL_IRQ_SetIrqMask(MVar1,u64Bit,eHalInMode);
                    HAL_SCL_IRQ_SetIrqClear(eHalInMode,u64Bit);
                }
                MVar5 = MVar5 + E_MI_SCL_IMPL_IRQ_DONE;
            } while (MVar5 != E_MI_SCL_IMPL_IRQ_MAX);
        }
        MVar2 = 0;
    }
    return MVar2;
}

MI_S32 MI_SCL_DRVCFG_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, CamOsIrqHandler pfnIsr)
{
    MHalVpeIrqEnableMode_e MVar1;
    MI_U32 u32IrqNum;
    MI_S32 MVar2;
    MHalVpeIrqEnableMode_e MVar4;
    MHalSclInputDevice_e MVar5;
    MHalSclInputPortMode_e MVar6;
    MI_BOOL bVar7;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME)
    {
        g_stSclModRes.stSclIsrAttr[1].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
        g_stSclModRes.stSclIsrAttr[1].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
    LAB_60003b08:
        MVar4 = E_MHAL_SCL_IRQ_MULTIINT_MODE|E_MHAL_SCL_IRQ_REALTIME_MODE;
    }
    else
    {
        if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0)
        {
            g_stSclModRes.stSclIsrAttr[2].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
            g_stSclModRes.stSclIsrAttr[2].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        }
        else
        {
            if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
            {
                g_stSclModRes.stSclIsrAttr[3].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
                g_stSclModRes.stSclIsrAttr[3].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
                goto LAB_60003b08;
            }
            if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
            {
                g_stSclModRes.stSclIsrAttr[4].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
                g_stSclModRes.stSclIsrAttr[4].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
            }
            else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                g_stSclModRes.stSclIsrAttr[5].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_ROT;
                g_stSclModRes.stSclIsrAttr[5].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
            }
            else
            {
                if (eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP)
                {
                    if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME1)
                    {
                        g_stSclModRes.stSclIsrAttr[7].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
                        g_stSclModRes.stSclIsrAttr[7].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
                    }
                    else
                    {
                        if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2)
                        {
                            g_stSclModRes.stSclIsrAttr[8].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
                            g_stSclModRes.stSclIsrAttr[8].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_2;
                            goto LAB_60003b1c;
                        }
                        if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1)
                        {
                            g_stSclModRes.stSclIsrAttr[9].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
                            g_stSclModRes.stSclIsrAttr[9].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
                        }
                        else
                        {
                            if (eSrcSelect != E_MI_SCL_SRC_FROM_HVP_REALTIME0)
                            {
                                DBG_ERR(345, "Source select %d, no support \n", eSrcSelect);
                                return MI_ERR_SCL_NOT_SUPPORT;
                            }
                            g_stSclModRes.stSclIsrAttr[10].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_HVP;
                            g_stSclModRes.stSclIsrAttr[10].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
                        }
                    }
                    goto LAB_60003b08;
                }
                g_stSclModRes.stSclIsrAttr[6].stMhalIrqCfg.enInputMode = E_MHAL_SCL_INPUT_MODE_MAP;
                g_stSclModRes.stSclIsrAttr[6].stMhalIrqCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
            }
        }
    LAB_60003b1c:
        MVar4 = E_MHAL_SCL_IRQ_MULTIINT_MODE|E_MHAL_SCL_IRQ_FRAME_MODE;
    }
    MVar1 = gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].u32IrqMode;
    if (MVar1 == 0)
        MVar1 = MVar4;
    g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enIrqMode = MVar1;
    g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.u8En = 1;
    g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enOutputPort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enMatchlinePort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    if (g_stSclModRes.stSclIsrAttr[eSrcSelect].u32IrqNum != 0)
        goto LAB_60003bac;
    MVar6 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputMode;
    if ((MVar6 & ~E_MHAL_SCL_INPUT_MODE_VIF) == E_MHAL_SCL_INPUT_MODE_ISP)
    {
        if (g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)
        {
        LAB_60003ce4:
            if (MVar6 == E_MHAL_SCL_INPUT_MODE_ISP)
            {
                MVar5 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum;
                bVar7 = MVar5 == E_MHAL_SCL_INPUT_DEVICE_0;
                if (bVar7)
                    MVar5 = E_MHAL_SCL_INPUT_DEVICE_0;
            LAB_60003cfe:
                if (!bVar7)
                    MVar5 = E_MHAL_SCL_INPUT_DEVICE_4;
            }
            else
            {
                if (MVar6 == E_MHAL_SCL_INPUT_MODE_VIF)
                {
                    MVar5 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum;
                    bVar7 = MVar5 == E_MHAL_SCL_INPUT_DEVICE_0;
                    if (bVar7)
                        MVar5 = E_MHAL_SCL_INPUT_DEVICE_1;
                    goto LAB_60003cfe;
                }
                if (MVar6 == E_MHAL_SCL_INPUT_MODE_RDMA)
                {
                    MVar5 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum;
                    if (MVar5 == E_MHAL_SCL_INPUT_DEVICE_0)
                    {
                        MVar5 = E_MHAL_SCL_INPUT_DEVICE_2;
                    }
                    else if (MVar5 == E_MHAL_SCL_INPUT_DEVICE_1)
                    {
                        MVar5 = E_MHAL_SCL_INPUT_DEVICE_3;
                    }
                    else
                        MVar5 = E_MHAL_SCL_INPUT_DEVICE_4;
                }
                else
                    MVar5 = E_MHAL_SCL_INPUT_DEVICE_4;
            }
            g_stSclModRes.stSclIsrAttr[eSrcSelect].u32IrqNum = (g_stSclModRes.pstSclPlatformAttr)->au32SclIrqId[MVar5];
        }
    }
    else if ((MVar6 == E_MHAL_SCL_INPUT_MODE_RDMA) && (g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum < E_MHAL_SCL_INPUT_DEVICE_2))
        goto LAB_60003ce4;
    u32IrqNum = g_stSclModRes.stSclIsrAttr[eSrcSelect].u32IrqNum;
    g_stSclModRes.stSclIsrAttr[eSrcSelect].devId = pstDevRes->devId;
    MVar2 = _MI_SCL_DRVCFG_RequestIrq(u32IrqNum,pfnIsr,g_stSclModRes.stSclIsrAttr + eSrcSelect);
    if (MVar2 < 0)
        DBG_ERR(378, "SCL Fail to request_irq: %d.\n", g_stSclModRes.stSclIsrAttr[eSrcSelect].u32IrqNum);
LAB_60003bac:
    DBG_KMSG(382, "dev %d sorce %d _MI_SCL_DRVCFG_EnableIrq inputmode %d irqmode 0x%x, portmode 0x%x, bEn %d \n", pstDevRes->devId, eSrcSelect, g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputMode, g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enIrqMode, g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enOutputPort, (u32)g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.u8En);
    MVar2 = _MI_SCL_DRVCFG_EnableIrq(&g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg);
    if (MVar2 == 0)
    {
        DBG_INFO(385, "exec function pass\n");
    }
    else
        DBG_ERR(385, "exec function failed\n");
    return 0;
}

MI_S32 MI_SCL_DRVCFG_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_S32 MVar2;
    u32 v6;
    MHalSclOutputMode_e v5;
    MHalVpeIrqEnableMode_e v4;
    MI_SCL_DEV v2;

    g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.u8En = 0;
    v6 = (u32)g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.u8En;
    v5 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enOutputPort;
    v4 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enIrqMode;
    v2 = pstDevRes->devId;
    DBG_KMSG(398, "Dev %d, srcselect %d, EnableIrq irqmode0x%x, portmode 0x%0x, bEn %d \n", v2, eSrcSelect, v4, v5, v6);
    MVar2 = _MI_SCL_DRVCFG_EnableIrq(&g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg);
    if (MVar2 == 0)
    {
        DBG_INFO(401, "exec function pass\n");
    }
    else
        DBG_ERR(401, "exec function failed\n");
    _MI_SCL_DRVCFG_FreeIrq(g_stSclModRes.stSclIsrAttr[eSrcSelect].u32IrqNum, g_stSclModRes.stSclIsrAttr + eSrcSelect);
    g_stSclModRes.stSclIsrAttr[eSrcSelect].u32IrqNum = 0;
    return 0;
}

MI_S32 MI_SCL_DRVCFG_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    int iVar1;
    MHalSclOutputMode_e MVar2;
    MHalSclInputPortMode_e MVar3;
    HAL_SCL_COMMON_InModeType_e HVar4;
    MHalSclInputDevice_e MVar5;
    MI_SCL_IMPL_PipeAttr_t *p0;
    u16 uVar6;
    MI_SCL_DEV MVar7;
    u16 uVar8;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar9;
    MI_BOOL bVar10;
    MHalVpeSclPatgenConfig_t stPtgenCfg;

    MVar7 = pstChnRes->devId;
    pMVar9 = gp_stSclModDbgParams->pstModuleDbgAttr;
    CamOsMemset(&stPtgenCfg,0,0xc);
    bVar10 = pMVar9->stDevDbgAttr[MVar7].u32PatternMode == 0;
    if (bVar10)
    {
        uVar6 = 0x2d0;
        uVar8 = 0x500;
    }
    else
    {
        uVar8 = pMVar9->stDevDbgAttr[MVar7].stPatSize.u16Width;
        uVar6 = pMVar9->stDevDbgAttr[MVar7].stPatSize.u16Height;
    }
    stPtgenCfg.bEnable = !bVar10;
    DBG_KMSG(437, "chn%d, MI_SCL_DRVCFG_ChnAttachScl inputmode %d, inputdevnum %d, outputmode %d\n", pstChnRes->chnId, g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputMode, g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum, pstChnRes->u32NeedUseHWOutPortMask);
    MVar3 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputMode;
    if (MVar3 == E_MHAL_SCL_INPUT_MODE_ISP)
    {
        HVar4 = E_HAL_SCL_COMMON_INMODE_ISP;
        if (g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum != E_MHAL_SCL_INPUT_DEVICE_0)
            HVar4 = E_HAL_SCL_COMMON_INMODE_MAX;
    }
    else if (MVar3 == E_MHAL_SCL_INPUT_MODE_VIF)
    {
        if (g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)
        {
            HVar4 = E_HAL_SCL_COMMON_INMODE_VIF;
        }
        else
            HVar4 = E_HAL_SCL_COMMON_INMODE_MAX;
    }
    else if (MVar3 == E_MHAL_SCL_INPUT_MODE_RDMA)
    {
        MVar5 = g_stSclModRes.stSclIsrAttr[eSrcSelect].stMhalIrqCfg.enInputDevNum;
        if (MVar5 == E_MHAL_SCL_INPUT_DEVICE_0)
        {
            HVar4 = E_HAL_SCL_COMMON_INMODE_RDMA;
        }
        else if (MVar5 == E_MHAL_SCL_INPUT_DEVICE_1)
        {
            HVar4 = E_HAL_SCL_COMMON_INMODE_RDMA1;
        }
        else
            HVar4 = E_HAL_SCL_COMMON_INMODE_MAX;
    }
    else
        HVar4 = E_HAL_SCL_COMMON_INMODE_MAX;
    MVar2 = pstChnRes->u32NeedUseHWOutPortMask;
    pstChnRes->stHalTopRes.eHalInMode = HVar4;
    p0 = &pstChnRes->astHalPipeRes[0].stAttr;
    if (HVar4 - E_HAL_SCL_COMMON_INMODE_RDMA < 2)
        MVar2 = MVar2 | 0x400;
    pstChnRes->stHalTopRes.eOutMode = MVar2;
    if (0x1fff < uVar8)
        uVar8 = 0x2000;
    if (0x1fff < uVar6)
        uVar6 = 0x2000;
    do
    {
        iVar1 = (int)(p0 + 2);
        CamOsMemset(p0,0,0x30);
        p0->stPreCrop.u16Width = uVar8;
        p0->stPreCrop.u16Height = uVar6;
        p0->stSize.u16Width = uVar8;
        p0->stSize.u16Height = uVar6;
        p0->eFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422;
        p0 = (MI_SCL_IMPL_PipeAttr_t *)(iVar1 + 4);
    } while ((MI_SCL_IMPL_ChnRes_t *)(iVar1 + 4) != pstChnRes + 1);
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_CreateChannel(pstChnRes);
    MI_SCL_DRVCFG_TsemUp();
    MI_SCL_DRVCFG_Process(pstChnRes,0,NULL);
    pstChnRes->bAttach = 1;
    stPtgenCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN;
    MI_SCL_DRVCFG_PatgenConfig(pstChnRes,&stPtgenCfg);
    return 0;
}

MI_S32 MI_SCL_DRVCFG_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_LastType_e eLastType;
    MI_U32 i;

    if (pstChnRes->bAttach == TRUE)
    {
        DBG_KMSG(484, "chn%d, MI_SCL_DRVCFG_ChnDetachScl \n", pstChnRes->chnId);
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
        DBG_ERR(514, "chn%d, not attach \n", pstChnRes->chnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChangeMultiChnSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_CompressMode_e eCompressMode, MI_SYS_Rotate_e eRot)
{
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    MHalVpeDmaPort_e MVar3;

    MVar3 = pstChnRes->stOutputPortRes[0].eMhalDmaPortId;
    if (eRot == E_MI_SYS_ROTATE_NONE)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
        {
            eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_MAP;
        }
        else
        {
            MVar3 = E_MHAL_SCL_OUTPUT_PORT2;
            eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
        }
    }
    else
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
        {
            DBG_ERR(529, "Dev %d chn %d, can not support rot %d, compress %d, sametime \n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->stSclChnParam.eRot, 9);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        MVar3 = E_MHAL_SCL_OUTPUT_PORTROT;
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_ROT;
    }
    if (CamOsAtomicRead(&pstChnRes->stAtomTask) != 0)
        DBG_WRN(552, "Dev %d, chn %d, changeSrc atom %d, have buffer no done \n", pstChnRes->devId, pstChnRes->chnId, CamOsAtomicRead(&pstChnRes->stAtomTask));
    MI_SCL_DRVCFG_ChnDetachScl(pstChnRes);
    pstChnRes->eSrcSelect = eSrcSelect;
    pstChnRes->stOutputPortRes[0].eMhalDmaPortId = MVar3;
    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes,eSrcSelect);
    return 0;
}

MI_S32 MI_SCL_DRVCFG_InputConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_U16 MVar1;
    MI_U16 MVar2;
    MI_BOOL MVar3;
    MHalSclEncDevice_e MVar4;
    MHalVpeSclCrcMode_e MVar9;
    MHalVpeWDMAType_e eInputdmaType;

    if (pstInputBuffInfo->bCrcCheck == 0)
    {
        MVar9 = E_MHAL_VPE_SCL_CRC_NONE;
    }
    else
        MVar9 = E_MHAL_VPE_SCL_CRC_AFTER_FRM;
    eInputdmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MI_SCL_TRANS_BindModeToDmaType((u32)pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode, &pstChnRes->stInputPortRes[0].stBindModeInfo,pstInputBuffInfo->eRam,0, pstInputBuffInfo->ePhylayoutType,pstInputBuffInfo->eBufType,&eInputdmaType);
    MVar3 = HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect);
    if (MVar3 == 1
        && (pstInputBuffInfo->ePixelFormat != pstChnRes->astHalPipeRes[10].stAttr.eFormat || pstInputBuffInfo->eCompressMode != pstChnRes->astHalPipeRes[10].stAttr.eCompress
            || pstChnRes->astHalPipeRes[10].stAttr.eWdmaType != eInputdmaType || pstChnRes->astHalPipeRes[10].stAttr.eCrc != MVar9))
    {
        if (eInputdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC
            && pstChnRes->astHalPipeRes[10].stAttr.eWdmaType != E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC)
            pstChnRes->astHalPipeRes[10].stAttr.bLdcFirstInit = 1;
        pstChnRes->astHalPipeRes[10].stAttr.eFormat = pstInputBuffInfo->ePixelFormat;
        pstChnRes->astHalPipeRes[10].stAttr.eCompress = pstInputBuffInfo->eCompressMode;
        pstChnRes->astHalPipeRes[10].stAttr.eWdmaType = eInputdmaType;
        MVar4 = MI_SCL_TRANS_BindModuleDevidToMhalDevId((u32)pstChnRes->stInputPortRes[0].stBindModeInfo.u8DevId, pstChnRes->stInputPortRes[0].stBindModeInfo.eModId);
        pstChnRes->astHalPipeRes[10].bChange = 1;
        pstChnRes->astHalPipeRes[10].stAttr.eEncDevNum = MVar4;
        pstChnRes->astHalPipeRes[10].stAttr.eCrc = MVar9;
        DBG_KMSG(599, "dev%d chn %d input DmaPortConfig: eCompressMode: %d, ePixelFormat: %d, dmatype %d, enEncDevNum %d, enCrc %d\n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->astHalPipeRes[10].stAttr.eCompress, pstChnRes->astHalPipeRes[10].stAttr.eFormat, pstChnRes->astHalPipeRes[10].stAttr.eWdmaType, pstChnRes->astHalPipeRes[10].stAttr.eEncDevNum, pstChnRes->astHalPipeRes[10].stAttr.eCrc);
    }
    MVar1 = pstChnRes->stInputPortRes[0].stInputRect.u16Width;
    MVar2 = pstChnRes->stInputPortRes[0].stInputRect.u16Height;
    if ((pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Width != MVar1) || (pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Height != MVar2))
    {
        pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Width = MVar1;
        pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Height = MVar2;
        pstChnRes->astHalPipeRes[10].stAttr.eMhalFilterType = E_MHAL_VPE_SCL_FILTER_AUTO;
        pstChnRes->astHalPipeRes[10].bChange = 1;
        DBG_KMSG(613, "dev%d chn %d PortSizeConfig input:  res: %u*%u, filter type: %d \n", pstChnRes->devId, pstChnRes->chnId, (u32)pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Width, (u32)pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Height, pstChnRes->astHalPipeRes[10].stAttr.eMhalFilterType);
    }
    return 0;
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
        DBG_ERR(0x294, "Dev%d, chn%d, outport%d, bindmode %d, eRAM %d, lowlatency %d, get dmatype err \n", pstChnRes->devId,
                pstOutputTask->u16ChnId, portId, pstOutputPortRes->stBindSetting.u16BindMode, pstOutputTask->eRam,
                pstOutputTask->au32LowLatenyParam[portId]);
    }
    if (pstOutputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPipeRes->stAttr.eWdmaType != eDmaType
        && (eDmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI || eDmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI))
    {
        pstPipeRes->stAttr.eEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstOutputPortRes->stBindModeInfo.u8DevId, pstOutputPortRes->stBindModeInfo.eModId);
        DBG_KMSG(0x29f, "Dev%d chn %d output %d ClearScl2JpeLineCnt: sclid: %d, enEncDevNum %d\n", pstChnRes->devId, pstOutputTask->u16ChnId,
                 portId, pstOutputPortRes->eMhalDmaPortId, pstPipeRes->stAttr.eEncDevNum);
        MI_SCL_DRVCFG_TsemDown();
        HAL_SCL_CHIP_ClearScl2JpeLineCnt(pstOutputPortRes->eMhalDmaPortId, pstChnRes);
        MI_SCL_DRVCFG_TsemUp();
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_OutputAttrConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    short sVar1;
    short sVar2;
    u32 uVar3;
    MI_S32 MVar4;
    MI_SYS_PixelFormat_e MVar6;
    MHalSclEncDevice_e MVar7;
    MHalVpeSclCrcMode_e MVar8;
    MI_U16 MVar9;
    MI_SYS_CompressMode_e MVar10;
    MHalVpeDmaPort_e v4;
    u32 v4_00;
    MI_SCL_PORT v4_01;
    MHalVpeWDMAType_e eWdmaType;

    v4 = pstOutputPortRes->eMhalDmaPortId;
    eWdmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    uVar3 = (u32)pstOutputPortRes->stBindSetting.u16BindMode;
    v4_01 = pstOutputPortRes->OutputPortId;
    v4_00 = (u32)pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
    MVar9 = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
    if ((uVar3 == 0x10) && (gp_stSclModDbgParams->pstModuleDbgAttr->bEnableMultiRing == 0))
        v4_00 = (u32)pstOutputPortRes->stOutputBufferInfo.u16RingBufRealTotalHeight;
    MVar4 = MI_SCL_TRANS_BindModeToDmaType(uVar3,&pstOutputPortRes->stBindModeInfo,pstOutputTask->eRam, pstOutputTask->au32LowLatenyParam[v4_01], pstOutputPortRes->stOutputBufferInfo.ePhylayoutType,E_MI_SYS_BUFDATA_FRAME, &eWdmaType);
    if (MVar4 != 0)
        DBG_ERR(721, "Dev%d, chn%d, outport%d, bindmode %d, eRAM %d, lowlatency %d, get dmatype err \n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, v4_01, (u32)pstOutputPortRes->stBindSetting.u16BindMode, pstOutputTask->eRam, pstOutputTask->au32LowLatenyParam[v4_01]);
    MVar6 = pstOutputPortRes->stOutputBufferInfo.ePixelFormat;
    if (pstOutputPortRes->stOutputBufferInfo.bCrcCheck == 0)
    {
        MVar8 = E_MHAL_VPE_SCL_CRC_NONE;
    }
    else
        MVar8 = E_MHAL_VPE_SCL_CRC_AFTER_FRM;
    if ((pstOutputPortRes->bEnableTileMode == 1) && (MVar6 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420))
        MVar6 = E_MI_SYS_PIXEL_FRAME_YUV_TILE_420;
    uVar3 = pstOutputTask->au32LowLatenyParam[v4_01];
    if ((((pstChnRes->astHalPipeRes[v4].stAttr.eFormat != MVar6) || (pstChnRes->astHalPipeRes[v4].stAttr.eWdmaType != eWdmaType)) || (pstChnRes->astHalPipeRes[v4].stAttr.u16MatchLine != uVar3)) || ((pstChnRes->astHalPipeRes[v4].stAttr.eCompress != pstOutputPortRes->stOutputBufferInfo.eCompressMode || (pstChnRes->astHalPipeRes[v4].stAttr.eCrc != MVar8))))
    {
        if (v4_00 < uVar3)
        {
            DBG_ERR(746, "port%d MatchLine is %d >  height %d\n", v4_01, pstOutputTask->au32LowLatenyParam[v4_01], v4_00);
            goto LAB_6000a836;
        }
        pstChnRes->astHalPipeRes[v4].stAttr.u16MatchLine = (MI_U16)uVar3;
        pstChnRes->astHalPipeRes[v4].stAttr.eWdmaType = eWdmaType;
        MVar10 = pstOutputPortRes->stOutputBufferInfo.eCompressMode;
        pstChnRes->astHalPipeRes[v4].stAttr.eCrc = MVar8;
        pstChnRes->astHalPipeRes[v4].stAttr.eCompress = MVar10;
        MVar6 = pstOutputPortRes->stOutputBufferInfo.ePixelFormat;
        if ((pstOutputPortRes->bEnableTileMode == 1) && (MVar6 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420))
            MVar6 = E_MI_SYS_PIXEL_FRAME_YUV_TILE_420;
        pstChnRes->astHalPipeRes[v4].stAttr.eFormat = MVar6;
        MVar7 = MI_SCL_TRANS_BindModuleDevidToMhalDevId((u32)pstOutputPortRes->stBindModeInfo.u8DevId, pstOutputPortRes->stBindModeInfo.eModId);
        pstChnRes->astHalPipeRes[v4].bChange = 1;
        pstChnRes->astHalPipeRes[v4].stAttr.eEncDevNum = MVar7;
        DBG_KMSG(767, "Dev%d chn %d outputDmaPortConfig: sclid: %d, enCompress: %d, enFormat: %d, dmatype %d, MatchLine %d, enEncDevNum %d, ,enCrc %d\n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, v4, pstChnRes->astHalPipeRes[v4].stAttr.eCompress, pstChnRes->astHalPipeRes[v4].stAttr.eFormat, pstChnRes->astHalPipeRes[v4].stAttr.eWdmaType, (u32)pstChnRes->astHalPipeRes[v4].stAttr.u16MatchLine, pstChnRes->astHalPipeRes[v4].stAttr.eEncDevNum, pstChnRes->astHalPipeRes[v4].stAttr.eCrc);
    }
    if ((((pstChnRes->astHalPipeRes[v4].stAttr.stSize.u16Width != MVar9) || (pstChnRes->astHalPipeRes[v4].stAttr.stSize.u16Height != v4_00)) || (pstChnRes->astHalPipeRes[v4].stAttr.u16HStart != pstOutputPortRes->stByteWriteInfo.u16PixelOffset)) || ((pstChnRes->astHalPipeRes[v4].stAttr.bByteWriteEn != pstOutputPortRes->stByteWriteInfo.u8Enable || (pstChnRes->astHalPipeRes[v4].stAttr.eMhalFilterType != pstOutputPortRes->eMhalFilterType))))
    {
        pstChnRes->astHalPipeRes[v4].stAttr.stSize.u16Width = MVar9;
        pstChnRes->astHalPipeRes[v4].stAttr.stSize.u16Height = (MI_U16)v4_00;
        pstChnRes->astHalPipeRes[v4].stAttr.u16HStart = pstOutputPortRes->stByteWriteInfo.u16PixelOffset;
        pstChnRes->astHalPipeRes[v4].stAttr.bByteWriteEn = pstOutputPortRes->stByteWriteInfo.u8Enable;
        pstChnRes->astHalPipeRes[v4].stAttr.eMhalFilterType = pstOutputPortRes->eMhalFilterType;
        pstChnRes->astHalPipeRes[v4].bChange = 1;
        DBG_KMSG(786, "Dev%d chn %d PortSizeConfig: sclid: %d, u16Width: %u, u16Height: %d, bytewrite(%d,%d), filter %d\n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, v4, (u32)pstChnRes->astHalPipeRes[v4].stAttr.stSize.u16Width, (u32)pstChnRes->astHalPipeRes[v4].stAttr.stSize.u16Height, (u32)pstChnRes->astHalPipeRes[v4].stAttr.u16HStart, (u32)pstChnRes->astHalPipeRes[v4].stAttr.bByteWriteEn, pstChnRes->astHalPipeRes[v4].stAttr.eMhalFilterType);
    }
    if ((v4 != E_MHAL_SCL_OUTPUT_PORTROT) && (((pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16X != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X || (pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Y != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y)) || ((pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Width != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width || ((pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height || (pstChnRes->astHalPipeRes[v4].stAttr.bCropEn == 0))))))))
    {
        pstChnRes->astHalPipeRes[v4].stAttr.bCropEn = 1;
        CamOsMemcpy(&pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop,&pstOutputPortRes->stOutPutParam,8);
        pstChnRes->astHalPipeRes[v4].bChange = 1;
        DBG_KMSG(806, "Dev%d chn %d, PreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, v4, (u32)pstChnRes->astHalPipeRes[v4].stAttr.bCropEn, (u32)pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16X, (u32)pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Y, (u32)pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Width, (u32)pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Height);
    }
    *(u8 *)((char *)&sVar1 + 0) = pstChnRes->astHalPipeRes[v4].stAttr.bMirror;
    *(u8 *)((char *)&sVar1 + 1) = pstChnRes->astHalPipeRes[v4].stAttr.bFlip;
    *(u8 *)((char *)&sVar2 + 0) = pstOutputPortRes->stOutPutParam.bMirror;
    *(u8 *)((char *)&sVar2 + 1) = pstOutputPortRes->stOutPutParam.bFlip;
    if (sVar1 != sVar2)
    {
        pstChnRes->astHalPipeRes[v4].stAttr.bMirror = pstOutputPortRes->stOutPutParam.bMirror;
        pstChnRes->astHalPipeRes[v4].stAttr.bFlip = pstOutputPortRes->stOutPutParam.bFlip;
        pstChnRes->astHalPipeRes[v4].bChange = 1;
        DBG_KMSG(818, "Dev%d chn %d, PortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, v4, (u32)pstChnRes->astHalPipeRes[v4].stAttr.bMirror, (u32)pstChnRes->astHalPipeRes[v4].stAttr.bFlip);
    }
    if (pstChnRes->astHalPipeRes[v4].stAttr.bCropEn == 1)
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Width;
        MVar9 = pstChnRes->astHalPipeRes[v4].stAttr.stPreCrop.u16Height;
    }
    else
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Width;
        MVar9 = pstChnRes->astHalPipeRes[10].stAttr.stSize.u16Height;
    }
    pstOutputPortRes->stHVSPInSize.u16Height = MVar9;
    if ((int)(g_stSclModRes.au32FilterTblState[v4] << 0x1c) < 0)
    {
        g_stSclModRes.au32FilterTblState[v4] = g_stSclModRes.au32FilterTblState[v4] & 0xfffffff7;
        pstChnRes->astHalPipeRes[v4].bChange = 1;
        DBG_KMSG(853, "Dev%d chn %d, enOutPort:%d,update FilterTbl %d\n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, v4, g_stSclModRes.au32FilterTblState[v4]);
    }
LAB_6000a836:
    return 0;
}

MI_S32 MI_SCL_DRVCFG_InputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_U16 MVar1;
    MI_BOOL MVar2;
    MI_S32 MVar3;
    u32 uVar4;
    int iVar6;
    MI_SYS_PixelFormat_e MVar7;
    MHalVpeSclOutputBufferConfig_t *pMVar8;
    MI_SCL_DEV MVar9;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar10;
    MI_U32 u32YaddrShift;
    MI_U32 u32CaddrShift;
    MI_U32 u32CaddrShift1;
    MI_U32 u32FrameIndex;

    pMVar8 = pstChnRes->pstSclOutBuffConfig;
    MVar2 = HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect);
    if ((MVar2 == 1) && (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP))
    {
        u32YaddrShift = 0;
        u32CaddrShift = 0;
        u32CaddrShift1 = 0;
        u32FrameIndex = 0;
        MVar9 = pstChnRes->devId;
        pMVar10 = gp_stSclModDbgParams->pstModuleDbgAttr;
        HAL_SCL_PLATFORM_GetFrameIndex(pstChnRes->astHalPipeRes[10].stAttr.eWdmaType,pstInputBuffInfo->u32SequenceNumber, &u32FrameIndex);
        MVar1 = pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode;
        if ((MVar1 == 1) || (MVar1 == 8))
        {
            _MI_SCL_DRVCFG_CalcSwCropYCShift(&pstChnRes->stInputPortRes[0].stInputRect,pstInputBuffInfo,&u32YaddrShift, &u32CaddrShift,&u32CaddrShift1);
        }
        else if (MVar1 == 4)
        {
            MVar7 = pstInputBuffInfo->ePixelFormat;
            if ((MVar7 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar7 == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY) )
            {
                uVar4 = pstInputBuffInfo->u32BufSize;
            }
            else
            {
                if (MVar7 != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    DBG_ERR(929, "pixel %d no support\n", pstInputBuffInfo->ePixelFormat);
                    MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto LAB_600040aa;
                }
                uVar4 = (pstInputBuffInfo->u32BufSize << 1) / 3;
            }
            uVar4 = ((u32)(uVar4) / (u32)(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]));
            pstChnRes->pstSclOutBuffConfig->stCfg[10].stBufferInfo.u16RingBufHeight = (MI_U16)uVar4;
        }
        else
            DBG_ERR(938, "Dev %d, chnId %d, SrcSelect %d  bindmode %d, nosupport \n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect, (u32)pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
        pMVar8->stCfg[10].bEn = 1;
        uVar4 = (u32)pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
        iVar6 = *(int *)((int)pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr + 4);
        *(u32 *)pMVar8->stCfg[10].stBufferInfo.u64PhyAddr = uVar4 + u32YaddrShift;
        *(u32 *)((int)pMVar8->stCfg[10].stBufferInfo.u64PhyAddr + 4) = iVar6 + (u32)((u32)(uVar4) + (u32)(u32YaddrShift) < (u32)(uVar4));
        uVar4 = (u32)pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
        iVar6 = *(int *)((int)pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr + 0xc);
        *(u32 *)(pMVar8->stCfg[10].stBufferInfo.u64PhyAddr + 1) = uVar4 + u32CaddrShift;
        *(u32 *)((int)pMVar8->stCfg[10].stBufferInfo.u64PhyAddr + 0xc) = iVar6 + (u32)((u32)(uVar4) + (u32)(u32CaddrShift) < (u32)(uVar4));
        uVar4 = (u32)pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[2];
        iVar6 = *(int *)((int)pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr + 0x14);
        *(u32 *)(pMVar8->stCfg[10].stBufferInfo.u64PhyAddr + 2) = uVar4 + u32CaddrShift1;
        *(u32 *)((int)pMVar8->stCfg[10].stBufferInfo.u64PhyAddr + 0x14) = iVar6 + (u32)((u32)(uVar4) + (u32)(u32CaddrShift1) < (u32)(uVar4));
        pMVar8->stCfg[10].stBufferInfo.u16FrameIdx = (short)u32FrameIndex + (short)pMVar10->stDevDbgAttr[MVar9].u32BaseFrameIdx;
        CamOsMemcpy(pMVar8->stCfg[10].stBufferInfo.u32Stride, pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride,0xc);
    }
    MVar3 = 0;
    pMVar8->stCfg[10].stBufferInfo.u16TaskFence = pstInputBuffInfo->u16TaskFence;
LAB_600040aa:
    return MVar3;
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
            DBG_ERR(996, " mi_rgn_Online failed.\n");
        }
        CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
        stRgnCtx.pTask = pstInputTask;
        if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpProcess(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
        {
            DBG_ERR(1003, "mi_rgn_VpeProcess failed.\n");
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
                DBG_ERR(1047, " mi_rgn_Online failed.\n");
            }
            CamOsMemset(&stRgnCtx, 0, sizeof(stRgnCtx));
            stRgnCtx.pTask = pstOutputTask;
            if (((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpProcess(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
            {
                DBG_ERR(1054, "mi_rgn_VpeProcess failed.\n");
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
                DBG_ERR(1093, " mi_rgn_Offline failed.\n");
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
            DBG_ERR(1108, " mi_rgn_Offline failed.\n");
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
                stRgnCmd.stChnPort.s32PortId = i;
                stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u16ChnId;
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
                    DBG_ERR(0x482, " mi_rgn_NotifyFenceDone failed.\n");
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
            DBG_ERR(0x498, " mi_rgn_NotifyFenceDone failed.\n");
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
                DBG_ERR(0x4b7, " mi_rgn_Suspend failed.\n");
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
                        DBG_ERR(0x4cb, " mi_rgn_Suspend failed.\n");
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
                DBG_ERR(0x4e6, " mi_rgn_Suspend failed.\n");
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
                        DBG_ERR(0x4fa, " mi_rgn_Resume failed.\n");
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
        DBG_ERR(0x513, " [%d][%d] mi_rgn_PassDeinit failed.\n", 0, 0);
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
                DBG_ERR(0x525, " [%d][%d] mi_rgn_PassDeinit failed.\n", 0, 0);
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_OsdUpdateWmFbInfo(MI_SYS_ChnPort_t *pstChnPort, MI_SCL_DirectOsdBuf_t *pstOsdBuf)
{
    mi_rgn_InternalApis_t *pmVar1;
    MI_S32 MVar2;
    void *v2;
    u32 v3;
    u8 bVar4;
    MI_SCL_DirectOsdAlphaAttr_t *pMVar5;
    MI_RGN_ChnPort_t stRgnChnPort;
    mi_rgn_BufInfo_t stFrontBufInfo;
    mi_rgn_WindowManger_t stWm;
    MI_RGN_ChnPortParam_t stChnPortParam;

    CamOsMemset(&stWm,0,0xa0);
    CamOsMemset(&stRgnChnPort,0,0x14);
    pmVar1 = mi_rgn_GetInternalApis();
    MVar2 = (*pmVar1->fpGetWinInstance)(&stWm);
    if (MVar2 == 0)
    {
        stRgnChnPort.eModId = pstChnPort->eModId;
        stRgnChnPort.s32DevId = pstChnPort->u32DevId;
        stRgnChnPort.s32ChnId = pstChnPort->u32ChnId;
        stRgnChnPort.s32PortId = pstChnPort->u32PortId;
        bVar4 = 0;
        while ( 1 )
        {
            v3 = (u32)bVar4;
            MVar2 = 0;
            if (pstOsdBuf->u8OsdBufCnt <= v3)
                break;
            CamOsMemset(&stChnPortParam,0,0x48);
            CamOsMemset(&stFrontBufInfo,0,0x20);
            stChnPortParam.bShow = 1;
            pMVar5 = &pstOsdBuf->astOsdBuf[v3].stOsdAlphaAttr;
            stChnPortParam.stCoverChnPort.eAreaType = pstOsdBuf->astOsdBuf[v3].u32X;
            stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode = pstOsdBuf->astOsdBuf[v3].stOsdAlphaAttr.eAlphaMode;
            stChnPortParam.stOsdChnPort.stPoint.u32Y = pstOsdBuf->astOsdBuf[v3].u32Y;
            stChnPortParam.u32Layer = 0;
            if (stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode == E_MI_RGN_PIXEL_ALPHA)
            {
                if (pstOsdBuf->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ARGB1555)
                {
                    DBG_ERR(1379, "Alpha Mode: %d,not support pixel %d \n", pMVar5->eAlphaMode, pstOsdBuf->ePixelFormat);
                    goto LAB_60009bd6;
                }
                stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha = pstOsdBuf->astOsdBuf[v3].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha;
                stChnPortParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = pstOsdBuf->astOsdBuf[v3].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha;
            }
            else
            {
                if (stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode != E_MI_RGN_CONSTANT_ALPHA )
                {
                    DBG_ERR(1393, "Error Alpha Mode: %d\n", pMVar5->eAlphaMode);
                    return MI_ERR_SCL_ILLEGAL_PARAM;
                }
                *(u8 *)((char *)&stChnPortParam.stFrameChnPort.stRect.u32Height + 0) = pstOsdBuf->astOsdBuf[v3].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha;
            }
            stFrontBufInfo.phyAddr = pstOsdBuf->astOsdBuf[v3].phyAddr;
            stFrontBufInfo.stSize.u32Width = pstOsdBuf->astOsdBuf[v3].u32Width;
            stFrontBufInfo.stSize.u32Height = pstOsdBuf->astOsdBuf[v3].u32Height;
            stFrontBufInfo.u32Stride = pstOsdBuf->astOsdBuf[v3].u32Stride;
            MI_SCL_TRANS_SysPixelToRgnPixel(pstOsdBuf->ePixelFormat,&stFrontBufInfo.eFmt);
            DBG_INFO(1405, "OsdBufCnt %d, OsdBufNum %d, Pixel %d, ChnPort(%d,%d,%d,%d)\n", (u32)pstOsdBuf->u8OsdBufCnt, v3, pstOsdBuf->ePixelFormat, stRgnChnPort.eModId, stRgnChnPort.s32DevId, stRgnChnPort.s32ChnId, stRgnChnPort.s32PortId);
            v2 = (void *)(u32)stChnPortParam.bShow;
            DBG_INFO(1408, "ChnPortParam(show %d,stPoint[%d,%d],Layer %d,AlphaMode %d,Argb1555Alpha[%d,%d],AlphaAttr %d,)\n", (int)v2, stChnPortParam.stFrameChnPort.stRect.s32X, stChnPortParam.stFrameChnPort.stRect.s32Y, stChnPortParam.u32Layer, stChnPortParam.stOsdChnPort.stOsdAlphaAttr.eAlphaMode, (u32)(u8)*(u8 *)((char *)&stChnPortParam.stFrameChnPort.stRect.u32Height + 0), (u32)(u8)*(u8 *)((char *)&stChnPortParam.stFrameChnPort.stRect.u32Height + 1), (u32)(u8)*(u8 *)((char *)&stChnPortParam.stFrameChnPort.stRect.u32Height + 0));
            DBG_INFO(1413, "FrontBufInfo(phyAddr 0x%px,stSize [%d,%d],u32Stride %d, eFmt %d)\n", stFrontBufInfo.phyAddr, stFrontBufInfo.stSize.u32Width, stFrontBufInfo.stSize.u32Height, stFrontBufInfo.u32Stride, stFrontBufInfo.eFmt);
            MVar2 = (*stWm.fpUpdateFbInfo)(bVar4,&stRgnChnPort,&stChnPortParam,&stFrontBufInfo);
            if (MVar2 == MI_ERR_RGN_ILLEGAL_PARAM)
                return MI_ERR_SCL_ILLEGAL_PARAM;
            if (MVar2 == MI_ERR_RGN_NOT_SUPPORT)
                goto LAB_60009bd6;
            bVar4 = bVar4 + 1;
        }
    }
    else
    {
        DBG_ERR(1340, "Get Rgn Window Manger Fail!\n");
    LAB_60009bd6:
        MVar2 = MI_ERR_SCL_NOT_SUPPORT;
    }
    return MVar2;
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
        DBG_ERR(1458, "Get Rgn Window Manger Fail!\n");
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

static void _MI_SCL_DRVCFG_SetProcessHandShakeCfg(MHalVideoBufferInfo_t *pVideoBufIno, MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo, MI_U16 u16FrameIdx, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    MI_U32 MVar5;
    u32 uVar6;
    int iVar7;

    iVar2 = (int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
    iVar7 = (int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
    MVar5 = pstOutputBuffInfo->u32BufSize;
    pVideoBufIno->u16FrameIdx = u16FrameIdx;
    uVar6 = (MVar5 + iVar7) - iVar2;
    uVar4 = iVar2 - iVar7;
    pVideoBufIno->u16RingBufHeight = pstOutputBuffInfo->stBufferRect.u16Height;
    uVar1 = (u32)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
    iVar2 = *(int *)((int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr + 4);
    *(u32 *)pVideoBufIno->u64PhyRingStartAddr = uVar1;
    *(int *)((int)pVideoBufIno->u64PhyRingStartAddr + 4) = iVar2;
    *(u32 *)pVideoBufIno->u64PhyEndAddr = uVar1 + uVar4;
    *(u32 *)((int)pVideoBufIno->u64PhyEndAddr + 4) = iVar2 + (u32)((u32)(uVar1) + (u32)(uVar4) < (u32)(uVar1));
    uVar1 = (u32)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
    iVar2 = *(int *)((int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr + 0xc);
    *(u32 *)(pVideoBufIno->u64PhyRingStartAddr + 1) = uVar1;
    *(int *)((int)pVideoBufIno->u64PhyRingStartAddr + 0xc) = iVar2;
    *(u32 *)(pVideoBufIno->u64PhyEndAddr + 1) = uVar1 + uVar6;
    *(u32 *)((int)pVideoBufIno->u64PhyEndAddr + 0xc) = iVar2 + (u32)((u32)(uVar1) + (u32)(uVar6) < (u32)(uVar1));
    pVideoBufIno->u16ChnIdx = (MI_U16)pstChnRes->chnId;
    uVar3 = *(u32 *)((int)pstOutputBuffInfo->phyFbcTableAddr + 4);
    *(int *)pVideoBufIno->u64HeaderBaseAddr = (int)pstOutputBuffInfo->phyFbcTableAddr[0];
    *(u32 *)((int)pVideoBufIno->u64HeaderBaseAddr + 4) = uVar3;
    uVar3 = *(u32 *)((int)pstOutputBuffInfo->phyFbcTableAddr + 0xc);
    *(int *)(pVideoBufIno->u64HeaderBaseAddr + 1) = (int)pstOutputBuffInfo->phyFbcTableAddr[1];
    *(u32 *)((int)pVideoBufIno->u64HeaderBaseAddr + 0xc) = uVar3;
    *(u32 *)(pVideoBufIno->u64HeaderBaseAddr + 2) = 0;
    *(u32 *)((int)pVideoBufIno->u64HeaderBaseAddr + 0x14) = 0;
    *(MI_U32 *)pVideoBufIno->u64HeaderSize = pstOutputBuffInfo->u32FbcTableSize[0];
    *(u32 *)((int)pVideoBufIno->u64HeaderSize + 4) = 0;
    MVar5 = pstOutputBuffInfo->u32FbcTableSize[1];
    *(u32 *)(pVideoBufIno->u64HeaderSize + 2) = 0;
    *(u32 *)((int)pVideoBufIno->u64HeaderSize + 0x14) = 0;
    *(MI_U32 *)(pVideoBufIno->u64HeaderSize + 1) = MVar5;
    *(u32 *)((int)pVideoBufIno->u64HeaderSize + 0xc) = 0;
}

MI_S32 MI_SCL_DRVCFG_OutputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    int iVar1;
    u64 uVar2;
    MI_U16 MVar3;
    u32 uVar5;
    MI_U32 v11;
    u32 uVar6;
    u32 v9;
    MI_SCL_CHANNEL v6;
    MHalVpeSclOutputPortBufferConfig_t *pMVar7;
    MHalVpeSclOutputBufferConfig_t *pMVar8;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar9;
    MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo;
    u32 uVar10;
    MI_SCL_DEV MVar11;
    int v2;
    MI_SYS_BufInfo_t **ppMVar12;
    s64 lVar13;
    MI_U32 v7;
    MI_U16 u16RingBufHeight;
    MI_U32 u32FrameIndex;
    CamOsTimespec_t stTime1;

    pstOutputBuffInfo = &pstChnRes->stOutputPortRes[0].stOutputBufferInfo;
    v2 = 0;
    ppMVar12 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        u32FrameIndex = 0;
        u16RingBufHeight = 0;
        uVar10 = (u32)(u8)pstOutputBuffInfo[-1].stPlaneBuffInfo[7].u32Stride[0];
        if ((*ppMVar12 == NULL) || (pstOutputTask->bRewindOutputPortBuf[v2] != 0))
        {
            if ((uVar10 < 0xb) && (((s8)pstOutputBuffInfo[-1].stPlaneBuffInfo[7].phyAddr[1] == 0 && (pstChnRes->astHalPipeRes[uVar10].stAttr.bCropEn == 1))))
            {
                pstChnRes->astHalPipeRes[uVar10].stAttr.bCropEn = 0;
                DBG_KMSG(1621, "Dev%d chn %d, PreCropConfig mhalport%d realcrop enable %d\n", pstChnRes->devId, (u32)pstOutputTask->u16ChnId, uVar10, (u32)pstChnRes->astHalPipeRes[uVar10].stAttr.bCropEn);
            }
        }
        else
        {
            pstChnRes->bUseDMA = 1;
            if (10 < uVar10)
                MI_SYS_Proc_BugOn(0x611);
            HAL_SCL_PLATFORM_GetFrameIndex(pstChnRes->astHalPipeRes[uVar10].stAttr.eWdmaType,(*ppMVar12)->u32SequenceNumber, &u32FrameIndex);
            pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].bEn = 1;
            pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u16FrameIdx = (MI_U16)u32FrameIndex ;
            pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u32Stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u32Stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u32Stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
            uVar5 = *(u32 *)((int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr + 4);
            pMVar7 = pstChnRes->pstSclOutBuffConfig->stCfg + uVar10;
            *(int *)pMVar7->stBufferInfo.u64PhyAddr = (int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
            *(u32 *)((int)pMVar7->stBufferInfo.u64PhyAddr + 4) = uVar5;
            pMVar8 = pstChnRes->pstSclOutBuffConfig;
            uVar5 = *(u32 *)((int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr + 0xc);
            *(int *)(pMVar8->stCfg[uVar10].stBufferInfo.u64PhyAddr + 1) = (int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
            *(u32 *)((int)pMVar8->stCfg[uVar10].stBufferInfo.u64PhyAddr + 0xc) = uVar5;
            pMVar8 = pstChnRes->pstSclOutBuffConfig;
            uVar5 = *(u32 *)((int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr + 0x14);
            *(int *)(pMVar8->stCfg[uVar10].stBufferInfo.u64PhyAddr + 2) = (int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[2];
            *(u32 *)((int)pMVar8->stCfg[uVar10].stBufferInfo.u64PhyAddr + 0x14) = uVar5;
            if (*(u16 *)((int)&pstOutputBuffInfo[1].ePhylayoutType + 2) == 4)
            {
                MI_SCL_DRVCFG_GetRingLineCnt((MI_U16)pstOutputBuffInfo[1].stPlaneBuffInfo[6].u32Stride[1], pstOutputBuffInfo->eRam,pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->stBufferRect.u16Height,&u16RingBufHeight);
                pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u16RingBufHeight = u16RingBufHeight;
                if (pstOutputTask->eRam == E_MI_SYS_NONE)
                {
                    DBG_ERR(1582, "scl %d, realtime mode not sram addr \n", v2);
                    pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].bEn = 0;
                }
            }
            else
            {
                if (pstChnRes->astHalPipeRes[uVar10].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                {
                    pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u16RingBufStartLine = 0;
                    pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo.u16RingBufHeight = pstOutputBuffInfo->stBufferRect.u16Height;
                }
                _MI_SCL_DRVCFG_SetProcessHandShakeCfg(&pstChnRes->pstSclOutBuffConfig->stCfg[uVar10].stBufferInfo,pstOutputBuffInfo, (MI_U16)u32FrameIndex,pstChnRes);
            }
            MVar11 = pstChnRes->devId;
            pMVar9 = gp_stSclModDbgParams->pstModuleDbgAttr;
            MVar3 = MI_SCL_DRVCFG_ReadFence(g_stSclModRes.stDevRes[MVar11].pstCmdQInf);
            uVar10 = (u32)MVar3;
            CamOsGetMonotonicTime(&stTime1);
            if ((int)(pMVar9->stDevDbgAttr[MVar11].u32Dbglev << 0x1c) < 0)
            {
                v11 = pstOutputBuffInfo->u32BufSize;
                uVar5 = (u32)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
                uVar6 = *(u32 *)((int)pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr + 4);
                v9 = (u32)pstOutputTask->u16TaskFence;
                v6 = pstChnRes->chnId;
                MVar11 = pstChnRes->devId;
                uVar2 = (u64)(u32)stTime1.nSec;
                iVar1 = *(u32 *)((char *)&stTime1.nSec + 4) * 1000000;
                v7 = u32FrameIndex;
                lVar13 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
                SCL_DBG_PRINT("[%s]:[%d]t:%llu Pro Dev%d, chn:%d,SFidx: 0x%x, Hfs: %d, Sfs: %d, Phy: 0x%llx Sz:0x%x\n", __FUNCTION__, 0x643, lVar13 + (((u64)(u32)(iVar1 + (int)(uVar2 * 1000000 >> 0x20)) << 32) | (u32)((int)(uVar2 * 1000000))), MVar11, v6, v7, uVar10, v9, (((u64)(u32)(uVar6) << 32) | (u32)(uVar5)), v11);
            }
        }
        v2 = v2 + 1;
        pstOutputBuffInfo = (MI_SCL_IMPL_CommonBuffInfo_t *)&pstOutputBuffInfo[1].eRam;
        ppMVar12 = ppMVar12 + 1;
    } while (v2 != 3);
    return 0;
}

MI_S32 MI_SCL_DRVCFG_SetDevSquenceNumber(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_SendMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalVpeSclMessageType_e eMsgType)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_WaitDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    MI_SCL_DRVCFG_TsemDown();
    if (HAL_SCL_CHIP_WaitDone(pstChnRes) != 1)
    {
        DBG_ERR(1699, "exec function failed\n");
    }
    else
        DBG_INFO(1699, "exec function pass\n");
    MI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_U16 MI_SCL_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value;

    u16Value = 0;
    (*cmdinf->MHAL_CMDQ_ReadDummyRegCmdq)(cmdinf,&u16Value);
    return u16Value;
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
    MI_SCL_DRVCFG_ClearDvFifo(NULL,pvCtx);
    HAL_SCL_CHIP_SwReset(0,pvCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    return 1;
}

MI_S32 MI_SCL_DRVCFG_ResetDev(MI_SCL_IMPL_DevRes_t *pstDevRes, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    MI_U32 MVar1;
    CamOsRwsem_t **pppvVar2;
    MI_SCL_IMPL_ChnRes_t *pvCtx;
    u32 uVar4;
    MI_SCL_IMPL_ChnRes_t **ppMVar5;
    MI_SCL_IMPL_SourceSelect_e MVar6;
    CamOsRwsem_t **pppvVar3;

    pppvVar2 = pstDevRes->pstChnnRwMutex;
    do
    {
        pppvVar3 = pppvVar2 + 1;
        CamOsRwsemDownRead(*pppvVar2);
        pppvVar2 = pppvVar3;
    } while (pppvVar3 != (CamOsRwsem_t **)&pstDevRes->multiDevId);
    MVar6 = E_MI_SCL_SRC_FROM_INVALID;
    ppMVar5 = pstDevRes->pstChnRes;
    for (uVar4 = 0; uVar4 < gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2; uVar4 = uVar4 + 1)
    {
        pvCtx = *ppMVar5;
        if (pvCtx != NULL)
        {
            if (pvCtx->eSrcSelect != MVar6)
            {
                MI_SCL_DRVCFG_Reset(pvCtx);
                MVar6 = pvCtx->eSrcSelect;
            }
            MVar1 = CamOsAtomicRead(&pvCtx->stAtomTask);
            pvCtx->u32ResetDropCnt = MVar1;
        }
        ppMVar5 = ppMVar5 + 1;
    }
    _MI_SCL_DRVCFG_ResumeSwInitial(pstDevRes);
    pppvVar2 = pstDevRes->pstChnnRwMutex;
    do
    {
        pppvVar3 = pppvVar2 + 1;
        CamOsRwsemUpRead(*pppvVar2);
        pppvVar2 = pppvVar3;
    } while (pppvVar3 != (CamOsRwsem_t **)&pstDevRes->multiDevId);
    return 0;
}

MI_S32 MI_SCL_DRVCFG_GetQpHistogram(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_PORT portId)
{
    u32 uVar2;
    u32 uVar3;
    int v8;
    MHalVpeDmaPort_e MVar4;
    int v7;
    u64 uVar5;
    MI_U32 u32Histogram;

    u32Histogram = 0;
    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_GetQpHistogram(pstChnRes->stOutputPortRes[portId].eMhalDmaPortId,&u32Histogram);
    MI_SCL_DRVCFG_TsemUp();
    MVar4 = pstChnRes->stOutputPortRes[portId].eMhalDmaPortId;
    uVar3 = (u32)pstChnRes->stOutputPortRes[portId].stHVSPInSize.u16Height;
    v7 = uVar3 * pstChnRes->stOutputPortRes[portId].stHVSPInSize.u16Width;
    uVar2 = (u32)pstChnRes->astHalPipeRes[MVar4].stAttr.stSize.u16Height;
    if (uVar3 <= uVar2)
        uVar2 = uVar3;
    v8 = (uVar2 - 1) * (u32)pstChnRes->astHalPipeRes[MVar4].stAttr.stSize.u16Width;
    uVar2 = v8 + v7;
    if (uVar2 == 0)
    {
        DBG_ERR(1816, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize ==0\n", pstChnRes->stOutputPortRes[portId].eMhalDmaPortId, (u32)pstChnRes->stOutputPortRes[portId].stHVSPInSize.u16Width, (u32)pstChnRes->stOutputPortRes[portId].stHVSPInSize.u16Height, (u32)pstChnRes->astHalPipeRes[MVar4].stAttr.stSize.u16Width, (u32)pstChnRes->astHalPipeRes[MVar4].stAttr.stSize.u16Height, v7, v8);
    }
    else
    {
        pstChnRes->stOutputPortRes[portId].u32LastQpHistogram = pstChnRes->stOutputPortRes[portId].u32QpHistogram;
        uVar5 = ((u64)((((u64)(u32)(u32Histogram >> 0x16) << 32) | (u32)(u32Histogram << 10))) / (u64)((u64)uVar2));
        pstChnRes->stOutputPortRes[portId].u32QpHistogram = (MI_U32)uVar5;
    }
    DBG_INFO(1822, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize %d, Histogram %d, Gardient %d\n", pstChnRes->stOutputPortRes[portId].eMhalDmaPortId, (u32)pstChnRes->stOutputPortRes[portId].stHVSPInSize.u16Width, (u32)pstChnRes->stOutputPortRes[portId].stHVSPInSize.u16Height, (u32)pstChnRes->astHalPipeRes[MVar4].stAttr.stSize.u16Width, (u32)pstChnRes->astHalPipeRes[MVar4].stAttr.stSize.u16Height, v7, v8, uVar2, u32Histogram, pstChnRes->stOutputPortRes[portId].u32QpHistogram);
    return 0;
}

MI_S32 MI_SCL_DRVCFG_Process(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bRegFlip, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    MHalVpeDmaPort_e enPortId;
    MI_SCL_IMPL_ChnRes_t *pMVar1;

    MI_SCL_DRVCFG_TsemDown();
    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    pMVar1 = pstChnRes;
    do
    {
        if ((1 << (enPortId & 0xff) & pstChnRes->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            if (pMVar1->astHalPipeRes[0].bChange != 0)
            {
                MI_SCL_TRANS_GetPlaneNum(pMVar1->astHalPipeRes[0].stAttr.eFormat,pMVar1->astHalPipeRes[0].stAttr.eCompress ,&pMVar1->astHalPipeRes[0].u16Plane);
                MI_SCL_DRVGETCFG_DdaCfg(enPortId,pstChnRes);
                MI_SCL_DRVGETCFG_HvspCfg(enPortId,pstChnRes);
                HAL_SCL_CHIP_MirFlip(enPortId,pstChnRes);
                HAL_SCL_CHIP_Dma(enPortId,pstChnRes);
                HAL_SCL_CHIP_Size(enPortId,pstChnRes);
                pMVar1->astHalPipeRes[0].bChange = 0;
            }
            if (enPortId < E_MHAL_SCL_OUTPUT_PORT3)
                HAL_SCL_CHIP_DvFifoWrite((u16)(u8)pstChnRes->pstSclOutBuffConfig->stCfg[10].stBufferInfo.u16TaskFence ,enPortId,pstChnRes,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            MI_SCL_DRVGETCFG_BufCfg(enPortId,pstChnRes);
        }
        enPortId = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
        pMVar1 = (MI_SCL_IMPL_ChnRes_t *)&pMVar1->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
    } while (enPortId != E_MHAL_SCL_PORT_MAX);
    HAL_SCL_CHIP_Process(pstChnRes,bRegFlip);
    MI_SCL_DRVCFG_TsemUp();
    return 0;
}

MHalVpeIrqStatus_e MI_SCL_DRVCFG_CheckIrq(MHalVpeSclIrq_t *pCfg)
{
    MI_BOOL MVar1;
    MHalSclInputPortMode_e MVar2;
    MHalVpeIrqStatus_e MVar3;
    HAL_SCL_COMMON_InModeType_e enHalInMode;
    MI_SCL_IMPL_IrqType_e enIrq;
    u32 uVar4;
    MHalVpeIrqStatus_e MVar5;
    MI_SCL_IMPL_DropFenceInfo_t *pMVar6;
    u32 uVar7;
    MI_U64 u64CurTime;
    MI_U64 MVar8;
    u32 local_40;
    u32 local_3c;
    MI_U64 u64Bit;

    MVar2 = pCfg->enInputMode;
    if (MVar2 == E_MHAL_SCL_INPUT_MODE_ISP)
    {
        enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP;
        if (pCfg->enInputDevNum != E_MHAL_SCL_INPUT_DEVICE_0)
            enHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
    }
    else if (MVar2 == E_MHAL_SCL_INPUT_MODE_VIF)
    {
        if (pCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)
        {
            enHalInMode = E_HAL_SCL_COMMON_INMODE_VIF;
        }
        else
            enHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
    }
    else if (MVar2 == E_MHAL_SCL_INPUT_MODE_RDMA)
    {
        if (pCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)
        {
            enHalInMode = E_HAL_SCL_COMMON_INMODE_RDMA;
        }
        else if (pCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_1)
        {
            enHalInMode = E_HAL_SCL_COMMON_INMODE_RDMA1;
        }
        else
            enHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
    }
    else
        enHalInMode = E_HAL_SCL_COMMON_INMODE_MAX;
    u64Bit = 0;
    u64CurTime = HAL_SCL_UTILITY_GetTimeStamp();
    uVar4 = 0;
    uVar7 = 0;
    enIrq = E_MI_SCL_IMPL_IRQ_VSYNC;
    MVar5 = E_MHAL_SCL_IRQ_NONE;
    MVar8 = HAL_SCL_IRQ_GetFlag(enHalInMode);
    pMVar6 = g_stSclModRes.stDevRes[0].stSclDropFence + enHalInMode * 0x16 + -7;
    do
    {
        MVar1 = HAL_SCL_IRQ_GetIrqBit(enIrq,enHalInMode,&u64Bit);
        if (MVar1 == 0)
        {
            MVar5 = E_MHAL_SCL_IRQ_NONE;
            goto LAB_60004a0e;
        }
        local_40 = (u32)MVar8;
        local_40 = (u32)g_stSclModRes.astIrqInfo[enHalInMode].u64CheckBit & local_40;
        local_3c = (u32)(MVar8 >> 0x20);
        local_3c = *(u32 *)((int)&g_stSclModRes.astIrqInfo[enHalInMode].u64CheckBit + 4) & local_3c;
        if ((*(u32 *)((char *)&u64Bit + 4) & local_3c) != 0 || ((u32)u64Bit & local_40) != 0)
        {
            uVar4 = uVar4 | local_40;
            uVar7 = local_3c | uVar7;
            if (enIrq == E_MI_SCL_IMPL_IRQ_VSYNC)
            {
                MVar3 = E_MHAL_SCL_IRQ_VSYNC;
            }
            else if (enIrq == E_MI_SCL_IMPL_IRQ_DONE)
            {
                MVar3 = E_MHAL_SCL_IRQ_FRAMEDONE;
            }
            else if (enIrq == E_MI_SCL_IMPL_IRQ_CRC_FAIL)
            {
                MVar3 = E_MHAL_SCL_IRQ_CRC_FAIL;
            }
            else
                MVar3 = E_MHAL_SCL_IRQ_DOUBLE_VSYNC;
            MVar5 = MVar5 | MVar3;
            *(short *)((int)(pMVar6 + 0x160) + 2) = *(short *)((int)(pMVar6 + 0x160) + 2) + 1;
            if (enIrq == E_MI_SCL_IMPL_IRQ_VSYNC)
            {
                g_stSclModRes.astIrqInfo[enHalInMode].stIrqSt.u64VsyncTime = u64CurTime;
            }
            else if (enIrq == E_MI_SCL_IMPL_IRQ_DONE)
                _MI_SCL_DRVCFG_CalcVsyncDiffDoneTime(&g_stSclModRes.astIrqInfo[enHalInMode].stIrqSt,u64CurTime);
        }
        enIrq = enIrq + E_MI_SCL_IMPL_IRQ_DONE;
        pMVar6 = (MI_SCL_IMPL_DropFenceInfo_t *)&pMVar6->u16DropFence;
    } while (enIrq != E_MI_SCL_IMPL_IRQ_MAX);
    HAL_SCL_IRQ_SetIrqClear(enHalInMode,(((u64)(u32)(uVar7) << 32) | (u32)(uVar4)));
LAB_60004a0e:
    return MVar5;
}

MI_BOOL MI_SCL_DRVCFG_PatgenConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, const MHalVpeSclPatgenConfig_t *pPtgenCfg)
{
    MHalVpeSclPatgenConfig_t *pPtgenCfg_00;

    pPtgenCfg_00 = &pstChnRes->stHalTopRes.stPatCfg;
    MI_SCL_DRVCFG_TsemDown();
    CamOsMemcpy(pPtgenCfg_00,pPtgenCfg,0xc);
    if ((pstChnRes->stHalTopRes.stPatCfg.stSize.u16Width == 0) || (pstChnRes->stHalTopRes.stPatCfg.stSize.u16Height == 0))
        CamOsMemcpy(&pstChnRes->stHalTopRes.stPatCfg.stSize, &pstChnRes->astHalPipeRes[10].stAttr.stSize,4);
    HAL_SCL_CHIP_SetPatGen(pstChnRes,pPtgenCfg_00);
    MI_SCL_DRVCFG_TsemUp();
    return 1;
}

MI_BOOL MI_SCL_DRVCFG_MapConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    return TRUE;
}

static void _MI_SCL_DRVCFG_SetDevIrqEn(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_BOOL bEn)
{
    u32 uVar1;
    MI_SCL_IMPL_ModuleRes_t *pMVar2;

    pMVar2 = &g_stSclModRes;
    uVar1 = 0;
    do
    {
        if ((1 << (uVar1 & 0xff) & pstDevRes->u32SclSrcMask) != 0)
        {
            pMVar2->stSclIsrAttr[0].stMhalIrqCfg.u8En = bEn;
            _MI_SCL_DRVCFG_EnableIrq(&pMVar2->stSclIsrAttr[0].stMhalIrqCfg);
        }
        uVar1 = uVar1 + 1;
        pMVar2 = (MI_SCL_IMPL_ModuleRes_t *)(pMVar2->stDevRes[0].pstChnRes + 5);
    } while (uVar1 != 0xb);
}

MI_BOOL MI_SCL_DRVCFG_Suspend(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    u32 uVar1;

    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_McgEnCltr(0,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_CHIP_HwDeinit();
    _MI_SCL_DRVCFG_SetDevIrqEn(pstDevRes,0);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1,0);
    for (uVar1 = 0; uVar1 < pstDevRes->u32BindMringH26x; uVar1 = uVar1 + 1)
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,0);
    HAL_SCL_CHIP_McgEnCltr(1,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    if (g_stSclModRes.u32BindHwAutoSyncLdc != 0)
        HAL_SCL_CHIP_SetFclkGate(1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MI_SCL_DRVCFG_TsemUp();
    return 1;
}

MI_BOOL MI_SCL_DRVCFG_Resume(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    u32 uVar1;

    MI_SCL_DRVCFG_TsemDown();
    HAL_SCL_CHIP_McgEnCltr(0,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_IRQ_Init();
    _MI_SCL_DRVCFG_SetDevIrqEn(pstDevRes,1);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1,1);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,1);
    HAL_SCL_CHIP_HwInit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,0);
    MI_SCL_DRVCFG_ClearDvFifo(pstDevRes,NULL);
    _MI_SCL_DRVCFG_ResumeSwInitial(pstDevRes);
    for (uVar1 = 0; uVar1 < pstDevRes->u32BindMringH26x; uVar1 = uVar1 + 1)
        MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,1);
    HAL_SCL_CHIP_McgEnCltr(1,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    if (g_stSclModRes.u32BindHwAutoSyncLdc != 0)
        HAL_SCL_CHIP_SetFclkGate(0,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
    MI_SCL_DRVCFG_TsemUp();
    return 1;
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

MI_S32 MI_SCL_DRVCFG_UpdateAndKickOffPriCmdq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_U16 u16TaskFence)
{
    return 0;
}

MI_S32 MI_SCL_DRVCFG_ChnInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    void *pvVar1;
    MI_S32 MVar2;

    MVar2 = 0;
    pstChnRes->stHalTopRes.u32TblCnt = 0;
    pvVar1 = CamOsMemAlloc(8000);
    pstChnRes->stHalTopRes.pvInquireTbl = pvVar1;
    if (pvVar1 == NULL)
    {
        DBG_ERR(2249, "null pointer err\n");
        MVar2 = -0x5fdddffa;
    }
    else
        CamOsMemset(pvVar1,0,8000);
    return MVar2;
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
    HAL_SCL_CHIP_McgEnCltr(0,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_Init();
    HAL_SCL_IRQ_Init();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1,1);
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,1);
    HAL_SCL_CHIP_HwInit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,0);
    MI_SCL_DRVCFG_ClearDvFifo(NULL,NULL);
    HAL_SCL_CHIP_McgEnCltr(1,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    return 0;
}

MI_S32 MI_SCL_DRVCFG_DeInit(void)
{
    HAL_SCL_CHIP_McgEnCltr(0,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_CHIP_HwDeinit();
    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_FCLK1,0);
    HAL_SCL_IRQ_Deinit();
    HAL_SCL_UTILITY_Deinit();
    HAL_SCL_CHIP_McgEnCltr(1,E_MHAL_SCL_PORT_MAX,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    CamOsMemset(g_stSclModRes.astIrqInfo,0,0x160);
    return 0;
}

static MI_U8 MI_SCL_DRVCFG_AllocPlatformAttr(void)
{
    MI_U8 MVar1;
    MI_SCL_IMPL_PlatformAttr_t *pMVar2;
    void *pvVar3;

    if (g_stSclModRes.pstSclPlatformAttr == NULL)
    {
        pMVar2 = CamOsMemAlloc(0x84);
        g_stSclModRes.pstSclPlatformAttr = pMVar2;
        if (pMVar2 == NULL)
        {
            DBG_ERR(2311, "[%s @ %d] alloc device res fail\n", "MI_SCL_DRVCFG_AllocPlatformAttr", 0x907);
        }
        else
        {
            pvVar3 = (void *)HAL_SCL_MODULE_GetDevNodeHandle();
            pMVar2->pDevNodeHandle = pvVar3;
            if (pvVar3 == NULL)
            {
                DBG_ERR(2322, "[%s @ %d] Get device node fail\n", "MI_SCL_DRVCFG_AllocPlatformAttr", 0x912);
            }
            else
            {
                pvVar3 = sstar_clk_get(pvVar3,0);
                pMVar2->stSclClkDescript[0].pSclClkHandle = pvVar3;
                if (pvVar3 != NULL)
                {
                    pvVar3 = sstar_clk_get(pMVar2->pDevNodeHandle,1);
                    pMVar2->stSclClkDescript[1].pSclClkHandle = pvVar3;
                    if (pvVar3 != NULL)
                        goto LAB_60001e70;
                }
                DBG_ERR(2334, "[%s @ %d] Get Clk Handle fail\n", "MI_SCL_DRVCFG_AllocPlatformAttr", 0x91e);
            }
        }
        if (g_stSclModRes.pstSclPlatformAttr != NULL)
        {
            CamOsMemRelease(g_stSclModRes.pstSclPlatformAttr);
            g_stSclModRes.pstSclPlatformAttr = NULL;
        }
        MVar1 = 1;
    }
    else
    {
    LAB_60001e70:
        MVar1 = 0;
    }
    return MVar1;
}

static void _MI_SCL_DRVCFG_ReleasePlatformAttr(void)
{
    CamOsMemRelease(g_stSclModRes.pstSclPlatformAttr);
    g_stSclModRes.pstSclPlatformAttr = NULL;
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
    MI_SCL_IMPL_PlatformAttr_t *pMVar1;
    u32 uVar2;
    void *p0;
    u32 uVar4;
    int iVar5;
    MI_U32 *pMVar6;
    int v2;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar7;
    MI_U32 *pMVar8;

    pMVar1 = g_stSclModRes.pstSclPlatformAttr;
    v2 = 0;
    pMVar6 = (g_stSclModRes.pstSclPlatformAttr)->stSclClkDescript[0].au32ClkRateHz;
    pMVar7 = gp_stSclModDbgParams->pstModuleDbgAttr;
    while ( 1 )
    {
        uVar2 = sstar_clk_get_num_parents((void *)pMVar6[9]);
        pMVar6[8] = uVar2;
        if (8 < uVar2)
        {
            DBG_ERR(2386, "eClkType %d MaxClkIdx %d, over range %d\n", v2, pMVar1->stSclClkDescript[v2].u32MaxClkIdx, 8);
            return;
        }
        pMVar8 = pMVar6;
        for (uVar2 = 0; uVar2 < pMVar6[8]; uVar2 = uVar2 + 1)
        {
            p0 = sstar_clk_get_parent_by_index((void *)pMVar6[9],(u16)uVar2);
            if (p0 == NULL)
            {
                DBG_ERR(2396, "pClkHandle NULL pointer! Set max to [%d]\n", uVar2);
                pMVar1->stSclClkDescript[v2].u32MaxClkIdx = uVar2;
                return;
            }
            uVar4 = sstar_clk_get_rate(p0);
            *pMVar8 = uVar4;
            pMVar8 = pMVar8 + 1;
        }
        if (v2 == 0)
        {
            iVar5 = sstar_clk_get_od_shift(pMVar1->stSclClkDescript[0].pSclClkHandle);
            if (iVar5 == -1)
            {
                DBG_WRN(2411, "eClkType %d ,get_od_shift fail \n", 0);
            }
            else
                sstar_clk_set_max_rate(pMVar1->stSclClkDescript[0].pSclClkHandle, pMVar1->stSclClkDescript[0].au32ClkRateHz[iVar5]);
        }
        pMVar6[0xb] = *pMVar6;
        ((MI_SCL_IMPL_ClkConfig_t *)(pMVar6 + 0xc))->u32CurClkRateHz = *pMVar6;
        pMVar6 = pMVar6 + 0xe;
        if (v2 != 0)
            break;
        v2 = 1;
    }
    if (pMVar7->stFclk1Cfg.u32CurClkRateHz == 0)
        return;
    MI_SCL_DRVCFG_SetClkCfg(E_MI_SCL_IMPL_CLKTYPE_FCLK1,&pMVar7->stFclk1Cfg);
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
            sstar_clk_put(pstSclClkDescript->pSclClkHandle);
            pstSclClkDescript->pSclClkHandle = NULL;
        }
    }
}

MI_U8 MI_SCL_DRVCFG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstSclClkDescript)
{
    MI_SCL_IMPL_ClkDescript_t *pMVar1;

    if (eClkType < E_MI_SCL_IMPL_CLKTYPE_MAX_NUM)
    {
        pMVar1 = (g_stSclModRes.pstSclPlatformAttr)->stSclClkDescript + eClkType;
    }
    else
        pMVar1 = NULL;
    *ppstSclClkDescript = pMVar1;
    return 0;
}

MI_U32 MI_SCL_DRVCFG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg)
{
    MI_SCL_IMPL_ClkDescript_t *pMVar1;
    MI_BOOL MVar2;
    MI_U32 MVar4;
    int iVar5;
    void *p0;
    u32 uVar6;
    MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript;

    pstSclClkDescript = NULL;
    MI_SCL_DRVCFG_GetClkDescript(eClkType,&pstSclClkDescript);
    if (pstSclClkDescript->bEn == 1)
    {
        DBG_WRN(2465, "ClkType %d,is running ,set rate need Idle\n", eClkType);
    }
    else
    {
        iVar5 = sstar_clk_set_rate(pstSclClkDescript->pSclClkHandle,pstSclClkCfg->u32CurClkRateHz);
        if (iVar5 == 0)
        {
            p0 = sstar_clk_get_parent(pstSclClkDescript->pSclClkHandle);
            pMVar1 = pstSclClkDescript;
            uVar6 = sstar_clk_get_rate(p0);
            pMVar1->u32CurClkSourceRateHz = uVar6;
            if (pstSclClkCfg->u32CurClkRateHz != pstSclClkDescript->u32CurClkSourceRateHz)
            {
                MVar2 = HAL_SCL_PLATFORM_SupportDfsClk();
                if (MVar2 == 0)
                {
                    DBG_WRN(2486, "Clk %u not support Dfs, self-adaption clk %u\n", pstSclClkCfg->u32CurClkRateHz, pstSclClkDescript->u32CurClkSourceRateHz);
                    pstSclClkCfg->u32CurClkRateHz = pstSclClkDescript->u32CurClkSourceRateHz;
                }
                else
                    sstar_clk_get_dfs_config(pstSclClkDescript->pSclClkHandle,&pstSclClkDescript->u8ExtClkNumerator, &pstSclClkDescript->u8ExtClkDenominator);
            }
            DBG_INFO(2498, "type %d dest %u = %u * %u / %u \n", eClkType, pstSclClkCfg->u32CurClkRateHz, pstSclClkDescript->u32CurClkSourceRateHz, (u32)pstSclClkDescript->u8ExtClkNumerator, (u32)pstSclClkDescript->u8ExtClkDenominator);
            CamOsMemcpy(&pstSclClkDescript->stSclClkCfg,pstSclClkCfg,4);
            MVar4 = 0;
            goto LAB_60001d3e;
        }
        DBG_ERR(2472, "ClkType %d,set rate %u fail,cur rate %d\n", eClkType, pstSclClkCfg->u32CurClkRateHz);
    }
    MVar4 = MI_ERR_SCL_NOT_SUPPORT;
LAB_60001d3e:
    return MVar4;
}

void MI_SCL_DRVCFG_ClkSetEnable(MI_SCL_IMPL_ClkType_e eClkType, MI_BOOL bEn)
{
    MI_SCL_IMPL_ClkDescript_t *pstSclClkDescript;

    pstSclClkDescript = NULL;
    MI_SCL_DRVCFG_GetClkDescript(eClkType,&pstSclClkDescript);
    if (bEn == 0)
    {
        sstar_clk_disable_unprepare(pstSclClkDescript->pSclClkHandle);
    }
    else
    {
        if (eClkType != E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF)
            MI_SCL_DRVCFG_SetClkCfg(eClkType,&pstSclClkDescript->stSclClkCfg);
        sstar_clk_prepare_enable(pstSclClkDescript->pSclClkHandle);
    }
    pstSclClkDescript->bEn = bEn;
    DBG_INFO(2531, "eClkType %d,CurClk %u,bEn %d\n", eClkType, pstSclClkDescript->stSclClkCfg.u32CurClkRateHz, (u32)bEn);
}

void MI_SCL_DRVCFG_PlatformInit(void)
{
    MI_U8 MVar1;

    MVar1 = MI_SCL_DRVCFG_AllocPlatformAttr();
    if (MVar1 == 0)
    {
        _MI_SCL_DRVCFG_IrqCfgInit();
        _MI_SCL_DRVCFG_ClkDescriptInit();
        CamOsPrintf("[%s @ %d]\n","MI_SCL_DRVCFG_PlatformInit",0x9ec);
        return;
    }
}

void MI_SCL_DRVCFG_PlatformDeInit(void)
{
    if (g_stSclModRes.pstSclPlatformAttr != NULL)
    {
        _MI_SCL_DRVCFG_ClkDescriptDeInit();
        _MI_SCL_DRVCFG_IrqCfgDeInit();
        _MI_SCL_DRVCFG_ReleasePlatformAttr();
        CamOsPrintf("[%s @ %d]\n", __FUNCTION__, 0x9f9);
        return;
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
    MHalVpeDmaPort_e enPort;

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
        MHalVpeDmaPort_e enPortId = E_MHAL_SCL_PORT_MAX;

        if ((!pstChnRes || (pstChnRes->u32NeedUseHWOutPortMask & eHwSclId))
            && (!pstDevRes || (pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & eHwSclId)))
        {
            MI_SCL_TRANS_MISclIdToMhalDmaPort(eHwSclId, &enPortId);
            if (enPortId >= E_MHAL_SCL_OUTPUT_PORT3)
            {
                DBG_ERR(2627, "mhal port %d over range %d\n", enPortId, E_MHAL_SCL_OUTPUT_PORT3);
            }
            else
            {
                HAL_SCL_CHIP_DvFifoClear(enPortId, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            }
        }
    }
}

#endif
