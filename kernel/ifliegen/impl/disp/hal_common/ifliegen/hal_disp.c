#include "hal_disp.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp_irq.h"
#include "hal_disp_st.h"
#include "hal_disp_utility.h"

#define HAL_DISP_PLANE_MAX      3
#define HAL_DISP_POLL_TIME      2000000000
#define HAL_DISP_CLEAR_CMDQ_TIME 100000

#define ALIGN_UP_DIV(x, align) (((x) + (align)-1) / (align))

#define IS_RGB_FMT(eFmt)                                                                   \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_ARGB8888 || (eFmt) == E_MI_SYS_PIXEL_FRAME_ABGR8888 \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_BGRA8888)

#define IS_YUV422_PACK_FMT(eFmt)                                                               \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)

#define IS_YUV420_SP_FMT(eFmt) \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)

#define IS_YUV_SP_FMT(eFmt) ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || IS_YUV420_SP_FMT(eFmt))

#define IS_YUV_PLANAR_FMT(eFmt) \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)

static MI_U32 _HAL_DISP_GetPlaneNum(MI_SYS_PixelFormat_e eFmt)
{
    MI_U32 u32PlaneNum;

    if (IS_YUV422_PACK_FMT(eFmt))
    {
        u32PlaneNum = 1;
    }
    else if (IS_YUV_SP_FMT(eFmt))
    {
        u32PlaneNum = 2;
    }
    else if (IS_YUV_PLANAR_FMT(eFmt))
    {
        u32PlaneNum = 3;
    }
    else if (IS_RGB_FMT(eFmt) || eFmt == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        u32PlaneNum = 1;
    }
    else
    {
        u32PlaneNum = 0;
        DISP_ERR(76, ", Not Support This Color Format: %d\n", eFmt);
    }
    return u32PlaneNum;
}

static void _HAL_DISP_GetSrRdma128BitsDiv(MI_SYS_PixelFormat_e eFmt, MI_U8 u8PlaneId, MI_U32 *pu32DivW, MI_U32 *pu32DivH)
{
    if (IS_YUV422_PACK_FMT(eFmt) || eFmt == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        *pu32DivW = u8PlaneId == 0 ? 8 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : 0;
    }
    else if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32DivW = u8PlaneId == 0 ? 16 : u8PlaneId == 1 ? 16 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : u8PlaneId == 1 ? 1 : 0;
    }
    else if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *pu32DivW = u8PlaneId == 0 ? 16 : 32;
        *pu32DivH = 1;
    }
    else if (IS_YUV420_SP_FMT(eFmt))
    {
        *pu32DivW = u8PlaneId == 0 ? 16 : u8PlaneId == 1 ? 16 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : u8PlaneId == 1 ? 2 : 0;
    }
    else if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu32DivW = u8PlaneId ? 32 : 16;
        *pu32DivH = u8PlaneId == 0 ? 1 : 2;
    }
    else if (IS_RGB_FMT(eFmt))
    {
        *pu32DivW = u8PlaneId == 0 ? 4 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : 0;
    }
    else
    {
        DISP_ERR(120, ", Wrong fmt %d\n", eFmt);
        *pu32DivW = 0;
        *pu32DivH = 0;
    }
}

static void _HAL_DISP_GetCmdqCtxByDevId(DRV_DISP_CTX_Config_t *pstDispCtx, MI_U32 u32DevId, void **pCmdqCtx)
{
    MI_U32 u32UtilityId;

    if (HAL_DISP_GetUtilityIdByDevId(u32DevId, &u32UtilityId))
    {
        *pCmdqCtx = pstDispCtx->pstCtxContain->pstHalHwContain->pvCmdqCtx[u32UtilityId];
    }
    else
    {
        *pCmdqCtx = NULL;
        DISP_ERR(138, ", DevId:%d No Utility\n", u32DevId);
    }
}

