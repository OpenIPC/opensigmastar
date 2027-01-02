#define MI_MODULE_NAME "venc"

#include <pthread.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_venc_datatype.h"
#include "mi_venc.h"
#include "venc_ioctl.h"
#include "mi_print.h"
#include "mi_sys_share.h"
#include "mi_syscall.h"

#define MI_VENC_CREATE_CHN              _IOW('i', 0, MI_VENC_CreateChn_t)
#define MI_VENC_DUP_CHN                 _IOW('i', 1, MI_VENC_CreateChn_t)
#define MI_VENC_DESTROY_CHN             _IOW('i', 2, MI_VENC_DestoryChn_t)
#define MI_VENC_RESET_CHN               _IOW('i', 3, MI_VENC_ResetChn_t)
#define MI_VENC_START_RECV_PIC          _IOW('i', 4, MI_VENC_StartRecvPic_t)
#define MI_VENC_START_RECV_PIC_EX       _IOW('i', 5, MI_VENC_StartRecvPicEx_t)
#ifdef CHIP_IFORD
#define MI_VENC_StopRecvPic_t           MI_VENC_DestoryChn_t
#endif
#define MI_VENC_STOP_RECV_PIC           _IOW('i', 6, MI_VENC_StopRecvPic_t)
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
#define MI_VENC_SET_H264_ENTROPY        _IOW('i', 26, MI_VENC_SetH264Entropy_t)
#define MI_VENC_GET_H264_ENTROPY        _IOWR('i', 27, MI_VENC_GetH264Entropy_t)
#define MI_VENC_SET_H264_DBLK           _IOW('i', 28, MI_VENC_SetH264Dblk_t)
#define MI_VENC_GET_H264_DBLK           _IOWR('i', 29, MI_VENC_GetH264Dblk_t)
#define MI_VENC_SET_H264_VUI            _IOW('i', 30, MI_VENC_SetH264Vui_t)
#define MI_VENC_GET_H264_VUI            _IOWR('i', 31, MI_VENC_GetH264Vui_t)
#define MI_VENC_SET_H265_SLICE_SPLIT    _IOW('i', 32, MI_VENC_SetH265SliceSplit_t)
#define MI_VENC_GET_H265_SLICE_SPLIT    _IOWR('i', 33, MI_VENC_GetH265SliceSplit_t)
#define MI_VENC_SET_H265_TRANS          _IOW('i', 34, MI_VENC_SetH265Trans_t)
#define MI_VENC_GET_H265_TRANS          _IOWR('i', 35, MI_VENC_GetH265Trans_t)
#define MI_VENC_SET_H265_DBLK           _IOW('i', 36, MI_VENC_SetH265Dblk_t)
#define MI_VENC_GET_H265_DBLK           _IOWR('i', 37, MI_VENC_GetH265Dblk_t)
#define MI_VENC_SET_H265_VUI            _IOW('i', 38, MI_VENC_SetH265Vui_t)
#define MI_VENC_GET_H265_VUI            _IOWR('i', 39, MI_VENC_GetH265Vui_t)
#define MI_VENC_SET_JPEG_PARAM          _IOW('i', 40, MI_VENC_SetJpegParam_t)
#define MI_VENC_GET_JPEG_PARAM          _IOWR('i', 41, MI_VENC_GetJpegParam_t)
#define MI_VENC_SET_RC_PARAM            _IOW('i', 42, MI_VENC_SetRcParam_t)
#define MI_VENC_GET_RC_PARAM            _IOWR('i', 43, MI_VENC_GetRcParam_t)
#define MI_VENC_SET_REF_PARAM           _IOW('i', 44, MI_VENC_SetRefParam_t)
#define MI_VENC_GET_REF_PARAM           _IOWR('i', 45, MI_VENC_GetRefParam_t)
#define MI_VENC_GET_CROP                _IOWR('i', 46, MI_VENC_GetCrop_t)
#define MI_VENC_SET_CROP                _IOW('i', 47, MI_VENC_SetCrop_t)
#define MI_VENC_SET_FRAME_LOST_STRATEGY _IOW('i', 48, MI_VENC_SetFrameLostStrategy_t)
#define MI_VENC_GET_FRAME_LOST_STRATEGY _IOWR('i', 49, MI_VENC_GetFrameLostStrategy_t)
#define MI_VENC_SET_SUPER_FRAME_CFG     _IOW('i', 50, MI_VENC_SetSuperFrameCfg_t)
#define MI_VENC_GET_SUPER_FRAME_CFG     _IOWR('i', 51, MI_VENC_GetSuperFrameCfg_t)
#define MI_VENC_SET_RC_PRIORITY         _IOW('i', 52, MI_VENC_SetRcPriority_t)
#define MI_VENC_GET_RC_PRIORITY         _IOWR('i', 53, MI_VENC_GetRcPriority_t)
#define MI_VENC_GET_RING_POOL_HANDLE    _IOWR('i', 54, MI_VENC_RingPoolGetHandle_t)
#define MI_VENC_RING_POOL_GET_INFO      _IOWR('i', 55, MI_VENC_RingPoolGetInfo_t)
#define MI_VENC_RING_POOL_GET_HEAD      _IOWR('i', 57, MI_VENC_RingPoolGetHeadRecord_t)
#define MI_VENC_RING_POOL_RELEASE_HEAD  _IOW('i', 60, MI_VENC_RingPoolReleaseHeadRecord_t)
#define MI_VENC_SET_INPUT_SOURCE_CONFIG _IOW('i', 61, MI_VENC_SetInputSourceConfig_t)
#define MI_VENC_ALLOC_CUSTOM_MAPS       _IOWR('i', 62, MI_VENC_CustomMaps_t)
#define MI_VENC_GET_ASYNC_CUSTOM_MAP    _IOWR('i', 63, MI_VENC_CustomMap_t)
#define MI_VENC_APPLY_CUSTOM_MAP        _IOW('i', 64, MI_VENC_CustomMap_t)
#define MI_VENC_SET_ADV_CUST_RC_ATTR    _IOW('i', 65, MI_VENC_SetAdvCustRcAttr_t)
#define MI_VENC_SET_INTRA_REFRESH       _IOW('i', 67, MI_VENC_SetIntraRefresh_t)
#define MI_VENC_GET_INTRA_REFRESH       _IOWR('i', 68, MI_VENC_GetIntraRefresh_t)
#define MI_VENC_RELEASE_FRAME           _IOW('i', 69, MI_VENC_RingPoolReleaseHeadRecord_t)
#define MI_VENC_SET_OUTPUT_PORT_PARAM   _IOW('i', 70, MI_VENC_IOCTL_OutputPortParam_t)
#define MI_VENC_GET_OUTPUT_PORT_PARAM   _IOWR('i', 71, MI_VENC_IOCTL_OutputPortParam_t)
#define MI_VENC_ENABLE_OUTPUT_PORT      _IOW('i', 72, MI_VENC_IOCTL_DevChnPortId_t)
#define MI_VENC_DISABLE_OUTPUT_PORT     _IOW('i', 73, MI_VENC_IOCTL_DevChnPortId_t)
#define MI_VENC_SET_DEBREATH_CFG        _IOW('i', 74, MI_VENC_IOCTL_DeBreathCfg_t)
#define MI_VENC_GET_DEBREATH_CFG        _IOWR('i', 75, MI_VENC_IOCTL_DeBreathCfg_t)
#define MI_VENC_CREATE_DEV              _IOW('i', 76, MI_VENC_CreateDev_t)
#define MI_VENC_DESTROY_DEV             _IOW('i', 77, MI_VENC_DestroyDev_t)

