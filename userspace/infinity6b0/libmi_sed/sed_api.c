#define MI_MODULE_NAME "sed"

#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ive_datatype.h"
#include "mi_sed_datatype.h"
#include "mi_vdf_datatype.h"
#include "mi_venc_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_assert.h"
#include "mi_ive.h"
#include "mi_md.h"
#include "mi_od.h"
#include "mi_sed.h"
#include "mi_sys.h"
#include "mi_vdf.h"
#include "mi_venc.h"
#include "mi_vg.h"
#include "mi_print.h"

typedef struct _MI_SED_MotionDetectAttr_s
{
    MI_IVE_HANDLE iveHandle;
    MI_IVE_SrcImage_t iveSrc;
    MI_IVE_DstMemInfo_t iveHist;
} _MI_SED_MotionDetectAttr_t;

typedef struct _MI_SED_ChnRes_s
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
    CamOsTcond_t cond;
    CamOsTimespec_t curr_time;
    CamOsTimespec_t wake_time;
} _MI_SED_ChnRes_t;

typedef struct _MI_SED_ModRes_s
{
    MI_BOOL bInit;
    _MI_SED_ChnRes_t stChnRes[64];
    MI_DBG_LEVEL_e eDebugLevel;
} _MI_SED_ModRes_t;

typedef struct _MI_SED_FdaOutputDataDesr_s
{
    float *pfBBox;
    float *pfScores;
    float *pDectCount;
    float *detectionClasses;
} _MI_SED_FdaOutputDataDesc_t;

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

typedef struct _MI_SED_CNNObjDetectAttr_s
{
} _MI_SED_CNNObjDetectAttr_t;

static _MI_SED_ModRes_t _stModRes;
static _MI_SED_CNNObjDetectAttr_t _astCNNObjDetectAttr[64];
static _MI_SED_CNN_AllROITrackHistInfo_t _stAllROITrackHistInfo;
static _MI_SED_IOUParam_t _stIOUParam;
static MI_S32 _s32SADClass[17] = {0, 10, 15, 20, 25, 30, 40, 50, 60, 70, 80, 90, 100, 120, 140, 160, 256};

MI_S32 _MI_SED_FreeMemory(uintptr_t phys_addr, uint8_t *virt_addr, int32_t size);

static MI_S32 _MI_SED_VerifyAttr(MI_SED_DetectorAttr_t *pstAttr)
{
    MI_ASSERT_FAIL("sed_api.c", 232, pstAttr);
    if (pstAttr->stInputAttr.u32FrameRateNum == 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 236);
        printf("Input frame rate is zero\n");
        printf("\033[0m");
        return -1608703997;
    }
    if (pstAttr->stInputAttr.u32Width == 0 || pstAttr->stInputAttr.u32Height == 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 243);
        printf("Input frame resolution(%u,%u) is invalid\n", pstAttr->stInputAttr.u32Width, pstAttr->stInputAttr.u32Height);
        printf("\033[0m");
        return -1608703997;
    }
    if ((pstAttr->stInputAttr.u32Width & 15) != 0 || (pstAttr->stInputAttr.u32Height & 3) != 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 250);
        printf("Input frame width(%u) should be 16 pixels align, height(%u) be 4 pixels align\n", pstAttr->stInputAttr.u32Width, pstAttr->stInputAttr.u32Height);
        printf("\033[0m");
        return -1608703997;
    }
    if (pstAttr->stInputAttr.stInputPort.eModId != E_MI_MODULE_ID_DIVP && pstAttr->stInputAttr.stInputPort.eModId != E_MI_MODULE_ID_VPE)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 256);
        printf("Input module only support divp and vpe, curr module[%d]\n", pstAttr->stInputAttr.stInputPort.eModId);
        printf("\033[0m");
        return -1608703997;
    }
    if (pstAttr->stAlgoAttr.eType > E_MI_MOTIONDETECT_ALGOPARAM)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 262);
        printf("Alog Attr type(%u) error \n", pstAttr->stAlgoAttr.eType);
        printf("\033[0m");
        return -1608703997;
    }
    if (pstAttr->stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM && pstAttr->stAlgoAttr.stIveObjDetectAlgo.u32VdfChn == 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 269);
        printf("stCNNObjDetectAlgo.u32MaxVariableBufSize == 0 \n");
        printf("\033[0m");
        return -1608703997;
    }
    return 0;
}