static MI_U8 _HAL_DISP_GetCmdqByDevCtx(DRV_DISP_CTX_Config_t *pstDevCtx, void **pCmdqCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDevCtx->pstCtxContain->pstDevContain[pstDevCtx->u32ContainIdx];

    _HAL_DISP_GetCmdqCtxByDevId(pstDevCtx, pstDevContain->u32DevId, pCmdqCtx);
    if (*pCmdqCtx == NULL)
    {
        bRet = 0;
        DISP_ERR(152, ", ContainId%d, DevId:%d No Cmdq Handler Init\n", pstDevCtx->u32ContainIdx, pstDevContain->u32DevId);
    }
    return bRet;
}

static MI_U8 _HAL_DISP_GetCmdqByVideoLayerCtx(DRV_DISP_CTX_Config_t *pstVidlayerCtx, void **pCmdqCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVideoLayerContain;

    pstVideoLayerContain = pstVidlayerCtx->pstCtxContain->pstVidLayerContain[pstVidlayerCtx->u32ContainIdx];
    pstDevContain = pstVideoLayerContain->pstDevCtx;
    if (pstDevContain)
    {
        _HAL_DISP_GetCmdqCtxByDevId(pstVidlayerCtx, pstDevContain->u32DevId, pCmdqCtx);
        if (*pCmdqCtx == NULL)
        {
            bRet = 0;
            DISP_ERR(175, ", ContainId:%d, VidLayerType:%d, DevId:%d No Cmdq Handler Init\n",
                     pstVidlayerCtx->u32ContainIdx, pstVideoLayerContain->eVidLayerType, pstDevContain->u32DevId);
        }
    }
    else
    {
        bRet = 0;
        *pCmdqCtx = NULL;
        DISP_ERR(183, ", VideoLayer(%d) No Bind Device \n", pstVidlayerCtx->u32ContainIdx);
    }
    return bRet;
}

static MI_U8 _HAL_DISP_GetCmdqByInputPortCtx(DRV_DISP_CTX_Config_t *pstInputPortCtx, void **pCmdqCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;

    pstInputPortContain = pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32ContainIdx];
    pstVidLayerContain = pstInputPortContain->pstVidLayerContain;
    if (pstVidLayerContain)
    {
        pstDevContain = pstVidLayerContain->pstDevCtx;
        if (pstDevContain)
        {
            _HAL_DISP_GetCmdqCtxByDevId(pstInputPortCtx, pstDevContain->u32DevId, pCmdqCtx);
            if (*pCmdqCtx == NULL)
            {
                bRet = 0;
                DISP_ERR(208, ", ContainId:%d, InputportId:%d, VidLayerType:%d, DevId:%d, No Cmdq Handler Init\n",
                         pstInputPortCtx->u32ContainIdx, pstInputPortContain->u32PortId,
                         pstVidLayerContain->eVidLayerType, pstDevContain->u32DevId);
            }
        }
        else
        {
            bRet = 0;
            *pCmdqCtx = NULL;
            DISP_ERR(217, ", VideoLayer(%d) No Bind Device \n", pstVidLayerContain->eVidLayerType);
        }
    }
    else
    {
        bRet = 0;
        *pCmdqCtx = NULL;
        DISP_ERR(225, ", Inputport(%d), VideoLayerContain is NULL\n", pstInputPortCtx->u32ContainIdx);
    }
    return bRet;
}

MI_U8 HAL_DISP_GetCmdqByCtx(void *pCtx, void **pCmdqCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U8 bRet = 1;

    if (pstDispCtx == NULL || pstDispCtx->pstCtxContain == NULL)
    {
        bRet = 0;
        *pCmdqCtx = NULL;
    }
    else
    {
        if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
        {
            bRet = _HAL_DISP_GetCmdqByDevCtx(pstDispCtx, pCmdqCtx);
        }
        else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER)
        {
            bRet = _HAL_DISP_GetCmdqByVideoLayerCtx(pstDispCtx, pCmdqCtx);
        }
        else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_INPUTPORT)
        {
            bRet = _HAL_DISP_GetCmdqByInputPortCtx(pstDispCtx, pCmdqCtx);
        }
        else
        {
            bRet = 0;
            *pCmdqCtx = NULL;
            DISP_ERR(261, ", Unknown Ctx Type %d\n", pstDispCtx->enCtxType);
        }
    }
    return bRet;
}

