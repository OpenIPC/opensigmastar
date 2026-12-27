#define MI_MODULE_NAME "venc"

#include <fcntl.h>
#include <unistd.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_venc_datatype.h"
#include "mi_venc.h"
#include "venc_ioctl.h"
#include "mi_print.h"
#include "mi_sys_env.h"
#include "mi_syscall.h"

#define MI_VENC_CREATE_CHN              _IOW('i', 0, MI_VENC_CreateChn_t)
#define MI_VENC_DUP_CHN                 _IOW('i', 1, MI_VENC_CreateChn_t)
#define MI_VENC_DESTROY_CHN             _IOW('i', 2, MI_VENC_DestoryChn_t)
#define MI_VENC_RESET_CHN               _IOW('i', 3, MI_VENC_ResetChn_t)
#define MI_VENC_START_RECV_PIC          _IOW('i', 4, MI_VENC_StartRecvPic_t)
#define MI_VENC_START_RECV_PIC_EX       _IOW('i', 5, MI_VENC_StartRecvPicEx_t)
#define MI_VENC_STOP_RECV_PIC           _IOWR('i', 6, MI_VENC_StopRecvPic_t)
#define MI_VENC_QUERY                   _IOWR('i', 7, MI_VENC_Query_t)
#define MI_VENC_SET_CHN_ATTR            _IOW('i', 8, MI_VENC_SetChnAttr_t)
#define MI_VENC_GET_CHN_ATTR            _IOWR('i', 9, MI_VENC_GetChnAttr_t)
#define MI_VENC_GET_STREAM              _IOWR('i', 10, MI_VENC_GetStream_t)
#define MI_VENC_RELEASE_STREAM          _IOW('i', 11, MI_VENC_ReleaseStream_t)
#define MI_VENC_INSERT_USER_DATA        _IOW('i', 12, MI_VENC_InsertUserData_t)
#define MI_VENC_SET_MAX_STREAM_CNT      _IOW('i', 13, MI_VENC_SetMaxStreamCnt_t)
#define MI_VENC_GET_MAX_STREAM_CNT      _IOWR('i', 14, MI_VENC_GetMaxStreamCnt_t)
#define MI_VENC_REQUEST_IDR             _IOW('i', 15, MI_VENC_RequestIdr_t)
#define MI_VENC_GET_POLL_DATA           _IOWR('i', 16, MI_VENC_GetPollData_t)
#define MI_VENC_PUT_POLL_DATA           _IOW('i', 17, MI_VENC_PutPollData_t)
#define MI_VENC_SET_ROI_CFG             _IOW('i', 18, MI_VENC_SetRoiCfg_t)
#define MI_VENC_GET_ROI_CFG             _IOWR('i', 19, MI_VENC_GetRoiCfg_t)
#define MI_VENC_SET_ROI_BG_FRAME_RATE   _IOW('i', 20, MI_VENC_SetRoiBgFrameRate_t)
#define MI_VENC_GET_ROI_BG_FRAME_RATE   _IOWR('i', 21, MI_VENC_GetRoiBgFrameRate_t)
#define MI_VENC_SET_H264_SLICE_SPLIT    _IOW('i', 22, MI_VENC_SetH264SliceSplit_t)
#define MI_VENC_GET_H264_SLICE_SPLIT    _IOWR('i', 23, MI_VENC_GetH264SliceSplit_t)
#define MI_VENC_SET_H264_TRANS          _IOW('i', 24, MI_VENC_SetH264Trans_t)
#define MI_VENC_GET_H264_TRANS          _IOWR('i', 25, MI_VENC_GetH264Trans_t)
#define MI_VENC_SET_H264_DBLK           _IOW('i', 26, MI_VENC_SetH264Dblk_t)
#define MI_VENC_GET_H264_DBLK           _IOWR('i', 27, MI_VENC_GetH264Dblk_t)
#define MI_VENC_SET_H264_VUI            _IOW('i', 28, MI_VENC_SetH264Vui_t)
#define MI_VENC_GET_H264_VUI            _IOWR('i', 29, MI_VENC_GetH264Vui_t)
#define MI_VENC_SET_H265_SLICE_SPLIT    _IOW('i', 30, MI_VENC_SetH265SliceSplit_t)
#define MI_VENC_GET_H265_SLICE_SPLIT    _IOWR('i', 31, MI_VENC_GetH265SliceSplit_t)
#define MI_VENC_SET_H265_TRANS          _IOW('i', 32, MI_VENC_SetH265Trans_t)
#define MI_VENC_GET_H265_TRANS          _IOWR('i', 33, MI_VENC_GetH265Trans_t)
#define MI_VENC_SET_H265_DBLK           _IOW('i', 34, MI_VENC_SetH265Dblk_t)
#define MI_VENC_GET_H265_DBLK           _IOWR('i', 35, MI_VENC_GetH265Dblk_t)
#define MI_VENC_SET_H265_VUI            _IOW('i', 36, MI_VENC_SetH265Vui_t)
#define MI_VENC_GET_H265_VUI            _IOWR('i', 37, MI_VENC_GetH265Vui_t)
#define MI_VENC_SET_JPEG_PARAM          _IOW('i', 38, MI_VENC_SetJpegParam_t)
#define MI_VENC_GET_JPEG_PARAM          _IOWR('i', 39, MI_VENC_GetJpegParam_t)
#define MI_VENC_SET_RC_PARAM            _IOW('i', 40, MI_VENC_SetRcParam_t)
#define MI_VENC_GET_RC_PARAM            _IOWR('i', 41, MI_VENC_GetRcParam_t)
#define MI_VENC_SET_REF_PARAM           _IOW('i', 42, MI_VENC_SetRefParam_t)
#define MI_VENC_GET_REF_PARAM           _IOWR('i', 43, MI_VENC_GetRefParam_t)
#define MI_VENC_GET_CROP                _IOWR('i', 44, MI_VENC_GetCrop_t)
#define MI_VENC_SET_CROP                _IOW('i', 45, MI_VENC_SetCrop_t)
#define MI_VENC_SET_FRAME_LOST_STRATEGY _IOW('i', 46, MI_VENC_SetFrameLostStrategy_t)
#define MI_VENC_GET_FRAME_LOST_STRATEGY _IOWR('i', 47, MI_VENC_GetFrameLostStrategy_t)
#define MI_VENC_SET_SUPER_FRAME_CFG     _IOW('i', 48, MI_VENC_SetSuperFrameCfg_t)
#define MI_VENC_GET_SUPER_FRAME_CFG     _IOWR('i', 49, MI_VENC_GetSuperFrameCfg_t)
#define MI_VENC_SET_RC_PRIORITY         _IOW('i', 50, MI_VENC_SetRcPriority_t)
#define MI_VENC_GET_RC_PRIORITY         _IOWR('i', 51, MI_VENC_GetRcPriority_t)
#define MI_VENC_RING_POOL_GET_INFO      _IOWR('i', 52, MI_VENC_RingPoolGetInfo_t)
#define MI_VENC_RING_POOL_GET_HEAD      _IOWR('i', 53, MI_VENC_RingPoolGetHeadRecord_t)
#define MI_VENC_ALLOC_CUSTOM_MAPS       _IOWR('i', 54, MI_VENC_CustomMaps_t)
#define MI_VENC_GET_ASYNC_CUSTOM_MAP    _IOWR('i', 55, MI_VENC_CustomMap_t)
#define MI_VENC_APPLY_CUSTOM_MAP        _IOW('i', 56, MI_VENC_CustomMap_t)
#define MI_VENC_SET_ADV_CUST_RC_ATTR    _IOW('i', 57, MI_VENC_SetAdvCustRcAttr_t)
#define MI_VENC_SET_INTRA_REFRESH       _IOW('i', 58, MI_VENC_SetIntraRefresh_t)
#define MI_VENC_GET_INTRA_REFRESH       _IOWR('i', 59, MI_VENC_GetIntraRefresh_t)
#define MI_VENC_RING_POOL_RELEASE_HEAD  _IOW('i', 60, MI_VENC_RingPoolReleaseHeadRecord_t)
#define MI_VENC_SET_OUTPUT_PORT_PARAM   _IOW('i', 61, MI_VENC_IOCTL_OutputPortParam_t)
#define MI_VENC_GET_OUTPUT_PORT_PARAM   _IOWR('i', 62, MI_VENC_IOCTL_OutputPortParam_t)
#define MI_VENC_ENABLE_OUTPUT_PORT      _IOW('i', 63, MI_VENC_IOCTL_DevChnPortId_t)
#define MI_VENC_DISABLE_OUTPUT_PORT     _IOW('i', 64, MI_VENC_IOCTL_DevChnPortId_t)
#define MI_VENC_SET_DEBREATH_CFG        _IOW('i', 65, MI_VENC_IoctlDeBreathCfg_t)
#define MI_VENC_GET_DEBREATH_CFG        _IOWR('i', 66, MI_VENC_IoctlDeBreathCfg_t)
#define MI_VENC_SET_AV1_TILE_SPLIT      _IOW('i', 67, MI_VENC_SetAv1TileSplit_t)
#define MI_VENC_GET_AV1_TILE_SPLIT      _IOWR('i', 68, MI_VENC_GetAv1TileSplit_t)
#define MI_VENC_SET_AV1_DBLK            _IOW('i', 69, MI_VENC_SetAv1Dblk_t)
#define MI_VENC_GET_AV1_DBLK            _IOWR('i', 70, MI_VENC_GetAv1Dblk_t)
#define MI_VENC_SET_AV1_VUI             _IOW('i', 71, MI_VENC_SetAv1Vui_t)
#define MI_VENC_GET_AV1_VUI             _IOWR('i', 72, MI_VENC_GetAv1Vui_t)
#define MI_VENC_CREATE_DEV              _IOW('i', 73, MI_VENC_CreateDev_t)
#define MI_VENC_DESTROY_DEV             _IOW('i', 74, MI_VENC_DestroyDev_t)
#define MI_VENC_SET_SMART_VIDEO_CODING  _IOW('i', 75, MI_VENC_SetSmartVideoCoding_t)
#define MI_VENC_GET_SMART_VIDEO_CODING  _IOWR('i', 76, MI_VENC_GetSmartVideoCoding_t)
#define MI_VENC_GET_JPEG_ROI_CFG        _IOWR('i', 77, MI_VENC_GetJpeRoiCfg_t)
#define MI_VENC_SET_JPEG_ROI_CFG        _IOW('i', 78, MI_VENC_SetJpeRoiCfg_t)
#define MI_VENC_SET_FRAME_MAP_ATTR      _IOW('i', 79, MI_VENC_MapInfoAttr_t)
#define MI_VENC_GET_FRAME_MAP_ATTR      _IOWR('i', 80, MI_VENC_MapInfoAttr_t)
#define MI_VENC_GET_FRAME_MAP_INFO      _IOWR('i', 81, MI_VENC_GetMapInfo_t)
#define MI_VENC_RELEASE_FRAME_MAP_INFO  _IOW('i', 82, MI_VENC_ReleaseMapInfo_t)

#define VENC_MAX_DEV_NUM        2
#define VENC_MAX_CHN_NUM        64
#define VENC_MAX_RING_POOL_NUM  2
#define VENC_MAX_NALU_NUM       8
#define VENC_MAX_NALU_PARSE_LEN 1800
#define VENC_RETRY_CNT          200
#define VENC_GET_STREAM_RETRY   65536
#define VENC_WAIT_STEP_MS       100
#define VENC_DEFAULT_GRADIENT   0x1000

