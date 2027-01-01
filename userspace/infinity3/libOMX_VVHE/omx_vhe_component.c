#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>
#include "omxcore.h"
#include "omx_base_video_port.h"
#include "omx_vhe_component.h"
#include "omx_mst_private.h"
#include "procfs.h"
#include "mdrv_mvhe_io.h"
#include "mdrv_rqct_io.h"

#define VHE_DEVICE "/dev/mvhe"
#define VHE_COMPONENT_NAME "OMX.mstar.vhe.h265"
#define VHE_COMPONENT_ROLE "VHE"
#define MAX_COMPONENT_VHE 4
#define MAX_PORT_BUFFER 10
#define ROI_NUM 2
#define SEI_NUM 4
#define SEI_LEN 1024
#define SUB_STREAM_PIXELS (1920 * 1080)

#define ALIGN_UP(n, a) (((n) + (a) - 1) & ~((a) - 1))
#define TIMEVAL_US(t) ((t).tv_sec * 1000000 + (t).tv_usec)

extern int gSubEncoderInstancePool[SubEncoderCount];
extern pthread_mutex_t gSubStreamLock;
extern const char *OMX_VVHE_version;

static OMX_U32 noVHEInstance = 0;
static OMX_U32 noVHEMemId = 0;
static OMX_BOOL DisableRCSkip = OMX_TRUE;

OMX_ERRORTYPE omx_vhe_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_vhe_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
void omx_vhe_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer);
OMX_ERRORTYPE omx_vhe_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_vhe_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_vhe_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_vhe_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_vhe_component_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex);

static OMX_BOOL OMX_SetPropertyStringValue(OMX_U32 Id, char *key, char *value)
{
    char vkey[32];
    char vValue[92];

    snprintf(vkey, sizeof(vkey), "Video.%ld.%s", Id, key);
    strcpy(vValue, value);
    if (_OMX_PropertySet(vkey, vValue))
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Set property error :%s %s\n", __func__, vkey, vValue);
        return OMX_FALSE;
    }
    return OMX_TRUE;
}

static OMX_BOOL OMX_SetPropertyIntValue(OMX_U32 Id, char *key, int value)
{
    char vkey[32];
    char vValue[92];

    snprintf(vkey, sizeof(vkey), "Video.%ld.%s", Id, key);
    sprintf(vValue, "%d", value);
    if (_OMX_PropertySet(vkey, vValue))
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Set property error :%s %s\n", __func__, vkey, vValue);
        return OMX_FALSE;
    }
    return OMX_TRUE;
}

OMX_U32 CalculateBufferSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nOffset, OMX_COLOR_FORMATTYPE eOmxColorFormat)
{
    OMX_U32 nTotalSize = 0;

    switch (eOmxColorFormat)
    {
    case OMX_COLOR_FormatYUV420SemiPlanar:
        nTotalSize = nWidth * nHeight * 3 / 2;
        break;
    case OMX_COLOR_FormatYCbYCr:
        nTotalSize = nWidth * nHeight * 2;
        break;
    default:
        break;
    }
    nTotalSize += nOffset * 3 / 2;
    DEBUG(DEB_LEV_ERR, "<MFE> (%ld x %ld @ %ld) BufferSize<%ld>\n", nWidth, nHeight, nOffset, nTotalSize);
    return nTotalSize;
}