MI_U8 HAL_DISP_GetUtilityIdByDevId(MI_U32 u32DevId, MI_U32 *pu32UtilityId)
{
    MI_U8 bRet = 1;
    MI_U32 u32UtilityId;

    u32UtilityId = u32DevId < HAL_DISP_DEVICE_MAX ? 0 : -1;
    *pu32UtilityId = u32UtilityId;
    return bRet;
}

MI_U32 HAL_DISP_GetDeviceId(void *pstCtx, MI_U8 u8bDevContain)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pstCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = NULL;
    MI_U32 u32Dev;

    if (u8bDevContain)
    {
        pstDevContain = (DRV_DISP_CTX_DeviceContain_t *)pstCtx;
        u32Dev = pstDevContain ? pstDevContain->u32DevId : HAL_DISP_DEVICE_MAX;
    }
    else
    {
        u32Dev = pstDispCtx ? pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx]->u32DevId
                            : HAL_DISP_DEVICE_MAX;
    }
    return u32Dev;
}

MI_U32 HAL_DISP_GetInterface(void *pstCtx, MI_U8 u8bDevContain)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pstCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = NULL;
    MI_U32 u32Interface;

    if (u8bDevContain)
    {
        pstDevContain = (DRV_DISP_CTX_DeviceContain_t *)pstCtx;
        u32Interface = pstDevContain->u32Interface;
    }
    else
    {
        u32Interface =
            pstDispCtx ? pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx]->u32Interface : 0;
    }
    return u32Interface;
}

MI_U16 HAL_DISP_GetDeviceTimeGenStart(void *pstCtx, MI_U32 u32DevId)
{
    MI_U16 u16TimeGenStart = 0;
    MI_U32 u32UtilId;

    HAL_DISP_GetUtilityIdByDevId(u32DevId, &u32UtilId);
    if (g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8Deviceused
        && g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8bStartTimegen)
    {
        u16TimeGenStart = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x123C50, 0x4000);
    }
    return u16TimeGenStart;
}

MI_U32 HAL_DISP_WaitDeviceVdeDone(void *pstCtx, MI_U32 u32DevId)
{
    HAL_DISP_UTILITY_CmdqContext_t *pCmdqCtx = NULL;
    MI_U16 u16TimeGenStart;
    HAL_DISP_UTILITY_RegAccessMode_e enRiuMode;
    MI_U32 u32UtilId;

    HAL_DISP_GetUtilityIdByDevId(u32DevId, &u32UtilId);
    HAL_DISP_GetCmdqByCtx(pstCtx, (void **)&pCmdqCtx);
    u16TimeGenStart = HAL_DISP_GetDeviceTimeGenStart(pstCtx, u32DevId);
    enRiuMode = pCmdqCtx ? E_DISP_UTILITY_REG_ACCESS_CMDQ : E_DISP_UTILITY_REG_ACCESS_CPU;
    if (u16TimeGenStart)
    {
        HAL_DISP_UTILITY_WritePollCmdByType(0x123CCC, 0x0010, 0x0010, HAL_DISP_POLL_TIME, 1, pCmdqCtx, enRiuMode);
    }
    return 0;
}

void HAL_DISP_SetSwReset(MI_U8 u8Val, void *pCtx, MI_U32 u32DevId)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C00;
    if (pCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u8Val, 0x00FF, pCmdqCtx);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg, u8Val, 0x00FF, pCmdqCtx);
    }
}

