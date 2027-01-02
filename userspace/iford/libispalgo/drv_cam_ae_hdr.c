/*
 * The exposure ratio between the long and the short exposure in HDR, fixed or
 * worked out from the histograms, the short exposure table made from it, and
 * the fast exposure mode.
 */
#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "mi_isp_ae_datatype.h"
#include "isp_3a_if.h"
#include "iq_utility.h"
#include "drv_cam_autoexposure.h"
#include "drv_cam_ae_hdr.h"
#include "cam_os_wrapper.h"
#include <math.h>

#define AE_CLAMP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))
#define AE_U32MAX(x, lo) CAM_OS_MAX((MS_U32)(x), (MS_U32)(lo))
#define AE_FNX10(h, f) AE_CLAMP((f), 10, 220)

/* Exposure change x1000 for an average brightness of the short exposure */
static const MS_U16 g_entropy2Expx1000[511] = {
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

static MS_U32 AE_LimitHdrRatio(cam_ae_handle_t *handle, MS_U32 u4Ratio)
{
    return CAM_OS_MAX(AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]), 1);
}

static void AE_InitHdrParam(AE_HDR_DYNAMIC_RATIO_TYPE_t *pParam, const MS_U16 *pOffset, MS_S32 s4FirstGain, MS_S32 s4Ratio, MS_S32 s4Max)
{
    MS_U8 i;

    pParam->enOpType = OP_TYP_MANUAL;
    memset(&pParam->ExpoRatio, 0, sizeof(pParam->ExpoRatio));
    memset(&pParam->ExpoRatioOffset, 0, sizeof(pParam->ExpoRatioOffset));
    pParam->ExpoRatio.u2NumOfPoints = 9;
    pParam->ExpoRatioOffset.u2NumOfPoints = 9;
    for (i = 0; i < 9; i++)
    {
        pParam->ExpoRatio.i4X[i] = s4FirstGain << i;
        pParam->ExpoRatio.i4Y[i] = s4Ratio;
        pParam->ExpoRatioOffset.i4X[i] = s4FirstGain << i;
        pParam->ExpoRatioOffset.i4Y[i] = pOffset[i];
    }
    pParam->u2ExpoRatioSensitivity = 99;
    pParam->u2ExpoRatioTolerance = 3;
    pParam->ExpoRatioMin.u2NumOfPoints = 16;
    pParam->ExpoRatioMax.u2NumOfPoints = 16;
    for (i = 0; i < 16; i++)
    {
        pParam->ExpoRatioMin.i4X[i] = (i == 0) ? -81920 : (i * 16384 - 88152);
        pParam->ExpoRatioMin.i4Y[i] = 1024;
        pParam->ExpoRatioMax.i4X[i] = pParam->ExpoRatioMin.i4X[i];
        pParam->ExpoRatioMax.i4Y[i] = s4Max;
    }
    pParam->enOpTypeShortExpTab = OP_TYP_AUTO;
}

void AE_InitHdrDynamicRatio(cam_ae_handle_t *handle)
{
    static const MS_U16 u2OffsetML[9] = {20, 40, 80, 160, 240, 320, 400, 480, 560};
    static const MS_U16 u2OffsetSM[9] = {10, 20, 40, 80, 160, 240, 320, 400, 560};
    AE_HDR_DYNAMIC_RATIO_TYPE_t *pML = &handle->strHDRMLDynamicRatio;
    AE_HDR_DYNAMIC_RATIO_TYPE_t *pSM = &handle->strHDRSMDynamicRatio;

    AE_InitHdrParam(pML, u2OffsetML, 2048, 16 * 1024, 512 * 1024);
    AE_InitHdrParam(pSM, u2OffsetSM, 1024, 1024, 256 * 1024);
    pML->u4ShortShutterMax = handle->AeInitParameter->shutterHDRShort_max;
    pSM->u4ShortShutterMax = handle->AeInitParameter->shutterHDRShort_max;

    handle->u4HDRDynamicRatioTarget[0] = 1024;
    handle->u4HDRDynamicRatioSmooth[0] = 1024;
    handle->u4HDRDynamicRatioTriggerCnt[0] = 0;
    handle->strHDRDynamicRatioInfo.u4ExpoRatio[0] = 1024;
    handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = MS_FALSE;
    handle->strExpoTableMode.enOpType = OP_TYP_MANUAL;
}

