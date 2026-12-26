#ifndef _IMPL_RGN_MI_RGN_COMBINE_H_
#define _IMPL_RGN_MI_RGN_COMBINE_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_state.h"

struct CamOsListHead_t;

typedef enum
{
    E_MI_RGN_COMBINE_TYPE_FRONT_BUF = 0,
    E_MI_RGN_COMBINE_TYPE_COVER_MAP_TOTAL_REBUILD = 1,
    E_MI_RGN_COMBINE_TYPE_COVER_MAP_DIRTY_REBUILD = 2,
    E_MI_RGN_COMBINE_TYPE_MAX = 3,
} MI_RGN_COMBINE_Type_e;

typedef enum
{
    E_MI_RGN_COMBINE_BUF_OPTTYPE_INIT = 0,
    E_MI_RGN_COMBINE_BUF_OPTTYPE_BLIT = 1,
    E_MI_RGN_COMBINE_BUF_OPTTYPE_FILL_RECT = 2,
    E_MI_RGN_COMBINE_BUF_OPTTYPE_FILL_POLY = 3,
    E_MI_RGN_COMBINE_BUF_OPTTYPE_OVERLAY = 4,
    E_MI_RGN_COMBINE_BUF_OPTTYPE_NULL = 5,
} MI_RGN_COMBINE_BufOptType_e;

struct MI_RGN_COMBINE_SwGwinInfo_s
{
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow;
    MI_BOOL bUpdate;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_COMBINE_SwGwinInfo_s MI_RGN_COMBINE_SwGwinInfo_t;

struct MI_RGN_COMBINE_SwBufInfo_s
{
    mi_rgn_BufListHeadData_t *pstBufLhd;
    MI_RGN_COMBINE_SwGwinInfo_t stSwGwinInfo;
};

typedef struct MI_RGN_COMBINE_SwBufInfo_s MI_RGN_COMBINE_SwBufInfo_t;

struct MI_RGN_COMBINE_ChnPortSwBufInfo_s
{
    MI_RGN_STATE_ChnPortState_e eState;
    MI_U32 u32RewindCnt;
    MI_U8 u8Num;
    MI_RGN_COMBINE_SwBufInfo_t *pastSwBufInfo;
};

typedef struct MI_RGN_COMBINE_ChnPortSwBufInfo_s MI_RGN_COMBINE_ChnPortSwBufInfo_t;

struct MI_RGN_COMBINE_ChnPortManger_s
{
    MI_S32 (*fpSetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpDestroy)(MI_RGN_WIN_HANDLER);
};

typedef struct MI_RGN_COMBINE_ChnPortManger_s MI_RGN_COMBINE_ChnPortManger_t;

struct MI_RGN_COMBINE_ChnPortListData_s
{
    struct CamOsListHead_t stChnPortList;
    MI_U8 u8Id;
    MI_RGN_ChnPort_t stAttachedChnPort;
    MI_RGN_ChnPortParam_t stAttachedChnPortPara;
    MI_RGN_Attr_t stRgnAttr;
    mi_rgn_BufListHeadData_t *pstBufLhd;
    MI_RGN_COMBINE_SwBufInfo_t *pstSwBufInfo;
    MI_RGN_COMBINE_ChnPortManger_t stFpOps;
};

typedef struct MI_RGN_COMBINE_ChnPortListData_s MI_RGN_COMBINE_ChnPortListData_t;

struct MI_RGN_COMBINE_CoverMapTotalInitData_s
{
    MI_BOOL bFlipCoverMap;
    MI_RGN_Size_t stScreenSize;
    MI_RGN_BlockSize_e eCommonBlkSize;
    MHAL_RGN_MffMapBlockSize_e eCoverMapBlkSize;
};

typedef struct MI_RGN_COMBINE_CoverMapTotalInitData_s MI_RGN_COMBINE_CoverMapTotalInitData_t;

struct MI_RGN_COMBINE_CoverMapDirtyInitData_s
{
    MI_BOOL bFlipCoverMap;
    MI_RGN_Size_t stScreenSize;
    MI_RGN_BlockSize_e eCommonBlkSize;
    MHAL_RGN_MffMapBlockSize_e eCoverMapBlkSize;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListDataFrom;
    MI_RGN_ChnPortParam_t *pstChnPortParaTo;
};

typedef struct MI_RGN_COMBINE_CoverMapDirtyInitData_s MI_RGN_COMBINE_CoverMapDirtyInitData_t;

struct MI_RGN_COMBINE_FrontBufInitData_s
{
    MI_U32 u32OsdCnt;
    MI_U8 u8HwGwinCnt;
    MI_U16 u16FbUseCnt;
    MI_BOOL bOverlay;
};

typedef struct MI_RGN_COMBINE_FrontBufInitData_s MI_RGN_COMBINE_FrontBufInitData_t;

struct MI_RGN_COMBINE_InitData_s
{
    MI_RGN_COMBINE_Type_e eType;
    struct CamOsListHead_t *pstListHead;
    CamOsMutex_t *pstChnPortMutex;
    MI_RGN_ChnPort_t stChnPort;
    union
    {
        MI_RGN_COMBINE_FrontBufInitData_t stFrontBufInitData;
        MI_RGN_COMBINE_CoverMapTotalInitData_t stCoverMapTotalInitData;
        MI_RGN_COMBINE_CoverMapDirtyInitData_t stCoverMapDirtyInitData;
    };
};

typedef struct MI_RGN_COMBINE_InitData_s MI_RGN_COMBINE_InitData_t;

MI_S32 MI_RGN_COMBINE_Start(MI_RGN_COMBINE_InitData_t *pstInitData, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo);

MI_S32 MI_RGN_COMBINE_QueueWork(void);

MI_S32 MI_RGN_COMBINE_FlushWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo);

MI_S32 MI_RGN_COMBINE_Init(void);

MI_S32 MI_RGN_COMBINE_Deinit(void);

MI_S32 MI_RGN_COMBINE_SetEnv(void);

MI_S32 MI_RGN_COMBINE_Rmmod(void);

MI_BOOL MI_RGN_COMBINE_CheckBlend(MI_BOOL bOverlay, struct CamOsListHead_t *pstListHead);

#endif
