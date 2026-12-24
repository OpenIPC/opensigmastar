#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>
#include <time.h>

#include "mi_sed_datatype.h"
#include "mi_sed_internal.h"

#define VENC_MAX_CHN_NUM (33)

#define ALIGN_DOWN(x, align) ((x) & ~((align) - 1))
#define ALIGN_UP(x, align)   (((x) + ((align) - 1)) & ~((align) - 1))

#define MIN(a, b) (((a) > (b)) ? (b) : (a))
#define MAX(a, b) (((a) < (b)) ? (b) : (a))

#define SED_ERR(fmt, args...)                                           \
    do                                                                  \
    {                                                                   \
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, __LINE__); \
        printf(fmt, ##args);                                            \
        printf("\033[0m");                                              \
    } while (0)

#define SED_WRN(fmt, args...)                                           \
    do                                                                  \
    {                                                                   \
        printf("\033[1;33m[SED WRN]:%s[%d]: ", __FUNCTION__, __LINE__); \
        printf(fmt, ##args);                                            \
        printf("\033[0m");                                              \
    } while (0)

#define SED_INFO(fmt, args...)                                           \
    do                                                                   \
    {                                                                    \
        printf("\033[1;37m[SED INFO]:%s[%d]: ", __FUNCTION__, __LINE__); \
        printf(fmt, ##args);                                             \
        printf("\033[0m");                                               \
    } while (0)

struct _MI_SED_MotionDetectAttr_s
{
    MI_IVE_HANDLE iveHandle;
    MI_IVE_SrcImage_t iveSrc;
    MI_IVE_DstMemInfo_t iveHist;
};

typedef struct _MI_SED_MotionDetectAttr_s _MI_SED_MotionDetectAttr_t;

struct _MI_SED_ChnRes_s
{
    CamOsMutex_t semLock;
    MI_U32 u32ChnId;
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_S32 s32TargetChn[8];
    MI_SED_DetectorAttr_t stAttr;
    MI_U8 u8RegionNum;
    MDOBJ_t stRegion[256];
    MI_U32 u32RectCount;
    MI_SED_Rect_t stRect[16];
    _MI_SED_MotionDetectAttr_t stMotionDetectAttr;
    MI_IVE_SrcImage_t stiveLastImg;
    MI_VENC_SmartDetInfo_t stSmartDetInfo;
    CamOsThread threadWork;
    CamOsMutex_t cond_mutex;
    CamOsCondition_t cond;
    CamOsTimespec_t curr_time;
    CamOsTimespec_t wake_time;
};

typedef struct _MI_SED_ChnRes_s _MI_SED_ChnRes_t;

struct _MI_SED_ModRes_s
{
    MI_BOOL bInit;
    _MI_SED_ChnRes_t stChnRes[64];
    MI_DBG_LEVEL_e eDebugLevel;
    MI_BOOL bNeedReInitVDF;
};

typedef struct _MI_SED_ModRes_s _MI_SED_ModRes_t;

struct _MI_SED_DetBox_s
{
    float x1;
    float y1;
    float x2;
    float y2;
    float score;
    float detectionClasses;
};

typedef struct _MI_SED_DetBox_s _MI_SED_DetBox_t;

struct _MI_SED_FdaOutputDataDesr_s
{
    float *pfBBox;
    float *pfScores;
    float *pDectCount;
    float *detectionClasses;
};

typedef struct _MI_SED_FdaOutputDataDesr_s _MI_SED_FdaOutputDataDesc_t;

struct _MI_SED_ROIBox_s
{
    _MI_SED_DetBox_t stDetBox[SED_MAX_ROI_NUM_PER_CHN];
};

typedef struct _MI_SED_ROIBox_s _MI_SED_ROIBox_t;

struct _MI_SED_IOUInfo_s
{
    MI_S32 s32HighestIOUIdx;
    MI_FLOAT fHighestIOUVal;
};

typedef struct _MI_SED_IOUInfo_s _MI_SED_IOUInfo_t;

struct _MI_SED_CNN_ROITrack_s
{
    MI_S32 s32IOUHitHistCnt;
    MI_BOOL bROIExitInCurFrame;
    _MI_SED_DetBox_t stLastDetBox;
};

typedef struct _MI_SED_CNN_ROITrack_s _MI_SED_CNN_ROITrack_t;

struct _MI_SED_CNNClassTracker_s
{
    MI_S32 s32ROITrackCNT;
    _MI_SED_CNN_ROITrack_t stROITrack[16];
};

typedef struct _MI_SED_CNNClassTracker_s _MI_SED_CNNClassTracker_t;

struct _MI_SED_CNN_AllROITrackHistInfo_s
{
    _MI_SED_CNNClassTracker_t stClassTrackerArray[6];
};

typedef struct _MI_SED_CNN_AllROITrackHistInfo_s _MI_SED_CNN_AllROITrackHistInfo_t;

struct _MI_SED_IOUParam_s
{
    MI_FLOAT fIOUSigmaLow;
    MI_FLOAT fIOUSigmaHigh;
    MI_FLOAT fIOUDynmaicStatio;
    MI_FLOAT fIOUStaticStatio;
    MI_S32 s32IOUMinSize;
    MI_S32 s32IOUMaxSize;
    MI_S32 s32max_id;
    MI_S32 s32track_id;
};

typedef struct _MI_SED_IOUParam_s _MI_SED_IOUParam_t;

struct _MI_SED_CNNObjDetectAttr_s
{
    MI_U32 u32CNNObjDetectInitial;
    MI_U32 u32CNNObjDetectChn;
    MI_FLOAT Threshold;
    MI_IPU_SubNet_InputOutputDesc_t FdaDesc;
    MI_IPU_DevAttr_t stDevAttr;
    MI_IPUChnAttr_t FdaChnAttr;
    MI_FLOAT fScoreThreshold;
};

typedef struct _MI_SED_CNNObjDetectAttr_s _MI_SED_CNNObjDetectAttr_t;

static _MI_SED_ModRes_t _stModRes;

static _MI_SED_CNNObjDetectAttr_t _astCNNObjDetectAttr[64];

static _MI_SED_CNN_AllROITrackHistInfo_t _stAllROITrackHistInfo;

static _MI_SED_IOUParam_t _stIOUParam;

static MI_S32 _s32SADClass[17] = {0, 10, 15, 20, 25, 30, 40, 50, 60, 70, 80, 90, 100, 120, 140, 160, 256};

static inline MI_S32 _MI_SED_VerifyAttr(MI_SED_DetectorAttr_t *pstAttr)
{
    assert(pstAttr);

    if (0 == pstAttr->stInputAttr.u32FrameRateNum)
    {
        SED_ERR("Input frame rate is zero\n");
        return MI_ERR_SED_ILLEGAL_PARAM;
    }

    if ((0 == pstAttr->stInputAttr.u32Width) || (0 == pstAttr->stInputAttr.u32Height)
        || (pstAttr->stInputAttr.u32Width > 0xFFFF) || (pstAttr->stInputAttr.u32Height > 0xFFFF))
    {
        SED_ERR("Input frame resolution(%u,%u) is invalid\n", pstAttr->stInputAttr.u32Width,
                pstAttr->stInputAttr.u32Height);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }

    if ((pstAttr->stInputAttr.u32Width % 16) || (pstAttr->stInputAttr.u32Height % 4))
    {
        SED_ERR("Input frame width(%u) should be 16 pixels align, height(%u) be 4 pixels align\n",
                pstAttr->stInputAttr.u32Width, pstAttr->stInputAttr.u32Height);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }

    if (E_MI_MODULE_ID_SCL != pstAttr->stInputAttr.stInputPort.eModId)
    {
        SED_ERR("Input module only support and vpe, curr module[%d]\n", pstAttr->stInputAttr.stInputPort.eModId);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }

    if (pstAttr->stAlgoAttr.eType >= E_MI_ALGOPARAM_MAX)
    {
        SED_ERR("Alog Attr type(%u) error \n", pstAttr->stAlgoAttr.eType);
        return MI_ERR_SED_ILLEGAL_PARAM;
    }

    if ((E_MI_CNNOBJDETECT_ALGOPARAM == pstAttr->stAlgoAttr.eType)
        && (0 == pstAttr->stAlgoAttr.stCNNObjDetectAlgo.u32MaxVariableBufSize))
    {
        SED_ERR("stCNNObjDetectAlgo.u32MaxVariableBufSize == 0 \n");
        return MI_ERR_SED_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SED_TransResultToRect(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_U32 src_index = 0, dest_index = 0;

    assert(pstChnRes);

    if (0 == pstChnRes->u8RegionNum)
    {
        if (MI_DBG_ALL == _stModRes.eDebugLevel)
        {
            SED_ERR("u8RegionNum=0,dest_index<%d\n", SED_MAX_ROI_NUM_PER_CHN);
        }

        for (dest_index = 0; dest_index < SED_MAX_ROI_NUM_PER_CHN; dest_index++)
        {
            pstChnRes->stRect[dest_index].u32Left = 0;
            pstChnRes->stRect[dest_index].u32Top = 0;
            pstChnRes->stRect[dest_index].u32Width = 0;
            pstChnRes->stRect[dest_index].u32Height = 0;
        }

        if (MI_DBG_ALL == _stModRes.eDebugLevel)
        {
            SED_ERR("u32Left=%d u32Top=%d u32Width=%d u32Height=%d\n", pstChnRes->stRect[0].u32Left,
                    pstChnRes->stRect[0].u32Left, pstChnRes->stRect[0].u32Width, pstChnRes->stRect[0].u32Height);
        }
    }
    else
    {
        MDOBJ_t tmp;

        for (src_index = 0; src_index < pstChnRes->u8RegionNum - 1; src_index++)
        {
            for (dest_index = 0; dest_index < pstChnRes->u8RegionNum - 1 - src_index; dest_index++)
            {
                if (pstChnRes->stRegion[dest_index + 1].u32Area > pstChnRes->stRegion[dest_index].u32Area)
                {
                    tmp = pstChnRes->stRegion[dest_index + 1];
                    pstChnRes->stRegion[dest_index + 1] = pstChnRes->stRegion[dest_index];
                    pstChnRes->stRegion[dest_index] = tmp;
                }
            }
        }

        for (src_index = 0; src_index < pstChnRes->u8RegionNum - 1; src_index++)
        {
            for (dest_index = src_index + 1; dest_index < pstChnRes->u8RegionNum; dest_index++)
            {
                if ((pstChnRes->stRegion[src_index].u16Left <= pstChnRes->stRegion[dest_index].u16Left)
                    && (pstChnRes->stRegion[src_index].u16Right >= pstChnRes->stRegion[dest_index].u16Right)
                    && (pstChnRes->stRegion[src_index].u16Top <= pstChnRes->stRegion[dest_index].u16Top)
                    && (pstChnRes->stRegion[src_index].u16Bottom >= pstChnRes->stRegion[dest_index].u16Bottom))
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
        for (src_index = 0; (dest_index < SED_MAX_ROI_NUM_PER_CHN) && (src_index < pstChnRes->u8RegionNum); src_index++)
        {
            if (pstChnRes->stRegion[src_index].u32Area)
            {
                pstChnRes->stRect[dest_index].u32Left = pstChnRes->stRegion[src_index].u16Left;
                pstChnRes->stRect[dest_index].u32Top = pstChnRes->stRegion[src_index].u16Top;
                pstChnRes->stRect[dest_index].u32Width = pstChnRes->stRegion[src_index].u16Right - pstChnRes->stRegion[src_index].u16Left;
                pstChnRes->stRect[dest_index].u32Height = pstChnRes->stRegion[src_index].u16Bottom - pstChnRes->stRegion[src_index].u16Top;
                dest_index++;
                if (MI_DBG_ALL == _stModRes.eDebugLevel)
                {
                    SED_ERR("dest_index={%d,%d} u32Left=%d u32Top=%d u32Width=%d u32Height=%d\n",
                            pstChnRes->u8RegionNum, dest_index, pstChnRes->stRect[0].u32Left, pstChnRes->stRect[0].u32Top,
                            pstChnRes->stRect[0].u32Width, pstChnRes->stRect[0].u32Height);
                }
            }
        }

        for (; dest_index < SED_MAX_ROI_NUM_PER_CHN; dest_index++)
        {
            pstChnRes->stRect[dest_index].u32Left = 0;
            pstChnRes->stRect[dest_index].u32Top = 0;
            pstChnRes->stRect[dest_index].u32Width = 0;
            pstChnRes->stRect[dest_index].u32Height = 0;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SED_GetVDFResult(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDF_Result_t stVdfResult;
    MI_S32 fgRegionNum = 0;

    assert(pstChnRes);
    memset(&stVdfResult, 0, sizeof(MI_VDF_Result_t));

    s32Ret = MI_VDF_GetResult(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, &stVdfResult, 0);
    if (MI_SUCCESS == s32Ret)
    {
        if (stVdfResult.stMdResult.u8Enable)
        {
            fgRegionNum = stVdfResult.stMdResult.pstMdResultObj->u8RegionNum;
            pstChnRes->u8RegionNum = fgRegionNum;
            if (fgRegionNum > 0)
            {
                memcpy(pstChnRes->stRegion, stVdfResult.stMdResult.pstMdResultObj->astRegion, sizeof(MDOBJ_t) * fgRegionNum);
            }

            _MI_SED_TransResultToRect(pstChnRes);
        }

        s32Ret = MI_VDF_PutResult(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, &stVdfResult);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("MI_VDF_PutResult error:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

static inline MI_FLOAT _MI_SED_IntstOverUnion(_MI_SED_DetBox_t *box1, _MI_SED_DetBox_t *box2)
{
    MI_FLOAT minx1 = box1->x1;
    MI_FLOAT maxx1 = box1->x2;
    MI_FLOAT miny1 = box1->y1;
    MI_FLOAT maxy1 = box1->y2;

    MI_FLOAT minx2 = box2->x1;
    MI_FLOAT maxx2 = box2->x2;
    MI_FLOAT miny2 = box2->y1;
    MI_FLOAT maxy2 = box2->y2;

    if ((minx1 > maxx2) || (maxx1 < minx2) || (miny1 > maxy2) || (maxy1 < miny2))
    {
        return 0.0f;
    }

    MI_FLOAT dx = MIN(maxx2, maxx1) - MAX(minx2, minx1);
    MI_FLOAT dy = MIN(maxy2, maxy1) - MAX(miny2, miny1);
    MI_FLOAT area1 = (maxx1 - minx1) * (maxy1 - miny1);
    MI_FLOAT area2 = (maxx2 - minx2) * (maxy2 - miny2);
    MI_FLOAT inter = dx * dy;
    MI_FLOAT uni = area1 + area2 - inter;
    MI_FLOAT IoU = inter / uni;

    return IoU;
}

static inline void _MI_SED_HighestIOU(_MI_SED_CNN_ROITrack_t *pstCNNROITrack, _MI_SED_ROIBox_t *pstROIBox,
                                      _MI_SED_IOUInfo_t *pstIOUInfo)
{
    float iou = 0.0f, highest = 0.0f;
    MI_S32 s32index = -1;
    MI_S32 s32idx = 0;

    for (s32idx = 0; s32idx < SED_MAX_ROI_NUM_PER_CHN; s32idx++)
    {
        iou = _MI_SED_IntstOverUnion(&pstCNNROITrack->stLastDetBox, &pstROIBox->stDetBox[s32idx]);
        if (iou > highest)
        {
            s32index = s32idx;
            highest = iou;
        }
    }

    pstIOUInfo->s32HighestIOUIdx = s32index;
    pstIOUInfo->fHighestIOUVal = highest;
}

static inline void _MI_SED_CheckAction(_MI_SED_ROIBox_t *pstROIBox,
                                       _MI_SED_CNN_AllROITrackHistInfo_t *pstAllROITrackHistInfo,
                                       _MI_SED_ROIBox_t *pstOutROIBox)
{
    MI_U32 u32ROIIdx = 0;
    MI_U32 u32Idx = 0;
    MI_U32 u32ClassIdx = 0;
    MI_U32 u32FinishIdx = 0;
    MI_S32 s32ClassBoxCNT = 0;
    _MI_SED_IOUInfo_t stIOUInfo;
    _MI_SED_CNN_ROITrack_t *pstCNNROITrack = NULL;
    _MI_SED_CNNClassTracker_t *pstCNNClassTracker = NULL;
    _MI_SED_ROIBox_t stClassBox;
    _MI_SED_ROIBox_t stFinishROIBox;

    memset(&stClassBox, 0, sizeof(_MI_SED_ROIBox_t));
    memset(&stFinishROIBox, 0, sizeof(_MI_SED_ROIBox_t));

    for (u32ClassIdx = 1; u32ClassIdx < 6; u32ClassIdx++)
    {
        pstCNNClassTracker = pstAllROITrackHistInfo->stClassTrackerArray + u32ClassIdx;

        for (u32ROIIdx = 0; (u32ROIIdx < SED_MAX_ROI_NUM_PER_CHN) && (u32ROIIdx < pstCNNClassTracker->s32ROITrackCNT);
             u32ROIIdx++)
        {
            pstCNNClassTracker->stROITrack[u32ROIIdx].bROIExitInCurFrame = TRUE;
        }
    }

    for (u32ClassIdx = 1; u32ClassIdx < 6; u32ClassIdx++)
    {
        memset(&stClassBox, 0, sizeof(_MI_SED_ROIBox_t));
        pstCNNClassTracker = pstAllROITrackHistInfo->stClassTrackerArray + u32ClassIdx;
        s32ClassBoxCNT = 0;

        for (u32ROIIdx = 0; u32ROIIdx < SED_MAX_ROI_NUM_PER_CHN; u32ROIIdx++)
        {
            if (pstROIBox->stDetBox[u32ROIIdx].detectionClasses == u32ClassIdx)
            {
                stClassBox.stDetBox[s32ClassBoxCNT] = pstROIBox->stDetBox[u32ROIIdx];
                s32ClassBoxCNT++;
            }
        }

        if (0 == s32ClassBoxCNT)
        {
            continue;
        }

        for (u32ROIIdx = 0; u32ROIIdx < pstCNNClassTracker->s32ROITrackCNT; u32ROIIdx++)
        {
            pstCNNROITrack = pstCNNClassTracker->stROITrack + u32ROIIdx;
            _MI_SED_HighestIOU(pstCNNROITrack, &stClassBox, &stIOUInfo);

            assert(s32ClassBoxCNT >= 0);

            if (-1 == stIOUInfo.s32HighestIOUIdx)
            {
                continue;
            }

            if (stIOUInfo.fHighestIOUVal >= _stIOUParam.fIOUDynmaicStatio)
            {
                if (stIOUInfo.fHighestIOUVal < _stIOUParam.fIOUStaticStatio)
                {
                    pstCNNROITrack->stLastDetBox = stClassBox.stDetBox[stIOUInfo.s32HighestIOUIdx];
                }
                pstCNNROITrack->s32IOUHitHistCnt++;

                if (stIOUInfo.s32HighestIOUIdx < (MI_U32)(s32ClassBoxCNT - 1))
                {
                    memmove(&stClassBox.stDetBox[stIOUInfo.s32HighestIOUIdx],
                            &stClassBox.stDetBox[stIOUInfo.s32HighestIOUIdx + 1],
                            sizeof(_MI_SED_DetBox_t) * (s32ClassBoxCNT - stIOUInfo.s32HighestIOUIdx - 1));
                }
                memset(&stClassBox.stDetBox[s32ClassBoxCNT - 1], 0, sizeof(_MI_SED_DetBox_t));
                s32ClassBoxCNT--;
                pstCNNROITrack->bROIExitInCurFrame = FALSE;
            }
        }

        for (u32Idx = 0; u32Idx < s32ClassBoxCNT; u32Idx++)
        {
            if (pstCNNClassTracker->s32ROITrackCNT >= SED_MAX_ROI_NUM_PER_CHN)
            {
                break;
            }
            pstCNNROITrack = pstCNNClassTracker->stROITrack + pstCNNClassTracker->s32ROITrackCNT;
            pstCNNROITrack->s32IOUHitHistCnt = 1;
            pstCNNROITrack->stLastDetBox = stClassBox.stDetBox[u32Idx];
            pstCNNClassTracker->s32ROITrackCNT++;
            pstCNNROITrack->bROIExitInCurFrame = FALSE;
        }
    }

    for (u32ClassIdx = 1; u32ClassIdx < 6; u32ClassIdx++)
    {
        MI_U32 curentTrackedROICnt = 0;
        pstCNNClassTracker = pstAllROITrackHistInfo->stClassTrackerArray + u32ClassIdx;

        for (u32ROIIdx = 0; u32ROIIdx < pstCNNClassTracker->s32ROITrackCNT; u32ROIIdx++)
        {
            pstCNNROITrack = pstCNNClassTracker->stROITrack + u32ROIIdx;
            if (FALSE == pstCNNROITrack->bROIExitInCurFrame)
            {
                if (u32ROIIdx != curentTrackedROICnt)
                {
                    pstCNNClassTracker->stROITrack[curentTrackedROICnt] = *pstCNNROITrack;
                }
                curentTrackedROICnt++;
            }
        }
        pstCNNClassTracker->s32ROITrackCNT = curentTrackedROICnt;

        for (u32ROIIdx = 0; (u32ROIIdx < SED_MAX_ROI_NUM_PER_CHN) && (u32ROIIdx < curentTrackedROICnt); u32ROIIdx++)
        {
            pstCNNROITrack = pstCNNClassTracker->stROITrack + u32ROIIdx;
            if (pstCNNROITrack->s32IOUHitHistCnt > _stIOUParam.s32IOUMinSize)
            {
                stFinishROIBox.stDetBox[u32FinishIdx] = pstCNNROITrack->stLastDetBox;
                u32FinishIdx++;
            }
        }
    }

    memcpy(pstOutROIBox, &stFinishROIBox, sizeof(_MI_SED_ROIBox_t));
}

static inline void _MI_SED_SetVencParam(_MI_SED_ChnRes_t *pstChnRes, MI_S32 targetChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Idx = 0;
    MI_VENC_RoiCfg_t stRoi;
    MI_U32 u32VencWidth = 0, u32VencHeight = 0, u32SedWidth = 0, u32SedHeight = 0;
    MI_VENC_ChnAttr_t stVencChnAttr;

    assert(pstChnRes);
    assert(targetChn >= 0 && targetChn < VENC_MAX_CHN_NUM);

    memset(&stVencChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
    s32Ret = MI_VENC_GetChnAttr(0, targetChn, &stVencChnAttr);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("MI_VENC_GetChnAttr error [0x%x]\n", s32Ret);
    }

    if (E_MI_VENC_MODTYPE_H264E == stVencChnAttr.stVeAttr.eType)
    {
        u32VencWidth = stVencChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
        u32VencHeight = stVencChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
    }
    else if (E_MI_VENC_MODTYPE_H265E == stVencChnAttr.stVeAttr.eType)
    {
        u32VencWidth = stVencChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
        u32VencHeight = stVencChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
    }
    else
    {
        SED_ERR("Only H.264/H.265 are supported.\n");
    }

    u32SedWidth = pstChnRes->stAttr.stInputAttr.u32Width;
    u32SedHeight = pstChnRes->stAttr.stInputAttr.u32Height;
    pstChnRes->u32RectCount = 0;

    for (u32Idx = 0; u32Idx < SED_MAX_ROI_NUM_PER_CHN; u32Idx++)
    {
        memset(&stRoi, 0, sizeof(MI_VENC_RoiCfg_t));
        stRoi.bEnable = TRUE;
        stRoi.u32Index = u32Idx;

        if (pstChnRes->stRect[u32Idx].u32Width && pstChnRes->stRect[u32Idx].u32Height)
        {
            stRoi.stRect.u32Left = (pstChnRes->stRect[u32Idx].u32Left * u32VencWidth / u32SedWidth) & 0xFFFE;
            stRoi.stRect.u32Top = (pstChnRes->stRect[u32Idx].u32Top * u32VencHeight / u32SedHeight) & 0xFFFE;
            stRoi.stRect.u32Width = (pstChnRes->stRect[u32Idx].u32Width * u32VencWidth / u32SedWidth) & 0xFFFE;
            stRoi.stRect.u32Height = (pstChnRes->stRect[u32Idx].u32Height * u32VencHeight / u32SedHeight) & 0xFFFE;
            stRoi.stRect.u32Left = ALIGN_DOWN(stRoi.stRect.u32Left, 64);
            stRoi.stRect.u32Top = ALIGN_DOWN(stRoi.stRect.u32Top, 64);
            stRoi.stRect.u32Width = ALIGN_UP(stRoi.stRect.u32Width, 64);
            stRoi.stRect.u32Height = ALIGN_UP(stRoi.stRect.u32Height, 64);

            if ((stRoi.stRect.u32Left + stRoi.stRect.u32Width) > u32VencWidth)
            {
                stRoi.stRect.u32Width = ALIGN_DOWN(u32VencWidth - stRoi.stRect.u32Left, 64);
            }

            if ((stRoi.stRect.u32Top + stRoi.stRect.u32Height) > u32VencHeight)
            {
                stRoi.stRect.u32Height = ALIGN_DOWN(u32VencHeight - stRoi.stRect.u32Top, 64);
            }

            if (MI_DBG_ALL == _stModRes.eDebugLevel)
            {
                SED_ERR("roi:Left=%d,Top=%d,Width=%d,Height=%d\n", stRoi.stRect.u32Left, stRoi.stRect.u32Top,
                        stRoi.stRect.u32Width, stRoi.stRect.u32Height);
            }
        }
        else
        {
            stRoi.bEnable = FALSE;
        }

        stRoi.bAbsQp = FALSE;
        stRoi.s32Qp = pstChnRes->stAttr.stTargetAttr.s32RltQp;

        if (0 == pstChnRes->stRect[u32Idx].u32Width)
        {
            stRoi.bEnable = FALSE;
            continue;
        }

        if (MI_DBG_DEBUG == _stModRes.eDebugLevel)
        {
            SED_ERR("roi:Left=%d,Top=%d,Width=%d,Height=%d\n", stRoi.stRect.u32Left, stRoi.stRect.u32Top,
                    stRoi.stRect.u32Width, stRoi.stRect.u32Height);
        }

        if ((E_MI_VENC_RC_MODE_H264FIXQP != stVencChnAttr.stRcAttr.eRcMode)
            && (E_MI_VENC_RC_MODE_H265FIXQP != stVencChnAttr.stRcAttr.eRcMode))
        {
            s32Ret = MI_VENC_SetRoiCfg(0, targetChn, &stRoi);
            if (MI_SUCCESS != s32Ret)
            {
                SED_ERR("Set ROI error[0x%x]\n", s32Ret);
            }
        }

        pstChnRes->u32RectCount = u32Idx + 1;
    }
}

static inline MI_S32 _MI_SED_BindYUVtoVDF(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Framerate;
    MI_SYS_ChnPort_t stSrcChnPort, stDstChnPort;

    assert(pstChnRes);
    memcpy(&stSrcChnPort, &pstChnRes->stAttr.stInputAttr.stInputPort, sizeof(MI_SYS_ChnPort_t));
    stDstChnPort.eModId = E_MI_MODULE_ID_VDF;
    stDstChnPort.u32ChnId = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32PortId = 0;
    u32Framerate = pstChnRes->stAttr.stInputAttr.u32FrameRateNum | (pstChnRes->stAttr.stInputAttr.u32FrameRateDen << 16);
    s32Ret = MI_SYS_BindChnPort(0, &stSrcChnPort, &stDstChnPort, u32Framerate, u32Framerate);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("Bind error[0x%x], Src:Mod(%d)Chn(%u)Dev(%u)Port(%u), Dst:Mod(%d)Chn(%u)Dev(%u)Port(%u)\n", s32Ret,
                stSrcChnPort.eModId, stSrcChnPort.u32ChnId, stSrcChnPort.u32DevId, stSrcChnPort.u32PortId,
                stDstChnPort.eModId, stDstChnPort.u32ChnId, stDstChnPort.u32DevId, stDstChnPort.u32PortId);
        return s32Ret;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SED_UnBindYUVtoVDF(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPort_t stSrcChnPort, stDstChnPort;

    assert(pstChnRes);
    memcpy(&stSrcChnPort, &pstChnRes->stAttr.stInputAttr.stInputPort, sizeof(MI_SYS_ChnPort_t));
    stDstChnPort.eModId = E_MI_MODULE_ID_VDF;
    stDstChnPort.u32ChnId = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32PortId = 0;
    s32Ret = MI_SYS_UnBindChnPort(0, &stSrcChnPort, &stDstChnPort);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("UnBind error[0x%x], Src:Mod(%d)Chn(%u)Dev(%u)Port(%u), Dst:Mod(%d)Chn(%u)Dev(%u)Port(%u)\n", s32Ret,
                stSrcChnPort.eModId, stSrcChnPort.u32ChnId, stSrcChnPort.u32DevId, stSrcChnPort.u32PortId,
                stDstChnPort.eModId, stDstChnPort.u32ChnId, stDstChnPort.u32DevId, stDstChnPort.u32PortId);
        return s32Ret;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SED_CreateVDFChn(_MI_SED_ChnRes_t *pstChnRes, MI_VDF_CHANNEL vdfChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDF_ChnAttr_t stVdfAttr;

    if ((vdfChn < 0) || (vdfChn > 15))
    {
        SED_ERR("invalid vdf channel %d\n", vdfChn);
        return MI_ERR_SED_ILLEGAL_PARAM;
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
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[1].x = stVdfAttr.stMdAttr.stMdStaticParamsIn.width - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[1].y = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[2].x = stVdfAttr.stMdAttr.stMdStaticParamsIn.width - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[2].y = stVdfAttr.stMdAttr.stMdStaticParamsIn.height - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[3].x = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[3].y = stVdfAttr.stMdAttr.stMdStaticParamsIn.height - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode = MDALG_MODE_SAD;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.sensitivity = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u8Sensitivity;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.learn_rate = 2000;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.md_thr = 16;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max = 0;

    s32Ret = MI_VDF_CreateChn(vdfChn, &stVdfAttr);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("Create VDF channel error[0x%x]\n", s32Ret);
        return s32Ret;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SED_DestoryVDFChn(MI_VDF_CHANNEL vdfChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_VDF_DestroyChn(vdfChn);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("Destory VDF channel error[0x%x]\n", s32Ret);
    }

    return s32Ret;
}

static inline MI_S32 _MI_SED_CNNObjDetectInit(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 SedChn = pstChnRes->u32ChnId;
    MI_U32 MaxSize = 0;
    MI_IPU_OfflineModelStaticInfo_t OfflineModelInfo;

    if (NULL == pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8FwImagePath)
    {
        SED_ERR("ipu fw path is allow null\n");
        return E_MI_ERR_ILLEGAL_PARAM;
    }

    if (NULL == pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8ModelImagePath)
    {
        SED_ERR("AI model path is allow null\n");
        return E_MI_ERR_ILLEGAL_PARAM;
    }

    s32Ret = MI_IPU_GetOfflineModeStaticInfo(NULL, (char *)pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8ModelImagePath,
                                             &OfflineModelInfo);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("get model variable buffer size failed!\n");
        return E_MI_ERR_ILLEGAL_PARAM;
    }

    MaxSize = OfflineModelInfo.u32VariableBufferSize;

    if (0 != _astCNNObjDetectAttr[SedChn].u32CNNObjDetectInitial)
    {
        return MI_SUCCESS;
    }

    _astCNNObjDetectAttr[SedChn].fScoreThreshold = 0.0f;
    _astCNNObjDetectAttr[SedChn].u32CNNObjDetectInitial = FALSE;
    _astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn = pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u32IPUChnId;
    _astCNNObjDetectAttr[SedChn].Threshold = 0.4f;
    _astCNNObjDetectAttr[SedChn].stDevAttr.u32MaxVariableBufSize = MaxSize;
    _astCNNObjDetectAttr[SedChn].stDevAttr.u32YUV420_W_Pitch_Alignment = 16;
    _astCNNObjDetectAttr[SedChn].stDevAttr.u32YUV420_H_Pitch_Alignment = 2;
    _astCNNObjDetectAttr[SedChn].stDevAttr.u32XRGB_W_Pitch_Alignment = 16;

    _stIOUParam.fIOUSigmaLow = 0.0f;
    _stIOUParam.fIOUSigmaHigh = 0.2f;
    _stIOUParam.fIOUDynmaicStatio = 0.4f;
    _stIOUParam.fIOUStaticStatio = 0.8f;
    _stIOUParam.s32IOUMinSize = 3;
    _stIOUParam.s32IOUMaxSize = 20;
    _stIOUParam.s32max_id = 0;
    _stIOUParam.s32track_id = 1;

    s32Ret = MI_IPU_CreateDevice(&_astCNNObjDetectAttr[SedChn].stDevAttr, NULL,
                                 (char *)pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8FwImagePath, 0);
    if ((MI_SUCCESS != s32Ret) && (E_MI_ERR_INITED != s32Ret))
    {
        SED_ERR("fail to create ipu device ip fw=%s\n", pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8FwImagePath);
        return s32Ret;
    }

    memset(&_astCNNObjDetectAttr[SedChn].FdaChnAttr, 0, sizeof(MI_IPUChnAttr_t));
    _astCNNObjDetectAttr[SedChn].FdaChnAttr.u32OutputBufDepth = 1;
    _astCNNObjDetectAttr[SedChn].FdaChnAttr.u32InputBufDepth = 0;
    s32Ret = MI_IPU_CreateCHN((MI_IPU_CHN *)&_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn,
                              &_astCNNObjDetectAttr[SedChn].FdaChnAttr, NULL,
                              (char *)pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8ModelImagePath);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("fail to create u32CNNObjDetectChn=%d,ai model=%s\n", s32Ret,
                pstChnRes->stAttr.stAlgoAttr.stCNNObjDetectAlgo.u8ModelImagePath);
        goto EXIT_DESTROY_DEVICE;
    }

    s32Ret = MI_IPU_GetInOutTensorDesc(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn,
                                       &_astCNNObjDetectAttr[SedChn].FdaDesc);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("fail to get network(%d) description\n", _astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn);
        goto EXIT_DESTROY_CHN;
    }

    if (E_MI_MODULE_ID_SCL == pstChnRes->stAttr.stInputAttr.stInputPort.eModId)
    {
        MI_SCL_OutPortParam_t stSclPortMode;

        memset(&stSclPortMode, 0, sizeof(MI_SCL_OutPortParam_t));
        stSclPortMode.stSCLOutputSize.u16Width = _astCNNObjDetectAttr[SedChn].FdaDesc.astMI_InputTensorDescs[0].u32TensorShape[2];
        stSclPortMode.stSCLOutputSize.u16Height = _astCNNObjDetectAttr[SedChn].FdaDesc.astMI_InputTensorDescs[0].u32TensorShape[1];
        stSclPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        stSclPortMode.bMirror = FALSE;
        stSclPortMode.bFlip = FALSE;
        stSclPortMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        s32Ret = MI_SCL_SetOutputPortParam(0, pstChnRes->stAttr.stInputAttr.stInputPort.u32ChnId,
                                           pstChnRes->stAttr.stInputAttr.stInputPort.u32PortId, &stSclPortMode);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("MI_SCL_SetOutputPortParam error\n");
            goto EXIT_DESTROY_CHN;
        }
        pstChnRes->stAttr.stInputAttr.u32Width = stSclPortMode.stSCLOutputSize.u16Width;
        pstChnRes->stAttr.stInputAttr.u32Height = stSclPortMode.stSCLOutputSize.u16Height;
    }
    else
    {
        SED_ERR("eModId ILLEGAL Param\n");
        s32Ret = E_MI_ERR_ILLEGAL_PARAM;
        goto EXIT_DESTROY_CHN;
    }

    _astCNNObjDetectAttr[SedChn].u32CNNObjDetectInitial = TRUE;

    return MI_SUCCESS;

EXIT_DESTROY_CHN:
    MI_IPU_DestroyCHN(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn);

EXIT_DESTROY_DEVICE:
    MI_IPU_DestroyDevice();

    return s32Ret;
}

static inline void _MI_SED_CNNObjDoTrack(_MI_SED_ChnRes_t *pstChnRes, _MI_SED_FdaOutputDataDesc_t *pstFdaOutputData)
{
    MI_SED_CHN SedChn = pstChnRes->u32ChnId;
    MI_FLOAT fcount = *pstFdaOutputData->pDectCount;
    MI_U32 count = (MI_U32)fcount;
    MI_U32 u32ROIIdx = 0;
    MI_U32 u32ImgHeight = 0;
    MI_U32 u32ImgWidth = 0;
    _MI_SED_ROIBox_t stROIBox;
    _MI_SED_ROIBox_t stOutROIBox;
    MI_S32 s32idx = 0;

    assert(pstChnRes);

    u32ImgWidth = pstChnRes->stAttr.stInputAttr.u32Width;
    u32ImgHeight = pstChnRes->stAttr.stInputAttr.u32Height;
    memset(&stROIBox, 0, sizeof(_MI_SED_ROIBox_t));
    memset(&stOutROIBox, 0, sizeof(_MI_SED_ROIBox_t));

    for (s32idx = 0; s32idx < count; s32idx++)
    {
        _MI_SED_DetBox_t box;

        if (pstFdaOutputData->pfScores[s32idx] > _astCNNObjDetectAttr[SedChn].fScoreThreshold)
        {
            box.y1 = pstFdaOutputData->pfBBox[s32idx * 8] * u32ImgHeight;
            box.x1 = pstFdaOutputData->pfBBox[s32idx * 8 + 1] * u32ImgWidth;
            box.y2 = pstFdaOutputData->pfBBox[s32idx * 8 + 2] * u32ImgHeight;
            box.x2 = pstFdaOutputData->pfBBox[s32idx * 8 + 3] * u32ImgWidth;
            box.score = pstFdaOutputData->pfScores[s32idx];
            box.detectionClasses = pstFdaOutputData->detectionClasses[s32idx];

            if ((box.score > _astCNNObjDetectAttr[SedChn].Threshold) && (u32ROIIdx < SED_MAX_ROI_NUM_PER_CHN))
            {
                if (box.x1 < 0)
                {
                    box.x1 = 0;
                }
                else
                {
                    box.x1 = ALIGN_DOWN((MI_U32)box.x1, 16);
                }
                if (box.y1 < 0)
                {
                    box.y1 = 0;
                }
                else
                {
                    box.y1 = ALIGN_DOWN((MI_U32)box.y1, 16);
                }
                box.x2 = ALIGN_UP((MI_U32)box.x2, 16);
                box.y2 = ALIGN_UP((MI_U32)box.y2, 16);
                stROIBox.stDetBox[u32ROIIdx] = box;
                if (MI_DBG_ALL == _stModRes.eDebugLevel)
                {
                    SED_ERR("box.y1=%f,x1=%f,y2=%f,x2=%f,box.score=%f\n", box.y1, box.x1, box.y2, box.x2, box.score);
                }
                u32ROIIdx++;
            }
        }
    }

    _MI_SED_CheckAction(&stROIBox, &_stAllROITrackHistInfo, &stOutROIBox);

    for (s32idx = 0; s32idx < SED_MAX_ROI_NUM_PER_CHN; s32idx++)
    {
        pstChnRes->stRect[s32idx].u32Left = stOutROIBox.stDetBox[s32idx].x1;
        pstChnRes->stRect[s32idx].u32Top = stOutROIBox.stDetBox[s32idx].y1;
        pstChnRes->stRect[s32idx].u32Width = stOutROIBox.stDetBox[s32idx].x2 - stOutROIBox.stDetBox[s32idx].x1;
        pstChnRes->stRect[s32idx].u32Height = stOutROIBox.stDetBox[s32idx].y2 - stOutROIBox.stDetBox[s32idx].y1;
    }
}

static MI_S32 _MI_SED_InferenceFDANetwork(_MI_SED_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t stBufInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_IPU_TensorVector_t inputVector, outputVector;
    MI_SED_CHN SedChn = pstChnRes->u32ChnId;
    _MI_SED_FdaOutputDataDesc_t data;

    assert(pstChnRes);

    if (1 != _astCNNObjDetectAttr[SedChn].FdaDesc.u32InputTensorCount)
    {
        SED_ERR("error: FDA network input count isn't\n");
        return E_MI_ERR_NOMEM;
    }
    inputVector.u32TensorCount = _astCNNObjDetectAttr[SedChn].FdaDesc.u32InputTensorCount;

    if (E_MI_SYS_BUFDATA_RAW == stBufInfo.eBufType)
    {
        inputVector.astArrayTensors[0].phyTensorAddr[0] = stBufInfo.stRawData.phyAddr;
        inputVector.astArrayTensors[0].ptTensorData[0] = stBufInfo.stRawData.pVirAddr;
    }
    else if (E_MI_SYS_BUFDATA_FRAME == stBufInfo.eBufType)
    {
        inputVector.astArrayTensors[0].phyTensorAddr[0] = stBufInfo.stFrameData.phyAddr[0];
        inputVector.astArrayTensors[0].ptTensorData[0] = stBufInfo.stFrameData.pVirAddr[0];
        inputVector.astArrayTensors[0].phyTensorAddr[1] = stBufInfo.stFrameData.phyAddr[1];
        inputVector.astArrayTensors[0].ptTensorData[1] = stBufInfo.stFrameData.pVirAddr[1];
    }

    while (1)
    {
        s32Ret = MI_IPU_GetOutputTensors(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn, &outputVector);
        if (MI_SUCCESS == s32Ret)
        {
            break;
        }
        if (FALSE == pstChnRes->bCreate)
        {
            return s32Ret;
        }
        CamOsConditionTimedWait(&pstChnRes->cond, TRUE == s32Ret, 100);
    }

    s32Ret = MI_IPU_Invoke(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn, &inputVector, &outputVector);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("IPU invoke error:%d\n", s32Ret);
        MI_IPU_PutOutputTensors(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn, &outputVector);
        return s32Ret;
    }

    data.pfBBox = (float *)outputVector.astArrayTensors[0].ptTensorData[0];
    data.detectionClasses = (float *)outputVector.astArrayTensors[1].ptTensorData[0];
    data.pfScores = (float *)outputVector.astArrayTensors[2].ptTensorData[0];
    data.pDectCount = (float *)outputVector.astArrayTensors[3].ptTensorData[0];
    _MI_SED_CNNObjDoTrack(pstChnRes, &data);

    s32Ret = MI_IPU_PutOutputTensors(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn, &outputVector);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("MI_IPU_PutOutputTensors error:0x%x\n", s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static MI_S32 _MI_SED_DoCNNObjDetect(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPort_t stChnInputPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle;

    assert(pstChnRes);

    memcpy(&stChnInputPort, &pstChnRes->stAttr.stInputAttr.stInputPort, sizeof(MI_SYS_ChnPort_t));
    if (E_MI_MODULE_ID_SCL == stChnInputPort.eModId)
    {
        s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnInputPort, &stBufInfo, &hHandle);
    }
    else
    {
        assert(0);
    }

    if (MI_SUCCESS == s32Ret)
    {
        if (MI_DBG_ALL == _stModRes.eDebugLevel)
        {
            SED_ERR("FD get data: buf type %d format %d addr %llx w %d h %d\n", stBufInfo.eBufType,
                    stBufInfo.stFrameData.ePixelFormat, stBufInfo.stFrameData.phyAddr[0], stBufInfo.stFrameData.u16Width,
                    stBufInfo.stFrameData.u16Height);
        }
        s32Ret = _MI_SED_InferenceFDANetwork(pstChnRes, stBufInfo);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("_MI_SED_InferenceFDANetwork error:0x%x\n", s32Ret);
        }

        s32Ret = MI_SYS_ChnOutputPortPutBuf(hHandle);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("MI_SYS_ChnOutputPortPutBuf error:0x%x\n", s32Ret);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_SED_CNNObjDetectDeinit(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _astCNNObjDetectAttr[SedChn].u32CNNObjDetectInitial = FALSE;

    s32Ret = MI_IPU_DestroyCHN(_astCNNObjDetectAttr[SedChn].u32CNNObjDetectChn);
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("MI_IPU_DestroyCHN error:0x%x\n", s32Ret);
        return s32Ret;
    }
    SED_INFO("MI_IPU_DestroyCHN SUCCESS:0x%x\n", s32Ret);

    s32Ret = MI_IPU_DestroyDevice();
    if (MI_SUCCESS != s32Ret)
    {
        SED_ERR("MI_IPU_DestroyDevice error:0x%x\n", s32Ret);
        return s32Ret;
    }
    SED_INFO("MI_IPU_DestroyDevice SUCCESS:0x%x\n", s32Ret);

    return s32Ret;
}

MI_S32 _MI_SED_AllocateMemory(int size, MI_PHY *phys_addr, uint8_t **virt_addr)
{
    MI_PHY phys;
    MI_S32 s32Ret;

    char heap_name[] = "mma_heap_name0";

    s32Ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)heap_name, size, &phys);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("can't allocate from MI SYS (size: %d, ret: %d)\n", size, s32Ret);
        return s32Ret;
    }

    s32Ret = MI_SYS_Mmap(phys, size, (void **)virt_addr, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("can't map memory from MI SYS (phys: 0x%llx, size: %d, ret: %d)\n", phys, size, s32Ret);
        MI_SYS_MMA_Free(0, phys);
        return s32Ret;
    }

    *phys_addr = phys;

    return s32Ret;
}

MI_S32 _MI_SED_GetImageSize(MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Height, MI_S32 *pas32ComponentSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if ((0 == u16Stride) || (0 == u16Height))
    {
        SED_ERR("_MI_SED_GetImageSize error, stride:%d height%d\n", u16Stride, u16Height);
        return E_MI_ERR_ILLEGAL_PARAM;
    }

    assert(pas32ComponentSize);

    switch (eImageType)
    {
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            pas32ComponentSize[0] = u16Stride * u16Height * sizeof(MI_U64);
            break;
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
            pas32ComponentSize[0] = u16Stride * u16Height * sizeof(MI_U32);
            break;
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
            pas32ComponentSize[0] = u16Stride * u16Height * sizeof(MI_U16);
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
            pas32ComponentSize[0] = u16Stride * u16Height;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
            pas32ComponentSize[0] = u16Stride * u16Height * 3;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
            pas32ComponentSize[0] = u16Stride * u16Height;
            pas32ComponentSize[1] = (MI_U32)(u16Stride * u16Height) / 2;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            pas32ComponentSize[0] = u16Stride * u16Height;
            pas32ComponentSize[1] = u16Stride * u16Height;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            pas32ComponentSize[0] = u16Stride * u16Height;
            pas32ComponentSize[1] = u16Stride * u16Height;
            pas32ComponentSize[2] = u16Stride * u16Height;
            break;
        default:
            SED_ERR("Format:%u is not support!!\n", eImageType);
            s32Ret = MI_IVE_ERR_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static inline MI_S32 _MI_SED_AllocateImage(MI_IVE_Image_t *pstImage,
                                           MI_IVE_ImageType_e eImageType,
                                           MI_U16 u16Stride,
                                           MI_U16 u16Width,
                                           MI_U16 u16Height)
{
    MI_S32 s32Ret;
    MI_S32 s32ComponentIdx;
    MI_S32 as32ComponentSize[3] = {0};

    memset(pstImage, 0, sizeof(MI_IVE_Image_t));

    pstImage->eType = eImageType;
    pstImage->u16Width = u16Width;
    pstImage->u16Height = u16Height;

    s32Ret = _MI_SED_GetImageSize(eImageType, u16Stride, u16Height, as32ComponentSize);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("_MI_SED_GetImageSize error:0x%x\n", s32Ret);
        return s32Ret;
    }

    switch (eImageType)
    {
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            _MI_SED_AllocateMemory(as32ComponentSize[0], &pstImage->aphyPhyAddr[0], &pstImage->apu8VirAddr[0]);
            pstImage->azu16Stride[0] = u16Stride;
            _MI_SED_AllocateMemory(as32ComponentSize[1], &pstImage->aphyPhyAddr[1], &pstImage->apu8VirAddr[1]);
            pstImage->azu16Stride[1] = u16Stride;
            if ((NULL == pstImage->apu8VirAddr[0]) || (NULL == pstImage->apu8VirAddr[1]))
            {
                goto FREE_MEMORY;
            }
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            _MI_SED_AllocateMemory(as32ComponentSize[0], &pstImage->aphyPhyAddr[0], &pstImage->apu8VirAddr[0]);
            pstImage->azu16Stride[0] = u16Stride;
            if (NULL == pstImage->apu8VirAddr[0])
            {
                goto FREE_MEMORY;
            }
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            _MI_SED_AllocateMemory(as32ComponentSize[0], &pstImage->aphyPhyAddr[0], &pstImage->apu8VirAddr[0]);
            pstImage->azu16Stride[0] = u16Stride;
            _MI_SED_AllocateMemory(as32ComponentSize[1], &pstImage->aphyPhyAddr[1], &pstImage->apu8VirAddr[1]);
            pstImage->azu16Stride[1] = u16Stride;
            _MI_SED_AllocateMemory(as32ComponentSize[2], &pstImage->aphyPhyAddr[2], &pstImage->apu8VirAddr[2]);
            pstImage->azu16Stride[2] = u16Stride;
            if ((NULL == pstImage->apu8VirAddr[0]) || (NULL == pstImage->apu8VirAddr[1])
                || (NULL == pstImage->apu8VirAddr[2]))
            {
                goto FREE_MEMORY;
            }
            break;
        default:
            break;
    }

    return s32Ret;

FREE_MEMORY:
    for (s32ComponentIdx = 0; s32ComponentIdx < 3; s32ComponentIdx++)
    {
        if (pstImage->apu8VirAddr[s32ComponentIdx] != NULL)
        {
            _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[s32ComponentIdx], pstImage->apu8VirAddr[s32ComponentIdx],
                               as32ComponentSize[s32ComponentIdx]);
        }
    }

    memset(pstImage, 0, sizeof(MI_IVE_Image_t));

    return MI_IVE_ERR_NOMEM;
}

static inline MI_S32 _MI_SED_AllocateBuffer(MI_IVE_MemInfo_t *pstBuffer, MI_U32 u32Size)
{
    MI_S32 s32Ret = MI_SUCCESS;

    memset(pstBuffer, 0, sizeof(MI_IVE_MemInfo_t));

    pstBuffer->u32Size = u32Size;

    _MI_SED_AllocateMemory(u32Size, &pstBuffer->phyPhyAddr, &pstBuffer->pu8VirAddr);

    if (NULL == pstBuffer->pu8VirAddr)
    {
        s32Ret = MI_IVE_ERR_NOMEM;
    }

    return s32Ret;
}

MI_S32 _MI_SED_FreeMemory(uintptr_t phys_addr, uint8_t *virt_addr, int32_t size)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYS_FlushInvCache(virt_addr, size);
    s32Ret |= MI_SYS_Munmap(virt_addr, size);
    s32Ret |= MI_SYS_MMA_Free(0, phys_addr);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("error occurs when free buffer to MI SYS\n");
    }

    return s32Ret;
}

MI_S32 _MI_SED_FreeImage(MI_IVE_Image_t *pstImage)
{
    MI_S32 s32Ret;
    MI_S32 as32ComponentSize[3] = {0};

    s32Ret = _MI_SED_GetImageSize(pstImage->eType, pstImage->azu16Stride[0], pstImage->u16Height, as32ComponentSize);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("_MI_SED_GetImageSize error:0x%x\n", s32Ret);
        return s32Ret;
    }

    switch (pstImage->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            s32Ret = _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[0], pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            s32Ret = _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[0], pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret |= _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[1], pstImage->apu8VirAddr[1], as32ComponentSize[1]);
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            s32Ret = _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[0], pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret |= _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[1], pstImage->apu8VirAddr[1], as32ComponentSize[1]);
            s32Ret |= _MI_SED_FreeMemory((uintptr_t)pstImage->aphyPhyAddr[2], pstImage->apu8VirAddr[2], as32ComponentSize[2]);
            break;
        default:
            SED_ERR("Format:%u is not support!!\n", pstImage->eType);
            s32Ret = MI_IVE_ERR_ILLEGAL_PARAM;
            break;
    }

    memset(pstImage, 0, sizeof(MI_IVE_Image_t));

    return s32Ret;
}

MI_S32 _MI_SED_FlushInvCacheImage(MI_IVE_Image_t *pstImage)
{
    MI_S32 s32Ret;
    MI_S32 as32ComponentSize[3] = {0};

    s32Ret = _MI_SED_GetImageSize(pstImage->eType, pstImage->azu16Stride[0], pstImage->u16Height, as32ComponentSize);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("_MI_SED_GetImageSize error:0x%x\n", s32Ret);
        return s32Ret;
    }

    switch (pstImage->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret |= MI_SYS_FlushInvCache(pstImage->apu8VirAddr[1], as32ComponentSize[1]);
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret |= MI_SYS_FlushInvCache(pstImage->apu8VirAddr[1], as32ComponentSize[1]);
            s32Ret |= MI_SYS_FlushInvCache(pstImage->apu8VirAddr[2], as32ComponentSize[2]);
            break;
        default:
            SED_ERR("Format:%u is not support!!\n", pstImage->eType);
            s32Ret = MI_IVE_ERR_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static inline MI_S32 _MI_SED_FreeBuffer(MI_IVE_MemInfo_t *pstBuffer)
{
    MI_S32 s32Ret;

    s32Ret = _MI_SED_FreeMemory((uintptr_t)pstBuffer->phyPhyAddr, pstBuffer->pu8VirAddr, pstBuffer->u32Size);

    memset(pstBuffer, 0, sizeof(MI_IVE_MemInfo_t));

    return s32Ret;
}

static inline MI_S32 _MI_SED_CalcSAD(MI_S32 *ps32Hist, MI_S32 s32StarIdx, MI_S32 s32EndIdx)
{
    MI_S32 s32Idx;
    MI_S32 s32Sum = 0;

    for (s32Idx = s32StarIdx; s32Idx < s32EndIdx; s32Idx++)
    {
        s32Sum += *ps32Hist;
        ps32Hist++;
    }

    return s32Sum;
}

static inline MI_S32 _MI_SED_SetSmartDetInfo(MI_SED_CHN SedChn, MI_S32 targetChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_VENC_SmartDetInfo_t stSmartDetInfo;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    memset(&stSmartDetInfo, 0, sizeof(MI_VENC_SmartDetInfo_t));

    stSmartDetInfo.eSmartDetType = E_MI_VENC_MD_DET;
    memcpy(&stSmartDetInfo.stMdInfo, &pstChnRes->stSmartDetInfo.stMdInfo, sizeof(MI_VENC_MdInfo_t));

    if (MI_DBG_DEBUG == _stModRes.eDebugLevel)
    {
        SED_ERR("input1 %d \n", stSmartDetInfo.stMdInfo.u16SadRangeRatio[0]);
        SED_ERR("input2 %d \n", stSmartDetInfo.stMdInfo.u16SadRangeRatio[1]);
        SED_ERR("input3 %d \n", stSmartDetInfo.stMdInfo.u16SadRangeRatio[3]);
    }

    s32Ret = MI_VENC_SetSmartDetInfo(0, targetChn, &stSmartDetInfo);

    return s32Ret;
}

static inline MI_S32 _MI_SED_MotionDetectInit(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Width;
    MI_S32 s32Hight;
    MI_IVE_DstMemInfo_t *piveHist;
    MI_IVE_SrcImage_t *piveSrc;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;

    CamOsMutexLock(&pstChnRes->semLock);

    pstChnRes->stMotionDetectAttr.iveHandle = pstChnRes->stAttr.stAlgoAttr.stMotionObjDetectAlgo.iveHandle;

    s32Width = pstChnRes->stAttr.stInputAttr.u32Width;
    s32Hight = pstChnRes->stAttr.stInputAttr.u32Height;

    piveHist = &pstChnRes->stMotionDetectAttr.iveHist;
    piveSrc = &pstChnRes->stMotionDetectAttr.iveSrc;

    memset(piveSrc, 0, sizeof(MI_IVE_SrcImage_t));
    memset(piveHist, 0, sizeof(MI_IVE_DstMemInfo_t));

    s32Ret = MI_IVE_Create(pstChnRes->stMotionDetectAttr.iveHandle);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("Could not create IVE handle\n");
        goto UNLOCK;
    }

    s32Ret = _MI_SED_AllocateImage(piveSrc, E_MI_IVE_IMAGE_TYPE_U8C1, s32Width, s32Width, s32Hight);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("Can't allocate input buffer\n");
        goto DESTROY_HANDLE;
    }

    s32Ret = _MI_SED_AllocateImage(&pstChnRes->stiveLastImg, E_MI_IVE_IMAGE_TYPE_U8C1, s32Width, s32Width, s32Hight);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("Can't allocate input buffer\n");
        goto FREE_SRC_IMAGE;
    }

    s32Ret = _MI_SED_AllocateBuffer(piveHist, 256 * sizeof(MI_U32));
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("Can't allocate output buffer\n");
        goto FREE_LAST_IMAGE;
    }

    CamOsMutexUnlock(&pstChnRes->semLock);

    return MI_SUCCESS;

FREE_LAST_IMAGE:
    _MI_SED_FreeImage(&pstChnRes->stiveLastImg);

FREE_SRC_IMAGE:
    _MI_SED_FreeImage(piveSrc);

DESTROY_HANDLE:
    MI_IVE_Destroy(pstChnRes->stMotionDetectAttr.iveHandle);

UNLOCK:
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;
}