#define VENC_FLAG_FRAME_END       0x01
#define VENC_FLAG_SLICE_END       0x80
#define VENC_FLAG_MODTYPE(flags)  (((flags) >> 1) & 0x7)
#define VENC_FLAG_REFTYPE(flags)  (((flags) >> 4) & 0x7)

#define VENC_INTERNAL_DEV(VeDev) ((VeDev) >= MI_VENC_DEV_ID_JPEG_0 ? (VeDev)-MI_VENC_DEV_ID_JPEG_0 + 1 : (VeDev))

#define VENC_MIN(a, b) ((a) < (b) ? (a) : (b))
#define VENC_MAX(a, b) ((a) > (b) ? (a) : (b))

#define VENC_ERR(fmt, args...) CamOsPrintf(ASCII_COLOR_RED "ERR[%s %d]" fmt ASCII_COLOR_END, __FUNCTION__, __LINE__, ##args)
#define VENC_WRN(fmt, args...) CamOsPrintf(ASCII_COLOR_YELLOW "WRN[%s %d]" fmt ASCII_COLOR_END, __FUNCTION__, __LINE__, ##args)

#define MI_VENC_DEV_IS_VALID(VeDev) ((VeDev) == MI_VENC_DEV_ID_H264_H265_0 || (VeDev) == MI_VENC_DEV_ID_JPEG_0)

#define MI_VENC_CHECK_INTERNAL_DEV(s32InternalDevId)            \
    do                                                          \
    {                                                           \
        if ((MI_U32)(s32InternalDevId) >= VENC_MAX_DEV_NUM)     \
        {                                                       \
            VENC_ERR("dev%d is invalid\n", s32InternalDevId);   \
            return MI_ERR_VENC_INVALID_DEVID;                   \
        }                                                       \
    } while (0)

#define MI_VENC_CHECK_DEV(VeDev)                   \
    do                                             \
    {                                              \
        if (!MI_VENC_DEV_IS_VALID(VeDev))          \
        {                                          \
            VENC_ERR("dev%d is invalid\n", VeDev); \
            return MI_ERR_VENC_INVALID_DEVID;      \
        }                                          \
    } while (0)

#define MI_VENC_CHECK_CHN(VeChn)                 \
    do                                           \
    {                                            \
        if ((MI_U32)(VeChn) >= VENC_MAX_CHN_NUM) \
        {                                        \
            VENC_ERR("chn%u invalid\n", VeChn);  \
            return MI_ERR_VENC_INVALID_CHNID;    \
        }                                        \
    } while (0)

#define MI_VENC_CHECK_POINTER(ptr)           \
    do                                       \
    {                                        \
        if ((ptr) == NULL)                   \
        {                                    \
            VENC_ERR("%s null ptr\n", #ptr); \
            return MI_ERR_VENC_NULL_PTR;     \
        }                                    \
    } while (0)

#define MI_VENC_CHECK_PARAM(VeDev, VeChn, ptr)                                                      \
    do                                                                                              \
    {                                                                                               \
        if (!MI_VENC_DEV_IS_VALID(VeDev) || (MI_U32)(VeChn) >= VENC_MAX_CHN_NUM || (ptr) == NULL)   \
        {                                                                                           \
            VENC_ERR("dev%u chn%u %s invalid\n", VeDev, VeChn, #ptr);                               \
            return MI_ERR_VENC_ILLEGAL_PARAM;                                                       \
        }                                                                                           \
    } while (0)

#define MI_VENC_CHECK_PORT(PortId)                     \
    do                                                 \
    {                                                  \
        if ((PortId) != 0)                             \
        {                                              \
            VENC_ERR("port%u is invalid\n", PortId);  \
            return MI_ERR_VENC_ILLEGAL_PARAM;          \
        }                                              \
    } while (0)

MI_MODULE_DEFINE()

typedef enum
{
    E_MI_VENC_RING_POOL_STATE_IDLE,
    E_MI_VENC_RING_POOL_STATE_USING,
    E_MI_VENC_RING_POOL_STATE_RELEASED,
    E_MI_VENC_RING_POOL_STATE_MAX,
} MI_VENC_RingPoolState_e;

typedef struct
{
    MI_PHY                  PA;
    void *                  VA;
    MI_U32                  u32Size;
    MI_U8                   u8RingPoolIdx;
    MI_VENC_RingPoolState_e eState;
} _MI_VENC_RingPoolInfo_t;

typedef struct
{
    MI_BOOL bEnabelHistoStaticInfo;
    MI_U32  u32MaxCustMapSize;
    MI_PHY  phyAddr[VENC_CUST_MAP_NUM];
    void *  virAddr[VENC_CUST_MAP_NUM];
} _MI_VENC_CustomMapInfo_t;

typedef struct
{
    void *                 virAddrBase;
    MI_U32                 u32Size;
    MI_VENC_FrameMapInfo_t stLockInfo;
    MI_PHY                 aLockPhyAddr[E_MI_VENC_FRAME_MAPINFO_MAX];
} _MI_VENC_UsrFrmMapInfo_t;

typedef struct
{
    MI_BOOL                  bFdOpened;
    MI_U8                    u8RingPoolNum;
    MI_S32                   s32Fd;
    _MI_VENC_RingPoolInfo_t  stRingPoolInfo[VENC_MAX_RING_POOL_NUM];
    MI_U32                   u32ChnFrameSliceId;
    CamOsMutex_t             stCustomMapMutex;
    CamOsMutex_t             stFrmMapMutex;
    MI_U32                   u32UsrStreamGetCnt;
    MI_U32                   u32StreamPackCnt;
    _MI_VENC_CustomMapInfo_t astCustomMap;
    _MI_VENC_UsrFrmMapInfo_t stUsrFrmMapInfo;
} _MI_VENC_UsrChnInfo_t;

typedef struct
{
    _MI_VENC_UsrChnInfo_t *pastChnInfo[VENC_MAX_CHN_NUM];
    CamOsMutex_t           stChnMutex[VENC_MAX_CHN_NUM];
} _MI_VENC_UsrDevInfo_t;

typedef struct
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1TileSplit_t stTileSplit;
} MI_VENC_SetAv1TileSplit_t;

typedef struct
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1TileSplit_t stTileSplit;
} MI_VENC_GetAv1TileSplit_t;

typedef struct
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1Dblk_t stAv1Dblk;
} MI_VENC_SetAv1Dblk_t;

typedef struct
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1Dblk_t stAv1Dblk;
} MI_VENC_GetAv1Dblk_t;

typedef struct
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1Vui_t stAv1Vui;
} MI_VENC_SetAv1Vui_t;

typedef struct
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1Vui_t stAv1Vui;
} MI_VENC_GetAv1Vui_t;

static _MI_VENC_UsrDevInfo_t g_astUsrDevInfo[VENC_MAX_DEV_NUM];

static MI_S32 _MI_VENC_FlushCache(void *pVirAddr, MI_U32 u32Len)
{
    MI_U32  u32Mask   = CamOsGetCacheLineSize() - 1;
    MI_VIRT virtStart = (MI_VIRT)pVirAddr & ~(MI_VIRT)u32Mask;

    return MI_SYS_FlushInvCache((void *)virtStart, MI_CACHE_ALIGN(((MI_VIRT)pVirAddr & u32Mask) + u32Len));
}

static void _MI_VENC_FreeRingPoolInfo(_MI_VENC_UsrChnInfo_t *pstChnInfo, MI_U8 u8RingPoolIdx)
{
    MI_S32                   s32Idx;
    _MI_VENC_RingPoolInfo_t *pstRingPoolInfo;

    for (s32Idx = 0; s32Idx < pstChnInfo->u8RingPoolNum && s32Idx < u8RingPoolIdx; s32Idx++)
    {
        pstRingPoolInfo = &pstChnInfo->stRingPoolInfo[s32Idx];
        if (pstRingPoolInfo->eState == E_MI_VENC_RING_POOL_STATE_USING)
        {
            _MI_VENC_FlushCache(pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
            MI_SYS_Munmap(pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
            pstRingPoolInfo->eState = E_MI_VENC_RING_POOL_STATE_RELEASED;
        }
    }
}

static _MI_VENC_RingPoolInfo_t *_MI_VENC_GetRingPoolInfo(_MI_VENC_UsrChnInfo_t *pstChnInfo, MI_PHY PA)
{
    MI_S32                   s32Idx;
    _MI_VENC_RingPoolInfo_t *pstRingPoolInfo;

    for (s32Idx = 0; s32Idx < pstChnInfo->u8RingPoolNum; s32Idx++)
    {
        pstRingPoolInfo = &pstChnInfo->stRingPoolInfo[s32Idx];
        if (pstRingPoolInfo->eState == E_MI_VENC_RING_POOL_STATE_USING && PA && PA >= pstRingPoolInfo->PA
            && PA < pstRingPoolInfo->PA + pstRingPoolInfo->u32Size)
        {
            return pstRingPoolInfo;
        }
    }

    return NULL;
}

static MI_S32 _MI_VENC_GetRecord(MI_U32 s32InternalDevId, MI_U32 u32MaxMsToWait,
                                 MI_VENC_RingPoolGetHeadRecord_t *pstRingPoolRecord)
{
    MI_S32 s32Ret;
    MI_U32 u32RetryCnt = 0;

    MI_VENC_CHECK_INTERNAL_DEV(s32InternalDevId);
    MI_VENC_CHECK_DEV(pstRingPoolRecord->VeDev);
    MI_VENC_CHECK_CHN(pstRingPoolRecord->s32ChnId);

    while (1)
    {
        pstRingPoolRecord->u32MaxMsToWait = VENC_MIN(u32MaxMsToWait, VENC_WAIT_STEP_MS);
        s32Ret = MI_SYSCALL(MI_SOC_ID(pstRingPoolRecord->VeDev), MI_VENC_RING_POOL_GET_HEAD, pstRingPoolRecord);
        u32MaxMsToWait = VENC_MAX(u32MaxMsToWait, VENC_WAIT_STEP_MS) - VENC_WAIT_STEP_MS;
        if (s32Ret == MI_SUCCESS || u32MaxMsToWait == 0 || u32RetryCnt++ == VENC_GET_STREAM_RETRY)
        {
            return s32Ret;
        }

        CamOsMutexUnlock(&g_astUsrDevInfo[s32InternalDevId].stChnMutex[pstRingPoolRecord->s32ChnId]);
        CamOsUsSleep(1);
        if (u32RetryCnt % 100 == 0)
        {
            VENC_WRN("dev%u chn%u wait %ds-%ds\n", pstRingPoolRecord->VeDev, pstRingPoolRecord->s32ChnId,
                     u32RetryCnt * VENC_WAIT_STEP_MS / 1000, u32MaxMsToWait / 1000);
        }
        CamOsMutexLock(&g_astUsrDevInfo[s32InternalDevId].stChnMutex[pstRingPoolRecord->s32ChnId]);
        if (g_astUsrDevInfo[s32InternalDevId].pastChnInfo[pstRingPoolRecord->s32ChnId] == NULL)
        {
            VENC_WRN("dev%d chn%d alreay destroyed\n", pstRingPoolRecord->VeDev, pstRingPoolRecord->s32ChnId);
            return MI_ERR_VENC_UNEXIST;
        }
    }
}

__attribute__((constructor)) void MI_VENC_InitDevInfoInternal(void)
{
    int i;
    int j;

    memset(g_astUsrDevInfo, 0, sizeof(g_astUsrDevInfo));
    for (i = 0; i < VENC_MAX_DEV_NUM; i++)
    {
        for (j = 0; j < VENC_MAX_CHN_NUM; j++)
        {
            CamOsMutexInit(&g_astUsrDevInfo[i].stChnMutex[j]);
        }
    }
}

__attribute__((destructor)) void MI_VENC_DeInitDevInfoInternal(void)
{
    int i;
    int j;

    for (i = 0; i < VENC_MAX_DEV_NUM; i++)
    {
        for (j = 0; j < VENC_MAX_CHN_NUM; j++)
        {
            CamOsMutexDestroy(&g_astUsrDevInfo[i].stChnMutex[j]);
        }
    }
}

MI_S32 MI_VENC_CreateDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32              s32Ret;
    MI_VENC_CreateDev_t stCreateDev;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_POINTER(pstInitParam);

    memset(&stCreateDev, 0, sizeof(stCreateDev));
    stCreateDev.VeDev       = VeDev;
    stCreateDev.stInitParam = *pstInitParam;
    s32Ret                  = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_DEV, &stCreateDev);

    return s32Ret == MI_ERR_VENC_EXIST ? MI_SUCCESS : s32Ret;
}

