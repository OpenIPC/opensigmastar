#include <string.h>
#include "ispalgo_types.h"
#include "sgs_isp_general.h"
#include "mi_isp_ae_datatype.h"
#include "mi_isp_awb_datatype.h"
#include "isp_3a_if.h"
#include "dbg_id.h"
#include "drv_cam_awb.h"
#include "cam_os_wrapper.h"
#include "drv_ms_rwcfg.h"

#define AWB_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define AWB_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define clamp(val, lo, hi) (((val) < (lo)) ? (lo) : (((val) > (hi)) ? (hi) : (val)))
#define clamp_t(type, val, lo, hi) clamp((type)(val), (type)(lo), (type)(hi))

static void AWB_AddCount(AWB_LIGHT_COUNT *pCount, const ISP_AWB_AVGS *pAvg, MS_U32 weight);
static void AWB_CountBlock(cam_awb_handle_t *handle, const ISP_AWB_AVGS *pAvg, MS_S32 index, MS_U32 weight, MS_U32 rg_ratio, MS_U32 bg_ratio, AWB_STATIS_SELECT_MODE eStatis);
static void AWB_CountStatis(cam_awb_handle_t *handle, const IspAwbStatis_t *pStatis, AWB_STATIS_SELECT_MODE eStatis, MS_S32 skip_y);
static void AWB_MixFewStatisGain(cam_awb_handle_t *handle, MS_U32 mix_rgain, MS_U32 mix_bgain, MS_U32 *rgain, MS_U32 *bgain);
static MS_S32 _DRV_CAM_AWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state);
static MS_S32 _DRV_CAM_AWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state);
static MS_S32 _DRV_CAM_AWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode);
static MS_S32 _DRV_CAM_AWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *sMwbAttr);
static MS_S32 _DRV_CAM_AWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *pMwbAttr);
static MS_S32 _DRV_CAM_AWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed);
static MS_S32 _DRV_CAM_AWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed);
static MS_S32 _DRV_CAM_AWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold);
static MS_S32 _DRV_CAM_AWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold);
static MS_S32 _DRV_CAM_AWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode);
static MS_S32 _DRV_CAM_AWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode);
static MS_S32 _DRV_CAM_AWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode);
static MS_S32 _DRV_CAM_AWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode);
static MS_S32 _DRV_CAM_AWB_SetGainStrength(cam_awb_handle_t *handle, MS_U8 RGstreh, MS_U8 BGstreh);
static MS_S32 _DRV_CAM_AWB_GetGainStrength(cam_awb_handle_t *handle, MS_U8 *RGstreh, MS_U8 *BGstreh);
static MS_S32 _DRV_CAM_AWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT sCtLimit);
static MS_S32 _DRV_CAM_AWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT *sCtLimit);
static MS_S32 _DRV_CAM_AWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight);
static MS_S32 _DRV_CAM_AWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight);
static MS_S32 _DRV_CAM_AWB_SetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS pExtraAttr);
static MS_S32 _DRV_CAM_AWB_GetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS *pExtraAttr);
static MS_S32 _DRV_CAM_AWB_GetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *pCTMwb);
static MS_S32 _DRV_CAM_AWB_SetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer);
static MS_S32 _DRV_CAM_AWB_SetFWSTStrategy(cam_awb_handle_t *handle, AWB_FWST_STRATEGY_PARAM *pFWST);
static MS_S32 _DRV_CAM_AWB_GetFWSTStrategy(cam_awb_handle_t *handle, AWB_FWST_STRATEGY_PARAM *pFWST);
static MS_S32 _DRV_CAM_AWB_SetFaceDetectInfo(cam_awb_handle_t *handle, AWB_FACE_DETECT_INFO *strFDInfo);
static MS_S32 _DRV_CAM_AWB_SetFDAWBParam(cam_awb_handle_t *handle, AWB_FDAWB_PARAM *pFDAWBParam);
static MS_S32 _DRV_CAM_AWB_GetFDAWBParam(cam_awb_handle_t *handle, AWB_FDAWB_PARAM *pFDAWBParam);
static MS_S32 _DRV_CAM_AWB_GetFDAWBInfo(cam_awb_handle_t *handle, AWB_FDAWB_INFO *pFDAWBInfo);
static MS_S32 _DRV_CAM_AWB_SetAIAwbStatis(cam_awb_handle_t *handle, AWB_AIAWB_STATIS *pData);
static MS_S32 _DRV_CAM_AWB_SetAIAwbAdj(cam_awb_handle_t *handle, AWB_AIAWB_ADJ_PARAM *pData);
static MS_S32 _DRV_CAM_AWB_GetAIAwbAdj(cam_awb_handle_t *handle, AWB_AIAWB_ADJ_PARAM *pData);
static MS_S32 _DRV_CAM_AWB_GetAIAwbInfo(cam_awb_handle_t *handle, AWB_AIAWB_INFO *pData);
static MS_S32 _DRV_CAM_AWB_SetRunPeriod(cam_awb_handle_t *handle, AWB_RUN_PERIOD *period);
static MS_S32 _DRV_CAM_AWB_GetRunPeriod(cam_awb_handle_t *handle, AWB_RUN_PERIOD *period);
static MS_S32 _DRV_CAM_AWB_SetStatisSelect(cam_awb_handle_t *handle, AWB_STATIS_SELECT_PARAM *pStatisSelect);
static MS_S32 _DRV_CAM_AWB_GetStatisSelect(cam_awb_handle_t *handle, AWB_STATIS_SELECT_PARAM *pStatisSelect);
static MS_S32 _DRV_CAM_AWB_GetStatisInfo(cam_awb_handle_t *handle, AWB_STATIS_INFO *pData);
static MS_S32 _DRV_CAM_AWB_GetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer);
static MS_S32 _DRV_CAM_AWB_SetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam);
static MS_S32 _DRV_CAM_AWB_GetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam);
static MS_S32 _DRV_CAM_AWB_SetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam);
static MS_S32 _DRV_CAM_AWB_GetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam);
static MS_S32 _DRV_CAM_AWB_GetSpecialCaseInfo(cam_awb_handle_t *handle, AWB_SPECIALCASE_INFO *sSpecialInfo);
static MS_S32 _DRV_CAM_AWB_SetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea);
static MS_S32 _DRV_CAM_AWB_GetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea);
static MS_S32 _DRV_CAM_AWB_GetCurLightArea(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pLightArea);
static MS_S32 _DRV_CAM_AWB_SetStatisFilter(cam_awb_handle_t *handle, AWB_STATIS_FILTER_PARAM *pStatisFilter);
static MS_S32 _DRV_CAM_AWB_GetStatisFilter(cam_awb_handle_t *handle, AWB_STATIS_FILTER_PARAM *pStatisFilter);
static MS_S32 _DRV_CAM_AWB_GetStatisLong(cam_awb_handle_t *handle, IspAwbStatis_t *pStatis);
static MS_S32 _DRV_CAM_AWB_GetStatisShort(cam_awb_handle_t *handle, IspAwbStatis_t *pStatis);
static MS_S32 _DRV_CAM_AWB_SetStatisNr(cam_awb_handle_t *handle, AWB_STATIS_NR_PARAM *pStatisNr);
static MS_S32 _DRV_CAM_AWB_GetStatisNr(cam_awb_handle_t *handle, AWB_STATIS_NR_PARAM *pStatisNr);
static MS_S32 _DRV_CAM_AWB_SetUserProIncludeParam(cam_awb_handle_t *handle, PRO_INCLUDE_PARAMS *pIncludeParams);
static MS_S32 _DRV_CAM_AWB_GetUserProIncludeParam(cam_awb_handle_t *handle, PRO_INCLUDE_PARAMS *pIncludeParams);
static MS_S32 _DRV_CAM_AWB_SetUserProExcludeParam(cam_awb_handle_t *handle, PRO_EXCLUDE_PARAMS *pExcludeParams);
static MS_S32 _DRV_CAM_AWB_GetUserProExcludeParam(cam_awb_handle_t *handle, PRO_EXCLUDE_PARAMS *pExcludeParams);
static MS_S32 _DRV_CAM_AWB_SetUserProArea(cam_awb_handle_t *handle, RECTANGLE_CENTER *stRectangle, MS_U8 index, MS_CAM_BOOL bIncludeMode);
static MS_S32 _DRV_CAM_AWB_GetProAttrInfo(cam_awb_handle_t *handle, AWB_PROATTR_INFO *sProAttrInfo);
static MS_S32 _DRV_CAM_AWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);

MS_U32 g_divGTbl[256] =
{
    25600, 25600, 12800, 8533, 6400, 5120, 4267, 3657,
    3200, 2844, 2560, 2327, 2133, 1969, 1829, 1707,
    1600, 1506, 1422, 1347, 1280, 1219, 1164, 1113,
    1067, 1024, 985, 948, 914, 883, 853, 826,
    800, 776, 753, 731, 711, 692, 674, 656,
    640, 624, 610, 595, 582, 569, 557, 545,
    533, 522, 512, 502, 492, 483, 474, 465,
    457, 449, 441, 434, 427, 420, 413, 406,
    400, 394, 388, 382, 376, 371, 366, 361,
    356, 351, 346, 341, 337, 332, 328, 324,
    320, 316, 312, 308, 305, 301, 298, 294,
    291, 288, 284, 281, 278, 275, 272, 269,
    267, 264, 261, 259, 256, 253, 251, 249,
    246, 244, 242, 239, 237, 235, 233, 231,
    229, 227, 225, 223, 221, 219, 217, 215,
    213, 212, 210, 208, 206, 205, 203, 202,
    200, 198, 197, 195, 194, 192, 191, 190,
    188, 187, 186, 184, 183, 182, 180, 179,
    178, 177, 175, 174, 173, 172, 171, 170,
    168, 167, 166, 165, 164, 163, 162, 161,
    160, 159, 158, 157, 156, 155, 154, 153,
    152, 151, 151, 150, 149, 148, 147, 146,
    145, 145, 144, 143, 142, 141, 141, 140,
    139, 138, 138, 137, 136, 135, 135, 134,
    133, 133, 132, 131, 131, 130, 129, 129,
    128, 127, 127, 126, 125, 125, 124, 124,
    123, 122, 122, 121, 121, 120, 120, 119,
    119, 118, 117, 117, 116, 116, 115, 115,
    114, 114, 113, 113, 112, 112, 111, 111,
    110, 110, 109, 109, 108, 108, 108, 107,
    107, 106, 106, 105, 105, 104, 104, 104,
    103, 103, 102, 102, 102, 101, 101, 100,
};

MS_U8 g_mapXTbl[128] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

MS_U8 g_mapYTbl[90] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

MS_U16 g_angleRTbl[201] =
{
    315, 315, 316, 316, 316, 316, 317, 317, 317, 318, 318, 318, 319, 319, 319, 320, 320, 320, 321, 321,
    321, 322, 322, 322, 323, 323, 323, 324, 324, 325, 325, 325, 326, 326, 327, 327, 327, 328, 328, 329,
    329, 329, 330, 330, 331, 331, 332, 332, 333, 333, 333, 334, 334, 335, 335, 336, 336, 337, 337, 338,
    338, 339, 339, 340, 340, 341, 341, 342, 342, 343, 343, 344, 344, 345, 345, 346, 347, 347, 348, 348,
    349, 349, 350, 350, 351, 351, 352, 353, 353, 354, 354, 355, 355, 356, 357, 357, 358, 358, 359, 359,
    0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 9, 9, 10, 10, 11,
    11, 12, 12, 13, 13, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 21,
    22, 22, 23, 23, 24, 24, 25, 25, 26, 26, 27, 27, 27, 28, 28, 29, 29, 30, 30, 31,
    31, 31, 32, 32, 33, 33, 33, 34, 34, 35, 35, 35, 36, 36, 37, 37, 37, 38, 38, 38,
    39, 39, 39, 40, 40, 40, 41, 41, 41, 42, 42, 42, 43, 43, 43, 44, 44, 44, 44, 45,
    45,
};

MS_U16 g_angleLTbl[201] =
{
    225, 225, 224, 224, 224, 224, 223, 223, 223, 222, 222, 222, 221, 221, 221, 220, 220, 220, 219, 219,
    219, 218, 218, 218, 217, 217, 217, 216, 216, 215, 215, 215, 214, 214, 213, 213, 213, 212, 212, 211,
    211, 211, 210, 210, 209, 209, 208, 208, 207, 207, 207, 206, 206, 205, 205, 204, 204, 203, 203, 202,
    202, 201, 201, 200, 200, 199, 199, 198, 198, 197, 197, 196, 196, 195, 195, 194, 193, 193, 192, 192,
    191, 191, 190, 190, 189, 189, 188, 187, 187, 186, 186, 185, 185, 184, 183, 183, 182, 182, 181, 181,
    180, 179, 179, 178, 178, 177, 177, 176, 175, 175, 174, 174, 173, 173, 172, 171, 171, 170, 170, 169,
    169, 168, 168, 167, 167, 166, 165, 165, 164, 164, 163, 163, 162, 162, 161, 161, 160, 160, 159, 159,
    158, 158, 157, 157, 156, 156, 155, 155, 154, 154, 153, 153, 153, 152, 152, 151, 151, 150, 150, 149,
    149, 149, 148, 148, 147, 147, 147, 146, 146, 145, 145, 145, 144, 144, 143, 143, 143, 142, 142, 142,
    141, 141, 141, 140, 140, 140, 139, 139, 139, 138, 138, 138, 137, 137, 137, 136, 136, 136, 136, 135,
    135,
};

MS_U16 g_angleUTbl[201] =
{
    135, 135, 134, 134, 134, 134, 133, 133, 133, 132, 132, 132, 131, 131, 131, 130, 130, 130, 129, 129,
    129, 128, 128, 128, 127, 127, 127, 126, 126, 125, 125, 125, 124, 124, 123, 123, 123, 122, 122, 121,
    121, 121, 120, 120, 119, 119, 118, 118, 117, 117, 117, 116, 116, 115, 115, 114, 114, 113, 113, 112,
    112, 111, 111, 110, 110, 109, 109, 108, 108, 107, 107, 106, 106, 105, 105, 104, 103, 103, 102, 102,
    101, 101, 100, 100, 99, 99, 98, 97, 97, 96, 96, 95, 95, 94, 93, 93, 92, 92, 91, 91,
    90, 89, 89, 88, 88, 87, 87, 86, 85, 85, 84, 84, 83, 83, 82, 81, 81, 80, 80, 79,
    79, 78, 78, 77, 77, 76, 75, 75, 74, 74, 73, 73, 72, 72, 71, 71, 70, 70, 69, 69,
    68, 68, 67, 67, 66, 66, 65, 65, 64, 64, 63, 63, 63, 62, 62, 61, 61, 60, 60, 59,
    59, 59, 58, 58, 57, 57, 57, 56, 56, 55, 55, 55, 54, 54, 53, 53, 53, 52, 52, 52,
    51, 51, 51, 50, 50, 50, 49, 49, 49, 48, 48, 48, 47, 47, 47, 46, 46, 46, 46, 45,
    45,
};

MS_U16 g_angleDTbl[201] =
{
    225, 225, 226, 226, 226, 226, 227, 227, 227, 228, 228, 228, 229, 229, 229, 230, 230, 230, 231, 231,
    231, 232, 232, 232, 233, 233, 233, 234, 234, 235, 235, 235, 236, 236, 237, 237, 237, 238, 238, 239,
    239, 239, 240, 240, 241, 241, 242, 242, 243, 243, 243, 244, 244, 245, 245, 246, 246, 247, 247, 248,
    248, 249, 249, 250, 250, 251, 251, 252, 252, 253, 253, 254, 254, 255, 255, 256, 257, 257, 258, 258,
    259, 259, 260, 260, 261, 261, 262, 263, 263, 264, 264, 265, 265, 266, 267, 267, 268, 268, 269, 269,
    270, 271, 271, 272, 272, 273, 273, 274, 275, 275, 276, 276, 277, 277, 278, 279, 279, 280, 280, 281,
    281, 282, 282, 283, 283, 284, 285, 285, 286, 286, 287, 287, 288, 288, 289, 289, 290, 290, 291, 291,
    292, 292, 293, 293, 294, 294, 295, 295, 296, 296, 297, 297, 297, 298, 298, 299, 299, 300, 300, 301,
    301, 301, 302, 302, 303, 303, 303, 304, 304, 305, 305, 305, 306, 306, 307, 307, 307, 308, 308, 308,
    309, 309, 309, 310, 310, 310, 311, 311, 311, 312, 312, 312, 313, 313, 313, 314, 314, 314, 314, 315,
    315,
};

MS_U16 g_awbDynamicCTWeight[2][10] =
{
    {10, 20, 100, 200, 100, 20, 10, 10, 10, 10},
    {10, 20, 100, 200, 100, 20, 10, 10, 10, 10},
};

MS_U16 g_awbLVWeight[10][18] =
{
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
};

MS_U16 g_awbPreferenceGain[10][18] =
{
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
};

MS_U16 g_awbWpWeight[10] =
{
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
};

MS_U32 g_awbWeightWin[9][9] =
{
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
    {8, 8, 8, 8, 8, 8, 8, 8, 8},
};

AWB_LIGHT_AREA g_awbLightAreaTotal[10] =
{
    {30, 104, 30, 94, 42, 94, 42, 104},
    {34, 94, 34, 82, 48, 82, 48, 94},
    {38, 82, 38, 72, 54, 72, 54, 82},
    {46, 72, 46, 60, 65, 60, 65, 72},
    {52, 60, 52, 47, 75, 47, 75, 60},
    {65, 47, 65, 35, 90, 35, 90, 47},
    {90, 45, 90, 33, 108, 33, 108, 45},
    {108, 39, 108, 28, 136, 28, 136, 39},
    {136, 37, 136, 26, 140, 26, 140, 37},
    {140, 36, 140, 25, 144, 25, 144, 36},
};

AWB_LIGHT_AREA g_awbLightAreaHighPreTotal[19] =
{
    {30, 104, 30, 94, 42, 94, 42, 104},
    {32, 99, 32, 88, 45, 88, 45, 99},
    {34, 94, 34, 82, 48, 82, 48, 94},
    {36, 88, 36, 75, 51, 75, 51, 88},
    {38, 82, 38, 72, 54, 72, 54, 82},
    {42, 75, 42, 66, 59, 66, 59, 75},
    {46, 72, 46, 60, 65, 60, 65, 72},
    {49, 66, 49, 53, 70, 53, 70, 66},
    {52, 60, 52, 47, 75, 47, 75, 60},
    {58, 53, 58, 41, 72, 41, 72, 53},
    {65, 47, 65, 35, 90, 35, 90, 47},
    {77, 46, 77, 34, 99, 34, 99, 46},
    {90, 45, 90, 33, 108, 33, 108, 45},
    {99, 42, 99, 30, 122, 30, 122, 42},
    {108, 39, 108, 28, 136, 28, 136, 39},
    {122, 38, 122, 27, 138, 27, 138, 38},
    {136, 37, 136, 26, 140, 26, 140, 37},
    {138, 36, 138, 25, 142, 25, 142, 36},
    {140, 36, 140, 25, 144, 25, 144, 36},
};

AWB_LIGHT_AREA g_awbLightUserArea[4] =
{
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};

AWB_LIGHT_USER g_awbLightUserParam[4];

AWB_CT_CURVE g_awbCtCurve[10] =
{
    {20000, 2844, 1024, 1024, 1034},
    {15000, 2497, 1024, 1024, 1163},
    {10000, 2226, 1024, 1024, 1329},
    {6500, 1845, 1024, 1024, 1551},
    {5000, 1612, 1024, 1024, 1914},
    {4000, 1321, 1024, 1024, 2497},
    {3000, 1034, 1024, 1024, 2625},
    {2300, 839, 1024, 1024, 3056},
    {1500, 742, 1024, 1024, 3250},
    {1000, 721, 1024, 1024, 3357},
};

MS_U16 g_awbDefaultGainPercent[10][18];

static MS_U32 AWB_InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf)
{
    MS_S64 nDividend;
    MS_S64 nDivisor;
    MS_S64 nRemainder = 0;
    MS_S64 first_out;
    MS_U32 nResult;

    nDividend = Base * (Xin - XinL);
    nDivisor = XinR - XinL;
    first_out = CamOsMathDivS64(nDividend, nDivisor, &nRemainder);
    nDividend = first_out * ((MS_S64)YinR - YinL) + (MS_S64)Base * YinL + BaseHalf;
    nResult = CamOsMathDivS64(nDividend, Base, &nRemainder);
    return nResult;
}

MS_S32 DRV_CAM_AWB_GetParamFromCfg(cam_awb_handle_t *handle)
{
    MS_S32 i;
    MS_U16 pColorTemp[10];

    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_COLOR_TEMP, pColorTemp);
    for (i = 0; i < 10; i++)
        handle->AwbParam.stAwbCtCurve[i].u2ColorTemp = pColorTemp[i];
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_SPEED, &handle->AwbParam.Awb.uSpeed);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_CONV_THD, &handle->AwbParam.Awb.uConvInThd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_CONV_OUT_THD, &handle->AwbParam.Awb.uConvOutThd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_COUNT_THD, &handle->AwbParam.u2CountThd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LIGHT_CT, handle->AwbParam.stAwbLightArea);
    handle->pLightArea = handle->AwbParam.stAwbLightArea;
    DRV_CAM_AWB_UpdateLightAeraHighPrecision(handle);
    DRV_CAM_AWB_UpdateCTCurve(handle);
    memcpy(handle->AwbParam.stAwbCaliLightArea, handle->AwbParam.stAwbLightArea, sizeof(handle->AwbParam.stAwbCaliLightArea));
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LIGHT_START, &handle->AwbParam.u2LightStart);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LIGHT_END, &handle->AwbParam.u2LightEnd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LIGHT_WEIGHT, handle->AwbParam.Awb.u2LvWeight);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_PERFER_R_RATIO, handle->AwbParam.Awb.u2PreferRRatio);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_PERFER_B_RATIO, handle->AwbParam.Awb.u2PreferBRatio);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LUM_MAX, &handle->AwbParam.u2LumMax);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LUM_MIN, &handle->AwbParam.u2LumMin);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_MIX_THIRD_THD, &handle->AwbParam.uMixThirdThd);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_DEFAULT_RATIO, handle->AwbParam.u2AwbDefaultGainPercent);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->isp_dbg_buf_handle, E_DBG_AWB_LOW_LUX_THD, &handle->AwbParam.u2LowLuxThd);
    return 0;
}

MS_S32 DRV_CAM_AWB_RBgainToXY(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain, MS_S32 *x, MS_S32 *y)
{
    MS_S32 nX;
    MS_S32 nY;

    nX = 102400 / nRgain;
    nY = 102400 / nBgain;
    *x = nX;
    *y = nY;
    return 0;
}

MS_U16 DRV_CAM_AWB_RBgainToAngle(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain)
{
    MS_S16 RGratio;
    MS_S16 BGratio;
    MS_S16 G_R;
    MS_S16 G_B;
    MS_S16 tmp;
    MS_U16 angle = 0;

    RGratio = 102400 / nRgain;
    BGratio = 102400 / nBgain;
    G_R = 100 - RGratio;
    G_B = 100 - BGratio;

    if (abs(G_R) >= abs(G_B))
    {
        if (RGratio == 100)
            return 0;
        tmp = G_B * 100 / G_R;
        if (RGratio >= 100)
            angle = g_angleRTbl[tmp + 100];
        else
            angle = g_angleLTbl[100 - tmp];
    }
    else
    {
        if (BGratio == 100)
            return 0;
        tmp = G_R * 100 / G_B;
        if (BGratio >= 100)
            angle = g_angleUTbl[tmp + 100];
        else
            angle = g_angleDTbl[100 - tmp];
    }
    return angle;
}

void DRV_CAM_AWB_UpdateCTCurve(cam_awb_handle_t *handle)
{
    MS_U8 i;

    for (i = 0; i < 10; i++)
    {
        handle->AwbParam.stAwbCtCurve[i].u2Rgain = 204800 / (handle->pLightArea[i].P0_X + handle->pLightArea[i].P3_X);
        handle->AwbParam.stAwbCtCurve[i].u2Bgain = 204800 / (handle->pLightArea[i].P0_Y + handle->pLightArea[i].P1_Y);
        handle->sAngleLut.i4X[i] = DRV_CAM_AWB_RBgainToAngle(handle, handle->AwbParam.stAwbCtCurve[i].u2Rgain, handle->AwbParam.stAwbCtCurve[i].u2Bgain);
        handle->sAngleLut.i4Y[i] = handle->AwbParam.stAwbCtCurve[i].u2ColorTemp;
    }
    handle->sAngleLut.u2NumOfPoints = 10;
}