#define VENC_MAX_DEV_NUM        10
#define VENC_FIRST_JPEG_DEV     MI_VENC_DEV_ID_JPEG_0
#define VENC_MAX_CHN_NUM        64
#define VENC_MAX_NALU_NUM       8
#define VENC_MAX_NALU_PARSE_LEN 1800
#define VENC_STOP_RECV_RETRY    100
#define VENC_GET_STREAM_RETRY   65536
#define VENC_WAIT_STEP_MS       100
#ifdef CHIP_IFORD
#define VENC_CACHE_LINE         CamOsGetCacheLineSize()
#else
#define VENC_CACHE_LINE         64
#endif

#define VENC_MIN(a, b) ((a) < (b) ? (a) : (b))
#define VENC_MAX(a, b) ((a) > (b) ? (a) : (b))

#define VENC_ERR(fmt, args...) CamOsPrintf(ASCII_COLOR_RED "ERR[%s %d]" fmt ASCII_COLOR_END, __FUNCTION__, __LINE__, ##args)
#define VENC_WRN(fmt, args...) CamOsPrintf(ASCII_COLOR_YELLOW "WRN[%s %d]" fmt ASCII_COLOR_END, __FUNCTION__, __LINE__, ##args)

#define MI_VENC_CHECK_DEV(VeDev)                   \
    do                                             \
    {                                              \
        if ((MI_U32)(VeDev) >= VENC_MAX_DEV_NUM)   \
        {                                          \
            VENC_ERR("dev%d is invalid\n", VeDev); \
            return MI_ERR_VENC_INVALID_DEVID;      \
        }                                          \
    } while (0)

#define MI_VENC_CHECK_CHN(VeChn)                   \
    do                                             \
    {                                              \
        if ((MI_U32)(VeChn) >= VENC_MAX_CHN_NUM)   \
        {                                          \
            VENC_ERR("chn%u is invalid\n", VeChn); \
            return MI_ERR_VENC_INVALID_CHNID;      \
        }                                          \
    } while (0)

#define MI_VENC_CHECK_PARAM(VeDev, VeChn, ptr)                                                           \
    do                                                                                                   \
    {                                                                                                    \
        if ((MI_U32)(VeDev) >= VENC_MAX_DEV_NUM || (MI_U32)(VeChn) >= VENC_MAX_CHN_NUM || (ptr) == NULL) \
        {                                                                                                \
            VENC_ERR("dev%u chn%u %s invalid\n", VeDev, VeChn, #ptr);                                    \
            return MI_ERR_VENC_NULL_PTR;                                                                 \
        }                                                                                                \
    } while (0)

#define MI_VENC_CHECK_PORT(PortId)                     \
    do                                                 \
    {                                                  \
        if ((PortId) != 0)                             \
        {                                              \
            VENC_ERR("port%u is not used\n", PortId); \
            return MI_ERR_VENC_ILLEGAL_PARAM;          \
        }                                              \
    } while (0)

MI_MODULE_DEFINE()

#ifdef CHIP_IFORD
typedef enum
{
    E_MI_VENC_CREATE_CHN = 1,
    E_MI_VENC_DUP_CHN,
} _MI_VENC_CreatType_e;
#endif

typedef struct
{
#ifdef CHIP_IFORD
    MI_BOOL   bFdOpened;
    MI_HANDLE hHandle;
    MI_S32    s32Fd;
    MI_PHY    PA;
    void *    VA;
    MI_U32    u32Size;
#else
    MI_HANDLE hHandle;
    MI_PHY    PA;
    void *    VA;
    MI_U32    u32Size;
    MI_S32    s32Fd;
    MI_BOOL   bFdOpened;
#endif
} _MI_VENC_RingPoolInfo_t;

typedef struct
{
#ifdef CHIP_IFORD
    MI_BOOL bEnabelHistoStaticInfo;
#endif
    MI_U32 u32MaxCustMapSize;
    MI_PHY phyAddr[VENC_CUST_MAP_NUM];
    void * virAddr[VENC_CUST_MAP_NUM];
} _MI_VENC_CustomMapInfo_t;

typedef struct
{
#ifdef CHIP_IFORD
    _MI_VENC_CreatType_e     eMiVencCreatType;
#else
    MI_BOOL                  bUsed;
    MI_BOOL                  bDup;
#endif
    _MI_VENC_RingPoolInfo_t  stRingPoolInfo;
    MI_U32                   u32ChnFrameSliceId;
    CamOsMutex_t             stCustomMapMutex;
    _MI_VENC_CustomMapInfo_t stCustomMap;
} _MI_VENC_UsrChnInfo_t;

#ifdef CHIP_IFORD
static _MI_VENC_UsrChnInfo_t *g_pstUsrChnInfo[2][VENC_MAX_CHN_NUM];

static _MI_VENC_UsrChnInfo_t **_MI_VENC_GetChnSlot(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return &g_pstUsrChnInfo[VeDev >= VENC_FIRST_JPEG_DEV][VeChn];
}

static void _MI_VENC_FreeChnInfo(_MI_VENC_UsrChnInfo_t **ppstChnInfo)
{
    CamOsMutexDestroy(&(*ppstChnInfo)->stCustomMapMutex);
    CamOsMemRelease(*ppstChnInfo);
    *ppstChnInfo = NULL;
}
#else
static _MI_VENC_UsrChnInfo_t g_astUsrChnInfo[2][VENC_MAX_CHN_NUM];

static _MI_VENC_UsrChnInfo_t *_MI_VENC_GetChnSlot(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return &g_astUsrChnInfo[VeDev >= VENC_FIRST_JPEG_DEV][VeChn];
}
#endif

/* Not in the record: a thread may still wait here when another one destroys the channel. */
static pthread_mutex_t g_astChnMutex[2][VENC_MAX_CHN_NUM] = {
    [0 ... 1] = {[0 ... VENC_MAX_CHN_NUM - 1] = PTHREAD_MUTEX_INITIALIZER},
};
static MI_U32 g_au32ChnGen[2][VENC_MAX_CHN_NUM]; /* counts the records that went away */

static _MI_VENC_UsrChnInfo_t *_MI_VENC_GetChnInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
#ifdef CHIP_IFORD
    _MI_VENC_UsrChnInfo_t *pstChnInfo = *_MI_VENC_GetChnSlot(VeDev, VeChn);

    if (!pstChnInfo)
#else
    _MI_VENC_UsrChnInfo_t *pstChnInfo = _MI_VENC_GetChnSlot(VeDev, VeChn);

    if (!pstChnInfo->bUsed)
#endif
    {
        VENC_ERR("dev%d chn%d is not created\n", VeDev, VeChn);
        return NULL;
    }

    return pstChnInfo;
}

