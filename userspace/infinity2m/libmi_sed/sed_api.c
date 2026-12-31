#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sed_datatype.h"
#include "mi_vdf_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_md.h"
#include "mi_od.h"
#include "mi_sed.h"
#include "mi_sys.h"
#include "mi_vdf.h"
#include "mi_venc.h"
#include "mi_vg.h"

typedef struct _MI_SED_ChnRes_s
{
    MI_U32 u32ChnId;
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_S32 s32TargetChn[8];
    MI_U32 u32RoiMask[8]; /* the regions switched on at each target */
    MI_SED_DetectorAttr_t stAttr;
    MI_U8 u8RegionNum;
    MDOBJ_t stRegion[256];
    MI_U32 u32RectCount;
    MI_SED_Rect_t stRect[16];
    pthread_t threadWork;
    pthread_mutex_t cond_mutex;
    pthread_cond_t cond;
    struct timeval curr_time;
    struct timespec wake_time;
} _MI_SED_ChnRes_t;

typedef struct _MI_SED_ModRes_s
{
    MI_BOOL bInit;
    _MI_SED_ChnRes_t stChnRes[64];
} _MI_SED_ModRes_t;

typedef struct MI_SED_FdaOutputDataDesr_s
{
    float *pfBBox;
    float *pfScores;
    float *pDectCount;
    float *detectionClasses;
} MI_SED_FdaOutputDataDesc_t;

typedef struct _MI_SED_DetBox_s
{
    float x1;
    float y1;
    float x2;
    float y2;
    float score;
    float detectionClasses;
} _MI_SED_DetBox_t;

typedef struct _MI_SED_ROIBox_s
{
    _MI_SED_DetBox_t stDetBox[16];
} _MI_SED_ROIBox_t;

typedef struct _MI_SED_CNN_ROITrack_s
{
    MI_S32 s32IOUHitHistCnt;
    MI_BOOL bROIExitInCurFrame;
    _MI_SED_DetBox_t stLastDetBox;
} _MI_SED_CNN_ROITrack_t;

typedef struct _MI_SED_CNNClassTracker_s
{
    MI_S32 s32ROITrackCNT;
    _MI_SED_CNN_ROITrack_t stROITrack[16];
} _MI_SED_CNNClassTracker_t;

typedef struct _MI_SED_CNN_AllROITrackHistInfo_s
{
    _MI_SED_CNNClassTracker_t stClassTrackerArray[6];
} _MI_SED_CNN_AllROITrackHistInfo_t;

typedef struct _MI_SED_IOUInfo_s
{
    MI_S32 s32HighestIOUIdx;
    MI_FLOAT fHighestIOUVal;
} _MI_SED_IOUInfo_t;

typedef struct _MI_SED_IOUParam_s
{
    MI_FLOAT fIOUSigmaLow;
    MI_FLOAT fIOUSigmaHigh;
    MI_FLOAT fIOUDynmaicStatio;
    MI_FLOAT fIOUStaticStatio;
    MI_S32 s32IOUMinSize;
    MI_S32 s32IOUMaxSize;
    MI_S32 s32max_id;
    MI_S32 s32track_id;
} _MI_SED_IOUParam_t;

typedef struct MI_SED_CNNObjDetectAttr_s
{
} MI_SED_CNNObjDetectAttr_t;