MS_S32 DRV_CAM_AWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle)
{
    int i;
    int j;

    for (i = 0; i < 19; i++)
    {
        j = i / 2;
        if (i % 2 == 0)
        {
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_X = handle->pLightArea[j].P0_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_Y = handle->pLightArea[j].P0_Y;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_X = handle->pLightArea[j].P1_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_Y = handle->pLightArea[j].P1_Y;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_X = handle->pLightArea[j].P2_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_Y = handle->pLightArea[j].P2_Y;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_X = handle->pLightArea[j].P3_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_Y = handle->pLightArea[j].P3_Y;
        }
        else
        {
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_X = (handle->pLightArea[j].P0_X + handle->pLightArea[j + 1].P0_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_Y = (handle->pLightArea[j].P0_Y + handle->pLightArea[j + 1].P0_Y) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_X = (handle->pLightArea[j].P1_X + handle->pLightArea[j + 1].P1_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_Y = (handle->pLightArea[j].P1_Y + handle->pLightArea[j + 1].P1_Y) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_X = (handle->pLightArea[j].P2_X + handle->pLightArea[j + 1].P2_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_Y = (handle->pLightArea[j].P2_Y + handle->pLightArea[j + 1].P2_Y) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_X = (handle->pLightArea[j].P3_X + handle->pLightArea[j + 1].P3_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_Y = (handle->pLightArea[j].P3_Y + handle->pLightArea[j + 1].P3_Y) / 2;
        }
    }
    return 0;
}

MS_S32 DRV_CAM_AWB_GetLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y, MS_U16 StartIdx, MS_U16 EndIdx, MS_CAM_BOOL *bAreaEnable)
{
    MS_S32 index;
    MS_S32 light_area = lightnum;
    MS_S32 ratio;
    MS_S32 bound;

    for (index = StartIdx; index <= EndIdx; index++)
    {
        if (bAreaEnable != NULL && bAreaEnable[index] == E_MS_FALSE)
            continue;

        if (plightarea[index].P0_X == plightarea[index].P1_X)
        {
            bound = plightarea[index].P0_X;
            if (bound > x)
                continue;
        }
        else if (plightarea[index].P1_Y != plightarea[index].P0_Y)
        {
            ratio = ((plightarea[index].P1_X - plightarea[index].P0_X) * 1024) / (plightarea[index].P1_Y - plightarea[index].P0_Y);
            bound = plightarea[index].P0_X + ((y - plightarea[index].P0_Y) * ratio) / 1024;
            if (bound > x)
                continue;
        }

        if (plightarea[index].P2_X == plightarea[index].P3_X)
        {
            bound = plightarea[index].P2_X;
            if (bound < x)
                continue;
        }
        else if (plightarea[index].P3_Y != plightarea[index].P2_Y)
        {
            ratio = ((plightarea[index].P3_X - plightarea[index].P2_X) * 1024) / (plightarea[index].P3_Y - plightarea[index].P2_Y);
            bound = plightarea[index].P2_X + ((y - plightarea[index].P2_Y) * ratio) / 1024;
            if (bound < x)
                continue;
        }

        if (plightarea[index].P1_Y <= y && y <= plightarea[index].P0_Y)
        {
            light_area = index;
            break;
        }
    }
    return light_area;
}

MS_S32 DRV_CAM_AWB_GetLightAreaUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude)
{
    MS_S32 light_area;

    light_area = DRV_CAM_AWB_GetLightArea(handle, handle->AwbParam.stAwbLightUserArea, 4, x, y, 0, 3, NULL);
    if (light_area < 4)
    {
        *nLightIdx = light_area;
        *bExclude = handle->AwbParam.Adv.stUserArea[light_area].bExclude;
    }
    else
    {
        *nLightIdx = 4;
    }
    return light_area;
}

void DRV_CAM_AWB_GetLightAreaUserPro(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude)
{
    MS_S32 light_area_include;
    MS_S32 light_area_exclude;
    MS_U8 StartIdx = *nLightIdx;
    MS_CAM_BOOL bFoundInExclude = *bExclude;

    *nLightIdx = 8;
    if (handle->AwbParam.Include.bEnable)
    {
        light_area_include = DRV_CAM_AWB_GetLightArea(handle, handle->AwbParam.stAwbLightUserProIncludeArea, 8, x, y, StartIdx, 7, handle->AwbParam.Include.bAreaEnable);
        if (light_area_include < 8)
            *nLightIdx = light_area_include;
    }

    if (handle->AwbParam.Exclude.bEnable && bFoundInExclude == E_MS_FALSE)
    {
        light_area_exclude = DRV_CAM_AWB_GetLightArea(handle, handle->AwbParam.stAwbLightUserProExcludeArea, 8, x, y, 0, 7, handle->AwbParam.Exclude.bAreaEnable);
        if (light_area_exclude < 8)
        {
            if (handle->AwbParam.Exclude.stFilter[light_area_exclude].u2Count >= handle->AwbParam.Exclude.stFilter[light_area_exclude].u2CountThd)
                *bExclude = E_MS_TRUE;
        }
    }
}

void DRV_CAM_AWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, int x, int y, int index, AWB_STATIS_SELECT_MODE statissrc)
{
    int CtInd;
    int light_area;

    for (CtInd = handle->AwbParam.u2LightStart * 2; CtInd <= handle->AwbParam.u2LightEnd * 2; CtInd++)
    {
        if (plightarea[CtInd].P0_X <= x && x <= plightarea[CtInd].P2_X && plightarea[CtInd].P1_Y <= y && y <= plightarea[CtInd].P0_Y)
        {
            light_area = CtInd;
            if (statissrc == E_AWB_STATIS_LONG)
            {
                handle->sLightCountHighPre[light_area].u4SumR += handle->AwbStatisLong.Avgs[index].uAvgR;
                handle->sLightCountHighPre[light_area].u4SumG += handle->AwbStatisLong.Avgs[index].uAvgG;
                handle->sLightCountHighPre[light_area].u4SumB += handle->AwbStatisLong.Avgs[index].uAvgB;
            }
            else if (statissrc == E_AWB_STATIS_SHORT)
            {
                handle->sLightCountHighPre[light_area].u4SumR += handle->AwbStatisShort.Avgs[index].uAvgR;
                handle->sLightCountHighPre[light_area].u4SumG += handle->AwbStatisShort.Avgs[index].uAvgG;
                handle->sLightCountHighPre[light_area].u4SumB += handle->AwbStatisShort.Avgs[index].uAvgB;
            }
            handle->sLightCountHighPre[light_area].u4Count++;
        }
    }
}

void DRV_CAM_AWB_CheckSpecialCaseCnt(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y)
{
    MS_U8 CaseIndex;
    MS_U8 ZoneIndex;
    MS_S32 Dist;
    MS_S32 CenterX;
    MS_S32 CenterY;
    MS_U32 Radius;

    for (CaseIndex = 0; CaseIndex < handle->sSpecial.strParam.u4CaseNum; CaseIndex++)
    {
        for (ZoneIndex = 0; ZoneIndex < handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_ZoneNum; ZoneIndex++)
        {
            CenterX = handle->sSpecial.strParam.strCase[CaseIndex].u2Group1_CenterX[ZoneIndex];
            CenterY = handle->sSpecial.strParam.strCase[CaseIndex].u2Group1_CenterY[ZoneIndex];
            Radius = handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_Radius[ZoneIndex];
            Dist = (x - CenterX) * (x - CenterX) + (y - CenterY) * (y - CenterY);
            if (Dist <= Radius * Radius)
            {
                handle->sSpecial.strInfo.u4Group1Cnt[CaseIndex]++;
                break;
            }
        }

        for (ZoneIndex = 0; ZoneIndex < handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_ZoneNum; ZoneIndex++)
        {
            CenterX = handle->sSpecial.strParam.strCase[CaseIndex].u2Group2_CenterX[ZoneIndex];
            CenterY = handle->sSpecial.strParam.strCase[CaseIndex].u2Group2_CenterY[ZoneIndex];
            Radius = handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_Radius[ZoneIndex];
            Dist = (x - CenterX) * (x - CenterX) + (y - CenterY) * (y - CenterY);
            if (Dist <= Radius * Radius)
            {
                handle->sSpecial.strInfo.u4Group2Cnt[CaseIndex]++;
                break;
            }
        }
    }
}

void DRV_CAM_AWB_CheckSpecialCaseRatio(cam_awb_handle_t *handle)
{
    MS_U8 CaseIndex;
    MS_U8 CtIndex;
    MS_S32 Percent;
    MS_S32 BV = handle->AwbInputParameter->nBV;
    MS_S32 TargetRatio;
    MS_S32 CurRatio;
    INTP_LUT_P temp;

    for (CaseIndex = 0; CaseIndex < handle->sSpecial.strParam.u4CaseNum; CaseIndex++)
    {
        Percent = AWB_MIN(handle->sSpecial.strInfo.u4Group1Cnt[CaseIndex] * 100 / (((handle->AwbInputParameter->HDRMode == 1) ? 128 * 90 * 2 : 128 * 90) / handle->AwbParam.u2SubSampleX / handle->AwbParam.u2SubSampleY), 100);
        if (handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_CntLutNodeNum == 0)
        {
            handle->sSpecial.strInfo.u4Group1CntRatio[CaseIndex] = 100;
        }
        else
        {
            temp.u2NumOfPoints = handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_CntLutNodeNum;
            temp.i4X = handle->sSpecial.strParam.strCase[CaseIndex].s4Group1_CntLutX;
            temp.i4Y = handle->sSpecial.strParam.strCase[CaseIndex].s4Group1_CntLutY;
            handle->sSpecial.strInfo.u4Group1CntRatio[CaseIndex] = IQ_UTILITY_InterpLutP(temp, Percent);
        }

        Percent = AWB_MIN(handle->sSpecial.strInfo.u4Group2Cnt[CaseIndex] * 100 / ((handle->AwbInputParameter->HDRMode == 1) ? 128 * 90 : 128 * 90 / 2), 100);
        if (handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_CntLutNodeNum == 0)
        {
            handle->sSpecial.strInfo.u4Group2CntRatio[CaseIndex] = 100;
        }
        else
        {
            temp.u2NumOfPoints = handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_CntLutNodeNum;
            temp.i4X = handle->sSpecial.strParam.strCase[CaseIndex].s4Group2_CntLutX;
            temp.i4Y = handle->sSpecial.strParam.strCase[CaseIndex].s4Group2_CntLutY;
            handle->sSpecial.strInfo.u4Group2CntRatio[CaseIndex] = IQ_UTILITY_InterpLutP(temp, Percent);
        }

        if (handle->sSpecial.strParam.strCase[CaseIndex].uBvLutNodeNum == 0)
        {
            handle->sSpecial.strInfo.u4BvRatio[CaseIndex] = 1024;
        }
        else
        {
            temp.u2NumOfPoints = handle->sSpecial.strParam.strCase[CaseIndex].uBvLutNodeNum;
            temp.i4X = handle->sSpecial.strParam.strCase[CaseIndex].s4BvLutX;
            temp.i4Y = handle->sSpecial.strParam.strCase[CaseIndex].s4BvLutY;
            handle->sSpecial.strInfo.u4BvRatio[CaseIndex] = IQ_UTILITY_InterpLutP(temp, BV);
        }

        TargetRatio = handle->sSpecial.strInfo.u4Group1CntRatio[CaseIndex] * handle->sSpecial.strInfo.u4Group2CntRatio[CaseIndex] * handle->sSpecial.strInfo.u4BvRatio[CaseIndex] / 1024 / 100;
        CurRatio = (handle->sSpecial.u4HistCaseRatio[CaseIndex] * 80 + TargetRatio * 20 + 50) / 100;
        if (CurRatio == handle->sSpecial.u4HistCaseRatio[CaseIndex])
        {
            if ((MS_U32)CurRatio < (MS_U32)TargetRatio)
                CurRatio++;
            else if ((MS_U32)CurRatio > (MS_U32)TargetRatio)
                CurRatio--;
        }
        handle->sSpecial.u4HistCaseRatio[CaseIndex] = CurRatio;
        handle->sSpecial.strInfo.u4CaseRatio[CaseIndex] = CurRatio;

        for (CtIndex = 0; CtIndex < 10; CtIndex++)
        {
            if (handle->sSpecial.strParam.strCase[CaseIndex].eMode == E_AWB_SPECIAL_WEIGHTCTRL)
                handle->sSpecial.strInfo.u2CaseWeight[CaseIndex][CtIndex] = IQ_UTILITY_Interp(0, 100, 100, handle->sSpecial.strParam.strCase[CaseIndex].u2Weight[CtIndex], CurRatio);
            else
                handle->sSpecial.strInfo.u2CaseWeight[CaseIndex][CtIndex] = 100;

            if (CaseIndex == 0)
                handle->sSpecial.strInfo.u2SpecialWeight[CtIndex] = handle->sSpecial.strInfo.u2CaseWeight[0][CtIndex];
            else
                handle->sSpecial.strInfo.u2SpecialWeight[CtIndex] = handle->sSpecial.strInfo.u2SpecialWeight[CtIndex] * handle->sSpecial.strInfo.u2CaseWeight[CaseIndex][CtIndex] / 100;
        }
    }
}

void DRV_CAM_AWB_MixSpecialCasePreferGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U8 CaseIndex;
    MS_BOOL PreferGainEn;
    MS_U32 TmpRgain;
    MS_U32 TmpBgain;

    for (CaseIndex = 0; CaseIndex < handle->sSpecial.strParam.u4CaseNum; CaseIndex++)
    {
        PreferGainEn = 0;
        handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex] = 1024;
        handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex] = 1024;
        if (handle->sSpecial.strParam.strCase[CaseIndex].eMode == E_AWB_SPECIAL_PREFER_CT)
        {
            DRV_CAM_AWB_ColorTempToGain(handle, handle->sSpecial.strParam.strCase[CaseIndex].u4PreferCT, &TmpRgain, &TmpBgain);
            handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex] = TmpRgain;
            handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex] = TmpBgain;
            PreferGainEn = 1;
        }
        else if (handle->sSpecial.strParam.strCase[CaseIndex].eMode == E_AWB_SPECIAL_PREFER_GAIN)
        {
            handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex] = handle->sSpecial.strParam.strCase[CaseIndex].u2PreferRgain;
            handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex] = handle->sSpecial.strParam.strCase[CaseIndex].u2PreferBgain;
            PreferGainEn = 1;
        }

        if (PreferGainEn)
        {
            *rgain = IQ_UTILITY_Interp(0, 100, *rgain, handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex], handle->sSpecial.strInfo.u4CaseRatio[CaseIndex]);
            *bgain = IQ_UTILITY_Interp(0, 100, *bgain, handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex], handle->sSpecial.strInfo.u4CaseRatio[CaseIndex]);
        }
    }
}

MS_S32 DRV_CAM_AWB_GetLightWeight(cam_awb_handle_t *handle, MS_U16 lightsouce, MS_U32 lv, MS_U16 *weight)
{
    MS_U32 lv_index;
    MS_U32 i;
    MS_S32 pointnum;
    MS_S32 weight1;
    MS_S32 weight2;
    MS_S32 final_weight;
    MS_U16 max_weight = 0;

    for (i = 0; i < 18; i++)
    {
        if (handle->AwbParam.Awb.u2LvWeight[lightsouce][i] > max_weight)
            max_weight = handle->AwbParam.Awb.u2LvWeight[lightsouce][i];
    }

    if (lv < 170)
    {
        lv_index = lv / 10;
        pointnum = lv % 10;
        weight1 = handle->AwbParam.Awb.u2LvWeight[lightsouce][lv_index];
        if (pointnum == 0)
        {
            *weight = weight1;
        }
        else
        {
            weight2 = handle->AwbParam.Awb.u2LvWeight[lightsouce][lv_index + 1];
            final_weight = (pointnum * (weight2 - weight1)) / 10 + weight1;
            if (final_weight < 0)
                *weight = 0;
            else if (final_weight > max_weight)
                *weight = max_weight;
            else
                *weight = final_weight;
        }
    }
    else
    {
        *weight = handle->AwbParam.Awb.u2LvWeight[lightsouce][17];
    }
    return 0;
}

MS_S32 DRV_CAM_AWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight)
{
    MS_U32 lv_index;
    MS_U32 i;
    MS_S32 pointnum;
    MS_S32 weight1;
    MS_S32 weight2;
    MS_S32 final_weight;
    MS_U16 max_weight = 0;

    for (i = 0; i < 18; i++)
    {
        if (weight_table[i] > max_weight)
            max_weight = weight_table[i];
    }

    if (lv < 170)
    {
        lv_index = lv / 10;
        pointnum = lv % 10;
        weight1 = weight_table[lv_index];
        if (pointnum == 0)
        {
            *weight = weight1;
        }
        else
        {
            weight2 = weight_table[lv_index + 1];
            final_weight = (pointnum * (weight2 - weight1)) / 10 + weight1;
            if (final_weight < 0)
            {
                *weight = 0;
                CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight= %03u\n", __FUNCTION__, pointnum, weight1, weight2, final_weight);
            }
            else if (final_weight > max_weight)
            {
                *weight = max_weight;
                CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight= %03u\n", __FUNCTION__, pointnum, weight1, weight2, final_weight);
            }
            else
            {
                *weight = final_weight;
            }
        }
    }
    else
    {
        *weight = weight_table[17];
    }
    return 0;
}

MS_U32 DRV_CAM_AWB_GetBlendValue(cam_awb_handle_t *handle, MS_U32 weight1, MS_U32 weight2, MS_U16 value1, MS_U16 value2)
{
    MS_U64 total = (MS_U64)weight1 + weight2;
    MS_U64 nRemainder = 0;

    if (value1 == value2)
        return value1;
    if (total == 0)
        return 0;

    return CamOsMathDivU64((MS_U64)value1 * weight1 + (MS_U64)value2 * weight2 + (total >> 1), total, &nRemainder);
}

MS_U32 DRV_CAM_AWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value)
{
    MS_U32 change_gain;

    if (uSpeed < 100)
    {
        change_gain = (curr_value * (100 - uSpeed) + final_value * uSpeed) / 100;
        if (curr_value != final_value && change_gain == curr_value)
        {
            if (final_value > change_gain)
                change_gain++;
            else
                change_gain--;
        }
    }
    else
    {
        change_gain = final_value;
    }
    return change_gain;
}

MS_U32 DRV_CAM_AWB_CcmInter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x1000) ? (MS_S32)(yinR - 0x2000) : (MS_S32)yinR;
    yinL2 = (yinL > 0x1000) ? (MS_S32)(yinL - 0x2000) : (MS_S32)yinL;

    if (doInter == 1 && yinR != yinL)
    {
        if (xin > xinR)
        {
            out2 = yinR;
        }
        else if (xin < xinL)
        {
            out2 = yinL;
        }
        else
        {
            MS_U32 out;

            out = AWB_InterpXBase(xin, xinL, xinR, yinL2, yinR2, 1024, 512);
            out2 = out;
        }
    }
    else
    {
        out2 = yinR;
    }
    return out2;
}

MS_S32 DRV_CAM_AWB_ColorTempToGain(cam_awb_handle_t *handle, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain)
{
    MS_S32 nRgain = 1;
    MS_S32 nBgain = 1;
    MS_S32 gain_offset;
    MS_S32 gain_total;
    MS_S32 ct_offset;
    MS_S32 ct_total;
    MS_S32 index;
    MS_S32 nReturn = -1;

    for (index = 0; index < 10; index++)
    {
        if (handle->AwbParam.stAwbCtCurve[index].u2ColorTemp <= nCT)
            break;
    }

    if (index < 10)
    {
        if (index == 0)
        {
            nRgain = handle->AwbParam.stAwbCtCurve[0].u2Rgain;
            nBgain = handle->AwbParam.stAwbCtCurve[0].u2Bgain;
            nReturn = 0;
        }
        else
        {
            ct_total = handle->AwbParam.stAwbCtCurve[index - 1].u2ColorTemp - handle->AwbParam.stAwbCtCurve[index].u2ColorTemp;
            if (ct_total > 0)
            {
                ct_offset = nCT - handle->AwbParam.stAwbCtCurve[index].u2ColorTemp;

                gain_total = handle->AwbParam.stAwbCtCurve[index - 1].u2Rgain - handle->AwbParam.stAwbCtCurve[index].u2Rgain;
                gain_offset = (ct_offset * gain_total) / ct_total;
                nRgain = handle->AwbParam.stAwbCtCurve[index].u2Rgain + gain_offset;
                if (nRgain < 1)
                    nRgain = 1;

                gain_total = handle->AwbParam.stAwbCtCurve[index - 1].u2Bgain - handle->AwbParam.stAwbCtCurve[index].u2Bgain;
                gain_offset = (ct_offset * gain_total) / ct_total;
                nBgain = handle->AwbParam.stAwbCtCurve[index].u2Bgain + gain_offset;
                if (nBgain < 1)
                    nBgain = 1;

                nReturn = 0;
            }
        }
    }

    *nCtRgain = nRgain;
    *nCtBgain = nBgain;
    return nReturn;
}

void DRV_CAM_AWB_UpdateStatisFilterThd(cam_awb_handle_t *handle)
{
    INTP_LUT_P temp;

    if (handle->sStatisFilter.strParam.u4NodeNum)
    {
        temp.u2NumOfPoints = handle->sStatisFilter.strParam.u4NodeNum;
        temp.i4X = handle->sStatisFilter.strParam.s4LutX_BV;
        temp.i4Y = handle->sStatisFilter.strParam.s4LutY_HighThd;
        handle->AwbParam.u2LumMax = IQ_UTILITY_InterpLutP(temp, handle->AwbInputParameter->nBV);
        temp.i4Y = handle->sStatisFilter.strParam.s4LutY_LowThd;
        handle->AwbParam.u2LumMin = IQ_UTILITY_InterpLutP(temp, handle->AwbInputParameter->nBV);
    }
    else
    {
        handle->AwbParam.u2LumMax = 224;
        handle->AwbParam.u2LumMin = 4;
    }
}

void DRV_CAM_AWB_UpdateStatisNrLevel(cam_awb_handle_t *handle)
{
    INTP_LUT_P temp;

    if (handle->sStatisNr.strParam.u4NodeNum)
    {
        temp.u2NumOfPoints = handle->sStatisNr.strParam.u4NodeNum;
        temp.i4X = handle->sStatisNr.strParam.s4LutX_BV;
        temp.i4Y = handle->sStatisNr.strParam.s4LutY_SfLvl;
        handle->sStatisNr.uCurSfLvl = AWB_MIN(IQ_UTILITY_InterpLutP(temp, handle->AwbInputParameter->nBV), 4);
        temp.i4Y = handle->sStatisNr.strParam.s4LutY_TfLvl;
        handle->sStatisNr.uCurTfLvl = AWB_MIN(IQ_UTILITY_InterpLutP(temp, handle->AwbInputParameter->nBV), 63);
    }
    else
    {
        handle->sStatisNr.uCurSfLvl = 0;
        handle->sStatisNr.uCurTfLvl = 0;
    }
}

MS_S32 DRV_CAM_AWB_SetBlockValidSize(cam_awb_handle_t *handle)
{
    MS_U16 MaxW;
    MS_U16 MaxH;
    MS_U16 MaxRatio;

    DRV_CAM_AWB_UpdateStatisNrLevel(handle);

    MaxW = handle->AwbInputParameter->tCrop.width / 128;
    MaxH = handle->AwbInputParameter->tCrop.height / 90;
    if (MaxW % 2)
        MaxW--;
    if (MaxH % 2)
        MaxH--;

    handle->uEffectBlkNumX = handle->AwbInputParameter->tBlock.u2BlkNum_x;
    handle->uEffectBlkNumY = handle->AwbInputParameter->tBlock.u2BlkNum_y;

    handle->sStatisNr.uXStep = AWB_MAX((MaxW - 4) / 4, 2);
    handle->sStatisNr.uYStep = AWB_MAX((MaxH - 2) / 4, 2);
    if (handle->sStatisNr.uXStep % 2)
        handle->sStatisNr.uXStep++;
    if (handle->sStatisNr.uYStep % 2)
        handle->sStatisNr.uYStep++;

    handle->AwbOutputParameter->nSize = handle->AwbInputParameter->nSize;
    handle->AwbOutputParameter->tCrop = handle->AwbInputParameter->tCrop;
    handle->AwbOutputParameter->tBlock.u2BlkNum_x = handle->AwbInputParameter->tBlock.u2BlkNum_x;
    handle->AwbOutputParameter->tBlock.u2BlkNum_y = handle->AwbInputParameter->tBlock.u2BlkNum_y;
    handle->AwbOutputParameter->tBlock.u2BlkVaild_x = AWB_MIN(handle->sStatisNr.uXStep * handle->sStatisNr.uCurSfLvl + 4, MaxW);
    handle->AwbOutputParameter->tBlock.u2BlkVaild_y = AWB_MIN(handle->sStatisNr.uYStep * handle->sStatisNr.uCurSfLvl + 2, MaxH);
    handle->AwbOutputParameter->tBlock.u2BlkValidLowLux_x = handle->AwbOutputParameter->tBlock.u2BlkVaild_x;
    handle->AwbOutputParameter->tBlock.u2BlkValidLowLux_y = handle->AwbOutputParameter->tBlock.u2BlkVaild_y;

    MaxRatio = AWB_MIN(handle->AwbOutputParameter->tBlock.u2BlkVaild_x * handle->AwbOutputParameter->tBlock.u2BlkVaild_y / 4, 16);
    if (handle->AwbParam.uDbgLevel == 5)
        handle->AwbOutputParameter->tBlock.AccEnhanceRatio = 1;
    else
        handle->AwbOutputParameter->tBlock.AccEnhanceRatio = clamp_t(MS_U8, 300 / AWB_MAX(handle->AwbInputParameter->CurYx10, 1), 1, MaxRatio);

    if (handle->AwbParam.uDbgLevel == 6)
    {
        CamOsPrintf("[AWB_DEBUG_STATIS_NR] ImageW = %d, ImageH = %d, BV = %d\n", handle->AwbInputParameter->tCrop.width, handle->AwbInputParameter->tCrop.height, handle->AwbInputParameter->nBV);
        CamOsPrintf("[AWB_DEBUG_STATIS_NR] Xstep  = %d, Ystep  = %d, SfLvl = %d\n", handle->sStatisNr.uXStep, handle->sStatisNr.uYStep, handle->sStatisNr.uCurSfLvl);
        CamOsPrintf("[AWB_DEBUG_STATIS_NR] ValidX = %d, ValidY = %d, AccRario = %d, MaxRatio = %d\n", handle->AwbOutputParameter->tBlock.u2BlkVaild_x, handle->AwbOutputParameter->tBlock.u2BlkVaild_y, handle->AwbOutputParameter->tBlock.AccEnhanceRatio, MaxRatio);
    }
    return 0;
}