static MI_S32 _MI_SED_TransResultToRect(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_U32 dest_index;
    MI_U32 src_index;

    MI_ASSERT_FAIL("sed_api.c", 279, pstChnRes);
    if (pstChnRes->u8RegionNum == 0)
    {
        if (_stModRes.eDebugLevel == MI_DBG_ALL)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 284);
            printf("u8RegionNum=0,dest_index<%d\n", 16);
            printf("\033[0m");
        }
        for (dest_index = 0; dest_index <= 15; dest_index++)
        {
            pstChnRes->stRect[dest_index].u32Left = 0;
            pstChnRes->stRect[dest_index].u32Top = 0;
            pstChnRes->stRect[dest_index].u32Width = 0;
            pstChnRes->stRect[dest_index].u32Height = 0;
        }
        if (_stModRes.eDebugLevel == MI_DBG_ALL)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 297);
            printf("u32Left=%d u32Top=%d u32Width=%d u32Height=%d\n", pstChnRes->stRect[0].u32Left, pstChnRes->stRect[0].u32Left, pstChnRes->stRect[0].u32Width, pstChnRes->stRect[0].u32Height);
            printf("\033[0m");
        }
    }
    else
    {
        for (src_index = 0; (pstChnRes->u8RegionNum - 1) > src_index; src_index++)
        {
            for (dest_index = 0; ((pstChnRes->u8RegionNum - src_index) - 1) > dest_index; dest_index++)
            {
                if (pstChnRes->stRegion[dest_index + 1].u32Area > pstChnRes->stRegion[dest_index].u32Area)
                {
                    MDOBJ_t tmp = pstChnRes->stRegion[dest_index + 1];
                    pstChnRes->stRegion[dest_index + 1] = pstChnRes->stRegion[dest_index];
                    pstChnRes->stRegion[dest_index] = tmp;
                }
            }
        }
        for (src_index = 0; (pstChnRes->u8RegionNum - 1) > src_index; src_index++)
        {
            for (dest_index = src_index + 1; pstChnRes->u8RegionNum > dest_index; dest_index++)
            {
                if (pstChnRes->stRegion[src_index].u16Left <= pstChnRes->stRegion[dest_index].u16Left && pstChnRes->stRegion[src_index].u16Right >= pstChnRes->stRegion[dest_index].u16Right && pstChnRes->stRegion[src_index].u16Top <= pstChnRes->stRegion[dest_index].u16Top && pstChnRes->stRegion[src_index].u16Bottom >= pstChnRes->stRegion[dest_index].u16Bottom)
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
        for (src_index = 0; dest_index <= 15 && pstChnRes->u8RegionNum > src_index; src_index++)
        {
            if (pstChnRes->stRegion[src_index].u32Area != 0)
            {
                pstChnRes->stRect[dest_index].u32Left = pstChnRes->stRegion[src_index].u16Left;
                pstChnRes->stRect[dest_index].u32Top = pstChnRes->stRegion[src_index].u16Top;
                pstChnRes->stRect[dest_index].u32Width = pstChnRes->stRegion[src_index].u16Right - pstChnRes->stRegion[src_index].u16Left;
                pstChnRes->stRect[dest_index].u32Height = pstChnRes->stRegion[src_index].u16Bottom - pstChnRes->stRegion[src_index].u16Top;
                dest_index++;
                if (_stModRes.eDebugLevel == MI_DBG_ALL)
                {
                    printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 358);
                    printf("dest_index={%d,%d} u32Left=%d u32Top=%d u32Width=%d u32Height=%d\n", pstChnRes->u8RegionNum, dest_index, pstChnRes->stRect[0].u32Left, pstChnRes->stRect[0].u32Top, pstChnRes->stRect[0].u32Width, pstChnRes->stRect[0].u32Height);
                    printf("\033[0m");
                }
            }
        }
        while (dest_index <= 15)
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
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDF_Result_t stVdfResult;
    MI_S32 fgRegionNum = 0;

    MI_ASSERT_FAIL("sed_api.c", 385, pstChnRes);
    memset(&stVdfResult, 0, sizeof(MI_VDF_Result_t));
    stVdfResult.enWorkMode = E_MI_VDF_WORK_MODE_MD;
    s32Ret = MI_VDF_GetResult(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, &stVdfResult, 0);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (stVdfResult.stMdResult.u8Enable == 0)
    {
    }
    else
    {
        fgRegionNum = stVdfResult.stMdResult.pstMdResultObj->u8RegionNum;
        pstChnRes->u8RegionNum = fgRegionNum;
        if (fgRegionNum != 0)
        {
            memcpy(pstChnRes->stRegion, stVdfResult.stMdResult.pstMdResultObj->astRegion, fgRegionNum * 12);
        }
        s32Ret = _MI_SED_TransResultToRect(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 409);
            printf("_MI_SED_TransResultToRect error:0x%x\n", s32Ret);
            printf("\033[0m");
            return s32Ret;
        }
    }
    s32Ret = MI_VDF_PutResult(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn, &stVdfResult);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 417);
        printf("MI_VDF_PutResult error:0x%x\n", s32Ret);
        printf("\033[0m");
        return s32Ret;
    }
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

static void _MI_SED_HighestIOU(_MI_SED_CNN_ROITrack_t *pstCNNROITrack, _MI_SED_ROIBox_t *pstROIBox, _MI_SED_IOUInfo_t *pstIOUInfo)
{
    float iou = 0;
    float highest = 0;
    MI_S32 s32index = -1;
    MI_S32 s32idx;

    for (s32idx = 0; s32idx <= 15; s32idx++)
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

static void _MI_SED_CheckAction(_MI_SED_ROIBox_t *pstROIBox, _MI_SED_CNN_AllROITrackHistInfo_t *pstAllROITrackHistInfo, _MI_SED_ROIBox_t *pstOutROIBox)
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
        for (u32ROIIdx = 0; u32ROIIdx <= 15; u32ROIIdx++)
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
            MI_ASSERT_FAIL("sed_api.c", 532, s32ClassBoxCNT >= 0);
            if (stIOUInfo.s32HighestIOUIdx == -1)
            {
                continue;
            }
            if (stIOUInfo.s32HighestIOUIdx >= 0 && stIOUInfo.fHighestIOUVal >= _stIOUParam.fIOUDynmaicStatio)
            {
                if (stIOUInfo.fHighestIOUVal < _stIOUParam.fIOUStaticStatio)
                {
                    memcpy(&pstCNNROITrack->stLastDetBox, &stClassBox.stDetBox[stIOUInfo.s32HighestIOUIdx], sizeof(_MI_SED_DetBox_t));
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
                    memcpy(&pstCNNClassTracker->stROITrack[curentTrackedROICnt], &pstCNNClassTracker->stROITrack[u32Idx], sizeof(_MI_SED_CNN_ROITrack_t));
                }
                curentTrackedROICnt++;
            }
        }
        pstCNNClassTracker->s32ROITrackCNT = curentTrackedROICnt;
        for (u32Idx = 0; pstCNNClassTracker->s32ROITrackCNT > u32Idx; u32Idx++)
        {
            pstCNNROITrack = &pstCNNClassTracker->stROITrack[u32Idx];
            if (pstCNNROITrack->s32IOUHitHistCnt > _stIOUParam.s32IOUMinSize)
            {
                memcpy(&stFinishROIBox.stDetBox[u32FinishIdx], &pstCNNROITrack->stLastDetBox, sizeof(_MI_SED_DetBox_t));
                u32FinishIdx++;
            }
        }
    }
    *pstOutROIBox = stFinishROIBox;
}