void HAL_DISP_SetInterCfgDispTestCb(MI_U8 u8DispTestCb, MI_U8 u8DispGray, void *pCtx)
{
    void *pCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123C4E, u8DispTestCb ? 0x0010 : 0, 0x0010, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123C4E, u8DispGray, 0x000F, pCmdqCtx);
}

void HAL_DISP_SetTgenHtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C1E;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenFwVtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C10;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0002, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C0E;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenHsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C12;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenHsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C14;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C02;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C04;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenHfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C16;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenHfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C18;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C06;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C08;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenHdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C1A;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenHdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C1C;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C0A;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetTgenVdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C0C;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

MI_U16 HAL_DISP_GetTgenHtt(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C1E;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg) + 1;
}

MI_U16 HAL_DISP_GetTgenVtt(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C0E;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg) + 1;
}

MI_U16 HAL_DISP_GetTgenHsyncSt(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C12;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg);
}

MI_U16 HAL_DISP_GetTgenHsyncEnd(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C14;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg);
}

MI_U16 HAL_DISP_GetTgenHfdeSt(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C16;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg);
}

MI_U16 HAL_DISP_GetTgenHfdeEnd(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C18;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg);
}

MI_U16 HAL_DISP_GetTgenHdeSt(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C1A;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg);
}

MI_U16 HAL_DISP_GetTgenHdeEnd(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C1C;
    return HAL_DISP_UTILITY_R2BYTEDirect(u32Reg);
}

void HAL_DISP_SetFrameColor(MI_U8 u8R, MI_U8 u8G, MI_U8 u8B, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;
    MI_U16 u16Val;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C22;
        u16Val = u8B;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x00FF, pCmdqCtx);
    }
    if (pCmdqCtx)
    {
        u32Reg = 0x123C22;
        u16Val = u8G << 8;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0xFF00, pCmdqCtx);
    }
    if (pCmdqCtx)
    {
        u32Reg = 0x123C24;
        u16Val = u8R;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HAL_DISP_SetFrameColorForce(MI_U8 u8Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C20;
    if (pCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u8Val ? 0x0100 : 0, 0x0100, pCmdqCtx);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg, u8Val ? 0x0100 : 0, 0x0100, pCmdqCtx);
    }
}

void HAL_DISP_SetDispWinColor(MI_U8 u8R, MI_U8 u8G, MI_U8 u8B, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;
    MI_U16 u16Val;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C22;
        u16Val = u8B;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x00FF, pCmdqCtx);
    }
    if (pCmdqCtx)
    {
        u32Reg = 0x123C22;
        u16Val = u8G << 8;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0xFF00, pCmdqCtx);
    }
    if (pCmdqCtx)
    {
        u32Reg = 0x123C24;
        u16Val = u8R;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HAL_DISP_SetDispWinColorForce(MI_U8 u8Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123C20;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u8Val ? 0x0100 : 0, 0x0100, pCmdqCtx);
    }
}

void HAL_DISP_SetInputPortCrop(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain =
        pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA0, 0x0001, 0x0001, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA2, pstInputPortContain->stFrameData.au32Stride[0], 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA4, pstInputPortContain->stAttr.u16SrcHeight, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA6, pstInputPortContain->stCrop.u16X, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA8, pstInputPortContain->stCrop.u16Width, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CAA, pstInputPortContain->stCrop.u16Y, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CAC, pstInputPortContain->stCrop.u16Height, 0xFFFF, pCmdqCtx);
}

void HAL_DISP_SetDispMux(void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x1210A0;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, 0x0000, 0x00FF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x12127E;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x12126E;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121272;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121274;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121262;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121264;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121276;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121278;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121266;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x121268;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x12127A;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x12127C;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x12126A;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgVdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x12126C;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0x0FFF, pCmdqCtx);
    }
}

