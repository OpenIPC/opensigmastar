#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/wait.h>

#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_hash.h"
#include "cam_os_util_list.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../mhal/include/rgn/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_rgn_datatype.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../mhal/include/rgn/mhal_rgn.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_rgn_drv.h"

#define MI_RGN_MAX_CHANNEL        64
#define MI_RGN_ATTACHED_OSD_MAX   0x80
#define MI_RGN_MAX_GWIN_NUM       8
#define MI_RGN_TASK_REF_NUM       8
#define MI_RGN_HASH_BITS          8
#define MI_RGN_OSD_MAX_WIDTH      0x3ff8
#define MI_RGN_OSD_MAX_HEIGHT     0x2000
#define MI_RGN_COVER_COORDINATE   0x2000
#define MI_RGN_COLOR_KEY_VAL      0x23232323
#define MI_RGN_GOP_ADDR_ALIGNMENT 16
#define MI_RGN_CMDQ_SIZE          0x2800
#define MI_RGN_STATE_HOLD_MASK    0x10

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_rgn, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) \
    MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_rgn, "", "", line, ##args)
#define DBG_ENTER(line) MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", "", IS_PRINT_MATCH_rgn, "", "", line)
#define DBG_EXIT_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 10, "", "\033[1;31m", fmt, IS_PRINT_MATCH_rgn, "", "", line, ##args)

#define MI_RGN_BUG(line)                      \
    do                                        \
    {                                         \
        CamOsPrintf("[%d] BUGON!\n", (line)); \
        BUG();                                \
    } while (0)

#define MI_RGN_BUG_ON(line, cond) \
    do                            \
    {                             \
        if (cond)                 \
            MI_RGN_BUG(line);     \
    } while (0)