void DRV_CAM_AWB_StatisSmooth(cam_awb_handle_t *handle)
{
    int x;
    int y;
    int index;
    int SmoothStr = handle->sStatisNr.uCurTfLvl;

    if (handle->AwbParam.uDbgLevel == 6)
        CamOsPrintf("[AWB_DEBUG_STATIS_NR] TfLvl = %d\n", SmoothStr);

    if (handle->IsFirstStable == 1 && handle->u4SyncFrameCnt > 30)
        handle->bAwbInitSatis = E_MS_FALSE;

    if (handle->bAwbInitSatis == E_MS_TRUE)
    {
        memcpy(&handle->AwbStatisLong, handle->AwbInputParameter->pAwbStatis, sizeof(IspAwbStatis_t));
        if (handle->AwbInputParameter->HDRMode == 1)
            memcpy(&handle->AwbStatisShort, handle->AwbInputParameter->pAwbStatisShort, sizeof(IspAwbStatis_t));
        return;
    }

    if (handle->AwbInputParameter->CurYx10 >= 1280 || handle->s4PreCurYx10 >= 1280 || abs(handle->AwbInputParameter->CurYx10 - handle->s4PreCurYx10) >= 100)
        SmoothStr = 0;

    for (y = 0; y < 90; y++)
    {
        for (x = 0; x < 128; x++)
        {
            index = y * 128 + x;
            handle->AwbStatisLong.Avgs[index].uAvgR = (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR * (128 - SmoothStr) + handle->AwbStatisLong.Avgs[index].uAvgR * SmoothStr + 64) / 128;
            handle->AwbStatisLong.Avgs[index].uAvgG = (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG * (128 - SmoothStr) + handle->AwbStatisLong.Avgs[index].uAvgG * SmoothStr + 64) / 128;
            handle->AwbStatisLong.Avgs[index].uAvgB = (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB * (128 - SmoothStr) + handle->AwbStatisLong.Avgs[index].uAvgB * SmoothStr + 64) / 128;
        }
    }

    if (handle->AwbInputParameter->HDRMode == 1)
    {
        for (y = 0; y < 90; y++)
        {
            for (x = 0; x < 128; x++)
            {
                index = y * 128 + x;
                handle->AwbStatisShort.Avgs[index].uAvgR = (handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR * (128 - SmoothStr) + handle->AwbStatisShort.Avgs[index].uAvgR * SmoothStr + 64) / 128;
                handle->AwbStatisShort.Avgs[index].uAvgG = (handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG * (128 - SmoothStr) + handle->AwbStatisShort.Avgs[index].uAvgG * SmoothStr + 64) / 128;
                handle->AwbStatisShort.Avgs[index].uAvgB = (handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB * (128 - SmoothStr) + handle->AwbStatisShort.Avgs[index].uAvgB * SmoothStr + 64) / 128;
            }
        }
    }
}

MS_CAM_BOOL DRV_CAM_AWB_CheckCircleArea(cam_awb_handle_t *handle, MS_U32 rg_ratio, MS_U32 bg_ratio, MS_U32 SkinX, MS_U32 SkinY, MS_U32 Radius)
{
    MS_U32 DistX = rg_ratio - SkinX;
    MS_U32 DistY = bg_ratio - SkinY;

    return (DistX * DistX + DistY * DistY <= Radius * Radius) ? E_MS_TRUE : E_MS_FALSE;
}

void DRV_CAM_AWB_FDAWBCheckSkinInd(cam_awb_handle_t *handle)
{
    AWB_FDAWB *pFDAWB = &handle->strFDAWB;
    MS_U32 min_dist = 0;
    MS_U32 dist;
    MS_U32 DistX;
    MS_U32 DistY;
    MS_U16 i;

    pFDAWB->strTmp.u16FaceSkinInd = pFDAWB->strParam.u16SkinAreaNum;

    if (pFDAWB->strInfo.bEffective != E_MS_TRUE)
    {
        return;
    }

    for (i = 0; i < pFDAWB->strParam.u16SkinAreaNum && i < 8; i++)
    {
        DistX = pFDAWB->strInfo.u32FaceAvgX - pFDAWB->strParam.u8SkinAreaCenterX[i];
        DistY = pFDAWB->strInfo.u32FaceAvgY - pFDAWB->strParam.u8SkinAreaCenterY[i];
        dist = DistX * DistX + DistY * DistY;
        if (i == 0 || dist <= min_dist)
        {
            min_dist = dist;
            pFDAWB->strTmp.u16FaceSkinInd = i;
        }
    }

    if (pFDAWB->strInfo.u16FaceSkinInd != pFDAWB->strParam.u16SkinAreaNum && pFDAWB->strInfo.u16FaceSkinInd != pFDAWB->strTmp.u16FaceSkinInd
        && pFDAWB->u16UnStableCnt != pFDAWB->strParam.u16UnStbCntThd)
    {
        pFDAWB->u16UnStableCnt++;
        return;
    }

    pFDAWB->strInfo.u16FaceSkinInd = pFDAWB->strTmp.u16FaceSkinInd;
    pFDAWB->u16UnStableCnt = 0;
}

void DRV_CAM_AWB_FDAWBGetFaceAvg(cam_awb_handle_t *handle)
{
    AWB_FDAWB_PARAM *pParam = &handle->strFDAWB.strParam;
    AWB_FDAWB_INFO *pInfo = &handle->strFDAWB.strInfo;
    AWB_FDAWB_TEMP *pTmp = &handle->strFDAWB.strTmp;
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;
    MS_U32 UpX, UpY, DownX, DownY;
    MS_U16 x;
    MS_U16 y;
    MS_U16 i;

    memset(pTmp, 0, sizeof(*pTmp));

    if (pInfo->u8FaceNum)
    {
        for (y = pInfo->u8FaceCor[1]; y <= pInfo->u8FaceCor[3]; y++)
        {
            for (x = pInfo->u8FaceCor[0]; x <= pInfo->u8FaceCor[2]; x++)
            {
                MS_U8 uAvgR = handle->AwbStatisLong.Avgs[y * 128 + x].uAvgR;
                MS_U8 uAvgG = handle->AwbStatisLong.Avgs[y * 128 + x].uAvgG;
                MS_U8 uAvgB = handle->AwbStatisLong.Avgs[y * 128 + x].uAvgB;

                if (uAvgR >= handle->AwbParam.u2LumMax || uAvgR <= handle->AwbParam.u2LumMin || uAvgG >= handle->AwbParam.u2LumMax || uAvgG <= handle->AwbParam.u2LumMin
                    || uAvgB >= handle->AwbParam.u2LumMax || uAvgB <= handle->AwbParam.u2LumMin)
                {
                    continue;
                }

                rg_ratio = (g_divGTbl[uAvgG] * uAvgR) >> 8;
                bg_ratio = (g_divGTbl[uAvgG] * uAvgB) >> 8;
                for (i = 0; i < pParam->u16SkinAreaNum; i++)
                {
                    if (DRV_CAM_AWB_CheckCircleArea(handle, rg_ratio, bg_ratio, pParam->u8SkinAreaCenterX[i], pParam->u8SkinAreaCenterY[i], pParam->u8SkinAreaRadius[i]) == E_MS_TRUE)
                    {
                        if (y < ((pInfo->u8FaceCor[1] + pInfo->u8FaceCor[3]) >> 1))
                        {
                            pTmp->u16UpCnt++;
                            pTmp->u32UpSumR += uAvgR;
                            pTmp->u32UpSumG += uAvgG;
                            pTmp->u32UpSumB += uAvgB;
                        }
                        else
                        {
                            pTmp->u16DownCnt++;
                            pTmp->u32DownSumR += uAvgR;
                            pTmp->u32DownSumG += uAvgG;
                            pTmp->u32DownSumB += uAvgB;
                        }
                        break;
                    }
                }
            }
        }
    }

    if (pTmp->u16UpCnt > 5)
    {
        UpX = pTmp->u32UpSumR * 100 / pTmp->u32UpSumG;
        UpY = pTmp->u32UpSumB * 100 / pTmp->u32UpSumG;
        pInfo->u32FaceAvgX = UpX;
        pInfo->u32FaceAvgY = UpY;

        if (pTmp->u16DownCnt > 5)
        {
            DownX = pTmp->u32DownSumR * 100 / pTmp->u32DownSumG;
            DownY = pTmp->u32DownSumB * 100 / pTmp->u32DownSumG;
            if (abs((MS_S32)(UpX - DownX)) <= 3 && abs((MS_S32)(UpY - DownY)) <= 3)
            {
                pInfo->u32FaceAvgX = (pTmp->u32UpSumR + pTmp->u32DownSumR) * 100 / (pTmp->u32UpSumG + pTmp->u32DownSumG);
                pInfo->u32FaceAvgY = (pTmp->u32UpSumB + pTmp->u32DownSumB) * 100 / (pTmp->u32UpSumG + pTmp->u32DownSumG);
            }
        }

        if (pInfo->bEffective == E_MS_FALSE)
        {
            pInfo->u32EffectiveCnt++;
            if (pInfo->u32EffectiveCnt > pParam->u16SkinAreaCntThd)
            {
                pInfo->bEffective = E_MS_TRUE;
            }
        }
        else
        {
            pInfo->u32EffectiveCnt = pParam->u16SkinAreaCntThd + 1;
        }
    }
    else if (pInfo->bEffective == E_MS_FALSE)
    {
        pInfo->u32EffectiveCnt = 0;
    }
    else
    {
        pInfo->u32EffectiveCnt--;
        if (pInfo->u32EffectiveCnt == 0)
        {
            pInfo->bEffective = E_MS_FALSE;
        }
    }

    DRV_CAM_AWB_FDAWBCheckSkinInd(handle);

    if (pInfo->bEffective == E_MS_TRUE)
    {
        pInfo->u32FaceTarRgain = (pParam->u8AssignSkinX[pInfo->u16FaceSkinInd] << 10) / AWB_MAX(pInfo->u32FaceAvgX, 1);
        pInfo->u32FaceTarBgain = (pParam->u8AssignSkinY[pInfo->u16FaceSkinInd] << 10) / AWB_MAX(pInfo->u32FaceAvgY, 1);
    }

    if (handle->AwbParam.uDbgLevel == 11)
    {
        CamOsPrintf("=================================================================\n");
        CamOsPrintf("[FDAWB] FaceNum = %u, StartXY = [%u, %u], EndXY = [%u, %u]\n", pInfo->u8FaceNum, pInfo->u8FaceCor[0], pInfo->u8FaceCor[1], pInfo->u8FaceCor[2], pInfo->u8FaceCor[3]);
        CamOsPrintf("[FDAWB] Effective = %d, EffectiveCnt = %u\n", pInfo->bEffective, pInfo->u32EffectiveCnt);
        CamOsPrintf("[FDAWB] FaceAvgX = %u, FaceAvgY = %u, FaceSkinInd = %u, UnstableCnt = %u\n", pInfo->u32FaceAvgX, pInfo->u32FaceAvgY, pInfo->u16FaceSkinInd, handle->strFDAWB.u16UnStableCnt);
        CamOsPrintf("[FDAWB] FaceTarRg = %u, FaceTarBg = %u\n", pInfo->u32FaceTarRgain, pInfo->u32FaceTarBgain);
    }
}

MS_CAM_BOOL DRV_CAM_AWB_FDAWBCheckSkinGray(cam_awb_handle_t *handle, MS_U32 rg_ratio, MS_U32 bg_ratio)
{
    AWB_FDAWB_PARAM *pParam = &handle->strFDAWB.strParam;
    MS_U16 ind = handle->strFDAWB.strInfo.u16FaceSkinInd;
    MS_U8 i;

    if (ind < pParam->u16SkinAreaNum)
    {
        for (i = 0; i < pParam->u8GrayNum[ind]; i++)
        {
            if (DRV_CAM_AWB_CheckCircleArea(handle, rg_ratio, bg_ratio, pParam->u8GrayCenterX[ind][i], pParam->u8GrayCenterY[ind][i], pParam->u8GrayRadius[ind][i]) == E_MS_TRUE)
            {
                return E_MS_TRUE;
            }
        }
    }

    return E_MS_FALSE;
}

static void AWB_AddCount(AWB_LIGHT_COUNT *pCount, const ISP_AWB_AVGS *pAvg, MS_U32 weight)
{
    pCount->u4Count++;
    pCount->u4RegionCount += weight;
    pCount->u4SumR += weight * pAvg->uAvgR;
    pCount->u4SumG += weight * pAvg->uAvgG;
    pCount->u4SumB += weight * pAvg->uAvgB;
}

static void AWB_CountBlock(cam_awb_handle_t *handle, const ISP_AWB_AVGS *pAvg, MS_S32 index, MS_U32 weight, MS_U32 rg_ratio, MS_U32 bg_ratio, AWB_STATIS_SELECT_MODE eStatis)
{
    AWB_FDAWB *pFDAWB = &handle->strFDAWB;
    MS_CAM_BOOL bFace = E_MS_FALSE;
    MS_CAM_BOOL bExclude = E_MS_FALSE;
    MS_U8 user_idx = 4;
    MS_U32 lightsource;

    if (pFDAWB->strParam.bEnable == E_MS_TRUE && pFDAWB->strParam.eMode == E_FDAWB_REFER_TO_SKIN && pFDAWB->strInfo.bEffective == E_MS_TRUE)
    {
        bFace = DRV_CAM_AWB_CheckCircleArea(handle, rg_ratio, bg_ratio, pFDAWB->strInfo.u32FaceAvgX, pFDAWB->strInfo.u32FaceAvgY,
                                            pFDAWB->strParam.u8SkinAreaSkipRadius[pFDAWB->strInfo.u16FaceSkinInd]);
        if (bFace == E_MS_FALSE && DRV_CAM_AWB_FDAWBCheckSkinGray(handle, rg_ratio, bg_ratio) != E_MS_TRUE)
        {
            return;
        }
    }

    if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_ADVANCE)
    {
        if (handle->AwbParam.Adv.bEnable)
        {
            DRV_CAM_AWB_GetLightAreaUser(handle, rg_ratio, bg_ratio, &user_idx, &bExclude);
            if (user_idx < 4 && bExclude == E_MS_FALSE)
            {
                AWB_AddCount(&handle->sUserCount[user_idx], pAvg, weight);
            }
        }
    }
    else if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_PRO)
    {
        for (user_idx = 0; user_idx < 8; user_idx++)
        {
            DRV_CAM_AWB_GetLightAreaUserPro(handle, rg_ratio, bg_ratio, &user_idx, &bExclude);
            if (user_idx < 8)
            {
                AWB_AddCount(&handle->sUserProCount[user_idx], pAvg, weight);
            }
        }

        if (handle->AwbParam.Exclude.bEnable)
        {
            lightsource = DRV_CAM_AWB_GetLightArea(handle, handle->pLightArea, 10, rg_ratio, bg_ratio, handle->AwbParam.u2LightStart, handle->AwbParam.u2LightEnd, NULL);
            if (lightsource < 10)
            {
                AWB_AddCount(&handle->sLightFullWeightCount[lightsource], pAvg, weight);
            }
        }
    }

    if (bFace == E_MS_FALSE && bExclude == E_MS_FALSE)
    {
        lightsource = DRV_CAM_AWB_GetLightArea(handle, handle->pLightArea, 10, rg_ratio, bg_ratio, handle->AwbParam.u2LightStart, handle->AwbParam.u2LightEnd, NULL);
        if (lightsource < 10)
        {
            AWB_AddCount(&handle->sLightCount[lightsource], pAvg, weight);
        }
        if (handle->AwbParam.Awb.eAlgType == E_AWB_ALG_FOCUS && handle->sMultiLS.sParam.bEnable == E_MS_TRUE)
        {
            DRV_CAM_AWB_GetLightAreaHighPrecisionCount(handle, handle->AwbParam.stAwbLightAreaHighPreTotal, 19, rg_ratio, bg_ratio, index, eStatis);
        }
        handle->u4EffectTotalCount++;
    }
}

static void AWB_CountStatis(cam_awb_handle_t *handle, const IspAwbStatis_t *pStatis, AWB_STATIS_SELECT_MODE eStatis, MS_S32 skip_y)
{
    const ISP_AWB_AVGS *pAvg;
    MS_U32 weight;
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;
    MS_S32 index = 0;
    MS_S32 x;
    MS_S32 y;

    for (y = 0; y < handle->uEffectBlkNumY; y += handle->AwbParam.u2SubSampleY)
    {
        for (x = 0; x < handle->uEffectBlkNumX; x += handle->AwbParam.u2SubSampleX)
        {
            pAvg = &pStatis->Avgs[index];
            handle->sTotalCount.u4SumR += pAvg->uAvgR;
            handle->sTotalCount.u4SumG += pAvg->uAvgG;
            handle->sTotalCount.u4SumB += pAvg->uAvgB;
            if (eStatis == E_AWB_STATIS_LONG)
            {
                handle->sTotalCount.u4Count++;
            }

            if (pAvg->uAvgR < handle->AwbParam.u2LumMax && pAvg->uAvgR > handle->AwbParam.u2LumMin && pAvg->uAvgG < handle->AwbParam.u2LumMax && pAvg->uAvgG > handle->AwbParam.u2LumMin
                && pAvg->uAvgB < handle->AwbParam.u2LumMax && pAvg->uAvgB > handle->AwbParam.u2LumMin && handle->AwbParam.Awb.eAwbState == 0)
            {
                handle->sGrayWorldCount.u4SumR += pAvg->uAvgR;
                handle->sGrayWorldCount.u4SumG += pAvg->uAvgG;
                handle->sGrayWorldCount.u4SumB += pAvg->uAvgB;
                handle->sGrayWorldCount.u4Count++;

                rg_ratio = (g_divGTbl[pAvg->uAvgG] * pAvg->uAvgR) >> 8;
                bg_ratio = (g_divGTbl[pAvg->uAvgG] * pAvg->uAvgB) >> 8;
                weight = handle->AwbParam.Awb.u4WeightWin[g_mapYTbl[y]][g_mapXTbl[x]];
                if (weight)
                {
                    AWB_CountBlock(handle, pAvg, index, weight, rg_ratio, bg_ratio, eStatis);
                }

                if (handle->sSpecial.strParam.u4CaseNum)
                {
                    DRV_CAM_AWB_CheckSpecialCaseCnt(handle, rg_ratio, bg_ratio);
                }
            }
            index += handle->AwbParam.u2SubSampleX;
        }
        index += skip_y * handle->uEffectBlkNumX;
    }
}

MS_S32 DRV_CAM_AWB_GetStatisticsExt(cam_awb_handle_t *handle)
{
    MS_S32 skip_y = handle->AwbParam.u2SubSampleY - 1;
    MS_S32 rg_ratio;
    MS_S32 bg_ratio;
    MS_U32 DistX;
    MS_U32 DistY;

    memset(&handle->sTotalCount, 0, sizeof(handle->sTotalCount));
    memset(handle->sLightCount, 0, sizeof(handle->sLightCount));
    memset(handle->sLightCountHighPre, 0, sizeof(handle->sLightCountHighPre));
    memset(handle->sUserCount, 0, sizeof(handle->sUserCount));
    memset(&handle->sGrayWorldCount, 0, sizeof(handle->sGrayWorldCount));
    memset(&handle->sSpecial.strInfo, 0, sizeof(handle->sSpecial.strInfo));
    memset(handle->sUserProCount, 0, sizeof(handle->sUserProCount));
    memset(handle->sLightFullWeightCount, 0, sizeof(handle->sLightFullWeightCount));
    handle->u4EffectTotalCount = 0;

    handle->AwbParam.u2SubSampleY = 1;
    handle->AwbParam.u2SubSampleX = (handle->uEffectBlkNumX == 128 && handle->uEffectBlkNumY == 90) ? 2 : 1;

    if (handle->AwbInputParameter->HDRMode != 1 || handle->sStatisSelect.strParam.eMode != E_AWB_STATIS_SHORT)
    {
        AWB_CountStatis(handle, &handle->AwbStatisLong, E_AWB_STATIS_LONG, skip_y);
    }

    if (handle->AwbInputParameter->HDRMode == 1 && handle->sStatisSelect.strParam.eMode != E_AWB_STATIS_LONG)
    {
        AWB_CountStatis(handle, &handle->AwbStatisShort, E_AWB_STATIS_SHORT, skip_y);
    }

    handle->sDNDetection.strInfo.bNight2Day = E_MS_FALSE;
    if (handle->sDNDetection.strParam.bEnable == E_MS_TRUE)
    {
        bg_ratio = (handle->sTotalCount.u4SumB * 100) / AWB_MAX(handle->sTotalCount.u4SumG, 1);
        rg_ratio = (handle->sTotalCount.u4SumR * 100) / AWB_MAX(handle->sTotalCount.u4SumG, 1);
        DistX = abs(rg_ratio - 100);
        DistY = abs(bg_ratio - 100);
        handle->sDNDetection.strInfo.u4N2D_VsbLtScore = DistX * DistX + DistY * DistY;
        if (handle->sDNDetection.strInfo.u4N2D_VsbLtScore > handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd
            && handle->AwbInputParameter->nBV > handle->sDNDetection.strParam.s4D2N_BvThd + 2252)
        {
            handle->sDNDetection.strInfo.bNight2Day = E_MS_TRUE;
        }
    }

    return 0;
}

MS_S32 DRV_CAM_AWB_Process(cam_awb_handle_t *handle)
{
    if (handle->AwbParam.Awb.eAlgType == E_AWB_ALG_FOCUS)
    {
        DRV_CAM_AWB_CheckRefWhitePoint(handle);
        DRV_CAM_AWB_MultiLSCheck(handle);
    }
    DRV_CAM_AWB_GetLightSource(handle, handle->sLightCount, &handle->uLightFirst, &handle->uLightSecond, &handle->uLightThird);
    if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_PRO && handle->AwbParam.Exclude.bEnable == E_MS_TRUE)
        DRV_CAM_AWB_GetLightSource(handle, handle->sLightFullWeightCount, &handle->uLightFullWeightFirst, &handle->uLightFullWeightSecond, &handle->uLightFullWeightThird);
    DRV_CAM_AWB_GetUserLight(handle);
    DRV_CAM_AWB_CalcGain(handle);
    DRV_CAM_AWB_GainStrength(handle);
    DRV_CAM_AWB_CheckGain(handle);
    DRV_CAM_AWB_ApplyGain(handle);
    DRV_CAM_AWB_GetDebugLevel(handle);
    DRV_CAM_AWB_ShowDebugLog(handle);
    return 0;
}