static void _MI_VENC_UnlockChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    pthread_mutex_unlock(&g_astChnMutex[VeDev >= VENC_FIRST_JPEG_DEV][VeChn]);
}

static _MI_VENC_UsrChnInfo_t *_MI_VENC_LockChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    pthread_mutex_lock(&g_astChnMutex[VeDev >= VENC_FIRST_JPEG_DEV][VeChn]);
    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (!pstChnInfo)
        _MI_VENC_UnlockChn(VeDev, VeChn);

    return pstChnInfo;
}

static MI_S32 _MI_VENC_FlushCache(void *pVirAddr, MI_U32 u32Len)
{
    MI_VIRT virtStart = (MI_VIRT)pVirAddr & ~(MI_VIRT)(VENC_CACHE_LINE - 1);
    MI_VIRT virtEnd   = ((MI_VIRT)pVirAddr + u32Len + VENC_CACHE_LINE - 1) & ~(MI_VIRT)(VENC_CACHE_LINE - 1);

    return MI_SYS_FlushInvCache((void *)virtStart, virtEnd - virtStart);
}

#ifdef CHIP_IFORD
static MI_S32 _MI_VENC_ClosePollFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, _MI_VENC_RingPoolInfo_t *pstRingPoolInfo)
{
    MI_S32                s32Ret;
    MI_VENC_PutPollData_t stPutPollData;

    if (!pstRingPoolInfo->bFdOpened)
        return MI_SUCCESS;

    stPutPollData.VeDev = VeDev;
    stPutPollData.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_PUT_POLL_DATA, &stPutPollData);
    if (s32Ret != MI_SUCCESS)
        VENC_ERR("dev%u put poll err\n", VeDev);
    close(pstRingPoolInfo->s32Fd);
    pstRingPoolInfo->bFdOpened = FALSE;
    pstRingPoolInfo->s32Fd     = -1;

    return s32Ret;
}
#else
static void _MI_VENC_ClosePollFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, _MI_VENC_RingPoolInfo_t *pstRingPoolInfo)
{
    MI_VENC_PutPollData_t stPutPollData;

    if (!pstRingPoolInfo->bFdOpened)
    {
        return;
    }

    stPutPollData.VeDev = VeDev;
    stPutPollData.VeChn = VeChn;
    if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_PUT_POLL_DATA, &stPutPollData) != MI_SUCCESS)
    {
        VENC_ERR("dev%d put poll data failed\n", VeDev);
    }
    close(pstRingPoolInfo->s32Fd);
    pstRingPoolInfo->bFdOpened = FALSE;
    pstRingPoolInfo->s32Fd     = -1;
}
#endif

MI_S32 MI_VENC_CreateDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32              s32Ret;
    MI_VENC_CreateDev_t stCreateDev;

    MI_VENC_CHECK_DEV(VeDev);
    if (pstInitParam == NULL)
    {
        VENC_ERR("pstInitParam is null pointer\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    stCreateDev.VeDev       = VeDev;
    stCreateDev.stInitParam = *pstInitParam;
    s32Ret                  = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_DEV, &stCreateDev);

    return s32Ret == MI_ERR_VENC_EXIST ? MI_SUCCESS : s32Ret;
}