static void _MI_VENC_ClosePollFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, _MI_VENC_UsrChnInfo_t *pstChnInfo)
{
    MI_VENC_PutPollData_t stPutPollData;

    if (pstChnInfo->bFdOpened != TRUE)
    {
        return;
    }

    memset(&stPutPollData, 0, sizeof(stPutPollData));
    stPutPollData.VeDev = VeDev;
    stPutPollData.VeChn = VeChn;
    if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_PUT_POLL_DATA, &stPutPollData) != MI_SUCCESS)
    {
        VENC_ERR("dev%u put poll err\n", VeDev);
    }
    close(pstChnInfo->s32Fd);
    pstChnInfo->bFdOpened = FALSE;
    pstChnInfo->s32Fd     = -1;
}

MI_S32 MI_VENC_DestroyDev(MI_VENC_DEV VeDev)
{
    MI_S32                 s32Ret;
    MI_S32                 i;
    MI_S32                 s32InternalDevId;
    MI_VENC_DestroyDev_t   stDestroyDev;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);

    s32InternalDevId   = VENC_INTERNAL_DEV(VeDev);
    stDestroyDev.VeDev = VeDev;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DESTROY_DEV, &stDestroyDev);
    if (s32Ret == MI_ERR_VENC_EXIST)
    {
        return MI_SUCCESS;
    }
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        CamOsMutexLock(&g_astUsrDevInfo[s32InternalDevId].stChnMutex[i]);
        pstChnInfo = g_astUsrDevInfo[s32InternalDevId].pastChnInfo[i];
        if (pstChnInfo)
        {
            _MI_VENC_ClosePollFd(VeDev, i, pstChnInfo);
            _MI_VENC_FreeRingPoolInfo(pstChnInfo, VENC_MAX_RING_POOL_NUM);
            memset(pstChnInfo->stRingPoolInfo, 0, sizeof(pstChnInfo->stRingPoolInfo));
            CamOsMemRelease(pstChnInfo);
            g_astUsrDevInfo[s32InternalDevId].pastChnInfo[i] = NULL;
        }
        CamOsMutexUnlock(&g_astUsrDevInfo[s32InternalDevId].stChnMutex[i]);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_GetFdInternal(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Fd;
    MI_VENC_GetPollData_t  stGetPollData;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not create\n", VeDev, VeChn);
        return -1;
    }
    if (pstChnInfo->bFdOpened == TRUE)
    {
        return pstChnInfo->s32Fd;
    }

    s32Fd = open("/dev/mi_poll", O_RDWR);
    if (s32Fd < 0)
    {
        return -1;
    }
    memset(&stGetPollData, 0, sizeof(stGetPollData));
    stGetPollData.VeDev = VeDev;
    stGetPollData.VeChn = VeChn;
    stGetPollData.s32Fd = s32Fd;
    if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_POLL_DATA, &stGetPollData) != MI_SUCCESS)
    {
        VENC_ERR("dev%u chn%u get poll err\n", VeDev, VeChn);
        close(s32Fd);
        return -1;
    }
    if (ioctl(s32Fd, 0, stGetPollData.pPrivateData))
    {
        VENC_ERR("dev%u chn%u ioctl err\n", VeDev, VeChn);
        close(s32Fd);
        return -1;
    }
    pstChnInfo->s32Fd     = s32Fd;
    pstChnInfo->bFdOpened = TRUE;

    return s32Fd;
}

static MI_S32 _MI_VENC_InitChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr, MI_BOOL bDup)
{
    MI_S32                 s32Ret;
    MI_S32                 s32Fd;
    MI_S32                 s32InternalDevId = VENC_INTERNAL_DEV(VeDev);
    MI_VENC_CreateChn_t    stCreateChn;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_INTERNAL_DEV(s32InternalDevId);
    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    CamOsMutexLock(&g_astUsrDevInfo[s32InternalDevId].stChnMutex[VeChn]);
    if (g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn])
    {
        s32Ret = MI_ERR_VENC_EXIST;
        goto EXIT;
    }

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    if (!bDup)
    {
        stCreateChn.VeDev  = VeDev;
        stCreateChn.VeChn  = VeChn;
        stCreateChn.stAttr = *pstAttr;
        s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_CHN, &stCreateChn);
    }
    else
    {
        stCreateChn.VeDev = VeDev;
        stCreateChn.VeChn = VeChn;
        s32Ret            = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DUP_CHN, &stCreateChn);
    }
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    pstChnInfo = CamOsMemAlloc(sizeof(*pstChnInfo));
    if (pstChnInfo == NULL)
    {
        VENC_ERR("dev%u chn%u alloc chn info err\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOMEM;
        goto EXIT;
    }
    memset(pstChnInfo, 0, sizeof(*pstChnInfo));
    g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn] = pstChnInfo;
    CamOsMutexInit(&pstChnInfo->stCustomMapMutex);
    CamOsMutexInit(&pstChnInfo->stFrmMapMutex);

    s32Fd = _MI_VENC_GetFdInternal(VeDev, VeChn);
    if (s32Fd < 0)
    {
        VENC_ERR("dev%u chn%u get fd%d err\n", VeDev, VeChn, s32Fd);
        CamOsMutexDestroy(&pstChnInfo->stFrmMapMutex);
        CamOsMutexDestroy(&pstChnInfo->stCustomMapMutex);
        CamOsMemRelease(pstChnInfo);
        g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn] = NULL;
        s32Ret                                               = MI_ERR_VENC_UNDEFINED;
    }

EXIT:
    CamOsMutexUnlock(&g_astUsrDevInfo[s32InternalDevId].stChnMutex[VeChn]);

    return s32Ret;
}

MI_S32 MI_VENC_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

    return _MI_VENC_InitChn(VeDev, VeChn, pstAttr, FALSE);
}

MI_S32 MI_VENC_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    return _MI_VENC_InitChn(VeDev, VeChn, NULL, TRUE);
}

static MI_S32 _MI_VENC_FreeCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MI_S32                    s32CustMapIdx;
    _MI_VENC_UsrChnInfo_t *   pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    _MI_VENC_CustomMapInfo_t *pstCustomMap;

    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    if (CamOsMutexLock(&pstChnInfo->stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    pstCustomMap = &pstChnInfo->astCustomMap;
    for (s32CustMapIdx = 0; s32CustMapIdx < VENC_CUST_MAP_NUM; s32CustMapIdx++)
    {
        if (pstCustomMap->virAddr[s32CustMapIdx])
        {
            s32Ret = MI_SYS_Munmap(pstCustomMap->virAddr[s32CustMapIdx], pstCustomMap->u32MaxCustMapSize);
            if (s32Ret != MI_SUCCESS)
            {
                break;
            }
        }
        pstCustomMap->virAddr[s32CustMapIdx] = NULL;
        pstCustomMap->phyAddr[s32CustMapIdx] = 0;
    }
    CamOsMutexUnlock(&pstChnInfo->stCustomMapMutex);

    return s32Ret;
}

static MI_S32 _MI_VENC_FreeFrameMapInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                    s32InternalDevId = VENC_INTERNAL_DEV(VeDev);
    _MI_VENC_UsrChnInfo_t *   pstChnInfo       = g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn];
    _MI_VENC_UsrFrmMapInfo_t *pstRecordMapInfo;

    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", s32InternalDevId, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsMutexLock(&pstChnInfo->stFrmMapMutex);
    pstRecordMapInfo = &pstChnInfo->stUsrFrmMapInfo;
    if (pstRecordMapInfo->virAddrBase)
    {
        MI_SYS_Munmap(pstRecordMapInfo->virAddrBase, pstRecordMapInfo->u32Size);
        pstRecordMapInfo->virAddrBase = NULL;
    }
    CamOsMutexUnlock(&pstChnInfo->stFrmMapMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VENC_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_U32                 cnt = 0;
    MI_S32                 s32InternalDevId;
    MI_VENC_DestoryChn_t   stDestroyChn;
    CamOsMutex_t *         pstChnMutex;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    s32InternalDevId = VENC_INTERNAL_DEV(VeDev);
    pstChnMutex      = &g_astUsrDevInfo[s32InternalDevId].stChnMutex[VeChn];
    _MI_VENC_FreeCustomMap(VeDev, VeChn);
    _MI_VENC_FreeFrameMapInfo(VeDev, VeChn);

    CamOsMutexLock(pstChnMutex);
    pstChnInfo = g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VeDev, VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_UNEXIST;
    }
    while (pstChnInfo->u32UsrStreamGetCnt)
    {
        CamOsMutexUnlock(pstChnMutex);
        CamOsMsSleepInterruptible(10);
        if (++cnt == VENC_RETRY_CNT)
        {
            VENC_ERR("Destroy Chn failed! user get stream %u without release\n", pstChnInfo->u32UsrStreamGetCnt);
            return MI_ERR_VENC_BUSY;
        }
        CamOsMutexLock(pstChnMutex);
    }

    _MI_VENC_FreeRingPoolInfo(pstChnInfo, VENC_MAX_RING_POOL_NUM);
    memset(pstChnInfo->stRingPoolInfo, 0, sizeof(pstChnInfo->stRingPoolInfo));
    _MI_VENC_ClosePollFd(VeDev, VeChn, pstChnInfo);

    memset(&stDestroyChn, 0, sizeof(stDestroyChn));
    stDestroyChn.VeDev = VeDev;
    stDestroyChn.VeChn = VeChn;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DESTROY_CHN, &stDestroyChn);
    if (s32Ret == MI_ERR_VENC_EXIST)
    {
        s32Ret = MI_SUCCESS;
    }
    if (s32Ret == MI_ERR_VENC_BUSY || s32Ret == MI_ERR_VENC_NOTREADY || s32Ret == MI_ERR_VENC_CHN_NOT_STOPPED)
    {
        CamOsMutexUnlock(pstChnMutex);
        return s32Ret;
    }
    CamOsMutexDestroy(&pstChnInfo->stFrmMapMutex);
    CamOsMutexDestroy(&pstChnInfo->stCustomMapMutex);
    CamOsMemRelease(pstChnInfo);
    g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn] = NULL;
    CamOsMutexUnlock(pstChnMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_ResetChn_t stResetChn;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stResetChn, 0, sizeof(stResetChn));
    stResetChn.VeDev = VeDev;
    stResetChn.VeChn = VeChn;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RESET_CHN, &stResetChn);
}