static MI_S32 _MI_SED_DoMotionDetect(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Idx;
    MI_S32 s32Width;
    MI_S32 s32Hight;
    MI_S32 s32Temp;
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_IVE_HANDLE *piveHandle;
    MI_IVE_DstMemInfo_t *piveHist;
    MI_IVE_SrcImage_t *piveSrc;
    MI_SYS_ChnPort_t stChnInputPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hHandle = 0;
    MI_S32 *ps32Hist;
    MI_IVE_DstImage_t stSadImg;
    MI_IVE_DstImage_t stThrImg;
    MI_IVE_SadCtrl_t stSadCtrl = {E_MI_IVE_SAD_MODE_MB_8X8, E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD, 0, 0, 0};

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;

    CamOsMutexLock(&pstChnRes->semLock);

    s32Width = pstChnRes->stAttr.stInputAttr.u32Width;
    s32Hight = pstChnRes->stAttr.stInputAttr.u32Height;
    piveHandle = &pstChnRes->stMotionDetectAttr.iveHandle;
    piveHist = &pstChnRes->stMotionDetectAttr.iveHist;
    piveSrc = &pstChnRes->stMotionDetectAttr.iveSrc;

    memcpy(&stChnInputPort, &pstChnRes->stAttr.stInputAttr.stInputPort, sizeof(MI_SYS_ChnPort_t));
    if (E_MI_MODULE_ID_SCL == stChnInputPort.eModId)
    {
        s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnInputPort, &stBufInfo, &hHandle);
    }
    else
    {
        assert(0);
    }

    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = _MI_SED_AllocateImage(&stSadImg, E_MI_IVE_IMAGE_TYPE_U8C1, s32Width / 8, s32Width / 8, s32Hight / 8);
        s32Ret |= _MI_SED_AllocateImage(&stThrImg, E_MI_IVE_IMAGE_TYPE_U8C1, s32Width / 8, s32Width / 8, s32Hight / 8);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR("_MI_SED_AllocateImage return ERROR 0x%X\n", s32Ret);
            goto EXIT;
        }

        memcpy(piveSrc->apu8VirAddr[0], stBufInfo.stFrameData.pVirAddr[0], s32Width * s32Hight);
        MI_SYS_FlushInvCache(piveSrc->apu8VirAddr[0], s32Width * s32Hight);

        s32Ret = MI_IVE_Sad(*piveHandle, piveSrc, &pstChnRes->stiveLastImg, &stSadImg, &stThrImg, &stSadCtrl, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR("MI_IVE_Sad() return ERROR 0x%X\n", s32Ret);
            goto EXIT;
        }

        _MI_SED_FlushInvCacheImage(&stSadImg);

        s32Ret = MI_IVE_Hist(*piveHandle, &stSadImg, piveHist, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR("MI_IVE_Hist() return ERROR 0x%X\n", s32Ret);
            goto EXIT;
        }

        MI_SYS_FlushInvCache(piveHist->pu8VirAddr, piveHist->u32Size);

        ps32Hist = (MI_S32 *)piveHist->pu8VirAddr;

        for (s32Idx = 0; s32Idx < VENC_MAX_SAD_RANGE_NUM; s32Idx++)
        {
            s32Temp = (MI_S32)((MI_FLOAT)_MI_SED_CalcSAD(ps32Hist, _s32SADClass[s32Idx], _s32SADClass[s32Idx + 1])
                               / (MI_FLOAT)((s32Width / 8) * (s32Hight / 8)) * 256);

            if (s32Temp > 256)
            {
                pstChnRes->stSmartDetInfo.stMdInfo.u16SadRangeRatio[s32Idx] = 256;
            }
            else if (s32Temp < 0)
            {
                pstChnRes->stSmartDetInfo.stMdInfo.u16SadRangeRatio[s32Idx] = 0;
            }
            else
            {
                pstChnRes->stSmartDetInfo.stMdInfo.u16SadRangeRatio[s32Idx] = s32Temp;
            }

            ps32Hist += _s32SADClass[s32Idx + 1] - _s32SADClass[s32Idx];
        }

        s32Ret = _MI_SED_FreeImage(&stThrImg);
        s32Ret |= _MI_SED_FreeImage(&stSadImg);
        if (s32Ret != MI_SUCCESS)
        {
            SED_ERR("_MI_SED_FreeImage return ERROR 0x%x\n", s32Ret);
        }
        else
        {
            memcpy(pstChnRes->stiveLastImg.apu8VirAddr[0], stBufInfo.stFrameData.pVirAddr[0], s32Width * s32Hight);
            MI_SYS_FlushInvCache(pstChnRes->stiveLastImg.apu8VirAddr[0], s32Width * s32Hight);
        }

        MI_SYS_ChnOutputPortPutBuf(hHandle);
    }

    CamOsMutexUnlock(&pstChnRes->semLock);

    return s32Ret;