MI_S32 MI_VENC_DestroyDev(MI_VENC_DEV VeDev)
{
    MI_S32                 s32Ret;
    MI_VENC_CHN            VeChn;
    MI_VENC_DestroyDev_t   stDestroyDev;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);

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

    for (VeChn = 0; VeChn < VENC_MAX_CHN_NUM; VeChn++)
    {
        pthread_mutex_lock(&g_astChnMutex[VeDev >= VENC_FIRST_JPEG_DEV][VeChn]);
#ifdef CHIP_IFORD
        pstChnInfo = *_MI_VENC_GetChnSlot(VeDev, VeChn);
        if (pstChnInfo)
        {
            if (pstChnInfo->stRingPoolInfo.bFdOpened)
                s32Ret = _MI_VENC_ClosePollFd(VeDev, VeChn, &pstChnInfo->stRingPoolInfo);
            g_au32ChnGen[VeDev >= VENC_FIRST_JPEG_DEV][VeChn]++;
            _MI_VENC_FreeChnInfo(_MI_VENC_GetChnSlot(VeDev, VeChn));
        }
#else
        pstChnInfo = _MI_VENC_GetChnSlot(VeDev, VeChn);
        if (pstChnInfo->bUsed)
        {
            _MI_VENC_ClosePollFd(VeDev, VeChn, &pstChnInfo->stRingPoolInfo);
            g_au32ChnGen[VeDev >= VENC_FIRST_JPEG_DEV][VeChn]++;
            memset(pstChnInfo, 0, sizeof(*pstChnInfo));
        }
#endif
        _MI_VENC_UnlockChn(VeDev, VeChn);
    }

    return s32Ret;
}