static void _MI_SED_SetVencParam(_MI_SED_ChnRes_t *pstChnRes, MI_S32 targetChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Idx;
    MI_VENC_RoiCfg_t stRoi;
    MI_U32 u32VencWidth = 0;
    MI_U32 u32VencHeight = 0;
    MI_U32 u32SedWidth = 0;
    MI_U32 u32SedHeight = 0;
    MI_VENC_ChnAttr_t stVencChnAttr;

    MI_ASSERT_FAIL("sed_api.c", 610, pstChnRes);
    MI_ASSERT_FAIL("sed_api.c", 611, targetChn >= 0 && targetChn < (16));
    memset(&stVencChnAttr, 0, sizeof(MI_VENC_ChnAttr_t));
    s32Ret = MI_VENC_GetChnAttr(targetChn, &stVencChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 617);
        printf("MI_VENC_GetChnAttr error [0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    switch (stVencChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            u32VencWidth = stVencChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
            u32VencHeight = stVencChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32VencWidth = stVencChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
            u32VencHeight = stVencChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
            break;
        default:
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 631);
            printf("Only H.264/H.265 are supported.\n");
            printf("\033[0m");
    }
    u32SedWidth = pstChnRes->stAttr.stInputAttr.u32Width;
    u32SedHeight = pstChnRes->stAttr.stInputAttr.u32Height;
    pstChnRes->u32RectCount = 0;
    for (u32Idx = 0; u32Idx <= 15; u32Idx++)
    {
        memset(&stRoi, 0, sizeof(MI_VENC_RoiCfg_t));
        stRoi.bEnable = 1;
        stRoi.u32Index = u32Idx;
        if (pstChnRes->stRect[u32Idx].u32Width != 0 && pstChnRes->stRect[u32Idx].u32Height != 0)
        {
            stRoi.stRect.u32Left = (pstChnRes->stRect[u32Idx].u32Left * u32VencWidth / u32SedWidth) & 65534;
            stRoi.stRect.u32Top = (pstChnRes->stRect[u32Idx].u32Top * u32VencHeight / u32SedHeight) & 65534;
            stRoi.stRect.u32Width = (pstChnRes->stRect[u32Idx].u32Width * u32VencWidth / u32SedWidth) & 65534;
            stRoi.stRect.u32Height = (pstChnRes->stRect[u32Idx].u32Height * u32VencHeight / u32SedHeight) & 65534;
            stRoi.stRect.u32Left = (stRoi.stRect.u32Left >> 6) * 64;
            stRoi.stRect.u32Top = (stRoi.stRect.u32Top >> 6) * 64;
            stRoi.stRect.u32Width = (stRoi.stRect.u32Width + 63) & ~ 63;
            stRoi.stRect.u32Height = (stRoi.stRect.u32Height + 63) & ~ 63;
            if ((stRoi.stRect.u32Left + stRoi.stRect.u32Width) > u32VencWidth)
            {
                stRoi.stRect.u32Width = ((u32VencWidth - stRoi.stRect.u32Left) >> 6) * 64;
            }
            if ((stRoi.stRect.u32Top + stRoi.stRect.u32Height) > u32VencHeight)
            {
                stRoi.stRect.u32Height = ((u32VencHeight - stRoi.stRect.u32Top) >> 6) * 64;
            }
            if (_stModRes.eDebugLevel == MI_DBG_ALL)
            {
                printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 668);
                printf("roi:Left=%d,Top=%d,Width=%d,Height=%d\n", stRoi.stRect.u32Left, stRoi.stRect.u32Top, stRoi.stRect.u32Width, stRoi.stRect.u32Height);
                printf("\033[0m");
                goto out;
            }
        }
        else
        {
            stRoi.bEnable = 0;
        }
out:
        stRoi.bAbsQp = 0;
        stRoi.s32Qp = pstChnRes->stAttr.stTargetAttr.s32RltQp;
        if (pstChnRes->stRect[u32Idx].u32Width == 0)
        {
            stRoi.bEnable = 0;
        }
        else
        {
            if (_stModRes.eDebugLevel == MI_DBG_DEBUG)
            {
                printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 687);
                printf("roi:Left=%d,Top=%d,Width=%d,Height=%d\n", stRoi.stRect.u32Left, stRoi.stRect.u32Top, stRoi.stRect.u32Width, stRoi.stRect.u32Height);
                printf("\033[0m");
            }
            s32Ret = MI_VENC_SetRoiCfg(targetChn, &stRoi);
            if (s32Ret != MI_SUCCESS)
            {
                printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 693);
                printf("Set ROI error[0x%x]\n", s32Ret);
                printf("\033[0m");
            }
            pstChnRes->u32RectCount = u32Idx + 1;
        }
    }
}

static MI_S32 _MI_SED_BindYUVtoVDF(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Framerate = 0;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;

    MI_ASSERT_FAIL("sed_api.c", 706, pstChnRes);
    stSrcChnPort = pstChnRes->stAttr.stInputAttr.stInputPort;
    stDstChnPort.eModId = E_MI_MODULE_ID_VDF;
    stDstChnPort.u32ChnId = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32PortId = 0;
    u32Framerate = (pstChnRes->stAttr.stInputAttr.u32FrameRateDen << 16) & pstChnRes->stAttr.stInputAttr.u32FrameRateNum;
    s32Ret = MI_SYS_BindChnPort(&stSrcChnPort, &stDstChnPort, u32Framerate, u32Framerate);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 719);
        printf("Bind error[0x%x], Src:Mod(%d)Chn(%u)Dev(%u)Port(%u), Dst:Mod(%d)Chn(%u)Dev(%u)Port(%u)\n", s32Ret, stSrcChnPort.eModId, stSrcChnPort.u32ChnId, stSrcChnPort.u32DevId, stSrcChnPort.u32PortId, stDstChnPort.eModId, stDstChnPort.u32ChnId, stDstChnPort.u32DevId, stDstChnPort.u32PortId);
        printf("\033[0m");
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_SED_UnBindYUVtoVDF(_MI_SED_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;

    MI_ASSERT_FAIL("sed_api.c", 730, pstChnRes);
    stSrcChnPort = pstChnRes->stAttr.stInputAttr.stInputPort;
    stDstChnPort.eModId = E_MI_MODULE_ID_VDF;
    stDstChnPort.u32ChnId = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    stDstChnPort.u32DevId = 0;
    stDstChnPort.u32PortId = 0;
    s32Ret = MI_SYS_UnBindChnPort(&stSrcChnPort, &stDstChnPort);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 742);
        printf("UnBind error[0x%x], Src:Mod(%d)Chn(%u)Dev(%u)Port(%u), Dst:Mod(%d)Chn(%u)Dev(%u)Port(%u)\n", s32Ret, stSrcChnPort.eModId, stSrcChnPort.u32ChnId, stSrcChnPort.u32DevId, stSrcChnPort.u32PortId, stDstChnPort.eModId, stDstChnPort.u32ChnId, stDstChnPort.u32DevId, stDstChnPort.u32PortId);
        printf("\033[0m");
        return s32Ret;
    }
    return s32Ret;
}