MS_CAM_BOOL DRV_CAM_AWB_GetLightSource(cam_awb_handle_t *handle, AWB_LIGHT_COUNT *pLightCount, MS_U8 *pFirstLight, MS_U8 *pSecondLight, MS_U8 *pThirdLight)
{
    MS_U32 i;
    MS_U32 first_light = 10;
    MS_U32 second_light = 10;
    MS_U32 third_light = 10;
    MS_U16 lv_weight;
    MS_U16 change_weight;

    for (i = 0; i < 10; i++)
    {
        pLightCount[i].u4SumR = (pLightCount[i].u4SumR == 0) ? 1 : pLightCount[i].u4SumR;
        pLightCount[i].u4SumG = (pLightCount[i].u4SumG == 0) ? 1 : pLightCount[i].u4SumG;
        pLightCount[i].u4SumB = (pLightCount[i].u4SumB == 0) ? 1 : pLightCount[i].u4SumB;

        if (pLightCount[i].u4Count < handle->AwbParam.u2CountThd)
        {
            pLightCount[i].u4LvWeight = 0;
            pLightCount[i].u4Weight = 0;
        }
        else
        {
            DRV_CAM_AWB_GetLightWeight(handle, i, handle->u4LvValue, &lv_weight);
            if (handle->AwbParam.Awb.eAlgType == E_AWB_ALG_FOCUS)
            {
                if (handle->AwbParam.Awb.uSpeed < 100)
                    change_weight = ((100 - handle->AwbParam.Awb.uSpeed) * handle->sMultiLS.u2AwbDynamicCTWeight[0][i] + handle->AwbParam.Awb.uSpeed * handle->sMultiLS.u2AwbDynamicCTWeight[1][i]) / 100;
                else
                    change_weight = handle->sMultiLS.u2AwbDynamicCTWeight[1][i];
                handle->sMultiLS.u2AwbDynamicCTWeight[0][i] = change_weight;
                pLightCount[i].u4Weight = (((pLightCount[i].u4RegionCount * lv_weight) / 100) * change_weight) / 100;
            }
            else
            {
                pLightCount[i].u4LvWeight = lv_weight;
                pLightCount[i].u4Weight = (pLightCount[i].u4RegionCount * lv_weight) / 100;
            }
        }

        if (handle->sSpecial.strParam.u4CaseNum)
        {
            pLightCount[i].u4Weight = (pLightCount[i].u4Weight * handle->sSpecial.strInfo.u2SpecialWeight[i]) / 100;
            pLightCount[i].u4LvWeight = (pLightCount[i].u4LvWeight * handle->sSpecial.strInfo.u2SpecialWeight[i]) / 100;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (pLightCount[i].u4Weight != 0)
        {
            if (first_light == 10)
                first_light = i;
            else if (pLightCount[i].u4Weight > pLightCount[first_light].u4Weight)
                first_light = i;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (pLightCount[i].u4Weight != 0 && i != first_light)
        {
            if (second_light >= 10)
                second_light = i;
            else if (pLightCount[i].u4Weight > pLightCount[second_light].u4Weight)
                second_light = i;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (pLightCount[i].u4Weight != 0 && i != first_light && i != second_light)
        {
            if (third_light >= 10)
                third_light = i;
            else if (pLightCount[i].u4Weight > pLightCount[third_light].u4Weight)
                third_light = i;
        }
    }

    *pFirstLight = first_light;
    *pSecondLight = second_light;
    *pThirdLight = third_light;
    return E_MS_TRUE;
}

MS_CAM_BOOL DRV_CAM_AWB_GetUserLight(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U8 first_light = 4;
    AWB_LIGHT_COUNT *pUserLightCount = handle->sUserCount;

    if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_PRO)
    {
        if (handle->AwbParam.Include.bEnable == E_MS_FALSE)
        {
            return E_MS_FALSE;
        }
        handle->uUserProLightFirst = 8;
        return E_MS_TRUE;
    }

    if (handle->AwbParam.Awb.eAdvType != E_AWB_ADV_ADVANCE)
    {
        handle->uUserLightFirst = 4;
        handle->uUserProLightFirst = 8;
        return E_MS_FALSE;
    }

    if (handle->AwbParam.Adv.bEnable == E_MS_FALSE)
    {
        return E_MS_FALSE;
    }

    for (i = 0; i < 4; i++)
    {
        if (handle->AwbParam.stAwbLightUserParam[i].bEnable)
        {
            pUserLightCount[i].u4SumR = AWB_MAX(pUserLightCount[i].u4SumR, 1);
            pUserLightCount[i].u4SumG = AWB_MAX(pUserLightCount[i].u4SumG, 1);
            pUserLightCount[i].u4SumB = AWB_MAX(pUserLightCount[i].u4SumB, 1);
            pUserLightCount[i].u4Weight = (pUserLightCount[i].u4Count < handle->AwbParam.u2CountThd) ? 0 : pUserLightCount[i].u4RegionCount;
        }
    }

    for (i = 0; i < 4; i++)
    {
        if (pUserLightCount[i].u4Weight && (first_light == 4 || pUserLightCount[i].u4Weight > pUserLightCount[first_light].u4Weight))
        {
            first_light = i;
        }
    }
    handle->uUserLightFirst = first_light;

    return E_MS_TRUE;
}

void DRV_CAM_AWB_GetLightGainStabilizer(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U64 SumR;
    MS_U64 SumG;
    MS_U64 SumB;
    MS_U64 nRemainder = 0;

    SumR = handle->sTotalCount.u4SumR;
    SumG = handle->sTotalCount.u4SumG;
    SumB = handle->sTotalCount.u4SumB;
    if (SumG == 0)
        SumG = 1;
    if (SumR == 0)
        SumR = 1;
    if (SumB == 0)
        SumB = 1;
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void DRV_CAM_AWB_GetLightGainGrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U64 SumR;
    MS_U64 SumG;
    MS_U64 SumB;
    MS_U64 nRemainder = 0;

    if (handle->sGrayWorldCount.u4Count < 200)
    {
        DRV_CAM_AWB_GetPrevGain(handle, rgain, bgain);
        return;
    }

    SumR = handle->sGrayWorldCount.u4SumR;
    SumG = handle->sGrayWorldCount.u4SumG;
    SumB = handle->sGrayWorldCount.u4SumB;
    if (SumG == 0)
        SumG = 1;
    if (SumR == 0)
        SumR = 1;
    if (SumB == 0)
        SumB = 1;
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void DRV_CAM_AWB_GetLightGainBalance(cam_awb_handle_t *handle, AWB_LIGHT_COUNT *pLightCount, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U8 i;
    MS_U64 SumR = 0;
    MS_U64 SumG = 0;
    MS_U64 SumB = 0;
    MS_U64 nRemainder = 0;
    MS_U64 weight;

    for (i = handle->AwbParam.u2LightStart; i <= handle->AwbParam.u2LightEnd; i++)
    {
        weight = pLightCount[i].u4LvWeight;
        SumR += weight * pLightCount[i].u4SumR;
        SumG += weight * pLightCount[i].u4SumG;
        SumB += weight * pLightCount[i].u4SumB;
    }
    if (SumG == 0)
        SumG = 1;
    if (SumR == 0)
        SumR = 1;
    if (SumB == 0)
        SumB = 1;
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void DRV_CAM_AWB_GetLightGainNormal(cam_awb_handle_t *handle, AWB_LIGHT_COUNT *pLightCount, MS_U8 light_first, MS_U8 light_second, MS_U8 light_third, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 p1;
    MS_U32 p2;
    MS_U32 total;
    MS_U32 first_rgain;
    MS_U32 first_bgain;
    MS_U32 second_rgain;
    MS_U32 second_bgain;
    MS_U32 mix_weight;
    MS_U32 final_rgain;
    MS_U32 final_bgain;
    MS_U64 nRemainder = 0;
    MS_U64 u8first_SumR;
    MS_U64 u8first_SumG;
    MS_U64 u8first_SumB;
    MS_U64 u8Sec_SumR;
    MS_U64 u8Sec_SumG;
    MS_U64 u8Sec_SumB;

    u8first_SumR = pLightCount[light_first].u4SumR;
    u8first_SumG = pLightCount[light_first].u4SumG;
    u8first_SumB = pLightCount[light_first].u4SumB;
    first_rgain = CamOsMathDivU64(u8first_SumG << 10, u8first_SumR, &nRemainder);
    first_bgain = CamOsMathDivU64(u8first_SumG << 10, u8first_SumB, &nRemainder);
    *rgain = first_rgain;
    *bgain = first_bgain;

    if (light_second < 10)
    {
        u8Sec_SumR = pLightCount[light_second].u4SumR;
        u8Sec_SumG = pLightCount[light_second].u4SumG;
        u8Sec_SumB = pLightCount[light_second].u4SumB;
        second_rgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumR, &nRemainder);
        second_bgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumB, &nRemainder);

        p1 = pLightCount[light_first].u4Weight;
        p2 = pLightCount[light_second].u4Weight;
        total = p1 + p2;
        *rgain = (first_rgain * p1 + second_rgain * p2) / total;
        *bgain = (first_bgain * p1 + second_bgain * p2) / total;

        if (pLightCount[light_second].u4Weight != 0 && light_first > 0 && light_first < 9)
        {
            if ((light_third == light_first + 1 && light_second == light_first - 1)
                || (light_third == light_first - 1 && light_second == light_first + 1))
            {
                mix_weight = (pLightCount[light_third].u4Weight * 100) / pLightCount[light_second].u4Weight;
                if (mix_weight > handle->AwbParam.uMixThirdThd)
                {
                    if (light_third < 10 && pLightCount[light_third].u4Weight != 0)
                    {
                        u8Sec_SumR = pLightCount[light_third].u4SumR;
                        u8Sec_SumG = pLightCount[light_third].u4SumG;
                        u8Sec_SumB = pLightCount[light_third].u4SumB;
                        second_rgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumR, &nRemainder);
                        second_bgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumB, &nRemainder);

                        p1 = pLightCount[light_first].u4Weight + pLightCount[light_second].u4Weight;
                        p2 = pLightCount[light_third].u4Weight;
                        total = p1 + p2;
                        final_rgain = (*rgain * p1 + second_rgain * p2) / total;
                        final_bgain = (*bgain * p1 + second_bgain * p2) / total;
                    }
                    else
                    {
                        final_rgain = *rgain;
                        final_bgain = *bgain;
                    }
                    *rgain = final_rgain;
                    *bgain = final_bgain;
                }
            }
        }
    }

    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void DRV_CAM_AWB_GetUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 user_rgain;
    MS_U32 user_bgain;
    MS_U32 avgR;
    MS_U32 avgG;
    MS_U32 avgB;
    MS_U64 nRemainder = 0;

    handle->sLightGain[5].u4Rgain = 1024;
    handle->sLightGain[5].u4Bgain = 1024;
    if (handle->uUserLightFirst < 4)
    {
        avgR = handle->sUserCount[handle->uUserLightFirst].u4SumR;
        avgG = handle->sUserCount[handle->uUserLightFirst].u4SumG;
        avgB = handle->sUserCount[handle->uUserLightFirst].u4SumB;
        if (avgR != 0 && avgG != 0 && avgB != 0)
        {
            user_rgain = CamOsMathDivU64((MS_U64)avgG << 10, avgR, &nRemainder);
            user_bgain = CamOsMathDivU64((MS_U64)avgG << 10, avgB, &nRemainder);
            *rgain = user_rgain;
            *bgain = user_bgain;
            handle->sLightGain[5].u4Rgain = *rgain;
            handle->sLightGain[5].u4Bgain = *bgain;
        }
    }
}

MS_S32 DRV_CAM_AWB_GetDaylightGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    *rgain = handle->AwbParam.stAwbCtCurve[3].u2Rgain;
    *bgain = handle->AwbParam.stAwbCtCurve[3].u2Bgain;
    return 0;
}

MS_CAM_BOOL DRV_CAM_AWB_GetPrevGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 prev_rgain;
    MS_U32 prev_bgain;

    prev_rgain = handle->sPreGain[0].u4Rgain;
    prev_bgain = handle->sPreGain[0].u4Bgain;
    handle->sLightGain[8].u4Rgain = prev_rgain;
    handle->sLightGain[8].u4Bgain = prev_bgain;
    *rgain = prev_rgain;
    *bgain = prev_bgain;
    return E_MS_FALSE;
}

void DRV_CAM_AWB_MixDaylightGain(cam_awb_handle_t *handle, MS_U32 default_rgain, MS_U32 default_bgain, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U16 first_weight;
    MS_U16 second_weight;
    MS_U16 weight;

    DRV_CAM_AWB_GetWeight(handle, handle->AwbParam.u2AwbDefaultGainPercent[handle->uLightFirst], handle->u4LvValue, &first_weight);
    weight = first_weight;
    if (handle->uLightSecond < 10)
    {
        DRV_CAM_AWB_GetWeight(handle, handle->AwbParam.u2AwbDefaultGainPercent[handle->uLightSecond], handle->u4LvValue, &second_weight);
        weight = DRV_CAM_AWB_GetBlendValue(handle, handle->sLightCount[handle->uLightFirst].u4Weight, handle->sLightCount[handle->uLightSecond].u4Weight, first_weight, second_weight);
    }
    weight = first_weight;
    *rgain = (*rgain * (100 - weight) + default_rgain * weight) / 100;
    *bgain = (*bgain * (100 - weight) + default_bgain * weight) / 100;
    handle->sLightGain[2].u4Rgain = *rgain;
    handle->sLightGain[2].u4Bgain = *bgain;
}

void DRV_CAM_AWB_MixUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    if (handle->uUserLightFirst < 4)
    {
        MS_U32 avgR;
        MS_U32 avgG;
        MS_U32 avgB;
        MS_U64 nRemainder = 0;

        avgR = handle->sUserCount[handle->uUserLightFirst].u4SumR;
        avgG = handle->sUserCount[handle->uUserLightFirst].u4SumG;
        avgB = handle->sUserCount[handle->uUserLightFirst].u4SumB;
        if (avgR != 0 && avgG != 0 && avgB != 0)
        {
            MS_U32 user_rgain;
            MS_U32 user_bgain;
            MS_U16 weight_light;
            MS_U16 weight_user;
            MS_U32 total;
            MS_U32 p1;
            MS_U32 p2;

            user_rgain = CamOsMathDivU64((MS_U64)avgG << 10, avgR, &nRemainder);
            user_bgain = CamOsMathDivU64((MS_U64)avgG << 10, avgB, &nRemainder);
            weight_light = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
            weight_user = handle->sUserCount[handle->uUserLightFirst].u4Weight;
            total = weight_light + weight_user;
            p1 = (weight_light * 100) / total;
            p2 = (weight_user * 100) / total;
            *rgain = (*rgain * p1 + user_rgain * p2) / 100;
            *bgain = (*bgain * p1 + user_bgain * p2) / 100;
            handle->sLightGain[5].u4Rgain = *rgain;
            handle->sLightGain[5].u4Bgain = *bgain;
        }
    }
}

void DRV_CAM_AWB_MixUserProGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U8 uWeightByBv;
    MS_U32 user_rgain;
    MS_U32 user_bgain;
    MS_U32 mix_rgain;
    MS_U32 mix_bgain;

    if (handle->uUserProLightFirst < 8)
    {
        MS_U32 avgR = handle->sUserProCount[handle->uUserProLightFirst].u4SumR;
        MS_U32 avgG = handle->sUserProCount[handle->uUserProLightFirst].u4SumG;
        MS_U32 avgB = handle->sUserProCount[handle->uUserProLightFirst].u4SumB;
        MS_U64 nRemainder = 0;

        uWeightByBv = IQ_UTILITY_InterpLutIq(handle->AwbParam.Include.stBvWeightTbl[handle->uUserProLightFirst], handle->AwbInputParameter->nBV);
        if (avgR != 0 && avgG != 0 && avgB != 0)
        {
            MS_U16 weight_light;
            MS_U16 weight_user;
            MS_U32 total;
            MS_U32 p1;
            MS_U32 p2;

            user_rgain = CamOsMathDivU64((MS_U64)avgG << 10, avgR, &nRemainder);
            user_bgain = CamOsMathDivU64((MS_U64)avgG << 10, avgB, &nRemainder);
            weight_light = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
            weight_user = handle->sUserProCount[handle->uUserProLightFirst].u4Weight;
            total = weight_light + weight_user;
            p1 = (weight_light * 100) / total;
            p2 = (weight_user * 100) / total;
            mix_rgain = (*rgain * p1 + user_rgain * p2) / 100;
            mix_bgain = (*bgain * p1 + user_bgain * p2) / 100;
            *rgain = (mix_rgain * uWeightByBv + *rgain * (255 - uWeightByBv)) / 255;
            *bgain = (mix_bgain * uWeightByBv + *bgain * (255 - uWeightByBv)) / 255;
            handle->sLightGain[5].u4Rgain = *rgain;
            handle->sLightGain[5].u4Bgain = *bgain;
            handle->sProInfo.uIncludeFirstLSInd = handle->uUserProLightFirst;
            handle->sProInfo.uIncludeBvRatio = uWeightByBv;
            handle->sProInfo.u4IncludeRgain = user_rgain;
            handle->sProInfo.u4IncludeBgain = user_bgain;
        }
    }
}

void DRV_CAM_AWB_GetPreferenceGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U16 first_weight = 0;
    MS_U16 second_weight = 0;

    DRV_CAM_AWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferRRatio[handle->uLightFirst], handle->u4LvValue, &first_weight);
    if (handle->uLightSecond < 10)
    {
        DRV_CAM_AWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferRRatio[handle->uLightSecond], handle->u4LvValue, &second_weight);
        first_weight = DRV_CAM_AWB_GetBlendValue(handle, handle->sLightCount[handle->uLightFirst].u4Weight, handle->sLightCount[handle->uLightSecond].u4Weight, first_weight, second_weight);
    }
    if (first_weight != 100)
        *rgain = (first_weight * *rgain) / 100;

    DRV_CAM_AWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferBRatio[handle->uLightFirst], handle->u4LvValue, &first_weight);
    if (handle->uLightSecond < 10)
    {
        DRV_CAM_AWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferBRatio[handle->uLightSecond], handle->u4LvValue, &second_weight);
        first_weight = DRV_CAM_AWB_GetBlendValue(handle, handle->sLightCount[handle->uLightFirst].u4Weight, handle->sLightCount[handle->uLightSecond].u4Weight, first_weight, second_weight);
    }
    if (first_weight != 100)
        *bgain = (first_weight * *bgain) / 100;

    handle->sLightGain[4].u4Rgain = *rgain;
    handle->sLightGain[4].u4Bgain = *bgain;
}

MS_CAM_BOOL DRV_CAM_AWB_IsEffectStatisEnough(cam_awb_handle_t *handle)
{
    MS_U8 i;

    handle->sFWST.strInfo.u4EffectCount = 0;
    for (i = handle->AwbParam.u2LightStart; i <= handle->AwbParam.u2LightEnd && i < 10; i++)
    {
        handle->sFWST.strInfo.u4EffectCount += handle->sLightCount[i].u4Count;
    }

    return (handle->sFWST.strInfo.u4EffectCount >= handle->sFWST.strParam.u4CntThd) ? E_MS_TRUE : E_MS_FALSE;
}

static void AWB_MixFewStatisGain(cam_awb_handle_t *handle, MS_U32 mix_rgain, MS_U32 mix_bgain, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_S32 total = (handle->sFWST.strParam.u4SmoothWidth == 0) ? 1 : handle->sFWST.strParam.u4SmoothWidth;
    MS_S32 weight = handle->sFWST.strInfo.u4EffectCount - handle->sFWST.strParam.u4CntThd;

    weight = (weight < 0) ? 0 : AWB_MIN(weight, total);

    *rgain = (*rgain * weight + mix_rgain * (total - weight) + (total >> 1)) / total;
    *bgain = (*bgain * weight + mix_bgain * (total - weight) + (total >> 1)) / total;
}

void DRV_CAM_AWB_MixAssignSkinGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    AWB_MixFewStatisGain(handle, handle->strFDAWB.strInfo.u32FaceTarRgain, handle->strFDAWB.strInfo.u32FaceTarBgain, rgain, bgain);
}

void DRV_CAM_AWB_MixPreferGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 preferRgain;
    MS_U32 preferBgain;

    DRV_CAM_AWB_ColorTempToGain(handle, handle->sFWST.strParam.u4PreferCT, &preferRgain, &preferBgain);
    AWB_MixFewStatisGain(handle, preferRgain, preferBgain, rgain, bgain);
}

void DRV_CAM_AWB_MixGrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    AWB_MixFewStatisGain(handle, (MS_U16)handle->sStabilizer.strInfo.CurGW.u4Rgain, (MS_U16)handle->sStabilizer.strInfo.CurGW.u4Bgain, rgain, bgain);
}

void DRV_CAM_AWB_FWSTStrategyCheck(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    if (handle->strFDAWB.strInfo.bEffective == E_MS_TRUE && handle->strFDAWB.strParam.bFwstWbFromSkin == E_MS_TRUE)
    {
        DRV_CAM_AWB_MixAssignSkinGain(handle, rgain, bgain);
    }
    else if (handle->sFWST.strParam.eAlgType == E_AWB_FWST_MIX_PREFERGAIN)
    {
        DRV_CAM_AWB_MixPreferGain(handle, rgain, bgain);
    }
    else if (handle->sFWST.strParam.eAlgType == E_AWB_FWST_MIX_GRAYWORLD)
    {
        DRV_CAM_AWB_MixGrayWorld(handle, rgain, bgain);
    }
}

void DRV_CAM_AWB_GetAIStatistics(cam_awb_handle_t *handle)
{
    AWB_AIAWB_STATIS *pStatis = &handle->sAIAwb.strStatis;
    MS_U32 SumR = 0;
    MS_U32 SumG = 0;
    MS_U32 SumB = 0;
    MS_U8 i;

    for (i = 0; i < 28; i++)
    {
        SumR += pStatis->u4R[i];
        SumG += pStatis->u4G[i];
        SumB += pStatis->u4B[i];
    }

    handle->sAIAwb.strInfo.u2AIRgain = (SumG << 10) / AWB_MAX(SumR, 1);
    handle->sAIAwb.strInfo.u2AIGgain = 1024;
    handle->sAIAwb.strInfo.u2AIBgain = (SumG << 10) / AWB_MAX(SumB, 1);
}

void DRV_CAM_AWB_UpdateCurAIAwbWeight(cam_awb_handle_t *handle)
{
    INTP_LUT_P strLUT;

    if (handle->sAIAwb.strParam.u4NodeNum == 0)
    {
        handle->sAIAwb.strInfo.u2CurWeight = 0;
        return;
    }

    strLUT.u2NumOfPoints = handle->sAIAwb.strParam.u4NodeNum;
    strLUT.i4X = handle->sAIAwb.strParam.s4LutX_BV;
    strLUT.i4Y = handle->sAIAwb.strParam.s4LutY_AIAwbWeight;
    handle->sAIAwb.strInfo.u2CurWeight = IQ_UTILITY_InterpLutP(strLUT, handle->AwbInputParameter->nBV);
}

void DRV_CAM_AWB_MixAIAwbGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    AWB_AIAWB_INFO *pInfo = &handle->sAIAwb.strInfo;

    pInfo->u2NormalRgain = *rgain;
    pInfo->u2NormalGgain = 1024;
    pInfo->u2NormalBgain = *bgain;

    if (pInfo->u2CurWeight && pInfo->u2AIGgain)
    {
        if (pInfo->u2AIGgain != 1024)
        {
            pInfo->u2AIRgain = (pInfo->u2AIRgain << 10) / pInfo->u2AIGgain;
            pInfo->u2AIBgain = (pInfo->u2AIBgain << 10) / pInfo->u2AIGgain;
        }
        *rgain = (*rgain * (64 - pInfo->u2CurWeight) + pInfo->u2AIRgain * pInfo->u2CurWeight) >> 6;
        *bgain = (*bgain * (64 - pInfo->u2CurWeight) + pInfo->u2AIBgain * pInfo->u2CurWeight) >> 6;
    }
}

