#ifndef _MI_RGN_PASS_H_
#define _MI_RGN_PASS_H_

typedef struct MI_RGN_PASS_BufManagerOps_s MI_RGN_PASS_BufManagerOps_t;
typedef struct MI_RGN_PASS_BufManager_s MI_RGN_PASS_BufManager_t;
typedef struct MI_RGN_PASS_BufToRefCntListData_s MI_RGN_PASS_BufToRefCntListData_t;
typedef struct mi_rgn_BufListData_s mi_rgn_BufListData_t;
typedef struct mi_rgn_BufListHeadData_s mi_rgn_BufListHeadData_t;
typedef struct mi_rgn_PathContext_s mi_rgn_PathContext_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype_internal.h"

struct MI_RGN_PASS_BufToRefCntListData_s
{
    struct CamOsListHead_t stBufToRefCntList;
    struct
    {
        mi_rgn_BufListData_t *pstBufLd;
        mi_rgn_BufListHeadData_t *pstBufLhd;
    } astBuf[13];
    void *pTask;
};

typedef struct MI_RGN_PASS_BufToRefCntListData_s MI_RGN_PASS_BufToRefCntListData_t;

struct MI_RGN_PASS_BufManagerOps_s
{
    MI_S32 (*fpEnqueueRefBuf)(struct MI_RGN_PASS_BufManager_s *, mi_rgn_PathContext_t *, MI_RGN_PASS_BufToRefCntListData_t **);
    MI_S32 (*fpDequeueRefBuf)(struct MI_RGN_PASS_BufManager_s *, mi_rgn_PathContext_t *, MI_RGN_PASS_BufToRefCntListData_t **);
    MI_S32 (*fpCheckBufRefLdFree)(struct MI_RGN_PASS_BufManager_s *);
    MI_S32 (*fpForceClearBuf)(struct MI_RGN_PASS_BufManager_s *);
    MI_S32 (*fpGetRewindBufToRefCntLd)(struct MI_RGN_PASS_BufManager_s *, MI_RGN_PASS_BufToRefCntListData_t *, MI_RGN_PASS_BufToRefCntListData_t **);
};

typedef struct MI_RGN_PASS_BufManagerOps_s MI_RGN_PASS_BufManagerOps_t;

struct MI_RGN_PASS_BufManager_s
{
    struct CamOsListHead_t stBufToRefCntBusyList;
    struct CamOsListHead_t stBufToRefCntPendingList;
    struct CamOsListHead_t stBufToRefCntFreeList;
    MI_RGN_PASS_BufToRefCntListData_t astBufToRefCnt[8];
    const MI_RGN_PASS_BufManagerOps_t *pstBufManagerOps;
    MI_U8 u8PendingCnt;
    MI_U8 u8PendingThreshold;
    MI_U32 u32EnqueueCnt;
    MI_U32 u32DequeueCnt;
};

typedef struct MI_RGN_PASS_BufManager_s MI_RGN_PASS_BufManager_t;

MI_S32 MI_RGN_PASS_InitBufManager(MI_RGN_PASS_BufManager_t *pstBufManager);

MI_S32 MI_RGN_PASS_HoldOnBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType, mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bUnGet, mi_rgn_BufListData_t **ppstBufLd);

MI_S32 MI_RGN_PASS_RewindBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType, MI_RGN_PASS_BufToRefCntListData_t *pstLastBufToRefLd, MI_BOOL bUnGet);

MI_S32 MI_RGN_PASS_GiveUpBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType, MI_BOOL bBothDec);

#endif