OMX_ERRORTYPE omx_vhe_Procfs_UpdateStaticAttribute(omx_vhe_component_PrivateType *pCompPriv)
{
    OMX_U32 i;
    mmap_data_vvhe *pProcData = pCompPriv->pProcData;

    if (pProcData)
    {
        memcpy(&pProcData->sVideoAvcParam, &pCompPriv->sVideoAvcParam, sizeof(OMX_VIDEO_PARAM_AVCTYPE));
        memcpy(&pProcData->sVideoBitrate, &pCompPriv->sVideoBitrate, sizeof(OMX_VIDEO_PARAM_BITRATETYPE));
        memcpy(&pProcData->sVideoMv, &pCompPriv->sVideoMv, sizeof(OMX_VIDEO_PARAM_MOTIONVECTORTYPE));
        for (i = 0; i < ROI_NUM; i++)
        {
            memcpy(&pProcData->sVideoROI[i], &pCompPriv->sVideoROI[i], sizeof(OMX_VIDEO_PARAM_H265_ROI));
        }
        memcpy(&pProcData->sVideoMSlice, &pCompPriv->sVideoMSlice, sizeof(OMX_VIDEO_PARAM_H265_MSLICE));
        memcpy(&pProcData->sVideoDblcoking, &pCompPriv->sVideoDblcoking, sizeof(OMX_VIDEO_PARAM_H265_DBLOCKING));
        memcpy(&pProcData->sVideoSliceDeblocking, &pCompPriv->sVideoSliceDeblocking, sizeof(OMX_VIDEO_CONFIG_H265_DBLOCKING));
        memcpy(&pProcData->sVideoSao, &pCompPriv->sVideoSao, sizeof(OMX_VIDEO_PARAM_H265_SAO));
        memcpy(&pProcData->sVideoEntropy, &pCompPriv->sVideoEntropy, sizeof(OMX_VIDEO_PARAM_H265_ENTROPY));
        memcpy(&pProcData->sVideoTrans, &pCompPriv->sVideoTrans, sizeof(OMX_VIDEO_PARAM_H265_TRANS));
        memcpy(&pProcData->sVideoPredUnit, &pCompPriv->sVideoPredUnit, sizeof(OMX_VIDEO_PARAM_H265_PU));
        memcpy(&pProcData->sVideoDisposable, &pCompPriv->sVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        memcpy(&pProcData->sColor2Grey, &pCompPriv->sColor2Grey, sizeof(OMX_CONFIG_H265_COLOR2GREY));
        memcpy(&pProcData->sAdRc, &pCompPriv->sAdRc, sizeof(OMX_CONFIG_VIDEO_Advanced_RC));
        memcpy(&pProcData->sInputPort, pCompPriv->ports[0], sizeof(omx_base_PortType));
        memcpy(&pProcData->sOutputPort, pCompPriv->ports[1], sizeof(omx_base_PortType));
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_vhe_Procfs_CreateSubDeviceAndAttribute(MS_PROC_DEV hDevice)
{
    MS_PROC_DEV hSubDev;
    char name[32];

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_SETTING");
    OMX_Procfs_CreateAttribute(hSubDev, "eProfile", offsetof(mmap_data_vvhe, sVideoAvcParam.eProfile), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "eLevel", offsetof(mmap_data_vvhe, sVideoAvcParam.eLevel), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nPFrames", offsetof(mmap_data_vvhe, sVideoAvcParam.nPFrames), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "bEntropyCodingCABAC", offsetof(mmap_data_vvhe, sVideoAvcParam.bEntropyCodingCABAC), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "bconstIpred", offsetof(mmap_data_vvhe, sVideoAvcParam.bconstIpred), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "eLoopFilterMode", offsetof(mmap_data_vvhe, sVideoAvcParam.eLoopFilterMode), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nPocType", offsetof(mmap_data_vvhe, sVideoAvcParam.nPocType), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "SourceFramerate", offsetof(mmap_data_vvhe, cSourceFramerate), MS_PROC_ATTR_STRING);
    OMX_Procfs_CreateAttribute(hSubDev, "DestFramerate", offsetof(mmap_data_vvhe, cDestinationFramerate), MS_PROC_ATTR_STRING);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_BR_TYPE");
    OMX_Procfs_CreateAttribute(hSubDev, "nGop", offsetof(mmap_data_vvhe, sVideoBitrate.nGop), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "eControlRate", offsetof(mmap_data_vvhe, sVideoBitrate.eControlRate), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nTargetBitrate", offsetof(mmap_data_vvhe, sVideoBitrate.nTargetBitrate), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nRefQp", offsetof(mmap_data_vvhe, sVideoBitrate.nRefQp), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_MV_TYPE");
    OMX_Procfs_CreateAttribute(hSubDev, "eAccuracy", offsetof(mmap_data_vvhe, sVideoMv.eAccuracy), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "sXSearchRange", offsetof(mmap_data_vvhe, sVideoMv.sXSearchRange), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "sYSearchRange", offsetof(mmap_data_vvhe, sVideoMv.sYSearchRange), MS_PROC_ATTR_LONG);
    sprintf(name, "%s_%lu", "H265_ROI", (OMX_U32)0);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, name);
    OMX_Procfs_CreateAttribute(hSubDev, "nIdx", offsetof(mmap_data_vvhe, sVideoROI[0].nIdx), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "bEnable", offsetof(mmap_data_vvhe, sVideoROI[0].bEnable), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nDqp", offsetof(mmap_data_vvhe, sVideoROI[0].nDqp), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbX", offsetof(mmap_data_vvhe, sVideoROI[0].nCbX), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbY", offsetof(mmap_data_vvhe, sVideoROI[0].nCbY), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbW", offsetof(mmap_data_vvhe, sVideoROI[0].nCbW), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbH", offsetof(mmap_data_vvhe, sVideoROI[0].nCbH), MS_PROC_ATTR_ULONG);
    sprintf(name, "%s_%lu", "H265_ROI", (OMX_U32)1);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, name);
    OMX_Procfs_CreateAttribute(hSubDev, "nIdx", offsetof(mmap_data_vvhe, sVideoROI[1].nIdx), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "bEnable", offsetof(mmap_data_vvhe, sVideoROI[1].bEnable), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nDqp", offsetof(mmap_data_vvhe, sVideoROI[1].nDqp), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbX", offsetof(mmap_data_vvhe, sVideoROI[1].nCbX), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbY", offsetof(mmap_data_vvhe, sVideoROI[1].nCbY), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbW", offsetof(mmap_data_vvhe, sVideoROI[1].nCbW), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nCbH", offsetof(mmap_data_vvhe, sVideoROI[1].nCbH), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_MSLICE");
    OMX_Procfs_CreateAttribute(hSubDev, "nRows", offsetof(mmap_data_vvhe, sVideoMSlice.nRows), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nBits", offsetof(mmap_data_vvhe, sVideoMSlice.nBits), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_DBLOCKING");
    OMX_Procfs_CreateAttribute(hSubDev, "deblocking_filter_override_enabled_flag", offsetof(mmap_data_vvhe, sVideoDblcoking.deblocking_filter_override_enabled_flag), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "pps_deblocking_filter_disabled_flag", offsetof(mmap_data_vvhe, sVideoDblcoking.pps_deblocking_filter_disabled_flag), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "pps_tc_offset_div2", offsetof(mmap_data_vvhe, sVideoDblcoking.pps_tc_offset_div2), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "pps_beta_offset_div2", offsetof(mmap_data_vvhe, sVideoDblcoking.pps_beta_offset_div2), MS_PROC_ATTR_LONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_SLICE_DBLOCKING");
    OMX_Procfs_CreateAttribute(hSubDev, "deblocking_filter_override_flag", offsetof(mmap_data_vvhe, sVideoSliceDeblocking.deblocking_filter_override_flag), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "slice_deblocking_filter_disabled_flag", offsetof(mmap_data_vvhe, sVideoSliceDeblocking.slice_deblocking_filter_disabled_flag), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "slice_tc_offset_div2", offsetof(mmap_data_vvhe, sVideoSliceDeblocking.slice_tc_offset_div2), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "slice_beta_offset_div2", offsetof(mmap_data_vvhe, sVideoSliceDeblocking.slice_beta_offset_div2), MS_PROC_ATTR_LONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_SAO");
    OMX_Procfs_CreateAttribute(hSubDev, "b_sao_enable", offsetof(mmap_data_vvhe, sVideoSao.b_sao_enable), MS_PROC_ATTR_INT);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_ENTROPY");
    OMX_Procfs_CreateAttribute(hSubDev, "cabac_init_flag", offsetof(mmap_data_vvhe, sVideoEntropy.cabac_init_flag), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_TRANS");
    OMX_Procfs_CreateAttribute(hSubDev, "cqp_offset", offsetof(mmap_data_vvhe, sVideoTrans.cqp_offset), MS_PROC_ATTR_LONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_PRED_UNIT");
    OMX_Procfs_CreateAttribute(hSubDev, "constrained_intra_pred_flag", offsetof(mmap_data_vvhe, sVideoPredUnit.constrained_intra_pred_flag), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "strong_intra_smoothing_enabled_flag", offsetof(mmap_data_vvhe, sVideoPredUnit.strong_intra_smoothing_enabled_flag), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_DISPOSABLE");
    OMX_Procfs_CreateAttribute(hSubDev, "bDisposable", offsetof(mmap_data_vvhe, sVideoDisposable.bDisposable), MS_PROC_ATTR_INT);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_COLOR2GREY");
    OMX_Procfs_CreateAttribute(hSubDev, "bColor2Grey", offsetof(mmap_data_vvhe, sColor2Grey.bColor2Grey), MS_PROC_ATTR_INT);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_RC_VBR");
    OMX_Procfs_CreateAttribute(hSubDev, "eControlMethod", offsetof(mmap_data_vvhe, sAdRc.eControlMethod), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nGop", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nGop), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nStatTime", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nStatTime), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMaxBitrate", offsetof(mmap_data_vvhe, sAdRc.type.stH264Vbr.nMaxBitrate), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nChangePos", offsetof(mmap_data_vvhe, sAdRc.type.stH264Vbr.nChangePos), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMaxIQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nMaxIQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMinIQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nMinIQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMaxPQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264Vbr.nMaxPQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMinPQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264Vbr.nMinPQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nIPQPDelta", offsetof(mmap_data_vvhe, sAdRc.type.stH264Vbr.nIPQPDelta), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_RC_CBR");
    OMX_Procfs_CreateAttribute(hSubDev, "eControlMethod", offsetof(mmap_data_vvhe, sAdRc.eControlMethod), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nGop", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nGop), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nStatTime", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nStatTime), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nBitrate", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nBitrate), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nFluctuateLevel", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nFluctuateLevel), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMaxIQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nMaxIQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nMinIQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nMinIQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nIPQPDelta", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nIPQPDelta), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_RC_FIXQP");
    OMX_Procfs_CreateAttribute(hSubDev, "eControlMethod", offsetof(mmap_data_vvhe, sAdRc.eControlMethod), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nGop", offsetof(mmap_data_vvhe, sAdRc.type.stH264Cbr.nGop), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nIQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264FixQp.nIQp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nPQp", offsetof(mmap_data_vvhe, sAdRc.type.stH264FixQp.nPQp), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_INPUT_PORT");
    OMX_Procfs_CreateAttribute(hSubDev, "nFrameWidth", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.nFrameWidth), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nFrameHeight", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.nFrameHeight), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nStride", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.nStride), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nSliceHeight", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.nSliceHeight), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "xFramerate", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.xFramerate), MS_PROC_ATTR_XLONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nBitrate", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.nBitrate), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "eCompressionFormat", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.eCompressionFormat), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "eColorFormat", offsetof(mmap_data_vvhe, sInputPort.sPortParam.format.video.eColorFormat), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nBufferSize", offsetof(mmap_data_vvhe, sInputPort.sPortParam.nBufferSize), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nBufferCountActual", offsetof(mmap_data_vvhe, sInputPort.sPortParam.nBufferCountActual), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "H265_OUTPUT_PORT");
    OMX_Procfs_CreateAttribute(hSubDev, "nFrameWidth", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.nFrameWidth), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nFrameHeight", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.nFrameHeight), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nStride", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.nStride), MS_PROC_ATTR_LONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nSliceHeight", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.nSliceHeight), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "xFramerate", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.xFramerate), MS_PROC_ATTR_XLONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nBitrate", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.nBitrate), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "eCompressionFormat", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.eCompressionFormat), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "eColorFormat", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.format.video.eColorFormat), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(hSubDev, "nBufferSize", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.nBufferSize), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "nBufferCountActual", offsetof(mmap_data_vvhe, sOutputPort.sPortParam.nBufferCountActual), MS_PROC_ATTR_ULONG);
    hSubDev = OMX_Procfs_CreateSubDevice(hDevice, "ENCODER_INFO");
    OMX_Procfs_CreateAttribute(hSubDev, "uNowEncCostTime", offsetof(mmap_data_vvhe, sEncoderInfo.uNOW_FrameEncode_Duration), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uAvgEncCostTime", offsetof(mmap_data_vvhe, sEncoderInfo.uAVG_FrameEncode_Duration), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uMaxEncCostTime", offsetof(mmap_data_vvhe, sEncoderInfo.uMAX_FrameEncode_Duration), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uMinEncCostTime", offsetof(mmap_data_vvhe, sEncoderInfo.uMIN_FrameEncode_Duration), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uTotalEncCostTime", offsetof(mmap_data_vvhe, sEncoderInfo.uTOTAL_FrameEncode_Duration), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uEncodedFrameCount", offsetof(mmap_data_vvhe, sEncoderInfo.uEncodedFrameCount), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uInEncoderFrameCount", offsetof(mmap_data_vvhe, sEncoderInfo.uInEncoderFrameCount), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "uOutEncoderFrameCount", offsetof(mmap_data_vvhe, sEncoderInfo.uOutEncoderFrameCount), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "CostTimeUs_BeforeEncoding", offsetof(mmap_data_vvhe, sEncoderInfo.CostTimeUs_BeforeEncoding), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "CostTimeUs_OfEncoding", offsetof(mmap_data_vvhe, sEncoderInfo.CostTimeUs_OfEncoding), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "CostTimeUs_AfterEncoding", offsetof(mmap_data_vvhe, sEncoderInfo.CostTimeUs_AfterEncoding), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "EncodedFps", offsetof(mmap_data_vvhe, sEncoderInfo.EncodedFps), MS_PROC_ATTR_STRING);
    OMX_Procfs_CreateAttribute(hSubDev, "IBUF_pBuffer", offsetof(mmap_data_vvhe, sEncoderInfo.sInputBuffer.pBuffer), MS_PROC_ATTR_XINT);
    OMX_Procfs_CreateAttribute(hSubDev, "IBUF_nTimeStamp", offsetof(mmap_data_vvhe, sEncoderInfo.sInputBuffer.nTimeStamp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "IBUF_nAllocLen", offsetof(mmap_data_vvhe, sEncoderInfo.sInputBuffer.nAllocLen), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "IBUF_nFilledLen", offsetof(mmap_data_vvhe, sEncoderInfo.sInputBuffer.nFilledLen), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "IBUF_nFlags", offsetof(mmap_data_vvhe, sEncoderInfo.sInputBuffer.nFlags), MS_PROC_ATTR_XINT);
    OMX_Procfs_CreateAttribute(hSubDev, "OBUF_pBuffer", offsetof(mmap_data_vvhe, sEncoderInfo.sOutputBuffer.pBuffer), MS_PROC_ATTR_XINT);
    OMX_Procfs_CreateAttribute(hSubDev, "OBUF_nTimeStamp", offsetof(mmap_data_vvhe, sEncoderInfo.sOutputBuffer.nTimeStamp), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "OBUF_nAllocLen", offsetof(mmap_data_vvhe, sEncoderInfo.sOutputBuffer.nAllocLen), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "OBUF_nFilledLen", offsetof(mmap_data_vvhe, sEncoderInfo.sOutputBuffer.nFilledLen), MS_PROC_ATTR_ULONG);
    OMX_Procfs_CreateAttribute(hSubDev, "OBUF_nFlags", offsetof(mmap_data_vvhe, sEncoderInfo.sOutputBuffer.nFlags), MS_PROC_ATTR_XINT);

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_vhe_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_U32 i;
    unsigned int v = 0;
    omx_vhe_component_PrivateType *pCompPriv;
    omx_base_video_PortType *pSrcPort;
    omx_base_video_PortType *pDstPort;

    DEBUG(VVHE_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_VVHE_version);
    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "[+] %s\n", __func__);

    if (openmaxStandComp->pComponentPrivate)
    {
        pCompPriv = openmaxStandComp->pComponentPrivate;
    }
    else
    {
        pCompPriv = calloc(1, sizeof(omx_vhe_component_PrivateType));
        if (pCompPriv == NULL)
        {
            return OMX_ErrorInsufficientResources;
        }
        openmaxStandComp->pComponentPrivate = pCompPriv;
    }
    pCompPriv->ports = NULL;
    pCompPriv->vhefd = -1;
    pCompPriv->nCompId = noVHEInstance;
    pCompPriv->nFixMemId = noVHEMemId;

    eError = omx_base_filter_Constructor(openmaxStandComp, cComponentName);
    if (eError != OMX_ErrorNone)
    {
        return eError;
    }
    noVHEInstance++; /* the destructor lowers it, after a failure too */

    pCompPriv->sPortTypesParam[OMX_PortDomainVideo].nStartPortNumber = 0;
    pCompPriv->sPortTypesParam[OMX_PortDomainVideo].nPorts = 2;
    pCompPriv->ports = calloc(pCompPriv->sPortTypesParam[OMX_PortDomainVideo].nPorts, sizeof(omx_base_PortType *));
    if (pCompPriv->ports == NULL)
    {
        eError = OMX_ErrorInsufficientResources;
        goto EXIT_FAIL;
    }
    for (i = 0; i < 2; i++)
    {
        pCompPriv->ports[i] = calloc(1, sizeof(omx_base_video_PortType));
        if (pCompPriv->ports[i] == NULL)
        {
            eError = OMX_ErrorInsufficientResources;
            goto EXIT_FAIL;
        }
    }

    base_video_port_Constructor(openmaxStandComp, &pCompPriv->ports[0], 0, OMX_TRUE);
    base_video_port_Constructor(openmaxStandComp, &pCompPriv->ports[1], 1, OMX_FALSE);
    pCompPriv->ports[0]->Port_AllocateBuffer = base_port_AllocateDmemBuffer;
    pCompPriv->ports[0]->Port_FreeBuffer = base_port_FreeDmemBuffer;
    pCompPriv->ports[0]->Port_AllocateTunnelBuffer = base_port_AllocateTunnelDmemBuffer;
    pCompPriv->ports[0]->Port_FreeTunnelBuffer = base_port_FreeTunnelDmemBuffer;
    pCompPriv->ports[0]->Port_UseBuffer = base_port_UseDmemBuffer;
    pCompPriv->ports[1]->Port_AllocateBuffer = base_port_AllocateDmemBuffer;
    pCompPriv->ports[1]->Port_FreeBuffer = base_port_FreeDmemBuffer;
    pthread_mutex_init(&pCompPriv->config_mutex, NULL);

    pSrcPort = (omx_base_video_PortType *)pCompPriv->ports[0];
    pDstPort = (omx_base_video_PortType *)pCompPriv->ports[1];

    setHeader(&pSrcPort->sPortParam, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    pSrcPort->sPortParam.nPortIndex = 0;
    pSrcPort->sPortParam.nBufferCountMin = 1;
    pSrcPort->sPortParam.nBufferSize = ALIGN_UP(176 * 144 * 3 / 2, 256);
    pSrcPort->sPortParam.eDomain = OMX_PortDomainVideo;
    pSrcPort->sPortParam.bBuffersContiguous = OMX_FALSE;
    pSrcPort->sPortParam.nBufferAlignment = 0;
    pSrcPort->sPortParam.nBufferAddrOffset = 0;
    pSrcPort->sPortParam.format.video.nFrameWidth = 176;
    pSrcPort->sPortParam.format.video.nFrameHeight = 144;
    pSrcPort->sPortParam.format.video.nStride = 176;
    pSrcPort->sPortParam.format.video.nSliceHeight = 144;
    pSrcPort->sPortParam.format.video.nBitrate = 0;
    pSrcPort->sPortParam.format.video.xFramerate = 30;
    pSrcPort->sPortParam.format.video.bFlagErrorConcealment = OMX_TRUE;
    pSrcPort->sPortParam.format.video.eCompressionFormat = OMX_VIDEO_CodingUnused;
    pSrcPort->sPortParam.format.video.eColorFormat = OMX_COLOR_FormatYUV420Planar;

    setHeader(&pDstPort->sPortParam, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    pDstPort->sPortParam.nPortIndex = 1;
    pDstPort->sPortParam.nBufferCountMin = 1;
    pDstPort->sPortParam.nBufferSize = 176 * 144;
    pDstPort->sPortParam.eDomain = OMX_PortDomainVideo;
    pDstPort->sPortParam.bBuffersContiguous = OMX_FALSE;
    pDstPort->sPortParam.nBufferAlignment = 0;
    pDstPort->sPortParam.nBufferAddrOffset = 0;
    pDstPort->sPortParam.format.video.nFrameWidth = pSrcPort->sPortParam.format.video.nFrameWidth;
    pDstPort->sPortParam.format.video.nFrameHeight = pSrcPort->sPortParam.format.video.nFrameHeight;
    pDstPort->sPortParam.format.video.nStride = pSrcPort->sPortParam.format.video.nStride;
    pDstPort->sPortParam.format.video.nSliceHeight = pSrcPort->sPortParam.format.video.nSliceHeight;
    pDstPort->sPortParam.format.video.nBitrate = 190080;
    pDstPort->sPortParam.format.video.xFramerate = pSrcPort->sPortParam.format.video.xFramerate;
    pDstPort->sPortParam.format.video.bFlagErrorConcealment = pSrcPort->sPortParam.format.video.bFlagErrorConcealment;
    pDstPort->sPortParam.format.video.eCompressionFormat = OMX_VIDEO_CodingAVC;
    pDstPort->sPortParam.format.video.eColorFormat = OMX_COLOR_FormatUnused;

    setHeader(&pCompPriv->sVideoAvcParam, sizeof(OMX_VIDEO_PARAM_AVCTYPE));
    pCompPriv->sVideoAvcParam.nPortIndex = 1;
    pCompPriv->sVideoAvcParam.eProfile = OMX_VIDEO_AVCProfileBaseline;
    pCompPriv->sVideoAvcParam.eLevel = OMX_VIDEO_AVCLevel21;
    pCompPriv->sVideoAvcParam.nSliceHeaderSpacing = 0;
    pCompPriv->sVideoAvcParam.nPFrames = 15;
    pCompPriv->sVideoAvcParam.nBFrames = 0;
    pCompPriv->sVideoAvcParam.bUseHadamard = OMX_TRUE;
    pCompPriv->sVideoAvcParam.nRefFrames = 1;
    pCompPriv->sVideoAvcParam.nRefIdx10ActiveMinus1 = 0;
    pCompPriv->sVideoAvcParam.nRefIdx11ActiveMinus1 = 0;
    pCompPriv->sVideoAvcParam.bEnableUEP = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bEnableFMO = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bEnableASO = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bEnableRS = OMX_FALSE;
    pCompPriv->sVideoAvcParam.nAllowedPictureTypes = 2;
    pCompPriv->sVideoAvcParam.bFrameMBsOnly = OMX_TRUE;
    pCompPriv->sVideoAvcParam.bMBAFF = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bEntropyCodingCABAC = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bWeightedPPrediction = OMX_FALSE;
    pCompPriv->sVideoAvcParam.nWeightedBipredicitonMode = 0;
    pCompPriv->sVideoAvcParam.bconstIpred = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bDirect8x8Inference = OMX_FALSE;
    pCompPriv->sVideoAvcParam.bDirectSpatialTemporal = OMX_FALSE;
    pCompPriv->sVideoAvcParam.nCabacInitIdc = 0;
    pCompPriv->sVideoAvcParam.eLoopFilterMode = OMX_VIDEO_AVCLoopFilterEnable;

    setHeader(&pCompPriv->sVideoRefParam, sizeof(OMX_VIDEO_PARAM_REFERENCETYPE));
    pCompPriv->sVideoRefParam.nBase = 0;
    pCompPriv->sVideoRefParam.nEnhance = 0;
    pCompPriv->sVideoRefParam.bEnablePred = OMX_FALSE;
    pCompPriv->sVideoRefParam.bVirtualIEnable = OMX_FALSE;
    pCompPriv->sVideoRefParam.n32VirtualIInterval = 0;
    pCompPriv->sVideoRefParam.n32VirtualIQpDelta = 0;

    setHeader(&pCompPriv->sVideoBitrate, sizeof(OMX_VIDEO_PARAM_BITRATETYPE));
    pCompPriv->sVideoBitrate.nPortIndex = 1;
    pCompPriv->sVideoBitrate.eControlRate = OMX_Video_ControlRateConstant;
    pCompPriv->sVideoBitrate.nTargetBitrate = pDstPort->sPortParam.format.video.nBitrate;
    pCompPriv->sVideoBitrate.nRefQp = 32;
    pCompPriv->sVideoBitrate.nGop = pCompPriv->sVideoAvcParam.nPFrames + 1;

    setHeader(&pCompPriv->sVideoMv, sizeof(OMX_VIDEO_PARAM_MOTIONVECTORTYPE));
    pCompPriv->sVideoMv.nPortIndex = 1;
    pCompPriv->sVideoMv.eAccuracy = OMX_Video_MotionVectorQuarterPel;
    pCompPriv->sVideoMv.bUnrestrictedMVs = OMX_FALSE;
    pCompPriv->sVideoMv.bFourMV = OMX_FALSE;
    pCompPriv->sVideoMv.sXSearchRange = 16;
    pCompPriv->sVideoMv.sYSearchRange = 16;

    for (i = 0; i < ROI_NUM; i++)
    {
        setHeader(&pCompPriv->sVideoROI[i], sizeof(OMX_VIDEO_PARAM_H265_ROI));
        pCompPriv->sVideoROI[i].nPortIndex = 1;
        pCompPriv->sVideoROI[i].nIdx = i;
        pCompPriv->sVideoROI[i].bEnable = OMX_FALSE;
        pCompPriv->sVideoROI[i].nDqp = 4;
        pCompPriv->sVideoROI[i].nCbX = 0;
        pCompPriv->sVideoROI[i].nCbY = 0;
        pCompPriv->sVideoROI[i].nCbW = 0;
        pCompPriv->sVideoROI[i].nCbH = 0;
    }

    setHeader(&pCompPriv->sVideoMSlice, sizeof(OMX_VIDEO_PARAM_H265_MSLICE));
    pCompPriv->sVideoMSlice.nPortIndex = 1;
    pCompPriv->sVideoMSlice.nRows = 0;
    pCompPriv->sVideoMSlice.nBits = 0;

    setHeader(&pCompPriv->sVideoIntraVOPRefresh, sizeof(OMX_CONFIG_INTRAREFRESHVOPTYPE));
    pCompPriv->sVideoIntraVOPRefresh.nPortIndex = 1;
    pCompPriv->sVideoIntraVOPRefresh.IntraRefreshVOP = OMX_FALSE;

    setHeader(&pCompPriv->sVideoDblcoking, sizeof(OMX_VIDEO_PARAM_H265_DBLOCKING));
    pCompPriv->sVideoDblcoking.nPortIndex = 1;
    pCompPriv->sVideoDblcoking.deblocking_filter_override_enabled_flag = OMX_FALSE;
    pCompPriv->sVideoDblcoking.pps_deblocking_filter_disabled_flag = OMX_FALSE;
    pCompPriv->sVideoDblcoking.pps_tc_offset_div2 = 0;
    pCompPriv->sVideoDblcoking.pps_beta_offset_div2 = 0;

    setHeader(&pCompPriv->sVideoSliceDeblocking, sizeof(OMX_VIDEO_CONFIG_H265_DBLOCKING));
    pCompPriv->sVideoSliceDeblocking.nPortIndex = 1;
    pCompPriv->sVideoSliceDeblocking.deblocking_filter_override_flag = OMX_FALSE;
    pCompPriv->sVideoSliceDeblocking.slice_deblocking_filter_disabled_flag = OMX_FALSE;
    pCompPriv->sVideoSliceDeblocking.slice_tc_offset_div2 = 0;
    pCompPriv->sVideoSliceDeblocking.slice_beta_offset_div2 = 0;

    setHeader(&pCompPriv->sVideoSao, sizeof(OMX_VIDEO_PARAM_H265_SAO));
    pCompPriv->sVideoSao.nPortIndex = 1;
    pCompPriv->sVideoSao.b_sao_enable = OMX_TRUE;

    setHeader(&pCompPriv->sVideoEntropy, sizeof(OMX_VIDEO_PARAM_H265_ENTROPY));
    pCompPriv->sVideoEntropy.nPortIndex = 1;
    pCompPriv->sVideoEntropy.cabac_init_flag = 0;

    setHeader(&pCompPriv->sVideoTrans, sizeof(OMX_VIDEO_PARAM_H265_TRANS));
    pCompPriv->sVideoTrans.nPortIndex = 1;
    pCompPriv->sVideoTrans.cqp_offset = 0;

    setHeader(&pCompPriv->sVideoPredUnit, sizeof(OMX_VIDEO_PARAM_H265_PU));
    pCompPriv->sVideoPredUnit.nPortIndex = 1;
    pCompPriv->sVideoPredUnit.constrained_intra_pred_flag = 0;
    pCompPriv->sVideoPredUnit.strong_intra_smoothing_enabled_flag = 0;

    setHeader(&pCompPriv->sVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
    pCompPriv->sVideoDisposable.nPortIndex = 1;
    pCompPriv->sVideoDisposable.bDisposable = OMX_FALSE;

    setHeader(&pCompPriv->sNightScene, sizeof(OMX_CONFIG_VIDEO_NIGHTSCENE));
    pCompPriv->sNightScene.nPortIndex = 1;
    pCompPriv->sNightScene.bNightSceneEnable = OMX_FALSE;

    setHeader(&pCompPriv->sColor2Grey, sizeof(OMX_CONFIG_H265_COLOR2GREY));
    pCompPriv->sColor2Grey.nPortIndex = 1;
    pCompPriv->sColor2Grey.bColor2Grey = OMX_FALSE;

    pCompPriv->sSEI.count = 0;
    for (i = 0; i < SEI_NUM; i++)
    {
        pCompPriv->sSEI.userdata[i].length = 0;
        memset(pCompPriv->sSEI.userdata[i].data, 0, SEI_LEN);
    }

    setHeader(&pCompPriv->sFps, sizeof(OMX_CONFIG_H265_FPS));
    pCompPriv->sFps.nPortIndex = 1;
    pCompPriv->sFps.sSrcFrmRate.nFmrateNum = 30 * 1024;
    pCompPriv->sFps.sSrcFrmRate.nFmrateDen = 1024;
    pCompPriv->sFps.sDstFrmRate.nFmrateNum = 30 * 1024;
    pCompPriv->sFps.sDstFrmRate.nFmrateDen = 1024;
    InitFpsCounter(&pCompPriv->sFpsCountCtx, &pCompPriv->sFps.sDstFrmRate);

    setHeader(&pCompPriv->sNewSeq, sizeof(OMX_CONFIG_H265_NEWSEQ));
    pCompPriv->sNewSeq.nPortIndex = 1;
    pCompPriv->sNewSeq.nWidth = pSrcPort->sPortParam.format.video.nFrameWidth;
    pCompPriv->sNewSeq.nHeight = pSrcPort->sPortParam.format.video.nFrameHeight;
    pCompPriv->sNewSeq.sFramerate.nFmrateNum = 30 * 1024;
    pCompPriv->sNewSeq.sFramerate.nFmrateDen = 1024;
    pCompPriv->PreSeqWidth = 1;
    pCompPriv->PreSeqHeight = 1;

    if (strcmp(cComponentName, VHE_COMPONENT_NAME))
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In valid component name\n");
        eError = OMX_ErrorInvalidComponentName;
        goto EXIT_FAIL;
    }

    pCompPriv->uMAX_FrameEncode_Duration = 0;
    pCompPriv->uMIN_FrameEncode_Duration = 0xffffffff;
    pCompPriv->uAVG_FrameEncode_Duration = 0;
    pCompPriv->uTOTAL_FrameEncode_Duration = 0;
    pCompPriv->uFrameCount = 0;
    pCompPriv->uInEncoderFrameCount = 0;
    pCompPriv->uOutEncoderFrameCount = 0;
    pCompPriv->nLastTimeStamp = 0;
    pCompPriv->nLastIFrameTS = 0;
    pCompPriv->uOneGOPTotalBits = 0;
    pCompPriv->nSkipBufCount = 0;

    pCompPriv->sVideoVUI.nPortIndex = 1;
    pCompPriv->sVideoVUI.vui_present_flag = OMX_TRUE;
    pCompPriv->sVideoVUI.video_format = 5;
    pCompPriv->sVideoVUI.video_full_range_flag = OMX_TRUE;
    pCompPriv->sVideoVUI.timing_info_pres_flag = OMX_FALSE;
    pCompPriv->encoder_memory.bShrink = OMX_FALSE;

    pCompPriv->BufferMgmtCallback = omx_vhe_component_BufferMgmtCallback;
    pCompPriv->messageHandler = omx_vhe_component_MessageHandler;
    pCompPriv->destructor = omx_vhe_component_Destructor;
    openmaxStandComp->SetParameter = omx_vhe_component_SetParameter;
    openmaxStandComp->GetParameter = omx_vhe_component_GetParameter;
    openmaxStandComp->SetConfig = omx_vhe_component_SetConfig;
    openmaxStandComp->GetConfig = omx_vhe_component_GetConfig;
    openmaxStandComp->ComponentRoleEnum = omx_vhe_component_ComponentRoleEnum;

    pCompPriv->vhefd = open(VHE_DEVICE, O_RDWR);
    if (pCompPriv->vhefd < 0)
    {
        eError = OMX_ErrorInsufficientResources;
        goto EXIT_FAIL;
    }
    ioctl(pCompPriv->vhefd, IOCTL_MVHE_VERSION, &v);
    if (MVHEIF_GET_VER(v) != MVHEIF_GET_VER(MVHEIF_VERSION_ID))
    {
        eError = OMX_ErrorVersionMismatch;
        goto EXIT_FAIL;
    }
    ioctl(pCompPriv->vhefd, IOCTL_RQCT_VERSION, &v);
    if (RQCTIF_GET_VER(v) != RQCTIF_GET_VER(RQCTIF_VERSION_ID))
    {
        eError = OMX_ErrorVersionMismatch;
        goto EXIT_FAIL;
    }

    noVHEMemId++;
    if (noVHEMemId > 1000)
    {
        noVHEMemId %= 1000;
    }
    if (noVHEInstance > MAX_COMPONENT_VHE)
    {
        eError = OMX_ErrorInsufficientResources;
        goto EXIT_FAIL;
    }
    pCompPriv->pProcData = OMX_Procfs_Init(openmaxStandComp, sizeof(mmap_data_vvhe), omx_vhe_Procfs_CreateSubDeviceAndAttribute);
    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "[-] %s\n", __func__);
    return OMX_ErrorNone;

EXIT_FAIL:
    omx_vhe_component_Destructor(openmaxStandComp);
    free(openmaxStandComp->pComponentPrivate);
    openmaxStandComp->pComponentPrivate = NULL;
    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "[-] %s\n", __func__);
    return eError;
}

