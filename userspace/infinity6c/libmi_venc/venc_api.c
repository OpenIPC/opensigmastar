#define MI_MODULE_NAME "venc"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "venc_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define MI_VENC_CREATE_CHN                    _IOW('i', 2, MI_VENC_CreateChn_t)
#define MI_VENC_DESTROY_CHN                   _IOW('i', 3, MI_VENC_DestoryChn_t)
#define MI_VENC_RESET_CHN                     _IOW('i', 4, MI_VENC_ResetChn_t)
#define MI_VENC_START_RECV_PIC                _IOW('i', 5, MI_VENC_StartRecvPic_t)
#define MI_VENC_START_RECV_PIC_EX             _IOW('i', 6, MI_VENC_StartRecvPicEx_t)
#define MI_VENC_STOP_RECV_PIC                 _IOW('i', 7, MI_VENC_StopRecvPic_t)
#define MI_VENC_QUERY                         _IOWR('i', 8, MI_VENC_Query_t)
#define MI_VENC_SET_CHN_ATTR                  _IOW('i', 9, MI_VENC_SetChnAttr_t)
#define MI_VENC_GET_CHN_ATTR                  _IOWR('i', 10, MI_VENC_GetChnAttr_t)
#define MI_VENC_GET_STREAM                    _IOWR('i', 11, MI_VENC_GetStream_t)
#define MI_VENC_RELEASE_STREAM                _IOW('i', 12, MI_VENC_ReleaseStream_t)
#define MI_VENC_INSERT_USER_DATA              _IOW('i', 13, MI_VENC_InsertUserData_t)
#define MI_VENC_SET_MAX_STREAM_CNT            _IOW('i', 14, MI_VENC_SetMaxStreamCnt_t)
#define MI_VENC_GET_MAX_STREAM_CNT            _IOWR('i', 15, MI_VENC_GetMaxStreamCnt_t)
#define MI_VENC_REQUEST_IDR                   _IOW('i', 16, MI_VENC_RequestIdr_t)
#define MI_VENC_ENABLE_IDR                    _IOW('i', 17, MI_VENC_EnableIdr_t)
#define MI_VENC_GET_POLL_DATA                 _IOWR('i', 20, MI_VENC_GetPollData_t)
#define MI_VENC_PUT_POLL_DATA                 _IOW('i', 21, MI_VENC_PutPollData_t)
#define MI_VENC_SET_ROI_CFG                   _IOW('i', 22, MI_VENC_SetRoiCfg_t)
#define MI_VENC_GET_ROI_CFG                   _IOWR('i', 23, MI_VENC_GetRoiCfg_t)
#define MI_VENC_SET_ROI_BG_FRAME_RATE         _IOW('i', 24, MI_VENC_SetRoiBgFrameRate_t)
#define MI_VENC_GET_ROI_BG_FRAME_RATE         _IOWR('i', 25, MI_VENC_GetRoiBgFrameRate_t)
#define MI_VENC_SET_H264_SLICE_SPLIT          _IOW('i', 26, MI_VENC_SetH264SliceSplit_t)
#define MI_VENC_GET_H264_SLICE_SPLIT          _IOWR('i', 27, MI_VENC_GetH264SliceSplit_t)
#define MI_VENC_SET_H264_TRANS                _IOW('i', 32, MI_VENC_SetH264Trans_t)
#define MI_VENC_GET_H264_TRANS                _IOWR('i', 33, MI_VENC_GetH264Trans_t)
#define MI_VENC_SET_H264_ENTROPY              _IOW('i', 34, MI_VENC_SetH264Entropy_t)
#define MI_VENC_GET_H264_ENTROPY              _IOWR('i', 35, MI_VENC_GetH264Entropy_t)
#define MI_VENC_SET_H264_DBLK                 _IOW('i', 36, MI_VENC_SetH264Dblk_t)
#define MI_VENC_GET_H264_DBLK                 _IOWR('i', 37, MI_VENC_GetH264Dblk_t)
#define MI_VENC_SET_H264_VUI                  _IOW('i', 38, MI_VENC_SetH264Vui_t)
#define MI_VENC_GET_H264_VUI                  _IOWR('i', 39, MI_VENC_GetH264Vui_t)
#define MI_VENC_SET_H265_SLICE_SPLIT          _IOW('i', 40, MI_VENC_SetH265SliceSplit_t)
#define MI_VENC_GET_H265_SLICE_SPLIT          _IOWR('i', 41, MI_VENC_GetH265SliceSplit_t)
#define MI_VENC_SET_H265_TRANS                _IOW('i', 46, MI_VENC_SetH265Trans_t)
#define MI_VENC_GET_H265_TRANS                _IOWR('i', 47, MI_VENC_GetH265Trans_t)
#define MI_VENC_SET_H265_DBLK                 _IOW('i', 48, MI_VENC_SetH265Dblk_t)
#define MI_VENC_GET_H265_DBLK                 _IOWR('i', 49, MI_VENC_GetH265Dblk_t)
#define MI_VENC_SET_H265_VUI                  _IOW('i', 50, MI_VENC_SetH265Vui_t)
#define MI_VENC_GET_H265_VUI                  _IOWR('i', 51, MI_VENC_GetH265Vui_t)
#define MI_VENC_SET_JPEG_PARAM                _IOW('i', 52, MI_VENC_SetJpegParam_t)
#define MI_VENC_GET_JPEG_PARAM                _IOWR('i', 53, MI_VENC_GetJpegParam_t)
#define MI_VENC_SET_RC_PARAM                  _IOW('i', 54, MI_VENC_SetRcParam_t)
#define MI_VENC_GET_RC_PARAM                  _IOWR('i', 55, MI_VENC_GetRcParam_t)
#define MI_VENC_SET_REF_PARAM                 _IOW('i', 56, MI_VENC_SetRefParam_t)
#define MI_VENC_GET_REF_PARAM                 _IOWR('i', 57, MI_VENC_GetRefParam_t)
#define MI_VENC_GET_CROP                      _IOWR('i', 58, MI_VENC_GetCrop_t)
#define MI_VENC_SET_CROP                      _IOW('i', 59, MI_VENC_SetCrop_t)
#define MI_VENC_SET_FRAME_LOST_STRATEGY       _IOW('i', 60, MI_VENC_SetFrameLostStrategy_t)
#define MI_VENC_GET_FRAME_LOST_STRATEGY       _IOWR('i', 61, MI_VENC_GetFrameLostStrategy_t)
#define MI_VENC_SET_SUPER_FRAME_CFG           _IOW('i', 62, MI_VENC_SetSuperFrameCfg_t)
#define MI_VENC_GET_SUPER_FRAME_CFG           _IOWR('i', 63, MI_VENC_GetSuperFrameCfg_t)
#define MI_VENC_SET_RC_PRIORITY               _IOW('i', 64, MI_VENC_SetRcPriority_t)
#define MI_VENC_GET_RC_PRIORITY               _IOWR('i', 65, MI_VENC_GetRcPriority_t)
#define MI_VENC_GET_RING_POOL_HANDLE          _IOWR('i', 66, MI_VENC_RingPoolGetHandle_t)
#define MI_VENC_RING_POOL_GET_RING_POOL_INFO  _IOWR('i', 67, MI_VENC_RingPoolGetInfo_t)
#define MI_VENC_RING_POOL_GET_HEAD_RECORD     _IOWR('i', 69, MI_VENC_RingPoolGetHeadRecord_t)
#define MI_VENC_RING_POOL_RELEASE_HEAD_RECORD _IOW('i', 72, MI_VENC_RingPoolReleaseHeadRecord_t)
#define MI_VENC_SET_INPUT_SOURCE_CONFIG       _IOW('i', 73, MI_VENC_SetInputSourceConfig_t)
#define MI_VENC_ALLOC_CUSTOM_MAPS             _IOWR('i', 74, MI_VENC_CustomMaps_t)
#define MI_VENC_GET_ASYNC_CUSTOM_MAP          _IOW('i', 75, MI_VENC_CustomMap_t)
#define MI_VENC_APPLY_CUSTOM_MAP              _IOW('i', 76, MI_VENC_CustomMap_t)
#define MI_VENC_SET_ADV_CUST_RC_ATTR          _IOW('i', 77, MI_VENC_SetAdvCustRcAttr_t)
#define MI_VENC_GET_LAST_HISTO_STATIC_INFO    _IOWR('i', 78, MI_VENC_GetLastHistoStaticInfo_t)
#define MI_VENC_SET_SMART_DET_INFO            _IOW('i', 80, MI_VENC_SetSmartDetInfo_t)
#define MI_VENC_SET_INTRA_REFRESH             _IOW('i', 81, MI_VENC_SetIntraRefresh_t)
#define MI_VENC_GET_INTRA_REFRESH             _IOWR('i', 82, MI_VENC_GetIntraRefresh_t)
#define MI_VENC_CREATE_DEV                    _IOW('i', 83, MI_VENC_CreateDev_t)
#define MI_VENC_DESTROY_DEV                   _IOW('i', 84, MI_VENC_DestroyDev_t)
#define MI_VENC_SET_SMART_VIDEO_CODING        _IOW('i', 85, MI_VENC_SetSmartVideoCoding_t)
#define MI_VENC_GET_SMART_VIDEO_CODING        _IOWR('i', 86, MI_VENC_GetSmartVideoCoding_t)