MI_S32 MI_VENC_SetOutputPortParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 PortId,
                                  MI_VENC_OutPortParam_t *pstOutPortParam)
{
    MI_VENC_IOCTL_OutputPortParam_t stSetOutputPortParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstOutPortParam);
    MI_VENC_CHECK_PORT(PortId);

    memset(&stSetOutputPortParam, 0, sizeof(stSetOutputPortParam));
    stSetOutputPortParam.stDevChnPortId.VeDev  = VeDev;
    stSetOutputPortParam.stDevChnPortId.VeChn  = VeChn;
    stSetOutputPortParam.stDevChnPortId.PortId = PortId;
    stSetOutputPortParam.stOutPortParam        = *pstOutPortParam;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_OUTPUT_PORT_PARAM, &stSetOutputPortParam);
}

MI_S32 MI_VENC_GetOutputPortParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 PortId,
                                  MI_VENC_OutPortParam_t *pstOutPortParam)
{
    MI_S32                          s32Ret;
    MI_VENC_IOCTL_OutputPortParam_t stGetOutputPortParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstOutPortParam);
    MI_VENC_CHECK_PORT(PortId);

    memset(&stGetOutputPortParam, 0, sizeof(stGetOutputPortParam));
    stGetOutputPortParam.stDevChnPortId.VeDev  = VeDev;
    stGetOutputPortParam.stDevChnPortId.VeChn  = VeChn;
    stGetOutputPortParam.stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_OUTPUT_PORT_PARAM, &stGetOutputPortParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstOutPortParam = stGetOutputPortParam.stOutPortParam;
    }

    return s32Ret;
}

MI_S32 MI_VENC_EnableOutputPort(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 PortId)
{
    MI_VENC_IOCTL_DevChnPortId_t stDevChnPortId;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);
    MI_VENC_CHECK_PORT(PortId);

    memset(&stDevChnPortId, 0, sizeof(stDevChnPortId));
    stDevChnPortId.VeDev  = VeDev;
    stDevChnPortId.VeChn  = VeChn;
    stDevChnPortId.PortId = PortId;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_ENABLE_OUTPUT_PORT, &stDevChnPortId);
}

MI_S32 MI_VENC_DisableOutputPort(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 PortId)
{
    MI_VENC_IOCTL_DevChnPortId_t stDevChnPortId;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);
    MI_VENC_CHECK_PORT(PortId);

    memset(&stDevChnPortId, 0, sizeof(stDevChnPortId));
    stDevChnPortId.VeDev  = VeDev;
    stDevChnPortId.VeChn  = VeChn;
    stDevChnPortId.PortId = PortId;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DISABLE_OUTPUT_PORT, &stDevChnPortId);
}

MI_S32 MI_VENC_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_StartRecvPic_t stStartRecvPic;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stStartRecvPic, 0, sizeof(stStartRecvPic));
    stStartRecvPic.VeDev = VeDev;
    stStartRecvPic.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_START_RECV_PIC, &stStartRecvPic);

    return s32Ret;
}

MI_S32 MI_VENC_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_StartRecvPicEx_t stStartRecvPicEx;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRecvParam);

    memset(&stStartRecvPicEx, 0, sizeof(stStartRecvPicEx));
    stStartRecvPicEx.VeDev = VeDev;
    stStartRecvPicEx.VeChn = VeChn;
    stStartRecvPicEx.stRecvParam = *pstRecvParam;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_START_RECV_PIC_EX, &stStartRecvPicEx);

    return s32Ret;
}

MI_S32 MI_VENC_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 cnt = 0;
    MI_VENC_StopRecvPic_t stStopRecvPic;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stStopRecvPic, 0, sizeof(stStopRecvPic));
    stStopRecvPic.VeDev = VeDev;
    stStopRecvPic.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
    while (s32Ret == MI_ERR_VENC_BUSY && cnt < VENC_RETRY_CNT)
    {
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
        CamOsMsSleepInterruptible(10);
        cnt++;
    }
    if (s32Ret == MI_ERR_VENC_BUSY)
    {
        VENC_WRN("Dev%u Chn%d stop failed, state 0x%x\n", VeDev, VeChn, stStopRecvPic.u32BuffState);
    }

    return s32Ret;
}

MI_S32 MI_VENC_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32                 s32Ret;
    MI_VENC_Query_t        stQuery;
    CamOsMutex_t *         pstChnMutex;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStat);

    pstChnMutex = &g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].stChnMutex[VeChn];
    CamOsMutexLock(pstChnMutex);
    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VeDev, VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_UNEXIST;
    }

    memset(&stQuery, 0, sizeof(stQuery));
    stQuery.VeDev = VeDev;
    stQuery.VeChn = VeChn;
    s32Ret        = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        *pstStat                     = stQuery.stStat;
        pstChnInfo->u32StreamPackCnt = stQuery.stStat.u32CurPacks;
    }
    CamOsMutexUnlock(pstChnMutex);

    return s32Ret;
}

MI_S32 MI_VENC_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetChnAttr_t stSetChnAttr;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

    memset(&stSetChnAttr, 0, sizeof(stSetChnAttr));
    stSetChnAttr.VeDev = VeDev;
    stSetChnAttr.VeChn = VeChn;
    stSetChnAttr.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_CHN_ATTR, &stSetChnAttr);

    return s32Ret;
}

MI_S32 MI_VENC_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetChnAttr_t stGetChnAttr;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

    memset(&stGetChnAttr, 0, sizeof(stGetChnAttr));
    stGetChnAttr.VeDev = VeDev;
    stGetChnAttr.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_CHN_ATTR, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        *pstAttr = stGetChnAttr.stAttr;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_ParseNalu(MI_VENC_ModType_e eModType, MI_VENC_Stream_t *pstStream, MI_U8 *pData)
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
                VENC_ERR("seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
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
                pstStream->pstPack[0].stDataType.eH265EType = (MI_VENC_H265eNaluType_e)u8NaluType;
                pstStream->pstPack[0].asackInfo[u32Idx].u32PackLength = pstStream->pstPack[0].u32Len - i;
            }

            pstStream->pstPack[0].asackInfo[u32Idx].stPackType.eH265EType = (MI_VENC_H265eNaluType_e)u8NaluType;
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
                VENC_ERR("seq:%d, too much NALU in one frame\n", pstStream->u32Seq);
                break;
            }
        }
        pstStream->pstPack[0].u32DataNum = u32Idx;
    }

    return s32Ret;
}