OMX_ERRORTYPE omx_vhe_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    int i;
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "[+] %s\n", __func__);
    if (pCompPriv->ports && pCompPriv->ports[0])
    {
        DEBUG(VVHE_MESSAGES | DEFAULT_MESSAGES, "VHE encoder Resolution: <%ldx%ld> \n",
              pCompPriv->ports[0]->sPortParam.format.video.nFrameWidth, pCompPriv->ports[0]->sPortParam.format.video.nFrameHeight);
    }
    DEBUG(VVHE_MESSAGES | DEFAULT_MESSAGES, "MAX: <%ld> MIN: <%ld> AVG <%ld> FrameCounts <%ld>\n",
          pCompPriv->uMAX_FrameEncode_Duration, pCompPriv->uMIN_FrameEncode_Duration, pCompPriv->uAVG_FrameEncode_Duration, pCompPriv->uFrameCount);

    if (pCompPriv->vhefd >= 0)
    {
        close(pCompPriv->vhefd);
        pthread_mutex_lock(&gSubStreamLock);
        for (i = 1; i < SubEncoderCount; i++)
        {
            if (gSubEncoderInstancePool[i] == pCompPriv->vhefd)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "@%d remove pCompPriv->vhefd = %d from <%d>\n", __LINE__, pCompPriv->vhefd, i);
                gSubEncoderInstancePool[i] = 0;
                break;
            }
        }
        pthread_mutex_unlock(&gSubStreamLock);
    }

    if (pCompPriv->ports)
    {
        for (i = 0; i < pCompPriv->sPortTypesParam[OMX_PortDomainVideo].nPorts; i++)
        {
            if (pCompPriv->ports[i] && pCompPriv->ports[i]->PortDestructor)
            {
                pCompPriv->ports[i]->PortDestructor(pCompPriv->ports[i]);
            }
            else
            {
                free(pCompPriv->ports[i]);
            }
        }
        free(pCompPriv->ports);
        pCompPriv->ports = NULL;
    }

    OMX_Procfs_Deinit(openmaxStandComp, pCompPriv->pProcData);
    DeInitFpsCounter(&pCompPriv->sFpsCountCtx);
    pthread_mutex_destroy(&pCompPriv->config_mutex);
    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Destructor of video encoder component is called\n");
    omx_base_filter_Destructor(openmaxStandComp);
    noVHEInstance--;
    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "[-] %s\n", __func__);
    return OMX_ErrorNone;
}

void omx_vhe_component_SetupParams(omx_vhe_component_PrivateType *pCompPriv)
{
    omx_base_video_PortType *pPortPriv = (omx_base_video_PortType *)pCompPriv->ports[0];
    int err, errsv = errno;
    int i, value;
    char strValue[32];
    mvhe_parm vparam;
    mvhe_ctrl vctrl;

    memset(&vparam, 0, sizeof(vparam));
    memset(&vctrl, 0, sizeof(vctrl));

    vparam.type = MVHE_PARM_RES;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -Get MVHE_PARM_RES Error = %s\n", __func__, strerror(errsv));
    }
    vparam.res.i_pict_w = pPortPriv->sPortParam.format.video.nFrameWidth;
    vparam.res.i_pict_h = pPortPriv->sPortParam.format.video.nFrameHeight;
    vparam.res.i_pixfmt = MVHE_PIXFMT_NV12;
    vparam.res.i_strid = STREAM_ID_DEFAULT;
    if (vparam.res.i_pict_w * vparam.res.i_pict_h < SUB_STREAM_PIXELS)
    {
        pthread_mutex_lock(&gSubStreamLock);
        for (i = 1; i < SubEncoderCount; i++)
        {
            if (gSubEncoderInstancePool[i] == pCompPriv->vhefd)
            {
                vparam.res.i_strid = i;
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "@%d vparam.res.i_strid = %d pCompPriv->vhefd = %d\n", __LINE__, vparam.res.i_strid, pCompPriv->vhefd);
                break;
            }
        }
        pthread_mutex_unlock(&gSubStreamLock);
        if (vparam.res.i_strid == STREAM_ID_DEFAULT)
        {
            pthread_mutex_lock(&gSubStreamLock);
            for (i = 1; i < SubEncoderCount; i++)
            {
                if (gSubEncoderInstancePool[i] == 0)
                {
                    gSubEncoderInstancePool[i] = pCompPriv->vhefd;
                    vparam.res.i_strid = i;
                    DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "@%d vparam.res.i_strid = %d pCompPriv->vhefd = %d\n", __LINE__, vparam.res.i_strid, pCompPriv->vhefd);
                    break;
                }
            }
            pthread_mutex_unlock(&gSubStreamLock);
        }
    }
    else
    {
        vparam.res.i_strid = 0;
    }
    vparam.res.i_outlen = -1;
    vparam.res.i_flags = MVHE_FLAGS_COMPR;
    if (pCompPriv->encoder_memory.bShrink == OMX_TRUE)
    {
        vparam.res.i_outlen = -2;
        vparam.res.i_flags = 0;
        DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "RFC mode disable & shrink mode enable\n");
    }
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_PARM_RES Error = %s\n", __func__, strerror(errsv));
    }

    memset(&vparam, 0, sizeof(vparam));
    vparam.type = MVHE_PARM_GOP;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -Get MVHE_PARM_GOP Error = %s\n", __func__, strerror(errsv));
    }
    vparam.gop.i_pframes = pCompPriv->sVideoAvcParam.nPFrames;
    vparam.gop.i_bframes = 0;
    if (vparam.gop.i_pframes >= 0)
    {
        err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_PARM_GOP Error = %s\n", __func__, strerror(errsv));
        }
    }
    else
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_PARM_GOP Error = %s\n", __func__, strerror(errsv));
    }

    memset(&vparam, 0, sizeof(vparam));
    vparam.type = MVHE_PARM_FPS;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -Get MVHE_PARM_FPS Error = %s\n", __func__, strerror(errsv));
    }
    vparam.fps.i_num = pPortPriv->sPortParam.format.video.xFramerate * 1024;
    vparam.fps.i_den = 1024;
    if (vparam.fps.i_num > 0)
    {
        err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_PARM_FPS Error = %s\n", __func__, strerror(errsv));
        }
    }
    else
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_PARM_FPS Error = %s\n", __func__, strerror(errsv));
    }

    memset(&vparam, 0, sizeof(vparam));
    vparam.type = MVHE_PARM_BPS;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -Get MVHE_PARM_BPS Error = %s\n", __func__, strerror(errsv));
    }
    if (pCompPriv->sVideoBitrate.eControlRate == OMX_Video_ControlRateConstant)
    {
        vparam.bps.i_method = RQCT_METHOD_CBR;
    }
    else if (pCompPriv->sVideoBitrate.eControlRate == OMX_Video_ControlRateVariable)
    {
        vparam.bps.i_method = RQCT_METHOD_VBR;
    }
    else if (pCompPriv->sVideoBitrate.eControlRate == OMX_Video_ControlRateConstantQP)
    {
        vparam.bps.i_method = RQCT_METHOD_CQP;
    }
    vparam.bps.i_bps = pCompPriv->sVideoBitrate.nTargetBitrate;
    vparam.bps.i_ref_qp = pCompPriv->sVideoBitrate.nRefQp;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_PARM_BPS Error = %s\n", __func__, strerror(errsv));
    }

    memset(&vparam, 0, sizeof(vparam));
    vparam.type = MVHE_PARM_HEVC;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -Get MVHE_PARM_HEVC Error = %s\n", __func__, strerror(errsv));
    }
    vparam.hevc.i_cqp_offset = pCompPriv->sVideoTrans.cqp_offset;
    vparam.hevc.b_deblocking_override_enable = pCompPriv->sVideoDblcoking.deblocking_filter_override_enabled_flag;
    vparam.hevc.b_deblocking_disable = pCompPriv->sVideoDblcoking.pps_deblocking_filter_disabled_flag;
    vparam.hevc.i_tc_offset_div2 = pCompPriv->sVideoDblcoking.pps_tc_offset_div2;
    vparam.hevc.i_beta_offset_div2 = pCompPriv->sVideoDblcoking.pps_beta_offset_div2;
    _OMX_PropertyGet("mstar.omx.vhe.cqp.offset", strValue, "13");
    value = atoi(strValue);
    if (value >= -12 && value <= 12)
    {
        vparam.hevc.i_cqp_offset = value;
    }
    vparam.hevc.b_sao_enable = pCompPriv->sVideoSao.b_sao_enable;
    vparam.hevc.b_ctu_qp_delta_enable = 1;
    vparam.hevc.b_strong_intra_smoothing = pCompPriv->sVideoPredUnit.strong_intra_smoothing_enabled_flag;
    vparam.hevc.b_constrained_intra_pred = pCompPriv->sVideoPredUnit.constrained_intra_pred_flag;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -Set MVHE_PARM_HEVC Error = %s\n", __func__, strerror(errsv));
    }

    memset(&vparam, 0, sizeof(vparam));
    vparam.type = MVHE_PARM_LTR;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s Get-MVHE_PARM_LTR Error = %s\n", __func__, strerror(errsv));
    }
    if (pCompPriv->sVideoRefParam.bEnablePred == OMX_FALSE && pCompPriv->sVideoRefParam.bVirtualIEnable == OMX_FALSE &&
        pCompPriv->sVideoRefParam.nEnhance == 0)
    {
        vparam.ltr.b_long_term_reference = 0;
        vparam.ltr.b_enable_pred = 0;
        vparam.ltr.i_ltr_period = 0;
    }
    else
    {
        vparam.ltr.b_long_term_reference = 1;
        vparam.ltr.b_enable_pred = pCompPriv->sVideoRefParam.bEnablePred;
        if (pCompPriv->sVideoRefParam.bVirtualIEnable)
        {
            vparam.ltr.i_ltr_period = pCompPriv->sVideoRefParam.n32VirtualIInterval;
        }
        else
        {
            vparam.ltr.i_ltr_period = pCompPriv->sVideoRefParam.nEnhance + 1;
        }
    }
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s Set-MVHE_PARM_LTR Error = %s\n", __func__, strerror(errsv));
    }

    memset(&vparam, 0, sizeof(vparam));
    vparam.type = MVHE_PARM_VUI;
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_G_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s Get-MVHE_PARM_VUI Error = %s\n", __func__, strerror(errsv));
    }
    if (pCompPriv->sVideoVUI.vui_present_flag == OMX_TRUE)
    {
        if (pCompPriv->sVideoVUI.video_full_range_flag == OMX_TRUE)
        {
            vparam.vui.b_video_full_range = 1;
        }
        if (pCompPriv->sVideoVUI.timing_info_pres_flag == OMX_TRUE)
        {
            vparam.vui.b_timing_info_pres = 1;
        }
    }
    else
    {
        vparam.vui.b_video_full_range = 0;
        vparam.vui.b_timing_info_pres = 0;
    }
    err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_PARM, &vparam);
    if (err)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s Set-MVHE_PARM_VUI Error = %s\n", __func__, strerror(errsv));
    }
}