#define SED_ASSERT(line, cond)                                                      \
    do                                                                              \
    {                                                                               \
        if (!(cond))                                                                \
            __assert_fail(#cond, "sed_api.c", line, __PRETTY_FUNCTION__);           \
    } while (0)

#define SED_MSG(color, level, line, ...)                                            \
    do                                                                              \
    {                                                                               \
        printf("\033[1;" color "m[SED " level "]:%s[%d]: ", __FUNCTION__, line);    \
        printf(__VA_ARGS__);                                                        \
        printf("\033[0m");                                                          \
    } while (0)

#define SED_ERR(line, ...) SED_MSG("31", "ERR", line, __VA_ARGS__)
#define SED_WRN(line, ...) SED_MSG("33", "WRN", line, __VA_ARGS__)
#define SED_INFO(line, ...) SED_MSG("37", "INFO", line, __VA_ARGS__)

static _MI_SED_ModRes_t stModRes;
static MI_SED_CNNObjDetectAttr_t _astCNNObjDetectAttr[16];
static _MI_SED_CNN_AllROITrackHistInfo_t stAllROITrackHistInfo;
static _MI_SED_IOUParam_t stIOUParam;

static MI_S32 _MI_SED_VerifyAttr(MI_SED_DetectorAttr_t *pstAttr)
{
    SED_ASSERT(200, pstAttr);
    if (pstAttr->stInputAttr.u32FrameRateNum == 0)
    {
        SED_ERR(204, "Input frame rate is zero\n");
        return MI_ERR_SED_ILLEGAL_PARAM;
    }
    if (pstAttr->stInputAttr.u32Width == 0 || pstAttr->stInputAttr.u32Height == 0)
    {
        SED_ERR(211, "Input frame resolution(%u,%u) is invalid\n", pstAttr->stInputAttr.u32Width,
            pstAttr->stInputAttr.u32Height);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }
    if ((pstAttr->stInputAttr.u32Width & 15) != 0 || (pstAttr->stInputAttr.u32Height & 3) != 0)
    {
        SED_ERR(218, "Input frame width(%u) should be 16 pixels align, height(%u) be 4 pixels align\n",
            pstAttr->stInputAttr.u32Width, pstAttr->stInputAttr.u32Height);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }
    if (pstAttr->stInputAttr.stInputPort.eModId != E_MI_MODULE_ID_DIVP &&
        pstAttr->stInputAttr.stInputPort.eModId != E_MI_MODULE_ID_VPE)
    {
        SED_ERR(224, "Input module only support divp and vpe, curr module[%d]\n",
            pstAttr->stInputAttr.stInputPort.eModId);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }
    if (pstAttr->stAlgoAttr.eType > E_MI_MOTIONDETECT_ALGOPARAM)
    {
        SED_ERR(230, "Alog Attr type(%u) error \n", pstAttr->stAlgoAttr.eType);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }
    if (pstAttr->stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM &&
        pstAttr->stAlgoAttr.stCNNObjDetectAlgo.u32MaxVariableBufSize == 0)
    {
        SED_ERR(237, "stCNNObjDetectAlgo.u32MaxVariableBufSize == 0 \n");
        return MI_ERR_SED_ILLEGAL_PARAM;
    }
    return 0;
}

static MI_S32 _MI_SED_TransResultToRect(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_U32 dest_index;
    MI_U32 src_index;

    SED_ASSERT(247, pstChnRes);
    if (pstChnRes->u8RegionNum == 0)
    {
        for (dest_index = 0; dest_index < SED_MAX_ROI_NUM_PER_CHN; dest_index++)
        {
            pstChnRes->stRect[dest_index].u32Left = 0;
            pstChnRes->stRect[dest_index].u32Top = 0;
            pstChnRes->stRect[dest_index].u32Width = 0;
            pstChnRes->stRect[dest_index].u32Height = 0;
        }
    }
    else
    {
        for (src_index = 0; src_index < (pstChnRes->u8RegionNum - 1); src_index++)
        {
            for (dest_index = 0; dest_index < ((pstChnRes->u8RegionNum - src_index) - 1); dest_index++)
            {
                if ((pstChnRes->stRegion[dest_index + 1].u32Area) > pstChnRes->stRegion[dest_index].u32Area)
                {
                    MDOBJ_t tmp = pstChnRes->stRegion[dest_index + 1];
                    pstChnRes->stRegion[dest_index + 1] = pstChnRes->stRegion[dest_index];
                    pstChnRes->stRegion[dest_index] = tmp;
                }
            }
        }
        for (src_index = 0; src_index < (pstChnRes->u8RegionNum - 1); src_index++)
        {
            for (dest_index = src_index + 1; dest_index < pstChnRes->u8RegionNum; dest_index++)
            {
                if (pstChnRes->stRegion[src_index].u16Left <= pstChnRes->stRegion[dest_index].u16Left &&
                    pstChnRes->stRegion[src_index].u16Right >= pstChnRes->stRegion[dest_index].u16Right &&
                    pstChnRes->stRegion[src_index].u16Top <= pstChnRes->stRegion[dest_index].u16Top &&
                    pstChnRes->stRegion[src_index].u16Bottom >= pstChnRes->stRegion[dest_index].u16Bottom)
                {
                    pstChnRes->stRegion[dest_index].u16Left = 0;
                    pstChnRes->stRegion[dest_index].u16Right = 0;
                    pstChnRes->stRegion[dest_index].u16Top = 0;
                    pstChnRes->stRegion[dest_index].u16Bottom = 0;
                    pstChnRes->stRegion[dest_index].u32Area = 0;
                }
            }
        }
        dest_index = 0;
        for (src_index = 0; dest_index < SED_MAX_ROI_NUM_PER_CHN && src_index < pstChnRes->u8RegionNum; src_index++)
        {
            if (pstChnRes->stRegion[src_index].u32Area != 0)
            {
                pstChnRes->stRect[dest_index].u32Left = pstChnRes->stRegion[src_index].u16Left;
                pstChnRes->stRect[dest_index].u32Top = pstChnRes->stRegion[src_index].u16Top;
                pstChnRes->stRect[dest_index].u32Width = pstChnRes->stRegion[src_index].u16Right
                    - pstChnRes->stRegion[src_index].u16Left;
                pstChnRes->stRect[dest_index].u32Height = pstChnRes->stRegion[src_index].u16Bottom
                    - pstChnRes->stRegion[src_index].u16Top;
                dest_index++;
            }
        }
        while (dest_index < SED_MAX_ROI_NUM_PER_CHN)
        {
            pstChnRes->stRect[dest_index].u32Left = 0;
            pstChnRes->stRect[dest_index].u32Top = 0;
            pstChnRes->stRect[dest_index].u32Width = 0;
            pstChnRes->stRect[dest_index].u32Height = 0;
            dest_index++;
        }
    }
    return 0;
}

static MI_S32 _MI_SED_GetVDFResult(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_VDF_Result_t stVdfResult;
    MI_S32 fgRegionNum = 0;

    SED_ASSERT(343, pstChnRes);
    memset(&stVdfResult, 0, sizeof(MI_VDF_Result_t));
    stVdfResult.enWorkMode = E_MI_VDF_WORK_MODE_MD;
    s32Ret = MI_VDF_GetResult(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, &stVdfResult, 0);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (stVdfResult.stMdResult.u8Enable == 0)
    {
        return MI_ERR_SED_NOT_ENABLE;
    }
    fgRegionNum = stVdfResult.stMdResult.pstMdResultObj->u8RegionNum;
    pstChnRes->u8RegionNum = fgRegionNum;
    if (fgRegionNum != 0)
    {
        memcpy(pstChnRes->stRegion, stVdfResult.stMdResult.pstMdResultObj->astRegion, fgRegionNum * sizeof(MDOBJ_t));
    }
    MI_VDF_PutResult(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, &stVdfResult);
    s32Ret = _MI_SED_TransResultToRect(pstChnRes);
    return s32Ret;
}

static MI_FLOAT _MI_SED_IntstOverUnion(_MI_SED_DetBox_t *box1, _MI_SED_DetBox_t *box2)
{
    MI_FLOAT minx1 = box1->x1;
    MI_FLOAT maxx1 = box1->x2;
    MI_FLOAT miny1 = box1->y1;
    MI_FLOAT maxy1 = box1->y2;
    MI_FLOAT minx2 = box2->x1;
    MI_FLOAT maxx2 = box2->x2;
    MI_FLOAT miny2 = box2->y1;
    MI_FLOAT maxy2 = box2->y2;

    if (minx1 > maxx2 || maxx1 < minx2 || miny1 > maxy2 || maxy1 < miny2)
    {
        return 0;
    }
    else
    {
        MI_FLOAT dx = (maxx2 < maxx1 ? maxx2 : maxx1) - (minx2 > minx1 ? minx2 : minx1);
        MI_FLOAT dy = (maxy2 < maxy1 ? maxy2 : maxy1) - (miny2 > miny1 ? miny2 : miny1);
        MI_FLOAT area1 = (maxx1 - minx1) * (maxy1 - miny1);
        MI_FLOAT area2 = (maxx2 - minx2) * (maxy2 - miny2);
        MI_FLOAT inter = dx * dy;
        MI_FLOAT uni = (area1 + area2) - inter;
        MI_FLOAT IoU = inter / uni;
        return IoU;
    }
}

static void _MI_SED_HighestIOU(_MI_SED_CNN_ROITrack_t *pstCNNROITrack, _MI_SED_ROIBox_t *pstROIBox,
    _MI_SED_IOUInfo_t *pstIOUInfo)
{
    float iou = 0;
    float highest = 0;
    MI_S32 s32index = -1;
    MI_S32 s32idx;

    for (s32idx = 0; s32idx < SED_MAX_ROI_NUM_PER_CHN; s32idx++)
    {
        iou = _MI_SED_IntstOverUnion(&pstCNNROITrack->stLastDetBox, &pstROIBox->stDetBox[s32idx]);
        if (iou > highest)
        {
            highest = iou;
            s32index = s32idx;
        }
    }
    pstIOUInfo->s32HighestIOUIdx = s32index;
    pstIOUInfo->fHighestIOUVal = highest;
}

static void _MI_SED_CheckAction(_MI_SED_ROIBox_t *pstROIBox,
    _MI_SED_CNN_AllROITrackHistInfo_t *pstAllROITrackHistInfo, _MI_SED_ROIBox_t *pstOutROIBox)
{
    MI_U32 u32ROIIdx = 0;
    MI_U32 u32Idx = 0;
    MI_U32 u32ClassIdx = 0;
    MI_U32 u32FinishIdx = 0;
    MI_S32 s32ClassBoxCNT = 0;
    _MI_SED_IOUInfo_t stIOUInfo;
    _MI_SED_CNN_ROITrack_t *pstCNNROITrack;
    _MI_SED_CNNClassTracker_t *pstCNNClassTracker;
    _MI_SED_ROIBox_t stClassBox;
    _MI_SED_ROIBox_t stFinishROIBox;

    memset(&stClassBox, 0, sizeof(_MI_SED_ROIBox_t));
    memset(&stFinishROIBox, 0, sizeof(_MI_SED_ROIBox_t));
    for (u32ClassIdx = 1; u32ClassIdx <= 5; u32ClassIdx++)
    {
        pstCNNClassTracker = &pstAllROITrackHistInfo->stClassTrackerArray[u32ClassIdx];
        for (u32Idx = 0; pstCNNClassTracker->s32ROITrackCNT > u32Idx; u32Idx++)
        {
            pstCNNROITrack = &pstCNNClassTracker->stROITrack[u32Idx];
            pstCNNROITrack->bROIExitInCurFrame = 1;
        }
    }
    for (u32ClassIdx = 1; u32ClassIdx <= 5; u32ClassIdx++)
    {
        memset(&stClassBox, 0, sizeof(_MI_SED_ROIBox_t));
        pstCNNClassTracker = &pstAllROITrackHistInfo->stClassTrackerArray[u32ClassIdx];
        s32ClassBoxCNT = 0;
        for (u32ROIIdx = 0; u32ROIIdx < SED_MAX_ROI_NUM_PER_CHN; u32ROIIdx++)
        {
            if (pstROIBox->stDetBox[u32ROIIdx].detectionClasses == (float)u32ClassIdx)
            {
                memcpy(&stClassBox.stDetBox[s32ClassBoxCNT], &pstROIBox->stDetBox[u32ROIIdx], sizeof(_MI_SED_DetBox_t));
                s32ClassBoxCNT++;
            }
        }
        if (s32ClassBoxCNT == 0)
        {
            continue;
        }
        for (u32Idx = 0; pstCNNClassTracker->s32ROITrackCNT > u32Idx; u32Idx++)
        {
            pstCNNROITrack = &pstCNNClassTracker->stROITrack[u32Idx];
            _MI_SED_HighestIOU(pstCNNROITrack, &stClassBox, &stIOUInfo);
            SED_ASSERT(490, s32ClassBoxCNT >= 0);
            if (stIOUInfo.s32HighestIOUIdx == -1)
            {
                continue;
            }
            if (stIOUInfo.s32HighestIOUIdx >= 0 && stIOUInfo.fHighestIOUVal >= stIOUParam.fIOUDynmaicStatio)
            {
                if (stIOUInfo.fHighestIOUVal < stIOUParam.fIOUStaticStatio)
                {
                    memcpy(&pstCNNROITrack->stLastDetBox, &stClassBox.stDetBox[stIOUInfo.s32HighestIOUIdx],
                        sizeof(_MI_SED_DetBox_t));
                }
                pstCNNROITrack->s32IOUHitHistCnt++;
                for (u32ROIIdx = stIOUInfo.s32HighestIOUIdx; (s32ClassBoxCNT - 1) > u32ROIIdx; u32ROIIdx++)
                {
                    stClassBox.stDetBox[u32ROIIdx] = stClassBox.stDetBox[u32ROIIdx + 1];
                }
                memset(&stClassBox.stDetBox[s32ClassBoxCNT - 1], 0, sizeof(_MI_SED_DetBox_t));
                s32ClassBoxCNT -= 1;
                pstCNNROITrack->bROIExitInCurFrame = 0;
            }
        }
        for (u32Idx = 0; s32ClassBoxCNT > u32Idx && pstCNNClassTracker->s32ROITrackCNT <= 15; u32Idx++)
        {
            pstCNNROITrack = &pstCNNClassTracker->stROITrack[pstCNNClassTracker->s32ROITrackCNT];
            pstCNNROITrack->s32IOUHitHistCnt = 1;
            memcpy(&pstCNNROITrack->stLastDetBox, &stClassBox.stDetBox[u32Idx], sizeof(_MI_SED_DetBox_t));
            pstCNNClassTracker->s32ROITrackCNT++;
            pstCNNROITrack->bROIExitInCurFrame = 0;
        }
    }
    for (u32ClassIdx = 1; u32ClassIdx <= 5; u32ClassIdx++)
    {
        MI_U32 curentTrackedROICnt = 0;
        pstCNNClassTracker = &pstAllROITrackHistInfo->stClassTrackerArray[u32ClassIdx];
        for (u32Idx = 0; pstCNNClassTracker->s32ROITrackCNT > u32Idx; u32Idx++)
        {
            pstCNNROITrack = &pstCNNClassTracker->stROITrack[u32Idx];
            if (pstCNNROITrack->bROIExitInCurFrame == 0)
            {
                if (curentTrackedROICnt != u32Idx)
                {
                    memcpy(&pstCNNClassTracker->stROITrack[curentTrackedROICnt],
                        &pstCNNClassTracker->stROITrack[u32Idx], sizeof(_MI_SED_CNN_ROITrack_t));
                }
                curentTrackedROICnt++;
            }
        }
        pstCNNClassTracker->s32ROITrackCNT = curentTrackedROICnt;
        for (u32Idx = 0; pstCNNClassTracker->s32ROITrackCNT > u32Idx; u32Idx++)
        {
            pstCNNROITrack = &pstCNNClassTracker->stROITrack[u32Idx];
            if (pstCNNROITrack->s32IOUHitHistCnt > stIOUParam.s32IOUMinSize)
            {
                memcpy(&stFinishROIBox.stDetBox[u32FinishIdx], &pstCNNROITrack->stLastDetBox, sizeof(_MI_SED_DetBox_t));
                u32FinishIdx++;
            }
        }
    }
    *pstOutROIBox = stFinishROIBox;
}

static void _MI_SED_SetVencParam(_MI_SED_ChnRes_t *pstChnRes, MI_S32 targetChn, MI_U32 *pu32RoiMask)
{
    MI_S32 s32Ret;
    MI_U32 i;
    MI_VENC_RoiCfg_t stRoi;
    MI_U32 vencChn_width = 0;
    MI_U32 vencChn_height = 0;
    MI_VENC_RuntimeRes_t stRuntimeRes;

    SED_ASSERT(586, pstChnRes);
    SED_ASSERT(587, targetChn >= 0 && targetChn < VENC_MAX_CHN_NUM);
    memset(&stRuntimeRes, 0, sizeof(MI_VENC_RuntimeRes_t));
    s32Ret = MI_VENC_GetRuntimeRes(targetChn, &stRuntimeRes);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR(596, "MI_VENC_GetRuntimeRes error [0x%x]\n", s32Ret);
    }
    MI_U32 sedChn_width = pstChnRes->stAttr.stInputAttr.u32Width;
    MI_U32 sedChn_height = pstChnRes->stAttr.stInputAttr.u32Height;
    vencChn_width = stRuntimeRes.u32Width;
    vencChn_height = stRuntimeRes.u32Height;
    pstChnRes->u32RectCount = 0;
    for (i = 0; i < SED_MAX_ROI_NUM_PER_CHN; i++)
    {
        memset(&stRoi, 0, sizeof(MI_VENC_RoiCfg_t));
        stRoi.bEnable = 1;
        stRoi.u32Index = i;
        if (pstChnRes->stRect[i].u32Width != 0 && pstChnRes->stRect[i].u32Height != 0)
        {
            stRoi.stRect.u32Left = (pstChnRes->stRect[i].u32Left * vencChn_width / sedChn_width) & 0xfffe;
            stRoi.stRect.u32Top = (pstChnRes->stRect[i].u32Top * vencChn_height / sedChn_height) & 0xfffe;
            stRoi.stRect.u32Width = (pstChnRes->stRect[i].u32Width * vencChn_width / sedChn_width) & 0xfffe;
            stRoi.stRect.u32Height = (pstChnRes->stRect[i].u32Height * vencChn_height / sedChn_height) & 0xfffe;
            stRoi.stRect.u32Left &= ~63;
            stRoi.stRect.u32Top &= ~63;
            stRoi.stRect.u32Width = (stRoi.stRect.u32Width + 63) & ~63;
            stRoi.stRect.u32Height = (stRoi.stRect.u32Height + 63) & ~63;
            if (vencChn_width < (stRoi.stRect.u32Left + stRoi.stRect.u32Width))
            {
                stRoi.stRect.u32Width = (vencChn_width - stRoi.stRect.u32Left) & ~63;
            }
            if (vencChn_height < (stRoi.stRect.u32Top + stRoi.stRect.u32Height))
            {
                stRoi.stRect.u32Height = (vencChn_height - stRoi.stRect.u32Top) & ~63;
            }
        }
        if (stRoi.stRect.u32Width == 0 || stRoi.stRect.u32Height == 0)
        {
            stRoi.bEnable = 0;
        }
        stRoi.bAbsQp = 0;
        stRoi.s32Qp = pstChnRes->stAttr.stTargetAttr.s32RltQp;
        if (stRoi.bEnable == 0)
        {
            if ((*pu32RoiMask & (1 << i)) != 0)
            {
                s32Ret = MI_VENC_SetRoiCfg(targetChn, &stRoi);
                if (s32Ret == MI_SUCCESS)
                {
                    *pu32RoiMask &= ~(1 << i);
                }
            }
        }
        else
        {
            s32Ret = MI_VENC_SetRoiCfg(targetChn, &stRoi);
            if (s32Ret != MI_SUCCESS)
            {
                SED_ERR(653, "Set ROI error[0x%x]\n", s32Ret);
            }
            else
            {
                *pu32RoiMask |= 1 << i;
            }
        }
        if (pstChnRes->stRect[i].u32Width != 0)
        {
            pstChnRes->u32RectCount = i + 1;
        }
    }
}