static _MI_VENC_RingPoolInfo_t *_MI_VENC_InitRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn,
                                                      _MI_VENC_UsrChnInfo_t *pstChnInfo)
{
    MI_S32                    s32Ret;
    MI_S32                    s32Idx;
    MI_VENC_RingPoolGetInfo_t stRingPoolGetInfo;
    _MI_VENC_RingPoolInfo_t * pstRingPoolInfo;

    for (s32Idx = 0; s32Idx < VENC_MAX_RING_POOL_NUM; s32Idx++)
    {
        if (pstChnInfo->stRingPoolInfo[s32Idx].eState == E_MI_VENC_RING_POOL_STATE_IDLE)
        {
            break;
        }
    }
    if (s32Idx == VENC_MAX_RING_POOL_NUM)
    {
        VENC_WRN("VeDev:%d VeChn:%d init Ring pool fail\n", VeDev, VeChn);
        return NULL;
    }

    pstChnInfo->u8RingPoolNum = s32Idx + 1;
    pstRingPoolInfo           = &pstChnInfo->stRingPoolInfo[s32Idx];
    if (pstRingPoolInfo->VA)
    {
        VENC_WRN("VeDev:%d VeChn:%d not release PA:0x%llx VA:%p size:%d\n", VeDev, VeChn, pstRingPoolInfo->PA,
                 pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
    }

    memset(&stRingPoolGetInfo, 0, sizeof(stRingPoolGetInfo));
    stRingPoolGetInfo.VeDev    = VeDev;
    stRingPoolGetInfo.s32ChnId = VeChn;
    s32Ret                     = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_GET_INFO, &stRingPoolGetInfo);
    if (s32Ret != MI_SUCCESS)
    {
        return NULL;
    }
    pstRingPoolInfo->u8RingPoolIdx = s32Idx;
    pstRingPoolInfo->PA            = stRingPoolGetInfo.PA;
    pstRingPoolInfo->u32Size       = stRingPoolGetInfo.u32Length;
    s32Ret = MI_SYS_Mmap(stRingPoolGetInfo.PA, stRingPoolGetInfo.u32Length, &pstRingPoolInfo->VA, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        VENC_ERR("VeChn:%d Map VA:%p size:%d\n", VeChn, pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
        return NULL;
    }
    _MI_VENC_FlushCache(pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
    pstRingPoolInfo->eState = E_MI_VENC_RING_POOL_STATE_USING;

    return pstRingPoolInfo;
}

static void _MI_VENC_FillPack(MI_VENC_Pack_t *pstPack, MI_VENC_RingPoolGetHeadRecord_t *pstRecord)
{
    pstPack->u8FrameQP           = pstRecord->u8PicQP;
    pstPack->s32PocNum           = pstRecord->s32PocNum;
    pstPack->u32Gradient         = pstRecord->u32Gradient;
    pstPack->stMdInfo            = pstRecord->stMdInfo;
    pstPack->u8MdInfoSadRangeNum = pstRecord->u8MdInfoSadRangeNum;
    pstPack->u32Mse              = pstRecord->u32Mse;
    pstPack->u64PTS              = pstRecord->u64Pts;
}

MI_S32 MI_VENC_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32                              s32Ret;
    MI_U32                              i;
    MI_U32                              u32PackCnt = 0;
    MI_U32                              u32RefType;
    MI_S32                              s32InternalDevId;
    MI_VENC_ModType_e                   eModType;
    MI_VENC_GetStream_t                 stGetStream;
    MI_VENC_ReleaseStream_t             stReleaseStream;
    MI_VENC_RingPoolGetHeadRecord_t     stRingPoolRecord;
    MI_VENC_RingPoolReleaseHeadRecord_t stRingPoolReleaseRecord;
    MI_VENC_Pack_t *                    pstPack;
    CamOsMutex_t *                      pstChnMutex;
    _MI_VENC_UsrChnInfo_t *             pstChnInfo;
    _MI_VENC_RingPoolInfo_t *           pstRingPoolInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStream);

    if (s32MilliSec < -1)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstStream->pstPack == NULL || pstStream->u32PackCount == 0)
    {
        pstStream->u32Seq = __LINE__;
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    memset(&stGetStream, 0, sizeof(stGetStream));
    stGetStream.VeDev = VeDev;
    stGetStream.VeChn = VeChn;
    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;
    memset(&stRingPoolReleaseRecord, 0, sizeof(stRingPoolReleaseRecord));
    memset(&stRingPoolRecord, 0, sizeof(stRingPoolRecord));
    stRingPoolRecord.VeDev    = VeDev;
    stRingPoolRecord.s32ChnId = VeChn;

    s32InternalDevId = VENC_INTERNAL_DEV(VeDev);
    pstChnMutex      = &g_astUsrDevInfo[s32InternalDevId].stChnMutex[VeChn];
    CamOsMutexLock(pstChnMutex);
    pstChnInfo = g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VeDev, VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstStream->u32PackCount != pstChnInfo->u32StreamPackCnt)
    {
        VENC_WRN("dev%d chn%d u32PackCount(%u) mismatch last get from MI_VENC_Query(%u)\n", VeDev, VeChn,
                 pstStream->u32PackCount, pstChnInfo->u32StreamPackCnt);
    }

    do
    {
        s32Ret     = _MI_VENC_GetRecord(s32InternalDevId, s32MilliSec, &stRingPoolRecord);
        pstChnInfo = g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn];
        if (pstChnInfo == NULL)
        {
            CamOsMutexUnlock(pstChnMutex);
            return s32Ret;
        }
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DROP;
        }

        pstRingPoolInfo = _MI_VENC_GetRingPoolInfo(pstChnInfo, stRingPoolRecord.PA);
        if (pstRingPoolInfo == NULL)
        {
            pstRingPoolInfo = _MI_VENC_InitRingPool(VeDev, VeChn, pstChnInfo);
            if (pstRingPoolInfo == NULL)
            {
                pstStream->u32Seq = __LINE__;
                CamOsMutexUnlock(pstChnMutex);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (stRingPoolRecord.PA == 0)
            {
                DBG_INFO("dev%u chn%u stream record drop\n", VeDev, VeChn);
                CamOsMutexUnlock(pstChnMutex);
                return MI_ERR_VENC_BUF_EMPTY;
            }
        }
        if (stRingPoolRecord.PA - pstRingPoolInfo->PA > pstRingPoolInfo->u32Size)
        {
            VENC_WRN("dev%u chn%u 0x%llx - 0x%llx > size 0x%x\n", VeDev, VeChn, stRingPoolRecord.PA,
                     pstRingPoolInfo->PA, pstRingPoolInfo->u32Size);
            CamOsMutexUnlock(pstChnMutex);
            return MI_ERR_VENC_BADADDR;
        }

        pstPack          = &pstStream->pstPack[u32PackCnt];
        pstPack->phyAddr = stRingPoolRecord.PA;
        pstPack->pu8Addr = (MI_U8 *)pstRingPoolInfo->VA + (MI_VIRT)(stRingPoolRecord.PA - pstRingPoolInfo->PA);
        _MI_VENC_FlushCache(pstPack->pu8Addr, stRingPoolRecord.u32Length);
        pstPack->u32Len     = stRingPoolRecord.u32Length;
        pstPack->u32Offset  = 0;
        pstPack->u32DataNum = 0;
        pstStream->hMiSys   = (MI_VIRT)pstPack->pu8Addr;
        pstStream->u32Seq   = stRingPoolRecord.u64SeqNum;
        eModType            = VENC_FLAG_MODTYPE(stRingPoolRecord.u64ExtFlags);
        if (stRingPoolRecord.u64ExtFlags & VENC_FLAG_FRAME_END)
        {
            pstPack->bFrameEnd               = TRUE;
            pstPack->asackInfo[0].u32SliceId = pstChnInfo->u32ChnFrameSliceId + 1;
            pstChnInfo->u32ChnFrameSliceId   = 0;
            u32RefType                       = VENC_FLAG_REFTYPE(stRingPoolRecord.u64ExtFlags);
            if (eModType == E_MI_VENC_MODTYPE_H264E)
            {
                stGetStream.stStream.stH264Info.u32PSkipMbNum = stRingPoolRecord.u32SkipCount;
                stGetStream.stStream.stH264Info.eRefType      = u32RefType;
            }
            else if (eModType == E_MI_VENC_MODTYPE_H265E)
            {
                stGetStream.stStream.stH265Info.u32PSkipCuNum = stRingPoolRecord.u32SkipCount;
                stGetStream.stStream.stH265Info.eRefType      = u32RefType;
            }
            else if (eModType == E_MI_VENC_MODTYPE_AV1)
            {
                stGetStream.stStream.stAv1Info.eRefType = u32RefType;
            }
            for (i = 0; i <= u32PackCnt; i++)
            {
                _MI_VENC_FillPack(&pstStream->pstPack[i], &stRingPoolRecord);
            }
        }
        else if (stRingPoolRecord.u64ExtFlags & VENC_FLAG_SLICE_END)
        {
            pstPack->bFrameEnd               = FALSE;
            pstPack->asackInfo[0].u32SliceId = ++pstChnInfo->u32ChnFrameSliceId;
            for (i = 0; i <= u32PackCnt; i++)
            {
                pstStream->pstPack[i].u64PTS = stRingPoolRecord.u64Pts;
            }
        }
        else
        {
            pstPack->bFrameEnd               = FALSE;
            pstPack->asackInfo[0].u32SliceId = pstChnInfo->u32ChnFrameSliceId;
            pstPack->u8MdInfoSadRangeNum     = 0;
            pstPack->u32Mse                  = 0;
            pstPack->u32Gradient             = VENC_DEFAULT_GRADIENT;
        }
        if (eModType == E_MI_VENC_MODTYPE_JPEGE)
        {
            pstPack->u8FrameQP               = stRingPoolRecord.u8PicQP;
            pstStream->stJpegInfo.u32Qfactor = stRingPoolRecord.u8PicQP;
        }
        stGetStream.stStream.u32PackCount += stRingPoolRecord.u32Length;
        u32PackCnt++;
    } while (!pstPack->bFrameEnd && u32PackCnt < pstStream->u32PackCount);

    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_STREAM, &stGetStream);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT_DROP;
    }
    s32Ret = _MI_VENC_ParseNalu(eModType, pstStream, pstStream->pstPack[0].pu8Addr);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT_DROP;
    }

    switch (eModType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstStream->stH264Info = stGetStream.stStream.stH264Info;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstStream->stH265Info = stGetStream.stStream.stH265Info;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstStream->stJpegInfo = stGetStream.stStream.stJpegInfo;
            break;
        case E_MI_VENC_MODTYPE_AV1:
            pstStream->stAv1Info = stGetStream.stStream.stAv1Info;
            break;
        default:
            break;
    }
    pstChnInfo->u32StreamPackCnt = 0;
    pstChnInfo->u32UsrStreamGetCnt++;
    CamOsMutexUnlock(pstChnMutex);

    return MI_SUCCESS;

EXIT_DROP:
    stRingPoolReleaseRecord.VeDev    = VeDev;
    stRingPoolReleaseRecord.s32ChnId = VeChn;
    for (i = 0; i < u32PackCnt; i++)
    {
        stRingPoolReleaseRecord.u64PA     = pstStream->pstPack[i].phyAddr;
        stRingPoolReleaseRecord.u32Length = pstStream->pstPack[i].u32Len;
        if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD, &stRingPoolReleaseRecord) != MI_SUCCESS)
        {
            VENC_ERR("dev%u chn%u release frame err\n", VeDev, VeChn);
        }
    }
    if (u32PackCnt)
    {
        pstStream->hMiSys = 0;
        if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream) != MI_SUCCESS)
        {
            VENC_ERR("dev%u chn%u release stream err\n", VeDev, VeChn);
        }
    }
    pstChnInfo->u32StreamPackCnt = 0;
    CamOsMutexUnlock(pstChnMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32                              s32Ret;
    MI_U32                              i;
    MI_S32                              s32InternalDevId = VENC_INTERNAL_DEV(VeDev);
    MI_VENC_ReleaseStream_t             stReleaseStream;
    MI_VENC_RingPoolReleaseHeadRecord_t stRingPoolReleaseRecord;
    CamOsMutex_t *                      pstChnMutex;
    _MI_VENC_UsrChnInfo_t *             pstChnInfo;
    _MI_VENC_RingPoolInfo_t *           pstRingPoolInfo;

    MI_VENC_CHECK_INTERNAL_DEV(s32InternalDevId);
    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStream);

    if (!pstStream->hMiSys)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;

    pstChnMutex = &g_astUsrDevInfo[s32InternalDevId].stChnMutex[VeChn];
    CamOsMutexLock(pstChnMutex);
    pstChnInfo = g_astUsrDevInfo[s32InternalDevId].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not create\n", VeDev, VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_UNEXIST;
    }
    for (i = 0; i < pstChnInfo->u8RingPoolNum; i++)
    {
        if (pstChnInfo->stRingPoolInfo[i].eState == E_MI_VENC_RING_POOL_STATE_USING)
        {
            break;
        }
    }
    if (i == VENC_MAX_RING_POOL_NUM)
    {
        pstStream->u32Seq = __LINE__;
        CamOsMutexUnlock(pstChnMutex);
        return MI_SUCCESS;
    }
    if (pstStream->pstPack == NULL)
    {
        VENC_ERR("chn%u pstPack is null\n", VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstStream->u32PackCount == 0)
    {
        VENC_ERR("chn%u pack count is zero\n", VeChn);
    }

    memset(&stRingPoolReleaseRecord, 0, sizeof(stRingPoolReleaseRecord));
    stRingPoolReleaseRecord.VeDev    = VeDev;
    stRingPoolReleaseRecord.s32ChnId = VeChn;
    for (i = 0; i < pstStream->u32PackCount; i++)
    {
        if (pstStream->pstPack[i].pu8Addr)
        {
            _MI_VENC_FlushCache(pstStream->pstPack[i].pu8Addr, pstStream->pstPack[i].u32Len);
        }
        else
        {
            VENC_WRN("pstPack[%d] has reset zero\n", i);
        }
        if (pstChnInfo->u8RingPoolNum > 1)
        {
            pstRingPoolInfo = _MI_VENC_GetRingPoolInfo(pstChnInfo, pstStream->pstPack[i].phyAddr);
            if (pstRingPoolInfo && pstRingPoolInfo->u8RingPoolIdx == VENC_MAX_RING_POOL_NUM - 1)
            {
                _MI_VENC_FreeRingPoolInfo(pstChnInfo, pstRingPoolInfo->u8RingPoolIdx);
                stRingPoolReleaseRecord.bPreLoadPoolIdle = TRUE;
            }
        }
        stRingPoolReleaseRecord.u64PA     = pstStream->pstPack[i].phyAddr;
        stRingPoolReleaseRecord.u32Length = pstStream->pstPack[i].u32Len;
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD, &stRingPoolReleaseRecord);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(pstChnMutex);
            return s32Ret;
        }
        if (pstStream->pstPack[i].bFrameEnd)
        {
            break;
        }
    }

    pstStream->hMiSys = 0;
    s32Ret            = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnInfo->u32UsrStreamGetCnt--;
    }
    CamOsMutexUnlock(pstChnMutex);

    return s32Ret;
}