#define VENC_MAX_DEV_NUM        10
#define VENC_MAX_CHN_NUM        64
#define VENC_MAX_NALU_NUM       8
#define VENC_MAX_NALU_PARSE_LEN 1800
#define VENC_STOP_RECV_RETRY    300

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

#define MI_VENC_CHECK_POINTER(ptr)                  \
    do                                              \
    {                                               \
        if ((ptr) == NULL)                          \
        {                                           \
            VENC_ERR("%s is null pointer\n", #ptr); \
            return MI_ERR_VENC_NULL_PTR;            \
        }                                           \
    } while (0)

MI_S32 MI_SYS_Mmap(MI_U64 phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_VENC_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_GetFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_MODULE_DEFINE()

typedef struct
{
    MI_HANDLE hHandle;
    MI_S32    s32Fd;
    MI_PHY    PA;
    void *    VA;
    MI_U32    u32Size;
} _MI_VENC_RingPoolInfo_t;

typedef struct
{
    _MI_VENC_RingPoolInfo_t stRingPoolInfo;
    MI_U32                  u32ChnFrameSliceId;
    CamOsMutex_t            stMutex;
    CamOsMutex_t            stCustomMapMutex;
    CamOsMutex_t            stFrameHistoMutex;
} _MI_VENC_UsrChnInfo_t;

typedef struct
{
    MI_BOOL bEnabelHistoStaticInfo;
    MI_U32  u32MaxCustMapSize;
    MI_PHY  phyAddr[VENC_CUST_MAP_NUM];
    void *  virAddr[VENC_CUST_MAP_NUM];
    MI_BOOL bAvailable[VENC_CUST_MAP_NUM];
} _MI_VENC_CustomMapInfo_t;

typedef struct
{
    MI_U16 u16DevUseCnt;
} MI_VENC_IoctlModuleInfo_t;

static MI_VENC_IoctlModuleInfo_t      g_stVencModuleInfo;
static _MI_VENC_UsrChnInfo_t          g_astUsrChnInfo[VENC_MAX_DEV_NUM][VENC_MAX_CHN_NUM];
static _MI_VENC_CustomMapInfo_t       g_astCustomMap[VENC_MAX_DEV_NUM][VENC_MAX_CHN_NUM];
static MI_VENC_FrameHistoStaticInfo_t g_astFrameHistoStaticInfo[VENC_MAX_DEV_NUM][VENC_MAX_CHN_NUM];

MI_S32 MI_VENC_CreateDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32              s32Ret = MI_SUCCESS;
    MI_VENC_CreateDev_t stCreateDev;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_POINTER(pstInitParam);

    if (_MI_WRAPPER_DEVICE_Open(TRUE) < 0)
    {
        return E_MI_ERR_FAILED;
    }

    stCreateDev.VeDev       = VeDev;
    stCreateDev.stInitParam = *pstInitParam;
    s32Ret                  = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_DEV, &stCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stVencModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_VENC_DestroyDev(MI_VENC_DEV VeDev)
{
    MI_S32                s32Ret = MI_SUCCESS;
    MI_VENC_DestroyDev_t  stDestroyDev;
    MI_VENC_PutPollData_t stPutPollData;
    int                   i = 0;

    MI_VENC_CHECK_DEV(VeDev);

    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        if (g_astUsrChnInfo[VeDev][i].stRingPoolInfo.s32Fd > 0)
        {
            stPutPollData.VeDev = VeDev;
            stPutPollData.VeChn = i;
            MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_PUT_POLL_DATA, &stPutPollData);
            close(g_astUsrChnInfo[VeDev][i].stRingPoolInfo.s32Fd);
        }
        memset(&g_astUsrChnInfo[VeDev][i].stRingPoolInfo, 0, sizeof(_MI_VENC_RingPoolInfo_t));
    }

    stDestroyDev.VeDev = VeDev;
    s32Ret             = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DESTROY_DEV, &stDestroyDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stVencModuleInfo.u16DevUseCnt--;
    }
    if (g_stVencModuleInfo.u16DevUseCnt == 0)
    {
        MI_S32 s32CloseRet = MI_SYSCALL_CLOSE();

        if (s32Ret == MI_SUCCESS)
            s32Ret = s32CloseRet;
    }

    return s32Ret;
}

