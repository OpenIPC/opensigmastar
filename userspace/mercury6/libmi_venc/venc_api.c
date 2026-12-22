#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "venc_ioctl.h"
#include "cam_os_wrapper.h"
#include "mi_print.h"
#include "mi_sys.h"

#define VENC_MAX_CHN_NUM          (34)
#define VENC_DEV_NUM              (2)
#define VENC_JPEG_DEV             (8)
#define VENC_DEV_IDX(VeDev)       ((VeDev) >= VENC_JPEG_DEV ? 1 : 0)
#define VENC_DEV_ID(idx)          ((idx) ? VENC_JPEG_DEV : 0)
#define VENC_CUST_MAP_NUM         (2)
#define VENC_MAX_NALU_NUM         (8)
#define VENC_MAX_NALU_PARSE_LEN   (1800)
#define VENC_STOP_RECV_RETRY_CNT  (100)

#define MI_VENC_CHECK_CHN(line, VeChn)                     \
    do                                                     \
    {                                                      \
        if ((VeChn) < 0 || (VeChn) >= VENC_MAX_CHN_NUM)    \
        {                                                  \
            DBG_ERR(line, "chn%u is invalid\n", VeChn);    \
            return MI_ERR_VENC_INVALID_CHNID;              \
        }                                                  \
    } while (0)

#define MI_VENC_CHECK_POINTER(line, ptr)                   \
    do                                                     \
    {                                                      \
        if (NULL == (ptr))                                 \
        {                                                  \
            DBG_ERR(line, "%s is null pointer\n", #ptr);   \
            return MI_ERR_VENC_NULL_PTR;                   \
        }                                                  \
    } while (0)

static int _MI_WRAPPER_DEVICE_Open(void);
MI_S32 MI_VENC_CreateDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam);
MI_S32 MI_VENC_DestroyDev(MI_VENC_DEV VeDev);
MI_S32 MI_VENC_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_FreeCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam);
MI_S32 MI_VENC_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat);
MI_S32 MI_VENC_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 _MI_VENC_ParseNalu(MI_VENC_ModType_e eModType, MI_VENC_Stream_t *pstStream, MI_U8 *pData);
MI_S32 MI_VENC_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);
MI_S32 MI_VENC_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);
MI_S32 MI_VENC_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len);
MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt);
MI_S32 MI_VENC_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt);
MI_S32 MI_VENC_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant);
MI_S32 MI_VENC_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr);
MI_S32 MI_VENC_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
MI_S32 MI_VENC_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
MI_S32 MI_VENC_GetFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_CloseFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
MI_S32 MI_VENC_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
MI_S32 MI_VENC_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
MI_S32 MI_VENC_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
MI_S32 MI_VENC_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
MI_S32 MI_VENC_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
MI_S32 MI_VENC_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
MI_S32 MI_VENC_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
MI_S32 MI_VENC_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
MI_S32 MI_VENC_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
MI_S32 MI_VENC_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
MI_S32 MI_VENC_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
MI_S32 MI_VENC_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
MI_S32 MI_VENC_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
MI_S32 MI_VENC_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
MI_S32 MI_VENC_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
MI_S32 MI_VENC_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
MI_S32 MI_VENC_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
MI_S32 MI_VENC_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
MI_S32 MI_VENC_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
MI_S32 MI_VENC_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
MI_S32 MI_VENC_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
MI_S32 MI_VENC_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
MI_S32 MI_VENC_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
MI_S32 MI_VENC_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
MI_S32 MI_VENC_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
MI_S32 MI_VENC_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
MI_S32 MI_VENC_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
MI_S32 MI_VENC_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
MI_S32 MI_VENC_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
MI_S32 MI_VENC_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
MI_S32 MI_VENC_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
MI_S32 MI_VENC_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
MI_S32 MI_VENC_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
MI_S32 MI_VENC_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
MI_S32 MI_VENC_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
MI_S32 MI_VENC_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
MI_S32 MI_VENC_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
MI_S32 MI_VENC_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig);
MI_S32 MI_VENC_AllocCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, void **ppCpuAddr);
MI_S32 MI_VENC_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY PhyAddr);
MI_S32 MI_VENC_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t **ppFrmHistoStaticInfo);
MI_S32 MI_VENC_ReleaseHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr);
MI_S32 MI_VENC_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo);
MI_S32 MI_VENC_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);
MI_S32 MI_VENC_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);

MI_MODULE_DEFINE()

typedef struct _MI_VENC_RingPoolInfo_s
{
    MI_HANDLE hHandle;
    MI_S32 s32Fd;
    MI_PHY PA;
    void *VA;
    MI_U32 u32Size;
} _MI_VENC_RingPoolInfo_t;

typedef struct _MI_VENC_UsrChnInfo_s
{
    _MI_VENC_RingPoolInfo_t stRingPoolInfo;
    MI_U32 u32ChnFrameSliceId;
    CamOsMutex_t stMutex;
    CamOsMutex_t stCustomMapMutex;
    CamOsMutex_t stFrameHistoMutex;
} _MI_VENC_UsrChnInfo_t;

typedef struct MI_VENC_CustomMapInfo_s
{
    MI_BOOL bEnabelHistoStaticInfo;
    MI_U32 u32MaxCustMapSize;
    MI_PHY phyAddr[VENC_CUST_MAP_NUM];
    void *virAddr[VENC_CUST_MAP_NUM];
    MI_BOOL bAvailable[VENC_CUST_MAP_NUM];
} _MI_VENC_CustomMapInfo_t;

static _MI_VENC_UsrChnInfo_t _astUsrChnInfo[VENC_DEV_NUM][VENC_MAX_CHN_NUM];
static _MI_VENC_CustomMapInfo_t _astCustomMap[VENC_DEV_NUM][VENC_MAX_CHN_NUM];
static MI_VENC_FrameHistoStaticInfo_t _astFrameHistoStaticInfo[VENC_DEV_NUM][VENC_MAX_CHN_NUM];
static MI_BOOL _abDevCreated[VENC_DEV_NUM];
static MI_BOOL _abChnCreated[VENC_DEV_NUM][VENC_MAX_CHN_NUM];

static MI_VENC_DEV _MI_VENC_GetDev(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_U32 u32DevIdx = VENC_DEV_IDX(VeDev);

    if (!_abChnCreated[u32DevIdx][VeChn] && _abChnCreated[!u32DevIdx][VeChn])
    {
        u32DevIdx = !u32DevIdx;
    }

    return VENC_DEV_ID(u32DevIdx);
}

MI_S32 MI_VENC_CreateDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_CreateDev_t stCreateDev;

    if (NULL == pstInitParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (_MI_WRAPPER_DEVICE_Open() < 0)
    {
        return E_MI_ERR_FAILED;
    }

    stCreateDev.VeDev = VeDev;
    memcpy(&stCreateDev.stInitParam, pstInitParam, sizeof(MI_VENC_InitParam_t));
    s32Ret = MI_SYSCALL(MI_VENC_INIT_DEV, &stCreateDev);
    if (s32Ret == MI_ERR_VENC_NOT_PERM)
    {
        s32Ret = MI_SUCCESS;
    }
    if (s32Ret == MI_SUCCESS)
    {
        _abDevCreated[VENC_DEV_IDX(VeDev)] = TRUE;
    }

    return s32Ret;
}

static void _MI_VENC_CloseDev(MI_U32 u32DevIdx)
{
    MI_VENC_DEV VeDev = VENC_DEV_ID(u32DevIdx);
    MI_VENC_DevChn_t stPutPollData;
    int i = 0;

    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        if (_astUsrChnInfo[u32DevIdx][i].stRingPoolInfo.s32Fd > 0)
        {
            stPutPollData.VeDev = VeDev;
            stPutPollData.VeChn = i;
            MI_SYSCALL(MI_VENC_PUT_POLL_DATA, &stPutPollData);
            close(_astUsrChnInfo[u32DevIdx][i].stRingPoolInfo.s32Fd);
        }
        memset(&_astUsrChnInfo[u32DevIdx][i].stRingPoolInfo, 0, sizeof(_MI_VENC_RingPoolInfo_t));
        _abChnCreated[u32DevIdx][i] = FALSE;
    }

    MI_SYSCALL(MI_VENC_DEINIT_DEV, &VeDev);
    _abDevCreated[u32DevIdx] = FALSE;
}