/* Call it with cond_mutex held, so that the thread does not switch them on again. */
static void _MI_SED_ClearVencRoi(_MI_SED_ChnRes_t *pstChnRes, int target)
{
    MI_VENC_RoiCfg_t stRoi;
    MI_U32 i;

    memset(&stRoi, 0, sizeof(MI_VENC_RoiCfg_t));
    for (i = 0; i < SED_MAX_ROI_NUM_PER_CHN; i++)
    {
        if ((pstChnRes->u32RoiMask[target] & (1 << i)) != 0)
        {
            stRoi.u32Index = i;
            MI_VENC_SetRoiCfg(pstChnRes->s32TargetChn[target], &stRoi);
        }
    }
    pstChnRes->u32RoiMask[target] = 0;
}

static void _MI_SED_ClearAllVencRoi(_MI_SED_ChnRes_t *pstChnRes)
{
    int i;

    for (i = 0; i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
    {
        _MI_SED_ClearVencRoi(pstChnRes, i);
    }
}

static MI_S32 _MI_SED_BindYUVtoVDF(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_U32 u32Framerate = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;

    SED_ASSERT(674, pstChnRes);
    stSrcChnPort = pstChnRes->stAttr.stInputAttr.stInputPort;
    stDstChnPort.eModId = E_MI_MODULE_ID_VDF;
    stDstChnPort.u32ChnId = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32PortId = 0;
    u32Framerate = (pstChnRes->stAttr.stInputAttr.u32FrameRateDen << 16) |
                   pstChnRes->stAttr.stInputAttr.u32FrameRateNum;
    s32Ret = MI_SYS_BindChnPort(&stSrcChnPort, &stDstChnPort, u32Framerate, u32Framerate);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR(687, "Bind error[0x%x], Src:Mod(%d)Chn(%u)Dev(%u)Port(%u), Dst:Mod(%d)Chn(%u)Dev(%u)Port(%u)\n",
            s32Ret, stSrcChnPort.eModId, stSrcChnPort.u32ChnId, stSrcChnPort.u32DevId, stSrcChnPort.u32PortId,
                stDstChnPort.eModId, stDstChnPort.u32ChnId, stDstChnPort.u32DevId, stDstChnPort.u32PortId);
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_SED_UnBindYUVtoVDF(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;

    SED_ASSERT(701, pstChnRes);
    stSrcChnPort = pstChnRes->stAttr.stInputAttr.stInputPort;
    stDstChnPort.eModId = E_MI_MODULE_ID_VDF;
    stDstChnPort.u32ChnId = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32PortId = 0;
    s32Ret = MI_SYS_UnBindChnPort(&stSrcChnPort, &stDstChnPort);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR(713, "UnBind error[0x%x], Src:Mod(%d)Chn(%u)Dev(%u)Port(%u), Dst:Mod(%d)Chn(%u)Dev(%u)Port(%u)\n",
            s32Ret, stSrcChnPort.eModId, stSrcChnPort.u32ChnId, stSrcChnPort.u32DevId, stSrcChnPort.u32PortId,
                stDstChnPort.eModId, stDstChnPort.u32ChnId, stDstChnPort.u32DevId, stDstChnPort.u32PortId);
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_SED_CreateVDFChn(_MI_SED_ChnRes_t *pstChnRes, MI_VDF_CHANNEL vdfChn)
{
    MI_VDF_ChnAttr_t stVdfAttr;
    MI_S32 s32Ret;

    SED_ASSERT(724, pstChnRes);
    if (vdfChn > 8 || vdfChn < 0)
    {
        SED_ASSERT(726, !"invalid vdf channel");
    }
    memset(&stVdfAttr, 0, sizeof(MI_VDF_ChnAttr_t));
    stVdfAttr.enWorkMode = E_MI_VDF_WORK_MODE_MD;
    stVdfAttr.stMdAttr.u8Enable = 1;
    stVdfAttr.stMdAttr.u8MdBufCnt = 4;
    stVdfAttr.stMdAttr.u8VDFIntvl = 0;
    stVdfAttr.stMdAttr.ccl_ctrl.u16InitAreaThr = 8;
    stVdfAttr.stMdAttr.ccl_ctrl.u16Step = 2;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.width = pstChnRes->stAttr.stInputAttr.u32Width;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.height = pstChnRes->stAttr.stInputAttr.u32Height;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.color = 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.stride = pstChnRes->stAttr.stInputAttr.u32Width;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.mb_size = MDMB_MODE_MB_8x8;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.sad_out_ctrl = MDSAD_OUT_CTRL_8BIT_SAD;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.num = 4;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[0].x = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[0].y = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[1].x = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Width - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[1].y = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[2].x = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[2].y = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Height - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[3].x = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Width - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[3].y = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Height - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode = MDALG_MODE_SAD;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.sensitivity = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u8Sensitivity;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.learn_rate = 2000;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.md_thr = 16;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max = 0;
    s32Ret = MI_VDF_CreateChn(vdfChn, &stVdfAttr);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR(757, "Create VDF channel error[0x%x]\n", s32Ret);
    }
    return s32Ret;
}

static MI_S32 _MI_SED_DestoryVDFChn(MI_VDF_CHANNEL vdfChn)
{
    MI_S32 s32Ret = MI_VDF_DestroyChn(vdfChn);

    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR(768, "Destory VDF channel error[0x%x]\n", s32Ret);
    }
    return s32Ret;
}

static MI_S32 _MI_SED_CNNObjDetectInit(_MI_SED_ChnRes_t *pstChnRes)
{
    return E_MI_ERR_NOT_SUPPORT;
}

static MI_S32 _MI_SED_CNNObjDetectDeinit(MI_SED_CHN SedChn)
{
    return E_MI_ERR_NOT_SUPPORT;
}

static void _MI_SED_CNNObjDoTrack(_MI_SED_ChnRes_t *pstChnRes, MI_SED_FdaOutputDataDesc_t *pstFdaOutputData)
{
}

static MI_S32 _MI_SED_InferenceFDANetwork(_MI_SED_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t stBufInfo)
{
    return E_MI_ERR_NOT_SUPPORT;
}

static MI_S32 _MI_SED_DoCNNObjDetect(_MI_SED_ChnRes_t *pstChnRes)
{
    return E_MI_ERR_NOT_SUPPORT;
}

void _MI_SED_WorkThread(void *arg)
{
    _MI_SED_ChnRes_t *pstChnRes = (_MI_SED_ChnRes_t *)arg;
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    int i = 0;

    SED_ASSERT(1120, pstChnRes);
    SED_ASSERT(1121, pstChnRes->bCreate);
    while (pstChnRes->bCreate)
    {
        if (pstChnRes->bStart == 0)
        {
            pthread_mutex_lock(&pstChnRes->cond_mutex);
            gettimeofday(&pstChnRes->curr_time, NULL);
            pstChnRes->wake_time.tv_sec = pstChnRes->curr_time.tv_sec + 1;
            pstChnRes->wake_time.tv_nsec = pstChnRes->curr_time.tv_usec * 1000;
            pthread_cond_timedwait(&pstChnRes->cond, &pstChnRes->cond_mutex, &pstChnRes->wake_time);
            pthread_mutex_unlock(&pstChnRes->cond_mutex);
        }
        else
        {
            if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
            {
                s32Ret = _MI_SED_GetVDFResult(pstChnRes);
            }
            else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
            {
                s32Ret = E_MI_ERR_NOT_SUPPORT;
            }
            if (s32Ret != MI_SUCCESS)
            {
                usleep(10000);
                continue;
            }
            pthread_mutex_lock(&pstChnRes->cond_mutex);
            for (i = 0; pstChnRes->bStart != 0 && i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
            {
                if (pstChnRes->s32TargetChn[i] == -1)
                {
                    continue;
                }
                _MI_SED_SetVencParam(pstChnRes, pstChnRes->s32TargetChn[i], &pstChnRes->u32RoiMask[i]);
            }
            pthread_mutex_unlock(&pstChnRes->cond_mutex);
        }
    }
}

static void _MI_SED_ClearChn(_MI_SED_ChnRes_t *pstChnRes)
{
    int i;

    memset(pstChnRes, 0, sizeof(_MI_SED_ChnRes_t));
    for (i = 0; i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
    {
        pstChnRes->s32TargetChn[i] = -1;
    }
}

static MI_S32 _MI_SED_Init(void)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    int i;
    int j;

    memset(&stModRes, 0, sizeof(_MI_SED_ModRes_t));
    for (i = 0; i < SED_MAX_CHN_NUM; i++)
    {
        for (j = 0; j < SED_MAX_TARGET_CHN_NUM_PER_CHN; j++)
        {
            stModRes.stChnRes[i].s32TargetChn[j] = -1;
        }
    }
    s32Ret = MI_VDF_Init();
    if (s32Ret != MI_SUCCESS && s32Ret != E_MI_ERR_INITED)
    {
        SED_ERR(1176, "Init VDF error[0x%x]\n", s32Ret);
        return s32Ret;
    }
    return 0;
}

static MI_S32 _MI_SED_Uninit(void)
{
    MI_S32 s32Ret = MI_VDF_Uninit();

    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR(1189, "Uninit VDF error[0x%x]\n", s32Ret);
        return s32Ret;
    }
    return 0;
}

MI_S32 MI_SED_GetRect(MI_SED_CHN SedChn, MI_SED_RectInfo_t *pstRectInfo)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_SED_RectInfo_t stRectInfo;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        SED_ERR(1207, "MI_ERR_SED_UNEXIST\n");
        return MI_ERR_SED_UNEXIST;
    }
    stRectInfo.u32RectCount = pstChnRes->u32RectCount;
    memcpy(stRectInfo.stRect, pstChnRes->stRect, sizeof(MI_SED_Rect_t) * SED_MAX_ROI_NUM_PER_CHN);
    *pstRectInfo = stRectInfo;
    return 0;
}