void HAL_DISP_SetSgRdmaCfg(MI_SYS_PixelFormat_e ePixelFormat, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U8 u8b420;
    MI_U8 u8b444;
    MI_U8 u8buvswap;
    MI_U8 u8bycswap;
    MI_U16 u16RLocation, u16GLocation, u16BLocation;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u8buvswap = ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21;
    u8bycswap = ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY;
    u8b420 = IS_YUV420_SP_FMT(ePixelFormat);
    u8b444 = IS_RGB_FMT(ePixelFormat);
    if (IS_RGB_FMT(ePixelFormat))
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C32, 0x0000, 0x0001, pCmdqCtx);
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        {
            u16BLocation = 0x0200;
            u16GLocation = 0x0C00;
            u16RLocation = 0x1000;
        }
        else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888)
        {
            u16BLocation = 0x0100;
            u16GLocation = 0x0000;
            u16RLocation = 0x2000;
        }
        else
        {
            u16BLocation = 0x0100;
            u16GLocation = 0x0800;
            u16RLocation = 0x0000;
        }
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C32, 0x0001, 0x0001, pCmdqCtx);
        u16BLocation = 0x0000;
        u16GLocation = 0x0000;
        u16RLocation = 0x0000;
    }
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, u8buvswap << 1, 0x0002, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, 0x0000, 0x0800, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, u8bycswap << 12, 0x1000, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121206, u16BLocation, 0x0300, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121206, u16GLocation, 0x0C00, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121206, u16RLocation, 0x3000, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121206, u8b444 ? 0x8000 : 0, 0x8000, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, u8b444 ? 0 : 0x0300, 0x0300, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, u8b420 ? 0x0010 : 0, 0x0010, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, u8b420 ? 0x0004 : 0, 0x0004, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204,
                               IS_YUV422_PACK_FMT(ePixelFormat) ? 0x0080 : 0, 0x0080, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 ? 0x0020 : 0, 0x0020,
                               pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR ? 0x0040 : 0, 0x0040,
                               pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121204, ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR ? 0x0008 : 0, 0x0008,
                               pCmdqCtx);
}

void HAL_DISP_SetSgRdmaSize(MI_SYS_PixelFormat_e ePixelFormat, void *pCtx)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain =
        pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    MI_U16 u16PlaneIdx;
    MI_U32 u32PlaneNum;
    MI_U32 u32RegRdmaW = 0x125104;
    MI_U32 u32RegRdmaH = 0x125106;
    MI_U32 u32RegRdmaWPix = 0x12510A;
    MI_U32 u32W, u32H, u32DivW, u32DivH, u32Align, u32FinalW, u32FinalH, u32FinalPix;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32PlaneNum = _HAL_DISP_GetPlaneNum(ePixelFormat);
    u32W = pstInputPortContain->stAttr.u16SrcWidth;
    u32H = pstInputPortContain->stAttr.u16SrcHeight;
    for (u16PlaneIdx = 0; u16PlaneIdx < HAL_DISP_PLANE_MAX; u16PlaneIdx++)
    {
        if (u16PlaneIdx < u32PlaneNum)
        {
            _HAL_DISP_GetSrRdma128BitsDiv(ePixelFormat, u16PlaneIdx, &u32DivW, &u32DivH);
            if (u32DivW == 0 || u32DivH == 0)
            {
                DISP_ERR(1128, ", u32DivW or u32DivH = 0\n");
                return;
            }
            u32Align = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB565) ? 8
                       : IS_YUV_SP_FMT(ePixelFormat)                                                                  ? 16
                       : IS_YUV422_PACK_FMT(ePixelFormat)                                                             ? 8
                       : IS_YUV_PLANAR_FMT(ePixelFormat)                                                              ? 32
                                                                                                                      : 4;
            u32FinalW = ALIGN_UP_DIV(u32W, u32Align) * u32Align / u32DivW;
            u32FinalH = ALIGN_UP_DIV(u32H, u32DivH);
            u32FinalPix = u32FinalW * u32DivW;
            if (IS_YUV_PLANAR_FMT(ePixelFormat) && (u16PlaneIdx == 1 || u16PlaneIdx == 2))
            {
                u32FinalPix = u32FinalPix / 2;
            }
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaW + u16PlaneIdx * 0x40, u32FinalW, 0x1FFF, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaH + u16PlaneIdx * 0x40, u32FinalH, 0xFFFF, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaWPix + u16PlaneIdx * 0x40, u32FinalPix, 0x7FFF, pCmdqCtx);
        }
        else
        {
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaW + u16PlaneIdx * 0x40, 0x0000, 0x1FFF, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaH + u16PlaneIdx * 0x40, 0x0000, 0xFFFF, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaWPix + u16PlaneIdx * 0x40, 0x0000, 0x7FFF, pCmdqCtx);
        }
    }
}