#ifdef CHIP_IFORD
MI_S32 MI_VENC_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                  s32Ret;
    MI_S32                  s32Fd;
    MI_VENC_CreateChn_t     stCreateChn;
    _MI_VENC_UsrChnInfo_t **ppstChnInfo;
    _MI_VENC_UsrChnInfo_t * pstChnInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

    stCreateChn.VeDev  = VeDev;
    stCreateChn.VeChn  = VeChn;
    stCreateChn.stAttr = *pstAttr;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_ERR_VENC_EXIST)
    {
        return MI_SUCCESS;
    }

    ppstChnInfo = _MI_VENC_GetChnSlot(VeDev, VeChn);
    if (*ppstChnInfo)
    {
        VENC_ERR("dev%u chn%u is already created, type 0x%x\n", VeDev, VeChn, (*ppstChnInfo)->eMiVencCreatType);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstChnInfo = CamOsMemAlloc(sizeof(*pstChnInfo));
    if (!pstChnInfo)
    {
        VENC_ERR("dev%u chn%u alloc chn info err\n", VeDev, VeChn);
        return MI_ERR_VENC_NOMEM;
    }

    memset(pstChnInfo, 0, sizeof(*pstChnInfo));
    pstChnInfo->eMiVencCreatType = E_MI_VENC_CREATE_CHN;
    *ppstChnInfo                 = pstChnInfo;
    CamOsMutexInit(&pstChnInfo->stCustomMapMutex);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_VENC_FreeChnInfo(ppstChnInfo);
        return s32Ret;
    }

    s32Fd = MI_VENC_GetFd(VeDev, VeChn);
    if (s32Fd < 0)
    {
        VENC_ERR("dev%u chn%u get fd%d err\n", VeDev, VeChn, s32Fd);
        _MI_VENC_FreeChnInfo(ppstChnInfo);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VENC_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                  s32Ret;
    MI_VENC_CreateChn_t     stCreateChn;
    _MI_VENC_UsrChnInfo_t **ppstChnInfo;
    _MI_VENC_UsrChnInfo_t * pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    stCreateChn.VeDev = VeDev;
    stCreateChn.VeChn = VeChn;
    s32Ret            = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DUP_CHN, &stCreateChn);
    ppstChnInfo       = _MI_VENC_GetChnSlot(VeDev, VeChn);
    pstChnInfo        = *ppstChnInfo;
    if (s32Ret != MI_SUCCESS)
    {
        if (pstChnInfo)
        {
            _MI_VENC_FreeChnInfo(ppstChnInfo);
        }
        return s32Ret;
    }

    if (!pstChnInfo)
    {
        pstChnInfo = CamOsMemAlloc(sizeof(*pstChnInfo));
        if (!pstChnInfo)
        {
            VENC_ERR("dev%u chn%u alloc chn info err\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
        memset(pstChnInfo, 0, sizeof(*pstChnInfo));
        CamOsMutexInit(&pstChnInfo->stCustomMapMutex);
        *ppstChnInfo = pstChnInfo;
    }
    else if (pstChnInfo->eMiVencCreatType != E_MI_VENC_CREATE_CHN)
    {
        VENC_ERR("dev%u chn%u is already duplicated, type 0x%x\n", VeDev, VeChn, pstChnInfo->eMiVencCreatType);
        return MI_ERR_VENC_UNDEFINED;
    }

    pstChnInfo->eMiVencCreatType = E_MI_VENC_DUP_CHN;
    pstChnInfo->stRingPoolInfo.hHandle = 0;
    pstChnInfo->stRingPoolInfo.PA      = 0;
    pstChnInfo->stRingPoolInfo.VA      = NULL;
    pstChnInfo->stRingPoolInfo.u32Size = 0;
    if (MI_VENC_GetFd(VeDev, VeChn) < 0)
    {
        VENC_ERR("dev%u chn%u get fd err\n", VeDev, VeChn);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}
#else
static MI_S32 _MI_VENC_OpenChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bDup)
{
    _MI_VENC_UsrChnInfo_t *pstChnInfo = _MI_VENC_GetChnSlot(VeDev, VeChn);

    memset(pstChnInfo, 0, sizeof(*pstChnInfo));
    pstChnInfo->bUsed = TRUE;
    pstChnInfo->bDup  = bDup;
    CamOsMutexInit(&pstChnInfo->stCustomMapMutex);
    if (MI_VENC_GetFd(VeDev, VeChn) < 0)
    {
        VENC_ERR("dev%d chn%d get fd failed\n", VeDev, VeChn);
        CamOsMutexDestroy(&pstChnInfo->stCustomMapMutex);
        memset(pstChnInfo, 0, sizeof(*pstChnInfo));
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VENC_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32              s32Ret;
    MI_VENC_CreateChn_t stCreateChn;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

    stCreateChn.VeDev  = VeDev;
    stCreateChn.VeChn  = VeChn;
    stCreateChn.stAttr = *pstAttr;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_ERR_VENC_EXIST)
    {
        return MI_SUCCESS;
    }
    if (_MI_VENC_GetChnSlot(VeDev, VeChn)->bUsed)
    {
        VENC_ERR("dev%d chn%d is already created in this process\n", VeDev, VeChn);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret == MI_SUCCESS ? _MI_VENC_OpenChn(VeDev, VeChn, FALSE) : s32Ret;
}

MI_S32 MI_VENC_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_CreateChn_t    stCreateChn;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    stCreateChn.VeDev = VeDev;
    stCreateChn.VeChn = VeChn;
    pstChnInfo        = _MI_VENC_GetChnSlot(VeDev, VeChn);
    s32Ret            = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DUP_CHN, &stCreateChn);
    if (s32Ret != MI_SUCCESS)
    {
        pstChnInfo->bUsed = FALSE;
        return s32Ret;
    }
    if (!pstChnInfo->bUsed)
    {
        return _MI_VENC_OpenChn(VeDev, VeChn, TRUE);
    }
    if (pstChnInfo->bDup)
    {
        VENC_ERR("dev%d chn%d is already duplicated\n", VeDev, VeChn);
        return MI_ERR_VENC_UNDEFINED;
    }

    pstChnInfo->bDup                   = TRUE;
    pstChnInfo->stRingPoolInfo.hHandle = 0;
    pstChnInfo->stRingPoolInfo.PA      = 0;
    pstChnInfo->stRingPoolInfo.VA      = NULL;
    pstChnInfo->stRingPoolInfo.u32Size = 0;
    if (MI_VENC_GetFd(VeDev, VeChn) < 0)
    {
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}
#endif

MI_S32 MI_VENC_FreeCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                    s32Ret = MI_ERR_VENC_UNDEFINED;
    MI_S32                    i;
    _MI_VENC_UsrChnInfo_t *   pstChnInfo;
    _MI_VENC_CustomMapInfo_t *pstCustomMap;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    if (CamOsMutexLock(&pstChnInfo->stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    pstCustomMap = &pstChnInfo->stCustomMap;
    for (i = 0; i < VENC_CUST_MAP_NUM; i++)
    {
        if (pstCustomMap->virAddr[i])
        {
            s32Ret = MI_SYS_Munmap(pstCustomMap->virAddr[i], pstCustomMap->u32MaxCustMapSize);
            if (s32Ret != MI_SUCCESS)
            {
                break;
            }
        }
        pstCustomMap->virAddr[i] = NULL;
        pstCustomMap->phyAddr[i] = 0;
    }
    CamOsMutexUnlock(&pstChnInfo->stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                   s32Ret;
    MI_VENC_DestoryChn_t     stDestroyChn;
    _MI_VENC_UsrChnInfo_t *  pstChnInfo;
    _MI_VENC_RingPoolInfo_t *pstRingPoolInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FreeCustomMap(VeDev, VeChn);
    pstChnInfo = _MI_VENC_LockChn(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }

    pstRingPoolInfo = &pstChnInfo->stRingPoolInfo;
    if (pstRingPoolInfo->VA)
    {
        _MI_VENC_FlushCache(pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
        if (MI_SYS_Munmap(pstRingPoolInfo->VA, pstRingPoolInfo->u32Size) != MI_SUCCESS)
        {
            _MI_VENC_UnlockChn(VeDev, VeChn);
            return -1;
        }
        pstRingPoolInfo->VA = NULL;
    }
    _MI_VENC_ClosePollFd(VeDev, VeChn, pstRingPoolInfo);

    stDestroyChn.VeDev = VeDev;
    stDestroyChn.VeChn = VeChn;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DESTROY_CHN, &stDestroyChn);
    if (s32Ret == MI_ERR_VENC_EXIST)
    {
        s32Ret = MI_SUCCESS;
    }
    if (s32Ret == MI_ERR_VENC_BUSY || s32Ret == MI_ERR_VENC_NOTREADY || s32Ret == MI_ERR_VENC_CHN_NOT_STOPPED)
    {
        _MI_VENC_UnlockChn(VeDev, VeChn);
        return s32Ret;
    }
    g_au32ChnGen[VeDev >= VENC_FIRST_JPEG_DEV][VeChn]++;
#ifdef CHIP_IFORD
    _MI_VENC_FreeChnInfo(_MI_VENC_GetChnSlot(VeDev, VeChn));
#else
    CamOsMutexDestroy(&pstChnInfo->stCustomMapMutex);
    memset(pstChnInfo, 0, sizeof(*pstChnInfo));
#endif
    _MI_VENC_UnlockChn(VeDev, VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_ResetChn_t stResetChn;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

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
    while (s32Ret == MI_ERR_VENC_BUSY && cnt < VENC_STOP_RECV_RETRY)
    {
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_STOP_RECV_PIC, &stStopRecvPic);
        CamOsMsSleepInterruptible(10);
        cnt++;
    }

    return s32Ret;
}

MI_S32 MI_VENC_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_Query_t stQuery;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStat);

    memset(&stQuery, 0, sizeof(stQuery));
    stQuery.VeDev = VeDev;
    stQuery.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        *pstStat = stQuery.stStat;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetChnAttr_t stSetChnAttr;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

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

static MI_S32 _MI_VENC_InitRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, _MI_VENC_RingPoolInfo_t *pstRingPoolInfo)
{
    MI_S32                      s32Ret;
    MI_VENC_RingPoolGetInfo_t   stRingPoolInfo;
    MI_VENC_RingPoolGetHandle_t stRingPoolHandle;

    memset(&stRingPoolInfo, 0, sizeof(stRingPoolInfo));
    memset(&stRingPoolHandle, 0, sizeof(stRingPoolHandle));
    stRingPoolHandle.VeDev    = VeDev;
    stRingPoolHandle.u32ChnId = VeChn;
    MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_RING_POOL_HANDLE, &stRingPoolHandle);

    if (pstRingPoolInfo->hHandle && pstRingPoolInfo->hHandle != stRingPoolHandle.hHandle)
    {
        if (pstRingPoolInfo->VA)
        {
            s32Ret = MI_SYS_Munmap(pstRingPoolInfo->VA, pstRingPoolInfo->u32Size);
            if (s32Ret != MI_SUCCESS)
            {
                return s32Ret;
            }
        }
        pstRingPoolInfo->VA      = NULL;
        pstRingPoolInfo->u32Size = 0;
    }
    pstRingPoolInfo->hHandle = stRingPoolHandle.hHandle;
    if (pstRingPoolInfo->VA)
    {
        return MI_SUCCESS;
    }

    stRingPoolInfo.hHandle = pstRingPoolInfo->hHandle;
    s32Ret                 = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_GET_INFO, &stRingPoolInfo);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstRingPoolInfo->PA      = stRingPoolInfo.PA;
    pstRingPoolInfo->u32Size = stRingPoolInfo.u32Length;
    s32Ret = MI_SYS_Mmap(stRingPoolInfo.PA, stRingPoolInfo.u32Length, &pstRingPoolInfo->VA, TRUE);
    if (s32Ret == MI_SUCCESS)
    {
        _MI_VENC_FlushCache(pstRingPoolInfo->VA, stRingPoolInfo.u32Length);
    }

    return s32Ret;
}