MI_S32 MI_VENC_DestroyDev(MI_VENC_DEV VeDev)
{
    MI_U32 u32DevIdx = VENC_DEV_IDX(VeDev);

    _MI_VENC_CloseDev(u32DevIdx);
    if (_abDevCreated[!u32DevIdx])
    {
        return MI_SUCCESS;
    }
    _MI_VENC_CloseDev(!u32DevIdx);

    return MI_SYSCALL_CLOSE();
}

static void _MI_VENC_AttachFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_S32 s32Fd)
{
    MI_VENC_GetPollData_t stGetPollData;

    memset(&stGetPollData, 0, sizeof(stGetPollData));
    stGetPollData.VeDev = VeDev;
    stGetPollData.VeChn = VeChn;
    if (MI_SYSCALL(MI_VENC_GET_POLL_DATA, &stGetPollData) == MI_SUCCESS)
    {
        ioctl(s32Fd, 0, stGetPollData.pPrivateData);
    }
}

MI_S32 MI_VENC_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_CreateChn_t stCreateChn;
    MI_S32 s32Fd = -1;

    MI_VENC_CHECK_CHN(215, VeChn);
    MI_VENC_CHECK_POINTER(216, pstAttr);

    stCreateChn.VeDev = VeDev;
    VeDev = VENC_DEV_ID(pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE);

    CamOsMutexInit(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
    CamOsMutexInit(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
    CamOsMutexInit(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stFrameHistoMutex);
    stCreateChn.VeChn = VeChn;
    memcpy(&stCreateChn.stAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_VENC_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_SUCCESS)
    {
        _abChnCreated[VENC_DEV_IDX(VeDev)][VeChn] = TRUE;
        _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle = 0;
        _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.PA = 0;
        _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA = NULL;
        _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size = 0;
        s32Fd = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.s32Fd;
        if (s32Fd <= 0)
        {
            MI_VENC_GetFd(VeDev, VeChn);
        }
        else
        {
            _MI_VENC_AttachFd(VeDev, VeChn, s32Fd);
        }
    }
    else if (s32Ret == MI_ERR_VENC_EXIST)
    {
        s32Ret = MI_SUCCESS;
        if (stCreateChn.VeDev == VeDev)
        {
            _abChnCreated[VENC_DEV_IDX(VeDev)][VeChn] = TRUE;
        }
    }
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId = 0;

    return s32Ret;
}

MI_S32 MI_VENC_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_CHN(262, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    CamOsMutexInit(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
    CamOsMutexInit(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
    CamOsMutexInit(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stFrameHistoMutex);
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle = 0;
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.PA = 0;
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA = NULL;
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size = 0;

    s32Ret = MI_VENC_StartRecvPic(VeDev, VeChn);

    return s32Ret;
}

inline MI_S32 MI_VENC_FreeCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32CustMapIdx = 0;

    MI_VENC_CHECK_CHN(288, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    for (s32CustMapIdx = 0; s32CustMapIdx < VENC_CUST_MAP_NUM; s32CustMapIdx++)
    {
        if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].virAddr[s32CustMapIdx])
        {
            s32Ret = MI_SYS_Munmap(_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].virAddr[s32CustMapIdx], _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].u32MaxCustMapSize);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
                return s32Ret;
            }
        }
        _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].virAddr[s32CustMapIdx] = NULL;
        _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[s32CustMapIdx] = 0;
        _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[s32CustMapIdx] = FALSE;
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevChn_t stDestroyChn;
    MI_S32 s32Fd = -1;

    MI_VENC_CHECK_CHN(325, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    stDestroyChn.VeDev = VeDev;
    stDestroyChn.VeChn = VeChn;

    MI_VENC_FreeCustomMap(VeDev, VeChn);

    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA)
    {
        MI_SYS_FlushInvCache(_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA, _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size);
        s32Ret = MI_SYS_Munmap(_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA, _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
            return -1;
        }
    }
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle = 0;
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.PA = 0;
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA = NULL;
    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size = 0;

    if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.s32Fd > 0)
    {
        MI_SYSCALL(MI_VENC_PUT_POLL_DATA, &stDestroyChn);
    }
    s32Ret = MI_SYSCALL(MI_VENC_DESTROY_CHN, &stDestroyChn);
    if (s32Ret == MI_SUCCESS)
    {
        _abChnCreated[VENC_DEV_IDX(VeDev)][VeChn] = FALSE;
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
    CamOsMutexDestroy(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stFrameHistoMutex);
    CamOsMutexDestroy(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
    CamOsMutexDestroy(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);

    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId = 0;

    return s32Ret;
}

MI_S32 MI_VENC_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevChn_t stResetChn;

    MI_VENC_CHECK_CHN(393, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    stResetChn.VeDev = VeDev;
    stResetChn.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_RESET_CHN, &stResetChn);

    return s32Ret;
}

inline MI_S32 MI_VENC_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevChn_t stStartRecvPic;

    MI_VENC_CHECK_CHN(410, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    stStartRecvPic.VeDev = VeDev;
    stStartRecvPic.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_START_RECV_PIC, &stStartRecvPic);

    return s32Ret;
}

MI_S32 MI_VENC_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_StartRecvPicEx_t stStartRecvPicEx;

    MI_VENC_CHECK_CHN(426, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(427, pstRecvParam);

    stStartRecvPicEx.VeDev = VeDev;
    stStartRecvPicEx.VeChn = VeChn;
    memcpy(&stStartRecvPicEx.stRecvParam, pstRecvParam, sizeof(MI_VENC_RecvPicParam_t));
    s32Ret = MI_SYSCALL(MI_VENC_START_RECV_PIC_EX, &stStartRecvPicEx);

    return s32Ret;
}