MI_S32 MI_VENC_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32                   s32Ret;
    MI_PHY                   phyData = 0;
    MI_U8 *                  pData   = NULL;
    MI_SYS_RunEnv_e          eRunEnv;
    MI_VENC_InsertUserData_t stInsertUserData;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
    {
        return MI_ERR_VENC_UNDEFINED;
    }
    MI_VENC_CHECK_PARAM(VeDev, VeChn, pu8Data);

    memset(&stInsertUserData, 0, sizeof(stInsertUserData));
    stInsertUserData.VeDev  = VeDev;
    stInsertUserData.VeChn  = VeChn;
    stInsertUserData.u32Len = u32Len;
    if (eRunEnv >= E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
    {
        stInsertUserData.u8Data = pu8Data;
        return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);
    }

    if (MI_SYS_MMA_Alloc(MI_SOC_ID(VeDev), NULL, u32Len, &phyData) != MI_SUCCESS)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (MI_SYS_Mmap(phyData, u32Len, (void **)&pData, TRUE) != MI_SUCCESS || phyData == 0)
    {
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    memcpy(pData, pu8Data, u32Len);
    if (_MI_VENC_FlushCache(pData, u32Len) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        stInsertUserData.u8Data = (MI_U8 *)(MI_VIRT)phyData;
        s32Ret                  = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);
    }
    MI_SYS_Munmap(pData, u32Len);

EXIT:
    MI_SYS_MMA_Free(MI_SOC_ID(VeDev), phyData);

    return s32Ret;
}

MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetMaxStreamCnt_t stSetMaxStreamCnt;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stSetMaxStreamCnt, 0, sizeof(stSetMaxStreamCnt));
    stSetMaxStreamCnt.VeDev = VeDev;
    stSetMaxStreamCnt.VeChn = VeChn;
    stSetMaxStreamCnt.u32MaxStrmCnt = u32MaxStrmCnt;

    if (u32MaxStrmCnt == 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_MAX_STREAM_CNT, &stSetMaxStreamCnt);

    return s32Ret;
}

MI_S32 MI_VENC_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetMaxStreamCnt_t stGetMaxStreamCnt;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pu32MaxStrmCnt);

    memset(&stGetMaxStreamCnt, 0, sizeof(stGetMaxStreamCnt));
    stGetMaxStreamCnt.VeDev = VeDev;
    stGetMaxStreamCnt.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_MAX_STREAM_CNT, &stGetMaxStreamCnt);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32MaxStrmCnt = stGetMaxStreamCnt.u32MaxStrmCnt;
    }

    return s32Ret;
}

MI_S32 MI_VENC_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
    MI_S32               s32Ret;
    MI_VENC_RequestIdr_t stRequestIdr;
    CamOsMutex_t *       pstChnMutex;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnMutex = &g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].stChnMutex[VeChn];
    CamOsMutexLock(pstChnMutex);
    if (g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn] == NULL)
    {
        VENC_WRN("dev%d chn%d not create\n", VeDev, VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_UNEXIST;
    }

    memset(&stRequestIdr, 0, sizeof(stRequestIdr));
    stRequestIdr.VeDev    = VeDev;
    stRequestIdr.VeChn    = VeChn;
    stRequestIdr.bInstant = bInstant;
    s32Ret                = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_REQUEST_IDR, &stRequestIdr);
    CamOsMutexUnlock(pstChnMutex);

    return s32Ret;
}

MI_S32 MI_VENC_GetFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32        s32Fd;
    CamOsMutex_t *pstChnMutex;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnMutex = &g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].stChnMutex[VeChn];
    CamOsMutexLock(pstChnMutex);
    s32Fd = _MI_VENC_GetFdInternal(VeDev, VeChn);
    CamOsMutexUnlock(pstChnMutex);

    return s32Fd;
}

MI_S32 MI_VENC_CloseFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    return MI_SUCCESS;
}

MI_S32 MI_VENC_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRoiCfg_t stSetRoiCfg;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstVencRoiCfg);

    memset(&stSetRoiCfg, 0, sizeof(stSetRoiCfg));
    stSetRoiCfg.VeDev = VeDev;
    stSetRoiCfg.VeChn = VeChn;
    stSetRoiCfg.stVencRoiCfg = *pstVencRoiCfg;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_ROI_CFG, &stSetRoiCfg);

    return s32Ret;
}

MI_S32 MI_VENC_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRoiCfg_t stGetRoiCfg;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstVencRoiCfg);

    memset(&stGetRoiCfg, 0, sizeof(stGetRoiCfg));
    stGetRoiCfg.VeDev = VeDev;
    stGetRoiCfg.VeChn = VeChn;
    stGetRoiCfg.u32Index = u32Index;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_ROI_CFG, &stGetRoiCfg);
    if (s32Ret == MI_SUCCESS)
    {
        *pstVencRoiCfg = stGetRoiCfg.stVencRoiCfg;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetJpegRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_JpegRoiCfg_t *pstJpegRoiCfg)
{
    MI_VENC_SetJpeRoiCfg_t stSet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstJpegRoiCfg);

    memset(&stSet, 0, sizeof(stSet));
    stSet.VeDev = VeDev;
    stSet.VeChn = VeChn;
    stSet.stVencRoiCfg = *pstJpegRoiCfg;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_JPEG_ROI_CFG, &stSet);
}

MI_S32 MI_VENC_GetJpegRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_JpegRoiCfg_t *pstJpegRoiCfg)
{
    MI_S32 s32Ret;
    MI_VENC_GetJpeRoiCfg_t stGet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstJpegRoiCfg);

    memset(&stGet, 0, sizeof(stGet));
    stGet.VeDev = VeDev;
    stGet.VeChn = VeChn;
    stGet.u32Index = u32Index;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_JPEG_ROI_CFG, &stGet);
    if (s32Ret == MI_SUCCESS)
    {
        *pstJpegRoiCfg = stGet.stVencRoiCfg;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRoiBgFrameRate_t stSetRoiBgFrameRate;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRoiBgFrmRate);

    memset(&stSetRoiBgFrameRate, 0, sizeof(stSetRoiBgFrameRate));
    stSetRoiBgFrameRate.VeDev = VeDev;
    stSetRoiBgFrameRate.VeChn = VeChn;
    stSetRoiBgFrameRate.pstRoiBgFrmRate = *pstRoiBgFrmRate;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_ROI_BG_FRAME_RATE, &stSetRoiBgFrameRate);

    return s32Ret;
}

MI_S32 MI_VENC_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRoiBgFrameRate_t stGetRoiBgFrameRate;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRoiBgFrmRate);

    memset(&stGetRoiBgFrameRate, 0, sizeof(stGetRoiBgFrameRate));
    stGetRoiBgFrameRate.VeDev = VeDev;
    stGetRoiBgFrameRate.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_ROI_BG_FRAME_RATE, &stGetRoiBgFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        *pstRoiBgFrmRate = stGetRoiBgFrameRate.stRoiBgFrmRate;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264SliceSplit_t stSetH264SliceSplit;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSliceSplit);

    memset(&stSetH264SliceSplit, 0, sizeof(stSetH264SliceSplit));
    stSetH264SliceSplit.VeDev = VeDev;
    stSetH264SliceSplit.VeChn = VeChn;
    stSetH264SliceSplit.stSliceSplit = *pstSliceSplit;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H264_SLICE_SPLIT, &stSetH264SliceSplit);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264SliceSplit_t stGetH264SliceSplit;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSliceSplit);

    memset(&stGetH264SliceSplit, 0, sizeof(stGetH264SliceSplit));
    stGetH264SliceSplit.VeDev = VeDev;
    stGetH264SliceSplit.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H264_SLICE_SPLIT, &stGetH264SliceSplit);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSliceSplit = stGetH264SliceSplit.stSliceSplit;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Trans_t stSetH264Trans;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Trans);

    if (pstH264Trans->u32InterTransMode != 0 || pstH264Trans->u32IntraTransMode != 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    memset(&stSetH264Trans, 0, sizeof(stSetH264Trans));
    stSetH264Trans.VeDev = VeDev;
    stSetH264Trans.VeChn = VeChn;
    stSetH264Trans.stH264Trans = *pstH264Trans;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H264_TRANS, &stSetH264Trans);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Trans_t stGetH264Trans;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Trans);

    memset(&stGetH264Trans, 0, sizeof(stGetH264Trans));
    stGetH264Trans.VeDev = VeDev;
    stGetH264Trans.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H264_TRANS, &stGetH264Trans);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264Trans = stGetH264Trans.stH264Trans;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Dblk_t stSetH264Dblk;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Dblk);

    memset(&stSetH264Dblk, 0, sizeof(stSetH264Dblk));
    stSetH264Dblk.VeDev = VeDev;
    stSetH264Dblk.VeChn = VeChn;
    stSetH264Dblk.stH264Dblk = *pstH264Dblk;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H264_DBLK, &stSetH264Dblk);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Dblk_t stGetH264Dblk;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Dblk);

    memset(&stGetH264Dblk, 0, sizeof(stGetH264Dblk));
    stGetH264Dblk.VeDev = VeDev;
    stGetH264Dblk.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H264_DBLK, &stGetH264Dblk);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264Dblk = stGetH264Dblk.stH264Dblk;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Vui_t stSetH264Vui;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Vui);

    memset(&stSetH264Vui, 0, sizeof(stSetH264Vui));
    stSetH264Vui.VeDev = VeDev;
    stSetH264Vui.VeChn = VeChn;
    stSetH264Vui.stH264Vui = *pstH264Vui;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H264_VUI, &stSetH264Vui);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Vui_t stGetH264Vui;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Vui);

    memset(&stGetH264Vui, 0, sizeof(stGetH264Vui));
    stGetH264Vui.VeDev = VeDev;
    stGetH264Vui.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H264_VUI, &stGetH264Vui);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264Vui = stGetH264Vui.stH264Vui;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265SliceSplit_t stSetH265SliceSplit;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSliceSplit);

    memset(&stSetH265SliceSplit, 0, sizeof(stSetH265SliceSplit));
    stSetH265SliceSplit.VeDev = VeDev;
    stSetH265SliceSplit.VeChn = VeChn;
    stSetH265SliceSplit.stSliceSplit = *pstSliceSplit;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H265_SLICE_SPLIT, &stSetH265SliceSplit);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265SliceSplit_t stGetH265SliceSplit;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSliceSplit);

    memset(&stGetH265SliceSplit, 0, sizeof(stGetH265SliceSplit));
    stGetH265SliceSplit.VeDev = VeDev;
    stGetH265SliceSplit.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H265_SLICE_SPLIT, &stGetH265SliceSplit);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSliceSplit = stGetH265SliceSplit.stSliceSplit;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265Trans_t stSetH265Trans;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH265Trans);

    if (pstH265Trans->u32InterTransMode != 0 || pstH265Trans->u32IntraTransMode != 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    memset(&stSetH265Trans, 0, sizeof(stSetH265Trans));
    stSetH265Trans.VeDev = VeDev;
    stSetH265Trans.VeChn = VeChn;
    stSetH265Trans.stH265Trans = *pstH265Trans;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H265_TRANS, &stSetH265Trans);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265Trans_t stGetH265Trans;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH265Trans);

    memset(&stGetH265Trans, 0, sizeof(stGetH265Trans));
    stGetH265Trans.VeDev = VeDev;
    stGetH265Trans.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H265_TRANS, &stGetH265Trans);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265Trans = stGetH265Trans.stH265Trans;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265Dblk_t stSetH265Dblk;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH265Dblk);

    memset(&stSetH265Dblk, 0, sizeof(stSetH265Dblk));
    stSetH265Dblk.VeDev = VeDev;
    stSetH265Dblk.VeChn = VeChn;
    stSetH265Dblk.stH265Dblk = *pstH265Dblk;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H265_DBLK, &stSetH265Dblk);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265Dblk_t stGetH265Dblk;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH265Dblk);

    memset(&stGetH265Dblk, 0, sizeof(stGetH265Dblk));
    stGetH265Dblk.VeDev = VeDev;
    stGetH265Dblk.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H265_DBLK, &stGetH265Dblk);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265Dblk = stGetH265Dblk.stH265Dblk;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH265Vui_t stSetH265Vui;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH265Vui);

    memset(&stSetH265Vui, 0, sizeof(stSetH265Vui));
    stSetH265Vui.VeDev = VeDev;
    stSetH265Vui.VeChn = VeChn;
    stSetH265Vui.stH265Vui = *pstH265Vui;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H265_VUI, &stSetH265Vui);

    return s32Ret;
}

