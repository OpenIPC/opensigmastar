#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_check.h"
#include "mi_vif_debug.h"
#include "mi_vif_trans.h"
#include "mi_vif_platform.h"
#include "vif_macros.h"

#define MI_VIF_BAYER_OF(pixel) ((pixel) - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
#define MI_VIF_BAYER_ID_STR(id)                              \
    ((id) == E_MI_SYS_PIXEL_BAYERID_RG      ? "RG"           \
     : (id) == E_MI_SYS_PIXEL_BAYERID_GR    ? "GR"           \
     : (id) == E_MI_SYS_PIXEL_BAYERID_BG    ? "BG"           \
     : (id) == E_MI_SYS_PIXEL_BAYERID_GB    ? "GB"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_R0    ? "R0"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_G0    ? "G0"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_B0    ? "B0"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_G1    ? "G1"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_G2    ? "G2"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_I0    ? "I0"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_G3    ? "G3"           \
     : (id) == E_MI_SYS_PIXEL_RGBIR_I1    ? "I1"           \
                                            : "ERROR")
#define MI_VIF_PRECISION_STR(prec)                           \
    ((prec) == E_MI_SYS_DATA_PRECISION_8BPP    ? "8BPP"      \
     : (prec) == E_MI_SYS_DATA_PRECISION_10BPP ? "10BPP"     \
     : (prec) == E_MI_SYS_DATA_PRECISION_12BPP ? "12BPP"     \
     : (prec) == E_MI_SYS_DATA_PRECISION_14BPP ? "14BPP"     \
     : (prec) == E_MI_SYS_DATA_PRECISION_16BPP ? "16BPP"     \
     : (prec) == E_MI_SYS_DATA_PRECISION_MAX   ? "MAX"       \
                                               : "ERROR")

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