MI_S32 MI_VENC_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 cnt = 0;
    MI_VENC_DevChn_t stStopRecvPic;

    MI_VENC_CHECK_CHN(443, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    stStopRecvPic.VeDev = VeDev;
    stStopRecvPic.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
    while (s32Ret == MI_ERR_VENC_BUSY && cnt < VENC_STOP_RECV_RETRY_CNT)
    {
        s32Ret = MI_SYSCALL(MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
        CamOsMsSleep(10);
        cnt++;
    }

    return s32Ret;
}

MI_S32 MI_VENC_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_Query_t stQuery;

    MI_VENC_CHECK_CHN(489, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(490, pstStat);

    memset(&stQuery, 0, sizeof(stQuery));
    stQuery.VeDev = VeDev;
    stQuery.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStat, &stQuery.stStat, sizeof(MI_VENC_ChnStat_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetChnAttr_t stSetChnAttr;

    MI_VENC_CHECK_CHN(509, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(510, pstAttr);

    stSetChnAttr.VeDev = VeDev;
    stSetChnAttr.VeChn = VeChn;
    memcpy(&stSetChnAttr.stAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_CHN_ATTR, &stSetChnAttr);

    return s32Ret;
}

MI_S32 MI_VENC_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetChnAttr_t stGetChnAttr;

    MI_VENC_CHECK_CHN(525, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(526, pstAttr);

    memset(&stGetChnAttr, 0, sizeof(stGetChnAttr));
    stGetChnAttr.VeDev = VeDev;
    stGetChnAttr.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_CHN_ATTR, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetChnAttr.stAttr, sizeof(MI_VENC_ChnAttr_t));
    }

    return s32Ret;
}

MI_S32 _MI_VENC_ParseNalu(MI_VENC_ModType_e eModType, MI_VENC_Stream_t *pstStream, MI_U8 *pData)
{
    MI_U32 u32ParseLen;
    MI_S32 s32Ret = MI_SUCCESS;

    if (NULL == pstStream || NULL == pData)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    u32ParseLen = pstStream->pstPack[0].u32Len;
    u32ParseLen = (u32ParseLen > VENC_MAX_NALU_PARSE_LEN) ? VENC_MAX_NALU_PARSE_LEN : u32ParseLen;

    if (eModType == E_MI_VENC_MODTYPE_H264E)
    {
        MI_U32 u32Code;
        MI_U8 u8NaluType;
        MI_U32 i;
        MI_U32 u32Idx = 0;
        MI_BOOL bFoundLastNalu = FALSE;

        if (pstStream->pstPack[0].u32Len < 4)
        {
            pstStream->pstPack[0].stDataType.eH264EType = E_MI_VENC_H264E_NALU_MAX;
            return s32Ret;
        }

        u32Code = (pData[0] << 16) | (pData[1] << 8) | pData[2];
        for (i = 0; i < u32ParseLen - 4 && !bFoundLastNalu; i++)
        {
            u32Code = (u32Code << 8) + pData[i + 3];
            if (u32Code == 0x00000001)
            {
                u8NaluType = pData[i + 4] & 0x1F;
            }
            else if ((u32Code & 0xFFFFFF00) == 0x00000100)
            {
                u8NaluType = u32Code & 0x1F;
            }
            else
            {
                continue;
            }

            switch (u8NaluType)
            {
                case E_MI_VENC_H264E_NALU_PSLICE:
                case E_MI_VENC_H264E_NALU_ISLICE:
                    bFoundLastNalu = TRUE;
                    break;
                case E_MI_VENC_H264E_NALU_SEI:
                case E_MI_VENC_H264E_NALU_SPS:
                case E_MI_VENC_H264E_NALU_PPS:
                case E_MI_VENC_H264E_NALU_PREFIX:
                    break;
                default:
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    bFoundLastNalu = TRUE;
                    break;
            }

            if (bFoundLastNalu)
            {
                pstStream->pstPack[0].stDataType.eH264EType = (MI_VENC_H264eNaluType_e)u8NaluType;
                pstStream->pstPack[0].asackInfo[u32Idx].u32PackLength = pstStream->pstPack[0].u32Len - i;
            }

            pstStream->pstPack[0].asackInfo[u32Idx].stPackType.eH264EType = (MI_VENC_H264eNaluType_e)u8NaluType;
            pstStream->pstPack[0].asackInfo[u32Idx].u32PackOffset = i;
            if (u32Idx > 0)
            {
                pstStream->pstPack[0].asackInfo[u32Idx - 1].u32PackLength =
                    i - pstStream->pstPack[0].asackInfo[u32Idx - 1].u32PackOffset;
            }
            u32Code = 0xFFFFFFFF;
            u32Idx++;
            if (u32Idx >= VENC_MAX_NALU_NUM)
            {
                DBG_ERR(619, "seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
                break;
            }
        }
        pstStream->pstPack[0].u32DataNum = u32Idx;
    }
    else if (eModType == E_MI_VENC_MODTYPE_H265E)
    {
        MI_U32 u32Code;
        MI_U8 u8NaluType;
        MI_U32 i;
        MI_U32 u32Idx = 0;
        MI_BOOL bFoundLastNalu = FALSE;

        if (pstStream->pstPack[0].u32Len < 4)
        {
            pstStream->pstPack[0].stDataType.eH265EType = E_MI_VENC_H265E_NALU_MAX;
            return s32Ret;
        }

        u32Code = (pData[0] << 16) | (pData[1] << 8) | pData[2];
        for (i = 0; i < u32ParseLen - 4 && !bFoundLastNalu; i++)
        {
            u32Code = (u32Code << 8) + pData[i + 3];
            if (u32Code == 0x00000001)
            {
                u8NaluType = (pData[i + 4] & 0x7E) >> 1;
            }
            else if ((u32Code & 0xFFFFFF00) == 0x00000100)
            {
                u8NaluType = (u32Code & 0x7E) >> 1;
            }
            else
            {
                continue;
            }

            switch (u8NaluType)
            {
                case 0:
                case E_MI_VENC_H265E_NALU_PSLICE:
                case 2:
                    u8NaluType = E_MI_VENC_H265E_NALU_PSLICE;
                    bFoundLastNalu = TRUE;
                    break;
                case E_MI_VENC_H265E_NALU_ISLICE:
                    u8NaluType = E_MI_VENC_H265E_NALU_ISLICE;
                    bFoundLastNalu = TRUE;
                    break;
                case E_MI_VENC_H265E_NALU_VPS:
                case E_MI_VENC_H265E_NALU_SPS:
                case E_MI_VENC_H265E_NALU_PPS:
                case E_MI_VENC_H265E_NALU_SEI:
                    break;
                default:
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    bFoundLastNalu = TRUE;
                    break;
            }

            if (bFoundLastNalu)
            {
                pstStream->pstPack[0].stDataType.eH265EType = (MI_VENC_H265eNaulType_e)u8NaluType;
                pstStream->pstPack[0].asackInfo[u32Idx].u32PackLength = pstStream->pstPack[0].u32Len - i;
            }

            pstStream->pstPack[0].asackInfo[u32Idx].stPackType.eH265EType = (MI_VENC_H265eNaulType_e)u8NaluType;
            pstStream->pstPack[0].asackInfo[u32Idx].u32PackOffset = i;
            if (u32Idx > 0)
            {
                pstStream->pstPack[0].asackInfo[u32Idx - 1].u32PackLength =
                    i - pstStream->pstPack[0].asackInfo[u32Idx - 1].u32PackOffset;
            }
            u32Code = 0xFFFFFFFF;
            u32Idx++;
            if (u32Idx >= VENC_MAX_NALU_NUM)
            {
                DBG_ERR(696, "seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
                break;
            }
        }
        pstStream->pstPack[0].u32DataNum = u32Idx;
    }

    return s32Ret;
}

MI_S32 MI_VENC_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i = 0;
    MI_VENC_ModType_e eModType;
    MI_VENC_RingPoolGetHeadRecord_t stRingPoolRecord;
    MI_VENC_RingPoolReleaseHeadRecord_t stRingPoolReleaseRecord;
    void *pVirAddr = NULL;
    MI_VENC_GetStream_t stGetStream;
    MI_VENC_ReleaseStream_t stReleaseStream;

    MI_VENC_CHECK_CHN(721, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(722, pstStream);

    if (s32MilliSec < -1)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstStream->pstPack == NULL || pstStream->u32PackCount == 0)
    {
        pstStream->u32Seq = 729;
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    memset(&stGetStream, 0, sizeof(stGetStream));
    stGetStream.VeDev = VeDev;
    stGetStream.VeChn = VeChn;
    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;

    MI_VENC_RingPoolGetInfo_t stRingPoolInfo;
    MI_VENC_RingPoolGetHandle_t stRingPoolHandle;

    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    memset(&stRingPoolInfo, 0, sizeof(stRingPoolInfo));
    memset(&stRingPoolHandle, 0, sizeof(stRingPoolHandle));
    stRingPoolHandle.VeDev = VeDev;
    stRingPoolHandle.u32ChnId = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_RING_POOL_HANDLE, &stRingPoolHandle);
    if (s32Ret != MI_SUCCESS)
    {
        pstStream->u32Seq = 748;
        CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle == 0)
    {
        _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }
    else
    {
        if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle != stRingPoolHandle.hHandle)
        {
            if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA)
            {
                s32Ret = MI_SYS_Munmap(_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA,
                                       _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size);
                if (s32Ret != MI_SUCCESS)
                {
                    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
                    return -1;
                }
            }
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA = NULL;
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size = 0;
        }
        _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }

    if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA == NULL)
    {
        stRingPoolInfo.hHandle = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle;
        s32Ret = MI_SYSCALL(MI_VENC_RING_POOL_GET_RING_POOL_INFO, &stRingPoolInfo);
        if (s32Ret == MI_SUCCESS)
        {
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.PA = stRingPoolInfo.PA;
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.u32Size = stRingPoolInfo.u32Length;
            s32Ret = MI_SYS_Mmap(stRingPoolInfo.PA, stRingPoolInfo.u32Length, &_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA,
                                 TRUE);
        }
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
            return -1;
        }
        MI_SYS_FlushInvCache(_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA, stRingPoolInfo.u32Length);
    }

    stRingPoolRecord.u32MaxMsToWait = s32MilliSec;
    stRingPoolRecord.hHandle = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle;
    stRingPoolRecord.VeDev = VeDev;
    stRingPoolRecord.s32ChnId = VeChn;

    do
    {
        s32Ret = MI_SYSCALL(MI_VENC_RING_POOL_GET_HEAD_RECORD, &stRingPoolRecord);
        if (s32Ret != MI_SUCCESS)
        {
            break;
        }

        pVirAddr = (MI_U8 *)_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.VA
                   + (stRingPoolRecord.PA - _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.PA);
        MI_SYS_FlushInvCache(pVirAddr, stRingPoolRecord.u32Length);
        pstStream->hMiSys = (MI_SYS_BUF_HANDLE)pVirAddr;

        pstStream->u32Seq = stRingPoolRecord.u64SeqNum;
        eModType = (stRingPoolRecord.u64ExtFlags >> 1) & 0x7;
        if (stRingPoolRecord.u64ExtFlags & 0x1)
        {
            pstStream->pstPack[i].bFrameEnd = TRUE;
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId++;
            pstStream->pstPack[i].asackInfo[0].u32SliceId = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId;
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId = 0;
            if (eModType == E_MI_VENC_MODTYPE_H264E)
            {
                pstStream->stH264Info.eRefType = (stRingPoolRecord.u64ExtFlags >> 4) & 0x7;
            }
            else if (eModType == E_MI_VENC_MODTYPE_H265E)
            {
                pstStream->stH265Info.eRefType = (stRingPoolRecord.u64ExtFlags >> 4) & 0x7;
            }
            pstStream->pstPack[i].u8FrameQP = stRingPoolRecord.u8PicQP;
            pstStream->pstPack[i].s32PocNum = stRingPoolRecord.s32PocNum;
            pstStream->pstPack[i].u32Gradient = stRingPoolRecord.u32Gradient;
        }
        else
        {
            _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId++;
            pstStream->pstPack[i].asackInfo[0].u32SliceId = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].u32ChnFrameSliceId;
            pstStream->pstPack[i].bFrameEnd = FALSE;
        }

        pstStream->pstPack[i].phyAddr = stRingPoolRecord.PA;
        pstStream->pstPack[i].u32Offset = 0;
        pstStream->pstPack[i].u32DataNum = 0;
        pstStream->pstPack[i].pu8Addr = (MI_U8 *)pVirAddr;
        pstStream->pstPack[i].u32Len = stRingPoolRecord.u32Length;
        pstStream->pstPack[i].u64PTS = stRingPoolRecord.u64Pts;

        if (stRingPoolRecord.bEndOfStream)
        {
            pstStream->pstPack[i].bFrameEnd |= 0x2;
        }

        if (i == 0)
        {
            s32Ret = MI_SYSCALL(MI_VENC_GET_STREAM, &stGetStream);
            if (s32Ret != MI_SUCCESS)
            {
                stRingPoolReleaseRecord.hHandle = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle;
                stRingPoolReleaseRecord.VeDev = VeDev;
                stRingPoolReleaseRecord.s32ChnId = VeChn;
                MI_SYSCALL(MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
                pstStream->hMiSys = 0;
                MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);
                CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);

                return s32Ret;
            }

            s32Ret = _MI_VENC_ParseNalu(eModType, pstStream, (MI_U8 *)pVirAddr);
            if (s32Ret != MI_SUCCESS)
            {
                stRingPoolReleaseRecord.hHandle = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle;
                stRingPoolReleaseRecord.VeDev = VeDev;
                stRingPoolReleaseRecord.s32ChnId = VeChn;
                MI_SYSCALL(MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
                pstStream->hMiSys = 0;
                MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);
                CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);

                return MI_ERR_VENC_UNDEFINED;
            }
        }
    } while (!pstStream->pstPack[i++].bFrameEnd && i < pstStream->u32PackCount);

    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ReleaseStream_t stReleaseStream;
    MI_U32 u32PackIdx = 0;
    MI_VENC_RingPoolReleaseHeadRecord_t stRingPoolReleaseRecord;

    MI_VENC_CHECK_CHN(991, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(992, pstStream);

    if (!pstStream->hMiSys)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;

    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle == 0)
    {
        pstStream->u32Seq = 1005;
        CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
        return s32Ret;
    }

    if (pstStream->pstPack == NULL)
    {
        DBG_ERR(1012, "chn%u pstPack is null\n", VeChn);
        CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstStream->u32PackCount == 0)
    {
        DBG_ERR(1018, "chn%u pack count is zero\n", VeChn);
    }
    stRingPoolReleaseRecord.hHandle = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.hHandle;
    stRingPoolReleaseRecord.VeDev = VeDev;
    stRingPoolReleaseRecord.s32ChnId = VeChn;
    for (u32PackIdx = 0; u32PackIdx < pstStream->u32PackCount; u32PackIdx++)
    {
        if (pstStream->pstPack[u32PackIdx].pu8Addr)
        {
            MI_SYS_FlushInvCache(pstStream->pstPack[u32PackIdx].pu8Addr, pstStream->pstPack[u32PackIdx].u32Len);
        }
        else
        {
            DBG_WRN(1027, "pstPack[%d] has reset zero\n", u32PackIdx);
        }
        s32Ret = MI_SYSCALL(MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);
            return s32Ret;
        }
        if (pstStream->pstPack[u32PackIdx].bFrameEnd)
            break;
    }

    pstStream->hMiSys = 0;
    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);

    s32Ret = MI_SYSCALL(MI_VENC_RELEASE_STREAM, &stReleaseStream);

    return s32Ret;
}

