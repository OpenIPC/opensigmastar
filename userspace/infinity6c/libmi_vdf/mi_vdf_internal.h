#ifndef _MI_VDF_INTERNAL_H_
#define _MI_VDF_INTERNAL_H_

#include <stddef.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"

#ifdef CHIP_IFORD
#include "mi_sys.h"
#include "mi_shadow.h"
#include "mi_vdf.h"

#define MI_VG_POINT_MAX MAX_NUMBER

typedef MI_MD_IMG64_t MI_VDF_MdImg_t;
typedef MI_OD_IMG64_t MI_VDF_OdImg_t;
typedef MI_U64 MI_VDF_ImgCast_t;
typedef MI_U64 MI_VDF_ImgPhy_t;

#define VDF_PHY(img) (img).u64PhyAddr
#define VDF_PHY_NAME "u64PhyAddr"
#define VDF_IMG_NAME "u64PhyAddr"
#define VDF_PHY_FMT  "0x%llx"
#define VDF_BUF_FMT  "%lld"

#define VDF_MD_RUN MI_MD_Run64
#define VDF_MD_SAD MI_MD_ComputeImageSAD64
#define VDF_OD_RUN MI_OD_Run64
#else
typedef struct
{
    long long nSec;
    long long nNanoSec;
} CamOsTimespec_t;

void CamOsGetMonotonicTime(CamOsTimespec_t *ptRes);
void CamOsUsSleep(unsigned int nUsec);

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

struct CamOsListHead_t
{
    struct CamOsListHead_t *pNext, *pPrev;
};

#define CAM_OS_LIST_POISON1 ((void *)0x100)
#define CAM_OS_LIST_POISON2 ((void *)0x200)

#define CAM_OS_LIST_ENTRY(ptr, type, member)               \
    ({                                                     \
        void *__mptr = (void *)(ptr);                      \
        (type *)((char *)__mptr - offsetof(type, member)); \
    })

#define CAM_OS_LIST_FIRST_ENTRY(ptr, type, member) CAM_OS_LIST_ENTRY((ptr)->pNext, type, member)

static inline void CAM_OS_INIT_LIST_HEAD(struct CamOsListHead_t *pList)
{
    pList->pNext = pList;
    pList->pPrev = pList;
}

static inline void _CAM_OS_LIST_ADD(struct CamOsListHead_t *pNew, struct CamOsListHead_t *pPrev,
                                    struct CamOsListHead_t *pNext)
{
    pNext->pPrev = pNew;
    pNew->pNext = pNext;
    pNew->pPrev = pPrev;
    pPrev->pNext = pNew;
}

static inline void CAM_OS_LIST_ADD(struct CamOsListHead_t *pNew, struct CamOsListHead_t *head)
{
    _CAM_OS_LIST_ADD(pNew, head, head->pNext);
}

static inline void CAM_OS_LIST_ADD_TAIL(struct CamOsListHead_t *pNew, struct CamOsListHead_t *head)
{
    _CAM_OS_LIST_ADD(pNew, head->pPrev, head);
}

static inline void _CAM_OS_LIST_DEL(struct CamOsListHead_t *pPrev, struct CamOsListHead_t *pNext)
{
    pNext->pPrev = pPrev;
    pPrev->pNext = pNext;
}

static inline void CAM_OS_LIST_DEL(struct CamOsListHead_t *pEntry)
{
    _CAM_OS_LIST_DEL(pEntry->pPrev, pEntry->pNext);
    pEntry->pNext = CAM_OS_LIST_POISON1;
    pEntry->pPrev = CAM_OS_LIST_POISON2;
}

static inline int CAM_OS_LIST_EMPTY(const struct CamOsListHead_t *head)
{
    return head->pNext == head;
}

typedef void *MD_HANDLE;
typedef void *OD_HANDLE;
typedef void *MI_VG_HANDLE;

typedef enum MDMB_MODE_E
{
    MDMB_MODE_MB_4x4 = 0,
    MDMB_MODE_MB_8x8 = 1,
    MDMB_MODE_MB_16x16 = 2,
    MDMB_MODE_BUTT
} MDMB_MODE_e;

typedef enum MDSAD_OUT_CTRL_E
{
    MDSAD_OUT_CTRL_16BIT_SAD = 0,
    MDSAD_OUT_CTRL_8BIT_SAD = 1,
    MDSAD_OUT_CTRL_BUTT
} MDSAD_OUT_CTRL_e;