void HAL_DISP_SetSgRdmaBufConfig(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain =
        pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    MI_U16 u16PlaneIdx;
    MI_U32 u32PlaneNum;
    MI_U32 u32RegBaseL = 0x12510C;
    MI_U32 u32RegBaseH = 0x12510E;
    MI_U32 u32RegRdmaPitch = 0x125108;
    MI_U32 u32DivW, u32DivH;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32PlaneNum = _HAL_DISP_GetPlaneNum(pstInputPortContain->stFrameData.ePixelFormat);
    for (u16PlaneIdx = 0; u16PlaneIdx < HAL_DISP_PLANE_MAX; u16PlaneIdx++)
    {
        if (u16PlaneIdx < u32PlaneNum)
        {
            HAL_DISP_UTILITY_W2BYTE(u32RegBaseL + u16PlaneIdx * 0x40, (pstInputPortContain->stFrameData.aPhyAddr[u16PlaneIdx] >> 4) & 0xFFFF,
                                    pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTE(u32RegBaseH + u16PlaneIdx * 0x40, pstInputPortContain->stFrameData.aPhyAddr[u16PlaneIdx] >> 20, pCmdqCtx);
            _HAL_DISP_GetSrRdma128BitsDiv(pstInputPortContain->stFrameData.ePixelFormat, u16PlaneIdx, &u32DivW, &u32DivH);
            if (u32DivW == 0 || u32DivH == 0)
            {
                DISP_ERR(1199, ", u32DivW or u32DivH = 0\n");
                return;
            }
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaPitch + u16PlaneIdx * 0x40, pstInputPortContain->stFrameData.au32Stride[u16PlaneIdx] / u32DivW,
                                       0x7FFF, pCmdqCtx);
        }
        else
        {
            HAL_DISP_UTILITY_W2BYTE(u32RegBaseL + u16PlaneIdx * 0x40, 0x0000, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTE(u32RegBaseH + u16PlaneIdx * 0x40, 0x0000, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaPitch + u16PlaneIdx * 0x40, 0x0000, 0x7FFF, pCmdqCtx);
        }
    }
}

void HAL_DISP_SetSgRdmaReset(void *pCmdqCtx)
{
    HAL_DISP_UTILITY_W2BYTEMSK(0x121202, 0x0000, 0x8000, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121202, 0x8000, 0x8000, pCmdqCtx);
}

void HAL_DISP_SetSgRdmaEn(void *pCtx, void *pCfg)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain =
        pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    MI_DISP_IMPL_MhalVideoFrameData_t *pstFramedata = &pstInputPortContain->stFrameData;
    MI_U8 *pbEnable = (MI_U8 *)pCfg;
    MI_U32 u32RegRdmaEn;
    MI_U32 u32RegRdmaFifoSize;
    MI_U32 u32RegRdmaFifoStart;
    MI_U32 u32PlaneId;
    MI_U32 u32PlaneNum;
    MI_U32 u32FifoSize[HAL_DISP_PLANE_MAX];
    MI_U32 u32FifoStart[HAL_DISP_PLANE_MAX];
    MI_U16 u16RegVal;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32PlaneNum = _HAL_DISP_GetPlaneNum(pstFramedata->ePixelFormat);
    if (u32PlaneNum == 1)
    {
        u32FifoSize[0] = 2;
        u32FifoStart[0] = 0;
    }
    else if (u32PlaneNum == 2)
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 1;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
    }
    else
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 0;
        u32FifoSize[2] = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 2;
        u32FifoStart[2] = 3;
    }
    for (u32PlaneId = 0; u32PlaneId < HAL_DISP_PLANE_MAX; u32PlaneId++)
    {
        u32RegRdmaEn = 0x125100 + u32PlaneId * 0x40;
        u32RegRdmaFifoSize = 0x125102 + u32PlaneId * 0x40;
        u32RegRdmaFifoStart = 0x125102 + u32PlaneId * 0x40;
        if (u32PlaneId < u32PlaneNum)
        {
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaEn, *pbEnable ? 0 : 0x0004, 0x0004, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaEn, *pbEnable ? 0x0001 : 0, 0x0001, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaFifoSize, u32FifoSize[u32PlaneId] << 8, 0x0700, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaFifoStart, u32FifoStart[u32PlaneId] << 12, 0x3000, pCmdqCtx);
        }
        else
        {
            HAL_DISP_UTILITY_W2BYTEMSK(u32RegRdmaEn, 0x0000, 0x0001, pCmdqCtx);
        }
    }
    HAL_DISP_UTILITY_W2BYTEMSK(0x121202, 0x8000, 0x8000, pCmdqCtx);
    HAL_DISP_SetSgRdmaReset(pCmdqCtx);
    u16RegVal = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x1210F4, 0x0002);
    if (*pbEnable)
    {
        if (u16RegVal == 0)
        {
            HAL_DISP_UTILITY_W2BYTEMSK(0x1210F4, 0x0004, 0x0004, pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(0x1210F4, 0x0002, 0x0002, pCmdqCtx);
        }
    }
    else
    {
        if (u16RegVal)
        {
            HAL_DISP_UTILITY_W2BYTEMSK(0x1210F4, 0x0004, 0x0004, pCmdqCtx);
        }
        HAL_DISP_UTILITY_W2BYTEMSK(0x121202, 0x0000, 0x8000, pCmdqCtx);
    }
}