MI_S32 MI_VENC_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                s32Ret = MI_SUCCESS;
    MI_VENC_CreateChn_t   stCreateChn;
    MI_S32                s32Fd = -1;
    MI_VENC_GetPollData_t stGetPollData;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAttr);

    CamOsMutexInit(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
    CamOsMutexInit(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
    CamOsMutexInit(&g_astUsrChnInfo[VeDev][VeChn].stFrameHistoMutex);
    stCreateChn.VeDev = VeDev;
    stCreateChn.VeChn = VeChn;
    stCreateChn.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_SUCCESS)
    {
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle = 0;
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.PA      = 0;
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA      = NULL;
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size = 0;
        s32Fd                                                = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.s32Fd;
        if (s32Fd <= 0)
        {
            s32Fd = MI_VENC_GetFd(VeDev, VeChn);
        }
        if (s32Fd > 0)
        {
            memset(&stGetPollData, 0, sizeof(stGetPollData));
            stGetPollData.VeDev = VeDev;
            stGetPollData.VeChn = VeChn;
            MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_POLL_DATA, &stGetPollData);
            ioctl(s32Fd, 0, stGetPollData.pPrivateData);
        }
    }
    else if (s32Ret == MI_ERR_VENC_EXIST)
    {
        s32Ret = MI_SUCCESS;
    }
    g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId = 0;

    return s32Ret;
}