static MI_S32 _MI_SED_CreateVDFChn(_MI_SED_ChnRes_t *pstChnRes, MI_VDF_CHANNEL vdfChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDF_ChnAttr_t stVdfAttr;

    MI_ASSERT_FAIL("sed_api.c", 754, pstChnRes);
    if (vdfChn > 7 || vdfChn < 0)
    {
        MI_ASSERT_FAIL("sed_api.c", 756, !"invalid vdf channel");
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
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[2].x = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Width - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[2].y = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Height - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[3].x = 0;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[3].y = (MI_U16)pstChnRes->stAttr.stInputAttr.u32Height - 1;
    stVdfAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode = MDALG_MODE_SAD;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.sensitivity = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u8Sensitivity;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.learn_rate = 2000;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.md_thr = 16;
    stVdfAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max = 0;
    s32Ret = MI_VDF_CreateChn(vdfChn, &stVdfAttr);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 788);
        printf("Create VDF channel error[0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    return s32Ret;
}

static MI_S32 _MI_SED_DestoryVDFChn(MI_VDF_CHANNEL vdfChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_VDF_DestroyChn(vdfChn);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 800);
        printf("Destory VDF channel error[0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    return s32Ret;
}

static MI_S32 _MI_SED_CNNObjDetectInit(_MI_SED_ChnRes_t *pstChnRes)
{
    return 8;
}

static void _MI_SED_CNNObjDoTrack(_MI_SED_ChnRes_t *pstChnRes, _MI_SED_FdaOutputDataDesc_t *pstFdaOutputData)
{
}

static MI_S32 _MI_SED_InferenceFDANetwork(_MI_SED_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t stBufInfo)
{
    return 8;
}

static MI_S32 _MI_SED_DoCNNObjDetect(_MI_SED_ChnRes_t *pstChnRes)
{
    return 8;
}

static MI_S32 _MI_SED_CNNObjDetectDeinit(MI_SED_CHN SedChn)
{
    return 8;
}

MI_S32 _MI_SED_AllocateMemory(int size, MI_PHY *phys_addr, uint8_t **virt_addr)
{
    MI_PHY phys;
    MI_S32 s32Ret = MI_SUCCESS;

    char heap_name[] = "mma_heap_name0";
    s32Ret = MI_SYS_MMA_Alloc((MI_U8 *)heap_name, size, &phys);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("can't allocate from MI SYS (size: %d, ret: %d)\n", size, s32Ret);
        return s32Ret;
    }
    s32Ret = MI_SYS_Mmap(phys, size, (void **)virt_addr, 1);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("can't map memory from MI SYS (phys: 0x%llx, size: %d, ret: %d)\n", phys, size, s32Ret);
        MI_SYS_MMA_Free(phys);
        return s32Ret;
    }
    *phys_addr = phys;
    return 0;
}

MI_S32 _MI_SED_GetImageSize(MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Height, MI_S32 *pas32ComponentSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (u16Stride == 0 || u16Height == 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1208);
        printf("_MI_SED_GetImageSize error, stride:%d height%d\n", u16Stride, u16Height);
        printf("\033[0m");
        return 3;
    }
    MI_ASSERT_FAIL("sed_api.c", 1212, pas32ComponentSize);
    switch (eImageType)
    {
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            *pas32ComponentSize = u16Stride * u16Height * sizeof(MI_U64);
            break;
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
            *pas32ComponentSize = u16Stride * u16Height * sizeof(MI_U32);
            break;
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
            *pas32ComponentSize = u16Stride * u16Height * sizeof(MI_U16);
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
            *pas32ComponentSize = u16Stride * u16Height;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
            *pas32ComponentSize = u16Stride * u16Height * sizeof(MI_U8) * 3;
            break;
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
            *pas32ComponentSize = u16Stride * u16Height * sizeof(MI_U16);
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
            *pas32ComponentSize = u16Stride * u16Height;
            pas32ComponentSize[1] = u16Stride * u16Height * sizeof(MI_U8) / 2;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
            *pas32ComponentSize = u16Stride * u16Height;
            pas32ComponentSize[1] = u16Stride * u16Height;
            break;
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            *pas32ComponentSize = u16Stride * u16Height;
            pas32ComponentSize[1] = u16Stride * u16Height;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            *pas32ComponentSize = u16Stride * u16Height;
            pas32ComponentSize[1] = u16Stride * u16Height;
            pas32ComponentSize[2] = u16Stride * u16Height;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
        default:
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1256);
            printf("Format:%u is not support!!\n", eImageType);
            printf("\033[0m");
            return -1610604541;
    }
    return s32Ret;
}

static MI_S32 _MI_SED_AllocateImage(MI_IVE_Image_t *pstImage, MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ComponentIdx;
    MI_S32 as32ComponentSize[3] = {0};

    memset(pstImage, 0, sizeof(MI_IVE_Image_t));
    pstImage->eType = eImageType;
    pstImage->u16Width = u16Width;
    pstImage->u16Height = u16Height;
    s32Ret = _MI_SED_GetImageSize(eImageType, u16Stride, u16Height, &as32ComponentSize[0]);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1283);
        printf("_MI_SED_GetImageSize error:0x%x\n", s32Ret);
        printf("\033[0m");
        return s32Ret;
    }
    switch (eImageType)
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
            _MI_SED_AllocateMemory(as32ComponentSize[0], &pstImage->aphyPhyAddr[0], &pstImage->apu8VirAddr[0]);
            pstImage->azu16Stride[0] = u16Stride;
            if (pstImage->apu8VirAddr[0] == NULL)
            {
                goto out;
            }
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            _MI_SED_AllocateMemory(as32ComponentSize[0], &pstImage->aphyPhyAddr[0], &pstImage->apu8VirAddr[0]);
            _MI_SED_AllocateMemory(as32ComponentSize[1], &pstImage->aphyPhyAddr[1], &pstImage->apu8VirAddr[1]);
            pstImage->azu16Stride[0] = u16Stride;
            pstImage->azu16Stride[1] = u16Stride;
            if (pstImage->apu8VirAddr[0] == NULL) goto out;
            if (pstImage->apu8VirAddr[1] == NULL) goto out;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            _MI_SED_AllocateMemory(as32ComponentSize[0], &pstImage->aphyPhyAddr[0], &pstImage->apu8VirAddr[0]);
            _MI_SED_AllocateMemory(as32ComponentSize[1], &pstImage->aphyPhyAddr[1], &pstImage->apu8VirAddr[1]);
            _MI_SED_AllocateMemory(as32ComponentSize[2], &pstImage->aphyPhyAddr[2], &pstImage->apu8VirAddr[2]);
            pstImage->azu16Stride[0] = u16Stride;
            pstImage->azu16Stride[1] = u16Stride;
            pstImage->azu16Stride[2] = u16Stride;
            if (pstImage->apu8VirAddr[0] == NULL) goto out;
            if (pstImage->apu8VirAddr[1] == NULL) goto out;
            if (pstImage->apu8VirAddr[2] == NULL) goto out;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
        default:
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1346);
            printf("Format:%u is not support!!\n", eImageType);
            printf("\033[0m");
            return -1610604541;
    }
    return s32Ret;