MI_S32 MI_VENC_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH265Vui_t stGetH265Vui;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH265Vui);

    memset(&stGetH265Vui, 0, sizeof(stGetH265Vui));
    stGetH265Vui.VeDev = VeDev;
    stGetH265Vui.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H265_VUI, &stGetH265Vui);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH265Vui = stGetH265Vui.stH265Vui;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetJpegParam_t stSetJpegParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstJpegParam);

    memset(&stSetJpegParam, 0, sizeof(stSetJpegParam));
    stSetJpegParam.VeDev = VeDev;
    stSetJpegParam.VeChn = VeChn;
    stSetJpegParam.stParamJpeg = *pstJpegParam;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_JPEG_PARAM, &stSetJpegParam);

    return s32Ret;
}

MI_S32 MI_VENC_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetJpegParam_t stGetJpegParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstJpegParam);

    memset(&stGetJpegParam, 0, sizeof(stGetJpegParam));
    stGetJpegParam.VeDev = VeDev;
    stGetJpegParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_JPEG_PARAM, &stGetJpegParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstJpegParam = stGetJpegParam.stParamJpeg;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRcParam_t stSetRcParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRcParam);

    memset(&stSetRcParam, 0, sizeof(stSetRcParam));
    stSetRcParam.VeDev = VeDev;
    stSetRcParam.VeChn = VeChn;
    stSetRcParam.stRcParam = *pstRcParam;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_RC_PARAM, &stSetRcParam);

    return s32Ret;
}

MI_S32 MI_VENC_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRcParam_t stGetRcParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRcParam);

    memset(&stGetRcParam, 0, sizeof(stGetRcParam));
    stGetRcParam.VeDev = VeDev;
    stGetRcParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_RC_PARAM, &stGetRcParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstRcParam = stGetRcParam.stRcParam;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRefParam_t stSetRefParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRefParam);

    memset(&stSetRefParam, 0, sizeof(stSetRefParam));
    stSetRefParam.VeDev = VeDev;
    stSetRefParam.VeChn = VeChn;
    stSetRefParam.stRefParam = *pstRefParam;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_REF_PARAM, &stSetRefParam);

    return s32Ret;
}

MI_S32 MI_VENC_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRefParam_t stGetRefParam;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRefParam);

    memset(&stGetRefParam, 0, sizeof(stGetRefParam));
    stGetRefParam.VeDev = VeDev;
    stGetRefParam.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_REF_PARAM, &stGetRefParam);
    if (s32Ret == MI_SUCCESS)
    {
        *pstRefParam = stGetRefParam.stRefParam;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetCrop_t stSetCrop;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstCropCfg);

    memset(&stSetCrop, 0, sizeof(stSetCrop));
    stSetCrop.VeDev = VeDev;
    stSetCrop.VeChn = VeChn;
    stSetCrop.stCropCfg = *pstCropCfg;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_CROP, &stSetCrop);

    return s32Ret;
}

MI_S32 MI_VENC_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetCrop_t stGetCrop;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstCropCfg);

    memset(&stGetCrop, 0, sizeof(stGetCrop));
    stGetCrop.VeDev = VeDev;
    stGetCrop.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_CROP, &stGetCrop);
    if (s32Ret == MI_SUCCESS)
    {
        *pstCropCfg = stGetCrop.stCropCfg;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetFrameLostStrategy_t stSetFrameLostStrategy;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstFrmLostParam);

    memset(&stSetFrameLostStrategy, 0, sizeof(stSetFrameLostStrategy));
    stSetFrameLostStrategy.VeDev = VeDev;
    stSetFrameLostStrategy.VeChn = VeChn;
    stSetFrameLostStrategy.stFrmLostParam = *pstFrmLostParam;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_FRAME_LOST_STRATEGY, &stSetFrameLostStrategy);

    return s32Ret;
}

MI_S32 MI_VENC_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetFrameLostStrategy_t stGetFrameLostStrategy;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstFrmLostParam);

    memset(&stGetFrameLostStrategy, 0, sizeof(stGetFrameLostStrategy));
    stGetFrameLostStrategy.VeDev = VeDev;
    stGetFrameLostStrategy.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_FRAME_LOST_STRATEGY, &stGetFrameLostStrategy);
    if (s32Ret == MI_SUCCESS)
    {
        *pstFrmLostParam = stGetFrameLostStrategy.stFrmLostParam;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetSuperFrameCfg_t stSetSuperFrameCfg;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSuperFrmParam);

    memset(&stSetSuperFrameCfg, 0, sizeof(stSetSuperFrameCfg));
    stSetSuperFrameCfg.VeDev = VeDev;
    stSetSuperFrameCfg.VeChn = VeChn;
    stSetSuperFrameCfg.stSuperFrmParam = *pstSuperFrmParam;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_SUPER_FRAME_CFG, &stSetSuperFrameCfg);

    return s32Ret;
}

MI_S32 MI_VENC_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetSuperFrameCfg_t stGetSuperFrameCfg;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSuperFrmParam);

    memset(&stGetSuperFrameCfg, 0, sizeof(stGetSuperFrameCfg));
    stGetSuperFrameCfg.VeDev = VeDev;
    stGetSuperFrameCfg.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_SUPER_FRAME_CFG, &stGetSuperFrameCfg);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSuperFrmParam = stGetSuperFrameCfg.stSuperFrmParam;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRcPriority_t stSetRcPriority;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, peRcPriority);

    memset(&stSetRcPriority, 0, sizeof(stSetRcPriority));
    stSetRcPriority.VeDev = VeDev;
    stSetRcPriority.VeChn = VeChn;
    stSetRcPriority.eRcPriority = *peRcPriority;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_RC_PRIORITY, &stSetRcPriority);

    return s32Ret;
}

MI_S32 MI_VENC_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetRcPriority_t stGetRcPriority;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, peRcPriority);

    memset(&stGetRcPriority, 0, sizeof(stGetRcPriority));
    stGetRcPriority.VeDev = VeDev;
    stGetRcPriority.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_RC_PRIORITY, &stGetRcPriority);
    if (s32Ret == MI_SUCCESS)
    {
        *peRcPriority = stGetRcPriority.eRcPriority;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_AllocCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, void **ppCpuAddr)
{
    MI_S32                    s32Ret;
    MI_U32                    i;
    void *                    pVirAddr = NULL;
    MI_VENC_CustomMaps_t      stCustomMaps;
    MI_VENC_CustomMap_t       stFreeMap;
    _MI_VENC_UsrChnInfo_t *   pstChnInfo;
    _MI_VENC_CustomMapInfo_t *pstCustomMap;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pPhyAddr);
    MI_VENC_CHECK_POINTER(ppCpuAddr);

    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    if (CamOsMutexLock(&pstChnInfo->stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    pstCustomMap = &pstChnInfo->astCustomMap;
    if (pstCustomMap->phyAddr[0] == 0)
    {
        memset(&stCustomMaps, 0, sizeof(stCustomMaps));
        stCustomMaps.VeDev = VeDev;
        stCustomMaps.VeChn = VeChn;
        s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_ALLOC_CUSTOM_MAPS, &stCustomMaps);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        pstCustomMap->u32MaxCustMapSize = stCustomMaps.u32MaxSize;
        for (i = 0; i < VENC_CUST_MAP_NUM; i++)
        {
            if (stCustomMaps.phyAddr[i] == 0)
            {
                continue;
            }
            s32Ret = MI_SYS_Mmap(stCustomMaps.phyAddr[i], pstCustomMap->u32MaxCustMapSize, &pVirAddr, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                VENC_ERR("Mmap addr error:%x\n", s32Ret);
                goto EXIT;
            }
            pstCustomMap->virAddr[i] = pVirAddr;
            pstCustomMap->phyAddr[i] = stCustomMaps.phyAddr[i];
            DBG_INFO("phyAddr %llu virAddr : %p\n", pstCustomMap->phyAddr[i], pstCustomMap->virAddr[i]);
        }
    }

    memset(&stFreeMap, 0, sizeof(stFreeMap));
    stFreeMap.VeDev = VeDev;
    stFreeMap.VeChn = VeChn;
    s32Ret          = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_ASYNC_CUSTOM_MAP, &stFreeMap);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    for (i = 0; i < VENC_CUST_MAP_NUM; i++)
    {
        if (pstCustomMap->phyAddr[i] == stFreeMap.phyAddr)
        {
            *pPhyAddr  = stFreeMap.phyAddr;
            *ppCpuAddr = pstCustomMap->virAddr[i];
            goto EXIT;
        }
    }
    VENC_ERR("MI_ERR_VENC_BUF_FULL \n");
    s32Ret = MI_ERR_VENC_BUF_FULL;

EXIT:
    CamOsMutexUnlock(&pstChnInfo->stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY PhyAddr)
{
    MI_S32                 s32Ret;
    MI_VENC_CustomMap_t    stApplyMap;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VENC_INTERNAL_DEV(VeDev), VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    if (CamOsMutexLock(&pstChnInfo->stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    memset(&stApplyMap, 0, sizeof(stApplyMap));
    stApplyMap.VeDev   = VeDev;
    stApplyMap.VeChn   = VeChn;
    stApplyMap.phyAddr = PhyAddr;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_APPLY_CUSTOM_MAP, &stApplyMap);
    CamOsMutexUnlock(&pstChnInfo->stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn,
                                      MI_VENC_FrameHistoStaticInfo_t **ppFrmHistoStaticInfo)
{
    *ppFrmHistoStaticInfo = NULL;
    VENC_ERR("api not support.\n");

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_ReleaseHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32                     s32Ret;
    MI_VENC_SetAdvCustRcAttr_t stSetAdvCustRcAttr;
    CamOsMutex_t *             pstChnMutex;
    _MI_VENC_UsrChnInfo_t *    pstChnInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAdvCustRcAttr);

    pstChnMutex = &g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].stChnMutex[VeChn];
    CamOsMutexLock(pstChnMutex);
    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not create\n", VeDev, VeChn);
        CamOsMutexUnlock(pstChnMutex);
        return MI_ERR_VENC_UNEXIST;
    }

    memset(&stSetAdvCustRcAttr, 0, sizeof(stSetAdvCustRcAttr));
    stSetAdvCustRcAttr.VeDev           = VeDev;
    stSetAdvCustRcAttr.VeChn           = VeChn;
    stSetAdvCustRcAttr.stAdvCustRcAttr = *pstAdvCustRcAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_ADV_CUST_RC_ATTR, &stSetAdvCustRcAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnInfo->astCustomMap.bEnabelHistoStaticInfo = pstAdvCustRcAttr->bEnabelHistoStaticInfo;
    }
    CamOsMutexUnlock(pstChnMutex);

    return s32Ret;
}

