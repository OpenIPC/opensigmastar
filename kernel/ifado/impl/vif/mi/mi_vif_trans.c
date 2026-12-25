#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../drv/pub/drv_vif_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)

MI_S32 MI_VIF_TRANS_PixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode)
{
    if (eSysPixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        DBG_ERR(30, "sys Pixel %d err\n", eSysPixelFormat);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
    *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;

    return MI_SUCCESS;
}

MI_S32 MI_VIF_TRANS_PixelFormatToDataPrec(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_DataPrecision_e *peMIPre)
{
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e ePrecision = E_MI_SYS_DATA_PRECISION_MAX;
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_VIF_CHECK_IsYuv422(eSysPixelFormat) == TRUE)
    {
        *peMIPre = E_MI_SYS_DATA_PRECISION_16BPP;
    }
    else
    {
        if (MI_VIF_TRANS_PixelFormatToBayerId(eSysPixelFormat, &eBayerId, &ePrecision))
        {
            DBG_ERR(53, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        }
        *peMIPre = ePrecision;
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_TRANS_SysFrameBuffSave(MI_VIF_IMPL_GroupRes_t *pstGroupRes, MI_VIF_IMPL_PortRes_t *pstDevPortRes, MI_SYS_BufInfo_t *pstSysBuffInfo)
{
    MI_U32 u32HdrNum = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_VIF_IMPL_CommonBuffInfo_t *pstBuffInfo;
    struct CamOsListHead_t *pos;
    MI_U32 i = 0;

    CAM_OS_LIST_FOR_EACH(pos, &pstDevPortRes->stDrvOutputListHead)
    {
        pstBuffInfo = &CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes->stOutputBufferInfo;
        CamOsMemset(pstBuffInfo, 0, sizeof(*pstBuffInfo));
        pstBuffInfo->u16BuffWidth = pstSysBuffInfo->stFrameData.u16Width;
        pstBuffInfo->u16BuffHeight = (pstSysBuffInfo->stFrameData.u16Height - pstDevPortRes->u32OutputExtHeight) / u32HdrNum;
        pstBuffInfo->u16BuffStride[0] = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstBuffInfo->u16BuffStride[1] = pstSysBuffInfo->stFrameData.u32Stride[1];
        pstBuffInfo->u16BuffStride[2] = pstSysBuffInfo->stFrameData.u32Stride[2];
        pstBuffInfo->phyAddr[0] = pstSysBuffInfo->stFrameData.phyAddr[0] + pstBuffInfo->u16BuffStride[0] * pstBuffInfo->u16BuffHeight * i;
        pstBuffInfo->phyAddr[1] = pstSysBuffInfo->stFrameData.phyAddr[1];
        pstBuffInfo->phyAddr[2] = pstSysBuffInfo->stFrameData.phyAddr[2];
        pstBuffInfo->eBuffPixel = pstSysBuffInfo->stFrameData.ePixelFormat;
        pstBuffInfo->eCompressMode = pstSysBuffInfo->stFrameData.eCompressMode;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16X = 0;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16Y = 0;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width = pstBuffInfo->u16BuffWidth;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height = pstSysBuffInfo->stFrameData.u16Height - pstDevPortRes->u32OutputExtHeight;
        pstBuffInfo->ePhylayoutType = pstSysBuffInfo->stFrameData.ePhylayoutType;
        pstBuffInfo->u32BufferSize = pstSysBuffInfo->stFrameData.u32BufSize;
        pstBuffInfo->u32TaskId = pstSysBuffInfo->u32SequenceNumber;
        if (pstSysBuffInfo->bCrcCheck)
        {
            pstBuffInfo->eCrcMode = E_NEW_VIF_CRC_AFTER_FRM;
        }
        i++;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_TRANS_SysMultiPlaneBuffSave(MI_VIF_IMPL_GroupRes_t *pstGroupRes, MI_VIF_IMPL_PortRes_t *pstDevPortRes, MI_SYS_BufInfo_t *pstSysBuffInfo)
{
    MI_U32 u32HdrNum = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_VIF_IMPL_CommonBuffInfo_t *pstBuffInfo;
    MI_SYS_FrameDataSubPlane_t *pstSubPlane;
    struct CamOsListHead_t *pos;
    MI_U32 u32PlaneId = 0;
    MI_U32 i = 0;

    CAM_OS_LIST_FOR_EACH(pos, &pstDevPortRes->stDrvOutputListHead)
    {
        pstBuffInfo = &CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes->stOutputBufferInfo;
        pstSubPlane = &pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneId];
        CamOsMemset(pstBuffInfo, 0, sizeof(*pstBuffInfo));
        pstBuffInfo->u16BuffWidth = pstSubPlane->u16Width;
        pstBuffInfo->u16BuffHeight = (pstSubPlane->u16Height - pstDevPortRes->u32OutputExtHeight) / u32HdrNum;
        pstBuffInfo->u16BuffStride[0] = pstSubPlane->u16Stride[0];
        pstBuffInfo->u16BuffStride[1] = pstSubPlane->u16Stride[1];
        pstBuffInfo->phyAddr[0] = pstSubPlane->phyAddr[0] + pstBuffInfo->u16BuffStride[0] * pstBuffInfo->u16BuffHeight * (i % u32HdrNum);
        pstBuffInfo->phyAddr[1] = pstSubPlane->phyAddr[1];
        pstBuffInfo->eBuffPixel = pstSubPlane->ePixelFormat;
        pstBuffInfo->eCompressMode = pstSubPlane->eCompressMode;
        pstBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
        pstBuffInfo->u32BufferSize = pstSubPlane->u32BufSize;
        pstBuffInfo->u32TaskId = pstSysBuffInfo->u32SequenceNumber;
        if (pstSysBuffInfo->bCrcCheck)
        {
            pstBuffInfo->eCrcMode = E_NEW_VIF_CRC_AFTER_FRM;
        }
        i++;
        if (i % u32HdrNum == 0)
        {
            u32PlaneId++;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(pstDevRes->u8DevId)];
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_SYS_BufInfo_t *pstBufInfo;

    if (!pstOutputTask)
    {
        DBG_ERR(176, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstDevRes)
    {
        DBG_ERR(177, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstPortRes = &pstDevRes->stPortRes[PortId];
    pstBufInfo = pstOutputTask->pastOutputPortBufInfo[PortId];
    if (!pstBufInfo)
    {
        return MI_SUCCESS;
    }
    if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME && pstBufInfo->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        DBG_ERR(191, "buffer type %d no support \n", pstBufInfo->eBufType);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 196, "flow dev %d, Port %d, taskId %d, BufType %d\n", pstDevRes->u8DevId, PortId,
                   pstBufInfo->u32SequenceNumber, pstBufInfo->eBufType);
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        return _MI_VIF_TRANS_SysFrameBuffSave(pstGroupRes, pstPortRes, pstBufInfo);
    }
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        if (pstGroupRes->u32GroupMapCnt != pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum)
        {
            DBG_WRN(207, "u32GroupMapCnt %d, SubPlaneNum %d not the same\n", pstGroupRes->u32GroupMapCnt, pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum);
        }
        return _MI_VIF_TRANS_SysMultiPlaneBuffSave(pstGroupRes, pstPortRes, pstBufInfo);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_TRANS_OutputEventTypeToInfo(DRV_VIF_FrameEventType_e eType, char *pszInfo, MI_U32 *pu32EventCnt, MI_VIF_DrvOutputRes_t *pstDrvOutputRes)
{
    CamOsTimespec_t stTime;
    MI_U64 u64Time;

    if (!pszInfo)
    {
        DBG_ERR(220, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pu32EventCnt)
    {
        DBG_ERR(221, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstDrvOutputRes)
    {
        DBG_ERR(222, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    *pu32EventCnt = ++pstDrvOutputRes->u32EventCnt[eType];
    switch (eType)
    {
        case E_VIF_FRAME_EVENT_WDMA_FRAME_START:
            CamOsGetMonotonicTime(&stTime);
            u64Time = MI_VIF_TIME_US(stTime);
            CamOsSprintf(pszInfo, "%s", "FS");
            pstDrvOutputRes->u32FSInterval = u64Time - pstDrvOutputRes->u64FSTimestamp;
            pstDrvOutputRes->u64FSTimestamp = u64Time;
            break;
        case E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE:
            CamOsSprintf(pszInfo, "%s", "oversize");
            break;
        case E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC:
            CamOsSprintf(pszInfo, "%s", "double vsync");
            break;
        case E_VIF_FRAME_EVENT_WDMA_DONE:
            CamOsSprintf(pszInfo, "%s", "done");
            break;
        case E_VIF_FRAME_EVENT_WDMA_LINE_CNT:
            CamOsSprintf(pszInfo, "%s", "Line Cnt");
            break;
        default:
            *pu32EventCnt = 0;
            CamOsSprintf(pszInfo, "%s", "NULL Event");
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_TRANS_IspDevToVifRealtimeDev(MI_U8 u8IspDevId, MI_U8 *u8VifDevId)
{
    return MI_SUCCESS;
}