MI_S32 MI_VENC_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    CamOsMutexInit(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
    CamOsMutexInit(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
    CamOsMutexInit(&g_astUsrChnInfo[VeDev][VeChn].stFrameHistoMutex);
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle = 0;
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.PA = 0;
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA = NULL;
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size = 0;

    s32Ret = MI_VENC_StartRecvPic(VeDev, VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_FreeCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32CustMapIdx = 0;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    for (s32CustMapIdx = 0; s32CustMapIdx < VENC_CUST_MAP_NUM; s32CustMapIdx++)
    {
        if (g_astCustomMap[VeDev][VeChn].virAddr[s32CustMapIdx])
        {
            s32Ret = MI_SYS_Munmap(g_astCustomMap[VeDev][VeChn].virAddr[s32CustMapIdx], g_astCustomMap[VeDev][VeChn].u32MaxCustMapSize);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
                return s32Ret;
            }
        }
        g_astCustomMap[VeDev][VeChn].virAddr[s32CustMapIdx] = NULL;
        g_astCustomMap[VeDev][VeChn].phyAddr[s32CustMapIdx] = 0;
        g_astCustomMap[VeDev][VeChn].bAvailable[s32CustMapIdx] = FALSE;
    }
    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DestoryChn_t stDestroyChn;
    MI_VENC_PutPollData_t stPutPollData;
    MI_S32 s32Fd = -1;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    stDestroyChn.VeDev = VeDev;
    stDestroyChn.VeChn = VeChn;

    MI_VENC_FreeCustomMap(VeDev, VeChn);

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA)
    {
        MI_SYS_FlushInvCache(g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA, g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size);
        s32Ret = MI_SYS_Munmap(g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA, g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
            return -1;
        }
    }
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle = 0;
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.PA = 0;
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA = NULL;
    g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size = 0;

    s32Fd = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.s32Fd;
    if (s32Fd > 0)
    {
        stPutPollData.VeDev = VeDev;
        stPutPollData.VeChn = VeChn;
        MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_PUT_POLL_DATA, &stPutPollData);
    }
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_DESTROY_CHN, &stDestroyChn);
    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
    if (s32Ret == MI_ERR_VENC_BUSY)
    {
        return s32Ret;
    }
    CamOsMutexDestroy(&g_astUsrChnInfo[VeDev][VeChn].stFrameHistoMutex);
    CamOsMutexDestroy(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
    CamOsMutexDestroy(&g_astUsrChnInfo[VeDev][VeChn].stMutex);

    g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId = 0;

    return s32Ret;
}