out:
    for (s32ComponentIdx = 0; s32ComponentIdx <= 2; s32ComponentIdx++)
    {
        if (pstImage->apu8VirAddr[s32ComponentIdx] != NULL)
        {
            _MI_SED_FreeMemory(pstImage->aphyPhyAddr[s32ComponentIdx], pstImage->apu8VirAddr[s32ComponentIdx], as32ComponentSize[s32ComponentIdx]);
        }
    }
    memset(pstImage, 0, sizeof(MI_IVE_Image_t));
    return -1610604532;
}

static MI_S32 _MI_SED_AllocateBuffer(MI_IVE_MemInfo_t *pstBuffer, MI_U32 u32Size)
{
    MI_S32 s32Ret = MI_SUCCESS;

    memset(pstBuffer, 0, sizeof(MI_IVE_MemInfo_t));
    pstBuffer->u32Size = u32Size;
    _MI_SED_AllocateMemory(u32Size, &pstBuffer->phyPhyAddr, &pstBuffer->pu8VirAddr);
    if (pstBuffer->pu8VirAddr == NULL)
    {
        s32Ret = -1610604532;
    }
    return s32Ret;
}

MI_S32 _MI_SED_FreeMemory(uintptr_t phys_addr, uint8_t *virt_addr, int32_t size)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYS_FlushInvCache(virt_addr, size);
    s32Ret = MI_SYS_Munmap(virt_addr, size) | s32Ret;
    s32Ret = MI_SYS_MMA_Free(phys_addr) | s32Ret;
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1395);
        printf("error occurs when free buffer to MI SYS\n");
        printf("\033[0m");
        return s32Ret;
    }
    return s32Ret;
}

MI_S32 _MI_SED_FreeImage(MI_IVE_Image_t *pstImage)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 as32ComponentSize[3] = {0};

    s32Ret = _MI_SED_GetImageSize(pstImage->eType, pstImage->azu16Stride[0], pstImage->u16Height, &as32ComponentSize[0]);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1410);
        printf("_MI_SED_GetImageSize error:0x%x\n", s32Ret);
        printf("\033[0m");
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
            s32Ret = _MI_SED_FreeMemory(pstImage->aphyPhyAddr[0], pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            s32Ret = _MI_SED_FreeMemory(pstImage->aphyPhyAddr[0], pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret = _MI_SED_FreeMemory(pstImage->aphyPhyAddr[1], pstImage->apu8VirAddr[1], as32ComponentSize[1]) | s32Ret;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            s32Ret = _MI_SED_FreeMemory(pstImage->aphyPhyAddr[0], pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret = _MI_SED_FreeMemory(pstImage->aphyPhyAddr[1], pstImage->apu8VirAddr[1], as32ComponentSize[1]) | s32Ret;
            s32Ret = _MI_SED_FreeMemory(pstImage->aphyPhyAddr[2], pstImage->apu8VirAddr[2], as32ComponentSize[2]) | s32Ret;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
        default:
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1443);
            printf("Format:%u is not support!!\n", pstImage->eType);
            printf("\033[0m");
            s32Ret = -1610604541;
    }
    memset(pstImage, 0, sizeof(MI_IVE_Image_t));
    return s32Ret;
}

MI_S32 _MI_SED_FlushInvCacheImage(MI_IVE_Image_t *pstImage)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 as32ComponentSize[3] = {0};

    s32Ret = _MI_SED_GetImageSize(pstImage->eType, pstImage->azu16Stride[0], pstImage->u16Height, &as32ComponentSize[0]);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1460);
        printf("_MI_SED_GetImageSize error:0x%x\n", s32Ret);
        printf("\033[0m");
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
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[1], as32ComponentSize[1]) | s32Ret;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[0], as32ComponentSize[0]);
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[1], as32ComponentSize[1]) | s32Ret;
            s32Ret = MI_SYS_FlushInvCache(pstImage->apu8VirAddr[2], as32ComponentSize[2]) | s32Ret;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
        default:
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1493);
            printf("Format:%u is not support!!\n", pstImage->eType);
            printf("\033[0m");
            s32Ret = -1610604541;
    }
    return s32Ret;
}

static MI_S32 _MI_SED_FreeBuffer(MI_IVE_MemInfo_t *pstBuffer)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_SED_FreeMemory(pstBuffer->phyPhyAddr, pstBuffer->pu8VirAddr, pstBuffer->u32Size);
    memset(pstBuffer, 0, sizeof(MI_IVE_MemInfo_t));
    return s32Ret;
}

static MI_S32 _MI_SED_CalcSAD(MI_S32 *ps32Hist, MI_S32 s32StarIdx, MI_S32 s32EndIdx)
{
    MI_S32 s32Idx = 0;
    MI_S32 s32Sum = 0;

    for (s32Idx = s32StarIdx; s32Idx < s32EndIdx; s32Idx++)
    {
        s32Sum = (*ps32Hist) + s32Sum;
        ps32Hist = (ps32Hist + 1);
    }
    return s32Sum;
}

static MI_S32 _MI_SED_SetSmartDetInfo(MI_SED_CHN SedChn, MI_S32 targetChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_VENC_SmartDetInfo_t stSmartDetInfo;

    if (SedChn > 63)
    {
        return -1608703998;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    memset(&stSmartDetInfo, 0, sizeof(MI_VENC_SmartDetInfo_t));
    stSmartDetInfo.eSmartDetType = E_MI_VENC_MD_DET;
    memcpy(&stSmartDetInfo.stMdInfo, &pstChnRes->stSmartDetInfo.stMdInfo, sizeof(MI_VENC_MdInfo_t));
    if (_stModRes.eDebugLevel == MI_DBG_DEBUG)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1544);
        printf("input1 %d \n", stSmartDetInfo.stMdInfo.u16SadRangeRatio[0]);
        printf("\033[0m");
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1545);
        printf("input2 %d \n", stSmartDetInfo.stMdInfo.u16SadRangeRatio[1]);
        printf("\033[0m");
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1546);
        printf("input3 %d \n", stSmartDetInfo.stMdInfo.u16SadRangeRatio[3]);
        printf("\033[0m");
    }
    s32Ret = MI_VENC_SetSmartDetInfo(targetChn, &stSmartDetInfo);
    return s32Ret;
}