static void _MI_VENC_DropHeadRecords(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE hHandle, MI_U32 u32Count,
                                     MI_VENC_Stream_t *pstStream)
{
    MI_U32                              i;
    MI_VENC_ReleaseStream_t             stReleaseStream;
    MI_VENC_RingPoolReleaseHeadRecord_t stReleaseRecord;

    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;
    for (i = 0; i < u32Count; i++)
    {
        stReleaseRecord.VeDev    = VeDev;
        stReleaseRecord.s32ChnId = VeChn;
        stReleaseRecord.hHandle  = hHandle;
        if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD, &stReleaseRecord) != MI_SUCCESS)
        {
            VENC_ERR("dev%d chn%d release head record failed\n", VeDev, VeChn);
        }
        if (i == 0)
        {
            pstStream->hMiSys = 0;
            if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream) != MI_SUCCESS)
            {
                VENC_ERR("dev%d chn%d release stream failed\n", VeDev, VeChn);
            }
        }
    }
}

static MI_S32 _MI_VENC_WaitHeadRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RingPoolGetHeadRecord_t *pstRecord,
                                      MI_U32 *pu32MaxMsToWait, MI_BOOL *pbGone)
{
    MI_U32 *pu32Gen = &g_au32ChnGen[VeDev >= VENC_FIRST_JPEG_DEV][VeChn];
    MI_U32 u32Gen   = *pu32Gen;
    MI_S32 s32Ret;
    MI_U32 u32WaitMs;
    MI_U32 u32RetryCnt = 0;

    while (1)
    {
        u32WaitMs                 = *pu32MaxMsToWait;
        pstRecord->u32MaxMsToWait = VENC_MIN(u32WaitMs, VENC_WAIT_STEP_MS);
        s32Ret                    = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_GET_HEAD, pstRecord);
        *pu32MaxMsToWait          = VENC_MAX(u32WaitMs, VENC_WAIT_STEP_MS) - VENC_WAIT_STEP_MS;
        if (s32Ret == MI_SUCCESS || u32WaitMs <= VENC_WAIT_STEP_MS || u32RetryCnt++ == VENC_GET_STREAM_RETRY)
        {
            return s32Ret;
        }

        _MI_VENC_UnlockChn(VeDev, VeChn);
        CamOsUsSleep(1);
        if (u32RetryCnt % 100 == 0)
        {
            VENC_WRN("dev%d chn%d has waited %us for a stream, %us left\n", VeDev, VeChn,
                     u32RetryCnt * VENC_WAIT_STEP_MS / 1000, *pu32MaxMsToWait / 1000);
        }
        if (_MI_VENC_LockChn(VeDev, VeChn) == NULL)
        {
            *pbGone = TRUE;
            return MI_ERR_VENC_UNEXIST;
        }
        if (*pu32Gen != u32Gen) /* another channel with the same number */
        {
            _MI_VENC_UnlockChn(VeDev, VeChn);
            *pbGone = TRUE;
            return MI_ERR_VENC_UNEXIST;
        }
    }
}