MI_S32 MI_VENC_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ResetChn_t stResetChn;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    stResetChn.VeDev = VeDev;
    stResetChn.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RESET_CHN, &stResetChn);

    return s32Ret;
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

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStream);

    if (s32MilliSec < -1)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstStream->pstPack == NULL || pstStream->u32PackCount == 0)
    {
        pstStream->u32Seq = 824;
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
    MI_U32 u32GotHeadRecordIdx = 0;

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    memset(&stRingPoolInfo, 0, sizeof(stRingPoolInfo));
    memset(&stRingPoolHandle, 0, sizeof(stRingPoolHandle));
    stRingPoolHandle.VeDev = VeDev;
    stRingPoolHandle.u32ChnId = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_RING_POOL_HANDLE, &stRingPoolHandle);
    if (s32Ret != MI_SUCCESS)
    {
        pstStream->u32Seq = 846;
        CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle == 0)
    {
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }
    else
    {
        if (g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle != stRingPoolHandle.hHandle)
        {
            if (g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA)
            {
                s32Ret = MI_SYS_Munmap(g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA,
                                       g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size);
                if (s32Ret != MI_SUCCESS)
                {
                    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
                    return -1;
                }
            }
            g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA = NULL;
            g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size = 0;
        }
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }

    if (g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA == NULL)
    {
        stRingPoolInfo.hHandle = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle;
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_GET_RING_POOL_INFO, &stRingPoolInfo);
        if (s32Ret == MI_SUCCESS)
        {
            g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.PA = stRingPoolInfo.PA;
            g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.u32Size = stRingPoolInfo.u32Length;
            s32Ret = MI_SYS_Mmap(stRingPoolInfo.PA, stRingPoolInfo.u32Length, &g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA,
                                 TRUE);
        }
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
            return -1;
        }
        MI_SYS_FlushInvCache(g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA, stRingPoolInfo.u32Length);
    }

    stRingPoolRecord.u32MaxMsToWait = s32MilliSec;
    stRingPoolRecord.hHandle = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle;
    stRingPoolRecord.VeDev = VeDev;
    stRingPoolRecord.s32ChnId = VeChn;

    do
    {
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_GET_HEAD_RECORD, &stRingPoolRecord);
        if (s32Ret != MI_SUCCESS)
        {
            for (u32GotHeadRecordIdx = 0; u32GotHeadRecordIdx < i; u32GotHeadRecordIdx++)
            {
                stRingPoolReleaseRecord.hHandle = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle;
                stRingPoolReleaseRecord.VeDev = VeDev;
                stRingPoolReleaseRecord.s32ChnId = VeChn;
                MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
                if (u32GotHeadRecordIdx == 0)
                {
                    pstStream->hMiSys = 0;
                    MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream);
                }
            }
            break;
        }

        pVirAddr = (MI_U8 *)g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.VA
                   + (stRingPoolRecord.PA - g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.PA);
        MI_SYS_FlushInvCache(pVirAddr, stRingPoolRecord.u32Length);
        pstStream->hMiSys = (MI_SYS_BUF_HANDLE)pVirAddr;

        pstStream->u32Seq = stRingPoolRecord.u64SeqNum;
        eModType = (stRingPoolRecord.u64ExtFlags >> 1) & 0x7;
        if (stRingPoolRecord.u64ExtFlags & 0x1)
        {
            pstStream->pstPack[i].bFrameEnd = TRUE;
            g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId++;
            pstStream->pstPack[i].asackInfo[0].u32SliceId = g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId;
            g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId = 0;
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
            g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId++;
            pstStream->pstPack[i].asackInfo[0].u32SliceId = g_astUsrChnInfo[VeDev][VeChn].u32ChnFrameSliceId;
            pstStream->pstPack[i].bFrameEnd = FALSE;
        }

        pstStream->pstPack[i].phyAddr = stRingPoolRecord.PA;
        pstStream->pstPack[i].pu8Addr = (MI_U8 *)pVirAddr;
        pstStream->pstPack[i].u32Len = stRingPoolRecord.u32Length;
        pstStream->pstPack[i].u64PTS = stRingPoolRecord.u64Pts;
        pstStream->pstPack[i].u32Offset = 0;
        pstStream->pstPack[i].u32DataNum = 0;
        if (eModType == E_MI_VENC_MODTYPE_JPEGE)
        {
            pstStream->pstPack[i].u8FrameQP = stRingPoolRecord.u8PicQP;
            pstStream->stJpegInfo.u32Qfactor = stRingPoolRecord.u8PicQP;
        }

        if (stRingPoolRecord.bEndOfStream)
        {
            pstStream->pstPack[i].bFrameEnd |= 0x2;
        }

        if (i == 0)
        {
            s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_STREAM, &stGetStream);
            if (s32Ret != MI_SUCCESS)
            {
                stRingPoolReleaseRecord.hHandle = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle;
                stRingPoolReleaseRecord.VeDev = VeDev;
                stRingPoolReleaseRecord.s32ChnId = VeChn;
                MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
                pstStream->hMiSys = 0;
                MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream);
                CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);

                return s32Ret;
            }

            s32Ret = _MI_VENC_ParseNalu(eModType, pstStream, (MI_U8 *)pVirAddr);
            if (s32Ret != MI_SUCCESS)
            {
                stRingPoolReleaseRecord.hHandle = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle;
                stRingPoolReleaseRecord.VeDev = VeDev;
                stRingPoolReleaseRecord.s32ChnId = VeChn;
                MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
                pstStream->hMiSys = 0;
                MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream);
                CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);

                return s32Ret;
            }
        }
    } while (!pstStream->pstPack[i++].bFrameEnd && i < pstStream->u32PackCount);

    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ReleaseStream_t stReleaseStream;
    MI_U32 u32PackIdx = 0;
    MI_VENC_RingPoolReleaseHeadRecord_t stRingPoolReleaseRecord;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstStream);

    if (!pstStream->hMiSys)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    memset(&stReleaseStream, 0, sizeof(stReleaseStream));
    stReleaseStream.VeDev = VeDev;
    stReleaseStream.VeChn = VeChn;

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle == 0)
    {
        pstStream->u32Seq = 1140;
        CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
        return s32Ret;
    }

    if (pstStream->pstPack == NULL)
    {
        VENC_ERR("chn%u pstPack is null\n", VeChn);
        CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstStream->u32PackCount == 0)
    {
        VENC_ERR("chn%u pack count is zero\n", VeChn);
    }
    stRingPoolReleaseRecord.hHandle = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.hHandle;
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
            VENC_WRN("pstPack[%d] has reset zero\n", u32PackIdx);
        }
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RING_POOL_RELEASE_HEAD_RECORD, &stRingPoolReleaseRecord);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);
            return s32Ret;
        }
        if (pstStream->pstPack[u32PackIdx].bFrameEnd)
        {
            break;
        }
    }

    pstStream->hMiSys = 0;
    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);

    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_RELEASE_STREAM, &stReleaseStream);

    return s32Ret;
}