MI_S32 MI_SED_CreateChn(MI_SED_CHN SedChn, MI_SED_DetectorAttr_t *pstAttr)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }
    if (pstAttr == NULL)
    {
        return MI_ERR_SED_NULL_PTR;
    }
    s32Ret = _MI_SED_VerifyAttr(pstAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (stModRes.bInit == 0)
    {
        s32Ret = _MI_SED_Init();
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        stModRes.bInit = 1;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 1)
    {
        return MI_ERR_SED_EXIST;
    }
    pstChnRes->stAttr = *pstAttr;
    pthread_cond_init(&pstChnRes->cond, NULL);
    pthread_mutex_init(&pstChnRes->cond_mutex, NULL);
    pstChnRes->bCreate = 1;
    pstChnRes->u32ChnId = SedChn;
    if (pstAttr->stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_CreateVDFChn(pstChnRes, pstAttr->stAlgoAttr.stIveObjDetectAlgo.u32VdfChn);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR(1265, "Create VDF channel error[0x%x]\n", s32Ret);
            _MI_SED_ClearChn(pstChnRes);
            return s32Ret;
        }
        pthread_create(&pstChnRes->threadWork, NULL, (void *)_MI_SED_WorkThread, pstChnRes);
    }
    else if (pstAttr->stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
    {
        s32Ret = E_MI_ERR_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_SED_DestroyChn(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    int i;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        SED_WRN(1306, "MI_ERR_VENC_INVALID_CHNID \n");
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        SED_WRN(1313, "MI_ERR_SED_UNEXIST \n");
        return MI_ERR_SED_UNEXIST;
    }
    if (pstChnRes->bStart != 0)
    {
        s32Ret = MI_SED_StopDetector(SedChn);
        if (s32Ret == E_MI_ERR_NOT_INIT)
        {
            SED_WRN(1322, "maybe someone called MI_VDF_Uninit \n");
        }
        else if (s32Ret != MI_SUCCESS)
        {
            SED_ERR(1326, "MI_SED_StopDetector error[0x%x]\n", s32Ret);
        }
    }
    pstChnRes->bCreate = 0;
    pthread_mutex_lock(&pstChnRes->cond_mutex);
    pthread_cond_signal(&pstChnRes->cond);
    pthread_mutex_unlock(&pstChnRes->cond_mutex);
    pthread_join(pstChnRes->threadWork, NULL);
    _MI_SED_ClearAllVencRoi(pstChnRes);
    if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_DestoryVDFChn(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn);
        if (s32Ret == E_MI_ERR_NOT_INIT)
        {
            SED_WRN(1342, "maybe someone called MI_VDF_Uninit \n");
        }
        else if (s32Ret != MI_SUCCESS)
        {
            SED_ERR(1346, "_MI_SED_DestoryVDFChn error[0x%x]\n", s32Ret);
        }
        SED_INFO(1348, "finish _MI_SED_DestoryVDFChn\n");
    }
    else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
    {
        s32Ret = E_MI_ERR_NOT_SUPPORT;
    }
    pthread_cond_destroy(&pstChnRes->cond);
    pthread_mutex_destroy(&pstChnRes->cond_mutex);
    _MI_SED_ClearChn(pstChnRes);
    for (i = 0; i < SED_MAX_CHN_NUM; i++)
    {
        if (stModRes.stChnRes[i].bCreate == 1)
        {
            return 0;
        }
    }
    _MI_SED_Uninit();
    stModRes.bInit = 0;
    return 0;
}

