#include <string.h>
#include "ispalgo_types.h"
#include "drv_ms_rwcfg.h"
#include "dbg_id.h"
#include "sgs_isp_general.h"
#include "mi_isp_ae_datatype.h"
#include "isp_3a_if.h"
#include "iq_utility.h"
#include "drv_cam_ae.h"
#include "cam_os_wrapper.h"
#include "mi_isp_cus3a_api.h"
#include <math.h>

#define AE_FABS(x) (((x) < 0) ? -(x) : (x))
#define AE_FNX10(f) CAM_OS_MIN(CAM_OS_MAX((f), 10), 220)
#define FNX102AVXBASE(FNx10) (log2(CAM_OS_MAX((FNx10), 1) / 10.0) * 16384 * 2 + 0.5)
#define USEC2TVXBASE(Usec) (log2(CAM_OS_MAX((Usec), 1) / 1000000.0) * -16384)
#define GAIN2SVXBASE(Gain) (log2(CAM_OS_MAX((Gain), 1) * 100.0 / 3200) * 16384)
#define TV2USEC(TVxBASE) (pow(2, -((TVxBASE) / 16384.0)) * 1000000)
#define AVXBASE2FNX10(AVxBASE) (MS_U32)(pow(2, (AVxBASE) / 32768.0) * 10 + 0.5)
#define AE_CLAMP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))
#define AE_U32MAX(x, lo) CAM_OS_MAX((MS_U32)(x), (MS_U32)(lo))
#define AE_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))
#define AE_ARRAY_NUM(a) (sizeof(a) / sizeof((a)[0]))
#define AE_ABS(x) (((x) < 0) ? -(x) : (x))
#define AE_SHORT_HIST_VALID(h) (((h)->eHDRType != E_AE_HDR_TYPE_DISABLE) && ((h)->eHDRCfgType != E_AE_HDR_CFG_TYPE_OFF) && ((h)->eHDRCfgType != E_AE_HDR_CFG_TYPE_DCG) \
                                && ((h)->eHDRCfgType != E_AE_HDR_CFG_TYPE_COMP))
#define AE_RATIO2BV(r) ((MS_FLOAT)(MS_S32)(log2(CAM_OS_MAX((r), 1)) * 16384))
#define SV2GAIN(SVxBASE) (pow(2, (SVxBASE) / 16384.0) * 3.125 / 100 * 1024)

static MS_S32 _DRV_CAM_AE_CalLumY(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_StrategyExGetToneY(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_StrategyExGetCntPcntx10(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_StrategyExGetGmBlendRatio(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_StrategyExGetSceneTarget(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_StrategyExGetSceneDR(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_GetStrategyBTDT(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_GetSceneTarget(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_GetSceneDynamicRange(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_GetToneBalanceTarget(cam_ae_handle_t *handle);
static MS_U32 _DRV_CAM_AE_CalSortYByPcent(cam_ae_handle_t *handle, MS_U8 idx, MS_CAM_BOOL bFromHigh, MS_U32 u4Pcent);
static MS_S32 _DRV_CAM_AE_CalPvExpo(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_CalPvExpoShort(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_CalPvExpoVeryShort(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_CalApexAuto2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
static MS_S32 _DRV_CAM_AE_CalApexAV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo);
static MS_S32 _DRV_CAM_AE_CalApexSV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo);
static MS_S32 _DRV_CAM_AE_CalApexTV(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo);
static MS_CAM_BOOL _DRV_CAM_AE_FurtherLimitOnAperture(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_FindClosestAV(cam_ae_handle_t *handle, MS_S32 i4AV, MS_U8 Mode, MS_U8 Nth);
static MS_S32 _DRV_CAM_AE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *pExpoVal);
static MS_U8 _DRV_CAM_AE_GetExpTblMaxIdx(cam_ae_handle_t *handle);
static MS_U8 _DRV_CAM_AE_GetExpTblMaxIdxShort(cam_ae_handle_t *handle);
static MS_CAM_BOOL _DRV_CAM_AE_IsConverged(cam_ae_handle_t *handle);
static MS_CAM_BOOL _DRV_CAM_AE_IsReachBoundary(cam_ae_handle_t *handle);
static MS_CAM_BOOL _DRV_CAM_AE_IsStable(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_CheckLinearity(cam_ae_handle_t *handle, AE_APEX_EXPO strPreExpo, AE_APEX_EXPO strCurExpo, MS_U32 u4PreYx10, MS_U32 u4CurYx10);
static MS_CAM_BOOL _DRV_CAM_AE_CheckTimeBuffer(cam_ae_handle_t *handle);
static MS_U8 _DRV_CAM_AE_GetExpTblMaxIdxVeryShort(cam_ae_handle_t *handle);
static void AE_ShowHdrDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam, const char *szFunc);
static MS_S32 _DRV_CAM_AE_FDAE(cam_ae_handle_t *handle);
static MS_U8 _DRV_CAM_AE_FdaeExGetIdx(cam_ae_handle_t *handle);
static void _DRV_CAM_AE_FdaeExSetStable(cam_ae_handle_t *handle);
static void _DRV_CAM_AE_FdaeExResetFace(cam_ae_handle_t *handle);
static MS_S32 _DRV_CAM_AE_FdaeEx(cam_ae_handle_t *handle);
static void _DRV_CAM_AE_ResetFdaeExVar(cam_ae_handle_t *handle);

static const MS_U32 g_entropy2Expx1000[511] = {
    26154, 25821, 25493, 25169, 24849, 24533, 24221, 23912, 23608, 23308, 23012, 22719,
    22430, 22145, 21863, 21585, 21311, 21039, 20772, 20508, 20247, 19989, 19735, 19484,
    19236, 18992, 18750, 18512, 18276, 18044, 17814, 17588, 17364, 17143, 16925, 16710,
    16497, 16288, 16080, 15876, 15674, 15475, 15278, 15083, 14892, 14702, 14515, 14331,
    14148, 13968, 13791, 13615, 13442, 13271, 13102, 12936, 12771, 12609, 12448, 12290,
    12134, 11980, 11827, 11677, 11528, 11382, 11237, 11094, 10953, 10814, 10676, 10540,
    10406, 10274, 10143, 10014, 9887, 9761, 9637, 9514, 9393, 9274, 9156, 9039,
    8924, 8811, 8699, 8588, 8479, 8371, 8265, 8160, 8056, 7953, 7852, 7752,
    7654, 7556, 7460, 7365, 7272, 7179, 7088, 6998, 6909, 6821, 6734, 6649,
    6564, 6481, 6398, 6317, 6236, 6157, 6079, 6001, 5925, 5850, 5775, 5702,
    5629, 5558, 5487, 5417, 5348, 5280, 5213, 5147, 5081, 5017, 4953, 4890,
    4828, 4766, 4706, 4646, 4587, 4529, 4471, 4414, 4358, 4303, 4248, 4194,
    4140, 4088, 4036, 3984, 3934, 3884, 3834, 3786, 3737, 3690, 3643, 3597,
    3551, 3506, 3461, 3417, 3374, 3331, 3288, 3247, 3205, 3165, 3124, 3085,
    3045, 3007, 2968, 2931, 2893, 2857, 2820, 2784, 2749, 2714, 2679, 2645,
    2612, 2578, 2546, 2513, 2481, 2450, 2419, 2388, 2357, 2328, 2298, 2269,
    2240, 2211, 2183, 2155, 2128, 2101, 2074, 2048, 2022, 1996, 1971, 1946,
    1921, 1896, 1872, 1849, 1825, 1802, 1779, 1756, 1734, 1712, 1690, 1669,
    1647, 1626, 1606, 1585, 1565, 1545, 1526, 1506, 1487, 1468, 1449, 1431,
    1413, 1395, 1377, 1360, 1342, 1325, 1308, 1292, 1275, 1259, 1243, 1227,
    1212, 1196, 1181, 1166, 1151, 1137, 1122, 1108, 1094, 1080, 1066, 1053,
    1039, 1026, 1013, 1000, 987, 975, 962, 950, 938, 926, 914, 903,
    891, 880, 869, 858, 847, 836, 825, 815, 804, 794, 784, 774,
    764, 755, 745, 736, 726, 717, 708, 699, 690, 681, 672, 664,
    655, 647, 639, 631, 623, 615, 607, 599, 592, 584, 577, 569,
    562, 555, 548, 541, 534, 527, 521, 514, 507, 501, 495, 488,
    482, 476, 470, 464, 458, 452, 446, 441, 435, 430, 424, 419,
    413, 408, 403, 398, 393, 388, 383, 378, 373, 368, 364, 359,
    355, 350, 346, 341, 337, 333, 328, 324, 320, 316, 312, 308,
    304, 300, 296, 293, 289, 285, 282, 278, 275, 271, 268, 264,
    261, 257, 254, 251, 248, 245, 242, 238, 235, 232, 229, 227,
    224, 221, 218, 215, 213, 210, 207, 204, 202, 199, 197, 194,
    192, 189, 187, 185, 182, 180, 178, 175, 173, 171, 169, 167,
    165, 162, 160, 158, 156, 154, 152, 150, 148, 147, 145, 143,
    141, 139, 138, 136, 134, 132, 131, 129, 127, 126, 124, 123,
    121, 119, 118, 116, 115, 113, 112, 111, 109, 108, 106, 105,
    104, 102, 101, 100, 99, 97, 96, 95, 94, 92, 91, 90,
    89, 88, 87, 86, 85, 83, 82, 81, 80, 79, 78, 77,
    76, 75, 74, 73, 73, 72, 71, 70, 69, 68, 67, 66,
    65, 65, 64, 63, 62, 61, 61, 60, 59, 58, 58, 57,
    56, 55, 55, 54, 53, 53, 52, 51, 51, 50, 49, 49,
    48, 48, 47, 46, 46, 45, 45, 44, 43, 43, 42, 42,
    41, 41, 40, 40, 39, 39, 38,
};

MS_S32 DRV_CAM_AE_LimitMin(MS_S32 inA, MS_S32 inB)
{
    return (inA < inB) ? inA : inB;
}

MS_S32 DRV_CAM_AE_LimitMax(MS_S32 inA, MS_S32 inB)
{
    return (inA > inB) ? inA : inB;
}

MS_S32 DRV_CAM_AE_LimitMin3(MS_S32 inA, MS_S32 inB, MS_S32 inC)
{
    return DRV_CAM_AE_LimitMin((inA < inB) ? inA : inB, inC);
}

MS_S32 DRV_CAM_AE_LimitMax3(MS_S32 inA, MS_S32 inB, MS_S32 inC)
{
    return DRV_CAM_AE_LimitMax((inA > inB) ? inA : inB, inC);
}

MS_S32 DRV_CAM_AE_LimitMid3(MS_S32 inA, MS_S32 inB, MS_S32 inC)
{
    MS_S32 t;

    if (inA > inB)
    {
        t = inA;
        inA = inB;
        inB = t;
    }
    if (inA < inC)
        inA = inC;
    if (inA >= inB)
        inA = inB;
    return inA;
}

MS_S32 DRV_CAM_AE_FindArrayMin(MS_S32 *inList, MS_S32 count, MS_S32 *outMinValue, MS_S32 *outMinIndex, MS_S32 minCount, MS_CAM_BOOL bFromHigh)
{
    MS_U8 bMinValid;
    MS_S32 i;
    MS_S32 j;
    MS_S32 k;
    MS_S32 idx;

    for (i = 0; i < minCount; i++)
    {
        outMinValue[i] = 0x7FFF;
        outMinIndex[i] = 0;
    }

    for (i = 0; i < minCount; i++)
    {
        for (j = 0; j < count; j++)
        {
            idx = bFromHigh ? (count - 1 - j) : j;
            if (inList[idx] < outMinValue[i])
            {
                bMinValid = 1;
                for (k = 0; k < minCount; k++)
                {
                    if (inList[idx] == outMinValue[k] && idx == outMinIndex[k])
                    {
                        bMinValid = 0;
                        break;
                    }
                }
                if (bMinValid)
                {
                    outMinValue[i] = inList[idx];
                    outMinIndex[i] = idx;
                }
            }
        }
    }
    return 0;
}

void DRV_CAM_AE_GetIntersection(POINT2F lineFirstStar, POINT2F lineFirstEnd, POINT2F lineSecondStar, POINT2F lineSecondEnd, POINT2F *CrossPoint)
{
    float m1 = 0;
    float m2 = 0;
    int state = 0;

    if (lineFirstStar.x != lineFirstEnd.x)
    {
        m1 = (lineFirstEnd.y - lineFirstStar.y) / (lineFirstEnd.x - lineFirstStar.x);
        state |= 1;
    }
    if (lineSecondStar.x != lineSecondEnd.x)
    {
        m2 = (lineSecondEnd.y - lineSecondStar.y) / (lineSecondEnd.x - lineSecondStar.x);
        state |= 2;
    }

    switch (state)
    {
        case 0:
            CrossPoint->x = 0;
            CrossPoint->y = 0;
            break;
        case 1:
            CrossPoint->x = lineSecondStar.x;
            CrossPoint->y = lineFirstStar.y - (lineFirstStar.x - lineSecondStar.x) * m1;
            break;
        case 2:
            CrossPoint->x = lineFirstStar.x;
            CrossPoint->y = lineSecondStar.y - (lineSecondStar.x - lineFirstStar.x) * m2;
            break;
        case 3:
            if (m1 == m2)
            {
                CrossPoint->x = 0;
                CrossPoint->y = 0;
            }
            else
            {
                CrossPoint->x = (lineFirstStar.x * m1 - lineSecondStar.x * m2 - lineFirstStar.y + lineSecondStar.y) / (m1 - m2);
                CrossPoint->y = lineFirstStar.y + (CrossPoint->x - lineFirstStar.x) * m1;
            }
            break;
    }
}

AeHandle AeInit(ISP_CFG_BUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param)
{
    MS_U16 i;
    AE_WIN win0, win1;
    cam_ae_handle_t *handle = (cam_ae_handle_t *)CamOsMemCalloc(1, sizeof(cam_ae_handle_t));

    if (handle == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        return NULL;
    }

    handle->AeInitParameter = init_param;
    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    handle->isp_dbg_buf_handle = CfgHandle;

    DRV_CAM_AE_InitFuncPtr(handle);
    DRV_CAM_AE_InitParameters(handle);

    handle->strPlainLongExpo.u4HWSensorMinUS = handle->AeInitParameter->shutter_min[0];
    handle->strPlainLongExpo.u4HWSensorMaxUS = handle->AeInitParameter->shutter_max[0];
    handle->strPlainLongExpo.u4HWSensorMinGain = handle->AeInitParameter->sensor_gain_min[0];
    handle->strPlainLongExpo.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gain_max[0];
    handle->strPlainLongExpo.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strPlainLongExpo.u4HWSensorShutterStepNS = handle->AeInitParameter->shutter_step[0];

    handle->strPlainShortExpo.u4HWSensorMinUS = handle->AeInitParameter->shutter_min[1];
    handle->strPlainShortExpo.u4HWSensorMaxUS = handle->AeInitParameter->shutter_max[1];
    handle->strPlainShortExpo.u4HWSensorMinGain = handle->AeInitParameter->sensor_gain_min[1];
    handle->strPlainShortExpo.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gain_max[1];
    handle->strPlainShortExpo.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strPlainShortExpo.u4HWSensorShutterStepNS = handle->AeInitParameter->shutter_step[1];

    handle->strPlainVeryShortExpo.u4HWSensorMinUS = handle->AeInitParameter->shutter_min[2];
    handle->strPlainVeryShortExpo.u4HWSensorMaxUS = handle->AeInitParameter->shutter_max[2];
    handle->strPlainVeryShortExpo.u4HWSensorMinGain = handle->AeInitParameter->sensor_gain_min[2];
    handle->strPlainVeryShortExpo.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gain_max[2];
    handle->strPlainVeryShortExpo.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strPlainVeryShortExpo.u4HWSensorShutterStepNS = handle->AeInitParameter->shutter_step[2];

    handle->AeInputParameter->CurFPS = handle->AeInitParameter->fps;
    handle->AeOutputParameter->DebandFPS = handle->AeInitParameter->fps;
    handle->u4CurFPS = handle->AeInitParameter->fps;
    handle->u4DebandFPS = handle->AeInitParameter->fps;

    CamOsPrintf("[%10s] FPS (Init, Input, Output, Cur, Deband) = (%5u,%5u,%5u,%5u,%5u)\n", __FUNCTION__, handle->AeInitParameter->fps, handle->AeInputParameter->CurFPS,
                handle->AeOutputParameter->DebandFPS, handle->u4CurFPS, handle->u4DebandFPS);
    CamOsPrintf("[%10s] HW Sensor Gain = (%4u,%7u,%4u,%7u,%4u,%7u)\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                handle->strPlainVeryShortExpo.u4HWSensorMinGain, handle->strPlainVeryShortExpo.u4HWSensorMaxGain);
    CamOsPrintf("[%10s] HW     Shutter = (%4u,%7u,%4u,%7u,%4u,%7u)\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
                handle->strPlainVeryShortExpo.u4HWSensorMinUS, handle->strPlainVeryShortExpo.u4HWSensorMaxUS);
    CamOsPrintf("[%10s]       Use AE Long Histogram =  Enable [Valid]\n", __FUNCTION__);
    CamOsPrintf("[%10s]      Use AE Short Histogram =  Enable [Valid]\n", __FUNCTION__);
    CamOsPrintf("[%10s] Use AE Very Short Histogram = Disable [Invalid]\n", __FUNCTION__);

    win0.u4RatioX = 1024;
    win0.u4RatioY = 1024;
    win0.i4CenterOffsetX = 0;
    win0.i4CenterOffsetY = 0;
    win0.u2NumX = handle->strAEStat.strWins[0].NumX;
    win0.u2NumY = handle->strAEStat.strWins[0].NumY;

    win1.u4RatioX = 409;
    win1.u4RatioY = 409;
    win1.i4CenterOffsetX = 0;
    win1.i4CenterOffsetY = 0;
    win1.u2NumX = handle->strAEStat.strWins[1].NumX;
    win1.u2NumY = handle->strAEStat.strWins[1].NumY;

    for (i = 0; i < 2; i++)
    {
        MS_S32 NumTotal = handle->strAEStat.strWins[i].NumX * handle->strAEStat.strWins[i].NumY;

        if (handle->strAEStat.strWins[i].pBlockCnt)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pBlockCnt);
            handle->strAEStat.strWins[i].pBlockCnt = NULL;
        }
        if (handle->strAEStat.strWins[i].pLumYSum)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pLumYSum);
            handle->strAEStat.strWins[i].pLumYSum = NULL;
        }
        if (handle->strAEStat.strWins[i].pLumYx10)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pLumYx10);
            handle->strAEStat.strWins[i].pLumYx10 = NULL;
        }
        if (handle->strAEStat.strWins[i].pSortedLumYx10)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pSortedLumYx10);
            handle->strAEStat.strWins[i].pSortedLumYx10 = NULL;
        }

        handle->strAEStat.strWins[i].pBlockCnt = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        handle->strAEStat.strWins[i].pLumYSum = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        handle->strAEStat.strWins[i].pLumYx10 = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        handle->strAEStat.strWins[i].pSortedLumYx10 = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));

        if (!handle->strAEStat.strWins[i].pBlockCnt || !handle->strAEStat.strWins[i].pLumYSum || !handle->strAEStat.strWins[i].pLumYx10 || !handle->strAEStat.strWins[i].pSortedLumYx10)
        {
            CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
            AeRelease(handle);
            return NULL;
        }
    }

    handle->pAE_SetNthWin(handle, 0, win0);
    handle->pAE_SetNthWin(handle, 1, win1);

    handle->strPlainLongExpo.u2Fnx10 = handle->AeInitParameter->FNx10;
    handle->strPlainLongExpo.u4SensorGain = handle->AeInitParameter->sensor_gain;
    handle->strPlainLongExpo.u4ISPGain = handle->AeInitParameter->isp_gain;
    handle->strPlainLongExpo.u4SensorUSec = handle->AeInitParameter->shutter;

    handle->strPlainShortExpo.u2Fnx10 = handle->AeInitParameter->FNx10;
    handle->strPlainShortExpo.u4SensorGain = handle->AeInitParameter->sensor_gain;
    handle->strPlainShortExpo.u4ISPGain = handle->AeInitParameter->isp_gain;
    handle->strPlainShortExpo.u4SensorUSec = handle->AeInitParameter->shutter / 10;

    handle->strPlainVeryShortExpo.u2Fnx10 = handle->AeInitParameter->FNx10;
    handle->strPlainVeryShortExpo.u4SensorGain = handle->AeInitParameter->sensor_gain;
    handle->strPlainVeryShortExpo.u4ISPGain = handle->AeInitParameter->isp_gain;
    handle->strPlainVeryShortExpo.u4SensorUSec = handle->AeInitParameter->shutter / 100;

    if (handle->bOneShotCur == E_MS_FALSE)
        handle->strPlainLongExpo.u2Fnx10 = AE_CLAMP(handle->strPlainLongExpo.u2Fnx10, handle->strPlainLongExpo.u2HWMinAperture, handle->strPlainLongExpo.u2HWMaxAperture);
    handle->strPlainLongExpo.u4ISPGain = AE_CLAMP(handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u4MinISPGain, handle->strPlainLongExpo.u4HWISPMaxGain);
    handle->strPlainLongExpo.u4SensorGain = AE_CLAMP(handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain);
    handle->strPlainLongExpo.u4SensorUSec = AE_CLAMP(handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS);

    if (handle->bOneShotCur == E_MS_FALSE)
        handle->strPlainShortExpo.u2Fnx10 = AE_CLAMP(handle->strPlainShortExpo.u2Fnx10, handle->strPlainShortExpo.u2HWMinAperture, handle->strPlainShortExpo.u2HWMaxAperture);
    handle->strPlainShortExpo.u4ISPGain = AE_CLAMP(handle->strPlainShortExpo.u4ISPGain, handle->strPlainShortExpo.u4MinISPGain, handle->strPlainShortExpo.u4HWISPMaxGain);
    handle->strPlainShortExpo.u4SensorGain = AE_CLAMP(handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain);
    handle->strPlainShortExpo.u4SensorUSec = AE_CLAMP(handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS);

    if (handle->bOneShotCur == E_MS_FALSE)
        handle->strPlainVeryShortExpo.u2Fnx10 = AE_CLAMP(handle->strPlainVeryShortExpo.u2Fnx10, handle->strPlainVeryShortExpo.u2HWMinAperture, handle->strPlainVeryShortExpo.u2HWMaxAperture);
    handle->strPlainVeryShortExpo.u4ISPGain = AE_CLAMP(handle->strPlainVeryShortExpo.u4ISPGain, handle->strPlainVeryShortExpo.u4MinISPGain, handle->strPlainVeryShortExpo.u4HWISPMaxGain);
    handle->strPlainVeryShortExpo.u4SensorGain = AE_CLAMP(handle->strPlainVeryShortExpo.u4SensorGain, handle->strPlainVeryShortExpo.u4HWSensorMinGain, handle->strPlainVeryShortExpo.u4HWSensorMaxGain);
    handle->strPlainVeryShortExpo.u4SensorUSec = AE_CLAMP(handle->strPlainVeryShortExpo.u4SensorUSec, handle->strPlainVeryShortExpo.u4HWSensorMinUS, handle->strPlainVeryShortExpo.u4HWSensorMaxUS);

    DRV_CAM_AE_InitBV(handle);

    handle->nDev = handle->AeInputParameter->nDev;
    handle->nCh = handle->AeInputParameter->nCh;

    handle->AeOutputParameter->Change = 1;
    handle->AeOutputParameter->FNx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->AeOutputParameter->IspGain[0] = handle->strPlainLongExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain[0] = handle->strPlainLongExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter[0] = handle->strPlainLongExpo.u4SensorUSec;
    handle->AeOutputParameter->IspGain[1] = handle->strPlainShortExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain[1] = handle->strPlainShortExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter[1] = handle->strPlainShortExpo.u4SensorUSec;
    handle->AeOutputParameter->IspGain[2] = handle->strPlainVeryShortExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain[2] = handle->strPlainVeryShortExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter[2] = handle->strPlainVeryShortExpo.u4SensorUSec;
    handle->AeOutputParameter->i4BVx16384 = handle->strApexCurExpo.f4BVxBASE;
    handle->AeOutputParameter->CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    handle->AeOutputParameter->AvgYx10 = handle->u4AvgYx10[0];
    handle->AeOutputParameter->SceneTargetx10 = handle->u4SceneTargetx10;
    handle->AeOutputParameter->IsStable = handle->bStable;
    handle->AeOutputParameter->HistMaxY = handle->uRGBHistMaxY;
    handle->AeOutputParameter->AeHdr_Num_BV[0] = handle->strHDRMLDynamicRatio.ExpoRatio.u2NumOfPoints;
    for (i = 1; i < 17; i++)
    {
        handle->AeOutputParameter->AeHdr_Num_BV[i] = handle->strHDRMLDynamicRatio.ExpoRatio.i4X[i - 1];
    }

    CamOsPrintf("[%-8s] --> Calculation mode = %s\r\n", __FUNCTION__, "FLOAT");
    CamOsPrintf("[%-8s] AE Version - Release date : %8d, Major : %2d, Minor : %2d, Test : %2d\r\n", __FUNCTION__, 20251124, 1, 38, 0);
    CamOsPrintf("[%10s] --> Change  : %6u,    CurYx10 : %6u, CurY1x10 : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, DG: %6u, AG: %6u, ST: %6u us, ST Step: %6u ns, Short ==> , DG: %6u, AG: %6u, ST: %6u us, ST Step: %6u ns, Verty Short ==> , DG: %6u, AG: %6u, ST: %6u us, ST Step: %6u ns\n\n",
                __FUNCTION__, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                handle->AeOutputParameter->IspGain[0], handle->AeOutputParameter->SensorGain[0], handle->AeOutputParameter->Shutter[0], handle->strPlainLongExpo.u4HWSensorShutterStepNS,
                handle->AeOutputParameter->IspGain[1], handle->AeOutputParameter->SensorGain[1], handle->AeOutputParameter->Shutter[1], handle->strPlainShortExpo.u4HWSensorShutterStepNS,
                handle->AeOutputParameter->IspGain[2], handle->AeOutputParameter->SensorGain[2], handle->AeOutputParameter->Shutter[2], handle->strPlainVeryShortExpo.u4HWSensorShutterStepNS);

    return handle;
}

MS_U32 DRV_CAM_AE_CombineMultiDevice(cam_ae_handle_t *handle)
{
    AeInput_t *pInput = handle->AeInputParameter;
    MS_U8 uNum = pInput->nTotalStatsNum;
    MS_U8 uBlkX = pInput->AvgBlkX;
    MS_U8 uBlkY = pInput->AvgBlkY;
    MS_U32 u4Offset = pInput->nNextStatsOffset;
    MS_U8 YTbl[256];
    MS_U8 x, y, i;
    MS_U16 u2Idx;
    MS_S32 s4Sum;

    if ((uNum < 2) || (uNum > 8) || (uBlkX * uNum > sizeof(YTbl)))
        return 0;

    for (y = 0, u2Idx = 0; y < uBlkY; y++, u2Idx += uBlkX)
    {
        for (x = 0; x < uBlkX; x++)
        {
            for (i = 0; i < uNum; i++)
                YTbl[i * uBlkX + x] = ((ISPAESample_t *)((MS_U8 *)&pInput->avgs[u2Idx + x] + i * u4Offset))->y;
        }

        for (x = 0; x < uBlkX; x++)
        {
            s4Sum = 0;
            for (i = 0; i < uNum; i++)
                s4Sum += YTbl[x * uNum + i];
            s4Sum /= uNum;
            pInput->avgs[u2Idx + x].y = (s4Sum > 255) ? 255 : s4Sum;
        }
    }

    return 0;
}

MS_S32 DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param)
{
    cam_ae_handle_t *handle = (cam_ae_handle_t *)_handle;
    AE_WIN win[2];
    MS_S32 rc;
    MS_BOOL bEnableAE;
    MS_U8 i;
    MS_U64 nRemainder = 0;
    MS_U64 u8LongEnergy;
    MS_U64 u8ShortEnergy;
    MS_U64 u8VeryShortEnergy;
    MS_U32 u4Ratio;
    const char *szHdrType;
    const char *szShareType;

    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    handle->nDev = input_param->nDev;
    handle->nCh = input_param->nCh;
    bEnableAE = input_param->tAEDebug->AE_DEBUG_ENABLE_AE;
    handle->u2DbgLevel = input_param->tAEDebug->AE_DEBUG_LEVEL;

    if (handle->strFDEx.strParam.bEnable && handle->strFDEx.strParam.bEnDbgMsg && (handle->SyncFrameCnt % handle->strFDEx.strParam.uFDCalCycleNum == 0))
        CamOsPrintf("[FDAE_EX] ============================ FC = %6u - S ============================\r\n", handle->SyncFrameCnt);

    handle->strHDRCtrlMode = (MS_SENSOR_SHARE_MODE_TYPE_t *)&handle->AeInputParameter->HDRMode;
    DRV_CAM_AE_GetHdrTypeState(handle);
    DRV_CAM_AE_GetHdrShareTypeMode(handle);
    handle->eHDRCfgType = handle->AeInputParameter->hdrCfgType;

    if (handle->SyncFrameCnt < 200)
    {
        switch (handle->eHDRType)
        {
            case E_AE_HDR_TYPE_DISABLE:
                if (handle->u2DbgLevel & 0x40)
                    CamOsPrintf("[%8s] - [%7u] [ IN] --> CurYx10 : %6u, FNx10 : %3hu, AG : %6u, SG : %6u, ST : %6u us\r\n",
                                __FUNCTION__, handle->SyncFrameCnt + 1, handle->AeInputParameter->PreCurYx10, handle->AeInputParameter->FNx10, handle->AeInputParameter->IspGain[0], handle->AeInputParameter->SensorGain[0], handle->AeInputParameter->Shutter[0]);
                break;
            case E_AE_HDR_TYPE_2FRAME:
                if (handle->u2DbgLevel & 0x40)
                    CamOsPrintf("[%8s] - [%7u] [ IN] --> CurYx10 : %6u, FNx10 : %3hu, AG : %6u, SG : %6u, ST : %6u us, AG_S : %6u, SG_S : %6u, ST_S : %6u us\r\n",
                                __FUNCTION__, handle->SyncFrameCnt + 1, handle->AeInputParameter->PreCurYx10, handle->AeInputParameter->FNx10, handle->AeInputParameter->IspGain[0], handle->AeInputParameter->SensorGain[0], handle->AeInputParameter->Shutter[0],
                                handle->AeInputParameter->IspGain[1], handle->AeInputParameter->SensorGain[1], handle->AeInputParameter->Shutter[1]);
                break;
            case E_AE_HDR_TYPE_3FRAME:
                if (handle->u2DbgLevel & 0x40)
                    CamOsPrintf("[%8s] - [%7u] [ IN] --> CurYx10 : %6u, FNx10 : %3hu, AG : %6u, SG : %6u, ST : %6u us, AG_S : %6u, SG_S : %6u, ST_S : %6u us, AG_VS : %6u, SG_VS : %6u, ST_VS : %6u us\r\n",
                                __FUNCTION__, handle->SyncFrameCnt + 1, handle->AeInputParameter->PreCurYx10, handle->AeInputParameter->FNx10, handle->AeInputParameter->IspGain[0], handle->AeInputParameter->SensorGain[0], handle->AeInputParameter->Shutter[0],
                                handle->AeInputParameter->IspGain[1], handle->AeInputParameter->SensorGain[1], handle->AeInputParameter->Shutter[1],
                                handle->AeInputParameter->IspGain[2], handle->AeInputParameter->SensorGain[2], handle->AeInputParameter->Shutter[2]);
                break;
            default:
                CamOsPrintf("[%8s] - [%7u] --> HDR type = Unknown type!!! \r\n", __FUNCTION__, handle->SyncFrameCnt + 1);
                break;
        }
    }

    if (handle->bUseAWBStatis)
        DRV_CAM_AE_UpdateAWBStatis(handle);

    DRV_CAM_AE_CombineMultiDevice(handle);

    if (handle->SyncFrameCnt == 0)
    {
        MS_SENSOR_SHARE_MODE_TYPE_t *pMode = handle->strHDRCtrlMode;

        szHdrType = (handle->eHDRType == E_AE_HDR_TYPE_DISABLE) ? "Disable" : (handle->eHDRType == E_AE_HDR_TYPE_2FRAME) ? "2 Frame" : (handle->eHDRType == E_AE_HDR_TYPE_3FRAME) ? "3 Frame" : "Unknown type";
        switch (handle->eHDRShareType)
        {
            case E_AE_HDR_SHARE_TYPE_DISABLE:
                szShareType = "Gain_1_Shutter_1";
                break;
            case E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER:
                szShareType = "Gain_1_Shutter_2";
                break;
            case E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHARE_SHUTTER:
                szShareType = "Gain_2_Shutter_1";
                break;
            case E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHUTTER:
                szShareType = "Gain_2_Shutter_2";
                break;
            case E_AE_HDR_SHARE_TYPE_3GAIN_2SHUTTER:
                szShareType = "Gain_3_Shutter_2";
                break;
            case E_AE_HDR_SHARE_TYPE_3GAIN_3SHUTTER:
                szShareType = "Gain_3_Shutter_3";
                break;
            default:
                szShareType = "Not default share type";
                break;
        }
        CamOsPrintf("[%10s] Frame Counts = %7d - HDR (type,share) = (%-12s,%-24s)\n", __FUNCTION__, handle->SyncFrameCnt + 1, szHdrType, szShareType);
        CamOsPrintf("[%10s] HDRCtrlMode = [%d,%d,%d,%d][%d,%d,%d,%d]\n", __FUNCTION__, pMode->strShutterSharedMap.u4Ch0Shared, pMode->strShutterSharedMap.u4Ch1Shared,
                    pMode->strShutterSharedMap.u4Ch2Shared, pMode->strShutterSharedMap.u4Reseverd, pMode->strGainSharedMap.u4Ch0Shared, pMode->strGainSharedMap.u4Ch1Shared,
                    pMode->strGainSharedMap.u4Ch2Shared, pMode->strGainSharedMap.u4Reseverd);
    }

    if ((handle->AeInputParameter->AvgBlkX != 128) || (handle->AeInputParameter->AvgBlkY != 90))
    {
        for (i = 0; i < 2; i++)
        {
            win[i].u4RatioX = (i == 0) ? 1024 : 409;
            win[i].u4RatioY = (i == 0) ? 1024 : 409;
            win[i].i4CenterOffsetX = 0;
            win[i].i4CenterOffsetY = 0;
            win[i].u2NumX = handle->strAEStat.strWins[i].NumX;
            win[i].u2NumY = handle->strAEStat.strWins[i].NumY;
        }

        handle->pAE_SetNthWin(handle, 0, win[0]);
        handle->pAE_SetNthWin(handle, 1, win[1]);
    }

    handle->strPlainLongExpo.u4ISPGain = handle->AeInputParameter->IspGain[0];
    handle->strPlainLongExpo.u4SensorGain = handle->AeInputParameter->SensorGain[0];
    handle->strPlainLongExpo.u4SensorUSec = handle->AeInputParameter->Shutter[0];
    handle->strPlainLongExpo.u2Fnx10 = AE_FNX10(handle->AeInputParameter->FNx10);
    handle->strPlainShortExpo.u4ISPGain = handle->AeInputParameter->IspGain[1];
    handle->strPlainShortExpo.u4SensorGain = handle->AeInputParameter->SensorGain[1];
    handle->strPlainShortExpo.u4SensorUSec = handle->AeInputParameter->Shutter[1];
    handle->strPlainShortExpo.u2Fnx10 = AE_FNX10(handle->AeInputParameter->FNx10);
    if (handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
    {
        handle->strPlainVeryShortExpo.u4ISPGain = handle->AeInputParameter->IspGain[2];
        handle->strPlainVeryShortExpo.u4SensorGain = handle->AeInputParameter->SensorGain[2];
        handle->strPlainVeryShortExpo.u4SensorUSec = handle->AeInputParameter->Shutter[2];
        handle->strPlainVeryShortExpo.u2Fnx10 = AE_FNX10(handle->AeInputParameter->FNx10);
    }

    handle->strPlainLongExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGain[0];
    handle->strPlainLongExpo.u4PrevISPGain = handle->AeInputParameter->IspGain[0];
    handle->strPlainLongExpo.u4PrevSensorUSec = handle->AeInputParameter->Shutter[0];
    handle->strPlainLongExpo.u2PrevFnx10 = AE_FNX10(handle->AeInputParameter->FNx10);
    handle->strPlainLongExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGain[0] * handle->AeInputParameter->IspGain[0] * handle->AeInputParameter->Shutter[0],
                                                              (MS_U64)AE_FNX10(handle->AeInputParameter->FNx10) * AE_FNX10(handle->AeInputParameter->FNx10), &nRemainder);

    handle->strPlainShortExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGain[1];
    handle->strPlainShortExpo.u4PrevISPGain = handle->AeInputParameter->IspGain[1];
    handle->strPlainShortExpo.u4PrevSensorUSec = handle->AeInputParameter->Shutter[1];
    handle->strPlainShortExpo.u2PrevFnx10 = AE_FNX10(handle->AeInputParameter->FNx10);
    handle->strPlainShortExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGain[1] * handle->AeInputParameter->IspGain[1] * handle->AeInputParameter->Shutter[1],
                                                              (MS_U64)AE_FNX10(handle->AeInputParameter->FNx10) * AE_FNX10(handle->AeInputParameter->FNx10), &nRemainder);

    if (handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
    {
        handle->strPlainVeryShortExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGain[2];
        handle->strPlainVeryShortExpo.u4PrevISPGain = handle->AeInputParameter->IspGain[2];
        handle->strPlainVeryShortExpo.u4PrevSensorUSec = handle->AeInputParameter->Shutter[2];
        handle->strPlainVeryShortExpo.u2PrevFnx10 = AE_FNX10(handle->AeInputParameter->FNx10);
        handle->strPlainVeryShortExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGain[2] * handle->AeInputParameter->IspGain[2] * handle->AeInputParameter->Shutter[2],
                                                                  (MS_U64)AE_FNX10(handle->AeInputParameter->FNx10) * AE_FNX10(handle->AeInputParameter->FNx10), &nRemainder);
    }

    handle->u4SensorDelayFrame = CAM_OS_MAX(handle->AeInputParameter->u32SensorDelayValidStatsFrame, 1);
    if (handle->SyncFrameCnt == 0)
        CamOsPrintf("[%10s]      Sensor delay frame cnt = %2u\n", __FUNCTION__, handle->u4SensorDelayFrame);

    handle->u4CurFPS = (handle->AeInputParameter->CurFPS >= 3000) ? handle->AeInputParameter->CurFPS : handle->AeInputParameter->CurFPS * 1000;

    if (handle->SyncFrameCnt == 0)
    {
        CamOsPrintf("[%10s] FPS (Input, Output, Cur, Deband) = (%5u,%5u,%5u,%5u)\n", __FUNCTION__, handle->AeInputParameter->CurFPS, handle->AeOutputParameter->DebandFPS,
                    handle->u4CurFPS, handle->u4DebandFPS);
        DRV_CAM_AE_InitBV(handle);
    }

    if (handle->bOneShotCtrl == E_MS_FALSE)
        handle->bOneShotCur = handle->bOneShotPrev;

    DRV_CAM_AE_ProcessAPI(handle);

    if (handle->strFlickerEx.strParam.bEnable != E_MS_FALSE)
    {
        handle->strFlickerEx.bShowMessage = (handle->u2DbgLevel >> 8) & 0x1;
        DRV_CAM_AE_FlickerFrequencyDetectRunTimeMode(handle);
    }

    rc = handle->pAE_CalLumY(handle);
    handle->i4CurBV = handle->pAE_GetBV(handle);
    handle->u4Targetx10 = IQ_UTILITY_InterpLut(handle->strTargetLut, handle->i4CurBV);
    handle->u4CurLVx10 = (handle->i4CurBV * 10 + 8192) / 16384 + 50;

    handle->bStable = handle->pAE_isStable(handle);
    if ((handle->bFirstStableFlag == E_MS_FALSE) && (handle->bForceReCal != E_MS_FALSE) && (handle->eExpMode == E_AE_MODE_A))
    {
        if (handle->bStable == 0)
            handle->bFirstStableFlag = E_MS_TRUE;
        else
            handle->bForceReCal = E_MS_FALSE;
    }

    u4Ratio = handle->u4HDRDynamicRatioSmooth[1];
    if (handle->strHDRSMDynamicRatio.enOpType != E_OP_TYP_AUTO)
        u4Ratio = IQ_UTILITY_InterpLut(handle->strHDRSMDynamicRatio.ExpoRatio, handle->strPlainLongExpo.u4TotalGain);
    handle->u4HDRDynamicRatioSmooth[1] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[1], handle->u4HDRDynamicRatioMax[1]);

    if (rc != 0 && handle->state == E_AE_SM_CAL && handle->error_cnt < 3)
    {
        handle->error_cnt++;
        CamOsPrintf("[%s] $$$$$$$$ Unreliable stat $$$$$$$$\n", __FUNCTION__);
        return -1;
    }
    handle->error_cnt = 0;

    switch (handle->state)
    {
        case E_AE_SM_START:
            DRV_CAM_AE_InitBV(handle);
            handle->bStable = 0;
            handle->bReachBoundary = 0;
            handle->pAE_SetExposure(handle, &handle->strApexCurExpo, &handle->strPlainLongExpo);
            handle->i4CurBV = handle->pAE_GetBV(handle);
            handle->state = E_AE_SM_CAL;
            break;
        case E_AE_SM_CAL:
            handle->bAECalDone = E_MS_FALSE;
            if ((bEnableAE == E_MS_TRUE)
                && ((handle->SyncFrameCnt % handle->u4SensorDelayFrame == 0) || (handle->bOneShotCur != E_MS_TRUE) || (handle->eExpMode == E_AE_MODE_M)))
            {
                handle->pAE_ProcessAE(handle);
                if (handle->bOneShotCur == E_MS_TRUE)
                    handle->AeOutputParameter->Change = (handle->pAE_isConverged(handle) == E_MS_FALSE);
                else
                    handle->AeOutputParameter->Change = (handle->pAE_isConverged(handle) == E_MS_FALSE) || (handle->bForceReCal != E_MS_FALSE);

                if (handle->bForceReCal == E_MS_TRUE)
                    handle->bForceReCal = E_MS_FALSE;
            }
            handle->bAECalDone = E_MS_TRUE;
            break;
        case E_AE_SM_RESUME:
            handle->state = E_AE_SM_CAL;
            break;
        default:
            break;
    }

    if (handle->strFDEx.strParam.bEnable && handle->strFDEx.strParam.bEnDbgMsg && (handle->SyncFrameCnt % handle->strFDEx.strParam.uFDCalCycleNum == 0))
        CamOsPrintf("[FDAE_EX] ============================ FC = %6u - E ============================\r\n\n", handle->SyncFrameCnt);

    handle->SyncFrameCnt++;

    if (handle->eHDRType == E_AE_HDR_TYPE_DISABLE)
    {
        handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
        handle->strPlainShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
        handle->strPlainShortExpo.u4SensorUSec = handle->strPlainLongExpo.u4SensorUSec;
    }
    if ((handle->eHDRType == E_AE_HDR_TYPE_DISABLE) || (handle->eHDRType == E_AE_HDR_TYPE_2FRAME))
    {
        handle->strPlainVeryShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
        handle->strPlainVeryShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
        handle->strPlainVeryShortExpo.u4SensorUSec = handle->strPlainLongExpo.u4SensorUSec;
    }

    if (handle->strFDEx.strParam.bEnable != E_MS_FALSE)
    {
        if (handle->strFDEx.strParam.bEnDbgMsg)
        {
            CamOsPrintf("[ Info ] - FD CurY = %3hhu, (%4hu, %4hu, %4hu, %4hu, %7u)\r\n", handle->strFDExInfo.stFDCor[0].u8Brightness, handle->strFDExInfo.stFDCor[0].u16MinX,
                        handle->strFDExInfo.stFDCor[0].u16MinY, handle->strFDExInfo.stFDCor[0].u16MaxX, handle->strFDExInfo.stFDCor[0].u16MaxY, handle->strFDExInfo.stFDCor[0].u32Area);
            CamOsPrintf("[Smooth] - SwitchMode = %-7s, Smo Cnt = %2hu, FN/AG/SG/ST = %3hu/%6u/%7u/%6u\r\n",
                        (handle->strFDEx.strAdvParam.enSwitchMode == E_FDEX_SWITCH_MODE_KEEP) ? "Keep" : (handle->strFDEx.strAdvParam.enSwitchMode == E_FDEX_SWITCH_MODE_SMOOTH) ? "Smooth" : "Disable",
                        handle->strFDEx.strVar.u2FDAESwitchSmoothCount, AE_FNX10(handle->strPlainLongExpo.u2Fnx10), handle->strPlainLongExpo.u4ISPGain,
                        handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4SensorUSec);
        }

        if (handle->strFDEx.strAdvParam.enSwitchMode != E_FDEX_SWITCH_MODE_DISABLE)
        {
            if (handle->strFDEx.strAdvParam.enSwitchMode == E_FDEX_SWITCH_MODE_SMOOTH)
            {
                handle->strFDEx.strVar.u2FDAESwitchSmoothCount++;
                if (handle->strFDEx.strVar.u2FDAESwitchSmoothCount == handle->strFDEx.strVar.u2FDAESwitchSmoothCountThr)
                {
                    handle->strFDEx.strVar.u2FDAESwitchSmoothCount = 0;
                    handle->strFDEx.strAdvParam.enSwitchMode = E_FDEX_SWITCH_MODE_DISABLE;
                }
            }
            handle->AeOutputParameter->Change = 1;
        }
    }

    if ((handle->eExpMode != E_AE_MODE_M) && (handle->eHDRType != E_AE_HDR_TYPE_DISABLE) && (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHARE_SHUTTER)
        && (handle->strPlainLongExpo.u4SensorUSec != handle->strPlainShortExpo.u4SensorUSec))
    {
        if (handle->u2DbgLevel & 0x8000)
            CamOsPrintf("[%4s][%4d] HDR - Share Shutter / Separate Gain --> Convert Shutter - Start.\r\n", __FUNCTION__, 2706);
        if (handle->u2DbgLevel & 0x8000)
            CamOsPrintf("%12s Original - L (FN,ST,SG,AG) = (%3hu,%7u,%7u,%7u), S (FN,ST,SG,AG) = (%3hu,%7u,%7u,%7u)\r\n", " ",
                        handle->strPlainLongExpo.u2Fnx10, handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                        handle->strPlainShortExpo.u2Fnx10, handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain);

        u4Ratio = CamOsMathDivU64((MS_U64)handle->strPlainShortExpo.u4SensorUSec << 10, handle->strPlainLongExpo.u4SensorUSec, &nRemainder);
        handle->strPlainShortExpo.u4SensorUSec = handle->strPlainLongExpo.u4SensorUSec;
        handle->strPlainShortExpo.u4SensorGain = CamOsMathDivU64((MS_U64)handle->strPlainShortExpo.u4SensorGain * u4Ratio, 1024, &nRemainder);

        u4Ratio = 1024;
        if (handle->strPlainShortExpo.u4SensorGain > handle->strPlainShortExpo.u4HWSensorMaxGain)
            u4Ratio = CamOsMathDivU64((MS_U64)handle->strPlainShortExpo.u4SensorGain << 10, handle->strPlainShortExpo.u4HWSensorMaxGain, &nRemainder);
        handle->strPlainShortExpo.u4ISPGain = CamOsMathDivU64((MS_U64)handle->strPlainShortExpo.u4ISPGain * u4Ratio, 1024, &nRemainder);

        if (handle->strPlainShortExpo.u4ISPGain > handle->strPlainShortExpo.u4HWISPMaxGain)
        {
            CamOsPrintf("[Warning] ISP Gain exceed the maximun value (%6u > %6u).\r\n", handle->strPlainShortExpo.u4ISPGain, handle->strPlainShortExpo.u4HWISPMaxGain);
            handle->strPlainShortExpo.u4ISPGain = handle->strPlainShortExpo.u4HWISPMaxGain;
        }

        if (handle->u2DbgLevel & 0x8000)
            CamOsPrintf("%12s  Convert - L (FN,ST,SG,AG) = (%3hu,%7u,%7u,%7u), S (FN,ST,SG,AG) = (%3hu,%7u,%7u,%7u)\r\n", " ",
                        handle->strPlainLongExpo.u2Fnx10, handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                        handle->strPlainShortExpo.u2Fnx10, handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain);
        if (handle->u2DbgLevel & 0x8000)
            CamOsPrintf("[%4s][%4d] HDR - Share Shutter / Separate Gain --> Convert Shutter -  End .\r\n", __FUNCTION__, 2749);
    }

    handle->AeOutputParameter->FNx10 = AE_FNX10(handle->strPlainLongExpo.u2Fnx10);
    handle->AeOutputParameter->IspGain[0] = handle->strPlainLongExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain[0] = handle->strPlainLongExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter[0] = handle->strPlainLongExpo.u4SensorUSec;
    handle->AeOutputParameter->IspGain[1] = handle->strPlainShortExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain[1] = handle->strPlainShortExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter[1] = handle->strPlainShortExpo.u4SensorUSec;
    if (handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
    {
        handle->AeOutputParameter->IspGain[2] = handle->strPlainVeryShortExpo.u4ISPGain;
        handle->AeOutputParameter->SensorGain[2] = handle->strPlainVeryShortExpo.u4SensorGain;
        handle->AeOutputParameter->Shutter[2] = handle->strPlainVeryShortExpo.u4SensorUSec;
    }
    handle->AeOutputParameter->i4BVx16384 = handle->i4CurBV;
    handle->AeOutputParameter->CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    handle->AeOutputParameter->AvgYx10 = handle->u4AvgYx10[0];
    handle->AeOutputParameter->CurY1x10 = handle->u4CurYx10[1][0];
    handle->AeOutputParameter->AvgY1x10 = handle->u4AvgYx10[1];
    handle->AeOutputParameter->SceneTargetx10 = handle->u4SceneTargetx10;
    handle->AeOutputParameter->IsStable = handle->bStable;
    handle->AeOutputParameter->IsReachBoundary = handle->bReachBoundary;
    handle->AeOutputParameter->HistMaxY = handle->uRGBHistMaxY;
    handle->AeOutputParameter->Reserved = 0;
    handle->AeOutputParameter->DebandFPS = handle->u4DebandFPS;
    handle->AeOutputParameter->GMBlendRatio = handle->strStrategyEx.strInfo.u2GMBlendRatio + 1;

    if (handle->eExpMode == E_AE_MODE_M)
    {
        if ((handle->eHDRType == E_AE_HDR_TYPE_2FRAME) || (handle->eHDRType == E_AE_HDR_TYPE_3FRAME))
        {
            u8LongEnergy = (MS_U64)handle->AeOutputParameter->Shutter[0] * handle->AeOutputParameter->SensorGain[0] * handle->AeOutputParameter->IspGain[0];
            u8ShortEnergy = (MS_U64)handle->AeOutputParameter->Shutter[1] * handle->AeOutputParameter->SensorGain[1] * handle->AeOutputParameter->IspGain[1];

            u4Ratio = CamOsMathDivU64(u8LongEnergy << 10, CAM_OS_MAX(u8ShortEnergy, 1), &nRemainder);
            handle->AeOutputParameter->HdrRatio[0] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);

            u4Ratio = 1024;
            if (handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
            {
                u8VeryShortEnergy = (MS_U64)handle->AeOutputParameter->Shutter[2] * handle->AeOutputParameter->SensorGain[2] * handle->AeOutputParameter->IspGain[2];
                u4Ratio = CamOsMathDivU64(u8ShortEnergy << 10, CAM_OS_MAX(u8VeryShortEnergy, 1), &nRemainder);
            }
            handle->AeOutputParameter->HdrRatio[1] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[1], handle->u4HDRDynamicRatioMax[1]);
        }
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = E_MS_FALSE;
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[1] = E_MS_FALSE;
    }
    else
    {
        for (i = 0; i < 2; i++)
            handle->AeOutputParameter->HdrRatio[i] = AE_CLAMP(handle->u4HDRDynamicRatioSmooth[i], handle->u4HDRDynamicRatioMin[i], handle->u4HDRDynamicRatioMax[i]);
    }
    handle->strHDRDynamicRatioInfo.u4ExpoRatio[0] = handle->AeOutputParameter->HdrRatio[0];
    handle->strHDRDynamicRatioInfo.u4ExpoRatio[1] = handle->AeOutputParameter->HdrRatio[1];

    handle->AeOutputParameter->AeHdr_Num_BV[0] = handle->strHDRMLDynamicRatio.ExpoRatio.u2NumOfPoints;
    for (i = 1; i < 17; i++)
        handle->AeOutputParameter->AeHdr_Num_BV[i] = handle->strHDRMLDynamicRatio.ExpoRatio.i4X[i - 1];

    switch (handle->eHDRType)
    {
        case E_AE_HDR_TYPE_DISABLE:
            if (handle->u2DbgLevel & 0x40)
                CamOsPrintf("[%8s] - [%7u] --> Change  : %6u,    CurYx10 : %6u, CurY1x10 : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, IspGain : %6u, SensorGain : %6u, Shutter  : %6u us, Step      : %6u ns\n\n",
                                __FUNCTION__, handle->SyncFrameCnt, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                                handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                                handle->AeOutputParameter->IspGain[0], handle->AeOutputParameter->SensorGain[0], handle->AeOutputParameter->Shutter[0], handle->strPlainLongExpo.u4HWSensorShutterStepNS);
            break;
        case E_AE_HDR_TYPE_2FRAME:
            if (handle->u2DbgLevel & 0x40)
                CamOsPrintf("[%8s] - [%7u] --> Change      : %6u,    CurYx10     : %6u, CurY1x10    : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, IspGain     : %6u, SensorGain     : %6u, Shutter     : %6u us, Step      : %6u ns, IspGain_HDR : %6u, SensorGain_HDR : %6u, Shutter_HDR : %6u us, Step_HDR  : %6u ns, HDR Ratio : %6u, IsHDRRatioChange : %2u, TriggerCnt : %2u\n\n",
                                __FUNCTION__, handle->SyncFrameCnt, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                                handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                                handle->AeOutputParameter->IspGain[0], handle->AeOutputParameter->SensorGain[0], handle->AeOutputParameter->Shutter[0], handle->strPlainLongExpo.u4HWSensorShutterStepNS,
                                handle->AeOutputParameter->IspGain[1], handle->AeOutputParameter->SensorGain[1], handle->AeOutputParameter->Shutter[1], handle->strPlainShortExpo.u4HWSensorShutterStepNS,
                                handle->AeOutputParameter->HdrRatio[0], handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0], handle->u4HDRDynamicRatioTriggerCnt[0]);
            break;
        case E_AE_HDR_TYPE_3FRAME:
            if (handle->u2DbgLevel & 0x40)
                CamOsPrintf("[%8s] - [%7u] --> Change      : %6u,    CurYx10     : %6u, CurY1x10    : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, IspGain     : %6u, SensorGain     : %6u, Shutter     : %6u us, Step      : %6u ns, IspGain_HDR : %6u, SensorGain_HDR : %6u, Shutter_HDR : %6u us, Step_HDR  : %6u ns, IspGain_HDR_VS : %6u, SensorGain_HDR_VS : %6u, Shutter_HDR_VS : %6u us, Step_HDR_VS  : %6u ns\n\n",
                                __FUNCTION__, handle->SyncFrameCnt, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                                handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                                handle->AeOutputParameter->IspGain[0], handle->AeOutputParameter->SensorGain[0], handle->AeOutputParameter->Shutter[0], handle->strPlainLongExpo.u4HWSensorShutterStepNS,
                                handle->AeOutputParameter->IspGain[1], handle->AeOutputParameter->SensorGain[1], handle->AeOutputParameter->Shutter[1], handle->strPlainShortExpo.u4HWSensorShutterStepNS,
                                handle->AeOutputParameter->IspGain[2], handle->AeOutputParameter->SensorGain[2], handle->AeOutputParameter->Shutter[2], handle->strPlainVeryShortExpo.u4HWSensorShutterStepNS);
            break;
        default:
            CamOsPrintf("[%8s] - [%7u] --> HDR type = Unknown type!!! \r\n\n", __FUNCTION__, handle->SyncFrameCnt);
            break;
    }

    return 0;
}

MS_S32 AeRelease(AeHandle Handle)
{
    MS_U8 i;
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    if (ae_handle != NULL)
    {
        for (i = 0; i < 2; i++)
        {
            if (ae_handle->strAEStat.strWins[i].pBlockCnt)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pBlockCnt);
                ae_handle->strAEStat.strWins[i].pBlockCnt = NULL;
            }
            if (ae_handle->strAEStat.strWins[i].pLumYSum)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pLumYSum);
                ae_handle->strAEStat.strWins[i].pLumYSum = NULL;
            }
            if (ae_handle->strAEStat.strWins[i].pLumYx10)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pLumYx10);
                ae_handle->strAEStat.strWins[i].pLumYx10 = NULL;
            }
            if (ae_handle->strAEStat.strWins[i].pSortedLumYx10)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pSortedLumYx10);
                ae_handle->strAEStat.strWins[i].pSortedLumYx10 = NULL;
            }
        }
        CamOsMemRelease(ae_handle);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_CalLumY(cam_ae_handle_t *handle)
{
    MS_U8 WinIdx, i, j;
    MS_U16 SW_H, SW_W;

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        CamOsMemset(handle->strAEStat.strWins[WinIdx].pBlockCnt, 0, handle->strAEStat.strWins[WinIdx].NumX * handle->strAEStat.strWins[WinIdx].NumY * sizeof(MS_U32));
        CamOsMemset(handle->strAEStat.strWins[WinIdx].pLumYSum, 0, handle->strAEStat.strWins[WinIdx].NumX * handle->strAEStat.strWins[WinIdx].NumY * sizeof(MS_U32));

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    CamOsMemset(handle->strAEStat.u2Hist[1], 0, sizeof(handle->strAEStat.u2Hist[1]));
    if (handle->bUseAWBStatis != E_MS_FALSE)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2Hist[1][i] = handle->u2HistAWB[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u]  Long Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->strAEStat.u2Hist[1][i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("=========== AWB histogram is valid ===========\n");
    }
    else if (handle->AeInputParameter->hist1 != NULL)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2Hist[1][i] = handle->AeInputParameter->hist1->u2HistY[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u]  Long Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->strAEStat.u2Hist[1][i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("\n");
    }

    CamOsMemset(handle->strAEStat.u2HistShort[1], 0, sizeof(handle->strAEStat.u2HistShort[1]));
    if (handle->bUseAWBStatis != E_MS_FALSE)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2HistShort[1][i] = handle->u2HistAWBShort[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u] Short Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->strAEStat.u2HistShort[1][i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("=========== AWB Short histogram is valid ===========\n");
    }
    else if (handle->AeInputParameter->hist1_short != NULL)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2HistShort[1][i] = handle->AeInputParameter->hist1_short->u2HistY[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u] Short Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->strAEStat.u2HistShort[1][i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("=========== Short histogram is valid ===========\n");
    }
    else if (handle->AeInputParameter->hist1 != NULL)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2HistShort[1][i] = handle->AeInputParameter->hist1->u2HistY[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u] Short Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->strAEStat.u2HistShort[1][i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("========== Short histogram is invalid ==========\n");
    }

    DRV_CAM_AE_FindHistInfo(handle);

    if ((handle->eHDRType != E_AE_HDR_TYPE_DISABLE)
        && ((handle->bStable == E_MS_FALSE) || (handle->bForceReCal == E_MS_TRUE)
            || (((handle->ratioScale < 100) ? (100 - handle->ratioScale) : (handle->ratioScale - 100)) >= handle->strHDRMLDynamicRatio.u2ExpoRatioTolerance)))
    {
        handle->u4HDRDynamicRatioMin[0] = IQ_UTILITY_InterpLut(handle->strHDRMLDynamicRatio.ExpoRatioMin, handle->i4CurBV);
        handle->u4HDRDynamicRatioMax[0] = IQ_UTILITY_InterpLut(handle->strHDRMLDynamicRatio.ExpoRatioMax, handle->i4CurBV);
        handle->u4HDRDynamicRatioMin[1] = IQ_UTILITY_InterpLut(handle->strHDRSMDynamicRatio.ExpoRatioMin, handle->i4CurBV);
        handle->u4HDRDynamicRatioMax[1] = IQ_UTILITY_InterpLut(handle->strHDRSMDynamicRatio.ExpoRatioMax, handle->i4CurBV);
        DRV_CAM_AE_CalHistEntropy(handle);

        if ((handle->strHDRSMDynamicRatio.enOpType == E_OP_TYP_MANUAL) || (handle->u4HDRDynamicRatioSmooth[1] <= handle->u4HDRDynamicRatioMin[1])
            || (handle->u4HDRDynamicRatioSmooth[1] >= handle->u4HDRDynamicRatioMax[1]))
            handle->strHDRDynamicRatioInfo.IsHDRRatioChange[1] = E_MS_FALSE;
        else
            handle->strHDRDynamicRatioInfo.IsHDRRatioChange[1] = (handle->u4HDRDynamicRatioSmooth[1] != handle->u4HDRDynamicRatioTarget[1]) ? E_MS_TRUE : E_MS_FALSE;

        for (i = 0; i < 2; i++)
        {
            if (handle->strHDRDynamicRatioInfo.IsHDRRatioChange[i] != E_MS_FALSE)
            {
                handle->u4HDRDynamicRatioTriggerCnt[i] = 0;
            }
            else if (handle->u4HDRDynamicRatioTriggerCnt[i] == 0)
            {
                handle->strHDRDynamicRatioInfo.IsHDRRatioChange[i] = E_MS_TRUE;
                handle->u4HDRDynamicRatioTriggerCnt[i] = 1;
            }
        }

        if ((handle->eHDRType == E_AE_HDR_TYPE_2FRAME) && (handle->strExpoTableMode.enOpType == E_OP_TYP_AUTO))
            DRV_CAM_AE_UpdateShortExpoTbl(handle);
    }

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        MS_U8 StartX, EndX, StartY, EndY, NumX, NumY;
        MS_U16 u2ACCBlockIdx, u2UserWinBlockIdx;

        NumX = handle->strAEStat.strWins[WinIdx].NumX;
        NumY = handle->strAEStat.strWins[WinIdx].NumY;
        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;
                StartX = handle->strAEStat.strWins[WinIdx].StepX[SW_W];
                EndX = handle->strAEStat.strWins[WinIdx].StepX[SW_W + 1];
                StartY = handle->strAEStat.strWins[WinIdx].StepY[SW_H];
                EndY = handle->strAEStat.strWins[WinIdx].StepY[SW_H + 1];

                for (i = StartY; i < EndY; i++)
                {
                    for (j = StartX; j < EndX; j++)
                    {
                                                handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx]++;

                        if (handle->bUseAWBStatis != E_MS_FALSE)
                        {
                            u2ACCBlockIdx = i * handle->strAWBStatis.nBlkX + j;
                            handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] += handle->strAWBStatis.nAvg[u2ACCBlockIdx].uAvgG;
                        }
                        else
                        {
                            u2ACCBlockIdx = i * handle->AeInputParameter->AvgBlkX + j;
                            handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] += (WinIdx == 0) ? handle->AeInputParameter->avgs[u2ACCBlockIdx].y
                                                                                                            : handle->AeInputParameter->avgs1[u2ACCBlockIdx].y;
                        }
                    }
                }
            }
        }

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        MS_U8 NumX, NumY;
        MS_U8 uWeight;
        MS_U16 u2Yx10, u2BlockCnt, u2UserWinBlockIdx;
        MS_U16 u2SatCntVal, u2BlockTotalNum;
        MS_U32 u4WeiBySatCnt, u4WeiByLuma;
        MS_U64 u8WeightSum, u8WghtYx10Sum;
        MS_U64 nRemainder, nDividend;
        INTP_LUT strLumaWgtBySatCnt;

        u8WeightSum = 0;
        u8WghtYx10Sum = 0;
        u2SatCntVal = 0;
        handle->strAEStat.strWins[WinIdx].u4WghtYx10 = 0;
        handle->strAEStat.strWins[WinIdx].u4AvgYx10 = 0;
        NumX = handle->strAEStat.strWins[WinIdx].NumX;
        NumY = handle->strAEStat.strWins[WinIdx].NumY;
        u2BlockTotalNum = NumX * NumY;
        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;

                u2BlockCnt = handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx];

                if (u2BlockCnt)
                {
                    if (u2BlockCnt > 1)
                        u2Yx10 = (handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] * 10 + (u2BlockCnt >> 1)) / u2BlockCnt;
                    else
                        u2Yx10 = handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] * 10;

                    handle->strAEStat.strWins[WinIdx].pSortedLumYx10[u2UserWinBlockIdx] = u2Yx10;
                    if ((handle->strLumaWgt.bEnable != E_MS_FALSE) && (u2Yx10 > handle->strLumaWgt.u2SatCntThd))
                        u2SatCntVal++;
                    handle->strAEStat.strWins[WinIdx].u4AvgYx10 += u2Yx10;
                    handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx] = u2Yx10;
                }
            }
        }

        if (handle->strLumaWgt.bEnable != E_MS_FALSE)
        {
            u2SatCntVal = (u2SatCntVal < 1) ? 1 : ((u2SatCntVal > u2BlockTotalNum - 1) ? (u2BlockTotalNum - 1) : u2SatCntVal);
            u4WeiBySatCnt = IQ_UTILITY_InterpLut(handle->strLumaWgt.WeightSatCnt, u2SatCntVal);
            strLumaWgtBySatCnt.u2NumOfPoints = handle->strLumaWgt.WeightLuma.u2NumOfPoints;
            for (i = 0; i < strLumaWgtBySatCnt.u2NumOfPoints; i++)
            {
                strLumaWgtBySatCnt.i4X[i] = handle->strLumaWgt.WeightLuma.i4X[i];
                strLumaWgtBySatCnt.i4Y[i] = ((handle->strLumaWgt.WeightLuma.i4Y[i] - 256) * u4WeiBySatCnt + 65536) >> 8;
                strLumaWgtBySatCnt.i4Y[i] = (strLumaWgtBySatCnt.i4Y[i] < 1) ? 1 : ((strLumaWgtBySatCnt.i4Y[i] > 256) ? 256 : strLumaWgtBySatCnt.i4Y[i]);
            }
        }

        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;

                if (WinIdx == 0)
                    uWeight = handle->uWghts[handle->strAEStat.eWinWght][SW_H * 32 + SW_W];
                else
                    uWeight = 1;

                u4WeiByLuma = 1;
                if (handle->strLumaWgt.bEnable != E_MS_FALSE)
                {
                        u4WeiByLuma = IQ_UTILITY_InterpLut(strLumaWgtBySatCnt, handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx]);
                    if (handle->strLumaWgtWin.bEnable != E_MS_FALSE)
                        u4WeiByLuma -= (MS_S32)((256 - u4WeiByLuma) * (handle->strLumaWgtWin.uWghtsByWin[SW_H * 32 + SW_W] - 255)) / 255;
                }
                u8WeightSum += u4WeiByLuma * uWeight;

                u2BlockCnt = handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx];
                if (u2BlockCnt)
                    u8WghtYx10Sum += handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx] * u4WeiByLuma * uWeight;
            }
        }

        if (u8WeightSum)
        {
            nRemainder = 0;
            nDividend = u8WghtYx10Sum + (u8WeightSum >> 1);
            handle->strAEStat.strWins[WinIdx].u4WghtYx10 = CAM_OS_MIN(CamOsMathDivU64(nDividend, u8WeightSum, &nRemainder), 2560);
        }

        if (u2BlockTotalNum != 0)
        {
            handle->strAEStat.strWins[WinIdx].u4AvgYx10 =
                (handle->strAEStat.strWins[WinIdx].u4AvgYx10 + (u2BlockTotalNum >> 1)) / u2BlockTotalNum;
        }

        CamOsQsort(handle->strAEStat.strWins[WinIdx].pSortedLumYx10, u2BlockTotalNum, sizeof(MS_U32), IQ_UTILITY_Compare);

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    handle->uCurYSyncIdx = 0;
    handle->u4CurYx10[0][handle->uCurYSyncIdx] = CAM_OS_MAX(handle->strAEStat.strWins[0].u4WghtYx10, 1);
    handle->u4CurYx10[1][handle->uCurYSyncIdx] = CAM_OS_MAX(handle->strAEStat.strWins[1].u4WghtYx10, 1);
    handle->u4AvgYx10[0] = CAM_OS_MAX(handle->strAEStat.strWins[0].u4AvgYx10, 1);
    handle->u4AvgYx10[1] = CAM_OS_MAX(handle->strAEStat.strWins[1].u4AvgYx10, 1);

    return 0;
}

MS_S32 DRV_CAM_AE_GetBV(cam_ae_handle_t *handle)
{
    MS_FLOAT f4StdTV = handle->strApexCurExpo.f4TVxBASE;
    MS_FLOAT f4StdSV = handle->strApexCurExpo.f4SSVxBASE + handle->strApexCurExpo.f4DSVxBASE;
    MS_FLOAT f4StdAV = handle->strApexCurExpo.f4AVxBASE;
    MS_FLOAT f4YEvDiff = log2((handle->u4AvgYx10[0] > 1) ? handle->u4AvgYx10[0] : 1) * 16384 - log2(470) * 16384;
    MS_FLOAT f4StdBVxBASE = f4StdTV + f4StdAV - f4StdSV + f4YEvDiff;

    if (handle->strDNDetection.strParam.bEnable == E_MS_TRUE)
    {
        if (f4StdBVxBASE < handle->strDNDetection.strParam.s4D2N_BvThd)
            handle->strDNDetection.strInfo.bDay2Night = E_MS_TRUE;
        else
            handle->strDNDetection.strInfo.bDay2Night = E_MS_FALSE;
    }
    else
    {
        handle->strDNDetection.strInfo.bDay2Night = E_MS_FALSE;
    }

    return f4StdBVxBASE;
}

MS_U32 DRV_CAM_AE_GetLV(cam_ae_handle_t *handle)
{
    return (((handle->pAE_GetBV(handle) + 0x14000) * 10.0 / 16384 + 0.5) > 200) ? 200
           : ((((handle->pAE_GetBV(handle) + 0x14000) * 10.0 / 16384 + 0.5) < 0) ? 0 : ((handle->pAE_GetBV(handle) + 0x14000) * 10.0 / 16384 + 0.5));
}

MS_S32 DRV_CAM_AE_ProcessAe(cam_ae_handle_t *handle)
{
    handle->u4LinearityDeltaEV = handle->pAE_CheckLinearity(handle, handle->strApexPreExpo, handle->strApexCurExpo,
                                                            handle->AeInputParameter->PreCurYx10,
                                                            handle->u4CurYx10[0][handle->uCurYSyncIdx]);

    if (handle->strFDEx.strParam.bEnable == E_MS_TRUE)
    {
        if (handle->SyncFrameCnt % handle->strFDEx.strParam.uFDCalCycleNum == 0)
        {
            handle->pAE_FDAE_EX(handle);
            handle->strFDExInfo.bIsFaceEffective = (handle->strFDExInfo.u2FDNum != 0);
        }
        else
        {
            handle->strFDEx.strVar.u2FaceLuma = handle->strFDExInfo.stFDCor[_DRV_CAM_AE_FdaeExGetIdx(handle)].u8Brightness;
            handle->u4SceneTargetx10 = handle->strFDEx.strVar.u4FDSceneTarget;
        }
        if (handle->strFDEx.strParam.bEnDbgMsg)
            CamOsPrintf("[3-5  ] - (SceneTargetx10, FDSceneTargetx10) = (%4u, %4u), Idx (Luma, Ofst) = (%hhu, %hhu)\r\n", handle->u4SceneTargetx10, handle->strFDEx.strVar.u4FDSceneTarget,
                        handle->strFDEx.strVar.uLumaIdx, handle->strFDEx.strVar.uOfstIdx);
        handle->strFDEx.strVar.bIsFDAETriggerFlag = E_MS_TRUE;
    }
    else
    {
        _DRV_CAM_AE_ResetFdaeExVar(handle);

        if (handle->strUserParam.strFDAEParam.bEnable == E_MS_TRUE)
        {
            if (handle->eExpMode != E_AE_MODE_M)
                handle->pAE_FDAE(handle);
        }
        else
        {
            handle->strFDVar.eState = E_FD_SM_NO_FACE;
            handle->strFDVar.bInit = E_MS_FALSE;
            handle->strFDVar.bFaceConverge = E_MS_FALSE;
            handle->strFDVar.u4FrameCount = 0;
            handle->bFDAEConverge = E_MS_FALSE;
            handle->bFDAEStable = E_MS_FALSE;

            if (handle->strStrategyEx.strParam.bEnable == E_MS_TRUE)
            {
                handle->pAE_StrategyEX_GetSceneTarget(handle);
            }
            else
            {
                MS_U32 u4Weight = IQ_UTILITY_InterpLut(handle->strTargetWeightingByLinearityLut, handle->u4LinearityDeltaEV);

                if (handle->bOneShotCur)
                    handle->u4SceneTargetx10 = handle->pAE_GetSceneTarget(handle);
                else
                    handle->u4SceneTargetx10 = (u4Weight * handle->pAE_GetSceneTarget(handle) + (1024 - u4Weight) * handle->u4SceneTargetx10 + 512) >> 10;
            }
        }
    }

    handle->pAE_StrategyEX_GetGMBlendRatio(handle);

    handle->u4EVTargetx10 = handle->u4SceneTargetx10;

    if (((handle->i4EVComp != 0) && (handle->strUserParam.strFDAEParam.bEnable == E_MS_FALSE))
        || ((handle->strFDVar.eState == E_FD_SM_NO_FACE) && (handle->strFDInfo.u2FDNum == 0) && (handle->strUserParam.strFDAEParam.bEnable == E_MS_TRUE)))
    {
        handle->i4EVCompValue = IQ_UTILITY_InterpLut(handle->strEvLut, (handle->i4EVComp << 14) / (MS_S32)handle->u4EVCompGrad);
        handle->u4EVTargetx10 = (handle->i4EVCompValue * handle->u4SceneTargetx10 + 50) / 100;
    }

    if (handle->u2DbgLevel & 0x2)
    {
        MS_BOOL bTimeBuffer = (handle->pAE_CheckTimeBuffer(handle) == E_MS_TRUE);

        CamOsPrintf("[%20s][%4d] CheckTimeBuffer = %5s, Converged = %5s, ForceReCal = %5s\r\n", __FUNCTION__, __LINE__, bTimeBuffer ? "TRUE" : "FALSE",
                    (handle->pAE_isConverged(handle) == E_MS_TRUE) ? "TRUE" : "FALSE", (handle->bForceReCal == E_MS_TRUE) ? "TRUE" : "FALSE");
    }

    if (handle->pAE_CheckTimeBuffer(handle) != E_MS_TRUE)
    {
        handle->strAETimeBuffer.u4UnStableCount++;
        return 0;
    }

    if (handle->pAE_isConverged(handle) && !handle->bForceReCal)
    {
        if (handle->strPowerLine.strParam.bEnable != E_MS_FALSE)
        {
            handle->pAE_CalPvExpo(handle);
            if (handle->eHDRType != E_AE_HDR_TYPE_DISABLE)
                handle->pAE_CalPvExpoShort(handle);
        }
        else
        {
            handle->strApexPreExpo = handle->strApexCurExpo;
        }

        handle->strAETimeBuffer.u4StableY = handle->u4CurYx10[0][handle->uCurYSyncIdx];
        handle->strAETimeBuffer.u4UnStableCount = 0;
        handle->bOneShotCur = E_MS_FALSE;
        return 0;
    }

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d]  Cur : TV/SSV/DSV/AV/BV = %8.2f/%8.2f/%8.2f/%8.2f/%10.2f, ST/SG/DG/AV = %6u/%6u/%6u/%3hu\n", __FUNCTION__, __LINE__,
                    handle->strApexCurExpo.f4TVxBASE, handle->strApexCurExpo.f4SSVxBASE, handle->strApexCurExpo.f4DSVxBASE, handle->strApexCurExpo.f4AVxBASE, handle->strApexCurExpo.f4BVxBASE,
                    handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u2Fnx10);

    handle->pAE_CalPvExpo(handle);
    handle->pAE_SetExposure(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
    if (handle->eHDRType != E_AE_HDR_TYPE_DISABLE)
    {
        handle->pAE_CalPvExpoShort(handle);
        if ((handle->eExpMode != E_AE_MODE_M) && (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER))
        {
            handle->strPlainShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
            handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
            handle->strPlainShortExpo.u4SensorUSec = (handle->strPlainLongExpo.u4SensorUSec << 10) / handle->u4HDRDynamicRatioSmooth[0];
        }
        if (handle->u4HDRDynamicRatioSmooth[0] == 1024)
            handle->strPlainShortExpo.u4SensorUSec = handle->strPlainShortExpo.u4HWSensorShutterStepNS / 1000 + 1;
        handle->pAE_SetExposure(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);

        if (handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
        {
            handle->pAE_CalPvExpoVeryShort(handle);
            if ((handle->eExpMode != E_AE_MODE_M) && (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_3GAIN_2SHUTTER))
            {
                MS_U64 nRemainder = 0;

                handle->strPlainShortExpo.u4SensorUSec = handle->strPlainLongExpo.u4SensorUSec;
                handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
                handle->strPlainShortExpo.u4SensorGain = CamOsMathDivU64((MS_U64)handle->strPlainLongExpo.u4SensorGain << 10, handle->u4HDRDynamicRatioSmooth[0], &nRemainder);
            }
            handle->pAE_SetExposure(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
        }
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d]       Long Next : TV / SSV / DSV / AV / BV = %8.2f / %8.2f / %8.2f / %8.2f / %10.2f\n%46s ST /  SG /  DG / AV      = %6u / %6u / %6u / %6hu\n",
                    __FUNCTION__, __LINE__, handle->strNextLongExpo.f4TVxBASE, handle->strNextLongExpo.f4SSVxBASE, handle->strNextLongExpo.f4DSVxBASE, handle->strNextLongExpo.f4AVxBASE,
                    handle->strNextLongExpo.f4BVxBASE, " ", handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                    handle->strPlainLongExpo.u2Fnx10);
        CamOsPrintf("[%20s][%4d]      Short Next : TV / SSV / DSV / AV / BV = %8.2f / %8.2f / %8.2f / %8.2f / %10.2f\n%46s ST /  SG /  DG / AV      = %6u / %6u / %6u / %6hu\n",
                    __FUNCTION__, __LINE__, handle->strNextShortExpo.f4TVxBASE, handle->strNextShortExpo.f4SSVxBASE, handle->strNextShortExpo.f4DSVxBASE, handle->strNextShortExpo.f4AVxBASE,
                    handle->strNextShortExpo.f4BVxBASE, " ", handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain,
                    handle->strPlainShortExpo.u2Fnx10);
        CamOsPrintf("[%20s][%4d] Very Short Next : TV / SSV / DSV / AV / BV = %8.2f / %8.2f / %8.2f / %8.2f / %10.2f\n%46s ST /  SG /  DG / AV      = %6u / %6u / %6u / %6hu\n\n",
                    __FUNCTION__, __LINE__, handle->strNextVeryShortExpo.f4TVxBASE, handle->strNextVeryShortExpo.f4SSVxBASE, handle->strNextVeryShortExpo.f4DSVxBASE,
                    handle->strNextVeryShortExpo.f4AVxBASE, handle->strNextVeryShortExpo.f4BVxBASE, " ", handle->strPlainVeryShortExpo.u4SensorUSec, handle->strPlainVeryShortExpo.u4SensorGain,
                    handle->strPlainVeryShortExpo.u4ISPGain, handle->strPlainVeryShortExpo.u2Fnx10);
    }

    handle->strApexCurExpo = handle->strNextLongExpo;
    handle->bConverged = E_MS_FALSE;

    return 0;
}

static MS_U32 _DRV_CAM_AE_StrategyExGetToneY(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    if (AE_SHORT_HIST_VALID(handle) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0))
    {
        strHistSpec->pHist = handle->strAEStat.u2HistShort[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistShortTotalPixel[1];
    }
    else
    {
        strHistSpec->pHist = handle->strAEStat.u2Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    }
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = E_AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = E_AE_TONE_BRIGHT;
    strHistSpec->bSkip = E_MS_FALSE;
    strHistSpec->u4TotalPcentx10 = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strBTPercentx10, handle->i4CurBV);
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2BTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurBTThdY = strHistSpec->u4FinalBin;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = E_AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = E_AE_TONE_DARK;
    strHistSpec->bSkip = E_MS_FALSE;
    strHistSpec->u4TotalPcentx10 = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strDTPercentx10, handle->i4CurBV);
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2DTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurDTThdY = strHistSpec->u4FinalBin;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = E_AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = E_AE_TONE_BRIGHT;
    strHistSpec->bSkip = E_MS_FALSE;
    strHistSpec->u4TotalPcentx10 = 1000;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strAEStat.u4HistAvgY[1] = strHistSpec->u4AvgYx10;

    if (AE_SHORT_HIST_VALID(handle) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0))
    {
        strHistSpec->pHist = handle->strAEStat.u2HistShort[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistShortTotalPixel[1];
    }
    else
    {
        strHistSpec->pHist = handle->strAEStat.u2Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    }
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = E_AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = E_AE_TONE_BRIGHT;
    strHistSpec->bSkip = E_MS_FALSE;
    strHistSpec->u4TotalPcentx10 = 1000;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strAEStat.u4HistShortAvgY[1] = strHistSpec->u4AvgYx10;

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] Histogram AvgY (L,S) = (%4u,%4u)/(%5u,%5u)\n", __FUNCTION__, handle->strAEStat.u4HistAvgY[1], handle->strAEStat.u4HistShortAvgY[1],
                    handle->strAEStat.u4HistTotalPixel[1],
                    AE_SHORT_HIST_VALID(handle) ? handle->strAEStat.u4HistShortTotalPixel[1] : handle->strAEStat.u4HistTotalPixel[1]);
    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][BTYx10, BTThdY] = [%7d][%4hu, %4hhu]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2BTYx10, handle->strStrategyEx.uCurBTThdY);
    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][DTYx10, DTThdY] = [%7d][%4hu, %4hhu]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2DTYx10, handle->strStrategyEx.uCurDTThdY);

    return 0;
}

static MS_U32 _DRV_CAM_AE_StrategyExGetCntPcntx10(cam_ae_handle_t *handle)
{
    MS_S16 idx;
    MS_U16 *pHistL = handle->strAEStat.u2Hist[1];
    MS_U16 *pHistS = (AE_SHORT_HIST_VALID(handle) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0)) ? handle->strAEStat.u2HistShort[1] : handle->strAEStat.u2Hist[1];
    MS_U16 BTCntPcntx10 = 0;
    MS_U16 DTCntPcntx10 = 0;
    MS_U32 u4TotalPixel;
    MS_U16 u2BTThdY = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);

    u2BTThdY = u2BTThdY >> 1;
    u2DTThdY = u2DTThdY >> 1;

    for (idx = 127; idx >= u2BTThdY; idx--)
    {
        BTCntPcntx10 += pHistS[idx];
    }
    u4TotalPixel = (AE_SHORT_HIST_VALID(handle) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0)) ? handle->strAEStat.u4HistShortTotalPixel[1] : handle->strAEStat.u4HistTotalPixel[1];
    handle->strStrategyEx.strInfo.u2BTCntPcntx10 = BTCntPcntx10 * 1000 / CAM_OS_MAX(u4TotalPixel, 1);

    for (idx = 0; (idx < 128) && (idx <= u2DTThdY); idx++)
    {
        DTCntPcntx10 += pHistL[idx];
    }
    handle->strStrategyEx.strInfo.u2DTCntPcntx10 = DTCntPcntx10 * 1000 / CAM_OS_MAX(handle->strAEStat.u4HistTotalPixel[1], 1);

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][BTYx10, BTThdY, BTPcent] = [%7d][%4hu, %4hhu, %4d]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2BTYx10,
                    handle->strStrategyEx.uCurBTThdY, IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strBTPercentx10, handle->i4CurBV));
    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][DTYx10, DTThdY, DTPcent] = [%7d][%4hu, %4hhu, %4d]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2DTYx10,
                    handle->strStrategyEx.uCurDTThdY, IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strDTPercentx10, handle->i4CurBV));

    return 0;
}

static MS_U32 _DRV_CAM_AE_StrategyExGetGmBlendRatio(cam_ae_handle_t *handle)
{
    MS_S32 i;

    for (i = 3; i > 0; i--)
    {
        handle->u2GMBlendRatioBuffer[i] = handle->u2GMBlendRatioBuffer[i - 1];
    }

    if (handle->strStrategyEx.strParam.bEnable == E_MS_TRUE)
    {
        if (handle->u4SceneTargetx10 > handle->u4Targetx10)
        {
            handle->u2GMBlendRatioBuffer[0] = 512 + ((handle->u4SceneTargetx10 - handle->u4Targetx10) * 512 + (handle->strStrategyEx.u2MaxOffsetUp >> 1))
                                                    / CAM_OS_MAX(handle->strStrategyEx.u2MaxOffsetUp, 1);
        }
        else if (handle->u4SceneTargetx10 < handle->u4Targetx10)
        {
            handle->u2GMBlendRatioBuffer[0] = 512 - ((handle->u4Targetx10 - handle->u4SceneTargetx10) * 512 + (handle->strStrategyEx.u2MaxOffsetDown >> 1))
                                                    / CAM_OS_MAX(handle->strStrategyEx.u2MaxOffsetDown, 1);
        }
        else
        {
            handle->u2GMBlendRatioBuffer[0] = 512;
        }

        if (handle->u2DbgLevel & 0x800)
        {
            CamOsPrintf("[%31s] [GMRatio, SceneTarget, Target, MaxUp, MaxDown] = [%hu, %u, %u, %hu, %hu]\n", __FUNCTION__,
                        handle->u2GMBlendRatioBuffer[0], handle->u4SceneTargetx10, handle->u4Targetx10,
                        handle->strStrategyEx.u2MaxOffsetUp, handle->strStrategyEx.u2MaxOffsetDown);
        }
    }
    else
    {
        handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = 0;
        handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = 0;
        handle->strStrategyEx.strInfo.u2BTCntPcntx10 = 0;
        handle->strStrategyEx.strInfo.u2DTCntPcntx10 = 0;
        handle->strStrategyEx.strInfo.u2BTYx10 = 0;
        handle->strStrategyEx.strInfo.u2DTYx10 = 0;
        handle->u2GMBlendRatioBuffer[0] = 512;
    }

    handle->strStrategyEx.strInfo.u2GMBlendRatio = handle->u2GMBlendRatioBuffer[3];

    return 0;
}

static MS_U32 _DRV_CAM_AE_StrategyExGetSceneTarget(cam_ae_handle_t *handle)
{
    MS_U32 u4SBTL, u4LDTL;
    MS_U32 u4CurBTYx10, u4CurDTYx10;
    MS_S32 u4SBTCostMin, u4SBTCostMax, u4LDTCostMin, u4LDTCostMax;
    MS_U8 uCurBTThdY, uCurDTThdY;
    POINT2F ptL1S, ptL1E, ptL2S, ptL2E, ptCross;
    MS_U16 u2BTThdY = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);
    MS_U16 u2BTTargetx10 = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strBTTargetx10, handle->i4CurBV);
    MS_U16 u2DTTargetx10 = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strDTTargetx10, handle->i4CurBV);
    MS_S32 i4OffsetUpper = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strUpperBound, handle->i4CurBV);
    MS_S32 i4OffsetLower = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strLowerBound, handle->i4CurBV);

    handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("\n==================== Frame Count = %7u ====================\n", handle->SyncFrameCnt);

    handle->pAE_StrategyEX_GetToneY(handle);
    u4CurBTYx10 = (handle->strStrategyEx.strInfo.u2BTYx10 < 10) ? 10 : handle->strStrategyEx.strInfo.u2BTYx10;
    u4CurDTYx10 = (handle->strStrategyEx.strInfo.u2DTYx10 < 10) ? 10 : handle->strStrategyEx.strInfo.u2DTYx10;
    uCurBTThdY = (handle->strStrategyEx.uCurBTThdY < 1) ? 1 : handle->strStrategyEx.uCurBTThdY;
    uCurDTThdY = (handle->strStrategyEx.uCurDTThdY < 1) ? 1 : handle->strStrategyEx.uCurDTThdY;

    handle->pAE_StrategyEX_GetCntPcntx10(handle);

    if (handle->strStrategyEx.strParam.eMode == E_AE_STGY_MODE_TARGET)
    {
        u4SBTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2BTTargetx10 + (u4CurBTYx10 >> 1)) / u4CurBTYx10;
        u4LDTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2DTTargetx10 + (u4CurDTYx10 >> 1)) / u4CurDTYx10;
    }
    else
    {
        u4SBTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2BTThdY + (uCurBTThdY >> 1)) / uCurBTThdY;
        u4LDTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2DTThdY + (uCurDTThdY >> 1)) / uCurDTThdY;
    }

    if (handle->strStrategyEx.strParam.ePriority == E_AE_STGY_PRIORITY_DARKTONE)
    {
        if (u4LDTL < handle->u4Targetx10)
        {
            if (u4SBTL < u4LDTL)
                handle->u4SceneTargetx10 = u4LDTL;
            else
                handle->u4SceneTargetx10 = (u4SBTL > handle->u4Targetx10) ? handle->u4Targetx10 : u4SBTL;
        }
        else
        {
            handle->u4SceneTargetx10 = u4LDTL;
        }

        handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                       ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                       : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                              ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                              : handle->u4SceneTargetx10);

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[FinalTarget, BTtarget, DTtarget] = [%5u, %5u, %5u]\n", handle->u4SceneTargetx10, u4SBTL, u4LDTL);
    }
    else if (handle->strStrategyEx.strParam.ePriority == E_AE_STGY_PRIORITY_BRIGHTTONE)
    {
        if (u4SBTL > handle->u4Targetx10)
        {
            if (u4SBTL < u4LDTL)
                handle->u4SceneTargetx10 = u4SBTL;
            else
                handle->u4SceneTargetx10 = (u4LDTL < handle->u4Targetx10) ? handle->u4Targetx10 : u4LDTL;
        }
        else
        {
            handle->u4SceneTargetx10 = u4SBTL;
        }

        handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                       ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                       : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                              ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                              : handle->u4SceneTargetx10);

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[FinalTarget, BTtarget, DTtarget] = [%5u, %5u, %5u]\n", handle->u4SceneTargetx10, u4SBTL, u4LDTL);
    }
    else if (handle->strStrategyEx.strParam.ePriority == E_AE_STGY_PRIORITY_HDRAUTO)
    {
        if ((handle->pAE_isConverged(handle) != E_MS_FALSE) && (handle->bForceReCal != E_MS_TRUE))
            return 0;

        if (u4LDTL < u4SBTL)
        {
            u4LDTCostMin = DRV_CAM_AE_LimitMax(u4LDTL, 0);
            u4LDTCostMax = DRV_CAM_AE_LimitMax(u4LDTCostMin + handle->strStrategyEx.strParam.u2WeightRatio1 + 512, u4LDTCostMin + 1);
            u4SBTCostMin = DRV_CAM_AE_LimitMin(u4SBTL, 2560);
            u4SBTCostMax = DRV_CAM_AE_LimitMin(u4SBTL + handle->strStrategyEx.strParam.u2WeightRatio1 - 1536, u4SBTCostMin - 1);
            ptL1S.x = u4LDTCostMin;
            ptL1S.y = 0;
            ptL1E.x = u4LDTCostMax;
            ptL1E.y = 1024;
            ptL2S.x = u4SBTCostMax;
            ptL2S.y = 1024;
            ptL2E.x = u4SBTCostMin;
            ptL2E.y = 0;
        }
        else
        {
            u4SBTCostMin = DRV_CAM_AE_LimitMax(u4SBTL, 0);
            u4SBTCostMax = DRV_CAM_AE_LimitMax(u4SBTCostMin + handle->strStrategyEx.strParam.u2WeightRatio1 + 512, u4SBTCostMin + 1);
            u4LDTCostMin = DRV_CAM_AE_LimitMin(u4LDTL, 2560);
            u4LDTCostMax = DRV_CAM_AE_LimitMin(u4LDTL + handle->strStrategyEx.strParam.u2WeightRatio1 - 1536, u4LDTCostMin - 1);
            ptL1S.x = u4SBTCostMin;
            ptL1S.y = 0;
            ptL1E.x = u4SBTCostMax;
            ptL1E.y = 1024;
            ptL2S.x = u4LDTCostMax;
            ptL2S.y = 1024;
            ptL2E.x = u4LDTCostMin;
            ptL2E.y = 0;
        }
        DRV_CAM_AE_GetIntersection(ptL1S, ptL1E, ptL2S, ptL2E, &ptCross);

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Input  - {pt1,pt2,pt3,pt4} = {(%4d,%4d),(%4d,%4d),(%4d,%4d),(%4d,%4d)}\n", __FUNCTION__,
                        ptL1S.x, ptL1S.y, ptL1E.x, ptL1E.y, ptL2S.x, ptL2S.y, ptL2E.x, ptL2E.y);
        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Output -  Target position  =  (%4d,%4d)\n", __FUNCTION__, ptCross.x, ptCross.y);

        handle->u4SceneTargetx10 = DRV_CAM_AE_LimitMax(DRV_CAM_AE_LimitMin((handle->u4Targetx10 * handle->strStrategyEx.strParam.u2WeightRatio2 + (1024 - handle->strStrategyEx.strParam.u2WeightRatio2) * ptCross.x) / 1024, DRV_CAM_AE_LimitMax3(u4SBTL, u4LDTL, handle->u4Targetx10)), DRV_CAM_AE_LimitMin3(u4SBTL, u4LDTL, handle->u4Targetx10));

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s]   API  -    Weight1 / 2    =  (%4d/%4d)\n", __FUNCTION__, handle->strStrategyEx.strParam.u2WeightRatio1, handle->strStrategyEx.strParam.u2WeightRatio2);
        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Final  -  Target position  =  (%4u,%4d)\n", __FUNCTION__, handle->u4SceneTargetx10, ptCross.y);
        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Final  -     SBT / LDT     =  (%4u,%4u)\n\n", __FUNCTION__, u4SBTL, u4LDTL);

        if (u4SBTL < u4LDTL)
        {
            if (handle->u4Targetx10 >= u4LDTL)
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 1 : [   SBT  <=   LDT  => TARGET ] : %5u <= %5u => %5u = %5u\n", u4SBTL, u4LDTL, handle->u4Targetx10, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 > u4SBTL) && (handle->u4Targetx10 < u4LDTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 2 : [   SBT  <= TARGET =>   LDT  ] : %5u <= %5u => %5u= %5u\n", u4SBTL, handle->u4Targetx10, u4LDTL, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 <= u4SBTL) && (handle->u4Targetx10 <= u4LDTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 3 : [ TARGET <=   SBT  =>   LDT  ] : %5u <= %5u => %5u = %5u\n", handle->u4Targetx10, u4SBTL, u4LDTL, handle->u4SceneTargetx10);
            }
        }
        else
        {
            if (handle->u4Targetx10 >= u4SBTL)
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 4 : [   LDT  <=   SBT  => TARGET ] : %5u <= %5u => %5u = %5u\n", u4LDTL, u4SBTL, handle->u4Targetx10, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 > u4LDTL) && (handle->u4Targetx10 < u4SBTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 5 : [   LDT  <= TARGET =>   SBT  ] : %5u <= %5u => %5u = %5u\n", u4LDTL, handle->u4Targetx10, u4SBTL, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 <= u4SBTL) && (handle->u4Targetx10 <= u4LDTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 6 : [ TARGET <=   LDT  =>   SBT  ] : %5u <= %5u => %5u = %5u\n", handle->u4Targetx10, u4LDTL, u4SBTL, handle->u4SceneTargetx10);
            }
        }

        handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                       ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                       : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                              ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                              : handle->u4SceneTargetx10);
    }

    return 0;
}

static MS_U32 _DRV_CAM_AE_StrategyExGetSceneDR(cam_ae_handle_t *handle)
{
    MS_U32 u4BrightWghtY;
    MS_U32 u4DarkWghtY;
    MS_U32 u4BrightY;
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    strHistSpec->pHist = (handle->u2DbgLevel & 0x1000) ? handle->strAEStat.u2HistShort[1] : handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = E_AE_HIST_OP_ACC_PCENT;
    strHistSpec->bSkip = E_MS_FALSE;
    strHistSpec->eStartPoint = E_AE_TONE_BRIGHT;
    handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10 = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strParam.strSceneDR.u4BTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.strParam.strSceneDR.u4BTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, E_MS_TRUE, handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10);
    u4BrightWghtY = (handle->strStrategyEx.strParam.strSceneDR.u4BTSortBlockYWeighting * handle->strStrategyEx.strParam.strSceneDR.u4BTBlockYx10 + (1024 - handle->strStrategyEx.strParam.strSceneDR.u4BTSortBlockYWeighting) * handle->strStrategyEx.strParam.strSceneDR.u4BTYx10 + 512) >> 10;

    strHistSpec->eStartPoint = E_AE_TONE_DARK;
    handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10 = IQ_UTILITY_InterpLut(handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strParam.strSceneDR.u4DTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.strParam.strSceneDR.u4DTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, E_MS_FALSE, handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10);
    u4DarkWghtY = (handle->strStrategyEx.strParam.strSceneDR.u4DTSortBlockYWeighting * handle->strStrategyEx.strParam.strSceneDR.u4DTBlockYx10 + (1024 - handle->strStrategyEx.strParam.strSceneDR.u4DTSortBlockYWeighting) * handle->strStrategyEx.strParam.strSceneDR.u4DTYx10 + 512) >> 10;
    u4DarkWghtY = CAM_OS_MAX(u4DarkWghtY, 1);

    u4BrightY = (u4BrightWghtY * IQ_UTILITY_InterpLut(handle->strHDRMLDynamicRatio.ExpoRatio, 1024) + 512) >> 10;
    handle->strStrategyEx.strParam.strSceneDR.u4DR = ((u4BrightY + (u4DarkWghtY >> 1)) << 14) / u4DarkWghtY;

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] BTY:%4u(%4u*%5u), DTY:%4u(%4u), DR = %7u(%7u)\n", __FUNCTION__, u4BrightY, handle->strStrategyEx.strParam.strSceneDR.u4BTYx10, IQ_UTILITY_InterpLut(handle->strAeHdrLut, 1024),
                    u4DarkWghtY, handle->strStrategyEx.strParam.strSceneDR.u4DTYx10, handle->strStrategyEx.strParam.strSceneDR.u4DR, handle->strStrategyEx.strParam.strSceneDR.u4DR >> 14);

    return 0;
}

static MS_U32 _DRV_CAM_AE_GetStrategyBTDT(cam_ae_handle_t *handle)
{
    return 0;
}

static MS_U32 _DRV_CAM_AE_GetSceneTarget(cam_ae_handle_t *handle)
{
    return handle->u4Targetx10;
}

static MS_S32 _DRV_CAM_AE_GetSceneDynamicRange(cam_ae_handle_t *handle)
{
    return 0;
}

static MS_U32 _DRV_CAM_AE_GetToneBalanceTarget(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 DRV_CAM_AE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec)
{
    MS_S32 i4BinIdx;
    MS_U16 *pHist = pHistSpec->pHist;
    MS_U32 u4Unit = pHistSpec->u4OutputBins / pHistSpec->u4InputBins;
    MS_U32 u4Weight = 0, u4WghtYx10 = 0, u4SkipWeight = 0, u4SkipWghtYx10 = 0;
    MS_U32 u4TotalCnt = pHistSpec->u4TotalPixelCnt;
    MS_U32 u4Pcent = pHistSpec->u4TotalPcentx10;
    MS_U32 u4TargetCnt;
    MS_U32 u4SkipCnt, u4AccCnt, u4AccSkipCnt;

    pHistSpec->u4MaxPcentY = 0;
    pHistSpec->u4MaxPcentx10 = 0;

    if (pHistSpec->eHistOp == E_AE_HIST_OP_ACC_PCENT)
    {
        u4TargetCnt = (u4Pcent * u4TotalCnt + 500) / 1000;
        u4SkipCnt = 0;
        if (pHistSpec->bSkip == E_MS_TRUE)
        {
            u4SkipCnt = (pHistSpec->u4SkipPcentx10 * u4TotalCnt + 500) / 1000;
        }
        if (u4SkipCnt > u4TargetCnt)
            u4SkipCnt = 0;

        if (pHistSpec->eStartPoint == E_AE_TONE_BRIGHT)
        {
            for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx >= 0; i4BinIdx--)
            {
                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * (i4BinIdx + 1) - 1;
                }

                if (u4Weight + pHist[i4BinIdx] >= u4TargetCnt)
                {
                    MS_U32 u4CurBinCnt = u4TargetCnt - u4Weight;

                    u4WghtYx10 += (i4BinIdx + 1) * u4CurBinCnt * 10;
                    pHistSpec->u4FinalBin = u4Unit * i4BinIdx;
                    u4Weight = u4TargetCnt;
                    break;
                }

                u4WghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;

                if (u4SkipWeight < u4SkipCnt && u4SkipCnt < u4SkipWeight + pHist[i4BinIdx])
                {
                    MS_U32 u4CurBinCnt = u4SkipCnt - u4SkipWeight;

                    u4SkipWeight = u4SkipCnt;
                    u4SkipWghtYx10 += (i4BinIdx + 1) * u4CurBinCnt * 10;
                }
                else if (u4SkipWeight + pHist[i4BinIdx] < u4SkipCnt)
                {
                    u4SkipWeight += pHist[i4BinIdx];
                    u4SkipWghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;
                }

                u4Weight += pHist[i4BinIdx];
            }

            u4WghtYx10 = u4WghtYx10 - u4SkipWghtYx10;
            u4Weight = u4Weight - u4SkipWeight;
            pHistSpec->u4AvgYx10 = 470;
            if (u4Weight)
            {
                pHistSpec->u4AvgYx40 = (u4WghtYx10 * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
                pHistSpec->u4AvgYx10 = (pHistSpec->u4AvgYx40 + 2) >> 2;
            }
            else
            {
                pHistSpec->u4AvgYx40 = 1880;
            }
        }
        else
        {
            for (i4BinIdx = 0; i4BinIdx < pHistSpec->u4InputBins; i4BinIdx++)
            {
                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * i4BinIdx;
                }

                if (u4Weight + pHist[i4BinIdx] >= u4TargetCnt)
                {
                    MS_U32 u4CurBinCnt = u4TargetCnt - u4Weight;

                    u4WghtYx10 += i4BinIdx * u4CurBinCnt * 10;
                    u4Weight = u4TargetCnt;
                    pHistSpec->u4FinalBin = u4Unit * i4BinIdx;
                    if (handle->SyncFrameCnt)
                    {
                        if (handle->u2DbgLevel & 0x4)
                            CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, pHist[i4BinIdx]:%4u, u4Weight:%5u, u4WghtYx10:%6u\n",
                                        __FUNCTION__, u4Pcent, u4TotalCnt, u4TargetCnt, i4BinIdx, pHist[i4BinIdx], u4Weight, u4WghtYx10);
                    }
                    break;
                }

                u4WghtYx10 += i4BinIdx * 10 * pHist[i4BinIdx];

                if ((i4BinIdx % 10) == 0 && handle->SyncFrameCnt)
                {
                    if (handle->u2DbgLevel & 0x4)
                        CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, 0~5:%4hu/%4hu/%4hu/%4hu/%4hu/%4hu\n",
                                    __FUNCTION__, u4Pcent, u4TotalCnt, u4TargetCnt, i4BinIdx,
                                    pHist[(i4BinIdx < pHistSpec->u4InputBins - 1) ? i4BinIdx : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 1 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 1 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 2 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 2 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 3 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 3 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 4 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 4 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 5 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 5 : pHistSpec->u4InputBins - 1]);
                }

                if (u4SkipWeight < u4SkipCnt && u4SkipCnt < u4SkipWeight + pHist[i4BinIdx])
                {
                    MS_U32 u4CurBinCnt = u4SkipCnt - u4SkipWeight;

                    u4SkipWeight = u4SkipCnt;
                    u4SkipWghtYx10 += i4BinIdx * u4CurBinCnt * 10;
                }
                else if (u4SkipWeight + pHist[i4BinIdx] < u4SkipCnt)
                {
                    u4SkipWeight += pHist[i4BinIdx];
                    u4SkipWghtYx10 += i4BinIdx * 10 * pHist[i4BinIdx];
                }

                u4Weight += pHist[i4BinIdx];
            }

            u4WghtYx10 = u4WghtYx10 - u4SkipWghtYx10;
            u4Weight = u4Weight - u4SkipWeight;
            pHistSpec->u4AvgYx10 = 470;
            if (u4Weight)
            {
                pHistSpec->u4AvgYx40 = (u4WghtYx10 * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
                pHistSpec->u4AvgYx10 = (pHistSpec->u4AvgYx40 + 2) >> 2;
            }
            else
            {
                pHistSpec->u4AvgYx40 = 1880;
            }
        }
    }
    else if (pHistSpec->eHistOp == E_AE_HIST_OP_ACC_THD)
    {
        MS_U32 uTargetThd = (pHistSpec->u4TotalThd + (u4Unit >> 1)) / u4Unit;
        MS_U32 uSkipThd = (pHistSpec->u4SkipThd + (u4Unit >> 1)) / u4Unit;

        pHistSpec->u4AccPcentx10 = 0;
        u4AccCnt = 0;
        u4AccSkipCnt = 0;

        if (pHistSpec->eStartPoint == E_AE_TONE_BRIGHT)
        {
            if (uTargetThd >= uSkipThd)
                pHistSpec->bSkip = E_MS_FALSE;

            for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx > uTargetThd; i4BinIdx--)
            {
                pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];

                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * (i4BinIdx + 1) - 1;
                }

                u4AccCnt += pHist[i4BinIdx];
                u4WghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;

                if (pHistSpec->bSkip == E_MS_TRUE && i4BinIdx > uSkipThd)
                {
                    u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;
                }
            }

            u4Weight = u4AccCnt - u4AccSkipCnt;
        }
        else
        {
            if (uTargetThd <= uSkipThd)
                pHistSpec->bSkip = E_MS_FALSE;

            for (i4BinIdx = 0; i4BinIdx < uTargetThd; i4BinIdx++)
            {
                pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];

                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * i4BinIdx;
                }

                u4AccCnt += pHist[i4BinIdx];
                u4WghtYx10 += i4BinIdx * pHist[i4BinIdx] * 10;

                if (pHistSpec->bSkip == E_MS_TRUE && i4BinIdx < uSkipThd)
                {
                    u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += i4BinIdx * pHist[i4BinIdx] * 10;
                }
            }

            u4Weight = u4AccCnt - u4AccSkipCnt;
        }

        u4WghtYx10 = u4WghtYx10 - u4SkipWghtYx10;

        pHistSpec->u4AccPcentx10 = (pHistSpec->u4AccPcentx10 * 1000 + (u4TotalCnt >> 1)) / u4TotalCnt;
        pHistSpec->u4AvgYx10 = 470;
        if (u4Weight)
        {
            pHistSpec->u4AvgYx40 = (u4WghtYx10 * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
            pHistSpec->u4AvgYx10 = (pHistSpec->u4AvgYx40 + 2) >> 2;
        }
        else
        {
            pHistSpec->u4AvgYx40 = 1880;
        }
    }

    return 0;
}

static MS_U32 _DRV_CAM_AE_CalSortYByPcent(cam_ae_handle_t *handle, MS_U8 idx, MS_CAM_BOOL bFromHigh, MS_U32 u4Pcent)
{
    MS_U16 u2BlockNum = handle->strAEStat.strWins[idx].NumX * handle->strAEStat.strWins[idx].NumY;
    MS_U32 u4UnitP = ((1000 / u2BlockNum) < 1) ? 1 : (1000 / u2BlockNum);
    MS_U16 u2Cnt = (u4Pcent < u4UnitP) ? 1 : u4Pcent / u4UnitP;
    MS_U32 u4Residue = u4Pcent % u4UnitP;
    MS_U32 u4AvgYx10 = 0;
    MS_S16 i;

    if (bFromHigh)
    {
        for (i = u2BlockNum - 1; i >= 0; i--)
        {
            if (u2Cnt == 0)
            {
                u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4Residue;
                break;
            }

            u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4UnitP;
            u2Cnt--;
        }
    }
    else
    {
        for (i = 0; i < u2BlockNum; i++)
        {
            if (i == u2Cnt)
            {
                u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4Residue;
                break;
            }

            u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4UnitP;
        }
    }

    u4AvgYx10 = (u4AvgYx10 + (u4Pcent >> 1)) / ((u4Pcent < 1) ? 1 : u4Pcent);

    return u4AvgYx10;
}

static MS_S32 _DRV_CAM_AE_CalPvExpo(cam_ae_handle_t *handle)
{
    MS_S32 i4TargetBV;
    MS_U64 nRemainder = 0;

    handle->pAE_CalSmoothExpo(handle);

    if (((handle->i4SmoothDeltaEV == 0) || (handle->u4DeltaEnergyRatio == 1024)) && (handle->bForceReCal == E_MS_FALSE))
    {
        handle->strNextLongExpo = handle->strApexCurExpo;
        return 0;
    }

    if (handle->bAutoFlickerFrequencyDetection == E_MS_TRUE)
    {
        handle->i4SmoothDeltaEV = 0;
        handle->u4DeltaEnergyRatio = 1024;
    }

    handle->strApexPreExpo = handle->strApexCurExpo;

    i4TargetBV = handle->strApexCurExpo.f4BVxBASE - handle->i4SmoothDeltaEV;
    i4TargetBV = CAM_OS_MIN(i4TargetBV, handle->strApexLongExpoTbl.Points[0].f4BVxBASE);
    i4TargetBV = CAM_OS_MAX(i4TargetBV, handle->strApexLongExpoTbl.Points[handle->pAE_GetExpTblMaxIdx(handle) - 1].f4BVxBASE);

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] TargetBV = %7d, BVxBASE = %10.2f, SmoothedDeltaEv = %6d, EVCompValue = %6d\n", __FUNCTION__, __LINE__,
                    i4TargetBV, handle->strApexCurExpo.f4BVxBASE, handle->i4SmoothDeltaEV, handle->i4EVCompValue);
    }

    if (handle->u2DbgLevel & 0x10)
    {
        handle->strPlainLongExpo.u8TargetTotalEnergy = CamOsMathDivU64(handle->strPlainLongExpo.u8PrevTotalEnergy * handle->u4DeltaEnergyRatio, 1024, &nRemainder);
        handle->strPlainLongExpo.u8TargetTotalEnergy = CAM_OS_MAX(handle->strPlainLongExpo.u8TargetTotalEnergy, handle->strPlainLongExpoTbl.TotalE[0]);
        handle->strPlainLongExpo.u8TargetTotalEnergy = CAM_OS_MIN(handle->strPlainLongExpoTbl.TotalE[handle->pAE_GetExpTblMaxIdx(handle) - 1], handle->strPlainLongExpo.u8TargetTotalEnergy);

        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] TargetTotalEnergy - (Cur/Pre/DeltaRatio)= (%12llu / %12llu / %5u), (Min,Max) = (%12llu,%12llu)\n", __FUNCTION__, __LINE__,
                        handle->strPlainLongExpo.u8TargetTotalEnergy, handle->strPlainLongExpo.u8PrevTotalEnergy, handle->u4DeltaEnergyRatio,
                        handle->strPlainLongExpoTbl.TotalE[0], handle->strPlainLongExpoTbl.TotalE[handle->pAE_GetExpTblMaxIdx(handle) - 1]);
        }
    }

    handle->pAE_CalIntpApex(handle, i4TargetBV);

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpo :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, __LINE__,
                    handle->strNextLongExpo.f4TVxBASE, handle->strNextLongExpo.f4SSVxBASE, handle->strNextLongExpo.f4DSVxBASE,
                    handle->strNextLongExpo.f4AVxBASE, handle->strNextLongExpo.f4BVxBASE);
    }
    if ((handle->u2DbgLevel & 0x12) == 0x12)
    {
        CamOsPrintf("[%20s][%4d] NextExpo : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, __LINE__,
                    handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                    handle->strPlainLongExpo.u2Fnx10);
    }

    switch (handle->eExpMode)
    {
        case E_AE_MODE_A:
            handle->pAE_CalApexAuto2(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            if (handle->pAE_FurtherLimitOnAperture(handle))
                DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo, &handle->strFDEx.strAdvParam.strLongParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_DoDeBanding(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case E_AE_MODE_AV:
            handle->pAE_CalApexAV2(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo, &handle->strFDEx.strAdvParam.strLongParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_DoDeBanding(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case E_AE_MODE_SV:
            handle->pAE_CalApexSV2(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo, &handle->strFDEx.strAdvParam.strLongParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_DoDeBanding(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case E_AE_MODE_TV:
            handle->pAE_CalApexTV(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo, &handle->strFDEx.strAdvParam.strLongParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case E_AE_MODE_M:
            handle->strNextLongExpo.f4AVxBASE = handle->strManualLongExp.f4AVxBASE;
            handle->strNextLongExpo.f4TVxBASE = handle->strManualLongExp.f4TVxBASE;
            handle->strNextLongExpo.f4SSVxBASE = handle->strManualLongExp.f4SSVxBASE;
            handle->strNextLongExpo.f4DSVxBASE = handle->strManualLongExp.f4DSVxBASE;
            handle->strNextLongExpo.f4BVxBASE = handle->strNextLongExpo.f4AVxBASE + handle->strNextLongExpo.f4TVxBASE
                                              - (handle->strNextLongExpo.f4SSVxBASE + handle->strNextLongExpo.f4DSVxBASE);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo, &handle->strFDEx.strAdvParam.strLongParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        default:
            break;
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpo :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, __LINE__,
                    handle->strNextLongExpo.f4TVxBASE, handle->strNextLongExpo.f4SSVxBASE, handle->strNextLongExpo.f4DSVxBASE,
                    handle->strNextLongExpo.f4AVxBASE, handle->strNextLongExpo.f4BVxBASE);
    }
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpo : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, __LINE__,
                    handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                    handle->strPlainLongExpo.u2Fnx10);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_CalPvExpoShort(cam_ae_handle_t *handle)
{
    MS_U32 u4Ratio;
    MS_S32 i4TargetBVShort;
    MS_U64 u8TargetTotalEnergyShort;
    MS_U64 nRemainder = 0;

    if (handle->strHDRMLDynamicRatio.enOpType == E_OP_TYP_AUTO)
        u4Ratio = handle->u4HDRDynamicRatioSmooth[0];
    else
        u4Ratio = IQ_UTILITY_InterpLut(handle->strHDRMLDynamicRatio.ExpoRatio, handle->strPlainLongExpo.u4TotalGain);
    handle->u4HDRDynamicRatioSmooth[0] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);

    i4TargetBVShort = AE_RATIO2BV(handle->u4HDRDynamicRatioSmooth[0]) + handle->strNextLongExpo.f4BVxBASE - 163840;

    u8TargetTotalEnergyShort = CamOsMathDivU64(handle->strPlainLongExpo.u8TargetTotalEnergy << 10, handle->u4HDRDynamicRatioSmooth[0], &nRemainder);

    handle->pAE_CalIntpApexShort(handle, i4TargetBVShort, u8TargetTotalEnergyShort);

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d] TargetBVShort = %6d\n", __FUNCTION__, __LINE__, i4TargetBVShort);
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, __LINE__,
                    handle->strNextShortExpo.f4TVxBASE, handle->strNextShortExpo.f4SSVxBASE, handle->strNextShortExpo.f4DSVxBASE,
                    handle->strNextShortExpo.f4AVxBASE, handle->strNextShortExpo.f4BVxBASE);
    }
    if ((handle->u2DbgLevel & 0x12) == 0x12)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, __LINE__,
                    handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain,
                    handle->strPlainShortExpo.u2Fnx10);
    }

    switch (handle->eExpMode)
    {
        case E_AE_MODE_A:
        case E_AE_MODE_AV:
            handle->strNextShortExpo.f4BVxBASE = handle->strNextShortExpo.f4AVxBASE + handle->strNextShortExpo.f4TVxBASE
                                               - (handle->strNextShortExpo.f4SSVxBASE + handle->strNextShortExpo.f4DSVxBASE);
            if (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER)
                DRV_CAM_AE_CalApexSVforHdrShort(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo, &handle->strFDEx.strAdvParam.strShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            if ((handle->bAutoFlickerFrequencyDetection == E_MS_FALSE) && (handle->strPowerLine.strParam.bEnable == E_MS_FALSE) && ((handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHARE_SHUTTER) || (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_3GAIN_2SHUTTER)))
                handle->pAE_DoDeBanding(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case E_AE_MODE_SV:
            DRV_CAM_AE_CalApexSVforHdrShort(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo, &handle->strFDEx.strAdvParam.strShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            if ((handle->bAutoFlickerFrequencyDetection == E_MS_FALSE) && (handle->strPowerLine.strParam.bEnable == E_MS_FALSE) && ((handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHARE_SHUTTER) || (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_3GAIN_2SHUTTER)))
                handle->pAE_DoDeBanding(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case E_AE_MODE_TV:
            DRV_CAM_AE_CalApexTVforHdrShort(handle, &handle->strNextShortExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo, &handle->strFDEx.strAdvParam.strShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case E_AE_MODE_M:
            handle->strNextShortExpo.f4TVxBASE = handle->strManualShortExp.f4TVxBASE;
            handle->strNextShortExpo.f4SSVxBASE = handle->strManualShortExp.f4SSVxBASE;
            handle->strNextShortExpo.f4DSVxBASE = handle->strManualShortExp.f4DSVxBASE;
            handle->strNextShortExpo.f4AVxBASE = handle->strManualShortExp.f4AVxBASE;
            if (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER)
            {
                handle->strNextShortExpo.f4SSVxBASE = handle->strNextLongExpo.f4SSVxBASE;
                handle->strNextShortExpo.f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
            }
            handle->strNextShortExpo.f4BVxBASE = handle->strNextShortExpo.f4AVxBASE + handle->strNextShortExpo.f4TVxBASE
                                               - (handle->strNextShortExpo.f4SSVxBASE + handle->strNextShortExpo.f4DSVxBASE);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo, &handle->strFDEx.strAdvParam.strShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        default:
            break;
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, __LINE__,
                    handle->strNextShortExpo.f4TVxBASE, handle->strNextShortExpo.f4SSVxBASE, handle->strNextShortExpo.f4DSVxBASE,
                    handle->strNextShortExpo.f4AVxBASE, handle->strNextShortExpo.f4BVxBASE);
    }
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, __LINE__,
                    handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain,
                    handle->strPlainShortExpo.u2Fnx10);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_CalPvExpoVeryShort(cam_ae_handle_t *handle)
{
    MS_U32 u4Ratio;
    MS_S32 i4TargetBVVeryShort;
    MS_U64 u8TargetTotalEnergyVeryShort;
    MS_U64 nRemainder = 0;

    if (handle->strHDRSMDynamicRatio.enOpType == E_OP_TYP_AUTO)
        u4Ratio = handle->u4HDRDynamicRatioSmooth[1];
    else
        u4Ratio = IQ_UTILITY_InterpLut(handle->strHDRSMDynamicRatio.ExpoRatio, handle->strPlainLongExpo.u4TotalGain);
    handle->u4HDRDynamicRatioSmooth[1] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[1], handle->u4HDRDynamicRatioMax[1]);

    i4TargetBVVeryShort = AE_RATIO2BV(handle->u4HDRDynamicRatioSmooth[1]) + (AE_RATIO2BV(handle->u4HDRDynamicRatioSmooth[0]) + handle->strNextLongExpo.f4BVxBASE - 163840) - 163840;

    u8TargetTotalEnergyVeryShort = CamOsMathDivU64(handle->strPlainLongExpo.u8TargetTotalEnergy << 10,
                                                   (MS_U64)handle->u4HDRDynamicRatioSmooth[0] * handle->u4HDRDynamicRatioSmooth[1], &nRemainder);

    handle->pAE_CalIntpApexVeryShort(handle, i4TargetBVVeryShort, u8TargetTotalEnergyVeryShort);

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d] TargetBVVeryShort = %6d\n", __FUNCTION__, __LINE__, i4TargetBVVeryShort);
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, __LINE__,
                    handle->strNextVeryShortExpo.f4TVxBASE, handle->strNextVeryShortExpo.f4SSVxBASE, handle->strNextVeryShortExpo.f4DSVxBASE,
                    handle->strNextVeryShortExpo.f4AVxBASE, handle->strNextVeryShortExpo.f4BVxBASE);
    }
    if ((handle->u2DbgLevel & 0x12) == 0x12)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, __LINE__,
                    handle->strPlainVeryShortExpo.u4SensorUSec, handle->strPlainVeryShortExpo.u4SensorGain, handle->strPlainVeryShortExpo.u4ISPGain,
                    handle->strPlainVeryShortExpo.u2Fnx10);
    }

    switch (handle->eExpMode)
    {
        case E_AE_MODE_A:
        case E_AE_MODE_AV:
            handle->strNextVeryShortExpo.f4BVxBASE = handle->strNextVeryShortExpo.f4AVxBASE + handle->strNextVeryShortExpo.f4TVxBASE
                                               - (handle->strNextVeryShortExpo.f4SSVxBASE + handle->strNextVeryShortExpo.f4DSVxBASE);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo, &handle->strFDEx.strAdvParam.strVeryShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            if (handle->bAutoFlickerFrequencyDetection == E_MS_FALSE)
                handle->pAE_DoDeBanding(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            break;
        case E_AE_MODE_SV:
            DRV_CAM_AE_CalApexSVforHdrVeryShort(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo, &handle->strFDEx.strAdvParam.strVeryShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            if (handle->bAutoFlickerFrequencyDetection == E_MS_FALSE)
                handle->pAE_DoDeBanding(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            break;
        case E_AE_MODE_TV:
            DRV_CAM_AE_CalApexTVforHdrVeryShort(handle, &handle->strNextVeryShortExpo);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo, &handle->strFDEx.strAdvParam.strVeryShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            break;
        case E_AE_MODE_M:
            handle->strNextVeryShortExpo.f4TVxBASE = handle->strManualVeryShortExp.f4TVxBASE;
            handle->strNextVeryShortExpo.f4SSVxBASE = handle->strManualVeryShortExp.f4SSVxBASE;
            handle->strNextVeryShortExpo.f4DSVxBASE = handle->strManualVeryShortExp.f4DSVxBASE;
            handle->strNextVeryShortExpo.f4AVxBASE = handle->strManualVeryShortExp.f4AVxBASE;
            handle->strNextVeryShortExpo.f4BVxBASE = handle->strNextVeryShortExpo.f4AVxBASE + handle->strNextVeryShortExpo.f4TVxBASE
                                               - (handle->strNextVeryShortExpo.f4SSVxBASE + handle->strNextVeryShortExpo.f4DSVxBASE);
            DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            DRV_CAM_AE_SwitchSmoothExpoVal(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo, &handle->strFDEx.strAdvParam.strVeryShortParam);
            handle->pAE_LimitMinMax(handle, &handle->strNextVeryShortExpo, &handle->strPlainVeryShortExpo);
            break;
        default:
            break;
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, __LINE__,
                    handle->strNextVeryShortExpo.f4TVxBASE, handle->strNextVeryShortExpo.f4SSVxBASE, handle->strNextVeryShortExpo.f4DSVxBASE,
                    handle->strNextVeryShortExpo.f4AVxBASE, handle->strNextVeryShortExpo.f4BVxBASE);
    }
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, __LINE__,
                    handle->strPlainVeryShortExpo.u4SensorUSec, handle->strPlainVeryShortExpo.u4SensorGain, handle->strPlainVeryShortExpo.u4ISPGain,
                    handle->strPlainVeryShortExpo.u2Fnx10);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalSmoothExpo(cam_ae_handle_t *handle)
{
    MS_S32 i4Diff;
    MS_U32 u4NewTargetx10;
    MS_U32 u4TargetYx10;
    MS_U32 u4CurYx10;
    MS_U32 u4FaceTargetx10;
    MS_U32 u4Yx10;
    MS_S32 i4RatioDiff;
    MS_S32 i4Min;
    MS_U16 u2YOffset;

    u4TargetYx10 = CAM_OS_MIN(handle->u4EVTargetx10, 2550);
    u4CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    u4FaceTargetx10 = handle->strUserParam.strFDAEParam.uFacetargetY * 10;

    if (handle->strUserParam.strConvSpeedExParam.bEnable == E_MS_FALSE)
    {
        handle->strConvRatioLut.i4X[1] = u4TargetYx10;
        handle->strConvRatioLut.i4X[2] = u4TargetYx10;
        u4Yx10 = u4CurYx10;
    }
    else
    {
        u4Yx10 = u4CurYx10 * CAM_OS_MIN(handle->u4EVTargetx10, handle->u4Targetx10) / CAM_OS_MAX(CAM_OS_MAX(handle->u4EVTargetx10, handle->u4Targetx10), 1);
    }
    handle->u2CnvgRatio = CAM_OS_MAX(IQ_UTILITY_InterpLut(handle->strConvRatioLut, u4Yx10), 10);

    if (handle->i4EVComp != 0)
    {
        handle->i4EVCompValue = IQ_UTILITY_InterpLut(handle->strEvLut, (handle->i4EVComp << 14) / (MS_S32)handle->u4EVCompGrad);
        u4FaceTargetx10 = (MS_U16)((MS_S32)(handle->i4EVCompValue * u4FaceTargetx10 + 50) / 100);
    }

    if ((handle->strUserParam.strFDAEParam.bEnable == E_MS_TRUE) && (handle->strFDVar.eState == E_FD_SM_REAL_FACE))
    {
        handle->strConvRatioLutFDAE.u2NumOfPoints = 4;
        handle->strConvRatioLutFDAE.i4X[0] = handle->strUserParam.strFDAEParam_EX.u2ConvSpeedX[0];
        handle->strConvRatioLutFDAE.i4X[1] = u4FaceTargetx10;
        handle->strConvRatioLutFDAE.i4X[2] = u4FaceTargetx10;
        handle->strConvRatioLutFDAE.i4X[3] = handle->strUserParam.strFDAEParam_EX.u2ConvSpeedX[3];
        handle->strConvRatioLutFDAE.i4Y[0] = handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[0];
        handle->strConvRatioLutFDAE.i4Y[1] = handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[1];
        handle->strConvRatioLutFDAE.i4Y[2] = handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[2];
        handle->strConvRatioLutFDAE.i4Y[3] = handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[3];
        handle->u2CnvgRatio = CAM_OS_MAX(IQ_UTILITY_InterpLut(handle->strConvRatioLutFDAE, handle->u16BlendY), 10);
    }

    if ((handle->strFDEx.strParam.bEnable == E_MS_TRUE) && (handle->strFDExInfo.u2FDNum != 0))
    {
        handle->strFDEx.strParam.strFDConvRatio.i4X[1] = u4TargetYx10;
        handle->strFDEx.strParam.strFDConvRatio.i4X[2] = u4TargetYx10;
        handle->u2CnvgRatio = CAM_OS_MAX(IQ_UTILITY_InterpLut(handle->strFDEx.strParam.strFDConvRatio, u4CurYx10), 10);
    }

    i4Min = (handle->u2CnvgRatio * CAM_OS_MAX(handle->u2ConvOutStableThd, handle->u2ConvIntoStableThd)) >> 10;
    i4Diff = u4TargetYx10 - u4CurYx10;
    if ((handle->strFDEx.strParam.bEnable == E_MS_TRUE) && handle->strFDEx.strVar.bIsLockCurYFlag)
    {
        handle->u2CnvgRatio = 0;
        i4Min = 0;
        i4RatioDiff = (handle->bOneShotCur == E_MS_TRUE) ? i4Diff : 0;
    }
    else
    {
        i4Min = CAM_OS_MAX(i4Min, (handle->strPlainLongExpo.u4SensorUSec < 391) ? 8 : 3);
        i4RatioDiff = (handle->bOneShotCur == E_MS_TRUE) ? i4Diff : ((handle->u2CnvgRatio * i4Diff + 512) >> 10);
        if ((abs(i4RatioDiff) < i4Min) && (abs(i4Diff) > 0))
            i4RatioDiff = ((i4Diff > 0) ? 1 : -1) * CAM_OS_MIN(abs(i4Diff), i4Min);
    }

    if (handle->bOneShotCur == E_MS_TRUE)
    {
        u4NewTargetx10 = u4TargetYx10;
        u2YOffset = 0;
    }
    else
    {
        u4NewTargetx10 = u4CurYx10 + i4RatioDiff;
        u2YOffset = 10;
    }
    handle->u4PredYx10 = u4NewTargetx10;

    handle->u4DeltaEnergyRatio = (CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTargetx10) << 10) / CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1);
    handle->i4SmoothDeltaEV = log2(CAM_OS_MAX(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTargetx10), 1)) * 16384
                            - log2(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1)) * 16384;

    if (handle->u2DbgLevel & 0x1)
    {
        CamOsPrintf("[%20s][%4d] NewTarget/Target/CurY = %4u, %4u, %4u, RatioDiff = %4d (%6d), Diff = %4d (%4d), Min = %4d, Ratio = %4hu\n", __FUNCTION__, __LINE__,
                    u4NewTargetx10, u4TargetYx10, u4CurYx10, i4RatioDiff, handle->i4SmoothDeltaEV, i4Diff, i4Diff, i4Min, handle->u2CnvgRatio);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalIntpApex(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE)
{
    MS_S32 i4X1, i4X2;
    MS_S32 i4BVxBASE;
    MS_U64 u8X1, u8X2;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoApex = &handle->strCalLongExpo;
    AE_APEX_EXPO *pOutExpoApex = &handle->strNextLongExpo;
    AE_EXPOVAL *pOutExpoValue = &handle->strPlainLongExpo;

    i4BVxBASE = f4BVxBASE;
    pCalExpoApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdx(handle, pCalExpoApex);

    i4X1 = handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4BVxBASE;
    i4X2 = handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4BVxBASE;
    pOutExpoApex->f4AVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4AVxBASE,
                                     handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4AVxBASE, i4BVxBASE);
    pOutExpoApex->f4TVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4TVxBASE,
                                     handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4TVxBASE, i4BVxBASE);
    pOutExpoApex->f4SSVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4SSVxBASE,
                                      handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4SSVxBASE, i4BVxBASE);
    pOutExpoApex->f4DSVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4DSVxBASE,
                                      handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4DSVxBASE, i4BVxBASE);
    pOutExpoApex->f4BVxBASE = f4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u2FNumx10 == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u2FNumx10)
              && (((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec)
                   && (handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain))
                  || ((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec)
                      && (handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4DSVxBASE == handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4DSVxBASE))
                  || ((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain)
                      && (handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4DSVxBASE == handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4DSVxBASE)));

    if (bRunNewWay)
    {
        u8X1 = handle->strPlainLongExpoTbl.TotalE[pCalExpoApex->Lower];
        u8X2 = handle->strPlainLongExpoTbl.TotalE[pCalExpoApex->Upper];

        pOutExpoValue->u2Fnx10 = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u2FNumx10,
                                           handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u2FNumx10, pOutExpoValue->u8TargetTotalEnergy);
        pOutExpoValue->u4SensorUSec = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec,
                                                handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec, pOutExpoValue->u8TargetTotalEnergy);
        pOutExpoValue->u4SensorGain = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain,
                                                handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain, pOutExpoValue->u8TargetTotalEnergy);
        pOutExpoValue->u4ISPGain = CamOsMathDivU64(pOutExpoValue->u8TargetTotalEnergy * ((MS_U64)pOutExpoValue->u2Fnx10 * pOutExpoValue->u2Fnx10)
                                                   + (((MS_U64)pOutExpoValue->u4SensorUSec * pOutExpoValue->u4SensorGain) >> 1),
                                                   (MS_U64)pOutExpoValue->u4SensorUSec * pOutExpoValue->u4SensorGain, &nRemainder);
        pOutExpoValue->u4ISPGain = CAM_OS_MAX(pOutExpoValue->u4ISPGain,
                                              CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4TotalGain << 10,
                                                              handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain, &nRemainder));
    }
    else
    {
        DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, *pOutExpoApex, pOutExpoValue);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalIntpApexShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy)
{
    MS_S32 i4X1, i4X2;
    MS_S32 i4BVxBASE;
    MS_U64 u8X1 = 0, u8X2 = 0;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoShortApex = &handle->strCalShortExpo;
    AE_APEX_EXPO *pOutExpoShortApex = &handle->strNextShortExpo;
    AE_EXPOVAL *pOutExpoShortValue = &handle->strPlainShortExpo;

    i4BVxBASE = f4BVxBASE;
    pCalExpoShortApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdxShort(handle, pCalExpoShortApex);

    i4X1 = handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4BVxBASE;
    i4X2 = handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4BVxBASE;
    if (handle->u2DbgLevel & 0x10)
    {
        u8X1 = handle->strPlainShortExpoTbl.TotalE[pCalExpoShortApex->Lower];
        u8X2 = handle->strPlainShortExpoTbl.TotalE[pCalExpoShortApex->Upper];
    }

    pOutExpoShortApex->f4AVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4AVxBASE,
                                          handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4AVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4TVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4TVxBASE,
                                          handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4TVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4SSVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4SSVxBASE,
                                           handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4SSVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4DSVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4DSVxBASE,
                                           handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4DSVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4BVxBASE = f4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u2FNumx10 == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u2FNumx10)
              && (((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec)
                   && (handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain))
                  || ((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec)
                      && (handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4DSVxBASE == handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4DSVxBASE))
                  || ((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain)
                      && (handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4DSVxBASE == handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4DSVxBASE)));

    if (bRunNewWay)
    {
        pOutExpoShortValue->u2Fnx10 = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u2FNumx10,
                                                handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u2FNumx10, u8TargetEnergy);
        pOutExpoShortValue->u4SensorUSec = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec,
                                                     handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec, u8TargetEnergy);
        pOutExpoShortValue->u4SensorGain = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain,
                                                     handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain, u8TargetEnergy);
        pOutExpoShortValue->u4ISPGain = CamOsMathDivU64(u8TargetEnergy,
                                                        CamOsMathDivU64((MS_U64)pOutExpoShortValue->u4SensorUSec * pOutExpoShortValue->u4SensorGain,
                                                                        pOutExpoShortValue->u2Fnx10 * pOutExpoShortValue->u2Fnx10, &nRemainder),
                                                        &nRemainder);
        pOutExpoShortValue->u4ISPGain = CAM_OS_MAX(pOutExpoShortValue->u4ISPGain,
                                                   CamOsMathDivU64((MS_U64)handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4TotalGain << 10,
                                                                   handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain, &nRemainder));
    }
    else
    {
        DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, *pOutExpoShortApex, pOutExpoShortValue);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalApexTblIdx(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpoApex)
{
    MS_U8 idx;
    MS_U8 uNumPoints;

    uNumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if (pCalExpoApex->i4TargetBV >= handle->strApexLongExpoTbl.Points[0].f4BVxBASE)
    {
        pCalExpoApex->Upper = 0;
        pCalExpoApex->Lower = 0;
    }
    else if (pCalExpoApex->i4TargetBV <= handle->strApexLongExpoTbl.Points[uNumPoints - 1].f4BVxBASE)
    {
        pCalExpoApex->Lower = uNumPoints - 1;
        pCalExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalExpoApex->i4TargetBV < handle->strApexLongExpoTbl.Points[idx].f4BVxBASE)
                && (pCalExpoApex->i4TargetBV >= handle->strApexLongExpoTbl.Points[CAM_OS_MIN(idx + 1, 15)].f4BVxBASE))
            {
                pCalExpoApex->Upper = idx;
                pCalExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] : BV = %8d, Total Number = %2hu, Upper = %2d(%10.2f), Lower = %2d(%10.2f)\n", __FUNCTION__, __LINE__,
                    pCalExpoApex->i4TargetBV, handle->strApexLongExpoTbl.u2NumPoints,
                    pCalExpoApex->Upper, handle->strApexLongExpoTbl.Points[CAM_OS_MIN(pCalExpoApex->Upper, 15)].f4BVxBASE,
                    pCalExpoApex->Lower, handle->strApexLongExpoTbl.Points[CAM_OS_MIN(pCalExpoApex->Lower, 15)].f4BVxBASE);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalShortExpoApex)
{
    MS_U8 idx;
    MS_U8 uNumPoints;

    uNumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);

    if (pCalShortExpoApex->i4TargetBV >= handle->strApexShortExpoTbl.Points[0].f4BVxBASE)
    {
        pCalShortExpoApex->Upper = 0;
        pCalShortExpoApex->Lower = 0;
    }
    else if (pCalShortExpoApex->i4TargetBV <= handle->strApexShortExpoTbl.Points[uNumPoints - 1].f4BVxBASE)
    {
        pCalShortExpoApex->Lower = uNumPoints - 1;
        pCalShortExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalShortExpoApex->i4TargetBV < handle->strApexShortExpoTbl.Points[idx].f4BVxBASE)
                && (pCalShortExpoApex->i4TargetBV >= handle->strApexShortExpoTbl.Points[CAM_OS_MIN(idx + 1, 15)].f4BVxBASE))
            {
                pCalShortExpoApex->Upper = idx;
                pCalShortExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s] %4d : BV = %8d, Total Number = %2hu, Upper = %2d(%10.2f), Lower = %2d(%10.2f)\n", __FUNCTION__, __LINE__,
                    pCalShortExpoApex->i4TargetBV, handle->strApexShortExpoTbl.u2NumPoints,
                    pCalShortExpoApex->Upper, handle->strApexShortExpoTbl.Points[CAM_OS_MIN(pCalShortExpoApex->Upper, 15)].f4BVxBASE,
                    pCalShortExpoApex->Lower, handle->strApexShortExpoTbl.Points[CAM_OS_MIN(pCalShortExpoApex->Lower, 15)].f4BVxBASE);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_CalApexAuto2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_FLOAT f4AVResL, i4TVResL, i4SSVResL, i4DSVResL;
    MS_FLOAT f4AVResU, i4TVResU, i4SSVResU, i4DSVResU;
    MS_FLOAT f4AVOut = 0, i4TVOut = 0, i4SSVOut = 0, i4DSVOut = 0;
    MS_FLOAT f4Delta = 0;
    MS_U32 u4ApectureResL = 0, u4ApectureResU = 0, u4ShutterResL = 0, u4ShutterResU = 0;
    MS_U32 u4SensorGainResL = 0, u4SensorGainResU = 0, u4ISPGainResL = 0, u4ISPGainResU = 0;
    MS_U32 u4ApectureOut = 0, u4ShutterOut = 0, u4SensorGainOut = 0, u4ISPGainOut = 0;
    MS_U32 u4EnergyRatio = 0;
    MS_U64 nRemainder = 0;

    if (handle->u2DbgLevel & 0x10)
    {
        u4ApectureResL = (handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10 * handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10 * 1024)
                       / (pOutExpo->u2Fnx10 * pOutExpo->u2Fnx10);
        u4ShutterResL = (handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4USec << 10) / pOutExpo->u4SensorUSec;
        u4SensorGainResL = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain << 10, pOutExpo->u4SensorGain, &nRemainder);
        u4ISPGainResL = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4TotalGain << 10,
                                        (MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain * pOutExpo->u4ISPGain, &nRemainder);
        u4ApectureResU = (handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10 * handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10 * 1024)
                       / (pOutExpo->u2Fnx10 * pOutExpo->u2Fnx10);
        u4ShutterResU = (handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4USec << 10) / pOutExpo->u4SensorUSec;
        u4SensorGainResU = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain << 10, pOutExpo->u4SensorGain, &nRemainder);
        u4ISPGainResU = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4TotalGain << 10,
                                        (MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain * pOutExpo->u4ISPGain, &nRemainder);
    }

    if (handle->pAE_FurtherLimitOnAperture(handle) == E_MS_FALSE)
    {
        if (handle->strApexLongExpoTbl.Points[Upper].f4AVxBASE != handle->strApexLongExpoTbl.Points[Lower].f4AVxBASE)
        {
            f4AVResL = pOutExpoApex->f4AVxBASE - handle->strApexLongExpoTbl.Points[Lower].f4AVxBASE;
            i4TVResL = pOutExpoApex->f4TVxBASE - handle->strApexLongExpoTbl.Points[Lower].f4TVxBASE;
            i4SSVResL = handle->strApexLongExpoTbl.Points[Lower].f4SSVxBASE - pOutExpoApex->f4SSVxBASE;
            i4DSVResL = handle->strApexLongExpoTbl.Points[Lower].f4DSVxBASE + 0x4000 - pOutExpoApex->f4DSVxBASE;
            f4AVResU = handle->strApexLongExpoTbl.Points[Upper].f4AVxBASE - pOutExpoApex->f4AVxBASE;
            i4TVResU = handle->strApexLongExpoTbl.Points[Upper].f4TVxBASE - pOutExpoApex->f4TVxBASE;
            i4SSVResU = pOutExpoApex->f4SSVxBASE - handle->strApexLongExpoTbl.Points[Upper].f4SSVxBASE;
            i4DSVResU = pOutExpoApex->f4DSVxBASE - handle->strApexLongExpoTbl.Points[Upper].f4DSVxBASE;

            if ((i4TVResL + i4SSVResL + i4DSVResL >= f4AVResU) && (i4SSVResL + i4DSVResL >= 0x2000))
            {
                f4AVOut = f4AVResU;
                f4Delta = -f4AVResU;
                if (handle->u2DbgLevel & 0x10)
                {
                    u4ApectureOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10;
                    u4EnergyRatio = u4ApectureResU;
                }

                if (AE_FABS(f4Delta) < i4TVResL)
                {
                    if (i4TVResL > 0)
                    {
                        i4TVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4TVOut = -i4TVResL;
                    f4Delta += i4TVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ShutterResL > u4EnergyRatio)
                    {
                        if (u4ShutterResL > 1024)
                        {
                            u4ShutterOut = (pOutExpo->u4SensorUSec * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4ShutterOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4USec;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4ShutterResL;
                    }
                }

                if (AE_FABS(f4Delta) < i4SSVResL)
                {
                    if (i4SSVResL > 0)
                    {
                        i4SSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4SSVOut = i4SSVResL;
                    f4Delta -= i4SSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4SensorGainResL > u4EnergyRatio)
                    {
                        if (u4SensorGainResL > 1024)
                        {
                            u4SensorGainOut = (pOutExpo->u4SensorGain * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4SensorGainOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4SensorGainResL;
                    }
                }

                if (AE_FABS(f4Delta) < i4DSVResL)
                {
                    if (i4DSVResL > 0)
                    {
                        i4DSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4DSVOut = i4DSVResL;
                    f4Delta -= i4DSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ISPGainResL > u4EnergyRatio)
                    {
                        if (u4ISPGainResL > 1024)
                            u4ISPGainOut = (pOutExpo->u4ISPGain * u4EnergyRatio) >> 10;
                    }
                    else
                    {
                        u4ISPGainOut = (handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4TotalGain << 10) / handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain;
                    }
                }

                pOutExpoApex->f4AVxBASE += f4AVOut;
                pOutExpoApex->f4TVxBASE += i4TVOut;
                pOutExpoApex->f4SSVxBASE += i4SSVOut;
                pOutExpoApex->f4DSVxBASE += i4DSVOut;
                if (handle->u2DbgLevel & 0x10)
                {
                    pOutExpo->u4SensorGain = u4SensorGainOut;
                    pOutExpo->u2Fnx10 = u4ApectureOut;
                    pOutExpo->u4SensorUSec = u4ShutterOut;
                    pOutExpo->u4ISPGain = u4ISPGainOut;
                }
            }
            else if ((i4TVResU + i4SSVResU + i4DSVResU >= f4AVResL) && (i4SSVResU + i4DSVResU >= 0x4000))
            {
                f4AVOut = f4AVResL;
                f4Delta = -f4AVResL;
                if (handle->u2DbgLevel & 0x10)
                {
                    u4ApectureOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10;
                    u4EnergyRatio = u4ApectureResL;
                }

                if (AE_FABS(f4Delta) < i4TVResU)
                {
                    if (i4TVResU > 0)
                    {
                        i4TVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4TVOut = -i4TVResU;
                    f4Delta += i4TVResU;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ShutterResU > u4EnergyRatio)
                    {
                        if (u4ShutterResL > 1024)
                        {
                            u4ShutterOut = (pOutExpo->u4SensorUSec * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4ShutterOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4USec;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4ShutterResU;
                    }
                }

                if (AE_FABS(f4Delta) < i4SSVResL)
                {
                    if (i4SSVResL > 0)
                    {
                        i4SSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4SSVOut = i4SSVResL;
                    f4Delta -= i4SSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4SensorGainResU > u4EnergyRatio)
                    {
                        if (u4SensorGainResU > 1024)
                        {
                            u4SensorGainOut = (pOutExpo->u4SensorGain * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4SensorGainOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4SensorGainResU;
                    }
                }

                if (AE_FABS(f4Delta) < i4DSVResL)
                {
                    if (i4DSVResL > 0)
                    {
                        i4DSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4DSVOut = i4DSVResL;
                    f4Delta -= i4DSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ISPGainResU > u4EnergyRatio)
                    {
                        if (u4ISPGainResU > 1024)
                            u4ISPGainOut = (pOutExpo->u4ISPGain * u4EnergyRatio) >> 10;
                    }
                    else
                    {
                        u4ISPGainOut = (handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4TotalGain << 10) / handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain;
                    }
                }

                pOutExpoApex->f4AVxBASE -= f4AVOut;
                pOutExpoApex->f4TVxBASE -= i4TVOut;
                pOutExpoApex->f4SSVxBASE -= i4SSVOut;
                pOutExpoApex->f4DSVxBASE -= i4DSVOut;
                if (handle->u2DbgLevel & 0x10)
                {
                    pOutExpo->u2Fnx10 = u4ApectureOut;
                    pOutExpo->u4SensorUSec = u4ShutterOut;
                    pOutExpo->u4SensorGain = u4SensorGainOut;
                    pOutExpo->u4ISPGain = u4ISPGainOut;
                }
            }
        }
    }
    else
    {
        MS_U8 NumPoints;
        MS_FLOAT f4MaxTV;
        MS_FLOAT f4MinTV;
        MS_FLOAT f4MinSSV;
        MS_FLOAT f4MaxSSV;
        MS_FLOAT f4MinDSV;
        MS_FLOAT f4MaxDSV;
        MS_FLOAT f4MinAV;
        MS_FLOAT f4MaxAV;
        MS_FLOAT f4NewAV;
        MS_FLOAT f4AVDiff;
        MS_FLOAT f4TV;
        MS_FLOAT f4SSV;
        MS_FLOAT f4MinTotalDSV;
        MS_FLOAT f4MaxTotalDSV;
        MS_FLOAT f4DSV;
        AE_APEX_EXPO strInputExpo;

        NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
        f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
        f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;
        f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
        f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
        f4MinDSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
        f4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
        f4MinAV = handle->strApexLongExpoTbl.Points[0].f4AVxBASE;
        f4MaxAV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4AVxBASE;

        strInputExpo = *pOutExpoApex;
        f4NewAV = handle->pAE_FindClosestAV(handle, (MS_S32)strInputExpo.f4AVxBASE, 2, 0);
        f4AVDiff = f4NewAV - strInputExpo.f4AVxBASE;
        pOutExpoApex->f4AVxBASE = f4NewAV;

        f4TV = strInputExpo.f4TVxBASE - f4AVDiff;
        if (f4TV < f4MinTV)
        {
            f4AVDiff = f4TV - f4MinTV;
            pOutExpoApex->f4TVxBASE = f4MinTV;
        }
        else if (f4TV > f4MaxTV)
        {
            f4AVDiff = f4TV - f4MaxTV;
            pOutExpoApex->f4TVxBASE = f4MaxTV;
        }
        else
        {
            pOutExpoApex->f4TVxBASE = f4TV;
            f4AVDiff = 0;
        }

        f4SSV = strInputExpo.f4SSVxBASE - f4AVDiff;
        if (f4SSV < f4MinSSV)
        {
            f4AVDiff = f4SSV - f4MinSSV;
            pOutExpoApex->f4SSVxBASE = f4MinSSV;
        }
        else if (f4SSV > f4MaxSSV)
        {
            f4AVDiff = f4SSV - f4MaxSSV;
            pOutExpoApex->f4SSVxBASE = f4MaxSSV;
        }
        else
        {
            pOutExpoApex->f4SSVxBASE = f4SSV;
            f4AVDiff = 0;
        }

        f4DSV = f4AVDiff + strInputExpo.f4DSVxBASE;
        f4MinTotalDSV = f4MinDSV;
        f4MaxTotalDSV = f4MaxDSV + 0x4000;
        if (f4DSV < f4MinTotalDSV)
        {
            f4AVDiff = f4DSV - f4MinTotalDSV;
            pOutExpoApex->f4DSVxBASE = f4MinTotalDSV;
        }
        else if (f4DSV > f4MaxTotalDSV)
        {
            f4AVDiff = f4DSV - f4MaxTotalDSV;
            pOutExpoApex->f4DSVxBASE = f4MaxTotalDSV;
        }
        else
        {
            pOutExpoApex->f4DSVxBASE = f4DSV;
            f4AVDiff = 0;
        }

        pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
        if (f4AVDiff != 0)
        {
            CamOsPrintf("MAV:%8.2f, Max/Min TV:%8.2f,%8.2f, SSV:%8.2f,%8.2f, DSV:%8.2f,%8.2f, AV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n",
                        handle->strManualLongExp.f4AVxBASE, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV, f4MaxDSV, f4MinDSV, f4MaxAV, f4MinAV,
                        pOutExpoApex->f4AVxBASE, pOutExpoApex->f4TVxBASE, pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE,
                        pOutExpoApex->f4AVxBASE, pOutExpoApex->f4TVxBASE, pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
            CamOsPrintf("[%s] i4AVDiff:%8.2f\n", __FUNCTION__, f4AVDiff);
        }
    }

    pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] Band = %2d, (PredY/TargetY/CurY)x10 = %4u,%4u,%4u IntpBV = %10.2f, Delta = %8.2f, ResOut = %8.2f,%8.2f,%8.2f,%8.2f\n", __FUNCTION__, __LINE__,
                    handle->eFlicker, handle->u4PredYx10, handle->u4SceneTargetx10, handle->u4CurYx10[0][handle->uCurYSyncIdx],
                    pOutExpoApex->f4BVxBASE, f4Delta, f4AVOut, i4TVOut, i4SSVOut, i4DSVOut);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_CalApexAV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4MinAV;
    MS_FLOAT f4MaxAV;
    MS_FLOAT f4AVDiff;
    MS_FLOAT f4NewAV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SSV;
    MS_FLOAT f4MinTotalDSV;
    MS_FLOAT f4MaxTotalDSV;
    MS_FLOAT f4DSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MinAV = handle->strApexLongExpoTbl.Points[0].f4AVxBASE;
    f4MaxAV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4AVxBASE;

    if (handle->strManualLongExp.f4AVxBASE > f4MinAV)
        handle->strManualLongExp.f4AVxBASE = f4MinAV;
    else if (handle->strManualLongExp.f4AVxBASE < f4MaxAV)
        handle->strManualLongExp.f4AVxBASE = f4MaxAV;

    strInputExpo = *pOutExpo;
    f4AVDiff = handle->strManualLongExp.f4AVxBASE - strInputExpo.f4AVxBASE;
    f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE + f4AVDiff, 2, 0);
    f4AVDiff = f4NewAV - strInputExpo.f4AVxBASE;
    pOutExpo->f4AVxBASE = f4NewAV;

    f4TV = strInputExpo.f4TVxBASE - f4AVDiff;
    if (f4TV < f4MinTV)
    {
        f4AVDiff = f4TV - f4MinTV;
        pOutExpo->f4TVxBASE = f4MinTV;
    }
    else if (f4TV > f4MaxTV)
    {
        f4AVDiff = f4TV - f4MaxTV;
        pOutExpo->f4TVxBASE = f4MaxTV;
    }
    else
    {
        pOutExpo->f4TVxBASE = f4TV;
        f4AVDiff = 0;
    }

    f4SSV = strInputExpo.f4SSVxBASE - f4AVDiff;
    if (f4SSV < f4MinSSV)
    {
        f4AVDiff = f4SSV - f4MinSSV;
        pOutExpo->f4SSVxBASE = f4MinSSV;
    }
    else if (f4SSV > f4MaxSSV)
    {
        f4AVDiff = f4SSV - f4MaxSSV;
        pOutExpo->f4SSVxBASE = f4MaxSSV;
    }
    else
    {
        pOutExpo->f4SSVxBASE = f4SSV;
        f4AVDiff = 0;
    }

    f4DSV = f4AVDiff + strInputExpo.f4DSVxBASE;
    f4MinTotalDSV = f4MinDSV;
    f4MaxTotalDSV = f4MaxDSV + 0x4000;
    if (f4DSV < f4MinTotalDSV)
    {
        f4AVDiff = f4DSV - f4MinTotalDSV;
        pOutExpo->f4DSVxBASE = f4MinTotalDSV;
    }
    else if (f4DSV > f4MaxTotalDSV)
    {
        f4AVDiff = f4DSV - f4MaxTotalDSV;
        pOutExpo->f4DSVxBASE = f4MaxTotalDSV;
    }
    else
    {
        pOutExpo->f4DSVxBASE = f4DSV;
        f4AVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4AVDiff != 0)
    {
        CamOsPrintf("MAV:%8.2f, Max/Min TV:%8.2f,%8.2f, SSV:%8.2f,%8.2f, DSV:%8.2f,%8.2f, AV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n",
                    handle->strManualLongExp.f4AVxBASE, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV, f4MaxDSV, f4MinDSV, f4MaxAV, f4MinAV,
                    strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] f4AVDiff:%8.2f\n", __FUNCTION__, f4AVDiff);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_CalApexSV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4NewAV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SVDiff;
    MS_U8 mode;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MaxBV = handle->strApexLongExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4TV = pOutExpo->f4TVxBASE;

    if (handle->strManualLongExp.f4SSVxBASE > f4MaxSSV)
        handle->strManualLongExp.f4SSVxBASE = f4MaxSSV;
    else if (handle->strManualLongExp.f4SSVxBASE < f4MinSSV)
        handle->strManualLongExp.f4SSVxBASE = f4MinSSV;
    if (handle->strManualLongExp.f4DSVxBASE > f4MaxDSV)
        handle->strManualLongExp.f4DSVxBASE = f4MaxDSV;
    else if (handle->strManualLongExp.f4DSVxBASE < f4MinDSV)
        handle->strManualLongExp.f4DSVxBASE = f4MinDSV;

    strInputExpo = *pOutExpo;
    f4SVDiff = handle->strManualLongExp.f4SSVxBASE + handle->strManualLongExp.f4DSVxBASE - (strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE);

    if (handle->strManualLongExp.f4SSVxBASE > f4MaxSSV)
        pOutExpo->f4SSVxBASE = f4MaxSSV;
    else if (handle->strManualLongExp.f4SSVxBASE < f4MinSSV)
        pOutExpo->f4SSVxBASE = f4MinSSV;
    else
        pOutExpo->f4SSVxBASE = handle->strManualLongExp.f4SSVxBASE;
    if (handle->strManualLongExp.f4DSVxBASE > f4MaxDSV)
        pOutExpo->f4DSVxBASE = f4MaxDSV;
    else if (handle->strManualLongExp.f4DSVxBASE < f4MinDSV)
        pOutExpo->f4DSVxBASE = f4MinDSV;
    else
        pOutExpo->f4DSVxBASE = handle->strManualLongExp.f4DSVxBASE;

    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4SVDiff > f4MaxBV + f4MinSSV + f4MinDSV)
        f4SVDiff = f4MaxBV + f4MinSSV + f4MinDSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4SVDiff < f4MinBV + f4MaxSSV + f4MaxDSV)
        f4SVDiff = f4MinBV + f4MaxSSV + f4MaxDSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);

    if ((f4SVDiff + f4TV < f4MinTV) || (f4SVDiff + f4TV > f4MaxTV))
    {
        mode = (f4SVDiff >= 0) ? 1 : 0;
        f4NewAV = handle->pAE_FindClosestAV(handle, f4SVDiff + strInputExpo.f4AVxBASE, mode, 0);
        f4SVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4SVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }
    else
    {
        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE, 2, 0);
        f4SVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4SVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }

    f4TV = f4SVDiff + f4TV;
    if (f4TV < f4MinTV)
    {
        f4SVDiff = f4TV - f4MinTV;
        pOutExpo->f4TVxBASE = f4MinTV;
    }
    else if (f4TV > f4MaxTV)
    {
        f4SVDiff = f4TV - f4MaxTV;
        pOutExpo->f4TVxBASE = f4MaxTV;
    }
    else
    {
        pOutExpo->f4TVxBASE = f4TV;
        f4SVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4SVDiff != 0)
    {
        CamOsPrintf("MSV:%8.2f, SVDiff:%8.2f, Max/Min TV:%8.2f,%8.2f, SSV:%8.2f,%8.2f, DSV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f \n",
                    handle->strManualLongExp.f4SSVxBASE + handle->strManualLongExp.f4DSVxBASE, f4SVDiff, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV,
                    f4MaxDSV, f4MinDSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalRgbirTargetwithSmooth(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 DRV_CAM_AE_CalApexSVforHdrShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SVDiff;
    MS_U32 u4SensorGainOri;
    MS_U32 u4ISPGainOri;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    NumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);
    f4MaxTV = handle->strApexShortExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexShortExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexShortExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4TV = pOutExpoApex->f4TVxBASE;
    u4SensorGainOri = pOutExpo->u4SensorGain;
    u4ISPGainOri = pOutExpo->u4ISPGain;

    if (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER)
    {
        f4SVDiff = handle->strNextLongExpo.f4SSVxBASE + handle->strNextLongExpo.f4DSVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
        pOutExpoApex->f4SSVxBASE = handle->strNextLongExpo.f4SSVxBASE;
        pOutExpoApex->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
        pOutExpo->u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    }
    else
    {
        if (handle->strManualShortExp.f4SSVxBASE > f4MaxSSV)
            handle->strManualShortExp.f4SSVxBASE = f4MaxSSV;
        else if (handle->strManualShortExp.f4SSVxBASE < f4MinSSV)
            handle->strManualShortExp.f4SSVxBASE = f4MinSSV;
        f4SVDiff = handle->strManualShortExp.f4SSVxBASE + handle->strManualShortExp.f4DSVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
        pOutExpoApex->f4SSVxBASE = handle->strManualShortExp.f4SSVxBASE;
        if (handle->strNextLongExpo.f4DSVxBASE > f4MaxDSV)
            pOutExpoApex->f4DSVxBASE = f4MaxDSV;
        else if (handle->strNextLongExpo.f4DSVxBASE < f4MinDSV)
            pOutExpoApex->f4DSVxBASE = f4MinDSV;
        else
            pOutExpoApex->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
        pOutExpo->u4SensorGain = handle->strUserParam.strPlainShortExpo.u4SensorGain;
    }
    pOutExpo->u4ISPGain = handle->strPlainLongExpo.u4ISPGain;

    f4TV = f4SVDiff + f4TV;
    if (f4TV < f4MinTV)
    {
        pOutExpoApex->f4TVxBASE = f4MinTV;
        pOutExpo->u4SensorUSec = handle->strPlainShortExpoTbl.ExpoTbl[NumPoints - 1].u4USec;
    }
    else if (f4TV > f4MaxTV)
    {
        pOutExpoApex->f4TVxBASE = f4MaxTV;
        pOutExpo->u4SensorUSec = handle->strPlainShortExpoTbl.ExpoTbl[0].u4USec;
    }
    else
    {
        pOutExpoApex->f4TVxBASE = f4TV;
        nDividend = (MS_U64)u4SensorGainOri * pOutExpo->u4SensorUSec * u4ISPGainOri;
        nDivisor = (MS_U64)pOutExpo->u4SensorGain * pOutExpo->u4ISPGain;
        nDivisor = CAM_OS_MAX(nDivisor, 1024);
        pOutExpo->u4SensorUSec = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), handle->strPlainShortExpoTbl.ExpoTbl[0].u4USec);
    }

    pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
    return 0;
}

static MS_S32 _DRV_CAM_AE_CalApexTV(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MinSV;
    MS_FLOAT f4MaxSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4TVDiff;
    MS_FLOAT f4SV;
    MS_FLOAT f4AVDiff;
    MS_U8 mode;
    MS_FLOAT f4MinTotalSV;
    MS_FLOAT f4MaxTotalSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    f4MinSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE + handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE + handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MaxBV = handle->strApexLongExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;

    if (handle->strManualLongExp.f4TVxBASE > f4MaxTV)
        handle->strManualLongExp.f4TVxBASE = f4MaxTV;
    else if (handle->strManualLongExp.f4TVxBASE < f4MinTV)
        handle->strManualLongExp.f4TVxBASE = f4MinTV;

    f4MaxTotalSV = f4MaxBV + f4MinSV;
    f4MinTotalSV = f4MinBV + f4MaxSV;
    strInputExpo = *pOutExpo;
    f4SV = strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE;

    f4TVDiff = handle->strManualLongExp.f4TVxBASE - strInputExpo.f4TVxBASE;
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff > f4MaxTotalSV)
        f4TVDiff = f4MaxTotalSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff < f4MinTotalSV)
        f4TVDiff = f4MinTotalSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    pOutExpo->f4TVxBASE = strInputExpo.f4TVxBASE + f4TVDiff;

    if ((f4TVDiff + f4SV < f4MinSV) || (f4TVDiff + f4SV > f4MaxSV))
    {
        MS_FLOAT f4NewAV;

        mode = (f4TVDiff <= 0) ? 1 : 0;
        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE - f4TVDiff, mode, 0);
        f4AVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4TVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }
    else
    {
        MS_FLOAT f4NewAV;

        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE, 2, 0);
        f4AVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4TVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }

    if (f4AVDiff + f4SV < f4MinSV)
    {
        f4TVDiff = f4AVDiff + f4SV - f4MinSV;
        pOutExpo->f4DSVxBASE = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
        pOutExpo->f4SSVxBASE = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    }
    else if (f4AVDiff + f4SV > f4MaxSV)
    {
        pOutExpo->f4DSVxBASE = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
        pOutExpo->f4SSVxBASE = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
        f4TVDiff = f4AVDiff + f4SV - f4MaxSV;
    }
    else
    {
        MS_FLOAT f4MinSSV;
        MS_FLOAT f4MaxSSV;
        MS_FLOAT f4SSV;

        f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
        f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
        f4SSV = f4AVDiff + pOutExpo->f4SSVxBASE;
        if (f4SSV < f4MinSSV)
        {
            f4AVDiff = f4SSV - f4MinSSV;
            pOutExpo->f4SSVxBASE = f4MinSSV;
        }
        else if (f4SSV > f4MaxSSV)
        {
            f4AVDiff = f4SSV - f4MaxSSV;
            pOutExpo->f4SSVxBASE = f4MaxSSV;
        }
        else
        {
            pOutExpo->f4SSVxBASE = f4SSV;
            f4AVDiff = 0;
        }
        pOutExpo->f4DSVxBASE = f4AVDiff + pOutExpo->f4DSVxBASE;
        f4TVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4TVDiff != 0)
    {
        CamOsPrintf("[%s] MTV: %8.2f, Max/Min SV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n", __FUNCTION__,
                    handle->strManualLongExp.f4TVxBASE, f4MaxSV, f4MinSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, f4SV,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] TVDiff:%8.2f\n", __FUNCTION__, f4TVDiff);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalApexTVforHdrShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MinSV;
    MS_FLOAT f4MaxSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4TVDiff;
    MS_FLOAT f4SV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);
    f4MinSSV = handle->strApexShortExpoTbl.Points[0].f4SSVxBASE;
    f4MinDSV = handle->strApexShortExpoTbl.Points[0].f4DSVxBASE;
    f4MinSV = f4MinDSV + f4MinSSV;
    f4MaxBV = handle->strApexShortExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4MaxSSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MaxDSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MaxSV = f4MaxDSV + f4MaxSSV;
    f4MaxTV = handle->strApexShortExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4TVxBASE;

    if (handle->strManualShortExp.f4TVxBASE > f4MaxTV)
        handle->strManualShortExp.f4TVxBASE = f4MaxTV;
    else if (handle->strManualShortExp.f4TVxBASE < f4MinTV)
        handle->strManualShortExp.f4TVxBASE = f4MinTV;

    strInputExpo = *pOutExpo;
    f4SV = strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE;

    f4TVDiff = handle->strManualShortExp.f4TVxBASE - strInputExpo.f4TVxBASE;
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff > f4MaxBV + f4MinSV)
        f4TVDiff = f4MaxBV + f4MinSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff < f4MinBV + f4MaxSV)
        f4TVDiff = f4MinBV + f4MaxSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    pOutExpo->f4TVxBASE = strInputExpo.f4TVxBASE + f4TVDiff;

    if (f4TVDiff + f4SV < f4MinSV)
    {
        f4TVDiff = f4TVDiff + f4SV - f4MinSV;
        pOutExpo->f4SSVxBASE = handle->strApexShortExpoTbl.Points[0].f4SSVxBASE;
    }
    else if (f4TVDiff + f4SV > f4MaxSV)
    {
        f4TVDiff = f4TVDiff + f4SV - f4MaxSV;
        pOutExpo->f4SSVxBASE = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    }
    else if (strInputExpo.f4SSVxBASE + f4TVDiff < f4MinSSV)
    {
        pOutExpo->f4SSVxBASE = f4MinSSV;
        f4TVDiff = pOutExpo->f4SSVxBASE + f4TVDiff - f4MinSSV;
    }
    else if (strInputExpo.f4SSVxBASE + f4TVDiff > f4MaxSSV)
    {
        pOutExpo->f4SSVxBASE = f4MaxSSV;
        f4TVDiff = pOutExpo->f4SSVxBASE + f4TVDiff - f4MaxSSV;
    }
    else
    {
        pOutExpo->f4SSVxBASE = strInputExpo.f4SSVxBASE + f4TVDiff;
        f4TVDiff = 0;
    }

    if (handle->eHDRShareType == E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER)
    {
        if (handle->strNextLongExpo.f4SSVxBASE > f4MaxSSV)
            pOutExpo->f4SSVxBASE = f4MaxSSV;
        else if (handle->strNextLongExpo.f4SSVxBASE < f4MinSSV)
            pOutExpo->f4SSVxBASE = f4MinSSV;
        else
            pOutExpo->f4SSVxBASE = handle->strNextLongExpo.f4SSVxBASE;
        if (handle->strNextLongExpo.f4DSVxBASE > f4MaxDSV)
            pOutExpo->f4DSVxBASE = f4MaxDSV;
        else if (handle->strNextLongExpo.f4DSVxBASE < f4MinDSV)
            pOutExpo->f4DSVxBASE = f4MinDSV;
        else
            pOutExpo->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4TVDiff != 0)
    {
        CamOsPrintf("[%s]MTV: %8.2f, Max/Min SV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n", __FUNCTION__,
                    handle->strManualLongExp.f4TVxBASE, f4MaxSV, f4MinSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, f4SV,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] TVDiff:%8.2f\n", __FUNCTION__, f4TVDiff);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal)
{
    MS_FLOAT fSTIn = TV2USEC(pExpo->f4TVxBASE);
    MS_FLOAT fTGIn = SV2GAIN(pExpo->f4SSVxBASE + pExpo->f4DSVxBASE);
    MS_FLOAT fAGIn = SV2GAIN(pExpo->f4SSVxBASE);
    MS_FLOAT fDGIn = fTGIn * 1024 / fAGIn;
    MS_FLOAT fSTOut = fSTIn;
    MS_FLOAT fAGOut;
    MS_FLOAT fDGOut;
    MS_FLOAT fBGain = 1024;
    MS_U32 u4BSUnit = (handle->eFlicker == E_BANDING_60HZ) ? 8333 : 10000;
    MS_U32 u4STFactor;
    MS_U64 nRemainder = 0;

    handle->bUseDgain2CompBanding = (handle->eExpMode == E_AE_MODE_SV) ? E_MS_TRUE : E_MS_FALSE;

    if ((handle->eFlickerMode == E_AE_FLICKER_DISABLE) || (handle->eExpMode == E_AE_MODE_TV) || (handle->eExpMode == E_AE_MODE_M))
        return 0;

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d] Before - (DG,AG)=(%5.2f,%5.2f), (STIn,BSUnit)=(%5.2f,%5u), (STOut,BGain)=(%5.2f,%5.2f)\r\n", __FUNCTION__, __LINE__, fDGIn, fAGIn, fSTIn, u4BSUnit, fSTOut, fBGain);

    if (fSTIn < u4BSUnit)
    {
        if (handle->strPowerLine.strParam.bEnable == E_MS_TRUE)
        {
            if (handle->strPowerLine.strInfo.s2Direction == 0)
            {
                handle->strPowerLine.strInfo.s2Direction = (handle->strPowerLine.strInfo.u4PreShutter < fSTIn) ? -1 : 1;
                fSTOut = fSTIn;
            }
            else if ((handle->strPowerLine.strInfo.s2Direction == 1)
                     && (handle->u4CurYx10[0][handle->uCurYSyncIdx] < ((handle->u4EVTargetx10 * (handle->strPowerLine.strParam.u2Ratio + 128)) >> 7)))
            {
                handle->strPowerLine.strInfo.u2IsEffective = 1;
                fSTOut = u4BSUnit;
            }
            else
            {
                handle->strPowerLine.strInfo.s2Direction = -1;
                handle->strPowerLine.strInfo.u2IsEffective = 0;
                fSTOut = fSTIn;
            }
        }
        else
        {
            if (fSTIn * 10 > u4BSUnit)
            {
                handle->strPowerLine.strInfo.s2Direction = 0;
                handle->strPowerLine.strInfo.u2IsEffective = 0;
                fSTOut = fSTIn * 10 / u4BSUnit * u4BSUnit / 10;
                if (fSTOut < 1)
                    fSTOut = 1;
                fBGain = fSTIn * 1024 / fSTOut;
            }
            if (handle->bAutoFlickerFrequencyDetection != E_MS_FALSE)
                fSTOut = u4BSUnit;
        }

        if (handle->u2DbgLevel & 0x80)
            CamOsPrintf("[%s][%4d][%7u] PowerLineFlicker - Enable = %5s, Info : Dir = %d, Effective = %hhu, PreST/CurST/BSST = %5lu/%7.2f/%5lu\n", __FUNCTION__, __LINE__, handle->SyncFrameCnt,
                        (handle->strPowerLine.strParam.bEnable == E_MS_TRUE) ? "TRUE" : "FALSE", handle->strPowerLine.strInfo.s2Direction, handle->strPowerLine.strInfo.u2IsEffective,
                        (unsigned long)handle->strPowerLine.strInfo.u4PreShutter, fSTIn, (unsigned long)u4BSUnit);
    }
    else
    {
        u4STFactor = (MS_U32)fSTIn / u4BSUnit;
        if (handle->bAutoFlickerFrequencyDetection != E_MS_FALSE)
        {
            if (handle->eFlicker == E_BANDING_60HZ)
            {
                switch (u4STFactor)
                {
                    case 5:
                    case 11:
                        u4STFactor--;
                        break;
                    case 6:
                    case 12:
                        u4STFactor++;
                        break;
                    default:
                        break;
                }
            }
            else
            {
                switch (u4STFactor)
                {
                    case 5:
                    case 10:
                    case 15:
                        u4STFactor--;
                        break;
                    default:
                        break;
                }
            }
        }
        else
        {
            handle->strPowerLine.strInfo.s2Direction = 0;
            handle->strPowerLine.strInfo.u2IsEffective = 0;
        }
        fSTOut = CAM_OS_MAX(u4STFactor * u4BSUnit, 1);
        fBGain = fSTIn * 1024 / fSTOut;
    }
    handle->u4BandingGain = fBGain;
    if (handle->strPowerLine.strParam.bEnable == E_MS_TRUE)
        handle->strPowerLine.strInfo.u4PreShutter = fSTIn;

    if ((handle->bUseDgain2CompBanding == E_MS_FALSE) && (fAGIn * fBGain / 1024 < strExpoVal->u4HWSensorMaxGain))
    {
        fAGOut = fAGIn * fBGain / 1024;
        fDGOut = fDGIn;
    }
    else
    {
        fAGOut = fAGIn;
        fDGOut = fDGIn * fBGain / 1024;
    }

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d]  After - (DG,AG)=(%5.2f,%5.2f), (STIn,BSUnit)=(%5.2f,%5u), (STOut,BGain)=(%5.2f,%5.2f)\r\n", __FUNCTION__, __LINE__, fDGOut, fAGOut, fSTIn, u4BSUnit, fSTOut, fBGain);

    if (fAGOut * fDGOut > (MS_FLOAT)strExpoVal->u4HWSensorMaxGain * strExpoVal->u4HWISPMaxGain)
    {
        fAGOut = strExpoVal->u4HWSensorMaxGain;
        fDGOut = strExpoVal->u4HWISPMaxGain;
        if (handle->u2DbgLevel & 0x80)
            CamOsPrintf("[%27s] Banding limited to (AGain,DGain) = (%7u,%6u); Input (AGain,DGain) = (%7u,%6u)\n", __FUNCTION__,
                        strExpoVal->u4HWSensorMaxGain, strExpoVal->u4HWISPMaxGain, (MS_U32)fAGOut, (MS_U32)fDGOut);
    }
    else
    {
        if (fAGOut > strExpoVal->u4HWSensorMaxGain)
        {
            fDGOut = fAGOut * fDGOut / strExpoVal->u4HWSensorMaxGain;
            fAGOut = strExpoVal->u4HWSensorMaxGain;
        }
        if (fDGOut > strExpoVal->u4HWISPMaxGain)
        {
            fAGOut = fAGOut * fDGOut / strExpoVal->u4HWISPMaxGain;
            fDGOut = strExpoVal->u4HWISPMaxGain;
        }
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] Before : TV = TV = %8.2f, SSV = %8.2f, SDV = %8.2f, BV = %9.2f(%4f)\n", __FUNCTION__, __LINE__,
                    pExpo->f4TVxBASE, pExpo->f4SSVxBASE, pExpo->f4DSVxBASE, pExpo->f4BVxBASE,
                    pExpo->f4AVxBASE + pExpo->f4TVxBASE - (pExpo->f4SSVxBASE + pExpo->f4DSVxBASE) - pExpo->f4BVxBASE);
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%20s][%4d] Before : ST = %6u,  AG = %6u,  DG = %6u\n", __FUNCTION__, __LINE__, strExpoVal->u4SensorUSec, strExpoVal->u4SensorGain, strExpoVal->u4ISPGain);
    }

    strExpoVal->u4SensorUSec = fSTOut;
    strExpoVal->u4SensorGain = fAGOut;
    strExpoVal->u4ISPGain = fDGOut;
    if (handle->u2DbgLevel & 0x10)
    {
        handle->strPlainLongExpo.u8TargetTotalEnergy = CamOsMathDivU64((MS_U64)strExpoVal->u4SensorGain * strExpoVal->u4ISPGain * strExpoVal->u4SensorUSec,
                                                                       (MS_U64)strExpoVal->u2Fnx10 * strExpoVal->u2Fnx10, &nRemainder);
    }
    if (fSTOut != fSTIn)
        pExpo->f4TVxBASE = USEC2TVXBASE(fSTOut);
    pExpo->f4SSVxBASE = GAIN2SVXBASE(fAGOut);
    pExpo->f4DSVxBASE = GAIN2SVXBASE(fAGOut * fDGOut / 1024) - pExpo->f4SSVxBASE;
    pExpo->f4BVxBASE = pExpo->f4AVxBASE + pExpo->f4TVxBASE - (pExpo->f4SSVxBASE + pExpo->f4DSVxBASE);

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] After  : TV = %8.2f, SSV = %8.2f, SDV = %8.2f, BV = %9.2f(%4f)\n", __FUNCTION__, __LINE__,
                    pExpo->f4TVxBASE, pExpo->f4SSVxBASE, pExpo->f4DSVxBASE, pExpo->f4BVxBASE,
                    pExpo->f4AVxBASE + pExpo->f4TVxBASE - (pExpo->f4SSVxBASE + pExpo->f4DSVxBASE) - pExpo->f4BVxBASE);
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%20s][%4d] After  : ST = %6u,  AG = %6u,  DG = %6u\n", __FUNCTION__, __LINE__, strExpoVal->u4SensorUSec, strExpoVal->u4SensorGain, strExpoVal->u4ISPGain);
    }

    return 0;
}

static MS_CAM_BOOL _DRV_CAM_AE_FurtherLimitOnAperture(cam_ae_handle_t *handle)
{
    MS_U32 MaxAperture = handle->strPlainLongExpo.u2HWMaxAperture;
    MS_U32 MinAperture = handle->strPlainLongExpo.u2HWMinAperture;
    MS_U8 NumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if ((handle->strApexLongExpoTbl.Points[0].f4AVxBASE == (MS_FLOAT)FNX102AVXBASE(MinAperture))
        && (handle->strApexLongExpoTbl.Points[NumPoints - 1].f4AVxBASE == (MS_FLOAT)FNX102AVXBASE(MaxAperture)))
        return E_MS_FALSE;

    return E_MS_TRUE;
}

static MS_S32 _DRV_CAM_AE_FindClosestAV(cam_ae_handle_t *handle, MS_S32 i4AV, MS_U8 Mode, MS_U8 Nth)
{
    MS_U8 ThCnt = 0;
    MS_S8 i;
    MS_U8 NumPoints;
    MS_FLOAT DiffMin;
    MS_FLOAT f4AV = i4AV;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if (Mode == 1)
    {
        for (i = NumPoints - 1; i >= 0; i--)
        {
            if (handle->strApexLongExpoTbl.Points[i].f4AVxBASE >= f4AV)
            {
                ThCnt++;
                if (ThCnt >= Nth)
                    break;
            }
        }
    }
    else if (Mode == 2)
    {
        DiffMin = handle->strApexLongExpoTbl.Points[0].f4AVxBASE;
        for (i = 0; i < NumPoints; i++)
        {
            if (AE_FABS(handle->strApexLongExpoTbl.Points[i].f4AVxBASE - f4AV) < DiffMin)
            {
                DiffMin = AE_FABS(handle->strApexLongExpoTbl.Points[i].f4AVxBASE - f4AV);
                ThCnt = i;
            }
        }
        i = ThCnt;
    }
    else if (Mode == 0)
    {
        for (i = 0; i < NumPoints; i++)
        {
            if (handle->strApexLongExpoTbl.Points[i].f4AVxBASE <= f4AV)
            {
                ThCnt++;
                if (ThCnt >= Nth)
                    break;
            }
        }
    }
    else
    {
        i = 0;
    }

    if (i > NumPoints - 1)
        i = NumPoints - 1;
    else if (i < 0)
        i = 0;

    return (handle->strApexLongExpoTbl.Points[i].f4AVxBASE > (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMinAperture))
           ? (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMinAperture)
           : ((handle->strApexLongExpoTbl.Points[i].f4AVxBASE < (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMaxAperture))
              ? (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMaxAperture)
              : handle->strApexLongExpoTbl.Points[i].f4AVxBASE);
}

MS_S32 DRV_CAM_AE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_FLOAT fOutputISPGain;
    MS_FLOAT fOutputSensorGain;
    MS_FLOAT fOutputShutterUS;

    if (handle->eExpMode == E_AE_MODE_M)
        return 0;

    MS_FLOAT usec = TV2USEC(pCurExpo->f4TVxBASE);
    MS_FLOAT totalgain = SV2GAIN(pCurExpo->f4SSVxBASE + pCurExpo->f4DSVxBASE);
    MS_FLOAT again = SV2GAIN(pCurExpo->f4SSVxBASE);
    MS_FLOAT dgain = CAM_OS_MAX(totalgain * 1024 / CAM_OS_MAX(again, 1024), 1024);
    MS_FLOAT fTotalEnergy = usec * totalgain * 1024;

    MS_FLOAT fNewSensorGain = CAM_OS_MIN(CAM_OS_MAX(again, pExpoVal->u4MinSensorGain), pExpoVal->u4MaxSensorGain);
    MS_FLOAT fNewISPGain = CAM_OS_MIN(CAM_OS_MAX(dgain, pExpoVal->u4MinISPGain), pExpoVal->u4MaxISPGain);

    switch (handle->eExpMode)
    {
        case E_AE_MODE_A:
        case E_AE_MODE_AV:
            fOutputShutterUS = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fNewSensorGain * fNewISPGain), pExpoVal->u4MinShutter), pExpoVal->u4MaxShutter);
            fOutputSensorGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fNewISPGain * fOutputShutterUS), pExpoVal->u4MinSensorGain), pExpoVal->u4MaxSensorGain);
            fOutputISPGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fOutputShutterUS * fOutputSensorGain), pExpoVal->u4MinISPGain), pExpoVal->u4MaxISPGain);
            break;
        case E_AE_MODE_SV:
            fOutputShutterUS = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (again * dgain), pExpoVal->u4MinShutter), pExpoVal->u4MaxShutter);
            fOutputSensorGain = again;
            fOutputISPGain = dgain;
            break;
        case E_AE_MODE_TV:
            fOutputShutterUS = usec;
            fOutputSensorGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (usec * fNewISPGain), pExpoVal->u4MinSensorGain), pExpoVal->u4MaxSensorGain);
            fOutputISPGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (usec * fOutputSensorGain), pExpoVal->u4MinISPGain), pExpoVal->u4MaxISPGain);
            break;
        default:
            fOutputShutterUS = 0;
            fOutputSensorGain = 0;
            fOutputISPGain = 0;
            break;
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] Before : TV = %8.2f ,SSV = %8.2f, SDV = %8.2f \n", __FUNCTION__, __LINE__,
                    pCurExpo->f4TVxBASE, pCurExpo->f4SSVxBASE, pCurExpo->f4DSVxBASE);
    }

    if ((pExpoVal->u4MinSensorGain == (MS_U32)fOutputSensorGain) || (pExpoVal->u4MaxSensorGain == (MS_U32)fOutputSensorGain)
        || (pExpoVal->u4MinISPGain == (MS_U32)fOutputISPGain) || (pExpoVal->u4MaxISPGain == (MS_U32)fOutputISPGain)
        || (pExpoVal->u4MinShutter == (MS_U32)fOutputShutterUS) || (pExpoVal->u4MaxShutter == (MS_U32)fOutputShutterUS))
        pExpoVal->bLimited = E_MS_TRUE;
    else
        pExpoVal->bLimited = E_MS_FALSE;

    pCurExpo->f4TVxBASE = USEC2TVXBASE(fOutputShutterUS);
    pCurExpo->f4SSVxBASE = GAIN2SVXBASE(fOutputSensorGain);
    pCurExpo->f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(fOutputSensorGain * fOutputISPGain / 1024) - pCurExpo->f4SSVxBASE;
    pCurExpo->f4BVxBASE = pCurExpo->f4AVxBASE + pCurExpo->f4TVxBASE - (pCurExpo->f4SSVxBASE + pCurExpo->f4DSVxBASE);

    pExpoVal->u4SensorUSec = fOutputShutterUS;
    pExpoVal->u4SensorGain = fOutputSensorGain;
    pExpoVal->u4ISPGain = fOutputISPGain;

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] After  : TV = %8.2f ,SSV = %8.2f, SDV = %8.2f, BV = %10.2f \n", __FUNCTION__, __LINE__,
                    pCurExpo->f4TVxBASE, pCurExpo->f4SSVxBASE, pCurExpo->f4DSVxBASE, pCurExpo->f4BVxBASE);
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] Old : %6d/%6d/%6d, New : %6d/%6d/%6d, ISP min/max : %4d/%6d\n", __FUNCTION__, __LINE__,
                        (MS_S32)usec, (MS_S32)again, (MS_S32)dgain, (MS_S32)fOutputShutterUS, (MS_S32)fOutputSensorGain,
                        (MS_S32)fOutputISPGain, pExpoVal->u4MinISPGain, pExpoVal->u4MaxISPGain);
        }
    }

    return 0;
}

MS_S32 DRV_CAM_AE_ConvertNextExpoToExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_U16 u2FNx10;
    MS_U32 again, dgain, usec;
    MS_U64 totalgain;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    usec = TV2USEC(strCurExpo.f4TVxBASE);
    u2FNx10 = AVXBASE2FNX10(strCurExpo.f4AVxBASE);
    again = SV2GAIN(strCurExpo.f4SSVxBASE);
    totalgain = SV2GAIN(strCurExpo.f4SSVxBASE + strCurExpo.f4DSVxBASE);
    nDividend = totalgain << 10;
    nDivisor = CAM_OS_MAX(again, 1024);
    dgain = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 1024);

    pExpoVal->u4PrevSensorGain = pExpoVal->u4SensorGain;
    pExpoVal->u4SensorGain = again;
    pExpoVal->u4PrevISPGain = pExpoVal->u4ISPGain;
    pExpoVal->u4ISPGain = dgain;
    pExpoVal->u4PrevSensorUSec = pExpoVal->u4SensorUSec;
    pExpoVal->u2PrevFnx10 = pExpoVal->u2Fnx10;
    pExpoVal->u4SensorUSec = usec;
    pExpoVal->u2Fnx10 = u2FNx10;

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] APEX AV/TV/SSV/DSV: %6d/%6d/%6d/%6d, FNx10/Shutter/AGain/DGain:%4hu/%6u/%6u/%6u\n", __FUNCTION__, __LINE__,
                    (MS_U32)strCurExpo.f4AVxBASE, (MS_U32)strCurExpo.f4TVxBASE, (MS_U32)strCurExpo.f4SSVxBASE, (MS_U32)strCurExpo.f4DSVxBASE, u2FNx10, usec, again, dgain);
    }

    return 0;
}

static MS_S32 _DRV_CAM_AE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_U64 again, dgain, usec, totalgain, TmpUSec, TempTotalGain, StepNS, nsec;
    MS_U64 nRemainder = 0;

    StepNS = CAM_OS_MAX(pExpoVal->u4HWSensorShutterStepNS, 1);
    usec = pExpoVal->u4SensorUSec;
    totalgain = AE_U32MAX(CamOsMathDivU64((MS_U64)pExpoVal->u4SensorGain * pExpoVal->u4ISPGain, 1024, &nRemainder), 1024);
    again = pExpoVal->u4SensorGain;

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] Before - ST/TG/AG - TBL : APEX = (%5u/%6u/%6u) : (%5u/%6u/%6u)\n", __FUNCTION__, __LINE__,
                    pExpoVal->u4SensorUSec, (pExpoVal->u4ISPGain * pExpoVal->u4SensorGain) >> 10, pExpoVal->u4SensorGain,
                    (MS_U32)TV2USEC(strCurExpo->f4TVxBASE), (MS_U32)SV2GAIN(strCurExpo->f4SSVxBASE + strCurExpo->f4DSVxBASE),
                    (MS_U32)SV2GAIN(strCurExpo->f4SSVxBASE));
    }

    nsec = usec * 1000 / StepNS * StepNS;
    TmpUSec = CAM_OS_MAX((nsec + 999) / 1000, 1);
    nsec = CAM_OS_MAX(TmpUSec * 1000 / StepNS, 1) * StepNS;
    pExpoVal->u4ShutterStepGain = CamOsMathDivU64(usec * 1024000, nsec, &nRemainder);

    TempTotalGain = (totalgain * pExpoVal->u4ShutterStepGain) >> 10;
    pExpoVal->u4PrevTotalGain = pExpoVal->u4TotalGain;
    pExpoVal->u4TotalGain = TempTotalGain;

    if ((handle->eShutterCompGain == E_COMP_BY_SENSOR_GAIN) && (handle->eHDRShareType != E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER))
    {
        dgain = AE_U32MAX(CamOsMathDivU64(totalgain << 10, CAM_OS_MAX(again, 1024), &nRemainder), 1024);
        again = (TempTotalGain << 10) / CAM_OS_MAX(dgain, 1024);
    }
    else
    {
        dgain = (TempTotalGain << 10) / CAM_OS_MAX(again, 1024);
    }

    if ((handle->bAutoFlickerFrequencyDetection != E_MS_FALSE) || (again > pExpoVal->u4MaxSensorGain) || (again < pExpoVal->u4MinSensorGain))
    {
        again = (again < pExpoVal->u4MinSensorGain) ? pExpoVal->u4MinSensorGain : ((again > pExpoVal->u4MaxSensorGain) ? pExpoVal->u4MaxSensorGain : again);
        dgain = (TempTotalGain << 10) / CAM_OS_MAX(again, 1024);
    }

    if ((dgain > pExpoVal->u4HWISPMaxGain) || (dgain < 1024))
    {
        if (handle->u2DbgLevel & 0x1)
        {
            CamOsPrintf("[%20s][%4d] DG(> %4ux or < 1x):%6llu, AG:%6llu, StepNS:%6llu, TempST:%6llu, ST:%6llu, TempTG:%6llu, TG:%6llu, StepGain:%6u\n", __FUNCTION__, __LINE__,
                        pExpoVal->u4HWISPMaxGain >> 10, dgain, again, StepNS, usec, TmpUSec, totalgain, TempTotalGain, pExpoVal->u4ShutterStepGain);
        }
        dgain = (totalgain << 10) / CAM_OS_MAX(again, 1024);
        dgain = CAM_OS_MIN(CAM_OS_MAX(dgain, 1024), pExpoVal->u4HWISPMaxGain);
        TmpUSec = usec;
    }

    pExpoVal->u4SensorGain = again;
    pExpoVal->u4ISPGain = dgain;
    pExpoVal->u4SensorUSec = TmpUSec;
    pExpoVal->u4TotalGain = (dgain * again) >> 10;
    if (TmpUSec != usec)
        strCurExpo->f4TVxBASE = USEC2TVXBASE(pExpoVal->u4SensorUSec);
    strCurExpo->f4SSVxBASE = GAIN2SVXBASE(pExpoVal->u4SensorGain);
    strCurExpo->f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(pExpoVal->u4TotalGain) - strCurExpo->f4SSVxBASE;
    strCurExpo->f4BVxBASE = strCurExpo->f4AVxBASE + strCurExpo->f4TVxBASE - (strCurExpo->f4SSVxBASE + strCurExpo->f4DSVxBASE);

    if (handle->u2DbgLevel & 0x1)
        CamOsPrintf("[%20s][%4d] FNx10 = %3hu, Sensor Gain = %6llu, ISP Gain = %6llu, Sensor Shutter = %6llu\n\n", __FUNCTION__, __LINE__, pExpoVal->u2Fnx10, again, dgain, TmpUSec);

    return 0;
}

MS_S32 DRV_CAM_AE_CalNewDGainWithIR(cam_ae_handle_t *handle, MS_U32 dgain)
{
    return dgain;
}

static MS_U8 _DRV_CAM_AE_GetExpTblMaxIdx(cam_ae_handle_t *handle)
{
    MS_U32 u4NumPoints = handle->strApexLongExpoTbl.u2NumPoints;

    if ((handle->eScene != E_AE_SCENE_FIREWORKS) && (handle->eScene != E_AE_SCENE_NIGHT))
        u4NumPoints -= handle->u4NightSceneExtNum;

    return AE_CLAMP(u4NumPoints, 1, 16);
}

static MS_U8 _DRV_CAM_AE_GetExpTblMaxIdxShort(cam_ae_handle_t *handle)
{
    MS_U32 u4NumPoints = handle->strApexShortExpoTbl.u2NumPoints;

    if ((handle->eScene != E_AE_SCENE_FIREWORKS) && (handle->eScene != E_AE_SCENE_NIGHT))
        u4NumPoints -= handle->u4NightSceneExtNum;

    return AE_CLAMP(u4NumPoints, 1, 16);
}

static MS_CAM_BOOL AE_IsCurYInRange(cam_ae_handle_t *handle, MS_U16 u2Thd)
{
    MS_U32 u4Targetx10 = handle->u4EVTargetx10;
    MS_U32 u4Upper = CAM_OS_MIN(u4Targetx10 + u2Thd, 2550);
    MS_U16 u2Lower = (u4Targetx10 > u2Thd) ? CAM_OS_MAX(u4Targetx10 - u2Thd, 10) : 10;
    MS_U32 u4CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];

    if ((u4CurYx10 <= u4Upper) && (u4CurYx10 >= u2Lower))
        return E_MS_TRUE;

    return (handle->uBVStableCnt >= 30) ? E_MS_TRUE : E_MS_FALSE;
}

static MS_CAM_BOOL AE_IsConvergedFDEx(cam_ae_handle_t *handle)
{
    AE_FD_EX_VARIABLE *pVar = &handle->strFDEx.strVar;
    MS_U16 u2FDNum = handle->strFDExInfo.u2FDNum;
    MS_CAM_BOOL bConverged = E_MS_TRUE;
    MS_CAM_BOOL bFDStable;
    MS_U8 uTolerance;

    if ((pVar->bIsFDAETriggerFlag != E_MS_TRUE) || ((handle->SyncFrameCnt % handle->strFDEx.strParam.uFDCalCycleNum) != 0))
    {
        if (u2FDNum == 0)
            bConverged = pVar->bIsAEStableFlag;
        else if (pVar->bIsFDAEStableFlag == E_MS_FALSE)
            bConverged = (pVar->bIsReachFDMinMaxBoundary != E_MS_FALSE) ? E_MS_TRUE : E_MS_FALSE;
        pVar->bIsFDAETriggerFlag = E_MS_FALSE;
        return bConverged;
    }

    pVar->u4FDLumaDiffMin = 256;
    pVar->u4FDOfstDiffMin = 4096;
    if (pVar->bIsFDAEStableFlag == E_MS_TRUE)
    {
        pVar->u2FDStableDiffLumaThr = 6;
        uTolerance = pVar->uFDLumaToleranceOut;
    }
    else
    {
        pVar->u2FDStableDiffLumaThr = 3;
        uTolerance = pVar->uFDLumaTolerance;
    }
    bConverged = pVar->bIsFDAEStableFlag;
    pVar->uFDLumaTargetUpper = CAM_OS_MIN(pVar->uFDLumaTarget + uTolerance, 224);
    pVar->uFDLumaTargetLower = (pVar->uFDLumaTarget > uTolerance) ? CAM_OS_MAX(pVar->uFDLumaTarget - uTolerance, 4) : 4;
    bFDStable = ((pVar->u2FaceLuma <= pVar->uFDLumaTargetUpper) && (pVar->u2FaceLuma >= pVar->uFDLumaTargetLower)) ? E_MS_TRUE : E_MS_FALSE;
    pVar->bIsFDAEStableFlag = bFDStable;

    if (bConverged == E_MS_TRUE)
    {
        pVar->bIsAEStableFlag = AE_IsCurYInRange(handle, handle->u2ConvOutStableThd);
        pVar->bIsForceTriggerEffective = E_MS_FALSE;
    }
    else
    {
        pVar->bIsAEStableFlag = AE_IsCurYInRange(handle, handle->u2ConvIntoStableThd);
        pVar->bIsForceTriggerEffective = ((pVar->bIsAEStableFlag == E_MS_TRUE) && (bFDStable == E_MS_FALSE) && (pVar->u2StableFDNum == u2FDNum)) ? E_MS_TRUE : E_MS_FALSE;
    }

    pVar->bIsReachFDMinMaxBoundary = (pVar->u2FDMinMaxBoundaryCount >= pVar->u2FDMinMaxBoundaryCountThr) ? E_MS_TRUE : E_MS_FALSE;
    handle->strFDExInfo.bIsReachFDMinMaxBoundary = pVar->bIsReachFDMinMaxBoundary;
    bConverged = (u2FDNum == 0) ? pVar->bIsAEStableFlag : (bFDStable | pVar->bIsReachFDMinMaxBoundary);

    if ((bConverged == E_MS_TRUE)
        && ((pVar->bIsFaceEffective == E_MS_TRUE) || (pVar->bIsFastReTriggerEffective == E_MS_TRUE) || (pVar->bIsForceTriggerEffective == E_MS_TRUE)))
    {
        pVar->u2FDStableCount = 0;
        pVar->u2FDUnstableCount = 0;
        pVar->u2FDNumChangeCount = 0;
        pVar->u2AEStableCount = 0;
        pVar->bIsFaceEffective = E_MS_FALSE;
        pVar->bIsFastReTriggerEffective = E_MS_FALSE;
        if (pVar->bIsFastTriggerFlag == E_MS_TRUE)
        {
            pVar->bIsFastTriggerFlag = E_MS_FALSE;
            pVar->u2FDFastTriggerCount = 0;
            pVar->u2FDFastReTriggerCount = 0;
        }
    }

    if ((bFDStable | pVar->bIsReachFDMinMaxBoundary) == E_MS_FALSE)
    {
        if ((pVar->u4FDLumaDiffVal[pVar->uOfstIdx] < pVar->u2FDStableDiffLumaThr) || (pVar->u4FDOfstDiffVal[pVar->uOfstIdx] >= pVar->u2FDStableDiffOfstThr)
            || (pVar->u2StableFDNum != u2FDNum))
            pVar->bIsLockCurYFlag = ((u2FDNum != 0) || (pVar->u2StableFDNum != 0)) ? E_MS_TRUE : E_MS_FALSE;
        else
            pVar->bIsLockCurYFlag = E_MS_FALSE;
    }
    else if (u2FDNum == 0)
    {
        pVar->bIsLockCurYFlag = (pVar->u2StableFDNum != 0) ? E_MS_TRUE : E_MS_FALSE;
    }
    else
    {
        pVar->bIsLockCurYFlag = ((pVar->u2StableFDNum == u2FDNum) && (pVar->u4FDLumaDiffVal[pVar->uOfstIdx] > pVar->u2FDStableDiffLumaThr)) ? E_MS_FALSE : E_MS_TRUE;
    }

    if (handle->strFDEx.strParam.bEnDbgMsg != E_MS_FALSE)
        CamOsPrintf("[4-1  ] - FDNum (Cur, Stb) = (%2hu, %2hu), Idx (Luma, Ofst) = (%hhu, %hhu), AE (Stb, Thr) = (%2hu, %2hu), (Conv, FDStb, AEStb, Boundary) = (%hhu, %hhu, %hhu, %hhu), (Luma, Tar, Low, Upp) = (%3hu, %3hhu, %3hhu, %3hhu), (FD, FastTri, ForceTri) = (%hhu, %hhu, %hhu)\r\n", u2FDNum, pVar->u2StableFDNum,
                    pVar->uLumaIdx, pVar->uOfstIdx, pVar->u2AEStableCount, pVar->u2AEStableCountThr, bConverged, bFDStable, pVar->bIsAEStableFlag, pVar->bIsReachFDMinMaxBoundary,
                    pVar->u2FaceLuma, pVar->uFDLumaTarget, pVar->uFDLumaTargetLower, pVar->uFDLumaTargetUpper, pVar->bIsFaceEffective, pVar->bIsFastReTriggerEffective, pVar->bIsForceTriggerEffective);
    if (handle->strFDEx.strParam.bEnDbgMsg != E_MS_FALSE)
        CamOsPrintf("[4-2  ] - FDNum (Cur, Stb) = (%2hu, %2hu), (CurY, TarY) = (%4u, %4u), FD Conv Speed = %4hu (%hhu), luma diff = %3d (thr = %3hu)\r\n", u2FDNum,
                    pVar->u2StableFDNum, handle->u4CurYx10[0][handle->uCurYSyncIdx], CAM_OS_MIN(handle->u4EVTargetx10, 2550), handle->u2CnvgRatio, pVar->bIsLockCurYFlag,
                    pVar->u4FDLumaDiffVal[pVar->uOfstIdx], pVar->u2FDStableDiffLumaThr);

    pVar->bIsFDAETriggerFlag = E_MS_FALSE;

    return bConverged;
}

static MS_CAM_BOOL _DRV_CAM_AE_IsConverged(cam_ae_handle_t *handle)
{
    MI_ISP_AE_FDCorParam_t *pFace = &handle->strFDInfo.stFDCor[0];
    MS_CAM_BOOL bFDAEEnable = handle->strUserParam.strFDAEParam.bEnable;
    MS_CAM_BOOL bConverged;

    if ((handle->i4CurBV >= 0x20000) && (handle->u4LinearityDeltaEV <= 30))
    {
        if (handle->uBVStableCnt < 30)
            handle->uBVStableCnt++;
    }
    else
    {
        handle->uBVStableCnt = 0;
    }

    if (handle->strFDEx.strParam.bEnable == E_MS_TRUE)
        bConverged = AE_IsConvergedFDEx(handle);
    else
        bConverged = AE_IsCurYInRange(handle, (handle->bStable == E_MS_TRUE) ? handle->u2ConvOutStableThd : handle->u2ConvIntoStableThd);

    if ((handle->eHDRType == E_AE_HDR_TYPE_2FRAME) && (handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] != E_MS_FALSE))
        bConverged = E_MS_FALSE;
    if ((handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
        && ((handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] != E_MS_FALSE) || (handle->strHDRDynamicRatioInfo.IsHDRRatioChange[1] != E_MS_FALSE)))
        bConverged = E_MS_FALSE;

    if (handle->strPowerLine.strParam.bEnable != E_MS_FALSE)
        bConverged |= handle->strPowerLine.strInfo.u2IsEffective;

    if (handle->strFDVar.bEnvLock == E_MS_FALSE)
    {
        if ((bConverged != E_MS_FALSE) && (handle->strFDVar.bFaceConverge != E_MS_FALSE))
        {
            handle->strFDVar.u4CurrYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
            handle->strFDVar.bEnvLock = E_MS_TRUE;
            handle->bFDAEConverge = E_MS_TRUE;
            handle->u16FaceStableRatio = (pFace->u16MaxY != pFace->u16MinY) ? ((pFace->u16MaxX - pFace->u16MinX) * 100) / (pFace->u16MaxY - pFace->u16MinY) : 0;
        }
        else
        {
            handle->strFDVar.u4CurrYx10 = 0x10000;
        }
    }

    if ((bFDAEEnable == E_MS_TRUE) && (handle->strFDInfo.u2FDNum != 0))
        bConverged = (handle->bFDAEConverge == E_MS_TRUE) ? E_MS_TRUE : E_MS_FALSE;

    if ((bConverged != E_MS_FALSE) && (handle->bOneShotCur == E_MS_TRUE) && (handle->bOneShotCtrl == E_MS_FALSE))
        handle->bOneShotPrev = E_MS_FALSE;

    return bConverged;
}

static MS_CAM_BOOL _DRV_CAM_AE_IsReachBoundary(cam_ae_handle_t *handle)
{
    AE_APEX_EXPO strMinBV;
    AE_APEX_EXPO strMaxBV;
    MS_FLOAT f4PrevAV, f4PrevTV, f4PrevSV;
    MS_FLOAT f4CurAV, f4CurTV, f4CurSV;
    MS_FLOAT f4MaxTV, f4MaxSV;
    MS_FLOAT f4MinTV, f4MinSV;
    MS_FLOAT f4DSVDiff;
    MS_FLOAT f4Tolerance;
    MS_CAM_BOOL bPrevCurEqual;

    strMinBV = handle->strApexLongExpoTbl.Points[handle->pAE_GetExpTblMaxIdx(handle) - 1];
    strMaxBV = handle->strApexLongExpoTbl.Points[0];

    f4PrevAV = handle->strApexPreExpo.f4AVxBASE;
    f4PrevTV = handle->strApexPreExpo.f4TVxBASE;
    f4PrevSV = handle->strApexPreExpo.f4SSVxBASE + handle->strApexPreExpo.f4DSVxBASE;
    f4CurAV = handle->strApexCurExpo.f4AVxBASE;
    f4CurTV = handle->strApexCurExpo.f4TVxBASE;
    f4CurSV = handle->strApexCurExpo.f4SSVxBASE + handle->strApexCurExpo.f4DSVxBASE;
    bPrevCurEqual = ((f4PrevAV == f4CurAV) && (f4PrevTV == f4CurTV) && (f4PrevSV == f4CurSV)) ? E_MS_TRUE : E_MS_FALSE;
    if (bPrevCurEqual == E_MS_FALSE)
        return E_MS_FALSE;

    f4MaxTV = strMaxBV.f4TVxBASE;
    f4MaxSV = strMaxBV.f4SSVxBASE + strMaxBV.f4DSVxBASE;
    f4MinTV = strMinBV.f4TVxBASE;
    f4MinSV = strMinBV.f4SSVxBASE + strMinBV.f4DSVxBASE;

    f4DSVDiff = (MS_FLOAT)GAIN2SVXBASE(handle->strPlainLongExpo.u4TotalGain) - (MS_FLOAT)GAIN2SVXBASE(handle->strPlainLongExpo.u4SensorGain);

    if ((handle->strCalLongExpo.Upper == 0) && (handle->strCalLongExpo.Lower == 0))
        f4Tolerance = AE_FABS((f4CurSV - f4MaxSV) + (f4CurTV - f4MaxTV)) + f4DSVDiff;
    else if ((handle->strCalLongExpo.Lower == handle->pAE_GetExpTblMaxIdx(handle) - 1) && (handle->strCalLongExpo.Upper == handle->pAE_GetExpTblMaxIdx(handle) - 1))
        f4Tolerance = AE_FABS((f4MinSV - f4CurSV) + (f4MinTV - f4CurTV)) + f4DSVDiff;
    else if (handle->strCalLongExpo.Lower == handle->strCalLongExpo.Upper)
        f4Tolerance = 0;
    else if (f4CurTV > f4MaxTV)
        f4Tolerance = f4CurTV - f4MaxTV;
    else if (f4CurTV < f4MinTV)
        f4Tolerance = f4MinTV - f4CurTV;
    else
    {
        f4Tolerance = 46.125f;
        if (handle->strCalLongExpo.Upper == 0)
            f4Tolerance += f4DSVDiff;
        if (handle->strCalLongExpo.Lower == handle->pAE_GetExpTblMaxIdx(handle) - 1)
            f4Tolerance += f4DSVDiff;
    }

    if ((AE_FABS(handle->strApexCurExpo.f4BVxBASE - strMinBV.f4BVxBASE) <= f4Tolerance) || (AE_FABS(handle->strApexCurExpo.f4BVxBASE - strMaxBV.f4BVxBASE) <= f4Tolerance))
        return E_MS_TRUE;

    return E_MS_FALSE;
}

static MS_CAM_BOOL _DRV_CAM_AE_IsStable(cam_ae_handle_t *handle)
{
    handle->bReachBoundary = _DRV_CAM_AE_IsReachBoundary(handle);
    if (handle->pAE_isConverged(handle) || handle->bReachBoundary)
        return E_MS_TRUE;

    return E_MS_FALSE;
}

static MS_S32 _DRV_CAM_AE_CheckLinearity(cam_ae_handle_t *handle, AE_APEX_EXPO strPreExpo, AE_APEX_EXPO strCurExpo, MS_U32 u4PreYx10, MS_U32 u4CurYx10)
{
    MS_FLOAT f4PreBV = strPreExpo.f4AVxBASE + strPreExpo.f4TVxBASE - (strPreExpo.f4SSVxBASE + strPreExpo.f4DSVxBASE);
    MS_FLOAT f4CurBV = strCurExpo.f4AVxBASE + strCurExpo.f4TVxBASE - (strCurExpo.f4SSVxBASE + strCurExpo.f4DSVxBASE);
    MS_FLOAT f4DeltaEV = f4PreBV - f4CurBV;
    MS_FLOAT f4YDeltaEV = (MS_FLOAT)(log2(CAM_OS_MAX(u4CurYx10, 1)) * 16384) - (MS_FLOAT)(log2(CAM_OS_MAX(u4PreYx10, 1)) * 16384);
    MS_U32 u4DeltaDiff = AE_FABS(f4YDeltaEV - f4DeltaEV);

    if ((u4DeltaDiff != 0) && handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] %5u, Non-linear(PreBV/CurBV):%8.2f,%8.2f, (PreY/PredY/CurY)/(SmoothEV/DeltaEV/YDeltaEV):(%4u,%4u,%4u),(%6d,%8.2f,%8.2f)\n", __FUNCTION__, __LINE__,
                    u4DeltaDiff, f4PreBV, f4CurBV, u4PreYx10, handle->u4PredYx10, u4CurYx10, handle->i4SmoothDeltaEV, f4DeltaEV, f4YDeltaEV);
    }

    return u4DeltaDiff;
}

static MS_CAM_BOOL _DRV_CAM_AE_CheckTimeBuffer(cam_ae_handle_t *handle)
{
    MS_CAM_BOOL rc;
    MS_U32 u4DiffThd, u4CountThd;

    if (handle->u4CurYx10[0][handle->uCurYSyncIdx] < handle->strAETimeBuffer.u4StableY)
    {
        u4DiffThd = handle->strAETimeBuffer.u4DarkYDiffThd;
        u4CountThd = handle->strAETimeBuffer.u4UnStableDarkCountThd;
    }
    else
    {
        u4DiffThd = handle->strAETimeBuffer.u4BrightYDiffThd;
        u4CountThd = handle->strAETimeBuffer.u4UnStableBrightCountThd;
    }

    if ((handle->bForceReCal != E_MS_TRUE) && (handle->strAETimeBuffer.bEnable != E_MS_FALSE)
        && (abs(handle->u4CurYx10[0][handle->uCurYSyncIdx] - handle->strAETimeBuffer.u4StableY) < u4DiffThd))
    {
        rc = (handle->strAETimeBuffer.u4UnStableCount > u4CountThd) ? E_MS_TRUE : E_MS_FALSE;
    }
    else
    {
        handle->strAETimeBuffer.u4UnStableCount = CAM_OS_MAX(handle->strAETimeBuffer.u4UnStableDarkCountThd, handle->strAETimeBuffer.u4UnStableBrightCountThd) + 1;
        rc = E_MS_TRUE;
    }

    return rc;
}

MS_S32 DRV_CAM_AE_SetNthWin(cam_ae_handle_t *handle, MS_S32 idx, AE_WIN win)
{
    MS_U16 i2Width, i2Height, i2Left, i2Right, i2Upper, i2Down;
    MS_S32 u4W, u4H;
    MS_S32 i4Pos;
    MS_U32 u4BlkX = (handle->bUseAWBStatis == E_MS_FALSE) ? handle->AeInputParameter->AvgBlkX : handle->strAWBStatis.nBlkX;
    MS_U32 u4BlkY = (handle->bUseAWBStatis == E_MS_FALSE) ? handle->AeInputParameter->AvgBlkY : handle->strAWBStatis.nBlkY;

    win.u4RatioX = (win.u4RatioX < 4) ? 4 : win.u4RatioX;
    win.u4RatioY = (win.u4RatioY < 4) ? 4 : win.u4RatioY;
    i2Width = (u4BlkX * ((win.u4RatioX > 1024) ? 1024 : win.u4RatioX) + 512) >> 10;
    i2Height = (u4BlkY * ((win.u4RatioY > 1024) ? 1024 : win.u4RatioY) + 512) >> 10;
    i2Width = (i2Width > u4BlkX) ? u4BlkX : ((i2Width < win.u2NumX) ? win.u2NumX : i2Width);
    i2Height = (i2Height > u4BlkY) ? u4BlkY : ((i2Height < win.u2NumY) ? win.u2NumY : i2Height);
    i2Left = ((win.i4CenterOffsetX + ((u4BlkX - i2Width) >> 1)) > u4BlkX) ? u4BlkX : (win.i4CenterOffsetX + ((u4BlkX - i2Width) >> 1));
    i2Right = ((i2Left + i2Width) > u4BlkX) ? u4BlkX : (i2Left + i2Width);
    i4Pos = win.i4CenterOffsetY * (MS_S16)u4BlkY / 90 + (MS_S16)((u4BlkY - i2Height) >> 1);
    i2Upper = ((MS_U32)i4Pos > u4BlkY) ? u4BlkY : ((i4Pos < 0) ? 0 : i4Pos);
    i2Down = ((i2Upper + i2Height) > u4BlkY) ? u4BlkY : (i2Upper + i2Height);

    handle->strAEStat.strWins[idx].StartX = i2Left;
    handle->strAEStat.strWins[idx].StartY = i2Upper;
    handle->strAEStat.strWins[idx].EndX = i2Right;
    handle->strAEStat.strWins[idx].EndY = i2Down;
    handle->strAEStat.strWins[idx].NumX = (win.u2NumX > 128) ? 128 : ((win.u2NumX < 1) ? 1 : win.u2NumX);
    handle->strAEStat.strWins[idx].NumY = (win.u2NumY > 90) ? 90 : ((win.u2NumY < 1) ? 1 : win.u2NumY);

    win.u2NumX = CAM_OS_MAX(win.u2NumX, 1);
    win.u2NumY = CAM_OS_MAX(win.u2NumY, 1);

    for (u4W = 0; u4W < handle->strAEStat.strWins[idx].NumX; u4W++)
    {
        handle->strAEStat.strWins[idx].StepX[u4W] = ((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumX >> 1)) / win.u2NumX) > handle->strAEStat.strWins[idx].EndX) ? handle->strAEStat.strWins[idx].EndX :
            (((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumX >> 1)) / win.u2NumX) < handle->strAEStat.strWins[idx].StartX) ? handle->strAEStat.strWins[idx].StartX : (handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumX >> 1)) / win.u2NumX));
    }
    handle->strAEStat.strWins[idx].StepX[handle->strAEStat.strWins[idx].NumX] = handle->strAEStat.strWins[idx].EndX;

    for (u4H = 0; u4H < handle->strAEStat.strWins[idx].NumY; u4H++)
    {
        handle->strAEStat.strWins[idx].StepY[u4H] = ((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY) > handle->strAEStat.strWins[idx].EndY) ? handle->strAEStat.strWins[idx].EndY :
            (((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY) < handle->strAEStat.strWins[idx].StartY) ? handle->strAEStat.strWins[idx].StartY : (handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY));
    }
    handle->strAEStat.strWins[idx].StepY[handle->strAEStat.strWins[idx].NumY] = handle->strAEStat.strWins[idx].EndY;

    return 0;
}

MS_S32 DRV_CAM_AE_SetEVComp(cam_ae_handle_t *handle, MS_S32 i4EV, MS_U32 u4Grad)
{
    handle->strUserParam.i4EVComp = i4EV;
    u4Grad = (u4Grad < 1) ? 1 : u4Grad;
    u4Grad = (u4Grad > 20) ? 20 : u4Grad;
    handle->strUserParam.u4EVCompGrad = u4Grad;
    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->strFDVar.bFaceConverge = E_MS_FALSE;
    handle->strFDVar.bEnvLock = E_MS_FALSE;
    handle->bFDAEConverge = E_MS_FALSE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetEVComp(cam_ae_handle_t *handle, MS_S32 *i4EV, MS_U32 *u4Grad)
{
    *i4EV = handle->strUserParam.i4EVComp;
    *u4Grad = handle->strUserParam.u4EVCompGrad;

    return 0;
}

MS_S32 DRV_CAM_AE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode:%d\n", __FUNCTION__, mode);

    handle->strUserParam.eExpMode = mode;
    handle->strUserParam.bExpModeIsChanged = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode:%d\n", __FUNCTION__, handle->eExpMode);

    *mode = handle->strUserParam.eExpMode;

    return 0;
}

MS_S32 DRV_CAM_AE_SetManualExpo(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainLongExpo.u4HWSensorMinGain) && (u4SensorGain <= handle->strPlainLongExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainLongExpo.u4HWSensorMinUS) &&
        (u4US <= handle->strPlainLongExpo.u4HWSensorMaxUS))
    {
        MS_U64 u4TotalGain;
        MS_U64 nRemainder = 0;

        handle->strUserParam.strPlainLongExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainLongExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainLongExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainLongExpo.u4USec = u4US;

        handle->strUserParam.strApexLongExpo.f4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexLongExpo.f4TVxBASE = USEC2TVXBASE(u4US);
        u4TotalGain = CamOsMathDivU64((MS_U64)u4ISPGain * u4SensorGain + 512, 1024, &nRemainder);
        handle->strUserParam.strApexLongExpo.f4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexLongExpo.f4DSVxBASE = GAIN2SVXBASE(u4TotalGain) - handle->strUserParam.strApexLongExpo.f4SSVxBASE;
        handle->strUserParam.bExpManualIsChanged = E_MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Gain/Shutter Min-Max: %u/%u, %u/%u, FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                    handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                    u2FNx10, u4SensorGain, u4ISPGain, u4US);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_GetManualExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strUserParam.strPlainLongExpo.u2FNx10;
    *u4ISPGain = handle->strUserParam.strPlainLongExpo.u4ISPGain;
    *u4SensorGain = handle->strUserParam.strPlainLongExpo.u4SensorGain;
    *u4US = handle->strUserParam.strPlainLongExpo.u4USec;

    return 0;
}

MS_S32 DRV_CAM_AE_SetManualExpoShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainShortExpo.u4HWSensorMinGain) && (u4SensorGain <= handle->strPlainShortExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainShortExpo.u4HWSensorMinUS) &&
        (u4US <= handle->strPlainShortExpo.u4HWSensorMaxUS))
    {
        MS_U64 u4TotalGain;
        MS_U64 nRemainder = 0;

        handle->strUserParam.strPlainShortExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainShortExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainShortExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainShortExpo.u4USec = u4US;

        handle->strUserParam.strApexShortExpo.f4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexShortExpo.f4TVxBASE = USEC2TVXBASE(u4US);
        u4TotalGain = CamOsMathDivU64((MS_U64)u4ISPGain * u4SensorGain + 512, 1024, &nRemainder);
        handle->strUserParam.strApexShortExpo.f4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexShortExpo.f4DSVxBASE = GAIN2SVXBASE(u4TotalGain) - handle->strUserParam.strApexShortExpo.f4SSVxBASE;
        handle->strUserParam.bExpManualIsChanged = E_MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Short exposure Gain/Shutter Min-Max: %u/%u, %u/%u, SG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                    handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
                    u4SensorGain, u4US);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_GetManualExpoShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strUserParam.strPlainShortExpo.u2FNx10;
    *u4ISPGain = handle->strUserParam.strPlainShortExpo.u4ISPGain;
    *u4SensorGain = handle->strUserParam.strPlainShortExpo.u4SensorGain;
    *u4US = handle->strUserParam.strPlainShortExpo.u4USec;

    return 0;
}

MS_S32 DRV_CAM_AE_Pause(cam_ae_handle_t *handle)
{
    handle->state = E_AE_SM_PAUSE;

    return 0;
}

MS_S32 DRV_CAM_AE_Resume(cam_ae_handle_t *handle)
{
    if (handle->state == E_AE_SM_STOP)
        handle->state = E_AE_SM_START;
    else if (handle->state == E_AE_SM_PAUSE)
        handle->state = E_AE_SM_RESUME;

    return 0;
}

MS_S32 DRV_CAM_AE_GetSmState(cam_ae_handle_t *handle)
{
    return handle->state;
}

MS_S32 DRV_CAM_AE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(&handle->strTargetLut, target, sizeof(INTP_LUT));
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Num:%hu, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
                    handle->strTargetLut.i4Y[0], handle->strTargetLut.i4Y[handle->strTargetLut.u2NumOfPoints - 1]);

    return 0;
}

MS_S32 DRV_CAM_AE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(target, &handle->strTargetLut, sizeof(INTP_LUT));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Num:%hu, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
                    handle->strTargetLut.i4Y[0], handle->strTargetLut.i4Y[handle->strTargetLut.u2NumOfPoints - 1]);

    return 0;
}

MS_S32 DRV_CAM_AE_SetConvergeThd(cam_ae_handle_t *handle, MS_U32 Inthd, MS_U32 Outthd)
{
    Inthd = (Inthd < 1) ? 1 : Inthd;
    Inthd = (Inthd > 255) ? 255 : Inthd;
    Outthd = (Outthd < 1) ? 1 : Outthd;
    Outthd = (Outthd > 255) ? 255 : Outthd;

    handle->strUserParam.u2ConvIntoStableThd = Inthd;
    handle->strUserParam.u2ConvOutStableThd = Outthd;
    handle->strUserParam.bIsChanged = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] ae conv In/Out thd: %u,%u\n", __FUNCTION__, Inthd, Outthd);

    return 0;
}

MS_S32 DRV_CAM_AE_GetConvergeThd(cam_ae_handle_t *handle, MS_U32 *Inthd, MS_U32 *Outthd)
{
    *Inthd = handle->u2ConvIntoStableThd;
    *Outthd = handle->u2ConvOutStableThd;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] In/Out: %u/%u\n", __FUNCTION__, *Inthd, *Outthd);

    return 0;
}

MS_S32 DRV_CAM_AE_SetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    INTP_LUT strConvRatio;

    memset(&strConvRatio, 0, sizeof(INTP_LUT));

    memcpy(strConvRatio.i4Y, speed_Y, sizeof(MS_U32) * 4);
    memcpy(strConvRatio.i4X, speed_X, sizeof(MS_U32) * 4);

    if ((strConvRatio.i4Y[0] == 0) || (strConvRatio.i4Y[3] == 0) || (strConvRatio.i4X[3] == 0))
    {
        CamOsPrintf("[%s] Ratio should no be zero!!\n", __FUNCTION__);
        return -1;
    }

    if ((strConvRatio.i4Y[0] > 1024) || (strConvRatio.i4Y[1] > 1024) || (strConvRatio.i4Y[2] > 1024) ||
        (strConvRatio.i4Y[3] > 1024))
    {
        CamOsPrintf("[%s] Ratio should <= 1024!!\n", __FUNCTION__);
        return -1;
    }

    strConvRatio.u2NumOfPoints = 4;
    memcpy(&handle->strUserParam.strConvRatio, &strConvRatio, sizeof(INTP_LUT));
    handle->strUserParam.bIsChanged = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] X:%u/%u/%u/%u, Y:%u/%u/%u/%u\n", __FUNCTION__, speed_X[0], speed_X[1], speed_X[2], speed_X[3],
                    speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3]);

    return 0;
}

MS_S32 DRV_CAM_AE_SetConvergeSpeedEx(cam_ae_handle_t *handle, MS_CAM_BOOL bEnable, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    AE_CONVSPEEDEX_PARAM *pParam = &handle->strUserParam.strConvSpeedExParam;
    MS_U8 i;

    for (i = 0; i < 16; i++)
    {
        if ((MS_S32)speed_Y[i] > 1024)
        {
            CamOsPrintf("[%s] Ratio should <= 1024!!\n", __FUNCTION__);
            return -1;
        }
    }

    pParam->strConvRatio.u2NumOfPoints = 16;
    memcpy(pParam->strConvRatio.i4X, speed_X, sizeof(pParam->strConvRatio.i4X));
    memcpy(pParam->strConvRatio.i4Y, speed_Y, sizeof(pParam->strConvRatio.i4Y));
    pParam->bEnable = bEnable;
    handle->strUserParam.bIsChanged = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable:%d X:%u/%u/%u/%u/%u/%u/%u/%u%u/%u/%u/%u/%u/%u/%u/%u, Y:%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u\n", __FUNCTION__, bEnable,
                    speed_X[0], speed_X[1], speed_X[2], speed_X[3], speed_X[4], speed_X[5], speed_X[6], speed_X[7],
                    speed_X[8], speed_X[9], speed_X[10], speed_X[11], speed_X[12], speed_X[13], speed_X[14], speed_X[15],
                    speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3], speed_Y[4], speed_Y[5], speed_Y[6], speed_Y[7],
                    speed_Y[8], speed_Y[9], speed_Y[10], speed_Y[11], speed_Y[12], speed_Y[13], speed_Y[14], speed_Y[15]);

    return 0;
}

MS_S32 DRV_CAM_AE_GetConvergeSpeedEx(cam_ae_handle_t *handle, MS_CAM_BOOL *pEnable, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    AE_CONVSPEEDEX_PARAM *pParam = &handle->strUserParam.strConvSpeedExParam;

    *pEnable = pParam->bEnable;
    memcpy(speed_X, pParam->strConvRatio.i4X, sizeof(pParam->strConvRatio.i4X));
    memcpy(speed_Y, pParam->strConvRatio.i4Y, sizeof(pParam->strConvRatio.i4Y));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable:%d X:%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u, Y:%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u\n", __FUNCTION__, *pEnable,
                    speed_X[0], speed_X[1], speed_X[2], speed_X[3], speed_X[4], speed_X[5], speed_X[6], speed_X[7],
                    speed_X[8], speed_X[9], speed_X[10], speed_X[11], speed_X[12], speed_X[13], speed_X[14], speed_X[15],
                    speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3], speed_Y[4], speed_Y[5], speed_Y[6], speed_Y[7],
                    speed_Y[8], speed_Y[9], speed_Y[10], speed_Y[11], speed_Y[12], speed_Y[13], speed_Y[14], speed_Y[15]);

    return 0;
}

MS_S32 DRV_CAM_AE_GetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    memcpy(speed_X, handle->strUserParam.strConvRatio.i4X, sizeof(MS_U32) * 4);
    memcpy(speed_Y, handle->strUserParam.strConvRatio.i4Y, sizeof(MS_U32) * 4);

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] \n", __FUNCTION__);

    return 0;
}

MS_S32 DRV_CAM_AE_SetMinMaxShutterUs(cam_ae_handle_t *handle, MS_U32 u4MinShutterUS, MS_U32 u4MaxShutterUS)
{
    handle->strPlainLongExpo.u4MinShutter = u4MinShutterUS;
    handle->strPlainLongExpo.u4MaxShutter = u4MaxShutterUS;
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min/Max:%u,%u\n", __FUNCTION__, u4MinShutterUS, u4MaxShutterUS);

    return 0;
}

MS_S32 DRV_CAM_AE_GetMinMaxShutterUs(cam_ae_handle_t *handle, MS_U32 *u4MinShutterUS, MS_U32 *u4MaxShutterUS)
{
    *u4MinShutterUS = handle->strPlainLongExpo.u4MinShutter;
    *u4MaxShutterUS = handle->strPlainLongExpo.u4MaxShutter;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min/Max:%u,%u\n", __FUNCTION__, *u4MinShutterUS, *u4MaxShutterUS);

    return 0;
}

MS_S32 DRV_CAM_AE_SetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 u2MinAperture, MS_U16 u2MaxAperture)
{
    MS_U32 u4NumPoints;

    if (u2MinAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 10, u2MinAperture);
        u2MinAperture = 10;
    }
    else if (u2MinAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 220, u2MinAperture);
        u2MinAperture = 220;
    }

    if (u2MaxAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 10, u2MaxAperture);
        u2MaxAperture = 10;
    }
    else if (u2MaxAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 220, u2MaxAperture);
        u2MaxAperture = 220;
    }

    u4NumPoints = _DRV_CAM_AE_GetExpTblMaxIdx(handle);
    u2MinAperture = (u2MinAperture > AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE) :
                    ((u2MinAperture < AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE) : u2MinAperture);
    u2MaxAperture = (u2MaxAperture > AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE) :
                    ((u2MaxAperture < AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE) : u2MaxAperture);

    handle->strPlainLongExpo.u2HWMinAperture = u2MinAperture;
    handle->strPlainLongExpo.u2HWMaxAperture = u2MaxAperture;
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Aperture Min/Max : %hu / %hu\n", __FUNCTION__, u2MinAperture, u2MaxAperture);

    return 0;
}

MS_S32 DRV_CAM_AE_GetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 *u2MinAperture, MS_U16 *u2MaxAperture)
{
    *u2MinAperture = handle->strPlainLongExpo.u2HWMinAperture;
    *u2MaxAperture = handle->strPlainLongExpo.u2HWMaxAperture;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Aperture Min/Max : %hu / %hu\n", __FUNCTION__, *u2MinAperture, *u2MaxAperture);

    return 0;
}

MS_S32 DRV_CAM_AE_SetMaxGains(cam_ae_handle_t *handle, MS_U32 u4MaxISPGain, MS_U32 u4MaxSensorGain)
{
    if (u4MaxISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MaxISPGain);
        u4MaxISPGain = 1024;
    }

    if (u4MaxSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MaxSensorGain);
        u4MaxSensorGain = 1024;
    }

    if (u4MaxISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MaxISPGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWISPMaxGain);
        u4MaxISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
    }

    if (u4MaxSensorGain > handle->strPlainLongExpo.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MaxSensorGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMaxGain);
        u4MaxSensorGain = handle->strPlainLongExpo.u4HWSensorMaxGain;
    }

    handle->strPlainLongExpo.u4MaxISPGain = u4MaxISPGain;
    handle->strPlainLongExpo.u4MaxSensorGain = u4MaxSensorGain;
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, u4MaxISPGain, u4MaxSensorGain);

    return 0;
}

MS_S32 DRV_CAM_AE_GetMaxGains(cam_ae_handle_t *handle, MS_U32 *u4MaxISPGain, MS_U32 *u4MaxSensorGain)
{
    *u4MaxISPGain = handle->strPlainLongExpo.u4MaxISPGain;
    *u4MaxSensorGain = handle->strPlainLongExpo.u4MaxSensorGain;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, *u4MaxISPGain, *u4MaxSensorGain);

    return 0;
}

MS_S32 DRV_CAM_AE_SetMinGains(cam_ae_handle_t *handle, MS_U32 u4MinISPGain, MS_U32 u4MinSensorGain)
{
    if (u4MinISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MinISPGain);
        u4MinISPGain = 1024;
    }

    if (u4MinSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MinSensorGain);
        u4MinSensorGain = 1024;
    }

    if (u4MinISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MinISPGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWISPMaxGain);
        u4MinISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
    }

    if (u4MinSensorGain > handle->strPlainLongExpo.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MinSensorGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMaxGain);
        u4MinSensorGain = handle->strPlainLongExpo.u4HWSensorMaxGain;
    }

    handle->strPlainLongExpo.u4MinISPGain = u4MinISPGain;
    handle->strPlainLongExpo.u4MinSensorGain = u4MinSensorGain;
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, u4MinISPGain, u4MinSensorGain);

    return 0;
}

MS_S32 DRV_CAM_AE_GetMinGains(cam_ae_handle_t *handle, MS_U32 *u4MinISPGain, MS_U32 *u4MinSensorGain)
{
    *u4MinISPGain = handle->strPlainLongExpo.u4MinISPGain;
    *u4MinSensorGain = handle->strPlainLongExpo.u4MinSensorGain;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min ISP/Sensor : %u / %u\n", __FUNCTION__, *u4MinISPGain, *u4MinSensorGain);

    return 0;
}

MS_S32 DRV_CAM_AE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl, MS_CAM_BOOL bForceReCal)
{
    MS_U32 u4MaxISPGain = 0;
    MS_U32 u4MinISPGain = 0x40000;
    MS_U32 u4MaxSensorGain = 0;
    MS_U32 u4MinSensorGain = 0x40000;
    MS_U32 u4MaxUSec = 0;
    MS_U32 u4MinUSec = 1000000;
    MS_U32 u4TmpISPGain;
    MS_U16 u2MaxAperture = 220;
    MS_U16 u2MinAperture = 10;
    MS_CAM_BOOL bValidTbl;
    MS_S32 i;
    MS_U64 nRemainder = 0;

    if ((pPlainLongExpoTbl == NULL) || (pPlainLongExpoTbl->u2NumPoints == 0) || (pPlainLongExpoTbl->u2NumPoints > AE_ARRAY_NUM(pPlainLongExpoTbl->ExpoTbl)))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl!!\n", __FUNCTION__);
        return -1;
    }

    for (i = 0; i < pPlainLongExpoTbl->u2NumPoints; i++)
    {
        if (pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] ---------------  PlainLongExpoTbl->ExpoTbl[%2d].u4SensorGain = %u(0)!!\n", __FUNCTION__, i, pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainLongExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = CamOsMathDivU64((MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain << 10, pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain, &nRemainder);
        u4TmpISPGain = CAM_OS_MIN(u4TmpISPGain, 0x7fffffff);

        if (u4MaxUSec < pPlainLongExpoTbl->ExpoTbl[i].u4USec)
            u4MaxUSec = pPlainLongExpoTbl->ExpoTbl[i].u4USec;

        if (u4MinUSec >= pPlainLongExpoTbl->ExpoTbl[i].u4USec)
            u4MinUSec = pPlainLongExpoTbl->ExpoTbl[i].u4USec;

        if (u2MaxAperture >= pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MaxAperture = pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u2MinAperture < pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MinAperture = pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u4MaxISPGain < u4TmpISPGain)
            u4MaxISPGain = u4TmpISPGain;

        if (u4MinISPGain >= u4TmpISPGain)
            u4MinISPGain = u4TmpISPGain;

        if (u4MaxISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
        {
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6u > %6u \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainLongExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainLongExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain * pPlainLongExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                        (MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if (bForceReCal && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6u/%6u/%6u/%12llu\n", __FUNCTION__, i,
                        pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10, pPlainLongExpoTbl->ExpoTbl[i].u4USec, pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain, pPlainLongExpoTbl->TotalE[i]);
    }

    pPlainLongExpoTbl->u4MinISPGain = u4MinISPGain;
    pPlainLongExpoTbl->u4MinSensorGain = u4MinSensorGain;
    pPlainLongExpoTbl->u4MinUSec = u4MinUSec;
    pPlainLongExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainLongExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainLongExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainLongExpo.u4HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainLongExpo.u4HWSensorMaxGain) &&
                (handle->strPlainLongExpo.u4HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainLongExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainLongExpo.u4MinISPGain = u4MinISPGain;
        handle->strPlainLongExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainLongExpo.u4MinSensorGain = u4MinSensorGain;
        handle->strPlainLongExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainLongExpo.u4MinShutter = u4MinUSec;
        handle->strPlainLongExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainLongExpo.u2HWMinAperture = u2MinAperture;
        handle->strPlainLongExpo.u2HWMaxAperture = u2MaxAperture;

        if (bForceReCal && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %u,%u, Min/Max AGain: %u,%u, Min/Max DGain: %u,%u \n", __FUNCTION__,
                        handle->strPlainLongExpo.u2HWMinAperture, handle->strPlainLongExpo.u2HWMaxAperture,
                        handle->strPlainLongExpo.u4MinShutter, handle->strPlainLongExpo.u4MaxShutter,
                        handle->strPlainLongExpo.u4MinSensorGain, handle->strPlainLongExpo.u4MaxSensorGain,
                        handle->strPlainLongExpo.u4MinISPGain, handle->strPlainLongExpo.u4MaxISPGain);

        CamOsMemcpy(&handle->strPlainLongExpoTbl, pPlainLongExpoTbl, sizeof(AE_EXPO_TBL));
        CamOsMemcpy(&handle->strUserParam.strPlainLongExpoTbl, pPlainLongExpoTbl, sizeof(AE_EXPO_TBL));

        DRV_CAM_AE_ConversionExpoTbl(&handle->strApexLongExpoTbl, pPlainLongExpoTbl);

        handle->bForceReCal |= bForceReCal;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%u/%u/%u/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);

    return -1;
}

MS_S32 DRV_CAM_AE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl, MS_CAM_BOOL bForceReCal)
{
    MS_U32 u4MaxISPGain = 0;
    MS_U32 u4MinISPGain = 0x40000;
    MS_U32 u4MaxSensorGain = 0;
    MS_U32 u4MinSensorGain = 0x40000;
    MS_U32 u4MaxUSec = 0;
    MS_U32 u4MinUSec = 1000000;
    MS_U32 u4TmpISPGain;
    MS_U16 u2MaxAperture = 220;
    MS_U16 u2MinAperture = 10;
    MS_CAM_BOOL bValidTbl;
    MS_S32 i;
    MS_U64 nRemainder = 0;

    if ((pPlainShortExpoTbl == NULL) || (pPlainShortExpoTbl->u2NumPoints == 0) || (pPlainShortExpoTbl->u2NumPoints > AE_ARRAY_NUM(pPlainShortExpoTbl->ExpoTbl)))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl !!\n", __FUNCTION__);
        return -1;
    }

    for (i = 0; i < pPlainShortExpoTbl->u2NumPoints; i++)
    {
        if (pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] --------------- PlainShortExpoTbl->ExpoTbl[%2d].u4SensorGain = %u(0)!!\n", __FUNCTION__, i, pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainShortExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = CamOsMathDivU64((MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain << 10, pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain, &nRemainder);
        u4TmpISPGain = CAM_OS_MIN(u4TmpISPGain, 0x7fffffff);

        if (u4MaxUSec < pPlainShortExpoTbl->ExpoTbl[i].u4USec)
            u4MaxUSec = pPlainShortExpoTbl->ExpoTbl[i].u4USec;

        if (u4MinUSec >= pPlainShortExpoTbl->ExpoTbl[i].u4USec)
            u4MinUSec = pPlainShortExpoTbl->ExpoTbl[i].u4USec;

        if (u2MaxAperture >= pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MaxAperture = pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u2MinAperture < pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MinAperture = pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u4MaxISPGain < u4TmpISPGain)
            u4MaxISPGain = u4TmpISPGain;

        if (u4MinISPGain >= u4TmpISPGain)
            u4MinISPGain = u4TmpISPGain;

        if (u4MaxISPGain > handle->strPlainShortExpo.u4HWISPMaxGain)
        {
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6u > %6u \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainShortExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainShortExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainShortExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain * pPlainShortExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                        (MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if (bForceReCal && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6u/%6u/%6u/%12llu\n", __FUNCTION__, i,
                        pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10, pPlainShortExpoTbl->ExpoTbl[i].u4USec, pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain, pPlainShortExpoTbl->TotalE[i]);
    }

    pPlainShortExpoTbl->u4MinISPGain = u4MinISPGain;
    pPlainShortExpoTbl->u4MinSensorGain = u4MinSensorGain;
    pPlainShortExpoTbl->u4MinUSec = u4MinUSec;
    pPlainShortExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainShortExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainShortExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainShortExpo.u4HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainShortExpo.u4HWSensorMaxGain) &&
                (handle->strPlainShortExpo.u4HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainShortExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainShortExpo.u4MinISPGain = u4MinISPGain;
        handle->strPlainShortExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainShortExpo.u4MinSensorGain = u4MinSensorGain;
        handle->strPlainShortExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainShortExpo.u4MinShutter = u4MinUSec;
        handle->strPlainShortExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainShortExpo.u2HWMinAperture = u2MinAperture;
        handle->strPlainShortExpo.u2HWMaxAperture = u2MaxAperture;

        if (bForceReCal && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %u,%u, Min/Max AGain: %u,%u, Min/Max DGain: %u,%u \n", __FUNCTION__,
                        handle->strPlainShortExpo.u2HWMinAperture, handle->strPlainShortExpo.u2HWMaxAperture,
                        handle->strPlainShortExpo.u4MinShutter, handle->strPlainShortExpo.u4MaxShutter,
                        handle->strPlainShortExpo.u4MinSensorGain, handle->strPlainShortExpo.u4MaxSensorGain,
                        handle->strPlainShortExpo.u4MinISPGain, handle->strPlainShortExpo.u4MaxISPGain);

        CamOsMemcpy(&handle->strPlainShortExpoTbl, pPlainShortExpoTbl, sizeof(AE_EXPO_TBL));
        CamOsMemcpy(&handle->strUserParam.strPlainShortExpoTbl, pPlainShortExpoTbl, sizeof(AE_EXPO_TBL));

        DRV_CAM_AE_ConversionExpoTbl(&handle->strApexShortExpoTbl, pPlainShortExpoTbl);

        handle->bForceReCal |= bForceReCal;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%u/%u/%u/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
                u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);

    return -1;
}

MS_S32 DRV_CAM_AE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl)
{
    if (pPlainLongExpoTbl != NULL)
        memcpy(pPlainLongExpoTbl, &handle->strUserParam.strPlainLongExpoTbl, sizeof(AE_EXPO_TBL));

    return 0;
}

MS_S32 DRV_CAM_AE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl)
{
    if (pPlainShortExpoTbl != NULL)
        memcpy(pPlainShortExpoTbl, &handle->strUserParam.strPlainShortExpoTbl, sizeof(AE_EXPO_TBL));

    return 0;
}

MS_S32 DRV_CAM_AE_SetAeWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght)
{
    handle->strUserParam.eWinWght = (wght > E_AE_SPOT) ? E_AE_SPOT : wght;
    handle->strUserParam.bIsChanged = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Type : %7s\n", __FUNCTION__,
                    (wght == E_AE_AVERAGE) ? "AVERAGE" : ((wght == E_AE_CENTER_WGHT) ? "CENTER" : ((wght == E_AE_SPOT) ? "SPOT" : "UNKNOW")));

    return 0;
}

MS_S32 DRV_CAM_AE_GetAeWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght)
{
    *wght = handle->strUserParam.eWinWght;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Type : %7s\n", __FUNCTION__,
                    (*wght == E_AE_AVERAGE) ? "AVERAGE" : ((*wght == E_AE_CENTER_WGHT) ? "CENTER" : ((*wght == E_AE_SPOT) ? "SPOT" : "UNKNOW")));

    return 0;
}

MS_S32 DRV_CAM_AE_SetAeWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl)
{
    memcpy(handle->strUserParam.uWghts[E_AE_AVERAGE], pAverageWghtTbl, sizeof(handle->strUserParam.uWghts[E_AE_AVERAGE]));
    memcpy(handle->strUserParam.uWghts[E_AE_CENTER_WGHT], pCenterWghtTbl, sizeof(handle->strUserParam.uWghts[E_AE_CENTER_WGHT]));
    memcpy(handle->strUserParam.uWghts[E_AE_SPOT], pSpotWghtTbl, sizeof(handle->strUserParam.uWghts[E_AE_SPOT]));

    handle->strUserParam.bIsChanged = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetAeWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl)
{
    if (pAverageWghtTbl != NULL)
        memcpy(pAverageWghtTbl, handle->uWghts[E_AE_AVERAGE], sizeof(handle->uWghts[E_AE_AVERAGE]));

    if (pCenterWghtTbl != NULL)
        memcpy(pCenterWghtTbl, handle->uWghts[E_AE_CENTER_WGHT], sizeof(handle->uWghts[E_AE_CENTER_WGHT]));

    if (pSpotWghtTbl != NULL)
        memcpy(pSpotWghtTbl, handle->uWghts[E_AE_SPOT], sizeof(handle->uWghts[E_AE_SPOT]));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] \n", __FUNCTION__);

    return 0;
}

MS_S32 DRV_CAM_AE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode)
{
    return 0;
}

MS_S32 DRV_CAM_AE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_SetFlickerModeEx(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
{
    handle->strUserParam.strFlickerEx.bEnable = (strParam->bEnable > E_MS_TRUE) ? E_MS_TRUE : strParam->bEnable;
    handle->strUserParam.strFlickerEx.enOpType = (strParam->enOpType > E_OP_TYP_MANUAL) ? E_OP_TYP_MANUAL : strParam->enOpType;
    handle->strUserParam.strFlickerEx.uAmpSensitivity = (strParam->uAmpSensitivity < 1) ? 1 : strParam->uAmpSensitivity;
    handle->strUserParam.strFlickerEx.uAmpSensitivity = (handle->strUserParam.strFlickerEx.uAmpSensitivity > 100) ? 100 : handle->strUserParam.strFlickerEx.uAmpSensitivity;
    handle->strUserParam.strFlickerEx.uScoreThd = (strParam->uScoreThd < 1) ? 1 : strParam->uScoreThd;
    handle->strUserParam.strFlickerEx.uScoreThd = (handle->strUserParam.strFlickerEx.uScoreThd > 100) ? 100 : handle->strUserParam.strFlickerEx.uScoreThd;
    handle->strUserParam.strFlickerEx.uRefreshCycles = (strParam->uRefreshCycles < 1) ? 1 : strParam->uRefreshCycles;
    handle->strUserParam.strFlickerEx.uRefreshCycles = (handle->strUserParam.strFlickerEx.uRefreshCycles > 10) ? 10 : handle->strUserParam.strFlickerEx.uRefreshCycles;
    handle->strUserParam.strFlickerEx.uValidTimesThd = (strParam->uValidTimesThd < 1) ? 1 : strParam->uValidTimesThd;
    handle->strUserParam.strFlickerEx.uValidTimesThd = (handle->strUserParam.strFlickerEx.uValidTimesThd > 10) ? 10 : handle->strUserParam.strFlickerEx.uValidTimesThd;
    handle->strUserParam.strFlickerEx.eFlickerType = (strParam->eFlickerType > E_AE_FLICKER_DETECT_50HZ) ? E_AE_FLICKER_DETECT_50HZ : strParam->eFlickerType;
    handle->strUserParam.bIsChanged = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Auto = %5s, OpType = %6s, AmpSensitivity = %3hhu, ScoreThd = %3hhu, RefreshCycles = %4hhu, ValidTimes = %3hhu, Flicker Mode = %s\n", __FUNCTION__,
                    (strParam->bEnable != E_MS_FALSE) ? "TRUE" : "FALSE", (strParam->enOpType == E_OP_TYP_AUTO) ? "AUTO" : "MANUAL",
                    strParam->uAmpSensitivity, strParam->uScoreThd, strParam->uRefreshCycles, strParam->uValidTimesThd,
                    (strParam->eFlickerType == E_AE_FLICKER_DETECT_50HZ) ? "50HZ" : "60HZ");

    return 0;
}

MS_S32 DRV_CAM_AE_GetFlickerModeEx(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
{
    strParam->bEnable = handle->strUserParam.strFlickerEx.bEnable;
    strParam->enOpType = handle->strUserParam.strFlickerEx.enOpType;
    strParam->uAmpSensitivity = handle->strUserParam.strFlickerEx.uAmpSensitivity;
    strParam->uScoreThd = handle->strUserParam.strFlickerEx.uScoreThd;
    strParam->uRefreshCycles = handle->strUserParam.strFlickerEx.uRefreshCycles;
    strParam->uValidTimesThd = handle->strUserParam.strFlickerEx.uValidTimesThd;
    strParam->eFlickerType = handle->strUserParam.strFlickerEx.eFlickerType;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Auto = %5s, OpType = %6s, AmpSensitivity = %3hhu, ScoreThd = %3hhu, RefreshCycles = %4hhu, ValidTimes = %3hhu, Flicker Mode = %s\n", __FUNCTION__,
                    (strParam->bEnable == E_MS_FALSE) ? "FALSE" : "TRUE", (strParam->enOpType == E_OP_TYP_AUTO) ? "AUTO" : "MANUAL",
                    strParam->uAmpSensitivity, strParam->uScoreThd, strParam->uRefreshCycles, strParam->uValidTimesThd,
                    (strParam->eFlickerType == E_AE_FLICKER_DETECT_50HZ) ? "50HZ" : "60HZ");

    return 0;
}

MS_S32 DRV_CAM_AE_SetAeStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_GetAeStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_SetAeStrategyEx(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam)
{
    MS_U8 i;
    MS_U16 Max = 0;

    handle->strUserParam.strStrategyExParam.bEnable = strParam->bEnable;
    handle->strUserParam.strStrategyExParam.eMode = strParam->eMode;
    handle->strUserParam.strStrategyExParam.ePriority = strParam->ePriority;

    handle->strUserParam.strStrategyExParam.strBTThdY.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strBTThdY.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strBTThdY.i4Y, strParam->u4BT_ThdY, sizeof(strParam->u4BT_ThdY));

    handle->strUserParam.strStrategyExParam.strBTPercentx10.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strBTPercentx10.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strBTPercentx10.i4Y, strParam->u4BT_Percentx10, sizeof(strParam->u4BT_Percentx10));

    handle->strUserParam.strStrategyExParam.strBTTargetx10.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strBTTargetx10.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strBTTargetx10.i4Y, strParam->u4BT_TargetYx10, sizeof(strParam->u4BT_TargetYx10));

    handle->strUserParam.strStrategyExParam.strLowerBound.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strLowerBound.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strLowerBound.i4Y, strParam->u4BT_MaxOffsetDown, sizeof(strParam->u4BT_MaxOffsetDown));

    handle->strUserParam.strStrategyExParam.strDTThdY.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strDTThdY.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strDTThdY.i4Y, strParam->u4DT_ThdY, sizeof(strParam->u4DT_ThdY));

    handle->strUserParam.strStrategyExParam.strDTPercentx10.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strDTPercentx10.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strDTPercentx10.i4Y, strParam->u4DT_Percentx10, sizeof(strParam->u4DT_Percentx10));

    handle->strUserParam.strStrategyExParam.strDTTargetx10.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strDTTargetx10.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strDTTargetx10.i4Y, strParam->u4DT_TargetYx10, sizeof(strParam->u4DT_TargetYx10));

    handle->strUserParam.strStrategyExParam.strUpperBound.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strUpperBound.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strUpperBound.i4Y, strParam->u4DT_MaxOffsetUp, sizeof(strParam->u4DT_MaxOffsetUp));

    for (i = 0; i < strParam->u2BT_NodeNum; i++)
    {
        if (strParam->u4BT_MaxOffsetDown[i] > Max)
            Max = strParam->u4BT_MaxOffsetDown[i];
    }
    handle->strStrategyEx.u2MaxOffsetDown = Max;
    Max = 0;
    for (i = 0; i < strParam->u2DT_NodeNum; i++)
    {
        if (strParam->u4DT_MaxOffsetUp[i] > Max)
            Max = strParam->u4DT_MaxOffsetUp[i];
    }
    handle->strStrategyEx.u2MaxOffsetUp = Max;

    handle->strUserParam.bIsChanged = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_SetAeStrategyExAdv(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam)
{
    handle->strUserParam.strStrategyExParam.u2WeightRatio1 = strParam->u2WeightRatio1;
    handle->strUserParam.strStrategyExParam.u2WeightRatio2 = strParam->u2WeightRatio2;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight1 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, strParam->u2WeightRatio1, handle->strUserParam.strStrategyExParam.u2WeightRatio1);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight2 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, strParam->u2WeightRatio2, handle->strUserParam.strStrategyExParam.u2WeightRatio2);

    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetAeStrategyEx(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam)
{
    strParam->bEnable = handle->strUserParam.strStrategyExParam.bEnable;
    strParam->ePriority = handle->strUserParam.strStrategyExParam.ePriority;
    strParam->eMode = handle->strUserParam.strStrategyExParam.eMode;

    strParam->u2BT_NodeNum = handle->strUserParam.strStrategyExParam.strBTThdY.u2NumOfPoints;
    memcpy(strParam->u4BT_NodeBV, handle->strUserParam.strStrategyExParam.strBTThdY.i4X, sizeof(handle->strUserParam.strStrategyExParam.strBTThdY.i4X));
    memcpy(strParam->u4BT_ThdY, handle->strUserParam.strStrategyExParam.strBTThdY.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strBTThdY.i4Y));
    memcpy(strParam->u4BT_Percentx10, handle->strUserParam.strStrategyExParam.strBTPercentx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strBTPercentx10.i4Y));
    memcpy(strParam->u4BT_TargetYx10, handle->strUserParam.strStrategyExParam.strBTTargetx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strBTTargetx10.i4Y));
    memcpy(strParam->u4BT_MaxOffsetDown, handle->strUserParam.strStrategyExParam.strLowerBound.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strLowerBound.i4Y));

    strParam->u2DT_NodeNum = handle->strUserParam.strStrategyExParam.strDTThdY.u2NumOfPoints;
    memcpy(strParam->u4DT_NodeBV, handle->strUserParam.strStrategyExParam.strDTThdY.i4X, sizeof(handle->strUserParam.strStrategyExParam.strDTThdY.i4X));
    memcpy(strParam->u4DT_ThdY, handle->strUserParam.strStrategyExParam.strDTThdY.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strDTThdY.i4Y));
    memcpy(strParam->u4DT_Percentx10, handle->strUserParam.strStrategyExParam.strDTPercentx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strDTPercentx10.i4Y));
    memcpy(strParam->u4DT_TargetYx10, handle->strUserParam.strStrategyExParam.strDTTargetx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strDTTargetx10.i4Y));
    memcpy(strParam->u4DT_MaxOffsetUp, handle->strUserParam.strStrategyExParam.strUpperBound.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strUpperBound.i4Y));

    return 0;
}

MS_S32 DRV_CAM_AE_GetAeStrategyExAdv(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam)
{
    strParam->u2WeightRatio1 = handle->strUserParam.strStrategyExParam.u2WeightRatio1;
    strParam->u2WeightRatio2 = handle->strUserParam.strStrategyExParam.u2WeightRatio2;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight1 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, handle->strUserParam.strStrategyExParam.u2WeightRatio1, strParam->u2WeightRatio1);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight2 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, handle->strUserParam.strStrategyExParam.u2WeightRatio2, strParam->u2WeightRatio2);

    return 0;
}

MS_S32 DRV_CAM_AE_SetRgbirAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_GetRgbirAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr)
{
    MS_U8 i;

    handle->strAeHdrLut.u2NumOfPoints = AeHdr->AeHdrRatio.u2NumOfPoints;
    for (i = 0; i < 16; i++)
    {
        handle->strAeHdrLut.i4X[i] = AeHdr->AeHdrRatio.i4X[i];
        handle->strAeHdrLut.i4Y[i] = AeHdr->AeHdrRatio.i4Y[i];
    }

    return 0;
}

MS_S32 DRV_CAM_AE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr)
{
    MS_U8 i;

    AeHdr->AeHdrRatio.u2NumOfPoints = handle->strAeHdrLut.u2NumOfPoints;
    for (i = 0; i < 16; i++)
    {
        AeHdr->AeHdrRatio.i4X[i] = handle->strAeHdrLut.i4X[i];
        AeHdr->AeHdrRatio.i4Y[i] = handle->strAeHdrLut.i4Y[i];
    }

    return 0;
}

MS_U32 DRV_CAM_AE_GetLumY(cam_ae_handle_t *handle)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] %u\n", __FUNCTION__, handle->u4CurYx10[0][handle->uCurYSyncIdx]);

    return handle->u4CurYx10[0][handle->uCurYSyncIdx];
}

MS_U32 DRV_CAM_AE_GetAvgY(cam_ae_handle_t *handle)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] %u\n", __FUNCTION__, handle->u4AvgYx10[0]);

    return handle->u4AvgYx10[0];
}

MS_U32 DRV_CAM_AE_GetHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    MS_S32 i;

    if (handle->strAEStat.u4HistTotalPixel[1] == 0)
        return 0;

    for (i = 0; i < 128; i++)
        pHist128[i] = handle->strAEStat.u2Hist[1][i];

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] pHist128[0]:%5u, pHist128[16]:%5u, pHist128[32]:%5u, pHist128[64]:%5u\n", __FUNCTION__, pHist128[0], pHist128[16],
                pHist128[32], pHist128[64]);

    return 0;
}

MS_U32 DRV_CAM_AE_GetShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    MS_S32 i;

    if (handle->strAEStat.u4HistShortTotalPixel[1] == 0)
        return 0;

    for (i = 0; i < 128; i++)
        pHist128[i] = handle->strAEStat.u2HistShort[1][i];

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] pHist128[0]:%5u, pHist128[16]:%5u, pHist128[32]:%5u, pHist128[64]:%5u\n", __FUNCTION__, pHist128[0], pHist128[16],
                pHist128[32], pHist128[64]);

    return 0;
}

MS_U32 DRV_CAM_AE_GetCurLV(cam_ae_handle_t *handle)
{
    return DRV_CAM_AE_GetLV(handle);
}

MS_S32 DRV_CAM_AE_GetCurBV(cam_ae_handle_t *handle)
{
    return DRV_CAM_AE_GetBV(handle);
}

MS_S32 DRV_CAM_AE_GetCurExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strPlainLongExpo.u2Fnx10;
    *u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    *u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
    *u4US = handle->strPlainLongExpo.u4SensorUSec;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s]  Long Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, *u4US);

    return 0;
}

MS_S32 DRV_CAM_AE_GetCurShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strPlainShortExpo.u2Fnx10;
    *u4SensorGain = handle->strPlainShortExpo.u4SensorGain;
    *u4ISPGain = handle->strPlainShortExpo.u4ISPGain;
    *u4US = handle->strPlainShortExpo.u4SensorUSec;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Short Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, *u4US);

    return 0;
}

MS_S32 DRV_CAM_AE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_SetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam)
{
    MS_U8 i;

    memcpy(&handle->strUserParam.strLumaWgtParam, strParam, sizeof(AE_LUMA_WGT_TYPE_t));
    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt - Enable       = %-5s\n", __FUNCTION__, (strParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE");
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Sat Count Threshold     = %-4hu\n", "", strParam->u2SatCntThd);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei Luma LUT - Number   = %-2hu\n", "", strParam->WeightLuma.u2NumOfPoints);

    for (i = 0; i < strParam->WeightLuma.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightLuma.i4X[i], strParam->WeightLuma.i4Y[i]);
    }

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei SatCnt LUT - Number = %-2hu\n", "", strParam->WeightSatCnt.u2NumOfPoints);

    for (i = 0; i < strParam->WeightSatCnt.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightSatCnt.i4X[i], strParam->WeightSatCnt.i4Y[i]);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_GetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam)
{
    MS_U8 i;

    memcpy(strParam, &handle->strUserParam.strLumaWgtParam, sizeof(AE_LUMA_WGT_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt - Enable       = %-5s\n", __FUNCTION__, (strParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE");
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Sat Count Threshold     = %-4hu\n", "", strParam->u2SatCntThd);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei Luma LUT - Number   = %-2hu\n", "", strParam->WeightLuma.u2NumOfPoints);

    for (i = 0; i < strParam->WeightLuma.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightLuma.i4X[i], strParam->WeightLuma.i4Y[i]);
    }

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei SatCnt LUT - Number = %-2hu\n", "", strParam->WeightSatCnt.u2NumOfPoints);

    for (i = 0; i < strParam->WeightSatCnt.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightSatCnt.i4X[i], strParam->WeightSatCnt.i4Y[i]);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_SetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam)
{
    memcpy(&handle->strUserParam.strPLParam, StrPLParam, sizeof(AE_POWERLINE_FLICKER_PARAM));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable = %s, Ratio = %5lu\n", __FUNCTION__, (StrPLParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE", (unsigned long)StrPLParam->u2Ratio);

    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam)
{
    memcpy(StrPLParam, &handle->strUserParam.strPLParam, sizeof(AE_POWERLINE_FLICKER_PARAM));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable = %s, Ratio = %5lu\n", __FUNCTION__, (StrPLParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE", (unsigned long)StrPLParam->u2Ratio);

    return 0;
}

MS_S32 DRV_CAM_AE_GetPowerLineInfo(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_INFO *StrPLInfo)
{
    memcpy(StrPLInfo, &handle->strPowerLine.strInfo, sizeof(AE_POWERLINE_FLICKER_INFO));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Dir = %d, Effective = %hhu, PreShutter = %5u\n", __FUNCTION__, StrPLInfo->s2Direction, StrPLInfo->u2IsEffective, StrPLInfo->u4PreShutter);

    return 0;
}

MS_S32 DRV_CAM_AE_GetVersionInfo(cam_ae_handle_t *handle, AE_VERSION_INFO_TYPE_t *strAeVerInfo)
{
    memcpy(strAeVerInfo, &handle->strAeVerInfo, sizeof(AE_VERSION_INFO_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Release Date = %lu, ReportID = %lu, Major = %hhu, Minor = %hhu, TestVer = %hhu\r\n", __FUNCTION__, (unsigned long)strAeVerInfo->u4ReleaseDate, (unsigned long)strAeVerInfo->u4ReportID, strAeVerInfo->uMajor, strAeVerInfo->uMinor, strAeVerInfo->uTestVer);

    return 0;
}

MS_S32 DRV_CAM_AE_SetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam)
{
    handle->strUserParam.strDNDetectionParam.bEnable = StrDNDetectParam->bEnable;
    handle->strUserParam.strDNDetectionParam.s4D2N_BvThd = StrDNDetectParam->s4D2N_BvThd;
    handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd = StrDNDetectParam->u4N2D_VsbLtScoreThd;

    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam)
{
    StrDNDetectParam->bEnable = handle->strUserParam.strDNDetectionParam.bEnable;
    StrDNDetectParam->s4D2N_BvThd = handle->strUserParam.strDNDetectionParam.s4D2N_BvThd;
    StrDNDetectParam->u4N2D_VsbLtScoreThd = handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd;

    return 0;
}

MS_S32 DRV_CAM_AE_FlickerFrequencyDetect(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 DRV_CAM_AE_FlickerFrequencyDetectRunTimeMode(cam_ae_handle_t *handle)
{
    MS_U16 x = 0, y = 0, p = 0, k = 0;
    MS_U8 PartNum = CAM_OS_MIN((handle->AeInputParameter->AvgBlkX & 0x3ff) >> 2, 32);
    MS_S32 abs_diff;
    MS_U32 avg[32];

    memset(avg, 0, sizeof(avg));

    if (handle->bStable != E_MS_TRUE)
    {
        handle->strFlickerEx.bWaitingEffective = E_MS_FALSE;
        handle->strFlickerEx.bScoreEffective = E_MS_FALSE;
        handle->strFlickerEx.u4FlickerCnt = 0;
        return 0;
    }

    if (handle->AeInputParameter->CurFPS != handle->strFlickerEx.uPreFps)
    {
        for (p = 1; p <= 30; p++)
        {
            handle->strFlickerEx.uPeriod = p;
            if (handle->eFlicker == E_BANDING_60HZ)
            {
                if (((handle->strFlickerEx.uPeriod * 100) % CAM_OS_MAX(handle->AeInputParameter->CurFPS, 1)) == 0)
                    break;
            }
            else
            {
                if (((handle->strFlickerEx.uPeriod * 120) % CAM_OS_MAX(handle->AeInputParameter->CurFPS, 1)) == 0)
                    break;
            }
        }

        handle->strFlickerEx.bWaitingEffective = E_MS_FALSE;
        handle->strFlickerEx.bScoreEffective = E_MS_FALSE;
        handle->strFlickerEx.u4FlickerCnt = 0;
        handle->strFlickerEx.uPreFps = handle->AeInputParameter->CurFPS;
    }

    if (handle->strFlickerEx.uPeriod == 1)
    {
        handle->strFlickerEx.bScoreEffective = E_MS_FALSE;
        return 0;
    }

    for (y = 0; y < handle->AeInputParameter->AvgBlkY; y++)
    {
        for (x = 0; x < handle->AeInputParameter->AvgBlkX; x++)
        {
            if ((x & 3) == 0)
            {
                k = x >> 2;
                handle->strAEStat.u4FlickerExACCCur[k][y] = 0;
            }

            handle->strAEStat.u4FlickerExACCCur[k][y] += handle->AeInputParameter->avgs[handle->AeInputParameter->AvgBlkX * y + x].y;
        }

        for (k = 0; k < PartNum; k++)
        {
            abs_diff = handle->strAEStat.u4FlickerExACCCur[k][y] - handle->strAEStat.u4FlickerExACCRef[k][y];
            abs_diff = (abs_diff < 0) ? -abs_diff : abs_diff;
            avg[k] += CAM_OS_MAX(abs_diff, 2) - 2;
        }
    }

    if (handle->strFlickerEx.bWaitingEffective == E_MS_FALSE)
    {
        handle->strFlickerEx.u4FlickerCnt++;
        if (handle->strFlickerEx.u4FlickerCnt > 2)
        {
            handle->strFlickerEx.bWaitingEffective = E_MS_TRUE;
            handle->strFlickerEx.bScoreEffective = E_MS_FALSE;
            handle->strFlickerEx.u4FlickerCnt = 0;
            handle->strFlickerEx.uCycleCnt = 0;
            handle->strFlickerEx.u2DetectedCnt = 0;
            handle->strFlickerEx.u4ValidTimes = 0;
        }
    }
    else
    {
        if (handle->strFlickerEx.u4FlickerCnt == 0)
        {
            for (k = 0; k < PartNum; k++)
            {
                memcpy(handle->strAEStat.u4FlickerExACCRef[k], handle->strAEStat.u4FlickerExACCCur[k], handle->AeInputParameter->AvgBlkY * sizeof(MS_U32));
                handle->strFlickerEx.u4CycleDiffMax[k] = 0;
                handle->strFlickerEx.u4CycleDiffMin[k] = 0x10000;
            }
            handle->strFlickerEx.u4FlickerCnt++;
        }
        else if ((handle->strFlickerEx.u4FlickerCnt % handle->strFlickerEx.uPeriod) == 0)
        {
            handle->strFlickerEx.uCycleCnt++;
            if (handle->strFlickerEx.bShowMessage)
                CamOsPrintf("[%u] ", handle->strFlickerEx.u4FlickerCnt);
            for (k = 0; k < PartNum; k++)
            {
                if ((avg[k] < handle->strFlickerEx.u4CycleDiffMin[k]) &&
                    ((handle->strFlickerEx.u4CycleDiffMax[k] - avg[k]) > handle->strFlickerEx.strParam.uAmpSensitivity))
                    handle->strFlickerEx.u2DetectedCnt++;

                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("%04u,", avg[k]);
            }

            if (handle->strFlickerEx.uCycleCnt == handle->strFlickerEx.strParam.uRefreshCycles)
            {
                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("\n====== DetectedCnt:%hu =======", handle->strFlickerEx.u2DetectedCnt);
                handle->strFlickerEx.bScoreEffective = E_MS_TRUE;
                handle->strFlickerEx.u2Score = 100 - (handle->strFlickerEx.u2DetectedCnt * 100 / PartNum) / handle->strFlickerEx.uCycleCnt;

                if (handle->strFlickerEx.strParam.enOpType == E_OP_TYP_AUTO)
                {
                    if (handle->strFlickerEx.u2Score <= handle->strFlickerEx.strParam.uScoreThd)
                    {
                        handle->strFlickerEx.u4ValidTimes++;

                        if (handle->strFlickerEx.u4ValidTimes >= handle->strFlickerEx.strParam.uValidTimesThd)
                        {
                            handle->eFlicker = (handle->strFlickerEx.strParam.eFlickerType == E_AE_FLICKER_DETECT_50HZ) ? E_BANDING_60HZ : E_BANDING_50HZ;
                            handle->strFlickerEx.strParam.eFlickerType = (handle->strFlickerEx.strParam.eFlickerType == E_AE_FLICKER_DETECT_50HZ) ? E_AE_FLICKER_DETECT_60HZ : E_AE_FLICKER_DETECT_50HZ;
                            handle->strFlickerEx.bWaitingEffective = E_MS_FALSE;
                            handle->strFlickerEx.bScoreEffective = E_MS_FALSE;
                            handle->strFlickerEx.u2Score = 100;
                            handle->strFlickerEx.u4ValidTimes = 0;
                            handle->strFlickerEx.uPreFps = 0;
                            handle->bForceReCal = E_MS_TRUE;
                            handle->strUserParam.strFlickerEx.eFlickerType = handle->strFlickerEx.strParam.eFlickerType;
                        }
                    }
                    else
                    {
                        handle->strFlickerEx.u4ValidTimes = 0;
                    }
                }

                handle->strFlickerEx.u2DetectedCnt = 0;
                handle->strFlickerEx.uCycleCnt = 0;
            }
            handle->strFlickerEx.u4FlickerCnt = 0;
        }
        else
        {
            if (handle->strFlickerEx.bShowMessage)
                CamOsPrintf("[%u] ", handle->strFlickerEx.u4FlickerCnt);

            if ((handle->strFlickerEx.uPeriod <= 2) || (handle->strFlickerEx.u4FlickerCnt != 1))
            {
                for (k = 0; k < PartNum; k++)
                {
                    if (handle->strFlickerEx.bShowMessage)
                        CamOsPrintf("%04u,", avg[k]);
                    if (handle->strFlickerEx.u4CycleDiffMax[k] < avg[k])
                        handle->strFlickerEx.u4CycleDiffMax[k] = avg[k];
                    if (handle->strFlickerEx.u4CycleDiffMin[k] > avg[k])
                        handle->strFlickerEx.u4CycleDiffMin[k] = avg[k];
                }
            }
            handle->strFlickerEx.u4FlickerCnt++;
        }
    }

    if (handle->strFlickerEx.bShowMessage)
        CamOsPrintf("\n");

    return 0;
}

void DRV_CAM_AE_InitFuncPtr(cam_ae_handle_t *handle)
{
    handle->pAE_CalLumY = _DRV_CAM_AE_CalLumY;
    handle->pAE_GetBV = DRV_CAM_AE_GetBV;
    handle->pAE_GetLV = DRV_CAM_AE_GetLV;
    handle->pAE_ProcessAE = DRV_CAM_AE_ProcessAe;
    handle->pAE_StrategyEX_GetSceneTarget = _DRV_CAM_AE_StrategyExGetSceneTarget;
    handle->pAE_StrategyEX_GetSceneDR = _DRV_CAM_AE_StrategyExGetSceneDR;
    handle->pAE_StrategyEX_GetToneY = _DRV_CAM_AE_StrategyExGetToneY;
    handle->pAE_StrategyEX_GetCntPcntx10 = _DRV_CAM_AE_StrategyExGetCntPcntx10;
    handle->pAE_StrategyEX_GetGMBlendRatio = _DRV_CAM_AE_StrategyExGetGmBlendRatio;
    handle->pAE_GetSceneTarget = _DRV_CAM_AE_GetSceneTarget;
    handle->pAE_GetSceneDynamicRange = _DRV_CAM_AE_GetSceneDynamicRange;
    handle->pAE_GetToneBalanceTarget = _DRV_CAM_AE_GetToneBalanceTarget;
    handle->pAE_GetStrategyBTDT = _DRV_CAM_AE_GetStrategyBTDT;
    handle->pAE_CalHistogram = DRV_CAM_AE_CalHistogram;
    handle->pAE_CalSortYByPcent = _DRV_CAM_AE_CalSortYByPcent;
    handle->pAE_CalPvExpo = _DRV_CAM_AE_CalPvExpo;
    handle->pAE_CalPvExpoShort = _DRV_CAM_AE_CalPvExpoShort;
    handle->pAE_CalPvExpoVeryShort = _DRV_CAM_AE_CalPvExpoVeryShort;
    handle->pAE_CalSmoothExpo = DRV_CAM_AE_CalSmoothExpo;
    handle->pAE_CalIntpApex = DRV_CAM_AE_CalIntpApex;
    handle->pAE_CalIntpApexShort = DRV_CAM_AE_CalIntpApexShort;
    handle->pAE_CalIntpApexVeryShort = DRV_CAM_AE_CalIntpApexVeryShort;
    handle->pAE_CalApexTblIdx = DRV_CAM_AE_CalApexTblIdx;
    handle->pAE_CalApexTblIdxShort = DRV_CAM_AE_CalApexTblIdxShort;
    handle->pAE_CalApexTblIdxVeryShort = DRV_CAM_AE_CalApexTblIdxVeryShort;
    handle->pAE_CalApexAuto2 = _DRV_CAM_AE_CalApexAuto2;
    handle->pAE_CalApexAV2 = _DRV_CAM_AE_CalApexAV2;
    handle->pAE_CalApexSV2 = _DRV_CAM_AE_CalApexSV2;
    handle->pAE_CalApexTV = _DRV_CAM_AE_CalApexTV;
    handle->pAE_DoDeBanding = DRV_CAM_AE_DoDeBanding;
    handle->pAE_FurtherLimitOnAperture = _DRV_CAM_AE_FurtherLimitOnAperture;
    handle->pAE_FindClosestAV = _DRV_CAM_AE_FindClosestAV;
    handle->pAE_LimitMinMax = DRV_CAM_AE_LimitMinMax;
    handle->pAE_SetExposure = _DRV_CAM_AE_SetExposure;
    handle->pAE_GetExpTblMaxIdx = _DRV_CAM_AE_GetExpTblMaxIdx;
    handle->pAE_GetExpTblMaxIdxShort = _DRV_CAM_AE_GetExpTblMaxIdxShort;
    handle->pAE_GetExpTblMaxIdxVeryShort = _DRV_CAM_AE_GetExpTblMaxIdxVeryShort;
    handle->pAE_isConverged = _DRV_CAM_AE_IsConverged;
    handle->pAE_isReachBoundary = _DRV_CAM_AE_IsReachBoundary;
    handle->pAE_isStable = _DRV_CAM_AE_IsStable;
    handle->pAE_CheckLinearity = _DRV_CAM_AE_CheckLinearity;
    handle->pAE_CheckTimeBuffer = _DRV_CAM_AE_CheckTimeBuffer;
    handle->pAE_SetNthWin = DRV_CAM_AE_SetNthWin;
    handle->pAE_FDAE = _DRV_CAM_AE_FDAE;
    handle->pAE_FDAE_EX = _DRV_CAM_AE_FdaeEx;
    handle->pAE_SetEVComp = DRV_CAM_AE_SetEVComp;
    handle->pAE_GetEVComp = DRV_CAM_AE_GetEVComp;
    handle->pAE_SetExpMode = DRV_CAM_AE_SetExpMode;
    handle->pAE_GetExpMode = DRV_CAM_AE_GetExpMode;
    handle->pAE_SetManualExpo = DRV_CAM_AE_SetManualExpo;
    handle->pAE_GetManualExpo = DRV_CAM_AE_GetManualExpo;
    handle->pAE_SetManualExpoShort = DRV_CAM_AE_SetManualExpoShort;
    handle->pAE_GetManualExpoShort = DRV_CAM_AE_GetManualExpoShort;
    handle->pAE_SetManualExpoVeryShort = DRV_CAM_AE_SetManualExpoVeryShort;
    handle->pAE_GetManualExpoVeryShort = DRV_CAM_AE_GetManualExpoVeryShort;
    handle->pAE_Pause = DRV_CAM_AE_Pause;
    handle->pAE_Resume = DRV_CAM_AE_Resume;
    handle->pAE_GetSMState = DRV_CAM_AE_GetSmState;
    handle->pAE_SetFastMode = DRV_CAM_AE_SetFastMode;
    handle->pAE_GetFastMode = DRV_CAM_AE_GetFastMode;
    handle->pAE_SetTarget = DRV_CAM_AE_SetTarget;
    handle->pAE_GetTarget = DRV_CAM_AE_GetTarget;
    handle->pAE_SetConvergeThd = DRV_CAM_AE_SetConvergeThd;
    handle->pAE_GetConvergeThd = DRV_CAM_AE_GetConvergeThd;
    handle->pAE_SetConvergeSpeed = DRV_CAM_AE_SetConvergeSpeed;
    handle->pAE_GetConvergeSpeed = DRV_CAM_AE_GetConvergeSpeed;
    handle->pAE_SetConvergeSpeedEX = DRV_CAM_AE_SetConvergeSpeedEx;
    handle->pAE_GetConvergeSpeedEX = DRV_CAM_AE_GetConvergeSpeedEx;
    handle->pAE_SetMinMaxShutterUS = DRV_CAM_AE_SetMinMaxShutterUs;
    handle->pAE_GetMinMaxShutterUS = DRV_CAM_AE_GetMinMaxShutterUs;
    handle->pAE_SetMinMaxAperture = DRV_CAM_AE_SetMinMaxAperture;
    handle->pAE_GetMinMaxAperture = DRV_CAM_AE_GetMinMaxAperture;
    handle->pAE_SetMaxGains = DRV_CAM_AE_SetMaxGains;
    handle->pAE_GetMaxGains = DRV_CAM_AE_GetMaxGains;
    handle->pAE_SetMinGains = DRV_CAM_AE_SetMinGains;
    handle->pAE_GetMinGains = DRV_CAM_AE_GetMinGains;
    handle->pAE_SetPlainExpTbl = DRV_CAM_AE_SetPlainExpTbl;
    handle->pAE_SetPlainShortExpTbl = DRV_CAM_AE_SetPlainShortExpTbl;
    handle->pAE_SetPlainVeryShortExpTbl = DRV_CAM_AE_SetPlainVeryShortExpTbl;
    handle->pAE_GetPlainExpTbl = DRV_CAM_AE_GetPlainExpTbl;
    handle->pAE_GetPlainShortExpTbl = DRV_CAM_AE_GetPlainShortExpTbl;
    handle->pAE_GetPlainVeryShortExpTbl = DRV_CAM_AE_GetPlainVeryShortExpTbl;
    handle->pAE_SetAEWinWgtType = DRV_CAM_AE_SetAeWinWgtType;
    handle->pAE_GetAEWinWgtType = DRV_CAM_AE_GetAeWinWgtType;
    handle->pAE_SetAEWinWgtTbl = DRV_CAM_AE_SetAeWinWgtTbl;
    handle->pAE_GetAEWinWgtTbl = DRV_CAM_AE_GetAeWinWgtTbl;
    handle->pAE_SetFlicker = DRV_CAM_AE_SetFlicker;
    handle->pAE_GetFlicker = DRV_CAM_AE_GetFlicker;
    handle->pAE_SetFlickerMode = DRV_CAM_AE_SetFlickerMode;
    handle->pAE_GetFlickerMode = DRV_CAM_AE_GetFlickerMode;
    handle->pAE_SetFlickerModeEX = DRV_CAM_AE_SetFlickerModeEx;
    handle->pAE_GetFlickerModeEX = DRV_CAM_AE_GetFlickerModeEx;
    handle->pAE_SetAEStrategy = DRV_CAM_AE_SetAeStrategy;
    handle->pAE_GetAEStrategy = DRV_CAM_AE_GetAeStrategy;
    handle->pAE_SetAEStrategyEX = DRV_CAM_AE_SetAeStrategyEx;
    handle->pAE_GetAEStrategyEX = DRV_CAM_AE_GetAeStrategyEx;
    handle->pAE_SetAEStrategyEX_ADV = DRV_CAM_AE_SetAeStrategyExAdv;
    handle->pAE_GetAEStrategyEX_ADV = DRV_CAM_AE_GetAeStrategyExAdv;
    handle->pAE_SetRGBIRAE = DRV_CAM_AE_SetRgbirAE;
    handle->pAE_GetRGBIRAE = DRV_CAM_AE_GetRgbirAE;
    handle->pAE_SetAeHdrRatio = DRV_CAM_AE_SetAeHdrRatio;
    handle->pAE_GetAeHdrRatio = DRV_CAM_AE_GetAeHdrRatio;
    handle->pAE_SetStabilizerParam = DRV_CAM_AE_SetStabilizerParam;
    handle->pAE_GetStabilizerParam = DRV_CAM_AE_GetStabilizerParam;
    handle->pAE_SetStabilizerExParam = DRV_CAM_AE_SetStabilizerExParam;
    handle->pAE_GetStabilizerExParam = DRV_CAM_AE_GetStabilizerExParam;
    handle->pAE_SetFaceDetectInfo = DRV_CAM_AE_SetFaceDetectInfo;
    handle->pAE_SetFaceDetectParam = DRV_CAM_AE_SetFaceDetectParam;
    handle->pAE_GetFaceDetectParam = DRV_CAM_AE_GetFaceDetectParam;
    handle->pAE_SetFaceDetectParam_EX = DRV_CAM_AE_SetFaceDetectParamEx;
    handle->pAE_GetFaceDetectParam_EX = DRV_CAM_AE_GetFaceDetectParamEx;
    handle->pAE_SetFDExInfo = DRV_CAM_AE_SetFDExInfo;
    handle->pAE_GetFDExInfo = DRV_CAM_AE_GetFDExInfo;
    handle->pAE_SetFDExParam = DRV_CAM_AE_SetFDExParam;
    handle->pAE_GetFDExParam = DRV_CAM_AE_GetFDExParam;
    handle->pAE_SetFDExIIParam = DRV_CAM_AE_SetFDExIIParam;
    handle->pAE_GetFDExIIParam = DRV_CAM_AE_GetFDExIIParam;
    handle->pAE_SetFDExAdvParam = DRV_CAM_AE_SetFDExAdvParam;
    handle->pAE_GetFDExAdvParam = DRV_CAM_AE_GetFDExAdvParam;
    handle->pAE_SetDayNightDetectionParam = DRV_CAM_AE_SetDayNightDetectionParam;
    handle->pAE_GetDayNightDetectionParam = DRV_CAM_AE_GetDayNightDetectionParam;
    handle->pAE_SetPowerLineParam = DRV_CAM_AE_SetPowerLineParam;
    handle->pAE_GetPowerLineParam = DRV_CAM_AE_GetPowerLineParam;
    handle->pAE_SetLumaWgtParam = DRV_CAM_AE_SetLumaWgtParam;
    handle->pAE_GetLumaWgtParam = DRV_CAM_AE_GetLumaWgtParam;
    handle->pAE_SetLumaWgtWinParam = DRV_CAM_AE_SetLumaWgtWinParam;
    handle->pAE_GetLumaWgtWinParam = DRV_CAM_AE_GetLumaWgtWinParam;
    handle->pAE_SetHDRMLDynamicRatioParam = DRV_CAM_AE_SetHdrMLDynamicRatioParam;
    handle->pAE_GetHDRMLDynamicRatioParam = DRV_CAM_AE_GetHdrMLDynamicRatioParam;
    handle->pAE_SetHDRSMDynamicRatioParam = DRV_CAM_AE_SetHdrSMDynamicRatioParam;
    handle->pAE_GetHDRSMDynamicRatioParam = DRV_CAM_AE_GetHdrSMDynamicRatioParam;
    handle->pAE_SetExpoTableModeParam = DRV_CAM_AE_SetExpoTableModeParam;
    handle->pAE_GetExpoTableModeParam = DRV_CAM_AE_GetExpoTableModeParam;
    handle->pAE_GetHDRDynamicRatioInfo = DRV_CAM_AE_GetHdrDynamicRatioInfo;
    handle->pAE_GetPowerLineInfo = DRV_CAM_AE_GetPowerLineInfo;
    handle->pAE_SetDcgEnhanceMode = DRV_CAM_AE_SetDcgEnhanceMode;
    handle->pAE_GetDcgEnhanceMode = DRV_CAM_AE_GetDcgEnhanceMode;
    handle->pAE_GetLumY = DRV_CAM_AE_GetLumY;
    handle->pAE_GetAvgY = DRV_CAM_AE_GetAvgY;
    handle->pAE_GetHist = DRV_CAM_AE_GetHist;
    handle->pAE_GetShortHist = DRV_CAM_AE_GetShortHist;
    handle->pAE_GetVeryShortHist = DRV_CAM_AE_GetVeryShortHist;
    handle->pAE_GetCurBV = DRV_CAM_AE_GetCurBV;
    handle->pAE_GetCurLV = DRV_CAM_AE_GetCurLV;
    handle->pAE_GetCurExpo = DRV_CAM_AE_GetCurExpo;
    handle->pAE_GetCurShortExpo = DRV_CAM_AE_GetCurShortExpo;
    handle->pAE_GetCurVeryShortExpo = DRV_CAM_AE_GetCurVeryShortExpo;
    handle->pAE_GetVersionInfo = DRV_CAM_AE_GetVersionInfo;
}
void DRV_CAM_AE_InitParameters(cam_ae_handle_t *handle)
{
    MS_U8 x;
    MS_U8 y;
    AE_EV_CONVERSION *pStrExpoConv = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));
    AE_EV_CONVERSION *pStrExpoConvShort = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));
    AE_EV_CONVERSION *pStrExpoConvVeryShort = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));

    handle->state = E_AE_SM_CAL;
    handle->eExpMode = E_AE_MODE_A;
    handle->eOpMode = E_AE_OP_NORMAL;
    handle->SyncFrameCnt = 0;
    handle->bForceReCal = E_MS_FALSE;
    handle->bAECalDone = E_MS_FALSE;
    handle->u2DbgLevel = 0;
    handle->strTargetLut = (INTP_LUT){ 5, { 400, 400, 400, 400, 400 }, { -98702, -85810, -58278, -20248, 8333 } };
    handle->u4Targetx10 = 470;
    handle->u4SceneTargetx10 = 470;
    handle->u4UpperTargetx10 = 470;
    handle->u4LowerTargetx10 = 470;
    handle->strEvLut = (INTP_LUT){
        13, { 1, 3, 6, 12, 25, 50, 100, 135, 160, 200, 232, 265, 300 },
        { -98304, -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304 }
    };
    handle->u4EVTargetx10 = 470;
    handle->u4EVCompGrad = 3;
    handle->i4EVComp = 0;
    handle->i4EVCompValue = 100;
    handle->u2ConvIntoStableThd = 10;
    handle->u2ConvOutStableThd = 20;
    handle->u2CnvgRatio = 80;
    handle->strConvRatioLut = (INTP_LUT){ 4, { 200, 120, 120, 200 }, { 100, 470, 470, 2000 } };
    handle->eFlicker = E_BANDING_60HZ;
    handle->eFlickerMode = E_AE_FLICKER_MANUAL;
    handle->bAutoFlickerFrequencyDetection = E_MS_FALSE;

    handle->strFlickerEx.strParam.bEnable = E_MS_FALSE;
    handle->strFlickerEx.strParam.enOpType = E_OP_TYP_MANUAL;
    handle->strFlickerEx.strParam.uAmpSensitivity = 30;
    handle->strFlickerEx.strParam.uScoreThd = 50;
    handle->strFlickerEx.strParam.uRefreshCycles = 3;
    handle->strFlickerEx.strParam.uValidTimesThd = 2;
    handle->strFlickerEx.strParam.eFlickerType = E_AE_FLICKER_DETECT_60HZ;
    handle->strFlickerEx.bShowMessage = E_MS_FALSE;
    handle->strFlickerEx.bWaitingEffective = E_MS_FALSE;
    handle->strFlickerEx.bScoreEffective = E_MS_FALSE;
    handle->strFlickerEx.u2Score = 50;
    handle->strFlickerEx.u4FlickerCnt = 0;
    handle->strFlickerEx.u4SamplingAvg = 0;
    handle->strFlickerEx.u4ValidTimes = 0;
    handle->strFlickerEx.uPeriod = 5;
    handle->strFlickerEx.uCycleCnt = 0;
    handle->strFlickerEx.u2DetectedCnt = 0;
    handle->strFlickerEx.uPreFps = 0;

    handle->strPlainLongExpo.u4SensorGain = 1024;
    handle->strPlainLongExpo.u4PrevSensorGain = 1024;
    handle->strPlainLongExpo.u4ISPGain = 1024;
    handle->strPlainLongExpo.u4SensorUSec = 33333;
    handle->strPlainLongExpo.u4PrevSensorUSec = 33333;
    handle->strPlainLongExpo.u2Fnx10 = 16;
    handle->strPlainLongExpo.u4ShutterStepGain = 1024;
    handle->strPlainLongExpo.bLimited = E_MS_FALSE;
    handle->strPlainLongExpo.u2HWMinAperture = 10;
    handle->strPlainLongExpo.u2HWMaxAperture = 220;
    handle->strPlainLongExpo.u4MinISPGain = 1024;
    handle->strPlainLongExpo.u4MinSensorGain = 1024;
    handle->strPlainLongExpo.u4MinShutter = 1;
    handle->strPlainLongExpo.u4MaxISPGain = 16383;
    handle->strPlainLongExpo.u4MaxSensorGain = 1048576;
    handle->strPlainLongExpo.u4MaxShutter = 250000;
    handle->strPlainLongExpo.u4HWSensorMinUS = 1;
    handle->strPlainLongExpo.u4HWSensorMinGain = 1024;
    handle->strPlainLongExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainLongExpo.u4HWSensorMaxGain = 5120000;
    handle->strPlainLongExpo.u4HWISPMaxGain = 262143;

    handle->strPlainShortExpo.u4SensorGain = 1024;
    handle->strPlainShortExpo.u4PrevSensorGain = 1024;
    handle->strPlainShortExpo.u4ISPGain = 1024;
    handle->strPlainShortExpo.u4SensorUSec = 33333;
    handle->strPlainShortExpo.u4PrevSensorUSec = 33333;
    handle->strPlainShortExpo.u2Fnx10 = 16;
    handle->strPlainShortExpo.u4ShutterStepGain = 1024;
    handle->strPlainShortExpo.bLimited = E_MS_FALSE;
    handle->strPlainShortExpo.u2HWMinAperture = 10;
    handle->strPlainShortExpo.u2HWMaxAperture = 220;
    handle->strPlainShortExpo.u4MinISPGain = 1024;
    handle->strPlainShortExpo.u4MinSensorGain = 1024;
    handle->strPlainShortExpo.u4MinShutter = 1;
    handle->strPlainShortExpo.u4MaxISPGain = 16383;
    handle->strPlainShortExpo.u4MaxSensorGain = 1048576;
    handle->strPlainShortExpo.u4MaxShutter = 250000;
    handle->strPlainShortExpo.u4HWSensorMinUS = 1;
    handle->strPlainShortExpo.u4HWSensorMinGain = 1024;
    handle->strPlainShortExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainShortExpo.u4HWSensorMaxGain = 5120000;
    handle->strPlainShortExpo.u4HWISPMaxGain = 262143;

    handle->strPlainVeryShortExpo.u4SensorGain = 1024;
    handle->strPlainVeryShortExpo.u4PrevSensorGain = 1024;
    handle->strPlainVeryShortExpo.u4ISPGain = 1024;
    handle->strPlainVeryShortExpo.u4SensorUSec = 33333;
    handle->strPlainVeryShortExpo.u4PrevSensorUSec = 33333;
    handle->strPlainVeryShortExpo.u2Fnx10 = 16;
    handle->strPlainVeryShortExpo.u4ShutterStepGain = 1024;
    handle->strPlainVeryShortExpo.bLimited = E_MS_FALSE;
    handle->strPlainVeryShortExpo.u2HWMinAperture = 10;
    handle->strPlainVeryShortExpo.u2HWMaxAperture = 220;
    handle->strPlainVeryShortExpo.u4MinISPGain = 1024;
    handle->strPlainVeryShortExpo.u4MinSensorGain = 1024;
    handle->strPlainVeryShortExpo.u4MinShutter = 1;
    handle->strPlainVeryShortExpo.u4MaxISPGain = 16383;
    handle->strPlainVeryShortExpo.u4MaxSensorGain = 1048576;
    handle->strPlainVeryShortExpo.u4MaxShutter = 250000;
    handle->strPlainVeryShortExpo.u4HWSensorMinUS = 1;
    handle->strPlainVeryShortExpo.u4HWSensorMinGain = 1024;
    handle->strPlainVeryShortExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainVeryShortExpo.u4HWSensorMaxGain = 5120000;
    handle->strPlainVeryShortExpo.u4HWISPMaxGain = 262143;

    handle->u16AWBStableCT = 0;
    handle->u16FaceStableRatio = 0;
    handle->bFDAEStable = E_MS_FALSE;
    handle->bStable = E_MS_FALSE;
    handle->bFirstStableFlag = E_MS_FALSE;
    handle->bConverged = E_MS_FALSE;
    handle->bReachBoundary = E_MS_FALSE;
    handle->uCurYSyncIdx = 0;
    handle->uBVStableCnt = 0;
    handle->u4StableCnt = 0;
    handle->i4CurBV = 81920;
    handle->u4CurLVx10 = 100;
    handle->u4PredYx10 = handle->u4Targetx10;
    handle->strAeHdrLut = (INTP_LUT){
        5, { 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384 },
        { 1024, 2048, 3072, 4096, 5120, 6144, 7168, 8192, 9216, 10240, 11264, 12288, 13312, 14336, 15360, 16384 }
    };
    handle->uRGBHistMaxY = 0;
    handle->uRGBHistShortMaxY = 0;
    handle->uIRHistMaxY = 0;
    handle->i4SmoothDeltaEV = 0;
    handle->u4DeltaEnergyRatio = 1024;
    handle->u4InitShutter = 25000;
    handle->u4InitGain = 1024;
    handle->u4InitFNum = 16;
    handle->u4LinearityDeltaEV = 0;
    handle->strTargetWeightingByLinearityLut = (INTP_LUT){ 4, { 1024, 1024, 1024, 1024 }, { 0, 1024, 2048, 4096 } };

    handle->strAETimeBuffer.bEnable = E_MS_FALSE;
    handle->strAETimeBuffer.u4StableY = 470;
    handle->strAETimeBuffer.u4UnStableCount = 9;
    handle->strAETimeBuffer.u4BrightYDiffThd = 470;
    handle->strAETimeBuffer.u4UnStableBrightCountThd = 6;
    handle->strAETimeBuffer.u4DarkYDiffThd = 470;
    handle->strAETimeBuffer.u4UnStableDarkCountThd = 8;

    handle->strStrategyEx.strParam.bEnable = E_MS_FALSE;
    handle->strStrategyEx.strParam.eMode = E_AE_STGY_MODE_TARGET;
    handle->strStrategyEx.strParam.ePriority = E_AE_STGY_PRIORITY_HDRAUTO;
    handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT = (INTP_LUT){ 2, { 10, 20 }, { 0, 65536 } };
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT = (INTP_LUT){ 3, { 30, 25, 20 }, { -81920, -16384, 65536 } };
    handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10 = 100;
    handle->strStrategyEx.strParam.strSceneDR.u4BTYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4BTSortBlockYWeighting = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4BTBlockYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10 = 250;
    handle->strStrategyEx.strParam.strSceneDR.u4DTYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DTSortBlockYWeighting = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DTBlockYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DR = 0;
    handle->strStrategyEx.strParam.strBTThdY = (INTP_LUT){
        16, { 80, 80, 90, 90, 100, 100, 110, 110, 120, 130, 140, 150, 160, 160, 160, 160 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strBTPercentx10 = (INTP_LUT){
        16, { 45, 60, 75, 90, 105, 120, 135, 150, 150, 150, 150, 150, 150, 150, 150, 150 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strBTTargetx10 = (INTP_LUT){
        16, { 300, 310, 320, 330, 340, 340, 350, 350, 360, 360, 370, 380, 390, 400, 400, 400 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strLowerBound = (INTP_LUT){
        16, { 250, 300, 350, 400, 450, 450, 450, 450, 450, 450, 450, 450, 450, 450, 450, 450 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strDTThdY = (INTP_LUT){
        16, { 20, 20, 20, 20, 22, 24, 26, 27, 28, 29, 30, 30, 30, 30, 30, 30 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strDTPercentx10 = (INTP_LUT){
        16, { 350, 350, 325, 300, 275, 275, 250, 250, 225, 200, 200, 200, 200, 200, 200, 200 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strDTTargetx10 = (INTP_LUT){
        16, { 100, 100, 100, 100, 120, 140, 160, 170, 180, 190, 200, 200, 200, 200, 200, 200 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.strUpperBound = (INTP_LUT){
        16, { 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000, 2000 },
        { -81920, -65536, -49152, -32768, -16384, 0, 16384, 32768, 49152, 65536, 81920, 98304, 114688, 131072, 147456, 163840 }
    };
    handle->strStrategyEx.strParam.u2WeightRatio1 = 512;
    handle->strStrategyEx.strParam.u2WeightRatio2 = 0;
    handle->strStrategyEx.strInfo.u2GMBlendRatio = 512;
    handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = 0;
    handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = 0;
    handle->strStrategyEx.strInfo.u2BTCntPcntx10 = 0;
    handle->strStrategyEx.strInfo.u2DTCntPcntx10 = 0;
    handle->strStrategyEx.strInfo.u2BTYx10 = 0;
    handle->strStrategyEx.strInfo.u2DTYx10 = 0;
    handle->strStrategyEx.u2MaxOffsetDown = 0;
    handle->strStrategyEx.u2MaxOffsetUp = 0;

    handle->u2GMBlendRatioBuffer[0] = 512;
    handle->u2GMBlendRatioBuffer[1] = 512;
    handle->u2GMBlendRatioBuffer[2] = 512;
    handle->u2GMBlendRatioBuffer[3] = 512;
    handle->error_cnt = 0;

    handle->strAEStat.eWinWght = E_AE_AVERAGE;
    handle->strAEStat.strWins[0].NumX = 16;
    handle->strAEStat.strWins[0].NumY = 16;
    handle->strAEStat.strWins[1].NumX = 1;
    handle->strAEStat.strWins[1].NumY = 1;

    handle->eHistType = E_AE_HIST_RGB;
    handle->bOneShotCur = E_MS_TRUE;
    handle->bOneShotPrev = E_MS_TRUE;
    handle->bOneShotCtrl = E_MS_FALSE;
    handle->eFPSCtrl = E_FPS_FIX;
    handle->eShutterCompGain = E_COMP_BY_ISP_GAIN;
    handle->u4CurFPS = 30000;
    handle->u4DebandFPS = 30000;
    handle->bUseDgain2CompBanding = E_MS_FALSE;
    handle->u4BandingGain = 1024;
    handle->eSceneMode = E_SCENE_MODE_OFF;
    handle->eScene = E_AE_SCENE_NONE;
    handle->u4NightSceneExtNum = 0;
    handle->bFDAEConverge = E_MS_FALSE;
    handle->uFaceChangeCnt = 0;
    handle->uDectFaceOverExposureCnt = 0;
    handle->uDectFaceBlackCnt = 0;
    handle->uDectAWBChangeCnt = 0;
    handle->uEnvChangeCnt = 0;
    handle->u16CurStartX = 0;
    handle->u16CurStartY = 0;
    handle->u16CurEndX = 0;
    handle->u16CurEndY = 0;
    handle->u32CurFaceArea = 0;
    handle->u16PreStartX = 0;
    handle->u16PreStartY = 0;
    handle->u16PreEndX = 0;
    handle->u16PreEndY = 0;
    handle->u32PreFaceArea = 0;

    handle->strFDVar.u2FaceAvgY = 0;
    handle->strFDVar.u4FrameCount = 0;
    handle->strFDVar.bFaceConverge = E_MS_FALSE;
    handle->strFDVar.bInit = E_MS_FALSE;
    handle->strFDVar.bEnvLock = E_MS_FALSE;
    handle->strFDVar.uFakeFaceCnt = 0;
    handle->strFDVar.uCountDown = 5;
    handle->strFDVar.uSmoothCounter = 0;
    handle->strFDVar.fFaceRatio = 0;
    handle->strFDVar.eState = E_FD_SM_NO_FACE;

    handle->strFDEx.strParam.bEnable = E_MS_FALSE;
    handle->strFDEx.strParam.bEnDbgMsg = E_MS_FALSE;
    handle->strFDEx.strParam.bIgnoreAFStable = E_MS_FALSE;
    handle->strFDEx.strParam.uFDCalCycleNum = 1;
    handle->strFDEx.strParam.eOpMode = E_FDAE_EX_OP_MODE_NORMAL;
    handle->strFDEx.strParam.u2FDStableCountThr = 45;
    handle->strFDEx.strParam.u2FDUnstableCountThr = 135;
    handle->strFDEx.strParam.u2FDFastReTriggerCountThr = 300;
    handle->strFDEx.strParam.strFDLumaTarget = (INTP_LUT){
        16, { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strFDEx.strParam.strFDLumaTolerance = (INTP_LUT){
        16, { 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strFDEx.strParam.strFDSceneTargetMin = (INTP_LUT){
        16, { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strFDEx.strParam.strFDSceneTargetMax = (INTP_LUT){
        16, { 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strFDEx.strParam.strFDConvRatio = (INTP_LUT){ 4, { 120, 100, 100, 140 }, { 100, 470, 470, 2000 } };
    handle->strFDEx.strIIParam.strFDLumaToleranceOut = (INTP_LUT){
        16, { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strFDEx.strAdvParam.enSwitchMode = E_FDEX_SWITCH_MODE_DISABLE;
    handle->strFDEx.strAdvParam.strLongParam.u4FNx10 = 18;
    handle->strFDEx.strAdvParam.strLongParam.u4SG = 1024;
    handle->strFDEx.strAdvParam.strLongParam.u4AG = 1024;
    handle->strFDEx.strAdvParam.strLongParam.u4ST = 8333;
    handle->strFDEx.strAdvParam.strShortParam.u4FNx10 = 18;
    handle->strFDEx.strAdvParam.strShortParam.u4SG = 1024;
    handle->strFDEx.strAdvParam.strShortParam.u4AG = 1024;
    handle->strFDEx.strAdvParam.strShortParam.u4ST = 521;
    handle->strFDEx.strAdvParam.strVeryShortParam.u4FNx10 = 18;
    handle->strFDEx.strAdvParam.strVeryShortParam.u4SG = 1024;
    handle->strFDEx.strAdvParam.strVeryShortParam.u4AG = 1024;
    handle->strFDEx.strAdvParam.strVeryShortParam.u4ST = 33;
    handle->strFDEx.strVar.u4FDSceneTarget = 470;
    handle->strFDEx.strVar.u4FDLumaDiffVal[0] = 256;
    handle->strFDEx.strVar.u4FDLumaDiffVal[1] = 256;
    handle->strFDEx.strVar.u4FDLumaDiffVal[2] = 256;
    handle->strFDEx.strVar.u4FDLumaDiffVal[3] = 256;
    handle->strFDEx.strVar.u4FDLumaDiffMin = 256;
    handle->strFDEx.strVar.u4FDOfstDiffVal[0] = 4096;
    handle->strFDEx.strVar.u4FDOfstDiffVal[1] = 4096;
    handle->strFDEx.strVar.u4FDOfstDiffVal[2] = 4096;
    handle->strFDEx.strVar.u4FDOfstDiffVal[3] = 4096;
    handle->strFDEx.strVar.u4FDOfstDiffMin = 4096;
    handle->strFDEx.strVar.uFDLumaTarget = 32;
    handle->strFDEx.strVar.uFDLumaTolerance = 3;
    handle->strFDEx.strVar.uFDLumaToleranceOut = 6;
    handle->strFDEx.strVar.uFDLumaTargetLower = 29;
    handle->strFDEx.strVar.uFDLumaTargetUpper = 35;
    handle->strFDEx.strVar.uLumaIdx = 0;
    handle->strFDEx.strVar.uPreLumaIdx = 0;
    handle->strFDEx.strVar.uOfstIdx = 0;
    handle->strFDEx.strVar.uPreOfstIdx = 0;
    handle->strFDEx.strVar.u2StableFDNum = 0;
    handle->strFDEx.strVar.u2FaceLuma = 0;
    handle->strFDEx.strVar.u2FDStableCount = 0;
    handle->strFDEx.strVar.u2FDUnstableCount = 0;
    handle->strFDEx.strVar.u2FDNumChangeCount = 0;
    handle->strFDEx.strVar.u2FDFastTriggerCount = 0;
    handle->strFDEx.strVar.u2FDFastReTriggerCount = 0;
    handle->strFDEx.strVar.u2AEStableCount = 0;
    handle->strFDEx.strVar.u2FDMinTarget = 100;
    handle->strFDEx.strVar.u2FDMaxTarget = 1200;
    handle->strFDEx.strVar.u2FDMinMaxBoundaryCount = 0;
    handle->strFDEx.strVar.u2FDMinMaxBoundaryCountThr = 5;
    handle->strFDEx.strVar.u2FDStableDiffLumaThr = 3;
    handle->strFDEx.strVar.u2FDStableDiffOfstThr = 120;
    handle->strFDEx.strVar.u2AEStableCountThr = 0;
    handle->strFDEx.strVar.u2FDAESwitchSmoothCount = 0;
    handle->strFDEx.strVar.u2FDAESwitchSmoothCountThr = 30;
    handle->strFDEx.strVar.bIsFaceEffective = E_MS_FALSE;
    handle->strFDEx.strVar.bIsReachFDMinMaxBoundary = E_MS_FALSE;
    handle->strFDEx.strVar.bIsLockCurYFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsAEStableFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFDAEStableFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFDAETriggerFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFastTriggerFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFaceNumChangeFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFirstStableFDFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFirstFastTriggerFlag = E_MS_FALSE;
    handle->strFDEx.strVar.bIsFastReTriggerEffective = E_MS_FALSE;
    handle->strFDEx.strVar.bIsForceTriggerEffective = E_MS_FALSE;
    handle->strFDEx.strVar.strStableFDInfo.u16MinX = 65535;
    handle->strFDEx.strVar.strStableFDInfo.u16MinY = 65535;
    handle->strFDEx.strVar.strStableFDInfo.u16MaxX = 65535;
    handle->strFDEx.strVar.strStableFDInfo.u16MaxY = 65535;
    handle->strFDEx.strVar.strStableFDInfo.u8Brightness = 255;
    handle->strFDEx.strVar.strStableFDInfo.u32Area = 0;

    handle->u4HDRDynamicRatioTarget[0] = 1024;
    handle->u4HDRDynamicRatioTarget[1] = 1024;
    handle->u4HDRDynamicRatioSmooth[0] = 1024;
    handle->u4HDRDynamicRatioSmooth[1] = 1024;
    handle->u4HDRDynamicRatioTriggerCnt[0] = 0;
    handle->u4HDRDynamicRatioTriggerCnt[1] = 0;

    handle->strCaliData.u4ISO100Gain = 1782;
    handle->strCaliData.u4MinISO = 57;
    handle->strCaliData.i4BVOffset = 13102;
    handle->strCaliData.i4AVOffset = 0;

    handle->strDNDetection.strParam.bEnable = E_MS_FALSE;
    handle->strDNDetection.strParam.s4D2N_BvThd = -30000;
    handle->strDNDetection.strParam.u4N2D_VsbLtScoreThd = 600;
    handle->strDNDetection.strInfo.bDay2Night = E_MS_FALSE;

    handle->strLumaWgt.bEnable = E_MS_FALSE;
    handle->strLumaWgt.WeightLuma = (INTP_LUT){ 6, { 256, 256, 256, 256, 128, 64 }, { 0, 640, 1280, 1920, 2240, 2550 } };
    handle->strLumaWgt.WeightSatCnt = (INTP_LUT){ 4, { 0, 0, 256, 256 }, { 0, 25, 205, 256 } };
    handle->strLumaWgt.u2SatCntThd = 2240;

    handle->strLumaWgtWin.bEnable = E_MS_FALSE;

    handle->strHDRMLDynamicRatio.enOpType = E_OP_TYP_MANUAL;
    handle->strHDRMLDynamicRatio.ExpoRatio = (INTP_LUT){
        9, { 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384 },
        { 2048, 4096, 8192, 16384, 32768, 65536, 131072, 262144, 524288 }
    };
    handle->strHDRMLDynamicRatio.ExpoRatioOffset = (INTP_LUT){ 9, { 20, 40, 80, 160, 240, 320, 400, 480, 560 }, { 2048, 4096, 8192, 16384, 32768, 65536, 131072, 262144, 524288 } };
    handle->strHDRMLDynamicRatio.u2ExpoRatioSensitivity = 99;
    handle->strHDRMLDynamicRatio.u2ExpoRatioTolerance = 3;
    handle->strHDRMLDynamicRatio.ExpoRatioMin = (INTP_LUT){
        16, { 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strHDRMLDynamicRatio.ExpoRatioMax = (INTP_LUT){
        16, { 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288, 524288 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strHDRMLDynamicRatio.enOpTypeShortExpTab = E_OP_TYP_AUTO;
    handle->strHDRMLDynamicRatio.u4ShortShutterMax = handle->AeInitParameter->shutter_max[1];

    handle->strHDRSMDynamicRatio.enOpType = E_OP_TYP_MANUAL;
    handle->strHDRSMDynamicRatio.ExpoRatio = (INTP_LUT){ 9, { 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024 }, { 1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072, 262144 } };
    handle->strHDRSMDynamicRatio.ExpoRatioOffset = (INTP_LUT){ 9, { 10, 20, 40, 80, 160, 240, 320, 400, 560 }, { 1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072, 262144 } };
    handle->strHDRSMDynamicRatio.u2ExpoRatioSensitivity = 99;
    handle->strHDRSMDynamicRatio.u2ExpoRatioTolerance = 3;
    handle->strHDRSMDynamicRatio.ExpoRatioMin = (INTP_LUT){
        16, { 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strHDRSMDynamicRatio.ExpoRatioMax = (INTP_LUT){
        16, { 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144, 262144 },
        { -81920, -71768, -55384, -39000, -22616, -6232, 10152, 26536, 42920, 59304, 75688, 92072, 108456, 124840, 141224, 157608 }
    };
    handle->strHDRSMDynamicRatio.enOpTypeShortExpTab = E_OP_TYP_AUTO;
    handle->strHDRSMDynamicRatio.u4ShortShutterMax = handle->AeInitParameter->shutter_max[2];

    handle->strHDRDynamicRatioInfo.u4ExpoRatio[0] = 1024;
    handle->strHDRDynamicRatioInfo.u4ExpoRatio[1] = 1024;
    handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = E_MS_FALSE;
    handle->strHDRDynamicRatioInfo.IsHDRRatioChange[1] = E_MS_FALSE;

    handle->strPowerLine.strParam.bEnable = E_MS_FALSE;
    handle->strPowerLine.strParam.u2Ratio = 0;
    handle->strPowerLine.strInfo.s2Direction = 0;
    handle->strPowerLine.strInfo.u2IsEffective = 0;
    handle->strPowerLine.strInfo.u4PreShutter = handle->u4InitShutter;

    handle->strAeVerInfo.u4ReleaseDate = 20251124;
    handle->strAeVerInfo.u4ReportID = 0;
    handle->strAeVerInfo.uMajor = 1;
    handle->strAeVerInfo.uMinor = 38;
    handle->strAeVerInfo.uTestVer = 0;
    handle->strAeVerInfo.uReserve = 0;

    handle->strUserParam.strFDAEParam.bEnable = E_MS_FALSE;
    handle->strUserParam.strFDAEParam.uFacetargetY = 46;
    handle->strUserParam.strFDAEParam.uTolerance = 10;
    handle->strUserParam.strFDAEParam.uSpeed = 20;
    handle->strUserParam.strFDAEParam.uFaceChangePcnt = 50;
    handle->strUserParam.strFDAEParam.uEnvChangePcnt = 7;
    handle->strUserParam.strFDAEParam.u2Upper = 900;
    handle->strUserParam.strFDAEParam.u2Lower = 0;
    handle->strUserParam.strFDAEParam_EX.u2DetectEnvChangeRatio = 500;
    handle->strUserParam.strFDAEParam_EX.u2DetectOverExposureDiff = 560;
    handle->strUserParam.strFDAEParam_EX.u2DetectBlackDiff = 360;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedX[0] = 10;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedX[1] = 100;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedX[2] = 100;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedX[3] = 1000;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[0] = 50;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[1] = 50;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[2] = 50;
    handle->strUserParam.strFDAEParam_EX.u2ConvSpeedY[3] = 50;
    handle->strUserParam.strFDAEParam_EX.u2UnStableArea[0] = 100;
    handle->strUserParam.strFDAEParam_EX.u2UnStableArea[1] = 150;
    handle->strUserParam.strFDAEParam_EX.u2UnStableArea[2] = 950;
    handle->strUserParam.strFDAEParam_EX.u2UnStableArea[3] = 850;
    handle->strUserParam.strFDAEParam_EX.uStableXTh_UnStableArea = 20;
    handle->strUserParam.strFDAEParam_EX.uStableYTh_UnStableArea = 50;
    handle->strUserParam.strFDAEParam_EX.uStableXTh = 10;
    handle->strUserParam.strFDAEParam_EX.uStableYTh = 30;
    handle->strUserParam.strFDAEParam_EX.uStableAreaTh = 15;
    handle->strUserParam.strFDAEParam_EX.uStableCnt = 11;
    handle->strUserParam.strFDAEParam_EX.uFaceToNoFaceSpeed = 5;
    handle->strUserParam.strFDAEParam_EX.uCompensationArea = 91;
    handle->strUserParam.strFDAEParam_EX.uCompensationRatio = 5;
    handle->strUserParam.strFDAEParam_EX.uExcludeFaceRatio = 8;

    handle->strExpoTableMode.enOpType = E_OP_TYP_MANUAL;

    if (pStrExpoConv != NULL)
    {
        pStrExpoConv->strPlainExpo.u2FNumx10 = 16;
        pStrExpoConv->strPlainExpo.u4ExpoUSec = 8333;
        pStrExpoConv->strPlainExpo.u4StdISO = 100;
        pStrExpoConv->strPlainExpo.u4LVx10 = 100;
        DRV_CAM_AE_Plain2Apex(pStrExpoConv);
        handle->strApexCurExpo = pStrExpoConv->strApexExpo;
    }
    handle->strApexPreExpo = handle->strApexCurExpo;
    if (pStrExpoConvShort != NULL)
    {
        pStrExpoConvShort->strPlainExpo.u2FNumx10 = 16;
        pStrExpoConvShort->strPlainExpo.u4ExpoUSec = 833;
        pStrExpoConvShort->strPlainExpo.u4StdISO = 100;
        pStrExpoConvShort->strPlainExpo.u4LVx10 = 100;
        DRV_CAM_AE_Plain2Apex(pStrExpoConvShort);
    }
    if (pStrExpoConvVeryShort != NULL)
    {
        pStrExpoConvVeryShort->strPlainExpo.u2FNumx10 = 16;
        pStrExpoConvVeryShort->strPlainExpo.u4ExpoUSec = 83;
        pStrExpoConvVeryShort->strPlainExpo.u4StdISO = 100;
        pStrExpoConvVeryShort->strPlainExpo.u4LVx10 = 100;
        DRV_CAM_AE_Plain2Apex(pStrExpoConvVeryShort);
    }

    CamOsMemset(handle->u4CurYx10, 0, sizeof(handle->u4CurYx10));
    CamOsMemset(handle->u4AvgYx10, 0, sizeof(handle->u4AvgYx10));
    CamOsMemset(handle->uWghts, 0, sizeof(handle->uWghts));
    CamOsMemset(handle->strAEStat.u2Hist, 0, sizeof(handle->strAEStat.u2Hist));
    CamOsMemset(handle->strAEStat.u2HistShort, 0, sizeof(handle->strAEStat.u2HistShort));
    CamOsMemset(handle->strAEStat.u4HistTotalPixel, 0, sizeof(handle->strAEStat.u4HistTotalPixel));
    CamOsMemset(handle->strAEStat.u4HistShortTotalPixel, 0, sizeof(handle->strAEStat.u4HistShortTotalPixel));
    CamOsMemset(handle->strAEStat.u4HistAvgY, 0, sizeof(handle->strAEStat.u4HistAvgY));
    CamOsMemset(handle->strAEStat.u4HistShortAvgY, 0, sizeof(handle->strAEStat.u4HistShortAvgY));
    CamOsMemset(handle->strAEStat.u4FlickerDetectACC, 0, sizeof(handle->strAEStat.u4FlickerDetectACC));
    CamOsMemset(handle->strAEStat.u4FlickerDetectAmp, 0, sizeof(handle->strAEStat.u4FlickerDetectAmp));
    CamOsMemset(handle->strAEStat.u4FlickerExACCCur, 0, sizeof(handle->strAEStat.u4FlickerExACCCur));
    CamOsMemset(handle->strAEStat.u4FlickerExACCRef, 0, sizeof(handle->strAEStat.u4FlickerExACCRef));
    CamOsMemset(&handle->strFDExInfo, 0, sizeof(handle->strFDExInfo));

    for (y = 0; y < 32; y++)
        for (x = 0; x < 32; x++)
            handle->strLumaWgtWin.uWghtsByWin[y * 32 + x] = ((x < handle->strAEStat.strWins[0].NumX) && (y < handle->strAEStat.strWins[0].NumY)) ? 0xFF : 0;

    if (handle->isp_dbg_buf_handle == NULL)
        CamOsPrintf("[Warning] AE Init Parameter - load cfg handle is Null pointer.\r\n");
    else
        DRV_CAM_AE_GetParamFromCfg(handle);

    handle->strPlainLongExpo.u4SensorGain = handle->strPlainLongExpo.u4MinSensorGain;
    handle->strPlainLongExpo.u4ISPGain = handle->strPlainLongExpo.u4MinISPGain;
    handle->strPlainLongExpo.u4SensorUSec = handle->strPlainLongExpo.u4MaxShutter;
    handle->strPlainShortExpo.u4SensorGain = handle->strPlainShortExpo.u4MinSensorGain;
    handle->strPlainShortExpo.u4ISPGain = handle->strPlainShortExpo.u4MinISPGain;
    handle->strPlainShortExpo.u4SensorUSec = handle->strPlainShortExpo.u4MaxShutter;
    handle->strPlainVeryShortExpo.u4SensorGain = handle->strPlainVeryShortExpo.u4MinSensorGain;
    handle->strPlainVeryShortExpo.u4ISPGain = handle->strPlainVeryShortExpo.u4MinISPGain;
    handle->strPlainVeryShortExpo.u4SensorUSec = handle->strPlainVeryShortExpo.u4MaxShutter;

    handle->strUserParam.bIsChanged = E_MS_FALSE;
    handle->strUserParam.bExpModeIsChanged = E_MS_FALSE;
    handle->strUserParam.bExpManualIsChanged = E_MS_FALSE;
    handle->strUserParam.bFDExInfoIsChanged = E_MS_FALSE;
    handle->strUserParam.u4EVCompGrad = handle->u4EVCompGrad;
    handle->strUserParam.i4EVComp = handle->i4EVComp;
    handle->strUserParam.u2ConvOutStableThd = handle->u2ConvOutStableThd;
    handle->strUserParam.u2ConvIntoStableThd = handle->u2ConvIntoStableThd;
    CamOsMemcpy(&handle->strUserParam.strConvRatio, &handle->strConvRatioLut, sizeof(handle->strUserParam.strConvRatio));
    handle->strUserParam.strConvSpeedExParam.bEnable = E_MS_FALSE;
    handle->strUserParam.strConvSpeedExParam.strConvRatio = (INTP_LUT){
        0, { 100, 100, 100, 100, 150, 200, 250, 300, 350, 400, 450, 500, 550, 600, 750, 1000 },
        { 100, 200, 300, 450, 530, 550, 570, 700, 900, 1100, 1400, 1800, 2000, 2400, 2500, 2550 }
    };

    handle->strUserParam.strFlickerEx.bEnable = E_MS_FALSE;
    handle->strUserParam.strFlickerEx.enOpType = E_OP_TYP_MANUAL;
    handle->strUserParam.strFlickerEx.uAmpSensitivity = 100 - handle->strFlickerEx.strParam.uAmpSensitivity;
    handle->strUserParam.strFlickerEx.uScoreThd = handle->strFlickerEx.strParam.uScoreThd;
    handle->strUserParam.strFlickerEx.uRefreshCycles = handle->strFlickerEx.strParam.uRefreshCycles;
    handle->strUserParam.strFlickerEx.uValidTimesThd = handle->strFlickerEx.strParam.uValidTimesThd;
    handle->strUserParam.strFlickerEx.eFlickerType = E_AE_FLICKER_DETECT_60HZ;

    handle->strUserParam.strPlainLongExpo.u2FNx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->strUserParam.strPlainLongExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    handle->strUserParam.strPlainLongExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
    handle->strUserParam.strPlainLongExpo.u4USec = handle->strPlainLongExpo.u4SensorUSec;
    if (pStrExpoConv != NULL)
        handle->strUserParam.strApexLongExpo = pStrExpoConv->strApexExpo;
    handle->strUserParam.strPlainShortExpo.u2FNx10 = handle->strPlainShortExpo.u2Fnx10;
    handle->strUserParam.strPlainShortExpo.u4SensorGain = handle->strPlainShortExpo.u4SensorGain;
    handle->strUserParam.strPlainShortExpo.u4ISPGain = handle->strPlainShortExpo.u4ISPGain;
    handle->strUserParam.strPlainShortExpo.u4USec = handle->strPlainShortExpo.u4SensorUSec;
    if (pStrExpoConvShort != NULL)
        handle->strUserParam.strApexShortExpo = pStrExpoConvShort->strApexExpo;
    handle->strUserParam.strPlainVeryShortExpo.u2FNx10 = handle->strPlainVeryShortExpo.u2Fnx10;
    handle->strUserParam.strPlainVeryShortExpo.u4SensorGain = handle->strPlainVeryShortExpo.u4SensorGain;
    handle->strUserParam.strPlainVeryShortExpo.u4ISPGain = handle->strPlainVeryShortExpo.u4ISPGain;
    handle->strUserParam.strPlainVeryShortExpo.u4USec = handle->strPlainVeryShortExpo.u4SensorUSec;
    if (pStrExpoConvVeryShort != NULL)
        handle->strUserParam.strApexVeryShortExpo = pStrExpoConvVeryShort->strApexExpo;

    DRV_CAM_AE_InitBV(handle);

    handle->strManualLongExp = handle->strUserParam.strApexLongExpo;
    handle->strManualShortExp = handle->strUserParam.strApexShortExpo;
    handle->strManualVeryShortExp = handle->strUserParam.strApexVeryShortExpo;

    handle->strUserParam.eWinWght = handle->strAEStat.eWinWght;
    CamOsMemcpy(handle->strUserParam.uWghts, handle->uWghts, sizeof(handle->strUserParam.uWghts));
    handle->strUserParam.eExpMode = handle->eExpMode;
    CamOsMemcpy(&handle->strUserParam.strAeHdr, &handle->strAeHdrLut, sizeof(handle->strUserParam.strAeHdr));

    handle->strUserParam.strDNDetectionParam = handle->strDNDetection.strParam;
    handle->strUserParam.strLumaWgtParam.bEnable = handle->strLumaWgt.bEnable;
    CamOsMemcpy(&handle->strUserParam.strLumaWgtParam.WeightLuma, &handle->strLumaWgt.WeightLuma, sizeof(handle->strUserParam.strLumaWgtParam.WeightLuma));
    CamOsMemcpy(&handle->strUserParam.strLumaWgtParam.WeightSatCnt, &handle->strLumaWgt.WeightSatCnt, sizeof(handle->strUserParam.strLumaWgtParam.WeightSatCnt));
    handle->strUserParam.strLumaWgtParam.u2SatCntThd = handle->strLumaWgt.u2SatCntThd;
    CamOsMemcpy(&handle->strUserParam.strLumaWgtWinParam, &handle->strLumaWgtWin, sizeof(handle->strUserParam.strLumaWgtWinParam));

    handle->strUserParam.strHDRMLDynamicRatioParam.enOpType = handle->strHDRMLDynamicRatio.enOpType;
    CamOsMemcpy(&handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatio, &handle->strHDRMLDynamicRatio.ExpoRatio, sizeof(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatio));
    CamOsMemcpy(&handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioOffset, &handle->strHDRMLDynamicRatio.ExpoRatioOffset, sizeof(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioOffset));
    CamOsMemcpy(&handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin, &handle->strHDRMLDynamicRatio.ExpoRatioMin, sizeof(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin));
    CamOsMemcpy(&handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMax, &handle->strHDRMLDynamicRatio.ExpoRatioMax, sizeof(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMax));
    handle->strUserParam.strHDRMLDynamicRatioParam.u2ExpoRatioSensitivity = handle->strHDRMLDynamicRatio.u2ExpoRatioSensitivity;
    handle->strUserParam.strHDRMLDynamicRatioParam.u2ExpoRatioTolerance = handle->strHDRMLDynamicRatio.u2ExpoRatioTolerance;
    handle->strUserParam.strHDRMLDynamicRatioParam.enOpTypeShortExpTab = handle->strHDRMLDynamicRatio.enOpTypeShortExpTab;
    handle->strUserParam.strHDRMLDynamicRatioParam.u4ShortShutterMax = handle->strHDRMLDynamicRatio.u4ShortShutterMax;

    handle->strUserParam.strHDRSMDynamicRatioParam.enOpType = handle->strHDRSMDynamicRatio.enOpType;
    CamOsMemcpy(&handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatio, &handle->strHDRSMDynamicRatio.ExpoRatio, sizeof(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatio));
    CamOsMemcpy(&handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioOffset, &handle->strHDRSMDynamicRatio.ExpoRatioOffset, sizeof(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioOffset));
    CamOsMemcpy(&handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin, &handle->strHDRSMDynamicRatio.ExpoRatioMin, sizeof(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin));
    CamOsMemcpy(&handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMax, &handle->strHDRSMDynamicRatio.ExpoRatioMax, sizeof(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMax));
    handle->strUserParam.strHDRSMDynamicRatioParam.u2ExpoRatioSensitivity = handle->strHDRSMDynamicRatio.u2ExpoRatioSensitivity;
    handle->strUserParam.strHDRSMDynamicRatioParam.u2ExpoRatioTolerance = handle->strHDRSMDynamicRatio.u2ExpoRatioTolerance;
    handle->strUserParam.strHDRSMDynamicRatioParam.enOpTypeShortExpTab = handle->strHDRSMDynamicRatio.enOpTypeShortExpTab;
    handle->strUserParam.strHDRSMDynamicRatioParam.u4ShortShutterMax = handle->strHDRSMDynamicRatio.u4ShortShutterMax;

    CamOsMemcpy(&handle->strUserParam.strStrategyExParam, &handle->strStrategyEx, sizeof(handle->strUserParam.strStrategyExParam));
    handle->strUserParam.strPLParam.bEnable = E_MS_FALSE;
    handle->strUserParam.strPLParam.u2Ratio = 0;
    CamOsMemcpy(&handle->strUserParam.strFDExParam, &handle->strFDEx.strParam, sizeof(handle->strUserParam.strFDExParam));
    CamOsMemcpy(&handle->strUserParam.strFDExIIParam, &handle->strFDEx.strIIParam, sizeof(handle->strUserParam.strFDExIIParam));

    handle->u4SensorDelayFrame = 1;
    handle->bUseAWBStatis = E_MS_FALSE;

    handle->strHDRCtrlMode = (MS_SENSOR_SHARE_MODE_TYPE_t *)&handle->AeInputParameter->HDRMode;
    ((MS_U8 *)handle->strHDRCtrlMode)[0] = 1;
    ((MS_U8 *)handle->strHDRCtrlMode)[1] = 0;
    ((MS_U8 *)handle->strHDRCtrlMode)[2] = 1;
    ((MS_U8 *)handle->strHDRCtrlMode)[3] = 0;
    DRV_CAM_AE_GetHdrTypeState(handle);
    DRV_CAM_AE_GetHdrShareTypeMode(handle);
    handle->eHDRCfgType = handle->AeInputParameter->hdrCfgType;

    if (pStrExpoConv != NULL)
        CamOsMemRelease(pStrExpoConv);
    if (pStrExpoConvShort != NULL)
        CamOsMemRelease(pStrExpoConvShort);
    if (pStrExpoConvVeryShort != NULL)
        CamOsMemRelease(pStrExpoConvVeryShort);
}

void DRV_CAM_AE_InitBV(cam_ae_handle_t *handle)
{
    handle->strPlainLongExpo.u4PrevSensorGain = GAIN2SVXBASE(handle->strPlainLongExpo.u4SensorGain);
    handle->strPlainLongExpo.u4PrevSensorUSec = USEC2TVXBASE(handle->strPlainLongExpo.u4SensorUSec);

    handle->u4CurLVx10 = 0;
    handle->strApexCurExpo.f4AVxBASE = FNX102AVXBASE(handle->strPlainLongExpo.u2Fnx10);
    handle->strApexCurExpo.f4TVxBASE = USEC2TVXBASE(handle->strPlainLongExpo.u4SensorUSec);
    handle->strApexCurExpo.f4SSVxBASE = GAIN2SVXBASE(handle->strPlainLongExpo.u4SensorGain);
    handle->strApexCurExpo.f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(handle->strPlainLongExpo.u4ISPGain) - 81920;
    handle->strApexCurExpo.f4BVxBASE = handle->strApexCurExpo.f4AVxBASE + handle->strApexCurExpo.f4TVxBASE - (handle->strApexCurExpo.f4SSVxBASE + handle->strApexCurExpo.f4DSVxBASE);
}
MS_S32 DRV_CAM_AE_GetParamFromCfg(cam_ae_handle_t *handle)
{
    MS_U16 i;
    AE_EXPO_TBL *strCFGPlainTblTemp = CamOsMemCalloc(1, sizeof(AE_EXPO_TBL));

    if (strCFGPlainTblTemp == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        return -1;
    }

    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_HIST_TYPE, &handle->eHistType);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CALI_AVOFFSET, &handle->strCaliData.i4AVOffset);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CALI_BVOFFSET, &handle->strCaliData.i4BVOffset);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CALI_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CALI_MINISO, &handle->strCaliData.u4MinISO);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_DEFAULT_TARGET, &handle->u4Targetx10);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_TARGET_LUT_NUM, &handle->strTargetLut.u2NumOfPoints);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_TARGET_LUT_Y, handle->strTargetLut.i4Y);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_TARGET_LUT_X, handle->strTargetLut.i4X);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_INIT_SHUTTER, &handle->u4InitShutter);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_INIT_GAIN, &handle->u4InitGain);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_INIT_FNUM, &handle->u4InitFNum);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_MIN_FPS, &handle->u4CurFPS);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_SHUTTER_COMP_GAIN, &handle->eShutterCompGain);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_METERING_TYPE, &handle->strAEStat.eWinWght);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_FLICKER_MODE, &handle->eFlickerMode);
    handle->eFlickerMode = E_AE_FLICKER_DISABLE;
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_FLICKER, &handle->eFlicker);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_EVCOMP_GRAD, &handle->u4EVCompGrad);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_EVCOMP, &handle->i4EVComp);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CONV_RATIO_NUM, &handle->strConvRatioLut.u2NumOfPoints);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CONV_RATIO_Y, handle->strConvRatioLut.i4Y);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CONV_RATIO_X, handle->strConvRatioLut.i4X);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CONV_INTO_STABLE_THD, &handle->u2ConvIntoStableThd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_CONV_OUT_STABLE_THD, &handle->u2ConvOutStableThd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_WIN_X_NUM, &handle->strAEStat.strWins[0].NumX);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_WIN_Y_NUM, &handle->strAEStat.strWins[0].NumY);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_EXPO_TBL_NUM, &strCFGPlainTblTemp->u2NumPoints);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_EXPO_TBL, strCFGPlainTblTemp->ExpoTbl);
    DRV_CAM_AE_SetPlainExpTbl(handle, strCFGPlainTblTemp, E_MS_TRUE);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_HDR_SHORT_EXPO_TBL_NUM, &strCFGPlainTblTemp->u2NumPoints);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_HDR_SHORT_EXPO_TBL, strCFGPlainTblTemp->ExpoTbl);
    DRV_CAM_AE_SetPlainShortExpTbl(handle, strCFGPlainTblTemp, E_MS_TRUE);

    strCFGPlainTblTemp->u2NumPoints = 6;
    for (i = 0; i < 6; i++)
    {
        strCFGPlainTblTemp->ExpoTbl[i].u2FNumx10 = 16;
        strCFGPlainTblTemp->ExpoTbl[i].u4USec = (i == 0) ? 30 : 140;
        strCFGPlainTblTemp->ExpoTbl[i].u4TotalGain = (i < 3) ? 1024 : 8192;
        strCFGPlainTblTemp->ExpoTbl[i].u4SensorGain = (i < 3) ? 1024 : 8192;
    }
    DRV_CAM_AE_SetPlainVeryShortExpTbl(handle, strCFGPlainTblTemp, E_MS_TRUE);

    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AE_WEIGHTING_TBL, handle->uWghts);
    CamOsMemRelease(strCFGPlainTblTemp);

    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_Plain2Apex(AE_EV_CONVERSION *pConv)
{
    MS_U32 FNum = pConv->strPlainExpo.u2FNumx10;
    MS_U32 Usec = pConv->strPlainExpo.u4ExpoUSec;
    MS_U32 ISO = pConv->strPlainExpo.u4StdISO;
    MS_U32 LV = pConv->strPlainExpo.u4LVx10;

    double fFNum = FNum;
    double fUsec = ((Usec > 1) ? Usec : 1) / 1000000.0;
    double fISO = ((ISO > 1) ? ISO : 1) / 3.125;
    double fLV = LV;

    MS_FLOAT f4AVxBASE;
    MS_FLOAT f4TVxBASE = -log2(fUsec) * 16384;
    MS_FLOAT f4SVxBASE = log2(fISO) * 16384;
    MS_FLOAT f4BVxBASE = (fLV * 16384 + 5) / 10 - 0x14000;

    fFNum = ((FNum > 1) ? fFNum : 1) / 10.0;
    f4AVxBASE = log2(fFNum) * 16384 * 2 + 0.5;

    pConv->strApexExpo.f4AVxBASE = f4AVxBASE;
    pConv->strApexExpo.f4TVxBASE = f4TVxBASE;
    pConv->strApexExpo.f4SSVxBASE = f4SVxBASE;
    pConv->strApexExpo.f4DSVxBASE = 0;
    pConv->strApexExpo.f4BVxBASE = f4BVxBASE;

    return 0;
}

MS_S32 DRV_CAM_AE_Apex2Plain(AE_EV_CONV *pConv)
{
    MS_FLOAT fAVxBASE = pConv->strApexExpo.f4AVxBASE;
    MS_FLOAT fTVxBASE = pConv->strApexExpo.f4TVxBASE;
    MS_FLOAT fSVxBASE = pConv->strApexExpo.f4SSVxBASE;
    MS_FLOAT fBVxBASE = pConv->strApexExpo.f4BVxBASE;

    pConv->strPlainExpo.u2FNumx10 = pow(2, fAVxBASE / 32768.0) * 10 + 0.5;
    pConv->strPlainExpo.u4ExpoUSec = pow(2, -(fTVxBASE / 16384.0)) * 1000000;
    pConv->strPlainExpo.u4StdISO = pow(2, fSVxBASE / 16384.0) * 3.125;
    pConv->strPlainExpo.u4LVx10 = (fBVxBASE + 0x14000) * 10 / 16384 + 0.5f;

    return 0;
}

MS_S32 DRV_CAM_AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pPlainTbl)
{
    MS_U8 i;

    if ((pApexTbl == NULL) || (pPlainTbl == NULL) || (pPlainTbl->u2NumPoints == 0))
    {
        CamOsPrintf("[%s] NULL pointer: Apex = %p, Cus = %p, u2NumPoints = %hu\n", __FUNCTION__, pApexTbl, pPlainTbl, pPlainTbl ? pPlainTbl->u2NumPoints : 0);
        return -1;
    }

    pApexTbl->u2NumPoints = pPlainTbl->u2NumPoints;

    for (i = 0; i < pPlainTbl->u2NumPoints; i++)
    {
        pApexTbl->Points[i].f4AVxBASE = FNX102AVXBASE(pPlainTbl->ExpoTbl[i].u2FNumx10);
        pApexTbl->Points[i].f4TVxBASE = USEC2TVXBASE(pPlainTbl->ExpoTbl[i].u4USec);
        pApexTbl->Points[i].f4SSVxBASE = GAIN2SVXBASE(pPlainTbl->ExpoTbl[i].u4SensorGain);
        pApexTbl->Points[i].f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(pPlainTbl->ExpoTbl[i].u4TotalGain) - pApexTbl->Points[i].f4SSVxBASE;
        pApexTbl->Points[i].f4BVxBASE = pApexTbl->Points[i].f4AVxBASE + pApexTbl->Points[i].f4TVxBASE - (pApexTbl->Points[i].f4SSVxBASE + pApexTbl->Points[i].f4DSVxBASE);
    }

    pApexTbl->MinBV = pApexTbl->Points[pApexTbl->u2NumPoints - 1];
    pApexTbl->MaxBV = pApexTbl->Points[0];

    return 0;
}

MS_S32 DRV_CAM_AE_MotionDetection(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 DRV_CAM_AE_ProcessAPI(cam_ae_handle_t *handle)
{
    if (handle->strUserParam.bIsChanged == E_MS_TRUE)
    {
        handle->u4EVCompGrad = handle->strUserParam.u4EVCompGrad;
        handle->i4EVComp = handle->strUserParam.i4EVComp;
        memcpy(&handle->strConvRatioLut, &handle->strUserParam.strConvRatio, sizeof(INTP_LUT));
        if (handle->strUserParam.strConvSpeedExParam.bEnable == E_MS_TRUE)
            memcpy(&handle->strConvRatioLut, &handle->strUserParam.strConvSpeedExParam.strConvRatio, sizeof(INTP_LUT));
        handle->u2ConvIntoStableThd = handle->strUserParam.u2ConvIntoStableThd;
        handle->u2ConvOutStableThd = handle->strUserParam.u2ConvOutStableThd;

        handle->strFlickerEx.strParam = handle->strUserParam.strFlickerEx;
        handle->strFlickerEx.strParam.uAmpSensitivity = 100 - handle->strUserParam.strFlickerEx.uAmpSensitivity;
        if (handle->strUserParam.strFlickerEx.bEnable == E_MS_TRUE)
        {
            handle->eFlicker = (handle->strFlickerEx.strParam.eFlickerType == E_AE_FLICKER_DETECT_50HZ) ? E_BANDING_50HZ : E_BANDING_60HZ;
            handle->eFlickerMode = E_AE_FLICKER_MANUAL;
            handle->strFlickerEx.bWaitingEffective = E_MS_FALSE;
            handle->strFlickerEx.uPreFps = 0;
        }
        else
        {
            handle->eFlickerMode = E_AE_FLICKER_DISABLE;
        }

        memcpy(&handle->strStrategyEx, &handle->strUserParam.strStrategyExParam, sizeof(AE_STRATEGYEX_PARAM));

        handle->strAEStat.eWinWght = handle->strUserParam.eWinWght;
        memcpy(handle->uWghts[E_AE_AVERAGE], handle->strUserParam.uWghts[E_AE_AVERAGE], sizeof(handle->uWghts[E_AE_AVERAGE]));
        memcpy(handle->uWghts[E_AE_CENTER_WGHT], handle->strUserParam.uWghts[E_AE_CENTER_WGHT], sizeof(handle->uWghts[E_AE_CENTER_WGHT]));
        memcpy(handle->uWghts[E_AE_SPOT], handle->strUserParam.uWghts[E_AE_SPOT], sizeof(handle->uWghts[E_AE_SPOT]));

        handle->strDNDetection.strParam.bEnable = handle->strUserParam.strDNDetectionParam.bEnable;
        handle->strDNDetection.strParam.s4D2N_BvThd = handle->strUserParam.strDNDetectionParam.s4D2N_BvThd;
        handle->strPowerLine.strParam = handle->strUserParam.strPLParam;
        memcpy(&handle->strLumaWgt, &handle->strUserParam.strLumaWgtParam, sizeof(AE_LUMA_WGT_TYPE_t));

        memcpy(&handle->strLumaWgtWin, &handle->strUserParam.strLumaWgtWinParam, sizeof(handle->strUserParam.strLumaWgtWinParam));
        memcpy(&handle->strFDEx.strParam, &handle->strUserParam.strFDExParam, sizeof(handle->strUserParam.strFDExParam));
        memcpy(&handle->strFDEx.strIIParam, &handle->strUserParam.strFDExIIParam, sizeof(handle->strUserParam.strFDExIIParam));
        memcpy(&handle->strFDEx.strAdvParam, &handle->strUserParam.strFDExAdvParam, sizeof(handle->strUserParam.strFDExAdvParam));
        memcpy(&handle->strHDRMLDynamicRatio, &handle->strUserParam.strHDRMLDynamicRatioParam, sizeof(handle->strUserParam.strHDRMLDynamicRatioParam));
        memcpy(&handle->strHDRSMDynamicRatio, &handle->strUserParam.strHDRSMDynamicRatioParam, sizeof(handle->strUserParam.strHDRSMDynamicRatioParam));

        handle->strUserParam.bIsChanged = E_MS_FALSE;
        handle->bForceReCal = E_MS_TRUE;
    }

    if (handle->strUserParam.bExpModeIsChanged == E_MS_TRUE)
    {
        handle->eExpMode = handle->strUserParam.eExpMode;
        if (handle->eExpMode == E_AE_MODE_M)
            handle->strUserParam.bExpManualIsChanged = E_MS_TRUE;
        handle->strUserParam.bExpModeIsChanged = E_MS_FALSE;
        if ((handle->SyncFrameCnt > 3) && (handle->bOneShotCur == E_MS_FALSE))
            handle->bForceReCal = E_MS_TRUE;
    }

    if (handle->strUserParam.bExpManualIsChanged == E_MS_TRUE)
    {
        handle->strManualLongExp = handle->strUserParam.strApexLongExpo;
        handle->strManualShortExp = handle->strUserParam.strApexShortExpo;
        handle->strManualVeryShortExp = handle->strUserParam.strApexVeryShortExpo;
        handle->strUserParam.bExpManualIsChanged = E_MS_FALSE;
        handle->bForceReCal = E_MS_TRUE;
    }

    if (handle->strUserParam.bFDExInfoIsChanged == E_MS_TRUE)
    {
        memcpy(&handle->strFDExInfo, &handle->strUserParam.strFDExInfo, sizeof(handle->strUserParam.strFDExInfo));
        handle->strUserParam.bFDExInfoIsChanged = E_MS_FALSE;
    }

    return 0;
}

MS_U32 DRV_CAM_AE_FindHistInfo(cam_ae_handle_t *handle)
{
    MS_U32 u4TotalCnt;
    MS_U8 uMaxY;
    MS_CAM_BOOL bMaxY;
    MS_S16 BinIndex;

    for (BinIndex = 127, u4TotalCnt = 0, uMaxY = 0, bMaxY = E_MS_FALSE; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += handle->strAEStat.u2Hist[1][BinIndex];

        if ((bMaxY == E_MS_FALSE) && (handle->strAEStat.u2Hist[1][BinIndex] != 0))
        {
            uMaxY = (BinIndex << 1) + 1;
            bMaxY = E_MS_TRUE;
        }
    }

    handle->uRGBHistMaxY = uMaxY;
    if (u4TotalCnt == 0)
    {
        handle->strAEStat.u4HistTotalPixel[1] = 1;
        CamOsPrintf("[%s][Error] Long Histogram - Total Counts = %5u\n", __FUNCTION__, u4TotalCnt);
    }
    else
    {
        handle->strAEStat.u4HistTotalPixel[1] = u4TotalCnt;
    }

    if (!AE_SHORT_HIST_VALID(handle))
    {
        handle->uRGBHistShortMaxY = 0;
        handle->strAEStat.u4HistShortTotalPixel[1] = 1;
        return 0;
    }

    for (BinIndex = 127, u4TotalCnt = 0, uMaxY = 0, bMaxY = E_MS_FALSE; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += handle->strAEStat.u2HistShort[1][BinIndex];

        if ((bMaxY == E_MS_FALSE) && (handle->strAEStat.u2HistShort[1][BinIndex] != 0))
        {
            uMaxY = (BinIndex << 1) + 1;
            bMaxY = E_MS_TRUE;
        }
    }

    handle->uRGBHistShortMaxY = uMaxY;
    if (u4TotalCnt == 0)
    {
        handle->strAEStat.u4HistShortTotalPixel[1] = 1;
        CamOsPrintf("[%s][Error] Short Histogram - Total Counts = %5u\n", __FUNCTION__, u4TotalCnt);
    }
    else
    {
        handle->strAEStat.u4HistShortTotalPixel[1] = u4TotalCnt;
    }

    return 0;
}

MS_U32 DRV_CAM_AE_FindIRHistInfo(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    ae_handle->strPlainLongExpo.u4HWSensorMinUS = init_param->shutter_min[0];
    ae_handle->strPlainLongExpo.u4HWSensorMaxUS = init_param->shutter_max[0];
    ae_handle->strPlainLongExpo.u4HWSensorMinGain = init_param->sensor_gain_min[0];
    ae_handle->strPlainLongExpo.u4HWSensorMaxGain = init_param->sensor_gain_max[0];
    ae_handle->strPlainLongExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainLongExpo.u4HWSensorShutterStepNS = init_param->shutter_step[0];

    ae_handle->strPlainShortExpo.u4HWSensorMinUS = init_param->shutter_min[1];
    ae_handle->strPlainShortExpo.u4HWSensorMaxUS = init_param->shutter_max[1];
    ae_handle->strPlainShortExpo.u4HWSensorMinGain = init_param->sensor_gain_min[1];
    ae_handle->strPlainShortExpo.u4HWSensorMaxGain = init_param->sensor_gain_max[1];
    ae_handle->strPlainShortExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainShortExpo.u4HWSensorShutterStepNS = init_param->shutter_step[1];

    ae_handle->strPlainVeryShortExpo.u4HWSensorMinUS = init_param->shutter_min[2];
    ae_handle->strPlainVeryShortExpo.u4HWSensorMaxUS = init_param->shutter_max[2];
    ae_handle->strPlainVeryShortExpo.u4HWSensorMinGain = init_param->sensor_gain_min[2];
    ae_handle->strPlainVeryShortExpo.u4HWSensorMaxGain = init_param->sensor_gain_max[2];
    ae_handle->strPlainVeryShortExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainVeryShortExpo.u4HWSensorShutterStepNS = init_param->shutter_step[2];

    return 0;
}

MS_S32 DRV_CAM_AE_CalApexSVforHdrVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SVDiff;
    MS_U32 u4SensorGainOri;
    MS_U32 u4ISPGainOri;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    NumPoints = handle->pAE_GetExpTblMaxIdxVeryShort(handle);
    f4MaxTV = handle->strApexVeryShortExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexVeryShortExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexVeryShortExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4TV = pOutExpoApex->f4TVxBASE;
    u4SensorGainOri = pOutExpo->u4SensorGain;
    u4ISPGainOri = pOutExpo->u4ISPGain;

    if (handle->strManualVeryShortExp.f4SSVxBASE > f4MaxSSV)
        handle->strManualVeryShortExp.f4SSVxBASE = f4MaxSSV;
    else if (handle->strManualVeryShortExp.f4SSVxBASE < f4MinSSV)
        handle->strManualVeryShortExp.f4SSVxBASE = f4MinSSV;
    f4SVDiff = handle->strManualVeryShortExp.f4SSVxBASE + handle->strManualVeryShortExp.f4DSVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
    pOutExpoApex->f4SSVxBASE = handle->strManualVeryShortExp.f4SSVxBASE;
    if (handle->strNextLongExpo.f4DSVxBASE > f4MaxDSV)
        pOutExpoApex->f4DSVxBASE = f4MaxDSV;
    else if (handle->strNextLongExpo.f4DSVxBASE < f4MinDSV)
        pOutExpoApex->f4DSVxBASE = f4MinDSV;
    else
        pOutExpoApex->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
    pOutExpo->u4SensorGain = handle->strUserParam.strPlainVeryShortExpo.u4SensorGain;
    pOutExpo->u4ISPGain = handle->strPlainLongExpo.u4ISPGain;

    f4TV = f4SVDiff + f4TV;
    if (f4TV < f4MinTV)
    {
        f4SVDiff = f4TV - f4MinTV;
        pOutExpoApex->f4TVxBASE = f4MinTV;
        pOutExpo->u4SensorUSec = handle->strPlainVeryShortExpoTbl.ExpoTbl[NumPoints - 1].u4USec;
    }
    else if (f4TV > f4MaxTV)
    {
        f4SVDiff = f4TV - f4MaxTV;
        pOutExpoApex->f4TVxBASE = f4MaxTV;
        pOutExpo->u4SensorUSec = handle->strPlainVeryShortExpoTbl.ExpoTbl[0].u4USec;
    }
    else
    {
        pOutExpoApex->f4TVxBASE = f4TV;
        nDividend = (MS_U64)u4SensorGainOri * pOutExpo->u4SensorUSec * u4ISPGainOri;
        nDivisor = (MS_U64)pOutExpo->u4SensorGain * pOutExpo->u4ISPGain;
        nDivisor = CAM_OS_MAX(nDivisor, 1024);
        pOutExpo->u4SensorUSec = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), handle->strPlainVeryShortExpoTbl.ExpoTbl[0].u4USec);
        f4SVDiff = 0;
    }

    pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
    if (f4SVDiff != 0)
    {
        CamOsPrintf("[%26s] Result : MSV = %8.2f, SVDiff = %8.2f, (Max/Min) - TV = (%8.2f,%8.2f), SSV = (%8.2f,%8.2f), DSV = (%8.2f,%8.2f)\n", "",
                    handle->strNextLongExpo.f4SSVxBASE + handle->strNextLongExpo.f4DSVxBASE, f4SVDiff, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV, f4MaxDSV, f4MinDSV);
        CamOsPrintf("[%26s] Output : AV/TV/SV/BV = %8.2f/%8.2f/%8.2f/%8.2f\n\n", "",
                    pOutExpoApex->f4AVxBASE, pOutExpoApex->f4TVxBASE, pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE, pOutExpoApex->f4BVxBASE);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalApexTVforHdrVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MinSV;
    MS_FLOAT f4MaxSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4TVDiff;
    MS_FLOAT f4SV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdxVeryShort(handle);
    f4MinSSV = handle->strApexVeryShortExpoTbl.Points[0].f4SSVxBASE;
    f4MinDSV = handle->strApexVeryShortExpoTbl.Points[0].f4DSVxBASE;
    f4MinSV = f4MinDSV + f4MinSSV;
    f4MaxBV = handle->strApexVeryShortExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4MaxSSV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MaxDSV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MaxSV = f4MaxDSV + f4MaxSSV;
    f4MaxTV = handle->strApexVeryShortExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4TVxBASE;

    if (handle->strManualVeryShortExp.f4TVxBASE > f4MaxTV)
        handle->strManualVeryShortExp.f4TVxBASE = f4MaxTV;
    else if (handle->strManualVeryShortExp.f4TVxBASE < f4MinTV)
        handle->strManualVeryShortExp.f4TVxBASE = f4MinTV;

    strInputExpo = *pOutExpo;
    f4SV = strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE;

    f4TVDiff = handle->strManualVeryShortExp.f4TVxBASE - strInputExpo.f4TVxBASE;
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff > f4MaxBV + f4MinSV)
        f4TVDiff = f4MaxBV + f4MinSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff < f4MinBV + f4MaxSV)
        f4TVDiff = f4MinBV + f4MaxSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    pOutExpo->f4TVxBASE = strInputExpo.f4TVxBASE + f4TVDiff;

    if (f4TVDiff + f4SV < f4MinSV)
    {
        f4TVDiff = f4TVDiff + f4SV - f4MinSV;
        pOutExpo->f4SSVxBASE = handle->strApexVeryShortExpoTbl.Points[0].f4SSVxBASE;
    }
    else if (f4TVDiff + f4SV > f4MaxSV)
    {
        f4TVDiff = f4TVDiff + f4SV - f4MaxSV;
        pOutExpo->f4SSVxBASE = handle->strApexVeryShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    }
    else if (strInputExpo.f4SSVxBASE + f4TVDiff < f4MinSSV)
    {
        pOutExpo->f4SSVxBASE = f4MinSSV;
        f4TVDiff = pOutExpo->f4SSVxBASE + f4TVDiff - f4MinSSV;
    }
    else if (strInputExpo.f4SSVxBASE + f4TVDiff > f4MaxSSV)
    {
        pOutExpo->f4SSVxBASE = f4MaxSSV;
        f4TVDiff = pOutExpo->f4SSVxBASE + f4TVDiff - f4MaxSSV;
    }
    else
    {
        pOutExpo->f4SSVxBASE = strInputExpo.f4SSVxBASE + f4TVDiff;
        f4TVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4TVDiff != 0)
    {
        CamOsPrintf("[%s]MTV: %8.2f, Max/Min SV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n", __FUNCTION__,
                    handle->strManualLongExp.f4TVxBASE, f4MaxSV, f4MinSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, f4SV,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] TVDiff:%8.2f\n", __FUNCTION__, f4TVDiff);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalIntpApexVeryShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy)
{
    MS_S32 i4X1, i4X2;
    MS_S32 i4BVxBASE;
    MS_U64 u8X1 = 0, u8X2 = 0;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoVeryShortApex = &handle->strCalVeryShortExpo;
    AE_APEX_EXPO *pOutExpoVeryShortApex = &handle->strNextVeryShortExpo;
    AE_EXPOVAL *pOutExpoVeryShortValue = &handle->strPlainVeryShortExpo;

    i4BVxBASE = f4BVxBASE;
    pCalExpoVeryShortApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdxVeryShort(handle, pCalExpoVeryShortApex);

    i4X1 = handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4BVxBASE;
    i4X2 = handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4BVxBASE;
    if (handle->u2DbgLevel & 0x10)
    {
        u8X1 = handle->strPlainVeryShortExpoTbl.TotalE[pCalExpoVeryShortApex->Lower];
        u8X2 = handle->strPlainVeryShortExpoTbl.TotalE[pCalExpoVeryShortApex->Upper];
    }

    pOutExpoVeryShortApex->f4AVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4AVxBASE,
                                          handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4AVxBASE, i4BVxBASE);
    pOutExpoVeryShortApex->f4TVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4TVxBASE,
                                          handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4TVxBASE, i4BVxBASE);
    pOutExpoVeryShortApex->f4SSVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4SSVxBASE,
                                           handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4SSVxBASE, i4BVxBASE);
    pOutExpoVeryShortApex->f4DSVxBASE = IQ_UTILITY_Interp(i4X1, i4X2, handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4DSVxBASE,
                                           handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4DSVxBASE, i4BVxBASE);
    pOutExpoVeryShortApex->f4BVxBASE = f4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u2FNumx10 == handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u2FNumx10)
              && (((handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u4USec == handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4USec)
                   && (handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u4SensorGain == handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4SensorGain))
                  || ((handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u4USec == handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4USec)
                      && (handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4DSVxBASE == handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4DSVxBASE))
                  || ((handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u4SensorGain == handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4SensorGain)
                      && (handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Lower].f4DSVxBASE == handle->strApexVeryShortExpoTbl.Points[pCalExpoVeryShortApex->Upper].f4DSVxBASE)));

    if (bRunNewWay)
    {
        pOutExpoVeryShortValue->u2Fnx10 = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u2FNumx10,
                                                handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u2FNumx10, u8TargetEnergy);
        pOutExpoVeryShortValue->u4SensorUSec = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u4USec,
                                                     handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4USec, u8TargetEnergy);
        pOutExpoVeryShortValue->u4SensorGain = IQ_UTILITY_InterpU64(u8X1, u8X2, handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Lower].u4SensorGain,
                                                     handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4SensorGain, u8TargetEnergy);
        pOutExpoVeryShortValue->u4ISPGain = CamOsMathDivU64(u8TargetEnergy,
                                                        CamOsMathDivU64((MS_U64)pOutExpoVeryShortValue->u4SensorUSec * pOutExpoVeryShortValue->u4SensorGain,
                                                                        pOutExpoVeryShortValue->u2Fnx10 * pOutExpoVeryShortValue->u2Fnx10, &nRemainder),
                                                        &nRemainder);
        pOutExpoVeryShortValue->u4ISPGain = CAM_OS_MAX(pOutExpoVeryShortValue->u4ISPGain,
                                                   CamOsMathDivU64((MS_U64)handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4TotalGain << 10,
                                                                   handle->strPlainVeryShortExpoTbl.ExpoTbl[pCalExpoVeryShortApex->Upper].u4SensorGain, &nRemainder));
    }
    else
    {
        DRV_CAM_AE_ConvertNextExpoToExpoVal(handle, *pOutExpoVeryShortApex, pOutExpoVeryShortValue);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_CalApexTblIdxVeryShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalVeryShortExpoApex)
{
    MS_U8 idx;
    MS_U8 uNumPoints;

    uNumPoints = handle->pAE_GetExpTblMaxIdxVeryShort(handle);

    if (pCalVeryShortExpoApex->i4TargetBV >= handle->strApexVeryShortExpoTbl.Points[0].f4BVxBASE)
    {
        pCalVeryShortExpoApex->Upper = 0;
        pCalVeryShortExpoApex->Lower = 0;
    }
    else if (pCalVeryShortExpoApex->i4TargetBV <= handle->strApexVeryShortExpoTbl.Points[uNumPoints - 1].f4BVxBASE)
    {
        pCalVeryShortExpoApex->Lower = uNumPoints - 1;
        pCalVeryShortExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalVeryShortExpoApex->i4TargetBV < handle->strApexVeryShortExpoTbl.Points[idx].f4BVxBASE)
                && (pCalVeryShortExpoApex->i4TargetBV >= handle->strApexVeryShortExpoTbl.Points[CAM_OS_MIN(idx + 1, 15)].f4BVxBASE))
            {
                pCalVeryShortExpoApex->Upper = idx;
                pCalVeryShortExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s] %4d : BV = %8d, Total Number = %2hu, Upper = %2d(%10.2f), Lower = %2d(%10.2f)\n", __FUNCTION__, __LINE__,
                    pCalVeryShortExpoApex->i4TargetBV, handle->strApexVeryShortExpoTbl.u2NumPoints,
                    pCalVeryShortExpoApex->Upper, handle->strApexVeryShortExpoTbl.Points[CAM_OS_MIN(pCalVeryShortExpoApex->Upper, 15)].f4BVxBASE,
                    pCalVeryShortExpoApex->Lower, handle->strApexVeryShortExpoTbl.Points[CAM_OS_MIN(pCalVeryShortExpoApex->Lower, 15)].f4BVxBASE);
    }

    return 0;
}

static MS_U8 _DRV_CAM_AE_GetExpTblMaxIdxVeryShort(cam_ae_handle_t *handle)
{
    MS_U32 u4NumPoints = handle->strApexVeryShortExpoTbl.u2NumPoints;

    if ((handle->eScene != E_AE_SCENE_FIREWORKS) && (handle->eScene != E_AE_SCENE_NIGHT))
        u4NumPoints -= handle->u4NightSceneExtNum;

    return AE_CLAMP(u4NumPoints, 1, 16);
}

MS_S32 DRV_CAM_AE_SetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl, MS_CAM_BOOL bForceReCal)
{
    MS_U32 u4MaxISPGain = 0;
    MS_U32 u4MinISPGain = 0x40000;
    MS_U32 u4MaxSensorGain = 0;
    MS_U32 u4MinSensorGain = 0x40000;
    MS_U32 u4MaxUSec = 0;
    MS_U32 u4MinUSec = 1000000;
    MS_U32 u4TmpISPGain;
    MS_U16 u2MaxAperture = 220;
    MS_U16 u2MinAperture = 10;
    MS_CAM_BOOL bValidTbl;
    MS_S32 i;
    MS_U64 nRemainder = 0;

    if ((pPlainVeryShortExpoTbl == NULL) || (pPlainVeryShortExpoTbl->u2NumPoints == 0) || (pPlainVeryShortExpoTbl->u2NumPoints > AE_ARRAY_NUM(pPlainVeryShortExpoTbl->ExpoTbl)))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl !!\n", __FUNCTION__);
        return -1;
    }

    for (i = 0; i < pPlainVeryShortExpoTbl->u2NumPoints; i++)
    {
        if (pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] --------------- PlainVeryShortExpoTbl->ExpoTbl[%2d].u4SensorGain = %u(0)!!\n", __FUNCTION__, i, pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainVeryShortExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = CamOsMathDivU64((MS_U64)pPlainVeryShortExpoTbl->ExpoTbl[i].u4TotalGain << 10, pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain, &nRemainder);
        u4TmpISPGain = CAM_OS_MIN(u4TmpISPGain, 0x7fffffff);

        if (u4MaxUSec < pPlainVeryShortExpoTbl->ExpoTbl[i].u4USec)
            u4MaxUSec = pPlainVeryShortExpoTbl->ExpoTbl[i].u4USec;

        if (u4MinUSec >= pPlainVeryShortExpoTbl->ExpoTbl[i].u4USec)
            u4MinUSec = pPlainVeryShortExpoTbl->ExpoTbl[i].u4USec;

        if (u2MaxAperture >= pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MaxAperture = pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u2MinAperture < pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MinAperture = pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u4MaxISPGain < u4TmpISPGain)
            u4MaxISPGain = u4TmpISPGain;

        if (u4MinISPGain >= u4TmpISPGain)
            u4MinISPGain = u4TmpISPGain;

        if (u4MaxISPGain > handle->strPlainVeryShortExpo.u4HWISPMaxGain)
        {
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6u > %6u \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainVeryShortExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainVeryShortExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainVeryShortExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainVeryShortExpoTbl->ExpoTbl[i].u4TotalGain * pPlainVeryShortExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                        (MS_U64)pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if (bForceReCal && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6u/%6u/%6u/%12llu\n", __FUNCTION__, i,
                        pPlainVeryShortExpoTbl->ExpoTbl[i].u2FNumx10, pPlainVeryShortExpoTbl->ExpoTbl[i].u4USec, pPlainVeryShortExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainVeryShortExpoTbl->ExpoTbl[i].u4SensorGain, pPlainVeryShortExpoTbl->TotalE[i]);
    }

    pPlainVeryShortExpoTbl->u4MinISPGain = u4MinISPGain;
    pPlainVeryShortExpoTbl->u4MinSensorGain = u4MinSensorGain;
    pPlainVeryShortExpoTbl->u4MinUSec = u4MinUSec;
    pPlainVeryShortExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainVeryShortExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainVeryShortExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainVeryShortExpo.u4HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainVeryShortExpo.u4HWSensorMaxGain) &&
                (handle->strPlainVeryShortExpo.u4HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainVeryShortExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainVeryShortExpo.u4MinISPGain = u4MinISPGain;
        handle->strPlainVeryShortExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainVeryShortExpo.u4MinSensorGain = u4MinSensorGain;
        handle->strPlainVeryShortExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainVeryShortExpo.u4MinShutter = u4MinUSec;
        handle->strPlainVeryShortExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainVeryShortExpo.u2HWMinAperture = u2MinAperture;
        handle->strPlainVeryShortExpo.u2HWMaxAperture = u2MaxAperture;

        if (bForceReCal && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %u,%u, Min/Max AGain: %u,%u, Min/Max DGain: %u,%u \n", __FUNCTION__,
                        handle->strPlainVeryShortExpo.u2HWMinAperture, handle->strPlainVeryShortExpo.u2HWMaxAperture,
                        handle->strPlainVeryShortExpo.u4MinShutter, handle->strPlainVeryShortExpo.u4MaxShutter,
                        handle->strPlainVeryShortExpo.u4MinSensorGain, handle->strPlainVeryShortExpo.u4MaxSensorGain,
                        handle->strPlainVeryShortExpo.u4MinISPGain, handle->strPlainVeryShortExpo.u4MaxISPGain);

        CamOsMemcpy(&handle->strPlainVeryShortExpoTbl, pPlainVeryShortExpoTbl, sizeof(AE_EXPO_TBL));
        CamOsMemcpy(&handle->strUserParam.strPlainVeryShortExpoTbl, pPlainVeryShortExpoTbl, sizeof(AE_EXPO_TBL));

        DRV_CAM_AE_ConversionExpoTbl(&handle->strApexVeryShortExpoTbl, pPlainVeryShortExpoTbl);

        handle->bForceReCal |= bForceReCal;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%u/%u/%u/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainVeryShortExpo.u4HWSensorMinGain, handle->strPlainVeryShortExpo.u4HWSensorMaxGain,
                handle->strPlainVeryShortExpo.u4HWSensorMinUS, handle->strPlainVeryShortExpo.u4HWSensorMaxUS,
                u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);

    return -1;
}

MS_S32 DRV_CAM_AE_SetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainVeryShortExpo.u4HWSensorMinGain) && (u4SensorGain <= handle->strPlainVeryShortExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainVeryShortExpo.u4HWSensorMinUS) &&
        (u4US <= handle->strPlainVeryShortExpo.u4HWSensorMaxUS))
    {
        MS_U64 u8TotalGain;
        MS_U64 nRemainder = 0;

        handle->strUserParam.strPlainVeryShortExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainVeryShortExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainVeryShortExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainVeryShortExpo.u4USec = u4US;

        handle->strUserParam.strApexVeryShortExpo.f4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexVeryShortExpo.f4TVxBASE = USEC2TVXBASE(u4US);
        u8TotalGain = CamOsMathDivU64((MS_U64)u4ISPGain * u4SensorGain + 512, 1024, &nRemainder);
        handle->strUserParam.strApexVeryShortExpo.f4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexVeryShortExpo.f4DSVxBASE = GAIN2SVXBASE(u8TotalGain) - handle->strUserParam.strApexVeryShortExpo.f4SSVxBASE;
        handle->strUserParam.bExpManualIsChanged = E_MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Short exposure Gain/Shutter Min-Max: %u/%u, %u/%u, SG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainVeryShortExpo.u4HWSensorMinGain, handle->strPlainVeryShortExpo.u4HWSensorMaxGain,
                    handle->strPlainVeryShortExpo.u4HWSensorMinUS, handle->strPlainVeryShortExpo.u4HWSensorMaxUS,
                    u4SensorGain, u4US);
    }

    return 0;
}

MS_S32 DRV_CAM_AE_GetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl)
{
    if (pPlainVeryShortExpoTbl != NULL)
        CamOsMemcpy(pPlainVeryShortExpoTbl, &handle->strUserParam.strPlainVeryShortExpoTbl, sizeof(AE_EXPO_TBL));

    return 0;
}

MS_S32 DRV_CAM_AE_GetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strUserParam.strPlainVeryShortExpo.u2FNx10;
    *u4ISPGain = handle->strUserParam.strPlainVeryShortExpo.u4ISPGain;
    *u4SensorGain = handle->strUserParam.strPlainVeryShortExpo.u4SensorGain;
    *u4US = handle->strUserParam.strPlainVeryShortExpo.u4USec;

    return 0;
}

MS_S32 DRV_CAM_AE_GetCurVeryShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strPlainVeryShortExpo.u2Fnx10;
    *u4SensorGain = handle->strPlainVeryShortExpo.u4SensorGain;
    *u4ISPGain = handle->strPlainVeryShortExpo.u4ISPGain;
    *u4US = handle->strPlainVeryShortExpo.u4SensorUSec;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Very Short Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, *u4US);

    return 0;
}

MS_S32 DRV_CAM_AE_SwitchSmoothExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal, AE_EXPO_VALUE *pExpoParam)
{
    MS_U64 nRemainder = 0;
    MS_U32 u4TotalGain;

    if ((handle->strFDEx.strParam.bEnable == E_MS_FALSE) || (handle->strFDEx.strAdvParam.enSwitchMode == E_FDEX_SWITCH_MODE_DISABLE))
        return 0;

    if (handle->strFDEx.strAdvParam.enSwitchMode == E_FDEX_SWITCH_MODE_KEEP)
    {
        pExpoVal->u4ISPGain = AE_CLAMP(pExpoParam->u4AG, 1024, pExpoVal->u4HWISPMaxGain);
        pExpoVal->u4SensorGain = AE_CLAMP(pExpoParam->u4SG, pExpoVal->u4HWSensorMinGain, pExpoVal->u4HWSensorMaxGain);
        pExpoVal->u4SensorUSec = AE_CLAMP(pExpoParam->u4ST, pExpoVal->u4HWSensorMinUS, pExpoVal->u4HWSensorMaxUS);
        pExpoVal->u2Fnx10 = AE_CLAMP(pExpoParam->u4FNx10, 10, 220);
    }
    else if (handle->strFDEx.strAdvParam.enSwitchMode == E_FDEX_SWITCH_MODE_SMOOTH)
    {
        MS_S32 i4Cnt = handle->strFDEx.strVar.u2FDAESwitchSmoothCount;
        MS_S32 i4Val;

        i4Val = IQ_UTILITY_MinMaxNormalizationS32(i4Cnt, 0, 30, pExpoParam->u4AG, pExpoVal->u4ISPGain);
        pExpoVal->u4ISPGain = (i4Val < 1024) ? 1024 : (((MS_U32)i4Val > pExpoVal->u4HWISPMaxGain) ? pExpoVal->u4HWISPMaxGain : (MS_U32)i4Val);
        i4Val = IQ_UTILITY_MinMaxNormalizationS32(i4Cnt, 0, 30, pExpoParam->u4SG, pExpoVal->u4SensorGain);
        pExpoVal->u4SensorGain = AE_CLAMP((MS_U32)i4Val, pExpoVal->u4HWSensorMinGain, pExpoVal->u4HWSensorMaxGain);
        i4Val = IQ_UTILITY_MinMaxNormalizationS32(i4Cnt, 0, 30, pExpoParam->u4ST, pExpoVal->u4SensorUSec);
        pExpoVal->u4SensorUSec = AE_CLAMP((MS_U32)i4Val, pExpoVal->u4HWSensorMinUS, pExpoVal->u4HWSensorMaxUS);
        i4Val = IQ_UTILITY_MinMaxNormalizationS32(i4Cnt, 0, 30, pExpoParam->u4FNx10, pExpoVal->u2Fnx10);
        pExpoVal->u2Fnx10 = AE_CLAMP(i4Val, 10, 220);
    }

    u4TotalGain = pExpoVal->u4SensorGain * pExpoVal->u4ISPGain;

    pCurExpo->f4TVxBASE = USEC2TVXBASE((MS_FLOAT)pExpoVal->u4SensorUSec);
    pCurExpo->f4SSVxBASE = GAIN2SVXBASE((MS_FLOAT)pExpoVal->u4SensorGain);
    pCurExpo->f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE((MS_FLOAT)CAM_OS_MAX(CamOsMathDivU64(u4TotalGain, 1024, &nRemainder), 1024)) - pCurExpo->f4SSVxBASE;
    pCurExpo->f4AVxBASE = FNX102AVXBASE(pExpoVal->u2Fnx10);
    pCurExpo->f4BVxBASE = pCurExpo->f4AVxBASE + pCurExpo->f4TVxBASE - (pCurExpo->f4SSVxBASE + pCurExpo->f4DSVxBASE);

    return 0;
}

static void AE_ShowHdrDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam, const char *szFunc)
{
    MS_U8 i;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] HDR Dynamic Ratio - Type = %-6s, (Sensitivity,Tolerance) = (%3hu,%3hu)\n", szFunc,
                    (strParam->enOpType == E_OP_TYP_AUTO) ? "AUTO" : "MANUAL", strParam->u2ExpoRatioSensitivity, strParam->u2ExpoRatioTolerance);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  ExpoRatio LUT - Number = %-2hu\n", "", strParam->ExpoRatio.u2NumOfPoints);
    for (i = 0; i < strParam->ExpoRatio.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s  ExpoRatio LUT[%2hhu] - (X,Y) = (%-5d,%-5d)\n", "", i, strParam->ExpoRatio.i4X[i], strParam->ExpoRatio.i4Y[i]);
    }
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  ExpoRatioOffset LUT - Number = %-2hu\n", "", strParam->ExpoRatioOffset.u2NumOfPoints);
    for (i = 0; i < strParam->ExpoRatioOffset.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s  ExpoRatioOffset LUT[%2hhu] - (X,Y) = (%-5d,%-5d)\n", "", i, strParam->ExpoRatioOffset.i4X[i], strParam->ExpoRatioOffset.i4Y[i]);
    }
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  ExpoRatioMin LUT - Number = %-2hu\n", "", strParam->u2ExpoRatio_NodeNum);
    for (i = 0; i < strParam->u2ExpoRatio_NodeNum; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s  ExpoRatioMin LUT[%2hhu] - (X,Y) = (%-7d,%-7d)\n", "", i, strParam->u4ExpoRatio_NodeBV[i], strParam->u4ExpoRatio_Min[i]);
    }
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  ExpoRatioMax LUT - Number = %-2hu\n", "", strParam->u2ExpoRatio_NodeNum);
    for (i = 0; i < strParam->u2ExpoRatio_NodeNum; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s  ExpoRatioMax LUT[%2hhu] - (X,Y) = (%-7d,%-7d)\n", "", i, strParam->u4ExpoRatio_NodeBV[i], strParam->u4ExpoRatio_Max[i]);
    }
}

MS_S32 DRV_CAM_AE_SetDcgEnhanceMode(cam_ae_handle_t *handle, AE_DCG_ENHANCE_MODE *strParam)
{
    handle->bUseAWBStatis = strParam->bEnable;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] DcgEnhanceMode = %5s\n", __FUNCTION__, (strParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_SetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam)
{
    CamOsMemcpy(&handle->strExpoTableMode, strParam, sizeof(AE_EXPO_TABLE_MDOE_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Exposure Table Mode : %6s\n", __FUNCTION__, (handle->strExpoTableMode.enOpType == E_OP_TYP_AUTO) ? "AUTO" : "MANUAL");

    return 0;
}

MS_S32 DRV_CAM_AE_SetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable)
{
    handle->bOneShotCur = *enable;
    handle->bOneShotCtrl = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] FastMode = %5s\n", __FUNCTION__, (handle->bOneShotCur == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_SetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam)
{
    CamOsMemcpy(&handle->strUserParam.strLumaWgtWinParam, strParam, sizeof(AE_LUMA_WGT_WIN_TYPE_t));
    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt Win - Enable   = %-5s\n", __FUNCTION__, (strParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_SetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_SetHdrMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    handle->strUserParam.strHDRMLDynamicRatioParam.enOpType = strParam->enOpType;
    CamOsMemcpy(&handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatio, &strParam->ExpoRatio, sizeof(INTP_LUT));
    CamOsMemcpy(&handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioOffset, &strParam->ExpoRatioOffset, sizeof(INTP_LUT));
    handle->strUserParam.strHDRMLDynamicRatioParam.u2ExpoRatioSensitivity = strParam->u2ExpoRatioSensitivity;
    handle->strUserParam.strHDRMLDynamicRatioParam.u2ExpoRatioTolerance = strParam->u2ExpoRatioTolerance;
    handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin.u2NumOfPoints = strParam->u2ExpoRatio_NodeNum;
    CamOsMemcpy(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin.i4X, strParam->u4ExpoRatio_NodeBV, sizeof(strParam->u4ExpoRatio_NodeBV));
    CamOsMemcpy(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin.i4Y, strParam->u4ExpoRatio_Min, sizeof(strParam->u4ExpoRatio_Min));
    handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMax.u2NumOfPoints = strParam->u2ExpoRatio_NodeNum;
    CamOsMemcpy(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMax.i4X, strParam->u4ExpoRatio_NodeBV, sizeof(strParam->u4ExpoRatio_NodeBV));
    CamOsMemcpy(handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMax.i4Y, strParam->u4ExpoRatio_Max, sizeof(strParam->u4ExpoRatio_Max));
    handle->strUserParam.strHDRMLDynamicRatioParam.enOpTypeShortExpTab = strParam->enOpTypeShortExpTab;
    handle->strUserParam.strHDRMLDynamicRatioParam.u4ShortShutterMax = strParam->u4ShortShutterMax;

    AE_ShowHdrDynamicRatioParam(handle, strParam, __FUNCTION__);

    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_SetHdrSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    handle->strUserParam.strHDRSMDynamicRatioParam.enOpType = strParam->enOpType;
    CamOsMemcpy(&handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatio, &strParam->ExpoRatio, sizeof(INTP_LUT));
    CamOsMemcpy(&handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioOffset, &strParam->ExpoRatioOffset, sizeof(INTP_LUT));
    handle->strUserParam.strHDRSMDynamicRatioParam.u2ExpoRatioSensitivity = strParam->u2ExpoRatioSensitivity;
    handle->strUserParam.strHDRSMDynamicRatioParam.u2ExpoRatioTolerance = strParam->u2ExpoRatioTolerance;
    handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin.u2NumOfPoints = strParam->u2ExpoRatio_NodeNum;
    CamOsMemcpy(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin.i4X, strParam->u4ExpoRatio_NodeBV, sizeof(strParam->u4ExpoRatio_NodeBV));
    CamOsMemcpy(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin.i4Y, strParam->u4ExpoRatio_Min, sizeof(strParam->u4ExpoRatio_Min));
    handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMax.u2NumOfPoints = strParam->u2ExpoRatio_NodeNum;
    CamOsMemcpy(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMax.i4X, strParam->u4ExpoRatio_NodeBV, sizeof(strParam->u4ExpoRatio_NodeBV));
    CamOsMemcpy(handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMax.i4Y, strParam->u4ExpoRatio_Max, sizeof(strParam->u4ExpoRatio_Max));
    handle->strUserParam.strHDRSMDynamicRatioParam.enOpTypeShortExpTab = strParam->enOpTypeShortExpTab;
    handle->strUserParam.strHDRSMDynamicRatioParam.u4ShortShutterMax = strParam->u4ShortShutterMax;

    AE_ShowHdrDynamicRatioParam(handle, strParam, __FUNCTION__);

    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetDcgEnhanceMode(cam_ae_handle_t *handle, AE_DCG_ENHANCE_MODE *strParam)
{
    strParam->bEnable = handle->bUseAWBStatis;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] DcgEnhanceMode = %5s\n", __FUNCTION__, (strParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_GetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam)
{
    CamOsMemcpy(strParam, &handle->strExpoTableMode, sizeof(AE_EXPO_TABLE_MDOE_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Exposure Table Mode : %6s\n", __FUNCTION__, (strParam->enOpType == E_OP_TYP_AUTO) ? "AUTO" : "MANUAL");

    return 0;
}

MS_S32 DRV_CAM_AE_GetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable)
{
    *enable = handle->bOneShotCur;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] FastMode = %5s\n", __FUNCTION__, (handle->bOneShotCur == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_GetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam)
{
    CamOsMemcpy(strParam, &handle->strUserParam.strLumaWgtWinParam, sizeof(AE_LUMA_WGT_WIN_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt Win - Enable   = %-5s\n", __FUNCTION__, (strParam->bEnable == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_GetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return -1;
}

MS_S32 DRV_CAM_AE_GetHdrMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    strParam->enOpType = handle->strUserParam.strHDRMLDynamicRatioParam.enOpType;
    CamOsMemcpy(&strParam->ExpoRatio, &handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatio, sizeof(INTP_LUT));
    CamOsMemcpy(&strParam->ExpoRatioOffset, &handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioOffset, sizeof(INTP_LUT));
    strParam->u2ExpoRatioSensitivity = handle->strUserParam.strHDRMLDynamicRatioParam.u2ExpoRatioSensitivity;
    strParam->u2ExpoRatioTolerance = handle->strUserParam.strHDRMLDynamicRatioParam.u2ExpoRatioTolerance;
    strParam->u2ExpoRatio_NodeNum = handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin.u2NumOfPoints;
    CamOsMemcpy(strParam->u4ExpoRatio_NodeBV, handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin.i4X, sizeof(strParam->u4ExpoRatio_NodeBV));
    CamOsMemcpy(strParam->u4ExpoRatio_Min, handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMin.i4Y, sizeof(strParam->u4ExpoRatio_Min));
    CamOsMemcpy(strParam->u4ExpoRatio_Max, handle->strUserParam.strHDRMLDynamicRatioParam.ExpoRatioMax.i4Y, sizeof(strParam->u4ExpoRatio_Max));
    strParam->enOpTypeShortExpTab = handle->strUserParam.strHDRMLDynamicRatioParam.enOpTypeShortExpTab;
    strParam->u4ShortShutterMax = handle->strUserParam.strHDRMLDynamicRatioParam.u4ShortShutterMax;

    AE_ShowHdrDynamicRatioParam(handle, strParam, __FUNCTION__);

    return 0;
}

MS_S32 DRV_CAM_AE_GetHdrSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    strParam->enOpType = handle->strUserParam.strHDRSMDynamicRatioParam.enOpType;
    CamOsMemcpy(&strParam->ExpoRatio, &handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatio, sizeof(INTP_LUT));
    CamOsMemcpy(&strParam->ExpoRatioOffset, &handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioOffset, sizeof(INTP_LUT));
    strParam->u2ExpoRatioSensitivity = handle->strUserParam.strHDRSMDynamicRatioParam.u2ExpoRatioSensitivity;
    strParam->u2ExpoRatioTolerance = handle->strUserParam.strHDRSMDynamicRatioParam.u2ExpoRatioTolerance;
    strParam->u2ExpoRatio_NodeNum = handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin.u2NumOfPoints;
    CamOsMemcpy(strParam->u4ExpoRatio_NodeBV, handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin.i4X, sizeof(strParam->u4ExpoRatio_NodeBV));
    CamOsMemcpy(strParam->u4ExpoRatio_Min, handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMin.i4Y, sizeof(strParam->u4ExpoRatio_Min));
    CamOsMemcpy(strParam->u4ExpoRatio_Max, handle->strUserParam.strHDRSMDynamicRatioParam.ExpoRatioMax.i4Y, sizeof(strParam->u4ExpoRatio_Max));
    strParam->enOpTypeShortExpTab = handle->strUserParam.strHDRSMDynamicRatioParam.enOpTypeShortExpTab;
    strParam->u4ShortShutterMax = handle->strUserParam.strHDRSMDynamicRatioParam.u4ShortShutterMax;

    AE_ShowHdrDynamicRatioParam(handle, strParam, __FUNCTION__);

    return 0;
}

MS_S32 DRV_CAM_AE_GetHdrDynamicRatioInfo(cam_ae_handle_t *handle, AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *strParamInfo)
{
    CamOsMemcpy(strParamInfo, &handle->strHDRDynamicRatioInfo, sizeof(AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] HDR Dynamic Ratio ML - (Expo Ratio, IsChange) = (%6u,%5s)\n", __FUNCTION__, strParamInfo->u4ExpoRatio[0],
                    (strParamInfo->IsHDRRatioChange[0] == E_MS_TRUE) ? "TRUE" : "FALSE");
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] HDR Dynamic Ratio SM - (Expo Ratio, IsChange) = (%6u,%5s)\n", __FUNCTION__, strParamInfo->u4ExpoRatio[1],
                    (strParamInfo->IsHDRRatioChange[1] == E_MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 DRV_CAM_AE_SetFaceDetectInfo(cam_ae_handle_t *handle, AE_FACE_DETECT_INFO *strFDInfo)
{
    CamOsMemcpy(&handle->strFDInfo, strFDInfo, sizeof(AE_FACE_DETECT_INFO));

    return 0;
}

MS_S32 DRV_CAM_AE_SetFaceDetectParam(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM *strFDParam)
{
    CamOsMemcpy(&handle->strUserParam.strFDAEParam, strFDParam, sizeof(AE_FACE_DETECT_PARAM));
    handle->strFDVar.bFaceConverge = E_MS_FALSE;
    handle->strFDVar.bEnvLock = E_MS_FALSE;
    handle->bFDAEConverge = E_MS_FALSE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetFaceDetectParam(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM *strFDParam)
{
    CamOsMemcpy(strFDParam, &handle->strUserParam.strFDAEParam, sizeof(AE_FACE_DETECT_PARAM));

    return 0;
}

MS_S32 DRV_CAM_AE_SetFaceDetectParamEx(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM_EX *strFDParam_EX)
{
    CamOsMemcpy(&handle->strUserParam.strFDAEParam_EX, strFDParam_EX, sizeof(AE_FACE_DETECT_PARAM_EX));
    handle->strFDVar.bFaceConverge = E_MS_FALSE;
    handle->strFDVar.bEnvLock = E_MS_FALSE;
    handle->bFDAEConverge = E_MS_FALSE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetFaceDetectParamEx(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM_EX *strFDParam_EX)
{
    CamOsMemcpy(strFDParam_EX, &handle->strUserParam.strFDAEParam_EX, sizeof(AE_FACE_DETECT_PARAM_EX));

    return 0;
}

MS_S32 DRV_CAM_AE_SetFDExInfo(cam_ae_handle_t *handle, AE_FD_EX_INFO_TYPE_t *strFDExInfo)
{
    MS_U16 i;

    for (i = strFDExInfo->u2FDNum; i < 4; i++)
        CamOsMemset(&strFDExInfo->stFDCor[i], 0, sizeof(AE_FD_COR_PARAM_t));

    CamOsMemcpy(&handle->strUserParam.strFDExInfo, strFDExInfo, sizeof(AE_FD_EX_INFO_TYPE_t));
    handle->strUserParam.bFDExInfoIsChanged = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetFDExInfo(cam_ae_handle_t *handle, AE_FD_EX_INFO_TYPE_t *strFDExInfo)
{
    CamOsMemcpy(strFDExInfo, &handle->strFDExInfo, sizeof(AE_FD_EX_INFO_TYPE_t));

    return 0;
}

MS_S32 DRV_CAM_AE_SetFDExParam(cam_ae_handle_t *handle, AE_FD_EX_MI_PARAM *strFDExParam)
{
    AE_FD_EX_PARAM *pParam = &handle->strUserParam.strFDExParam;
    MS_U16 i;

    for (i = 0; i < strFDExParam->u2FDConvRatioNum; i++)
    {
        if (strFDExParam->u4FDConvRatioY[i] == 0)
        {
            CamOsPrintf("[%s] ConvSpeed[%2hu] = %4d should no be zero!!\r\n", __FUNCTION__, i, strFDExParam->u4FDConvRatioY[i]);
            return -1;
        }
        if (strFDExParam->u4FDConvRatioY[i] > 1024)
        {
            CamOsPrintf("[%s] ConvSpeed[%2hu] = %4d should <= 1024!!\r\n", __FUNCTION__, i, strFDExParam->u4FDConvRatioY[i]);
            return -1;
        }
    }

    pParam->bEnable = strFDExParam->bEnable;
    pParam->bEnDbgMsg = strFDExParam->bEnDbgMsg;
    pParam->bIgnoreAFStable = strFDExParam->bIgnoreAFStable;
    pParam->uFDCalCycleNum = strFDExParam->uFDCalCycleNum;
    pParam->u2FDStableCountThr = strFDExParam->u2FDStableCountThr;
    pParam->u2FDUnstableCountThr = strFDExParam->u2FDUnstableCountThr;
    pParam->u2FDFastReTriggerCountThr = strFDExParam->u2FDFastReTriggerCountThr;
    pParam->strFDLumaTarget.u2NumOfPoints = strFDExParam->u2FDLumaNodeNum;
    CamOsMemcpy(pParam->strFDLumaTarget.i4Y, strFDExParam->u4FDLumaTarget, sizeof(strFDExParam->u4FDLumaTarget));
    CamOsMemcpy(pParam->strFDLumaTarget.i4X, strFDExParam->u4FDLumaNodeBV, sizeof(strFDExParam->u4FDLumaNodeBV));
    pParam->strFDLumaTolerance.u2NumOfPoints = strFDExParam->u2FDLumaNodeNum;
    CamOsMemcpy(pParam->strFDLumaTolerance.i4Y, strFDExParam->u4FDLumaTolerance, sizeof(strFDExParam->u4FDLumaTolerance));
    CamOsMemcpy(pParam->strFDLumaTolerance.i4X, strFDExParam->u4FDLumaNodeBV, sizeof(strFDExParam->u4FDLumaNodeBV));
    pParam->strFDSceneTargetMin.u2NumOfPoints = strFDExParam->u2FDLumaNodeNum;
    CamOsMemcpy(pParam->strFDSceneTargetMin.i4Y, strFDExParam->u4FDSceneTargetMin, sizeof(strFDExParam->u4FDSceneTargetMin));
    CamOsMemcpy(pParam->strFDSceneTargetMin.i4X, strFDExParam->u4FDLumaNodeBV, sizeof(strFDExParam->u4FDLumaNodeBV));
    pParam->strFDSceneTargetMax.u2NumOfPoints = strFDExParam->u2FDLumaNodeNum;
    CamOsMemcpy(pParam->strFDSceneTargetMax.i4Y, strFDExParam->u4FDSceneTargetMax, sizeof(strFDExParam->u4FDSceneTargetMax));
    CamOsMemcpy(pParam->strFDSceneTargetMax.i4X, strFDExParam->u4FDLumaNodeBV, sizeof(strFDExParam->u4FDLumaNodeBV));
    pParam->strFDConvRatio.u2NumOfPoints = strFDExParam->u2FDConvRatioNum;
    CamOsMemcpy(pParam->strFDConvRatio.i4Y, strFDExParam->u4FDConvRatioY, sizeof(strFDExParam->u4FDConvRatioY));
    CamOsMemcpy(pParam->strFDConvRatio.i4X, strFDExParam->u4FDConvRatioX, sizeof(strFDExParam->u4FDConvRatioX));
    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetFDExParam(cam_ae_handle_t *handle, AE_FD_EX_MI_PARAM *strFDExParam)
{
    AE_FD_EX_PARAM *pParam = &handle->strUserParam.strFDExParam;

    strFDExParam->bEnable = pParam->bEnable;
    strFDExParam->bEnDbgMsg = pParam->bEnDbgMsg;
    strFDExParam->bIgnoreAFStable = pParam->bIgnoreAFStable;
    strFDExParam->uFDCalCycleNum = pParam->uFDCalCycleNum;
    strFDExParam->u2FDStableCountThr = pParam->u2FDStableCountThr;
    strFDExParam->u2FDUnstableCountThr = pParam->u2FDUnstableCountThr;
    strFDExParam->u2FDFastReTriggerCountThr = pParam->u2FDFastReTriggerCountThr;
    strFDExParam->u2FDLumaNodeNum = pParam->strFDLumaTarget.u2NumOfPoints;
    CamOsMemcpy(strFDExParam->u4FDLumaTarget, pParam->strFDLumaTarget.i4Y, sizeof(strFDExParam->u4FDLumaTarget));
    CamOsMemcpy(strFDExParam->u4FDLumaTolerance, pParam->strFDLumaTolerance.i4Y, sizeof(strFDExParam->u4FDLumaTolerance));
    CamOsMemcpy(strFDExParam->u4FDSceneTargetMin, pParam->strFDSceneTargetMin.i4Y, sizeof(strFDExParam->u4FDSceneTargetMin));
    CamOsMemcpy(strFDExParam->u4FDSceneTargetMax, pParam->strFDSceneTargetMax.i4Y, sizeof(strFDExParam->u4FDSceneTargetMax));
    CamOsMemcpy(strFDExParam->u4FDLumaNodeBV, pParam->strFDLumaTarget.i4X, sizeof(strFDExParam->u4FDLumaNodeBV));
    strFDExParam->u2FDConvRatioNum = pParam->strFDConvRatio.u2NumOfPoints;
    CamOsMemcpy(strFDExParam->u4FDConvRatioY, pParam->strFDConvRatio.i4Y, sizeof(strFDExParam->u4FDConvRatioY));
    CamOsMemcpy(strFDExParam->u4FDConvRatioX, pParam->strFDConvRatio.i4X, sizeof(strFDExParam->u4FDConvRatioX));

    return 0;
}

MS_S32 DRV_CAM_AE_SetFDExIIParam(cam_ae_handle_t *handle, AE_FD_EX_II_MI_PARAM *strFDExIIParam)
{
    AE_FD_EX_II_PARAM *pParam = &handle->strUserParam.strFDExIIParam;

    pParam->strFDLumaToleranceOut.u2NumOfPoints = handle->strUserParam.strFDExParam.strFDLumaTolerance.u2NumOfPoints;
    CamOsMemcpy(pParam->strFDLumaToleranceOut.i4Y, strFDExIIParam->u4FDLumaToleranceOut, sizeof(strFDExIIParam->u4FDLumaToleranceOut));
    CamOsMemcpy(pParam->strFDLumaToleranceOut.i4X, handle->strUserParam.strFDExParam.strFDLumaTolerance.i4X, sizeof(pParam->strFDLumaToleranceOut.i4X));
    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetFDExIIParam(cam_ae_handle_t *handle, AE_FD_EX_II_MI_PARAM *strFDExIIParam)
{
    CamOsMemcpy(strFDExIIParam->u4FDLumaToleranceOut, handle->strUserParam.strFDExIIParam.strFDLumaToleranceOut.i4Y, sizeof(strFDExIIParam->u4FDLumaToleranceOut));

    return 0;
}

MS_S32 DRV_CAM_AE_SetFDExAdvParam(cam_ae_handle_t *handle, AE_FD_EX_ADV_MI_PARAM *strFDExAdvParam)
{
    handle->strUserParam.strFDExAdvParam.enSwitchMode = strFDExAdvParam->enSwitchMode;
    CamOsMemcpy(&handle->strUserParam.strFDExAdvParam.strLongParam, &strFDExAdvParam->strLongParam, sizeof(AE_EXPO_VALUE));
    CamOsMemcpy(&handle->strUserParam.strFDExAdvParam.strShortParam, &strFDExAdvParam->strShortParam, sizeof(AE_EXPO_VALUE));
    CamOsMemcpy(&handle->strUserParam.strFDExAdvParam.strVeryShortParam, &strFDExAdvParam->strVeryShortParam, sizeof(AE_EXPO_VALUE));

    CamOsPrintf("[%24s] [%7u] Mode = %d, L Expo - (FN,SG,DG,US) = (%3hu,%7u,%6u,%6u), S Expo - (FN,SG,DG,US) = (%3hu,%7u,%6u,%6u)\r\n", __FUNCTION__, handle->SyncFrameCnt,
                strFDExAdvParam->enSwitchMode, strFDExAdvParam->strLongParam.u4FNx10, strFDExAdvParam->strLongParam.u4SG, strFDExAdvParam->strLongParam.u4AG, strFDExAdvParam->strLongParam.u4ST,
                strFDExAdvParam->strShortParam.u4FNx10, strFDExAdvParam->strShortParam.u4SG, strFDExAdvParam->strShortParam.u4AG, strFDExAdvParam->strShortParam.u4ST);

    handle->strUserParam.bIsChanged = E_MS_TRUE;
    handle->bForceReCal = E_MS_TRUE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetFDExAdvParam(cam_ae_handle_t *handle, AE_FD_EX_ADV_MI_PARAM *strFDExAdvParam)
{
    strFDExAdvParam->enSwitchMode = handle->strUserParam.strFDExAdvParam.enSwitchMode;
    CamOsMemcpy(&strFDExAdvParam->strLongParam, &handle->strUserParam.strFDExAdvParam.strLongParam, sizeof(AE_EXPO_VALUE));
    CamOsMemcpy(&strFDExAdvParam->strShortParam, &handle->strUserParam.strFDExAdvParam.strShortParam, sizeof(AE_EXPO_VALUE));
    CamOsMemcpy(&strFDExAdvParam->strVeryShortParam, &handle->strUserParam.strFDExAdvParam.strVeryShortParam, sizeof(AE_EXPO_VALUE));

    return 0;
}

MS_U32 DRV_CAM_AE_GetVeryShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    return 0;
}

MS_S32 DRV_CAM_AE_GetHdrTypeState(cam_ae_handle_t *handle)
{
    MS_SENSOR_SHARED_MAP_PARAM_t *pShutter = &handle->strHDRCtrlMode->strShutterSharedMap;
    MS_SENSOR_SHARED_MAP_PARAM_t *pGain = &handle->strHDRCtrlMode->strGainSharedMap;

    if ((pGain->u4Ch2Shared != 0) || (pShutter->u4Ch2Shared != 0))
        handle->eHDRType = E_AE_HDR_TYPE_3FRAME;
    else if ((pGain->u4Ch1Shared != 0) || (pShutter->u4Ch1Shared != 0))
        handle->eHDRType = E_AE_HDR_TYPE_2FRAME;
    else
        handle->eHDRType = E_AE_HDR_TYPE_DISABLE;

    return 0;
}

MS_S32 DRV_CAM_AE_GetHdrShareTypeMode(cam_ae_handle_t *handle)
{
    MS_SENSOR_SHARED_MAP_PARAM_t *pShutter = &handle->strHDRCtrlMode->strShutterSharedMap;
    MS_SENSOR_SHARED_MAP_PARAM_t *pGain = &handle->strHDRCtrlMode->strGainSharedMap;
    MS_BOOL bShareShutter = (pShutter->u4Ch0Shared == pShutter->u4Ch1Shared);
    MS_BOOL bShareGain = (pGain->u4Ch0Shared == pGain->u4Ch1Shared);

    if (handle->eHDRType == E_AE_HDR_TYPE_2FRAME)
    {
        if (bShareGain)
            handle->eHDRShareType = bShareShutter ? E_AE_HDR_SHARE_TYPE_DISABLE : E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER;
        else
            handle->eHDRShareType = bShareShutter ? E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHARE_SHUTTER : E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHUTTER;
    }
    else if (handle->eHDRType == E_AE_HDR_TYPE_3FRAME)
    {
        if (bShareGain)
            handle->eHDRShareType = E_AE_HDR_SHARE_TYPE_MAX;
        else
            handle->eHDRShareType = bShareShutter ? E_AE_HDR_SHARE_TYPE_3GAIN_2SHUTTER : E_AE_HDR_SHARE_TYPE_3GAIN_3SHUTTER;
    }
    else
    {
        handle->eHDRShareType = E_AE_HDR_SHARE_TYPE_DISABLE;
    }

    return 0;
}

MS_U32 DRV_CAM_AE_UpdateAWBStatis(cam_ae_handle_t *handle)
{
    MI_ISP_AWB_HW_STATISTICS_t awbData;
    MI_ISP_AWB_HW_STATISTICS_t awbShortData;
    MS_U16 u2AWBBlockIdx;
    MI_S32 ret;

    memset(&awbData, 0, sizeof(awbData));
    memset(&awbShortData, 0, sizeof(awbShortData));

    ret = MI_ISP_AWB_GetAwbHwAvgStats(handle->nDev, handle->nCh, &awbData);
    if (ret != 0)
    {
        handle->bUseAWBStatis = E_MS_FALSE;
        CamOsPrintf("[%s][Error] MI_ISP_AWB_GetAwbHwAvgStats - ret = %x\n", __FUNCTION__, ret);
        return -1;
    }

    memcpy(&handle->strAWBStatis, &awbData, sizeof(awbData));
    CamOsMemset(handle->u2HistAWB, 0, sizeof(handle->u2HistAWB));
    for (u2AWBBlockIdx = 0; u2AWBBlockIdx < awbData.nBlkX * awbData.nBlkY; u2AWBBlockIdx++)
    {
        handle->u2HistAWB[awbData.nAvg[u2AWBBlockIdx].uAvgR >> 1]++;
        handle->u2HistAWB[awbData.nAvg[u2AWBBlockIdx].uAvgG >> 1]++;
        handle->u2HistAWB[awbData.nAvg[u2AWBBlockIdx].uAvgB >> 1]++;
    }

    ret = MI_ISP_AWB_GetAwbHwAvgStatsShort(handle->nDev, handle->nCh, &awbShortData);
    if (ret == 0)
    {
        CamOsMemset(handle->u2HistAWBShort, 0, sizeof(handle->u2HistAWBShort));
        for (u2AWBBlockIdx = 0; u2AWBBlockIdx < awbShortData.nBlkX * awbShortData.nBlkY; u2AWBBlockIdx++)
        {
            handle->u2HistAWBShort[awbShortData.nAvg[u2AWBBlockIdx].uAvgR >> 1]++;
            handle->u2HistAWBShort[awbShortData.nAvg[u2AWBBlockIdx].uAvgG >> 1]++;
            handle->u2HistAWBShort[awbShortData.nAvg[u2AWBBlockIdx].uAvgB >> 1]++;
        }
    }

    return 0;
}

MS_U32 DRV_CAM_AE_CalHistEntropy(cam_ae_handle_t *handle)
{
    MS_U16 *pHist = handle->strAEStat.u2Hist[1];
    MS_U16 *pHistShort = handle->strAEStat.u2HistShort[1];
    MS_S16 histSegmentIdx;
    MS_U16 lutIdx;
    MS_U32 shortMean = 0;
    MS_U16 overExpoCnt;
    MS_U16 totalShortPixel = 0;
    MS_S32 ratioOffset;
    MS_U32 shortExpoDelta;
    MS_U32 u4Ratio;
    MS_U32 u4Exp;
    MS_U16 u2Cnt = 0;
    MS_U16 skipCnt;
    MS_U16 skipTol;
    MS_BOOL skipFlag = 0;

    if ((handle->eHDRCfgType != E_AE_HDR_CFG_TYPE_DCG) && (handle->eHDRCfgType != E_AE_HDR_CFG_TYPE_COMP) && (handle->eHDRCfgType != E_AE_HDR_CFG_TYPE_OFF))
    {
        skipTol = handle->strAEStat.u4HistShortTotalPixel[1] * (100 - handle->strHDRMLDynamicRatio.u2ExpoRatioSensitivity) / 100;
        overExpoCnt = pHist[125] + pHist[126] + pHist[127];

        if (skipTol >= (skipTol >> 1) + overExpoCnt)
        {
            skipFlag = 1;
        }
        else if (overExpoCnt > skipTol)
        {
            totalShortPixel = overExpoCnt - skipTol;
            skipCnt = skipTol;

            for (histSegmentIdx = 127; histSegmentIdx >= 0; histSegmentIdx--)
            {
                if (skipCnt == 0)
                {
                    u2Cnt += pHistShort[histSegmentIdx];
                    shortMean += pHistShort[histSegmentIdx] * (histSegmentIdx * 2 + 1);
                    if (u2Cnt > totalShortPixel)
                    {
                        shortMean -= (histSegmentIdx * 2 + 1) * (u2Cnt - totalShortPixel);
                        u2Cnt = totalShortPixel;
                        break;
                    }
                }
                else if (skipCnt > pHistShort[histSegmentIdx])
                {
                    skipCnt -= pHistShort[histSegmentIdx];
                }
                else
                {
                    u2Cnt += pHistShort[histSegmentIdx] - skipCnt;
                    shortMean += (pHistShort[histSegmentIdx] - skipCnt) * (histSegmentIdx * 2 + 1);
                    skipCnt = 0;
                }
            }
            totalShortPixel = u2Cnt;
        }
    }

    if (handle->u2DbgLevel & 0x2000)
        CamOsPrintf("=============== Frame Counts : %7u ===============\r\n", handle->SyncFrameCnt);
    if (handle->u2DbgLevel & 0x2000)
        CamOsPrintf("Short (Mean, Total, Flag) = (%6u, %6u, %6u)\r\n", shortMean, totalShortPixel, skipFlag);

    if (handle->strHDRMLDynamicRatio.enOpType == E_OP_TYP_AUTO)
    {
        if (shortMean != 0)
        {
            lutIdx = (shortMean + (totalShortPixel >> 1)) / CAM_OS_MAX(totalShortPixel, 1) + 195;
            lutIdx = CAM_OS_MIN(lutIdx, 510);
            u4Exp = g_entropy2Expx1000[lutIdx];
            handle->ratioScale = (100000 + (u4Exp >> 1)) / CAM_OS_MAX(u4Exp, 1);
        }
        else
        {
            handle->ratioScale = skipFlag ? 77 : 100;
        }

        if (shortMean != handle->prevShortHistVal)
        {
            u4Ratio = (handle->u4HDRDynamicRatioSmooth[0] * handle->ratioScale + 50) / 100;
            handle->u4HDRDynamicRatioTarget[0] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);
        }

        shortExpoDelta = (handle->ratioScale < 100) ? (100 - handle->ratioScale) : (handle->ratioScale - 100);
        if (shortExpoDelta >= handle->strHDRMLDynamicRatio.u2ExpoRatioTolerance)
        {
            ratioOffset = IQ_UTILITY_InterpLut(handle->strHDRMLDynamicRatio.ExpoRatioOffset, handle->u4HDRDynamicRatioTarget[0]);
            if (handle->ratioScale < 100)
                ratioOffset = -ratioOffset;
            u4Ratio = handle->u4HDRDynamicRatioSmooth[0] + ratioOffset;
        }
        else
        {
            handle->u4HDRDynamicRatioTarget[0] = handle->u4HDRDynamicRatioSmooth[0];
            u4Ratio = handle->u4HDRDynamicRatioSmooth[0];
        }
    }
    else
    {
        u4Ratio = IQ_UTILITY_InterpLut(handle->strHDRMLDynamicRatio.ExpoRatio, handle->strPlainLongExpo.u4TotalGain);
        u4Ratio = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);
    }

    handle->u4HDRDynamicRatioSmooth[0] = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);

    if ((handle->strHDRMLDynamicRatio.enOpType == E_OP_TYP_MANUAL) || (handle->u4HDRDynamicRatioSmooth[0] <= handle->u4HDRDynamicRatioMin[0])
        || (handle->u4HDRDynamicRatioSmooth[0] >= handle->u4HDRDynamicRatioMax[0]))
    {
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = E_MS_FALSE;
        if (handle->u2DbgLevel & 0x2000)
            CamOsPrintf("[%24s] === 1 === IsHDRRatioChange[ML] = %6s\r\n", __FUNCTION__, "FALSE");
    }
    else if (handle->u4HDRDynamicRatioSmooth[0] < handle->u4HDRDynamicRatioTarget[0])
    {
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = E_MS_TRUE;
        if (handle->u2DbgLevel & 0x2000)
            CamOsPrintf("[%24s] === 2 === IsHDRRatioChange[ML] = %6s\r\n", __FUNCTION__, "TRUE");
    }
    else
    {
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = (handle->u4HDRDynamicRatioSmooth[0] > handle->u4HDRDynamicRatioTarget[0]) ? E_MS_TRUE : E_MS_FALSE;
        if (handle->u2DbgLevel & 0x2000)
            CamOsPrintf("[%24s] === 3 === IsHDRRatioChange[ML] = %6s\r\n", __FUNCTION__, (handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] == E_MS_TRUE) ? "TRUE" : "FALSE");
    }

    if (handle->u2DbgLevel & 0x2000)
        CamOsPrintf("Suggestion Dynamic Ratio = %5u (%5u), RatioScale = %5u\r\n\n", handle->u4HDRDynamicRatioSmooth[0], handle->u4HDRDynamicRatioTarget[0], handle->ratioScale);

    handle->u4HDRDynamicRatioTarget[0] = handle->u4HDRDynamicRatioSmooth[0];
    handle->prevShortHistVal = shortMean;

    return 0;
}

MS_U32 DRV_CAM_AE_UpdateShortExpoTbl(cam_ae_handle_t *handle)
{
    MS_U16 i;
    AE_EXPO_TBL plainLongExpoTbl;
    AE_EXPO_TBL plainShortExpoTbl;
    AE_EXPOVAL *pLong = &handle->strPlainLongExpo;
    AE_EXPOVAL *pShort = &handle->strPlainShortExpo;
    MS_U32 u4ShortShutterMax = pShort->u4HWSensorMaxUS;
    MS_U32 u4SensorGainMax = 1024;
    MS_U32 u4ShutterUnit;
    MS_U32 u4USec;
    MS_U32 u4SensorGain;
    MS_U32 u4Comp;
    MS_U32 u4TotalMax;
    MS_U64 u8ISPGain;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 u8Total;

    u4ShutterUnit = ((handle->u4CurFPS > 3000) ? 990000000 : 990000) / handle->u4CurFPS;

    if (handle->strHDRMLDynamicRatio.enOpTypeShortExpTab == E_OP_TYP_MANUAL)
        u4ShortShutterMax = handle->strHDRMLDynamicRatio.u4ShortShutterMax;
    u4ShortShutterMax = CAM_OS_MAX(u4ShortShutterMax, 1);

    handle->pAE_GetPlainExpTbl(handle, &plainLongExpoTbl);
    CamOsMemset(&plainShortExpoTbl, 0, sizeof(plainShortExpoTbl));

    if (handle->u2DbgLevel & 0x8000)
        CamOsPrintf("======================= FrameCounts = %8u =======================\r\n", handle->SyncFrameCnt);

    for (i = 0; i < plainLongExpoTbl.u2NumPoints; i++)
    {
        if (i == 0)
            plainLongExpoTbl.ExpoTbl[0].u4USec = (handle->u4HDRDynamicRatioSmooth[0] * CAM_OS_MAX(pLong->u4HWSensorMinUS, pShort->u4HWSensorMinUS) + 512) >> 10;
        else
            plainLongExpoTbl.ExpoTbl[i].u4USec = AE_CLAMP(u4ShutterUnit - u4ShortShutterMax, pLong->u4HWSensorMinUS, u4ShutterUnit - pShort->u4HWSensorMaxUS);

        if (handle->u2DbgLevel & 0x8000)
            CamOsPrintf("Long Shutter[%2hu] = %8u(%6u - %6u), Delta Shutter = %4u\r\n", i, plainLongExpoTbl.ExpoTbl[i].u4USec, u4ShutterUnit, u4ShortShutterMax,
                        ((handle->u4CurFPS > 3000) ? 10000000 : 10000) / handle->u4CurFPS);
    }

    if (handle->u2DbgLevel & 0x8000)
        CamOsPrintf("================================== E ==================================\r\n\n");

    for (i = 0; i < plainLongExpoTbl.u2NumPoints; i++)
        u4SensorGainMax = CAM_OS_MAX(u4SensorGainMax, plainLongExpoTbl.ExpoTbl[i].u4SensorGain);
    u4SensorGainMax = AE_CLAMP(u4SensorGainMax, pLong->u4HWSensorMinGain, pLong->u4HWSensorMaxGain);

    plainShortExpoTbl.u2NumPoints = plainLongExpoTbl.u2NumPoints;

    for (i = 0; i < plainLongExpoTbl.u2NumPoints; i++)
    {
        AE_EXPO_POINT *pIn = &plainLongExpoTbl.ExpoTbl[i];
        AE_EXPO_POINT *pOut = &plainShortExpoTbl.ExpoTbl[i];

        u8ISPGain = AE_U32MAX(CamOsMathDivU64((MS_U64)pIn->u4TotalGain << 10, pIn->u4SensorGain, &nRemainder), 1024);

        if (i < 2)
        {
            u4USec = CamOsMathDivU64((MS_U64)pIn->u4USec << 10, handle->u4HDRDynamicRatioSmooth[0], &nRemainder);
            u4USec = AE_CLAMP(u4USec, pShort->u4HWSensorMinUS, u4ShortShutterMax);
            u4SensorGain = pIn->u4SensorGain;
        }
        else
        {
            if ((plainShortExpoTbl.ExpoTbl[1].u4USec * 1024 + (u4ShortShutterMax >> 1)) / u4ShortShutterMax >= 1024)
            {
                u4USec = AE_U32MAX(CamOsMathDivU64((MS_U64)pIn->u4USec << 10, handle->u4HDRDynamicRatioSmooth[0], &nRemainder), pLong->u4HWSensorMinUS);
                u4SensorGain = pIn->u4SensorGain;
            }
            else
            {
                u4USec = AE_U32MAX(u4ShortShutterMax, pLong->u4HWSensorMinUS);
                u4SensorGain = AE_U32MAX(CamOsMathDivU64((MS_U64)plainShortExpoTbl.ExpoTbl[1].u4USec * pIn->u4SensorGain + (u4USec >> 1), u4USec, &nRemainder), pLong->u4HWSensorMinGain);
            }

            if (u4USec < pShort->u4HWSensorMinUS)
            {
                u4Comp = AE_U32MAX(CamOsMathDivU64((MS_U64)u4USec << 10, pShort->u4HWSensorMinUS, &nRemainder), pShort->u4HWSensorMinGain);
                nDividend = (MS_U64)u4SensorGain * u4Comp;
                u4USec = pShort->u4HWSensorMinUS;
                if (CamOsMathDivU64(nDividend, 1024, &nRemainder) < pShort->u4HWSensorMinGain)
                {
                    u8ISPGain *= AE_U32MAX(CamOsMathDivU64(nDividend, pShort->u4HWSensorMinGain, &nRemainder), 1);
                    u4SensorGain = pShort->u4HWSensorMinGain;
                    u4Comp = CamOsMathDivU64(u8ISPGain, 1024, &nRemainder);
                    u8ISPGain = AE_CLAMP(u4Comp, 1024, pShort->u4HWISPMaxGain);
                }
                else
                {
                    u4SensorGain = CamOsMathDivU64(nDividend, 1024, &nRemainder);
                    u4SensorGain = AE_CLAMP(u4SensorGain, pShort->u4HWSensorMinGain, pShort->u4HWSensorMaxGain);
                }
            }
            else if (u4USec > u4ShortShutterMax)
            {
                u4Comp = AE_U32MAX(CamOsMathDivU64((MS_U64)u4USec << 10, u4ShortShutterMax, &nRemainder), pShort->u4HWSensorMinGain);
                nDividend = (MS_U64)u4SensorGain * u4Comp;
                u4USec = u4ShortShutterMax;
                if (CamOsMathDivU64(nDividend, 1024, &nRemainder) > u4SensorGainMax)
                {
                    u8ISPGain *= AE_U32MAX(CamOsMathDivU64(nDividend, u4SensorGainMax, &nRemainder), 1);
                    u4SensorGain = u4SensorGainMax;
                    u4Comp = CamOsMathDivU64(u8ISPGain, 1024, &nRemainder);
                    u8ISPGain = AE_CLAMP(u4Comp, 1024, pShort->u4HWISPMaxGain);
                }
                else
                {
                    u4SensorGain = AE_U32MAX(CamOsMathDivU64(nDividend, 1024, &nRemainder), pShort->u4HWSensorMinGain);
                }
            }
        }

        pOut->u2FNumx10 = AE_FNX10(pIn->u2FNumx10);
        pOut->u4USec = AE_CLAMP(u4USec, pShort->u4HWSensorMinUS, u4ShortShutterMax);

        u8Total = CamOsMathDivU64(u8ISPGain * u4SensorGain, 1024, &nRemainder);
        if (u8Total < pShort->u4HWSensorMinGain)
        {
            pOut->u4TotalGain = pShort->u4HWSensorMinGain;
        }
        else
        {
            MS_U64 u8Max = CamOsMathDivU64((MS_U64)pShort->u4HWSensorMaxGain * pShort->u4HWISPMaxGain, 1024, &nRemainder);

            pOut->u4TotalGain = CAM_OS_MIN(u8Total, u8Max);
        }
        pOut->u4SensorGain = AE_CLAMP(u4SensorGain, pShort->u4HWSensorMinGain, u4SensorGainMax);
    }

    if (plainLongExpoTbl.u2NumPoints > 1)
    {
        for (i = 0; i < 2; i++)
        {
            u4USec = AE_U32MAX(CamOsMathDivU64((MS_U64)plainLongExpoTbl.ExpoTbl[i].u4USec << 10, handle->u4HDRDynamicRatioSmooth[0], &nRemainder), pLong->u4HWSensorMinUS);
            if (u4USec > u4ShortShutterMax)
            {
                u4Comp = CamOsMathDivU64((MS_U64)u4ShortShutterMax * plainLongExpoTbl.ExpoTbl[i].u4USec + (u4USec >> 1), u4USec, &nRemainder);
                plainLongExpoTbl.ExpoTbl[i].u4USec = AE_CLAMP(u4Comp, plainLongExpoTbl.ExpoTbl[0].u4USec, plainLongExpoTbl.ExpoTbl[plainLongExpoTbl.u2NumPoints - 1].u4USec);
            }
        }

        if (plainLongExpoTbl.u2NumPoints > 2)
        {
            u4SensorGain = AE_U32MAX(CamOsMathDivU64((MS_U64)u4ShortShutterMax * plainLongExpoTbl.ExpoTbl[1].u4SensorGain + (plainShortExpoTbl.ExpoTbl[1].u4USec >> 1),
                                                     plainShortExpoTbl.ExpoTbl[1].u4USec, &nRemainder), pLong->u4HWSensorMinGain);
            u8Total = (MS_U64)((plainLongExpoTbl.ExpoTbl[1].u4TotalGain << 10) / plainLongExpoTbl.ExpoTbl[1].u4SensorGain) * u4SensorGain;
            if (u4SensorGain > u4SensorGainMax)
            {
                u4Comp = AE_U32MAX(CamOsMathDivU64(u8Total + (u4SensorGainMax >> 1), u4SensorGainMax, &nRemainder), 1024);
                u4SensorGain = u4SensorGainMax;
                u8Total = (MS_U64)u4Comp * u4SensorGainMax;
            }

            u8Total = CamOsMathDivU64(u8Total, 1024, &nRemainder);
            if (u8Total < pLong->u4HWSensorMinGain)
            {
                u4TotalMax = pLong->u4HWSensorMinGain;
            }
            else
            {
                MS_U64 u8Max = CamOsMathDivU64((MS_U64)pLong->u4HWSensorMaxGain * pLong->u4HWISPMaxGain, 1024, &nRemainder);

                u4TotalMax = CAM_OS_MIN(u8Total, u8Max);
            }
            plainLongExpoTbl.ExpoTbl[2].u4TotalGain = u4TotalMax;
            plainLongExpoTbl.ExpoTbl[2].u4SensorGain = AE_CLAMP(u4SensorGain, pLong->u4HWSensorMinGain, u4SensorGainMax);
        }
    }

    handle->pAE_SetPlainExpTbl(handle, &plainLongExpoTbl, E_MS_FALSE);
    handle->pAE_SetPlainShortExpTbl(handle, &plainShortExpoTbl, E_MS_FALSE);

    return 0;
}

static MS_S32 _DRV_CAM_AE_FDAE(cam_ae_handle_t *handle)
{
    AE_FACE_DETECT_PARAM *pParam = &handle->strUserParam.strFDAEParam;
    AE_FACE_DETECT_PARAM_EX *pParamEx = &handle->strUserParam.strFDAEParam_EX;
    MI_ISP_AE_FDCorParam_t *pFace = handle->strFDInfo.stFDCor;
    AE_FACE_DETECT_VAR *pVar = &handle->strFDVar;
    int i;
    MS_U16 fEnvChangeRatio;
    MS_U16 u2SceneTarget = handle->u4SceneTargetx10;
    MS_U16 u2BlendY;
    MS_U16 u2FacetargetYOri = pParam->uFacetargetY * 10;
    MS_U16 u2FacetargetY;
    MS_U16 u2Tolerance = pParam->uTolerance;
    MS_U16 u2Upper = pParam->u2Upper;
    MS_U16 u2Lower = pParam->u2Lower;
    MS_U16 u2DetectOverExposureDiffEvcomp = pParamEx->u2DetectOverExposureDiff;
    MS_U16 u2DetectBlackDiffEvcomp = pParamEx->u2DetectBlackDiff;
    MS_S32 faceCenterCoorX;
    MS_U16 u16FaceRatio;
    MS_BOOL accFace = E_MS_FALSE;
    MS_BOOL bRestart = E_MS_TRUE;
    MS_BOOL bRatioStable;
    MS_U8 uFaceAreaRatio = 0;
    MS_U8 u8DetectXMove = 0;
    MS_U8 u8DetectYMove = 0;
    MS_U8 uStableCnt = pParamEx->uStableCnt;
    MS_U32 u4Target;
    MS_U32 u4CurYx10;

    if (handle->u4SceneTargetx10 <= u2Lower)
        u2Lower = u2SceneTarget;

    handle->bFDAEStable = E_MS_TRUE;

    if (handle->i4EVComp != 0)
    {
        MS_S32 i4EV = IQ_UTILITY_InterpLut(handle->strEvLut, (handle->i4EVComp << 14) / (MS_S32)handle->u4EVCompGrad);
        MS_U16 u2EVCompTarget = (i4EV * u2SceneTarget + 50) / 100;

        handle->i4EVCompValue = i4EV;
        u2Upper = CAM_OS_MIN((i4EV * (MS_U16)(u2Upper + u2SceneTarget) + 50) / 100, 2550) - u2EVCompTarget;
        u2Lower = u2EVCompTarget - (i4EV * (MS_U16)(u2SceneTarget - u2Lower) + 50) / 100;
        u2FacetargetYOri = (i4EV * u2FacetargetYOri + 50) / 100;
        u2DetectOverExposureDiffEvcomp = (i4EV * u2DetectOverExposureDiffEvcomp + 50) / 100;
        u2DetectBlackDiffEvcomp = (i4EV * u2DetectBlackDiffEvcomp + 50) / 100;
        u2SceneTarget = u2EVCompTarget;
    }

    if (handle->strFDInfo.u4FDInitTarget != 0)
    {
        pVar->u4SceneTargetx10 = handle->strFDInfo.u4FDInitTarget;
        pVar->bInit = E_MS_TRUE;
        pVar->eState = E_FD_SM_REAL_FACE;
        handle->strFDInfo.u4FDInitTarget = 0;
    }

    if (handle->strFDInfo.u2FDNum == 0)
    {
        handle->u16AWBStableCT = 0;
        handle->bFDAEConverge = E_MS_FALSE;
        handle->uFaceChangeCnt = 0;
        handle->uDectFaceOverExposureCnt = 0;
        handle->uDectFaceBlackCnt = 0;
        handle->uDectAWBChangeCnt = 0;
        handle->uEnvChangeCnt = 0;
        handle->u32PreFaceArea = 0;
        handle->u32CurFaceArea = 0;
        handle->u16PreStartX = 0;
        handle->u16PreStartY = 0;
        handle->u16PreEndX = 0;
        handle->u16PreEndY = 0;
        handle->u16CurStartX = 0;
        handle->u16CurStartY = 0;
        handle->u16CurEndX = 0;
        handle->u16CurEndY = 0;
        pVar->bFaceConverge = E_MS_FALSE;
        pVar->bEnvLock = E_MS_FALSE;

        if (pVar->eState != E_FD_SM_NO_FACE)
        {
            pVar->bTargetResume = E_MS_TRUE;

            if ((pVar->u4SceneTargetx10 < (MS_U32)u2SceneTarget + pParamEx->uFaceToNoFaceSpeed)
                && (pVar->u4SceneTargetx10 > (MS_U32)(u2SceneTarget - pParamEx->uFaceToNoFaceSpeed)))
            {
                pVar->bInit = E_MS_FALSE;
                pVar->bTargetResume = E_MS_FALSE;
                pVar->eState = E_FD_SM_NO_FACE;
                pVar->u4SceneTargetx10 = u2SceneTarget;
            }
            else if (pVar->u4SceneTargetx10 > u2SceneTarget)
            {
                pVar->u4SceneTargetx10 -= pParamEx->uFaceToNoFaceSpeed;
            }
            else if (pVar->u4SceneTargetx10 < u2SceneTarget)
            {
                pVar->u4SceneTargetx10 += pParamEx->uFaceToNoFaceSpeed;
            }
            handle->u4SceneTargetx10 = pVar->u4SceneTargetx10;
        }

        return 0;
    }

    u2BlendY = pFace[0].u8Brightness * 10 / handle->strFDInfo.u2FDNum;
    handle->u16BlendY = u2BlendY;

    if (pVar->bTargetResume == E_MS_TRUE)
        pVar->eState = E_FD_SM_NO_FACE;

    if (pVar->eState == E_FD_SM_NO_FACE)
    {
        if (pVar->bInit == E_MS_FALSE)
        {
            pVar->u4SceneTargetx10 = u2SceneTarget;
            pVar->bInit = E_MS_TRUE;
        }
        pVar->eState = E_FD_SM_REAL_FACE;
        pVar->u4CurrYx10 = 0x10000;
        pVar->u2FaceAvgY = 0;
        pVar->u4FrameCount = 0;
        pVar->bFaceConverge = E_MS_FALSE;
        pVar->bTargetResume = E_MS_FALSE;
        pVar->bEnvLock = E_MS_FALSE;
    }
    else if (pVar->eState == E_FD_SM_REAL_FACE)
    {
        u4CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];

        if (pVar->u4CurrYx10 != 0x10000)
        {
            fEnvChangeRatio = 0;
            if (pVar->u4CurrYx10 != 0)
                fEnvChangeRatio = AE_DIFF(pVar->u4CurrYx10, u4CurYx10) * 100 / CAM_OS_MAX((MS_U16)pVar->u4CurrYx10, 1);

            u2FacetargetY = u2FacetargetYOri;
            faceCenterCoorX = (pFace[0].u16MaxX + pFace[0].u16MinX) >> 1;
            if (faceCenterCoorX < 512)
            {
                if (faceCenterCoorX < 511 - pParamEx->uCompensationArea)
                    u2FacetargetY = u2FacetargetYOri - (MS_U16)((MS_U32)(u2FacetargetYOri * (510 - pParamEx->uCompensationArea - faceCenterCoorX) * pParamEx->uCompensationRatio)
                                                                / (510 - pParamEx->uCompensationArea) / 10);
            }
            else if (faceCenterCoorX > 512 + pParamEx->uCompensationArea)
            {
                u2FacetargetY = u2FacetargetYOri - (MS_U16)((MS_U32)(u2FacetargetYOri * (faceCenterCoorX - (512 + pParamEx->uCompensationArea)) * pParamEx->uCompensationRatio)
                                                            / (511 - pParamEx->uCompensationArea) / 10);
            }

            for (i = 0; i < handle->strFDInfo.u2FDNum; i++)
            {
                MS_U8 uXTh = pParamEx->uStableXTh;
                MS_U8 uYTh = pParamEx->uStableYTh;

                if ((pFace[i].u16MinX == handle->u16CurStartX) && (pFace[i].u16MinY == handle->u16CurStartY)
                    && (pFace[i].u16MaxX == handle->u16CurEndX) && (pFace[i].u16MaxY == handle->u16CurEndY))
                {
                    accFace = E_MS_FALSE;
                    continue;
                }

                accFace = E_MS_TRUE;
                handle->u16PreStartX = handle->u16CurStartX;
                handle->u16PreStartY = handle->u16CurStartY;
                handle->u16PreEndX = handle->u16CurEndX;
                handle->u16PreEndY = handle->u16CurEndY;
                handle->u32PreFaceArea = handle->u32CurFaceArea;
                handle->u16CurStartX = pFace[i].u16MinX;
                handle->u16CurStartY = pFace[i].u16MinY;
                handle->u16CurEndX = pFace[i].u16MaxX;
                handle->u16CurEndY = pFace[i].u16MaxY;
                handle->u32CurFaceArea = pFace[i].u32Area;

                if (handle->u32PreFaceArea != 0)
                    uFaceAreaRatio = AE_DIFF(handle->u32PreFaceArea, handle->u32CurFaceArea) * 100 / handle->u32PreFaceArea;

                if ((handle->u16CurStartX < pParamEx->u2UnStableArea[0]) || (handle->u16CurEndX > pParamEx->u2UnStableArea[2])
                    || (handle->u16CurStartY < pParamEx->u2UnStableArea[1]) || (handle->u16CurEndY > pParamEx->u2UnStableArea[3]))
                {
                    uXTh = pParamEx->uStableXTh_UnStableArea;
                    uYTh = pParamEx->uStableYTh_UnStableArea;
                }

                if (((handle->u16CurStartX - handle->u16PreStartX > uXTh) && (handle->u16CurEndX - handle->u16PreEndX > uXTh))
                    || ((handle->u16PreStartX - handle->u16CurStartX > uXTh) && (handle->u16PreEndX - handle->u16CurEndX > uXTh)))
                    u8DetectXMove = 1;

                if (((handle->u16CurStartY - handle->u16PreStartY > uYTh) && (handle->u16CurEndY - handle->u16PreEndY > uYTh))
                    || ((handle->u16PreStartY - handle->u16CurStartY > uYTh) && (handle->u16PreEndY - handle->u16CurEndY > uYTh)))
                    u8DetectYMove = 1;
            }

            u16FaceRatio = 0;
            if (pFace[0].u16MaxY != pFace[0].u16MinY)
                u16FaceRatio = (pFace[0].u16MaxX - pFace[0].u16MinX) * 100 / (pFace[0].u16MaxY - pFace[0].u16MinY);

            if (accFace == E_MS_TRUE)
            {
                bRatioStable = (uFaceAreaRatio <= pParamEx->uStableAreaTh) && (u8DetectXMove == 0) && (u8DetectYMove == 0);

                if (((u2BlendY > u2FacetargetY + pParam->uFaceChangePcnt) || (u2BlendY < u2FacetargetY - pParam->uFaceChangePcnt)) && bRatioStable)
                {
                    if (handle->uFaceChangeCnt <= uStableCnt)
                        handle->uFaceChangeCnt++;
                }
                else
                {
                    handle->uFaceChangeCnt = 0;
                }

                if (pVar->u4SceneTargetx10 > (MS_U32)(u2SceneTarget - u2Lower + 2 * u2Tolerance))
                {
                    if (bRatioStable && (u2BlendY >= u2DetectOverExposureDiffEvcomp) && (u16FaceRatio > handle->u16FaceStableRatio - pParamEx->uExcludeFaceRatio)
                        && (u16FaceRatio < handle->u16FaceStableRatio + pParamEx->uExcludeFaceRatio))
                    {
                        if (handle->uDectFaceOverExposureCnt <= uStableCnt)
                            handle->uDectFaceOverExposureCnt++;
                    }
                    else
                    {
                        handle->uDectFaceOverExposureCnt = 0;
                    }
                }

                if (pVar->u4SceneTargetx10 < (MS_U32)(u2Upper + u2SceneTarget - 2 * u2Tolerance))
                {
                    if (bRatioStable && (u2BlendY <= u2DetectBlackDiffEvcomp) && (u16FaceRatio > handle->u16FaceStableRatio - pParamEx->uExcludeFaceRatio)
                        && (u16FaceRatio < handle->u16FaceStableRatio + pParamEx->uExcludeFaceRatio))
                    {
                        if (handle->uDectFaceBlackCnt <= uStableCnt)
                            handle->uDectFaceBlackCnt++;
                    }
                    else
                    {
                        handle->uDectFaceBlackCnt = 0;
                    }
                }

                handle->uDectAWBChangeCnt = 0;

                if ((fEnvChangeRatio >= pParam->uEnvChangePcnt) || !bRatioStable)
                {
                    if (handle->uEnvChangeCnt <= uStableCnt)
                        handle->uEnvChangeCnt++;
                }
                else
                {
                    handle->uEnvChangeCnt = 0;
                }
            }

            if ((handle->uFaceChangeCnt > uStableCnt)
                && ((handle->uEnvChangeCnt > uStableCnt) || (handle->uDectFaceOverExposureCnt > uStableCnt)
                    || (handle->uDectAWBChangeCnt > uStableCnt) || (handle->uDectFaceBlackCnt > uStableCnt)))
            {
                pVar->bEnvLock = E_MS_FALSE;
                handle->bFDAEConverge = E_MS_FALSE;
            }
            else
            {
                bRestart = E_MS_FALSE;
            }
        }

        if (bRestart)
        {
            handle->uFaceChangeCnt = 0;
            handle->uDectFaceOverExposureCnt = 0;
            handle->uDectFaceBlackCnt = 0;
            handle->uDectAWBChangeCnt = 0;
            handle->uEnvChangeCnt = 0;
            pVar->u2FaceAvgY = u2BlendY;
            pVar->u4FrameCount++;
        }

        if (pVar->u4FrameCount >= 30)
        {
            if (pVar->bFaceConverge == E_MS_TRUE)
                u2Tolerance *= 2;

            u4Target = pVar->u4SceneTargetx10;
            if (pVar->u2FaceAvgY < u2FacetargetYOri - u2Tolerance)
            {
                if (pVar->u2FaceAvgY != 0)
                    u4Target = u4CurYx10 * u2FacetargetYOri / pVar->u2FaceAvgY;

                pVar->bFaceConverge = E_MS_FALSE;
                handle->bFDAEStable = E_MS_FALSE;
                if (u4Target >= (MS_U32)u2Upper + u2SceneTarget)
                {
                    u4Target = (MS_U32)u2Upper + u2SceneTarget;
                    pVar->bFaceConverge = E_MS_TRUE;
                    handle->bFDAEStable = E_MS_TRUE;
                }
            }
            else if (pVar->u2FaceAvgY > u2FacetargetYOri + u2Tolerance)
            {
                if (pVar->u2FaceAvgY != 0)
                    u4Target = u4CurYx10 * u2FacetargetYOri / pVar->u2FaceAvgY;

                pVar->bFaceConverge = E_MS_FALSE;
                handle->bFDAEStable = E_MS_FALSE;
                if (u4Target <= (MS_U32)(u2SceneTarget - u2Lower))
                {
                    u4Target = u2SceneTarget - u2Lower;
                    pVar->bFaceConverge = E_MS_TRUE;
                    handle->bFDAEStable = E_MS_TRUE;
                }
            }
            else
            {
                pVar->bFaceConverge = E_MS_TRUE;
            }
            pVar->u4SceneTargetx10 = u4Target;
        }
    }

    handle->u4SceneTargetx10 = pVar->u4SceneTargetx10;

    return 0;
}

static MS_U8 _DRV_CAM_AE_FdaeExGetIdx(cam_ae_handle_t *handle)
{
    if ((handle->strFDEx.strVar.strStableFDInfo.u16MinX == 0xFFFF) && (handle->strFDEx.strVar.strStableFDInfo.u16MinY == 0xFFFF))
        return handle->strFDEx.strVar.uLumaIdx;

    return handle->strFDEx.strVar.uOfstIdx;
}

static void _DRV_CAM_AE_FdaeExSetStable(cam_ae_handle_t *handle)
{
    CamOsMemcpy(&handle->strFDEx.strVar.strStableFDInfo, &handle->strFDExInfo.stFDCor[_DRV_CAM_AE_FdaeExGetIdx(handle)], sizeof(AE_FD_COR_PARAM_t));
    handle->strFDEx.strVar.strStableFDInfo.u8Brightness = handle->strFDEx.strVar.uFDLumaTarget;
}

static void _DRV_CAM_AE_FdaeExResetFace(cam_ae_handle_t *handle)
{
    handle->strFDEx.strVar.u4FDSceneTarget = handle->u4SceneTargetx10;
    handle->strFDEx.strVar.uLumaIdx = 0;
    handle->strFDEx.strVar.uPreLumaIdx = 0;
    handle->strFDEx.strVar.uOfstIdx = 0;
    handle->strFDEx.strVar.uPreOfstIdx = 0;
    handle->strFDEx.strVar.bIsFirstStableFDFlag = E_MS_FALSE;
    handle->strFDEx.strVar.strStableFDInfo.u32Area = 0;
    handle->strFDEx.strVar.strStableFDInfo.u16MinX = 0xFFFF;
    handle->strFDEx.strVar.strStableFDInfo.u16MinY = 0xFFFF;
    handle->strFDEx.strVar.strStableFDInfo.u16MaxX = 0xFFFF;
    handle->strFDEx.strVar.strStableFDInfo.u16MaxY = 0xFFFF;
    handle->strFDEx.strVar.strStableFDInfo.u8Brightness = 0xFF;
}

static MS_S32 _DRV_CAM_AE_FdaeEx(cam_ae_handle_t *handle)
{
    AE_FD_EX_PARAM *pParam = &handle->strFDEx.strParam;
    __typeof__(handle->strFDEx.strVar) *pVar = &handle->strFDEx.strVar;
    AE_FD_EX_INFO_TYPE_t *pInfo = &handle->strFDExInfo;
    MS_S32 i;
    MS_S32 curYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    MS_S32 aeTargetVal;
    MS_S32 aeStep;
    MS_S32 aeStepRatio;
    MS_U8 bStableFlag;
    MS_BOOL bCandidate;

    handle->u4SceneTargetx10 = IQ_UTILITY_InterpLut(handle->strTargetLut, handle->i4CurBV);

    if (pVar->bIsFirstStableFDFlag == E_MS_FALSE)
    {
        pVar->u4FDSceneTarget = handle->u4SceneTargetx10;
    }
    else
    {
        pVar->uPreLumaIdx = pVar->uLumaIdx;
        pVar->uPreOfstIdx = pVar->uOfstIdx;
        for (i = 0; i < 4; i++)
        {
            pVar->u4FDLumaDiffVal[i] = 0x100;
            pVar->u4FDOfstDiffVal[i] = 0x1000;
        }
        pVar->u4FDLumaDiffMin = 0x100;
        pVar->u4FDOfstDiffMin = 0x1000;

        for (i = 0; (i < pInfo->u2FDNum) && (i < 4); i++)
        {
            pVar->u4FDLumaDiffVal[i] = AE_ABS(pInfo->stFDCor[i].u8Brightness - pVar->strStableFDInfo.u8Brightness);
            pVar->u4FDOfstDiffVal[i] = AE_ABS(pInfo->stFDCor[i].u16MinX - pVar->strStableFDInfo.u16MinX)
                                       + AE_ABS(pInfo->stFDCor[i].u16MinY - pVar->strStableFDInfo.u16MinY);

            if (pParam->bEnDbgMsg)
                CamOsPrintf("[0-0  ] - FDNum[%2d] = %3hhu, diff - (luma, offset) = (%3d, %4d)\r\n", i, pInfo->stFDCor[i].u8Brightness, pVar->u4FDLumaDiffVal[i], pVar->u4FDOfstDiffVal[i]);

            if (pVar->u4FDLumaDiffVal[i] <= pVar->u4FDLumaDiffMin)
            {
                pVar->u4FDLumaDiffMin = pVar->u4FDLumaDiffVal[i];
                pVar->uLumaIdx = i;
            }
            if (pVar->u4FDOfstDiffVal[i] <= pVar->u4FDOfstDiffMin)
            {
                pVar->u4FDOfstDiffMin = pVar->u4FDOfstDiffVal[i];
                pVar->uOfstIdx = i;
            }
        }
    }

    if (pParam->bEnDbgMsg)
    {
        CamOsPrintf("[0-1  ] - FDNum (Cur, Stable) = (%2hu, %2hu), Effe (Face, Fast, Force) = (%hhu,%hhu,%hhu), FastTrig = %hhu, FirstStbFlag = %hhu, Stb (FD, AE) = (%hhu, %hhu)\r\n",
                    pInfo->u2FDNum, pVar->u2StableFDNum, pVar->bIsFaceEffective, pVar->bIsFastReTriggerEffective, pVar->bIsForceTriggerEffective, pVar->bIsFastTriggerFlag,
                    pVar->bIsFirstStableFDFlag, pVar->bIsFDAEStableFlag, pVar->bIsAEStableFlag);
        CamOsPrintf("[0-2  ] - (FdStbCnt, Thr) = (%3hu, %3hu), (FdUnStbCnt, Thr) = (%3hu, %3hu), (FdNumChangeCnt, Thr) = (%3hu, %3hu)\r\n", pVar->u2FDStableCount, pParam->u2FDStableCountThr,
                    pVar->u2FDUnstableCount, pParam->u2FDUnstableCountThr, pVar->u2FDNumChangeCount, pParam->u2FDUnstableCountThr);
        if ((pVar->strStableFDInfo.u16MinX == 0xFFFF) && (pVar->strStableFDInfo.u16MinY == 0xFFFF))
            CamOsPrintf("[0-3  ] - (FDNum, luma_idx, pre) = (%2hu, %2d, %2d), (CurLuma, StableFDLuma) = (%3hhu, %3hhu)\r\n", pInfo->u2FDNum, pVar->uLumaIdx, pVar->uPreLumaIdx,
                        pInfo->stFDCor[pVar->uLumaIdx].u8Brightness, pVar->strStableFDInfo.u8Brightness);
        else
            CamOsPrintf("[0-4  ] - (FDNum, ofst_idx, pre) = (%2hu, %2d, %2d), (CurOfst, StableFDOfst) = [(%4hu, %4hu),(%4hu, %4hu)]\r\n", pInfo->u2FDNum, pVar->uOfstIdx, pVar->uPreOfstIdx,
                        pInfo->stFDCor[pVar->uOfstIdx].u16MinX, pInfo->stFDCor[pVar->uOfstIdx].u16MinY, pVar->strStableFDInfo.u16MinX, pVar->strStableFDInfo.u16MinY);
        CamOsPrintf("[0-6  ] - CurY (AE, FD) = (%4u, %4hu)\r\n", handle->u4CurYx10[0][handle->uCurYSyncIdx], pInfo->stFDCor[_DRV_CAM_AE_FdaeExGetIdx(handle)].u8Brightness);
    }

    if ((pInfo->u2FDNum != 0) && ((pVar->u2StableFDNum == 0) || (pVar->u2StableFDNum == pInfo->u2FDNum)))
    {
        pVar->u2FaceLuma = pInfo->stFDCor[_DRV_CAM_AE_FdaeExGetIdx(handle)].u8Brightness;
        pVar->uFDLumaTarget = IQ_UTILITY_InterpLut(pParam->strFDLumaTarget, handle->i4CurBV);
        pVar->uFDLumaTolerance = IQ_UTILITY_InterpLut(pParam->strFDLumaTolerance, handle->i4CurBV);
        pVar->uFDLumaToleranceOut = IQ_UTILITY_InterpLut(handle->strFDEx.strIIParam.strFDLumaToleranceOut, handle->i4CurBV);
        pVar->u2FDMinTarget = IQ_UTILITY_InterpLut(pParam->strFDSceneTargetMin, handle->i4CurBV);
        pVar->u2FDMaxTarget = IQ_UTILITY_InterpLut(pParam->strFDSceneTargetMax, handle->i4CurBV);

        if (pParam->bEnDbgMsg)
            CamOsPrintf("[0-5  ] - CurY (AE, FD) = (%4u, %4hu)\r\n", handle->u4CurYx10[0][handle->uCurYSyncIdx], pVar->u2FaceLuma);

        if (pVar->bIsFaceEffective == E_MS_FALSE)
        {
            bCandidate = E_MS_TRUE;
            bStableFlag = E_MS_TRUE;

            if (handle->bStable == E_MS_TRUE)
            {
                MS_BOOL bOfst = (pVar->u4FDOfstDiffMin > pVar->u2FDStableDiffOfstThr);
                MS_BOOL bLuma = (pVar->u4FDLumaDiffVal[pVar->uOfstIdx] <= pVar->u2FDStableDiffLumaThr);

                bCandidate = (pParam->eOpMode == E_FDAE_EX_OP_MODE_ADV) ? !(bOfst || bLuma) : !(bOfst && bLuma);
                if (!bCandidate)
                    bStableFlag = (pVar->bIsFirstStableFDFlag == E_MS_FALSE);
            }

            if (pVar->u2FDStableCount < pParam->u2FDStableCountThr)
            {
                pVar->u2FDStableCount = bStableFlag ? (pVar->u2FDStableCount + 1) : 0;
                if (pParam->bEnDbgMsg)
                    CamOsPrintf((handle->bStable == E_MS_TRUE) ? "[1-2  ] -   Face candidate, FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d), (Ofst,Thr) = (%4d, %4hu), (Luma,Thr) = (%4d, %4hu)\r\n"
                                                               : "[1-1  ] -   Face candidate, FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d), (Ofst,Thr) = (%4d, %4hu), (Luma,Thr) = (%4d, %4hu)\r\n",
                                pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective,
                                pVar->u4FDOfstDiffMin, pVar->u2FDStableDiffOfstThr, pVar->u4FDLumaDiffVal[pVar->uOfstIdx], pVar->u2FDStableDiffLumaThr);
            }
            else
            {
                pVar->u2FDUnstableCount = 0;
                pVar->u2FDNumChangeCount = 0;
                pVar->bIsFaceEffective = E_MS_TRUE;
                pVar->u2FDFastReTriggerCount = 0;
                if (pParam->bEnDbgMsg)
                    CamOsPrintf("[1-3  ] -  NoFace --> Face, FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d)\r\n",
                                pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
            }

            if (pVar->bIsFirstFastTriggerFlag == E_MS_FALSE)
            {
                if (pVar->u2FDFastTriggerCount == 0)
                {
                    if (bStableFlag)
                        pVar->u2FDFastTriggerCount = 1;
                }
                else
                {
                    pVar->u2FDUnstableCount = 0;
                    pVar->u2FDNumChangeCount = 0;
                    pVar->u2FDFastTriggerCount = 0;
                    pVar->bIsFaceEffective = E_MS_TRUE;
                    pVar->bIsFastTriggerFlag = E_MS_TRUE;
                }
            }
        }
        else
        {
            pVar->u2FDUnstableCount = 0;
            pVar->u2FDNumChangeCount = 0;
            pVar->u2FDFastTriggerCount = 0;
            if (pParam->bEnDbgMsg)
                CamOsPrintf("[1-4  ] - NoFace candidate, FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d)\r\n",
                            pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
        }

        if (pParam->bEnDbgMsg)
            CamOsPrintf("[1-4  ] - FDNum (Cur, Stable) = (%2hu, %2hu), Effe (Face, Fast, Force) = (%hhu,%hhu,%hhu), FastTrig = %hhu, FirstFastTrig = %hhu, FirstStbFlag = %hhu, Stb (FD, AE) = (%hhu, %hhu)\r\n",
                        pInfo->u2FDNum, pVar->u2StableFDNum, pVar->bIsFaceEffective, pVar->bIsFastReTriggerEffective, pVar->bIsForceTriggerEffective, pVar->bIsFastTriggerFlag,
                        pVar->bIsFirstFastTriggerFlag, pVar->bIsFirstStableFDFlag, pVar->bIsFDAEStableFlag, pVar->bIsAEStableFlag);

        if ((pVar->bIsFaceEffective == E_MS_TRUE) || (pVar->bIsFastTriggerFlag == E_MS_TRUE) || (pVar->bIsForceTriggerEffective == E_MS_TRUE))
        {
            aeStepRatio = ((pVar->u2FaceLuma >> 1) + pVar->uFDLumaTarget * 1024) / CAM_OS_MAX(pVar->u2FaceLuma, 1);

            if (pParam->bEnDbgMsg)
            {
                CamOsPrintf("[1-5  ] - FaceLuma = %3hu, FaceLumaTarget = %3hhu, step = %4d, CurYx10 = %4d\r\n", pVar->u2FaceLuma, pVar->uFDLumaTarget, aeStepRatio, curYx10);
                CamOsPrintf("[1-5  ] - (IsAFStable, IgnoreAFStable) = (%d, %d)\r\n", pInfo->uIsAFStable, pParam->bIgnoreAFStable);
            }

            if ((pInfo->uIsAFStable == E_MS_TRUE) || (pParam->bIgnoreAFStable == E_MS_TRUE))
            {
                aeTargetVal = (MS_U32)(aeStepRatio * curYx10) >> 10;
                aeTargetVal = CAM_OS_MAX(aeTargetVal, pVar->u2FDMinTarget);
                aeTargetVal = CAM_OS_MIN(aeTargetVal, pVar->u2FDMaxTarget);
                aeStep = aeTargetVal - curYx10;
                aeTargetVal = curYx10 + ((aeStep * 1024) >> 10);
                aeTargetVal = CAM_OS_MAX(aeTargetVal, pVar->u2FDMinTarget);
                aeTargetVal = CAM_OS_MIN(aeTargetVal, pVar->u2FDMaxTarget);

                if ((aeTargetVal != pVar->u2FDMinTarget) && (aeTargetVal != pVar->u2FDMaxTarget))
                {
                    pVar->u2FDMinMaxBoundaryCount = 0;
                    if (pParam->bEnDbgMsg)
                        CamOsPrintf("[1-6-1] - FD SceneTarget\r\n");
                }
                else if (pVar->bIsReachFDMinMaxBoundary == E_MS_FALSE)
                {
                    pVar->u2FDMinMaxBoundaryCount++;
                    if (pParam->bEnDbgMsg)
                        CamOsPrintf("[1-6-2] - FD SceneTarget\r\n");
                }
                else if (pParam->bEnDbgMsg)
                {
                    CamOsPrintf("[1-6-3] - FD SceneTarget\r\n");
                }

                pVar->u4FDSceneTarget = aeTargetVal;
                pVar->u2StableFDNum = pInfo->u2FDNum;
                if (pVar->bIsFastTriggerFlag != E_MS_FALSE)
                {
                    pVar->bIsFastTriggerFlag = E_MS_FALSE;
                    pVar->u2FDFastReTriggerCount = 0;
                    pVar->bIsFastReTriggerEffective = E_MS_TRUE;
                }
                if (pVar->bIsFirstFastTriggerFlag == E_MS_FALSE)
                {
                    pVar->u2FDFastTriggerCount = 0;
                    pVar->bIsFirstFastTriggerFlag = E_MS_TRUE;
                }
                if (pVar->bIsFirstStableFDFlag == E_MS_FALSE)
                    pVar->bIsFirstStableFDFlag = E_MS_TRUE;

                _DRV_CAM_AE_FdaeExSetStable(handle);
            }
            else if (pParam->bEnDbgMsg)
            {
                CamOsPrintf("[1-6-4] - Normal SceneTarget, wait for AF stable!\r\n");
            }
        }
        else if (pParam->bEnDbgMsg)
        {
            CamOsPrintf("[1-7-1] - Wait for Face is effective = %5s or Face fast trigger = %5s or Face force trigger = %5s.\r\n", "FALSE", "FALSE", "FALSE");
            CamOsPrintf("[1-7-2] - Wait for FDAE is stable = %5s, AE is stable = %5s.\r\n", (pVar->bIsFDAEStableFlag == E_MS_TRUE) ? "TRUE" : "FALSE",
                        (pVar->bIsAEStableFlag == E_MS_TRUE) ? "TRUE" : "FALSE");
        }
    }
    else
    {
        pVar->u2FDMinMaxBoundaryCount = 0;
        pVar->u2FDStableCount = 0;

        if (pInfo->u2FDNum != 0)
        {
            pVar->u2FDUnstableCount = 0;
            if (pVar->u2FDNumChangeCount < pParam->u2FDUnstableCountThr)
            {
                pVar->u2FDNumChangeCount++;
                if (pParam->bEnDbgMsg)
                    CamOsPrintf("[2-1-0] - Face number change candidate, FDNum (Cur, Stable) = (%2hu, %2hu), FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d)\r\n",
                                pInfo->u2FDNum, pVar->u2StableFDNum, pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag,
                                pVar->bIsFastReTriggerEffective);
            }
            else
            {
                MS_BOOL bLumaIdx = (pVar->strStableFDInfo.u16MinX == 0xFFFF) && (pVar->strStableFDInfo.u16MinY == 0xFFFF);

                pVar->u2StableFDNum = pInfo->u2FDNum;
                pVar->u2FDNumChangeCount = 0;
                pVar->u2FDFastReTriggerCount = 0;
                pVar->bIsFaceEffective = E_MS_FALSE;

                if (bLumaIdx ? (pVar->uPreLumaIdx != pVar->uLumaIdx) : (pVar->uPreOfstIdx != pVar->uOfstIdx))
                    pVar->bIsFastTriggerFlag = E_MS_TRUE;
                else
                    pVar->bIsFastTriggerFlag = (pVar->u4FDLumaDiffVal[pVar->uOfstIdx] >= pVar->u2FDStableDiffLumaThr) ? E_MS_TRUE : E_MS_FALSE;
                if (pVar->bIsFastTriggerFlag == E_MS_TRUE)
                    pVar->bIsFastReTriggerEffective = E_MS_FALSE;

                _DRV_CAM_AE_FdaeExSetStable(handle);
                if (pParam->bEnDbgMsg)
                    CamOsPrintf("[2-1-1] -       Face number is changed, FDNum (Cur, Stable) = (%2hu, %2hu), FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d)\r\n",
                                pInfo->u2FDNum, pVar->u2StableFDNum, pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag,
                                pVar->bIsFastReTriggerEffective);
            }
        }
        else
        {
            pVar->u2FDNumChangeCount = 0;
            if (pVar->u2FDUnstableCount < pParam->u2FDUnstableCountThr)
            {
                pVar->u2FDUnstableCount++;
                if (pParam->bEnDbgMsg)
                    CamOsPrintf("[2-2-0] -   NoFace candidate - FD SceneTarget, FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d)\r\n",
                                pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
            }
            else
            {
                pVar->bIsFaceEffective = E_MS_FALSE;
                pVar->u2StableFDNum = 0;
                pVar->u2FDUnstableCount = 0;
                pVar->u2FDFastReTriggerCount = 0;
                _DRV_CAM_AE_FdaeExResetFace(handle);
                if (pParam->bEnDbgMsg)
                    CamOsPrintf("[2-2-1] - Face -> NoFace - Normal SceneTarget, FD Count (Stable, Unstable, Change) = (%3hu, %3hu, %3hu), Face Effective = %d, Fast Effective = (%d, %d)\r\n",
                                pVar->u2FDStableCount, pVar->u2FDUnstableCount, pVar->u2FDNumChangeCount, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
            }
        }

        if (pParam->u2FDFastReTriggerCountThr == 0)
        {
            pVar->bIsFastTriggerFlag = E_MS_FALSE;
            pVar->bIsFastReTriggerEffective = E_MS_FALSE;
            pVar->u2FDFastReTriggerCount = 0;
            if (pParam->bEnDbgMsg)
                CamOsPrintf("[2-3-3] -   FastTrigger is disable.\r\n");
        }
        else if (pVar->bIsFastTriggerFlag != E_MS_FALSE)
        {
            if (pParam->bEnDbgMsg)
                CamOsPrintf("[2-3-2] -   FastTrigger is enable --> Fast trigger is effective. Fast Trigger Count (Val,Thr) = (%3hu,%3hu), Face Effective = %d, Fast Effective = (%d,%d)\r\n",
                            pVar->u2FDFastReTriggerCount, pParam->u2FDFastReTriggerCountThr, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
        }
        else if (pVar->u2FDFastReTriggerCount < pParam->u2FDFastReTriggerCountThr)
        {
            pVar->u2FDFastReTriggerCount++;
            if (pParam->bEnDbgMsg)
                CamOsPrintf("[2-3-0] -   FastTrigger is enable --> Fast trigger is candidate. Fast Trigger Count (Val,Thr) = (%3hu,%3hu), Face Effective = %d, Fast Effective = (%d,%d)\r\n",
                            pVar->u2FDFastReTriggerCount, pParam->u2FDFastReTriggerCountThr, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
        }
        else
        {
            pVar->u2StableFDNum = pInfo->u2FDNum;
            pVar->u2FDStableCount = 0;
            pVar->u2FDUnstableCount = 0;
            pVar->u2FDNumChangeCount = 0;
            pVar->u2FDFastTriggerCount = 0;
            pVar->u2FDFastReTriggerCount = 0;
            pVar->bIsFastTriggerFlag = E_MS_FALSE;
            pVar->bIsFirstFastTriggerFlag = E_MS_FALSE;
            pVar->bIsFastReTriggerEffective = E_MS_FALSE;
            if (pInfo->u2FDNum == 0)
                _DRV_CAM_AE_FdaeExResetFace(handle);
            else
                _DRV_CAM_AE_FdaeExSetStable(handle);
            if (pParam->bEnDbgMsg)
                CamOsPrintf("[2-3-1] - FastTrigger is enable --> Fast trigger is ineffective. Fast Trigger Count (Val,Thr) = (%3hu,%3hu), Face Effective = %d, Fast Effective = (%d,%d)\r\n",
                            pVar->u2FDFastReTriggerCount, pParam->u2FDFastReTriggerCountThr, pVar->bIsFaceEffective, pVar->bIsFastTriggerFlag, pVar->bIsFastReTriggerEffective);
        }
    }

    handle->u4SceneTargetx10 = pVar->u4FDSceneTarget;

    if (pParam->bEnDbgMsg)
    {
        CamOsPrintf("[3-1  ] -     (IsFace, IsFastTrigger) = (%hhu, %hhu), SceneTarget = %4u\r\n", pVar->bIsFaceEffective, pVar->bIsFastReTriggerEffective, handle->u4SceneTargetx10);
        CamOsPrintf("[3-2  ] -             (FdStbCnt, Thr) = (%3hu, %3hu), (FdUnStbCnt, Thr) = (%3hu, %3hu), (FdNumChangeCnt, Thr) = (%3hu, %3hu)\r\n", pVar->u2FDStableCount, pParam->u2FDStableCountThr,
                    pVar->u2FDUnstableCount, pParam->u2FDUnstableCountThr, pVar->u2FDNumChangeCount, pParam->u2FDUnstableCountThr);
        CamOsPrintf("[3-3  ] - (MinMaxBoundCnt, Thr, Flag) = (%3hu, %3hu, %hhu)\r\n", pVar->u2FDMinMaxBoundaryCount, pVar->u2FDMinMaxBoundaryCountThr, pVar->bIsReachFDMinMaxBoundary);
        CamOsPrintf("[3-4  ] -    (FastTrigCnt, Thr, Flag) = (%3hu, %3hu, %hhu)\r\n", pVar->u2FDFastReTriggerCount, pParam->u2FDFastReTriggerCountThr, pVar->bIsFastTriggerFlag);
    }

    return 0;
}

static void _DRV_CAM_AE_ResetFdaeExVar(cam_ae_handle_t *handle)
{
    __typeof__(handle->strFDEx.strVar) *pVar = &handle->strFDEx.strVar;
    MS_U8 i;

    pVar->u4FDSceneTarget = IQ_UTILITY_InterpLut(handle->strTargetLut, handle->i4CurBV);
    for (i = 0; i < 4; i++)
    {
        pVar->u4FDLumaDiffVal[i] = 0x100;
        pVar->u4FDOfstDiffVal[i] = 0x1000;
    }
    pVar->u4FDLumaDiffMin = 0x100;
    pVar->u4FDOfstDiffMin = 0x1000;
    pVar->uLumaIdx = 0;
    pVar->uOfstIdx = 0;
    pVar->bIsFaceEffective = E_MS_FALSE;
    pVar->bIsLockCurYFlag = E_MS_FALSE;
    pVar->bIsAEStableFlag = E_MS_FALSE;
    pVar->bIsFDAEStableFlag = E_MS_FALSE;
    pVar->bIsFDAETriggerFlag = E_MS_FALSE;
    pVar->bIsFastTriggerFlag = E_MS_FALSE;
    pVar->bIsFaceNumChangeFlag = E_MS_FALSE;
    pVar->bIsFirstStableFDFlag = E_MS_FALSE;
    pVar->bIsFirstFastTriggerFlag = E_MS_FALSE;
    pVar->bIsFastReTriggerEffective = E_MS_FALSE;
    pVar->bIsForceTriggerEffective = E_MS_FALSE;
    pVar->u2StableFDNum = 0;
    pVar->u2FDAESwitchSmoothCount = 0;
    pVar->u2FDStableCount = 0;
    pVar->u2FDUnstableCount = 0;
    pVar->u2FDNumChangeCount = 0;
    pVar->u2FDFastTriggerCount = 0;
    pVar->u2FDFastReTriggerCount = 0;
    pVar->u2AEStableCount = 0;
    pVar->u2FDMinMaxBoundaryCount = 0;
    pVar->strStableFDInfo.u16MinX = 0xFFFF;
    pVar->strStableFDInfo.u16MinY = 0xFFFF;
    pVar->strStableFDInfo.u16MaxX = 0xFFFF;
    pVar->strStableFDInfo.u16MaxY = 0xFFFF;
    pVar->strStableFDInfo.u8Brightness = 0xFF;
    pVar->strStableFDInfo.u32Area = 0;
    handle->strFDExInfo.bIsFaceEffective = E_MS_FALSE;
}