#define MI_RGN_PTR_CHECK(line, pointer, err)                                     \
    do                                                                           \
    {                                                                            \
        if ((pointer) == NULL)                                                   \
        {                                                                        \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", "", line); \
            err;                                                                 \
        }                                                                        \
    } while (0)

#define MI_RGN_MAX(a, b)          ((a) > (b) ? (a) : (b))
#define MI_RGN_MIN(a, b)          ((a) < (b) ? (a) : (b))
#define MI_RGN_ABS_DIFF(a, b)     ((a) > (b) ? (a) - (b) : (b) - (a))
#define MI_RGN_ALIGN_UP(x, a)     (((x) + (a)-1) / (a) * (a))
#define MI_RGN_ALIGN_DOWN(x, a)   ((x) & ~((__typeof__(x))(a)-1))
#define MI_RGN_ALIGN_POW2(x, a)   ((x) & -(a))

#define MI_RGN_STATE_CHECKOUT(line, head, from, to)                                             \
    do                                                                                          \
    {                                                                                           \
        if (!((head)->eChnPortState & (from)))                                                  \
        {                                                                                       \
            DBG_ERR(line, "State checkout Fail %x -> %x\n", (head)->eChnPortState, (to));       \
            MI_RGN_BUG(line);                                                                   \
        }                                                                                       \
        (head)->eChnPortState = (to);                                                           \
    } while (0)

#define MI_RGN_STATE_TO_HW(line, head) \
    MI_RGN_STATE_CHECKOUT(line, head, E_MI_RGN_STATE_HW_MODE | E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE)
#define MI_RGN_STATE_TO_REBUILD(line, head)                                                                       \
    MI_RGN_STATE_CHECKOUT(line, head, E_MI_RGN_STATE_HW_MODE | E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_SW_MODE, \
                          E_MI_RGN_STATE_REBUILD)
#define MI_RGN_STATE_TO_DRAW_WORK(line, head) \
    MI_RGN_STATE_CHECKOUT(line, head, E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK, E_MI_RGN_STATE_DRAW_WORK)
#define MI_RGN_STATE_TO_SW(line, head)                                                                              \
    MI_RGN_STATE_CHECKOUT(line, head, E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK | E_MI_RGN_STATE_SW_MODE, \
                          E_MI_RGN_STATE_SW_MODE)

#define MI_RGN_STATE_HOLD(line, head)                                                      \
    do                                                                                     \
    {                                                                                      \
        if (!((head)->eChnPortState & (E_MI_RGN_STATE_HW_MODE | E_MI_RGN_STATE_SW_MODE)))  \
        {                                                                                  \
            DBG_ERR(line, "State hold mask Fail %x\n", (head)->eChnPortState);             \
            MI_RGN_BUG(line);                                                              \
        }                                                                                  \
        (head)->eChnPortState |= MI_RGN_STATE_HOLD_MASK;                                   \
    } while (0)

#define MI_RGN_STATE_UNHOLD(line, head)                                                    \
    do                                                                                     \
    {                                                                                      \
        if (!((head)->eChnPortState & (E_MI_RGN_STATE_HW_MODE | E_MI_RGN_STATE_SW_MODE)))  \
        {                                                                                  \
            DBG_ERR(line, "State hold unmask Fail %x\n", (head)->eChnPortState);           \
            MI_RGN_BUG(line);                                                              \
        }                                                                                  \
        (head)->eChnPortState &= E_MI_RGN_STATE_MASK;                                      \
    } while (0)

#define MI_RGN_PIXFMT_MI2MHAL(mi, mhal)                    \
    do                                                     \
    {                                                      \
        switch (mi)                                        \
        {                                                  \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:           \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;   \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:           \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;   \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_I2:                 \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_I2;         \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_I4:                 \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_I4;         \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_I8:                 \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_I8;         \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:             \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_RGB565;     \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:           \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;   \
                break;                                     \
            default:                                       \
                mhal = E_MHAL_GOP_PIXEL_FORMAT_MAX;        \
                break;                                     \
        }                                                  \
    } while (0)

#define MI_RGN_PIXFMT_MI2SYS(mi, sys)                      \
    do                                                     \
    {                                                      \
        switch (mi)                                        \
        {                                                  \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:           \
                sys = E_MI_SYS_PIXEL_FRAME_ARGB1555;       \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:           \
                sys = E_MI_SYS_PIXEL_FRAME_ARGB4444;       \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_I2:                 \
                sys = E_MI_SYS_PIXEL_FRAME_I2;             \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_I4:                 \
                sys = E_MI_SYS_PIXEL_FRAME_I4;             \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_I8:                 \
                sys = E_MI_SYS_PIXEL_FRAME_I8;             \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:             \
                sys = E_MI_SYS_PIXEL_FRAME_RGB565;         \
                break;                                     \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:           \
                sys = E_MI_SYS_PIXEL_FRAME_ARGB8888;       \
                break;                                     \
            default:                                       \
                sys = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;     \
                break;                                     \
        }                                                  \
    } while (0)

#define MI_RGN_PIXEL_TO_BITS(line, fmt, pixel, bits)     \
    do                                                   \
    {                                                    \
        switch (fmt)                                     \
        {                                                \
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:       \
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:       \
            case E_MHAL_GOP_PIXEL_FORMAT_RGB565:         \
                bits = (pixel) << 4;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_I2:             \
                bits = (pixel) << 1;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_I4:             \
                bits = (pixel) << 2;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_I8:             \
                bits = (pixel) << 3;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB8888:       \
                bits = (pixel) << 5;                     \
                break;                                   \
            default:                                     \
                DBG_ERR(line, "Err format!!\n");         \
                MI_RGN_BUG(line);                        \
                break;                                   \
        }                                                \
    } while (0)

#define MI_RGN_BITS_TO_PIXEL(line, fmt, bits, pixel)     \
    do                                                   \
    {                                                    \
        switch (fmt)                                     \
        {                                                \
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:       \
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:       \
            case E_MHAL_GOP_PIXEL_FORMAT_RGB565:         \
                pixel = (bits) >> 4;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_I2:             \
                pixel = (bits) >> 1;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_I4:             \
                pixel = (bits) >> 2;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_I8:             \
                pixel = (bits) >> 3;                     \
                break;                                   \
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB8888:       \
                pixel = (bits) >> 5;                     \
                break;                                   \
            default:                                     \
                DBG_ERR(line, "Err format!!\n");         \
                MI_RGN_BUG(line);                        \
                break;                                   \
        }                                                \
    } while (0)

#define MI_RGN_MODID2GOPTYPE(line, mod, gop)               \
    do                                                     \
    {                                                      \
        switch (mod)                                       \
        {                                                  \
            case E_MI_MODULE_ID_SCL:                       \
                gop = E_MHAL_RGN_GOP_TYPE_SCL;             \
                break;                                     \
            case E_MI_MODULE_ID_DISP:                      \
                gop = E_MHAL_RGN_GOP_TYPE_DISP_CUR_0;      \
                break;                                     \
            case E_MI_MODULE_ID_LDC:                       \
                gop = E_MHAL_RGN_GOP_TYPE_LDC;             \
                break;                                     \
            case E_MI_MODULE_ID_VENC:                      \
                gop = E_MHAL_RGN_GOP_TYPE_VENC;            \
                break;                                     \
            default:                                       \
                DBG_ERR(line, "Err format!!\n");           \
                gop = E_MHAL_RGN_GOP_TYPE_MAX;             \
                break;                                     \
        }                                                  \
    } while (0)

#define MI_RGN_SRCTYPE2GOPTYPE(line, src, gop)             \
    do                                                     \
    {                                                      \
        switch (src)                                       \
        {                                                  \
            case E_MI_RGN_SRC_TYPE_SCL:                    \
                gop = E_MHAL_RGN_GOP_TYPE_SCL;             \
                break;                                     \
            case E_MI_RGN_SRC_TYPE_DISP_UI:                \
                gop = E_MHAL_RGN_GOP_TYPE_DISP_UI;         \
                break;                                     \
            case E_MI_RGN_SRC_TYPE_DISP_CUSR_0:            \
                gop = E_MHAL_RGN_GOP_TYPE_DISP_CUR_0;      \
                break;                                     \
            case E_MI_RGN_SRC_TYPE_DISP_CUSR_1:            \
                gop = E_MHAL_RGN_GOP_TYPE_DISP_CUR_1;      \
                break;                                     \
            case E_MI_RGN_SRC_TYPE_LDC:                    \
                gop = E_MHAL_RGN_GOP_TYPE_LDC;             \
                break;                                     \
            case E_MI_RGN_SRC_TYPE_VENC:                   \
                gop = E_MHAL_RGN_GOP_TYPE_VENC;            \
                break;                                     \
            case E_MI_RGN_SRC_TYPE_JPE:                    \
                gop = E_MHAL_RGN_GOP_TYPE_JPE;             \
                break;                                     \
            default:                                       \
                DBG_ERR(line, "Err format!!\n");           \
                MI_RGN_BUG(line);                          \
                break;                                     \
        }                                                  \
    } while (0)

#define MI_RGN_ENCMODE_MI2MHAL(line, mi, mhal)             \
    do                                                     \
    {                                                      \
        switch (mi)                                        \
        {                                                  \
            case E_MI_GOP_ENC_MD_VENC_H265_MODE0:          \
                mhal = E_MHAL_GOP_ENC_MD_VENC_H265_MODE0;  \
                break;                                     \
            case E_MI_GOP_ENC_MD_VENC_H265_MODE1:          \
                mhal = E_MHAL_GOP_ENC_MD_VENC_H265_MODE1;  \
                break;                                     \
            case E_MI_GOP_ENC_MD_VENC_H264:                \
                mhal = E_MHAL_GOP_ENC_MD_VENC_H264;        \
                break;                                     \
            case E_MI_GOP_ENC_MD_JPE_420:                  \
                mhal = E_MHAL_GOP_ENC_MD_JPE_420;          \
                break;                                     \
            case E_MI_GOP_ENC_MD_JPE_422:                  \
                mhal = E_MHAL_GOP_ENC_MD_JPE_422;          \
                break;                                     \
            default:                                       \
                DBG_ERR(line, "Err format!!\n");           \
                mhal = E_MHAL_GOP_ENC_MD_MAX;              \
                break;                                     \
        }                                                  \
    } while (0)

#define MI_RGN_LIST_ADD_ORDER(pstNew, head, member, order)                    \
    do                                                                        \
    {                                                                         \
        __typeof__(pstNew) __pos_add_order = NULL;                            \
        CAM_OS_LIST_FOR_EACH_ENTRY(__pos_add_order, head, member)             \
        {                                                                     \
            if (__pos_add_order->order > (pstNew)->order)                     \
            {                                                                 \
                break;                                                        \
            }                                                                 \
        }                                                                     \
        CAM_OS_LIST_ADD_TAIL(&(pstNew)->member, &__pos_add_order->member);    \
    } while (0)

#define MI_RGN_ADD_VALUE_HOLDER(line, head, left, right, equal, discard)                 \
    do                                                                                   \
    {                                                                                    \
        MI_RGN_DRV_ValueHolder_t *pstPosHolder = NULL;                                   \
        pstPosHolder = (MI_RGN_DRV_ValueHolder_t *)CamOsMemAlloc(sizeof(*pstPosHolder)); \
        mi_rgn_MemAllocCnt((MI_VIRT)pstPosHolder, sizeof(*pstPosHolder), TRUE);          \
        MI_RGN_BUG_ON(line, !pstPosHolder);                                              \
        pstPosHolder->ppLeftKey      = (void **)(left);                                  \
        pstPosHolder->pRightVal      = (void *)(right);                                  \
        pstPosHolder->fpValueEqual   = equal;                                            \
        pstPosHolder->fpValueDiscard = discard;                                          \
        CAM_OS_LIST_ADD_TAIL(&pstPosHolder->stHolderList, head);                         \
    } while (0)

typedef enum
{
    E_MI_RGN_BUF_OPTTYPE_INIT = 0,
    E_MI_RGN_BUF_OPTTYPE_FILL = 1,
    E_MI_RGN_BUF_OPTTYPE_BLIT = 2,
    E_MI_RGN_BUF_OPTTYPE_NULL = 3,
} MI_RGN_DRV_BufOptWorkType_e;

typedef enum
{
    E_MI_RGN_STATE_HW_MODE = 1,
    E_MI_RGN_STATE_REBUILD = 2,
    E_MI_RGN_STATE_DRAW_WORK = 4,
    E_MI_RGN_STATE_SW_MODE = 8,
    E_MI_RGN_STATE_MASK = 15,
} MI_RGN_DRV_ChnPortState_e;

struct MI_RGN_DRV_FrontBufferInfo_s
{
    MI_RGN_CanvasInfo_t stFront;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow;
    MI_BOOL bBufSetbyFb;
};

typedef struct MI_RGN_DRV_FrontBufferInfo_s MI_RGN_DRV_FrontBufferInfo_t;

struct MI_RGN_DRV_FrontBufferDesc_s
{
    struct CamOsListHead_t chPortListDataDesc;
    MI_RGN_OsdInitParam_t stOsdInitParam;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_DRV_FrontBufferDesc_s MI_RGN_DRV_FrontBufferDesc_t;

struct MI_RGN_DRV_CanvasToRefCntListData_s
{
    struct CamOsListHead_t canvasToRefCntList;
    struct
    {
        mi_rgn_CanvasListData_t *pstCanvasListData;
        mi_rgn_CanvasListHeadData_t *pstCanvasListHead;
    } astCvs[8];
    void *pTask;
};

typedef struct MI_RGN_DRV_CanvasToRefCntListData_s MI_RGN_DRV_CanvasToRefCntListData_t;

struct MI_RGN_DRV_CanvasChnPortData_s
{
    struct CamOsListHead_t canvasToRefCntBusyList;
    struct CamOsListHead_t canvasToRefCntPendingList;
    struct CamOsListHead_t canvasToRefCntFreeList;
    MI_RGN_DRV_CanvasToRefCntListData_t astCanvasToRefCnt[8];
    MI_U8 u8PendingCnt;
    MI_U8 u8PendingThreshold;
};

typedef struct MI_RGN_DRV_CanvasChnPortData_s MI_RGN_DRV_CanvasChnPortData_t;

struct MI_RGN_DRV_ChnPortGwinInfo_s
{
    MI_RGN_DRV_FrontBufferInfo_t stFrontBufferInfo;
    MI_U8 u8UpdateMultiListCnt;
    MI_U8 u8UpdateOsdCnt;
    MI_BOOL bOff;
};

typedef struct MI_RGN_DRV_ChnPortGwinInfo_s MI_RGN_DRV_ChnPortGwinInfo_t;

struct MI_RGN_DRV_ChnPortSwGwinInfo_s
{
    mi_rgn_CanvasListHeadData_t *pstCvsLhd;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow;
    MI_BOOL bUpdate;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_DRV_ChnPortSwGwinInfo_s MI_RGN_DRV_ChnPortSwGwinInfo_t;

struct MI_RGN_DRV_ChPorHeadData_s
{
    struct CamOsListHead_t chPortAttachedOverlayList;
    struct CamOsListHead_t chPortAttachedCoverList;
    MI_RGN_DRV_ChnPortGwinInfo_t *pastChnPortGwinInfo;
    MI_RGN_DRV_ChnPortSwGwinInfo_t *pastChnPortSwGwinInfo;
    MI_RGN_DRV_CanvasChnPortData_t stCanvasChnPortData;
    MI_RGN_Size_t stScreenWin;
    MI_U8 u8GopHwGwinCnt;
    MI_U8 u8CoverHwWinCnt;
    MI_U16 u16CoverCnt;
    MI_U16 u16OverlayCnt;
    MI_U16 u16FbUseCnt;
    MI_RGN_DRV_ChnPortState_e eChnPortState;
    MI_BOOL bFlipBuf;
    MI_BOOL bUpdatePalette;
    CamOsRtMutex_t gstBlankinglock;
    mi_rgn_fpVSync fpNotifyVsync;
    void *pVsyncCbPrivateData;
    MI_BOOL bEnableColorKey;
    MI_U32 u32ColorKeyVal;
    void *pGopMhalIns;
    MI_BOOL bGopBusy;
    void *pCoverMhalIns;
    MI_U32 u32RefCvsOutCnt;
};

typedef struct MI_RGN_DRV_ChPorHeadData_s MI_RGN_DRV_ChPorHeadData_t;

struct MI_RGN_DRV_ChPortListData_s
{
    struct CamOsListHead_t chPortList;
    MI_U8 u8Id;
    MI_RGN_ChnPort_t stAttachedChnPort;
    MI_RGN_ChnPortParam_t stAttachedChnPortPara;
    MI_RGN_Attr_t stRgnAttr;
    mi_rgn_CanvasListHeadData_t *pstCanvasLhd;
    MI_RGN_DRV_ChnPortSwGwinInfo_t *pstSwGwin;
};

typedef struct MI_RGN_DRV_ChPortListData_s MI_RGN_DRV_ChPortListData_t;

struct MI_RGN_DRV_ChnPortListDataDesc_s
{
    struct CamOsListHead_t chPortListDataDesc;
    MI_RGN_DRV_ChPortListData_t *pstChnPortLd;
};

typedef struct MI_RGN_DRV_ChnPortListDataDesc_s MI_RGN_DRV_ChnPortListDataDesc_t;

struct MI_RGN_DRV_BufferInitOptData_s
{
    MI_RGN_CanvasInfo_t stBuffer;
};

typedef struct MI_RGN_DRV_BufferInitOptData_s MI_RGN_DRV_BufferInitOptData_t;

struct MI_RGN_DRV_BufferBlitOptData_s
{
    MI_RGN_CanvasInfo_t stCanvasInfoTo;
    MI_RGN_CanvasInfo_t stCanvasInfoFrom;
    MI_RGN_Point_t stPoint;
};

typedef struct MI_RGN_DRV_BufferBlitOptData_s MI_RGN_DRV_BufferBlitOptData_t;

struct MI_RGN_DRV_BufferFillOptData_s
{
    MI_RGN_CanvasInfo_t stCanvasInfoTo;
    MI_RGN_Size_t stRectSize;
    MI_RGN_Point_t stRectPos;
    MI_U32 u32ColorVal;
};

typedef struct MI_RGN_DRV_BufferFillOptData_s MI_RGN_DRV_BufferFillOptData_t;

struct MI_RGN_DRV_BufferDrawWorkData_s
{
    struct CamOsListHead_t bufOptList;
    MI_RGN_DRV_ChPorHeadData_t *pstHeadData;
};

typedef struct MI_RGN_DRV_BufferDrawWorkData_s MI_RGN_DRV_BufferDrawWorkData_t;

struct MI_RGN_DRV_BufferOptData_s
{
    struct CamOsListHead_t bufOptList;
    MI_RGN_DRV_BufOptWorkType_e eOptType;
    union
    {
        MI_RGN_DRV_BufferInitOptData_t stInitOpt;
        MI_RGN_DRV_BufferBlitOptData_t stBlitOpt;
        MI_RGN_DRV_BufferFillOptData_t stFillOpt;
    };
};

typedef struct MI_RGN_DRV_BufferOptData_s MI_RGN_DRV_BufferOptData_t;

struct MI_RGN_DRV_BufDrawWork_s
{
    struct CamOsListHead_t bufDrawWorkList;
    MI_RGN_DRV_BufferDrawWorkData_t stDrawWorkData;
};

typedef struct MI_RGN_DRV_BufDrawWork_s MI_RGN_DRV_BufDrawWork_t;

struct MI_RGN_DRV_HashMapHeadData_s
{
    struct CamOsHListNode_t stHlistNode;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_DRV_ChPorHeadData_t stChnPortHeadData;
};

typedef struct MI_RGN_DRV_HashMapHeadData_s MI_RGN_DRV_HashMapHeadData_t;

struct MI_RGN_DRV_HalInsHeadData_s
{
    struct CamOsListHead_t stHalInsList;
    CamOsRtMutex_t stHalInsHeadDataSem;
};

typedef struct MI_RGN_DRV_HalInsHeadData_s MI_RGN_DRV_HalInsHeadData_t;

struct MI_RGN_DRV_HalInsData_s
{
    struct CamOsListHead_t stHalInsList;
    MI_U32 u32Id;
    void *pCoverHalIns;
    void *pGopHalIns;
    MI_U32 u32CoverChnInsRef;
    MI_U32 u32GopChnInsRef;
};

typedef struct MI_RGN_DRV_HalInsData_s MI_RGN_DRV_HalInsData_t;

struct MI_RGN_DRV_CanvasHeadListData_s
{
    struct CamOsListHead_t stList;
    mi_rgn_CanvasListHeadData_t stCanvasLhd;
    MI_U32 u32RefCnt;
};

typedef struct MI_RGN_DRV_CanvasHeadListData_s MI_RGN_DRV_CanvasHeadListData_t;

struct MI_RGN_DRV_ValueHolder_s
{
    struct CamOsListHead_t stHolderList;
    void **ppLeftKey;
    void *pRightVal;
    void (*fpValueEqual)(void **, void *);
    void (*fpValueDiscard)(void *);
};

typedef struct MI_RGN_DRV_ValueHolder_s MI_RGN_DRV_ValueHolder_t;

struct MI_RGN_FbSort_s
{
    struct CamOsListHead_t stList;
    MI_RGN_DRV_FrontBufferInfo_t stFbInfo;
    MI_U32 u32Layer;
    MI_U8 u8MultiListCnt;
    MI_U8 u8OsdCnt;
    mi_rgn_CanvasListHeadData_t *pstCanvasLhd;
};

struct MI_RGN_HeadDataTempList_s
{
    struct CamOsListHead_t stList;
    MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead;
};

MI_BOOL IS_PRINT_MATCH_rgn(int level, const char *file, const char *func);
MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, MI_BOOL bMode);
MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, MI_BOOL bMode);

extern CamOsAtomic_t g_atInitDrvRefCnt;
extern MI_SYS_DRV_HANDLE g_hSysDrvHandle;

static MhalRgnGopPaletteEntry_t g_astRgnGopPlaletteEntry[256];
static MI_U32 g_u32ColorKeyMask;
static CamOsThread g_pstBufOptWorkThread;
static CAM_OS_LIST_HEAD(g_bufWorkQ);
static CAM_OS_LIST_HEAD(g_canvasPool);
static CamOsTsem_t g_canvasPoolSem;
static CamOsRtMutex_t g_bufWorkQSem;
static CamOsCondition_t g_bufWorkQCond;
static CamOsTsem_t g_bufDoWorkSem;
static CamOsRtMutex_t g_headDataSem;
static struct CamOsHListHead_t g_rgnChnHashMap[1 << MI_RGN_HASH_BITS];
static MI_RGN_DRV_HalInsHeadData_t g_astRgnHalInsMap[E_MI_RGN_SRC_TYPE_MAX];

static inline mi_rgn_CanvasListHeadData_t *_MI_RGN_DRV_MoveCanvasListHead(mi_rgn_CanvasListHeadData_t *pstDstCanvasLhd,
                                                                          mi_rgn_CanvasListHeadData_t *pstSrcCanvasLhd)
{
    MI_RGN_DRV_CanvasHeadListData_t *pstCanvasHeadListData = NULL;

    if (pstDstCanvasLhd == pstSrcCanvasLhd)
    {
        return pstSrcCanvasLhd;
    }
    CamOsTsemDown(&g_canvasPoolSem);
    if (pstDstCanvasLhd)
    {
        pstCanvasHeadListData = CAM_OS_CONTAINER_OF(pstDstCanvasLhd, MI_RGN_DRV_CanvasHeadListData_t, stCanvasLhd);
        pstCanvasHeadListData->u32RefCnt--;
        if (pstCanvasHeadListData->u32RefCnt == 0)
        {
            CAM_OS_LIST_DEL(&pstCanvasHeadListData->stList);
            CamOsMemRelease(pstCanvasHeadListData);
        }
    }
    if (pstSrcCanvasLhd)
    {
        pstCanvasHeadListData = CAM_OS_CONTAINER_OF(pstSrcCanvasLhd, MI_RGN_DRV_CanvasHeadListData_t, stCanvasLhd);
        pstCanvasHeadListData->u32RefCnt++;
    }
    CamOsTsemUp(&g_canvasPoolSem);

    return pstSrcCanvasLhd;
}

static mi_rgn_CanvasListHeadData_t *_MI_RGN_DRV_CreateCanvasListHead(void)
{
    MI_RGN_DRV_CanvasHeadListData_t *pstCanvasHeadListData = NULL;

    pstCanvasHeadListData = (MI_RGN_DRV_CanvasHeadListData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_CanvasHeadListData_t));
    if (!pstCanvasHeadListData)
    {
        return NULL;
    }
    memset(pstCanvasHeadListData, 0, sizeof(MI_RGN_DRV_CanvasHeadListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstCanvasHeadListData->stCanvasLhd.canvasList);
    pstCanvasHeadListData->stCanvasLhd.u16MaxCanvasNum = 0xFFFF;
    CamOsTsemInit(&pstCanvasHeadListData->stCanvasLhd.stCanvasListSem, 1);
    CamOsTsemDown(&g_canvasPoolSem);
    CAM_OS_LIST_ADD_TAIL(&pstCanvasHeadListData->stList, &g_canvasPool);
    pstCanvasHeadListData->u32RefCnt = 1;
    CamOsTsemUp(&g_canvasPoolSem);

    return &pstCanvasHeadListData->stCanvasLhd;
}

static void _MI_RGN_DRV_DestroyCanvasListHead(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    _MI_RGN_DRV_MoveCanvasListHead(pstCanvasLhd, NULL);
}

static MI_U32 _MI_RGN_DRV_CalPixelStride(MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize)
{
    MI_U32 u32PixStrideBytes = 0;
    MI_U32 u32RetBytes = 0;
    MhalRgnGopPixelFormat_e eMhalPixFmt = E_MHAL_GOP_PIXEL_FORMAT_MAX;
    MhalRgnChipCapConfig_t stMhalChipCapCfg;

    MI_RGN_PTR_CHECK(988, pstSize, MI_RGN_BUG(988));
    MI_RGN_PIXFMT_MI2MHAL(ePixelFmt, eMhalPixFmt);
    MI_RGN_BUG_ON(991, eMhalPixFmt == E_MHAL_GOP_PIXEL_FORMAT_MAX);
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_PITCH_ALIGNMENT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            u32PixStrideBytes = pstSize->u32Width / 4;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            u32PixStrideBytes = pstSize->u32Width / 2;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I8:
            u32PixStrideBytes = pstSize->u32Width;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            u32PixStrideBytes = pstSize->u32Width * 4;
            break;
        default:
            u32PixStrideBytes = pstSize->u32Width * 2;
            break;
    }
    u32RetBytes = MI_RGN_ALIGN_UP(u32PixStrideBytes, stMhalChipCapCfg.u32OutData);

    return u32RetBytes;
}

static MI_S32 _MI_RGN_DRV_GetModTypeCapability(MI_ModuleId_e eModId, mi_rgn_DrvModTypeCapability_t *pstModTypeCap)
{
    MhalRgnChipCapConfig_t stMhalChipCapCfg;
    MI_U8 i = 0;

    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(1031, eModId, stMhalChipCapCfg.eGopType);
    if (stMhalChipCapCfg.eGopType == E_MHAL_RGN_GOP_TYPE_MAX)
    {
        return MI_SUCCESS;
    }
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_HW_GWIN_CNT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstModTypeCap->u8OsdHwLayerCnt = stMhalChipCapCfg.u32OutData;
    if (pstModTypeCap->u8OsdHwLayerCnt)
    {
        pstModTypeCap->bSupportOsd = TRUE;
    }
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(1042, eModId, stMhalChipCapCfg.eGopType);
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_COVER_HW_WIN_CNT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstModTypeCap->u8CoverHwLayerCnt = stMhalChipCapCfg.u32OutData;
    if (pstModTypeCap->u8CoverHwLayerCnt)
    {
        pstModTypeCap->bSupportCover = TRUE;
    }
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_OVERLAP_SUPPORT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstModTypeCap->bSupportOverlap = stMhalChipCapCfg.u32OutData;
    if (pstModTypeCap->bSupportOverlap)
    {
        pstModTypeCap->bSupportXPosOverlap = TRUE;
    }
    else
    {
        stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_XPOS_OVERLAP_SUPPORT;
        MhalRgnGetChipCapability(&stMhalChipCapCfg);
        pstModTypeCap->bSupportXPosOverlap = stMhalChipCapCfg.u32OutData;
    }
    for (i = 0; i < E_MI_RGN_PIXEL_FORMAT_MAX; i++)
    {
        stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_FMT_SUPPORT;
        MI_RGN_PIXFMT_MI2MHAL(i, stMhalChipCapCfg.u32InData);
        MhalRgnGetChipCapability(&stMhalChipCapCfg);
        pstModTypeCap->bSupportOsdFmt[i] = stMhalChipCapCfg.u32OutData;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_GetCapability(mi_rgn_DrvCapability_t *pstCap)
{
    MI_RGN_BUG_ON(1076, !pstCap);

    pstCap->u8MaxChannelNum = MI_RGN_MAX_CHANNEL;
    pstCap->u8AttachedOsdCnt = MI_RGN_ATTACHED_OSD_MAX;
    pstCap->u16CoverMinWidth = 1;
    pstCap->u16CoverMinHeight = 1;
    pstCap->u16CoverMaxWidth = MI_RGN_COVER_COORDINATE;
    pstCap->u16CoverMaxHeight = MI_RGN_COVER_COORDINATE;
    pstCap->u16OsdMinWidth = 1;
    pstCap->u16OsdMinHeight = 1;
    pstCap->u16OsdMaxWidth = MI_RGN_OSD_MAX_WIDTH;
    pstCap->u16OsdMaxHeight = MI_RGN_OSD_MAX_HEIGHT;
    pstCap->u32ColorKeyValue = g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL;

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_RGN_DRV_CheckCanvasInfoEmpty(MI_RGN_CanvasInfo_t *pstBuffer)
{
    if (pstBuffer->stSize.u32Height == 0 && pstBuffer->stSize.u32Width == 0 && pstBuffer->u32Stride == 0
        && pstBuffer->virtAddr == 0 && pstBuffer->phyAddr == 0)
    {
        return TRUE;
    }

    return FALSE;
}

static MI_S32 _MI_RGN_DRV_GetChnPortListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_DRV_ChPorHeadData_t **ppstChPortListHead)
{
    MI_U8 i = 0;
    MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead = NULL;
    MhalRgnChipCapConfig_t stMhalChipCapCfg;

    MI_RGN_PTR_CHECK(1110, pstChnPort, MI_RGN_BUG(1110));

    *ppstChPortListHead = NULL;
    CamOsRtMutexLock(&g_headDataSem);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, pstChnPort->s32ChnId)
    {
        if (pstChnPort->eModId == pstHashMapHead->stChnPort.eModId && pstChnPort->s32DevId == pstHashMapHead->stChnPort.s32DevId
            && pstChnPort->s32ChnId == pstHashMapHead->stChnPort.s32ChnId && pstChnPort->s32PortId == pstHashMapHead->stChnPort.s32PortId)
        {
            *ppstChPortListHead = &pstHashMapHead->stChnPortHeadData;
            CamOsRtMutexUnlock(&g_headDataSem);
            return MI_SUCCESS;
        }
    }
    pstHashMapHead = (MI_RGN_DRV_HashMapHeadData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_HashMapHeadData_t));
    if (!pstHashMapHead)
    {
        CamOsRtMutexUnlock(&g_headDataSem);
        return MI_ERR_RGN_NOMEM;
    }
    memset(pstHashMapHead, 0, sizeof(MI_RGN_DRV_HashMapHeadData_t));
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(1135, pstChnPort->eModId, stMhalChipCapCfg.eGopType);
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_COLORKEY_SUPPORT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstHashMapHead->stChnPortHeadData.bEnableColorKey = stMhalChipCapCfg.u32OutData;
    pstHashMapHead->stChnPortHeadData.u32ColorKeyVal = g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL;
    CamOsRtMutexInit(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(1143, pstChnPort->eModId, stMhalChipCapCfg.eGopType);
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_HW_GWIN_CNT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstHashMapHead->stChnPortHeadData.u8GopHwGwinCnt = stMhalChipCapCfg.u32OutData;
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(1149, pstChnPort->eModId, stMhalChipCapCfg.eGopType);
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_COVER_HW_WIN_CNT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstHashMapHead->stChnPortHeadData.u8CoverHwWinCnt = stMhalChipCapCfg.u32OutData;
    pstHashMapHead->stChnPortHeadData.bUpdatePalette = TRUE;
    pstHashMapHead->stChnPort = *pstChnPort;
    CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.chPortAttachedOverlayList);
    CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.chPortAttachedCoverList);
    pstHashMapHead->stChnPortHeadData.pastChnPortGwinInfo = (MI_RGN_DRV_ChnPortGwinInfo_t *)CamOsMemAlloc(
        sizeof(MI_RGN_DRV_ChnPortGwinInfo_t) * pstHashMapHead->stChnPortHeadData.u8GopHwGwinCnt);
    pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo = (MI_RGN_DRV_ChnPortSwGwinInfo_t *)CamOsMemAlloc(
        sizeof(MI_RGN_DRV_ChnPortSwGwinInfo_t) * pstHashMapHead->stChnPortHeadData.u8GopHwGwinCnt);
    if (!pstHashMapHead->stChnPortHeadData.pastChnPortGwinInfo || !pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo)
    {
        goto FAIL;
    }
    memset(pstHashMapHead->stChnPortHeadData.pastChnPortGwinInfo, 0,
           sizeof(MI_RGN_DRV_ChnPortGwinInfo_t) * pstHashMapHead->stChnPortHeadData.u8GopHwGwinCnt);
    memset(pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo, 0,
           sizeof(MI_RGN_DRV_ChnPortSwGwinInfo_t) * pstHashMapHead->stChnPortHeadData.u8GopHwGwinCnt);
    for (i = 0; i < pstHashMapHead->stChnPortHeadData.u8GopHwGwinCnt; i++)
    {
        pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo[i].pstCvsLhd = _MI_RGN_DRV_CreateCanvasListHead();
        if (!pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo[i].pstCvsLhd)
        {
            while (i--)
            {
                _MI_RGN_DRV_DestroyCanvasListHead(pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo[i].pstCvsLhd);
            }
            goto FAIL;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.stCanvasChnPortData.canvasToRefCntBusyList);
    CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.stCanvasChnPortData.canvasToRefCntPendingList);
    CAM_OS_INIT_LIST_HEAD(&pstHashMapHead->stChnPortHeadData.stCanvasChnPortData.canvasToRefCntFreeList);
    for (i = 0; i < MI_RGN_TASK_REF_NUM; i++)
    {
        CAM_OS_LIST_ADD_TAIL(&pstHashMapHead->stChnPortHeadData.stCanvasChnPortData.astCanvasToRefCnt[i].canvasToRefCntList,
                             &pstHashMapHead->stChnPortHeadData.stCanvasChnPortData.canvasToRefCntFreeList);
    }
    pstHashMapHead->stChnPortHeadData.eChnPortState = E_MI_RGN_STATE_HW_MODE;
    CAM_OS_HASH_ADD(g_rgnChnHashMap, &pstHashMapHead->stHlistNode, pstChnPort->s32ChnId);
    *ppstChPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsRtMutexUnlock(&g_headDataSem);

    return MI_SUCCESS;

FAIL:
    if (pstHashMapHead->stChnPortHeadData.pastChnPortGwinInfo)
    {
        CamOsMemRelease(pstHashMapHead->stChnPortHeadData.pastChnPortGwinInfo);
    }
    if (pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo)
    {
        CamOsMemRelease(pstHashMapHead->stChnPortHeadData.pastChnPortSwGwinInfo);
    }
    CamOsRtMutexDestroy(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    CamOsMemRelease(pstHashMapHead);
    CamOsRtMutexUnlock(&g_headDataSem);

    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_DRV_GetFrontBufferInfo(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_CanvasInfo_t *pstFrontBufInfo,
                                             MI_RGN_Point_t *pstPoint, MI_BOOL *bShow, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr,
                                             MI_U8 *pu8MulListCnt, MI_U8 *pu8OsdCnt)
{
    MI_RGN_DRV_ChPorHeadData_t *pstCplh = NULL;
    MI_RGN_DRV_ChnPortGwinInfo_t *pstGwinInfo = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_BUG_ON(1201, !pstChnPort);
    MI_RGN_BUG_ON(1202, !pstFrontBufInfo);
    MI_RGN_BUG_ON(1203, !pstPoint);
    MI_RGN_BUG_ON(1204, !bShow);
    MI_RGN_BUG_ON(1205, !pstOsdAlphaAttr);
    MI_RGN_BUG_ON(1206, !pu8MulListCnt);
    MI_RGN_BUG_ON(1207, !pu8OsdCnt);

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstCplh);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1212, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_BUG_ON(1215, idx > pstCplh->u8GopHwGwinCnt);
    CamOsRtMutexLock(&pstCplh->gstBlankinglock);
    pstGwinInfo = &pstCplh->pastChnPortGwinInfo[idx];
    memcpy(pstFrontBufInfo, &pstGwinInfo->stFrontBufferInfo.stFront, sizeof(MI_RGN_CanvasInfo_t));
    memcpy(pstPoint, &pstGwinInfo->stFrontBufferInfo.stPoint, sizeof(MI_RGN_Point_t));
    memcpy(pstOsdAlphaAttr, &pstGwinInfo->stFrontBufferInfo.stOsdAlphaAttr, sizeof(MI_RGN_OsdAlphaAttr_t));
    *bShow = pstGwinInfo->stFrontBufferInfo.bShow;
    *pu8MulListCnt = pstGwinInfo->u8UpdateMultiListCnt;
    *pu8OsdCnt = pstGwinInfo->u8UpdateOsdCnt;
    CamOsRtMutexUnlock(&pstCplh->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetChnportinfo(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstScreenWin, MI_BOOL *pbRealtimeFlip,
                                         MI_U32 *pu32CvsRefOutCnt)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstCplh = NULL;

    MI_RGN_BUG_ON(1234, !pstChnPort);
    MI_RGN_BUG_ON(1235, !pstScreenWin);

    memset(pstScreenWin, 0, sizeof(MI_RGN_Size_t));
    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstCplh);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1241, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsRtMutexLock(&pstCplh->gstBlankinglock);
    *pbRealtimeFlip = pstCplh->bFlipBuf;
    *pu32CvsRefOutCnt = pstCplh->u32RefCvsOutCnt;
    memcpy(pstScreenWin, &pstCplh->stScreenWin, sizeof(MI_RGN_Size_t));
    CamOsRtMutexUnlock(&pstCplh->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_BufFill(MI_RGN_CanvasInfo_t *pstSurface, MI_RGN_Size_t *pstRectSize, MI_RGN_Point_t *pstRectPos,
                                  MI_U32 u32ColorVal)
{
    MI_SYS_FrameData_t stBuf;
    MI_SYS_WindowRect_t stRect;
    MI_U16 u16Color = 0;
    MI_U32 u32SetColor = 0;

    MI_RGN_BUG_ON(1871, !pstSurface);
    MI_RGN_BUG_ON(1872, !pstRectSize);
    MI_RGN_BUG_ON(1873, !pstRectPos);
    MI_RGN_BUG_ON(1874, !pstSurface->phyAddr);
    MI_RGN_BUG_ON(1875, _MI_RGN_DRV_CheckCanvasInfoEmpty(pstSurface));

    memset(&stBuf, 0, sizeof(MI_SYS_FrameData_t));
    MI_RGN_PIXFMT_MI2SYS(pstSurface->ePixelFmt, stBuf.ePixelFormat);
    stBuf.u16Width = pstSurface->stSize.u32Width;
    stBuf.u16Height = pstSurface->stSize.u32Height;
    stBuf.u32Stride[0] = pstSurface->u32Stride;
    stBuf.phyAddr[0] = pstSurface->phyAddr;
    stRect.u16X = pstRectPos->u32X;
    stRect.u16Y = pstRectPos->u32Y;
    stRect.u16Width = pstRectSize->u32Width;
    stRect.u16Height = pstRectSize->u32Height;
    switch (pstSurface->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        {
            u16Color = ((u32ColorVal >> 16) & 0x8000) | ((u32ColorVal >> 9) & 0x7C00) | ((u32ColorVal >> 6) & 0x3E0)
                       | ((u32ColorVal & 0xFF) >> 3);
            u32SetColor = u16Color | (u16Color << 16);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        {
            u16Color = ((u32ColorVal >> 16) & 0xF000) | ((u32ColorVal >> 12) & 0xF00) | ((u32ColorVal >> 8) & 0xF0)
                       | ((u32ColorVal & 0xFF) >> 4);
            u32SetColor = u16Color | (u16Color << 16);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
        {
            u16Color = ((u32ColorVal >> 8) & 0xF800) | ((u32ColorVal >> 5) & 0x7E0) | ((u32ColorVal & 0xFF) >> 3);
            u32SetColor = u16Color | (u16Color << 16);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
        case E_MI_RGN_PIXEL_FORMAT_I4:
        case E_MI_RGN_PIXEL_FORMAT_I8:
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
        {
            u32SetColor = u32ColorVal;
        }
        break;
        default:
            MI_RGN_BUG(1930);
            break;
    }
    mi_sys_BufFillPa(&stBuf, u32SetColor, &stRect);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_BlitBuffer(MI_RGN_CanvasInfo_t *pstCanvasInfoTo, MI_RGN_CanvasInfo_t *pstCanvasInfoFrom,
                                     MI_RGN_Point_t *pstPos)
{
    MI_SYS_FrameData_t stDstBuf;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_FrameData_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcRect;

    MI_RGN_PTR_CHECK(1948, pstCanvasInfoFrom, MI_RGN_BUG(1948));
    MI_RGN_PTR_CHECK(1949, pstCanvasInfoTo, MI_RGN_BUG(1949));
    MI_RGN_PTR_CHECK(1950, pstPos, MI_RGN_BUG(1950));
    MI_RGN_BUG_ON(1951, _MI_RGN_DRV_CheckCanvasInfoEmpty(pstCanvasInfoTo));
    MI_RGN_BUG_ON(1952, _MI_RGN_DRV_CheckCanvasInfoEmpty(pstCanvasInfoFrom));

    memset(&stDstBuf, 0, sizeof(MI_SYS_FrameData_t));
    memset(&stSrcBuf, 0, sizeof(MI_SYS_FrameData_t));
    MI_RGN_PIXFMT_MI2SYS(pstCanvasInfoTo->ePixelFmt, stDstBuf.ePixelFormat);
    stDstBuf.u16Width = pstCanvasInfoTo->stSize.u32Width;
    stDstBuf.u16Height = pstCanvasInfoTo->stSize.u32Height;
    stDstBuf.u32Stride[0] = pstCanvasInfoTo->u32Stride;
    stDstBuf.phyAddr[0] = pstCanvasInfoTo->phyAddr;
    stDstRect.u16X = pstPos->u32X;
    stDstRect.u16Y = pstPos->u32Y;
    stDstRect.u16Width = pstCanvasInfoFrom->stSize.u32Width;
    stDstRect.u16Height = pstCanvasInfoFrom->stSize.u32Height;
    MI_RGN_PIXFMT_MI2SYS(pstCanvasInfoFrom->ePixelFmt, stSrcBuf.ePixelFormat);
    stSrcBuf.u16Width = pstCanvasInfoFrom->stSize.u32Width;
    stSrcBuf.u16Height = pstCanvasInfoFrom->stSize.u32Height;
    stSrcBuf.u32Stride[0] = pstCanvasInfoFrom->u32Stride;
    stSrcBuf.phyAddr[0] = pstCanvasInfoFrom->phyAddr;
    stSrcRect.u16X = 0;
    stSrcRect.u16Y = 0;
    stSrcRect.u16Width = pstCanvasInfoFrom->stSize.u32Width;
    stSrcRect.u16Height = pstCanvasInfoFrom->stSize.u32Height;
    mi_sys_BufBlitPa(&stDstBuf, &stDstRect, &stSrcBuf, &stSrcRect);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_InitBuf(MI_RGN_CanvasInfo_t *pstBufferCfg)
{
    MI_U32 u32Size = 0;

    MI_RGN_PTR_CHECK(1994, pstBufferCfg, MI_RGN_BUG(1994));

    u32Size = pstBufferCfg->u32Stride * pstBufferCfg->stSize.u32Height;
    switch (pstBufferCfg->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, (g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL) & 0x7FFF7FFF, u32Size);
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, (g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL) & 0x0FFF0FFF, u32Size);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
        case E_MI_RGN_PIXEL_FORMAT_I4:
        case E_MI_RGN_PIXEL_FORMAT_I8:
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, 0, u32Size);
            break;
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL, u32Size);
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            mi_sys_MemsetPa(pstBufferCfg->phyAddr, (g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL) & 0x00FFFFFF, u32Size);
            break;
        default:
            MI_RGN_BUG(2026);
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_MisysBufAlloc(MI_RGN_CanvasInfo_t *pstBufferCfg, MI_U8 *pu8HeapName, MI_U8 *pu8BufName, MI_BOOL bTailAlloc)
{
    MI_U32 u32Size = 0;
    MI_S32 s32Error = MI_SUCCESS;

    MI_RGN_PTR_CHECK(2047, pstBufferCfg, MI_RGN_BUG(2047));
    MI_RGN_PTR_CHECK(2048, pu8BufName, MI_RGN_BUG(2048));

    pstBufferCfg->u32Stride = _MI_RGN_DRV_CalPixelStride(pstBufferCfg->ePixelFmt, &pstBufferCfg->stSize);
    u32Size = pstBufferCfg->u32Stride * pstBufferCfg->stSize.u32Height;
    MI_RGN_BUG_ON(2052, !u32Size);
    pstBufferCfg->phyAddr = 0;
    pstBufferCfg->virtAddr = 0;
    s32Error = mi_sys_PrivateDevChnHeapAlloc(g_hSysDrvHandle, 0, NULL, pu8BufName, u32Size, &pstBufferCfg->phyAddr, bTailAlloc);
    if (s32Error != MI_SUCCESS)
    {
        DBG_WRN(2060, "RGN Buf pool is too small, please check!!! Alloc from mma!\n");
        s32Error = mi_sys_MMA_Alloc(pu8HeapName, pu8BufName, u32Size, &pstBufferCfg->phyAddr);
        if (s32Error != MI_SUCCESS)
        {
            return MI_ERR_RGN_NOMEM;
        }
    }
    s32Error = _MI_RGN_DRV_InitBuf(pstBufferCfg);
    if (s32Error != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2079, "Alloc buf error!\n");
        mi_sys_PrivateDevChnHeapFree(g_hSysDrvHandle, 0, pstBufferCfg->phyAddr);
        pstBufferCfg->phyAddr = 0;
        pstBufferCfg->virtAddr = 0;
        return s32Error;
    }
    mi_rgn_MemAllocCnt(pstBufferCfg->phyAddr, u32Size, FALSE);

    return s32Error;
}

static inline MI_S32 _MI_RGN_DRV_MisysBufDel(MI_RGN_CanvasInfo_t *pstBuffer)
{
    MI_RGN_PTR_CHECK(2092, pstBuffer, MI_RGN_BUG(2092));

    mi_rgn_MemFreeCnt(pstBuffer->phyAddr, FALSE);
    if (mi_sys_PrivateDevChnHeapFree(g_hSysDrvHandle, 0, pstBuffer->phyAddr) != MI_SUCCESS)
    {
        return MI_ERR_RGN_BADADDR;
    }
    memset(pstBuffer, 0, sizeof(MI_RGN_CanvasInfo_t));

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_SetColorKey(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bEn, MI_U32 u32ColorKey)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MhalRgnChipCapConfig_t stMhalChipCapCfg;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_PTR_CHECK(2109, pstChnPort, MI_RGN_BUG(2109));

    if (_MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData) != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2113, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(2117, pstChnPort->eModId, stMhalChipCapCfg.eGopType);
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_COLORKEY_SUPPORT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    if (!stMhalChipCapCfg.u32OutData)
    {
        DBG_ERR(2122, "ModId %d not support colorkey\n", pstChnPort->eModId);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bEnableColorKey = bEn;
    pstChPortHeadData->u32ColorKeyVal = u32ColorKey;
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32Ret;
}

static void _MI_RGN_DRV_BufSetColorKeyMask(MI_U32 u32ColorKeyMask)
{
    g_u32ColorKeyMask = u32ColorKeyMask;
}

static inline MI_S32 _MI_RGN_DRV_DelCanvas(mi_rgn_CanvasListData_t *pstCanvasLd)
{
    MI_RGN_BUG_ON(2140, !pstCanvasLd);

    CAM_OS_LIST_DEL(&pstCanvasLd->canvasList);
    _MI_RGN_DRV_MisysBufDel(&pstCanvasLd->stCanvasInfo);
    mi_rgn_MemFreeCnt((MI_VIRT)pstCanvasLd, TRUE);
    CamOsMemRelease(pstCanvasLd);

    return MI_SUCCESS;
}

static inline mi_rgn_CanvasListData_t *_MI_RGN_DRV_FindFreeCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    mi_rgn_CanvasListData_t *pstCld = NULL;
    mi_rgn_CanvasListData_t *pstCurrCld = NULL;

    if (pstCanvasLhd->u16GwInRefCnt && pstCanvasLhd->u16CanvasCnt < pstCanvasLhd->u16MaxCanvasNum && pstCanvasLhd->u16CanvasCnt < 2)
    {
        return NULL;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstCld, &pstCanvasLhd->canvasList, canvasList)
    {
        if (pstCld->bNeedDel)
        {
            continue;
        }
        if (!pstCurrCld || pstCld->u16HwUsingCnt < pstCurrCld->u16HwUsingCnt)
        {
            pstCurrCld = pstCld;
        }
        if (pstCurrCld->u16HwUsingCnt == 0)
        {
            return pstCurrCld;
        }
    }

    return pstCanvasLhd->u16CanvasCnt < pstCanvasLhd->u16MaxCanvasNum ? NULL : pstCurrCld;
}

static inline MI_S32 _MI_RGN_DRV_AllocCanvas(MI_RGN_OsdInitParam_t *pstOsdInitParam, MI_U8 *pu8BufName,
                                             mi_rgn_CanvasListData_t **ppstCanvasListData)
{
    mi_rgn_CanvasListData_t *pstNewCld = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    pstNewCld = (mi_rgn_CanvasListData_t *)CamOsMemAlloc(sizeof(mi_rgn_CanvasListData_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstNewCld, sizeof(mi_rgn_CanvasListData_t), TRUE);
    MI_RGN_BUG_ON(2177, !pstNewCld);
    memset(pstNewCld, 0, sizeof(mi_rgn_CanvasListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstNewCld->canvasList);
    pstNewCld->stCanvasInfo.stSize = pstOsdInitParam->stSize;
    pstNewCld->stCanvasInfo.ePixelFmt = pstOsdInitParam->ePixelFmt;
    s32Ret = _MI_RGN_DRV_MisysBufAlloc(&pstNewCld->stCanvasInfo, (MI_U8 *)"mma_heap_name0", pu8BufName, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        mi_rgn_MemFreeCnt((MI_VIRT)pstNewCld, TRUE);
        CamOsMemRelease(pstNewCld);
        return MI_ERR_RGN_NOBUF;
    }
    *ppstCanvasListData = pstNewCld;

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_GetCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd, MI_RGN_OsdInitParam_t stOsdInitParam,
                                    MI_U8 *pu8BufName, mi_rgn_CanvasListData_t **ppstCanvasListData)
{
    mi_rgn_CanvasListData_t *pstCld = NULL;

    MI_RGN_BUG_ON(2197, !ppstCanvasListData);
    MI_RGN_BUG_ON(2198, !pstCanvasLhd);

    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (pstCanvasLhd->pstUserCanvasData)
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_ERR_RGN_EXIST;
    }
    pstCld = _MI_RGN_DRV_FindFreeCanvas(pstCanvasLhd);
    if (pstCld)
    {
        if (pstCld->stCanvasInfo.stSize.u32Width == stOsdInitParam.stSize.u32Width
            && pstCld->stCanvasInfo.stSize.u32Height == stOsdInitParam.stSize.u32Height)
        {
            pstCanvasLhd->bNeedSync = TRUE;
            if (CAM_OS_LIST_IS_LAST(&pstCld->canvasList, &pstCanvasLhd->canvasList))
            {
                CAM_OS_LIST_DEL(&pstCld->canvasList);
                CAM_OS_LIST_ADD(&pstCld->canvasList, &pstCanvasLhd->canvasList);
                pstCanvasLhd->bNeedSync = FALSE;
            }
            pstCanvasLhd->pstUserCanvasData = pstCld;
            CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
            *ppstCanvasListData = pstCld;
            return MI_SUCCESS;
        }
        pstCld->bNeedDel = TRUE;
        if (pstCld->u16SwUsingCnt == 0)
        {
            _MI_RGN_DRV_DelCanvas(pstCld);
            pstCanvasLhd->u16CanvasCnt--;
        }
    }
    if (_MI_RGN_DRV_AllocCanvas(&stOsdInitParam, pu8BufName, &pstCld) != MI_SUCCESS)
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_ERR_RGN_NOBUF;
    }
    pstCanvasLhd->bNeedSync = TRUE;
    pstCanvasLhd->pstUserCanvasData = pstCld;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
    *ppstCanvasListData = pstCld;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DiscardUserCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    MI_RGN_BUG_ON(2252, !pstCanvasLhd);

    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (!pstCanvasLhd->pstUserCanvasData)
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
    if (CAM_OS_LIST_EMPTY(&pstCanvasLhd->pstUserCanvasData->canvasList))
    {
        _MI_RGN_DRV_MisysBufDel(&pstCanvasLhd->pstUserCanvasData->stCanvasInfo);
        mi_rgn_MemFreeCnt((MI_VIRT)pstCanvasLhd->pstUserCanvasData, TRUE);
        CamOsMemRelease(pstCanvasLhd->pstUserCanvasData);
    }
    pstCanvasLhd->pstUserCanvasData = NULL;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_SyncCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    mi_rgn_CanvasListData_t *pstOldCld = NULL;
    mi_rgn_CanvasListData_t *pstNewCld = NULL;
    MI_RGN_Point_t stPoint = {0, 0};

    MI_RGN_BUG_ON(2275, !pstCanvasLhd);

    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    pstNewCld = pstCanvasLhd->pstUserCanvasData;
    if (!pstNewCld)
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
    if (!pstCanvasLhd->bNeedSync)
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_SUCCESS;
    }
    if (CAM_OS_LIST_EMPTY(&pstCanvasLhd->canvasList))
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_SUCCESS;
    }
    pstOldCld = CAM_OS_LIST_LAST_ENTRY(&pstCanvasLhd->canvasList, mi_rgn_CanvasListData_t, canvasList);
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
    if (pstNewCld != pstOldCld)
    {
        _MI_RGN_DRV_BlitBuffer(&pstNewCld->stCanvasInfo, &pstOldCld->stCanvasInfo, &stPoint);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_UpdateCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    MI_RGN_BUG_ON(2306, !pstCanvasLhd);

    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (!pstCanvasLhd->pstUserCanvasData)
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
    if (!CAM_OS_LIST_IS_LAST(&pstCanvasLhd->pstUserCanvasData->canvasList, &pstCanvasLhd->canvasList))
    {
        if (CAM_OS_LIST_EMPTY(&pstCanvasLhd->pstUserCanvasData->canvasList))
        {
            pstCanvasLhd->u16CanvasCnt++;
        }
        else
        {
            CAM_OS_LIST_DEL(&pstCanvasLhd->pstUserCanvasData->canvasList);
        }
        CAM_OS_LIST_ADD_TAIL(&pstCanvasLhd->pstUserCanvasData->canvasList, &pstCanvasLhd->canvasList);
    }
    pstCanvasLhd->pstUserCanvasData = NULL;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_DelCanvasToLimit(mi_rgn_CanvasListHeadData_t *pstCanvasLhd, MI_U16 u16LimitNum)
{
    mi_rgn_CanvasListData_t *pos = NULL, *posN = NULL;
    MI_U16 u16CanvasCnt = pstCanvasLhd->u16CanvasCnt;

    if (pstCanvasLhd->pstUserCanvasData && CAM_OS_LIST_EMPTY(&pstCanvasLhd->pstUserCanvasData->canvasList))
    {
        u16CanvasCnt++;
    }
    if (u16CanvasCnt <= u16LimitNum)
    {
        return MI_SUCCESS;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstCanvasLhd->canvasList, canvasList)
    {
        if (pos->u16SwUsingCnt == 0 && pos != pstCanvasLhd->pstUserCanvasData)
        {
            _MI_RGN_DRV_DelCanvas(pos);
            pstCanvasLhd->u16CanvasCnt--;
        }
        else
        {
            pos->bNeedDel = TRUE;
        }
        u16CanvasCnt--;
        if (u16CanvasCnt == u16LimitNum)
        {
            break;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_IncGwinRef(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    pstCanvasLhd->u16GwInRefCnt++;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_DecGwinRef(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    pstCanvasLhd->u16GwInRefCnt--;
    if (pstCanvasLhd->u16GwInRefCnt == 0)
    {
        _MI_RGN_DRV_DelCanvasToLimit(pstCanvasLhd, 1);
    }
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_LimitCanvasNum(mi_rgn_CanvasListHeadData_t *pstCanvasLhd, MI_U16 u16LimitNum)
{
    if (u16LimitNum == 0)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    _MI_RGN_DRV_DelCanvasToLimit(pstCanvasLhd, u16LimitNum);
    pstCanvasLhd->u16MaxCanvasNum = u16LimitNum;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_DestroyUnusedCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (pstCanvasLhd->pstUserCanvasData && CAM_OS_LIST_EMPTY(&pstCanvasLhd->pstUserCanvasData->canvasList))
    {
        _MI_RGN_DRV_MisysBufDel(&pstCanvasLhd->pstUserCanvasData->stCanvasInfo);
        mi_rgn_MemFreeCnt((MI_VIRT)pstCanvasLhd->pstUserCanvasData, TRUE);
        CamOsMemRelease(pstCanvasLhd->pstUserCanvasData);
    }
    pstCanvasLhd->pstUserCanvasData = NULL;
    _MI_RGN_DRV_DelCanvasToLimit(pstCanvasLhd, 0);
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_PreviewCanvas(mi_rgn_CanvasListHeadData_t *pstCanvasLhd, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;

    MI_RGN_BUG_ON(2409, !pstCanvasLhd);

    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (CAM_OS_LIST_EMPTY(&pstCanvasLhd->canvasList))
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
    pstCanvasLd = CAM_OS_LIST_LAST_ENTRY(&pstCanvasLhd->canvasList, mi_rgn_CanvasListData_t, canvasList);
    *pstCanvasInfo = pstCanvasLd->stCanvasInfo;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_EnqueueRefCanvas(MI_RGN_DRV_CanvasChnPortData_t *pstCanvasChnPortData, mi_rgn_PathContext_t *pstCtx,
                                                  MI_RGN_DRV_CanvasToRefCntListData_t **ppstCvsToRefLd)
{
    MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd = NULL;

    MI_RGN_BUG_ON(2429, !pstCanvasChnPortData);

    if (CAM_OS_LIST_EMPTY(&pstCanvasChnPortData->canvasToRefCntFreeList))
    {
        return MI_ERR_RGN_BUF_EMPTY;
    }
    pstCvsToRefLd = CAM_OS_LIST_FIRST_ENTRY(&pstCanvasChnPortData->canvasToRefCntFreeList, MI_RGN_DRV_CanvasToRefCntListData_t,
                                            canvasToRefCntList);
    MI_RGN_BUG_ON(2439, !pstCvsToRefLd);
    pstCvsToRefLd->pTask = pstCtx->pTask;
    CAM_OS_LIST_DEL(&pstCvsToRefLd->canvasToRefCntList);
    memset(pstCvsToRefLd->astCvs, 0, sizeof(pstCvsToRefLd->astCvs));
    CAM_OS_LIST_ADD_TAIL(&pstCvsToRefLd->canvasToRefCntList, &pstCanvasChnPortData->canvasToRefCntBusyList);
    *ppstCvsToRefLd = pstCvsToRefLd;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DesUsingCnt(MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd, MI_U8 u8FbIdx)
{
    mi_rgn_CanvasListHeadData_t *pstCanvasLhd = NULL;
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;

    pstCanvasLd = pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListData;
    if (!pstCanvasLd)
    {
        return MI_SUCCESS;
    }
    pstCanvasLhd = pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListHead;
    if (!pstCanvasLhd)
    {
        return MI_SUCCESS;
    }
    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (pstCanvasLd->u16HwUsingCnt)
    {
        pstCanvasLd->u16HwUsingCnt--;
    }
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DequeueRefCanvas(MI_RGN_DRV_CanvasChnPortData_t *pstCanvasChnPortData, mi_rgn_PathContext_t *pstCtx,
                                                  MI_RGN_DRV_CanvasToRefCntListData_t **ppstCvsToRefLd)
{
    MI_U8 i = 0;
    MI_RGN_DRV_CanvasToRefCntListData_t *pos = NULL;
    MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstCanvasChnPortData->canvasToRefCntBusyList, canvasToRefCntList)
    {
        if (pos->pTask == pstCtx->pTask)
        {
            pstCvsToRefLd = pos;
            break;
        }
    }
    if (!pstCvsToRefLd)
    {
        return MI_ERR_RGN_BUF_EMPTY;
    }
    CAM_OS_LIST_DEL(&pstCvsToRefLd->canvasToRefCntList);
    CAM_OS_LIST_ADD_TAIL(&pstCvsToRefLd->canvasToRefCntList, &pstCanvasChnPortData->canvasToRefCntPendingList);
    pstCanvasChnPortData->u8PendingCnt++;
    for (i = 0; i < MI_RGN_MAX_GWIN_NUM; i++)
    {
        _MI_RGN_DRV_DesUsingCnt(pstCvsToRefLd, i);
    }
    if (pstCanvasChnPortData->u8PendingCnt <= pstCanvasChnPortData->u8PendingThreshold + pstCtx->u8TaskDepth)
    {
        return MI_ERR_RGN_BUF_EMPTY;
    }
    pstCvsToRefLd = CAM_OS_LIST_FIRST_ENTRY(&pstCanvasChnPortData->canvasToRefCntPendingList, MI_RGN_DRV_CanvasToRefCntListData_t,
                                            canvasToRefCntList);
    MI_RGN_BUG_ON(2514, !pstCvsToRefLd);
    CAM_OS_LIST_DEL(&pstCvsToRefLd->canvasToRefCntList);
    CAM_OS_LIST_ADD_TAIL(&pstCvsToRefLd->canvasToRefCntList, &pstCanvasChnPortData->canvasToRefCntFreeList);
    pstCanvasChnPortData->u8PendingCnt--;
    *ppstCvsToRefLd = pstCvsToRefLd;

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_HoldOnCanvas(MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd, MI_U8 u8FbIdx,
                                       mi_rgn_CanvasListHeadData_t *pstCanvasLhd, mi_rgn_CanvasListData_t **ppstCanvasListData)
{
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;

    MI_RGN_BUG_ON(2527, !pstCvsToRefLd);
    MI_RGN_BUG_ON(2528, !pstCanvasLhd);

    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    if (CAM_OS_LIST_EMPTY(&pstCanvasLhd->canvasList))
    {
        CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
        *ppstCanvasListData = NULL;
        return MI_SUCCESS;
    }
    pstCanvasLd = CAM_OS_LIST_LAST_ENTRY(&pstCanvasLhd->canvasList, mi_rgn_CanvasListData_t, canvasList);
    MI_RGN_BUG_ON(2540, !pstCanvasLd);
    pstCanvasLd->u16HwUsingCnt++;
    pstCanvasLd->u16SwUsingCnt++;
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
    pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListData = pstCanvasLd;
    pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListHead =
        _MI_RGN_DRV_MoveCanvasListHead(pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListHead, pstCanvasLhd);
    *ppstCanvasListData = pstCanvasLd;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_GiveUpCanvas(MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd, MI_U8 u8FbIdx)
{
    mi_rgn_CanvasListHeadData_t *pstCanvasLhd = NULL;
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;

    pstCanvasLd = pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListData;
    if (!pstCanvasLd)
    {
        return MI_SUCCESS;
    }
    pstCanvasLhd = pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListHead;
    if (!pstCanvasLhd)
    {
        return MI_SUCCESS;
    }
    CamOsTsemDown(&pstCanvasLhd->stCanvasListSem);
    pstCanvasLd->u16SwUsingCnt--;
    if (pstCanvasLd->u16SwUsingCnt == 0 && pstCanvasLd->bNeedDel)
    {
        _MI_RGN_DRV_DelCanvas(pstCanvasLd);
        pstCanvasLhd->u16CanvasCnt--;
    }
    CamOsTsemUp(&pstCanvasLhd->stCanvasListSem);
    pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListData = NULL;
    pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListHead =
        _MI_RGN_DRV_MoveCanvasListHead(pstCvsToRefLd->astCvs[u8FbIdx].pstCanvasListHead, NULL);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DoDrawWork(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData,
                                            MI_RGN_DRV_BufferDrawWorkData_t *pstBufDrawWork)
{
    MI_RGN_DRV_BufferOptData_t *pos = NULL, *posN = NULL;
    MI_U8 i = 0;

    if (pstChPortHeadData && pstChPortHeadData != pstBufDrawWork->pstHeadData)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufDrawWork->bufOptList, bufOptList)
    {
        switch (pos->eOptType)
        {
            case E_MI_RGN_BUF_OPTTYPE_INIT:
                _MI_RGN_DRV_InitBuf(&pos->stInitOpt.stBuffer);
                break;
            case E_MI_RGN_BUF_OPTTYPE_FILL:
                _MI_RGN_DRV_BufFill(&pos->stFillOpt.stCanvasInfoTo, &pos->stFillOpt.stRectSize, &pos->stFillOpt.stRectPos,
                                    pos->stFillOpt.u32ColorVal);
                break;
            case E_MI_RGN_BUF_OPTTYPE_BLIT:
                _MI_RGN_DRV_BlitBuffer(&pos->stBlitOpt.stCanvasInfoTo, &pos->stBlitOpt.stCanvasInfoFrom, &pos->stBlitOpt.stPoint);
                break;
            default:
                MI_RGN_BUG(2621);
                break;
        }
        CAM_OS_LIST_DEL(&pos->bufOptList);
        mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
        CamOsMemRelease(pos);
    }
    CamOsRtMutexLock(&pstBufDrawWork->pstHeadData->gstBlankinglock);
    for (i = 0; i < pstBufDrawWork->pstHeadData->u8GopHwGwinCnt; i++)
    {
        _MI_RGN_DRV_UpdateCanvas(pstBufDrawWork->pstHeadData->pastChnPortSwGwinInfo[i].pstCvsLhd);
    }
    MI_RGN_STATE_TO_SW(2631, pstBufDrawWork->pstHeadData);
    CamOsRtMutexUnlock(&pstBufDrawWork->pstHeadData->gstBlankinglock);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_EnqueueBufInitOpt(MI_RGN_CanvasInfo_t *pstCanvasInfo, struct CamOsListHead_t *pbufOptListHead)
{
    MI_RGN_DRV_BufferOptData_t *pstbufOptData = NULL;

    MI_RGN_BUG_ON(2640, !pstCanvasInfo);
    MI_RGN_BUG_ON(2641, !pbufOptListHead);

    pstbufOptData = (MI_RGN_DRV_BufferOptData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_BufferOptData_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstbufOptData, sizeof(MI_RGN_DRV_BufferOptData_t), TRUE);
    MI_RGN_BUG_ON(2644, !pstbufOptData);
    pstbufOptData->eOptType = E_MI_RGN_BUF_OPTTYPE_INIT;
    memcpy(&pstbufOptData->stInitOpt.stBuffer, pstCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
    CAM_OS_LIST_ADD_TAIL(&pstbufOptData->bufOptList, pbufOptListHead);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_EnqueueBufBlitOpt(MI_RGN_CanvasInfo_t *pstCanvasInfoTo, MI_RGN_CanvasInfo_t *pstCanvasInfoFrom,
                                                   MI_RGN_Point_t *pstPos, struct CamOsListHead_t *pbufOptListHead)
{
    MI_RGN_DRV_BufferOptData_t *pstbufOptData = NULL;

    MI_RGN_BUG_ON(2660, !pstCanvasInfoTo);
    MI_RGN_BUG_ON(2661, !pstCanvasInfoFrom);
    MI_RGN_BUG_ON(2662, !pstPos);
    MI_RGN_BUG_ON(2663, !pbufOptListHead);

    pstbufOptData = (MI_RGN_DRV_BufferOptData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_BufferOptData_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstbufOptData, sizeof(MI_RGN_DRV_BufferOptData_t), TRUE);
    MI_RGN_BUG_ON(2666, !pstbufOptData);
    pstbufOptData->eOptType = E_MI_RGN_BUF_OPTTYPE_BLIT;
    memcpy(&pstbufOptData->stBlitOpt.stCanvasInfoTo, pstCanvasInfoTo, sizeof(MI_RGN_CanvasInfo_t));
    memcpy(&pstbufOptData->stBlitOpt.stCanvasInfoFrom, pstCanvasInfoFrom, sizeof(MI_RGN_CanvasInfo_t));
    memcpy(&pstbufOptData->stBlitOpt.stPoint, pstPos, sizeof(MI_RGN_Point_t));
    CAM_OS_LIST_ADD_TAIL(&pstbufOptData->bufOptList, pbufOptListHead);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_CreateDrawWork(MI_RGN_DRV_BufDrawWork_t **ppstbufDrawWork)
{
    MI_RGN_DRV_BufDrawWork_t *pstBufDrawWork = NULL;

    pstBufDrawWork = (MI_RGN_DRV_BufDrawWork_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_BufDrawWork_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstBufDrawWork, sizeof(MI_RGN_DRV_BufDrawWork_t), TRUE);
    MI_RGN_BUG_ON(2711, !pstBufDrawWork);
    memset(pstBufDrawWork, 0, sizeof(MI_RGN_DRV_BufDrawWork_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufDrawWork->stDrawWorkData.bufOptList);
    *ppstbufDrawWork = pstBufDrawWork;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DiscardDrawWork(MI_RGN_DRV_BufDrawWork_t *pstBufDrawWork)
{
    MI_RGN_DRV_BufferOptData_t *pos = NULL, *posN = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufDrawWork->stDrawWorkData.bufOptList, bufOptList)
    {
        CAM_OS_LIST_DEL(&pos->bufOptList);
        mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
        CamOsMemRelease(pos);
    }
    mi_rgn_MemFreeCnt((MI_VIRT)pstBufDrawWork, TRUE);
    CamOsMemRelease(pstBufDrawWork);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_EnqueueDrawWork(MI_RGN_DRV_BufDrawWork_t *pstbufDrawWork, MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData)
{
    pstbufDrawWork->stDrawWorkData.pstHeadData = pstChPortHeadData;
    CamOsRtMutexLock(&g_bufWorkQSem);
    CAM_OS_LIST_ADD_TAIL(&pstbufDrawWork->bufDrawWorkList, &g_bufWorkQ);
    CamOsRtMutexUnlock(&g_bufWorkQSem);
    MI_RGN_STATE_TO_DRAW_WORK(2743, pstChPortHeadData);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_QueueWork(void)
{
    CamOsRtMutexLock(&g_bufWorkQSem);
    if (!CAM_OS_LIST_EMPTY(&g_bufWorkQ))
    {
        CamOsConditionWakeUpAll(&g_bufWorkQCond);
    }
    CamOsRtMutexUnlock(&g_bufWorkQSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_FlushWork(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_DRV_BufDrawWork_t *pos = NULL, *posN = NULL;
    struct CamOsListHead_t tmpBufWorkList;
    struct CamOsListHead_t tmpBufWorkListUndo;

    CamOsTsemDown(&g_bufDoWorkSem);
    CamOsRtMutexLock(&g_bufWorkQSem);
    CAM_OS_INIT_LIST_HEAD(&tmpBufWorkListUndo);
    CAM_OS_LIST_ADD_TAIL(&tmpBufWorkList, &g_bufWorkQ);
    CAM_OS_LIST_DEL(&g_bufWorkQ);
    CAM_OS_INIT_LIST_HEAD(&g_bufWorkQ);
    CamOsRtMutexUnlock(&g_bufWorkQSem);
    do
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &tmpBufWorkList, bufDrawWorkList)
        {
            CAM_OS_LIST_DEL(&pos->bufDrawWorkList);
            if (_MI_RGN_DRV_DoDrawWork(pstChPortHeadData, &pos->stDrawWorkData) != MI_SUCCESS)
            {
                CAM_OS_LIST_ADD_TAIL(&pos->bufDrawWorkList, &tmpBufWorkListUndo);
                continue;
            }
            mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
            CamOsMemRelease(pos);
        }
        CamOsRtMutexLock(&g_bufWorkQSem);
        CAM_OS_LIST_ADD_TAIL(&tmpBufWorkList, &g_bufWorkQ);
        CAM_OS_LIST_DEL(&g_bufWorkQ);
        CAM_OS_INIT_LIST_HEAD(&g_bufWorkQ);
        CamOsRtMutexUnlock(&g_bufWorkQSem);
    } while (!CAM_OS_LIST_EMPTY(&tmpBufWorkList));
    CamOsRtMutexLock(&g_bufWorkQSem);
    CAM_OS_LIST_ADD_TAIL(&tmpBufWorkList, &g_bufWorkQ);
    CAM_OS_LIST_DEL(&g_bufWorkQ);
    CAM_OS_LIST_ADD_TAIL(&g_bufWorkQ, &tmpBufWorkListUndo);
    CAM_OS_LIST_DEL(&tmpBufWorkListUndo);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &tmpBufWorkList, bufDrawWorkList)
    {
        CAM_OS_LIST_DEL(&pos->bufDrawWorkList);
        CAM_OS_LIST_ADD_TAIL(&pos->bufDrawWorkList, &g_bufWorkQ);
    }
    CamOsRtMutexUnlock(&g_bufWorkQSem);
    CamOsTsemUp(&g_bufDoWorkSem);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_RewindFrontBufferInfo(MI_RGN_DRV_ChPorHeadData_t *pstHeadData,
                                                       MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd)
{
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;
    MI_RGN_DRV_CanvasToRefCntListData_t *pstLastCvsRefLd = NULL;
    MI_U8 u8FbIdx = 0;
    MI_U8 u8RefIdx = 0;

    if (pstCvsToRefLd->canvasToRefCntList.pPrev != &pstHeadData->stCanvasChnPortData.canvasToRefCntBusyList)
    {
        pstLastCvsRefLd =
            CAM_OS_LIST_ENTRY(pstCvsToRefLd->canvasToRefCntList.pPrev, MI_RGN_DRV_CanvasToRefCntListData_t, canvasToRefCntList);
    }
    else if (!CAM_OS_LIST_EMPTY(&pstHeadData->stCanvasChnPortData.canvasToRefCntPendingList))
    {
        pstLastCvsRefLd = CAM_OS_LIST_LAST_ENTRY(&pstHeadData->stCanvasChnPortData.canvasToRefCntPendingList,
                                                 MI_RGN_DRV_CanvasToRefCntListData_t, canvasToRefCntList);
    }
    else
    {
        return MI_SUCCESS;
    }
    while (u8FbIdx < pstHeadData->u8GopHwGwinCnt && u8RefIdx < pstHeadData->u8GopHwGwinCnt)
    {
        if (pstHeadData->pastChnPortGwinInfo[u8FbIdx].stFrontBufferInfo.bBufSetbyFb)
        {
            u8FbIdx++;
            continue;
        }
        if (pstLastCvsRefLd->astCvs[u8RefIdx].pstCanvasListHead)
        {
            _MI_RGN_DRV_HoldOnCanvas(pstCvsToRefLd, u8RefIdx, pstLastCvsRefLd->astCvs[u8RefIdx].pstCanvasListHead, &pstCanvasLd);
            if (pstCanvasLd)
            {
                pstHeadData->pastChnPortGwinInfo[u8FbIdx].stFrontBufferInfo.stFront = pstCanvasLd->stCanvasInfo;
                pstHeadData->stCanvasChnPortData.u8PendingThreshold = 1;
            }
            u8FbIdx++;
        }
        u8RefIdx++;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_UpdateFrontBufferInfo(MI_RGN_DRV_ChPorHeadData_t *pstHeadData,
                                                MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd)
{
    struct CamOsListHead_t stSortListHead;
    struct MI_RGN_FbSort_s stFbSort[MI_RGN_MAX_GWIN_NUM];
    struct MI_RGN_FbSort_s *pstFbSortPos = NULL;
    MI_BOOL abSwGwinHolded[MI_RGN_MAX_GWIN_NUM];
    MI_RGN_DRV_ChPortListData_t *pstChnPortLd = NULL;
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;
    MI_S8 i = 0;

    memset(stFbSort, 0, sizeof(stFbSort));
    memset(abSwGwinHolded, 0, sizeof(abSwGwinHolded));
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, &pstHeadData->chPortAttachedOverlayList, chPortList)
    {
        if (pstHeadData->u16FbUseCnt + i >= pstHeadData->u8GopHwGwinCnt)
        {
            break;
        }
        pstCanvasLd = NULL;
        if (!pstChnPortLd->pstSwGwin)
        {
            stFbSort[i].stFbInfo.bShow = pstChnPortLd->stAttachedChnPortPara.bShow;
            stFbSort[i].stFbInfo.stOsdAlphaAttr = pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr;
            stFbSort[i].stFbInfo.stPoint = pstChnPortLd->stAttachedChnPortPara.stPoint;
            stFbSort[i].u32Layer = pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer;
            stFbSort[i].u8MultiListCnt = 0;
            stFbSort[i].u8OsdCnt = 1;
            stFbSort[i].pstCanvasLhd = pstChnPortLd->pstCanvasLhd;
            i++;
        }
        else if (!abSwGwinHolded[pstChnPortLd->pstSwGwin - pstHeadData->pastChnPortSwGwinInfo])
        {
            stFbSort[i].stFbInfo.bShow = pstChnPortLd->pstSwGwin->bShow;
            stFbSort[i].stFbInfo.stOsdAlphaAttr = pstChnPortLd->pstSwGwin->stOsdAlphaAttr;
            stFbSort[i].stFbInfo.stPoint = pstChnPortLd->pstSwGwin->stPoint;
            stFbSort[i].u32Layer = 0;
            stFbSort[i].u8MultiListCnt = pstChnPortLd->pstSwGwin->pstCvsLhd->u16CanvasCnt;
            stFbSort[i].u8OsdCnt = pstChnPortLd->pstSwGwin->u8OsdCnt;
            stFbSort[i].pstCanvasLhd = pstChnPortLd->pstSwGwin->pstCvsLhd;
            abSwGwinHolded[pstChnPortLd->pstSwGwin - pstHeadData->pastChnPortSwGwinInfo] = TRUE;
            i++;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&stSortListHead);
    for (i--; i >= 0; i--)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstFbSortPos, &stSortListHead, stList)
        {
            if (pstFbSortPos->u32Layer <= stFbSort[i].u32Layer)
            {
                break;
            }
        }
        CAM_OS_LIST_ADD_TAIL(&stFbSort[i].stList, &pstFbSortPos->stList);
    }
    i = 0;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFbSortPos, &stSortListHead, stList)
    {
        while (i < pstHeadData->u8GopHwGwinCnt && pstHeadData->pastChnPortGwinInfo[i].stFrontBufferInfo.bBufSetbyFb)
        {
            i++;
        }
        if (i >= pstHeadData->u8GopHwGwinCnt)
        {
            break;
        }
        _MI_RGN_DRV_HoldOnCanvas(pstCvsToRefLd, i, pstFbSortPos->pstCanvasLhd, &pstCanvasLd);
        if (pstCanvasLd)
        {
            pstFbSortPos->stFbInfo.stFront = pstCanvasLd->stCanvasInfo;
            pstHeadData->pastChnPortGwinInfo[i].stFrontBufferInfo = pstFbSortPos->stFbInfo;
            pstHeadData->pastChnPortGwinInfo[i].u8UpdateMultiListCnt = pstFbSortPos->u8MultiListCnt;
            pstHeadData->pastChnPortGwinInfo[i].u8UpdateOsdCnt = pstFbSortPos->u8OsdCnt;
            pstHeadData->stCanvasChnPortData.u8PendingThreshold = 1;
            i++;
        }
    }
    for (; i < pstHeadData->u8GopHwGwinCnt; i++)
    {
        if (!pstHeadData->pastChnPortGwinInfo[i].stFrontBufferInfo.bBufSetbyFb)
        {
            memset(&pstHeadData->pastChnPortGwinInfo[i].stFrontBufferInfo, 0, sizeof(MI_RGN_DRV_FrontBufferInfo_t));
        }
        pstHeadData->pastChnPortGwinInfo[i].u8UpdateMultiListCnt = 0;
        pstHeadData->pastChnPortGwinInfo[i].u8UpdateOsdCnt = 0;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_TryUpdateFrontBufferInfo(MI_RGN_DRV_ChPorHeadData_t *pstHeadData, mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd = NULL;

    if (_MI_RGN_DRV_EnqueueRefCanvas(&pstHeadData->stCanvasChnPortData, pstCtx, &pstCvsToRefLd) != MI_SUCCESS)
    {
        DBG_WRN(2967, "Canvas Ref FIFO FULL !!!\n");
        pstHeadData->u32RefCvsOutCnt++;
        return MI_ERR_RGN_BUF_EMPTY;
    }
    pstHeadData->stCanvasChnPortData.u8PendingThreshold = 0;
    if (pstHeadData->eChnPortState & (E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK))
    {
        _MI_RGN_DRV_RewindFrontBufferInfo(pstHeadData, pstCvsToRefLd);
    }
    else
    {
        _MI_RGN_DRV_UpdateFrontBufferInfo(pstHeadData, pstCvsToRefLd);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_CalculatePosDistance(MI_U32 u32XposLt, MI_U32 u32YposLt, MI_U32 u32Width, MI_U32 u32Height,
                                                      MI_RGN_DRV_FrontBufferDesc_t *pstFrontBufDesc, MI_U32 *pu32Distance)
{
    MI_RGN_DRV_ChnPortListDataDesc_t *pos = NULL;
    MI_U32 u32Distance = 0;
    MI_U32 u32DistanceRet = 0xFFFFFFFF;
    MI_U32 u32DisW = 0, u32DisH = 0;

    MI_RGN_PTR_CHECK(2999, pstFrontBufDesc, MI_RGN_BUG(2999));
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFrontBufDesc->chPortListDataDesc, chPortListDataDesc)
    {
        u32DisW = MI_RGN_ABS_DIFF(u32XposLt + u32Width / 2, pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32X
                                                                + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width / 2);
        u32DisH = MI_RGN_ABS_DIFF(u32YposLt + u32Height / 2, pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32Y
                                                                 + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height / 2);
        u32Distance = u32DisW * u32DisW + u32DisH * u32DisH;
        if (u32DistanceRet >= u32Distance)
        {
            u32DistanceRet = u32Distance;
        }
    }
    *pu32Distance = u32DistanceRet;

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_CalculateFrontBufferSize(MI_RGN_DRV_FrontBufferDesc_t *pstFbDesc)
{
    MI_RGN_DRV_ChnPortListDataDesc_t *pos = NULL;
    MI_BOOL bCheck = FALSE;
    MI_U32 u32MaxWidth = 0, u32MaxHeight = 0;
    MI_RGN_Point_t stPos;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_PixelFormat_e eFormat = E_MI_RGN_PIXEL_FORMAT_ARGB1555;
    MhalRgnGopPixelFormat_e eMhalFormat = E_MHAL_GOP_PIXEL_FORMAT_MAX;
    MhalRgnChipCapConfig_t stMhalChipCapCfg;
    MI_BOOL bShow = FALSE;

    MI_RGN_PTR_CHECK(3034, pstFbDesc, MI_RGN_BUG(3034));
    if (CAM_OS_LIST_EMPTY(&pstFbDesc->chPortListDataDesc))
    {
        return MI_SUCCESS;
    }
    memset(&stPos, 0, sizeof(MI_RGN_Point_t));
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFbDesc->chPortListDataDesc, chPortListDataDesc)
    {
        if (!bCheck)
        {
            u32MaxWidth = pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32X
                          + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width;
            u32MaxHeight = pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32Y
                           + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height;
            stPos = pos->pstChnPortLd->stAttachedChnPortPara.stPoint;
            eFormat = pos->pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt;
            stOsdAlphaAttr = pos->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr;
            bCheck = TRUE;
        }
        else
        {
            if (eFormat != pos->pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt)
            {
                DBG_ERR(3060, "Only support one format!\n");
                return MI_ERR_RGN_NOT_SUPPORT;
            }
            u32MaxWidth = MI_RGN_MAX(u32MaxWidth, pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32X
                                                      + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width);
            u32MaxHeight = MI_RGN_MAX(u32MaxHeight, pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32Y
                                                        + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height);
            stPos.u32X = MI_RGN_MIN(stPos.u32X, pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32X);
            stPos.u32Y = MI_RGN_MIN(stPos.u32Y, pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32Y);
        }
        bShow |= pos->pstChnPortLd->stAttachedChnPortPara.bShow;
    }
    u32MaxHeight = MI_RGN_MIN(u32MaxHeight, MI_RGN_OSD_MAX_HEIGHT);
    u32MaxWidth = MI_RGN_MIN(u32MaxWidth, MI_RGN_OSD_MAX_WIDTH);
    MI_RGN_PIXFMT_MI2MHAL(eFormat, eMhalFormat);
    MI_RGN_BUG_ON(3077, eMhalFormat == E_MHAL_GOP_PIXEL_FORMAT_MAX);
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_XPOS_ALIGNMENT;
    stMhalChipCapCfg.u32InData = eMhalFormat;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstFbDesc->stPoint.u32X = MI_RGN_ALIGN_POW2(stPos.u32X, stMhalChipCapCfg.u32OutData);
    pstFbDesc->stPoint.u32Y = stPos.u32Y;
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_WIDTH_ALIGNMENT;
    stMhalChipCapCfg.u32InData = eMhalFormat;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstFbDesc->stOsdInitParam.stSize.u32Width =
        MI_RGN_ALIGN_UP(u32MaxWidth - pstFbDesc->stPoint.u32X + (stPos.u32X - pstFbDesc->stPoint.u32X), stMhalChipCapCfg.u32OutData);
    pstFbDesc->stOsdInitParam.stSize.u32Height = u32MaxHeight - stPos.u32Y;
    pstFbDesc->stOsdInitParam.ePixelFmt = eFormat;
    pstFbDesc->stOsdAlphaAttr = stOsdAlphaAttr;
    pstFbDesc->bShow = bShow;

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_CalFrontBuffer(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, MI_RGN_DRV_ChPortListData_t *pstChPortListData,
                                         MI_RGN_DRV_FrontBufferDesc_t *astFbDescOut)
{
    MI_RGN_DRV_ChnPortListDataDesc_t *posTarget = NULL, *posSource = NULL, *posN = NULL;
    MI_BOOL bXposOverLap = FALSE, bYposOverLap = FALSE;
    MI_U8 i = 0;
    MI_RGN_DRV_FrontBufferDesc_t *pstSource = NULL, *pstCurr = NULL, *pstTarget = NULL;
    MI_RGN_DRV_ChnPortListDataDesc_t *pChnPortListDataDesc = NULL;
    MI_U32 u32CurDistance = 0;
    MI_U32 u32Distance = 0xFFFFFFFF;

    DBG_ENTER(3113);
    MI_RGN_PTR_CHECK(3115, pstChPortHeadData, MI_RGN_BUG(3115));
    MI_RGN_PTR_CHECK(3116, pstChPortListData, MI_RGN_BUG(3116));

    for (i = 0; i + pstChPortHeadData->u16FbUseCnt < pstChPortHeadData->u8GopHwGwinCnt; i++)
    {
        if (CAM_OS_LIST_EMPTY(&astFbDescOut[i].chPortListDataDesc))
        {
            pstCurr = &astFbDescOut[i];
            break;
        }
        _MI_RGN_DRV_CalculatePosDistance(pstChPortListData->stAttachedChnPortPara.stPoint.u32X,
                                         pstChPortListData->stAttachedChnPortPara.stPoint.u32Y,
                                         pstChPortListData->stRgnAttr.stOsdInitParam.stSize.u32Width,
                                         pstChPortListData->stRgnAttr.stOsdInitParam.stSize.u32Height, &astFbDescOut[i], &u32CurDistance);
        if (u32CurDistance < u32Distance)
        {
            u32Distance = u32CurDistance;
            pstCurr = &astFbDescOut[i];
        }
    }
    if (!pstCurr)
    {
        return MI_ERR_RGN_NOBUF;
    }
    pChnPortListDataDesc = (MI_RGN_DRV_ChnPortListDataDesc_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_ChnPortListDataDesc_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pChnPortListDataDesc, sizeof(MI_RGN_DRV_ChnPortListDataDesc_t), TRUE);
    MI_RGN_BUG_ON(3146, !pChnPortListDataDesc);
    memset(pChnPortListDataDesc, 0, sizeof(MI_RGN_DRV_ChnPortListDataDesc_t));
    pChnPortListDataDesc->pstChnPortLd = pstChPortListData;
    CAM_OS_LIST_FOR_EACH_ENTRY(posTarget, &pstCurr->chPortListDataDesc, chPortListDataDesc)
    {
        if (pstChPortListData->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                < posTarget->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
            || (pstChPortListData->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                    == posTarget->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                && pstChPortListData->u8Id < posTarget->pstChnPortLd->u8Id))
        {
            break;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&pChnPortListDataDesc->chPortListDataDesc, &posTarget->chPortListDataDesc);
    pstCurr->u8OsdCnt++;
    _MI_RGN_DRV_CalculateFrontBufferSize(pstCurr);

RETRY:
    for (i = 0; i < pstChPortHeadData->u8GopHwGwinCnt; i++)
    {
        if (pstCurr == &astFbDescOut[i] || CAM_OS_LIST_EMPTY(&astFbDescOut[i].chPortListDataDesc))
        {
            continue;
        }
        bXposOverLap = !(pstCurr->stPoint.u32X + pstCurr->stOsdInitParam.stSize.u32Width - 1 < astFbDescOut[i].stPoint.u32X
                         || astFbDescOut[i].stPoint.u32X + astFbDescOut[i].stOsdInitParam.stSize.u32Width - 1 < pstCurr->stPoint.u32X);
        bYposOverLap = !(pstCurr->stPoint.u32Y + pstCurr->stOsdInitParam.stSize.u32Height - 1 < astFbDescOut[i].stPoint.u32Y
                         || astFbDescOut[i].stPoint.u32Y + astFbDescOut[i].stOsdInitParam.stSize.u32Height - 1 < pstCurr->stPoint.u32Y);
        if (bXposOverLap && bYposOverLap)
        {
            pstSource = MI_RGN_MAX(pstCurr, &astFbDescOut[i]);
            pstTarget = MI_RGN_MIN(pstCurr, &astFbDescOut[i]);
            posTarget = CAM_OS_LIST_FIRST_ENTRY(&pstTarget->chPortListDataDesc, MI_RGN_DRV_ChnPortListDataDesc_t, chPortListDataDesc);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(posSource, posN, &pstSource->chPortListDataDesc, chPortListDataDesc)
            {
                for (; &posTarget->chPortListDataDesc != &pstTarget->chPortListDataDesc;
                     posTarget = CAM_OS_LIST_NEXT_ENTRY(posTarget, chPortListDataDesc))
                {
                    if (posSource->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                            < posTarget->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                        || (posSource->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                                == posTarget->pstChnPortLd->stAttachedChnPortPara.unPara.stOsdChnPort.u32Layer
                            && posSource->pstChnPortLd->u8Id < posTarget->pstChnPortLd->u8Id))
                    {
                        break;
                    }
                }
                CAM_OS_LIST_DEL(&posSource->chPortListDataDesc);
                CAM_OS_LIST_ADD_TAIL(&posSource->chPortListDataDesc, &posTarget->chPortListDataDesc);
                pstSource->u8OsdCnt--;
                pstTarget->u8OsdCnt++;
            }
            _MI_RGN_DRV_CalculateFrontBufferSize(pstTarget);
            pstCurr = pstTarget;
            goto RETRY;
        }
    }

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_RGN_DRV_AdjustEnqueueBuf(MI_RGN_DRV_ChnPortSwGwinInfo_t *pstSwGwin, MI_RGN_DRV_FrontBufferDesc_t *pstNew)
{
    MI_RGN_DRV_ChnPortListDataDesc_t *pos = NULL;

    MI_RGN_BUG_ON(3231, !pstNew);
    MI_RGN_BUG_ON(3232, !pstSwGwin);

    if (pstSwGwin->u8OsdCnt != pstNew->u8OsdCnt || pstSwGwin->bUpdate)
    {
        return TRUE;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstNew->chPortListDataDesc, chPortListDataDesc)
    {
        if (pstSwGwin != pos->pstChnPortLd->pstSwGwin)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static inline void _MI_RGN_DRV_EnqueueBufOpts(mi_rgn_CanvasListData_t *pstCanvasLd, MI_RGN_DRV_FrontBufferDesc_t *pstFbDesc,
                                              MI_RGN_DRV_BufDrawWork_t *pstBufDrawWork)
{
    MI_RGN_DRV_ChnPortListDataDesc_t *pos = NULL;
    MI_RGN_CanvasInfo_t stCanvasFrom;
    MI_RGN_Point_t stPos;

    memset(&stCanvasFrom, 0, sizeof(MI_RGN_CanvasInfo_t));
    if (!CAM_OS_LIST_EMPTY(&pstCanvasLd->canvasList))
    {
        _MI_RGN_DRV_EnqueueBufInitOpt(&pstCanvasLd->stCanvasInfo, &pstBufDrawWork->stDrawWorkData.bufOptList);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFbDesc->chPortListDataDesc, chPortListDataDesc)
    {
        if (!pos->pstChnPortLd->stAttachedChnPortPara.bShow)
        {
            continue;
        }
        if (_MI_RGN_DRV_PreviewCanvas(pos->pstChnPortLd->pstCanvasLhd, &stCanvasFrom) != MI_SUCCESS)
        {
            continue;
        }
        stPos.u32X = pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32X - pstFbDesc->stPoint.u32X;
        stPos.u32Y = pos->pstChnPortLd->stAttachedChnPortPara.stPoint.u32Y - pstFbDesc->stPoint.u32Y;
        _MI_RGN_DRV_EnqueueBufBlitOpt(&pstCanvasLd->stCanvasInfo, &stCanvasFrom, &stPos, &pstBufDrawWork->stDrawWorkData.bufOptList);
    }
}

static inline void _MI_RGN_DRV_ValHolderDoUpdateSwGwinInfo(void **ppLeftKey, void *pVal)
{
    MI_RGN_DRV_ChnPortSwGwinInfo_t *pstSwGwin = (MI_RGN_DRV_ChnPortSwGwinInfo_t *)ppLeftKey;
    MI_RGN_DRV_FrontBufferDesc_t *pstFbDesc = (MI_RGN_DRV_FrontBufferDesc_t *)pVal;

    MI_RGN_BUG_ON(3289, !pstSwGwin);
    MI_RGN_BUG_ON(3290, !pstFbDesc);

    pstSwGwin->stOsdAlphaAttr = pstFbDesc->stOsdAlphaAttr;
    pstSwGwin->stPoint = pstFbDesc->stPoint;
    pstSwGwin->bShow = pstFbDesc->bShow;
    pstSwGwin->u8OsdCnt = pstFbDesc->u8OsdCnt;
    pstSwGwin->bUpdate = FALSE;
}

static inline void _MI_RGN_DRV_ValHolderDoUpdateSwGwinPointer(void **ppLeftKey, void *pVal)
{
    MI_RGN_DRV_ChnPortListDataDesc_t *pos = NULL, *posN = NULL;
    MI_RGN_DRV_FrontBufferDesc_t *pstFbDesc = (MI_RGN_DRV_FrontBufferDesc_t *)ppLeftKey;
    MI_RGN_DRV_ChnPortSwGwinInfo_t *pstSwGwin = (MI_RGN_DRV_ChnPortSwGwinInfo_t *)pVal;

    MI_RGN_BUG_ON(3304, !pstFbDesc);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstFbDesc->chPortListDataDesc, chPortListDataDesc)
    {
        if (!pos->pstChnPortLd->pstSwGwin && pstSwGwin)
        {
            _MI_RGN_DRV_DecGwinRef(pos->pstChnPortLd->pstCanvasLhd);
        }
        else if (pos->pstChnPortLd->pstSwGwin && !pstSwGwin)
        {
            _MI_RGN_DRV_IncGwinRef(pos->pstChnPortLd->pstCanvasLhd);
        }
        pos->pstChnPortLd->pstSwGwin = pstSwGwin;
    }
}

static inline void _MI_RGN_DRV_ValHolderDoDiscardCanvasListHead(void *pVal)
{
    MI_RGN_DRV_ChnPortSwGwinInfo_t *pstSwGwin = (MI_RGN_DRV_ChnPortSwGwinInfo_t *)pVal;

    MI_RGN_BUG_ON(3323, !pstSwGwin);

    _MI_RGN_DRV_DiscardUserCanvas(pstSwGwin->pstCvsLhd);
}

static inline void _MI_RGN_DRV_ClearFrontBufferDescs(MI_RGN_DRV_FrontBufferDesc_t *astFbDesc, MI_U32 u32Size)
{
    MI_U32 i = 0;
    MI_RGN_DRV_ChnPortListDataDesc_t *pos = NULL, *posN = NULL;

    for (i = 0; i < u32Size; i++)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &astFbDesc[i].chPortListDataDesc, chPortListDataDesc)
        {
            astFbDesc[i].u8OsdCnt--;
            CAM_OS_LIST_DEL(&pos->chPortListDataDesc);
            mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
            CamOsMemRelease(pos);
        }
    }
}

static inline MI_S32 _MI_RGN_DRV_DoOsdCombineAlgorithm(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData,
                                                       MI_RGN_DRV_FrontBufferDesc_t *astFbDescOut)
{
    MI_U32 u32ShortDistance = 0xFFFFFFFF, u32LongDistance = 0;
    MI_U32 u32CurDis = 0;
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = NULL;
    MI_RGN_DRV_ChPortListData_t *pNear = NULL, *pFar = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
    {
        u32CurDis = pstChPortListData->stAttachedChnPortPara.stPoint.u32X * pstChPortListData->stAttachedChnPortPara.stPoint.u32X
                    + pstChPortListData->stAttachedChnPortPara.stPoint.u32Y * pstChPortListData->stAttachedChnPortPara.stPoint.u32Y;
        if (u32CurDis < u32ShortDistance)
        {
            u32ShortDistance = u32CurDis;
            pNear = pstChPortListData;
        }
        if (u32CurDis > u32LongDistance)
        {
            u32LongDistance = u32CurDis;
            pFar = pstChPortListData;
        }
    }
    if (pNear)
    {
        _MI_RGN_DRV_CalFrontBuffer(pstChPortHeadData, pNear, astFbDescOut);
    }
    if (pFar && pFar != pNear)
    {
        _MI_RGN_DRV_CalFrontBuffer(pstChPortHeadData, pFar, astFbDescOut);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
    {
        if (pstChPortListData == pNear || pstChPortListData == pFar)
        {
            continue;
        }
        _MI_RGN_DRV_CalFrontBuffer(pstChPortHeadData, pstChPortListData, astFbDescOut);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DoOsdCombineWork(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData,
                                                  MI_RGN_DRV_FrontBufferDesc_t *astFbDescOut)
{
    MI_RGN_DRV_BufDrawWork_t *pstBufDrawWork = NULL;
    MI_RGN_DRV_FrontBufferDesc_t *pstFrontBufferDescNew = NULL;
    struct CamOsListHead_t stValHolderHead;
    MI_U8 i = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 au8BufName[32] = {0};
    MI_RGN_DRV_HashMapHeadData_t *pstHashMapHeadData =
        CAM_OS_CONTAINER_OF(pstChPortHeadData, MI_RGN_DRV_HashMapHeadData_t, stChnPortHeadData);

    _MI_RGN_DRV_CreateDrawWork(&pstBufDrawWork);
    CAM_OS_INIT_LIST_HEAD(&stValHolderHead);
    for (i = 0; i < pstChPortHeadData->u8GopHwGwinCnt; i++)
    {
        pstFrontBufferDescNew = &astFbDescOut[i];
        if (CAM_OS_LIST_EMPTY(&pstFrontBufferDescNew->chPortListDataDesc) || pstFrontBufferDescNew->u8OsdCnt == 1)
        {
            MI_RGN_ADD_VALUE_HOLDER(3419, &stValHolderHead, &pstChPortHeadData->pastChnPortSwGwinInfo[i], pstFrontBufferDescNew,
                                    _MI_RGN_DRV_ValHolderDoUpdateSwGwinInfo, NULL);
            MI_RGN_ADD_VALUE_HOLDER(3421, &stValHolderHead, pstFrontBufferDescNew, NULL, _MI_RGN_DRV_ValHolderDoUpdateSwGwinPointer,
                                    NULL);
        }
        else if (pstFrontBufferDescNew->u8OsdCnt > 1)
        {
            mi_rgn_CanvasListData_t *pstCanvasLd = NULL;

            if (!_MI_RGN_DRV_AdjustEnqueueBuf(&pstChPortHeadData->pastChnPortSwGwinInfo[i], pstFrontBufferDescNew))
            {
                MI_RGN_ADD_VALUE_HOLDER(3430, &stValHolderHead, &pstChPortHeadData->pastChnPortSwGwinInfo[i], pstFrontBufferDescNew,
                                        _MI_RGN_DRV_ValHolderDoUpdateSwGwinInfo, NULL);
                continue;
            }
            sprintf((char *)au8BufName, "rgn_%d_%d_%d_%d", pstHashMapHeadData->stChnPort.eModId, pstHashMapHeadData->stChnPort.s32DevId,
                    pstHashMapHeadData->stChnPort.s32ChnId, pstHashMapHeadData->stChnPort.s32PortId);
            s32Ret = _MI_RGN_DRV_GetCanvas(pstChPortHeadData->pastChnPortSwGwinInfo[i].pstCvsLhd, pstFrontBufferDescNew->stOsdInitParam,
                                           au8BufName, &pstCanvasLd);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3442, "_MI_RGN_DRV_GetCanvas failed.\n");
                goto FAIL;
            }
            _MI_RGN_DRV_EnqueueBufOpts(pstCanvasLd, pstFrontBufferDescNew, pstBufDrawWork);
            MI_RGN_ADD_VALUE_HOLDER(3447, &stValHolderHead, &pstChPortHeadData->pastChnPortSwGwinInfo[i], pstFrontBufferDescNew,
                                    _MI_RGN_DRV_ValHolderDoUpdateSwGwinInfo, NULL);
            MI_RGN_ADD_VALUE_HOLDER(3449, &stValHolderHead, pstFrontBufferDescNew, &pstChPortHeadData->pastChnPortSwGwinInfo[i],
                                    _MI_RGN_DRV_ValHolderDoUpdateSwGwinPointer, _MI_RGN_DRV_ValHolderDoDiscardCanvasListHead);
        }
    }
    {
        MI_RGN_DRV_ValueHolder_t *pstPosHolder = NULL, *pstPosHolderN = NULL;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPosHolder, pstPosHolderN, &stValHolderHead, stHolderList)
        {
            if (pstPosHolder->fpValueEqual)
            {
                pstPosHolder->fpValueEqual(pstPosHolder->ppLeftKey, pstPosHolder->pRightVal);
            }
            else
            {
                *pstPosHolder->ppLeftKey = pstPosHolder->pRightVal;
            }
            CAM_OS_LIST_DEL(&pstPosHolder->stHolderList);
            mi_rgn_MemFreeCnt((MI_VIRT)pstPosHolder, TRUE);
            CamOsMemRelease(pstPosHolder);
        }
    }
    _MI_RGN_DRV_EnqueueDrawWork(pstBufDrawWork, pstChPortHeadData);

    return MI_SUCCESS;

FAIL:
{
    MI_RGN_DRV_ValueHolder_t *pstPosHolder = NULL, *pstPosHolderN = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPosHolder, pstPosHolderN, &stValHolderHead, stHolderList)
    {
        if (pstPosHolder->fpValueDiscard)
        {
            pstPosHolder->fpValueDiscard(pstPosHolder->pRightVal);
        }
        CAM_OS_LIST_DEL(&pstPosHolder->stHolderList);
        mi_rgn_MemFreeCnt((MI_VIRT)pstPosHolder, TRUE);
        CamOsMemRelease(pstPosHolder);
    }
}
    _MI_RGN_DRV_DiscardDrawWork(pstBufDrawWork);

    return MI_ERR_RGN_NOBUF;
}

static inline MI_S32 _MI_RGN_DRV_RebuildFrontBuffer(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_DRV_FrontBufferDesc_t astFbDescOut[MI_RGN_MAX_GWIN_NUM];
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = NULL;
    MI_U8 i = 0;

    MI_RGN_BUG_ON(3477, !pstChPortHeadData);

    if (!(pstChPortHeadData->eChnPortState & E_MI_RGN_STATE_REBUILD))
    {
        return MI_SUCCESS;
    }
    if (pstChPortHeadData->u16OverlayCnt + pstChPortHeadData->u16FbUseCnt <= pstChPortHeadData->u8GopHwGwinCnt)
    {
        for (i = 0; i < pstChPortHeadData->u8GopHwGwinCnt; i++)
        {
            _MI_RGN_DRV_DestroyUnusedCanvas(pstChPortHeadData->pastChnPortSwGwinInfo[i].pstCvsLhd);
            memset(&pstChPortHeadData->pastChnPortSwGwinInfo[i].stOsdAlphaAttr, 0, sizeof(MI_RGN_OsdAlphaAttr_t));
            memset(&pstChPortHeadData->pastChnPortSwGwinInfo[i].stPoint, 0, sizeof(MI_RGN_Point_t));
            pstChPortHeadData->pastChnPortSwGwinInfo[i].bShow = FALSE;
            pstChPortHeadData->pastChnPortSwGwinInfo[i].u8OsdCnt = 0;
            pstChPortHeadData->pastChnPortSwGwinInfo[i].bUpdate = FALSE;
        }
        MI_RGN_STATE_TO_HW(3494, pstChPortHeadData);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
        {
            if (pstChPortListData->pstSwGwin)
            {
                _MI_RGN_DRV_IncGwinRef(pstChPortListData->pstCanvasLhd);
                pstChPortListData->pstSwGwin = NULL;
            }
        }
        return MI_SUCCESS;
    }
    memset(astFbDescOut, 0, sizeof(astFbDescOut));
    for (i = 0; i < MI_RGN_MAX_GWIN_NUM; i++)
    {
        CAM_OS_INIT_LIST_HEAD(&astFbDescOut[i].chPortListDataDesc);
    }
    _MI_RGN_DRV_DoOsdCombineAlgorithm(pstChPortHeadData, astFbDescOut);
    if (_MI_RGN_DRV_DoOsdCombineWork(pstChPortHeadData, astFbDescOut) != MI_SUCCESS)
    {
        _MI_RGN_DRV_ClearFrontBufferDescs(astFbDescOut, pstChPortHeadData->u8GopHwGwinCnt);
        return MI_ERR_RGN_NOBUF;
    }
    _MI_RGN_DRV_ClearFrontBufferDescs(astFbDescOut, pstChPortHeadData->u8GopHwGwinCnt);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowWaitForBufferReady(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData)
{
    MI_RGN_PTR_CHECK(3517, pstChPortHeadData, MI_RGN_BUG(3517));

    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    if (pstChPortHeadData->eChnPortState & E_MI_RGN_STATE_REBUILD)
    {
        MI_RGN_STATE_TO_SW(3522, pstChPortHeadData);
    }
    else if (pstChPortHeadData->eChnPortState & E_MI_RGN_STATE_DRAW_WORK)
    {
        CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
        _MI_RGN_DRV_FlushWork(pstChPortHeadData);
        return MI_SUCCESS;
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowCheckFrontBufferBusy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = (MI_RGN_DRV_ChPortListData_t *)hHandle;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3540, pstChPortListData, MI_RGN_BUG(3540));

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3544, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    _MI_RGN_DRV_WindowWaitForBufferReady(pstChPortHeadData);
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    MI_RGN_STATE_HOLD(3549, pstChPortHeadData);
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static inline MI_S32 _MI_RGN_DRV_BufFlip(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChPortHeadData->bFlipBuf)
    {
        CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
        s32Ret = _MI_RGN_DRV_RebuildFrontBuffer(pstChPortHeadData);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
            return s32Ret;
        }
        CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
        _MI_RGN_DRV_FlushWork(pstChPortHeadData);
    }

    return s32Ret;
}

static MI_S32 _MI_RGN_DRV_WindowBlitosdFrontBuffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = (MI_RGN_DRV_ChPortListData_t *)hHandle;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3583, pstChPortListData, MI_RGN_BUG(3583));

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3587, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    if (!(pstChPortHeadData->eChnPortState & MI_RGN_STATE_HOLD_MASK))
    {
        DBG_ERR(3594, "Front buf state error!!! error state is %d.\n", pstChPortHeadData->eChnPortState);
        DBG_ERR(3595, "Please read the note of api 'MI_RGN_UpdateCanvas' in region api document.\n");
        goto EXIT;
    }
    MI_RGN_STATE_UNHOLD(3599, pstChPortHeadData);
    if (pstChPortHeadData->eChnPortState & E_MI_RGN_STATE_SW_MODE)
    {
        MI_RGN_STATE_TO_REBUILD(3602, pstChPortHeadData);
    }
    else
    {
        MI_RGN_STATE_TO_HW(3606, pstChPortHeadData);
    }
    if (pstChPortListData->pstSwGwin)
    {
        pstChPortListData->pstSwGwin->bUpdate |= TRUE;
    }

EXIT:
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
    _MI_RGN_DRV_BufFlip(pstChPortHeadData);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_UpdateFrontBuffer(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortPara,
                                            MI_RGN_CanvasInfo_t *pstFrontBufInfo)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_RGN_DRV_ChnPortGwinInfo_t *pstGwinInfo = NULL;

    MI_RGN_PTR_CHECK(3626, pstChnPort, MI_RGN_BUG(3626));
    MI_RGN_PTR_CHECK(3627, pstChnPortPara, MI_RGN_BUG(3627));
    MI_RGN_PTR_CHECK(3628, pstFrontBufInfo, MI_RGN_BUG(3628));

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3633, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    if (idx >= pstChPortHeadData->u8GopHwGwinCnt)
    {
        DBG_ERR(3638, "Wrong idx\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    pstGwinInfo = &pstChPortHeadData->pastChnPortGwinInfo[idx];
    pstGwinInfo->stFrontBufferInfo.bShow = pstChnPortPara->bShow;
    pstGwinInfo->stFrontBufferInfo.stFront = *pstFrontBufInfo;
    pstGwinInfo->stFrontBufferInfo.stOsdAlphaAttr = pstChnPortPara->unPara.stOsdChnPort.stOsdAlphaAttr;
    pstGwinInfo->stFrontBufferInfo.stPoint = pstChnPortPara->stPoint;
    if (!pstGwinInfo->stFrontBufferInfo.bBufSetbyFb)
    {
        pstChPortHeadData->u16FbUseCnt++;
        pstGwinInfo->stFrontBufferInfo.bBufSetbyFb = TRUE;
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_ClearFrontBuffer(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3662, pstChnPort, MI_RGN_BUG(3662));

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3666, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    if (idx >= pstChPortHeadData->u8GopHwGwinCnt)
    {
        DBG_ERR(3671, "Wrong idx\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    if (pstChPortHeadData->pastChnPortGwinInfo[idx].stFrontBufferInfo.bBufSetbyFb)
    {
        pstChPortHeadData->u16FbUseCnt--;
        memset(&pstChPortHeadData->pastChnPortGwinInfo[idx].stFrontBufferInfo, 0, sizeof(MI_RGN_DRV_FrontBufferInfo_t));
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WindowCreate(MI_RGN_WIN_HANDLER *pHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr,
                                       MI_RGN_Attr_t *pstRgnAttr, mi_rgn_CanvasListHeadData_t *pstCanvasLhd)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3693, pHandle, MI_RGN_BUG(3693));
    MI_RGN_PTR_CHECK(3694, pstChnPort, MI_RGN_BUG(3694));
    MI_RGN_PTR_CHECK(3695, pstChnAttr, MI_RGN_BUG(3695));
    MI_RGN_PTR_CHECK(3696, pstRgnAttr, MI_RGN_BUG(3696));

    *pHandle = (MI_RGN_WIN_HANDLER)NULL;
    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3702, "Get ch port List fail.\n");
        goto EXIT;
    }
    pstChPortListData = (MI_RGN_DRV_ChPortListData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_ChPortListData_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstChPortListData, sizeof(MI_RGN_DRV_ChPortListData_t), TRUE);
    MI_RGN_PTR_CHECK(3706, pstChPortListData, s32ErrorCode = MI_ERR_RGN_NOMEM; goto EXIT);
    memset(pstChPortListData, 0, sizeof(MI_RGN_DRV_ChPortListData_t));
    memcpy(&pstChPortListData->stAttachedChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    memcpy(&pstChPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    memcpy(&pstChPortListData->stRgnAttr, pstRgnAttr, sizeof(MI_RGN_Attr_t));
    *pHandle = (MI_RGN_WIN_HANDLER)pstChPortListData;
    switch (pstRgnAttr->eType)
    {
        case E_MI_RGN_TYPE_OSD:
        {
            MI_RGN_PTR_CHECK(3718, pstCanvasLhd, MI_RGN_BUG(3718));
            _MI_RGN_DRV_WindowWaitForBufferReady(pstChPortHeadData);
            CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
            if (pstChPortHeadData->u16OverlayCnt == MI_RGN_ATTACHED_OSD_MAX)
            {
                mi_rgn_MemFreeCnt((MI_VIRT)pstChPortListData, TRUE);
                CamOsMemRelease(pstChPortListData);
                DBG_EXIT_ERR(3725, "Osd is full.\n");
                CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
                s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            _MI_RGN_DRV_IncGwinRef(pstCanvasLhd);
            CAM_OS_LIST_ADD_TAIL(&pstChPortListData->chPortList, &pstChPortHeadData->chPortAttachedOverlayList);
            pstChPortListData->u8Id = pstChPortHeadData->u16OverlayCnt;
            pstChPortListData->pstCanvasLhd = _MI_RGN_DRV_MoveCanvasListHead(pstChPortListData->pstCanvasLhd, pstCanvasLhd);
            pstChPortListData->pstSwGwin = NULL;
            pstChPortHeadData->u16OverlayCnt++;
            if (!(pstChPortHeadData->eChnPortState & MI_RGN_STATE_HOLD_MASK)
                && pstChPortHeadData->u16OverlayCnt > pstChPortHeadData->u8GopHwGwinCnt)
            {
                MI_RGN_STATE_TO_REBUILD(3740, pstChPortHeadData);
            }
            CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
            _MI_RGN_DRV_BufFlip(pstChPortHeadData);
        }
        break;
        case E_MI_RGN_TYPE_COVER:
        {
            CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
            if (pstChPortHeadData->u16CoverCnt == pstChPortHeadData->u8CoverHwWinCnt)
            {
                mi_rgn_MemFreeCnt((MI_VIRT)pstChPortListData, TRUE);
                CamOsMemRelease(pstChPortListData);
                DBG_EXIT_ERR(3754, "Cover is full.\n");
                CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
                s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            MI_RGN_LIST_ADD_ORDER(pstChPortListData, &pstChPortHeadData->chPortAttachedCoverList, chPortList,
                                  stAttachedChnPortPara.unPara.stCoverChnPort.u32Layer);
            pstChPortHeadData->u16CoverCnt++;
            CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
        }
        break;
        default:
        {
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            mi_rgn_MemFreeCnt((MI_VIRT)pstChPortListData, TRUE);
            CamOsMemRelease(pstChPortListData);
            DBG_EXIT_ERR(3768, "Type error.\n");
            goto EXIT;
        }
    }

    return s32ErrorCode;

EXIT:
    *pHandle = (MI_RGN_WIN_HANDLER)NULL;

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = (MI_RGN_DRV_ChPortListData_t *)hHandle;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_PTR_CHECK(3788, pstChPortListData, return MI_ERR_RGN_NULL_PTR);
    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3793, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    switch (pstChPortListData->stRgnAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
        {
            _MI_RGN_DRV_WindowWaitForBufferReady(pstChPortHeadData);
            CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
            if (!pstChPortListData->pstSwGwin)
            {
                _MI_RGN_DRV_DecGwinRef(pstChPortListData->pstCanvasLhd);
            }
            if ((pstChPortHeadData->eChnPortState & MI_RGN_STATE_HOLD_MASK) && pstChPortListData->pstCanvasLhd->pstUserCanvasData)
            {
                MI_RGN_STATE_UNHOLD(3813, pstChPortHeadData);
            }
            if (!(pstChPortHeadData->eChnPortState & MI_RGN_STATE_HOLD_MASK)
                && (pstChPortHeadData->eChnPortState & E_MI_RGN_STATE_SW_MODE))
            {
                MI_RGN_STATE_TO_REBUILD(3817, pstChPortHeadData);
            }
            pstChPortHeadData->u16OverlayCnt--;
            _MI_RGN_DRV_DestroyCanvasListHead(pstChPortListData->pstCanvasLhd);
            CAM_OS_LIST_DEL(&pstChPortListData->chPortList);
            CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
            mi_rgn_MemFreeCnt((MI_VIRT)pstChPortListData, TRUE);
            CamOsMemRelease(pstChPortListData);
            _MI_RGN_DRV_BufFlip(pstChPortHeadData);
        }
        break;
        case E_MI_RGN_TYPE_COVER:
        {
            CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
            pstChPortHeadData->u16CoverCnt--;
            CAM_OS_LIST_DEL(&pstChPortListData->chPortList);
            CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
            mi_rgn_MemFreeCnt((MI_VIRT)pstChPortListData, TRUE);
            CamOsMemRelease(pstChPortListData);
        }
        break;
        default:
            MI_RGN_BUG(3839);
            break;
    }

    return s32ErrorCode;
}

static inline MI_S32 _MI_RGN_DRV_WindowSetPalette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U16 i = 0;
    MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead = NULL;

    MI_RGN_PTR_CHECK(3853, pstPaletteTable, return MI_ERR_RGN_NULL_PTR);

    g_astRgnGopPlaletteEntry[0].u8A = 0;
    g_astRgnGopPlaletteEntry[0].u8R = (MI_U8)(g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL);
    g_astRgnGopPlaletteEntry[0].u8G = (MI_U8)(g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL);
    g_astRgnGopPlaletteEntry[0].u8B = (MI_U8)(g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL);
    for (i = 1; i < MI_RGN_MAX_PALETTE_TABLE_NUM; i++)
    {
        g_astRgnGopPlaletteEntry[i].u8A = pstPaletteTable->astElement[i].u8Alpha;
        g_astRgnGopPlaletteEntry[i].u8R = pstPaletteTable->astElement[i].u8Red;
        g_astRgnGopPlaletteEntry[i].u8G = pstPaletteTable->astElement[i].u8Green;
        g_astRgnGopPlaletteEntry[i].u8B = pstPaletteTable->astElement[i].u8Blue;
    }
    for (i = 0; i < MI_RGN_MAX_CHANNEL; i++)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, i)
        {
            CamOsRtMutexLock(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
            pstHashMapHead->stChnPortHeadData.bUpdatePalette = TRUE;
            CamOsRtMutexUnlock(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_WindowGetPalette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U16 i = 0;

    MI_RGN_PTR_CHECK(3881, pstPaletteTable, return MI_ERR_RGN_NULL_PTR);

    for (i = 0; i < MI_RGN_MAX_PALETTE_TABLE_NUM; i++)
    {
        pstPaletteTable->astElement[i].u8Alpha = g_astRgnGopPlaletteEntry[i].u8A;
        pstPaletteTable->astElement[i].u8Red = g_astRgnGopPlaletteEntry[i].u8R;
        pstPaletteTable->astElement[i].u8Green = g_astRgnGopPlaletteEntry[i].u8G;
        pstPaletteTable->astElement[i].u8Blue = g_astRgnGopPlaletteEntry[i].u8B;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = (MI_RGN_DRV_ChPortListData_t *)hHandle;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_BUG_ON(3901, !pstChPortListData);
    DBG_ENTER(3902);

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(&pstChPortListData->stAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3907, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    if (pstChPortListData->stRgnAttr.eType == E_MI_RGN_TYPE_COVER)
    {
        CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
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
        CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
    }
    else if (pstChPortListData->stRgnAttr.eType == E_MI_RGN_TYPE_OSD)
    {
        _MI_RGN_DRV_WindowWaitForBufferReady(pstChPortHeadData);
        CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
        if (!(pstChPortHeadData->eChnPortState & MI_RGN_STATE_HOLD_MASK)
            && (pstChPortHeadData->eChnPortState & E_MI_RGN_STATE_SW_MODE))
        {
            MI_RGN_STATE_TO_REBUILD(3935, pstChPortHeadData);
        }
        if (pstChPortListData->pstSwGwin)
        {
            pstChPortListData->pstSwGwin->bUpdate |= TRUE;
        }
        memcpy(&pstChPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
        CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
        _MI_RGN_DRV_BufFlip(pstChPortHeadData);
    }
    else
    {
        MI_RGN_BUG(3948);
    }

    return s32ErrorCode;
}

static inline MI_S32 _MI_RGN_DRV_WindowGetChnPort(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPort_t *pstChPort)
{
    MI_RGN_DRV_ChPortListData_t *pChPortListData = (MI_RGN_DRV_ChPortListData_t *)hHandle;

    MI_RGN_PTR_CHECK(3961, pChPortListData, MI_RGN_BUG(3961));
    MI_RGN_PTR_CHECK(3962, pstChPort, MI_RGN_BUG(3962));

    memcpy(pstChPort, &pChPortListData->stAttachedChnPort, sizeof(MI_RGN_ChnPort_t));

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_WindowGetattr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = (MI_RGN_DRV_ChPortListData_t *)hHandle;

    MI_RGN_PTR_CHECK(3973, pstChPortListData, MI_RGN_BUG(3973));
    MI_RGN_PTR_CHECK(3974, pstChnAttr, MI_RGN_BUG(3974));
    DBG_ENTER(3975);

    memcpy(pstChnAttr, &pstChPortListData->stAttachedChnPortPara, sizeof(MI_RGN_ChnPortParam_t));

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_WindowSetRealtimeFilp(MI_RGN_ChnPort_t *pstAttachedChnPort, MI_BOOL bOnOff)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_BUG_ON(3986, !pstAttachedChnPort);

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(3990, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->bFlipBuf = bOnOff;
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_SetMaxCanvasNum(MI_RGN_ChnPort_t *pstChnPort, MI_U16 u16LimitNum)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_U8 i = 0;

    MI_RGN_BUG_ON(4006, !pstChnPort);

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4010, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    for (i = 0; i < pstChPortHeadData->u8GopHwGwinCnt; i++)
    {
        s32ErrorCode = _MI_RGN_DRV_LimitCanvasNum(pstChPortHeadData->pastChnPortSwGwinInfo[i].pstCvsLhd, u16LimitNum);
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_SetDispOnOff(MI_RGN_ChnPort_t *pstAttachedChnPort, MI_U8 u8Idx, MI_BOOL bOff)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    MI_RGN_BUG_ON(4028, !pstAttachedChnPort);

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstAttachedChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4032, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    if (u8Idx >= pstChPortHeadData->u8GopHwGwinCnt)
    {
        DBG_ERR(4038, "Idx error!\n");
        CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstChPortHeadData->pastChnPortGwinInfo[u8Idx].bOff = bOff;
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_WinCalDebug(MI_RGN_ChnPort_t *pstChnPort)
{
    DBG_WRN(4071, "Please open flag RGN_WIN_DEBUG in source code!\n");

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_NotifyVsync(MI_RGN_ChnPort_t *pstChnPort, void *pPrivateData, mi_rgn_fpVSync fpNotifyVsync)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4084, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    pstChPortHeadData->fpNotifyVsync = fpNotifyVsync;
    pstChPortHeadData->pVsyncCbPrivateData = pPrivateData;
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_BufDone(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd = NULL;
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_RGN_DRV_ChPortListData_t *pstChPortLd = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i = 0;

    s32Ret = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4105, "Get ch port List fail.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    _MI_RGN_DRV_RebuildFrontBuffer(pstChPortHeadData);
    if (_MI_RGN_DRV_DequeueRefCanvas(&pstChPortHeadData->stCanvasChnPortData, pstCtx, &pstCvsToRefLd) == MI_SUCCESS)
    {
        for (i = 0; i < pstChPortHeadData->u8GopHwGwinCnt; i++)
        {
            _MI_RGN_DRV_GiveUpCanvas(pstCvsToRefLd, i);
        }
    }
    i = 0;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortLd, &pstChPortHeadData->chPortAttachedOverlayList, chPortList)
    {
        pstChPortLd->u8Id = i++;
    }
    _MI_RGN_DRV_QueueWork();
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32Ret;
}

static inline void _MI_RGN_DRV_HalConfigAlpha(MS_U32 u32GwinId, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr, void *pGopHalIns)
{
    MhalRgnGopGwinAlphaConfig_t stMhalAlphaCfg;
    MhalRgnGopGwinArgb1555AlphaConfig_t stMhalArgb1555Alphacfg;

    memset(&stMhalAlphaCfg, 0, sizeof(MhalRgnGopGwinAlphaConfig_t));
    stMhalAlphaCfg.u32GwinId = u32GwinId;
    switch (pstOsdAlphaAttr->eAlphaMode)
    {
        case E_MI_RGN_PIXEL_ALPHA:
        {
            stMhalAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
            MhalRgnGopGwinSetAlphaType(pGopHalIns, &stMhalAlphaCfg);
            memset(&stMhalArgb1555Alphacfg, 0, sizeof(MhalRgnGopGwinArgb1555AlphaConfig_t));
            stMhalArgb1555Alphacfg.u32GwinId = u32GwinId;
            stMhalArgb1555Alphacfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA0;
            stMhalArgb1555Alphacfg.u8AlphaVal = pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8BgAlpha;
            MhalRgnGopSetArgb1555AlphaVal(pGopHalIns, &stMhalArgb1555Alphacfg);
            stMhalArgb1555Alphacfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA1;
            stMhalArgb1555Alphacfg.u8AlphaVal = pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8FgAlpha;
            MhalRgnGopSetArgb1555AlphaVal(pGopHalIns, &stMhalArgb1555Alphacfg);
        }
        break;
        case E_MI_RGN_CONSTANT_ALPHA:
        {
            stMhalAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
            stMhalAlphaCfg.u8ConstAlphaVal = pstOsdAlphaAttr->stAlphaPara.u8ConstantAlpha;
            MhalRgnGopGwinSetAlphaType(pGopHalIns, &stMhalAlphaCfg);
        }
        break;
        default:
            MI_RGN_BUG(4155);
            break;
    }
}

static inline void _MI_RGN_DRV_HalConfigColor(MI_RGN_PixelFormat_e eFormat, MS_BOOL bEn, MS_U32 u32ColorKeyVal, void *pGopHalIns)
{
    MI_U8 u8R = 0, u8G = 0, u8B = 0;
    MhalRgnGopColorKeyConfig_t stMhalColorKeyCfg;

    switch (eFormat)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        {
            u8R = (u32ColorKeyVal & 0x7C00) >> 10;
            u8G = (u32ColorKeyVal & 0x3E0) >> 5;
            u8B = u32ColorKeyVal & 0x1F;
            u8R = (u8R << 3) | (u8R >> 2);
            u8G = (u8G << 3) | (u8G >> 2);
            u8B = (u8B << 3) | (u8B >> 2);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        {
            u8R = (u32ColorKeyVal & 0xF00) >> 8;
            u8G = (u32ColorKeyVal & 0xF0) >> 4;
            u8B = u32ColorKeyVal & 0xF;
            u8R = (u8R << 4) | u8R;
            u8G = (u8G << 4) | u8G;
            u8B = (u8B << 4) | u8B;
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
        case E_MI_RGN_PIXEL_FORMAT_I4:
        case E_MI_RGN_PIXEL_FORMAT_I8:
        {
            u8R = u32ColorKeyVal & 0xFF;
            u8G = u32ColorKeyVal & 0xFF;
            u8B = u32ColorKeyVal & 0xFF;
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
        {
            u8R = (u32ColorKeyVal & 0xF800) >> 11;
            u8G = (u32ColorKeyVal & 0x7E0) >> 5;
            u8B = u32ColorKeyVal & 0x1F;
            u8R = (u8R << 3) | (u8R >> 2);
            u8G = (u8G << 2) | (u8G >> 4);
            u8B = (u8B << 3) | (u8B >> 2);
        }
        break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
        {
            u8R = (u32ColorKeyVal & 0xFF0000) >> 16;
            u8G = (u32ColorKeyVal & 0xFF00) >> 8;
            u8B = u32ColorKeyVal & 0xFF;
        }
        break;
        default:
            MI_RGN_BUG(4226);
            break;
    }
    stMhalColorKeyCfg.bEn = bEn;
    stMhalColorKeyCfg.u8R = u8R;
    stMhalColorKeyCfg.u8G = u8G;
    stMhalColorKeyCfg.u8B = u8B;
    MhalRgnGopSetColorKey(pGopHalIns, &stMhalColorKeyCfg);
}

static MI_S32 _MI_RGN_DRV_HalDisableCover(MS_U8 u8CoverHwWinCnt, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void *pCoverHalIns)
{
    MI_U32 u32WinId = 0;
    MhalRgnCoverOnOffConfig_t stMhalOnOffCfg;
    MhalRgnCmdqConfig_t stMhalCmdqCfg;

    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnCoverSetCmdq(pCoverHalIns, &stMhalCmdqCfg);
    for (u32WinId = 0; u32WinId < u8CoverHwWinCnt; u32WinId++)
    {
        memset(&stMhalOnOffCfg, 0, sizeof(MhalRgnCoverOnOffConfig_t));
        stMhalOnOffCfg.u32WinId = u32WinId;
        stMhalOnOffCfg.bEn = FALSE;
        MhalRgnCoverSetOnOff(pCoverHalIns, &stMhalOnOffCfg);
    }
    MhalRgnCoverProcess(pCoverHalIns);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_HalDisableGop(MS_U8 u8GopHwGwinCnt, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void *pGopHalIns)
{
    MhalRgnCmdqConfig_t stMhalCmdqCfg;
    MhalRgnGopGwinWinConfig_t stMhalWinCfg;
    MhalRgnGopGwinOnOffConfig_t stMhalOnOffCfg;
    MI_U8 i = 0;

    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnGopSetCmdq(pGopHalIns, &stMhalCmdqCfg);
    for (i = 0; i < u8GopHwGwinCnt; i++)
    {
        memset(&stMhalOnOffCfg, 0, sizeof(MhalRgnGopGwinOnOffConfig_t));
        stMhalOnOffCfg.u32GwinId = i;
        stMhalOnOffCfg.bEn = FALSE;
        MhalRgnGopGwinSetOnOff(pGopHalIns, &stMhalOnOffCfg);
        memset(&stMhalWinCfg, 0, sizeof(MhalRgnGopGwinWinConfig_t));
        stMhalWinCfg.u32GwinId = i;
        MhalRgnGopGwinSetWindow(pGopHalIns, &stMhalWinCfg);
    }
    MhalRgnGopProcess(pGopHalIns);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_HalActiveGop(MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void *pGopHalIns)
{
    MhalRgnCmdqConfig_t stMhalCmdqCfg;
    MS_S32 s32Ret = 0;

    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnGopSetCmdq(pGopHalIns, &stMhalCmdqCfg);
    s32Ret = MhalRgnGopActive(pGopHalIns);
    if (s32Ret)
    {
        return MI_ERR_RGN_BUSY;
    }
    MhalRgnGopProcess(pGopHalIns);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_HalDeactiveGop(MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void *pGopHalIns)
{
    MhalRgnCmdqConfig_t stMhalCmdqCfg;
    MS_S32 s32Ret = 0;

    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnGopSetCmdq(pGopHalIns, &stMhalCmdqCfg);
    s32Ret = MhalRgnGopDeActive(pGopHalIns);
    if (s32Ret)
    {
        return MI_ERR_RGN_BUSY;
    }
    MhalRgnGopProcess(pGopHalIns);

    return MI_SUCCESS;
}

static inline void _MI_RGN_DRV_HalSetEnv(void)
{
    MI_U8 i = 0;

    memset(g_astRgnHalInsMap, 0, sizeof(g_astRgnHalInsMap));
    for (i = 0; i < E_MI_RGN_SRC_TYPE_MAX; i++)
    {
        CAM_OS_INIT_LIST_HEAD(&g_astRgnHalInsMap[i].stHalInsList);
        CamOsRtMutexInit(&g_astRgnHalInsMap[i].stHalInsHeadDataSem);
    }
}

static inline void _MI_RGN_DRV_HalClearInstance(void)
{
    MI_U32 i = 0;
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;
    MhalRgnChipCapConfig_t stMhalChipCapCfg;

    for (i = 0; i < E_MI_RGN_SRC_TYPE_MAX; i++)
    {
        CamOsRtMutexLock(&g_astRgnHalInsMap[i].stHalInsHeadDataSem);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[i].stHalInsList, stHalInsList)
        {
            if (pos->pCoverHalIns)
            {
                memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
                MI_RGN_SRCTYPE2GOPTYPE(4338, i, stMhalChipCapCfg.eGopType);
                stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_COVER_HW_WIN_CNT;
                MhalRgnGetChipCapability(&stMhalChipCapCfg);
                _MI_RGN_DRV_HalDisableCover(stMhalChipCapCfg.u32OutData, NULL, pos->pCoverHalIns);
                MhalRgnCoverDestory(pos->pCoverHalIns);
            }
            if (pos->pGopHalIns)
            {
                memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
                MI_RGN_SRCTYPE2GOPTYPE(4347, i, stMhalChipCapCfg.eGopType);
                stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_HW_GWIN_CNT;
                MhalRgnGetChipCapability(&stMhalChipCapCfg);
                _MI_RGN_DRV_HalActiveGop(NULL, pos->pGopHalIns);
                _MI_RGN_DRV_HalDisableGop(stMhalChipCapCfg.u32OutData, NULL, pos->pGopHalIns);
                _MI_RGN_DRV_HalDeactiveGop(NULL, pos->pGopHalIns);
                MhalRgnGopDestory(pos->pGopHalIns);
            }
            CAM_OS_LIST_DEL(&pos->stHalInsList);
            CamOsMemRelease(pos);
        }
        CamOsRtMutexUnlock(&g_astRgnHalInsMap[i].stHalInsHeadDataSem);
    }
}

static inline MI_S32 _MI_RGN_DRV_HalCoverGetStrongInstance(mi_rgn_ProcessSourceType_e enProcessSrcType, MI_U32 u32Id, void **pCtx)
{
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    void *pCoverIns = NULL;

    CamOsRtMutexLock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id == u32Id)
        {
            if (pos->pCoverHalIns)
            {
                *pCtx = pos->pCoverHalIns;
                pos->u32CoverChnInsRef++;
                CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    s32Ret = MhalRgnCoverCreate(u32Id, &pCoverIns);
    if (s32Ret)
    {
        CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
        return MI_ERR_RGN_BUSY;
    }
    if (&pos->stHalInsList == &g_astRgnHalInsMap[enProcessSrcType].stHalInsList)
    {
        pos = (MI_RGN_DRV_HalInsData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_HalInsData_t));
        MI_RGN_BUG_ON(4395, !pos);
        memset(pos, 0, sizeof(MI_RGN_DRV_HalInsData_t));
        CAM_OS_LIST_ADD_TAIL(&pos->stHalInsList, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList);
        pos->u32Id = u32Id;
    }
    pos->u32CoverChnInsRef++;
    pos->pCoverHalIns = pCoverIns;
    *pCtx = pCoverIns;
    CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_HalCoverGetWeakInstance(mi_rgn_ProcessSourceType_e enProcessSrcType, MI_U32 u32Id, void **pCtx)
{
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;

    CamOsRtMutexLock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id == u32Id)
        {
            if (pos->pCoverHalIns)
            {
                *pCtx = pos->pCoverHalIns;
                CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);

    return MI_ERR_RGN_BUSY;
}

static inline MI_S32 _MI_RGN_DRV_HalGopGetStrongInstance(mi_rgn_ProcessSourceType_e enProcessSrcType, MI_U32 u32Id,
                                                         MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void **pCtx)
{
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;
    MhalRgnCmdqConfig_t stMhalCmdqCfg;
    MI_S32 s32Ret = MI_SUCCESS;
    void *pGopIns = NULL;
    MhalRgnGopType_e enMhalGopType = E_MHAL_RGN_GOP_TYPE_MAX;

    CamOsRtMutexLock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id == u32Id)
        {
            if (pos->pGopHalIns)
            {
                *pCtx = pos->pGopHalIns;
                pos->u32GopChnInsRef++;
                CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    MI_RGN_SRCTYPE2GOPTYPE(4466, enProcessSrcType, enMhalGopType);
    s32Ret = MhalRgnGopCreate(enMhalGopType, u32Id, &pGopIns);
    if (s32Ret)
    {
        CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
        return MI_ERR_RGN_BUSY;
    }
    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnGopSetCmdq(pGopIns, &stMhalCmdqCfg);
    s32Ret = MhalRgnGopActive(pGopIns);
    if (s32Ret)
    {
        MhalRgnGopDestory(pGopIns);
        *pCtx = NULL;
        CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
        return MI_ERR_RGN_BUSY;
    }
    if (&pos->stHalInsList == &g_astRgnHalInsMap[enProcessSrcType].stHalInsList)
    {
        pos = (MI_RGN_DRV_HalInsData_t *)CamOsMemAlloc(sizeof(MI_RGN_DRV_HalInsData_t));
        MI_RGN_BUG_ON(4485, !pos);
        memset(pos, 0, sizeof(MI_RGN_DRV_HalInsData_t));
        CAM_OS_LIST_ADD_TAIL(&pos->stHalInsList, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList);
        pos->u32Id = u32Id;
    }
    pos->u32GopChnInsRef++;
    pos->pGopHalIns = pGopIns;
    *pCtx = pGopIns;
    CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_HalGopGetWeakInstance(mi_rgn_ProcessSourceType_e enProcessSrcType, MI_U32 u32Id, void **pCtx)
{
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;

    CamOsRtMutexLock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id == u32Id)
        {
            if (pos->pGopHalIns)
            {
                *pCtx = pos->pGopHalIns;
                CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);

    return MI_ERR_RGN_BUSY;
}

static MI_S32 _MI_RGN_DRV_HalGopWeakenInstance(mi_rgn_ProcessSourceType_e enProcessSrcType, MI_U32 u32Id,
                                               MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;

    CamOsRtMutexLock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id == u32Id)
        {
            if (pos->pGopHalIns)
            {
                if (pos->u32GopChnInsRef)
                {
                    pos->u32GopChnInsRef--;
                    if (pos->u32GopChnInsRef == 0)
                    {
                        _MI_RGN_DRV_HalDeactiveGop(pstCmdqInt, pos->pGopHalIns);
                        MhalRgnGopDestory(pos->pGopHalIns);
                        pos->pGopHalIns = NULL;
                    }
                }
                CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);

    return MI_ERR_RGN_BUSY;
}

static inline MI_S32 _MI_RGN_DRV_HalCoverWeakenInstance(mi_rgn_ProcessSourceType_e enProcessSrcType, MI_U32 u32Id)
{
    MI_RGN_DRV_HalInsData_t *pos = NULL, *posN = NULL;

    CamOsRtMutexLock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astRgnHalInsMap[enProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id == u32Id)
        {
            if (pos->pCoverHalIns)
            {
                if (pos->u32CoverChnInsRef)
                {
                    pos->u32CoverChnInsRef--;
                    if (pos->u32CoverChnInsRef == 0)
                    {
                        MhalRgnCoverDestory(pos->pCoverHalIns);
                        pos->pCoverHalIns = NULL;
                    }
                }
                CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    CamOsRtMutexUnlock(&g_astRgnHalInsMap[enProcessSrcType].stHalInsHeadDataSem);

    return MI_ERR_RGN_BUSY;
}

static inline MI_S32 _MI_RGN_DRV_HalConfigCover(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo,
                                                MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void *pCoverHalIns)
{
    MI_RGN_DRV_ChPortListData_t *pstChPortListData = NULL;
    MhalRgnCmdqConfig_t stMhalCmdqCfg;
    MhalRgnCoverWindowConfig_t stMhalCoverWinCfg;
    MhalRgnCoverColorConfig_t stMhalColorCfg;
    MhalRgnCoverOnOffConfig_t stMhalOnOffCfg;
    MS_U32 u32WinId = 0;
    MI_U32 u32CoverY = 0;
    MI_U32 u32CoverX = 0;
    MI_U32 u32CoverWid = 0;
    MI_U32 u32CoverHei = 0;

    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnCoverSetCmdq(pCoverHalIns, &stMhalCmdqCfg);
    if (pstCmdInfo->stChnPortAttr.bEnable)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, &pstChPortHeadData->chPortAttachedCoverList, chPortList)
        {
            if (!pstChPortListData->stAttachedChnPortPara.bShow)
            {
                continue;
            }
            u32CoverX = (pstChPortListData->stAttachedChnPortPara.stPoint.u32X * pstCmdInfo->stChnPortAttr.stScreenSize.u32Width
                         + MI_RGN_COVER_COORDINATE / 2)
                        / MI_RGN_COVER_COORDINATE;
            u32CoverY = (pstChPortListData->stAttachedChnPortPara.stPoint.u32Y * pstCmdInfo->stChnPortAttr.stScreenSize.u32Height
                         + MI_RGN_COVER_COORDINATE / 2)
                        / MI_RGN_COVER_COORDINATE;
            u32CoverWid = (pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.stSize.u32Width
                               * pstCmdInfo->stChnPortAttr.stScreenSize.u32Width
                           + MI_RGN_COVER_COORDINATE / 2)
                          / MI_RGN_COVER_COORDINATE;
            u32CoverHei = (pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.stSize.u32Height
                               * pstCmdInfo->stChnPortAttr.stScreenSize.u32Height
                           + MI_RGN_COVER_COORDINATE / 2)
                          / MI_RGN_COVER_COORDINATE;
            if (u32CoverX + u32CoverWid > pstCmdInfo->stChnPortAttr.stScreenSize.u32Width)
            {
                u32CoverWid = pstCmdInfo->stChnPortAttr.stScreenSize.u32Width - u32CoverX;
            }
            if (u32CoverY + u32CoverHei > pstCmdInfo->stChnPortAttr.stScreenSize.u32Height)
            {
                u32CoverHei = pstCmdInfo->stChnPortAttr.stScreenSize.u32Height - u32CoverY;
            }
            stMhalCoverWinCfg.u32WinId = u32WinId;
            stMhalCoverWinCfg.tWinCfg.u16X = u32CoverX;
            stMhalCoverWinCfg.tWinCfg.u16Y = u32CoverY;
            stMhalCoverWinCfg.tWinCfg.u16Width = u32CoverWid;
            stMhalCoverWinCfg.tWinCfg.u16Height = u32CoverHei;
            MhalRgnCoverSetWindow(pCoverHalIns, &stMhalCoverWinCfg);
            stMhalColorCfg.u32WinId = u32WinId;
            stMhalColorCfg.u32Color = pstChPortListData->stAttachedChnPortPara.unPara.stCoverChnPort.u32Color;
            MhalRgnCoverSetColor(pCoverHalIns, &stMhalColorCfg);
            memset(&stMhalOnOffCfg, 0, sizeof(MhalRgnCoverOnOffConfig_t));
            stMhalOnOffCfg.u32WinId = u32WinId;
            stMhalOnOffCfg.bEn = TRUE;
            MhalRgnCoverSetOnOff(pCoverHalIns, &stMhalOnOffCfg);
            u32WinId++;
        }
    }
    for (; u32WinId < pstChPortHeadData->u8CoverHwWinCnt; u32WinId++)
    {
        memset(&stMhalOnOffCfg, 0, sizeof(MhalRgnCoverOnOffConfig_t));
        stMhalOnOffCfg.u32WinId = u32WinId;
        stMhalOnOffCfg.bEn = FALSE;
        MhalRgnCoverSetOnOff(pCoverHalIns, &stMhalOnOffCfg);
    }
    MhalRgnCoverProcess(pCoverHalIns);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_CaculateOverlapRect(const MhalRgnWindowConfig_t *pstRectA, const MhalRgnWindowConfig_t *pstRectB,
                                              MhalRgnWindowConfig_t *pstRectC)
{
    memset(pstRectC, 0, sizeof(MhalRgnWindowConfig_t));
    if (pstRectA->u16X > pstRectB->u16X + pstRectB->u16Width || pstRectB->u16X > pstRectA->u16X + pstRectA->u16Width
        || pstRectA->u16Y > pstRectB->u16Y + pstRectB->u16Height || pstRectB->u16Y > pstRectA->u16Y + pstRectA->u16Height)
    {
        return MI_SUCCESS;
    }
    pstRectC->u16X = MI_RGN_MAX(pstRectA->u16X, pstRectB->u16X);
    pstRectC->u16Y = MI_RGN_MAX(pstRectA->u16Y, pstRectB->u16Y);
    pstRectC->u16Width = MI_RGN_MIN(pstRectA->u16X + pstRectA->u16Width, pstRectB->u16X + pstRectB->u16Width) - pstRectC->u16X;
    pstRectC->u16Height = MI_RGN_MIN(pstRectA->u16Y + pstRectA->u16Height, pstRectB->u16Y + pstRectB->u16Height) - pstRectC->u16Y;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_HalConfigPhyaddr(MS_U32 u32GwinId, MhalRgnGopPixelFormat_e eFormat,
                                                  MhalRgnWindowConfig_t *pstCanvasRect, MhalRgnWindowConfig_t *pstCalRect,
                                                  MS_PHYADDR phySrcAddr, MS_U32 u32Stride,
                                                  MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, void *pGopHalIns)
{
    MI_U32 u32Bits = 0;
    MI_U32 u32BitsGap = 0;
    MI_U32 u32PixelGap = 0;
    MI_U32 u32YOffsetBytes = 0;
    MS_PHYADDR phyCalAddr = 0;
    MhalRgnGopGwinBufferConfig_t stMhalBufferCfg;

    MI_RGN_BUG_ON(4749, pstCalRect->u16X < pstCanvasRect->u16X);
    MI_RGN_BUG_ON(4750, pstCalRect->u16Y < pstCanvasRect->u16Y);
    u32YOffsetBytes = (pstCalRect->u16Y - pstCanvasRect->u16Y) * u32Stride;
    MI_RGN_PIXEL_TO_BITS(4752, eFormat, pstCalRect->u16X - pstCanvasRect->u16X, u32Bits);
    phyCalAddr = MI_RGN_ALIGN_DOWN(phySrcAddr + (u32YOffsetBytes + u32Bits / 8), MI_RGN_GOP_ADDR_ALIGNMENT);
    u32BitsGap = u32Bits - ((MI_U32)phyCalAddr - ((MI_U32)phySrcAddr + u32YOffsetBytes)) * 8;
    MI_RGN_BITS_TO_PIXEL(4757, eFormat, u32BitsGap, u32PixelGap);
    memset(&stMhalBufferCfg, 0, sizeof(MhalRgnGopGwinBufferConfig_t));
    stMhalBufferCfg.u32GwinId = u32GwinId;
    stMhalBufferCfg.u16Xoffset = u32PixelGap;
    stMhalBufferCfg.phyAddr = phyCalAddr;
    MhalRgnGopGwinSetBuffer(pGopHalIns, &stMhalBufferCfg);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_HalConfigGop(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo,
                                       MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, void *pGopHalIns)
{
    MI_RGN_DRV_FrontBufferInfo_t *pFrontBufInfo = NULL;
    MhalRgnGopPaletteTblConfig_t stPaletteTblCfg;
    MhalRgnCmdqConfig_t stMhalCmdqCfg;
    MhalRgnGopGwinPixelFmtConfig_t stMhalPixelFmtCfg;
    MhalRgnGopEncFormatConfig_t stEncFmtCfg;
    MhalRgnWindowConfig_t stSrcWinRect;
    MhalRgnWindowConfig_t stDstWinRect;
    MhalRgnWindowConfig_t stCalWinRect;
    MhalRgnGopGwinWinConfig_t stMhalWinCfg;
    MhalRgnGopGwinOnOffConfig_t stMhalOnOffCfg;
    MhalRgnGopPixelFormat_e eFormat = E_MHAL_GOP_PIXEL_FORMAT_MAX;
    MhalRgnGopStretchWinConfig_t stMhalStretchWinCfg;
    MI_BOOL bSetColor = FALSE;
    MI_U8 i = 0;
    MS_U32 u32GwinId = 0;

    stMhalCmdqCfg.ptCmdqInf = pstCmdqInt;
    MhalRgnGopSetCmdq(pGopHalIns, &stMhalCmdqCfg);
    if (pstCmdInfo->stChnPortAttr.bEnable)
    {
        if (pstChPortHeadData->bUpdatePalette)
        {
            stPaletteTblCfg.u32EntryNum = 256;
            stPaletteTblCfg.ptEntry = g_astRgnGopPlaletteEntry;
            MhalRgnGopSetPaletteTbl(pGopHalIns, &stPaletteTblCfg);
            pstChPortHeadData->bUpdatePalette = FALSE;
        }
        stSrcWinRect.u16X = 0;
        stSrcWinRect.u16Y = 0;
        stSrcWinRect.u16Width = pstCmdInfo->stChnPortAttr.stScreenSize.u32Width;
        stSrcWinRect.u16Height = pstCmdInfo->stChnPortAttr.stScreenSize.u32Height;
        stDstWinRect.u16X = pstCmdInfo->stChnPortAttr.stWindowPoint.u32X;
        stDstWinRect.u16Y = pstCmdInfo->stChnPortAttr.stWindowPoint.u32Y;
        stDstWinRect.u16Width = pstCmdInfo->stChnPortAttr.stWindowSize.u32Width;
        stDstWinRect.u16Height = pstCmdInfo->stChnPortAttr.stWindowSize.u32Height;
        _MI_RGN_DRV_CaculateOverlapRect(&stSrcWinRect, &stDstWinRect, &stCalWinRect);
        stSrcWinRect = stCalWinRect;
        for (i = 0; i < pstChPortHeadData->u8GopHwGwinCnt && stSrcWinRect.u16Width && stSrcWinRect.u16Height; i++)
        {
            pFrontBufInfo = &pstChPortHeadData->pastChnPortGwinInfo[i].stFrontBufferInfo;
            if (!pFrontBufInfo->bShow || _MI_RGN_DRV_CheckCanvasInfoEmpty(&pFrontBufInfo->stFront)
                || pstChPortHeadData->pastChnPortGwinInfo[i].bOff)
            {
                continue;
            }
            stDstWinRect.u16X = pFrontBufInfo->stPoint.u32X;
            stDstWinRect.u16Y = pFrontBufInfo->stPoint.u32Y;
            stDstWinRect.u16Width = pFrontBufInfo->stFront.stSize.u32Width;
            stDstWinRect.u16Height = pFrontBufInfo->stFront.stSize.u32Height;
            if (pstCmdInfo->stChnPortAttr.enType == E_MI_RGN_SRC_TYPE_VENC || pstCmdInfo->stChnPortAttr.enType == E_MI_RGN_SRC_TYPE_JPE)
            {
                MI_RGN_ENCMODE_MI2MHAL(4827, pstCmdInfo->stChnPortAttr.enGopEncMode, stEncFmtCfg.eEncMode);
                MhalRgnGopSetEncMode(pGopHalIns, &stEncFmtCfg);
                stDstWinRect.u16X = stDstWinRect.u16X & 0xFFFE;
                stDstWinRect.u16Y = stDstWinRect.u16Y & 0xFFFE;
                stDstWinRect.u16Width = stDstWinRect.u16Width & 0xFFFE;
                stDstWinRect.u16Height = stDstWinRect.u16Height & 0xFFFE;
            }
            _MI_RGN_DRV_CaculateOverlapRect(&stSrcWinRect, &stDstWinRect, &stCalWinRect);
            if (!stCalWinRect.u16Width || !stCalWinRect.u16Height)
            {
                continue;
            }
            if (!bSetColor)
            {
                _MI_RGN_DRV_HalConfigColor(pFrontBufInfo->stFront.ePixelFmt, pstChPortHeadData->bEnableColorKey,
                                           pstChPortHeadData->u32ColorKeyVal, pGopHalIns);
                bSetColor = TRUE;
            }
            _MI_RGN_DRV_HalConfigAlpha(u32GwinId, &pFrontBufInfo->stOsdAlphaAttr, pGopHalIns);
            MI_RGN_PIXFMT_MI2MHAL(pFrontBufInfo->stFront.ePixelFmt, eFormat);
            stMhalPixelFmtCfg.u32GwinId = u32GwinId;
            stMhalPixelFmtCfg.ePixelFormat = eFormat;
            MhalRgnGopGwinSetPixelFormat(pGopHalIns, &stMhalPixelFmtCfg);
            stMhalWinCfg.u32GwinId = u32GwinId;
            stMhalWinCfg.u32Stride = pFrontBufInfo->stFront.u32Stride;
            stMhalWinCfg.tWinCfg.u16X = stCalWinRect.u16X - stSrcWinRect.u16X;
            stMhalWinCfg.tWinCfg.u16Y = stCalWinRect.u16Y - stSrcWinRect.u16Y;
            stMhalWinCfg.tWinCfg.u16Width = stCalWinRect.u16Width;
            stMhalWinCfg.tWinCfg.u16Height = stCalWinRect.u16Height;
            MhalRgnGopGwinSetWindow(pGopHalIns, &stMhalWinCfg);
            _MI_RGN_DRV_HalConfigPhyaddr(u32GwinId, eFormat, &stDstWinRect, &stCalWinRect, pFrontBufInfo->stFront.phyAddr,
                                         pFrontBufInfo->stFront.u32Stride, pstChPortHeadData, pGopHalIns);
            memset(&stMhalOnOffCfg, 0, sizeof(MhalRgnGopGwinOnOffConfig_t));
            stMhalOnOffCfg.u32GwinId = u32GwinId;
            stMhalOnOffCfg.bEn = TRUE;
            MhalRgnGopGwinSetOnOff(pGopHalIns, &stMhalOnOffCfg);
            u32GwinId++;
        }
    }
    for (i = u32GwinId; i < pstChPortHeadData->u8GopHwGwinCnt; i++)
    {
        memset(&stMhalOnOffCfg, 0, sizeof(MhalRgnGopGwinOnOffConfig_t));
        stMhalOnOffCfg.u32GwinId = i;
        stMhalOnOffCfg.bEn = FALSE;
        MhalRgnGopGwinSetOnOff(pGopHalIns, &stMhalOnOffCfg);
        memset(&stMhalWinCfg, 0, sizeof(MhalRgnGopGwinWinConfig_t));
        stMhalWinCfg.u32GwinId = i;
        MhalRgnGopGwinSetWindow(pGopHalIns, &stMhalWinCfg);
    }
    pstChPortHeadData->stScreenWin = pstCmdInfo->stChnPortAttr.stScreenSize;
    stMhalStretchWinCfg.tSrcWinCfg.u16X = 0;
    stMhalStretchWinCfg.tSrcWinCfg.u16Y = 0;
    stMhalStretchWinCfg.tSrcWinCfg.u16Width = pstChPortHeadData->stScreenWin.u32Width;
    stMhalStretchWinCfg.tSrcWinCfg.u16Height = pstChPortHeadData->stScreenWin.u32Height;
    stMhalStretchWinCfg.tDestWinCfg.u16X = 0;
    stMhalStretchWinCfg.tDestWinCfg.u16Y = 0;
    stMhalStretchWinCfg.tDestWinCfg.u16Width = pstChPortHeadData->stScreenWin.u32Width;
    stMhalStretchWinCfg.tDestWinCfg.u16Height = pstChPortHeadData->stScreenWin.u32Height;
    MhalRgnGopSetBaseWindow(pGopHalIns, &stMhalStretchWinCfg);
    MhalRgnGopProcess(pGopHalIns);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_HalCoverUpdate(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo,
                                                MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    void *pCoverHalIns = NULL;

    if (pstChPortHeadData->u16CoverCnt)
    {
        if (!pstChPortHeadData->pCoverMhalIns)
        {
            _MI_RGN_DRV_HalCoverGetStrongInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId,
                                                  &pstChPortHeadData->pCoverMhalIns);
        }
        pCoverHalIns = pstChPortHeadData->pCoverMhalIns;
        if (pCoverHalIns)
        {
            _MI_RGN_DRV_HalConfigCover(pstChPortHeadData, pstCmdInfo, pstCmdqInt, pCoverHalIns);
        }
    }
    else
    {
        _MI_RGN_DRV_HalCoverGetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, &pCoverHalIns);
        if (pCoverHalIns)
        {
            _MI_RGN_DRV_HalDisableCover(pstChPortHeadData->u8CoverHwWinCnt, pstCmdqInt, pCoverHalIns);
            if (pstChPortHeadData->pCoverMhalIns)
            {
                _MI_RGN_DRV_HalCoverWeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
                pstChPortHeadData->pCoverMhalIns = NULL;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_HalGopUpdate(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo,
                                              MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    void *pGopHalIns = NULL;

    if (pstChPortHeadData->u16OverlayCnt || pstChPortHeadData->u16FbUseCnt || pstCmdInfo->stChnPortAttr.bForceUpdate)
    {
        if (!pstChPortHeadData->pGopMhalIns)
        {
            _MI_RGN_DRV_HalGopGetStrongInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, pstCmdqInt,
                                                &pstChPortHeadData->pGopMhalIns);
        }
        pGopHalIns = pstChPortHeadData->pGopMhalIns;
        if (!pGopHalIns && !pstChPortHeadData->bGopBusy)
        {
            DBG_WRN(4860, "Mod %d dev %d chn %d port %d has no overlay engine or another port uses it, no OSD is drawn\n",
                    pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId,
                    pstCmdInfo->stChnPort.s32PortId);
        }
        pstChPortHeadData->bGopBusy = !pGopHalIns;
        if (pGopHalIns)
        {
            _MI_RGN_DRV_HalConfigGop(pstChPortHeadData, pstCmdInfo, pstCmdqInt, pGopHalIns);
        }
    }
    else
    {
        _MI_RGN_DRV_HalGopGetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, &pGopHalIns);
        if (pGopHalIns)
        {
            _MI_RGN_DRV_HalDisableGop(pstChPortHeadData->u8GopHwGwinCnt, pstCmdqInt, pGopHalIns);
            if (pstChPortHeadData->pGopMhalIns)
            {
                _MI_RGN_DRV_HalGopWeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId,
                                                 pstCmdqInt);
                pstChPortHeadData->pGopMhalIns = NULL;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_MiscUpdate(MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    if (pstChPortHeadData->fpNotifyVsync)
    {
        pstChPortHeadData->fpNotifyVsync(pstChPortHeadData->pVsyncCbPrivateData);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_WindowUpdate(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt,
                                              mi_rgn_PathContext_t *pstCtx)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(&pstCmdInfo->stChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(4984, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    _MI_RGN_DRV_HalCoverUpdate(pstChPortHeadData, pstCmdInfo, pstCmdqInt);
    _MI_RGN_DRV_TryUpdateFrontBufferInfo(pstChPortHeadData, pstCtx);
    _MI_RGN_DRV_HalGopUpdate(pstChPortHeadData, pstCmdInfo, pstCmdqInt);
    _MI_RGN_DRV_MiscUpdate(pstChPortHeadData, pstCmdInfo);
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static inline MI_S32 _MI_RGN_DRV_EnterChannelPort(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType,
                                                  MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    void *pHalIns = NULL;

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(5008, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    _MI_RGN_DRV_HalGopGetWeakInstance(enType, s32ProcessSourceId, &pHalIns);
    if (pHalIns)
    {
        _MI_RGN_DRV_HalActiveGop(pstCmdqInt, pHalIns);
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static inline MI_S32 _MI_RGN_DRV_LeaveChannelPort(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType,
                                                  MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    void *pHalIns = NULL;

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(5032, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    _MI_RGN_DRV_HalGopGetWeakInstance(enType, s32ProcessSourceId, &pHalIns);
    if (pHalIns)
    {
        _MI_RGN_DRV_HalDeactiveGop(pstCmdqInt, pHalIns);
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_DRV_CloseGwin(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId,
                                    MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChPortHeadData = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    void *pGopHalIns = NULL;

    s32ErrorCode = _MI_RGN_DRV_GetChnPortListHead(pstChnPort, &pstChPortHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(5056, "Get ch port List fail.\n");
        return s32ErrorCode;
    }
    CamOsRtMutexLock(&pstChPortHeadData->gstBlankinglock);
    _MI_RGN_DRV_HalGopGetWeakInstance(enType, s32ProcessSourceId, &pGopHalIns);
    if (pGopHalIns)
    {
        _MI_RGN_DRV_HalActiveGop(cmdinf, pGopHalIns);
        _MI_RGN_DRV_HalDisableGop(pstChPortHeadData->u8GopHwGwinCnt, cmdinf, pGopHalIns);
        if (pstChPortHeadData->pGopMhalIns)
        {
            _MI_RGN_DRV_HalGopWeakenInstance(enType, s32ProcessSourceId, cmdinf);
            pstChPortHeadData->pGopMhalIns = NULL;
        }
    }
    CamOsRtMutexUnlock(&pstChPortHeadData->gstBlankinglock);

    return s32ErrorCode;
}

static MI_U32 _MI_RGN_DRV_GetCmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    return MI_RGN_CMDQ_SIZE;
}

static MI_S32 _MI_RGN_DRV_DoClearWqAndFrontBuffer(MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead)
{
    MI_U8 i = 0;
    MI_RGN_DRV_ChPorHeadData_t *pstChnPortListHead = NULL;

    MI_RGN_BUG_ON(5088, !pstHashMapHead);

    pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsRtMutexLock(&pstChnPortListHead->gstBlankinglock);
    MI_RGN_STATE_TO_HW(5093, pstChnPortListHead);
    for (i = 0; i < pstChnPortListHead->u8GopHwGwinCnt; i++)
    {
        _MI_RGN_DRV_DestroyUnusedCanvas(pstChnPortListHead->pastChnPortSwGwinInfo[i].pstCvsLhd);
        memset(&pstChnPortListHead->pastChnPortSwGwinInfo[i].stOsdAlphaAttr, 0, sizeof(MI_RGN_OsdAlphaAttr_t));
        memset(&pstChnPortListHead->pastChnPortSwGwinInfo[i].stPoint, 0, sizeof(MI_RGN_Point_t));
        pstChnPortListHead->pastChnPortSwGwinInfo[i].bShow = FALSE;
        pstChnPortListHead->pastChnPortSwGwinInfo[i].u8OsdCnt = 0;
        pstChnPortListHead->pastChnPortSwGwinInfo[i].bUpdate = FALSE;
    }
    memset(pstChnPortListHead->pastChnPortGwinInfo, 0, sizeof(MI_RGN_DRV_ChnPortGwinInfo_t) * pstChnPortListHead->u8GopHwGwinCnt);
    CamOsRtMutexUnlock(&pstChnPortListHead->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_ForceClearCanvasChnPortData(MI_RGN_DRV_ChPorHeadData_t *pstChPortListHead)
{
    MI_U8 i = 0;
    MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd = NULL, *pstCvsToRefLdN = NULL;
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;

    MI_RGN_BUG_ON(5116, !pstChPortListHead);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCvsToRefLd, pstCvsToRefLdN, &pstChPortListHead->stCanvasChnPortData.canvasToRefCntBusyList,
                                    canvasToRefCntList)
    {
        CAM_OS_LIST_DEL(&pstCvsToRefLd->canvasToRefCntList);
        CAM_OS_LIST_ADD_TAIL(&pstCvsToRefLd->canvasToRefCntList, &pstChPortListHead->stCanvasChnPortData.canvasToRefCntPendingList);
        pstChPortListHead->stCanvasChnPortData.u8PendingCnt++;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCvsToRefLd, pstCvsToRefLdN, &pstChPortListHead->stCanvasChnPortData.canvasToRefCntPendingList,
                                    canvasToRefCntList)
    {
        CAM_OS_LIST_DEL(&pstCvsToRefLd->canvasToRefCntList);
        CAM_OS_LIST_ADD_TAIL(&pstCvsToRefLd->canvasToRefCntList, &pstChPortListHead->stCanvasChnPortData.canvasToRefCntFreeList);
        pstChPortListHead->stCanvasChnPortData.u8PendingCnt--;
        for (i = 0; i < pstChPortListHead->u8GopHwGwinCnt; i++)
        {
            pstCanvasLd = pstCvsToRefLd->astCvs[i].pstCanvasListData;
            if (!pstCanvasLd)
            {
                continue;
            }
            CamOsTsemDown(&pstCvsToRefLd->astCvs[i].pstCanvasListHead->stCanvasListSem);
            pstCanvasLd->u16HwUsingCnt--;
            pstCanvasLd->u16SwUsingCnt--;
            if (pstCanvasLd->u16SwUsingCnt == 0)
            {
                _MI_RGN_DRV_DelCanvas(pstCanvasLd);
                pstCvsToRefLd->astCvs[i].pstCanvasListHead->u16CanvasCnt--;
            }
            CamOsTsemUp(&pstCvsToRefLd->astCvs[i].pstCanvasListHead->stCanvasListSem);
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_CheckCanvasRefListDataFree(MI_RGN_DRV_CanvasChnPortData_t *pstCanvasChnPortData)
{
    MI_RGN_DRV_CanvasToRefCntListData_t *pstCvsToRefLd = NULL;
    MI_U8 i = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCvsToRefLd, &pstCanvasChnPortData->canvasToRefCntBusyList, canvasToRefCntList)
    {
        for (i = 0; i < MI_RGN_MAX_GWIN_NUM; i++)
        {
            if (pstCvsToRefLd->astCvs[i].pstCanvasListData)
            {
                return MI_ERR_RGN_BUSY;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_ResetChnPortHeadData(MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChnPortListHead = NULL;
    MhalRgnChipCapConfig_t stMhalChipCapCfg;

    MI_RGN_BUG_ON(5176, !pstHashMapHead);

    pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    MI_RGN_BUG_ON(5178, pstChnPortListHead->u16CoverCnt);
    MI_RGN_BUG_ON(5179, pstChnPortListHead->u16OverlayCnt);
    MI_RGN_BUG_ON(5180, pstChnPortListHead->u16FbUseCnt);
    pstChnPortListHead->pGopMhalIns = NULL;
    pstChnPortListHead->pCoverMhalIns = NULL;
    pstChnPortListHead->fpNotifyVsync = NULL;
    pstChnPortListHead->pVsyncCbPrivateData = NULL;
    memset(&stMhalChipCapCfg, 0, sizeof(MhalRgnChipCapConfig_t));
    MI_RGN_MODID2GOPTYPE(5186, pstHashMapHead->stChnPort.eModId, stMhalChipCapCfg.eGopType);
    stMhalChipCapCfg.eCapType = E_MHAL_RGN_CHIP_GOP_COLORKEY_SUPPORT;
    MhalRgnGetChipCapability(&stMhalChipCapCfg);
    pstChnPortListHead->bEnableColorKey = stMhalChipCapCfg.u32OutData;
    pstChnPortListHead->u32ColorKeyVal = g_u32ColorKeyMask | MI_RGN_COLOR_KEY_VAL;
    MI_RGN_STATE_TO_HW(5191, pstChnPortListHead);
    pstChnPortListHead->u32RefCvsOutCnt = 0;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DoClearHashmapNormal(MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChnPortListHead = NULL;

    MI_RGN_BUG_ON(5199, !pstHashMapHead);

    pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsRtMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (_MI_RGN_DRV_CheckCanvasRefListDataFree(&pstChnPortListHead->stCanvasChnPortData) != MI_SUCCESS)
    {
        CamOsRtMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_BUSY;
    }
    _MI_RGN_DRV_ResetChnPortHeadData(pstHashMapHead);
    _MI_RGN_DRV_ForceClearCanvasChnPortData(pstChnPortListHead);
    CamOsRtMutexUnlock(&pstChnPortListHead->gstBlankinglock);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_DRV_DoClearHashmapTimeout(MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_DRV_ChPorHeadData_t *pstChnPortListHead = NULL;

    MI_RGN_BUG_ON(5222, !pstHashMapHead);

    pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsRtMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pCoverMhalIns)
    {
        _MI_RGN_DRV_HalDisableCover(pstChnPortListHead->u8CoverHwWinCnt, NULL, pstChnPortListHead->pCoverMhalIns);
    }
    if (pstChnPortListHead->pGopMhalIns)
    {
        _MI_RGN_DRV_HalActiveGop(NULL, pstChnPortListHead->pGopMhalIns);
        _MI_RGN_DRV_HalDisableGop(pstChnPortListHead->u8GopHwGwinCnt, NULL, pstChnPortListHead->pGopMhalIns);
        _MI_RGN_DRV_HalDeactiveGop(NULL, pstChnPortListHead->pGopMhalIns);
    }
    _MI_RGN_DRV_ResetChnPortHeadData(pstHashMapHead);
    _MI_RGN_DRV_ForceClearCanvasChnPortData(pstChnPortListHead);
    CamOsRtMutexUnlock(&pstChnPortListHead->gstBlankinglock);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DRV_ForEachHashMapHead(MI_S32 (*fpDoHashMapHeadNormal)(MI_RGN_DRV_HashMapHeadData_t *),
                                             MI_S32 (*fpDoHashMapHeadTimeout)(MI_RGN_DRV_HashMapHeadData_t *))
{
    MI_S32 i = 0;
    MI_RGN_DRV_HashMapHeadData_t *pstHashMapHead = NULL;
    struct MI_RGN_HeadDataTempList_s *pstTempListData = NULL, *pos = NULL, *posN = NULL;
    struct CamOsListHead_t stTempListHead;

    CAM_OS_INIT_LIST_HEAD(&stTempListHead);
    CamOsRtMutexLock(&g_headDataSem);
    for (i = 0; i < MI_RGN_MAX_CHANNEL; i++)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, i)
        {
            pstTempListData = (struct MI_RGN_HeadDataTempList_s *)CamOsMemAlloc(sizeof(struct MI_RGN_HeadDataTempList_s));
            mi_rgn_MemAllocCnt((MI_VIRT)pstTempListData, sizeof(struct MI_RGN_HeadDataTempList_s), TRUE);
            MI_RGN_BUG_ON(5267, !pstTempListData);
            memset(pstTempListData, 0, sizeof(struct MI_RGN_HeadDataTempList_s));
            pstTempListData->pstHashMapHead = pstHashMapHead;
            CAM_OS_LIST_ADD_TAIL(&pstTempListData->stList, &stTempListHead);
        }
    }
    CamOsRtMutexUnlock(&g_headDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &stTempListHead, stList)
    {
        if (fpDoHashMapHeadNormal(pos->pstHashMapHead) == MI_SUCCESS)
        {
            CAM_OS_LIST_DEL(&pos->stList);
            mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
            CamOsMemRelease(pos);
        }
    }
    if (!CAM_OS_LIST_EMPTY(&stTempListHead))
    {
        CamOsMsSleep(500);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &stTempListHead, stList)
        {
            if (fpDoHashMapHeadTimeout)
            {
                fpDoHashMapHeadTimeout(pos->pstHashMapHead);
            }
            CAM_OS_LIST_DEL(&pos->stList);
            mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
            CamOsMemRelease(pos);
        }
    }

    return MI_SUCCESS;
}

static void *_MI_RGN_DRV_BufWorkThread(void *arg)
{
    do
    {
        CamOsConditionTimedWait(&g_bufWorkQCond, !CAM_OS_LIST_EMPTY(&g_bufWorkQ), 100);
        _MI_RGN_DRV_FlushWork(NULL);
    } while (CamOsThreadShouldStop() != CAM_OS_OK);

    return NULL;
}

MI_S32 MI_RGN_DRV_InitBufWork(void)
{
    CamOsThreadAttrb_t stAttr = {0};

    stAttr.nPriority = 98;
    stAttr.nStackSize = 3072;
    stAttr.szName = "RGN BUF WQ";
    CamOsTsemInit(&g_bufDoWorkSem, 1);
    CamOsConditionInit(&g_bufWorkQCond);
    g_pstBufOptWorkThread = NULL;
    CamOsThreadCreate(&g_pstBufOptWorkThread, &stAttr, _MI_RGN_DRV_BufWorkThread, NULL);
    if (!g_pstBufOptWorkThread)
    {
        DBG_EXIT_ERR(5334, "create_singlethread_workqueue error.\n");
        CamOsConditionDeinit(&g_bufWorkQCond);
        CamOsTsemDeinit(&g_bufDoWorkSem);
        return MI_ERR_RGN_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_DeinitBufWork(void)
{
    _MI_RGN_DRV_FlushWork(NULL);
    _MI_RGN_DRV_ForEachHashMapHead(_MI_RGN_DRV_DoClearWqAndFrontBuffer, NULL);
    CamOsThreadStop(g_pstBufOptWorkThread);
    CamOsConditionDeinit(&g_bufWorkQCond);
    CamOsTsemDeinit(&g_bufDoWorkSem);

    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_GetInstance(mi_rgn_WindowManger_t *pstWm, mi_rgn_BufferManager_t *pstBm, mi_rgn_CanvasManager_t *pstCm)
{
    mi_rgn_BufferManager_t stBm = {
        .fpBufferAlloc = _MI_RGN_DRV_MisysBufAlloc,
        .fpBufferDel = _MI_RGN_DRV_MisysBufDel,
        .fpCalStride = _MI_RGN_DRV_CalPixelStride,
        .fpBufferSetColorKeyMask = _MI_RGN_DRV_BufSetColorKeyMask,
    };
    mi_rgn_WindowManger_t stWm = {
        .fpSetPalette = _MI_RGN_DRV_WindowSetPalette,
        .fpGetPalette = _MI_RGN_DRV_WindowGetPalette,
        .fpGetCapability = _MI_RGN_DRV_GetCapability,
        .fpGetModTypeCapability = _MI_RGN_DRV_GetModTypeCapability,
        .fpCreate = _MI_RGN_DRV_WindowCreate,
        .fpDestroy = _MI_RGN_DRV_WindowDestroy,
        .fpSetAttr = _MI_RGN_DRV_WindowSetAttr,
        .fpGetAttr = _MI_RGN_DRV_WindowGetattr,
        .fpGetChPort = _MI_RGN_DRV_WindowGetChnPort,
        .fpBlitOsdFrontBuffer = _MI_RGN_DRV_WindowBlitosdFrontBuffer,
        .fpCheckFrontBufferBusy = _MI_RGN_DRV_WindowCheckFrontBufferBusy,
        .fpGetFrontBuffer = _MI_RGN_DRV_GetFrontBufferInfo,
        .fpGetChnPortInfo = _MI_RGN_DRV_GetChnportinfo,
        .fpDisplayOnOff = _MI_RGN_DRV_SetDispOnOff,
        .fpUpdate = _MI_RGN_DRV_WindowUpdate,
        .fpDone = _MI_RGN_DRV_BufDone,
        .fpSetColorKey = _MI_RGN_DRV_SetColorKey,
        .fpDebugRgnWin = _MI_RGN_DRV_WinCalDebug,
        .fpSetRealtimeFilp = _MI_RGN_DRV_WindowSetRealtimeFilp,
        .fpSetMaxCanvasNum = _MI_RGN_DRV_SetMaxCanvasNum,
        .fpOnline = _MI_RGN_DRV_EnterChannelPort,
        .fpOffline = _MI_RGN_DRV_LeaveChannelPort,
        .fpUpdateFbInfo = _MI_RGN_DRV_UpdateFrontBuffer,
        .fpClearFbInfo = _MI_RGN_DRV_ClearFrontBuffer,
        .fpNotifyFbVsync = _MI_RGN_DRV_NotifyVsync,
        .fpCloseGwin = _MI_RGN_DRV_CloseGwin,
        .fpGetCmdqSize = _MI_RGN_DRV_GetCmdqSize,
    };
    mi_rgn_CanvasManager_t stCm = {
        .fpCreateCanvasHead = _MI_RGN_DRV_CreateCanvasListHead,
        .fpDestroyCanvasHead = _MI_RGN_DRV_DestroyCanvasListHead,
        .fpGetCanvas = _MI_RGN_DRV_GetCanvas,
        .fpDiscardUserCanvas = _MI_RGN_DRV_DiscardUserCanvas,
        .fpSyncCanvas = _MI_RGN_DRV_SyncCanvas,
        .fpUpdateCanvas = _MI_RGN_DRV_UpdateCanvas,
        .fpLimitCanvasNum = _MI_RGN_DRV_LimitCanvasNum,
        .fpDestroyUnusedCanvas = _MI_RGN_DRV_DestroyUnusedCanvas,
    };

    MI_RGN_BUG_ON(5362, !pstWm);
    MI_RGN_BUG_ON(5363, !pstBm);
    MI_RGN_BUG_ON(5364, !pstCm);

    memcpy(pstWm, &stWm, sizeof(mi_rgn_WindowManger_t));
    memcpy(pstBm, &stBm, sizeof(mi_rgn_BufferManager_t));
    memcpy(pstCm, &stCm, sizeof(mi_rgn_CanvasManager_t));

    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_Init(void)
{
    MI_S32 s32Ref = 0;

    s32Ref = CamOsAtomicIncReturn(&g_atInitDrvRefCnt);
    if (s32Ref > 1)
    {
        CamOsAtomicDecReturn(&g_atInitDrvRefCnt);
        return MI_ERR_RGN_BUSY;
    }

    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_Deinit(void)
{
    MI_S32 s32Ref = 0;

    if (CamOsAtomicRead(&g_atInitDrvRefCnt) == 0)
    {
        return MI_ERR_RGN_BUSY;
    }
    s32Ref = CamOsAtomicDecReturn(&g_atInitDrvRefCnt);
    if (s32Ref != 0)
    {
        return MI_ERR_RGN_BUSY;
    }
    _MI_RGN_DRV_ForEachHashMapHead(_MI_RGN_DRV_DoClearHashmapNormal, _MI_RGN_DRV_DoClearHashmapTimeout);
    _MI_RGN_DRV_HalClearInstance();

    return MI_SUCCESS;
}

MI_S32 MI_RGN_DRV_SetEnv(void)
{
    CamOsRtMutexInit(&g_headDataSem);
    CamOsRtMutexInit(&g_bufWorkQSem);
    CamOsTsemInit(&g_canvasPoolSem, 1);
    CAM_OS_HASH_INIT(g_rgnChnHashMap);
    _MI_RGN_DRV_HalSetEnv();

    return MI_SUCCESS;
}