MI_S32 MI_VENC_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_InsertUserData_t stInsertUserData;

    MI_VENC_CHECK_CHN(1064, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1065, pu8Data);

    stInsertUserData.VeDev = VeDev;
    stInsertUserData.VeChn = VeChn;
    stInsertUserData.u8Data = pu8Data;
    stInsertUserData.u32Len = u32Len;
    s32Ret = MI_SYSCALL(MI_VENC_INSERT_USER_DATA, &stInsertUserData);

    return s32Ret;
}

MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetMaxStreamCnt_t stSetMaxStreamCnt;

    MI_VENC_CHECK_CHN(1115, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    stSetMaxStreamCnt.VeDev = VeDev;
    stSetMaxStreamCnt.VeChn = VeChn;
    stSetMaxStreamCnt.u32MaxStrmCnt = u32MaxStrmCnt;

    if (u32MaxStrmCnt < 2)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_VENC_SET_MAX_STREAM_CNT, &stSetMaxStreamCnt);

    return s32Ret;
}

MI_S32 MI_VENC_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetMaxStreamCnt_t stGetMaxStreamCnt;

    MI_VENC_CHECK_CHN(1151, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1152, pu32MaxStrmCnt);

    memset(&stGetMaxStreamCnt, 0, sizeof(stGetMaxStreamCnt));
    stGetMaxStreamCnt.VeDev = VeDev;
    stGetMaxStreamCnt.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_MAX_STREAM_CNT, &stGetMaxStreamCnt);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32MaxStrmCnt = stGetMaxStreamCnt.u32MaxStrmCnt;
    }

    return s32Ret;
}

