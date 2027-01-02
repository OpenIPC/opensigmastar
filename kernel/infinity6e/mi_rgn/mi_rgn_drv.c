#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/sched.h>
#include <linux/wait.h>

#include "cam_os_util_hash.h"
#include "cam_os_condition.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mhal_rgn.h"
#include "mi_print.h"
#include "mi_rgn_internal.h"
#include "mi_rgn_debug.h"

#define MI_RGN_SUPPORT_MAX_GWIN u8SupportMaxGwin
#define MI_RGN_MAX_GWIN 8
#define MI_RGN_DRAW_WORK_INFO_MAX 20
#define MI_RGN_ALIGN_DOWN(x, align) (((x) / (align)) * (align))
#define MI_RGN_ALIGN_UP(x, align) ((((x) + (align) - 1) / (align)) * (align))
#define MI_RGN_GOP_NUM E_MHAL_GOP_TYPE_MAX
#define MI_RGN_MAX_CHN_NUM 64
#define MI_RGN_ATTACHED_OSD_MAX 128
#define MI_RGN_ATTACHED_COVER_MAX 4

#define MI_RGN_LIST_ADD_ORDER(pstNew, pstHead, member, field)                    \
    do                                                                          \
    {                                                                           \
        __typeof__(pstNew) __pos_add_order;                                     \
        CAM_OS_LIST_FOR_EACH_ENTRY(__pos_add_order, pstHead, member)            \
        {                                                                       \
            if (__pos_add_order->field > (pstNew)->field)                       \
                break;                                                          \
        }                                                                       \
        CAM_OS_LIST_ADD_TAIL(&(pstNew)->member, &__pos_add_order->member);      \
    } while (0)

#define MI_RGN_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MI_RGN_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MI_RGN_ABS_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))

#define MI_RGN_PIXFMT_MI2SYS(eMiFmt, eSysFmt)                          \
    do                                                                \
    {                                                                 \
        switch (eMiFmt)                                               \
        {                                                             \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:                      \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_ARGB1555;              \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:                      \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_ARGB4444;              \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_I2:                            \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_I2;                    \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_I4:                            \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_I4;                    \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_I8:                            \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_I8;                    \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:                        \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_RGB565;                \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:                      \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_ARGB8888;              \
                break;                                                \
            default:                                                  \
                eSysFmt = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;            \
                break;                                                \
        }                                                             \
    } while (0)

#define MI_RGN_PIXFMT_MI2MHAL(eMiFmt, eMhalFmt)                       \
    do                                                                \
    {                                                                 \
        switch (eMiFmt)                                               \
        {                                                             \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:                      \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_ARGB1555;          \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:                      \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_ARGB4444;          \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_I2:                            \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_I2;                \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_I4:                            \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_I4;                \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_I8:                            \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_I8;                \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:                        \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_RGB565;            \
                break;                                                \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:                      \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_ARGB8888;          \
                break;                                                \
            default:                                                  \
                eMhalFmt = E_MHAL_RGN_PIXEL_FORMAT_MAX;               \
                break;                                                \
        }                                                             \
    } while (0)

typedef enum
{
    E_MI_RGN_BUF_OPTTYPE_INIT = 0,
    E_MI_RGN_BUF_OPTTYPE_FILL = 1,
    E_MI_RGN_BUF_OPTTYPE_BLIT = 2,
    E_MI_RGN_BUF_OPTTYPE_NULL = 3,
} MI_RGN_BufOptWorkType_e;

typedef enum
{
    E_MI_RGN_FRONT_BUF_IDLE = 0,
    E_MI_RGN_FRONT_BUF_HOLD = 1,
} MI_RGN_ChnPortBufState_e;

struct MI_RGN_FrontBufferInfo_s
{
    MI_RGN_CanvasInfo_t stFront;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bBufSetbyFb;
    MI_BOOL bShow;
};

typedef struct MI_RGN_FrontBufferInfo_s MI_RGN_FrontBufferInfo_t;

struct MI_RGN_FrontBufferDesc_s
{
    struct CamOsListHead_t chPortListDataDesc;
    MI_BOOL bUsed;
    MI_RGN_FrontBufferInfo_t stFrontBuffer;
    MI_U8 u8DescCnt;
    MI_BOOL bUpdate;
    MI_BOOL bSetAttr;
};

typedef struct MI_RGN_FrontBufferDesc_s MI_RGN_FrontBufferDesc_t;

struct MI_RGN_FbMultiData_s
{
    struct CamOsListHead_t multiDatalist;
    MI_RGN_FrontBufferDesc_t stFbDesc;
};

typedef struct MI_RGN_FbMultiData_s MI_RGN_FbMultiData_t;

struct MI_RGN_FbMultiDataHead_s
{
    struct CamOsListHead_t multiDatalist;
    MI_U8 u8MultiListCnt;
    MI_BOOL bDoBuf;
};

typedef struct MI_RGN_FbMultiDataHead_s MI_RGN_FbMultiDataHead_t;

struct MI_RGN_ChPorHeadData_s
{
    struct CamOsListHead_t chPortAttachedOverlayList;
    struct CamOsListHead_t chPortAttachedCoverList;
    MI_U16 u16CoverCnt;
    MI_U16 u16OverlayCnt;
    MI_U16 u16FbUseCnt;
    MI_RGN_Size_t stStretchWindow;
    MI_RGN_Point_t stStretchPoint;
    MI_RGN_Size_t stDstWindow;
    MI_RGN_Point_t stDstPoint;
    MI_BOOL bSetScale;
    MI_BOOL bOff[8];
    MI_RGN_ChnPortBufState_e eBufState;
    MI_BOOL bDoRebuildBuf;
    MI_BOOL bSwapBuf;
    MI_BOOL bFlipBuf;
    MI_BOOL bDelBuf;
    MI_U8 u8ProcessQNum;
    MI_BOOL bMulListSetByUsr;
    MI_U8 u8SetMulListCnt;
    MI_BOOL bDrawWorkDone;
    MI_U8 u8WaitDoneCnt;
    MI_RGN_FbMultiDataHead_t astFbMultiDataHead[8];
    MI_RGN_FrontBufferInfo_t astUpdateFrontBufferInfo[8];
    MI_U8 au8UpdateMulListCnt[8];
    MI_U8 au8UpdateOsdCnt[8];
    CamOsTsem_t gstBlankinglock;
    struct CamOsListHead_t bufDelWorkList;
    mi_rgn_fpVSync fpNotifyVsync;
    void *pVsyncCbPrivateData;
    MI_BOOL bEnableColorKey;
    MI_U32 u32ColorKeyVal;
    mi_rgn_DrawWorkPts_t stDrawWorkPts;
    MI_BOOL bBlitTimeout;
    MI_U16 u16BlitTimeoutCnt;
};

typedef struct MI_RGN_ChPorHeadData_s MI_RGN_ChPorHeadData_t;

struct MI_RGN_ChPortListData_s
{
    struct CamOsListHead_t chPortList;
    MI_U8 u8Id;
    MI_RGN_ChnPort_t stAttachedChnPort;
    MI_RGN_ChnPortParam_t stAttachedChnPortPara;
    MI_RGN_Attr_t stRgnAttr;
    MI_RGN_CanvasInfo_t stBack;
    MI_BOOL bUpdate;
    MI_BOOL bSetAttr;
};

typedef struct MI_RGN_ChPortListData_s MI_RGN_ChPortListData_t;

struct MI_RGN_ChnPortListDataDesc_s
{
    struct CamOsListHead_t chPortListDataDesc;
    MI_U8 u8IdRec;
    MI_RGN_CanvasInfo_t stRgnCanvasRec;
    MI_RGN_ChnPortParam_t stChnPortParaRec;
};

typedef struct MI_RGN_ChnPortListDataDesc_s MI_RGN_ChnPortListDataDesc_t;

struct MI_RGN_BufferInitOptData_s
{
    MI_RGN_CanvasInfo_t stBuffer;
};

typedef struct MI_RGN_BufferInitOptData_s MI_RGN_BufferInitOptData_t;

struct MI_RGN_BufferBlitOptData_s
{
    MI_RGN_CanvasInfo_t stCanvasInfoTo;
    MI_RGN_CanvasInfo_t stCanvasInfoFrom;
    MI_RGN_Point_t stPoint;
};

typedef struct MI_RGN_BufferBlitOptData_s MI_RGN_BufferBlitOptData_t;

struct MI_RGN_BufferFillOptData_s
{
    MI_RGN_CanvasInfo_t stCanvasInfoTo;
    MI_RGN_Size_t stRectSize;
    MI_RGN_Point_t stRectPos;
    MI_U32 u32ColorVal;
};

typedef struct MI_RGN_BufferFillOptData_s MI_RGN_BufferFillOptData_t;

struct MI_RGN_BufferDrawWorkData_t
{
    struct CamOsListHead_t bufOptList;
    MI_RGN_ChPorHeadData_t *pstHeadData;
};

typedef struct MI_RGN_BufferDrawWorkData_t MI_RGN_BufferDrawWorkData_t;

struct MI_RGN_BufferDelWorkData_s
{
    MI_U8 u8ProcessQNum;
    MI_RGN_CanvasInfo_t stBuffer;
};

typedef struct MI_RGN_BufferDelWorkData_s MI_RGN_BufferDelWorkData_t;

struct MI_RGN_BufferOptData_s
{
    struct CamOsListHead_t bufOptList;
    MI_RGN_BufOptWorkType_e eOptType;
    union
    {
        MI_RGN_BufferInitOptData_t stInitOpt;
        MI_RGN_BufferBlitOptData_t stBlitOpt;
        MI_RGN_BufferFillOptData_t stFillOpt;
    };
};

typedef struct MI_RGN_BufferOptData_s MI_RGN_BufferOptData_t;

struct MI_RGN_BufDrawWork_s
{
    struct CamOsListHead_t bufDrawWorkList;
    MI_RGN_BufferDrawWorkData_t stDrawWorkData;
};

typedef struct MI_RGN_BufDrawWork_s MI_RGN_BufDrawWork_t;

struct MI_RGN_BufDelWork_s
{
    struct CamOsListHead_t bufDelWorkList;
    MI_RGN_BufferDelWorkData_t stDelWorkData;
};

typedef struct MI_RGN_BufDelWork_s MI_RGN_BufDelWork_t;

struct MI_RGN_HashMapHeadData_s
{
    struct CamOsHListNode_t stHlistNode;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_ChPorHeadData_t stChnPortHeadData;
};

typedef struct MI_RGN_HashMapHeadData_s MI_RGN_HashMapHeadData_t;

extern MI_SYS_DRV_HANDLE hSysDrvHandle;
extern CamOsAtomic_t _gatInitDrvRefCnt;

static MI_RGN_PaletteTable_t _stPaletteTable;
static MI_U32 _gu32ColorKeyMask;
static CamOsThread gStBufOptWorkThread;
static MI_U8 u8SupportMaxGwin;

static CAM_OS_LIST_HEAD(_gBufWorkQ);
static CamOsTsem_t _gBufWorkQSem;
static CamOsCondition_t _gBufWorkQCond;
static CamOsTsem_t _gBufDoWorkSem;
static CamOsTsem_t _gHeadDataSem;
static struct CamOsHListHead_t _gRgnChnHashMap[256];
static mi_rgn_DrawWorkInfo_t _gastDrawWorkInfo[MI_RGN_DRAW_WORK_INFO_MAX];
static MI_U8 _gu8DrawWorkInfoIndex;
static CamOsTsem_t _gDrawWrokInfoSem;

MI_S32 mi_rgn_MemAllocCnt(void *pAddr, MI_U32 u32Size, MI_BOOL bMode);
MI_S32 mi_rgn_MemFreeCnt(void *pAddr, MI_BOOL bMode);

static inline MI_U8 _mi_rgn_drv_get_max_supported_gwin(void)
{
    MI_U8 u8Ret;

    u8Ret = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_HW_GWIN_CNT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
    if (u8Ret > MI_RGN_MAX_GWIN)
    {
        u8Ret = 0;
    }

    return u8Ret;
}

static MI_U32 _mi_rgn_drv_calpixstride(MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize)
{
    MI_U32 u32PixStrideBytes = 0;
    MI_U32 u32RetBytes = 0;
    MHAL_RGN_GopPixelFormat_e eMhalPixFmt = E_MHAL_RGN_PIXEL_FORMAT_MAX;

    MI_RGN_PTR_CHECK(835, pstSize, MI_SYS_BUG_ON(835, TRUE));
    MI_RGN_PIXFMT_MI2MHAL(ePixelFmt, eMhalPixFmt);
    MI_SYS_BUG_ON(838, eMhalPixFmt == E_MHAL_RGN_PIXEL_FORMAT_MAX);
    u32PixStrideBytes = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_PITCH_ALIGNMENT, eMhalPixFmt);
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            u32RetBytes = MI_RGN_ALIGN_UP(pstSize->u32Width / 4, u32PixStrideBytes);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            u32RetBytes = MI_RGN_ALIGN_UP(pstSize->u32Width / 2, u32PixStrideBytes);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I8:
            u32RetBytes = MI_RGN_ALIGN_UP(pstSize->u32Width, u32PixStrideBytes);
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
        default:
            u32RetBytes = MI_RGN_ALIGN_UP(pstSize->u32Width * 2, u32PixStrideBytes);
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            u32RetBytes = MI_RGN_ALIGN_UP(pstSize->u32Width * 4, u32PixStrideBytes);
            break;
    }

    return u32RetBytes;
}

static MI_S32 _mi_rgn_drv_get_capability(mi_rgn_DrvCapability_t *pstCap)
{
    MI_U8 i = 0;
    MHAL_RGN_GopPixelFormat_e eMhalPixFmt = E_MHAL_RGN_PIXEL_FORMAT_ARGB1555;

    MI_SYS_BUG_ON(875, !pstCap);
    for (i = 0; i < E_MI_RGN_PIXEL_FORMAT_MAX; i++)
    {
        MI_RGN_PIXFMT_MI2MHAL(i, eMhalPixFmt);
        pstCap->bSupportFormat[i] = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, eMhalPixFmt);
    }
    pstCap->bSupportOverlap = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_OVERLAP_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
    pstCap->bSupportXposOverlap = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_XPOS_OVERLAP_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
    pstCap->u16OsdMinWidth = 1;
    pstCap->u16OsdMinHeight = 1;
    pstCap->u16OsdMaxWidth = 4096;
    pstCap->u16OsdMaxHeight = 4096;
    pstCap->u16CoverMinWidth = 1;
    pstCap->u16CoverMinHeight = 1;
    pstCap->u16CoverMaxWidth = 8192;
    pstCap->u16CoverMaxHeight = 8192;
    pstCap->u8AttachedCoverCnt = 4;
    pstCap->u8AttachedOsdCnt = 128;
    pstCap->u8VpeMaxChannelNum = 64;
    pstCap->u8VpeMaxPortNum = 8;
    pstCap->u8DivpMaxChannelNum = 64;
    pstCap->u8DivpMaxPortNum = 1;
    pstCap->u8LdcMaxChannelNum = 64;
    pstCap->u8LdcMaxPortNum = 1;
    pstCap->u8OsdHwModeCnt = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_HW_GWIN_CNT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
    pstCap->u32ColorKeyValue = _gu32ColorKeyMask | 0x23232323;

    return MI_SUCCESS;
}

static MI_BOOL _mi_rgn_drv_check_canvasinfo_empty(MI_RGN_CanvasInfo_t *pstBuffer)
{
    if (pstBuffer->phyAddr == 0 && pstBuffer->stSize.u32Height == 0
        && pstBuffer->stSize.u32Width == 0
        && pstBuffer->u32Stride == 0
        && pstBuffer->virtAddr == 0)
    {
        return TRUE;
    }

    return FALSE;
}