MS_CAM_BOOL DRV_CAM_AWB_CalcGain(cam_awb_handle_t *handle)
{
    MS_U32 rgain = 1024;
    MS_U32 bgain = 1024;
    MS_U32 default_rgain;
    MS_U32 default_bgain;
    MS_U32 all_rgain;
    MS_U32 all_bgain;
    MS_U16 diff_frame;
    MS_S32 i;
    MS_CAM_BOOL bIsStatisEnough = DRV_CAM_AWB_IsEffectStatisEnough(handle);

    handle->u2PreColorTemp = handle->u2ColorTemp;
    DRV_CAM_AWB_GetDaylightGain(handle, &default_rgain, &default_bgain);
    diff_frame = handle->u4SyncFrameCnt - handle->u4InitFrameCnt;
    DRV_CAM_AWB_GetLightGainStabilizer(handle, &handle->sStabilizer.strInfo.CurGW.u4Rgain, &handle->sStabilizer.strInfo.CurGW.u4Bgain);

    if (handle->AwbParam.Awb.eAlgType == E_AWB_ALG_GRAYWORLD)
    {
        DRV_CAM_AWB_GetLightGainGrayWorld(handle, &rgain, &bgain);
    }
    else if (bIsStatisEnough == E_MS_TRUE)
    {
        handle->bIsStatisEnough = E_MS_TRUE;
        if (handle->AwbParam.Awb.eAlgType == E_AWB_ALG_BALANCE)
        {
            DRV_CAM_AWB_GetLightGainBalance(handle, handle->sLightCount, &rgain, &bgain);
            if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_PRO && handle->AwbParam.Exclude.bEnable)
            {
                MS_U8 uWeightByBv;

                uWeightByBv = IQ_UTILITY_InterpLutIq(handle->AwbParam.Exclude.stBvWeightTbl, handle->AwbInputParameter->nBV);
                DRV_CAM_AWB_GetLightGainBalance(handle, handle->sLightFullWeightCount, &all_rgain, &all_bgain);
                handle->sProInfo.uExcludeBvRatio = uWeightByBv;
                handle->sProInfo.u4ExcludeRgain = rgain;
                handle->sProInfo.u4ExcludeBgain = bgain;
                handle->sProInfo.u4ExcludeAllRgain = all_rgain;
                handle->sProInfo.u4ExcludeAllBgain = all_bgain;
                rgain = (rgain * uWeightByBv + all_rgain * (255 - uWeightByBv)) / 255;
                bgain = (bgain * uWeightByBv + all_bgain * (255 - uWeightByBv)) / 255;
            }
            else
            {
                handle->sProInfo.uExcludeBvRatio = 0;
                handle->sProInfo.u4ExcludeRgain = 0;
                handle->sProInfo.u4ExcludeBgain = 0;
                handle->sProInfo.u4ExcludeAllRgain = 0;
                handle->sProInfo.u4ExcludeAllBgain = 0;
            }
        }
        else
        {
            DRV_CAM_AWB_GetLightGainNormal(handle, handle->sLightCount, handle->uLightFirst, handle->uLightSecond, handle->uLightThird, &rgain, &bgain);
            if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_PRO && handle->AwbParam.Exclude.bEnable)
            {
                MS_U8 uWeightByBv;

                uWeightByBv = IQ_UTILITY_InterpLutIq(handle->AwbParam.Exclude.stBvWeightTbl, handle->AwbInputParameter->nBV);
                DRV_CAM_AWB_GetLightGainNormal(handle, handle->sLightFullWeightCount, handle->uLightFullWeightFirst, handle->uLightFullWeightSecond, handle->uLightThird, &all_rgain, &all_bgain);
                handle->sProInfo.uExcludeBvRatio = uWeightByBv;
                handle->sProInfo.u4ExcludeRgain = rgain;
                handle->sProInfo.u4ExcludeBgain = bgain;
                handle->sProInfo.u4ExcludeAllRgain = all_rgain;
                handle->sProInfo.u4ExcludeAllBgain = all_bgain;
                rgain = (rgain * uWeightByBv + all_rgain * (255 - uWeightByBv)) / 255;
                bgain = (bgain * uWeightByBv + all_bgain * (255 - uWeightByBv)) / 255;
            }
            else
            {
                handle->sProInfo.uExcludeBvRatio = 0;
                handle->sProInfo.u4ExcludeRgain = 0;
                handle->sProInfo.u4ExcludeBgain = 0;
                handle->sProInfo.u4ExcludeAllRgain = 0;
                handle->sProInfo.u4ExcludeAllBgain = 0;
            }
        }

        {
            MS_U8 i;

            for (i = 0; i < 8; i++)
                handle->sProInfo.u4IncludeCnt[i] = handle->sUserProCount[i].u4Count;
        }

        {
            MS_U8 i;

            for (i = 0; i < 10; i++)
            {
                handle->sProInfo.u4ExcludeCnt[i] = handle->sLightCount[i].u4Count;
                handle->sProInfo.u4ExcludeAllCnt[i] = handle->sLightFullWeightCount[i].u4Count;
            }
        }

        DRV_CAM_AWB_MixDaylightGain(handle, default_rgain, default_bgain, &rgain, &bgain);
        DRV_CAM_AWB_GetPreferenceGain(handle, &rgain, &bgain);
        if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable)
        {
            DRV_CAM_AWB_MixUserGain(handle, &rgain, &bgain);
        }
        else if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_PRO && handle->AwbParam.Include.bEnable)
        {
            DRV_CAM_AWB_MixUserProGain(handle, &rgain, &bgain);
        }
        else
        {
            handle->sLightGain[5].u4Rgain = 1024;
            handle->sLightGain[5].u4Bgain = 1024;
        }
        DRV_CAM_AWB_MixSpecialCasePreferGain(handle, &rgain, &bgain);
    }
    else
    {
        handle->bIsStatisEnough = E_MS_FALSE;
        DRV_CAM_AWB_GetPrevGain(handle, &rgain, &bgain);
        if (handle->AwbParam.Awb.eAdvType == E_AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable && handle->uUserLightFirst < 4)
            DRV_CAM_AWB_GetUserGain(handle, &rgain, &bgain);
        if (handle->strFDAWB.strInfo.bEffective == E_MS_TRUE && handle->strFDAWB.strParam.bFwstWbFromSkin == E_MS_TRUE)
        {
            rgain = handle->strFDAWB.strInfo.u32FaceTarRgain;
            bgain = handle->strFDAWB.strInfo.u32FaceTarBgain;
        }
    }

    if (handle->strFDAWB.strInfo.bEffective == E_MS_TRUE && handle->strFDAWB.strParam.eMode == E_FDAWB_ASSIGN_SKIN_COLOR)
    {
        rgain = handle->strFDAWB.strInfo.u32FaceTarRgain;
        bgain = handle->strFDAWB.strInfo.u32FaceTarBgain;
    }
    DRV_CAM_AWB_FWSTStrategyCheck(handle, &rgain, &bgain);
    if (handle->strFDAWB.strParam.bEnable == E_MS_FALSE)
    {
        DRV_CAM_AWB_UpdateCurAIAwbWeight(handle);
        DRV_CAM_AWB_MixAIAwbGain(handle, &rgain, &bgain);
    }
    if (rgain > handle->AwbParam.Awb.stCTLimit.u2MaxRgain)
        rgain = handle->AwbParam.Awb.stCTLimit.u2MaxRgain;
    if (rgain < handle->AwbParam.Awb.stCTLimit.u2MinRgain)
        rgain = handle->AwbParam.Awb.stCTLimit.u2MinRgain;
    if (bgain > handle->AwbParam.Awb.stCTLimit.u2MaxBgain)
        bgain = handle->AwbParam.Awb.stCTLimit.u2MaxBgain;
    if (bgain < handle->AwbParam.Awb.stCTLimit.u2MinBgain)
        bgain = handle->AwbParam.Awb.stCTLimit.u2MinBgain;
    handle->sLightGain[9].u4Rgain = rgain;
    handle->sLightGain[9].u4Bgain = bgain;

    for (i = 7; i > 0; i--)
    {
        handle->sPreGain[i].u4Rgain = handle->sPreGain[i - 1].u4Rgain;
        handle->sPreGain[i].u4Bgain = handle->sPreGain[i - 1].u4Bgain;
    }
    handle->sPreGain[0].u4Rgain = rgain;
    handle->sPreGain[0].u4Bgain = bgain;

    if (DRV_CAM_AWB_IsConverged(handle) == E_MS_FALSE || handle->bForceUpdate == E_MS_TRUE)
    {
        if (diff_frame < handle->AwbParam.uDoFastAWBThr)
        {
            handle->sCurGain.u4Rgain = rgain;
            handle->sCurGain.u4Bgain = bgain;
            handle->u2ColorTemp = DRV_CAM_AWB_CalcColorTemp(handle, handle->sCurGain.u4Rgain, handle->sCurGain.u4Bgain);
        }
        else
        {
            handle->sCurGain.u4Rgain = DRV_CAM_AWB_GetSmoothBySpeed(handle, handle->AwbParam.Awb.uSpeed, handle->sCurGain.u4Rgain, rgain);
            handle->sCurGain.u4Bgain = DRV_CAM_AWB_GetSmoothBySpeed(handle, handle->AwbParam.Awb.uSpeed, handle->sCurGain.u4Bgain, bgain);
            handle->u2ColorTemp = DRV_CAM_AWB_CalcColorTemp(handle, handle->sCurGain.u4Rgain, handle->sCurGain.u4Bgain);
        }
        handle->uGainStableCount = 0;
        handle->bForceUpdate = E_MS_FALSE;
    }
    else
    {
        if (handle->uGainStableCount < 3)
        {
            handle->sCurGain.u4Rgain = DRV_CAM_AWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.u4Rgain, rgain);
            handle->sCurGain.u4Bgain = DRV_CAM_AWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.u4Bgain, bgain);
            handle->u2ColorTemp = DRV_CAM_AWB_CalcColorTemp(handle, handle->sCurGain.u4Rgain, handle->sCurGain.u4Bgain);
            handle->uGainStableCount++;
        }
        else if (handle->uGainStableCount == 3)
        {
            handle->sStabilizer.strInfo.RefGW.u4Rgain = handle->sStabilizer.strInfo.CurGW.u4Rgain;
            handle->sStabilizer.strInfo.RefGW.u4Bgain = handle->sStabilizer.strInfo.CurGW.u4Bgain;
            handle->uGainStableCount = 4;
        }
    }
    return E_MS_FALSE;
}

MS_CAM_BOOL DRV_CAM_AWB_IsConverged(cam_awb_handle_t *handle)
{
    MS_U32 AlgoRgDiff;
    MS_U32 AlgoBgDiff;
    MS_U32 GWRgDiff;
    MS_U32 GWBgDiff;
    AWB_STABILIZER *pStblz = &handle->sStabilizer;

    AlgoRgDiff = abs((MS_S32)(handle->sCurGain.u4Rgain - handle->sLightGain[9].u4Rgain));
    AlgoBgDiff = abs((MS_S32)(handle->sCurGain.u4Bgain - handle->sLightGain[9].u4Bgain));

    if (handle->IsStable == 1)
    {
        if (AlgoRgDiff <= handle->AwbParam.Awb.uConvOutThd && AlgoBgDiff <= handle->AwbParam.Awb.uConvOutThd)
        {
            pStblz->strInfo.u2UnStbCnt = 0;
        }
        else if (pStblz->strParam.bEnable == E_MS_TRUE)
        {
            GWRgDiff = abs((MS_S32)(pStblz->strInfo.CurGW.u4Rgain - pStblz->strInfo.RefGW.u4Rgain));
            GWBgDiff = abs((MS_S32)(pStblz->strInfo.CurGW.u4Bgain - pStblz->strInfo.RefGW.u4Bgain));
            if (GWRgDiff <= pStblz->strParam.u2GlbGainThd && GWBgDiff <= pStblz->strParam.u2GlbGainThd)
            {
                pStblz->strInfo.u2UnStbCnt = 0;
            }
            else if ((AlgoRgDiff > pStblz->strParam.u2ForceTriGainThd || AlgoBgDiff > pStblz->strParam.u2ForceTriGainThd)
                     && (GWRgDiff > pStblz->strParam.u2ForceTriGainThd || GWBgDiff > pStblz->strParam.u2ForceTriGainThd))
            {
                handle->IsStable = 0;
            }
            else
            {
                pStblz->strInfo.u2UnStbCnt++;
                if (pStblz->strInfo.u2UnStbCnt > pStblz->strParam.u2CountThd)
                    handle->IsStable = 0;
                else
                    handle->IsStable = 1;
            }
        }
        else
        {
            handle->IsStable = 0;
        }
    }
    else
    {
        if (AlgoRgDiff <= handle->AwbParam.Awb.uConvInThd && AlgoBgDiff <= handle->AwbParam.Awb.uConvInThd)
        {
            handle->IsStable = 1;
            handle->IsFirstStable = 1;
            pStblz->strInfo.u2UnStbCnt = 0;
        }
        else
        {
            handle->IsStable = 0;
        }
    }
    return handle->IsStable;
}

MS_S32 DRV_CAM_AWB_GainStrength(cam_awb_handle_t *handle)
{
    if (handle->AwbParam.Awb.uRGStrength != 128)
        handle->sApplyGain.u4Rgain = (handle->AwbParam.Awb.uRGStrength * handle->sCurGain.u4Rgain) >> 7;
    else
        handle->sApplyGain.u4Rgain = handle->sCurGain.u4Rgain;

    if (handle->AwbParam.Awb.uBGStrength != 128)
        handle->sApplyGain.u4Bgain = (handle->AwbParam.Awb.uBGStrength * handle->sCurGain.u4Bgain) >> 7;
    else
        handle->sApplyGain.u4Bgain = handle->sCurGain.u4Bgain;
    return 0;
}

MS_S32 DRV_CAM_AWB_CheckGain(cam_awb_handle_t *handle)
{
    MS_U16 r_gain;
    MS_U16 b_gain;
    MS_U16 g_gain;
    MS_U32 ratio;

    r_gain = handle->sApplyGain.u4Rgain;
    b_gain = handle->sApplyGain.u4Bgain;

    if (r_gain < 1024 && r_gain < b_gain)
    {
        ratio = 1048576 / (r_gain + 1);
        g_gain = ratio;
        r_gain = 1024;
        b_gain = (b_gain * ratio) >> 10;
    }
    else if (b_gain < 1024 && b_gain < r_gain)
    {
        ratio = 1048576 / (b_gain + 1);
        g_gain = ratio;
        b_gain = 1024;
        r_gain = (r_gain * ratio) >> 10;
    }
    else
    {
        g_gain = 1024;
    }

    if (r_gain > 8191)
        r_gain = 8191;
    if (r_gain < 1024)
        r_gain = 1024;
    handle->sApplyGain.u4Rgain = r_gain;
    if (g_gain > 8191)
        g_gain = 8191;
    if (g_gain < 1024)
        g_gain = 1024;
    handle->sApplyGain.u4Grgain = g_gain;
    handle->sApplyGain.u4Gbgain = g_gain;
    if (b_gain > 8191)
        b_gain = 8191;
    if (b_gain < 1024)
        b_gain = 1024;
    handle->sApplyGain.u4Bgain = b_gain;
    return 0;
}

MS_S32 DRV_CAM_AWB_ApplyGain(cam_awb_handle_t *handle)
{
    handle->AwbOutputParameter->tGain.nRgain = handle->sApplyGain.u4Rgain;
    handle->AwbOutputParameter->tGain.nGrgain = handle->sApplyGain.u4Grgain;
    handle->AwbOutputParameter->tGain.nGbgain = handle->sApplyGain.u4Gbgain;
    handle->AwbOutputParameter->tGain.nBgain = handle->sApplyGain.u4Bgain;
    handle->AwbOutputParameter->nColorTmp = handle->u2ColorTemp;
    handle->sCurIspGain.u4Rgain = handle->AwbOutputParameter->tGain.nRgain;
    handle->sCurIspGain.u4Grgain = handle->AwbOutputParameter->tGain.nGrgain;
    handle->sCurIspGain.u4Gbgain = handle->AwbOutputParameter->tGain.nGbgain;
    handle->sCurIspGain.u4Bgain = handle->AwbOutputParameter->tGain.nBgain;
    return 0;
}

MS_CAM_BOOL DRV_CAM_AWB_CheckRefWhitePoint(cam_awb_handle_t *handle)
{
    MS_U8 index;
    MS_U8 MostWeightInd = 10;
    MS_U32 RatioThd;
    MS_CAM_BOOL nChangeWeight;

    for (index = handle->AwbParam.u2LightStart; index <= handle->AwbParam.u2LightEnd; index++)
    {
        if (handle->sLightCount[index].u4Count < handle->AwbParam.u2CountThd)
        {
            handle->sMultiLS.u4ChkWpWeight[index] = 0;
        }
        else
        {
            handle->sMultiLS.u4ChkWpWeight[index] = handle->sLightCount[index].u4Count * handle->AwbParam.Awb.u2WpWeight[index];
            if (MostWeightInd >= 10)
                MostWeightInd = index;
            else if (handle->sMultiLS.u4ChkWpWeight[index] > handle->sMultiLS.u4ChkWpWeight[MostWeightInd])
                MostWeightInd = index;
        }
    }

    if (MostWeightInd != 10 && handle->sMultiLS.uRefWPInd != MostWeightInd)
    {
        if (MostWeightInd > 2 && abs(MostWeightInd - handle->sMultiLS.uRefWPInd) == 1)
            RatioThd = 100;
        else
            RatioThd = 800;

        if ((handle->sMultiLS.u4ChkWpWeight[MostWeightInd] * 100) / (handle->sMultiLS.u4ChkWpWeight[handle->sMultiLS.uRefWPInd] + 1) > RatioThd)
        {
            handle->sMultiLS.uRefWPStableCount++;
            nChangeWeight = E_MS_TRUE;
        }
        else
        {
            nChangeWeight = E_MS_FALSE;
        }

        if (handle->sMultiLS.uRefWPStableCount > 10 && nChangeWeight)
        {
            handle->sMultiLS.uRefWPInd = MostWeightInd;
            for (index = 0; index < 10; index++)
            {
                if (index < handle->AwbParam.u2LightStart || index > handle->AwbParam.u2LightEnd)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 10;
                else if (index == handle->sMultiLS.uRefWPInd)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 200;
                else if (abs(index - handle->sMultiLS.uRefWPInd) == 1)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 100;
                else if (abs(index - handle->sMultiLS.uRefWPInd) == 2)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 20;
                else
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 10;
            }
            handle->sMultiLS.uRefWPStableCount = 0;
        }
    }
    return E_MS_TRUE;
}

MS_CAM_BOOL DRV_CAM_AWB_MultiLSCheck(cam_awb_handle_t *handle)
{
    MS_U32 LightCountSmooth[19] = {0};
    MS_U8 PeakCount = 0;
    MS_U8 PeakFirstInd = 19;
    MS_U8 PeakSecondInd = 19;
    MS_U16 PeakFirstCount = 0;
    MS_U16 PeakSecondCount = 0;

    if (handle->sMultiLS.sParam.bEnable == E_MS_TRUE)
    {
        DRV_CAM_AWB_MultiLSCountSmooth(handle, LightCountSmooth);
        DRV_CAM_AWB_MultiLSPeakCheck(handle, LightCountSmooth, &PeakCount, &PeakFirstInd, &PeakSecondInd, &PeakFirstCount, &PeakSecondCount);
        if (PeakCount >= 2)
        {
            DRV_CAM_AWB_MultiLSTargetRatioCalc(handle, PeakFirstInd, PeakSecondInd, PeakFirstCount, PeakSecondCount);
        }
        else
        {
            handle->sMultiLS.sInfo.Rratio_Target = 0;
            handle->sMultiLS.sInfo.Bratio_Target = 0;
        }
    }
    else
    {
        handle->sMultiLS.sInfo.Rratio_Target = 0;
        handle->sMultiLS.sInfo.Bratio_Target = 0;
    }

    DRV_CAM_AWB_MultiLSRatioSlowChange(handle);
    DRV_CAM_AWB_MultiLSCaliCcmCalc(handle);

    if (handle->AwbParam.uDbgLevel == 3)
    {
        CamOsPrintf("====[AWB_%04d][%s](S)====\n", handle->u4SyncFrameCnt, __FUNCTION__);
        CamOsPrintf("WPInd = %d\n", handle->sMultiLS.uRefWPInd * 2);
        CamOsPrintf("(PeakFirstInd, PeakFirstCount) = (%d, %d)\n", PeakFirstInd, PeakFirstCount);
        CamOsPrintf("(PeakSecondInd, PeakSecondCount) = (%d, %d)\n", PeakSecondInd, PeakSecondCount);
        CamOsPrintf("(TarRratio, TarBratio) = (%d, %d)\n", handle->sMultiLS.sInfo.Rratio_Target, handle->sMultiLS.sInfo.Bratio_Target);
        CamOsPrintf("(CurRratio, CurBratio) = (%d, %d)\n", handle->sMultiLS.sInfo.Rratio_Current, handle->sMultiLS.sInfo.Bratio_Current);
        CamOsPrintf("====[AWB_%04d][%s](E)====\n", handle->u4SyncFrameCnt, __FUNCTION__);
    }
    return E_MS_FALSE;
}

MS_CAM_BOOL DRV_CAM_AWB_MultiLSCountSmooth(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth)
{
    MS_U8 i;

    for (i = handle->AwbParam.u2LightStart * 2; i <= handle->AwbParam.u2LightEnd * 2; i++)
    {
        if (i == handle->AwbParam.u2LightStart * 2)
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i + 1].u4Count * 2) / 20;
        else if (i == handle->AwbParam.u2LightEnd * 2)
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i - 1].u4Count * 2) / 20;
        else
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i - 1].u4Count + handle->sLightCountHighPre[i + 1].u4Count) / 20;
    }
    return E_MS_FALSE;
}

MS_CAM_BOOL DRV_CAM_AWB_MultiLSPeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount)
{
    MS_U8 i;
    MS_U8 PeakCheck[19] = {0};
    MS_U8 PeakIndex[19] = {0};

    for (i = handle->AwbParam.u2LightStart * 2; i <= handle->AwbParam.u2LightEnd * 2; i++)
    {
        if (LightCountSmooth[i] >= handle->AwbParam.u2CountThd)
        {
            if (i == handle->AwbParam.u2LightStart * 2)
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i + 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            else if (i == handle->AwbParam.u2LightEnd * 2)
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i - 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            else
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i - 1] && LightCountSmooth[i] >= LightCountSmooth[i + 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            *PeakCount = *PeakCount + PeakCheck[i];
        }
    }

    if (*PeakCount >= 2)
    {
        for (i = 0; i < *PeakCount; i++)
        {
            if (LightCountSmooth[PeakIndex[i]] > *PeakFirstCount)
            {
                *PeakFirstInd = PeakIndex[i];
                *PeakFirstCount = LightCountSmooth[PeakIndex[i]];
            }
        }
        for (i = 0; i < *PeakCount; i++)
        {
            if (PeakIndex[i] != *PeakFirstInd && LightCountSmooth[PeakIndex[i]] > *PeakSecondCount)
            {
                *PeakSecondInd = PeakIndex[i];
                *PeakSecondCount = LightCountSmooth[PeakIndex[i]];
            }
        }
    }
    else
    {
        handle->sMultiLS.sInfo.bMultiLSDetected = E_MS_FALSE;
    }

    handle->sMultiLS.sInfo.uFisrtLSInd = *PeakFirstInd;
    handle->sMultiLS.sInfo.uSecondLSInd = *PeakSecondInd;
    return E_MS_FALSE;
}

MS_CAM_BOOL DRV_CAM_AWB_MultiLSTargetRatioCalc(cam_awb_handle_t *handle, MS_U8 PeakFirstInd, MS_U8 PeakSecondInd, MS_U16 PeakFirstCount, MS_U16 PeakSecondCount)
{
    MS_S8 FirstDiff;
    MS_S8 SecondDiff;
    MS_S8 CaliDirection;
    MS_S32 TargetRatioR;
    MS_S32 TargetRatioB;
    MS_U16 MaxRgainDiff;
    MS_U16 MaxBgainDiff;

    if ((PeakSecondCount == 0) || ((MS_U16)(PeakFirstCount / PeakSecondCount) > handle->sMultiLS.sParam.uSensitive))
    {
        handle->sMultiLS.sInfo.bMultiLSDetected = E_MS_FALSE;
        handle->sMultiLS.sInfo.Rratio_Target = 0;
        handle->sMultiLS.sInfo.Bratio_Target = 0;
        return E_MS_FALSE;
    }

    handle->sMultiLS.sInfo.bMultiLSDetected = E_MS_TRUE;
    MaxRgainDiff = abs(handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightStart].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightEnd].u2Rgain);
    MaxBgainDiff = abs(handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightStart].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightEnd].u2Bgain);
    FirstDiff = (MS_S8)(handle->sMultiLS.uRefWPInd * 2) - handle->sMultiLS.sInfo.uFisrtLSInd;
    SecondDiff = (MS_S8)(handle->sMultiLS.uRefWPInd * 2) - handle->sMultiLS.sInfo.uSecondLSInd;

    if (FirstDiff < 0 && SecondDiff < 0)
    {
        CaliDirection = -1;
        TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
        TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
    }
    else if (FirstDiff > 0 && SecondDiff > 0)
    {
        CaliDirection = 1;
        TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
        TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
    }
    else if ((MS_U8)abs(FirstDiff) < (MS_U8)abs(SecondDiff))
    {
        if (handle->sMultiLS.sInfo.uFisrtLSInd < handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = -1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else if (handle->sMultiLS.sInfo.uFisrtLSInd > handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = 1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else
        {
            TargetRatioR = 0;
            TargetRatioB = 0;
        }
    }
    else if ((MS_U8)abs(FirstDiff) > (MS_U8)abs(SecondDiff))
    {
        if (handle->sMultiLS.sInfo.uFisrtLSInd > handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = -1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else if (handle->sMultiLS.sInfo.uFisrtLSInd < handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = 1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else
        {
            TargetRatioR = 0;
            TargetRatioB = 0;
        }
    }
    else
    {
        TargetRatioR = 0;
        TargetRatioB = 0;
    }

    if (MaxRgainDiff == 0)
        TargetRatioR = 0;
    if (MaxBgainDiff == 0)
        TargetRatioB = 0;

    handle->sMultiLS.sInfo.Rratio_Target = (handle->sMultiLS.sParam.uCaliStrength * TargetRatioR) / 100;
    handle->sMultiLS.sInfo.Bratio_Target = (handle->sMultiLS.sParam.uCaliStrength * TargetRatioB) / 100;
    return E_MS_FALSE;
}

MS_CAM_BOOL DRV_CAM_AWB_MultiLSRatioSlowChange(cam_awb_handle_t *handle)
{
    MS_S32 TargetRatioR;
    MS_S32 TargetRatioB;
    MS_S32 CurrentRatioR;
    MS_S32 CurrentRatioB;

    TargetRatioR = handle->sMultiLS.sInfo.Rratio_Target;
    TargetRatioB = handle->sMultiLS.sInfo.Bratio_Target;
    CurrentRatioR = handle->sMultiLS.sInfo.Rratio_Current;
    CurrentRatioB = handle->sMultiLS.sInfo.Bratio_Current;
    handle->sMultiLS.sInfo.Rratio_Previous = handle->sMultiLS.sInfo.Rratio_Current;
    handle->sMultiLS.sInfo.Bratio_Previous = handle->sMultiLS.sInfo.Bratio_Current;

    if (CurrentRatioR > TargetRatioR)
    {
        if (CurrentRatioR - TargetRatioR > 2)
            CurrentRatioR -= 3;
        else
            CurrentRatioR = TargetRatioR;
    }
    else
    {
        if (TargetRatioR - CurrentRatioR > 2)
            CurrentRatioR += 3;
        else
            CurrentRatioR = TargetRatioR;
    }

    if (CurrentRatioB > TargetRatioB)
    {
        if (CurrentRatioB - TargetRatioB > 2)
            CurrentRatioB -= 3;
        else
            CurrentRatioB = TargetRatioB;
    }
    else
    {
        if (TargetRatioB - CurrentRatioB > 2)
            CurrentRatioB += 3;
        else
            CurrentRatioB = TargetRatioB;
    }

    handle->sMultiLS.sInfo.Rratio_Current = CurrentRatioR;
    handle->sMultiLS.sInfo.Bratio_Current = CurrentRatioB;
    return E_MS_FALSE;
}

MS_CAM_BOOL DRV_CAM_AWB_MultiLSCaliCcmCalc(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U32 UnitCCM[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_S32 CurrentRatioR = handle->sMultiLS.sInfo.Rratio_Current;
    MS_S32 CurrentRatioB = handle->sMultiLS.sInfo.Bratio_Current;
    MS_S32 PreRatioR = handle->sMultiLS.sInfo.Rratio_Previous;
    MS_S32 PreRatioB = handle->sMultiLS.sInfo.Bratio_Previous;

    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = E_MS_FALSE;

    if (handle->sMultiLS.sInfo.bApiCcmUpdate == E_MS_TRUE || CurrentRatioR != PreRatioR)
    {
        if (CurrentRatioR > 0)
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = DRV_CAM_AWB_CcmInter(0, 1, (MS_U8)abs(CurrentRatioR), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForHigh[i]);
        }
        else if (CurrentRatioR < 0)
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = DRV_CAM_AWB_CcmInter(0, 1, (MS_U8)abs(CurrentRatioR), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForLow[i]);
        }
        else
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCCM[i];
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = E_MS_TRUE;
    }

    if (handle->sMultiLS.sInfo.bApiCcmUpdate == E_MS_TRUE || CurrentRatioB != PreRatioB)
    {
        if (CurrentRatioB > 0)
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = DRV_CAM_AWB_CcmInter(0, 1, (MS_U8)abs(CurrentRatioB), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForHigh[i]);
        }
        else if (CurrentRatioB < 0)
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = DRV_CAM_AWB_CcmInter(0, 1, (MS_U8)abs(CurrentRatioB), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForLow[i]);
        }
        else
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCCM[i];
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = E_MS_TRUE;
    }

    handle->sMultiLS.sInfo.bApiCcmUpdate = E_MS_FALSE;
    return E_MS_FALSE;
}