static MI_S32 _MI_SED_MotionDetectInit(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret;
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Width;
    MI_S32 s32Hight;
    MI_IVE_DstMemInfo_t *piveHist;
    MI_IVE_SrcImage_t *piveSrc;

    if (SedChn > 63)
    {
        return -1608703998;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    CamOsMutexLock(&pstChnRes->semLock);
    pstChnRes->stMotionDetectAttr.iveHandle = pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn;
    s32Width = pstChnRes->stAttr.stInputAttr.u32Width;
    s32Hight = pstChnRes->stAttr.stInputAttr.u32Height;
    piveHist = &pstChnRes->stMotionDetectAttr.iveHist;
    piveSrc = &pstChnRes->stMotionDetectAttr.iveSrc;
    memset(piveSrc, 0, sizeof(MI_IVE_SrcImage_t));
    memset(piveHist, 0, sizeof(MI_IVE_DstMemInfo_t));
    s32Ret = MI_IVE_Create(pstChnRes->stMotionDetectAttr.iveHandle);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1587);
        printf("Could not create IVE handle\n");
        printf("\033[0m");
    }
    else
    {
        s32Ret = _MI_SED_AllocateImage(piveSrc, E_MI_IVE_IMAGE_TYPE_U8C1, s32Width, s32Width, s32Hight);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1595);
            printf("Can't allocate input buffer\n");
            printf("\033[0m");
        }
        else
        {
            s32Ret = _MI_SED_AllocateImage(&pstChnRes->stiveLastImg, E_MI_IVE_IMAGE_TYPE_U8C1, s32Width, s32Width, s32Hight);
            if (s32Ret != MI_SUCCESS)
            {
                printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1602);
                printf("Can't allocate input buffer\n");
                printf("\033[0m");
            }
            else
            {
                s32Ret = _MI_SED_AllocateBuffer(piveHist, 1024);
                if (s32Ret != MI_SUCCESS)
                {
                    printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1610);
                    printf("Can't allocate output buffer\n");
                    printf("\033[0m");
                    _MI_SED_FreeImage(&pstChnRes->stiveLastImg);
                }
                else
                {
                    CamOsMutexUnlock(&pstChnRes->semLock);
                    return s32Ret;
                }
            }
            _MI_SED_FreeImage(piveSrc);
        }
        MI_IVE_Destroy(pstChnRes->stMotionDetectAttr.iveHandle);
    }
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
    MI_IVE_SadCtrl_t stSadCtrl = {0};

    stSadCtrl.eMode = E_MI_IVE_SAD_MODE_MB_8X8;
    stSadCtrl.eOutCtrl = E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD;
    if (SedChn > 63)
    {
        return -1608703998;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    CamOsMutexLock(&pstChnRes->semLock);
    s32Width = pstChnRes->stAttr.stInputAttr.u32Width;
    s32Hight = pstChnRes->stAttr.stInputAttr.u32Height;
    piveHist = &pstChnRes->stMotionDetectAttr.iveHist;
    piveSrc = &pstChnRes->stMotionDetectAttr.iveSrc;
    piveHandle = &pstChnRes->stMotionDetectAttr.iveHandle;
    memcpy(&stChnInputPort, &pstChnRes->stAttr.stInputAttr.stInputPort, sizeof(MI_SYS_ChnPort_t));
    switch (stChnInputPort.eModId)
    {
        case E_MI_MODULE_ID_VPE:
        case E_MI_MODULE_ID_DIVP:
            s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnInputPort, &stBufInfo, &hHandle);
            if (s32Ret != MI_SUCCESS) goto out;
            break;
        default:
            MI_ASSERT_FAIL("sed_api.c", 1678, 0);
    }
    s32Ret = _MI_SED_AllocateImage(&stSadImg, E_MI_IVE_IMAGE_TYPE_U8C1, (s32Width) / 8, (s32Width) / 8, (s32Hight) / 8);
    s32Ret = _MI_SED_AllocateImage(&stThrImg, E_MI_IVE_IMAGE_TYPE_U8C1, (s32Width) / 8, (s32Width) / 8, (s32Hight) / 8) | s32Ret;
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1687);
        printf("_MI_SED_AllocateImage return ERROR 0x%X\n", s32Ret);
        printf("\033[0m");
    }
    else
    {
        memcpy(piveSrc->apu8VirAddr[0], stBufInfo.stFrameData.pVirAddr[0], s32Width * s32Hight);
        MI_SYS_FlushInvCache(piveSrc->apu8VirAddr[0], s32Width * s32Hight);
        s32Ret = MI_IVE_Sad(*piveHandle, piveSrc, &pstChnRes->stiveLastImg, &stSadImg, &stThrImg, &stSadCtrl, 0);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1698);
            printf("MI_IVE_Sad() return ERROR 0x%X\n", s32Ret);
            printf("\033[0m");
        }
        else
        {
            _MI_SED_FlushInvCacheImage(&stSadImg);
            s32Ret = MI_IVE_Hist(*piveHandle, &stSadImg, piveHist, 0);
            if (s32Ret != MI_SUCCESS)
            {
                printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1708);
                printf("MI_IVE_Hist() return ERROR 0x%X\n", s32Ret);
                printf("\033[0m");
            }
            else
            {
                s32Ret = MI_SYS_FlushInvCache(piveHist->pu8VirAddr, piveHist->u32Size);
                ps32Hist = (MI_S32 *)piveHist->pu8VirAddr;
                for (s32Idx = 0; s32Idx <= 15; s32Idx++)
                {
                    s32Temp = (int)((((float)_MI_SED_CalcSAD(ps32Hist, _s32SADClass[s32Idx], _s32SADClass[s32Idx + 1])) / ((float)(((s32Width) / 8) * ((s32Hight) / 8)))) * 256.0f);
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
                    ps32Hist = &ps32Hist[(_s32SADClass[s32Idx + 1]) - _s32SADClass[s32Idx]];
                }
                s32Ret = _MI_SED_FreeImage(&stThrImg);
                s32Ret = _MI_SED_FreeImage(&stSadImg) | s32Ret;
                if (s32Ret != MI_SUCCESS)
                {
                    printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1741);
                    printf("_MI_SED_FreeImage return ERROR 0x%x\n", s32Ret);
                    printf("\033[0m");
                    goto out2;
                }
                memcpy(pstChnRes->stiveLastImg.apu8VirAddr[0], stBufInfo.stFrameData.pVirAddr[0], s32Width * s32Hight);
                MI_SYS_FlushInvCache(pstChnRes->stiveLastImg.apu8VirAddr[0], s32Width * s32Hight);
                MI_SYS_ChnOutputPortPutBuf(hHandle);
out:
                CamOsMutexUnlock(&pstChnRes->semLock);
                return s32Ret;
            }
        }
    }
    _MI_SED_FreeImage(&stThrImg);
    _MI_SED_FreeImage(&stSadImg);