/* Works out this frame's ratio; called with the histograms of the frame */
MS_U32 AECalHistEntropy(cam_ae_handle_t *handle)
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
    MS_U16 halfTol;
    MS_U32 u4Tol;
    MS_CAM_BOOL skipFlag = 0;

    u4Tol = handle->strAEStat.u4HistShortTotalPixel[1] * (100 - handle->strHDRMLDynamicRatio.u2ExpoRatioSensitivity) / 100;
    skipTol = u4Tol;
    halfTol = u4Tol >> 1;
    overExpoCnt = pHist[125] + pHist[126] + pHist[127];

    if (skipTol >= halfTol + overExpoCnt)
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

    if (handle->u2DbgLevel & 0x2000)
        CamOsPrintf("=============== Frame Counts : %7u ===============\r\n", handle->SyncFrameCnt);
    if (handle->u2DbgLevel & 0x2000)
        CamOsPrintf("Short (Mean, Total, Flag) = (%6u, %6u, %6u)\r\n", shortMean, totalShortPixel, skipFlag);

    if (handle->strHDRMLDynamicRatio.enOpType == OP_TYP_AUTO)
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
            ratioOffset = Interp_LUT(handle->strHDRMLDynamicRatio.ExpoRatioOffset, handle->u4HDRDynamicRatioTarget[0]);
            if (handle->ratioScale < 100)
                ratioOffset = -ratioOffset;
            u4Ratio = handle->u4HDRDynamicRatioSmooth[0] + ratioOffset;
            u4Ratio = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);
        }
        else
        {
            handle->u4HDRDynamicRatioTarget[0] = handle->u4HDRDynamicRatioSmooth[0];
            u4Ratio = handle->u4HDRDynamicRatioSmooth[0];
        }
    }
    else
    {
        u4Ratio = Interp_LUT(handle->strHDRMLDynamicRatio.ExpoRatio, handle->strPlainLongExpo.u4TotalGain);
        u4Ratio = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);
    }

    handle->u4HDRDynamicRatioSmooth[0] = AE_LimitHdrRatio(handle, u4Ratio);

    if ((handle->strHDRMLDynamicRatio.enOpType == OP_TYP_MANUAL) || (handle->u4HDRDynamicRatioSmooth[0] <= handle->u4HDRDynamicRatioMin[0])
        || (handle->u4HDRDynamicRatioSmooth[0] >= handle->u4HDRDynamicRatioMax[0]))
    {
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = MS_FALSE;
        if (handle->u2DbgLevel & 0x2000)
            CamOsPrintf("[%24s] === 1 === IsHDRRatioChange[ML] = %6s\r\n", __FUNCTION__, "FALSE");
    }
    else if (handle->u4HDRDynamicRatioSmooth[0] < handle->u4HDRDynamicRatioTarget[0])
    {
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = MS_TRUE;
        if (handle->u2DbgLevel & 0x2000)
            CamOsPrintf("[%24s] === 2 === IsHDRRatioChange[ML] = %6s\r\n", __FUNCTION__, "TRUE");
    }
    else
    {
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = (handle->u4HDRDynamicRatioSmooth[0] > handle->u4HDRDynamicRatioTarget[0]) ? MS_TRUE : MS_FALSE;
        if (handle->u2DbgLevel & 0x2000)
            CamOsPrintf("[%24s] === 3 === IsHDRRatioChange[ML] = %6s\r\n", __FUNCTION__, (handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] == MS_TRUE) ? "TRUE" : "FALSE");
    }

    if (handle->u2DbgLevel & 0x2000)
        CamOsPrintf("Suggestion Dynamic Ratio = %5u (%5u), RatioScale = %5u\r\n\n", handle->u4HDRDynamicRatioSmooth[0], handle->u4HDRDynamicRatioTarget[0], handle->ratioScale);

    handle->u4HDRDynamicRatioTarget[0] = handle->u4HDRDynamicRatioSmooth[0];
    handle->prevShortHistVal = shortMean;

    return 0;
}