MI_S32 MI_VIF_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        CamOsSprintf(sPixel, "%s", "YUV422YUYV");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        CamOsSprintf(sPixel, "%s", "YUV422UYVY");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
    {
        CamOsSprintf(sPixel, "%s", "YUV422YVYU");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        CamOsSprintf(sPixel, "%s", "YUV422VYUY");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888)
    {
        CamOsSprintf(sPixel, "%s", "ARGB8888");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
    {
        CamOsSprintf(sPixel, "%s", "ABGR8888");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        CamOsSprintf(sPixel, "%s", "BGRA8888");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        CamOsSprintf(sPixel, "%s", "RGB565");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB1555)
    {
        CamOsSprintf(sPixel, "%s", "ARGB1555");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB4444)
    {
        CamOsSprintf(sPixel, "%s", "ARGB4444");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I2)
    {
        CamOsSprintf(sPixel, "%s", "I2");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I4)
    {
        CamOsSprintf(sPixel, "%s", "I4");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I8)
    {
        CamOsSprintf(sPixel, "%s", "I8");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        CamOsSprintf(sPixel, "%s", "YUV422SP");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        CamOsSprintf(sPixel, "%s", "YUV420SP");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
    {
        CamOsSprintf(sPixel, "%s", "MAX");
    }
    else
    {
        CamOsSprintf(sPixel, "%s_%s", MI_VIF_BAYER_ID_STR(MI_VIF_BAYER_OF(ePixel) % E_MI_SYS_PIXEL_BAYERID_MAX),
                     MI_VIF_PRECISION_STR(MI_VIF_BAYER_OF(ePixel) / E_MI_SYS_PIXEL_BAYERID_MAX));
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_TRANS_PixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        DBG_ERR(60, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    *peBitMode = MI_VIF_BAYER_OF(eSysPixelFormat) / E_MI_SYS_PIXEL_BAYERID_MAX;
    *peBayerId = MI_VIF_BAYER_OF(eSysPixelFormat) % E_MI_SYS_PIXEL_BAYERID_MAX;
    return s32Ret;
}

MI_S32 MI_VIF_TRANS_PixelFormatToDataPrec(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peMIPre)
{
    MI_S32                 s32Ret   = MI_SUCCESS;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (MI_VIF_CHECK_IsYuv422(eSysPixelFormat) == TRUE)
    {
        *peMIPre = E_MI_SYS_DATA_PRECISION_16BPP;
    }
    else
    {
        if (MI_VIF_TRANS_PixelFormatToBayerId(eSysPixelFormat, peBayerId, &eBitMode))
        {
            DBG_ERR(85, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        }
        *peMIPre = eBitMode;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_TRANS_SysFrameBuffSave(MI_VIF_IMPL_GroupRes_t *pstGroupRes, MI_VIF_IMPL_PortRes_t *pstDevPortRes,
                                             MI_SYS_BufInfo_t *pstSysBuffInfo)
{
    MI_S32                        s32Ret         = MI_SUCCESS;
    MI_U32                        u32ChnPerInput = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_VIF_IMPL_OutputNode_t     *pstOutputNode  = NULL;
    MI_VIF_IMPL_CommonBuffInfo_t *pstVifBuffInfo = NULL;
    MI_U32                        u32BuffCnt     = 0;
    MI_U8                         u8loop         = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
    {
        pstVifBuffInfo = &pstOutputNode->stDrvOutputRes->stOutputBufferInfo;
        CamOsMemset(pstVifBuffInfo, 0, sizeof(MI_VIF_IMPL_CommonBuffInfo_t));

        pstVifBuffInfo->u16BuffWidth  = pstSysBuffInfo->stFrameData.u16Width;
        pstVifBuffInfo->u16BuffHeight = (pstSysBuffInfo->stFrameData.u16Height - pstDevPortRes->u32OutputExtHeight) / u32ChnPerInput;

        pstVifBuffInfo->u16BuffStride[0] = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstVifBuffInfo->u16BuffStride[1] = pstSysBuffInfo->stFrameData.u32Stride[1];
        pstVifBuffInfo->u16BuffStride[2] = pstSysBuffInfo->stFrameData.u32Stride[2];

        pstVifBuffInfo->phyAddr[0] =
            pstSysBuffInfo->stFrameData.phyAddr[0] + pstVifBuffInfo->u16BuffStride[0] * pstVifBuffInfo->u16BuffHeight * u32BuffCnt;
        pstVifBuffInfo->phyAddr[1] = pstSysBuffInfo->stFrameData.phyAddr[1];
        pstVifBuffInfo->phyAddr[2] = pstSysBuffInfo->stFrameData.phyAddr[2];

        pstVifBuffInfo->eBuffPixel    = pstSysBuffInfo->stFrameData.ePixelFormat;
        pstVifBuffInfo->eCompressMode = pstSysBuffInfo->stFrameData.eCompressMode;

        pstSysBuffInfo->stFrameData.stContentCropWindow.u16X     = 0;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16Y     = 0;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width = pstVifBuffInfo->u16BuffWidth;
        pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height =
            pstSysBuffInfo->stFrameData.u16Height - pstDevPortRes->u32OutputExtHeight;

        pstVifBuffInfo->ePhylayoutType = pstSysBuffInfo->stFrameData.ePhylayoutType;
        pstVifBuffInfo->u32BufferSize  = pstSysBuffInfo->stFrameData.u32BufSize;
        pstVifBuffInfo->u32TaskId      = pstSysBuffInfo->u32SequenceNumber;

        if (pstSysBuffInfo->stFrameData.u32MetaDataTypeMask)
        {
            pstVifBuffInfo->u32MetaDataTypeMask = pstSysBuffInfo->stFrameData.u32MetaDataTypeMask;
            for (u8loop = 0; u8loop < MI_SYS_MAX_METADATA_CNT; u8loop++)
            {
                pstVifBuffInfo->PhyMetaDataAddr[u8loop] = pstSysBuffInfo->stFrameData.phyMetaDataAddr[u8loop];
                pstVifBuffInfo->u32MetaDataSize[u8loop] = pstSysBuffInfo->stFrameData.u32MetaDataSize[u8loop];
            }
        }
        if (pstSysBuffInfo->bCrcCheck)
        {
            pstVifBuffInfo->eCrcMode = E_NEW_VIF_CRC_AFTER_FRM;
        }
        u32BuffCnt++;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_TRANS_SysMultiPlaneBuffSave(MI_VIF_IMPL_GroupRes_t *pstGroupRes, MI_VIF_IMPL_PortRes_t *pstDevPortRes,
                                                  MI_SYS_BufInfo_t *pstSysBuffInfo)
{
    MI_S32                        s32Ret           = MI_SUCCESS;
    MI_U32                        u32ChnPerInput   = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_U32                        u32BuffCnt       = 0;
    MI_U32                        u32BuffId        = 0;
    MI_U8                         u8loop           = 0;
    MI_VIF_IMPL_OutputNode_t     *pstOutputNode    = NULL;
    MI_VIF_IMPL_CommonBuffInfo_t *pstVifBuffInfo   = NULL;
    MI_SYS_FrameDataMultiPlane_t *stMultiPlaneBuff = &pstSysBuffInfo->stFrameDataMultiPlane;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
    {
        pstVifBuffInfo = &pstOutputNode->stDrvOutputRes->stOutputBufferInfo;
        CamOsMemset(pstVifBuffInfo, 0, sizeof(MI_VIF_IMPL_CommonBuffInfo_t));

        pstVifBuffInfo->u16BuffWidth = stMultiPlaneBuff->stSubPlanes[u32BuffId].u16Width;
        pstVifBuffInfo->u16BuffHeight =
            (stMultiPlaneBuff->stSubPlanes[u32BuffId].u16Height - pstDevPortRes->u32OutputExtHeight) / u32ChnPerInput;

        pstVifBuffInfo->u16BuffStride[0] = stMultiPlaneBuff->stSubPlanes[u32BuffId].u16Stride[0];
        pstVifBuffInfo->u16BuffStride[1] = stMultiPlaneBuff->stSubPlanes[u32BuffId].u16Stride[1];

        pstVifBuffInfo->phyAddr[0] = stMultiPlaneBuff->stSubPlanes[u32BuffId].phyAddr[0]
                                     + pstVifBuffInfo->u16BuffStride[0] * pstVifBuffInfo->u16BuffHeight * (u32BuffCnt % u32ChnPerInput);
        pstVifBuffInfo->phyAddr[1] = stMultiPlaneBuff->stSubPlanes[u32BuffId].phyAddr[1];

        pstVifBuffInfo->eBuffPixel    = stMultiPlaneBuff->stSubPlanes[u32BuffId].ePixelFormat;
        pstVifBuffInfo->eCompressMode = stMultiPlaneBuff->stSubPlanes[u32BuffId].eCompressMode;

        pstVifBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
        pstVifBuffInfo->u32BufferSize  = stMultiPlaneBuff->stSubPlanes[u32BuffId].u32BufSize;
        pstVifBuffInfo->u32TaskId      = pstSysBuffInfo->u32SequenceNumber;

        if (u32BuffId < stMultiPlaneBuff->u8SubPlaneNum)
        {
            if (stMultiPlaneBuff->stSubPlanes[u32BuffId].u32MetaDataTypeMask)
            {
                pstVifBuffInfo->u32MetaDataTypeMask = stMultiPlaneBuff->stSubPlanes[u32BuffId].u32MetaDataTypeMask;
                for (u8loop = 0; u8loop < MI_SYS_MAX_METADATA_CNT; u8loop++)
                {
                    pstVifBuffInfo->PhyMetaDataAddr[u8loop] = stMultiPlaneBuff->stSubPlanes[u32BuffId].phyMetaDataAddr[u8loop];
                    pstVifBuffInfo->u32MetaDataSize[u8loop] = stMultiPlaneBuff->stSubPlanes[u32BuffId].u32MetaDataSize[u8loop];
                }
            }
        }
        if (pstSysBuffInfo->bCrcCheck)
        {
            pstVifBuffInfo->eCrcMode = E_NEW_VIF_CRC_AFTER_FRM;
        }
        u32BuffCnt++;
        if (u32BuffCnt % u32ChnPerInput == 0)
        {
            u32BuffId++;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                  s32Ret       = MI_SUCCESS;
    MI_U32                  u32PortIndex = 0;
    MI_VIF_DEV              devId        = pstDevRes->u8DevId;
    MI_VIF_GROUP            groupId      = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes  = &gp_stVifModRes->stGroupRes[groupId];

    MI_VIF_CHECK_POINTER(241, pstOutputTask);
    MI_VIF_CHECK_POINTER(242, pstDevRes);

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstDevPortRes  = &pstDevRes->stPortRes[u32PortIndex];
        MI_SYS_BufInfo_t      *pstSysBuffInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];

        if (!pstSysBuffInfo)
        {
            continue;
        }
        if (pstSysBuffInfo->eBufType != E_MI_SYS_BUFDATA_FRAME && pstSysBuffInfo->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            DBG_ERR(259, "buffer type %d no support \n", pstSysBuffInfo->eBufType);
            return MI_ERR_VIF_NOT_SUPPORT;
        }
        else
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 264, "flow dev %d, Port %d, taskId %d, BufType %d\n", pstDevRes->u8DevId,
                           u32PortIndex, pstSysBuffInfo->u32SequenceNumber, pstSysBuffInfo->eBufType);
            if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                _MI_VIF_TRANS_SysFrameBuffSave(pstGroupRes, pstDevPortRes, pstSysBuffInfo);
            }
            else if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                if (pstGroupRes->u32GroupMapCnt != pstSysBuffInfo->stFrameDataMultiPlane.u8SubPlaneNum)
                {
                    DBG_WRN(275, "u32GroupMapCnt %d, SubPlaneNum %d not the same\n", pstGroupRes->u32GroupMapCnt,
                            pstSysBuffInfo->stFrameDataMultiPlane.u8SubPlaneNum);
                }
                _MI_VIF_TRANS_SysMultiPlaneBuffSave(pstGroupRes, pstDevPortRes, pstSysBuffInfo);
            }
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_TRANS_OutputEventTypeToInfo(VifFrameEventType_e eType, char *sEvent, MI_U32 *u32IrqCount,
                                          MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes)
{
    MI_VIF_CHECK_POINTER(288, sEvent);
    MI_VIF_CHECK_POINTER(289, u32IrqCount);
    MI_VIF_CHECK_POINTER(290, pstDrvOutputRes);

    pstDrvOutputRes->u64EventCnt[eType]++;
    *u32IrqCount = pstDrvOutputRes->u64EventCnt[eType];
    switch (eType)
    {
        case E_VIF_FRAME_EVENT_WDMA_FRAME_START:
        {
            MI_U64 u64Time;

            {
                CamOsTimespec_t stTime1;

                CamOsGetMonotonicTime(&stTime1);
                u64Time = MI_VIF_TIME_US(stTime1);
            }
            CamOsSprintf(sEvent, "%s", "FS");
            pstDrvOutputRes->u32FSInterval  = u64Time - pstDrvOutputRes->u64FSTimestamp;
            pstDrvOutputRes->u64FSTimestamp = u64Time;
            break;
        }
        case E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE:
            CamOsSprintf(sEvent, "%s", "oversize");
            break;
        case E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC:
            CamOsSprintf(sEvent, "%s", "double vsync");
            break;
        case E_VIF_FRAME_EVENT_WDMA_DONE:
            CamOsSprintf(sEvent, "%s", "done");
            break;
        case E_VIF_FRAME_EVENT_WDMA_LINE_CNT:
            CamOsSprintf(sEvent, "%s", "Line Cnt");
            break;
        default:
            *u32IrqCount = 0;
            CamOsSprintf(sEvent, "%s", "NULL Event");
            break;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_TRANS_IspDevToVifRealtimeDev(MI_U8 u8IspDevId, MI_U8 *u8VifDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}