void omx_vhe_component_SetupConfigs(omx_vhe_component_PrivateType *pCompPriv)
{
    int err = 0;
    OMX_U32 i;
    mvhe_ctrl vctrl;
    OMX_U32 nRoiRegion;
    OMX_U32 nFramePixel;

    DisableRCSkip = OMX_TRUE;
    pthread_mutex_lock(&pCompPriv->config_mutex);

    if (pCompPriv->bChangedMSliceConfig == OMX_TRUE)
    {
        memset(&vctrl, 0, sizeof(vctrl));
        vctrl.spl.i_type = MVHE_CTRL_SPL;
        vctrl.spl.i_rows = pCompPriv->sVideoMSlice.nRows;
        vctrl.spl.i_bits = pCompPriv->sVideoMSlice.nBits;
        err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_SPL Error = %x\n", __func__, err);
        }
        pCompPriv->bChangedMSliceConfig = OMX_FALSE;
    }

    if (pCompPriv->bChangedEntropyConfig == OMX_TRUE)
    {
        memset(&vctrl, 0, sizeof(vctrl));
        vctrl.bac.i_type = MVHE_CTRL_BAC;
        vctrl.bac.b_init = pCompPriv->sVideoEntropy.cabac_init_flag;
        err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_BAC Error = %x\n", __func__, err);
        }
        pCompPriv->bChangedEntropyConfig = OMX_FALSE;
    }

    if (pCompPriv->bChangedDblkConfig == OMX_TRUE)
    {
        memset(&vctrl, 0, sizeof(vctrl));
        vctrl.dbk.i_type = MVHE_CTRL_DBK;
        vctrl.dbk.b_override = pCompPriv->sVideoSliceDeblocking.deblocking_filter_override_flag;
        vctrl.dbk.b_disable = pCompPriv->sVideoSliceDeblocking.slice_deblocking_filter_disabled_flag;
        vctrl.dbk.i_tc_offset_div2 = pCompPriv->sVideoSliceDeblocking.slice_tc_offset_div2;
        vctrl.dbk.i_beta_offset_div2 = pCompPriv->sVideoSliceDeblocking.slice_beta_offset_div2;
        err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_DBK Error = %x\n", __func__, err);
        }
        pCompPriv->bChangedDblkConfig = OMX_FALSE;
    }

    if (pCompPriv->bChangedNewSeq == OMX_TRUE)
    {
        memset(&vctrl, 0, sizeof(vctrl));
        vctrl.seq.i_type = MVHE_CTRL_SEQ;
        vctrl.seq.i_pixelw = pCompPriv->sNewSeq.nWidth;
        vctrl.seq.i_pixelh = pCompPriv->sNewSeq.nHeight;
        vctrl.seq.n_fps = pCompPriv->sNewSeq.sFramerate.nFmrateNum;
        vctrl.seq.d_fps = pCompPriv->sNewSeq.sFramerate.nFmrateDen;
        if (vctrl.seq.n_fps > 0 && vctrl.seq.d_fps > 0)
        {
            err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_SEQ Error = %x\n", __func__, err);
            }
        }
        else
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_SEQ Error = %x\n", __func__, err);
        }
        DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -vctrl.seq.i_pixelw = %d\n", __func__, vctrl.seq.i_pixelw);
        DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -vctrl.seq.i_pixelh = %d\n", __func__, vctrl.seq.i_pixelh);
        DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -vctrl.seq.n_fps = %d\n", __func__, vctrl.seq.n_fps);
        DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -vctrl.seq.d_fps = %d\n", __func__, vctrl.seq.d_fps);
        pCompPriv->bChangedNewSeq = OMX_FALSE;
        pCompPriv->nChangedNewSeqSkipCnt = 1;

        for (i = 0; i < ROI_NUM; i++)
        {
            nRoiRegion = pCompPriv->sVideoROI[i].nCbW * pCompPriv->sVideoROI[i].nCbH;
            nFramePixel = pCompPriv->sNewSeq.nWidth * pCompPriv->sNewSeq.nHeight;
            memset(&vctrl, 0, sizeof(vctrl));
            vctrl.roi.i_type = MVHE_CTRL_ROI;
            vctrl.roi.i_index = 1 - pCompPriv->sVideoROI[i].nIdx;
            if (pCompPriv->sVideoROI[i].bEnable == OMX_TRUE)
            {
                vctrl.roi.i_dqp = pCompPriv->sVideoROI[i].nDqp;
            }
            if (pCompPriv->sVideoROI[i].nCbW == 0 || pCompPriv->sVideoROI[i].nCbH == 0 || pCompPriv->sVideoROI[i].nDqp > 15)
            {
                vctrl.roi.i_dqp = 0;
                err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
                if (err)
                {
                    DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_ROI Error = %x\n", __func__, err);
                }
            }
            else
            {
                pCompPriv->sVideoROI[i].nCbX = pCompPriv->sVideoROI[i].nCbX * pCompPriv->sNewSeq.nWidth / pCompPriv->PreSeqWidth;
                vctrl.roi.i_cbx = (pCompPriv->sVideoROI[i].nCbX + 63) / 64;
                pCompPriv->sVideoROI[i].nCbY = pCompPriv->sVideoROI[i].nCbY * pCompPriv->sNewSeq.nHeight / pCompPriv->PreSeqHeight;
                vctrl.roi.i_cby = (pCompPriv->sVideoROI[i].nCbY + 63) / 64;
                pCompPriv->sVideoROI[i].nCbW = pCompPriv->sVideoROI[i].nCbW * pCompPriv->sNewSeq.nWidth / pCompPriv->PreSeqWidth;
                vctrl.roi.i_cbw = (pCompPriv->sVideoROI[i].nCbW + 63) / 64;
                if (vctrl.roi.i_cbw == 0)
                {
                    vctrl.roi.i_cbw = 1;
                }
                pCompPriv->sVideoROI[i].nCbH = pCompPriv->sVideoROI[i].nCbH * pCompPriv->sNewSeq.nHeight / pCompPriv->PreSeqHeight;
                vctrl.roi.i_cbh = (pCompPriv->sVideoROI[i].nCbH + 63) / 64;
                if (vctrl.roi.i_cbh == 0)
                {
                    vctrl.roi.i_cbh = 1;
                }
                vctrl.roi.i_dqp = vctrl.roi.i_dqp - (double)nRoiRegion / nFramePixel * vctrl.roi.i_dqp;
                err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
                if (err)
                {
                    DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_ROI Error = %x\n", __func__, err);
                }
            }
        }
        pCompPriv->PreSeqWidth = pCompPriv->sNewSeq.nWidth;
        pCompPriv->PreSeqHeight = pCompPriv->sNewSeq.nHeight;
    }

    for (i = 0; i < ROI_NUM; i++)
    {
        nRoiRegion = pCompPriv->sVideoROI[i].nCbW * pCompPriv->sVideoROI[i].nCbH;
        nFramePixel = pCompPriv->sNewSeq.nWidth * pCompPriv->sNewSeq.nHeight;
        if (pCompPriv->bChangedROIConfig[i] == OMX_TRUE)
        {
            memset(&vctrl, 0, sizeof(vctrl));
            vctrl.roi.i_type = MVHE_CTRL_ROI;
            vctrl.roi.i_index = 1 - pCompPriv->sVideoROI[i].nIdx;
            if (pCompPriv->sVideoROI[i].bEnable == OMX_TRUE)
            {
                vctrl.roi.i_dqp = pCompPriv->sVideoROI[i].nDqp;
            }
            if (pCompPriv->sVideoROI[i].nCbX > pCompPriv->sNewSeq.nWidth || pCompPriv->sVideoROI[i].nCbY > pCompPriv->sNewSeq.nHeight ||
                pCompPriv->sVideoROI[i].nCbW == 0 || pCompPriv->sVideoROI[i].nCbH == 0 || pCompPriv->sVideoROI[i].nDqp > 15)
            {
                pCompPriv->sVideoROI[i].nDqp = 0;
                pCompPriv->sVideoROI[i].nCbX = 0;
                pCompPriv->sVideoROI[i].nCbY = 0;
                pCompPriv->sVideoROI[i].nCbW = 0;
                pCompPriv->sVideoROI[i].nCbH = 0;
                vctrl.roi.i_dqp = 0;
                err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
                if (err)
                {
                    DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_ROI Error = %x\n", __func__, err);
                }
            }
            else
            {
                if (pCompPriv->sVideoROI[i].nCbX + pCompPriv->sVideoROI[i].nCbW > pCompPriv->sNewSeq.nWidth)
                {
                    pCompPriv->sVideoROI[i].nCbW = pCompPriv->sNewSeq.nWidth - pCompPriv->sVideoROI[i].nCbX;
                }
                if (pCompPriv->sVideoROI[i].nCbY + pCompPriv->sVideoROI[i].nCbH > pCompPriv->sNewSeq.nHeight)
                {
                    pCompPriv->sVideoROI[i].nCbH = pCompPriv->sNewSeq.nHeight - pCompPriv->sVideoROI[i].nCbY;
                }
                vctrl.roi.i_cbx = pCompPriv->sVideoROI[i].nCbX / 64;
                vctrl.roi.i_cby = pCompPriv->sVideoROI[i].nCbY / 64;
                vctrl.roi.i_cbw = (pCompPriv->sVideoROI[i].nCbW + 63) / 64;
                vctrl.roi.i_cbh = (pCompPriv->sVideoROI[i].nCbH + 63) / 64;
                vctrl.roi.i_dqp = vctrl.roi.i_dqp - (double)nRoiRegion / nFramePixel * vctrl.roi.i_dqp;
                err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_CTRL, &vctrl);
                if (err)
                {
                    DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -MVHE_CTRL_ROI Error = %x\n", __func__, err);
                }
            }
            pCompPriv->bChangedROIConfig[i] = OMX_FALSE;
        }
    }

    omx_vhe_Procfs_UpdateStaticAttribute(pCompPriv);
    pthread_mutex_unlock(&pCompPriv->config_mutex);
}

OMX_ERRORTYPE omx_vhe_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    omx_base_video_PortType *pInputPort = (omx_base_video_PortType *)pCompPriv->ports[0];
    omx_base_video_PortType *pOutputPort = (omx_base_video_PortType *)pCompPriv->ports[1];

    if (message->messageType == OMX_CommandStateSet)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "%s: Loaded<-->Idle\n", __func__);
        if (message->messageParam == OMX_StateIdle && pCompPriv->state == OMX_StateLoaded)
        {
            omx_vhe_component_SetupParams(pCompPriv);
            if (pInputPort->sPortParam.bEnabled == OMX_TRUE && pOutputPort->sPortParam.bEnabled == OMX_TRUE)
            {
                ioctl(pCompPriv->vhefd, IOCTL_MVHE_STREAMON);
            }
        }
        else if (message->messageParam == OMX_StateLoaded && pCompPriv->state == OMX_StateIdle)
        {
            ioctl(pCompPriv->vhefd, IOCTL_MVHE_STREAMOFF);
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        if (message->messageParam == 0)
        {
            OMX_CONFIG_PRECISEFRAMERATETYPE stPreciseFrameRate;

            if (pOutputPort->sPortParam.bEnabled == OMX_TRUE)
            {
                omx_vhe_component_SetupParams(pCompPriv);
                ioctl(pCompPriv->vhefd, IOCTL_MVHE_STREAMON);
            }
            setHeader(&stPreciseFrameRate, sizeof(OMX_CONFIG_PRECISEFRAMERATETYPE));
            if (pCompPriv->ports[0]->hTunneledComponent)
            {
                stPreciseFrameRate.nPortIndex = pCompPriv->ports[0]->nTunneledPort;
                stPreciseFrameRate.nFmrateNum = pCompPriv->sFps.sDstFrmRate.nFmrateNum;
                stPreciseFrameRate.nFmrateDen = pCompPriv->sFps.sDstFrmRate.nFmrateDen;
                OMX_SetConfig(pCompPriv->ports[0]->hTunneledComponent, OMX_IndexConfigPreciseFramerate, &stPreciseFrameRate);
            }
        }
        else if ((message->messageParam == 1 && pInputPort->sPortParam.bEnabled == OMX_TRUE) || message->messageParam == -1)
        {
            omx_vhe_component_SetupParams(pCompPriv);
            ioctl(pCompPriv->vhefd, IOCTL_MVHE_STREAMON);
        }
    }
    else if (message->messageType == OMX_CommandPortDisable)
    {
        if (message->messageParam == 0 || message->messageParam == 1 || message->messageParam == -1)
        {
            if (message->messageParam == 1 && pCompPriv->encoder_memory.bShrink == OMX_TRUE)
            {
                queue_t *pProcessedInputBufferQueue = pInputPort->pProcessedBufferQueue;
                OMX_BUFFERHEADERTYPE *pProcessedInputBuffer;

                while (getquenelem(pProcessedInputBufferQueue) > 0)
                {
                    pProcessedInputBuffer = dequeue(pProcessedInputBufferQueue);
                    if (pProcessedInputBuffer == NULL)
                    {
                        break;
                    }
                    pProcessedInputBuffer->nFlags = 0;
                    pInputPort->ReturnBufferFunction((omx_base_PortType *)pInputPort, pProcessedInputBuffer);
                }
            }
            ioctl(pCompPriv->vhefd, IOCTL_MVHE_STREAMOFF);
        }
    }
    return omx_base_component_MessageHandler(openmaxStandComp, message);
}