void HAL_DISP_SetSgRdmaFifoPush(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain =
        pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    MI_U32 u32PlaneId;
    MI_U32 u32PlaneNum;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32PlaneNum = _HAL_DISP_GetPlaneNum(pstInputPortContain->stFrameData.ePixelFormat);
    for (u32PlaneId = 0; u32PlaneId < u32PlaneNum; u32PlaneId++)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x125100 + u32PlaneId * 0x40, 0x0010, 0x0010, pCmdqCtx);
    }
}

void HAL_DISP_SetLcdAffReset(MI_U8 u8Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x123E60, u8Val ? 0x0002 : 0, 0x0002, pCmdqCtx);
    }
}

void HAL_DISP_SetCmdqIntMask(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123CC6;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0xFFFF, pCmdqCtx);
    }
}

void HAL_DISP_SetCmdqIntClear(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pCmdqCtx)
    {
        u32Reg = 0x123CCA;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, 0xFFFF, pCmdqCtx);
    }
}

void HAL_DISP_DumpRegTab(void *pCtx, MI_U16 *pData, MI_U16 u16RegNum, MI_U16 u16DataSize, MI_U8 u8DataOffset)
{
    MI_U16 i, j;
    MI_U32 u32Addr;
    MI_U16 u16Mask, u16Value;
    void *pCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    for (i = 0; i < u16RegNum; i++)
    {
        j = i * (u16DataSize + 3);
        u32Addr = (pData[j] << 16) | pData[j + 1];
        u16Mask = pData[j + 2];
        u16Value = pData[j + 3 + u8DataOffset];
        HAL_DISP_UTILITY_W2BYTEMSK(u32Addr, u16Value, u16Mask, pCmdqCtx);
    }
}