/* Makes both exposure tables fit the ratio, so that long and short exposure share one frame time */
MS_U32 AEUpdateShortExpoTbl(cam_ae_handle_t *handle)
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

    u4ShutterUnit = ((handle->u4CurFPS > 3000) ? 990000000 : 990000) / CAM_OS_MAX(handle->u4CurFPS, 1);

    if (handle->strHDRMLDynamicRatio.enOpTypeShortExpTab == OP_TYP_MANUAL)
        u4ShortShutterMax = handle->strHDRMLDynamicRatio.u4ShortShutterMax;
    u4ShortShutterMax = CAM_OS_MAX(u4ShortShutterMax, 1);

    handle->pAE_GetPlainExpTbl(handle, &plainLongExpoTbl);
    memset(&plainShortExpoTbl, 0, sizeof(plainShortExpoTbl));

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
                        ((handle->u4CurFPS > 3000) ? 10000000 : 10000) / CAM_OS_MAX(handle->u4CurFPS, 1));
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

        u8ISPGain = AE_U32MAX(CamOsMathDivU64((MS_U64)pIn->u4TotalGain << 10, CAM_OS_MAX(pIn->u4SensorGain, 1), &nRemainder), 1024);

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

        pOut->u2FNumx10 = AE_FNX10(handle, pIn->u2FNumx10);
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

    handle->pAE_SetPlainExpTbl(handle, &plainLongExpoTbl, MS_FALSE);
    handle->pAE_SetPlainShortExpTbl(handle, &plainShortExpoTbl, MS_FALSE);

    return 0;
}

void AE_UpdateHdrRatio(cam_ae_handle_t *handle)
{
    AE_HDR_DYNAMIC_RATIO_TYPE_t *pParam = &handle->strHDRMLDynamicRatio;
    AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *pInfo = &handle->strHDRDynamicRatioInfo;

    if ((handle->bStable != 0) && (handle->bForceReCal != MS_TRUE)
        && (abs((MS_S32)(handle->ratioScale - 100)) < pParam->u2ExpoRatioTolerance))
        return;

    handle->u4HDRDynamicRatioMin[0] = Interp_LUT(pParam->ExpoRatioMin, handle->i4CurBV);
    handle->u4HDRDynamicRatioMax[0] = Interp_LUT(pParam->ExpoRatioMax, handle->i4CurBV);
    AECalHistEntropy(handle);

    if (pInfo->IsHDRRatioChange[0] != MS_FALSE)
    {
        handle->u4HDRDynamicRatioTriggerCnt[0] = 0;
    }
    else if (handle->u4HDRDynamicRatioTriggerCnt[0] == 0)
    {
        pInfo->IsHDRRatioChange[0] = MS_TRUE;
        handle->u4HDRDynamicRatioTriggerCnt[0] = 1;
    }

    if ((handle->eHDRMode != 4) && (handle->strExpoTableMode.enOpType == OP_TYP_AUTO))
        AEUpdateShortExpoTbl(handle);
}

MS_U32 AE_GetHdrRatio(cam_ae_handle_t *handle)
{
    if (handle->strHDRMLDynamicRatio.enOpType != OP_TYP_AUTO)
        handle->u4HDRDynamicRatioSmooth[0] = Interp_LUT(handle->strHDRMLDynamicRatio.ExpoRatio, handle->strPlainLongExpo.u4TotalGain);
    handle->u4HDRDynamicRatioSmooth[0] = AE_LimitHdrRatio(handle, handle->u4HDRDynamicRatioSmooth[0]);

    return handle->u4HDRDynamicRatioSmooth[0];
}