MI_S32 MI_VENC_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_InsertUserData_t stInsertUserData;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pu8Data);

    stInsertUserData.VeDev = VeDev;
    stInsertUserData.VeChn = VeChn;
    stInsertUserData.u8Data = pu8Data;
    stInsertUserData.u32Len = u32Len;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_INSERT_USER_DATA, &stInsertUserData);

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
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_RequestIdr_t stRequestIdr;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stMutex) != CAM_OS_OK)
    {
        VENC_ERR("chn%d\n", VeChn);
        return MI_ERR_VENC_NOT_PERM;
    }
    memset(&stRequestIdr, 0, sizeof(stRequestIdr));
    stRequestIdr.VeDev = VeDev;
    stRequestIdr.VeChn = VeChn;
    stRequestIdr.bInstant = bInstant;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_REQUEST_IDR, &stRequestIdr);
    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stMutex);

    return s32Ret;
}

MI_S32 MI_VENC_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_EnableIdr_t stEnableIdr;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stEnableIdr, 0, sizeof(stEnableIdr));
    stEnableIdr.VeDev = VeDev;
    stEnableIdr.VeChn = VeChn;
    stEnableIdr.bEnableIdr = bEnableIdr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_ENABLE_IDR, &stEnableIdr);

    return s32Ret;
}

MI_S32 MI_VENC_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd = -1;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stChnPort, 0, sizeof(stChnPort));
    stChnPort.eModId = E_MI_MODULE_ID_VENC;
    stChnPort.u32ChnId = VeChn;
    stChnPort.u32DevId = VeDev;

    s32Fd = g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.s32Fd;
    if (s32Fd > 0)
    {
        return s32Fd;
    }
    else
    {
        s32Fd = open("/dev/mi_poll", O_RDWR);
        if (s32Fd < 0)
        {
            return -1;
        }
        g_astUsrChnInfo[VeDev][VeChn].stRingPoolInfo.s32Fd = s32Fd;
    }


    return s32Fd;
}