MI_S32 MI_VENC_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32                          s32Ret;
    MI_U32                          i;
    MI_U32                          u32MaxMsToWait = s32MilliSec;
    MI_U32                          u32RefType     = 0;
    MI_BOOL                         bGone          = FALSE;
    MI_VENC_ModType_e               eModType;
    MI_VENC_GetStream_t             stGetStream;
    MI_VENC_RingPoolGetHeadRecord_t stRecord;
    MI_VENC_Pack_t *                pstPack;
    _MI_VENC_UsrChnInfo_t *         pstChnInfo;
    _MI_VENC_RingPoolInfo_t *       pstRingPoolInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStream);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    if (s32MilliSec < -1)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstStream->pstPack == NULL || pstStream->u32PackCount == 0)
    {
        pstStream->u32Seq = 1013;
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo = _MI_VENC_LockChn(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }

    pstRingPoolInfo = &pstChnInfo->stRingPoolInfo;
    if (_MI_VENC_InitRingPool(VeDev, VeChn, pstRingPoolInfo) != MI_SUCCESS)
    {
        pstStream->u32Seq = 1028;
        _MI_VENC_UnlockChn(VeDev, VeChn);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    memset(&stGetStream, 0, sizeof(stGetStream));
    stGetStream.VeDev = VeDev;
    stGetStream.VeChn = VeChn;
    memset(&stRecord, 0, sizeof(stRecord));
    stRecord.VeDev    = VeDev;
    stRecord.s32ChnId = VeChn;
    stRecord.hHandle  = pstRingPoolInfo->hHandle;

    i = 0;
    do
    {
        s32Ret = _MI_VENC_WaitHeadRecord(VeDev, VeChn, &stRecord, &u32MaxMsToWait, &bGone);
        if (bGone) /* and not locked */
        {
            return s32Ret;
        }
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT_DROP;
        }

        pstPack          = &pstStream->pstPack[i++];
        pstPack->phyAddr = stRecord.PA;
        pstPack->pu8Addr = (MI_U8 *)pstRingPoolInfo->VA + (MI_VIRT)(stRecord.PA - pstRingPoolInfo->PA);
        _MI_VENC_FlushCache(pstPack->pu8Addr, stRecord.u32Length);
        pstStream->hMiSys  = (MI_VIRT)pstPack->pu8Addr;
        pstStream->u32Seq  = stRecord.u64SeqNum;
        pstPack->u32Len    = stRecord.u32Length;
        pstPack->u64PTS    = stRecord.u64Pts;
        pstPack->u32Offset = 0;
        pstPack->u32DataNum = 0;
        pstPack->bFrameEnd  = stRecord.u64ExtFlags & 0x1;
        pstPack->asackInfo[0].u32SliceId = ++pstChnInfo->u32ChnFrameSliceId;
        eModType                         = (stRecord.u64ExtFlags >> 1) & 0x7;
        if (pstPack->bFrameEnd)
        {
            pstChnInfo->u32ChnFrameSliceId = 0;
            u32RefType                     = (stRecord.u64ExtFlags >> 4) & 0x7;
            pstPack->s32PocNum             = stRecord.s32PocNum;
            pstPack->u32Gradient           = stRecord.u32Gradient;
        }
        if (pstPack->bFrameEnd || eModType == E_MI_VENC_MODTYPE_JPEGE)
        {
            pstPack->u8FrameQP = stRecord.u8PicQP;
        }
        if (eModType == E_MI_VENC_MODTYPE_JPEGE)
        {
            pstStream->stJpegInfo.u32Qfactor = stRecord.u8PicQP;
        }
        if (stRecord.bEndOfStream)
        {
            pstPack->bFrameEnd |= 0x2;
        }
        stGetStream.stStream.u32PackCount += stRecord.u32Length;
    } while (!pstPack->bFrameEnd && i < pstStream->u32PackCount);

    if (eModType == E_MI_VENC_MODTYPE_H264E)
    {
        stGetStream.stStream.stH264Info.eRefType = u32RefType;
    }
    else if (eModType == E_MI_VENC_MODTYPE_H265E || eModType == E_MI_VENC_MODTYPE_AV1)
    {
        stGetStream.stStream.stH265Info.eRefType = u32RefType;
    }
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
        case E_MI_VENC_MODTYPE_AV1:
            pstStream->stH265Info = stGetStream.stStream.stH265Info;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstStream->stJpegInfo = stGetStream.stStream.stJpegInfo;
            break;
        default:
            break;
    }
    _MI_VENC_UnlockChn(VeDev, VeChn);

    return MI_SUCCESS;

EXIT_DROP:
    _MI_VENC_DropHeadRecords(VeDev, VeChn, pstRingPoolInfo->hHandle, i, pstStream);
    _MI_VENC_UnlockChn(VeDev, VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32                              s32Ret;
    MI_U32                              i;
    MI_VENC_ReleaseStream_t             stReleaseStream;
    MI_VENC_RingPoolReleaseHeadRecord_t stReleaseRecord;
    _MI_VENC_UsrChnInfo_t *             pstChnInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStream);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    if (!pstStream->hMiSys)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    pstChnInfo = _MI_VENC_LockChn(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }

    stReleaseRecord.VeDev    = VeDev;
    stReleaseRecord.s32ChnId = VeChn;
    stReleaseRecord.hHandle  = pstChnInfo->stRingPoolInfo.hHandle;
    if (stReleaseRecord.hHandle == 0)
    {
        pstStream->u32Seq = 1230;
        _MI_VENC_UnlockChn(VeDev, VeChn);
        return MI_SUCCESS;
    }
    if (pstStream->pstPack == NULL)
    {
        VENC_ERR("chn%u pstPack is null\n", VeChn);
        _MI_VENC_UnlockChn(VeDev, VeChn);
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstStream->u32PackCount == 0)
    {
        VENC_ERR("chn%u pack count is zero\n", VeChn);
    }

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
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_FRAME, &stReleaseRecord);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD, &stReleaseRecord);
        }
        if (s32Ret != MI_SUCCESS)
        {
            _MI_VENC_UnlockChn(VeDev, VeChn);
            return s32Ret;
        }
#ifndef CHIP_IFORD
        if (pstStream->pstPack[i].bFrameEnd)
        {
            break;
        }
#endif
    }
    pstStream->hMiSys = 0;
    _MI_VENC_UnlockChn(VeDev, VeChn);

    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream);
}

MI_S32 MI_VENC_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_InsertUserData_t stInsertUserData;
    MI_SYS_Share_t stShare;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;
    MI_U32 u32Line = CamOsGetCacheLineSize();
    MI_U32 u32Offset;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_VENC_UNDEFINED;
#endif

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pu8Data);

    stInsertUserData.VeDev = VeDev;
    stInsertUserData.VeChn = VeChn;
    stInsertUserData.u8Data = pu8Data;
    stInsertUserData.u32Len = u32Len;
#ifdef CHIP_IFORD
    if (!MI_SYS_ENV_NEEDS_SHARE(eRunEnv))
        return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);

    stShare.pVirAddr = NULL;
    stShare.phyAddr = 0;
    if (MI_SYS_MMA_Alloc(0, NULL, u32Len, &stShare.phyAddr) != MI_SUCCESS)
        return MI_ERR_VENC_ILLEGAL_PARAM;
    if (MI_SYS_Mmap(stShare.phyAddr, u32Len, &stShare.pVirAddr, TRUE) != MI_SUCCESS || !stShare.phyAddr)
    {
        MI_SYS_MMA_Free(0, stShare.phyAddr);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    memcpy(stShare.pVirAddr, pu8Data, u32Len);
    stInsertUserData.u8Data = (MI_U8 *)(MI_VIRT)stShare.phyAddr;
    u32Offset = (MI_VIRT)stShare.pVirAddr % u32Line;
    if (MI_SYS_FlushInvCache((MI_U8 *)stShare.pVirAddr - u32Offset,
                             (u32Len + u32Offset + u32Line - 1) / u32Line * u32Line) != MI_SUCCESS)
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    else
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);
    MI_SYS_Munmap(stShare.pVirAddr, u32Len);
    MI_SYS_MMA_Free(0, stShare.phyAddr);