out2:
    MI_SYS_ChnOutputPortPutBuf(hHandle);
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;
}

static MI_S32 _MI_SED_MotionDetectDeinit(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn > 63)
    {
        return -1608703998;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    s32Ret = _MI_SED_FreeBuffer(&pstChnRes->stMotionDetectAttr.iveHist);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1779);
        printf("_MI_SED_FreeBuffer error[0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    s32Ret = _MI_SED_FreeImage(&pstChnRes->stMotionDetectAttr.iveSrc);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1785);
        printf("_MI_SED_FreeImage error[0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    s32Ret = _MI_SED_FreeImage(&pstChnRes->stiveLastImg);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1791);
        printf("_MI_SED_FreeImage error[0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    s32Ret = MI_IVE_Destroy(pstChnRes->stMotionDetectAttr.iveHandle);
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1797);
        printf("MI_IVE_Destroy error[0x%x]\n", s32Ret);
        printf("\033[0m");
    }
    return s32Ret;
}

void _MI_SED_WorkThread(void *arg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = arg;
    MI_S32 s32Idx = 0;

    MI_ASSERT_FAIL("sed_api.c", 1809, pstChnRes);
    MI_ASSERT_FAIL("sed_api.c", 1810, pstChnRes->bCreate);
    while (pstChnRes->bCreate != 0)
    {
        if (pstChnRes->bStart == 0)
        {
            CamOsMutexLock(&pstChnRes->cond_mutex);
            CamOsGetTimeOfDay(&pstChnRes->curr_time);
            pstChnRes->wake_time.nSec = pstChnRes->curr_time.nSec + 1;
            pstChnRes->wake_time.nNanoSec = pstChnRes->curr_time.nNanoSec;
            CamOsTcondTimedWait(&pstChnRes->cond, 1000);
            CamOsMutexUnlock(&pstChnRes->cond_mutex);
        }
        else
        {
            if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
            {
                s32Ret = _MI_SED_GetVDFResult(pstChnRes);
            }
            else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
            {
                s32Ret = 8;
            }
            else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_MOTIONDETECT_ALGOPARAM)
            {
                s32Ret = _MI_SED_DoMotionDetect(pstChnRes->u32ChnId);
            }
            if (s32Ret != MI_SUCCESS)
            {
                CamOsMutexLock(&pstChnRes->cond_mutex);
                CamOsGetTimeOfDay(&pstChnRes->curr_time);
                pstChnRes->wake_time.nSec = pstChnRes->curr_time.nSec + 1;
                pstChnRes->wake_time.nNanoSec = pstChnRes->curr_time.nNanoSec;
                CamOsTcondTimedWait(&pstChnRes->cond, 10);
                CamOsMutexUnlock(&pstChnRes->cond_mutex);
            }
            else
            {
                for (s32Idx = 0; s32Idx <= 7; s32Idx++)
                {
                    if (pstChnRes->s32TargetChn[s32Idx] == -1)
                    {
                        continue;
                    }
                    _MI_SED_SetVencParam(pstChnRes, pstChnRes->s32TargetChn[s32Idx]);
                    if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_MOTIONDETECT_ALGOPARAM)
                    {
                        _MI_SED_SetSmartDetInfo(pstChnRes->u32ChnId, pstChnRes->s32TargetChn[s32Idx]);
                    }
                }
            }
        }
    }
}

static MI_S32 _MI_SED_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    int i;
    int j;

    memset(&_stModRes, 0, sizeof(_MI_SED_ModRes_t));
    for (i = 0; i <= 63; i++)
    {
        for (j = 0; j <= 7; j++)
        {
            _stModRes.stChnRes[i].s32TargetChn[j] = -1;
        }
    }
    s32Ret = MI_VDF_Init();
    if (s32Ret != MI_SUCCESS && s32Ret != 22)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1872);
        printf("Init VDF error[0x%x]\n", s32Ret);
        printf("\033[0m");
        return s32Ret;
    }
    return 0;
}

static MI_S32 _MI_SED_Uninit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_VDF_Uninit();
    if (s32Ret != MI_SUCCESS)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1885);
        printf("Uninit VDF error[0x%x]\n", s32Ret);
        printf("\033[0m");
        return s32Ret;
    }
    return s32Ret;
}

MI_S32 MI_SED_GetRect(MI_SED_CHN SedChn, MI_SED_RectInfo_t *pstRectInfo)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_SED_RectInfo_t stRectInfo;

    if (SedChn > 63)
    {
        return -1608703998;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1910);
        printf("MI_ERR_SED_UNEXIST\n");
        printf("\033[0m");
        return -1608703995;
    }
    stRectInfo.u32RectCount = pstChnRes->u32RectCount;
    memcpy(stRectInfo.stRect, pstChnRes->stRect, 256);
    *pstRectInfo = stRectInfo;
    return 0;
}

MI_S32 MI_SED_CreateChn(MI_SED_CHN SedChn, MI_SED_DetectorAttr_t *pstAttr)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (SedChn > 63)
    {
        return -1608703998;
    }
    if (pstAttr == NULL)
    {
        return -1608703994;
    }
    s32Ret = _MI_SED_VerifyAttr(pstAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (_stModRes.bInit == 0)
    {
        s32Ret = _MI_SED_Init();
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        _stModRes.bInit = 1;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 1)
    {
        return -1608703996;
    }
    pstChnRes->stAttr = *pstAttr;
    CamOsTcondInit(&pstChnRes->cond);
    CamOsMutexInit(&pstChnRes->cond_mutex);
    pstChnRes->bCreate = 1;
    pstChnRes->u32ChnId = SedChn;
    CamOsMutexInit(&pstChnRes->semLock);
    if (pstAttr->stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_CreateVDFChn(pstChnRes, pstAttr->stAlgoAttr.stIveObjDetectAlgo.u32VdfChn);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 1981);
            printf("Create VDF channel error[0x%x]\n", s32Ret);
            printf("\033[0m");
            goto out;
        }
        CamOsThreadCreate(&pstChnRes->threadWork, 0, (void *)_MI_SED_WorkThread, pstChnRes);
        prctl(PR_SET_NAME, (unsigned long)"SED_IVE_DETCTOR");
    }
    else if (pstAttr->stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2015);
        printf("Current chip cannot support this type[%d]\n", pstAttr->stAlgoAttr.eType);
        printf("\033[0m");
        s32Ret = 8;
    }
    else if (pstAttr->stAlgoAttr.eType == E_MI_MOTIONDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_MotionDetectInit(SedChn);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2024);
            printf("_MI_SED_MotionDetectInit error[0x%x]\n", s32Ret);
            printf("\033[0m");
            goto out;
        }
        CamOsThreadCreate(&pstChnRes->threadWork, 0, (void *)_MI_SED_WorkThread, pstChnRes);
        prctl(PR_SET_NAME, (unsigned long)"SED_Motion_WorkThread");
    }
    return 0;