/* The ratio reported with the exposure values of the frame */
void AE_OutputHdrRatio(cam_ae_handle_t *handle)
{
    AeOutput_t *pOut = handle->AeOutputParameter;
    MS_U32 u4Ratio = handle->u4HDRDynamicRatioSmooth[0];

    if (handle->eExpMode == AE_MODE_M)
    {
        MS_U64 nRemainder = 0;
        MS_U64 u8Long = (MS_U64)handle->strPlainLongExpo.u4SensorGain * handle->strPlainLongExpo.u4ISPGain * handle->strPlainLongExpo.u4SensorUSec;
        MS_U64 u8Short = (MS_U64)handle->strPlainShortExpo.u4SensorGain * handle->strPlainShortExpo.u4ISPGain * handle->strPlainShortExpo.u4SensorUSec;

        if (handle->eHDRMode == 4)
            u8Short = (MS_U64)pOut->ShutterHDRMedium * pOut->SensorGainHDRMedium * pOut->IspGainHDRMedium;

        u4Ratio = CamOsMathDivU64(u8Long << 10, CAM_OS_MAX(u8Short, 1), &nRemainder);
        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] = MS_FALSE;
    }
    u4Ratio = AE_CLAMP(u4Ratio, handle->u4HDRDynamicRatioMin[0], handle->u4HDRDynamicRatioMax[0]);

    pOut->HdrRatio = u4Ratio;
    pOut->HdrRatio1 = 1024;
    handle->strHDRDynamicRatioInfo.u4ExpoRatio[0] = u4Ratio;
}

static void AE_ShowHdrDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam, const char *szFunc)
{
    MS_U8 i;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] HDR Dynamic Ratio - Type = %-6s, (Sensitivity,Tolerance) = (%3hu,%3hu)\n", szFunc,
                    (strParam->enOpType == OP_TYP_AUTO) ? "AUTO" : "MANUAL", strParam->u2ExpoRatioSensitivity, strParam->u2ExpoRatioTolerance);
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

static MS_S32 AE_SetHdrDynamicRatio(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_TYPE_t *pParam, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam, const char *szFunc)
{
    if ((strParam->ExpoRatio.u2NumOfPoints == 0) || (strParam->ExpoRatio.u2NumOfPoints > 16) || (strParam->ExpoRatioOffset.u2NumOfPoints == 0)
        || (strParam->ExpoRatioOffset.u2NumOfPoints > 16) || (strParam->u2ExpoRatio_NodeNum == 0) || (strParam->u2ExpoRatio_NodeNum > 16)
        || (strParam->u2ExpoRatioSensitivity > 100))
    {
        CamOsPrintf("[%s] Wrong number of points or sensitivity\n", szFunc);
        return -1;
    }

    pParam->enOpType = strParam->enOpType;
    pParam->ExpoRatio = strParam->ExpoRatio;
    pParam->ExpoRatioOffset = strParam->ExpoRatioOffset;
    pParam->u2ExpoRatioSensitivity = strParam->u2ExpoRatioSensitivity;
    pParam->u2ExpoRatioTolerance = strParam->u2ExpoRatioTolerance;
    pParam->ExpoRatioMin.u2NumOfPoints = strParam->u2ExpoRatio_NodeNum;
    memcpy(pParam->ExpoRatioMin.i4X, strParam->u4ExpoRatio_NodeBV, sizeof(strParam->u4ExpoRatio_NodeBV));
    memcpy(pParam->ExpoRatioMin.i4Y, strParam->u4ExpoRatio_Min, sizeof(strParam->u4ExpoRatio_Min));
    pParam->ExpoRatioMax.u2NumOfPoints = strParam->u2ExpoRatio_NodeNum;
    memcpy(pParam->ExpoRatioMax.i4X, strParam->u4ExpoRatio_NodeBV, sizeof(strParam->u4ExpoRatio_NodeBV));
    memcpy(pParam->ExpoRatioMax.i4Y, strParam->u4ExpoRatio_Max, sizeof(strParam->u4ExpoRatio_Max));
    pParam->enOpTypeShortExpTab = strParam->enOpTypeShortExpTab;
    pParam->u4ShortShutterMax = strParam->u4ShortShutterMax;

    AE_ShowHdrDynamicRatioParam(handle, strParam, szFunc);

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

static MS_S32 AE_GetHdrDynamicRatio(cam_ae_handle_t *handle, const AE_HDR_DYNAMIC_RATIO_TYPE_t *pParam, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam, const char *szFunc)
{
    strParam->enOpType = pParam->enOpType;
    strParam->ExpoRatio = pParam->ExpoRatio;
    strParam->ExpoRatioOffset = pParam->ExpoRatioOffset;
    strParam->u2ExpoRatioSensitivity = pParam->u2ExpoRatioSensitivity;
    strParam->u2ExpoRatioTolerance = pParam->u2ExpoRatioTolerance;
    strParam->u2ExpoRatio_NodeNum = pParam->ExpoRatioMin.u2NumOfPoints;
    memcpy(strParam->u4ExpoRatio_NodeBV, pParam->ExpoRatioMin.i4X, sizeof(strParam->u4ExpoRatio_NodeBV));
    memcpy(strParam->u4ExpoRatio_Min, pParam->ExpoRatioMin.i4Y, sizeof(strParam->u4ExpoRatio_Min));
    memcpy(strParam->u4ExpoRatio_Max, pParam->ExpoRatioMax.i4Y, sizeof(strParam->u4ExpoRatio_Max));
    strParam->enOpTypeShortExpTab = pParam->enOpTypeShortExpTab;
    strParam->u4ShortShutterMax = pParam->u4ShortShutterMax;

    AE_ShowHdrDynamicRatioParam(handle, strParam, szFunc);

    return 0;
}

MS_S32 pAE_SetHDRMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    return AE_SetHdrDynamicRatio(handle, &handle->strUserParam.strHDRMLDynamicRatioParam, strParam, __FUNCTION__);
}