MS_U16 DRV_CAM_AWB_CalcColorTemp(cam_awb_handle_t *handle, MS_U32 rgain, MS_U32 bgain)
{
    MS_U16 color_temp;
    MS_U16 angle;

    angle = DRV_CAM_AWB_RBgainToAngle(handle, rgain, bgain);
    color_temp = IQ_UTILITY_InterpLut(handle->sAngleLut, angle);
    color_temp = AWB_MIN(color_temp, handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightStart].u2ColorTemp);
    color_temp = AWB_MAX(color_temp, handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightEnd].u2ColorTemp);
    return color_temp;
}

MS_U16 DRV_CAM_AWB_CalcColorTempByWeight(cam_awb_handle_t *handle)
{
    MS_U32 color_temp = handle->u2ColorTemp;
    MS_U32 nWeightTotal = 0;
    MS_U32 nColorTempTotal = 0;
    MS_U32 nWeight;

    if (handle->uLightFirst < 10)
    {
        nWeight = handle->sLightCount[handle->uLightFirst].u4Weight;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->AwbParam.stAwbCtCurve[handle->uLightFirst].u2ColorTemp;
        }
    }
    if (handle->uLightSecond < 10)
    {
        nWeight = handle->sLightCount[handle->uLightSecond].u4Weight;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->AwbParam.stAwbCtCurve[handle->uLightSecond].u2ColorTemp;
        }
    }
    if (handle->uLightThird < 10)
    {
        nWeight = handle->sLightCount[handle->uLightThird].u4Weight;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->AwbParam.stAwbCtCurve[handle->uLightThird].u2ColorTemp;
        }
    }
    if (nWeightTotal != 0 && nColorTempTotal != 0)
        color_temp = nColorTempTotal / nWeightTotal;
    return color_temp;
}

void DRV_CAM_AWB_ManualGain(cam_awb_handle_t *handle)
{
    if (handle->AwbParam.Mwb.u2Rgain < 8192 && handle->AwbParam.Mwb.u2Grgain < 8192 && handle->AwbParam.Mwb.u2Gbgain < 8192 && handle->AwbParam.Mwb.u2Bgain < 8192)
    {
        handle->sApplyGain.u4Rgain = handle->AwbParam.Mwb.u2Rgain;
        handle->sApplyGain.u4Grgain = handle->AwbParam.Mwb.u2Grgain;
        handle->sApplyGain.u4Gbgain = handle->AwbParam.Mwb.u2Gbgain;
        handle->sApplyGain.u4Bgain = handle->AwbParam.Mwb.u2Bgain;
        DRV_CAM_AWB_ApplyGain(handle);
    }
}

void DRV_CAM_AWB_CTManualGain(cam_awb_handle_t *handle)
{
    DRV_CAM_AWB_ColorTempToGain(handle, handle->AwbParam.CtMwb.u4CT, &handle->sApplyGain.u4Rgain, &handle->sApplyGain.u4Bgain);
    handle->u2ColorTemp = handle->AwbParam.CtMwb.u4CT;
    DRV_CAM_AWB_CheckGain(handle);
    DRV_CAM_AWB_ApplyGain(handle);
}

static MS_S32 _DRV_CAM_AWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
{
    handle->AwbParam.Awb.eApiState = state;
    if (state == E_AWB_API_STATE_PAUSE)
        handle->AwbParam.Awb.eAwbState = E_AWB_SM_PAUSE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
    *state = handle->AwbParam.Awb.eApiState;
    return 0;
}

static inline MS_S32 _DRV_CAM_AWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
{
    handle->AwbParam.Awb.eApiMode = mode;
    if (handle->AwbParam.Awb.eApiState != E_AWB_API_STATE_PAUSE)
    {
        if (mode == E_AWB_API_MODE_MANUAL)
            handle->AwbParam.Awb.eAwbState = E_AWB_SM_MANUAL;
        else if (mode == E_AWB_API_MODE_CTMANUAL)
            handle->AwbParam.Awb.eAwbState = E_AWB_SM_CTMANUAL;
        else
            handle->AwbParam.Awb.eAwbState = E_AWB_SM_CAL;
    }
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode)
{
    *mode = handle->AwbParam.Awb.eApiMode;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *sMwbAttr)
{
    memcpy(&handle->AwbParam.Mwb, sMwbAttr, sizeof(MWB_PARAMS));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *pMwbAttr)
{
    memcpy(pMwbAttr, &handle->AwbParam.Mwb, sizeof(MWB_PARAMS));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed)
{
    if (speed < 1)
        speed = 1;
    if (speed > 100)
        speed = 100;
    handle->AwbParam.Awb.uSpeed = speed;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed)
{
    *speed = handle->AwbParam.Awb.uSpeed;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold)
{
    handle->AwbParam.Awb.uConvInThd = InThreshold;
    handle->AwbParam.Awb.uConvOutThd = OutThreshold;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold)
{
    *InThreshold = handle->AwbParam.Awb.uConvInThd;
    *OutThreshold = handle->AwbParam.Awb.uConvOutThd;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode)
{
    if (eAwbAlgMode >= E_AWB_ALG_NUM)
        return -1;
    handle->AwbParam.Awb.eAlgType = eAwbAlgMode;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode)
{
    *eAwbAlgMode = handle->AwbParam.Awb.eAlgType;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode)
{
    if (eAwbAdvMode >= E_AWB_ADV_NUM)
        return -1;
    handle->AwbParam.Awb.eAdvType = eAwbAdvMode;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode)
{
    *eAwbAdvMode = handle->AwbParam.Awb.eAdvType;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetGainStrength(cam_awb_handle_t *handle, MS_U8 RGstreh, MS_U8 BGstreh)
{
    handle->AwbParam.Awb.uRGStrength = RGstreh;
    handle->AwbParam.Awb.uBGStrength = BGstreh;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetGainStrength(cam_awb_handle_t *handle, MS_U8 *RGstreh, MS_U8 *BGstreh)
{
    *RGstreh = handle->AwbParam.Awb.uRGStrength;
    *BGstreh = handle->AwbParam.Awb.uBGStrength;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT sCtLimit)
{
    sCtLimit.u2MaxRgain = AWB_MAX(AWB_MIN(sCtLimit.u2MaxRgain, 8191), 256);
    sCtLimit.u2MinRgain = AWB_MAX(AWB_MIN(sCtLimit.u2MinRgain, 8191), 256);
    sCtLimit.u2MaxBgain = AWB_MAX(AWB_MIN(sCtLimit.u2MaxBgain, 8191), 256);
    sCtLimit.u2MinBgain = AWB_MAX(AWB_MIN(sCtLimit.u2MinBgain, 8191), 256);

    if (sCtLimit.u2MaxRgain < sCtLimit.u2MinRgain || sCtLimit.u2MaxBgain < sCtLimit.u2MinBgain)
    {
        CamOsPrintf("[%s] Set Ct Limit Error: MaxRG=%hu,MinRG=%hu,MaxBG=%hu,MinBG=%hu\n", __FUNCTION__, sCtLimit.u2MaxRgain, sCtLimit.u2MinRgain, sCtLimit.u2MaxBgain, sCtLimit.u2MinBgain);
        return -1;
    }
    memcpy(&handle->AwbParam.Awb.stCTLimit, &sCtLimit, sizeof(AWB_CTLIMIT));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT *sCtLimit)
{
    *sCtLimit = handle->AwbParam.Awb.stCTLimit;
    return 0;
}

static inline MS_S32 _DRV_CAM_AWB_SetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    MS_S32 i;

    if (uLvIndex < 18 && pWeight != NULL)
    {
        for (i = 0; i < 10; i++)
            handle->AwbParam.Awb.u2LvWeight[i][uLvIndex] = pWeight[i];
        return 0;
    }
    CamOsPrintf("[%s] Set Light Weight Error: LV=%hu,WtAddr=0x%lx\n", __FUNCTION__, uLvIndex, (unsigned long)pWeight);
    return -1;
}

static inline MS_S32 _DRV_CAM_AWB_GetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    MS_S32 i;

    if (uLvIndex < 18 && pWeight != NULL)
    {
        for (i = 0; i < 10; i++)
            pWeight[i] = handle->AwbParam.Awb.u2LvWeight[i][uLvIndex];
        return 0;
    }
    CamOsPrintf("[%s] Get Light Weight Error: LV=%hu,WtAddr=0x%lx\n", __FUNCTION__, uLvIndex, (unsigned long)pWeight);
    return -1;
}

static inline MS_S32 _DRV_CAM_AWB_SetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex < 18 && pRatio != NULL)
    {
        for (i = 0; i < 10; i++)
            handle->AwbParam.Awb.u2PreferRRatio[i][uLvIndex] = pRatio[i];
        return 0;
    }
        CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%lx\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static inline MS_S32 _DRV_CAM_AWB_GetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex < 18 && pRatio != NULL)
    {
        for (i = 0; i < 10; i++)
            pRatio[i] = handle->AwbParam.Awb.u2PreferRRatio[i][uLvIndex];
        return 0;
    }
        CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%lx\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static inline MS_S32 _DRV_CAM_AWB_SetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex < 18 && pRatio != NULL)
    {
        for (i = 0; i < 10; i++)
            handle->AwbParam.Awb.u2PreferBRatio[i][uLvIndex] = pRatio[i];
        return 0;
    }
        CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%lx\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static inline MS_S32 _DRV_CAM_AWB_GetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex < 18 && pRatio != NULL)
    {
        for (i = 0; i < 10; i++)
            pRatio[i] = handle->AwbParam.Awb.u2PreferBRatio[i][uLvIndex];
        return 0;
    }
        CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%lx\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static inline MS_S32 _DRV_CAM_AWB_SetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_S32 i;

    if (pWeight == NULL)
        return -1;
    for (i = 0; i < 10; i++)
        handle->AwbParam.Awb.u2WpWeight[i] = pWeight[i];
    return 0;
}

static inline MS_S32 _DRV_CAM_AWB_GetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_S32 i;

    if (pWeight == NULL)
        return -1;
    for (i = 0; i < 10; i++)
        pWeight[i] = handle->AwbParam.Awb.u2WpWeight[i];
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    if (pWeight == NULL)
        return -1;
    memcpy(handle->AwbParam.Awb.u4WeightWin, pWeight, sizeof(handle->AwbParam.Awb.u4WeightWin));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    if (pWeight == NULL)
        return -1;
    memcpy(pWeight, handle->AwbParam.Awb.u4WeightWin, sizeof(handle->AwbParam.Awb.u4WeightWin));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS pExtraAttr)
{
    MS_S32 nReturn = 0;
    MS_S32 i;
    MS_S32 nX;
    MS_S32 nY;
    MS_S32 StartX;
    MS_S32 EndX;
    MS_S32 StartY;
    MS_S32 EndY;
    MS_S32 nOffset;
    MS_S32 nStart;
    MS_CAM_BOOL bAreaOk;

    memcpy(&handle->AwbParam.Adv, &pExtraAttr, sizeof(ADV_PARAMS));
    memset(handle->AwbParam.stAwbLightUserArea, 1, sizeof(handle->AwbParam.stAwbLightUserArea));
    memset(handle->AwbParam.stAwbLightUserParam, 0, sizeof(handle->AwbParam.stAwbLightUserParam));

    for (i = 0; i < 4; i++)
    {
        bAreaOk = E_MS_FALSE;
        if (pExtraAttr.stUserArea[i].u2WhiteBgain >= 256 && pExtraAttr.stUserArea[i].u2WhiteBgain < 8192
            && pExtraAttr.stUserArea[i].u2WhiteRgain >= 256 && pExtraAttr.stUserArea[i].u2WhiteRgain < 8192
            && pExtraAttr.stUserArea[i].uAreaSize >= 1 && pExtraAttr.stUserArea[i].uAreaSize <= 32)
        {
            bAreaOk = E_MS_TRUE;
        }

        if (bAreaOk)
        {
            DRV_CAM_AWB_RBgainToXY(handle, pExtraAttr.stUserArea[i].u2WhiteRgain, pExtraAttr.stUserArea[i].u2WhiteBgain, &nX, &nY);
            nOffset = pExtraAttr.stUserArea[i].uAreaSize % 2;
            nStart = pExtraAttr.stUserArea[i].uAreaSize / 2;
            StartX = nX - (nOffset + nStart);
            if (StartX < 0)
                StartX = 0;
            EndX = nX + nStart;
            StartY = nY - nStart;
            if (StartY < 0)
                StartY = 0;
            EndY = nY + nOffset + nStart;

            handle->AwbParam.stAwbLightUserArea[i].P0_X = StartX;
            handle->AwbParam.stAwbLightUserArea[i].P0_Y = EndY;
            handle->AwbParam.stAwbLightUserArea[i].P1_X = StartX;
            handle->AwbParam.stAwbLightUserArea[i].P1_Y = StartY;
            handle->AwbParam.stAwbLightUserArea[i].P2_X = EndX;
            handle->AwbParam.stAwbLightUserArea[i].P2_Y = StartY;
            handle->AwbParam.stAwbLightUserArea[i].P3_X = EndX;
            handle->AwbParam.stAwbLightUserArea[i].P3_Y = EndY;
            handle->AwbParam.stAwbLightUserParam[i].bEnable = E_MS_TRUE;
        }
        else
        {
            handle->AwbParam.stAwbLightUserArea[i].P0_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P0_Y = 1;
            handle->AwbParam.stAwbLightUserArea[i].P1_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P1_Y = 1;
            handle->AwbParam.stAwbLightUserArea[i].P2_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P2_Y = 1;
            handle->AwbParam.stAwbLightUserArea[i].P3_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P3_Y = 1;
            handle->AwbParam.stAwbLightUserParam[i].bEnable = E_MS_FALSE;
        }
        handle->AwbParam.stAwbLightUserParam[i].bExclude = pExtraAttr.stUserArea[i].bExclude;
    }
    return nReturn;
}

static MS_S32 _DRV_CAM_AWB_GetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS *pExtraAttr)
{
    memcpy(pExtraAttr, &handle->AwbParam.Adv, sizeof(ADV_PARAMS));
    return 0;
}

