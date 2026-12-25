#ifndef _MI_SED_INTERNAL_H_
#define _MI_SED_INTERNAL_H_

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sed_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ive.h"
#include "mi_scl_datatype.h"
#include "mi_venc_datatype.h"
#include "ipu/maruko/mi_ipu_datatype.h"

typedef struct
{
    long long nSec;
    long long nNanoSec;
} CamOsTimespec_t;

typedef struct
{
    pthread_mutex_t tMutex;
    pthread_cond_t tCondition;
} CamOsCondition_t;

#define CamOsConditionInit(ptCondition)                      \
    ({                                                       \
        pthread_condattr_t cattr;                            \
        pthread_condattr_init(&cattr);                       \
        pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC);  \
        pthread_cond_init(&(ptCondition)->tCondition, &cattr); \
        pthread_mutex_init(&(ptCondition)->tMutex, NULL);    \
    })

#define CamOsConditionDeinit(ptCondition)                \
    ({                                                   \
        pthread_cond_destroy(&(ptCondition)->tCondition); \
        pthread_mutex_destroy(&(ptCondition)->tMutex);   \
    })

#define CamOsConditionWakeUpAll(ptCondition)               \
    ({                                                     \
        pthread_mutex_lock(&(ptCondition)->tMutex);        \
        pthread_cond_broadcast(&(ptCondition)->tCondition); \
        pthread_mutex_unlock(&(ptCondition)->tMutex);      \
    })

#define __CamOsConditionTimedWait(ptCondition, condition, timeout_ms)                                          \
    ({                                                                                                         \
        int __ret = 1;                                                                                         \
        struct timespec max_wait;                                                                              \
        long long nano_sec = 0;                                                                                \
        clock_gettime(CLOCK_MONOTONIC, &max_wait);                                                             \
        nano_sec = ((timeout_ms) * 1000000LL) + max_wait.tv_nsec;                                              \
        max_wait.tv_sec += (nano_sec / 1000000000LL);                                                          \
        max_wait.tv_nsec = nano_sec % 1000000000LL;                                                            \
        pthread_mutex_lock(&(ptCondition)->tMutex);                                                            \
        while (!(condition))                                                                                   \
        {                                                                                                      \
            if (0 != pthread_cond_timedwait(&(ptCondition)->tCondition, &(ptCondition)->tMutex, &max_wait))    \
            {                                                                                                  \
                __ret = (condition);                                                                           \
                break;                                                                                         \
            }                                                                                                  \
        }                                                                                                      \
        pthread_mutex_unlock(&(ptCondition)->tMutex);                                                          \
        __ret;                                                                                                 \
    })

#define CamOsConditionTimedWait(ptCondition, condition, nMsec)       \
    ({                                                               \
        CamOsRet_e __eRet = CAM_OS_OK;                               \
        if (!__CamOsConditionTimedWait(ptCondition, condition, nMsec)) \
        {                                                            \
            __eRet = CAM_OS_TIMEOUT;                                 \
        }                                                            \
        __eRet;                                                      \
    })

typedef enum MDMB_MODE_E
{
    MDMB_MODE_MB_4x4,
    MDMB_MODE_MB_8x8,
    MDMB_MODE_MB_16x16,
    MDMB_MODE_BUTT,
} MDMB_MODE_e;

typedef enum MDSAD_OUT_CTRL_E
{
    MDSAD_OUT_CTRL_16BIT_SAD,
    MDSAD_OUT_CTRL_8BIT_SAD,
    MDSAD_OUT_CTRL_BUTT,
} MDSAD_OUT_CTRL_e;

typedef enum MDALG_MODE_E
{
    MDALG_MODE_FG,
    MDALG_MODE_SAD,
    MDALG_MODE_FRAMEDIFF,
    MDALG_MODE_BUTT,
} MDALG_MODE_e;

typedef struct MDCCL_ctrl_s
{
    uint16_t u16InitAreaThr;
    uint16_t u16Step;
} MDCCL_ctrl_t;