MS_S32 pAE_GetHDRMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    return AE_GetHdrDynamicRatio(handle, &handle->strUserParam.strHDRMLDynamicRatioParam, strParam, __FUNCTION__);
}

/* Ratio of a third exposure; kept only, no mode of this chip has one */
MS_S32 pAE_SetHDRSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    return AE_SetHdrDynamicRatio(handle, &handle->strUserParam.strHDRSMDynamicRatioParam, strParam, __FUNCTION__);
}

MS_S32 pAE_GetHDRSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam)
{
    return AE_GetHdrDynamicRatio(handle, &handle->strUserParam.strHDRSMDynamicRatioParam, strParam, __FUNCTION__);
}

MS_S32 pAE_GetHDRDynamicRatioInfo(cam_ae_handle_t *handle, AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *strParamInfo)
{
    *strParamInfo = handle->strHDRDynamicRatioInfo;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] HDR Dynamic Ratio ML - (Expo Ratio, IsChange) = (%6u,%5s)\n", __FUNCTION__, strParamInfo->u4ExpoRatio[0],
                    (strParamInfo->IsHDRRatioChange[0] == MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 pAE_SetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam)
{
    handle->strExpoTableMode = *strParam;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Exposure Table Mode : %6s\n", __FUNCTION__, (strParam->enOpType == OP_TYP_AUTO) ? "AUTO" : "MANUAL");

    return 0;
}

MS_S32 pAE_GetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam)
{
    *strParam = handle->strExpoTableMode;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Exposure Table Mode : %6s\n", __FUNCTION__, (strParam->enOpType == OP_TYP_AUTO) ? "AUTO" : "MANUAL");

    return 0;
}

/* In the fast mode exposure goes to its target in one step and stays there until the mode is switched off */
MS_S32 pAE_SetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable)
{
    handle->bOneShotCur = *enable;
    handle->bOneShotCtrl = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] FastMode = %5s\n", __FUNCTION__, (handle->bOneShotCur == MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 pAE_GetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable)
{
    *enable = handle->bOneShotCur;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] FastMode = %5s\n", __FUNCTION__, (*enable == MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}