static inline MS_S32 _DRV_CAM_AWB_SetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *sCTMwb)
{
    handle->AwbParam.CtMwb = *sCTMwb;
    if (handle->AwbParam.Awb.eApiState != E_AWB_API_STATE_PAUSE && handle->AwbParam.Awb.eApiMode == E_AWB_API_MODE_CTMANUAL)
        handle->AwbParam.Awb.eAwbState = E_AWB_SM_CTMANUAL;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *pCTMwb)
{
    memcpy(pCTMwb, &handle->AwbParam.CtMwb, sizeof(CTMWB_PARAMS));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer)
{
    memcpy(&handle->sStabilizer.strParam, pStabilizer, sizeof(AWB_STABILIZER_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetFWSTStrategy(cam_awb_handle_t *handle, AWB_FWST_STRATEGY_PARAM *pFWST)
{
    handle->sFWST.strParam = *pFWST;
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetFWSTStrategy(cam_awb_handle_t *handle, AWB_FWST_STRATEGY_PARAM *pFWST)
{
    *pFWST = handle->sFWST.strParam;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetFaceDetectInfo(cam_awb_handle_t *handle, AWB_FACE_DETECT_INFO *strFDInfo)
{
    AWB_FDCOR_PARAM_t *pCor;

    memcpy(&handle->strFDInfo, strFDInfo, sizeof(AWB_FACE_DETECT_INFO));
    handle->strFDAWB.strInfo.u8FaceNum = handle->strFDInfo.u2FDNum;

    if (handle->strFDInfo.u2FDNum)
    {
        pCor = &handle->strFDInfo.stFDCor[AWB_MIN(handle->strFDInfo.u2FDNum, 4) - 1];
        handle->strFDAWB.strInfo.u8FaceCor[0] = pCor->u16MinX;
        handle->strFDAWB.strInfo.u8FaceCor[1] = pCor->u16MinY;
        handle->strFDAWB.strInfo.u8FaceCor[2] = pCor->u16MaxX;
        handle->strFDAWB.strInfo.u8FaceCor[3] = pCor->u16MaxY;
    }

    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetFDAWBParam(cam_awb_handle_t *handle, AWB_FDAWB_PARAM *pFDAWBParam)
{
    memcpy(&handle->strFDAWB.strParam, pFDAWBParam, sizeof(AWB_FDAWB_PARAM));
    handle->strFDAWB.strInfo.u16FaceSkinInd = handle->strFDAWB.strParam.u16SkinAreaNum;
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetFDAWBParam(cam_awb_handle_t *handle, AWB_FDAWB_PARAM *pFDAWBParam)
{
    memcpy(pFDAWBParam, &handle->strFDAWB.strParam, sizeof(AWB_FDAWB_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetFDAWBInfo(cam_awb_handle_t *handle, AWB_FDAWB_INFO *pFDAWBInfo)
{
    memcpy(pFDAWBInfo, &handle->strFDAWB.strInfo, sizeof(AWB_FDAWB_INFO));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetAIAwbStatis(cam_awb_handle_t *handle, AWB_AIAWB_STATIS *pData)
{
    memcpy(&handle->sAIAwb.strStatis, pData, sizeof(AWB_AIAWB_STATIS));
    handle->sAIAwb.bStatisUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetAIAwbAdj(cam_awb_handle_t *handle, AWB_AIAWB_ADJ_PARAM *pData)
{
    memcpy(&handle->sAIAwb.strParam, pData, sizeof(AWB_AIAWB_ADJ_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetAIAwbAdj(cam_awb_handle_t *handle, AWB_AIAWB_ADJ_PARAM *pData)
{
    memcpy(pData, &handle->sAIAwb.strParam, sizeof(AWB_AIAWB_ADJ_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetAIAwbInfo(cam_awb_handle_t *handle, AWB_AIAWB_INFO *pData)
{
    memcpy(pData, &handle->sAIAwb.strInfo, sizeof(AWB_AIAWB_INFO));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetRunPeriod(cam_awb_handle_t *handle, AWB_RUN_PERIOD *period)
{
    memcpy(&handle->uRunPeriod, period, sizeof(AWB_RUN_PERIOD));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetRunPeriod(cam_awb_handle_t *handle, AWB_RUN_PERIOD *period)
{
    memcpy(period, &handle->uRunPeriod, sizeof(AWB_RUN_PERIOD));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetStatisSelect(cam_awb_handle_t *handle, AWB_STATIS_SELECT_PARAM *pStatisSelect)
{
    memcpy(&handle->sStatisSelect.strParam, pStatisSelect, sizeof(AWB_STATIS_SELECT_PARAM));
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStatisSelect(cam_awb_handle_t *handle, AWB_STATIS_SELECT_PARAM *pStatisSelect)
{
    memcpy(pStatisSelect, &handle->sStatisSelect.strParam, sizeof(AWB_STATIS_SELECT_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStatisInfo(cam_awb_handle_t *handle, AWB_STATIS_INFO *pData)
{
    pData->bIsStatisEnough = handle->bIsStatisEnough;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer)
{
    memcpy(pStabilizer, &handle->sStabilizer.strParam, sizeof(AWB_STABILIZER_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam)
{
    memcpy(&handle->sDNDetection.strParam, sDNDetectParam, sizeof(AWB_DAYNIGHT_DETECTION_PARAM));
    handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd = AWB_MIN(handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd, 2000);
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam)
{
    memcpy(sDNDetectParam, &handle->sDNDetection.strParam, sizeof(AWB_DAYNIGHT_DETECTION_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam)
{
    memcpy(&handle->sSpecial.strParam, sSpecialParam, sizeof(AWB_SPECIALCASE_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam)
{
    memcpy(sSpecialParam, &handle->sSpecial.strParam, sizeof(AWB_SPECIALCASE_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetSpecialCaseInfo(cam_awb_handle_t *handle, AWB_SPECIALCASE_INFO *sSpecialInfo)
{
    memcpy(sSpecialInfo, &handle->sSpecial.strInfo, sizeof(AWB_SPECIALCASE_INFO));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea)
{
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_U8 uParamNum = 4;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];
    AWB_LIGHT_AREA sLightArea[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = pLightArea->u2CtParams[i * uParamNum + 0];
        pStartPy[i] = pLightArea->u2CtParams[i * uParamNum + 1];
        pWidth[i] = pLightArea->u2CtParams[i * uParamNum + 2];
        pHeight[i] = pLightArea->u2CtParams[i * uParamNum + 3];
    }

    for (i = 0; i < 9; i++)
    {
        if (i < 5)
        {
            if (pStartPy[i] < pStartPy[i + 1] + 1)
                nReturn = -1;
        }
        else
        {
            if (pStartPx[i + 1] - 1 < pStartPx[i])
                nReturn = -1;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (pStartPy[i] < pHeight[i])
            nReturn = -1;
        if (pWidth[i] == 0)
            nReturn = -1;
        else if (pHeight[i] == 0)
            nReturn = -1;
    }

    if (pLightArea->u2StartIdx < 10 && pLightArea->u2EndIdx < 10 && pLightArea->u2StartIdx <= pLightArea->u2EndIdx && nReturn == 0)
    {
        for (i = 0; i < 10; i++)
        {
            sLightArea[i].P0_X = pStartPx[i];
            sLightArea[i].P0_Y = pStartPy[i];
            sLightArea[i].P1_X = pStartPx[i];
            sLightArea[i].P1_Y = pStartPy[i] - pHeight[i];
            sLightArea[i].P2_X = pStartPx[i] + pWidth[i];
            sLightArea[i].P2_Y = pStartPy[i] - pHeight[i];
            sLightArea[i].P3_X = pStartPx[i] + pWidth[i];
            sLightArea[i].P3_Y = pStartPy[i];
        }
        memcpy(handle->AwbParam.stAwbLightArea, sLightArea, sizeof(handle->AwbParam.stAwbLightArea));
        handle->pLightArea = handle->AwbParam.stAwbLightArea;
        DRV_CAM_AWB_InitCaliParam(handle, E_MS_TRUE);
        DRV_CAM_AWB_UpdateLightAeraHighPrecision(handle);
        DRV_CAM_AWB_UpdateCTCurve(handle);
        handle->AwbParam.u2LightStart = pLightArea->u2StartIdx;
        handle->AwbParam.u2LightEnd = pLightArea->u2EndIdx;
    }
    else
    {
        nReturn = -1;
    }
    return nReturn;
}

static MS_S32 _DRV_CAM_AWB_GetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea)
{
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_S32 nParamNum = 4;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = handle->AwbParam.stAwbLightArea[i].P0_X;
        pStartPy[i] = handle->AwbParam.stAwbLightArea[i].P0_Y;
        pWidth[i] = handle->AwbParam.stAwbLightArea[i].P3_X - handle->AwbParam.stAwbLightArea[i].P0_X;
        pHeight[i] = handle->AwbParam.stAwbLightArea[i].P0_Y - handle->AwbParam.stAwbLightArea[i].P1_Y;
    }
    for (i = 0; i < 10; i++)
    {
        pLightArea->u2CtParams[i * nParamNum + 0] = pStartPx[i];
        pLightArea->u2CtParams[i * nParamNum + 1] = pStartPy[i];
        pLightArea->u2CtParams[i * nParamNum + 2] = pWidth[i];
        pLightArea->u2CtParams[i * nParamNum + 3] = pHeight[i];
    }
    pLightArea->u2StartIdx = handle->AwbParam.u2LightStart;
    pLightArea->u2EndIdx = handle->AwbParam.u2LightEnd;
    return nReturn;
}

static MS_S32 _DRV_CAM_AWB_GetCurLightArea(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pLightArea)
{
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_S32 nParamNum = 4;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = handle->AwbParam.stAwbCaliLightArea[i].P0_X;
        pStartPy[i] = handle->AwbParam.stAwbCaliLightArea[i].P0_Y;
        pWidth[i] = handle->AwbParam.stAwbCaliLightArea[i].P3_X - handle->AwbParam.stAwbCaliLightArea[i].P0_X;
        pHeight[i] = handle->AwbParam.stAwbCaliLightArea[i].P0_Y - handle->AwbParam.stAwbCaliLightArea[i].P1_Y;
    }
    for (i = 0; i < 10; i++)
    {
        pLightArea->u2CtParams[i * nParamNum + 0] = pStartPx[i];
        pLightArea->u2CtParams[i * nParamNum + 1] = pStartPy[i];
        pLightArea->u2CtParams[i * nParamNum + 2] = pWidth[i];
        pLightArea->u2CtParams[i * nParamNum + 3] = pHeight[i];
    }
    return nReturn;
}

static inline MS_S32 _DRV_CAM_AWB_GetCTStatistics(cam_awb_handle_t *handle, MS_U16 *u2Width, MS_U16 *u2Height, MS_U16 *pStatisX, MS_U16 *pStatisY)
{
    MS_S32 x;
    MS_S32 y;
    MS_S32 index;
    MS_S32 ssidx = 0;
    MS_S32 nSuccess = -1;
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;

    if (pStatisX != NULL && pStatisY != NULL)
    {
        *u2Width = ((128 / handle->AwbParam.u2SubSampleX) < 64) ? (128 / handle->AwbParam.u2SubSampleX) : 64;
        *u2Height = 90 / handle->AwbParam.u2SubSampleY;
        for (y = 0; y < *u2Height; y++)
        {
            index = y * 128;
            for (x = 0; x < *u2Width; x++)
            {
                if (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG != 0)
                {
                    rg_ratio = (g_divGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR) >> 8;
                    bg_ratio = (g_divGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB) >> 8;
                }
                else
                {
                    rg_ratio = 0;
                    bg_ratio = 0;
                }
                pStatisX[ssidx] = rg_ratio;
                pStatisY[ssidx] = bg_ratio;
                ssidx++;
                index += handle->AwbParam.u2SubSampleX;
            }
        }
        nSuccess = 0;
    }
    return nSuccess;
}

static MS_S32 _DRV_CAM_AWB_SetStatisFilter(cam_awb_handle_t *handle, AWB_STATIS_FILTER_PARAM *pStatisFilter)
{
    memcpy(&handle->sStatisFilter.strParam, pStatisFilter, sizeof(AWB_STATIS_FILTER_PARAM));
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStatisFilter(cam_awb_handle_t *handle, AWB_STATIS_FILTER_PARAM *pStatisFilter)
{
    memcpy(pStatisFilter, &handle->sStatisFilter.strParam, sizeof(AWB_STATIS_FILTER_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStatisLong(cam_awb_handle_t *handle, IspAwbStatis_t *pStatis)
{
    memcpy(pStatis, &handle->AwbStatisLong, sizeof(IspAwbStatis_t));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStatisShort(cam_awb_handle_t *handle, IspAwbStatis_t *pStatis)
{
    memcpy(pStatis, &handle->AwbStatisShort, sizeof(IspAwbStatis_t));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetStatisNr(cam_awb_handle_t *handle, AWB_STATIS_NR_PARAM *pStatisNr)
{
    memcpy(&handle->sStatisNr.strParam, pStatisNr, sizeof(AWB_STATIS_NR_PARAM));
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetStatisNr(cam_awb_handle_t *handle, AWB_STATIS_NR_PARAM *pStatisNr)
{
    memcpy(pStatisNr, &handle->sStatisNr.strParam, sizeof(AWB_STATIS_NR_PARAM));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetUserProIncludeParam(cam_awb_handle_t *handle, PRO_INCLUDE_PARAMS *pIncludeParams)
{
    memcpy(&handle->AwbParam.Include, pIncludeParams, sizeof(PRO_INCLUDE_PARAMS));
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetUserProIncludeParam(cam_awb_handle_t *handle, PRO_INCLUDE_PARAMS *pIncludeParams)
{
    memcpy(pIncludeParams, &handle->AwbParam.Include, sizeof(PRO_INCLUDE_PARAMS));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetUserProExcludeParam(cam_awb_handle_t *handle, PRO_EXCLUDE_PARAMS *pExcludeParams)
{
    memcpy(&handle->AwbParam.Exclude, pExcludeParams, sizeof(PRO_EXCLUDE_PARAMS));
    handle->bForceUpdate = E_MS_TRUE;
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetUserProExcludeParam(cam_awb_handle_t *handle, PRO_EXCLUDE_PARAMS *pExcludeParams)
{
    memcpy(pExcludeParams, &handle->AwbParam.Exclude, sizeof(PRO_EXCLUDE_PARAMS));
    return 0;
}

static MS_S32 _DRV_CAM_AWB_SetUserProArea(cam_awb_handle_t *handle, RECTANGLE_CENTER *stRectangle, MS_U8 index, MS_CAM_BOOL bIncludeMode)
{
    MS_U8 BL_X = AWB_MAX(stRectangle->uCenterX - stRectangle->uHalfWidth, 0);
    MS_U8 BL_Y = AWB_MIN(stRectangle->uCenterY + stRectangle->uHalfHeight, 255);
    MS_U8 TR_X = AWB_MIN(stRectangle->uCenterX + stRectangle->uHalfWidth, 255);
    MS_U8 TR_Y = AWB_MAX(stRectangle->uCenterY - stRectangle->uHalfHeight, 0);

    if (bIncludeMode)
    {
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P0_X = BL_X;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P0_Y = BL_Y;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P1_X = BL_X;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P1_Y = TR_Y;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P2_X = TR_X;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P2_Y = TR_Y;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P3_X = TR_X;
        handle->AwbParam.stAwbLightUserProIncludeArea[index].P3_Y = BL_Y;
    }
    else
    {
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P0_X = BL_X;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P0_Y = BL_Y;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P1_X = BL_X;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P1_Y = TR_Y;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P2_X = TR_X;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P2_Y = TR_Y;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P3_X = TR_X;
        handle->AwbParam.stAwbLightUserProExcludeArea[index].P3_Y = BL_Y;
    }
    return 0;
}

static MS_S32 _DRV_CAM_AWB_GetProAttrInfo(cam_awb_handle_t *handle, AWB_PROATTR_INFO *sProAttrInfo)
{
    memcpy(sProAttrInfo, &handle->sProInfo, sizeof(AWB_PROATTR_INFO));
    return 0;
}

MS_S32 DRV_CAM_AWB_GetAreaOffset(cam_awb_handle_t *handle, MS_S32 PArea, MS_S32 PDefault, MS_S32 PCali, MS_S32 Ratio)
{
    MS_S32 PTarget;

    if (PArea > PDefault)
        PTarget = PCali + (Ratio * (PArea - PDefault)) / 100;
    else
        PTarget = PCali - (Ratio * (PDefault - PArea)) / 100;
    return PTarget;
}

MS_S32 DRV_CAM_AWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, MS_S32 DefaultRG_H, MS_S32 DefaultBG_H, MS_S32 CaliRG_H, MS_S32 CaliBG_H, MS_S32 X_Ratio, MS_S32 Y_Ratio)
{
    MS_S32 nReturn = -1;

    pCaliLightArea->P0_X = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P0_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P0_X < 2)
        return nReturn;
    pCaliLightArea->P0_Y = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P0_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P0_Y < 2)
        return nReturn;
    pCaliLightArea->P1_X = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P1_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P1_X < 2)
        return nReturn;
    pCaliLightArea->P1_Y = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P1_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P1_Y < 2)
        return nReturn;
    pCaliLightArea->P2_X = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P2_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P2_X < 2)
        return nReturn;
    pCaliLightArea->P2_Y = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P2_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P2_Y < 2)
        return nReturn;
    pCaliLightArea->P3_X = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P3_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P3_X < 2)
        return nReturn;
    pCaliLightArea->P3_Y = DRV_CAM_AWB_GetAreaOffset(handle, pCaliLightArea->P3_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P3_Y < 2)
        return nReturn;
    nReturn = 0;
    return nReturn;
}

MS_S32 DRV_CAM_AWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock)
{
    MS_U16 i;
    MS_S32 X_Ratio = 100;
    MS_S32 Y_Ratio = 100;
    MS_S32 CaliRG_H;
    MS_S32 CaliBG_H;
    MS_S32 DefaultRG_H;
    MS_S32 DefaultBG_H;
    MS_S32 CaliRG_L;
    MS_S32 CaliBG_L;
    MS_S32 DefaultRG_L;
    MS_S32 DefaultBG_L;
    MS_S32 nReturn = -1;
    AWB_LIGHT_AREA pCaliLightArea[10];

    if (handle->sCaliData.bEnable == E_MS_TRUE && (handle->sCaliData.u2CaliLightNum == 1 || handle->sCaliData.u2CaliLightNum == 2))
    {
        CaliRG_H = 102400 / handle->sCaliData.sCaliGain[1].u4Rgain;
        CaliBG_H = 102400 / handle->sCaliData.sCaliGain[1].u4Bgain;
        DefaultRG_H = 102400 / handle->sCaliData.sCaliGain[0].u4Rgain;
        DefaultBG_H = 102400 / handle->sCaliData.sCaliGain[0].u4Bgain;
        if (handle->sCaliData.u2CaliLightNum == 2)
        {
            DefaultRG_L = 102400 / handle->sCaliData.sCaliGain[2].u4Rgain;
            if (DefaultRG_H != DefaultRG_L)
            {
                DefaultBG_L = 102400 / handle->sCaliData.sCaliGain[2].u4Bgain;
                if (DefaultBG_H != DefaultBG_L)
                {
                    CaliRG_L = 102400 / handle->sCaliData.sCaliGain[3].u4Rgain;
                    X_Ratio = ((CaliRG_L - CaliRG_H) * 100) / (DefaultRG_L - DefaultRG_H);
                    CaliBG_L = 102400 / handle->sCaliData.sCaliGain[3].u4Bgain;
                    Y_Ratio = ((CaliBG_H - CaliBG_L) * 100) / (DefaultBG_H - DefaultBG_L);
                }
            }
        }

        memcpy(pCaliLightArea, handle->AwbParam.stAwbLightArea, sizeof(pCaliLightArea));
        nReturn = 0;
        for (i = 0; i < 10; i++)
        {
            if (handle->AwbParam.stAwbLightArea[i].P0_X > 1 && handle->AwbParam.stAwbLightArea[i].P0_Y > 1
                && handle->AwbParam.stAwbLightArea[i].P1_X > 1 && handle->AwbParam.stAwbLightArea[i].P1_Y > 1
                && handle->AwbParam.stAwbLightArea[i].P2_X > 1 && handle->AwbParam.stAwbLightArea[i].P2_Y > 1
                && handle->AwbParam.stAwbLightArea[i].P3_X > 1 && handle->AwbParam.stAwbLightArea[i].P3_Y > 1)
            {
                nReturn = DRV_CAM_AWB_CaliLightArea(handle, &pCaliLightArea[i], DefaultRG_H, DefaultBG_H, CaliRG_H, CaliBG_H, X_Ratio, Y_Ratio);
                if (nReturn == -1)
                    return nReturn;
            }
        }

        if (nReturn == 0)
        {
            memcpy(handle->AwbParam.stAwbCaliLightArea, pCaliLightArea, sizeof(handle->AwbParam.stAwbCaliLightArea));
            handle->pLightArea = handle->AwbParam.stAwbCaliLightArea;
        }
    }
    else
    {
        memcpy(handle->AwbParam.stAwbCaliLightArea, handle->AwbParam.stAwbLightArea, sizeof(handle->AwbParam.stAwbCaliLightArea));
    }
    return nReturn;
}

MS_S32 DRV_CAM_AWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn = 0;

    if (sCalibData->u4CaliNum == 2)
    {
        if (sCalibData->sGolden.u2HighRg < sCalibData->sGolden.u2LowRg || sCalibData->sGolden.u2LowBg < sCalibData->sGolden.u2HighBg
            || sCalibData->sModule.u2HighRg < sCalibData->sModule.u2LowRg || sCalibData->sModule.u2LowBg < sCalibData->sModule.u2HighBg)
        {
            nReturn = -1;
        }
    }
    return nReturn;
}

static MS_S32 _DRV_CAM_AWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn;

    nReturn = DRV_CAM_AWB_VerifyUnitCalibration(handle, sCalibData);
    if (nReturn == 0)
    {
        handle->sCaliData.bEnable = E_MS_TRUE;
        handle->sCaliData.sCaliGain[0].u4Rgain = sCalibData->sGolden.u2HighRg;
        handle->sCaliData.sCaliGain[0].u4Bgain = sCalibData->sGolden.u2HighBg;
        handle->sCaliData.sCaliGain[1].u4Rgain = sCalibData->sModule.u2HighRg;
        handle->sCaliData.sCaliGain[1].u4Bgain = sCalibData->sModule.u2HighBg;
        if (sCalibData->u4CaliNum == 2)
        {
            handle->sCaliData.sCaliGain[2].u4Rgain = sCalibData->sGolden.u2LowRg;
            handle->sCaliData.sCaliGain[2].u4Bgain = sCalibData->sGolden.u2LowBg;
            handle->sCaliData.sCaliGain[3].u4Rgain = sCalibData->sModule.u2LowRg;
            handle->sCaliData.sCaliGain[3].u4Bgain = sCalibData->sModule.u2LowBg;
        }
        else
        {
            handle->sCaliData.sCaliGain[2].u4Rgain = 1024;
            handle->sCaliData.sCaliGain[2].u4Bgain = 1024;
            handle->sCaliData.sCaliGain[3].u4Rgain = 1024;
            handle->sCaliData.sCaliGain[3].u4Bgain = 1024;
        }
        handle->sCaliData.u2CaliLightNum = sCalibData->u4CaliNum;
        nReturn = DRV_CAM_AWB_InitCaliParam(handle, E_MS_TRUE);
        DRV_CAM_AWB_UpdateLightAeraHighPrecision(handle);
        DRV_CAM_AWB_UpdateCTCurve(handle);
    }

    if (nReturn == -1)
    {
        CamOsPrintf("[%s] - Error : %hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu\n", __FUNCTION__, handle->sCaliData.u2CaliLightNum,
                    sCalibData->sGolden.u2HighRg, sCalibData->sGolden.u2HighBg, sCalibData->sGolden.u2LowRg, sCalibData->sGolden.u2LowBg,
                    sCalibData->sModule.u2HighRg, sCalibData->sModule.u2HighBg, sCalibData->sModule.u2LowRg, sCalibData->sModule.u2LowBg);
    }
    return nReturn;
}

static MS_S32 _DRV_CAM_AWB_GetVersionInfo(cam_awb_handle_t *handle, AWB_VERSION_INFO_TYPE_t *strAwbVerInfo)
{
    memcpy(strAwbVerInfo, &handle->strAwbVerInfo, sizeof(AWB_VERSION_INFO_TYPE_t));
    return 0;
}

MS_U32 DRV_CAM_AWB_CombineMultiDevice(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U8 j;
    MS_U8 k;
    MS_U8 b;
    MS_U8 NumX = 128;
    MS_U8 NumY = 90;
    MS_U8 NumTotal = handle->AwbInputParameter->nTotalStatsNum;
    MS_U16 BlockIdx;
    MS_U16 tmpR = 0;
    MS_U16 tmpG = 0;
    MS_U16 tmpB = 0;
    MS_U32 Offset = handle->AwbInputParameter->nNextStatsOffset;
    MS_U32 a;

    if (NumTotal > 1 && NumTotal <= 8)
    {
        for (i = 0; i < NumY; i++)
        {
            for (j = 0; j < NumX; j++)
            {
                for (k = 0; k < NumTotal; k++)
                {
                    a = j * NumTotal + k;
                    b = a / NumX;
                    BlockIdx = i * NumX + a % NumX;
                    tmpR += ((IspAwbStatis_t *)((MS_U8 *)handle->AwbInputParameter->pAwbStatis + Offset * b))->Avgs[BlockIdx].uAvgR;
                    tmpG += ((IspAwbStatis_t *)((MS_U8 *)handle->AwbInputParameter->pAwbStatis + Offset * b))->Avgs[BlockIdx].uAvgG;
                    tmpB += ((IspAwbStatis_t *)((MS_U8 *)handle->AwbInputParameter->pAwbStatis + Offset * b))->Avgs[BlockIdx].uAvgB;
                }
                BlockIdx = i * NumX + j;
                handle->AwbInputParameter->pAwbStatis->Avgs[BlockIdx].uAvgR = AWB_MIN(tmpR / NumTotal, 255);
                handle->AwbInputParameter->pAwbStatis->Avgs[BlockIdx].uAvgG = AWB_MIN(tmpG / NumTotal, 255);
                handle->AwbInputParameter->pAwbStatis->Avgs[BlockIdx].uAvgB = AWB_MIN(tmpB / NumTotal, 255);
            }
        }
    }
    return 0;
}

void DRV_CAM_AWB_CheckExcludeEffective(cam_awb_handle_t *handle)
{
    PRO_EXCLUDE_FILTER_PARAMS *pFilter;
    MS_CAM_BOOL bInRange;
    MS_U8 i;

    for (i = 0; i < 8; i++)
    {
        pFilter = &handle->AwbParam.Exclude.stFilter[i];
        if (handle->AwbParam.Awb.eAdvType != E_AWB_ADV_PRO || handle->AwbParam.Exclude.bEnable != E_MS_TRUE || handle->AwbParam.Exclude.bAreaEnable[i] != E_MS_TRUE)
        {
            pFilter->bEffective = 0;
            pFilter->u2Count = 0;
            continue;
        }

        bInRange = (handle->AwbInputParameter->nBV <= pFilter->s4BvThdHigh && handle->AwbInputParameter->nBV >= pFilter->s4BvThdLow) ? E_MS_TRUE : E_MS_FALSE;
        if (pFilter->bEffective == 0)
        {
            if (bInRange == E_MS_FALSE)
            {
                pFilter->u2Count = 0;
            }
            else if (pFilter->u2Count < pFilter->u2CountThd)
            {
                pFilter->u2Count = AWB_MIN(pFilter->u2Count, 65534) + 1;
            }
            else
            {
                pFilter->u2Count = pFilter->u2CountThd;
                pFilter->bEffective = 1;
            }
        }
        else if (bInRange == E_MS_TRUE)
        {
            pFilter->u2Count = pFilter->u2CountThd;
            pFilter->bEffective = 1;
        }
        else if (pFilter->u2Count == 0)
        {
            pFilter->bEffective = 0;
        }
        else
        {
            pFilter->bEffective = 1;
            pFilter->u2Count = ((MS_S16)pFilter->u2Count < 2) ? 0 : (pFilter->u2Count - 1);
        }
    }
}

void DRV_CAM_AWB_SetDebugParam(cam_awb_handle_t *handle)
{
    handle->AwbParam.uDbgLevel = handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
}

MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param)
{
    MS_CAM_BOOL bAwbEnable;
    cam_awb_handle_t *awbhandle = (cam_awb_handle_t *)_handle;

    awbhandle->AwbInputParameter = input_param;
    awbhandle->AwbOutputParameter = output_param;
    awbhandle->nDev = input_param->nDev;
    awbhandle->nCh = input_param->nCh;
    DRV_CAM_AWB_SetDebugParam(awbhandle);
    bAwbEnable = awbhandle->AwbInputParameter->tAWBDebug->AWB_DEBUG_AWB_ENABLE;

    awbhandle->u4SyncFrameCnt = awbhandle->AwbInputParameter->nFrameCount;
    if (awbhandle->bDoInitFrameCnt == E_MS_TRUE)
    {
        awbhandle->u4InitFrameCnt = awbhandle->AwbInputParameter->nFrameCount;
        awbhandle->bDoInitFrameCnt = E_MS_FALSE;
    }
    else if ((awbhandle->AwbInputParameter->nFrameCount - awbhandle->u4InitFrameCnt) % AWB_MAX(awbhandle->uRunPeriod, 1))
    {
        return 0;
    }
    awbhandle->u4LvValue = clamp((awbhandle->AwbInputParameter->nBV * 10 + 8192) / 16384 + 50, 0, 200);
    DRV_CAM_AWB_SetBlockValidSize(awbhandle);
    DRV_CAM_AWB_StatisSmooth(awbhandle);

    switch (awbhandle->AwbParam.Awb.eAwbState)
    {
        case E_AWB_SM_CAL:
            if (bAwbEnable == E_MS_TRUE)
            {
                DRV_CAM_AWB_UpdateStatisFilterThd(awbhandle);
                if (awbhandle->strFDAWB.strParam.bEnable == E_MS_TRUE)
                {
                    DRV_CAM_AWB_FDAWBGetFaceAvg(awbhandle);
                }
                else
                {
                    awbhandle->strFDAWB.strInfo.bEffective = E_MS_FALSE;
                }
                DRV_CAM_AWB_CheckExcludeEffective(awbhandle);
                DRV_CAM_AWB_GetStatisticsExt(awbhandle);
                DRV_CAM_AWB_CheckSpecialCaseRatio(awbhandle);
                DRV_CAM_AWB_Process(awbhandle);
            }
            break;
        case E_AWB_SM_MANUAL:
            DRV_CAM_AWB_GetStatisticsExt(awbhandle);
            DRV_CAM_AWB_ManualGain(awbhandle);
            break;
        case E_AWB_SM_CTMANUAL:
            DRV_CAM_AWB_GetStatisticsExt(awbhandle);
            DRV_CAM_AWB_CTManualGain(awbhandle);
            break;
        case E_AWB_SM_RESUME:
            awbhandle->AwbParam.Awb.eAwbState = E_AWB_SM_CAL;
            break;
        default:
            break;
    }

    awbhandle->s4PreCurYx10 = awbhandle->AwbInputParameter->CurYx10;
    DRV_CAM_AWB_ShowApiParameters(awbhandle);
    return 0;
}

void DRV_CAM_AWB_InitGain(cam_awb_handle_t *handle)
{
    MS_U32 r_gain;
    MS_U32 g_gain;
    MS_U32 b_gain;
    MS_S32 i;

    handle->sMultiLS.uRefWPInd = 3;
    r_gain = handle->sInitGain.u4Rgain;
    g_gain = handle->sInitGain.u4Grgain;
    b_gain = handle->sInitGain.u4Bgain;
    if (handle->sInitGain.u4Rgain == 1024 && handle->sInitGain.u4Grgain == 1024 && handle->sInitGain.u4Gbgain == 1024 && handle->sInitGain.u4Bgain == 1024)
    {
        r_gain = handle->AwbParam.stAwbCtCurve[4].u2Rgain;
        b_gain = handle->AwbParam.stAwbCtCurve[4].u2Bgain;
    }

    handle->sCurGain.u4Grgain = g_gain;
    handle->sCurGain.u4Gbgain = g_gain;
    handle->sApplyGain.u4Grgain = g_gain;
    handle->sApplyGain.u4Gbgain = g_gain;
    handle->sCurGain.u4Rgain = r_gain;
    handle->sCurGain.u4Bgain = b_gain;
    handle->sApplyGain.u4Rgain = r_gain;
    handle->sApplyGain.u4Bgain = b_gain;

    for (i = 0; i < 10; i++)
    {
        handle->sLightGain[i].u4Rgain = r_gain;
        handle->sLightGain[i].u4Bgain = b_gain;
    }
    for (i = 0; i < 8; i++)
    {
        handle->sPreGain[i].u4Rgain = r_gain;
        handle->sPreGain[i].u4Bgain = b_gain;
        handle->sPreGain[i].u4Confidence = 0;
        handle->sPreGain[i].u4FrameCnt = 0;
    }
    DRV_CAM_AWB_CheckGain(handle);
    DRV_CAM_AWB_ApplyGain(handle);
}

void DRV_CAM_AWB_InitFuncPtr(cam_awb_handle_t *handle)
{
    handle->pAWB_SetApiState = _DRV_CAM_AWB_SetApiState;
    handle->pAWB_GetApiState = _DRV_CAM_AWB_GetApiState;
    handle->pAWB_SetApiMode = _DRV_CAM_AWB_SetApiMode;
    handle->pAWB_GetApiMode = _DRV_CAM_AWB_GetApiMode;
    handle->pAWB_SetMwbAttr = _DRV_CAM_AWB_SetMwbAttr;
    handle->pAWB_GetMwbAttr = _DRV_CAM_AWB_GetMwbAttr;
    handle->pAWB_SetConvergeSpeed = _DRV_CAM_AWB_SetConvergeSpeed;
    handle->pAWB_GetConvergeSpeed = _DRV_CAM_AWB_GetConvergeSpeed;
    handle->pAWB_SetConvergeThd = _DRV_CAM_AWB_SetConvergeThd;
    handle->pAWB_GetConvergeThd = _DRV_CAM_AWB_GetConvergeThd;
    handle->pAWB_SetAwbAlgMode = _DRV_CAM_AWB_SetAwbAlgMode;
    handle->pAWB_GetAwbAlgMode = _DRV_CAM_AWB_GetAwbAlgMode;
    handle->pAWB_SetAwbAdvMode = _DRV_CAM_AWB_SetAwbAdvMode;
    handle->pAWB_GetAwbAdvMode = _DRV_CAM_AWB_GetAwbAdvMode;
    handle->pAWB_SetGainStrength = _DRV_CAM_AWB_SetGainStrength;
    handle->pAWB_GetGainStrength = _DRV_CAM_AWB_GetGainStrength;
    handle->pAWB_SetCtLimit = _DRV_CAM_AWB_SetCtLimit;
    handle->pAWB_GetCtLimit = _DRV_CAM_AWB_GetCtLimit;
    handle->pAWB_SetLvColorTempWeight = _DRV_CAM_AWB_SetLvColorTempWeight;
    handle->pAWB_GetLvColorTempWeight = _DRV_CAM_AWB_GetLvColorTempWeight;
    handle->pAWB_SetPreferRRatio = _DRV_CAM_AWB_SetPreferRRatio;
    handle->pAWB_GetPreferRRatio = _DRV_CAM_AWB_GetPreferRRatio;
    handle->pAWB_SetPreferBRatio = _DRV_CAM_AWB_SetPreferBRatio;
    handle->pAWB_GetPreferBRatio = _DRV_CAM_AWB_GetPreferBRatio;
    handle->pAWB_SetWpWeight = _DRV_CAM_AWB_SetWpWeight;
    handle->pAWB_GetWpWeight = _DRV_CAM_AWB_GetWpWeight;
    handle->pAWB_SetWeightWin = _DRV_CAM_AWB_SetWeightWin;
    handle->pAWB_GetWeightWin = _DRV_CAM_AWB_GetWeightWin;
    handle->pAWB_SetUserExtraArea = _DRV_CAM_AWB_SetUserExtraArea;
    handle->pAWB_GetUserExtraArea = _DRV_CAM_AWB_GetUserExtraArea;
    handle->pAWB_SetCTMwb = _DRV_CAM_AWB_SetCTMwb;
    handle->pAWB_GetCTMwb = _DRV_CAM_AWB_GetCTMwb;
    handle->pAWB_SetDayNightDetectionParam = _DRV_CAM_AWB_SetDayNightDetectionParam;
    handle->pAWB_GetDayNightDetectionParam = _DRV_CAM_AWB_GetDayNightDetectionParam;
    handle->pAWB_SetGoldenLightArea = _DRV_CAM_AWB_SetGoldenLightArea;
    handle->pAWB_GetGoldenLightArea = _DRV_CAM_AWB_GetGoldenLightArea;
    handle->pAWB_GetCurLightArea = _DRV_CAM_AWB_GetCurLightArea;
    handle->pAWB_SetStabilizer = _DRV_CAM_AWB_SetStabilizer;
    handle->pAWB_GetStabilizer = _DRV_CAM_AWB_GetStabilizer;
    handle->pAWB_GetStatisLong = _DRV_CAM_AWB_GetStatisLong;
    handle->pAWB_GetStatisShort = _DRV_CAM_AWB_GetStatisShort;
    handle->pAWB_SetSpecialCase = _DRV_CAM_AWB_SetSpecialCase;
    handle->pAWB_GetSpecialCase = _DRV_CAM_AWB_GetSpecialCase;
    handle->pAWB_GetSpecialCaseInfo = _DRV_CAM_AWB_GetSpecialCaseInfo;
    handle->pAWB_SetStatisFilter = _DRV_CAM_AWB_SetStatisFilter;
    handle->pAWB_GetStatisFilter = _DRV_CAM_AWB_GetStatisFilter;
    handle->pAWB_SetStatisNr = _DRV_CAM_AWB_SetStatisNr;
    handle->pAWB_GetStatisNr = _DRV_CAM_AWB_GetStatisNr;
    handle->pAWB_SetAIAwbStatis = _DRV_CAM_AWB_SetAIAwbStatis;
    handle->pAWB_SetAIAwbAdj = _DRV_CAM_AWB_SetAIAwbAdj;
    handle->pAWB_GetAIAwbAdj = _DRV_CAM_AWB_GetAIAwbAdj;
    handle->pAWB_GetAIAwbInfo = _DRV_CAM_AWB_GetAIAwbInfo;
    handle->pAWB_SetFaceDetectInfo = _DRV_CAM_AWB_SetFaceDetectInfo;
    handle->pAWB_GetFDAWBParam = _DRV_CAM_AWB_GetFDAWBParam;
    handle->pAWB_SetFDAWBParam = _DRV_CAM_AWB_SetFDAWBParam;
    handle->pAWB_GetFDAWBInfo = _DRV_CAM_AWB_GetFDAWBInfo;
    handle->pAWB_SetFWST_Strategy = _DRV_CAM_AWB_SetFWSTStrategy;
    handle->pAWB_GetFWST_Strategy = _DRV_CAM_AWB_GetFWSTStrategy;
    handle->pAWB_SetRunPeriod = _DRV_CAM_AWB_SetRunPeriod;
    handle->pAWB_GetRunPeriod = _DRV_CAM_AWB_GetRunPeriod;
    handle->pAWB_SetStatisSelect = _DRV_CAM_AWB_SetStatisSelect;
    handle->pAWB_GetStatisSelect = _DRV_CAM_AWB_GetStatisSelect;
    handle->pAWB_GetStatisInfo = _DRV_CAM_AWB_GetStatisInfo;
    handle->pAWB_SetUserProIncludeParam = _DRV_CAM_AWB_SetUserProIncludeParam;
    handle->pAWB_GetUserProIncludeParam = _DRV_CAM_AWB_GetUserProIncludeParam;
    handle->pAWB_SetUserProExcludeParam = _DRV_CAM_AWB_SetUserProExcludeParam;
    handle->pAWB_GetUserProExcludeParam = _DRV_CAM_AWB_GetUserProExcludeParam;
    handle->pAWB_SetUserProArea = _DRV_CAM_AWB_SetUserProArea;
    handle->pAWB_GetProAttrInfo = _DRV_CAM_AWB_GetProAttrInfo;
    handle->pAWB_ApplyUnitCalibration = _DRV_CAM_AWB_ApplyUnitCalibration;
    handle->pAWB_GetCTStatistics = _DRV_CAM_AWB_GetCTStatistics;
    handle->pAWB_GetVersionInfo = _DRV_CAM_AWB_GetVersionInfo;
}

MS_U32 DRV_CAM_AWB_InitParameters(cam_awb_handle_t *handle)
{
    MS_S32 i;
    MS_S32 j;
    MS_U32 UnitCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U32 CcmForLow[9] = {512, 384, 128, 0, 1024, 0, 52, 102, 870};
    MS_U32 CcmForHigh[9] = {870, 102, 52, 0, 1024, 0, 128, 384, 512};

    handle->strAwbVerInfo.u4ReleaseDate = 20251205;
    handle->strAwbVerInfo.u4ReportID = 0;
    handle->strAwbVerInfo.uMajor = 1;
    handle->strAwbVerInfo.uMinor = 1;
    handle->strAwbVerInfo.uTestVer = 0;
    handle->strAwbVerInfo.uReserve = 0;

    if (handle->isp_dbg_buf_handle != NULL)
    {
        DRV_CAM_AWB_GetParamFromCfg(handle);
    }
    else
    {
        CamOsPrintf("[Warning] AWB Init Parameter - load cfg handle is Null pointer.\r\n");
        handle->pLightArea = handle->AwbParam.stAwbLightArea;
    }

    handle->AwbParam.Awb.eApiState = E_AWB_API_STATE_NORMAL;
    handle->AwbParam.Awb.eApiMode = E_AWB_API_MODE_AUTO;
    handle->AwbParam.Awb.eAwbState = E_AWB_SM_CAL;
    handle->AwbParam.Awb.eAdvType = E_AWB_ADV_DEFAULT;
    handle->AwbParam.Awb.eAlgType = E_AWB_ALG_NORMAL;
    handle->AwbParam.Awb.uRGStrength = 128;
    handle->AwbParam.Awb.uBGStrength = 128;
    handle->AwbParam.Awb.stCTLimit.u2MaxRgain = 8191;
    handle->AwbParam.Awb.stCTLimit.u2MinRgain = 256;
    handle->AwbParam.Awb.stCTLimit.u2MaxBgain = 8191;
    handle->AwbParam.Awb.stCTLimit.u2MinBgain = 256;
    memcpy(handle->AwbParam.Awb.u2WpWeight, g_awbWpWeight, sizeof(g_awbWpWeight));
    memcpy(handle->AwbParam.Awb.u4WeightWin, g_awbWeightWin, sizeof(g_awbWeightWin));

    handle->AwbParam.Mwb.u2Rgain = 1024;
    handle->AwbParam.Mwb.u2Grgain = 1024;
    handle->AwbParam.Mwb.u2Gbgain = 1024;
    handle->AwbParam.Mwb.u2Bgain = 1024;
    handle->AwbParam.CtMwb.u4CT = 5000;

    handle->AwbParam.Adv.bEnable = E_MS_FALSE;
    for (i = 0; i < 4; i++)
    {
        handle->AwbParam.Adv.stUserArea[i].u2WhiteRgain = 1024;
        handle->AwbParam.Adv.stUserArea[i].u2WhiteBgain = 1024;
        handle->AwbParam.Adv.stUserArea[i].uAreaSize = 1;
        handle->AwbParam.Adv.stUserArea[i].bExclude = E_MS_TRUE;
    }
    memcpy(handle->AwbParam.stAwbLightUserArea, g_awbLightUserArea, sizeof(g_awbLightUserArea));
    memcpy(handle->AwbParam.stAwbLightUserParam, g_awbLightUserParam, sizeof(g_awbLightUserParam));

    handle->sCaliData.bEnable = E_MS_FALSE;
    handle->sCaliData.u2CaliLightNum = 0;
    handle->sCaliData.sCaliGain[0].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[0].u4Bgain = 1024;
    handle->sCaliData.sCaliGain[1].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[1].u4Bgain = 1024;
    handle->sCaliData.sCaliGain[2].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[2].u4Bgain = 1024;
    handle->sCaliData.sCaliGain[3].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[3].u4Bgain = 1024;

    handle->sMultiLS.sParam.bEnable = E_MS_FALSE;
    handle->sMultiLS.sParam.uSensitive = 5;
    handle->sMultiLS.sParam.uCaliStrength = 100;
    handle->sMultiLS.sInfo.bMultiLSDetected = E_MS_FALSE;
    handle->sMultiLS.sInfo.bApiCcmUpdate = E_MS_FALSE;
    handle->sMultiLS.sInfo.Rratio_Target = 0;
    handle->sMultiLS.sInfo.Bratio_Target = 0;
    handle->sMultiLS.sInfo.Rratio_Current = 0;
    handle->sMultiLS.sInfo.Bratio_Current = 0;
    handle->sMultiLS.sInfo.Rratio_Previous = 0;
    handle->sMultiLS.sInfo.Bratio_Previous = 0;
    for (i = 0; i < 9; i++)
    {
        handle->sMultiLS.sParam.u2CcmForHigh[i] = CcmForHigh[i];
        handle->sMultiLS.sParam.u2CcmForLow[i] = CcmForLow[i];
        handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCcm[i];
    }
    handle->sMultiLS.uRefWPStableCount = 0;
    memset(handle->sMultiLS.u4ChkWpWeight, 0, sizeof(handle->sMultiLS.u4ChkWpWeight));
    memcpy(handle->sMultiLS.u2AwbDynamicCTWeight, g_awbDynamicCTWeight, sizeof(g_awbDynamicCTWeight));
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = E_MS_FALSE;

    handle->sDNDetection.strParam.bEnable = E_MS_FALSE;
    handle->sDNDetection.strParam.s4D2N_BvThd = -30000;
    handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd = 600;
    handle->sDNDetection.strInfo.bNight2Day = E_MS_FALSE;
    handle->sDNDetection.strInfo.u4N2D_VsbLtScore = 0;

    handle->sFWST.strParam.eAlgType = E_AWB_FWST_KEEP;
    handle->sFWST.strParam.u4CntThd = 200;
    handle->sFWST.strParam.u4SmoothWidth = 400;
    handle->sFWST.strParam.u4PreferCT = 5000;
    handle->sFWST.strInfo.u4EffectCount = 0;
    handle->sStatisSelect.strParam.eMode = E_AWB_STATIS_LONG;
    handle->uRunPeriod = 3;
    memset(&handle->strFDAWB, 0, sizeof(handle->strFDAWB));
    handle->strFDAWB.strParam.u16UnStbCntThd = 10;
    memset(&handle->sAIAwb, 0, sizeof(handle->sAIAwb));
    handle->sStabilizer.strParam.bEnable = E_MS_FALSE;
    handle->sStabilizer.strParam.u2GlbGainThd = 64;
    handle->sStabilizer.strParam.u2CountThd = 2;
    handle->sStabilizer.strParam.u2ForceTriGainThd = 150;
    handle->sStabilizer.strInfo.CurGW.u4Rgain = 0;
    handle->sStabilizer.strInfo.CurGW.u4Bgain = 0;
    handle->sStabilizer.strInfo.RefGW.u4Rgain = 8191;
    handle->sStabilizer.strInfo.RefGW.u4Bgain = 8191;

    handle->sSpecial.strParam.u4CaseNum = 0;
    memset(handle->sSpecial.strParam.strCase, 0, sizeof(handle->sSpecial.strParam.strCase));
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 10; j++)
        {
            handle->sSpecial.strParam.strCase[i].u2Weight[j] = 100;
            handle->sSpecial.strInfo.u2CaseWeight[i][j] = 100;
        }
        handle->sSpecial.strParam.strCase[i].u4PreferCT = 5000;
        handle->sSpecial.strParam.strCase[i].u2PreferRgain = 1024;
        handle->sSpecial.strParam.strCase[i].u2PreferBgain = 1024;
        handle->sSpecial.strInfo.u2SpecialRgain[i] = 1024;
        handle->sSpecial.strInfo.u2SpecialBgain[i] = 1024;
        handle->sSpecial.u4HistCaseRatio[i] = 0;
    }

    handle->sStatisFilter.strParam.u4NodeNum = 1;
    for (i = 0; i < 4; i++)
    {
        handle->sStatisFilter.strParam.s4LutX_BV[i] = 0;
        handle->sStatisFilter.strParam.s4LutY_HighThd[i] = 224;
        handle->sStatisFilter.strParam.s4LutY_LowThd[i] = 4;
    }

    handle->sStatisNr.strParam.u4NodeNum = 1;
    for (i = 0; i < 4; i++)
    {
        handle->sStatisNr.strParam.s4LutX_BV[i] = 0;
        handle->sStatisNr.strParam.s4LutY_SfLvl[i] = 0;
        handle->sStatisNr.strParam.s4LutY_TfLvl[i] = 0;
    }
    handle->sStatisNr.uXStep = 2;
    handle->sStatisNr.uYStep = 2;
    handle->sStatisNr.uCurSfLvl = 0;
    handle->sStatisNr.uCurTfLvl = 0;

    handle->AwbParam.Exclude.stBvWeightTbl.u2NumOfPoints = 1;
    for (i = 0; i < 16; i++)
    {
        handle->AwbParam.Exclude.stBvWeightTbl.i4X[i] = -5 * 16384;
        handle->AwbParam.Exclude.stBvWeightTbl.i4Y[i] = 255;
    }
    for (i = 0; i < 8; i++)
    {
        handle->AwbParam.Exclude.stFilter[i].s4BvThdLow = -5 * 16384;
        handle->AwbParam.Exclude.stFilter[i].s4BvThdHigh = 15 * 16384;
        handle->AwbParam.Exclude.stFilter[i].u2CountThd = 1;
        handle->AwbParam.Exclude.stFilter[i].u2Count = 0;
        handle->AwbParam.Exclude.stFilter[i].bEffective = 0;
        handle->AwbParam.Exclude.stAreaParam[i].uCenterX = 128;
        handle->AwbParam.Exclude.stAreaParam[i].uCenterY = 128;
        handle->AwbParam.Exclude.stAreaParam[i].uHalfWidth = 1;
        handle->AwbParam.Exclude.stAreaParam[i].uHalfHeight = 1;
        handle->AwbParam.Include.stAreaParam[i].uCenterX = 128;
        handle->AwbParam.Include.stAreaParam[i].uCenterY = 128;
        handle->AwbParam.Include.stAreaParam[i].uHalfWidth = 1;
        handle->AwbParam.Include.stAreaParam[i].uHalfHeight = 1;
        handle->AwbParam.Include.stBvWeightTbl[i].u2NumOfPoints = 1;
        for (j = 0; j < 16; j++)
        {
            handle->AwbParam.Include.stBvWeightTbl[i].i4X[j] = -5 * 16384;
            handle->AwbParam.Include.stBvWeightTbl[i].i4Y[j] = 255;
        }
    }

    handle->AwbParam.uDbgLevel = 0;
    handle->bDoInitFrameCnt = E_MS_TRUE;
    handle->AwbParam.uDoFastAWBThr = 1;
    handle->AwbParam.u2SubSampleX = 2;
    handle->AwbParam.u2SubSampleY = 1;
    handle->u4LvValue = 100;
    handle->bForceUpdate = E_MS_TRUE;
    handle->IsStable = 0;
    handle->IsFirstStable = 0;
    handle->bAwbInitSatis = E_MS_TRUE;
    handle->s4PreCurYx10 = 2550;
    handle->uGainStableCount = 0;
    handle->bIsStatisEnough = E_MS_TRUE;
    handle->uEffectBlkNumX = 128;
    handle->uEffectBlkNumY = 90;
    handle->u2ColorTemp = handle->AwbParam.stAwbCtCurve[4].u2ColorTemp;
    handle->u2PreColorTemp = handle->u2ColorTemp;
    DRV_CAM_AWB_InitGain(handle);
    return 0;
}

AwbHandle AwbInit(ISP_CFG_BUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput)
{
    cam_awb_handle_t *awb_handle;

    awb_handle = (cam_awb_handle_t *)CamOsMemCalloc(1, sizeof(cam_awb_handle_t));
    if (awb_handle == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        return NULL;
    }
    awb_handle->AwbInputParameter = pInput;
    awb_handle->AwbOutputParameter = pOutput;
    awb_handle->isp_dbg_buf_handle = CfgHandle;
    awb_handle->sInitGain.u4Rgain = pInput->InitRgain;
    awb_handle->sInitGain.u4Grgain = pInput->InitGgain;
    awb_handle->sInitGain.u4Gbgain = pInput->InitGgain;
    awb_handle->sInitGain.u4Bgain = pInput->InitBgain;
    DRV_CAM_AWB_InitFuncPtr(awb_handle);
    DRV_CAM_AWB_InitParameters(awb_handle);
    return (AwbHandle)awb_handle;
}

MS_S32 AwbRelease(AwbHandle Handle)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)Handle;

    if (awb_handle != NULL)
        CamOsMemRelease(awb_handle);
    return 0;
}

void DRV_CAM_AWB_ShowDebugLog(cam_awb_handle_t *handle)
{
    MS_U8 i;

    if (handle->AwbParam.uDbgLevel == 1)
    {
        CamOsPrintf("[AWB_%04u] Dev = %d, Ch = %d, ALG = %02d, CurrRg = %05hu, CurrBg = %05hu, ApplyRg = %05hu, ApplyBg = %05hu, TRg = %05hu, TBg = %hu,05 1st = %02d, 2nd = %02d, 3rd = %02d, LV = %u, Stable = %01d, CT = %05hu, WP = %02d",
                    handle->u4SyncFrameCnt, handle->AwbInputParameter->nDev, handle->AwbInputParameter->nCh, handle->AwbParam.Awb.eAlgType, handle->sCurGain.u4Rgain, handle->sCurGain.u4Bgain,
                    handle->sApplyGain.u4Rgain, handle->sApplyGain.u4Bgain, handle->sLightGain[9].u4Rgain, handle->sLightGain[9].u4Bgain,
                    handle->uLightFirst, handle->uLightSecond, handle->uLightThird, handle->u4LvValue, handle->IsStable,
                    handle->u2ColorTemp, handle->sMultiLS.uRefWPInd);
        for (i = 0; i < 10; i++)
            CamOsPrintf("LT[%02d] : Counts / RegionCount / Weight = %05u / %05u / %05u,", i, handle->sLightCount[i].u4Count, handle->sLightCount[i].u4RegionCount, handle->sLightCount[i].u4Weight);
        for (i = 0; i < 10; i++)
            CamOsPrintf("WpWt[%02d] : WpWeight / ChkWpWeight = %03d / %03u,", i, handle->AwbParam.Awb.u2WpWeight[i], handle->sMultiLS.u4ChkWpWeight[i]);
        for (i = 0; i < 10; i++)
            CamOsPrintf("DynWt[%02d] : Current / Target = %03d / %03d,", i, handle->sMultiLS.u2AwbDynamicCTWeight[0][i], handle->sMultiLS.u2AwbDynamicCTWeight[1][i]);
        CamOsPrintf("EffectTotal : %05u, Speed : %03hu,", handle->u4EffectTotalCount, handle->AwbParam.Awb.uSpeed);
        CamOsPrintf("Conv : %03hu, ConvOut : %03hu, ", handle->AwbParam.Awb.uConvInThd, handle->AwbParam.Awb.uConvOutThd);
    }
    else if (handle->AwbParam.uDbgLevel == 2)
    {
        CamOsPrintf("====GOLEDN LIGHT AREA====\n");
        for (i = 0; i < 10; i++)
            CamOsPrintf("Golden[%02d] : %03d, %03d, %03d, %03d\n", i, handle->AwbParam.stAwbLightArea[i].P0_X, handle->AwbParam.stAwbLightArea[i].P0_Y, handle->AwbParam.stAwbLightArea[i].P2_X, handle->AwbParam.stAwbLightArea[i].P2_Y);
        CamOsPrintf("====APPLY CALIDATA LIGHT AREA====\n");
        for (i = 0; i < 10; i++)
            CamOsPrintf("Cali[%02d] : %03d, %03d, %03d, %03d\n", i, handle->AwbParam.stAwbCaliLightArea[i].P0_X, handle->AwbParam.stAwbCaliLightArea[i].P0_Y, handle->AwbParam.stAwbCaliLightArea[i].P2_X, handle->AwbParam.stAwbCaliLightArea[i].P2_Y);
        CamOsPrintf("====CURRENT USE LIGHT AREA====\n");
        for (i = 0; i < 10; i++)
            CamOsPrintf("Current[%02d] : %03d, %03d, %03d, %03d\n", i, handle->pLightArea[i].P0_X, handle->pLightArea[i].P0_Y, handle->pLightArea[i].P2_X, handle->pLightArea[i].P2_Y);
    }
}

void DRV_CAM_AWB_ShowApiParameters(cam_awb_handle_t *handle)
{
    MS_S32 i;
    MS_S32 j;

    if (handle->AwbParam.uDbgLevel == 1)
    {
        CamOsPrintf("[AWB_Manual]: u2Rgain=%hu,u2Grgain=%hu,u2Gbgain=%hu,u2Bgain=%hu\n", handle->AwbParam.Mwb.u2Rgain, handle->AwbParam.Mwb.u2Grgain, handle->AwbParam.Mwb.u2Gbgain, handle->AwbParam.Mwb.u2Bgain);
        CamOsPrintf("[AWB_Limit]: MaxRg=%hu,MinRg=%hu,MaxBg=%hu,MinBg=%hu\n", handle->AwbParam.Awb.stCTLimit.u2MaxRgain, handle->AwbParam.Awb.stCTLimit.u2MinRgain, handle->AwbParam.Awb.stCTLimit.u2MaxBgain, handle->AwbParam.Awb.stCTLimit.u2MinBgain);
        CamOsPrintf("[AWB_User]: CnvgInThd=%hu, CnvgOutThd=%hu, ALG=%d, UserEN=%d\n", handle->AwbParam.Awb.uConvInThd, handle->AwbParam.Awb.uConvOutThd, handle->AwbParam.Awb.eAlgType, handle->AwbParam.Adv.bEnable);
        for (i = 0; i < 4; i++)
            CamOsPrintf("[AWB_Aera%u]: RG=%hu,BG=%hu,Size=%d,Exd=%d\n", i, handle->AwbParam.Adv.stUserArea[i].u2WhiteRgain, handle->AwbParam.Adv.stUserArea[i].u2WhiteBgain, handle->AwbParam.Adv.stUserArea[i].uAreaSize, handle->AwbParam.Adv.stUserArea[i].bExclude);
        CamOsPrintf("[AWB_LvWeight]:\n");
        for (i = 0; i < 10; i++)
        {
            for (j = 0; j < 18; j++)
                CamOsPrintf("%hu,", handle->AwbParam.Awb.u2LvWeight[i][j]);
            CamOsPrintf("\n");
        }
    }
}

void DRV_CAM_AWB_GetDebugLevel(cam_awb_handle_t *handle)
{
    handle->AwbParam.uDbgLevel = handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
}