static MI_S32 _mi_rgn_drv_get_chport_list_head(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChPorHeadData_t **ppstChPortListHead)
{
    MI_U8 i = 0;
    MI_RGN_HashMapHeadData_t *pstHashMapHead = NULL;

    MI_RGN_PTR_CHECK(924, pstChnPort, MI_SYS_BUG_ON(924, TRUE));

    *ppstChPortListHead = NULL;
    CamOsTsemDown(&_gHeadDataSem);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(_gRgnChnHashMap, pstHashMapHead, stHlistNode, pstChnPort->s32ChnId)
    {
        if (pstChnPort->eModId == pstHashMapHead->stChnPort.eModId
            && pstChnPort->s32DevId == pstHashMapHead->stChnPort.s32DevId
            && pstChnPort->s32OutputPortId == pstHashMapHead->stChnPort.s32OutputPortId)
        {
            *ppstChPortListHead = &pstHashMapHead->stChnPortHeadData;
            break;
        }
    }
    if (!pstHashMapHead)
    {
        pstHashMapHead = (MI_RGN_HashMapHeadData_t *)CamOsMemAlloc(sizeof(MI_RGN_HashMapHeadData_t));
        mi_rgn_MemAllocCnt(pstHashMapHead, sizeof(MI_RGN_HashMapHeadData_t), TRUE);
        MI_SYS_BUG_ON(943, !pstHashMapHead);
        memset(pstHashMapHead, 0, sizeof(MI_RGN_HashMapHeadData_t));
        pstHashMapHead->stChnPort = *pstChnPort;
        CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.chPortAttachedOverlayList);
        CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.chPortAttachedCoverList);
        CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.bufDelWorkList);
        for (i = 0; i < MI_RGN_MAX_GWIN; i++)
        {
            CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.astFbMultiDataHead[i].multiDatalist);
        }
        pstHashMapHead->stChnPortHeadData.u8SetMulListCnt = 1;
        pstHashMapHead->stChnPortHeadData.bEnableColorKey = TRUE;
        pstHashMapHead->stChnPortHeadData.u32ColorKeyVal = _gu32ColorKeyMask | 0x23232323;
        CamOsTsemInit(&pstHashMapHead->stChnPortHeadData.gstBlankinglock, 1);
        CAM_OS_HASH_ADD(_gRgnChnHashMap, &pstHashMapHead->stHlistNode, pstChnPort->s32ChnId);
        *ppstChPortListHead = &pstHashMapHead->stChnPortHeadData;
    }
    CamOsTsemUp(&_gHeadDataSem);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_get_frontbufferinfo(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_CanvasInfo_t *pstFrontBufInfo, MI_RGN_Point_t *pstPoint, MI_BOOL *bShow, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr, MI_U8 *pu8MulListCnt, MI_U8 *pu8OsdCnt)
{
    MI_RGN_ChPorHeadData_t *pstCplh = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_SYS_BUG_ON(968, !pstChnPort);
    MI_SYS_BUG_ON(969, !pstFrontBufInfo);
    MI_SYS_BUG_ON(970, !pstPoint);
    MI_SYS_BUG_ON(971, !bShow);
    MI_SYS_BUG_ON(972, !pstOsdAlphaAttr);
    MI_SYS_BUG_ON(973, !pu8MulListCnt);
    MI_SYS_BUG_ON(974, !pu8OsdCnt);
    MI_SYS_BUG_ON(975, idx > MI_RGN_SUPPORT_MAX_GWIN);

    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstCplh);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(980, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&pstCplh->gstBlankinglock);
    memcpy(pstFrontBufInfo, &pstCplh->astUpdateFrontBufferInfo[idx].stFront, sizeof(MI_RGN_CanvasInfo_t));
    memcpy(pstPoint, &pstCplh->astUpdateFrontBufferInfo[idx].stPoint, sizeof(MI_RGN_Point_t));
    memcpy(pstOsdAlphaAttr, &pstCplh->astUpdateFrontBufferInfo[idx].stOsdAlphaAttr, sizeof(MI_RGN_OsdAlphaAttr_t));
    *bShow = pstCplh->astUpdateFrontBufferInfo[idx].bShow;
    *pu8MulListCnt = pstCplh->au8UpdateMulListCnt[idx];
    *pu8OsdCnt = pstCplh->au8UpdateOsdCnt[idx];
    CamOsTsemUp(&pstCplh->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_get_chnportinfo(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasWin, MI_RGN_Size_t *pstScreenWin, MI_U16 *pu16BlitTimeoutCnt, MI_BOOL *pbRealtimeFlip)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstCplh = NULL;

    MI_SYS_BUG_ON(999, !pstChnPort);
    MI_SYS_BUG_ON(1000, !pstCanvasWin);
    MI_SYS_BUG_ON(1001, !pstScreenWin);

    memset(pstCanvasWin, 0, sizeof(MI_RGN_Size_t));
    memset(pstScreenWin, 0, sizeof(MI_RGN_Size_t));
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstCplh);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1008, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&pstCplh->gstBlankinglock);
    *pstCanvasWin = pstCplh->stStretchWindow;
    *pstScreenWin = pstCplh->stDstWindow;
    *pu16BlitTimeoutCnt = pstCplh->u16BlitTimeoutCnt;
    *pbRealtimeFlip = pstCplh->bFlipBuf;
    CamOsTsemUp(&pstCplh->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_buf_fill(MI_RGN_CanvasInfo_t *pstSurface, MI_RGN_Size_t *pstRectSize, MI_RGN_Point_t *pstRectPos, MI_U32 u32ColorVal)
{
    MI_SYS_FrameData_t stBuf;
    MI_SYS_WindowRect_t stRect;
    MI_U16 u16Color = 0;
    MI_U32 u32SetColor = 0;

    MI_SYS_BUG_ON(1608, !pstSurface);
    MI_SYS_BUG_ON(1609, !pstRectSize);
    MI_SYS_BUG_ON(1610, !pstRectPos);
    MI_SYS_BUG_ON(1611, !pstSurface->phyAddr);
    MI_SYS_BUG_ON(1612, _mi_rgn_drv_check_canvasinfo_empty(pstSurface));
    if (pstRectSize->u32Width + pstRectPos->u32X > pstSurface->stSize.u32Width
        || pstRectSize->u32Height + pstRectPos->u32Y > pstSurface->stSize.u32Height)
    {
        DBG_INFO(1616, "Buf fill size over range!!!Surface w: %d h: %d fill pos x: %d y: %d size w: %d h: %d\n",
                 pstSurface->stSize.u32Width, pstSurface->stSize.u32Height, pstRectPos->u32X, pstRectPos->u32Y,
                 pstRectSize->u32Width, pstRectSize->u32Height);
    }
    memset(&stBuf, 0, sizeof(MI_SYS_FrameData_t));
    memset(&stRect, 0, sizeof(MI_SYS_WindowRect_t));
    MI_RGN_PIXFMT_MI2SYS(pstSurface->ePixelFmt, stBuf.ePixelFormat);
    stBuf.phyAddr[0] = pstSurface->phyAddr;
    stBuf.u16Width = pstSurface->stSize.u32Width;
    stBuf.u16Height = pstSurface->stSize.u32Height;
    stBuf.u32Stride[0] = pstSurface->u32Stride;
    stRect.u16X = pstRectPos->u32X;
    stRect.u16Y = pstRectPos->u32Y;
    stRect.u16Width = pstRectSize->u32Width;
    stRect.u16Height = pstRectSize->u32Height;
    switch (pstSurface->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
            u16Color = ((u32ColorVal & 0xF8) >> 3) | ((u32ColorVal & 0xF800) >> 6)
                       | ((u32ColorVal & 0xF80000) >> 9) | ((u32ColorVal & 0x80000000) >> 16);
            u32SetColor = (u16Color << 16) | u16Color;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
            u16Color = ((u32ColorVal & 0xF0) >> 4) | ((u32ColorVal & 0xF000) >> 8)
                       | ((u32ColorVal & 0xF00000) >> 12) | ((u32ColorVal & 0xF0000000) >> 16);
            u32SetColor = (u16Color << 16) | u16Color;
            break;
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            u16Color = ((u32ColorVal & 0xF8) >> 3) | ((u32ColorVal & 0xFC00) >> 5) | ((u32ColorVal & 0xF80000) >> 8);
            u32SetColor = (u16Color << 16) | u16Color;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
        case E_MI_RGN_PIXEL_FORMAT_I4:
        case E_MI_RGN_PIXEL_FORMAT_I8:
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            u32SetColor = u32ColorVal;
            break;
        default:
            MI_SYS_BUG_ON(1666, TRUE);
            break;
    }
    DBG_INFO(1669, "DMA Src w: %d h: %d format : %d phy %llx fill pos x: %d y: %d size w: %d h: %d color %x\n",
             stBuf.u16Width, stBuf.u16Height, stBuf.ePixelFormat, stBuf.phyAddr[0], stRect.u16X, stRect.u16Y,
             stRect.u16Width, stRect.u16Height, u32SetColor);
    mi_sys_BufFillPa(&stBuf, u32SetColor, &stRect);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_blit_buffer(MI_RGN_CanvasInfo_t *pstCanvasInfoTo, MI_RGN_CanvasInfo_t *pstCanvasInfoFrom, MI_RGN_Point_t *pstPos)
{
    MI_SYS_FrameData_t stDstBuf;
    MI_SYS_FrameData_t stSrcBuf;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_WindowRect_t stSrcRect;

    MI_RGN_PTR_CHECK(1684, pstCanvasInfoFrom, MI_SYS_BUG_ON(1684, TRUE));
    MI_RGN_PTR_CHECK(1685, pstCanvasInfoTo, MI_SYS_BUG_ON(1685, TRUE));
    MI_RGN_PTR_CHECK(1686, pstPos, MI_SYS_BUG_ON(1686, TRUE));
    MI_SYS_BUG_ON(1687, _mi_rgn_drv_check_canvasinfo_empty(pstCanvasInfoTo));
    MI_SYS_BUG_ON(1688, _mi_rgn_drv_check_canvasinfo_empty(pstCanvasInfoFrom));

    DBG_INFO(1690, "Blit from size w %d h %d, stride : %d to size w %d h %d, start pos x: %d y: %d stride : %d (va %lx,pa %llx) to (va %lx,pa %llx)\n",
             pstCanvasInfoFrom->stSize.u32Width, pstCanvasInfoFrom->stSize.u32Height, pstCanvasInfoFrom->u32Stride,
             pstCanvasInfoTo->stSize.u32Width, pstCanvasInfoTo->stSize.u32Height, pstPos->u32X, pstPos->u32Y,
             pstCanvasInfoTo->u32Stride, pstCanvasInfoFrom->virtAddr, pstCanvasInfoFrom->phyAddr, pstCanvasInfoTo->virtAddr,
             pstCanvasInfoTo->phyAddr);
    memset(&stDstBuf, 0, sizeof(MI_SYS_FrameData_t));
    memset(&stDstRect, 0, sizeof(MI_SYS_WindowRect_t));
    memset(&stSrcBuf, 0, sizeof(MI_SYS_FrameData_t));
    memset(&stSrcRect, 0, sizeof(MI_SYS_WindowRect_t));
    stSrcRect.u16X = 0;
    stSrcRect.u16Y = 0;

    MI_RGN_PIXFMT_MI2SYS(pstCanvasInfoTo->ePixelFmt, stDstBuf.ePixelFormat);
    stDstBuf.u16Width = pstCanvasInfoTo->stSize.u32Width;
    stDstBuf.u16Height = pstCanvasInfoTo->stSize.u32Height;
    stDstBuf.u32Stride[0] = pstCanvasInfoTo->u32Stride;
    stDstBuf.phyAddr[0] = pstCanvasInfoTo->phyAddr;
    stDstRect.u16Width = pstCanvasInfoFrom->stSize.u32Width;
    stDstRect.u16Height = pstCanvasInfoFrom->stSize.u32Height;
    stDstRect.u16X = pstPos->u32X;
    stDstRect.u16Y = pstPos->u32Y;

    MI_RGN_PIXFMT_MI2SYS(pstCanvasInfoFrom->ePixelFmt, stSrcBuf.ePixelFormat);
    stSrcRect.u16Width = pstCanvasInfoFrom->stSize.u32Width;
    stSrcRect.u16Height = pstCanvasInfoFrom->stSize.u32Height;
    stSrcBuf.u16Width = pstCanvasInfoFrom->stSize.u32Width;
    stSrcBuf.u16Height = pstCanvasInfoFrom->stSize.u32Height;
    stSrcBuf.u32Stride[0] = pstCanvasInfoFrom->u32Stride;
    stSrcBuf.phyAddr[0] = pstCanvasInfoFrom->phyAddr;

    mi_sys_BufBlitPa(&stDstBuf, &stDstRect, &stSrcBuf, &stSrcRect);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_init_buf(MI_RGN_CanvasInfo_t *pstBufferCfg)
{
    MI_U32 u32Size = 0;

    MI_RGN_PTR_CHECK(1727, pstBufferCfg, MI_SYS_BUG_ON(1727, TRUE));
    u32Size = pstBufferCfg->u32Stride * pstBufferCfg->stSize.u32Height;
    switch (pstBufferCfg->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
        case E_MI_RGN_PIXEL_FORMAT_I4:
        case E_MI_RGN_PIXEL_FORMAT_I8:
        {
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, 0, u32Size);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
        {
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, _gu32ColorKeyMask | 0x23232323, u32Size);
        }
        break;
        default:
            MI_SYS_BUG(1751);
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_misys_buf_alloc(MI_RGN_CanvasInfo_t *pstBufferCfg, MI_U8 *pu8HeapName, MI_U8 *pu8BufName, MI_BOOL bTailAlloc)
{
    MI_U32 u32Size = 0;
    MI_S32 s32Error = MI_SUCCESS;

    MI_RGN_PTR_CHECK(1770, pstBufferCfg, MI_SYS_BUG_ON(1770, TRUE));
    MI_RGN_PTR_CHECK(1771, pu8BufName, MI_SYS_BUG_ON(1771, TRUE));

    pstBufferCfg->u32Stride = _mi_rgn_drv_calpixstride(pstBufferCfg->ePixelFmt, &pstBufferCfg->stSize);
    u32Size = pstBufferCfg->u32Stride * pstBufferCfg->stSize.u32Height;
    MI_SYS_BUG_ON(1775, u32Size == 0);
    pstBufferCfg->virtAddr = 0;
    pstBufferCfg->phyAddr = 0;
    s32Error = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_RGN, 0, 0, pu8BufName, u32Size, &pstBufferCfg->phyAddr, bTailAlloc);
    if (s32Error != MI_SUCCESS)
    {
        DBG_WRN(1782, "RGN Buf pool is too small, please check!!! Alloc from mma!\n");
        s32Error = mi_sys_MMA_Alloc(pu8HeapName, pu8BufName, u32Size, &pstBufferCfg->phyAddr);
        if (s32Error != MI_SUCCESS)
        {
            return MI_ERR_RGN_NOMEM;
        }
    }
    s32Error = _mi_rgn_drv_init_buf(pstBufferCfg);
    if (s32Error == MI_SUCCESS)
    {
        mi_rgn_MemAllocCnt((void *)(unsigned long)pstBufferCfg->phyAddr, u32Size, FALSE);
    }
    else
    {
        DBG_EXIT_ERR(1799, "Alloc buf error!\n");
        mi_sys_MMA_Free(pstBufferCfg->phyAddr);
        pstBufferCfg->virtAddr = 0;
        pstBufferCfg->phyAddr = 0;
    }

    return s32Error;
}

static MI_S32 _mi_rgn_drv_misys_buf_del(MI_RGN_CanvasInfo_t *pstBuffer)
{
    MI_RGN_PTR_CHECK(1812, pstBuffer, MI_SYS_BUG_ON(1812, TRUE));

    mi_rgn_MemFreeCnt((void *)(unsigned long)pstBuffer->phyAddr, FALSE);
    if (mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_RGN, 0, 0, pstBuffer->phyAddr) != MI_SUCCESS)
    {
        return MI_ERR_RGN_BADADDR;
    }
    memset(pstBuffer, 0, sizeof(MI_RGN_CanvasInfo_t));

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_set_color_key(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bEn, MI_U32 u32ColorKey)
{
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_PTR_CHECK(1828, pstChnPort, MI_SYS_BUG_ON(1828, TRUE));
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1832, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bEnableColorKey = bEn;
    pstChPortHeadData->u32ColorKeyVal = u32ColorKey;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static void _mi_rgn_drv_buf_set_color_key_mask(MI_U32 u32ColorKeyMask)
{
    _gu32ColorKeyMask = u32ColorKeyMask;
}

static MI_S32 _mi_rgn_drv_pre_queue_del_work(MI_RGN_FrontBufferInfo_t *pBuffer, MI_U8 u8ProcessQNum, struct CamOsListHead_t *pstBufDelWorkList)
{
    MI_RGN_BufDelWork_t *pstBufDelWork = NULL;

    MI_RGN_PTR_CHECK(1850, pBuffer, MI_SYS_BUG_ON(1850, TRUE));
    MI_SYS_BUG_ON(1851, _mi_rgn_drv_check_canvasinfo_empty(&pBuffer->stFront));
    pstBufDelWork = (MI_RGN_BufDelWork_t *)CamOsMemAlloc(sizeof(MI_RGN_BufDelWork_t));
    mi_rgn_MemAllocCnt(pstBufDelWork, sizeof(MI_RGN_BufDelWork_t), TRUE);
    MI_SYS_BUG_ON(1853, pstBufDelWork == NULL);
    memset(pstBufDelWork, 0, sizeof(MI_RGN_BufDelWork_t));
    pstBufDelWork->stDelWorkData.u8ProcessQNum = u8ProcessQNum;
    memcpy(&pstBufDelWork->stDelWorkData.stBuffer, &pBuffer->stFront, sizeof(MI_RGN_CanvasInfo_t));
    memset(&pBuffer->stFront, 0, sizeof(MI_RGN_CanvasInfo_t));
    memset(&pBuffer->stPoint, 0, sizeof(MI_RGN_Point_t));
    pBuffer->bShow = FALSE;
    DBG_INFO(1860, "pa %llx va %lx q_num %d\n", pstBufDelWork->stDelWorkData.stBuffer.phyAddr, pstBufDelWork->stDelWorkData.stBuffer.virtAddr, u8ProcessQNum);
    CAM_OS_LIST_ADD_TAIL(&pstBufDelWork->bufDelWorkList, pstBufDelWorkList);

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_do_draw_work(MI_RGN_ChPorHeadData_t *pstChPortHeadData, MI_RGN_BufferDrawWorkData_t *pstBufDrawWork)
{
    MI_RGN_BufferOptData_t *pos = NULL, *posN = NULL;
    MI_RGN_HashMapHeadData_t *pstHashMapHeadData = CAM_OS_CONTAINER_OF(pstBufDrawWork->pstHeadData, MI_RGN_HashMapHeadData_t, stChnPortHeadData);

    if (pstChPortHeadData)
    {
        if (pstChPortHeadData != pstBufDrawWork->pstHeadData)
        {
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }

    CamOsTsemDown(&pstBufDrawWork->pstHeadData->gstBlankinglock);
    mi_sys_GetCurPts(&pstBufDrawWork->pstHeadData->stDrawWorkPts.u64BlitStartPts);
    CamOsTsemUp(&pstBufDrawWork->pstHeadData->gstBlankinglock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufDrawWork->bufOptList, bufOptList)
    {
        switch (pos->eOptType)
        {
            case E_MI_RGN_BUF_OPTTYPE_INIT:
            {
                _mi_rgn_drv_init_buf(&pos->stInitOpt.stBuffer);
                DBG_INFO(1888, "Init\n");
            }
            break;
            case E_MI_RGN_BUF_OPTTYPE_FILL:
            {
                _mi_rgn_drv_buf_fill(&pos->stFillOpt.stCanvasInfoTo, &pos->stFillOpt.stRectSize, &pos->stFillOpt.stRectPos,
                                     pos->stFillOpt.u32ColorVal);
                DBG_INFO(1894, "Fill\n");
            }
            break;
            case E_MI_RGN_BUF_OPTTYPE_BLIT:
            {
                _mi_rgn_drv_blit_buffer(&pos->stBlitOpt.stCanvasInfoTo, &pos->stBlitOpt.stCanvasInfoFrom, &pos->stBlitOpt.stPoint);
                DBG_INFO(1900, "Blit\n");
            }
            break;
            default:
                MI_SYS_BUG(1904);
                break;
        }
        CAM_OS_LIST_DEL(&pos->bufOptList);
        mi_rgn_MemFreeCnt(pos, TRUE);
        CamOsMemRelease(pos);
    }
    CamOsTsemDown(&pstBufDrawWork->pstHeadData->gstBlankinglock);
    pstBufDrawWork->pstHeadData->bDrawWorkDone = TRUE;
    mi_sys_GetCurPts(&pstBufDrawWork->pstHeadData->stDrawWorkPts.u64BlitEndPts);
    if (pstBufDrawWork->pstHeadData->bBlitTimeout)
    {
        CamOsTsemDown(&_gDrawWrokInfoSem);
        _gastDrawWorkInfo[_gu8DrawWorkInfoIndex].stDrawWorkPts = pstBufDrawWork->pstHeadData->stDrawWorkPts;
        _gastDrawWorkInfo[_gu8DrawWorkInfoIndex].stChnPort = pstHashMapHeadData->stChnPort;
        _gu8DrawWorkInfoIndex++;
        if (_gu8DrawWorkInfoIndex == MI_RGN_DRAW_WORK_INFO_MAX)
        {
            _gu8DrawWorkInfoIndex = 0;
        }
        CamOsTsemUp(&_gDrawWrokInfoSem);
    }
    memset(&pstBufDrawWork->pstHeadData->stDrawWorkPts, 0, sizeof(mi_rgn_DrawWorkPts_t));
    CamOsTsemUp(&pstBufDrawWork->pstHeadData->gstBlankinglock);

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_enqueue_buf_init_opt(MI_RGN_CanvasInfo_t *pstCanvasInfo, struct CamOsListHead_t *pbufOptListHead)
{
    MI_RGN_BufferOptData_t *pstbufOptData = NULL;

    MI_SYS_BUG_ON(1933, !pstCanvasInfo);
    MI_SYS_BUG_ON(1934, !pbufOptListHead);

    pstbufOptData = (MI_RGN_BufferOptData_t *)CamOsMemAlloc(sizeof(MI_RGN_BufferOptData_t));
    mi_rgn_MemAllocCnt(pstbufOptData, sizeof(MI_RGN_BufferOptData_t), TRUE);
    MI_SYS_BUG_ON(1937, !pstbufOptData);
    pstbufOptData->eOptType = E_MI_RGN_BUF_OPTTYPE_INIT;
    pstbufOptData->stInitOpt.stBuffer = *pstCanvasInfo;
    DBG_INFO(1941, "w %d h %d addr %llx\n", pstCanvasInfo->stSize.u32Width, pstCanvasInfo->stSize.u32Height, pstCanvasInfo->phyAddr);
    CAM_OS_LIST_ADD_TAIL(&pstbufOptData->bufOptList, pbufOptListHead);

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_enqueue_buf_blit_opt(MI_RGN_CanvasInfo_t *pstCanvasInfoTo, MI_RGN_CanvasInfo_t *pstCanvasInfoFrom, MI_RGN_Point_t *pstPos, struct CamOsListHead_t *pbufOptListHead)
{
    MI_RGN_BufferOptData_t *pstbufOptData = NULL;

    MI_SYS_BUG_ON(1950, !pstCanvasInfoTo);
    MI_SYS_BUG_ON(1951, !pstCanvasInfoFrom);
    MI_SYS_BUG_ON(1958, !pstPos);
    MI_SYS_BUG_ON(1953, !pbufOptListHead);

    pstbufOptData = (MI_RGN_BufferOptData_t *)CamOsMemAlloc(sizeof(MI_RGN_BufferOptData_t));
    mi_rgn_MemAllocCnt(pstbufOptData, sizeof(MI_RGN_BufferOptData_t), TRUE);
    MI_SYS_BUG_ON(1956, !pstbufOptData);
    pstbufOptData->eOptType = E_MI_RGN_BUF_OPTTYPE_BLIT;
    pstbufOptData->stBlitOpt.stCanvasInfoTo = *pstCanvasInfoTo;
    pstbufOptData->stBlitOpt.stCanvasInfoFrom = *pstCanvasInfoFrom;
    pstbufOptData->stBlitOpt.stPoint = *pstPos;
    DBG_INFO(1962, "w %d h %d from addr %llx to addr %llx\n", pstCanvasInfoFrom->stSize.u32Width, pstCanvasInfoFrom->stSize.u32Height,
             pstCanvasInfoFrom->phyAddr, pstCanvasInfoTo->phyAddr);
    CAM_OS_LIST_ADD_TAIL(&pstbufOptData->bufOptList, pbufOptListHead);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_get_draw_work_pts(mi_rgn_DrawWorkInfo_t *pstDrawWorkInfo)
{
    CamOsTsemDown(&_gDrawWrokInfoSem);
    memcpy(pstDrawWorkInfo, _gastDrawWorkInfo, sizeof(_gastDrawWorkInfo));
    CamOsTsemUp(&_gDrawWrokInfoSem);

    return MI_SUCCESS;
}

static inline MI_BOOL _mi_rgn_drv_check_draw_work_done(MI_RGN_ChPorHeadData_t *pstChPortHeadData)
{
    if (pstChPortHeadData->bMulListSetByUsr)
    {
        return TRUE;
    }
    if (pstChPortHeadData->bDrawWorkDone)
    {
        pstChPortHeadData->u8WaitDoneCnt = 0;
    }
    else
    {
        pstChPortHeadData->u8WaitDoneCnt++;
    }
    if (pstChPortHeadData->u8WaitDoneCnt >= pstChPortHeadData->u8SetMulListCnt)
    {
        pstChPortHeadData->bBlitTimeout = TRUE;
        pstChPortHeadData->u16BlitTimeoutCnt++;
        return FALSE;
    }
    pstChPortHeadData->bBlitTimeout = FALSE;

    return TRUE;
}

static inline MI_S32 _mi_rgn_drv_create_draw_work(MI_RGN_BufDrawWork_t **ppstbufDrawWork)
{
    MI_RGN_BufDrawWork_t *pstBufDrawWork = NULL;

    pstBufDrawWork = (MI_RGN_BufDrawWork_t *)CamOsMemAlloc(sizeof(MI_RGN_BufDrawWork_t));
    mi_rgn_MemAllocCnt(pstBufDrawWork, sizeof(MI_RGN_BufDrawWork_t), TRUE);
    MI_SYS_BUG_ON(2029, !pstBufDrawWork);
    memset(pstBufDrawWork, 0, sizeof(MI_RGN_BufDrawWork_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufDrawWork->stDrawWorkData.bufOptList);
    *ppstbufDrawWork = pstBufDrawWork;

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_enqueue_draw_work(MI_RGN_BufDrawWork_t *pstbufDrawWork)
{
    if (!CAM_OS_LIST_EMPTY(&pstbufDrawWork->stDrawWorkData.bufOptList))
    {
        CamOsTsemDown(&_gBufWorkQSem);
        CAM_OS_LIST_ADD_TAIL(&pstbufDrawWork->bufDrawWorkList, &_gBufWorkQ);
        CamOsTsemUp(&_gBufWorkQSem);
        pstbufDrawWork->stDrawWorkData.pstHeadData->bDrawWorkDone = FALSE;
        mi_sys_GetCurPts(&pstbufDrawWork->stDrawWorkData.pstHeadData->stDrawWorkPts.u64EnqDrawWorkPts);
    }
    else
    {
        mi_rgn_MemFreeCnt(pstbufDrawWork, TRUE);
        CamOsMemRelease(pstbufDrawWork);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_queue_work(void)
{
    CamOsTsemDown(&_gBufWorkQSem);
    if (!CAM_OS_LIST_EMPTY(&_gBufWorkQ))
    {
        CamOsConditionWakeUpAll(&_gBufWorkQCond);
    }
    CamOsTsemUp(&_gBufWorkQSem);

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_buf_cancel_del_work(struct CamOsListHead_t *pstBufDelWork)
{
    MI_RGN_BufDelWork_t *pos = NULL, *posN = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, pstBufDelWork, bufDelWorkList)
    {
        CAM_OS_LIST_DEL(&pos->bufDelWorkList);
        MI_SYS_BUG_ON(2071, MI_RGN_OK != _mi_rgn_drv_misys_buf_del(&pos->stDelWorkData.stBuffer));
        mi_rgn_MemFreeCnt(pos, TRUE);
        CamOsMemRelease(pos);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_enqueue_del_work(MI_RGN_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_BufDelWork_t *pos = NULL, *posN = NULL;

    if (pstChPortHeadData->bDelBuf)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstChPortHeadData->bufDelWorkList, bufDelWorkList)
        {
            if (pos->stDelWorkData.u8ProcessQNum)
            {
                pos->stDelWorkData.u8ProcessQNum--;
            }
            else
            {
                CAM_OS_LIST_DEL(&pos->bufDelWorkList);
                MI_SYS_BUG_ON(2093, MI_RGN_OK != _mi_rgn_drv_misys_buf_del(&pos->stDelWorkData.stBuffer));
                mi_rgn_MemFreeCnt(pos, TRUE);
                CamOsMemRelease(pos);
            }
        }
        if (CAM_OS_LIST_EMPTY(&pstChPortHeadData->bufDelWorkList))
        {
            pstChPortHeadData->bDelBuf = FALSE;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_flush_work(MI_RGN_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_BufDrawWork_t *pos = NULL, *posN = NULL;
    struct CamOsListHead_t tmpBufWorkList;
    struct CamOsListHead_t tmpBufWorkListUndo;

    CamOsTsemDown(&_gBufDoWorkSem);
    CamOsTsemDown(&_gBufWorkQSem);
    CAM_OS_INIT_LIST_HEAD(&tmpBufWorkListUndo);
    CAM_OS_LIST_ADD_TAIL(&tmpBufWorkList, &_gBufWorkQ);
    CAM_OS_LIST_DEL(&_gBufWorkQ);
    CAM_OS_INIT_LIST_HEAD(&_gBufWorkQ);
    CamOsTsemUp(&_gBufWorkQSem);
    do
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &tmpBufWorkList, bufDrawWorkList)
        {
            CAM_OS_LIST_DEL(&pos->bufDrawWorkList);
            if (_mi_rgn_drv_do_draw_work(pstChPortHeadData, &pos->stDrawWorkData) != MI_SUCCESS)
            {
                CAM_OS_LIST_ADD_TAIL(&pos->bufDrawWorkList, &tmpBufWorkListUndo);
                continue;
            }
            mi_rgn_MemFreeCnt(pos, TRUE);
            CamOsMemRelease(pos);
        }
        CamOsTsemDown(&_gBufWorkQSem);
        CAM_OS_LIST_ADD_TAIL(&tmpBufWorkList, &_gBufWorkQ);
        CAM_OS_LIST_DEL(&_gBufWorkQ);
        CAM_OS_INIT_LIST_HEAD(&_gBufWorkQ);
        CamOsTsemUp(&_gBufWorkQSem);
    } while (!CAM_OS_LIST_EMPTY(&tmpBufWorkList));
    CamOsTsemDown(&_gBufWorkQSem);
    CAM_OS_LIST_ADD_TAIL(&tmpBufWorkList, &_gBufWorkQ);
    CAM_OS_LIST_DEL(&_gBufWorkQ);
    CAM_OS_LIST_ADD_TAIL(&_gBufWorkQ, &tmpBufWorkListUndo);
    CAM_OS_LIST_DEL(&tmpBufWorkListUndo);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &tmpBufWorkList, bufDrawWorkList)
    {
        CAM_OS_LIST_DEL(&pos->bufDrawWorkList);
        CAM_OS_LIST_ADD_TAIL(&pos->bufDrawWorkList, &_gBufWorkQ);
    }
    CamOsTsemUp(&_gBufWorkQSem);
    CamOsTsemUp(&_gBufDoWorkSem);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_swap_frontbuffer_info(MI_RGN_ChPorHeadData_t *pstHeadData)
{
    MI_RGN_FbMultiData_t *pstFbMultiData = NULL;
    MI_BOOL bUseSwGwin = FALSE;
    MI_RGN_ChnPortListDataDesc_t *pstChnPortDescPos = NULL, *pstChnPortDescPosN = NULL;
    struct MI_RGN_FbSort_s
    {
        struct CamOsListHead_t stList;
        MI_RGN_FrontBufferDesc_t *pstFbDescBk;
        MI_U8 u8MulListCnt;
    } stFbSort[MI_RGN_MAX_GWIN];
    struct MI_RGN_FbSort_s *pstFbSortPos = NULL;
    struct CamOsListHead_t stSortListHead;
    MI_U8 i = 0, j = 0;

    if (pstHeadData->bSwapBuf && (!pstHeadData->bMulListSetByUsr || pstHeadData->bDrawWorkDone))
    {
        for (i = 0, j = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++, j++)
        {
            if (pstHeadData->astUpdateFrontBufferInfo[i].bBufSetbyFb)
            {
                i++;
                continue;
            }
            memset(&pstHeadData->astUpdateFrontBufferInfo[i], 0, sizeof(MI_RGN_FrontBufferInfo_t));
            if (!CAM_OS_LIST_EMPTY(&pstHeadData->astFbMultiDataHead[j].multiDatalist))
            {
                if (pstHeadData->astFbMultiDataHead[j].bDoBuf)
                {
                    pstFbMultiData = CAM_OS_LIST_LAST_ENTRY(&pstHeadData->astFbMultiDataHead[j].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
                    MI_SYS_BUG_ON(2196, !pstFbMultiData);
                    CAM_OS_LIST_DEL(&pstFbMultiData->multiDatalist);
                    CAM_OS_LIST_ADD(&pstFbMultiData->multiDatalist, &pstHeadData->astFbMultiDataHead[j].multiDatalist);
                }
                else
                {
                    pstFbMultiData = CAM_OS_LIST_FIRST_ENTRY(&pstHeadData->astFbMultiDataHead[j].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
                    MI_SYS_BUG_ON(2204, !pstFbMultiData);
                }
                if (pstFbMultiData->stFbDesc.u8DescCnt > 1)
                {
                    bUseSwGwin = TRUE;
                }
            }
        }
        pstHeadData->bSwapBuf = FALSE;
        pstHeadData->bDelBuf = TRUE;
        memset(pstHeadData->au8UpdateMulListCnt, 0, sizeof(pstHeadData->au8UpdateMulListCnt));
        memset(pstHeadData->au8UpdateOsdCnt, 0, sizeof(pstHeadData->au8UpdateOsdCnt));
        if (bUseSwGwin)
        {
            for (i = 0, j = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++, j++)
            {
                if (!CAM_OS_LIST_EMPTY(&pstHeadData->astFbMultiDataHead[j].multiDatalist))
                {
                    pstFbMultiData = CAM_OS_LIST_FIRST_ENTRY(&pstHeadData->astFbMultiDataHead[j].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
                    MI_SYS_BUG_ON(2227, !pstFbMultiData);
                    if (pstHeadData->astUpdateFrontBufferInfo[i].bBufSetbyFb)
                    {
                        i++;
                    }
                    pstHeadData->astUpdateFrontBufferInfo[i] = pstFbMultiData->stFbDesc.stFrontBuffer;
                    pstHeadData->au8UpdateMulListCnt[i] = pstHeadData->astFbMultiDataHead[j].u8MultiListCnt;
                    pstHeadData->au8UpdateOsdCnt[i] = pstFbMultiData->stFbDesc.u8DescCnt;
                    if (!pstFbMultiData->stFbDesc.bUsed)
                    {
                        pstFbMultiData->stFbDesc.bUsed = TRUE;
                    }
                }
                pstHeadData->astFbMultiDataHead[j].bDoBuf = FALSE;
            }
        }
        else
        {
            CAM_OS_INIT_LIST_HEAD(&stSortListHead);
            for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
            {
                if (!CAM_OS_LIST_EMPTY(&pstHeadData->astFbMultiDataHead[i].multiDatalist))
                {
                    pstFbMultiData = CAM_OS_LIST_FIRST_ENTRY(&pstHeadData->astFbMultiDataHead[i].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
                    MI_SYS_BUG_ON(2254, !pstFbMultiData);
                    pstChnPortDescPos = CAM_OS_LIST_FIRST_ENTRY(&pstFbMultiData->stFbDesc.chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                    MI_SYS_BUG_ON(2257, !pstChnPortDescPos);
                    stFbSort[i].pstFbDescBk = &pstFbMultiData->stFbDesc;
                    stFbSort[i].u8MulListCnt = pstHeadData->astFbMultiDataHead[i].u8MultiListCnt;
                    if (!pstFbMultiData->stFbDesc.bUsed)
                    {
                        pstFbMultiData->stFbDesc.bUsed = TRUE;
                    }
                    CAM_OS_LIST_FOR_EACH_ENTRY(pstFbSortPos, &stSortListHead, stList)
                    {
                        pstChnPortDescPosN = CAM_OS_LIST_FIRST_ENTRY(&pstFbSortPos->pstFbDescBk->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                        MI_SYS_BUG_ON(2268, !pstChnPortDescPosN);
                        if (pstChnPortDescPosN->stChnPortParaRec.unPara.stOsdChnPort.u32Layer < pstChnPortDescPos->stChnPortParaRec.unPara.stOsdChnPort.u32Layer)
                        {
                            break;
                        }
                        else if (pstChnPortDescPosN->stChnPortParaRec.unPara.stOsdChnPort.u32Layer == pstChnPortDescPos->stChnPortParaRec.unPara.stOsdChnPort.u32Layer)
                        {
                            if (pstChnPortDescPosN->u8IdRec < pstChnPortDescPos->u8IdRec)
                            {
                                break;
                            }
                        }
                    }
                    CAM_OS_LIST_ADD_TAIL(&stFbSort[i].stList, &pstFbSortPos->stList);
                }
                pstHeadData->astFbMultiDataHead[i].bDoBuf = FALSE;
            }
            j = 0;
            CAM_OS_LIST_FOR_EACH_ENTRY(pstFbSortPos, &stSortListHead, stList)
            {
                if (pstHeadData->astUpdateFrontBufferInfo[j].bBufSetbyFb)
                {
                    j++;
                }
                pstHeadData->astUpdateFrontBufferInfo[j] = pstFbSortPos->pstFbDescBk->stFrontBuffer;
                pstHeadData->au8UpdateMulListCnt[j] = pstFbSortPos->u8MulListCnt;
                pstHeadData->au8UpdateOsdCnt[j] = pstFbSortPos->pstFbDescBk->u8DescCnt;
                j++;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_scale_rect(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasSize, MI_RGN_Point_t *pstCanvasPoint, MI_RGN_Size_t *pstScreenSize, MI_RGN_Point_t *pstScreenPoint)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_RANGE_CHECK(2302, pstCanvasSize->u32Width, 0, 4096, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(2303, pstCanvasSize->u32Height, 0, 4096, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(2304, pstScreenSize->u32Width, 0, 4096, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(2305, pstScreenSize->u32Height, 0, 4096, return MI_ERR_RGN_ILLEGAL_PARAM);

    if (pstCanvasSize->u32Height != pstScreenSize->u32Height && pstCanvasSize->u32Width > 1920)
    {
        DBG_EXIT_ERR(2312, "SrcW can't exceed 1920 when do vscaling\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstScreenSize->u32Width < pstCanvasSize->u32Width)
    {
        DBG_WRN(2319, "dstW=%d, srcW=%d, dstW should not be less than srcW, set srcW to %d\n", pstScreenSize->u32Width,
                pstCanvasSize->u32Width, pstScreenSize->u32Width);
        pstCanvasSize->u32Width = pstScreenSize->u32Width;
    }
    if (pstScreenSize->u32Height < pstCanvasSize->u32Height)
    {
        DBG_WRN(2325, "dstH=%d, srcH=%d, dstH should not be less than srcH, set srcH to %d\n", pstScreenSize->u32Height,
                pstCanvasSize->u32Height, pstScreenSize->u32Height);
        pstCanvasSize->u32Height = pstScreenSize->u32Height;
    }
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2332, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->stStretchWindow = *pstCanvasSize;
    pstChPortHeadData->stStretchPoint = *pstCanvasPoint;
    pstChPortHeadData->stDstWindow = *pstScreenSize;
    pstChPortHeadData->stDstPoint = *pstScreenPoint;
    pstChPortHeadData->bSetScale = TRUE;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_calculate_pos_distance(MI_U32 u32XposLt, MI_U32 u32YposLt, MI_U32 u32Width, MI_U32 u32Height, MI_RGN_FrontBufferDesc_t *pstFrontBufDesc, MI_U32 *pu32Distance)
{
    MI_RGN_ChnPortListDataDesc_t *pos = NULL;
    MI_U32 u32Distance = 0;
    MI_U32 u32DistanceRet = 0xFFFFFFFF;
    MI_U32 u32DisW = 0, u32DisH = 0;

    MI_RGN_PTR_CHECK(2357, pstFrontBufDesc, MI_SYS_BUG(2357));
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFrontBufDesc->chPortListDataDesc, chPortListDataDesc)
    {
        u32DisW = MI_RGN_ABS_DIFF(u32XposLt + u32Width / 2, pos->stChnPortParaRec.stPoint.u32X + pos->stRgnCanvasRec.stSize.u32Width / 2);
        u32DisH = MI_RGN_ABS_DIFF(u32YposLt + u32Height / 2, pos->stChnPortParaRec.stPoint.u32Y + pos->stRgnCanvasRec.stSize.u32Height / 2);
        u32Distance = u32DisW * u32DisW + u32DisH * u32DisH;
        if (u32DistanceRet >= u32Distance)
        {
            u32DistanceRet = u32Distance;
        }
    }
    *pu32Distance = u32DistanceRet;

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_caculate_frontbuffer_size(MI_RGN_FrontBufferDesc_t *pstFbDesc)
{
    MI_RGN_ChnPortListDataDesc_t *pos = NULL;
    MI_BOOL bCheck = FALSE;
    MI_U32 u32MaxWidth = 0, u32MaxHeight = 0;
    MI_RGN_Point_t stPos;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_PixelFormat_e eFormat = E_MI_RGN_PIXEL_FORMAT_ARGB1555;
    MHAL_RGN_GopPixelFormat_e eMhalFormat = E_MHAL_RGN_PIXEL_FORMAT_MAX;
    MI_BOOL bShow = FALSE;

    MI_RGN_PTR_CHECK(2387, pstFbDesc, MI_SYS_BUG(2387));
    if (CAM_OS_LIST_EMPTY(&pstFbDesc->chPortListDataDesc))
    {
        DBG_INFO(2391, "Empty front buffer!\n");
        return MI_SUCCESS;
    }
    memset(&stPos, 0, sizeof(MI_RGN_Point_t));
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFbDesc->chPortListDataDesc, chPortListDataDesc)
    {
        if (!bCheck)
        {
            u32MaxWidth = pos->stChnPortParaRec.stPoint.u32X + pos->stRgnCanvasRec.stSize.u32Width;
            u32MaxHeight = pos->stChnPortParaRec.stPoint.u32Y + pos->stRgnCanvasRec.stSize.u32Height;
            stPos.u32X = pos->stChnPortParaRec.stPoint.u32X;
            stPos.u32Y = pos->stChnPortParaRec.stPoint.u32Y;
            eFormat = pos->stRgnCanvasRec.ePixelFmt;
            stOsdAlphaAttr = pos->stChnPortParaRec.unPara.stOsdChnPort.stOsdAlphaAttr;
            bCheck = TRUE;
        }
        else
        {
            if (eFormat != pos->stRgnCanvasRec.ePixelFmt)
            {
                DBG_ERR(2412, "Only support one format!\n");
                return MI_ERR_RGN_NOT_SUPPORT;
            }
            u32MaxWidth = MI_RGN_MAX(u32MaxWidth, pos->stChnPortParaRec.stPoint.u32X + pos->stRgnCanvasRec.stSize.u32Width);
            u32MaxHeight = MI_RGN_MAX(u32MaxHeight, pos->stChnPortParaRec.stPoint.u32Y + pos->stRgnCanvasRec.stSize.u32Height);
            stPos.u32X = MI_RGN_MIN(stPos.u32X, pos->stChnPortParaRec.stPoint.u32X);
            stPos.u32Y = MI_RGN_MIN(stPos.u32Y, pos->stChnPortParaRec.stPoint.u32Y);
        }
        bShow |= pos->stChnPortParaRec.bShow;
    }
    u32MaxHeight = MI_RGN_MIN(u32MaxHeight, 4096);
    u32MaxWidth = MI_RGN_MIN(u32MaxWidth, 4096);
    MI_RGN_PIXFMT_MI2MHAL(eFormat, eMhalFormat);
    MI_SYS_BUG_ON(2425, E_MHAL_RGN_PIXEL_FORMAT_MAX == eMhalFormat);
    pstFbDesc->stFrontBuffer.stPoint.u32X = MI_RGN_ALIGN_DOWN(stPos.u32X, MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_XPOS_ALIGNMENT, eMhalFormat));
    pstFbDesc->stFrontBuffer.stPoint.u32Y = stPos.u32Y;
    pstFbDesc->stFrontBuffer.stFront.stSize.u32Width = MI_RGN_ALIGN_UP(u32MaxWidth - pstFbDesc->stFrontBuffer.stPoint.u32X + (stPos.u32X - pstFbDesc->stFrontBuffer.stPoint.u32X),
                                                                       MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_WIDTH_ALIGNMENT, eMhalFormat));
    pstFbDesc->stFrontBuffer.stFront.stSize.u32Height = u32MaxHeight - stPos.u32Y;
    pstFbDesc->stFrontBuffer.stFront.ePixelFmt = eFormat;
    pstFbDesc->stFrontBuffer.stOsdAlphaAttr = stOsdAlphaAttr;
    pstFbDesc->stFrontBuffer.bShow = bShow;
    DBG_INFO(2435, "Calculate frontbuffer max width %d heitght %d start pos x: %d y: %d\n", pstFbDesc->stFrontBuffer.stFront.stSize.u32Width,
             pstFbDesc->stFrontBuffer.stFront.stSize.u32Height, pstFbDesc->stFrontBuffer.stPoint.u32X, pstFbDesc->stFrontBuffer.stPoint.u32Y);

    return MI_SUCCESS;
}

static inline MI_BOOL _mi_rgn_drv_check_frontbuffer_resize_flag(MI_RGN_CanvasInfo_t *pstFrontBuffer, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_RGN_PTR_CHECK(2441, pstFrontBuffer, MI_SYS_BUG_ON(2441, TRUE));
    MI_RGN_PTR_CHECK(2442, pstCanvasInfo, MI_SYS_BUG_ON(2442, TRUE));

    if (pstCanvasInfo->stSize.u32Height == pstFrontBuffer->stSize.u32Height
        && pstCanvasInfo->stSize.u32Width == pstFrontBuffer->stSize.u32Width
        && pstCanvasInfo->ePixelFmt == pstFrontBuffer->ePixelFmt)
    {
        DBG_INFO(2448, "Buffer size is same. w %d h %d! fmt %d\n", pstCanvasInfo->stSize.u32Width, pstCanvasInfo->stSize.u32Height,
                 pstCanvasInfo->ePixelFmt);
        return FALSE;
    }
    DBG_INFO(2457, "Need to alloc buffer. 0: w %d h %d 1: w %d h %d!\n", pstFrontBuffer->stSize.u32Width, pstFrontBuffer->stSize.u32Height,
             pstCanvasInfo->stSize.u32Width, pstCanvasInfo->stSize.u32Height);

    return TRUE;
}

static MI_S32 _mi_rgn_cal_frontbuffer(MI_RGN_ChPorHeadData_t *pstChPortHeadData, MI_RGN_ChPortListData_t *pstChPortListData, MI_RGN_FbMultiData_t **pstTmpFbMultiData)
{
    MI_RGN_ChnPortListDataDesc_t *pos = NULL, *posN = NULL;
    MI_BOOL bXposOverLap = FALSE, bYposOverLap = FALSE, bDoOverlap = FALSE;
    MI_U8 i = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_RGN_FrontBufferDesc_t *pstRecordTheNearestOne = NULL;
    MI_RGN_FrontBufferDesc_t *pstRecordTheEmptyOne = NULL;
    MI_RGN_ChnPortListDataDesc_t *pChnPortListDataDesc = NULL;
    MI_U32 u32CurDistance = 0xFFFFFFFF;
    MI_U32 u32Distance = 0;
    MI_U8 u8TargetIdx = 0;
    MI_BOOL bHwSupportXposOverlap = FALSE;

    DBG_ENTER(2475);
    MI_RGN_PTR_CHECK(2477, pstChPortHeadData, MI_SYS_BUG(2477));
    MI_RGN_PTR_CHECK(2478, pstChPortListData, MI_SYS_BUG(2478));

    DBG_INFO(2481, "Start to cal osd x %d y %d w %d h %d\n", pstChPortListData->stAttachedChnPortPara.stPoint.u32X,
             pstChPortListData->stAttachedChnPortPara.stPoint.u32Y, pstChPortListData->stRgnAttr.stOsdInitParam.stSize.u32Width,
             pstChPortListData->stRgnAttr.stOsdInitParam.stSize.u32Height);
    for (i = 0; i + pstChPortHeadData->u16FbUseCnt < MI_RGN_SUPPORT_MAX_GWIN; i++)
    {
        if (pstTmpFbMultiData[i] == NULL)
        {
            pstTmpFbMultiData[i] = (MI_RGN_FbMultiData_t *)CamOsMemAlloc(sizeof(MI_RGN_FbMultiData_t));
            mi_rgn_MemAllocCnt(pstTmpFbMultiData[i], sizeof(MI_RGN_FbMultiData_t), TRUE);
            MI_SYS_BUG_ON(2488, !pstTmpFbMultiData[i]);
            memset(pstTmpFbMultiData[i], 0, sizeof(MI_RGN_FbMultiData_t));
            CAM_OS_INIT_LIST_HEAD(&pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc);
            pstRecordTheEmptyOne = &pstTmpFbMultiData[i]->stFbDesc;
            u8TargetIdx = i;
            break;
        }
        else
        {
            _mi_rgn_drv_calculate_pos_distance(pstChPortListData->stAttachedChnPortPara.stPoint.u32X,
                                               pstChPortListData->stAttachedChnPortPara.stPoint.u32Y,
                                               pstChPortListData->stRgnAttr.stOsdInitParam.stSize.u32Width,
                                               pstChPortListData->stRgnAttr.stOsdInitParam.stSize.u32Height,
                                               &pstTmpFbMultiData[i]->stFbDesc, &u32Distance);
            if (u32CurDistance > u32Distance)
            {
                u32CurDistance = u32Distance;
                pstRecordTheNearestOne = &pstTmpFbMultiData[i]->stFbDesc;
                u8TargetIdx = i;
            }
        }
    }
    if (pstRecordTheEmptyOne)
    {
        pChnPortListDataDesc = (MI_RGN_ChnPortListDataDesc_t *)CamOsMemAlloc(sizeof(MI_RGN_ChnPortListDataDesc_t));
        mi_rgn_MemAllocCnt(pChnPortListDataDesc, sizeof(MI_RGN_ChnPortListDataDesc_t), TRUE);
        MI_SYS_BUG_ON(2513, !pChnPortListDataDesc);
        memset(pChnPortListDataDesc, 0, sizeof(MI_RGN_ChnPortListDataDesc_t));
        pChnPortListDataDesc->stRgnCanvasRec = pstChPortListData->stBack;
        pChnPortListDataDesc->stChnPortParaRec = pstChPortListData->stAttachedChnPortPara;
        pChnPortListDataDesc->u8IdRec = pstChPortListData->u8Id;
        pstRecordTheEmptyOne->bSetAttr |= pstChPortListData->bSetAttr;
        pstRecordTheEmptyOne->bUpdate |= pstChPortListData->bUpdate;
        pstChPortListData->bUpdate = FALSE;
        pstChPortListData->bSetAttr = FALSE;
        pstRecordTheEmptyOne->u8DescCnt++;
        CAM_OS_LIST_ADD_TAIL(&pChnPortListDataDesc->chPortListDataDesc, &pstRecordTheEmptyOne->chPortListDataDesc);
        DBG_INFO(2524, "Reason Use empty buffer! Idx %d\n", u8TargetIdx);
    }
    else if (pstRecordTheNearestOne)
    {
        pChnPortListDataDesc = (MI_RGN_ChnPortListDataDesc_t *)CamOsMemAlloc(sizeof(MI_RGN_ChnPortListDataDesc_t));
        mi_rgn_MemAllocCnt(pChnPortListDataDesc, sizeof(MI_RGN_ChnPortListDataDesc_t), TRUE);
        MI_SYS_BUG_ON(2529, !pChnPortListDataDesc);
        memset(pChnPortListDataDesc, 0, sizeof(MI_RGN_ChnPortListDataDesc_t));
        pChnPortListDataDesc->stRgnCanvasRec = pstChPortListData->stBack;
        pChnPortListDataDesc->stChnPortParaRec = pstChPortListData->stAttachedChnPortPara;
        pChnPortListDataDesc->u8IdRec = pstChPortListData->u8Id;
        pstRecordTheNearestOne->bSetAttr |= pstChPortListData->bSetAttr;
        pstRecordTheNearestOne->bUpdate |= pstChPortListData->bUpdate;
        pstChPortListData->bUpdate = FALSE;
        pstChPortListData->bSetAttr = FALSE;
        pstRecordTheNearestOne->u8DescCnt++;
        CAM_OS_LIST_ADD_TAIL(&pChnPortListDataDesc->chPortListDataDesc, &pstRecordTheNearestOne->chPortListDataDesc);
        DBG_INFO(2540, "Reason: Near region ! Idx %d\n", u8TargetIdx);
    }
    s32Ret = _mi_rgn_drv_caculate_frontbuffer_size(&pstTmpFbMultiData[u8TargetIdx]->stFbDesc);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN;)
    {
        if (i == u8TargetIdx)
        {
            i++;
            continue;
        }
        {
            if (pstTmpFbMultiData[i] != NULL)
            {
                if (!CAM_OS_LIST_EMPTY(&pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc))
                {
                    bXposOverLap = (pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer.stPoint.u32X <= pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer.stPoint.u32X + pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer.stFront.stSize.u32Width - 1)
                                   && (pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer.stPoint.u32X <= pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer.stPoint.u32X + pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer.stFront.stSize.u32Width - 1);
                    bYposOverLap = (pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer.stPoint.u32Y <= pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer.stPoint.u32Y + pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer.stFront.stSize.u32Height - 1)
                                   && (pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer.stPoint.u32Y <= pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer.stPoint.u32Y + pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer.stFront.stSize.u32Height - 1);
                    bHwSupportXposOverlap = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_XPOS_OVERLAP_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
                    bDoOverlap = FALSE;
                    if (bXposOverLap && !bHwSupportXposOverlap)
                    {
                        bDoOverlap = TRUE;
                    }
                    else if (bXposOverLap && bYposOverLap)
                    {
                        bDoOverlap = TRUE;
                    }
                    if (bDoOverlap)
                    {
                        DBG_INFO(2588, "Overlap!\n");
                        if (i < u8TargetIdx)
                        {
                            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstTmpFbMultiData[u8TargetIdx]->stFbDesc.chPortListDataDesc, chPortListDataDesc)
                            {
                                CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                                pstTmpFbMultiData[u8TargetIdx]->stFbDesc.u8DescCnt--;
                                CAM_OS_LIST_ADD_TAIL(&pos->chPortListDataDesc, &pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc);
                                pstTmpFbMultiData[i]->stFbDesc.u8DescCnt++;
                            }
                            pstTmpFbMultiData[i]->stFbDesc.bSetAttr |= pstTmpFbMultiData[u8TargetIdx]->stFbDesc.bSetAttr;
                            pstTmpFbMultiData[i]->stFbDesc.bUpdate |= pstTmpFbMultiData[u8TargetIdx]->stFbDesc.bUpdate;
                            memset(&pstTmpFbMultiData[u8TargetIdx]->stFbDesc.stFrontBuffer, 0, sizeof(MI_RGN_FrontBufferInfo_t));
                            mi_rgn_MemFreeCnt(pstTmpFbMultiData[u8TargetIdx], TRUE);
                            CamOsMemRelease(pstTmpFbMultiData[u8TargetIdx]);
                            pstTmpFbMultiData[u8TargetIdx] = NULL;
                            s32Ret = _mi_rgn_drv_caculate_frontbuffer_size(&pstTmpFbMultiData[i]->stFbDesc);
                            if (s32Ret != MI_SUCCESS)
                            {
                                return s32Ret;
                            }
                            u8TargetIdx = i;
                        }
                        else
                        {
                            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc, chPortListDataDesc)
                            {
                                CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                                pstTmpFbMultiData[i]->stFbDesc.u8DescCnt--;
                                CAM_OS_LIST_ADD_TAIL(&pos->chPortListDataDesc, &pstTmpFbMultiData[u8TargetIdx]->stFbDesc.chPortListDataDesc);
                                pstTmpFbMultiData[u8TargetIdx]->stFbDesc.u8DescCnt++;
                            }
                            pstTmpFbMultiData[u8TargetIdx]->stFbDesc.bSetAttr |= pstTmpFbMultiData[i]->stFbDesc.bSetAttr;
                            pstTmpFbMultiData[u8TargetIdx]->stFbDesc.bUpdate |= pstTmpFbMultiData[i]->stFbDesc.bUpdate;
                            memset(&pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer, 0, sizeof(MI_RGN_FrontBufferInfo_t));
                            mi_rgn_MemFreeCnt(pstTmpFbMultiData[i], TRUE);
                            CamOsMemRelease(pstTmpFbMultiData[i]);
                            pstTmpFbMultiData[i] = NULL;
                            s32Ret = _mi_rgn_drv_caculate_frontbuffer_size(&pstTmpFbMultiData[u8TargetIdx]->stFbDesc);
                            if (s32Ret != MI_SUCCESS)
                            {
                                return s32Ret;
                            }
                        }
                        i = 0;
                        continue;
                    }
                }
            }
        }
        i++;
    }
    DBG_INFO(2639, "Cal end!\n");

    return s32Ret;
}

static inline MI_BOOL _mi_rgn_drv_adjust_buf_opt(MI_RGN_FrontBufferDesc_t *pstNew, MI_RGN_FrontBufferDesc_t *pstOld, MI_RGN_FrontBufferDesc_t *pstUse, MI_BOOL *pbAllocBuf, MI_BOOL *pbInitBuf, MI_BOOL *pbBlit, MI_BOOL *pbDelOld, MI_BOOL bLessBuf)
{
    MI_RGN_ChnPortListDataDesc_t *pos = NULL;
    MI_RGN_ChnPortListDataDesc_t *posN = NULL;
    MI_RGN_ChnPortListDataDesc_t *posM = NULL;
    struct CamOsListHead_t stListForSort;

    *pbAllocBuf = FALSE;
    *pbInitBuf = FALSE;
    *pbBlit = FALSE;
    *pbDelOld = FALSE;
    if (!pstNew)
    {
        *pbDelOld = TRUE;
        DBG_INFO(2660, "New buf is empty, and Mul buf need to del it if exist .\n");
        return TRUE;
    }
    CAM_OS_INIT_LIST_HEAD(&stListForSort);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstNew->chPortListDataDesc, chPortListDataDesc)
    {
        CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
        CAM_OS_LIST_FOR_EACH_ENTRY(posM, &stListForSort, chPortListDataDesc)
        {
            if (posM->stChnPortParaRec.unPara.stOsdChnPort.u32Layer > pos->stChnPortParaRec.unPara.stOsdChnPort.u32Layer)
            {
                break;
            }
            else if (posM->stChnPortParaRec.unPara.stOsdChnPort.u32Layer == pos->stChnPortParaRec.unPara.stOsdChnPort.u32Layer)
            {
                if (posM->u8IdRec > pos->u8IdRec)
                {
                    break;
                }
            }
        }
        CAM_OS_LIST_ADD_TAIL(&pos->chPortListDataDesc, &posM->chPortListDataDesc);
    }
    CAM_OS_LIST_ADD(&pstNew->chPortListDataDesc, &stListForSort);
    CAM_OS_LIST_DEL(&stListForSort);
    if (!pstOld)
    {
        *pbBlit = TRUE;
        DBG_INFO(2685, "New buf is not empty, Must blit!.\n");
        *pbAllocBuf = TRUE;
        return TRUE;
    }
    else if (_mi_rgn_drv_check_frontbuffer_resize_flag(&pstOld->stFrontBuffer.stFront, &pstNew->stFrontBuffer.stFront))
    {
        *pbDelOld = TRUE;
        *pbBlit = TRUE;
        *pbAllocBuf = TRUE;
        DBG_INFO(2695, "New buf is different, need del old first. New buf need blit, new 0x%llx old 0x%llx!\n",
                 pstNew->stFrontBuffer.stFront.phyAddr, pstOld->stFrontBuffer.stFront.phyAddr);
        return TRUE;
    }
    else
    {
        if (pstNew->u8DescCnt != pstUse->u8DescCnt)
        {
            *pbInitBuf = TRUE;
            *pbBlit = TRUE;
            DBG_INFO(2704, "List count not match cur is %d new is %d need init and blit!!\n", pstNew->u8DescCnt, pstNew->u8DescCnt);
        }
        else if (pstNew->bUpdate)
        {
            *pbBlit = TRUE;
            DBG_INFO(2712, "bUpdate flag is raise, must blit!\n");
            if (pstNew->u8DescCnt > 1)
            {
                *pbInitBuf = TRUE;
                DBG_INFO(2716, "And buf cnt is larger than 1 must init buf!\n");
            }
            if (pstNew->stFrontBuffer.stPoint.u32X != CAM_OS_LIST_FIRST_ENTRY(&pstNew->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc)->stChnPortParaRec.stPoint.u32X
                && CAM_OS_LIST_FIRST_ENTRY(&pstNew->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc)->stChnPortParaRec.stPoint.u32X
                       != CAM_OS_LIST_FIRST_ENTRY(&pstUse->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc)->stChnPortParaRec.stPoint.u32X)
            {
                DBG_INFO(2723, "[Update] Xpos has offset gap and x pos is changed so need init buf.\n");
                *pbInitBuf = TRUE;
            }
        }
        else if (pstNew->bSetAttr)
        {
            DBG_INFO(2730, "bSetAttr flag is raise!\n");
            if (pstNew->u8DescCnt > 1)
            {
                *pbInitBuf = TRUE;
                *pbBlit = TRUE;
                DBG_INFO(2735, "Buf cnt is larger than 1 must init buf and blit!\n");
            }
            else
            {
                pos = CAM_OS_LIST_FIRST_ENTRY(&pstNew->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                posN = CAM_OS_LIST_FIRST_ENTRY(&pstOld->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                posM = CAM_OS_LIST_FIRST_ENTRY(&pstUse->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                if (pos->stChnPortParaRec.stPoint.u32X - pstNew->stFrontBuffer.stPoint.u32X != posN->stChnPortParaRec.stPoint.u32X - pstOld->stFrontBuffer.stPoint.u32X
                    || pos->stChnPortParaRec.stPoint.u32X - pstNew->stFrontBuffer.stPoint.u32X != posM->stChnPortParaRec.stPoint.u32X - pstUse->stFrontBuffer.stPoint.u32X)
                {
                    DBG_INFO(2747, "[Setattr] Xpos has offset gap and x pos is changed so need init buf.\n");
                    *pbInitBuf = TRUE;
                    *pbBlit = TRUE;
                }
                else
                {
                    MI_SYS_BUG_ON(2756, !pstUse);
                    DBG_INFO(2757, "Need update pos, bShow and alphaAttr to current used buf.\n");
                    pstUse->stFrontBuffer.stOsdAlphaAttr = pstNew->stFrontBuffer.stOsdAlphaAttr;
                    pstUse->stFrontBuffer.stPoint = pstNew->stFrontBuffer.stPoint;
                    pstUse->stFrontBuffer.bShow = pstNew->stFrontBuffer.bShow;
                    pstOld->stFrontBuffer.stOsdAlphaAttr = pstNew->stFrontBuffer.stOsdAlphaAttr;
                    pstOld->stFrontBuffer.stPoint = pstNew->stFrontBuffer.stPoint;
                    pstOld->stFrontBuffer.bShow = pstNew->stFrontBuffer.bShow;
                    memcpy(&posM->stChnPortParaRec, &pos->stChnPortParaRec, sizeof(MI_RGN_ChnPortParam_t));
                    memcpy(&posN->stChnPortParaRec, &pos->stChnPortParaRec, sizeof(MI_RGN_ChnPortParam_t));
                    return FALSE;
                }
            }
        }
        else
        {
            if (pstNew->u8DescCnt)
            {
                posN = CAM_OS_LIST_FIRST_ENTRY(&pstOld->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                posM = CAM_OS_LIST_FIRST_ENTRY(&pstUse->chPortListDataDesc, MI_RGN_ChnPortListDataDesc_t, chPortListDataDesc);
                CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstNew->chPortListDataDesc, chPortListDataDesc)
                {
                    if (CAM_OS_LIST_EMPTY(&posN->chPortListDataDesc)
                        || CAM_OS_LIST_EMPTY(&posM->chPortListDataDesc)
                        || pos->stRgnCanvasRec.phyAddr != posN->stRgnCanvasRec.phyAddr
                        || pos->stRgnCanvasRec.phyAddr != posM->stRgnCanvasRec.phyAddr)
                    {
                        DBG_INFO(2783, "Back buf compared with the old/current one is different!!! need blit!! old is 0x%llx current is 0x%llx new is 0x%llx\n",
                                 posN->stRgnCanvasRec.phyAddr, posM->stRgnCanvasRec.phyAddr, pos->stRgnCanvasRec.phyAddr);
                        *pbBlit = TRUE;
                        if (pstNew->u8DescCnt > 1)
                        {
                            *pbInitBuf = TRUE;
                            DBG_INFO(2788, "And buf cnt is larger than 1 must init buf\n");
                        }
                        else if (pos->stChnPortParaRec.stPoint.u32X - pstNew->stFrontBuffer.stPoint.u32X != posN->stChnPortParaRec.stPoint.u32X - pstOld->stFrontBuffer.stPoint.u32X
                                 || pos->stChnPortParaRec.stPoint.u32X - pstNew->stFrontBuffer.stPoint.u32X != posM->stChnPortParaRec.stPoint.u32X - pstUse->stFrontBuffer.stPoint.u32X)
                        {
                            DBG_INFO(2795, "Xpos has offset gap and x pos is changed so need init buf.\n");
                            *pbInitBuf = TRUE;
                        }
                        goto CHECK_LESS_BUF;
                    }
                    posN = CAM_OS_LIST_NEXT_ENTRY(posN, chPortListDataDesc);
                    posM = CAM_OS_LIST_NEXT_ENTRY(posM, chPortListDataDesc);
                }
            }
            DBG_INFO(2806, "Nothing to do!!\n");
            return FALSE;
        }
    }

CHECK_LESS_BUF:
    if (bLessBuf)
    {
        *pbInitBuf = FALSE;
        *pbAllocBuf = TRUE;
        DBG_INFO(2815, "Lack buf, and alloc buf!\n");
    }
    else
    {
        pstNew->stFrontBuffer.stFront.phyAddr = pstOld->stFrontBuffer.stFront.phyAddr;
        pstNew->stFrontBuffer.stFront.virtAddr = pstOld->stFrontBuffer.stFront.virtAddr;
        pstNew->stFrontBuffer.stFront.u32Stride = _mi_rgn_drv_calpixstride(pstOld->stFrontBuffer.stFront.ePixelFmt, &pstOld->stFrontBuffer.stFront.stSize);
    }

    return TRUE;
}

static MI_S32 _mi_rgn_drv_rebuild_frontbuffer(MI_RGN_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_ChPortListData_t *pstChPortListData = NULL;
    MI_RGN_BufDrawWork_t *pstBufDrawWork = NULL;
    MI_RGN_FbMultiData_t *pstFbMultiData[MI_RGN_MAX_GWIN];
    MI_RGN_FbMultiData_t *pstTmpFbMultiData[MI_RGN_MAX_GWIN];
    MI_RGN_FbMultiData_t *pstFbMultiDataCur[MI_RGN_MAX_GWIN];
    MI_RGN_CanvasInfo_t gstTmpAllocBuf[MI_RGN_MAX_GWIN];
    MI_RGN_FbMultiData_t *posFbMulData = NULL, *posNFbMulData = NULL;
    MI_RGN_ChnPortListDataDesc_t *pos = NULL, *posN = NULL;
    MI_RGN_ChnPortListDataDesc_t *pChnPortListDataDesc = NULL;
    MI_U32 u32ShortDistance = 0xFFFFFFFF, u32LongDistance = 0;
    MI_U32 u32CurDis = 0;
    MI_RGN_ChPortListData_t *pNear = NULL, *pFar = NULL;
    MI_BOOL bHwSupportOverlap = FALSE;
    MI_RGN_FrontBufferDesc_t *pstFrontBufferDescNew = NULL;
    MI_RGN_FrontBufferDesc_t *pstFrontBufferDescOld = NULL;
    MI_RGN_FrontBufferDesc_t *pstFrontBufferDescCur = NULL;
    MI_RGN_Point_t stPos;
    MI_U8 i = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 au8BufName[32];
    MI_BOOL bBlitBuf[MI_RGN_MAX_GWIN];
    MI_BOOL bInitBuf[MI_RGN_MAX_GWIN];
    MI_BOOL bDelOldBuf[MI_RGN_MAX_GWIN];
    MI_BOOL bLessBuf[MI_RGN_MAX_GWIN];
    MI_BOOL bCurDoBuf[MI_RGN_MAX_GWIN];
    MI_BOOL bAllocBuf = FALSE;
    MI_RGN_HashMapHeadData_t *pstHashMapHeadData = CAM_OS_CONTAINER_OF(pstChPortHeadData, MI_RGN_HashMapHeadData_t, stChnPortHeadData);

    if (pstChPortHeadData->bDoRebuildBuf)
    {
        DBG_INFO(2861, "############################Start Mod %d Dev %d Chn %d Port %d############################\n",
                 pstHashMapHeadData->stChnPort.eModId, pstHashMapHeadData->stChnPort.s32DevId, pstHashMapHeadData->stChnPort.s32ChnId,
                 pstHashMapHeadData->stChnPort.s32OutputPortId);
        memset(&stPos, 0, sizeof(MI_RGN_Point_t));
        memset(pstFbMultiData, 0, sizeof(pstFbMultiData));
        memset(pstFbMultiDataCur, 0, sizeof(pstFbMultiDataCur));
        memset(pstTmpFbMultiData, 0, sizeof(pstTmpFbMultiData));
        memset(gstTmpAllocBuf, 0, sizeof(gstTmpAllocBuf));
        memset(bCurDoBuf, 0, sizeof(bCurDoBuf));

        bHwSupportOverlap = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_OVERLAP_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
        if (bHwSupportOverlap && (pstChPortHeadData->u16OverlayCnt + pstChPortHeadData->u16FbUseCnt <= MI_RGN_SUPPORT_MAX_GWIN))
        {
            i = 0;
            CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
            {
                pstTmpFbMultiData[i] = (MI_RGN_FbMultiData_t *)CamOsMemAlloc(sizeof(MI_RGN_FbMultiData_t));
                mi_rgn_MemAllocCnt(pstTmpFbMultiData[i], sizeof(MI_RGN_FbMultiData_t), TRUE);
                MI_SYS_BUG_ON(2878, !pstTmpFbMultiData[i]);
                memset(pstTmpFbMultiData[i], 0, sizeof(MI_RGN_FbMultiData_t));
                CAM_OS_INIT_LIST_HEAD(&pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc);
                pChnPortListDataDesc = (MI_RGN_ChnPortListDataDesc_t *)CamOsMemAlloc(sizeof(MI_RGN_ChnPortListDataDesc_t));
                mi_rgn_MemAllocCnt(pChnPortListDataDesc, sizeof(MI_RGN_ChnPortListDataDesc_t), TRUE);
                MI_SYS_BUG_ON(2882, !pChnPortListDataDesc);
                memset(pChnPortListDataDesc, 0, sizeof(MI_RGN_ChnPortListDataDesc_t));
                memcpy(&pChnPortListDataDesc->stRgnCanvasRec, &pstChPortListData->stBack, sizeof(MI_RGN_CanvasInfo_t));
                memcpy(&pChnPortListDataDesc->stChnPortParaRec, &pstChPortListData->stAttachedChnPortPara, sizeof(MI_RGN_ChnPortParam_t));
                pChnPortListDataDesc->u8IdRec = pstChPortListData->u8Id;
                pstTmpFbMultiData[i]->stFbDesc.bSetAttr |= pstChPortListData->bSetAttr;
                pstTmpFbMultiData[i]->stFbDesc.bUpdate |= pstChPortListData->bUpdate;
                pstTmpFbMultiData[i]->stFbDesc.u8DescCnt++;
                pstChPortListData->bUpdate = FALSE;
                pstChPortListData->bSetAttr = FALSE;
                CAM_OS_LIST_ADD_TAIL(&pChnPortListDataDesc->chPortListDataDesc, &pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc);
                memset(&pstTmpFbMultiData[i]->stFbDesc.stFrontBuffer, 0, sizeof(MI_RGN_FrontBufferInfo_t));
                s32Ret = _mi_rgn_drv_caculate_frontbuffer_size(&pstTmpFbMultiData[i]->stFbDesc);
                if (s32Ret != MI_SUCCESS)
                {
                    goto EXIT;
                }
                i++;
            }
        }
        else
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
            {
                u32CurDis = pstChPortListData->stAttachedChnPortPara.stPoint.u32X * pstChPortListData->stAttachedChnPortPara.stPoint.u32X
                            + pstChPortListData->stAttachedChnPortPara.stPoint.u32Y * pstChPortListData->stAttachedChnPortPara.stPoint.u32Y;
                if (u32ShortDistance > u32CurDis)
                {
                    pNear = pstChPortListData;
                    u32ShortDistance = u32CurDis;
                }
                if (u32LongDistance < u32CurDis)
                {
                    pFar = pstChPortListData;
                    u32LongDistance = u32CurDis;
                }
            }
            if (pNear == pFar)
            {
                if (pNear)
                {
                    s32Ret = _mi_rgn_cal_frontbuffer(pstChPortHeadData, pNear, pstTmpFbMultiData);
                    if (s32Ret != MI_SUCCESS)
                    {
                        goto EXIT;
                    }
                }
            }
            else
            {
                if (pNear)
                {
                    s32Ret = _mi_rgn_cal_frontbuffer(pstChPortHeadData, pNear, pstTmpFbMultiData);
                    if (s32Ret != MI_SUCCESS)
                    {
                        goto EXIT;
                    }
                }
                if (pFar)
                {
                    s32Ret = _mi_rgn_cal_frontbuffer(pstChPortHeadData, pFar, pstTmpFbMultiData);
                    if (s32Ret != MI_SUCCESS)
                    {
                        goto EXIT;
                    }
                }
            }
            CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
            {
                if (pstChPortListData != pNear && pstChPortListData != pFar)
                {
                    s32Ret = _mi_rgn_cal_frontbuffer(pstChPortHeadData, pstChPortListData, pstTmpFbMultiData);
                    if (s32Ret != MI_SUCCESS)
                    {
                        goto EXIT;
                    }
                }
            }
        }

        for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
        {
            if (pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt >= pstChPortHeadData->u8SetMulListCnt)
            {
                while (pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt > pstChPortHeadData->u8SetMulListCnt)
                {
                    posFbMulData = CAM_OS_LIST_LAST_ENTRY(&pstChPortHeadData->astFbMultiDataHead[i].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
                    pstFrontBufferDescCur = &posFbMulData->stFbDesc;
                    if (!_mi_rgn_drv_check_canvasinfo_empty(&pstFrontBufferDescCur->stFrontBuffer.stFront))
                    {
                        if (pstFrontBufferDescCur->bUsed)
                        {
                            _mi_rgn_drv_pre_queue_del_work(&pstFrontBufferDescCur->stFrontBuffer, pstChPortHeadData->u8ProcessQNum, &pstChPortHeadData->bufDelWorkList);
                        }
                        else
                        {
                            MI_SYS_BUG_ON(3014, MI_RGN_OK != _mi_rgn_drv_misys_buf_del(&pstFrontBufferDescCur->stFrontBuffer.stFront));
                        }
                    }
                    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstFrontBufferDescCur->chPortListDataDesc, chPortListDataDesc)
                    {
                        pstFrontBufferDescCur->u8DescCnt--;
                        CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                        mi_rgn_MemFreeCnt(pos, TRUE);
                        CamOsMemRelease(pos);
                    }
                    CAM_OS_LIST_DEL(&posFbMulData->multiDatalist);
                    mi_rgn_MemFreeCnt(posFbMulData, TRUE);
                    CamOsMemRelease(posFbMulData);
                    pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt--;
                    DBG_INFO(3026, "Cut the mul list left: %d\n", pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt);
                }
            }
            if (CAM_OS_LIST_EMPTY(&pstChPortHeadData->astFbMultiDataHead[i].multiDatalist))
            {
                pstFbMultiData[i] = NULL;
                pstFbMultiDataCur[i] = NULL;
            }
            else
            {
                pstFbMultiData[i] = CAM_OS_LIST_LAST_ENTRY(&pstChPortHeadData->astFbMultiDataHead[i].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
                pstFbMultiDataCur[i] = CAM_OS_LIST_FIRST_ENTRY(&pstChPortHeadData->astFbMultiDataHead[i].multiDatalist, MI_RGN_FbMultiData_t, multiDatalist);
            }
            bLessBuf[i] = (pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt < pstChPortHeadData->u8SetMulListCnt);
        }
        if (!pstChPortHeadData->u8SetMulListCnt)
        {
            DBG_WRN(3042, "Mul list cnt setting is zero!\n");
            s32Ret = MI_SUCCESS;
            goto EXIT;
        }
        for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
        {
            pstFrontBufferDescNew = pstTmpFbMultiData[i] ? &pstTmpFbMultiData[i]->stFbDesc : NULL;
            pstFrontBufferDescOld = pstFbMultiData[i] ? &pstFbMultiData[i]->stFbDesc : NULL;
            pstFrontBufferDescCur = pstFbMultiDataCur[i] ? &pstFbMultiDataCur[i]->stFbDesc : NULL;
            DBG_INFO(3053, "######################Check idx %d start##############################\n", i);
            bCurDoBuf[i] = _mi_rgn_drv_adjust_buf_opt(pstFrontBufferDescNew, pstFrontBufferDescOld, pstFrontBufferDescCur, &bAllocBuf, &bInitBuf[i],
                                                      &bBlitBuf[i], &bDelOldBuf[i], bLessBuf[i]);
            pstChPortHeadData->astFbMultiDataHead[i].bDoBuf |= bCurDoBuf[i];
            if (bAllocBuf)
            {
                DBG_INFO(3059, "Creat a new buffer\n");
                MI_SYS_BUG_ON(3060, !pstFrontBufferDescNew);
                memset(au8BufName, 0, sizeof(au8BufName));
                sprintf((char *)au8BufName, "rgnfb%d_%d_%d_%d_%d", pstHashMapHeadData->stChnPort.eModId, pstHashMapHeadData->stChnPort.s32DevId,
                        pstHashMapHeadData->stChnPort.s32ChnId, pstHashMapHeadData->stChnPort.s32OutputPortId, i);
                memcpy(&gstTmpAllocBuf[i], &pstFrontBufferDescNew->stFrontBuffer.stFront, sizeof(MI_RGN_CanvasInfo_t));
                s32Ret = _mi_rgn_drv_misys_buf_alloc(&gstTmpAllocBuf[i], (MI_U8 *)"mma_heap_name0", au8BufName, FALSE);
                if (s32Ret != MI_SUCCESS)
                {
                    memset(&gstTmpAllocBuf[i], 0, sizeof(MI_RGN_CanvasInfo_t));
                    DBG_EXIT_ERR(3070, "_mi_rgn_drv_misys_buf_alloc fail.\n");
                    goto EXIT;
                }
                memcpy(&pstFrontBufferDescNew->stFrontBuffer.stFront, &gstTmpAllocBuf[i], sizeof(MI_RGN_CanvasInfo_t));
            }
            DBG_INFO(3075, "######################Check idx %d end##############################\n", i);
        }

        _mi_rgn_drv_create_draw_work(&pstBufDrawWork);
        for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
        {
            MI_SYS_BUG_ON(3084, pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt > pstChPortHeadData->u8SetMulListCnt);
            pstFrontBufferDescNew = pstTmpFbMultiData[i] ? &pstTmpFbMultiData[i]->stFbDesc : NULL;
            if (bCurDoBuf[i])
            {
                if (bDelOldBuf[i])
                {
                    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(posFbMulData, posNFbMulData, &pstChPortHeadData->astFbMultiDataHead[i].multiDatalist, multiDatalist)
                    {
                        if (!_mi_rgn_drv_check_canvasinfo_empty(&posFbMulData->stFbDesc.stFrontBuffer.stFront))
                        {
                            if (posFbMulData->stFbDesc.bUsed)
                            {
                                _mi_rgn_drv_pre_queue_del_work(&posFbMulData->stFbDesc.stFrontBuffer, pstChPortHeadData->u8ProcessQNum, &pstChPortHeadData->bufDelWorkList);
                            }
                            else
                            {
                                MI_SYS_BUG_ON(3098, MI_RGN_OK != _mi_rgn_drv_misys_buf_del(&posFbMulData->stFbDesc.stFrontBuffer.stFront));
                            }
                        }
                        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &posFbMulData->stFbDesc.chPortListDataDesc, chPortListDataDesc)
                        {
                            posFbMulData->stFbDesc.u8DescCnt--;
                            CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                            mi_rgn_MemFreeCnt(pos, TRUE);
                            CamOsMemRelease(pos);
                        }
                        CAM_OS_LIST_DEL(&posFbMulData->multiDatalist);
                        pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt--;
                        mi_rgn_MemFreeCnt(posFbMulData, TRUE);
                        CamOsMemRelease(posFbMulData);
                        pstFbMultiData[i] = NULL;
                    }
                }
                if (bInitBuf[i])
                {
                    MI_SYS_BUG_ON(3114, !pstFrontBufferDescNew);
                    _mi_rgn_drv_enqueue_buf_init_opt(&pstFrontBufferDescNew->stFrontBuffer.stFront, &pstBufDrawWork->stDrawWorkData.bufOptList);
                }
                if (bBlitBuf[i])
                {
                    MI_SYS_BUG_ON(3119, !pstFrontBufferDescNew);
                    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFrontBufferDescNew->chPortListDataDesc, chPortListDataDesc)
                    {
                        if (pos->stChnPortParaRec.bShow || pstFrontBufferDescNew->u8DescCnt <= 1)
                        {
                            stPos.u32X = pos->stChnPortParaRec.stPoint.u32X - pstFrontBufferDescNew->stFrontBuffer.stPoint.u32X;
                            stPos.u32Y = pos->stChnPortParaRec.stPoint.u32Y - pstFrontBufferDescNew->stFrontBuffer.stPoint.u32Y;
                            DBG_INFO(3129, "Layer %d, idx %d\n", pos->stChnPortParaRec.unPara.stOsdChnPort.u32Layer, i);
                            _mi_rgn_drv_enqueue_buf_blit_opt(&pstFrontBufferDescNew->stFrontBuffer.stFront, &pos->stRgnCanvasRec, &stPos,
                                                             &pstBufDrawWork->stDrawWorkData.bufOptList);
                        }
                    }
                }
                if (pstTmpFbMultiData[i])
                {
                    if (!bLessBuf[i])
                    {
                        if (pstFbMultiData[i])
                        {
                            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstFbMultiData[i]->stFbDesc.chPortListDataDesc, chPortListDataDesc)
                            {
                                pstFbMultiData[i]->stFbDesc.u8DescCnt--;
                                CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                                mi_rgn_MemFreeCnt(pos, TRUE);
                                CamOsMemRelease(pos);
                            }
                            CAM_OS_LIST_DEL(&pstFbMultiData[i]->multiDatalist);
                            pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt--;
                            mi_rgn_MemFreeCnt(pstFbMultiData[i], TRUE);
                            CamOsMemRelease(pstFbMultiData[i]);
                            pstFbMultiData[i] = NULL;
                        }
                    }
                    CAM_OS_LIST_ADD_TAIL(&pstTmpFbMultiData[i]->multiDatalist, &pstChPortHeadData->astFbMultiDataHead[i].multiDatalist);
                    pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt++;
                    pstTmpFbMultiData[i]->stFbDesc.bUpdate = FALSE;
                    pstTmpFbMultiData[i]->stFbDesc.bSetAttr = FALSE;
                }
            }
            else
            {
                if (pstTmpFbMultiData[i])
                {
                    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc, chPortListDataDesc)
                    {
                        pstTmpFbMultiData[i]->stFbDesc.u8DescCnt--;
                        CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                        mi_rgn_MemFreeCnt(pos, TRUE);
                        CamOsMemRelease(pos);
                    }
                    mi_rgn_MemFreeCnt(pstTmpFbMultiData[i], TRUE);
                    CamOsMemRelease(pstTmpFbMultiData[i]);
                    pstTmpFbMultiData[i] = NULL;
                }
            }
        }
        pstChPortHeadData->bDoRebuildBuf = FALSE;
        pstBufDrawWork->stDrawWorkData.pstHeadData = pstChPortHeadData;
        _mi_rgn_drv_enqueue_draw_work(pstBufDrawWork);
        DBG_INFO(3232, "############################End Mod %d Dev %d Chn %d Port %d############################\n",
                 pstHashMapHeadData->stChnPort.eModId, pstHashMapHeadData->stChnPort.s32DevId, pstHashMapHeadData->stChnPort.s32ChnId,
                 pstHashMapHeadData->stChnPort.s32OutputPortId);
    }

    return MI_SUCCESS;

EXIT:
    for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
    {
        if (!_mi_rgn_drv_check_canvasinfo_empty(&gstTmpAllocBuf[i]))
        {
            _mi_rgn_drv_misys_buf_del(&gstTmpAllocBuf[i]);
        }
    }
    for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
    {
        if (pstTmpFbMultiData[i])
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstTmpFbMultiData[i]->stFbDesc.chPortListDataDesc, chPortListDataDesc)
            {
                CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                mi_rgn_MemFreeCnt(pos, TRUE);
                CamOsMemRelease(pos);
            }
            mi_rgn_MemFreeCnt(pstTmpFbMultiData[i], TRUE);
            CamOsMemRelease(pstTmpFbMultiData[i]);
            pstTmpFbMultiData[i] = NULL;
        }
    }

    return s32Ret;
}

static MI_S32 _mi_rgn_drv_window_wait_for_buffer_ready(MI_RGN_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_PTR_CHECK(3265, pstChPortHeadData, MI_SYS_BUG_ON(3265, TRUE));

    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bDoRebuildBuf = FALSE;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
    _mi_rgn_drv_flush_work(pstChPortHeadData);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_window_check_front_buffer_busy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_ChPortListData_t *pstChPortListData = (MI_RGN_ChPortListData_t *)hHandle;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3282, pstChPortListData, MI_SYS_BUG_ON(3282, TRUE));
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3286, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bDoRebuildBuf = FALSE;
    pstChPortHeadData->eBufState = E_MI_RGN_FRONT_BUF_HOLD;
    DBG_INFO(3293, "Buf holding!\n");
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
    _mi_rgn_drv_flush_work(pstChPortHeadData);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_buf_flip(MI_RGN_ChPorHeadData_t *pstChPortHeadData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChPortHeadData->bFlipBuf)
    {
        CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
        s32Ret = _mi_rgn_drv_rebuild_frontbuffer(pstChPortHeadData);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
            return s32Ret;
        }
        pstChPortHeadData->bSwapBuf = TRUE;
        CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
        _mi_rgn_drv_flush_work(pstChPortHeadData);
    }

    return s32Ret;
}

static MI_S32 _mi_rgn_drv_window_blitosd_front_buffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_ChPortListData_t *pstChPortListData = (MI_RGN_ChPortListData_t *)hHandle;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3328, pstChPortListData, MI_SYS_BUG_ON(3328, TRUE));
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3332, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    if (pstChPortHeadData->eBufState != E_MI_RGN_FRONT_BUF_HOLD)
    {
        DBG_ERR(3339, "Front buf state error!!! error state is %d.\n", pstChPortHeadData->eBufState);
        DBG_ERR(3340, "Please read the note of api 'MI_RGN_UpdateCanvas' in region api document.\n");
    }
    else
    {
        pstChPortHeadData->bDoRebuildBuf = TRUE;
        pstChPortListData->bUpdate = TRUE;
        pstChPortHeadData->eBufState = E_MI_RGN_FRONT_BUF_IDLE;
    }
    DBG_INFO(3348, "Buf update!\n");
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
    _mi_rgn_drv_buf_flip(pstChPortHeadData);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_update_front_buffer(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortPara, MI_RGN_CanvasInfo_t *pstFrontBufInfo)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    if (idx >= MI_RGN_SUPPORT_MAX_GWIN)
    {
        DBG_ERR(3361, "Wrong idx\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_PTR_CHECK(3365, pstChnPort, MI_SYS_BUG_ON(3365, TRUE));
    MI_RGN_PTR_CHECK(3366, pstChnPortPara, MI_SYS_BUG_ON(3366, TRUE));
    MI_RGN_PTR_CHECK(3367, pstFrontBufInfo, MI_SYS_BUG_ON(3367, TRUE));
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3372, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->astUpdateFrontBufferInfo[idx].bShow = pstChnPortPara->bShow;
    pstChPortHeadData->astUpdateFrontBufferInfo[idx].stFront = *pstFrontBufInfo;
    pstChPortHeadData->astUpdateFrontBufferInfo[idx].stOsdAlphaAttr = pstChnPortPara->unPara.stOsdChnPort.stOsdAlphaAttr;
    pstChPortHeadData->astUpdateFrontBufferInfo[idx].stPoint = pstChnPortPara->stPoint;
    pstChPortHeadData->astUpdateFrontBufferInfo[idx].bBufSetbyFb = TRUE;
    pstChPortHeadData->u16FbUseCnt = 1;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_clear_front_buffer(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    if (idx >= MI_RGN_SUPPORT_MAX_GWIN)
    {
        DBG_ERR(3394, "Wrong idx\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_PTR_CHECK(3398, pstChnPort, MI_SYS_BUG_ON(3398, TRUE));
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3402, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    memset(&pstChPortHeadData->astUpdateFrontBufferInfo[idx], 0, sizeof(MI_RGN_FrontBufferInfo_t));
    pstChPortHeadData->astUpdateFrontBufferInfo[idx].bBufSetbyFb = FALSE;
    pstChPortHeadData->u16FbUseCnt = 0;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_window_create(MI_RGN_WIN_HANDLER *pHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr, MI_RGN_Attr_t *pstRgnAttr, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_RGN_ChPortListData_t *pstChPortListData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3420, pHandle, MI_SYS_BUG_ON(3420, TRUE));
    MI_RGN_PTR_CHECK(3421, pstChnPort, MI_SYS_BUG_ON(3421, TRUE));
    MI_RGN_PTR_CHECK(3422, pstChnAttr, MI_SYS_BUG_ON(3422, TRUE));
    MI_RGN_PTR_CHECK(3423, pstRgnAttr, MI_SYS_BUG_ON(3423, TRUE));
    MI_RGN_PTR_CHECK(3424, pstCanvasInfo, MI_SYS_BUG_ON(3424, TRUE));

    *pHandle = (MI_RGN_WIN_HANDLER)NULL;
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3430, "Get ch port List fail.\n");
        goto EXIT;
    }
    pstChPortListData = (MI_RGN_ChPortListData_t *)CamOsMemAlloc(sizeof(MI_RGN_ChPortListData_t));
    mi_rgn_MemAllocCnt(pstChPortListData, sizeof(MI_RGN_ChPortListData_t), TRUE);
    MI_RGN_PTR_CHECK(3434, pstChPortListData, {s32ErrorCode = MI_ERR_RGN_NOMEM; goto EXIT;});

    memset(pstChPortListData, 0, sizeof(MI_RGN_ChPortListData_t));
    memcpy(&pstChPortListData->stAttachedChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    memcpy(&pstChPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    memcpy(&pstChPortListData->stRgnAttr, pstRgnAttr, sizeof(MI_RGN_Attr_t));

    *pHandle = (MI_RGN_WIN_HANDLER)pstChPortListData;
    switch (pstRgnAttr->eType)
    {
        case E_MI_RGN_TYPE_OSD:
        {
            _mi_rgn_drv_window_wait_for_buffer_ready(pstChPortHeadData);
            CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
            if (pstChPortHeadData->u16OverlayCnt == MI_RGN_ATTACHED_OSD_MAX)
            {
                mi_rgn_MemFreeCnt(pstChPortListData, TRUE);
                CamOsMemRelease(pstChPortListData);
                DBG_EXIT_ERR(3453, "Osd is full.\n");
                CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
                s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            CAM_OS_LIST_ADD_TAIL(&pstChPortListData->chPortList, &pstChPortHeadData->chPortAttachedOverlayList);
            pstChPortListData->u8Id = pstChPortHeadData->u16OverlayCnt;
            pstChPortHeadData->u16OverlayCnt++;
            memcpy(&pstChPortListData->stBack, pstCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
            DBG_INFO(3461, "Back buf %llx\n", pstChPortListData->stBack.phyAddr);
            if (pstChPortHeadData->eBufState != E_MI_RGN_FRONT_BUF_HOLD)
            {
                pstChPortHeadData->bDoRebuildBuf = TRUE;
                pstChPortListData->bUpdate = TRUE;
            }
            CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
            _mi_rgn_drv_buf_flip(pstChPortHeadData);
        }
        break;
        case E_MI_RGN_TYPE_COVER:
        {
            CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
            if (pstChPortHeadData->u16CoverCnt == MI_RGN_ATTACHED_COVER_MAX)
            {
                mi_rgn_MemFreeCnt(pstChPortListData, TRUE);
                CamOsMemRelease(pstChPortListData);
                DBG_EXIT_ERR(3478, "Cover is full.\n");
                CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
                s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            MI_RGN_LIST_ADD_ORDER(pstChPortListData, &pstChPortHeadData->chPortAttachedCoverList, chPortList,
                                  stAttachedChnPortPara.unPara.stCoverChnPort.u32Layer);
            pstChPortHeadData->u16CoverCnt++;
            CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
        }
        break;
        default:
        {
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            mi_rgn_MemFreeCnt(pstChPortListData, TRUE);
            CamOsMemRelease(pstChPortListData);
            DBG_EXIT_ERR(3494, "Type error.\n");
            goto EXIT;
        }
    }

    return s32ErrorCode;

EXIT:
    *pHandle = (MI_RGN_WIN_HANDLER)NULL;

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_window_destroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_ChPortListData_t *pstChPortListData = (MI_RGN_ChPortListData_t *)hHandle, *pos = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_U8 i = 0;

    MI_RGN_PTR_CHECK(3516, pstChPortListData, return MI_ERR_RGN_NULL_PTR);
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3521, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    DBG_INFO(3524, "Rgn type %d\n", pstChPortListData->stRgnAttr.eType);
    switch (pstChPortListData->stRgnAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
        {
            _mi_rgn_drv_window_wait_for_buffer_ready(pstChPortHeadData);
            CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
            pstChPortHeadData->u16OverlayCnt--;
            CAM_OS_LIST_DEL(&pstChPortListData->chPortList);
            if (pstChPortHeadData->eBufState != E_MI_RGN_FRONT_BUF_HOLD)
            {
                pstChPortHeadData->bDoRebuildBuf = TRUE;
            }
            CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
            {
                pos->u8Id = i++;
            }
            CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
            _mi_rgn_drv_buf_flip(pstChPortHeadData);
        }
        break;
        case E_MI_RGN_TYPE_COVER:
        {
            CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
            pstChPortHeadData->u16CoverCnt--;
            CAM_OS_LIST_DEL(&pstChPortListData->chPortList);
            CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
        }
        break;
        default:
            MI_SYS_BUG_ON(3557, TRUE);
            break;
    }
    mi_rgn_MemFreeCnt(pstChPortListData, TRUE);
    CamOsMemRelease(pstChPortListData);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_window_set_palette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U16 i = 0, j = 0;

    MI_RGN_PTR_CHECK(3571, pstPaletteTable, return MI_ERR_RGN_NULL_PTR);

    memcpy(&_stPaletteTable, pstPaletteTable, sizeof(MI_RGN_PaletteTable_t));
    _stPaletteTable.astElement[0].u8Alpha = 0xFF;
    _stPaletteTable.astElement[0].u8Red = (MI_U8)(_gu32ColorKeyMask | 0x23232323);
    _stPaletteTable.astElement[0].u8Green = (MI_U8)(_gu32ColorKeyMask | 0x23232323);
    _stPaletteTable.astElement[0].u8Blue = (MI_U8)(_gu32ColorKeyMask | 0x23232323);

    for (i = 0; i < MI_RGN_GOP_NUM; i++)
    {
        for (j = 0; j < MI_RGN_MAX_PALETTE_TABLE_NUM; j++)
        {
            MHAL_RGN_GopSetPalette(i, _stPaletteTable.astElement[j].u8Alpha, _stPaletteTable.astElement[j].u8Red,
                                   _stPaletteTable.astElement[j].u8Green, _stPaletteTable.astElement[j].u8Blue, j);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_window_get_palette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_RGN_PTR_CHECK(3591, pstPaletteTable, return MI_ERR_RGN_NULL_PTR);

    memcpy(pstPaletteTable, &_stPaletteTable, sizeof(MI_RGN_PaletteTable_t));

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_window_setattr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_ChPortListData_t *pstChPortListData = (MI_RGN_ChPortListData_t *)hHandle;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_SYS_BUG_ON(3605, !pstChPortListData);
    DBG_ENTER(3606);
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3611, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    if (pstChPortListData->stRgnAttr.eType == E_MI_RGN_TYPE_COVER)
    {
        CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
        if (pstChnAttr->unPara.stCoverChnPort.u32Layer != pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.u32Layer)
        {
            memcpy(&pstChPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
            CAM_OS_LIST_DEL(&pstChPortListData->chPortList);
            MI_RGN_LIST_ADD_ORDER(pstChPortListData, &pstChPortHeadData->chPortAttachedCoverList, chPortList,
                                  stAttachedChnPortPara.unPara.stCoverChnPort.u32Layer);
        }
        else
        {
            memcpy(&pstChPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
        }
        CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
    }
    else if (pstChPortListData->stRgnAttr.eType == E_MI_RGN_TYPE_OSD)
    {
        _mi_rgn_drv_window_wait_for_buffer_ready(pstChPortHeadData);
        CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
        if (pstChPortHeadData->eBufState != E_MI_RGN_FRONT_BUF_HOLD)
        {
            pstChPortHeadData->bDoRebuildBuf = TRUE;
        }
        pstChPortListData->bSetAttr = TRUE;
        memcpy(&pstChPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
        CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);
        _mi_rgn_drv_buf_flip(pstChPortHeadData);
    }
    else
    {
        MI_SYS_BUG(3647);
    }

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_window_getchport(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPort_t *pstChPort)
{
    MI_RGN_ChPortListData_t *pChPortListData = (MI_RGN_ChPortListData_t *)hHandle;

    MI_RGN_PTR_CHECK(3660, pChPortListData, MI_SYS_BUG_ON(3660, TRUE));
    MI_RGN_PTR_CHECK(3661, pstChPort, MI_SYS_BUG_ON(3661, TRUE));

    memcpy(pstChPort, &pChPortListData->stAttachedChnPort, sizeof(MI_RGN_ChnPort_t));

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_window_getattr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_ChPortListData_t *pstChPortListData = (MI_RGN_ChPortListData_t *)hHandle;

    MI_RGN_PTR_CHECK(3672, pstChPortListData, MI_SYS_BUG_ON(3672, TRUE));
    MI_RGN_PTR_CHECK(3673, pstChnAttr, MI_SYS_BUG_ON(3673, TRUE));
    DBG_ENTER(3674);

    memcpy(pstChnAttr, &pstChPortListData->stAttachedChnPortPara, sizeof(MI_RGN_ChnPortParam_t));

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_set_fb_list_cnt(MI_RGN_ChnPort_t *pstAttachedChnPort, MI_BOOL bSetByUsr, MI_U8 u8SetVal)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_SYS_BUG_ON(3685, !pstAttachedChnPort);
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3689, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bMulListSetByUsr = bSetByUsr;
    pstChPortHeadData->u8SetMulListCnt = u8SetVal;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_window_set_realtime_filp(MI_RGN_ChnPort_t *pstAttachedChnPort, MI_BOOL bOnOff)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_SYS_BUG_ON(3705, !pstAttachedChnPort);
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3709, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bFlipBuf = bOnOff;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_set_disp_on_off(MI_RGN_ChnPort_t *pstAttachedChnPort, MI_U8 u8Idx, MI_BOOL bOff)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_SYS_BUG_ON(3724, !pstAttachedChnPort);
    if (u8Idx >= MI_RGN_MAX_GWIN)
    {
        DBG_ERR(3727, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3734, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bOff[u8Idx] = bOff;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _mi_rgn_drv_win_cal_debug(MI_RGN_ChnPort_t *pstChnPort)
{
    DBG_WRN(3765, "Please open flag RGN_WIN_DEBUG in source code!\n");

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_notify_vsync(MI_RGN_ChnPort_t *pstChnPort, void *pPrivateData, mi_rgn_fpVSync fpNotifyVsync)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;

    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3778, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->fpNotifyVsync = fpNotifyVsync;
    pstChPortHeadData->pVsyncCbPrivateData = pPrivateData;
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static inline MI_S32 _mi_rgn_drv_clear_wq_and_frontbuffer(MI_RGN_ChPorHeadData_t *pstChPortListHead)
{
    MI_U8 i = 0;
    MI_RGN_FbMultiData_t *posFbMulData = NULL, *posNFbMulData = NULL;
    MI_RGN_FrontBufferDesc_t *pstFrontBufferDesc = NULL;
    MI_RGN_ChnPortListDataDesc_t *pos = NULL, *posN = NULL;

    CamOsTsemDown(&pstChPortListHead->gstBlankinglock);
    if (pstChPortListHead->bSetScale)
    {
        pstChPortListHead->bSetScale = FALSE;
        memset(&pstChPortListHead->stDstWindow, 0, sizeof(MI_RGN_Size_t));
        memset(&pstChPortListHead->stStretchWindow, 0, sizeof(MI_RGN_Size_t));
        memset(&pstChPortListHead->stDstPoint, 0, sizeof(MI_RGN_Point_t));
        memset(&pstChPortListHead->stStretchPoint, 0, sizeof(MI_RGN_Point_t));
    }
    pstChPortListHead->bDoRebuildBuf = FALSE;
    _mi_rgn_drv_buf_cancel_del_work(&pstChPortListHead->bufDelWorkList);
    for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
    {
        if (pstChPortListHead->astFbMultiDataHead[i].u8MultiListCnt)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(posFbMulData, posNFbMulData, &pstChPortListHead->astFbMultiDataHead[i].multiDatalist, multiDatalist)
            {
                pstFrontBufferDesc = &posFbMulData->stFbDesc;
                CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstFrontBufferDesc->chPortListDataDesc, chPortListDataDesc)
                {
                    CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
                    mi_rgn_MemFreeCnt(pos, TRUE);
                    CamOsMemRelease(pos);
                }
                if (!_mi_rgn_drv_check_canvasinfo_empty(&pstFrontBufferDesc->stFrontBuffer.stFront))
                {
                    _mi_rgn_drv_misys_buf_del(&pstFrontBufferDesc->stFrontBuffer.stFront);
                }
                CAM_OS_LIST_DEL(&posFbMulData->multiDatalist);
                mi_rgn_MemFreeCnt(posFbMulData, TRUE);
                CamOsMemRelease(posFbMulData);
            }
            pstChPortListHead->astFbMultiDataHead[i].u8MultiListCnt = 0;
            memset(&pstChPortListHead->astUpdateFrontBufferInfo[i], 0, sizeof(MI_RGN_FrontBufferInfo_t));
        }
    }
    CamOsTsemUp(&pstChPortListHead->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_do_clear_wq_and_fb_each_hashmap(MI_RGN_HashMapHeadData_t *pstHashMapHead, void *pUserData)
{
    MI_SYS_BUG_ON(3837, !pstHashMapHead);

    _mi_rgn_drv_clear_wq_and_frontbuffer(&pstHashMapHead->stChnPortHeadData);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_do_clear_each_hashmap(MI_RGN_HashMapHeadData_t *pstHashMapHead, void *pUserData)
{
    MI_SYS_BUG_ON(3843, !pstHashMapHead);

    CamOsTsemDown(&_gHeadDataSem);
    CAM_OS_HASH_DEL(&pstHashMapHead->stHlistNode);
    CamOsTsemUp(&_gHeadDataSem);
    mi_rgn_MemFreeCnt(pstHashMapHead, TRUE);
    CamOsMemRelease(pstHashMapHead);

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_for_each_hash_map_head(MI_S32 (*fpDoHashMapHead)(MI_RGN_HashMapHeadData_t *, void *), void *pUserData)
{
    MI_S32 i = 0;
    MI_RGN_HashMapHeadData_t *pstHashMapHead = NULL;
    struct MI_RGN_HeadDataTempList_s
    {
        struct CamOsListHead_t stList;
        MI_RGN_HashMapHeadData_t *pstHashMapHead;
    } *pstTempListData = NULL, *pos = NULL, *posN = NULL;
    struct CamOsListHead_t stTempListHead;

    CAM_OS_INIT_LIST_HEAD(&stTempListHead);
    CamOsTsemDown(&_gHeadDataSem);
    for (i = 0; i < MI_RGN_MAX_CHN_NUM; i++)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE(_gRgnChnHashMap, pstHashMapHead, stHlistNode, i)
        {
            pstTempListData = CamOsMemAlloc(sizeof(struct MI_RGN_HeadDataTempList_s));
            mi_rgn_MemAllocCnt(pstTempListData, sizeof(struct MI_RGN_HeadDataTempList_s), TRUE);
            MI_SYS_BUG_ON(3871, !pstTempListData);
            memset(pstTempListData, 0, sizeof(struct MI_RGN_HeadDataTempList_s));
            pstTempListData->pstHashMapHead = pstHashMapHead;
            CAM_OS_LIST_ADD_TAIL(&pstTempListData->stList, &stTempListHead);
        }
    }
    CamOsTsemUp(&_gHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &stTempListHead, stList)
    {
        fpDoHashMapHead(pos->pstHashMapHead, pUserData);
        CAM_OS_LIST_DEL(&pos->stList);
        mi_rgn_MemFreeCnt(pos, TRUE);
        CamOsMemRelease(pos);
    }

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_buf_done(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _mi_rgn_drv_get_chport_list_head(pstChnPort, &pstChPortHeadData);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3895, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    s32Ret = _mi_rgn_drv_rebuild_frontbuffer(pstChPortHeadData);
    if (s32Ret == MI_SUCCESS)
    {
        pstChPortHeadData->bSwapBuf = TRUE;
    }
    _mi_rgn_drv_queue_work();
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return MI_SUCCESS;
}

static inline void _mi_rgn_drv_hal_config_alpha(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr)
{
    switch (pstOsdAlphaAttr->eAlphaMode)
    {
        case E_MI_RGN_PIXEL_ALPHA:
        {
            MHAL_RGN_GopSetAlphaType(eGopId, eGwinId, E_MHAL_GOP_GWIN_ALPHA_PIXEL, 0);
            MHAL_RGN_GopSetArgb1555AlphaVal(eGopId, eGwinId, E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1, pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8FgAlpha);
            MHAL_RGN_GopSetArgb1555AlphaVal(eGopId, eGwinId, E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0, pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8BgAlpha);
        }
        break;
        case E_MI_RGN_CONSTANT_ALPHA:
        {
            MHAL_RGN_GopSetAlphaType(eGopId, eGwinId, E_MHAL_GOP_GWIN_ALPHA_CONSTANT, pstOsdAlphaAttr->stAlphaPara.u8ConstantAlpha);
        }
        break;
        default:
            MI_SYS_BUG(3923);
            break;
    }
}

static inline MHAL_RGN_GopType_e _mi_rgn_drv_get_gop_id(MI_RGN_ChnPort_t *pstChnPort)
{
    MHAL_RGN_GopType_e eGopId = E_MHAL_GOP_VPE_PORT0;

    if (pstChnPort->eModId == E_MI_RGN_MODID_DIVP)
    {
        if (pstChnPort->s32OutputPortId == 0)
        {
            eGopId = E_MHAL_GOP_DIVP_PORT0;
        }
        else
        {
            eGopId = E_MHAL_GOP_TYPE_MAX;
        }
    }
    else if (pstChnPort->eModId == E_MI_RGN_MODID_VPE)
    {
        switch (pstChnPort->s32OutputPortId)
        {
            case 0:
                eGopId = E_MHAL_GOP_VPE_PORT0;
                break;
            case 1:
                eGopId = E_MHAL_GOP_VPE_PORT1;
                break;
            case 2:
                eGopId = E_MHAL_GOP_VPE_PORT2;
                break;
            case 5:
                eGopId = E_MHAL_GOP_VPE_PORT3;
                break;
            default:
                eGopId = E_MHAL_GOP_TYPE_MAX;
                break;
        }
    }
    else if (pstChnPort->eModId == E_MI_RGN_MODID_LDC)
    {
        if (pstChnPort->s32OutputPortId == 0)
        {
            eGopId = E_MHAL_GOP_LDC_PORT0;
        }
        else
        {
            eGopId = E_MHAL_GOP_TYPE_MAX;
        }
    }

    return eGopId;
}

static MI_S32 _mi_rgn_drv_do_update_gop_bind_refer(MI_RGN_HashMapHeadData_t *pstHashMapHead, void *pUsrData)
{
    MI_U32 *pu32Val = (MI_U32 *)pUsrData;
    MHAL_RGN_GopType_e eGopId = _mi_rgn_drv_get_gop_id(&pstHashMapHead->stChnPort);

    if (pstHashMapHead->stChnPortHeadData.u16OverlayCnt || pstHashMapHead->stChnPortHeadData.u16FbUseCnt)
    {
        *pu32Val |= 1 << eGopId;
    }

    return MI_SUCCESS;
}

static MI_S32 _mi_rgn_drv_hal_config_gop_bind(MHAL_RGN_GopType_e eGopId)
{
    MS_U32 u32CurVal = 0;

    MHAL_RGN_GetGopBindOsd(&u32CurVal);
    if (!((1 << eGopId) & u32CurVal))
    {
        MS_U32 u32FlagCnt = 0;
        MS_U32 u32TmpBindVal = 0;
        MS_U8 i = 0;
        MS_U32 au32ValForChoice0[7] = {0x13, 0x15, 0x16, 0x23, 0x25, 0x26, 0x7};
        MS_U32 au32ValForChoice1[3] = {0xf5f, 0xf6f, 0xfcf};
        MS_U32 au32ValForChoice2[2] = {0x201, 0x210};

        _mi_rgn_drv_for_each_hash_map_head(_mi_rgn_drv_do_update_gop_bind_refer, &u32TmpBindVal);
        u32TmpBindVal |= 1 << eGopId;
        u32TmpBindVal |= u32CurVal & 0x100;
        u32TmpBindVal |= u32CurVal & 0x200;
        u32TmpBindVal |= u32CurVal & 0x400;
        u32FlagCnt += (u32CurVal & 0x1) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x2) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x4) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x8) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x10) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x20) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x40) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x80) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x100) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x200) ? 1 : 0;
        u32FlagCnt += (u32CurVal & 0x400) ? 1 : 0;
        if (u32CurVal & 0x800)
        {
            u32TmpBindVal |= 0x800;
            u32FlagCnt++;
        }
        if (u32FlagCnt == 3)
        {
            for (i = 0; i < 7; i++)
            {
                if ((u32TmpBindVal | au32ValForChoice0[i]) == au32ValForChoice0[i])
                {
                    u32TmpBindVal |= au32ValForChoice0[i];
                    goto SET_BIND;
                }
            }
            CamOsPrintf("[MI_RGN]: Can not find correct path: gop %d curval 0x%x flagcnt %d bind val 0x%x, maybe next time is correct then wait next frame!\n",
                        eGopId, u32CurVal, u32FlagCnt, u32TmpBindVal);
            return MI_ERR_RGN_BUSY;
        }
        else if (u32FlagCnt == 10)
        {
            for (i = 0; i < 3; i++)
            {
                if ((u32TmpBindVal | au32ValForChoice1[i]) == au32ValForChoice1[i])
                {
                    u32TmpBindVal |= au32ValForChoice1[i];
                    goto SET_BIND;
                }
            }
            CamOsPrintf("[MI_RGN]: Can not find correct path: gop %d curval 0x%x flagcnt %d bind val 0x%x, maybe next time is correct then wait next frame!\n",
                        eGopId, u32CurVal, u32FlagCnt, u32TmpBindVal);
            return MI_ERR_RGN_BUSY;
        }
        else if (u32FlagCnt == 2)
        {
            for (i = 0; i < 2; i++)
            {
                if ((u32TmpBindVal | au32ValForChoice2[i]) == au32ValForChoice2[i])
                {
                    u32TmpBindVal |= au32ValForChoice2[i];
                    goto SET_BIND;
                }
            }
            CamOsPrintf("[MI_RGN]: Can not find correct path: gop %d curval 0x%x flagcnt %d bind val 0x%x, maybe next time is correct then wait next frame!\n",
                        eGopId, u32CurVal, u32FlagCnt, u32TmpBindVal);
            return MI_ERR_RGN_BUSY;
        }
SET_BIND:
        if (MHAL_RGN_SetGopBindOsd(u32TmpBindVal) != MI_SUCCESS)
        {
            DBG_ERR(4054, "Mhal path not match: gop %d curval 0x%x flagcnt %d bind val 0x%x\n", eGopId, u32CurVal, u32FlagCnt, u32TmpBindVal);
            return MI_ERR_RGN_BUSY;
        }
    }

    return MI_SUCCESS;
}

static inline void _mi_rgn_drv_hal_config_color(MHAL_RGN_GopType_e eGopId, MI_RGN_PixelFormat_e eFormat, MS_BOOL bEn, MS_U32 u32ColorKeyVal)
{
    MI_U8 u8R = 0, u8G = 0, u8B = 0;

    switch (eFormat)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        {
            u8R = (u32ColorKeyVal >> 10) & 0x1F;
            u8R = (u8R << 3) | (u8R >> 2);
            u8G = (u32ColorKeyVal >> 5) & 0x1F;
            u8G = (u8G << 3) | (u8G >> 2);
            u8B = u32ColorKeyVal & 0x1F;
            u8B = (u8B << 3) | (u8B >> 2);
            MHAL_RGN_GopSetColorkey(eGopId, bEn, u8R, u8G, u8B);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        {
            u8R = (u32ColorKeyVal >> 8) & 0xF;
            u8R = (u8R << 4) | u8R;
            u8G = (u32ColorKeyVal >> 4) & 0xF;
            u8G = (u8G << 4) | u8G;
            u8B = u32ColorKeyVal & 0xF;
            u8B = (u8B << 4) | u8B;
            MHAL_RGN_GopSetColorkey(eGopId, bEn, u8R, u8G, u8B);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
        {
            u8R = (u32ColorKeyVal >> 16) & 0xFF;
            u8G = (u32ColorKeyVal >> 8) & 0xFF;
            u8B = u32ColorKeyVal & 0xFF;
            MHAL_RGN_GopSetColorkey(eGopId, bEn, u8R, u8G, u8B);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
        {
            u8R = (u32ColorKeyVal >> 11) & 0x1F;
            u8R = (u8R << 3) | (u8R >> 2);
            u8G = (u32ColorKeyVal >> 5) & 0x3F;
            u8G = (u8G << 2) | (u8G >> 4);
            u8B = u32ColorKeyVal & 0x1F;
            u8B = (u8B << 3) | (u8B >> 2);
            MHAL_RGN_GopSetColorkey(eGopId, bEn, u8R, u8G, u8B);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
        case E_MI_RGN_PIXEL_FORMAT_I4:
        case E_MI_RGN_PIXEL_FORMAT_I8:
        {
            u8R = u32ColorKeyVal & 0xFF;
            u8G = u32ColorKeyVal & 0xFF;
            u8B = u32ColorKeyVal & 0xFF;
            MHAL_RGN_GopSetColorkey(eGopId, bEn, u8R, u8G, u8B);
        }
        break;
        default:
            MI_SYS_BUG(4133);
            break;
    }
}

static inline void _mi_rgn_drv_hal_init(void)
{
    MHAL_RGN_GopType_e eGopId = E_MHAL_GOP_VPE_PORT0;

    MHAL_RGN_CoverInit();
    MHAL_RGN_GopInit();
    for (eGopId = E_MHAL_GOP_VPE_PORT0; eGopId < MI_RGN_GOP_NUM; eGopId++)
    {
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB4444))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, E_MHAL_RGN_PIXEL_FORMAT_ARGB4444);
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_ARGB8888))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, E_MHAL_RGN_PIXEL_FORMAT_ARGB8888);
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_RGB565))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, TRUE, E_MHAL_RGN_PIXEL_FORMAT_RGB565);
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_I2))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, E_MHAL_RGN_PIXEL_FORMAT_I2);
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_I4))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, E_MHAL_RGN_PIXEL_FORMAT_I4);
        if (MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT, E_MHAL_RGN_PIXEL_FORMAT_I8))
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, E_MHAL_RGN_PIXEL_FORMAT_I8);
    }
}

static inline void _mi_rgn_drv_hal_deinit(void)
{
    int i = 0;
    int j = 0;

    for (i = E_MHAL_RGN_VPE_CMDQ; i <= E_MHAL_RGN_LDC_CMDQ; i++) MHAL_RGN_SetupCmdQ(NULL, i);
    for (i = 0; i < MI_RGN_GOP_NUM; i++)
    {
        for (j = 0; j < MI_RGN_SUPPORT_MAX_GWIN; j++)
        {
            MHAL_RGN_GopGwinDisable(i, j);
        }
    }
    MHAL_RGN_GopDeinit();
    MHAL_RGN_CoverDeinit();
}

static inline MI_S32 _mi_rgn_drv_caculate_overlap_rect(MHAL_RGN_GopWindowConfig_t *pstCanvasRect, MHAL_RGN_GopWindowConfig_t *pstDstRect, MHAL_RGN_GopWindowConfig_t *pstCalRect)
{
    memset(pstCalRect, 0, sizeof(MHAL_RGN_GopWindowConfig_t));
    if (pstCanvasRect->u32X <= pstDstRect->u32X + pstDstRect->u32Width && pstDstRect->u32X <= pstCanvasRect->u32X + pstCanvasRect->u32Width
        && pstCanvasRect->u32Y <= pstDstRect->u32Y + pstDstRect->u32Height && pstDstRect->u32Y <= pstCanvasRect->u32Y + pstCanvasRect->u32Height)
    {
        pstCalRect->u32X = MI_RGN_MAX(pstDstRect->u32X, pstCanvasRect->u32X);
        pstCalRect->u32Y = MI_RGN_MAX(pstDstRect->u32Y, pstCanvasRect->u32Y);
        pstCalRect->u32Width = MI_RGN_MIN(pstCanvasRect->u32X + pstCanvasRect->u32Width, pstDstRect->u32X + pstDstRect->u32Width) - pstCalRect->u32X;
        pstCalRect->u32Height = MI_RGN_MIN(pstCanvasRect->u32Y + pstCanvasRect->u32Height, pstDstRect->u32Y + pstDstRect->u32Height) - pstCalRect->u32Y;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _mi_rgn_drv_hal_config_phyaddr(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopPixelFormat_e eFormat, MHAL_RGN_GopWindowConfig_t *pstCanvasRect, MHAL_RGN_GopWindowConfig_t *pstCalRect, MS_PHYADDR phySrcAddr, MS_U32 u32Stride, MI_RGN_ChPorHeadData_t *pstChnPortHead)
{
    MI_U32 u32Bits = 0;
    MI_U32 u32BitsGap = 0;
    MI_U32 u32PixelGap = 0;
    MI_U32 u32YOffsetBytes = 0;
    MS_PHYADDR phyCalAddr = 0;

    MI_SYS_BUG_ON(4245, pstCalRect->u32X < pstCanvasRect->u32X);
    MI_SYS_BUG_ON(4246, pstCalRect->u32Y < pstCanvasRect->u32Y);

    u32YOffsetBytes = u32Stride * (pstCalRect->u32Y - pstCanvasRect->u32Y);
    switch (eFormat)
    {
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MHAL_RGN_PIXEL_FORMAT_RGB565:
            u32BitsGap = (pstCalRect->u32X - pstCanvasRect->u32X) * 16;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I2:
            u32BitsGap = (pstCalRect->u32X - pstCanvasRect->u32X) * 2;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I4:
            u32BitsGap = (pstCalRect->u32X - pstCanvasRect->u32X) * 4;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I8:
            u32BitsGap = (pstCalRect->u32X - pstCanvasRect->u32X) * 8;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB8888:
            u32BitsGap = (pstCalRect->u32X - pstCanvasRect->u32X) * 32;
            break;
        default:
            DBG_ERR(4249, "Err format!!\n");
            break;
    }
    phyCalAddr = ((MI_U32)phySrcAddr + u32YOffsetBytes + u32BitsGap / 8) & 0xFFFFFFF0;
    MHAL_RGN_GopGwinSetBuffer(eGopId, eGwinId, phyCalAddr);
    u32Bits = u32BitsGap - ((MI_U32)phyCalAddr - ((MI_U32)phySrcAddr + u32YOffsetBytes)) * 8;
    switch (eFormat)
    {
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MHAL_RGN_PIXEL_FORMAT_RGB565:
            u32PixelGap = u32Bits / 16;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I2:
            u32PixelGap = u32Bits / 2;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I4:
            u32PixelGap = u32Bits / 4;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I8:
            u32PixelGap = u32Bits / 8;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB8888:
            u32PixelGap = u32Bits / 32;
            break;
        default:
            DBG_ERR(4254, "Err format!!\n");
            MI_SYS_BUG_ON(4254, TRUE);
            break;
    }
    MHAL_RGN_GopGwinSetBufferXoffset(eGopId, eGwinId, u32PixelGap);

    return MI_SUCCESS;
}

static inline MHAL_RGN_CoverType_e _mi_rgn_drv_get_cover_id(MI_RGN_ChnPort_t *pstChnPort)
{
    MHAL_RGN_CoverType_e eCoverType = E_MHAL_COVER_TYPE_MAX;

    if (pstChnPort->eModId == E_MI_RGN_MODID_DIVP)
    {
        if (pstChnPort->s32OutputPortId == 0)
        {
            eCoverType = E_MHAL_COVER_DIVP_PORT0;
        }
    }
    else if (pstChnPort->eModId == E_MI_RGN_MODID_VPE)
    {
        switch (pstChnPort->s32OutputPortId)
        {
            case 0:
                eCoverType = E_MHAL_COVER_VPE_PORT0;
                break;
            case 1:
                eCoverType = E_MHAL_COVER_VPE_PORT1;
                break;
            case 2:
                eCoverType = E_MHAL_COVER_VPE_PORT2;
                break;
            case 5:
                eCoverType = E_MHAL_COVER_VPE_PORT3;
                break;
            default:
                eCoverType = E_MHAL_COVER_TYPE_MAX;
                break;
        }
    }

    return eCoverType;
}

static MI_S32 _mi_rgn_drv_window_update(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdInf)
{
    MI_U8 i = 0;
    MI_RGN_ChPortListData_t *pstChPortListData = NULL;
    MI_RGN_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MHAL_RGN_GopGwinId_e eGwinId = E_MHAL_GOP_GWIN_ID_0;
    MHAL_RGN_GopType_e eGopId = E_MHAL_GOP_VPE_PORT0;
    MHAL_RGN_CoverType_e eCoverType = E_MHAL_COVER_VPE_PORT0;
    MHAL_RGN_CoverLayerId_e eLayer = E_MHAL_COVER_LAYER_0;
    MHAL_RGN_GopPixelFormat_e eFormat = E_MHAL_RGN_PIXEL_FORMAT_MAX;
    MI_RGN_FrontBufferInfo_t *pFrontBufInfo = NULL;
    MI_RGN_FrontBufferInfo_t *pstUpdateFbInfo = NULL;
    MHAL_RGN_GopWindowConfig_t stDstWinRect;
    MHAL_RGN_GopWindowConfig_t stSrcWinRect;
    MHAL_RGN_GopWindowConfig_t stCanvasWinRect;
    MHAL_RGN_GopWindowConfig_t stGwinRect;
    MI_U32 u32CoverY = 0;
    MI_U32 u32CoverX = 0;
    MI_U32 u32CoverWid = 0;
    MI_U32 u32CoverHei = 0;
    MI_BOOL bSetColor = FALSE;

    s32ErrorCode = _mi_rgn_drv_get_chport_list_head(&pstCmdInfo->stChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4291, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsTsemDown(&pstChPortHeadData->gstBlankinglock);
    _mi_rgn_drv_swap_frontbuffer_info(pstChPortHeadData);
    _mi_rgn_drv_enqueue_del_work(pstChPortHeadData);
    if (pstCmdInfo->stChnPortAttr.bEnable)
    {
        MHAL_RGN_SetupCmdQ(pstCmdInf, (MHAL_RGN_CmdqType_e)pstCmdInfo->stChnPort.eModId);
        eCoverType = _mi_rgn_drv_get_cover_id(&pstCmdInfo->stChnPort);
        if (eCoverType != E_MHAL_COVER_TYPE_MAX)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedCoverList, chPortList)
            {
                if (pstChPortListData->stAttachedChnPortPara.bShow)
                {
                    u32CoverWid = (pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.stSize.u32Width * pstCmdInfo->stChnPortAttr.stSize.u32Width + 4096) >> 13;
                    u32CoverHei = (pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.stSize.u32Height * pstCmdInfo->stChnPortAttr.stSize.u32Height + 4096) >> 13;
                    u32CoverX = (pstChPortListData->stAttachedChnPortPara.stPoint.u32X * pstCmdInfo->stChnPortAttr.stSize.u32Width + 4096) >> 13;
                    u32CoverY = (pstChPortListData->stAttachedChnPortPara.stPoint.u32Y * pstCmdInfo->stChnPortAttr.stSize.u32Height + 4096) >> 13;
                    if (u32CoverX + u32CoverWid > pstCmdInfo->stChnPortAttr.stSize.u32Width)
                        u32CoverWid = pstCmdInfo->stChnPortAttr.stSize.u32Width - u32CoverX;
                    if (u32CoverY + u32CoverHei > pstCmdInfo->stChnPortAttr.stSize.u32Height)
                        u32CoverHei = pstCmdInfo->stChnPortAttr.stSize.u32Height - u32CoverY;
                    MHAL_RGN_CoverSetWindow(eCoverType, eLayer, u32CoverX, u32CoverY, u32CoverWid, u32CoverHei);
                    MHAL_RGN_CoverSetColor(eCoverType, eLayer, pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.u32Color);
                    MHAL_RGN_CoverEnable(eCoverType, eLayer);
                    eLayer++;
                }
            }
            for (; eLayer < E_MHAL_COVER_LAYER_MAX; eLayer++)
            {
                MHAL_RGN_CoverDisable(eCoverType, eLayer);
            }
        }

        if (pstChPortHeadData->bSetScale)
        {
            stSrcWinRect.u32Width = pstChPortHeadData->stStretchWindow.u32Width;
            stSrcWinRect.u32Height = pstChPortHeadData->stStretchWindow.u32Height;
            stSrcWinRect.u32X = pstChPortHeadData->stStretchPoint.u32X;
            stSrcWinRect.u32Y = pstChPortHeadData->stStretchPoint.u32Y;
            stDstWinRect.u32Width = pstChPortHeadData->stDstWindow.u32Width;
            stDstWinRect.u32Height = pstChPortHeadData->stDstWindow.u32Height;
            stDstWinRect.u32X = pstChPortHeadData->stDstPoint.u32X;
            stDstWinRect.u32Y = pstChPortHeadData->stDstPoint.u32Y;
        }
        else
        {
            stDstWinRect.u32Width = stSrcWinRect.u32Width = pstCmdInfo->stChnPortAttr.stSize.u32Width;
            stDstWinRect.u32Height = stSrcWinRect.u32Height = pstCmdInfo->stChnPortAttr.stSize.u32Height;
            stDstWinRect.u32X = stSrcWinRect.u32X = pstCmdInfo->stChnPortAttr.stPoint.u32X;
            stDstWinRect.u32Y = stSrcWinRect.u32Y = pstCmdInfo->stChnPortAttr.stPoint.u32Y;
            pstChPortHeadData->stStretchWindow = pstChPortHeadData->stDstWindow = pstCmdInfo->stChnPortAttr.stSize;
            pstChPortHeadData->stStretchPoint = pstChPortHeadData->stDstPoint = pstCmdInfo->stChnPortAttr.stPoint;
        }

        pstUpdateFbInfo = pstChPortHeadData->astUpdateFrontBufferInfo;
        eGopId = _mi_rgn_drv_get_gop_id(&pstCmdInfo->stChnPort);
        if (pstChPortHeadData->u16OverlayCnt || pstChPortHeadData->u16FbUseCnt)
        {
            if (_mi_rgn_drv_hal_config_gop_bind(eGopId) == MI_SUCCESS)
            {
                if (!_mi_rgn_drv_check_draw_work_done(pstChPortHeadData))
                {
                    DBG_KMSG(4374, "[MI_RGN]: Warning!!! Draw Work Timeout... [ModId:%d,DevId:%d,ChnId%d,PortId%d]\n",
                             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId,
                             pstCmdInfo->stChnPort.s32OutputPortId);
                }
                for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
                {
                    pFrontBufInfo = &pstUpdateFbInfo[i];
                    if (pFrontBufInfo->bShow && !_mi_rgn_drv_check_canvasinfo_empty(&pFrontBufInfo->stFront)
                        && !pstChPortHeadData->bOff[i])
                    {
                        stCanvasWinRect.u32X = pFrontBufInfo->stPoint.u32X;
                        stCanvasWinRect.u32Y = pFrontBufInfo->stPoint.u32Y;
                        stCanvasWinRect.u32Width = pFrontBufInfo->stFront.stSize.u32Width;
                        stCanvasWinRect.u32Height = pFrontBufInfo->stFront.stSize.u32Height;
                        _mi_rgn_drv_caculate_overlap_rect(&stCanvasWinRect, &stDstWinRect, &stGwinRect);
                        if (stGwinRect.u32Width && stGwinRect.u32Height)
                        {
                            if (!bSetColor)
                            {
                                _mi_rgn_drv_hal_config_color(eGopId, pFrontBufInfo->stFront.ePixelFmt, pstChPortHeadData->bEnableColorKey,
                                                             pstChPortHeadData->u32ColorKeyVal);
                            }
                            _mi_rgn_drv_hal_config_alpha(eGopId, eGwinId, &pFrontBufInfo->stOsdAlphaAttr);
                            MI_RGN_PIXFMT_MI2MHAL(pFrontBufInfo->stFront.ePixelFmt, eFormat);
                            MHAL_RGN_GopGwinSetPixelFormat(eGopId, eGwinId, eFormat);
                            MHAL_RGN_GopGwinSetWindow(eGopId, eGwinId, stGwinRect.u32Width, stGwinRect.u32Height, pFrontBufInfo->stFront.u32Stride,
                                                      stGwinRect.u32X - stDstWinRect.u32X, stGwinRect.u32Y - stDstWinRect.u32Y);
                            _mi_rgn_drv_hal_config_phyaddr(eGopId, eGwinId, eFormat, &stCanvasWinRect, &stGwinRect,
                                                           pstUpdateFbInfo[i].stFront.phyAddr,
                                                           pFrontBufInfo->stFront.u32Stride, pstChPortHeadData);
                            MHAL_RGN_GopGwinEnable(eGopId, eGwinId);
                            eGwinId++;
                            bSetColor = TRUE;
                        }
                    }
                }
            }
            for (i = eGwinId; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
            {
                MHAL_RGN_GopGwinDisable(eGopId, i);
                MHAL_RGN_GopGwinSetWindow(eGopId, i, 0, 0, 0, 0, 0);
            }
            stSrcWinRect.u32X = 0;
            stSrcWinRect.u32Y = 0;
            stDstWinRect.u32X = 0;
            stDstWinRect.u32Y = 0;
        }
        else
        {
            for (i = 0; i < MI_RGN_SUPPORT_MAX_GWIN; i++)
            {
                MHAL_RGN_GopGwinDisable(eGopId, i);
                MHAL_RGN_GopGwinSetWindow(eGopId, i, 0, 0, 0, 0, 0);
            }
            stSrcWinRect.u32X = 0;
            stSrcWinRect.u32Y = 0;
            stDstWinRect.u32X = 0;
            stDstWinRect.u32Y = 0;
        }
        MHAL_RGN_GopSetBaseWindow(eGopId, &stSrcWinRect, &stDstWinRect);
    }
    if (!pstChPortHeadData->bMulListSetByUsr)
    {
        if (pstCmdInfo->stChnPortAttr.bPpBuf)
        {
            pstChPortHeadData->u8SetMulListCnt = 2;
        }
        else
        {
            pstChPortHeadData->u8SetMulListCnt = 1;
        }
    }
    pstChPortHeadData->u8ProcessQNum = pstCmdInfo->stChnPortAttr.u8ProcessQNum;
    if (pstChPortHeadData->fpNotifyVsync)
    {
        pstChPortHeadData->fpNotifyVsync(pstChPortHeadData->pVsyncCbPrivateData);
    }
    CamOsTsemUp(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static void *_mi_rgn_drv_buf_work_thread(void *arg)
{
    while (1)
    {
        CamOsConditionTimedWait(&_gBufWorkQCond, !CAM_OS_LIST_EMPTY(&_gBufWorkQ), 100);
        _mi_rgn_drv_flush_work(NULL);
        if (CamOsThreadShouldStop() == CAM_OS_OK)
        {
            break;
        }
    }

    return NULL;
}

static inline MI_S32 _mi_rgn_drv_clear_head_data(void)
{
    _mi_rgn_drv_for_each_hash_map_head(_mi_rgn_drv_do_clear_each_hashmap, NULL);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_DrvInitBufWork(void)
{
    CamOsThreadAttrb_t stAttr;

    memset(&stAttr, 0, sizeof(CamOsThreadAttrb_t));
    stAttr.szName = "RGN BUF WQ";
    stAttr.nPriority = 99;
    stAttr.nStackSize = 3072;
    CamOsThreadCreate(&gStBufOptWorkThread, &stAttr, _mi_rgn_drv_buf_work_thread, NULL);
    if (!gStBufOptWorkThread)
    {
        DBG_EXIT_ERR(4500, "create_singlethread_workqueue error.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 mi_rgn_DrvdeinitBufWork(void)
{
    _mi_rgn_drv_flush_work(NULL);
    _mi_rgn_drv_for_each_hash_map_head(_mi_rgn_drv_do_clear_wq_and_fb_each_hashmap, NULL);
    CamOsThreadStop(gStBufOptWorkThread);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_DrvGetInstance(mi_rgn_WindowManger_t *pstWm, mi_rgn_BufferManager_t *pstBm)
{
    mi_rgn_BufferManager_t stBm;
    mi_rgn_WindowManger_t stWm;

    MI_SYS_BUG_ON(4524, !pstWm);
    MI_SYS_BUG_ON(4525, !pstBm);

    stWm.fpCreate = _mi_rgn_drv_window_create;
    stWm.fpDestroy = _mi_rgn_drv_window_destroy;
    stWm.fpSetAttr = _mi_rgn_drv_window_setattr;
    stWm.fpGetAttr = _mi_rgn_drv_window_getattr;
    stWm.fpGetChPort = _mi_rgn_drv_window_getchport;
    stWm.fpBlitOsdFrontBuffer = _mi_rgn_drv_window_blitosd_front_buffer;
    stWm.fpCheckFrontBufferBusy = _mi_rgn_drv_window_check_front_buffer_busy;
    stWm.fpUpdate = _mi_rgn_drv_window_update;
    stWm.fpSetPalette = _mi_rgn_drv_window_set_palette;
    stWm.fpGetPalette = _mi_rgn_drv_window_get_palette;
    stWm.fpDone = _mi_rgn_drv_buf_done;
    stWm.fpScaleRect = _mi_rgn_drv_scale_rect;
    stWm.fpGetCapability = _mi_rgn_drv_get_capability;
    stWm.fpGetFrontBuffer = _mi_rgn_drv_get_frontbufferinfo;
    stWm.fpGetChnPortInfo = _mi_rgn_drv_get_chnportinfo;
    stWm.fpDisplayOnOff = _mi_rgn_drv_set_disp_on_off;
    stWm.fpSetFbListCnt = _mi_rgn_drv_set_fb_list_cnt;
    stWm.fpUpdateFbInfo = _mi_rgn_drv_update_front_buffer;
    stWm.fpClearFbInfo = _mi_rgn_drv_clear_front_buffer;
    stWm.fpSetColorKey = _mi_rgn_drv_set_color_key;
    stWm.fpDebugRgnWin = _mi_rgn_drv_win_cal_debug;
    stWm.fpNotifyFbVsync = _mi_rgn_drv_notify_vsync;
    stWm.fpGetDrawWorkPts = _mi_rgn_drv_get_draw_work_pts;
    stWm.fpSetRealtimeFilp = _mi_rgn_drv_window_set_realtime_filp;

    stBm.fpBufferAlloc = _mi_rgn_drv_misys_buf_alloc;
    stBm.fpBufferDel = _mi_rgn_drv_misys_buf_del;
    stBm.fpCalStride = _mi_rgn_drv_calpixstride;
    stBm.fpBufferSetColorKeyMask = _mi_rgn_drv_buf_set_color_key_mask;
    memcpy(pstWm, &stWm, sizeof(mi_rgn_WindowManger_t));
    memcpy(pstBm, &stBm, sizeof(mi_rgn_BufferManager_t));

    return MI_SUCCESS;
}

MI_S32 mi_rgn_DrvInit(void)
{
    MI_S32 s32Ref = 0;

    s32Ref = CamOsAtomicIncReturn(&_gatInitDrvRefCnt);
    if (s32Ref > 1)
    {
        return MI_SUCCESS;
    }
    u8SupportMaxGwin = _mi_rgn_drv_get_max_supported_gwin();
    CamOsTsemInit(&_gHeadDataSem, 1);
    _mi_rgn_drv_hal_init();
    CamOsTsemInit(&_gBufWorkQSem, 1);
    CamOsConditionInit(&_gBufWorkQCond);
    CamOsTsemInit(&_gBufDoWorkSem, 1);
    CAM_OS_HASH_INIT(_gRgnChnHashMap);
    CamOsTsemInit(&_gDrawWrokInfoSem, 1);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_DrvDeinit(void)
{
    MI_S32 s32Ref = 0;

    if (!CamOsAtomicRead(&_gatInitDrvRefCnt))
    {
        return MI_ERR_RGN_BUSY;
    }
    s32Ref = CamOsAtomicDecReturn(&_gatInitDrvRefCnt);
    if (s32Ref != 0)
    {
        return MI_ERR_RGN_BUSY;
    }
    CamOsTsemDeinit(&_gDrawWrokInfoSem);
    CamOsTsemDeinit(&_gBufDoWorkSem);
    CamOsConditionDeinit(&_gBufWorkQCond);
    CamOsTsemDeinit(&_gBufWorkQSem);
    _mi_rgn_drv_hal_deinit();
    _mi_rgn_drv_clear_head_data();
    CamOsTsemDeinit(&_gHeadDataSem);

    return MI_SUCCESS;
}

EXPORT_SYMBOL(mi_rgn_DrvInit);
EXPORT_SYMBOL(mi_rgn_DrvDeinit);
EXPORT_SYMBOL(mi_rgn_DrvGetInstance);