void HAL_DISP_SetTimeGenStartFlag(MI_U16 u16Val, void *pCtx, MI_U32 u32DevId)
{
    void *pCmdqCtx = NULL;
    MI_U32 u32Reg;

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    u32Reg = 0x123C50;
    g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8bStartTimegen = u16Val;
    g_stDispIrqHist.stWorkingStatus.stTimeZoneStatus[u32DevId].u8TimeZoneused = u16Val;
    if (pCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val ? 0x4000 : 0, 0x4000, pCmdqCtx);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg, u16Val ? 0x4000 : 0, 0x4000, pCmdqCtx);
    }
}

void HAL_DISP_SetInterCfgRstLcd(MI_U16 u16Val)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(0x123D00, u16Val ? 0x0001 : 0, 0x0001);
}

void HAL_DISP_SetRealtime(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispDevCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain =
        pstDispDevCtx->pstCtxContain->pstVidLayerContain[pstDispDevCtx->u32CtxIdx];

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    if (pstVidLayerContain->eVidLayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C94, 0x1000, 0x1000, pCmdqCtx);
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C96, 0x0001, 0xFFFF, pCmdqCtx);
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C98, 0x0000, 0xFFFF, pCmdqCtx);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C94, 0x0000, 0x1000, pCmdqCtx);
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C96, 0x0000, 0xFFFF, pCmdqCtx);
        HAL_DISP_UTILITY_W2BYTEMSK(0x123C98, 0x0000, 0xFFFF, pCmdqCtx);
    }
}

MI_U32 HAL_DISP_WaitDeviceVdeStm(void *pstCtx, MI_U32 u32DevId, MI_U8 u8bDone)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_DISP_IMPL_MhalRegAccessType_e enRegType;
    MI_U16 u16TimeGenStart;
    MI_U16 u16ReverseMsk = u8bDone ? 0x0040 : 0x0080;
    MI_U16 u16WaitMsk = u8bDone ? 0x0080 : 0x0040;

    HAL_DISP_GetCmdqByCtx(pstCtx, (void **)&pstCmdqCtx);
    u16TimeGenStart = HAL_DISP_GetDeviceTimeGenStart(pstCtx, u32DevId);
    enRegType = pstCmdqCtx ? E_MI_DISP_REG_ACCESS_CMDQ : E_MI_DISP_REG_ACCESS_CPU;
    if (u16TimeGenStart)
    {
        HAL_DISP_UTILITY_WritePollCmdByType(0x123CCE, u16ReverseMsk, u16ReverseMsk, HAL_DISP_POLL_TIME, 1, pstCmdqCtx,
                                            enRegType);
        HAL_DISP_UTILITY_WritePollCmdByType(0x123CCE, u16WaitMsk, u16WaitMsk, HAL_DISP_POLL_TIME, 1, pstCmdqCtx,
                                            enRegType);
    }
    return 0;
}

void HAL_DISP_ClearCmdq(void *pCtx, MI_DISP_IMPL_MhalRegAccessType_e enRegType)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    if (pstCmdqCtx)
    {
        HAL_DISP_UTILITY_W2BYTEMSKByType(0x123CC8, 0xFFFF, 0xFFFF, pstCmdqCtx, enRegType);
        HAL_DISP_UTILITY_WritePollCmdByType(0x123C50, 0x0000, 0x8000, HAL_DISP_CLEAR_CMDQ_TIME, 1, pstCmdqCtx, enRegType);
        HAL_DISP_UTILITY_W2BYTEMSKByType(0x123CC8, 0x0000, 0xFFFF, pstCmdqCtx, enRegType);
    }
}