MI_S32 MI_SED_StartDetector(MI_SED_CHN SedChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        SED_ERR(1391, "MI_ERR_SED_UNEXIST\n");
        return MI_ERR_SED_UNEXIST;
    }
    if (pstChnRes->bStart == 1)
    {
        SED_ERR(1396, "MI_ERR_SED_CHN_NOT_STOPED\n");
        return MI_ERR_SED_CHN_NOT_STOPED;
    }
    if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_BindYUVtoVDF(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        s32Ret = MI_VDF_Run(0);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR(1409, "Run VDF error[0x%x]\n", s32Ret);
            MI_VDF_Uninit();
            return s32Ret;
        }
        s32Ret = MI_VDF_EnableSubWindow(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, 0, 0, 1);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = _MI_SED_UnBindYUVtoVDF(pstChnRes);
            return s32Ret;
        }
    }
    else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
    {
        SED_INFO(1423, "in E_MI_FDFR_ALGOPARAM\n");
    }
    pstChnRes->bStart = 1;
    pthread_mutex_lock(&pstChnRes->cond_mutex);
    pthread_cond_signal(&pstChnRes->cond);
    pthread_mutex_unlock(&pstChnRes->cond_mutex);
    return 0;
}

MI_S32 MI_SED_StopDetector(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        return MI_ERR_SED_UNEXIST;
    }
    if (pstChnRes->bStart == 0)
    {
        return MI_ERR_SED_CHN_NOT_STARTED;
    }
    if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = MI_VDF_Stop(0);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR(1454, "MI_VDF_Stop error[0x%x]\n", s32Ret);
        }
        s32Ret = MI_VDF_EnableSubWindow(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, 0, 0, 0);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        s32Ret = _MI_SED_UnBindYUVtoVDF(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    pthread_mutex_lock(&pstChnRes->cond_mutex);
    pstChnRes->bStart = 0;
    _MI_SED_ClearAllVencRoi(pstChnRes);
    pthread_mutex_unlock(&pstChnRes->cond_mutex);
    return 0;
}