typedef enum MDALG_MODE_E
{
    MDALG_MODE_FG = 0,
    MDALG_MODE_SAD = 1,
    MDALG_MODE_FRAMEDIFF = 2,
    MDALG_MODE_BUTT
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

typedef struct MI_MD_IMG_s
{
    void *pu32PhyAddr;
    uint8_t *pu8VirAddr;
} MI_MD_IMG_t;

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
    OD_COLOR_MAX
} ODColor_e;

typedef enum
{
    OD_WINDOW_1X1 = 0,
    OD_WINDOW_2X2,
    OD_WINDOW_3X3,
    OD_WINDOW_MAX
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

typedef struct MI_OD_IMG_s
{
    void *pu32PhyAddr;
    uint8_t *pu8VirAddr;
} MI_OD_IMG_t;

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

#define MI_VG_POINT_MAX 10
#define MI_VG_RET_SUCCESS 0

typedef enum _VgFunction
{
    VG_VIRTUAL_GATE = 2,
    VG_REGION_INVASION = 3
} VgFunction;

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
    MI_VG_Point_t reg_coor[MI_VG_POINT_MAX];
} MI_VgRegion_t;

typedef struct _MI_VgSet_t
{
    float object_size_thd;
    uint16_t line_number;
    uint8_t indoor;
    MI_VG_Point_t fp[MI_VG_POINT_MAX];
    MI_VG_Point_t sp[MI_VG_POINT_MAX];
    MI_VG_Point_t fdp[MI_VG_POINT_MAX];
    MI_VG_Point_t sdp[MI_VG_POINT_MAX];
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
    int32_t alarm[MI_VG_POINT_MAX];
    int32_t alarm_cnt;
    MI_VgBoundingBox_t bounding_box[20];
} MI_VgResult_t;

typedef struct _MI_VgDebug_t
{
    uint16_t background_state;
    uint32_t version;
    uint32_t debug_object_size;
    uint32_t debug_state;
    MI_VG_Point_t dfp[MI_VG_POINT_MAX];
    MI_VG_Point_t dsp[MI_VG_POINT_MAX];
    MI_VG_Point_t dfdp[MI_VG_POINT_MAX];
    MI_VG_Point_t dsdp[MI_VG_POINT_MAX];
} MI_VgDebug_t;

uint32_t MI_MD_GetLibVersion(void);
MD_HANDLE MI_MD_Init(MI_MD_static_param_t *static_param, MI_MD_param_t *param);
void MI_MD_Uninit(MD_HANDLE handle);
int32_t MI_MD_Run(MD_HANDLE handle, const MI_MD_IMG_t *pImage);
int32_t MI_MD_SetParam(MD_HANDLE handle, MI_MD_param_t *param);
int32_t MI_MD_GetParam(MD_HANDLE handle, MI_MD_param_t *param);
int32_t MI_MD_GetMBResult(MD_HANDLE handle, uint8_t *result_img, uint32_t *result_len);
int32_t MI_MD_ComputeImageSAD(MD_HANDLE handle, const MI_MD_IMG_t *pImage, MDSAD_DATA_t *sad_data);
int32_t MI_MD_CCL(MD_HANDLE handle, MDCCL_ctrl_t *pCclCtrl, MDOBJ_DATA_t *ccobj);

uint32_t MI_OD_GetLibVersion(void);
OD_HANDLE MI_OD_Init(MI_OD_static_param_t *static_param, MI_OD_param_t *param);
int32_t MI_OD_Run(OD_HANDLE odHandle, const MI_OD_IMG_t *yImage);
int32_t MI_OD_GetWindowResult(OD_HANDLE odHandle, uint8_t col, uint8_t row);
int32_t MI_OD_SetAttr(OD_HANDLE odHandle, MI_OD_param_t *param);
int32_t MI_OD_GetAttr(OD_HANDLE odHandle, MI_OD_param_t *param);
void MI_OD_Uninit(OD_HANDLE odHandle);

MI_VG_HANDLE MI_VG_Init(MI_VgSet_t *vg_user_info, uint16_t width, uint16_t height);
int32_t MI_VG_Uninit(MI_VG_HANDLE vg_handle);
int32_t MI_VG_SetFunction(MI_VgSet_t *vg_user_info, uint8_t function_state);
int32_t MI_VG_SetObjSizeThd(MI_VgSet_t *vg_user_info, float size_thd);
int32_t MI_VG_SetScene(MI_VgSet_t *vg_user_info, int8_t scene);
int32_t MI_VG_SetLineNumber(MI_VgSet_t *vg_user_info, uint16_t lineno);
int32_t MI_VG_SetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno);
int32_t MI_VG_SetRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate);
int32_t MI_VG_Run(MI_VG_HANDLE vg_handle, uint8_t *_ucMask);
int32_t MI_VG_GetResult(MI_VG_HANDLE vg_handle, MI_VgResult_t *cross_alarm);
int32_t MI_VG_GetDebugInfo(MI_VG_HANDLE vg_handle, MI_VgDebug_t *debug_info);