MI_S32 MI_VENC_CloseFd(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    return s32Ret;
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

MI_S32 MI_VENC_SetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetSmartVideoCoding_t stSetSmartVideoCoding;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSmartVideoCoding);

    memset(&stSetSmartVideoCoding, 0, sizeof(stSetSmartVideoCoding));
    stSetSmartVideoCoding.VeDev = VeDev;
    stSetSmartVideoCoding.VeChn = VeChn;
    stSetSmartVideoCoding.stVencSvc = *pstSmartVideoCoding;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_SMART_VIDEO_CODING, &stSetSmartVideoCoding);

    return s32Ret;
}

MI_S32 MI_VENC_GetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetSmartVideoCoding_t stGetSmartVideoCoding;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSmartVideoCoding);

    memset(&stGetSmartVideoCoding, 0, sizeof(stGetSmartVideoCoding));
    stGetSmartVideoCoding.VeDev = VeDev;
    stGetSmartVideoCoding.VeChn = VeChn;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_SMART_VIDEO_CODING, &stGetSmartVideoCoding);
    if (s32Ret == MI_SUCCESS)
    {
        *pstSmartVideoCoding = stGetSmartVideoCoding.stVencSvc;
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

MI_S32 MI_VENC_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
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

MI_S32 MI_VENC_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    VENC_ERR("dev%u chn%d\n not support\n", VeDev, VeChn);

    return MI_ERR_VENC_NOT_SUPPORT;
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
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CustMapIndex = 0;
    MI_VENC_CustomMaps_t stCustomMaps;
    MI_PHY phyAddr = 0;
    void *virAddr = NULL;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pPhyAddr);
    MI_VENC_CHECK_POINTER(ppCpuAddr);

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (g_astCustomMap[VeDev][VeChn].phyAddr[0] == 0)
    {
        memset(&stCustomMaps, 0, sizeof(stCustomMaps));
        stCustomMaps.VeDev = VeDev;
        stCustomMaps.VeChn = VeChn;
        s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_ALLOC_CUSTOM_MAPS, &stCustomMaps);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
            return s32Ret;
        }

        g_astCustomMap[VeDev][VeChn].u32MaxCustMapSize = stCustomMaps.u32MaxSize;
        for (u32CustMapIndex = 0; u32CustMapIndex < VENC_CUST_MAP_NUM; u32CustMapIndex++)
        {
            phyAddr = stCustomMaps.phyAddr[u32CustMapIndex];

            s32Ret = MI_SYS_Mmap(phyAddr, g_astCustomMap[VeDev][VeChn].u32MaxCustMapSize, &virAddr, FALSE);
            if (s32Ret == MI_SUCCESS)
            {
                g_astCustomMap[VeDev][VeChn].phyAddr[u32CustMapIndex] = phyAddr;
                g_astCustomMap[VeDev][VeChn].virAddr[u32CustMapIndex] = virAddr;
                g_astCustomMap[VeDev][VeChn].bAvailable[u32CustMapIndex] = TRUE;
                DBG_INFO("phyAddr %llu virAddr : %p bAvailable %d \n", g_astCustomMap[VeDev][VeChn].phyAddr[u32CustMapIndex],
                         g_astCustomMap[VeDev][VeChn].virAddr[u32CustMapIndex], g_astCustomMap[VeDev][VeChn].bAvailable[u32CustMapIndex]);
            }
            else
            {
                VENC_ERR("Mmap addr error:%x\n", s32Ret);
                while (u32CustMapIndex--)
                {
                    MI_SYS_Munmap(g_astCustomMap[VeDev][VeChn].virAddr[u32CustMapIndex],
                                  g_astCustomMap[VeDev][VeChn].u32MaxCustMapSize);
                    g_astCustomMap[VeDev][VeChn].virAddr[u32CustMapIndex] = NULL;
                    g_astCustomMap[VeDev][VeChn].phyAddr[u32CustMapIndex] = 0;
                    g_astCustomMap[VeDev][VeChn].bAvailable[u32CustMapIndex] = FALSE;
                }
                CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
                return s32Ret;
            }
        }
    }

    if (g_astCustomMap[VeDev][VeChn].bAvailable[0] == TRUE)
    {
        *pPhyAddr = g_astCustomMap[VeDev][VeChn].phyAddr[0];
        *ppCpuAddr = g_astCustomMap[VeDev][VeChn].virAddr[0];
    }
    else if (g_astCustomMap[VeDev][VeChn].bAvailable[1] == TRUE)
    {
        *pPhyAddr = g_astCustomMap[VeDev][VeChn].phyAddr[1];
        *ppCpuAddr = g_astCustomMap[VeDev][VeChn].virAddr[1];
    }
    else
    {
        VENC_ERR("MI_ERR_VENC_BUF_FULL \n");
        s32Ret = MI_ERR_VENC_BUF_FULL;
    }
    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY PhyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_CustomMap_t stApplyMap;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    memset(&stApplyMap, 0, sizeof(stApplyMap));
    stApplyMap.VeDev = VeDev;
    stApplyMap.VeChn = VeChn;
    stApplyMap.phyAddr = PhyAddr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_ASYNC_CUSTOM_MAP, &stApplyMap);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_VENC_BUSY;
    }

    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_APPLY_CUSTOM_MAP, &stApplyMap);

    if (CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex) != CAM_OS_OK)
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (s32Ret == MI_SUCCESS)
    {
        if (g_astCustomMap[VeDev][VeChn].phyAddr[0] == PhyAddr)
        {
            g_astCustomMap[VeDev][VeChn].bAvailable[1] = TRUE;
            g_astCustomMap[VeDev][VeChn].bAvailable[0] = FALSE;
        }
        else if (g_astCustomMap[VeDev][VeChn].phyAddr[1] == PhyAddr)
        {
            g_astCustomMap[VeDev][VeChn].bAvailable[0] = TRUE;
            g_astCustomMap[VeDev][VeChn].bAvailable[1] = FALSE;
        }
        else
        {
            CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);
            return MI_ERR_VENC_BADADDR;
        }
    }
    CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stCustomMapMutex);

    return s32Ret;
}