typedef struct MDPoint_s
{
    uint16_t x;
    uint16_t y;
} MDPoint_t;

typedef struct MDROI_s
{
    uint8_t num;
    MDPoint_t pnt[8];
} MDROI_t;

typedef struct MDSAD_DATA_s
{
    void *paddr;
    uint32_t stride;
    MDSAD_OUT_CTRL_e enOutCtrl;
} MDSAD_DATA_t;

typedef struct MDOBJ_s
{
    uint32_t u32Area;
    uint16_t u16Left;
    uint16_t u16Right;
    uint16_t u16Top;
    uint16_t u16Bottom;
} MDOBJ_t;

typedef struct MDOBJ_DATA_s
{
    uint8_t u8RegionNum;
    MDOBJ_t *astRegion;
    uint8_t indexofmaxobj;
    uint32_t areaofmaxobj;
    uint32_t areaoftotalobj;
} MDOBJ_DATA_t;

typedef struct MI_MD_static_param_s
{
    uint16_t width;
    uint16_t height;
    uint8_t color;
    uint32_t stride;
    MDMB_MODE_e mb_size;
    MDSAD_OUT_CTRL_e sad_out_ctrl;
    MDROI_t roi_md;
    MDALG_MODE_e md_alg_mode;
} MI_MD_static_param_t;

typedef struct MI_MD_param_s
{
    uint8_t sensitivity;
    uint16_t learn_rate;
    uint32_t md_thr;
    uint32_t obj_num_max;
    uint8_t LSD_open;
} MI_MD_param_t;

typedef enum
{
    OD_Y = 1,
    OD_COLOR_MAX,
} ODColor_e;

typedef enum
{
    OD_WINDOW_1X1,
    OD_WINDOW_2X2,
    OD_WINDOW_3X3,
    OD_WINDOW_MAX,
} ODWindow_e;

typedef struct ODPoint_s
{
    uint16_t x;
    uint16_t y;
} ODPoint_t;

typedef struct ODROI_s
{
    uint8_t num;
    ODPoint_t pnt[8];
} ODROI_t;

typedef struct MI_OD_static_param_s
{
    uint16_t inImgW;
    uint16_t inImgH;
    uint32_t inImgStride;
    ODColor_e nClrType;
    ODWindow_e div;
    ODROI_t roi_od;
    int32_t alpha;
    int32_t M;
    int32_t MotionSensitivity;
} MI_OD_static_param_t;

typedef struct MI_OD_param_s
{
    int32_t thd_tamper;
    int32_t tamper_blk_thd;
    int32_t min_duration;
} MI_OD_param_t;

typedef struct _VG_Point_t
{
    int32_t x;
    int32_t y;
} MI_VG_Point_t;

typedef struct _VG_Line_t
{
    MI_VG_Point_t px;
    MI_VG_Point_t py;
    MI_VG_Point_t pdx;
    MI_VG_Point_t pdy;
} MI_VgLine_t;

typedef struct _VG_Region_t
{
    MI_VG_Point_t p_one;
    MI_VG_Point_t p_two;
    MI_VG_Point_t p_three;
    MI_VG_Point_t p_four;
    int32_t region_dir;
    int32_t spec_dir_state;
    int32_t point_num;
    MI_VG_Point_t reg_coor[10];
} MI_VgRegion_t;

typedef struct _MI_VgSet_t
{
    float object_size_thd;
    uint16_t line_number;
    uint8_t indoor;
    MI_VG_Point_t fp[10];
    MI_VG_Point_t sp[10];
    MI_VG_Point_t fdp[10];
    MI_VG_Point_t sdp[10];
    uint8_t function_state;
    MI_VG_Point_t first_p;
    MI_VG_Point_t second_p;
    MI_VG_Point_t third_p;
    MI_VG_Point_t fourth_p;
    uint8_t region_direction;
    int32_t magic_number;
    int32_t region_spdir_state;
} MI_VgSet_t;

typedef struct _MI_VgBoundingBox_t
{
    int32_t up;
    int32_t down;
    int32_t left;
    int32_t right;
} MI_VgBoundingBox_t;