#define MI_VDF_CHANNEL_MAX 16
#define MI_VDF_MD_RST_BUF_NUM_MAX 8
#define MI_VDF_OD_RST_BUF_NUM_MAX 16

#define MI_ERR_VDF_ILLEGAL_PARAM MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)
#define MI_ERR_VDF_EXIST MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_EXIST)
#define MI_ERR_VDF_UNEXIST MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_UNEXIST)
#define MI_ERR_VDF_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)
#define MI_ERR_VDF_NOT_CONFIG MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_CONFIG)
#define MI_ERR_VDF_NOT_SUPPORT MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_SUPPORT)
#define MI_ERR_VDF_NOT_PERM MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_PERM)
#define MI_ERR_VDF_NOMEM MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOMEM)
#define MI_ERR_VDF_NOBUF MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOBUF)
#define MI_ERR_VDF_BUF_EMPTY MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_EMPTY)
#define MI_ERR_VDF_BUSY MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUSY)
#define MI_ERR_VDF_NOT_INIT MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_INIT)
#define MI_ERR_VDF_INITED MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INITED)
#define MI_ERR_VDF_NOT_ENABLE MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_ENABLE)
#define MI_ERR_VDF_NOT_DISABLE MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_DISABLE)
#define MI_ERR_VDF_CHN_NOT_STARTED MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NOT_STARTED)
#define MI_ERR_VDF_CHN_NOT_STOPED MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NOT_STOPED)
#define MI_ERR_VDF_CHN_NO_CONTENT MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NO_CONTENT)
#define MI_ERR_VDF_FAILED MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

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
    E_MI_VDF_WORK_MODE_MD = 0,
    E_MI_VDF_WORK_MODE_OD,
    E_MI_VDF_WORK_MODE_VG,
    E_MI_VDF_WORK_MODE_MAX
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

typedef struct MI_VDF_DebugInfo_s
{
    MI_VDF_WorkMode_e enWorkMode;
    union
    {
        MI_VgDebug_t stVgDebugInfo;
    };
} MI_VDF_DebugInfo_t;

typedef MI_MD_IMG_t MI_VDF_MdImg_t;
typedef MI_OD_IMG_t MI_VDF_OdImg_t;
typedef MI_U32 MI_VDF_ImgCast_t;
typedef void *MI_VDF_ImgPhy_t;

#define VDF_PHY(img) (img).pu32PhyAddr
#define VDF_PHY_NAME "pu32PhyAddr"
#define VDF_IMG_NAME "pPhyAddr"
#define VDF_PHY_FMT  "%p"
#define VDF_BUF_FMT  "%ld"

#define VDF_MD_RUN MI_MD_Run
#define VDF_MD_SAD MI_MD_ComputeImageSAD
#define VDF_OD_RUN MI_OD_Run
#endif

#ifdef CHIP_IFORD
typedef struct MI_VDF_IMG_s
{
    MI_U64 u64PhyAddr;
    MI_U8 *pu8VirAddr;
} MI_VDF_IMG_t;
#else
typedef struct MI_VDF_IMG_s
{
    void *pu32PhyAddr;
    MI_U8 *pu8VirAddr;
} MI_VDF_IMG_t;
#endif

typedef struct MI_VDF_ImgStl_s
{
    MI_VDF_IMG_t image;
    MI_U64 u64Pts;
    MI_SYS_BUF_HANDLE hInputBufHandle;
    struct CamOsListHead_t list;
} MI_VDF_ImgStl_t;

typedef struct MI_VDF_BufferQueue_s
{
    struct CamOsListHead_t list;
    int queue_buf_count;
} MI_VDF_BufferQueue_t;

typedef enum
{
    E_MI_VDF_STATUS_DESTROY = 0,
    E_MI_VDF_STATUS_CREATED,
    E_MI_VDF_STATUS_START,
    E_MI_VDF_STATUS_STOP,
    E_MI_VDF_STATUS_MAX,
} MI_VDF_ChnStauts_e;