MI_S32 MI_VENC_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t **ppFrmHistoStaticInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_GetLastHistoStaticInfo_t stGetLastHistoStaticInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, ppFrmHistoStaticInfo);

    *ppFrmHistoStaticInfo = &g_astFrameHistoStaticInfo[VeDev][VeChn];
    memset(&stGetLastHistoStaticInfo, 0, sizeof(stGetLastHistoStaticInfo));
    stGetLastHistoStaticInfo.VeDev = VeDev;
    stGetLastHistoStaticInfo.VeChn = VeChn;
    if (g_astCustomMap[VeDev][VeChn].bEnabelHistoStaticInfo == FALSE)
    {
        VENC_ERR("MI_VENC_GetLastHistoStaticInfo not config \n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_GET_LAST_HISTO_STATIC_INFO, &stGetLastHistoStaticInfo);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMutexLock(&g_astUsrChnInfo[VeDev][VeChn].stFrameHistoMutex);
        memcpy(&g_astFrameHistoStaticInfo[VeDev][VeChn], &stGetLastHistoStaticInfo.stFrameHistoStaticInfo,
               sizeof(MI_VENC_FrameHistoStaticInfo_t));
        CamOsMutexUnlock(&g_astUsrChnInfo[VeDev][VeChn].stFrameHistoMutex);
    }

    return s32Ret;
}

MI_S32 MI_VENC_ReleaseHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_DEV(VeDev);
    MI_VENC_CHECK_CHN(VeChn);

    return s32Ret;
}

MI_S32 MI_VENC_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetAdvCustRcAttr_t stSetAdvCustRcAttr;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstAdvCustRcAttr);

    stSetAdvCustRcAttr.VeDev = VeDev;
    stSetAdvCustRcAttr.VeChn = VeChn;
    stSetAdvCustRcAttr.stAdvCustRcAttr = *pstAdvCustRcAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_ADV_CUST_RC_ATTR, &stSetAdvCustRcAttr);
    if (s32Ret == MI_SUCCESS)
    {
        g_astCustomMap[VeDev][VeChn].bEnabelHistoStaticInfo = stSetAdvCustRcAttr.stAdvCustRcAttr.bEnabelHistoStaticInfo;
    }

    return s32Ret;
}

MI_S32 MI_VENC_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_SetSmartDetInfo_t stSetSmartDetInfo;

    MI_VENC_CHECK_PARAM(VeDev, VeChn, pstSmartDetInfo);

    stSetSmartDetInfo.VeDev = VeDev;
    stSetSmartDetInfo.VeChn = VeChn;
    stSetSmartDetInfo.stSmartDetInfo = *pstSmartDetInfo;
    s32Ret = MI_SYSCALL(MI_SOC_ID(VeDev), MI_VENC_SET_SMART_DET_INFO, &stSetSmartDetInfo);

    return s32Ret;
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