EXIT:
    _MI_SED_FreeImage(&stThrImg);
    _MI_SED_FreeImage(&stSadImg);
    MI_SYS_ChnOutputPortPutBuf(hHandle);
    CamOsMutexUnlock(&pstChnRes->semLock);

    return s32Ret;
}

static inline MI_S32 _MI_SED_MotionDetectDeinit(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    _MI_SED_FreeBuffer(&pstChnRes->stMotionDetectAttr.iveHist);

    s32Ret = _MI_SED_FreeImage(&pstChnRes->stMotionDetectAttr.iveSrc);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("_MI_SED_FreeImage error[0x%x]\n", s32Ret);
    }

    s32Ret = _MI_SED_FreeImage(&pstChnRes->stiveLastImg);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("_MI_SED_FreeImage error[0x%x]\n", s32Ret);
    }

    s32Ret = MI_IVE_Destroy(pstChnRes->stMotionDetectAttr.iveHandle);
    if (s32Ret != MI_SUCCESS)
    {
        SED_ERR("MI_IVE_Destroy error[0x%x]\n", s32Ret);
    }

    return s32Ret;
}

void _MI_SED_WorkThread(void *arg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = (_MI_SED_ChnRes_t *)arg;
    MI_S32 s32Idx;

    assert(pstChnRes);
    assert(pstChnRes->bCreate);

    if (E_MI_IVEOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
        prctl(PR_SET_NAME, "SED_IVE_DETCTOR");
    else if (E_MI_CNNOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
        prctl(PR_SET_NAME, "SED_CNN_WorkThread");
    else if (E_MI_MOTIONDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
        prctl(PR_SET_NAME, "SED_Motion_WorkThread");

    while (pstChnRes->bCreate)
    {
        if (FALSE == pstChnRes->bStart)
        {
            CamOsConditionTimedWait(&pstChnRes->cond, TRUE == pstChnRes->bStart, 1000);
            continue;
        }

        if (E_MI_IVEOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
        {
            s32Ret = _MI_SED_GetVDFResult(pstChnRes);
        }
        else if (E_MI_CNNOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
        {
            s32Ret = _MI_SED_DoCNNObjDetect(pstChnRes);
        }
        else if (E_MI_MOTIONDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
        {
            s32Ret = _MI_SED_DoMotionDetect(pstChnRes->u32ChnId);
        }

        if (MI_SUCCESS != s32Ret)
        {
            CamOsConditionTimedWait(&pstChnRes->cond, TRUE == s32Ret, 10);
            continue;
        }

        for (s32Idx = 0; s32Idx < SED_MAX_TARGET_CHN_NUM_PER_CHN; s32Idx++)
        {
            if (-1 != pstChnRes->s32TargetChn[s32Idx])
            {
                _MI_SED_SetVencParam(pstChnRes, pstChnRes->s32TargetChn[s32Idx]);
                if (E_MI_MOTIONDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
                {
                    _MI_SED_SetSmartDetInfo(pstChnRes->u32ChnId, pstChnRes->s32TargetChn[s32Idx]);
                }
            }
        }
    }

    if (MI_DBG_DEBUG == _stModRes.eDebugLevel)
    {
        SED_ERR("_MI_SED_WorkThread exit end\n");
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

static inline MI_S32 _MI_SED_Init(MI_SED_DetectorAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    int i, j;
    MI_DBG_LEVEL_e eDebugLevel = _stModRes.eDebugLevel;

    memset(&_stModRes, 0, sizeof(_MI_SED_ModRes_t));
    _stModRes.eDebugLevel = eDebugLevel;
    for (i = 0; i < SED_MAX_CHN_NUM; i++)
    {
        for (j = 0; j < SED_MAX_TARGET_CHN_NUM_PER_CHN; j++)
        {
            _stModRes.stChnRes[i].s32TargetChn[j] = -1;
        }
    }

    if (E_MI_IVEOBJDETECT_ALGOPARAM == pstAttr->stAlgoAttr.eType)
    {
        s32Ret = MI_VDF_Init();
        if (MI_SUCCESS != s32Ret)
        {
            _stModRes.bNeedReInitVDF = FALSE;
            SED_ERR("vdf init failed errno=%d\n", s32Ret);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_SED_Uninit(MI_SED_DetectorAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (TRUE == _stModRes.bNeedReInitVDF)
    {
        s32Ret = MI_VDF_Uninit();
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("Uninit VDF error[0x%x]\n", s32Ret);
        }
    }

    return s32Ret;
}

MI_S32 MI_SED_GetRect(MI_SED_CHN SedChn, MI_SED_RectInfo_t *pstRectInfo)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_SED_RectInfo_t stRectInfo;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }

    if (NULL == pstRectInfo)
    {
        return MI_ERR_SED_NULL_PTR;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    if (FALSE == pstChnRes->bCreate)
    {
        SED_ERR("MI_ERR_SED_UNEXIST\n");
        return MI_ERR_SED_UNEXIST;
    }

    CamOsMutexLock(&pstChnRes->semLock);
    stRectInfo.u32RectCount = pstChnRes->u32RectCount;
    memcpy(stRectInfo.stRect, pstChnRes->stRect, sizeof(MI_SED_Rect_t) * SED_MAX_ROI_NUM_PER_CHN);
    CamOsMutexUnlock(&pstChnRes->semLock);

    memcpy(pstRectInfo, &stRectInfo, sizeof(MI_SED_RectInfo_t));
    return MI_SUCCESS;
}

MI_S32 MI_SED_CreateChn(MI_SED_CHN SedChn, MI_SED_DetectorAttr_t *pstAttr)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_SED_INVALID_CHNID;
    }

    if (NULL == pstAttr)
    {
        return MI_ERR_SED_NULL_PTR;
    }

    s32Ret = _MI_SED_VerifyAttr(pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    _stModRes.bNeedReInitVDF = TRUE;
    if (FALSE == _stModRes.bInit)
    {
        s32Ret = _MI_SED_Init(pstAttr);
        if ((MI_SUCCESS != s32Ret) && (MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INITED) != s32Ret))
        {
            return s32Ret;
        }
        s32Ret = MI_SUCCESS;
        _stModRes.bInit = TRUE;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    if (TRUE == pstChnRes->bCreate)
    {
        return MI_ERR_SED_EXIST;
    }

    memcpy(&pstChnRes->stAttr, pstAttr, sizeof(MI_SED_DetectorAttr_t));
    CamOsConditionInit(&pstChnRes->cond);
    pstChnRes->bCreate = TRUE;
    pstChnRes->u32ChnId = SedChn;
    CamOsMutexInit(&pstChnRes->semLock);

    if (E_MI_IVEOBJDETECT_ALGOPARAM == pstAttr->stAlgoAttr.eType)
    {
        s32Ret = _MI_SED_CreateVDFChn(pstChnRes, pstAttr->stAlgoAttr.stIveObjDetectAlgo.u32VdfChn);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("Create VDF channel error[0x%x]\n", s32Ret);
            goto EXIT;
        }

        CamOsThreadCreate(&pstChnRes->threadWork, NULL, (void *)_MI_SED_WorkThread, pstChnRes);
    }
    else if (E_MI_CNNOBJDETECT_ALGOPARAM == pstAttr->stAlgoAttr.eType)
    {
        s32Ret = _MI_SED_CNNObjDetectInit(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("_MI_SED_CNNObjDetectInit error[0x%x]\n", s32Ret);
            goto EXIT;
        }

        s32Ret = MI_SYS_SetChnOutputPortDepth(0, &pstChnRes->stAttr.stInputAttr.stInputPort, 4, 6);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("MI_SYS_SetChnOutputPortDepth error[0x%x]\n", s32Ret);
            _MI_SED_CNNObjDetectDeinit(SedChn);
            goto EXIT;
        }

        CamOsThreadCreate(&pstChnRes->threadWork, NULL, (void *)_MI_SED_WorkThread, pstChnRes);
    }
    else if (E_MI_MOTIONDETECT_ALGOPARAM == pstAttr->stAlgoAttr.eType)
    {
        s32Ret = _MI_SED_MotionDetectInit(SedChn);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("_MI_SED_MotionDetectInit error[0x%x]\n", s32Ret);
            goto EXIT;
        }

        CamOsThreadCreate(&pstChnRes->threadWork, NULL, (void *)_MI_SED_WorkThread, pstChnRes);
    }

    return MI_SUCCESS;

EXIT:
    _MI_SED_ClearChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_SED_DestroyChn(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Idx = 0;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        SED_WRN("MI_ERR_VENC_INVALID_CHNID \n");
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    if (FALSE == pstChnRes->bCreate)
    {
        SED_WRN("MI_ERR_SED_UNEXIST \n");
        return MI_ERR_SED_UNEXIST;
    }

    CamOsMutexLock(&pstChnRes->semLock);

    if (pstChnRes->bStart)
    {
        s32Ret = MI_SED_StopDetector(SedChn);
        if (E_MI_ERR_NOT_INIT == s32Ret)
        {
            SED_WRN("maybe someone called MI_VDF_Uninit \n");
        }
        else if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("MI_SED_StopDetector error[0x%x]\n", s32Ret);
        }
    }

    pstChnRes->bCreate = FALSE;
    if (MI_DBG_DEBUG == _stModRes.eDebugLevel)
    {
        SED_ERR("exit sed _MI_SED_WorkThread\n");
    }

    CamOsMutexUnlock(&pstChnRes->semLock);
    CamOsConditionWakeUpAll(&pstChnRes->cond);

    CamOsThreadJoin(pstChnRes->threadWork);

    if (E_MI_IVEOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
    {
        s32Ret = _MI_SED_DestoryVDFChn(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn);
        if (E_MI_ERR_NOT_INIT == s32Ret)
        {
            SED_WRN("maybe someone called MI_VDF_Uninit \n");
        }
        else if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("_MI_SED_DestoryVDFChn error[0x%x]\n", s32Ret);
        }
        SED_INFO("finish _MI_SED_DestoryVDFChn\n");
    }
    else if (E_MI_CNNOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
    {
        _MI_SED_CNNObjDetectDeinit(SedChn);
        SED_ERR("finish _MI_SED_CNNObjDetectDeinit\n");
    }
    else if (E_MI_MOTIONDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
    {
        s32Ret = _MI_SED_MotionDetectDeinit(SedChn);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("_MI_SED_MotionDetectDeinit error[0x%x]\n", s32Ret);
        }
        SED_ERR("MI_IVE_Destroy success\n");
    }

    CamOsConditionDeinit(&pstChnRes->cond);
    CamOsMutexDestroy(&pstChnRes->semLock);
    _MI_SED_ClearChn(pstChnRes);
    for (s32Idx = 0; s32Idx < SED_MAX_CHN_NUM; s32Idx++)
    {
        if (TRUE == _stModRes.stChnRes[s32Idx].bCreate)
        {
            if (MI_DBG_DEBUG == _stModRes.eDebugLevel)
            {
                SED_ERR("enable multi sed chnnel!!!!\n");
            }
            return MI_SUCCESS;
        }
    }

    _MI_SED_Uninit(&pstChnRes->stAttr);

    _stModRes.bInit = FALSE;
    if (MI_DBG_DEBUG == _stModRes.eDebugLevel)
    {
        SED_ERR("_MI_SED_Uninit done\n");
    }
    return MI_SUCCESS;
}

MI_S32 MI_SED_StartDetector(MI_SED_CHN SedChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    if (FALSE == pstChnRes->bCreate)
    {
        SED_ERR("MI_ERR_SED_UNEXIST\n");
        return MI_ERR_SED_UNEXIST;
    }

    if (TRUE == pstChnRes->bStart)
    {
        SED_ERR("MI_ERR_SED_CHN_NOT_STOPED\n");
        return MI_ERR_SED_CHN_NOT_STOPED;
    }

    if (E_MI_IVEOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
    {
        s32Ret = _MI_SED_BindYUVtoVDF(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }

        s32Ret = MI_VDF_Run(E_MI_VDF_WORK_MODE_MD);
        if (MI_SUCCESS != s32Ret)
        {
            SED_ERR("Run VDF error[0x%x]\n", s32Ret);
            if (TRUE == _stModRes.bNeedReInitVDF)
            {
                MI_VDF_Uninit();
            }
            return s32Ret;
        }

        s32Ret = MI_VDF_EnableSubWindow(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, 0, 0, 1);
        if (MI_SUCCESS != s32Ret)
        {
            _MI_SED_UnBindYUVtoVDF(pstChnRes);
            return s32Ret;
        }
    }

    pstChnRes->bStart = TRUE;
    CamOsConditionWakeUpAll(&pstChnRes->cond);
    return MI_SUCCESS;
}

MI_S32 MI_SED_StopDetector(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (FALSE == pstChnRes->bCreate)
    {
        return MI_ERR_SED_UNEXIST;
    }

    if (FALSE == pstChnRes->bStart)
    {
        return MI_ERR_SED_CHN_NOT_STARTED;
    }

    if (E_MI_IVEOBJDETECT_ALGOPARAM == pstChnRes->stAttr.stAlgoAttr.eType)
    {
        if (TRUE == _stModRes.bNeedReInitVDF)
        {
            s32Ret = MI_VDF_Stop(E_MI_VDF_WORK_MODE_MD);
            if (MI_SUCCESS != s32Ret)
            {
                SED_ERR("MI_VDF_Stop error[0x%x]\n", s32Ret);
            }
        }

        s32Ret = MI_VDF_EnableSubWindow(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, 0, 0, 0);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }

        s32Ret = _MI_SED_UnBindYUVtoVDF(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
    }

    pstChnRes->bStart = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_SED_AttachToVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    int i = 0;

    if (SedChn >= SED_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    if ((TargetChn < 0) || (TargetChn >= VENC_MAX_CHN_NUM))
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    if (FALSE == pstChnRes->bCreate)
    {
        return MI_ERR_SED_UNEXIST;
    }

    for (i = 0; i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
    {
        if (-1 == pstChnRes->s32TargetChn[i])
        {
            pstChnRes->s32TargetChn[i] = TargetChn;
            return MI_SUCCESS;
        }
    }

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

    if ((TargetChn < 0) || (TargetChn >= VENC_MAX_CHN_NUM))
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _stModRes.stChnRes + SedChn;
    if (FALSE == pstChnRes->bCreate)
    {
        return MI_ERR_SED_UNEXIST;
    }

    for (i = 0; i < SED_MAX_TARGET_CHN_NUM_PER_CHN; i++)
    {
        if (TargetChn == pstChnRes->s32TargetChn[i])
        {
            pstChnRes->s32TargetChn[i] = -1;
            return MI_SUCCESS;
        }
    }

    return E_MI_ERR_ILLEGAL_PARAM;
}

MI_S32 MI_SED_SetDbgLevel(MI_DBG_LEVEL_e eLevel)
{
    _stModRes.eDebugLevel = eLevel;
    SED_ERR("sed debug level=%d\n", _stModRes.eDebugLevel);

    return MI_SUCCESS;
}