typedef struct _MI_VgResult_t
{
    int32_t alarm[10];
    int32_t alarm_cnt;
    MI_VgBoundingBox_t bounding_box[20];
} MI_VgResult_t;

typedef MI_S32 MI_VDF_CHANNEL;

typedef MI_S32 VDF_RESULT_HANDLE;

typedef struct MI_MD_ResultSize_s
{
    MI_U32 u32RstStatusLen;
    MI_U32 u32RstSadLen;
    MI_U32 u32RstObjLen;
} MI_MD_ResultSize_t;

typedef struct MI_VDF_MdAttr_s
{
    MI_U8 u8Enable;
    MI_U8 u8MdBufCnt;
    MI_U8 u8VDFIntvl;
    MI_U32 u32RstBufSize;
    MI_MD_ResultSize_t stSubResultSize;
    MDCCL_ctrl_t ccl_ctrl;
    MI_MD_static_param_t stMdStaticParamsIn;
    MI_MD_param_t stMdDynamicParamsIn;
} MI_VDF_MdAttr_t;

typedef struct MI_VDF_OdAttr_s
{
    MI_U8 u8Enable;
    MI_U8 u8OdBufCnt;
    MI_U8 u8VDFIntvl;
    MI_U32 u32RstBufSize;
    MI_OD_static_param_t stOdStaticParamsIn;
    MI_OD_param_t stOdDynamicParamsIn;
} MI_VDF_OdAttr_t;

typedef struct MI_VDF_VgAttr_s
{
    MI_U8 u8Enable;
    MI_U8 u8VgBufCnt;
    MI_U8 u8VDFIntvl;
    MI_U32 u32RstBufSize;
    MI_U16 width;
    MI_U16 height;
    MI_U16 stride;
    float object_size_thd;
    uint8_t indoor;
    uint8_t function_state;
    uint16_t line_number;
    MI_VgLine_t line[4];
    MI_VgRegion_t vg_region;
    MI_VgSet_t stVgParamsIn;
} MI_VDF_VgAttr_t;

typedef enum
{
    E_MI_VDF_WORK_MODE_MD,
    E_MI_VDF_WORK_MODE_OD,
    E_MI_VDF_WORK_MODE_VG,
    E_MI_VDF_WORK_MODE_MAX,
} MI_VDF_WorkMode_e;

typedef struct MI_VDF_ChnAttr_s
{
    MI_VDF_WorkMode_e enWorkMode;
    union
    {
        MI_VDF_MdAttr_t stMdAttr;
        MI_VDF_OdAttr_t stOdAttr;
        MI_VDF_VgAttr_t stVgAttr;
    };
} MI_VDF_ChnAttr_t;

typedef struct MDRST_STATUS_s
{
    MI_U8 *paddr;
} MDRST_STATUS_t;

typedef struct MI_MD_Result_s
{
    MI_U64 u64Pts;
    MI_U8 u8Enable;
    MI_MD_ResultSize_t stSubResultSize;
    MDRST_STATUS_t *pstMdResultStatus;
    MDSAD_DATA_t *pstMdResultSad;
    MDOBJ_DATA_t *pstMdResultObj;
} MI_MD_Result_t;

typedef struct MI_OD_Result_s
{
    MI_U8 u8Enable;
    MI_U8 u8WideDiv;
    MI_U8 u8HightDiv;
    MI_U8 u8DataLen;
    MI_U64 u64Pts;
    MI_S8 u8RgnAlarm[3][3];
    MI_S8 s8OdStatus;
} MI_OD_Result_t;

typedef MI_VgResult_t MI_VG_Result_t;

typedef struct MI_VDF_Result_s
{
    MI_VDF_WorkMode_e enWorkMode;
    VDF_RESULT_HANDLE handle;
    union
    {
        MI_MD_Result_t stMdResult;
        MI_OD_Result_t stOdResult;
        MI_VG_Result_t stVgResult;
    };
} MI_VDF_Result_t;