MI_S32 MI_VENC_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_RequestIdr_t stRequestIdr;

    MI_VENC_CHECK_CHN(1170, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    memset(&stRequestIdr, 0, sizeof(stRequestIdr));
    stRequestIdr.VeDev = VeDev;
    stRequestIdr.VeChn = VeChn;
    stRequestIdr.bInstant = bInstant;
    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    s32Ret = MI_SYSCALL(MI_VENC_REQUEST_IDR, &stRequestIdr);
    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stMutex);

    return s32Ret;
}

MI_S32 MI_VENC_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_EnableIdr_t stEnableIdr;

    MI_VENC_CHECK_CHN(1186, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    memset(&stEnableIdr, 0, sizeof(stEnableIdr));
    stEnableIdr.VeDev = VeDev;
    stEnableIdr.VeChn = VeChn;
    stEnableIdr.bEnableIdr = bEnableIdr;
    s32Ret = MI_SYSCALL(MI_VENC_ENABLE_IDR, &stEnableIdr);

    return s32Ret;
}

MI_S32 MI_VENC_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264IdrPicId_t stSetH264IdrPicId;

    MI_VENC_CHECK_CHN(1202, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1203, pstH264eIdrPicIdCfg);

    stSetH264IdrPicId.VeDev = VeDev;
    stSetH264IdrPicId.VeChn = VeChn;
    memcpy(&stSetH264IdrPicId.stH264eIdrPicIdCfg, pstH264eIdrPicIdCfg, sizeof(MI_VENC_H264IdrPicIdCfg_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_IDR_PIC_ID, &stSetH264IdrPicId);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264IdrPicId_t stGetH264IdrPicId;

    MI_VENC_CHECK_CHN(1218, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1219, pstH264eIdrPicIdCfg);

    memset(&stGetH264IdrPicId, 0, sizeof(stGetH264IdrPicId));
    stGetH264IdrPicId.VeDev = VeDev;
    stGetH264IdrPicId.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_IDR_PIC_ID, &stGetH264IdrPicId);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264eIdrPicIdCfg, &stGetH264IdrPicId.stH264eIdrPicIdCfg, sizeof(MI_VENC_H264IdrPicIdCfg_t));
    }

    return s32Ret;
}

inline MI_S32 MI_VENC_GetFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd = -1;

    MI_VENC_CHECK_CHN(1238, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    memset(&stChnPort, 0, sizeof(stChnPort));
    stChnPort.eModId = E_MI_MODULE_ID_VENC;
    stChnPort.u32ChnId = VeChn;
    stChnPort.u32DevId = VeDev;

    s32Fd = _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.s32Fd;
    if (s32Fd > 0)
    {
        return s32Fd;
    }

    s32Fd = open("/dev/mi_poll", O_RDWR);
    if (s32Fd < 0)
    {
        return -1;
    }

    _astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stRingPoolInfo.s32Fd = s32Fd;
    _MI_VENC_AttachFd(VeDev, VeChn, s32Fd);

    return s32Fd;
}