MI_S32 MI_VENC_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetIntraRefresh_t stSetIntraRefresh;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstIntraRefresh);

    memset(&stSetIntraRefresh, 0, sizeof(stSetIntraRefresh));
    stSetIntraRefresh.VeDev = VeDev;
    stSetIntraRefresh.VeChn = VeChn;
    stSetIntraRefresh.stIntraRefresh = *pstIntraRefresh;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_INTRA_REFRESH, &stSetIntraRefresh);

    return s32Ret;
}

MI_S32 MI_VENC_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetIntraRefresh_t stGetIntraRefresh;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstIntraRefresh);

    memset(&stGetIntraRefresh, 0, sizeof(stGetIntraRefresh));
    stGetIntraRefresh.VeDev = VeDev;
    stGetIntraRefresh.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_INTRA_REFRESH, &stGetIntraRefresh);
    if (s32Ret == MI_SUCCESS)
    {
        *pstIntraRefresh = stGetIntraRefresh.stIntraRefresh;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetDeBreathCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DeBreathCfg_t *pstDeBreathCfg)
{
    MI_VENC_IoctlDeBreathCfg_t stDeBreathCfg;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstDeBreathCfg);

    memset(&stDeBreathCfg, 0, sizeof(stDeBreathCfg));
    stDeBreathCfg.VeDev         = VeDev;
    stDeBreathCfg.VeChn         = VeChn;
    stDeBreathCfg.stDeBreathCfg = *pstDeBreathCfg;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_DEBREATH_CFG, &stDeBreathCfg);
}

MI_S32 MI_VENC_GetDeBreathCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DeBreathCfg_t *pstDeBreathCfg)
{
    MI_S32                      s32Ret;
    MI_VENC_IoctlDeBreathCfg_t stDeBreathCfg;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstDeBreathCfg);

    memset(&stDeBreathCfg, 0, sizeof(stDeBreathCfg));
    stDeBreathCfg.VeDev = VeDev;
    stDeBreathCfg.VeChn = VeChn;
    s32Ret              = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_DEBREATH_CFG, &stDeBreathCfg);
    if (s32Ret == MI_SUCCESS)
    {
        *pstDeBreathCfg = stDeBreathCfg.stDeBreathCfg;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetAv1TileSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1TileSplit_t *pstTileSplit)
{
    MI_VENC_SetAv1TileSplit_t stSet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstTileSplit);

    memset(&stSet, 0, sizeof(stSet));
    stSet.VeDev = VeDev;
    stSet.VeChn = VeChn;
    stSet.stTileSplit = *pstTileSplit;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_AV1_TILE_SPLIT, &stSet);
}

MI_S32 MI_VENC_GetAv1TileSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1TileSplit_t *pstTileSplit)
{
    MI_S32 s32Ret;
    MI_VENC_GetAv1TileSplit_t stGet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstTileSplit);

    memset(&stGet, 0, sizeof(stGet));
    stGet.VeDev = VeDev;
    stGet.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_AV1_TILE_SPLIT, &stGet);
    if (s32Ret == MI_SUCCESS)
    {
        *pstTileSplit = stGet.stTileSplit;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetAv1Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Dblk_t *pstAv1Dblk)
{
    MI_VENC_SetAv1Dblk_t stSet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAv1Dblk);

    memset(&stSet, 0, sizeof(stSet));
    stSet.VeDev = VeDev;
    stSet.VeChn = VeChn;
    stSet.stAv1Dblk = *pstAv1Dblk;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_AV1_DBLK, &stSet);
}

MI_S32 MI_VENC_GetAv1Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Dblk_t *pstAv1Dblk)
{
    MI_S32 s32Ret;
    MI_VENC_GetAv1Dblk_t stGet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAv1Dblk);

    memset(&stGet, 0, sizeof(stGet));
    stGet.VeDev = VeDev;
    stGet.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_AV1_DBLK, &stGet);
    if (s32Ret == MI_SUCCESS)
    {
        *pstAv1Dblk = stGet.stAv1Dblk;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetAv1Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Vui_t *pstAv1Vui)
{
    MI_VENC_SetAv1Vui_t stSet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAv1Vui);

    memset(&stSet, 0, sizeof(stSet));
    stSet.VeDev = VeDev;
    stSet.VeChn = VeChn;
    stSet.stAv1Vui = *pstAv1Vui;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_AV1_VUI, &stSet);
}

MI_S32 MI_VENC_GetAv1Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Vui_t *pstAv1Vui)
{
    MI_S32 s32Ret;
    MI_VENC_GetAv1Vui_t stGet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAv1Vui);

    memset(&stGet, 0, sizeof(stGet));
    stGet.VeDev = VeDev;
    stGet.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_AV1_VUI, &stGet);
    if (s32Ret == MI_SUCCESS)
    {
        *pstAv1Vui = stGet.stAv1Vui;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding)
{
    MI_VENC_SetSmartVideoCoding_t stSet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSmartVideoCoding);

    memset(&stSet, 0, sizeof(stSet));
    stSet.VeDev = VeDev;
    stSet.VeChn = VeChn;
    stSet.stVencSvc = *pstSmartVideoCoding;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_SMART_VIDEO_CODING, &stSet);
}

MI_S32 MI_VENC_GetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding)
{
    MI_S32 s32Ret;
    MI_VENC_GetSmartVideoCoding_t stGet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSmartVideoCoding);

    memset(&stGet, 0, sizeof(stGet));
    stGet.VeDev = VeDev;
    stGet.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_SMART_VIDEO_CODING, &stGet);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSmartVideoCoding = stGet.stVencSvc;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetFrameMapAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameMapAttr_t *pstFrameMapAttr)
{
    MI_VENC_MapInfoAttr_t stSet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstFrameMapAttr);

    memset(&stSet, 0, sizeof(stSet));
    stSet.VeDev = VeDev;
    stSet.VeChn = VeChn;
    stSet.stMapAttr = *pstFrameMapAttr;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_FRAME_MAP_ATTR, &stSet);
}

MI_S32 MI_VENC_GetFrameMapAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameMapAttr_t *pstFrameMapAttr)
{
    MI_S32 s32Ret;
    MI_VENC_MapInfoAttr_t stGet;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstFrameMapAttr);

    memset(&stGet, 0, sizeof(stGet));
    stGet.VeDev = VeDev;
    stGet.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_FRAME_MAP_ATTR, &stGet);
    if (s32Ret == MI_SUCCESS)
    {
        *pstFrameMapAttr = stGet.stMapAttr;
    }

    return s32Ret;
}

MI_S32 MI_VENC_GetFrameMapInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameMapInfo_t *pstFrameMapInfo)
{
    MI_S32                    s32Ret;
    MI_U32                    i;
    MI_VENC_GetMapInfo_t      stMapInfo;
    _MI_VENC_UsrChnInfo_t *   pstChnInfo;
    _MI_VENC_UsrFrmMapInfo_t *pstRecordMapInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstFrameMapInfo);

    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VENC_INTERNAL_DEV(VeDev), VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    memset(&stMapInfo, 0, sizeof(stMapInfo));
    stMapInfo.VeDev = VeDev;
    stMapInfo.VeChn = VeChn;
    s32Ret          = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_FRAME_MAP_INFO, &stMapInfo);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    CamOsMutexLock(&pstChnInfo->stFrmMapMutex);
    pstRecordMapInfo = &pstChnInfo->stUsrFrmMapInfo;
    if (pstRecordMapInfo->virAddrBase == NULL && stMapInfo.PhyAddrBase && stMapInfo.u32PhyAddrSize)
    {
        s32Ret = MI_SYS_Mmap(stMapInfo.PhyAddrBase, stMapInfo.u32PhyAddrSize, &pstRecordMapInfo->virAddrBase, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&pstChnInfo->stFrmMapMutex);
            return s32Ret;
        }
        pstRecordMapInfo->u32Size = stMapInfo.u32PhyAddrSize;
    }
    for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
    {
        if (stMapInfo.au32FrameMapSize[i])
        {
            pstFrameMapInfo->apFrameMap[i] = (MI_U8 *)pstRecordMapInfo->virAddrBase
                                             + (MI_VIRT)(stMapInfo.aFrameMapPa[i] - stMapInfo.PhyAddrBase);
            pstFrameMapInfo->au32FrameMapSize[i] = stMapInfo.au32FrameMapSize[i];
            _MI_VENC_FlushCache(pstFrameMapInfo->apFrameMap[i], pstFrameMapInfo->au32FrameMapSize[i]);
        }
        else
        {
            pstFrameMapInfo->apFrameMap[i]       = NULL;
            pstFrameMapInfo->au32FrameMapSize[i] = 0;
        }
    }
    pstRecordMapInfo->stLockInfo = *pstFrameMapInfo;
    memcpy(pstRecordMapInfo->aLockPhyAddr, stMapInfo.aFrameMapPa, sizeof(pstRecordMapInfo->aLockPhyAddr));
    CamOsMutexUnlock(&pstChnInfo->stFrmMapMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VENC_ReleaseFrameMapInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameMapInfo_t *pstFrameMapInfo)
{
    MI_S32                    s32Ret;
    MI_U32                    i;
    MI_VENC_ReleaseMapInfo_t  stMapInfo;
    _MI_VENC_UsrChnInfo_t *   pstChnInfo;
    _MI_VENC_UsrFrmMapInfo_t *pstRecordMapInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstFrameMapInfo);

    pstChnInfo = g_astUsrDevInfo[VENC_INTERNAL_DEV(VeDev)].pastChnInfo[VeChn];
    if (pstChnInfo == NULL)
    {
        VENC_WRN("dev%d chn%d not creat\n", VENC_INTERNAL_DEV(VeDev), VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    pstRecordMapInfo = &pstChnInfo->stUsrFrmMapInfo;
    CamOsMutexLock(&pstChnInfo->stFrmMapMutex);
    if (memcmp(&pstRecordMapInfo->stLockInfo, pstFrameMapInfo, sizeof(*pstFrameMapInfo)))
    {
        for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
        {
            VENC_ERR("dev%u chn%u MapInf type:%d input va/size=%p/%u, record va/size=%px/%u\n", VeDev, VeChn, i,
                     pstFrameMapInfo->apFrameMap[i], pstFrameMapInfo->au32FrameMapSize[i],
                     pstRecordMapInfo->stLockInfo.apFrameMap[i], pstRecordMapInfo->stLockInfo.au32FrameMapSize[i]);
        }
        CamOsMutexUnlock(&pstChnInfo->stFrmMapMutex);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    memset(&stMapInfo, 0, sizeof(stMapInfo));
    stMapInfo.VeDev = VeDev;
    stMapInfo.VeChn = VeChn;
    memcpy(stMapInfo.aFrameMapPa, pstRecordMapInfo->aLockPhyAddr, sizeof(stMapInfo.aFrameMapPa));
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_FRAME_MAP_INFO, &stMapInfo);
    memset(&pstRecordMapInfo->stLockInfo, 0, sizeof(pstRecordMapInfo->stLockInfo));
    memset(pstRecordMapInfo->aLockPhyAddr, 0, sizeof(pstRecordMapInfo->aLockPhyAddr));
    CamOsMutexUnlock(&pstChnInfo->stFrmMapMutex);

    return s32Ret;
}