out:
    memset(pstChnRes, 0, sizeof(_MI_SED_ChnRes_t));
    return s32Ret;
}

MI_S32 MI_SED_DestroyChn(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Idx;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn > 63)
    {
        printf("\033[1;33m[SED WRN]:%s[%d]: ", __FUNCTION__, 2050);
        printf("MI_ERR_VENC_INVALID_CHNID \n");
        printf("\033[0m");
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        printf("\033[1;33m[SED WRN]:%s[%d]: ", __FUNCTION__, 2057);
        printf("MI_ERR_SED_UNEXIST \n");
        printf("\033[0m");
        return -1608703995;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->bStart != 0)
    {
        s32Ret = MI_SED_StopDetector(SedChn);
        if (s32Ret == 21)
        {
            printf("\033[1;33m[SED WRN]:%s[%d]: ", __FUNCTION__, 2067);
            printf("maybe someone called MI_VDF_Uninit \n");
            printf("\033[0m");
        }
        else if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2071);
            printf("MI_SED_StopDetector error[0x%x]\n", s32Ret);
            printf("\033[0m");
        }
    }
    pstChnRes->bCreate = 0;
    CamOsMutexLock(&pstChnRes->cond_mutex);
    CamOsTcondSignal(&pstChnRes->cond);
    CamOsMutexUnlock(&pstChnRes->cond_mutex);
    CamOsThreadJoin(pstChnRes->threadWork);
    if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_DestoryVDFChn(pstChnRes->stAttr.stAlgoAttr.stIveObjDetectAlgo.u32VdfChn);
        if (s32Ret == 21)
        {
            printf("\033[1;33m[SED WRN]:%s[%d]: ", __FUNCTION__, 2087);
            printf("maybe someone called MI_VDF_Uninit \n");
            printf("\033[0m");
        }
        else if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2091);
            printf("_MI_SED_DestoryVDFChn error[0x%x]\n", s32Ret);
            printf("\033[0m");
        }
        printf("\033[1;37m[SED INFO]:%s[%d]: ", __FUNCTION__, 2093);
        printf("finish _MI_SED_DestoryVDFChn\n");
        printf("\033[0m");
    }
    else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_CNNOBJDETECT_ALGOPARAM)
    {
        s32Ret = 8;
    }
    else if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_MOTIONDETECT_ALGOPARAM)
    {
        s32Ret = _MI_SED_MotionDetectDeinit(SedChn);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2109);
            printf("_MI_SED_MotionDetectDeinit error[0x%x]\n", s32Ret);
            printf("\033[0m");
        }
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2111);
        printf("MI_IVE_Destroy success\n");
        printf("\033[0m");
    }
    CamOsTcondDeinit(&pstChnRes->cond);
    CamOsMutexDestroy(&pstChnRes->cond_mutex);
    CamOsMutexUnlock(&pstChnRes->semLock);
    CamOsMutexDestroy(&pstChnRes->semLock);
    memset(pstChnRes, 0, sizeof(_MI_SED_ChnRes_t));
    for (s32Idx = 0; s32Idx <= 63; s32Idx++)
    {
        if (_stModRes.stChnRes[s32Idx].bCreate == 1)
        {
            return 0;
        }
    }
    _MI_SED_Uninit();
    _stModRes.bInit = 0;
    return 0;
}

MI_S32 MI_SED_StartDetector(MI_SED_CHN SedChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (SedChn > 63)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2147);
        printf("MI_ERR_SED_UNEXIST\n");
        printf("\033[0m");
        return -1608703995;
    }
    if (pstChnRes->bStart == 1)
    {
        printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2152);
        printf("MI_ERR_SED_CHN_NOT_STOPED\n");
        printf("\033[0m");
        return -1608703980;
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
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2165);
            printf("Run VDF error[0x%x]\n", s32Ret);
            printf("\033[0m");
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
    pstChnRes->bStart = 1;
    CamOsMutexLock(&pstChnRes->cond_mutex);
    CamOsTcondSignal(&pstChnRes->cond);
    CamOsMutexUnlock(&pstChnRes->cond_mutex);
    return 0;
}

MI_S32 MI_SED_StopDetector(MI_SED_CHN SedChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_SED_ChnRes_t *pstChnRes = NULL;

    if (SedChn > 63)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        return -1608703995;
    }
    if (pstChnRes->bStart == 0)
    {
        return -1608703981;
    }
    if (pstChnRes->stAttr.stAlgoAttr.eType == E_MI_IVEOBJDETECT_ALGOPARAM)
    {
        s32Ret = MI_VDF_Stop(0);
        if (s32Ret != MI_SUCCESS)
        {
            printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2207);
            printf("MI_VDF_Stop error[0x%x]\n", s32Ret);
            printf("\033[0m");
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
    pstChnRes->bStart = 0;
    return 0;
}

MI_S32 MI_SED_AttachToVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    int i = 0;

    if (SedChn > 63)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (TargetChn > 15U)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        return -1608703995;
    }
    for (i = 0; i <= 7; i++)
    {
        if (pstChnRes->s32TargetChn[i] == -1)
        {
            pstChnRes->s32TargetChn[i] = TargetChn;
            return 0;
        }
    }
    return 18;
}

MI_S32 MI_SED_DetachFromVencChn(MI_SED_CHN SedChn, MI_SED_TARGET_CHN TargetChn)
{
    _MI_SED_ChnRes_t *pstChnRes = NULL;
    int i = 0;

    if (SedChn > 63)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (TargetChn > 15U)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _stModRes.stChnRes + SedChn;
    if (pstChnRes->bCreate == 0)
    {
        return -1608703995;
    }
    for (i = 0; i <= 7; i++)
    {
        if (pstChnRes->s32TargetChn[i] == TargetChn)
        {
            pstChnRes->s32TargetChn[i] = -1;
            return 0;
        }
    }
    return 3;
}

MI_S32 MI_SED_SetDbgLevel(MI_DBG_LEVEL_e eLevel)
{
    _stModRes.eDebugLevel = eLevel;
    printf("\033[1;31m[SED ERR]:%s[%d]: ", __FUNCTION__, 2293);
    printf("sed debug level=%d\n", _stModRes.eDebugLevel);
    printf("\033[0m");
    return 0;
}