MI_S32 MI_VDF_Init(void);
MI_S32 MI_VDF_Uninit(void);
MI_S32 MI_VDF_CreateChn(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_DestroyChn(MI_VDF_CHANNEL VdfChn);
MI_S32 MI_VDF_EnableSubWindow(MI_VDF_CHANNEL VdfChn, MI_U8 u8Col, MI_U8 u8Row, MI_U8 u8Enable);
MI_S32 MI_VDF_Run(MI_VDF_WorkMode_e enWorkMode);
MI_S32 MI_VDF_Stop(MI_VDF_WorkMode_e enWorkMode);
MI_S32 MI_VDF_GetResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult, MI_S32 s32MilliSec);
MI_S32 MI_VDF_PutResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult);

MI_S32 MI_SYS_BindChnPort(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort,
                          MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);
MI_S32 MI_SYS_UnBindChnPort(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
MI_S32 MI_SYS_SetChnOutputPortDepth(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth,
                                    MI_U32 u32BufQueueDepth);
MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SYS_MMA_Alloc(MI_U16 u16SocId, MI_U8 *pstMMAHeapName, MI_U32 u32BlkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_MMA_Free(MI_U16 u16SocId, MI_PHY phyAddr);
MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length);

MI_S32 MI_VENC_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo);

MI_S32 MI_SCL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId,
                                 MI_SCL_OutPortParam_t *pstOutPortParam);

MI_S32 MI_IPU_GetOfflineModeStaticInfo(SerializedReadFunc pReadFunc, char *pReadCtx,
                                       MI_IPU_OfflineModelStaticInfo_t *pStaticInfo);
MI_S32 MI_IPU_CreateDevice(MI_IPU_DevAttr_t *pstDevAttr, SerializedReadFunc pReadFunc, char *pReadCtx, MI_U32 FWSize);
MI_S32 MI_IPU_DestroyDevice(void);
MI_S32 MI_IPU_CreateCHN(MI_IPU_CHN *ptChnId, MI_IPUChnAttr_t *pstChnAttr, SerializedReadFunc pReadFunc, char *pReadCtx);
MI_S32 MI_IPU_DestroyCHN(MI_IPU_CHN u32ChnId);
MI_S32 MI_IPU_GetInOutTensorDesc(MI_IPU_CHN u32ChnId, MI_IPU_SubNet_InputOutputDesc_t *pstDesc);
MI_S32 MI_IPU_GetOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstOutputTensorVector);
MI_S32 MI_IPU_PutOutputTensors(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstOutputTensorVector);
MI_S32 MI_IPU_Invoke(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstInputTensorVector,
                     MI_IPU_TensorVector_t *pstOutputTensorVector);

MI_S32 _MI_SED_AllocateMemory(int size, MI_PHY *phys_addr, uint8_t **virt_addr);
MI_S32 _MI_SED_FreeMemory(uintptr_t phys_addr, uint8_t *virt_addr, int32_t size);
MI_S32 _MI_SED_GetImageSize(MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Height,
                            MI_S32 *pas32ComponentSize);
MI_S32 _MI_SED_FreeImage(MI_IVE_Image_t *pstImage);
MI_S32 _MI_SED_FlushInvCacheImage(MI_IVE_Image_t *pstImage);
void _MI_SED_WorkThread(void *arg);

MI_S32 MI_SED_CreateChn(MI_SED_CHN SedChn, MI_SED_DetectorAttr_t *pstAttr);
MI_S32 MI_SED_DestroyChn(MI_SED_CHN SedChn);
MI_S32 MI_SED_StartDetector(MI_SED_CHN SedChn);
MI_S32 MI_SED_StopDetector(MI_SED_CHN SedChn);
MI_S32 MI_SED_AttachToVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn);
MI_S32 MI_SED_DetachFromVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn);
MI_S32 MI_SED_GetRect(MI_SED_CHN SedChn, MI_SED_RectInfo_t *pstRectInfo);
MI_S32 MI_SED_SetDbgLevel(MI_DBG_LEVEL_e eLevel);

#endif