MI_S32 MI_VENC_CloseFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_CHN(1271, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRoiCfg_t stSetRoiCfg;

    MI_VENC_CHECK_CHN(1335, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1336, pstVencRoiCfg);

    stSetRoiCfg.VeDev = VeDev;
    stSetRoiCfg.VeChn = VeChn;
    memcpy(&stSetRoiCfg.stVencRoiCfg, pstVencRoiCfg, sizeof(MI_VENC_RoiCfg_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_ROI_CFG, &stSetRoiCfg);

    return s32Ret;
}

MI_S32 MI_VENC_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRoiCfg_t stGetRoiCfg;

    MI_VENC_CHECK_CHN(1351, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1352, pstVencRoiCfg);

    memset(&stGetRoiCfg, 0, sizeof(stGetRoiCfg));
    stGetRoiCfg.VeDev = VeDev;
    stGetRoiCfg.VeChn = VeChn;
    stGetRoiCfg.u32Index = u32Index;
    s32Ret = MI_SYSCALL(MI_VENC_GET_ROI_CFG, &stGetRoiCfg);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVencRoiCfg, &stGetRoiCfg.stVencRoiCfg, sizeof(MI_VENC_RoiCfg_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRoiBgFrameRate_t stSetRoiBgFrameRate;

    MI_VENC_CHECK_CHN(1371, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1372, pstRoiBgFrmRate);

    stSetRoiBgFrameRate.VeDev = VeDev;
    stSetRoiBgFrameRate.VeChn = VeChn;
    memcpy(&stSetRoiBgFrameRate.pstRoiBgFrmRate, pstRoiBgFrmRate, sizeof(MI_VENC_RoiBgFrameRate_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_ROI_BG_FRAME_RATE, &stSetRoiBgFrameRate);

    return s32Ret;
}

MI_S32 MI_VENC_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRoiBgFrameRate_t stGetRoiBgFrameRate;

    MI_VENC_CHECK_CHN(1387, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1388, pstRoiBgFrmRate);

    memset(&stGetRoiBgFrameRate, 0, sizeof(stGetRoiBgFrameRate));
    stGetRoiBgFrameRate.VeDev = VeDev;
    stGetRoiBgFrameRate.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_ROI_BG_FRAME_RATE, &stGetRoiBgFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRoiBgFrmRate, &stGetRoiBgFrameRate.stRoiBgFrmRate, sizeof(MI_VENC_RoiBgFrameRate_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264SliceSplit_t stSetH264SliceSplit;

    MI_VENC_CHECK_CHN(1406, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1407, pstSliceSplit);

    stSetH264SliceSplit.VeDev = VeDev;
    stSetH264SliceSplit.VeChn = VeChn;
    memcpy(&stSetH264SliceSplit.stSliceSplit, pstSliceSplit, sizeof(MI_VENC_ParamH264SliceSplit_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_SLICE_SPLIT, &stSetH264SliceSplit);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264SliceSplit_t stGetH264SliceSplit;

    MI_VENC_CHECK_CHN(1422, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1423, pstSliceSplit);

    memset(&stGetH264SliceSplit, 0, sizeof(stGetH264SliceSplit));
    stGetH264SliceSplit.VeDev = VeDev;
    stGetH264SliceSplit.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_SLICE_SPLIT, &stGetH264SliceSplit);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstSliceSplit, &stGetH264SliceSplit.stSliceSplit, sizeof(MI_VENC_ParamH264SliceSplit_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264InterPred_t stSetH264InterPred;

    MI_VENC_CHECK_CHN(1441, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1442, pstH264InterPred);

    stSetH264InterPred.VeDev = VeDev;
    stSetH264InterPred.VeChn = VeChn;
    memcpy(&stSetH264InterPred.stH264InterPred, pstH264InterPred, sizeof(MI_VENC_ParamH264InterPred_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_INTER_PRED, &stSetH264InterPred);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264InterPred_t stGetH264InterPred;

    MI_VENC_CHECK_CHN(1457, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1458, pstH264InterPred);

    memset(&stGetH264InterPred, 0, sizeof(stGetH264InterPred));
    stGetH264InterPred.VeDev = VeDev;
    stGetH264InterPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_INTER_PRED, &stGetH264InterPred);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264InterPred, &stGetH264InterPred.stH264InterPred, sizeof(MI_VENC_ParamH264InterPred_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264IntraPred_t stSetH264IntraPred;

    MI_VENC_CHECK_CHN(1476, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1477, pstH264IntraPred);

    stSetH264IntraPred.VeDev = VeDev;
    stSetH264IntraPred.VeChn = VeChn;
    memcpy(&stSetH264IntraPred.stH264IntraPred, pstH264IntraPred, sizeof(MI_VENC_ParamH264IntraPred_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_INTRA_PRED, &stSetH264IntraPred);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264IntraPred_t stGetH264IntraPred;

    MI_VENC_CHECK_CHN(1492, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1493, pstH264IntraPred);

    memset(&stGetH264IntraPred, 0, sizeof(stGetH264IntraPred));
    stGetH264IntraPred.VeDev = VeDev;
    stGetH264IntraPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_INTRA_PRED, &stGetH264IntraPred);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264IntraPred, &stGetH264IntraPred.stH264IntraPred, sizeof(MI_VENC_ParamH264IntraPred_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Trans_t stSetH264Trans;

    MI_VENC_CHECK_CHN(1511, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1512, pstH264Trans);

    if (pstH264Trans->u32InterTransMode != 0 || pstH264Trans->u32IntraTransMode != 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    stSetH264Trans.VeDev = VeDev;
    stSetH264Trans.VeChn = VeChn;
    memcpy(&stSetH264Trans.stH264Trans, pstH264Trans, sizeof(MI_VENC_ParamH264Trans_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_TRANS, &stSetH264Trans);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Trans_t stGetH264Trans;

    MI_VENC_CHECK_CHN(1534, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1535, pstH264Trans);

    memset(&stGetH264Trans, 0, sizeof(stGetH264Trans));
    stGetH264Trans.VeDev = VeDev;
    stGetH264Trans.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_TRANS, &stGetH264Trans);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264Trans, &stGetH264Trans.stH264Trans, sizeof(MI_VENC_ParamH264Trans_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Entropy_t stSetH264Entropy;

    MI_VENC_CHECK_CHN(1553, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1554, pstH264EntropyEnc);

    stSetH264Entropy.VeDev = VeDev;
    stSetH264Entropy.VeChn = VeChn;
    memcpy(&stSetH264Entropy.stH264EntropyEnc, pstH264EntropyEnc, sizeof(MI_VENC_ParamH264Entropy_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_ENTROPY, &stSetH264Entropy);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Entropy_t stGetH264Entropy;

    MI_VENC_CHECK_CHN(1569, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1570, pstH264EntropyEnc);

    memset(&stGetH264Entropy, 0, sizeof(stGetH264Entropy));
    stGetH264Entropy.VeDev = VeDev;
    stGetH264Entropy.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_ENTROPY, &stGetH264Entropy);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264EntropyEnc, &stGetH264Entropy.stH264EntropyEnc, sizeof(MI_VENC_ParamH264Entropy_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Dblk_t stSetH264Dblk;

    MI_VENC_CHECK_CHN(1588, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1589, pstH264Dblk);

    stSetH264Dblk.VeDev = VeDev;
    stSetH264Dblk.VeChn = VeChn;
    memcpy(&stSetH264Dblk.stH264Dblk, pstH264Dblk, sizeof(MI_VENC_ParamH264Dblk_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_DBLK, &stSetH264Dblk);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Dblk_t stGetH264Dblk;

    MI_VENC_CHECK_CHN(1604, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1605, pstH264Dblk);

    memset(&stGetH264Dblk, 0, sizeof(stGetH264Dblk));
    stGetH264Dblk.VeDev = VeDev;
    stGetH264Dblk.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_DBLK, &stGetH264Dblk);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264Dblk, &stGetH264Dblk.stH264Dblk, sizeof(MI_VENC_ParamH264Dblk_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Vui_t stSetH264Vui;

    MI_VENC_CHECK_CHN(1623, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1624, pstH264Vui);

    stSetH264Vui.VeDev = VeDev;
    stSetH264Vui.VeChn = VeChn;
    memcpy(&stSetH264Vui.stH264Vui, pstH264Vui, sizeof(MI_VENC_ParamH264Vui_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H264_VUI, &stSetH264Vui);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Vui_t stGetH264Vui;

    MI_VENC_CHECK_CHN(1639, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1640, pstH264Vui);

    memset(&stGetH264Vui, 0, sizeof(stGetH264Vui));
    stGetH264Vui.VeDev = VeDev;
    stGetH264Vui.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H264_VUI, &stGetH264Vui);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH264Vui, &stGetH264Vui.stH264Vui, sizeof(MI_VENC_ParamH264Vui_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265SliceSplit_t stSetH265SliceSplit;

    MI_VENC_CHECK_CHN(1658, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1659, pstSliceSplit);

    stSetH265SliceSplit.VeDev = VeDev;
    stSetH265SliceSplit.VeChn = VeChn;
    memcpy(&stSetH265SliceSplit.stSliceSplit, pstSliceSplit, sizeof(MI_VENC_ParamH265SliceSplit_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_SLICE_SPLIT, &stSetH265SliceSplit);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265SliceSplit_t stGetH265SliceSplit;

    MI_VENC_CHECK_CHN(1674, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1675, pstSliceSplit);

    memset(&stGetH265SliceSplit, 0, sizeof(stGetH265SliceSplit));
    stGetH265SliceSplit.VeDev = VeDev;
    stGetH265SliceSplit.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_SLICE_SPLIT, &stGetH265SliceSplit);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstSliceSplit, &stGetH265SliceSplit.stSliceSplit, sizeof(MI_VENC_ParamH265SliceSplit_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265InterPred_t stSetH265InterPred;

    MI_VENC_CHECK_CHN(1693, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1694, pstH265InterPred);

    stSetH265InterPred.VeDev = VeDev;
    stSetH265InterPred.VeChn = VeChn;
    memcpy(&stSetH265InterPred.stH265InterPred, pstH265InterPred, sizeof(MI_VENC_ParamH265InterPred_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_INTER_PRED, &stSetH265InterPred);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265InterPred_t stGetH265InterPred;

    MI_VENC_CHECK_CHN(1709, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1710, pstH265InterPred);

    memset(&stGetH265InterPred, 0, sizeof(stGetH265InterPred));
    stGetH265InterPred.VeDev = VeDev;
    stGetH265InterPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_INTER_PRED, &stGetH265InterPred);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH265InterPred, &stGetH265InterPred.stH265InterPred, sizeof(MI_VENC_ParamH265InterPred_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265IntraPred_t stSetH265IntraPred;

    MI_VENC_CHECK_CHN(1728, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1729, pstH265IntraPred);

    stSetH265IntraPred.VeDev = VeDev;
    stSetH265IntraPred.VeChn = VeChn;
    memcpy(&stSetH265IntraPred.stH265IntraPred, pstH265IntraPred, sizeof(MI_VENC_ParamH265IntraPred_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_INTRA_PRED, &stSetH265IntraPred);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265IntraPred_t stGetH265IntraPred;

    MI_VENC_CHECK_CHN(1744, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1745, pstH265IntraPred);

    memset(&stGetH265IntraPred, 0, sizeof(stGetH265IntraPred));
    stGetH265IntraPred.VeDev = VeDev;
    stGetH265IntraPred.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_INTRA_PRED, &stGetH265IntraPred);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH265IntraPred, &stGetH265IntraPred.stH265IntraPred, sizeof(MI_VENC_ParamH265IntraPred_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265Trans_t stSetH265Trans;

    MI_VENC_CHECK_CHN(1763, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1764, pstH265Trans);

    if (pstH265Trans->u32InterTransMode != 0 || pstH265Trans->u32IntraTransMode != 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    stSetH265Trans.VeDev = VeDev;
    stSetH265Trans.VeChn = VeChn;
    memcpy(&stSetH265Trans.stH265Trans, pstH265Trans, sizeof(MI_VENC_ParamH265Trans_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_TRANS, &stSetH265Trans);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265Trans_t stGetH265Trans;

    MI_VENC_CHECK_CHN(1786, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1787, pstH265Trans);

    memset(&stGetH265Trans, 0, sizeof(stGetH265Trans));
    stGetH265Trans.VeDev = VeDev;
    stGetH265Trans.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_TRANS, &stGetH265Trans);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH265Trans, &stGetH265Trans.stH265Trans, sizeof(MI_VENC_ParamH265Trans_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265Dblk_t stSetH265Dblk;

    MI_VENC_CHECK_CHN(1805, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1806, pstH265Dblk);

    stSetH265Dblk.VeDev = VeDev;
    stSetH265Dblk.VeChn = VeChn;
    memcpy(&stSetH265Dblk.stH265Dblk, pstH265Dblk, sizeof(MI_VENC_ParamH265Dblk_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_DBLK, &stSetH265Dblk);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265Dblk_t stGetH265Dblk;

    MI_VENC_CHECK_CHN(1821, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1822, pstH265Dblk);

    memset(&stGetH265Dblk, 0, sizeof(stGetH265Dblk));
    stGetH265Dblk.VeDev = VeDev;
    stGetH265Dblk.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_DBLK, &stGetH265Dblk);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH265Dblk, &stGetH265Dblk.stH265Dblk, sizeof(MI_VENC_ParamH265Dblk_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265Vui_t stSetH265Vui;

    MI_VENC_CHECK_CHN(1840, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1841, pstH265Vui);

    stSetH265Vui.VeDev = VeDev;
    stSetH265Vui.VeChn = VeChn;
    memcpy(&stSetH265Vui.stH265Vui, pstH265Vui, sizeof(MI_VENC_ParamH265Vui_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_H265_VUI, &stSetH265Vui);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265Vui_t stGetH265Vui;

    MI_VENC_CHECK_CHN(1856, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1857, pstH265Vui);

    memset(&stGetH265Vui, 0, sizeof(stGetH265Vui));
    stGetH265Vui.VeDev = VeDev;
    stGetH265Vui.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_H265_VUI, &stGetH265Vui);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstH265Vui, &stGetH265Vui.stH265Vui, sizeof(MI_VENC_ParamH265Vui_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetJpegParam_t stSetJpegParam;

    MI_VENC_CHECK_CHN(1875, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1876, pstJpegParam);

    stSetJpegParam.VeDev = VeDev;
    stSetJpegParam.VeChn = VeChn;
    memcpy(&stSetJpegParam.stParamJpeg, pstJpegParam, sizeof(MI_VENC_ParamJpeg_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_JPEG_PARAM, &stSetJpegParam);

    return s32Ret;
}

MI_S32 MI_VENC_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetJpegParam_t stGetJpegParam;

    MI_VENC_CHECK_CHN(1891, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1892, pstJpegParam);

    memset(&stGetJpegParam, 0, sizeof(stGetJpegParam));
    stGetJpegParam.VeDev = VeDev;
    stGetJpegParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_JPEG_PARAM, &stGetJpegParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstJpegParam, &stGetJpegParam.stParamJpeg, sizeof(MI_VENC_ParamJpeg_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRcParam_t stSetRcParam;

    MI_VENC_CHECK_CHN(1910, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1911, pstRcParam);

    stSetRcParam.VeDev = VeDev;
    stSetRcParam.VeChn = VeChn;
    memcpy(&stSetRcParam.stRcParam, pstRcParam, sizeof(MI_VENC_RcParam_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_RC_PARAM, &stSetRcParam);

    return s32Ret;
}

MI_S32 MI_VENC_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRcParam_t stGetRcParam;

    MI_VENC_CHECK_CHN(1926, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1927, pstRcParam);

    memset(&stGetRcParam, 0, sizeof(stGetRcParam));
    stGetRcParam.VeDev = VeDev;
    stGetRcParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_RC_PARAM, &stGetRcParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRcParam, &stGetRcParam.stRcParam, sizeof(MI_VENC_RcParam_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRefParam_t stSetRefParam;

    MI_VENC_CHECK_CHN(1945, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1946, pstRefParam);

    stSetRefParam.VeDev = VeDev;
    stSetRefParam.VeChn = VeChn;
    memcpy(&stSetRefParam.stRefParam, pstRefParam, sizeof(MI_VENC_ParamRef_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_REF_PARAM, &stSetRefParam);

    return s32Ret;
}

MI_S32 MI_VENC_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRefParam_t stGetRefParam;

    MI_VENC_CHECK_CHN(1961, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1962, pstRefParam);

    memset(&stGetRefParam, 0, sizeof(stGetRefParam));
    stGetRefParam.VeDev = VeDev;
    stGetRefParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_REF_PARAM, &stGetRefParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRefParam, &stGetRefParam.stRefParam, sizeof(MI_VENC_ParamRef_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetCrop_t stSetCrop;

    MI_VENC_CHECK_CHN(1980, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1981, pstCropCfg);

    stSetCrop.VeDev = VeDev;
    stSetCrop.VeChn = VeChn;
    memcpy(&stSetCrop.stCropCfg, pstCropCfg, sizeof(MI_VENC_CropCfg_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_CROP, &stSetCrop);

    return s32Ret;
}

MI_S32 MI_VENC_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetCrop_t stGetCrop;

    MI_VENC_CHECK_CHN(1996, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(1997, pstCropCfg);

    memset(&stGetCrop, 0, sizeof(stGetCrop));
    stGetCrop.VeDev = VeDev;
    stGetCrop.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_CROP, &stGetCrop);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstCropCfg, &stGetCrop.stCropCfg, sizeof(MI_VENC_CropCfg_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetFrameLostStrategy_t stSetFrameLostStrategy;

    MI_VENC_CHECK_CHN(2015, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2016, pstFrmLostParam);

    stSetFrameLostStrategy.VeDev = VeDev;
    stSetFrameLostStrategy.VeChn = VeChn;
    memcpy(&stSetFrameLostStrategy.stFrmLostParam, pstFrmLostParam, sizeof(MI_VENC_ParamFrameLost_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_FRAME_LOST_STRATEGY, &stSetFrameLostStrategy);

    return s32Ret;
}

MI_S32 MI_VENC_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetFrameLostStrategy_t stGetFrameLostStrategy;

    MI_VENC_CHECK_CHN(2031, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2032, pstFrmLostParam);

    memset(&stGetFrameLostStrategy, 0, sizeof(stGetFrameLostStrategy));
    stGetFrameLostStrategy.VeDev = VeDev;
    stGetFrameLostStrategy.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_FRAME_LOST_STRATEGY, &stGetFrameLostStrategy);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstFrmLostParam, &stGetFrameLostStrategy.stFrmLostParam, sizeof(MI_VENC_ParamFrameLost_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetSuperFrameCfg_t stSetSuperFrameCfg;

    MI_VENC_CHECK_CHN(2050, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2051, pstSuperFrmParam);

    stSetSuperFrameCfg.VeDev = VeDev;
    stSetSuperFrameCfg.VeChn = VeChn;
    memcpy(&stSetSuperFrameCfg.stSuperFrmParam, pstSuperFrmParam, sizeof(MI_VENC_SuperFrameCfg_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_SUPER_FRAME_CFG, &stSetSuperFrameCfg);

    return s32Ret;
}

MI_S32 MI_VENC_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetSuperFrameCfg_t stGetSuperFrameCfg;

    MI_VENC_CHECK_CHN(2066, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2067, pstSuperFrmParam);

    memset(&stGetSuperFrameCfg, 0, sizeof(stGetSuperFrameCfg));
    stGetSuperFrameCfg.VeDev = VeDev;
    stGetSuperFrameCfg.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_SUPER_FRAME_CFG, &stGetSuperFrameCfg);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstSuperFrmParam, &stGetSuperFrameCfg.stSuperFrmParam, sizeof(MI_VENC_SuperFrameCfg_t));
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRcPriority_t stSetRcPriority;

    MI_VENC_CHECK_CHN(2085, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2086, peRcPriority);

    stSetRcPriority.VeDev = VeDev;
    stSetRcPriority.VeChn = VeChn;
    stSetRcPriority.eRcPriority = *peRcPriority;
    s32Ret = MI_SYSCALL(MI_VENC_SET_RC_PRIORITY, &stSetRcPriority);

    return s32Ret;
}

MI_S32 MI_VENC_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRcPriority_t stGetRcPriority;

    MI_VENC_CHECK_CHN(2101, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2102, peRcPriority);

    memset(&stGetRcPriority, 0, sizeof(stGetRcPriority));
    stGetRcPriority.VeDev = VeDev;
    stGetRcPriority.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_RC_PRIORITY, &stGetRcPriority);
    if (s32Ret == MI_SUCCESS)
    {
        *peRcPriority = stGetRcPriority.eRcPriority;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetInputSourceConfig_t stSetInputSourceConfig;

    MI_VENC_CHECK_CHN(2120, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2121, pstInputSourceConfig);

    stSetInputSourceConfig.VeDev = VeDev;
    stSetInputSourceConfig.VeChn = VeChn;
    memcpy(&stSetInputSourceConfig.stInputSourceConfig, pstInputSourceConfig, sizeof(MI_VENC_InputSourceConfig_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_INPUT_SOURCE_CONFIG, &stSetInputSourceConfig);

    return s32Ret;
}

MI_S32 MI_VENC_AllocCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, void **ppCpuAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CustMapIndex = 0;
    MI_VENC_CustomMaps_t stCustomMaps;
    MI_PHY phyAddr = 0;
    void *virAddr = NULL;

    MI_VENC_CHECK_CHN(2139, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2140, pPhyAddr);
    MI_VENC_CHECK_POINTER(2141, ppCpuAddr);

    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[0] == 0)
    {
        memset(&stCustomMaps, 0, sizeof(stCustomMaps));
        stCustomMaps.VeDev = VeDev;
        stCustomMaps.VeChn = VeChn;
        s32Ret = MI_SYSCALL(MI_VENC_ALLOC_CUSTOM_MAPS, &stCustomMaps);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
            return s32Ret;
        }

        _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].u32MaxCustMapSize = stCustomMaps.u32MaxSize;
        for (u32CustMapIndex = 0; u32CustMapIndex < VENC_CUST_MAP_NUM; u32CustMapIndex++)
        {
            phyAddr = stCustomMaps.phyAddr[u32CustMapIndex];

            s32Ret = MI_SYS_Mmap(phyAddr, _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].u32MaxCustMapSize, &virAddr, FALSE);
            if (s32Ret == MI_SUCCESS)
            {
                _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[u32CustMapIndex] = phyAddr;
                _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].virAddr[u32CustMapIndex] = virAddr;
                _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[u32CustMapIndex] = TRUE;
            }
            else
            {
                DBG_ERR(2170, "Mmap addr error:%x\n", s32Ret);
                CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
                return s32Ret;
            }
        }
    }

    if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[0] == TRUE)
    {
        *pPhyAddr = _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[0];
        *ppCpuAddr = _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].virAddr[0];
    }
    else if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[1] == TRUE)
    {
        *pPhyAddr = _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[1];
        *ppCpuAddr = _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].virAddr[1];
    }
    else
    {
        DBG_ERR(2193, "MI_ERR_VENC_BUF_FULL \n");
        s32Ret = MI_ERR_VENC_BUF_FULL;
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY PhyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_CustomMap_t stApplyMap;

    MI_VENC_CHECK_CHN(2207, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    memset(&stApplyMap, 0, sizeof(stApplyMap));
    stApplyMap.VeDev = VeDev;
    stApplyMap.VeChn = VeChn;
    stApplyMap.phyAddr = PhyAddr;
    s32Ret = MI_SYSCALL(MI_VENC_GET_ASYNC_CUSTOM_MAP, &stApplyMap);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_VENC_BUSY;
    }

    s32Ret = MI_SYSCALL(MI_VENC_APPLY_CUSTOM_MAP, &stApplyMap);

    if (CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (s32Ret == MI_SUCCESS)
    {
        if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[0] == PhyAddr)
        {
            _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[1] = TRUE;
            _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[0] = FALSE;
        }
        else if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].phyAddr[1] == PhyAddr)
        {
            _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[0] = TRUE;
            _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bAvailable[1] = FALSE;
        }
        else
        {
            CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);
            return MI_ERR_VENC_BADADDR;
        }
    }
    CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t **ppFrmHistoStaticInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetLastHistoStaticInfo_t stGetLastHistoStaticInfo;

    MI_VENC_CHECK_CHN(2270, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2271, ppFrmHistoStaticInfo);

    *ppFrmHistoStaticInfo = &_astFrameHistoStaticInfo[VENC_DEV_IDX(VeDev)][VeChn];
    memset(&stGetLastHistoStaticInfo, 0, sizeof(stGetLastHistoStaticInfo));
    stGetLastHistoStaticInfo.VeDev = VeDev;
    stGetLastHistoStaticInfo.VeChn = VeChn;
    if (_astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bEnabelHistoStaticInfo == FALSE)
    {
        DBG_ERR(2277, "MI_VENC_GetLastHistoStaticInfo not config \n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    s32Ret = MI_SYSCALL(MI_VENC_GET_LAST_HISTO_STATIC_INFO, &stGetLastHistoStaticInfo);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMutexLock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stFrameHistoMutex);
        memcpy(&_astFrameHistoStaticInfo[VENC_DEV_IDX(VeDev)][VeChn], &stGetLastHistoStaticInfo.stFrameHistoStaticInfo,
               sizeof(MI_VENC_FrameHistoStaticInfo_t));
        CamOsMutexUnlock(&_astUsrChnInfo[VENC_DEV_IDX(VeDev)][VeChn].stFrameHistoMutex);
    }

    return s32Ret;
}

MI_S32 MI_VENC_ReleaseHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_CHN(2299, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetAdvCustRcAttr_t stSetAdvCustRcAttr;

    MI_VENC_CHECK_CHN(2309, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2310, pstAdvCustRcAttr);

    stSetAdvCustRcAttr.VeDev = VeDev;
    stSetAdvCustRcAttr.VeChn = VeChn;
    memcpy(&stSetAdvCustRcAttr.stAdvCustRcAttr, pstAdvCustRcAttr, sizeof(MI_VENC_AdvCustRcAttr_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_ADV_CUST_RC_ATTR, &stSetAdvCustRcAttr);
    if (s32Ret == MI_SUCCESS)
    {
        _astCustomMap[VENC_DEV_IDX(VeDev)][VeChn].bEnabelHistoStaticInfo = stSetAdvCustRcAttr.stAdvCustRcAttr.bEnabelHistoStaticInfo;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetSmartDetInfo_t stSetSmartDetInfo;

    MI_VENC_CHECK_CHN(2332, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2333, pstSmartDetInfo);

    stSetSmartDetInfo.VeDev = VeDev;
    stSetSmartDetInfo.VeChn = VeChn;
    memcpy(&stSetSmartDetInfo.stSmartDetInfo, pstSmartDetInfo, sizeof(MI_VENC_SmartDetInfo_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_SMART_DET_INFO, &stSetSmartDetInfo);

    return s32Ret;
}

MI_S32 MI_VENC_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetIntraRefresh_t stSetIntraRefresh;

    MI_VENC_CHECK_CHN(2351, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2352, pstIntraRefresh);

    stSetIntraRefresh.VeDev = VeDev;
    stSetIntraRefresh.VeChn = VeChn;
    memcpy(&stSetIntraRefresh.stIntraRefresh, pstIntraRefresh, sizeof(MI_VENC_IntraRefresh_t));
    s32Ret = MI_SYSCALL(MI_VENC_SET_INTRA_REFRESH, &stSetIntraRefresh);

    return s32Ret;
}

MI_S32 MI_VENC_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetIntraRefresh_t stGetIntraRefresh;

    MI_VENC_CHECK_CHN(2366, VeChn);
    VeDev = _MI_VENC_GetDev(VeDev, VeChn);
    MI_VENC_CHECK_POINTER(2367, pstIntraRefresh);

    memset(&stGetIntraRefresh, 0, sizeof(stGetIntraRefresh));
    stGetIntraRefresh.VeDev = VeDev;
    stGetIntraRefresh.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_VENC_GET_INTRA_REFRESH, &stGetIntraRefresh);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstIntraRefresh, &stGetIntraRefresh.stIntraRefresh, sizeof(MI_VENC_IntraRefresh_t));
    }

    return s32Ret;
}