MI_S32 MI_SED_AttachToVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    int i = 0;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if ((MI_U32)TargetChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        return MI_ERR_SED_UNEXIST;
    }
    pthread_mutex_lock(&pstChnRes->cond_mutex);
    for (i = 0; i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
    {
        if (pstChnRes->s32TargetChn[i] == -1)
        {
            pstChnRes->u32RoiMask[i] = 0;
            pstChnRes->s32TargetChn[i] = TargetChn;
            pthread_mutex_unlock(&pstChnRes->cond_mutex);
            return 0;
        }
    }
    pthread_mutex_unlock(&pstChnRes->cond_mutex);
    return E_MI_ERR_BUSY;
}

MI_S32 MI_SED_DetachFromVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    int i = 0;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if ((MI_U32)TargetChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        return MI_ERR_SED_UNEXIST;
    }
    pthread_mutex_lock(&pstChnRes->cond_mutex);
    for (i = 0; i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
    {
        if (TargetChn == pstChnRes->s32TargetChn[i])
        {
            _MI_SED_ClearVencRoi(pstChnRes, i);
            pstChnRes->s32TargetChn[i] = -1;
            pthread_mutex_unlock(&pstChnRes->cond_mutex);
            return 0;
        }
    }
    pthread_mutex_unlock(&pstChnRes->cond_mutex);
    return E_MI_ERR_ILLEGAL_PARAM;
}