typedef struct MI_VDF_ChnInfo_s
{
    MI_VDF_ChnStauts_e eStatus;
    void *phandle;
    MI_U8 u8FrameCnt;
    MI_U8 u8FrameInterval;
    MI_U32 u32YImageSize;
    MI_U32 u32InGetCnt;
    MI_U32 u32InGetFailCnt;
    MI_U32 u32InDropCnt;
    MI_U32 u32InDoneCnt;
    MI_U32 u32InGetLastCnt;
    MI_FLOAT u32InFps;
    MI_U32 u32OutGetCnt;
    MI_U32 u32OutGetFailCnt;
    MI_U32 u32OutDropCnt;
    MI_U32 u32OutDoneCnt;
    MI_U32 u32OutGetLastCnt;
    MI_FLOAT u32OutFps;
    MI_U32 u32RstGetCnt;
    MI_U32 u32RstGetFailCnt;
    MI_U32 u32RstDropCnt;
    MI_U32 u32RstPutCnt;
    MI_VDF_BufferQueue_t stImageQ;
    MI_VDF_ChnAttr_t stAttr;
} MI_VDF_ChnInfo_t;

typedef struct MI_VDF_SrcMgr_s
{
    MI_BOOL bInited;
    MI_BOOL bEnable[E_MI_VDF_WORK_MODE_MAX];
    MI_BOOL bVdfGetYuvImageTaskExit;
    MI_BOOL bVdfClacRstTaskExit[E_MI_VDF_WORK_MODE_MAX];
    MI_BOOL bHasImg[E_MI_VDF_WORK_MODE_MAX];
    MI_U32 u32MdVersion;
    MI_U32 u32OdVersion;
    MI_U32 u32VgVersion;
    MI_VDF_ChnInfo_t stChnInfo[MI_VDF_CHANNEL_MAX];
    CamOsMutex_t mutexVDFChn[MI_VDF_CHANNEL_MAX];
    CamOsCondition_t condVDFAccessImg;
    MI_S8 version[64];
} MI_VDF_SrcMgr_t;

typedef struct MI_VDF_ProcDebug_s
{
    MI_U32 u32DebugLevel;
    MI_BOOL bEnCheckPoint;
    MI_BOOL bEnSelfChecking;
    MI_BOOL bEnLibsDebug;
    MI_U32 u32DumpImageNum[MI_VDF_CHANNEL_MAX];
    MI_S8 DumpImagePath[128];
    MI_U32 u32ChkPoint[5];
    MI_U32 u32RunCnt[5];
} MI_VDF_ProcDebug_t;

#ifndef CHIP_IFORD
MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SYS_SetChnOutputPortDepth(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth,
                                    MI_U32 u32BufQueueDepth);

MI_S32 MI_SHADOW_RegisterDev(MI_SHADOW_RegisterDevParams_t *pstDevParams, MI_HANDLE *phShadow);
MI_S32 MI_SHADOW_UnRegisterDev(MI_HANDLE hShadow);
MI_S32 MI_SHADOW_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig,
                                  MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SHADOW_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo,
                                 MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SHADOW_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SHADOW_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SHADOW_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs);
MI_S32 MI_SHADOW_EnableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId);
MI_S32 MI_SHADOW_DisableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId);
MI_S32 MI_SHADOW_EnableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_DisableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_EnableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_DisableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                        MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_VDF_Init(void);
MI_S32 MI_VDF_Uninit(void);
MI_S32 MI_VDF_CreateChn(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_DestroyChn(MI_VDF_CHANNEL VdfChn);
MI_S32 MI_VDF_SetChnAttr(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_GetChnAttr(MI_VDF_CHANNEL VdfChn, MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_EnableSubWindow(MI_VDF_CHANNEL VdfChn, MI_U8 u8Col, MI_U8 u8Row, MI_U8 u8Enable);
MI_S32 MI_VDF_Run(MI_VDF_WorkMode_e enWorkMode);
MI_S32 MI_VDF_Stop(MI_VDF_WorkMode_e enWorkMode);
MI_S32 MI_VDF_GetResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult, MI_S32 s32MilliSec);
MI_S32 MI_VDF_PutResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult);
MI_S32 MI_VDF_GetLibVersion(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion);
MI_S32 MI_VDF_GetDebugInfo(MI_VDF_CHANNEL VdfChn, MI_VDF_DebugInfo_t *pstDebugInfo);
#endif

#endif