#else
    if (!u32Len || !MI_SYS_IsBesideRtos())
        return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);

    if (MI_SYS_ShareData(&stShare, pu8Data, u32Len) != E_MI_SYS_SHARE_OK)
        return MI_ERR_VENC_ILLEGAL_PARAM;
    stInsertUserData.u8Data = (MI_U8 *)(MI_VIRT)stShare.phyAddr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);
    MI_SYS_UnshareData(&stShare);
#endif

    return s32Ret;
}

MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetMaxStreamCnt_t stSetMaxStreamCnt;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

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
    MI_S32                 s32Ret;
    MI_VENC_RequestIdr_t   stRequestIdr;
    _MI_VENC_UsrChnInfo_t *pstChnInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    pstChnInfo = _MI_VENC_LockChn(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }

    memset(&stRequestIdr, 0, sizeof(stRequestIdr));
    stRequestIdr.VeDev    = VeDev;
    stRequestIdr.VeChn    = VeChn;
    stRequestIdr.bInstant = bInstant;
    s32Ret                = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_REQUEST_IDR, &stRequestIdr);
    _MI_VENC_UnlockChn(VeDev, VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_GetFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                   s32Fd;
    MI_VENC_GetPollData_t    stGetPollData;
    _MI_VENC_UsrChnInfo_t *  pstChnInfo;
    _MI_VENC_RingPoolInfo_t *pstRingPoolInfo;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    pstRingPoolInfo = &pstChnInfo->stRingPoolInfo;
    if (pstRingPoolInfo->bFdOpened)
    {
        return pstRingPoolInfo->s32Fd;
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
    if (MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_POLL_DATA, &stGetPollData) != MI_SUCCESS
        || ioctl(s32Fd, 0, stGetPollData.pPrivateData))
    {
        VENC_ERR("dev%d chn%d set poll data failed\n", VeDev, VeChn);
        close(s32Fd);
        return -1;
    }
    pstRingPoolInfo->s32Fd     = s32Fd;
    pstRingPoolInfo->bFdOpened = TRUE;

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

MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetRoiBgFrameRate_t stSetRoiBgFrameRate;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstRoiBgFrmRate);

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
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Entropy_t stSetH264Entropy;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264EntropyEnc);

    stSetH264Entropy.VeDev = VeDev;
    stSetH264Entropy.VeChn = VeChn;
    stSetH264Entropy.stH264EntropyEnc = *pstH264EntropyEnc;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_H264_ENTROPY, &stSetH264Entropy);

    return s32Ret;
}

MI_S32 MI_VENC_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetH264Entropy_t stGetH264Entropy;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264EntropyEnc);

    memset(&stGetH264Entropy, 0, sizeof(stGetH264Entropy));
    stGetH264Entropy.VeDev = VeDev;
    stGetH264Entropy.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_H264_ENTROPY, &stGetH264Entropy);
    if (s32Ret == MI_SUCCESS)
    {
        *pstH264EntropyEnc = stGetH264Entropy.stH264EntropyEnc;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetH264Dblk_t stSetH264Dblk;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstH264Dblk);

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
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetInputSourceConfig_t stSetInputSourceConfig;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstInputSourceConfig);

    stSetInputSourceConfig.VeDev = VeDev;
    stSetInputSourceConfig.VeChn = VeChn;
    stSetInputSourceConfig.stInputSourceConfig = *pstInputSourceConfig;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_INPUT_SOURCE_CONFIG, &stSetInputSourceConfig);

    return s32Ret;
}

MI_S32 MI_VENC_AllocCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, void **ppCpuAddr)
{
    MI_S32                    s32Ret;
    MI_U32                    i;
    void *                    pVirAddr;
    MI_VENC_CustomMaps_t      stCustomMaps;
    MI_VENC_CustomMap_t       stFreeMap;
    _MI_VENC_UsrChnInfo_t *   pstChnInfo;
    _MI_VENC_CustomMapInfo_t *pstCustomMap;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pPhyAddr);
    MI_VENC_CHECK_PARAM(VeDev, VeChn, ppCpuAddr);

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    if (CamOsMutexLock(&pstChnInfo->stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    pstCustomMap = &pstChnInfo->stCustomMap;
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
            s32Ret = MI_SYS_Mmap(stCustomMaps.phyAddr[i], stCustomMaps.u32MaxSize, &pVirAddr, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                VENC_ERR("map custom map failed\n");
                goto EXIT;
            }
            pstCustomMap->phyAddr[i] = stCustomMaps.phyAddr[i];
            pstCustomMap->virAddr[i] = pVirAddr;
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
    VENC_ERR("no free custom map\n");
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

    pstChnInfo = _MI_VENC_GetChnInfo(VeDev, VeChn);
    if (pstChnInfo == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    if (CamOsMutexLock(&pstChnInfo->stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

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
    VENC_WRN("not supported\n");

    return MI_SUCCESS;
}

MI_S32 MI_VENC_ReleaseHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    return MI_SUCCESS;
}

MI_S32 MI_VENC_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_VENC_SetAdvCustRcAttr_t stSetAdvCustRcAttr;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAdvCustRcAttr);

    if (_MI_VENC_GetChnInfo(VeDev, VeChn) == NULL)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    stSetAdvCustRcAttr.VeDev           = VeDev;
    stSetAdvCustRcAttr.VeChn           = VeChn;
    stSetAdvCustRcAttr.stAdvCustRcAttr = *pstAdvCustRcAttr;

    return MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_ADV_CUST_RC_ATTR, &stSetAdvCustRcAttr);
}

MI_S32 MI_VENC_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetIntraRefresh_t stSetIntraRefresh;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstIntraRefresh);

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
    MI_VENC_IOCTL_DeBreathCfg_t stDeBreathCfg;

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
    MI_VENC_IOCTL_DeBreathCfg_t stDeBreathCfg;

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
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_GetAv1TileSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1TileSplit_t *pstTileSplit)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_SetAv1Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Dblk_t *pstAv1Dblk)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_GetAv1Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Dblk_t *pstAv1Dblk)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_SetAv1Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Vui_t *pstAv1Vui)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_GetAv1Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamAv1Vui_t *pstAv1Vui)
{
    return MI_ERR_VENC_UNDEFINED;
}