void omx_vhe_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    int i;
    int err;
    int index;
    OMX_BOOL foundBuffer = OMX_FALSE;
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    omx_base_video_PortType *pInPort = (omx_base_video_PortType *)pCompPriv->ports[0];
    MST_KMA *pInKma = pInputBuffer->pAppPrivate;
    MST_KMA *pOutKma;
    int nWidth = pInPort->sPortParam.format.video.nFrameWidth;
    int nHeight = pInPort->sPortParam.format.video.nFrameHeight;
    OMX_U32 nDuration;
    struct timeval startTime = { 0 }, endTime = { 0 };
    struct timeval BeforeEncodeTime = { 0 }, AfterEncodeTime = { 0 };
    mvhe_buff vbuff[3];

    if (pInputBuffer->nTimeStamp < pCompPriv->nLastTimeStamp)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "VHE_ERR!! TS[%lld] pbuffer [%p] phy_addr<0x%X>\n", pInputBuffer->nTimeStamp, pInputBuffer, (unsigned int)pInKma->pPhys);
    }
    pCompPriv->nLastTimeStamp = pInputBuffer->nTimeStamp;

    if (DisableRCSkip == OMX_FALSE && pCompPriv->sFps.sDstFrmRate.nFmrateNum > pCompPriv->sFps.sDstFrmRate.nFmrateDen * 5 &&
        pCompPriv->nSkipBufCount)
    {
        if (pCompPriv->nSkipBufCount > pCompPriv->sVideoBitrate.nGop / 2)
        {
            if (pCompPriv->uFrameCount % 2 == 0 || pCompPriv->uFrameCount % 3 == 0)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_FULL_SEQ, "(1)RC skip frame nSkipBufCount<%ld> <%llu>\n", pCompPriv->nSkipBufCount, pInputBuffer->nTimeStamp);
                pInputBuffer->nFilledLen = 0;
                pOutputBuffer->nFilledLen = 0;
                pCompPriv->nSkipBufCount--;
                pCompPriv->uFrameCount++;
                return;
            }
        }
        else if (pCompPriv->uFrameCount % 2 == 0)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_FULL_SEQ, "(2)RC skip frame nSkipBufCount<%ld> <%llu>\n", pCompPriv->nSkipBufCount, pInputBuffer->nTimeStamp);
            AddNewFrame(&pCompPriv->sFpsCountCtx, OMX_TRUE, pInputBuffer->nTimeStamp);
            pInputBuffer->nFilledLen = 0;
            pOutputBuffer->nFilledLen = 0;
            pCompPriv->nSkipBufCount--;
            pCompPriv->uFrameCount++;
            return;
        }
    }

    if (pInputBuffer->pBuffer)
    {
        for (index = 0; index < pInPort->sPortParam.nBufferCountActual; index++)
        {
            if (pInputBuffer->pBuffer == pInPort->pInternalBufferStorage[index]->pBuffer)
            {
                foundBuffer = OMX_TRUE;
                break;
            }
        }
    }
    if (!foundBuffer)
    {
        AddNewFrame(&pCompPriv->sFpsCountCtx, OMX_FALSE, pInputBuffer->nTimeStamp);
        pInputBuffer->nFilledLen = 0;
        pOutputBuffer->nFilledLen = 0;
        return;
    }

    pOutKma = pOutputBuffer->pAppPrivate;
    gettimeofday(&startTime, NULL);
    if (pCompPriv->bEncIsBusy == OMX_FALSE)
    {
        if (pCompPriv->sColor2Grey.bColor2Grey == OMX_TRUE)
        {
            memset(pInputBuffer->pBuffer + ALIGN_UP((OMX_U32)(nWidth * nHeight), 256), 0x80, ALIGN_UP((OMX_U32)(nWidth * nHeight) / 2, 256));
        }
        omx_vhe_component_SetupConfigs(pCompPriv);
        if (pCompPriv->nChangedNewSeqSkipCnt)
        {
            AddNewFrame(&pCompPriv->sFpsCountCtx, OMX_FALSE, pInputBuffer->nTimeStamp);
            pInputBuffer->nFilledLen = 0;
            pOutputBuffer->nFilledLen = 0;
            pCompPriv->nChangedNewSeqSkipCnt--;
            return;
        }

        memset(&vbuff[0], 0, sizeof(mvhe_buff));
        vbuff[0].i_index = index;
        vbuff[0].i_memory = MVHE_MEMORY_MMAP;
        vbuff[0].i_width = pCompPriv->sNewSeq.nWidth;
        vbuff[0].i_height = pCompPriv->sNewSeq.nHeight;
        vbuff[0].i_planes = 2;
        if (pInKma->stDMALayoutInfo.pLuma)
        {
            vbuff[0].planes[0].i_size = pInKma->stDMALayoutInfo.nLumaSize;
            vbuff[0].planes[1].i_size = pInKma->stDMALayoutInfo.nChromaSize;
            if ((OMX_U32)vbuff[0].planes[0].i_size < vbuff[0].i_width * vbuff[0].i_height ||
                (OMX_U32)vbuff[0].planes[1].i_size < vbuff[0].i_width * vbuff[0].i_height / 2)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s()-luma<%lubytes>, chroma<%lubytes>, resolution<%dx%d>\n", __func__, pInKma->stDMALayoutInfo.nLumaSize,
                    pInKma->stDMALayoutInfo.nChromaSize, vbuff[0].i_width, vbuff[0].i_height);
                AddNewFrame(&pCompPriv->sFpsCountCtx, OMX_FALSE, pInputBuffer->nTimeStamp);
                pInputBuffer->nFilledLen = 0;
                pOutputBuffer->nFilledLen = 0;
                return;
            }
            vbuff[0].planes[0].i_bias = pInKma->offset;
            vbuff[0].planes[0].mem.phys = (unsigned long)pInKma->stDMALayoutInfo.pLuma - pInKma->offset;
            vbuff[0].planes[1].i_bias = pInKma->offset / 2;
            vbuff[0].planes[1].mem.phys = (unsigned long)pInKma->stDMALayoutInfo.pChroma - pInKma->offset / 2;
        }
        else
        {
            vbuff[0].planes[0].i_bias = pInPort->sPortParam.nBufferAddrOffset;
            vbuff[0].planes[0].mem.phys = (unsigned long)pInKma->pPhys;
            vbuff[0].planes[0].i_size = ALIGN_UP((OMX_U32)(nWidth * nHeight), 256) + pInPort->sPortParam.nBufferAddrOffset;
            vbuff[0].planes[1].i_bias = pInPort->sPortParam.nBufferAddrOffset / 2;
            vbuff[0].planes[1].mem.phys = vbuff[0].planes[0].mem.phys + vbuff[0].planes[0].i_size;
            vbuff[0].planes[1].i_size = ALIGN_UP((OMX_U32)(nWidth * nHeight) / 2, 256) + pInPort->sPortParam.nBufferAddrOffset / 2;
        }
        if (pCompPriv->sVideoDisposable.bDisposable == OMX_TRUE)
        {
            vbuff[0].i_flags |= MVHE_FLAGS_DISPOSABLE;
        }
        if (pCompPriv->sNightScene.bNightSceneEnable == OMX_TRUE)
        {
            vbuff[0].i_flags |= MVHE_FLAGS_NIGHT_MODE;
        }
        if (pCompPriv->bChangedIntraVOPRefreshConfig == OMX_TRUE && pCompPriv->sVideoIntraVOPRefresh.IntraRefreshVOP == OMX_TRUE)
        {
            pCompPriv->bChangedIntraVOPRefreshConfig = OMX_FALSE;
            pCompPriv->sVideoIntraVOPRefresh.IntraRefreshVOP = OMX_FALSE;
            vbuff[0].i_flags |= MVHE_FLAGS_IDR;
            DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "%s: >>>>>Request IDR Frame<<<<<\n", __func__);
        }

        memset(&vbuff[1], 0, sizeof(mvhe_buff));
        memset(&vbuff[2], 0, sizeof(mvhe_buff));
        pthread_mutex_lock(&pCompPriv->config_mutex);
        if (pCompPriv->sSEI.count)
        {
            vbuff[2].i_planes = 1;
            vbuff[2].i_memory = MVHE_MEMORY_USER;
            vbuff[2].planes[0].i_size = SEI_LEN;
            for (i = 0; i < pCompPriv->sSEI.count; i++)
            {
                if (pCompPriv->sSEI.userdata[i].length == 0)
                {
                    break;
                }
                vbuff[2].planes[0].mem.uptr = pCompPriv->sSEI.userdata[i].data;
                vbuff[2].planes[0].i_used = pCompPriv->sSEI.userdata[i].length;
                ioctl(pCompPriv->vhefd, IOCTL_MVHE_S_DATA, &vbuff[2]);
            }
            pCompPriv->sSEI.count = 0;
        }
        pthread_mutex_unlock(&pCompPriv->config_mutex);

        vbuff[1].i_flags = 0;
        vbuff[1].i_memory = MVHE_MEMORY_MMAP;
        vbuff[1].i_planes = 1;
        vbuff[1].planes[0].mem.phys = (unsigned long)pOutKma->pPhys;
        vbuff[1].planes[0].i_size = pOutKma->mem_size;
        vbuff[1].planes[0].i_used = 0;

        gettimeofday(&BeforeEncodeTime, NULL);
        pCompPriv->uInEncoderFrameCount++;
        if (pCompPriv->pProcData)
        {
            pCompPriv->pProcData->sEncoderInfo.uInEncoderFrameCount = pCompPriv->uInEncoderFrameCount;
        }
        err = ioctl(pCompPriv->vhefd, IOCTL_MVHE_ENCODE, vbuff);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -IOCTL_MVHE_ENCODE Error = %x\n", __func__, err);
            AddNewFrame(&pCompPriv->sFpsCountCtx, OMX_FALSE, pInputBuffer->nTimeStamp);
            pInputBuffer->nFilledLen = 0;
            pOutputBuffer->nFilledLen = 0;
            return;
        }
        pCompPriv->uOutEncoderFrameCount++;
        if (pCompPriv->pProcData)
        {
            pCompPriv->pProcData->sEncoderInfo.uOutEncoderFrameCount = pCompPriv->uOutEncoderFrameCount;
        }

        if (vbuff[0].i_index == -1)
        {
            pInputBuffer->nFlags |= OMX_BUFFERFLAG_CACHED;
            if (pInPort->pInternalBufferStorage[index]->pBuffer)
            {
                pInputBuffer->pEncoderRetrunBuffer = NULL;
            }
        }
        else if (vbuff[0].i_index != index)
        {
            pInputBuffer->nFlags |= OMX_BUFFERFLAG_CACHED | OMX_BUFFERFLAG_RETURN_PREV;
            if (pInPort->pInternalBufferStorage[vbuff[0].i_index]->pBuffer)
            {
                pInputBuffer->pEncoderRetrunBuffer = pInPort->pInternalBufferStorage[vbuff[0].i_index]->pBuffer;
            }
        }
        else
        {
            pInputBuffer->nFlags |= OMX_BUFFERFLAG_RETURN_PREV;
            if (pCompPriv->encoder_memory.bShrink == OMX_TRUE && pCompPriv->sVideoBitrate.nGop > 1)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s VHE driver Shrink mode not cache buffer \n", __func__);
            }
        }

        gettimeofday(&AfterEncodeTime, NULL);
        pOutputBuffer->nFlags = OMX_BUFFERFLAG_SOP;
        pOutputBuffer->nFilledLen = vbuff[1].planes[0].i_used;
        pOutputBuffer->nOffset = vbuff[1].planes[0].i_bias;

        if (vbuff[1].i_flags & MVHE_FLAGS_IDR)
        {
            pCompPriv->uOneGOPTotalBits = vbuff[1].planes[0].i_used;
            pCompPriv->nLastIFrameTS = pOutputBuffer->nTimeStamp;
        }
        else
        {
            pCompPriv->uOneGOPTotalBits += vbuff[1].planes[0].i_used;
        }

        if (DisableRCSkip == OMX_FALSE)
        {
            OMX_U32 nBits = (pCompPriv->uOneGOPTotalBits - pOutputBuffer->nFilledLen) * 8;
            OMX_TICKS nTicks = pOutputBuffer->nTimeStamp - pCompPriv->nLastIFrameTS;
            OMX_U32 nTotalBits = pCompPriv->uOneGOPTotalBits * 8;
            OMX_U32 nGopBits;

            if (pCompPriv->sAdRc.eControlMethod == OMX_Video_ControlRateConstant)
            {
                nGopBits = pCompPriv->sFps.sDstFrmRate.nFmrateDen * pCompPriv->sAdRc.type.stH265Cbr.nBitrate * pCompPriv->sAdRc.type.stH265Cbr.nGop /
                           pCompPriv->sFps.sDstFrmRate.nFmrateNum;
                if ((float)nBits / 1.2f > (float)nGopBits)
                {
                    if (pCompPriv->nSkipBufCount == 0)
                    {
                        pCompPriv->nSkipBufCount = pCompPriv->sAdRc.type.stH265Cbr.nGop / 2;
                    }
                    DEBUG(VVHE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<%ld>bytes<2>VHE_BitRate<%12ld> <%9ld>\n", pOutputBuffer->nFilledLen, nBits, (OMX_U32)((float)nTotalBits / ((float)nTicks / 1000000.0f)));
                }
                else if ((float)nBits / 1.1f > (float)nGopBits)
                {
                    if (pCompPriv->nSkipBufCount == 0)
                    {
                        pCompPriv->nSkipBufCount = pCompPriv->sAdRc.type.stH265Cbr.nGop / 4;
                    }
                    DEBUG(VVHE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<%ld>bytes<1>VHE_BitRate<%12ld> <%9ld>\n", pOutputBuffer->nFilledLen, nBits, (OMX_U32)((float)nTotalBits / ((float)nTicks / 1000000.0f)));
                }
            }
            else if (pCompPriv->sAdRc.eControlMethod == OMX_Video_ControlRateVariable)
            {
                nGopBits = pCompPriv->sFps.sDstFrmRate.nFmrateDen * pCompPriv->sAdRc.type.stH265Vbr.nMaxBitrate * pCompPriv->sAdRc.type.stH265Vbr.nGop /
                           pCompPriv->sFps.sDstFrmRate.nFmrateNum;
                if ((float)nBits / 1.1f > (float)nGopBits)
                {
                    if (pCompPriv->nSkipBufCount == 0 || pCompPriv->nSkipBufCount == pCompPriv->sAdRc.type.stH265Vbr.nGop / 2 - 2)
                    {
                        pCompPriv->nSkipBufCount = pCompPriv->sAdRc.type.stH265Vbr.nGop / 4 * 3;
                    }
                    DEBUG(VVHE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<2>VHE_BitRate<%12ld> <%9ld>\n", nBits, (OMX_U32)((float)nTotalBits / ((float)nTicks / 1000000.0f)));
                }
                else if (nBits > nGopBits)
                {
                    if (pCompPriv->nSkipBufCount == 0)
                    {
                        pCompPriv->nSkipBufCount = pCompPriv->sAdRc.type.stH265Vbr.nGop / 2;
                    }
                    DEBUG(VVHE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<1>VHE_BitRate<%12ld> <%9ld>\n", nBits, (OMX_U32)((float)nTotalBits / ((float)nTicks / 1000000.0f)));
                }
            }
        }

        if (vbuff[1].i_flags & MVHE_FLAGS_DISPOSABLE)
        {
            pOutputBuffer->nFlags |= OMX_BUFFERFLAG_DISPOSABLE;
        }
        if (vbuff[1].i_flags & MVHE_FLAGS_IDR)
        {
            pOutputBuffer->nFlags |= OMX_BUFFERFLAG_SYNCFRAME;
        }
        else if (vbuff[1].i_flags & MVHE_FLAGS_LTR_PFRAME)
        {
            pOutputBuffer->nFlags |= OMX_BUFFERFLAG_LTR_PFRAME;
        }
        if (vbuff[1].i_flags & MVHE_FLAGS_EOP)
        {
            pCompPriv->bEncIsBusy = OMX_FALSE;
            if (pCompPriv->pProcData)
            {
                memcpy(&pCompPriv->pProcData->sEncoderInfo.sInputBuffer, pInputBuffer, sizeof(OMX_BUFFERHEADERTYPE));
            }
            pInputBuffer->nFilledLen = 0;
            pOutputBuffer->nFlags |= OMX_BUFFERFLAG_EOP;
        }
        else
        {
            pCompPriv->bEncIsBusy = OMX_TRUE;
        }
    }
    else
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s: >>>>>Encode Is Busy<<<<<\n", __func__);
    }

    gettimeofday(&endTime, NULL);
    nDuration = (OMX_U32)((endTime.tv_sec - startTime.tv_sec) * 1000000 + endTime.tv_usec - startTime.tv_usec) / 1000;
    pCompPriv->uFrameCount++;
    AddNewFrame(&pCompPriv->sFpsCountCtx, OMX_TRUE, pInputBuffer->nTimeStamp);
    if (nDuration >= pCompPriv->uMAX_FrameEncode_Duration)
    {
        pCompPriv->uMAX_FrameEncode_Duration = nDuration;
    }
    if (nDuration <= pCompPriv->uMIN_FrameEncode_Duration)
    {
        pCompPriv->uMIN_FrameEncode_Duration = nDuration;
    }
    pCompPriv->uTOTAL_FrameEncode_Duration += nDuration;
    pCompPriv->uAVG_FrameEncode_Duration = pCompPriv->uTOTAL_FrameEncode_Duration / pCompPriv->uFrameCount;

    if (pCompPriv->pProcData)
    {
        struct ENCODER_INFO *pInfo = &pCompPriv->pProcData->sEncoderInfo;

        pInfo->uNOW_FrameEncode_Duration = nDuration;
        pInfo->uAVG_FrameEncode_Duration = pCompPriv->uAVG_FrameEncode_Duration;
        pInfo->uMAX_FrameEncode_Duration = pCompPriv->uMAX_FrameEncode_Duration;
        pInfo->uMIN_FrameEncode_Duration = pCompPriv->uMIN_FrameEncode_Duration;
        pInfo->uTOTAL_FrameEncode_Duration = pCompPriv->uTOTAL_FrameEncode_Duration;
        pInfo->uEncodedFrameCount = pCompPriv->uFrameCount;
        pInfo->CostTimeUs_BeforeEncoding = TIMEVAL_US(BeforeEncodeTime) - TIMEVAL_US(startTime);
        pInfo->CostTimeUs_OfEncoding = TIMEVAL_US(AfterEncodeTime) - TIMEVAL_US(BeforeEncodeTime);
        pInfo->CostTimeUs_AfterEncoding = TIMEVAL_US(endTime) - TIMEVAL_US(AfterEncodeTime);
        sprintf(pInfo->EncodedFps, "%0.2f fps", GetCurrentFramerate(&pCompPriv->sFpsCountCtx));
        memcpy(&pInfo->sOutputBuffer, pOutputBuffer, sizeof(OMX_BUFFERHEADERTYPE));
    }
}

OMX_ERRORTYPE omx_vhe_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;

    if (ComponentParameterStructure == NULL)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s parameter provided is null! err = %x\n", __func__, OMX_ErrorBadParameter);
        return OMX_ErrorBadParameter;
    }

    switch (nParamIndex)
    {
    case OMX_IndexParamVideoInit:
        eError = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        memcpy(ComponentParameterStructure, &pCompPriv->sPortTypesParam[OMX_PortDomainVideo], sizeof(OMX_PORT_PARAM_TYPE));
        break;
    case OMX_IndexParamVideoPortFormat:
    {
        OMX_VIDEO_PARAM_PORTFORMATTYPE *pVideoPortFormat = ComponentParameterStructure;
        omx_base_video_PortType *port;

        eError = checkHeader(pVideoPortFormat, sizeof(OMX_VIDEO_PARAM_PORTFORMATTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pVideoPortFormat->nPortIndex > 1)
        {
            eError = OMX_ErrorBadPortIndex;
            break;
        }
        port = (omx_base_video_PortType *)pCompPriv->ports[pVideoPortFormat->nPortIndex];
        memcpy(pVideoPortFormat, &port->sVideoParam, sizeof(OMX_VIDEO_PARAM_PORTFORMATTYPE));
        break;
    }
    case OMX_IndexParamVideoAvc:
    case OMX_IndexParamVideoH265Gop:
    {
        OMX_VIDEO_PARAM_AVCTYPE *pVideoAvc = ComponentParameterStructure;

        eError = checkHeader(pVideoAvc, sizeof(OMX_VIDEO_PARAM_AVCTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoAvcParam.nPortIndex != pVideoAvc->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoAvc, &pCompPriv->sVideoAvcParam, sizeof(OMX_VIDEO_PARAM_AVCTYPE));
        break;
    }
    case OMX_IndexParamVideoReference:
    {
        OMX_VIDEO_PARAM_REFERENCETYPE *pRef = ComponentParameterStructure;

        eError = checkHeader(pRef, sizeof(OMX_VIDEO_PARAM_REFERENCETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pRef->nPortIndex, pRef, sizeof(OMX_VIDEO_PARAM_REFERENCETYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        memcpy(pRef, &pCompPriv->sVideoRefParam, sizeof(OMX_VIDEO_PARAM_REFERENCETYPE));
        break;
    }
    case OMX_IndexParamVideoBitrate:
    {
        OMX_VIDEO_PARAM_BITRATETYPE *pBitrate = ComponentParameterStructure;

        eError = checkHeader(pBitrate, sizeof(OMX_VIDEO_PARAM_BITRATETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoBitrate.nPortIndex != pBitrate->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pBitrate, &pCompPriv->sVideoBitrate, sizeof(OMX_VIDEO_PARAM_BITRATETYPE));
        break;
    }
    case OMX_IndexParamVideoMotionVector:
    {
        OMX_VIDEO_PARAM_MOTIONVECTORTYPE *pVideoMv = ComponentParameterStructure;

        eError = checkHeader(pVideoMv, sizeof(OMX_VIDEO_PARAM_MOTIONVECTORTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoMv.nPortIndex != pVideoMv->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoMv, &pCompPriv->sVideoMv, sizeof(OMX_VIDEO_PARAM_MOTIONVECTORTYPE));
        break;
    }
    case OMX_IndexParamVideoH265Dblk:
    {
        OMX_VIDEO_PARAM_H265_DBLOCKING *pVideoDBLK = ComponentParameterStructure;

        eError = checkHeader(pVideoDBLK, sizeof(OMX_VIDEO_PARAM_H265_DBLOCKING));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoDblcoking.nPortIndex != pVideoDBLK->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoDBLK, &pCompPriv->sVideoDblcoking, sizeof(OMX_VIDEO_PARAM_H265_DBLOCKING));
        break;
    }
    case OMX_IndexParamVideoH265Sao:
    {
        OMX_VIDEO_PARAM_H265_SAO *pVideoSao = ComponentParameterStructure;

        eError = checkHeader(pVideoSao, sizeof(OMX_VIDEO_PARAM_H265_SAO));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoSao.nPortIndex != pVideoSao->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoSao, &pCompPriv->sVideoSao, sizeof(OMX_VIDEO_PARAM_H265_SAO));
        break;
    }
    case OMX_IndexParamVideoH265Trans:
    {
        OMX_VIDEO_PARAM_H265_TRANS *pVideoTrans = ComponentParameterStructure;

        eError = checkHeader(pVideoTrans, sizeof(OMX_VIDEO_PARAM_H265_TRANS));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoTrans.nPortIndex != pVideoTrans->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoTrans, &pCompPriv->sVideoTrans, sizeof(OMX_VIDEO_PARAM_H265_TRANS));
        break;
    }
    case OMX_IndexParamVideoH265PredUnit:
    {
        OMX_VIDEO_PARAM_H265_PU *pVideoPredUnit = ComponentParameterStructure;

        eError = checkHeader(pVideoPredUnit, sizeof(OMX_VIDEO_PARAM_H265_PU));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoPredUnit.nPortIndex != pVideoPredUnit->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoPredUnit, &pCompPriv->sVideoPredUnit, sizeof(OMX_VIDEO_PARAM_H265_PU));
        break;
    }
    case OMX_IndexParamVideoH265Disposable:
    {
        OMX_VIDEO_PARAM_H265_DISPOSABLE *pVideoDisposable = ComponentParameterStructure;

        eError = checkHeader(pVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoDisposable.nPortIndex != pVideoDisposable->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        memcpy(pVideoDisposable, &pCompPriv->sVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        break;
    }
    case OMX_IndexParamVideoVui:
    {
        OMX_VIDEO_PARAM_VUI *pVideoVUI = ComponentParameterStructure;

        eError = checkHeader(pVideoVUI, sizeof(OMX_VIDEO_PARAM_VUI));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoVUI.nPortIndex != pVideoVUI->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        pVideoVUI->vui_present_flag = pCompPriv->sVideoVUI.vui_present_flag;
        pVideoVUI->video_format = pCompPriv->sVideoVUI.video_format;
        pVideoVUI->video_full_range_flag = pCompPriv->sVideoVUI.video_full_range_flag;
        pVideoVUI->timing_info_pres_flag = pCompPriv->sVideoVUI.timing_info_pres_flag;
        break;
    }
    case OMX_IndexParamVideoEncoderMemShrink:
    {
        OMX_VIDEO_PARAM_MemShrink *pVideoMemShrink = ComponentParameterStructure;

        eError = checkHeader(pVideoMemShrink, sizeof(OMX_VIDEO_PARAM_MemShrink));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        pVideoMemShrink->bShrink = pCompPriv->encoder_memory.bShrink;
        break;
    }
    case OMX_IndexParamStandardComponentRole:
    {
        OMX_PARAM_COMPONENTROLETYPE *pCompRole = ComponentParameterStructure;

        eError = checkHeader(pCompRole, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        strcpy((char *)pCompRole->cRole, VHE_COMPONENT_ROLE);
        break;
    }
    default:
        eError = omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }
    return eError;
}

OMX_ERRORTYPE omx_vhe_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    omx_base_video_PortType *pBasePort;

    if (ComponentParameterStructure == NULL)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s parameter provided is null! err = %x\n", __func__, OMX_ErrorBadParameter);
        return OMX_ErrorBadParameter;
    }

    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
    {
        OMX_PARAM_PORTDEFINITIONTYPE *pPortDef = ComponentParameterStructure;
        OMX_U32 nPictW, nPictH;

        eError = checkHeader(pPortDef, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        pBasePort = (omx_base_video_PortType *)pCompPriv->ports[pPortDef->nPortIndex];
        if (pPortDef->nBufferCountActual < pBasePort->sPortParam.nBufferCountMin || pPortDef->nBufferCountActual > MAX_PORT_BUFFER)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pPortDef->nPortIndex == 0)
        {
            nPictW = ALIGN_UP(pPortDef->format.video.nFrameWidth, 32);
            nPictH = ALIGN_UP(pPortDef->format.video.nFrameHeight, 32);
            pBasePort->sPortParam.format.video.nBitrate = 0;
            pBasePort->sPortParam.format.video.nSliceHeight = pPortDef->format.video.nFrameHeight;
            pBasePort->sPortParam.nBufferAddrOffset = pPortDef->nBufferAddrOffset;
            pBasePort->sPortParam.nBufferCountActual = pPortDef->nBufferCountActual;
            if (pPortDef->nBufferSize > CalculateBufferSize(nPictW, nPictH, pPortDef->nBufferAddrOffset, pPortDef->format.video.eColorFormat))
            {
                pBasePort->sPortParam.nBufferSize = pPortDef->nBufferSize;
            }
            else
            {
                pBasePort->sPortParam.nBufferSize = CalculateBufferSize(nPictW, nPictH, pPortDef->nBufferAddrOffset, pPortDef->format.video.eColorFormat);
            }
        }
        else if (pPortDef->nPortIndex == 1)
        {
            pBasePort->sPortParam.nBufferSize = pPortDef->nBufferSize;
            pBasePort->sPortParam.nBufferCountActual = pPortDef->nBufferCountActual;
            pBasePort->sPortParam.format.video.nBitrate = pPortDef->format.video.nBitrate;
            pBasePort->sPortParam.format.video.nSliceHeight = pPortDef->format.video.nFrameHeight;
            pCompPriv->sVideoBitrate.nTargetBitrate = pPortDef->format.video.nBitrate;
            pCompPriv->sNewSeq.nWidth = pBasePort->sPortParam.format.video.nFrameWidth;
            pCompPriv->sNewSeq.nHeight = pBasePort->sPortParam.format.video.nFrameHeight;
            pCompPriv->sNewSeq.sFramerate.nFmrateNum = pBasePort->sPortParam.format.video.xFramerate * 1024;
            pCompPriv->sNewSeq.sFramerate.nFmrateDen = 1024;
            pCompPriv->PreSeqWidth = pCompPriv->sNewSeq.nWidth;
            pCompPriv->PreSeqHeight = pCompPriv->sNewSeq.nHeight;
        }
        else
        {
            eError = OMX_ErrorBadParameter;
        }
        break;
    }
    case OMX_IndexParamVideoPortFormat:
    {
        OMX_VIDEO_PARAM_PORTFORMATTYPE *pVideoPortFormat = ComponentParameterStructure;

        eError = checkHeader(pVideoPortFormat, sizeof(OMX_VIDEO_PARAM_PORTFORMATTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoPortFormat->nPortIndex, pVideoPortFormat, sizeof(OMX_VIDEO_PARAM_PORTFORMATTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        if (pVideoPortFormat->nPortIndex > 1)
        {
            return OMX_ErrorBadPortIndex;
        }
        pBasePort = (omx_base_video_PortType *)pCompPriv->ports[pVideoPortFormat->nPortIndex];
        memcpy(&pBasePort->sVideoParam, pVideoPortFormat, sizeof(OMX_VIDEO_PARAM_PORTFORMATTYPE));
        pBasePort->sPortParam.format.video.eColorFormat = pVideoPortFormat->eColorFormat;
        pBasePort->sPortParam.format.video.eCompressionFormat = pVideoPortFormat->eCompressionFormat;
        break;
    }
    case OMX_IndexParamVideoAvc:
    case OMX_IndexParamVideoH265Gop:
    {
        OMX_VIDEO_PARAM_AVCTYPE *pVideoAvc = ComponentParameterStructure;

        eError = checkHeader(pVideoAvc, sizeof(OMX_VIDEO_PARAM_AVCTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoAvcParam.nPortIndex != pVideoAvc->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoAvc->nPortIndex, pVideoAvc, sizeof(OMX_VIDEO_PARAM_AVCTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoAvcParam.nPFrames = pVideoAvc->nPFrames;
        pCompPriv->sVideoBitrate.nGop = pVideoAvc->nPFrames + 1;
        pCompPriv->sVideoAvcParam.bconstIpred = pVideoAvc->bconstIpred;
        pCompPriv->sVideoAvcParam.eLoopFilterMode = pVideoAvc->eLoopFilterMode;
        break;
    }
    case OMX_IndexParamVideoReference:
    {
        OMX_VIDEO_PARAM_REFERENCETYPE *pRef = ComponentParameterStructure;

        eError = checkHeader(pRef, sizeof(OMX_VIDEO_PARAM_REFERENCETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pRef->nPortIndex, pRef, sizeof(OMX_VIDEO_PARAM_REFERENCETYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoRefParam.nBase = pRef->nBase;
        pCompPriv->sVideoRefParam.nEnhance = pRef->nEnhance;
        pCompPriv->sVideoRefParam.bEnablePred = pRef->bEnablePred;
        pCompPriv->sVideoRefParam.bVirtualIEnable = pRef->bVirtualIEnable;
        pCompPriv->sVideoRefParam.n32VirtualIInterval = pRef->n32VirtualIInterval;
        pCompPriv->sVideoRefParam.n32VirtualIQpDelta = pRef->n32VirtualIQpDelta;
        break;
    }
    case OMX_IndexParamVideoBitrate:
    {
        OMX_VIDEO_PARAM_BITRATETYPE *pBitrate = ComponentParameterStructure;

        eError = checkHeader(pBitrate, sizeof(OMX_VIDEO_PARAM_BITRATETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoBitrate.nPortIndex != pBitrate->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pBitrate->nPortIndex, pBitrate, sizeof(OMX_VIDEO_PARAM_BITRATETYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoBitrate.eControlRate = pBitrate->eControlRate;
        pCompPriv->sVideoBitrate.nTargetBitrate = pBitrate->nTargetBitrate;
        pCompPriv->sVideoBitrate.nRefQp = pBitrate->nRefQp;
        pCompPriv->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX]->sPortParam.format.video.nBitrate = pBitrate->nTargetBitrate;
        break;
    }
    case OMX_IndexParamVideoMotionVector:
    {
        OMX_VIDEO_PARAM_MOTIONVECTORTYPE *pVideoMv = ComponentParameterStructure;

        eError = checkHeader(pVideoMv, sizeof(OMX_VIDEO_PARAM_MOTIONVECTORTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoMv.nPortIndex != pVideoMv->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoMv->nPortIndex, pVideoMv, sizeof(OMX_VIDEO_PARAM_MOTIONVECTORTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoMv.eAccuracy = pVideoMv->eAccuracy;
        pCompPriv->sVideoMv.sXSearchRange = pVideoMv->sXSearchRange;
        pCompPriv->sVideoMv.sYSearchRange = pVideoMv->sYSearchRange;
        break;
    }
    case OMX_IndexParamVideoH265Dblk:
    {
        OMX_VIDEO_PARAM_H265_DBLOCKING *pVideoDBLK = ComponentParameterStructure;

        eError = checkHeader(pVideoDBLK, sizeof(OMX_VIDEO_PARAM_H265_DBLOCKING));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoDblcoking.nPortIndex != pVideoDBLK->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoDBLK->nPortIndex, pVideoDBLK, sizeof(OMX_VIDEO_PARAM_H265_DBLOCKING));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        if (pVideoDBLK->pps_tc_offset_div2 < -6 || pVideoDBLK->pps_tc_offset_div2 > 6 ||
            pVideoDBLK->pps_beta_offset_div2 < -6 || pVideoDBLK->pps_beta_offset_div2 > 6)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pCompPriv->sVideoDblcoking.deblocking_filter_override_enabled_flag = pVideoDBLK->deblocking_filter_override_enabled_flag;
        pCompPriv->sVideoDblcoking.pps_deblocking_filter_disabled_flag = pVideoDBLK->pps_deblocking_filter_disabled_flag;
        pCompPriv->sVideoDblcoking.pps_tc_offset_div2 = pVideoDBLK->pps_tc_offset_div2;
        pCompPriv->sVideoDblcoking.pps_beta_offset_div2 = pVideoDBLK->pps_beta_offset_div2;
        break;
    }
    case OMX_IndexParamVideoH265Sao:
    {
        OMX_VIDEO_PARAM_H265_SAO *pVideoSao = ComponentParameterStructure;

        eError = checkHeader(pVideoSao, sizeof(OMX_VIDEO_PARAM_H265_SAO));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoSao.nPortIndex != pVideoSao->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoSao->nPortIndex, pVideoSao, sizeof(OMX_VIDEO_PARAM_H265_SAO));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoSao.b_sao_enable = pVideoSao->b_sao_enable;
        break;
    }
    case OMX_IndexParamVideoH265Trans:
    {
        OMX_VIDEO_PARAM_H265_TRANS *pVideoTrans = ComponentParameterStructure;

        eError = checkHeader(pVideoTrans, sizeof(OMX_VIDEO_PARAM_H265_TRANS));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoTrans.nPortIndex != pVideoTrans->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoTrans->nPortIndex, pVideoTrans, sizeof(OMX_VIDEO_PARAM_H265_TRANS));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoTrans.cqp_offset = pVideoTrans->cqp_offset;
        break;
    }
    case OMX_IndexParamVideoH265PredUnit:
    {
        OMX_VIDEO_PARAM_H265_PU *pVideoPredUnit = ComponentParameterStructure;

        eError = checkHeader(pVideoPredUnit, sizeof(OMX_VIDEO_PARAM_H265_PU));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoPredUnit.nPortIndex != pVideoPredUnit->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoPredUnit->nPortIndex, pVideoPredUnit, sizeof(OMX_VIDEO_PARAM_H265_PU));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoPredUnit.constrained_intra_pred_flag = pVideoPredUnit->constrained_intra_pred_flag;
        pCompPriv->sVideoPredUnit.strong_intra_smoothing_enabled_flag = pVideoPredUnit->strong_intra_smoothing_enabled_flag;
        break;
    }
    case OMX_IndexParamVideoH265Disposable:
    {
        OMX_VIDEO_PARAM_H265_DISPOSABLE *pVideoDisposable = ComponentParameterStructure;

        eError = checkHeader(pVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoDisposable->nPortIndex, pVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoDisposable.bDisposable = pVideoDisposable->bDisposable;
        break;
    }
    case OMX_IndexParamVideoVui:
    {
        OMX_VIDEO_PARAM_VUI *pVideoVUI = ComponentParameterStructure;

        eError = checkHeader(pVideoVUI, sizeof(OMX_VIDEO_PARAM_VUI));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoVUI->nPortIndex, pVideoVUI, sizeof(OMX_VIDEO_PARAM_VUI));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->sVideoVUI.vui_present_flag = pVideoVUI->vui_present_flag;
        pCompPriv->sVideoVUI.video_full_range_flag = pVideoVUI->video_full_range_flag;
        pCompPriv->sVideoVUI.timing_info_pres_flag = pVideoVUI->timing_info_pres_flag;
        break;
    }
    case OMX_IndexParamVideoEncoderMemShrink:
    {
        OMX_VIDEO_PARAM_MemShrink *pVideoMemShrink = ComponentParameterStructure;

        eError = checkHeader(pVideoMemShrink, sizeof(OMX_VIDEO_PARAM_MemShrink));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        eError = omx_base_component_ParameterSanityCheck(hComponent, pVideoMemShrink->nPortIndex, pVideoMemShrink, sizeof(OMX_VIDEO_PARAM_MemShrink));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, eError);
            break;
        }
        pCompPriv->encoder_memory.bShrink = pVideoMemShrink->bShrink;
        break;
    }
    default:
        eError = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }

    if (eError == OMX_ErrorNone)
    {
        pthread_mutex_lock(&pCompPriv->config_mutex);
        omx_vhe_Procfs_UpdateStaticAttribute(pCompPriv);
        pthread_mutex_unlock(&pCompPriv->config_mutex);
    }
    else
    {
        DEBUG(VVHE_MESSAGES | DEFAULT_MESSAGES, "%s: Skip update procfs since err = %x\n", __func__, eError);
    }
    return eError;
}

OMX_ERRORTYPE omx_vhe_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);

    if (ComponentParameterStructure == NULL)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s parameter provided is null! err = %x\n", __func__, OMX_ErrorBadParameter);
        return OMX_ErrorBadParameter;
    }

    switch (nParamIndex)
    {
    case OMX_IndexConfigVideoReference:
    {
        OMX_VIDEO_CONFIG_REFERENCETYPE *pRef = ComponentParameterStructure;

        eError = checkHeader(pRef, sizeof(OMX_VIDEO_CONFIG_REFERENCETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        pRef->nBase = pCompPriv->sVideoRefParam.nBase;
        pRef->nEnhance = pCompPriv->sVideoRefParam.nEnhance;
        pRef->bEnablePred = pCompPriv->sVideoRefParam.bEnablePred;
        pRef->bVirtualIEnable = pCompPriv->sVideoRefParam.bVirtualIEnable;
        pRef->n32VirtualIInterval = pCompPriv->sVideoRefParam.n32VirtualIInterval;
        pRef->n32VirtualIQpDelta = pCompPriv->sVideoRefParam.n32VirtualIQpDelta;
        break;
    }
    case OMX_IndexConfigVideoH265Entropy:
    {
        OMX_VIDEO_PARAM_H265_ENTROPY *pVideoEntropy = ComponentParameterStructure;

        eError = checkHeader(pVideoEntropy, sizeof(OMX_VIDEO_PARAM_H265_ENTROPY));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoEntropy.nPortIndex != pVideoEntropy->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoEntropy, &pCompPriv->sVideoEntropy, sizeof(OMX_VIDEO_PARAM_H265_ENTROPY));
        break;
    }
    case OMX_IndexConfigVideoH265Dblk:
    {
        OMX_VIDEO_CONFIG_H265_DBLOCKING *pVideoDBLK = ComponentParameterStructure;

        eError = checkHeader(pVideoDBLK, sizeof(OMX_VIDEO_CONFIG_H265_DBLOCKING));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoSliceDeblocking.nPortIndex != pVideoDBLK->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoDBLK, &pCompPriv->sVideoSliceDeblocking, sizeof(OMX_VIDEO_CONFIG_H265_DBLOCKING));
        break;
    }
    case OMX_IndexConfigVideoH265SliceSplit:
    {
        OMX_VIDEO_PARAM_H265_MSLICE *pVideoMSlice = ComponentParameterStructure;

        eError = checkHeader(pVideoMSlice, sizeof(OMX_VIDEO_PARAM_H265_MSLICE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoMSlice.nPortIndex != pVideoMSlice->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        memcpy(pVideoMSlice, &pCompPriv->sVideoMSlice, sizeof(OMX_VIDEO_PARAM_H265_MSLICE));
        break;
    }
    case OMX_IndexConfigVideoH265ROICfg:
    {
        OMX_VIDEO_PARAM_H265_ROI *pVideoROI = ComponentParameterStructure;
        OMX_U32 nIdx = pVideoROI->nIdx;

        eError = checkHeader(pVideoROI, sizeof(OMX_VIDEO_PARAM_H265_ROI));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoROI[nIdx].nPortIndex != pVideoROI->nPortIndex || pVideoROI->nIdx >= ROI_NUM)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoROI, &pCompPriv->sVideoROI[nIdx], sizeof(OMX_VIDEO_PARAM_H265_ROI));
        break;
    }
    case OMX_IndexConfigVideoH265Color2Grey:
    {
        OMX_CONFIG_H265_COLOR2GREY *pColor2Grey = ComponentParameterStructure;

        eError = checkHeader(pColor2Grey, sizeof(OMX_CONFIG_H265_COLOR2GREY));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sColor2Grey.nPortIndex != pColor2Grey->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pColor2Grey, &pCompPriv->sColor2Grey, sizeof(OMX_CONFIG_H265_COLOR2GREY));
        break;
    }
    case OMX_IndexConfigVideoH265FPS:
    {
        OMX_CONFIG_H265_FPS *pFps = ComponentParameterStructure;

        eError = checkHeader(pFps, sizeof(OMX_CONFIG_H265_FPS));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sFps.nPortIndex != pFps->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pFps, &pCompPriv->sFps, sizeof(OMX_CONFIG_H265_FPS));
        break;
    }
    case OMX_IndexConfigVideoH265Bitrate:
        eError = OMX_ErrorUnsupportedSetting;
        break;
    case OMX_IndexConfigVideoH265Disposable:
    {
        OMX_VIDEO_PARAM_H265_DISPOSABLE *pVideoDisposable = ComponentParameterStructure;

        eError = checkHeader(pVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoDisposable.nPortIndex != pVideoDisposable->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoDisposable, &pCompPriv->sVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        break;
    }
    case OMX_IndexConfigVideoH265NewSeq:
    {
        OMX_CONFIG_H265_NEWSEQ *pVideoNewSeq = ComponentParameterStructure;

        eError = checkHeader(pVideoNewSeq, sizeof(OMX_CONFIG_H265_NEWSEQ));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sNewSeq.nPortIndex != pVideoNewSeq->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        memcpy(pVideoNewSeq, &pCompPriv->sNewSeq, sizeof(OMX_CONFIG_H265_NEWSEQ));
        break;
    }
    case OMX_IndexConfigVideoNightScene:
    {
        OMX_CONFIG_VIDEO_NIGHTSCENE *pVideoNightScene = ComponentParameterStructure;

        eError = checkHeader(pVideoNightScene, sizeof(OMX_CONFIG_VIDEO_NIGHTSCENE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sNightScene.nPortIndex != pVideoNightScene->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pVideoNightScene, &pCompPriv->sNightScene, sizeof(OMX_CONFIG_VIDEO_NIGHTSCENE));
        break;
    }
    case OMX_IndexConfigVideoAdvancedRC:
    {
        OMX_CONFIG_VIDEO_Advanced_RC *pVideoAdRc = ComponentParameterStructure;

        eError = checkHeader(pVideoAdRc, sizeof(OMX_CONFIG_VIDEO_Advanced_RC));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        memcpy(pVideoAdRc, &pCompPriv->sAdRc, sizeof(OMX_CONFIG_VIDEO_Advanced_RC));
        break;
    }
    default:
        eError = omx_base_component_GetConfig(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return eError;
}

OMX_ERRORTYPE omx_vhe_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_vhe_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);

    if (ComponentParameterStructure == NULL)
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s parameter provided is null! err = %x\n", __func__, OMX_ErrorBadParameter);
        return OMX_ErrorBadParameter;
    }

    switch (nParamIndex)
    {
    case OMX_IndexConfigVideoH265Dblk:
    {
        OMX_VIDEO_CONFIG_H265_DBLOCKING *pVideoDBLK = ComponentParameterStructure;

        eError = checkHeader(pVideoDBLK, sizeof(OMX_VIDEO_CONFIG_H265_DBLOCKING));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoSliceDeblocking.nPortIndex != pVideoDBLK->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        if (pVideoDBLK->slice_tc_offset_div2 < -6 || pVideoDBLK->slice_tc_offset_div2 > 6 ||
            pVideoDBLK->slice_beta_offset_div2 < -6 || pVideoDBLK->slice_beta_offset_div2 > 6)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        pCompPriv->sVideoSliceDeblocking.deblocking_filter_override_flag = pVideoDBLK->deblocking_filter_override_flag;
        pCompPriv->sVideoSliceDeblocking.slice_deblocking_filter_disabled_flag = pVideoDBLK->slice_deblocking_filter_disabled_flag;
        pCompPriv->sVideoSliceDeblocking.slice_tc_offset_div2 = pVideoDBLK->slice_tc_offset_div2;
        pCompPriv->sVideoSliceDeblocking.slice_beta_offset_div2 = pVideoDBLK->slice_beta_offset_div2;
        pCompPriv->bChangedDblkConfig = OMX_TRUE;
        pthread_mutex_unlock(&pCompPriv->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoH265SliceSplit:
    {
        OMX_VIDEO_PARAM_H265_MSLICE *pVideoMSlice = ComponentParameterStructure;

        eError = checkHeader(pVideoMSlice, sizeof(OMX_VIDEO_PARAM_H265_MSLICE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoMSlice.nPortIndex != pVideoMSlice->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        pCompPriv->sVideoMSlice.nRows = pVideoMSlice->nRows;
        pCompPriv->sVideoMSlice.nBits = pVideoMSlice->nBits;
        pCompPriv->bChangedMSliceConfig = OMX_TRUE;
        pthread_mutex_unlock(&pCompPriv->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoIntraVOPRefresh:
    {
        OMX_CONFIG_INTRAREFRESHVOPTYPE *pVideoIntraVOPRefresh = ComponentParameterStructure;

        eError = checkHeader(pVideoIntraVOPRefresh, sizeof(OMX_CONFIG_INTRAREFRESHVOPTYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoIntraVOPRefresh.nPortIndex != pVideoIntraVOPRefresh->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pCompPriv->sVideoIntraVOPRefresh.IntraRefreshVOP = pVideoIntraVOPRefresh->IntraRefreshVOP;
        pCompPriv->bChangedIntraVOPRefreshConfig = OMX_TRUE;
        break;
    }
    case OMX_IndexConfigVideoH265Entropy:
    {
        OMX_VIDEO_PARAM_H265_ENTROPY *pVideoEntropy = ComponentParameterStructure;

        eError = checkHeader(pVideoEntropy, sizeof(OMX_VIDEO_PARAM_H265_ENTROPY));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoEntropy.nPortIndex != pVideoEntropy->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        pCompPriv->sVideoEntropy.cabac_init_flag = pVideoEntropy->cabac_init_flag;
        pCompPriv->bChangedEntropyConfig = OMX_TRUE;
        pthread_mutex_unlock(&pCompPriv->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoH265ROICfg:
    {
        OMX_VIDEO_PARAM_H265_ROI *pVideoROI = ComponentParameterStructure;
        OMX_U32 nIdx = pVideoROI->nIdx;

        eError = checkHeader(pVideoROI, sizeof(OMX_VIDEO_PARAM_H265_ROI));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoROI[nIdx].nPortIndex != pVideoROI->nPortIndex || pVideoROI->nIdx >= ROI_NUM)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        pCompPriv->sVideoROI[nIdx].nIdx = pVideoROI->nIdx;
        pCompPriv->sVideoROI[nIdx].bEnable = pVideoROI->bEnable;
        pCompPriv->sVideoROI[nIdx].nDqp = pVideoROI->nDqp;
        pCompPriv->sVideoROI[nIdx].nCbX = pVideoROI->nCbX;
        pCompPriv->sVideoROI[nIdx].nCbY = pVideoROI->nCbY;
        pCompPriv->sVideoROI[nIdx].nCbW = pVideoROI->nCbW;
        pCompPriv->sVideoROI[nIdx].nCbH = pVideoROI->nCbH;
        pCompPriv->bChangedROIConfig[nIdx] = OMX_TRUE;
        pthread_mutex_unlock(&pCompPriv->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoH265Color2Grey:
    {
        OMX_CONFIG_H265_COLOR2GREY *pColor2Grey = ComponentParameterStructure;

        eError = checkHeader(pColor2Grey, sizeof(OMX_CONFIG_H265_COLOR2GREY));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sColor2Grey.nPortIndex != pColor2Grey->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        pCompPriv->sColor2Grey.bColor2Grey = pColor2Grey->bColor2Grey;
        break;
    }
    case OMX_IndexConfigVideoH265InsertUserData:
    {
        OMX_CONFIG_H265_SEI *pSEI = ComponentParameterStructure;

        eError = checkHeader(pSEI, sizeof(OMX_CONFIG_H265_SEI));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sSEI.count >= SEI_NUM || pSEI->pU8data == NULL || pSEI->u32Len < 1 || pSEI->u32Len > SEI_LEN)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        memset(pCompPriv->sSEI.userdata[pCompPriv->sSEI.count].data, 0, SEI_LEN);
        memcpy(pCompPriv->sSEI.userdata[pCompPriv->sSEI.count].data, pSEI->pU8data, pSEI->u32Len);
        pCompPriv->sSEI.userdata[pCompPriv->sSEI.count].length = pSEI->u32Len;
        pCompPriv->sSEI.count++;
        pthread_mutex_unlock(&pCompPriv->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoH265Bitrate:
        eError = OMX_ErrorUnsupportedSetting;
        break;
    case OMX_IndexConfigVideoH265FPS:
    {
        OMX_CONFIG_H265_FPS *pFps = ComponentParameterStructure;
        mmap_data_vvhe *pProcData = pCompPriv->pProcData;
        OMX_CONFIG_PRECISEFRAMERATETYPE stPreciseFrameRate;
        OMX_U32 nSrcBaseFrmRate, nDstBaseFrmRate;

        eError = checkHeader(pFps, sizeof(OMX_CONFIG_H265_FPS));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sFps.nPortIndex != pFps->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        if (pFps->sSrcFrmRate.nFmrateDen == 0 || pFps->sDstFrmRate.nFmrateDen == 0)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s() nFmrateDen is 0\n", __func__);
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        pCompPriv->sFps.sSrcFrmRate.nFmrateNum = pFps->sSrcFrmRate.nFmrateNum;
        pCompPriv->sFps.sSrcFrmRate.nFmrateDen = pFps->sSrcFrmRate.nFmrateDen;
        sprintf(pProcData->cSourceFramerate, "%lu/%lu", pCompPriv->sFps.sSrcFrmRate.nFmrateNum, pCompPriv->sFps.sSrcFrmRate.nFmrateDen);
        pCompPriv->sFps.sDstFrmRate.nFmrateNum = pFps->sDstFrmRate.nFmrateNum;
        pCompPriv->sFps.sDstFrmRate.nFmrateDen = pFps->sDstFrmRate.nFmrateDen;
        nSrcBaseFrmRate = pCompPriv->sFps.sSrcFrmRate.nFmrateNum * 1024.0 / pCompPriv->sFps.sSrcFrmRate.nFmrateDen;
        sprintf(pProcData->cDestinationFramerate, "%lu/%lu", pCompPriv->sFps.sDstFrmRate.nFmrateNum, pCompPriv->sFps.sDstFrmRate.nFmrateDen);
        nDstBaseFrmRate = pCompPriv->sFps.sDstFrmRate.nFmrateNum * 1024.0 / pCompPriv->sFps.sDstFrmRate.nFmrateDen;
        if (nSrcBaseFrmRate < nDstBaseFrmRate)
        {
            pCompPriv->sNewSeq.sFramerate.nFmrateNum = pCompPriv->sFps.sSrcFrmRate.nFmrateNum;
            pCompPriv->sNewSeq.sFramerate.nFmrateDen = pCompPriv->sFps.sSrcFrmRate.nFmrateDen;
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s(), sensor framerate smaller than encoder(%lu<%lu)\n", __func__, nSrcBaseFrmRate, nDstBaseFrmRate);
        }
        else
        {
            pCompPriv->sNewSeq.sFramerate.nFmrateNum = pCompPriv->sFps.sDstFrmRate.nFmrateNum;
            pCompPriv->sNewSeq.sFramerate.nFmrateDen = pCompPriv->sFps.sDstFrmRate.nFmrateDen;
        }
        SetControlFramerate(&pCompPriv->sFpsCountCtx, &pCompPriv->sNewSeq.sFramerate);
        pCompPriv->bChangedNewSeq = OMX_TRUE;
        pthread_mutex_unlock(&pCompPriv->config_mutex);

        setHeader(&stPreciseFrameRate, sizeof(OMX_CONFIG_PRECISEFRAMERATETYPE));
        if (pCompPriv->ports[0]->hTunneledComponent)
        {
            stPreciseFrameRate.nPortIndex = pCompPriv->ports[0]->nTunneledPort;
            stPreciseFrameRate.nFmrateNum = pCompPriv->sFps.sDstFrmRate.nFmrateNum;
            stPreciseFrameRate.nFmrateDen = pCompPriv->sFps.sDstFrmRate.nFmrateDen;
            eError = OMX_SetConfig(pCompPriv->ports[0]->hTunneledComponent, OMX_IndexConfigPreciseFramerate, &stPreciseFrameRate);
        }
        pCompPriv->stTargetFramerate = pCompPriv->sFps.sDstFrmRate;
        break;
    }
    case OMX_IndexConfigVideoH265Disposable:
    {
        OMX_VIDEO_PARAM_H265_DISPOSABLE *pVideoDisposable = ComponentParameterStructure;

        eError = checkHeader(pVideoDisposable, sizeof(OMX_VIDEO_PARAM_H265_DISPOSABLE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sVideoDisposable.nPortIndex != pVideoDisposable->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        pCompPriv->sVideoDisposable.bDisposable = pVideoDisposable->bDisposable;
        break;
    }
    case OMX_IndexConfigVideoNightScene:
    {
        OMX_CONFIG_VIDEO_NIGHTSCENE *pVideoNightScene = ComponentParameterStructure;

        eError = checkHeader(pVideoNightScene, sizeof(OMX_CONFIG_VIDEO_NIGHTSCENE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sNightScene.nPortIndex != pVideoNightScene->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        pCompPriv->sNightScene.bNightSceneEnable = pVideoNightScene->bNightSceneEnable;
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s pVideoNightScene->bNightSceneEnable:%d\n", __func__, pCompPriv->sNightScene.bNightSceneEnable);
        break;
    }
    case OMX_IndexConfigVideoH265NewSeq:
    {
        OMX_CONFIG_H265_NEWSEQ *pVideoNewSeq = ComponentParameterStructure;

        eError = checkHeader(pVideoNewSeq, sizeof(OMX_CONFIG_H265_NEWSEQ));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pCompPriv->sNewSeq.nPortIndex != pVideoNewSeq->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        if (pVideoNewSeq->nWidth * pVideoNewSeq->nHeight >
            pCompPriv->ports[0]->sPortParam.format.video.nFrameWidth * pCompPriv->ports[0]->sPortParam.format.video.nFrameHeight)
        {
            DEBUG(VVHE_MESSAGES | DEFAULT_MESSAGES, "In %s destination resolution larger than original :From [%ldX%ld] to [%ldX%ld]\n", __func__,
                pCompPriv->ports[0]->sPortParam.format.video.nFrameWidth, pCompPriv->ports[0]->sPortParam.format.video.nFrameHeight,
                pVideoNewSeq->nWidth, pVideoNewSeq->nHeight);
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pCompPriv->config_mutex);
        pCompPriv->sNewSeq.nWidth = pVideoNewSeq->nWidth;
        pCompPriv->sNewSeq.nHeight = pVideoNewSeq->nHeight;
        pCompPriv->sNewSeq.sFramerate = pCompPriv->sFps.sDstFrmRate;
        pCompPriv->bChangedNewSeq = OMX_TRUE;
        pthread_mutex_unlock(&pCompPriv->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoAdvancedRC:
    {
        OMX_CONFIG_VIDEO_Advanced_RC *pVideoAdRc = ComponentParameterStructure;
        rqct_conf rqcf;
        int err;

        eError = checkHeader(pVideoAdRc, sizeof(OMX_CONFIG_VIDEO_Advanced_RC));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        memset(&rqcf, 0, sizeof(rqcf));
        if (pVideoAdRc->eControlMethod == OMX_Video_ControlRateConstant)
        {
            pCompPriv->sAdRc.eControlMethod = OMX_Video_ControlRateConstant;
            if (!OMX_SetPropertyStringValue(pCompPriv->nCompId, "RC.method", "H265_CBR"))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nGop = pVideoAdRc->type.stH265Cbr.nGop;
            pCompPriv->sVideoBitrate.nGop = pVideoAdRc->type.stH265Cbr.nGop;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.Gop", pCompPriv->sAdRc.type.stH265Cbr.nGop))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nStatTime = pVideoAdRc->type.stH265Cbr.nStatTime;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.StatTime", pCompPriv->sAdRc.type.stH265Cbr.nStatTime))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nBitrate = pVideoAdRc->type.stH265Cbr.nBitrate;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.Bitrate", pCompPriv->sAdRc.type.stH265Cbr.nBitrate))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nFluctuateLevel = pVideoAdRc->type.stH265Cbr.nFluctuateLevel;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.FluctuateLevel", pCompPriv->sAdRc.type.stH265Cbr.nFluctuateLevel))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nMaxIQp = (pVideoAdRc->type.stH265Cbr.nMaxIQp >= 12 && pVideoAdRc->type.stH265Cbr.nMaxIQp <= 48) ? pVideoAdRc->type.stH265Cbr.nMaxIQp : 48;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.MaxIQp", pCompPriv->sAdRc.type.stH265Cbr.nMaxIQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nMinIQp = (pVideoAdRc->type.stH265Cbr.nMinIQp >= 12 && pVideoAdRc->type.stH265Cbr.nMinIQp <= 48) ? pVideoAdRc->type.stH265Cbr.nMinIQp : 12;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.MinIQp", pCompPriv->sAdRc.type.stH265Cbr.nMinIQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            if (pCompPriv->sAdRc.type.stH265Cbr.nMaxIQp < pCompPriv->sAdRc.type.stH265Cbr.nMinIQp)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "stH265Cbr.nMaxIQp <%ld> stH265Cbr.nMinIQp <%ld> setting error ,skip it\n", pCompPriv->sAdRc.type.stH265Cbr.nMaxIQp, pCompPriv->sAdRc.type.stH265Cbr.nMinIQp);
                eError = OMX_ErrorNone;
                goto EXIT;
            }
            pCompPriv->sAdRc.type.stH265Cbr.nIPQPDelta = (pVideoAdRc->type.stH265Cbr.nIPQPDelta >= -12 && pVideoAdRc->type.stH265Cbr.nIPQPDelta <= 12) ? pVideoAdRc->type.stH265Cbr.nIPQPDelta : 2;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265CBR.IPQPDelta", pCompPriv->sAdRc.type.stH265Cbr.nIPQPDelta))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }

            rqcf.type = RQCT_CONF_QPR;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_G_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_QPR Error = %x\n", __func__, err);
            }
            rqcf.qpr.i_iupperq = pCompPriv->sAdRc.type.stH265Cbr.nMaxIQp;
            rqcf.qpr.i_ilowerq = pCompPriv->sAdRc.type.stH265Cbr.nMinIQp;
            rqcf.qpr.i_pupperq = 48;
            rqcf.qpr.i_plowerq = 12;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_QPR Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "CBR iMaxQp = %d\n", rqcf.qpr.i_iupperq);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "CBR iMinQp = %d\n", rqcf.qpr.i_ilowerq);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "CBR pMaxQp = %d\n", rqcf.qpr.i_pupperq);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "CBR pMinQp = %d\n", rqcf.qpr.i_plowerq);

            rqcf.type = RQCT_CONF_DQP;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_G_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_DQP Error = %x\n", __func__, err);
            }
            rqcf.dqp.i_dqp = pCompPriv->sAdRc.type.stH265Cbr.nIPQPDelta;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_DQP Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.dqp.i_dqp = %d\n", __func__, rqcf.dqp.i_dqp);

            rqcf.type = RQCT_CONF_SEQ;
            rqcf.seq.i_method = RQCT_METHOD_CBR;
            rqcf.seq.i_period = pCompPriv->sAdRc.type.stH265Cbr.nGop;
            rqcf.seq.i_leadqp = -1;
            rqcf.seq.i_btrate = pCompPriv->sAdRc.type.stH265Cbr.nBitrate;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_SEQ Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_method = %d\n", __func__, rqcf.seq.i_method);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_period = %d <GOP>\n", __func__, rqcf.seq.i_period);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_bps = %d\n", __func__, rqcf.seq.i_btrate);
        }
        else if (pVideoAdRc->eControlMethod == OMX_Video_ControlRateConstantQP)
        {
            pCompPriv->sAdRc.eControlMethod = OMX_Video_ControlRateConstantQP;
            if (!OMX_SetPropertyStringValue(pCompPriv->nCompId, "RC.method", "H265_FIXQP"))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265FixQp.nGop = pVideoAdRc->type.stH265FixQp.nGop;
            pCompPriv->sVideoBitrate.nGop = pVideoAdRc->type.stH265FixQp.nGop;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265_FIXQP.Gop", pCompPriv->sAdRc.type.stH265FixQp.nGop))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265FixQp.nIQp = pVideoAdRc->type.stH265FixQp.nIQp;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265_FIXQP.IQp", pCompPriv->sAdRc.type.stH265FixQp.nIQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265FixQp.nPQp = pVideoAdRc->type.stH265FixQp.nPQp;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265_FIXQP.PQp", pCompPriv->sAdRc.type.stH265FixQp.nPQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }

            rqcf.type = RQCT_CONF_DQP;
            if (pCompPriv->sAdRc.type.stH265FixQp.nPQp > pCompPriv->sAdRc.type.stH265FixQp.nIQp)
            {
                rqcf.dqp.i_dqp = pCompPriv->sAdRc.type.stH265FixQp.nPQp - pCompPriv->sAdRc.type.stH265FixQp.nIQp;
            }
            else
            {
                rqcf.dqp.i_dqp = 0;
            }
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_DQP Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.dqp.i_dqp = %d\n", __func__, rqcf.dqp.i_dqp);

            rqcf.type = RQCT_CONF_SEQ;
            rqcf.seq.i_method = RQCT_METHOD_CQP;
            rqcf.seq.i_period = pCompPriv->sAdRc.type.stH265FixQp.nGop;
            rqcf.seq.i_leadqp = pCompPriv->sAdRc.type.stH265FixQp.nPQp;
            rqcf.seq.i_btrate = 0;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_SEQ Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_method = %d\n", __func__, rqcf.seq.i_method);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_period = %d <GOP>\n", __func__, rqcf.seq.i_period);
        }
        else if (pVideoAdRc->eControlMethod == OMX_Video_ControlRateVariable)
        {
            pCompPriv->sAdRc.eControlMethod = OMX_Video_ControlRateVariable;
            if (!OMX_SetPropertyStringValue(pCompPriv->nCompId, "RC.method", "H265_VBR"))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nGop = pVideoAdRc->type.stH265Vbr.nGop;
            pCompPriv->sVideoBitrate.nGop = pVideoAdRc->type.stH265Vbr.nGop;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.Gop", pCompPriv->sAdRc.type.stH265Vbr.nGop))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nStatTime = pVideoAdRc->type.stH265Vbr.nStatTime;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.StatTime", pCompPriv->sAdRc.type.stH265Vbr.nStatTime))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nMaxBitrate = pVideoAdRc->type.stH265Vbr.nMaxBitrate;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.MaxBitrate", pCompPriv->sAdRc.type.stH265Vbr.nMaxBitrate))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nChangePos = (pVideoAdRc->type.stH265Vbr.nChangePos >= 50 && pVideoAdRc->type.stH265Vbr.nChangePos <= 100) ? pVideoAdRc->type.stH265Vbr.nChangePos : 80;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.ChangePos", pCompPriv->sAdRc.type.stH265Vbr.nChangePos))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nMaxIQp = (pVideoAdRc->type.stH265Vbr.nMaxIQp >= 10 && pVideoAdRc->type.stH265Vbr.nMaxIQp <= 51) ? pVideoAdRc->type.stH265Vbr.nMaxIQp : 51;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.MaxIQp", pCompPriv->sAdRc.type.stH265Vbr.nMaxIQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nMinIQp = (pVideoAdRc->type.stH265Vbr.nMinIQp >= 10 && pVideoAdRc->type.stH265Vbr.nMinIQp <= 51) ? pVideoAdRc->type.stH265Vbr.nMinIQp : 10;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.MinIQp", pCompPriv->sAdRc.type.stH265Vbr.nMinIQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            if (pCompPriv->sAdRc.type.stH265Vbr.nMaxIQp < pCompPriv->sAdRc.type.stH265Vbr.nMinIQp)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "stH265Vbr.nMaxIQp <%ld> stH265Vbr.nMinIQp <%ld> setting error ,skip it\n", pCompPriv->sAdRc.type.stH265Vbr.nMaxIQp, pCompPriv->sAdRc.type.stH265Vbr.nMinIQp);
                eError = OMX_ErrorNone;
                goto EXIT;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nMaxPQp = (pVideoAdRc->type.stH265Vbr.nMaxPQp >= 10 && pVideoAdRc->type.stH265Vbr.nMaxPQp <= 51) ? pVideoAdRc->type.stH265Vbr.nMaxPQp : 51;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.MaxPQp", pCompPriv->sAdRc.type.stH265Vbr.nMaxPQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nMinPQp = (pVideoAdRc->type.stH265Vbr.nMinPQp >= 10 && pVideoAdRc->type.stH265Vbr.nMinPQp <= 51) ? pVideoAdRc->type.stH265Vbr.nMinPQp : 10;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.MinPQp", pCompPriv->sAdRc.type.stH265Vbr.nMinPQp))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }
            if (pCompPriv->sAdRc.type.stH265Vbr.nMaxPQp < pCompPriv->sAdRc.type.stH265Vbr.nMinPQp)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "stH265Vbr.nMaxPQp <%ld> stH265Vbr.nMinPQp <%ld> setting error ,skip it\n", pCompPriv->sAdRc.type.stH265Vbr.nMaxPQp, pCompPriv->sAdRc.type.stH265Vbr.nMinPQp);
                eError = OMX_ErrorNone;
                goto EXIT;
            }
            pCompPriv->sAdRc.type.stH265Vbr.nIPQPDelta = (pVideoAdRc->type.stH265Vbr.nIPQPDelta >= -12 && pVideoAdRc->type.stH265Vbr.nIPQPDelta <= 12) ? pVideoAdRc->type.stH265Vbr.nIPQPDelta : 2;
            if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "H265VBR.IPQPDelta", pCompPriv->sAdRc.type.stH265Vbr.nIPQPDelta))
            {
                eError = OMX_ErrorWritePropertyFailed;
            }

            rqcf.type = RQCT_CONF_QPR;
            rqcf.qpr.i_iupperq = pCompPriv->sAdRc.type.stH265Vbr.nMaxIQp;
            rqcf.qpr.i_ilowerq = pCompPriv->sAdRc.type.stH265Vbr.nMinIQp;
            rqcf.qpr.i_pupperq = pCompPriv->sAdRc.type.stH265Vbr.nMaxPQp;
            rqcf.qpr.i_plowerq = pCompPriv->sAdRc.type.stH265Vbr.nMinPQp;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_QPR Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.qpr.i_iupperq = %d\n", __func__, rqcf.qpr.i_iupperq);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.qpr.i_ilowerq = %d\n", __func__, rqcf.qpr.i_ilowerq);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.qpr.i_pupperq = %d\n", __func__, rqcf.qpr.i_pupperq);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.qpr.i_plowerq = %d\n", __func__, rqcf.qpr.i_plowerq);

            rqcf.type = RQCT_CONF_DQP;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_G_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_DQP Error = %x\n", __func__, err);
            }
            rqcf.dqp.i_dqp = pCompPriv->sAdRc.type.stH265Vbr.nIPQPDelta;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_DQP Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.dqp.i_dqp = %d\n", __func__, rqcf.dqp.i_dqp);

            rqcf.type = RQCT_CONF_SEQ;
            rqcf.seq.i_method = RQCT_METHOD_VBR;
            rqcf.seq.i_period = pCompPriv->sAdRc.type.stH265Vbr.nGop;
            rqcf.seq.i_leadqp = -1;
            rqcf.seq.i_btrate = (double)pCompPriv->sAdRc.type.stH265Vbr.nMaxBitrate * pCompPriv->sAdRc.type.stH265Vbr.nChangePos / 100.0;
            err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
            if (err)
            {
                DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_SEQ Error = %x\n", __func__, err);
            }
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_method = %d\n", __func__, rqcf.seq.i_method);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_period = %d <GOP>\n", __func__, rqcf.seq.i_period);
            DEBUG(VVHE_MESSAGES | DEB_LEV_PARAMS, "%s -rqcf.seq.i_bps = %d\n", __func__, rqcf.seq.i_btrate);
        }
        else
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "In %s not support Rate control type:0x%x\n", __func__, pCompPriv->sAdRc.eControlMethod);
            eError = OMX_ErrorBadParameter;
            break;
        }

        pCompPriv->sAdRc.nRowQpDelta = pVideoAdRc->nRowQpDelta;
        if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "RC.RowQpDelta", pCompPriv->sAdRc.nRowQpDelta))
        {
            eError = OMX_ErrorWritePropertyFailed;
        }
        pCompPriv->sAdRc.pRcParam = pVideoAdRc->pRcParam;
        pCompPriv->sAdRc.nRcVersion = pVideoAdRc->nRcVersion;
        if (!OMX_SetPropertyIntValue(pCompPriv->nCompId, "RC.RcVersion", pCompPriv->sAdRc.nRcVersion))
        {
            eError = OMX_ErrorWritePropertyFailed;
        }
        break;
    }
    case OMX_IndexConfigVideoReference:
    {
        OMX_VIDEO_CONFIG_REFERENCETYPE *pRef = ComponentParameterStructure;
        rqct_conf rqcf = { 0 };
        int err;

        eError = checkHeader(pRef, sizeof(OMX_VIDEO_CONFIG_REFERENCETYPE));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        pCompPriv->sVideoRefParam.nBase = pRef->nBase;
        pCompPriv->sVideoRefParam.nEnhance = pRef->nEnhance;
        pCompPriv->sVideoRefParam.bEnablePred = pRef->bEnablePred;
        pCompPriv->sVideoRefParam.bVirtualIEnable = pRef->bVirtualIEnable;
        pCompPriv->sVideoRefParam.n32VirtualIInterval = pRef->n32VirtualIInterval;
        pCompPriv->sVideoRefParam.n32VirtualIQpDelta = pRef->n32VirtualIQpDelta;
        rqcf.type = RQCT_CONF_LTR;
        rqcf.ltr.i_period = pCompPriv->sVideoRefParam.n32VirtualIInterval;
        err = ioctl(pCompPriv->vhefd, IOCTL_RQCT_S_CONF, &rqcf);
        if (err)
        {
            DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s -RQCT_CONF_LTR Error = %x\n", __func__, err);
        }
        break;
    }
    default:
        eError = omx_base_component_SetConfig(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }

EXIT:
    if (eError == OMX_ErrorNone)
    {
        pthread_mutex_lock(&pCompPriv->config_mutex);
        omx_vhe_Procfs_UpdateStaticAttribute(pCompPriv);
        pthread_mutex_unlock(&pCompPriv->config_mutex);
    }
    else
    {
        DEBUG(VVHE_MESSAGES | DEB_LEV_ERR, "%s: Skip update procfs since err = %x\n", __func__, eError);
    }

    DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return eError;
}

OMX_ERRORTYPE omx_vhe_component_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex)
{
    if (nIndex == 0)
    {
        strcpy((char *)cRole, VHE_COMPONENT_ROLE);
    }
    else
    {
        return OMX_ErrorUnsupportedIndex;
    }
    return OMX_ErrorNone;
}
