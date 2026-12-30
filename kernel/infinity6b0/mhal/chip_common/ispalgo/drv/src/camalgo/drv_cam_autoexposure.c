#include "../../../hal/infinity6b0/inc/common/dbg_id.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../inc/camalgo/iq_utility.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../inc/camalgo/drv_cam_autoexposure.h"
#include "cam_os_wrapper.h"
#include "../../common/ispalgo_types.h"

int compare(const void *a, const void *b);
MS_U64 InterpU64(MS_U64 X1, MS_U64 X2, MS_U64 Y1, MS_U64 Y2, MS_U64 XX);

unsigned int myPow(unsigned int x, unsigned int p);
unsigned int mylog2(unsigned int n);
unsigned int LumxBASE2Log(unsigned int LumxBASE);
short unsigned int AVXBASE2FNX10(unsigned int AVxBASE);
unsigned int USEC2TVXBASE(unsigned int Usec);
unsigned int TV2USEC(unsigned int TVxBASE);
unsigned int GAIN2SVXBASE(unsigned int Gain);
unsigned int ISO2SVXBASE(unsigned int ISO);
unsigned int SV2GAIN(unsigned int SVxBASE);
int DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);
static int pAE_CalLumY(cam_ae_handle_t *handle);
int pAE_GetBV(cam_ae_handle_t *handle, AE_APEX_EXPO strExpo, unsigned int u4AvgYx10);
unsigned int pAE_GetLV(cam_ae_handle_t *handle, AE_APEX_EXPO expo);
int pAE_ProcessAE(cam_ae_handle_t *handle);
static unsigned int pAE_StrategyEX_GetToneY(cam_ae_handle_t *handle);
static unsigned int pAE_StrategyEX_GetCntPcntx10(cam_ae_handle_t *handle);
static unsigned int pAE_StrategyEX_GetGMBlendRatio(cam_ae_handle_t *handle);
static unsigned int pAE_StrategyEX_GetSceneTarget(cam_ae_handle_t *handle);
static unsigned int pAE_GetSceneTarget(cam_ae_handle_t *handle);
static int pAE_GetSceneDynamicRange(cam_ae_handle_t *handle);
static unsigned int pAE_GetToneBalanceTarget(cam_ae_handle_t *handle);
static unsigned int pAE_GetStrategyBTDT(cam_ae_handle_t *handle);
int pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec);
static unsigned int pAE_CalSortYByPcent(cam_ae_handle_t *handle, unsigned char idx, MS_CAM_BOOL bFromHigh, unsigned int u4Pcent);
static int pAE_CalPvExpo(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_APEX_EXPO *pNextExpo);
static int pAE_CalPvExpoShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pNextExpoShort);
int pAE_CalSmoothExpo(cam_ae_handle_t *handle);
int AE_CalRGBIRTargetwithSmooth(cam_ae_handle_t *handle);
int pAE_CalIntpApex(cam_ae_handle_t *handle, int i4BVxBASE, long long unsigned int u8TargetEnergy, AE_CAL_EXPO *pCalExpo, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
int pAE_CalIntpApexShort(cam_ae_handle_t *handle, int i4BVxBASE, long long unsigned int u8TargetEnergy, AE_CAL_EXPO *pCalExpoShort, AE_APEX_EXPO *pOutExpoShortApex, AE_EXPOVAL *pOutExpoShort);
int pAE_CalApexTblIdx(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpo);
int pAE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpoShort);
static int pAE_CalApexAuto2(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
static int pAE_CalApexAV2(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpo);
static int pAE_CalApexSV2(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpo);
int AE_CalApexSVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
static int pAE_CalApexTV(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpo);
int AE_CalApexTVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo);
int pAE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal);
static MS_CAM_BOOL pAE_FurtherLimitOnAperture(cam_ae_handle_t *handle);
static int pAE_FindClosestAV(cam_ae_handle_t *handle, int i4AV, unsigned char Mode, unsigned char Nth);
int pAE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *strExpoVal);
int AE_ConvertNextExpoToExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *strExpoVal);
static int pAE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *strExpoVal);
int AE_CalNewDGainWithIR(cam_ae_handle_t *handle, unsigned int dgain);
static unsigned char pAE_GetExpTblMaxIdx(cam_ae_handle_t *handle);
static unsigned char pAE_GetExpTblMaxIdxShort(cam_ae_handle_t *handle);
static MS_CAM_BOOL pAE_isConverged(cam_ae_handle_t *handle);
static MS_CAM_BOOL pAE_isReachBoundary(cam_ae_handle_t *handle);
static MS_CAM_BOOL pAE_isStable(cam_ae_handle_t *handle);
static int pAE_CheckLinearity(cam_ae_handle_t *handle, AE_APEX_EXPO strPreExpo, AE_APEX_EXPO strCurExpo, unsigned int u4PreYx10, unsigned int u4CurYx10);
static MS_CAM_BOOL pAE_CheckTimeBuffer(cam_ae_handle_t *handle);
int pAE_SetNthWin(cam_ae_handle_t *handle, int idx, AE_WIN win);
int pAE_SetEVComp(cam_ae_handle_t *handle, int i4EV, unsigned int u4Grad);
int pAE_GetEVComp(cam_ae_handle_t *handle, int *i4EV, unsigned int *u4Grad);
int pAE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode);
int pAE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode);
inline int pAE_SetManualExpo(cam_ae_handle_t *handle, short unsigned int u2FNx10, unsigned int u4SensorGain, unsigned int u4ISPGain, unsigned int u4US);
int pAE_GetManualExpo(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US);
inline int pAE_SetManualExpoShort(cam_ae_handle_t *handle, short unsigned int u2FNx10, unsigned int u4SensorGain, unsigned int u4ISPGain, unsigned int u4US);
int pAE_GetManualExpoShort(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US);
int pAE_Pause(cam_ae_handle_t *handle);
int pAE_Resume(cam_ae_handle_t *handle);
int pAE_GetSMState(cam_ae_handle_t *handle);
inline int pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
inline int pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
int pAE_SetConvergeThd(cam_ae_handle_t *handle, unsigned int Inthd, unsigned int Outthd);
int pAE_GetConvergeThd(cam_ae_handle_t *handle, unsigned int *Inthd, unsigned int *Outthd);
int pAE_SetConvergeSpeed(cam_ae_handle_t *handle, unsigned int *speed_X, unsigned int *speed_Y);
inline int pAE_GetConvergeSpeed(cam_ae_handle_t *handle, unsigned int *speed_X, unsigned int *speed_Y);
inline int pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, short unsigned int u2MinShutterUS, unsigned int u4MaxShutterUS);
int pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, short unsigned int *u2MinShutterUS, unsigned int *u4MaxShutterUS);
int pAE_SetMinMaxAperture(cam_ae_handle_t *handle, short unsigned int u2MinAperture, short unsigned int u2MaxAperture);
int pAE_GetMinMaxAperture(cam_ae_handle_t *handle, short unsigned int *u2MinAperture, short unsigned int *u2MaxAperture);
int pAE_SetMaxGains(cam_ae_handle_t *handle, unsigned int u4MaxISPGain, unsigned int u4MaxSensorGain);
int pAE_GetMaxGains(cam_ae_handle_t *handle, unsigned int *u4MaxISPGain, unsigned int *u4MaxSensorGain);
int pAE_SetMinGains(cam_ae_handle_t *handle, short unsigned int u2MinISPGain, short unsigned int u2MinSensorGain);
int pAE_GetMinGains(cam_ae_handle_t *handle, short unsigned int *u2MinISPGain, short unsigned int *u2MinSensorGain);
int pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl);
int pAE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl);
int pAE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl);
int pAE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl);
inline int pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght);
int pAE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght);
int pAE_SetAEWinWgtTbl(cam_ae_handle_t *handle, unsigned char *pAverageWghtTbl, unsigned char *pCenterWghtTbl, unsigned char *pSpotWghtTbl);
inline int pAE_GetAEWinWgtTbl(cam_ae_handle_t *handle, unsigned char *pAverageWghtTbl, unsigned char *pCenterWghtTbl, unsigned char *pSpotWghtTbl);
inline int pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs);
int pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs);
inline int pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode);
int pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode);
int pAE_SetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
int pAE_GetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
inline int pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
inline int pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
int pAE_SetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
int pAE_GetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
int pAE_SetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
inline int pAE_GetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
int pAE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
int pAE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
unsigned int pAE_GetLumY(cam_ae_handle_t *handle);
unsigned int pAE_GetAvgY(cam_ae_handle_t *handle);
inline unsigned int pAE_GetHist(cam_ae_handle_t *handle, unsigned int *pHist128);
unsigned int pAE_GetCurLV(cam_ae_handle_t *handle);
int pAE_GetCurBV(cam_ae_handle_t *handle);
int pAE_GetCurExpo(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US);
int pAE_GetCurShortExpo(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US);
int pAE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
int pAE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
int AE_FlickerFrequencyDetect(cam_ae_handle_t *handle);
int AE_FlickerFrequencyDetect_RunTimeMode(cam_ae_handle_t *handle);
void AE_InitFuncPtr(cam_ae_handle_t *handle);
void AE_InitParameters(cam_ae_handle_t *handle);
void AE_InitBV(cam_ae_handle_t *handle);
int AE_GetParamFromCfg(cam_ae_handle_t *handle);
int AE_Plain2Apex(AE_EV_CONVERSION *pConv);
int AE_Apex2Plain(AE_EV_CONV *pConv);
int AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pCusTbl);
AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);
int AeRelease(AeHandle Handle);
int AE_MotionDetection(cam_ae_handle_t *handle);
int AE_ProcessAPI(cam_ae_handle_t *handle);
unsigned int AE_FindHistInfo(cam_ae_handle_t *handle);
int AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);

static const int Log2LumxBASE[2561] = {
    0, 0, 0x4000, 0x6570, 0x8000, 0x949A, 0xA570, 0xB3AC, 0xC000, 0xCAE0, 0xD49A, 0xDD67, 0xE570, 0xECD4, 0xF3AC,
    0xFA0A, 0x10000, 0x10599, 0x10AE0, 0x10FDE, 0x1149A, 0x1191C, 0x11D67, 0x12182, 0x12570, 0x12935, 0x12CD4,
    0x13050, 0x133AC, 0x136E9, 0x13A0A, 0x13D12, 0x14000, 0x142D7, 0x14599, 0x14846, 0x14AE0, 0x14D68, 0x14FDE,
    0x15244, 0x1549A, 0x156E2, 0x1591C, 0x15B48, 0x15D67, 0x15F7B, 0x16182, 0x1637E, 0x16570, 0x16757, 0x16935,
    0x16B09, 0x16CD4, 0x16E96, 0x17050, 0x17202, 0x173AC, 0x1754E, 0x176E9, 0x1787D, 0x17A0A, 0x17B91, 0x17D12,
    0x17E8C, 0x18000, 0x1816E, 0x182D7, 0x1843B, 0x18599, 0x186F2, 0x18846, 0x18995, 0x18AE0, 0x18C26, 0x18D68,
    0x18EA5, 0x18FDE, 0x19113, 0x19244, 0x19371, 0x1949A, 0x195C0, 0x196E2, 0x19801, 0x1991C, 0x19A33, 0x19B48,
    0x19C59, 0x19D67, 0x19E72, 0x19F7B, 0x1A080, 0x1A182, 0x1A282, 0x1A37E, 0x1A479, 0x1A570, 0x1A665, 0x1A757,
    0x1A847, 0x1A935, 0x1AA20, 0x1AB09, 0x1ABF0, 0x1ACD4, 0x1ADB6, 0x1AE96, 0x1AF74, 0x1B050, 0x1B12A, 0x1B202,
    0x1B2D8, 0x1B3AC, 0x1B47E, 0x1B54E, 0x1B61D, 0x1B6E9, 0x1B7B4, 0x1B87D, 0x1B945, 0x1BA0A, 0x1BACF, 0x1BB91,
    0x1BC52, 0x1BD12, 0x1BDCF, 0x1BE8C, 0x1BF47, 0x1C000, 0x1C0B8, 0x1C16E, 0x1C224, 0x1C2D7, 0x1C38A, 0x1C43B,
    0x1C4EB, 0x1C599, 0x1C646, 0x1C6F2, 0x1C79D, 0x1C846, 0x1C8EE, 0x1C995, 0x1CA3B, 0x1CAE0, 0x1CB84, 0x1CC26,
    0x1CCC7, 0x1CD68, 0x1CE07, 0x1CEA5, 0x1CF42, 0x1CFDE, 0x1D079, 0x1D113, 0x1D1AC, 0x1D244, 0x1D2DB, 0x1D371,
    0x1D406, 0x1D49A, 0x1D52E, 0x1D5C0, 0x1D652, 0x1D6E2, 0x1D772, 0x1D801, 0x1D88F, 0x1D91C, 0x1D9A8, 0x1DA33,
    0x1DABE, 0x1DB48, 0x1DBD1, 0x1DC59, 0x1DCE1, 0x1DD67, 0x1DDED, 0x1DE72, 0x1DEF7, 0x1DF7B, 0x1DFFD, 0x1E080,
    0x1E101, 0x1E182, 0x1E202, 0x1E282, 0x1E300, 0x1E37E, 0x1E3FC, 0x1E479, 0x1E4F5, 0x1E570, 0x1E5EB, 0x1E665,
    0x1E6DE, 0x1E757, 0x1E7D0, 0x1E847, 0x1E8BE, 0x1E935, 0x1E9AB, 0x1EA20, 0x1EA95, 0x1EB09, 0x1EB7D, 0x1EBF0,
    0x1EC62, 0x1ECD4, 0x1ED45, 0x1EDB6, 0x1EE26, 0x1EE96, 0x1EF05, 0x1EF74, 0x1EFE2, 0x1F050, 0x1F0BD, 0x1F12A,
    0x1F196, 0x1F202, 0x1F26D, 0x1F2D8, 0x1F342, 0x1F3AC, 0x1F415, 0x1F47E, 0x1F4E6, 0x1F54E, 0x1F5B6, 0x1F61D,
    0x1F683, 0x1F6E9, 0x1F74F, 0x1F7B4, 0x1F819, 0x1F87D, 0x1F8E1, 0x1F945, 0x1F9A8, 0x1FA0A, 0x1FA6D, 0x1FACF,
    0x1FB30, 0x1FB91, 0x1FBF2, 0x1FC52, 0x1FCB2, 0x1FD12, 0x1FD71, 0x1FDCF, 0x1FE2E, 0x1FE8C, 0x1FEE9, 0x1FF47,
    0x1FFA3, 0x20000, 0x2005C, 0x200B8, 0x20113, 0x2016E, 0x201C9, 0x20224, 0x2027E, 0x202D7, 0x20331, 0x2038A,
    0x203E2, 0x2043B, 0x20493, 0x204EB, 0x20542, 0x20599, 0x205F0, 0x20646, 0x2069C, 0x206F2, 0x20748, 0x2079D,
    0x207F2, 0x20846, 0x2089A, 0x208EE, 0x20942, 0x20995, 0x209E9, 0x20A3B, 0x20A8E, 0x20AE0, 0x20B32, 0x20B84,
    0x20BD5, 0x20C26, 0x20C77, 0x20CC7, 0x20D18, 0x20D68, 0x20DB7, 0x20E07, 0x20E56, 0x20EA5, 0x20EF4, 0x20F42,
    0x20F90, 0x20FDE, 0x2102C, 0x21079, 0x210C6, 0x21113, 0x21160, 0x211AC, 0x211F8, 0x21244, 0x21290, 0x212DB,
    0x21326, 0x21371, 0x213BC, 0x21406, 0x21450, 0x2149A, 0x214E4, 0x2152E, 0x21577, 0x215C0, 0x21609, 0x21652,
    0x2169A, 0x216E2, 0x2172A, 0x21772, 0x217B9, 0x21801, 0x21848, 0x2188F, 0x218D5, 0x2191C, 0x21962, 0x219A8,
    0x219EE, 0x21A33, 0x21A79, 0x21ABE, 0x21B03, 0x21B48, 0x21B8D, 0x21BD1, 0x21C15, 0x21C59, 0x21C9D, 0x21CE1,
    0x21D24, 0x21D67, 0x21DAA, 0x21DED, 0x21E30, 0x21E72, 0x21EB5, 0x21EF7, 0x21F39, 0x21F7B, 0x21FBC, 0x21FFD,
    0x2203F, 0x22080, 0x220C1, 0x22101, 0x22142, 0x22182, 0x221C2, 0x22202, 0x22242, 0x22282, 0x222C1, 0x22300,
    0x2233F, 0x2237E, 0x223BD, 0x223FC, 0x2243A, 0x22479, 0x224B7, 0x224F5, 0x22532, 0x22570, 0x225AE, 0x225EB,
    0x22628, 0x22665, 0x226A2, 0x226DE, 0x2271B, 0x22757, 0x22794, 0x227D0, 0x2280C, 0x22847, 0x22883, 0x228BE,
    0x228FA, 0x22935, 0x22970, 0x229AB, 0x229E6, 0x22A20, 0x22A5B, 0x22A95, 0x22ACF, 0x22B09, 0x22B43, 0x22B7D,
    0x22BB6, 0x22BF0, 0x22C29, 0x22C62, 0x22C9B, 0x22CD4, 0x22D0D, 0x22D45, 0x22D7E, 0x22DB6, 0x22DEE, 0x22E26,
    0x22E5E, 0x22E96, 0x22ECE, 0x22F05, 0x22F3D, 0x22F74, 0x22FAB, 0x22FE2, 0x23019, 0x23050, 0x23087, 0x230BD,
    0x230F4, 0x2312A, 0x23160, 0x23196, 0x231CC, 0x23202, 0x23237, 0x2326D, 0x232A2, 0x232D8, 0x2330D, 0x23342,
    0x23377, 0x233AC, 0x233E0, 0x23415, 0x23449, 0x2347E, 0x234B2, 0x234E6, 0x2351A, 0x2354E, 0x23582, 0x235B6,
    0x235E9, 0x2361D, 0x23650, 0x23683, 0x236B6, 0x236E9, 0x2371C, 0x2374F, 0x23781, 0x237B4, 0x237E7, 0x23819,
    0x2384B, 0x2387D, 0x238AF, 0x238E1, 0x23913, 0x23945, 0x23976, 0x239A8, 0x239D9, 0x23A0A, 0x23A3C, 0x23A6D,
    0x23A9E, 0x23ACF, 0x23AFF, 0x23B30, 0x23B61, 0x23B91, 0x23BC2, 0x23BF2, 0x23C22, 0x23C52, 0x23C82, 0x23CB2,
    0x23CE2, 0x23D12, 0x23D41, 0x23D71, 0x23DA0, 0x23DCF, 0x23DFF, 0x23E2E, 0x23E5D, 0x23E8C, 0x23EBB, 0x23EE9,
    0x23F18, 0x23F47, 0x23F75, 0x23FA3, 0x23FD2, 0x24000, 0x2402E, 0x2405C, 0x2408A, 0x240B8, 0x240E6, 0x24113,
    0x24141, 0x2416E, 0x2419C, 0x241C9, 0x241F6, 0x24224, 0x24251, 0x2427E, 0x242AB, 0x242D7, 0x24304, 0x24331,
    0x2435D, 0x2438A, 0x243B6, 0x243E2, 0x2440F, 0x2443B, 0x24467, 0x24493, 0x244BF, 0x244EB, 0x24516, 0x24542,
    0x2456E, 0x24599, 0x245C4, 0x245F0, 0x2461B, 0x24646, 0x24671, 0x2469C, 0x246C7, 0x246F2, 0x2471D, 0x24748,
    0x24772, 0x2479D, 0x247C7, 0x247F2, 0x2481C, 0x24846, 0x24870, 0x2489A, 0x248C4, 0x248EE, 0x24918, 0x24942,
    0x2496C, 0x24995, 0x249BF, 0x249E9, 0x24A12, 0x24A3B, 0x24A65, 0x24A8E, 0x24AB7, 0x24AE0, 0x24B09, 0x24B32,
    0x24B5B, 0x24B84, 0x24BAC, 0x24BD5, 0x24BFE, 0x24C26, 0x24C4F, 0x24C77, 0x24C9F, 0x24CC7, 0x24CF0, 0x24D18,
    0x24D40, 0x24D68, 0x24D90, 0x24DB7, 0x24DDF, 0x24E07, 0x24E2E, 0x24E56, 0x24E7E, 0x24EA5, 0x24ECC, 0x24EF4,
    0x24F1B, 0x24F42, 0x24F69, 0x24F90, 0x24FB7, 0x24FDE, 0x25005, 0x2502C, 0x25052, 0x25079, 0x250A0, 0x250C6,
    0x250ED, 0x25113, 0x25139, 0x25160, 0x25186, 0x251AC, 0x251D2, 0x251F8, 0x2521E, 0x25244, 0x2526A, 0x25290,
    0x252B5, 0x252DB, 0x25301, 0x25326, 0x2534C, 0x25371, 0x25397, 0x253BC, 0x253E1, 0x25406, 0x2542B, 0x25450,
    0x25476, 0x2549A, 0x254BF, 0x254E4, 0x25509, 0x2552E, 0x25552, 0x25577, 0x2559C, 0x255C0, 0x255E5, 0x25609,
    0x2562D, 0x25652, 0x25676, 0x2569A, 0x256BE, 0x256E2, 0x25706, 0x2572A, 0x2574E, 0x25772, 0x25796, 0x257B9,
    0x257DD, 0x25801, 0x25824, 0x25848, 0x2586B, 0x2588F, 0x258B2, 0x258D5, 0x258F9, 0x2591C, 0x2593F, 0x25962,
    0x25985, 0x259A8, 0x259CB, 0x259EE, 0x25A11, 0x25A33, 0x25A56, 0x25A79, 0x25A9C, 0x25ABE, 0x25AE1, 0x25B03,
    0x25B26, 0x25B48, 0x25B6A, 0x25B8D, 0x25BAF, 0x25BD1, 0x25BF3, 0x25C15, 0x25C37, 0x25C59, 0x25C7B, 0x25C9D,
    0x25CBF, 0x25CE1, 0x25D02, 0x25D24, 0x25D46, 0x25D67, 0x25D89, 0x25DAA, 0x25DCC, 0x25DED, 0x25E0F, 0x25E30,
    0x25E51, 0x25E72, 0x25E94, 0x25EB5, 0x25ED6, 0x25EF7, 0x25F18, 0x25F39, 0x25F5A, 0x25F7B, 0x25F9B, 0x25FBC,
    0x25FDD, 0x25FFD, 0x2601E, 0x2603F, 0x2605F, 0x26080, 0x260A0, 0x260C1, 0x260E1, 0x26101, 0x26121, 0x26142,
    0x26162, 0x26182, 0x261A2, 0x261C2, 0x261E2, 0x26202, 0x26222, 0x26242, 0x26262, 0x26282, 0x262A1, 0x262C1,
    0x262E1, 0x26300, 0x26320, 0x2633F, 0x2635F, 0x2637E, 0x2639E, 0x263BD, 0x263DC, 0x263FC, 0x2641B, 0x2643A,
    0x26459, 0x26479, 0x26498, 0x264B7, 0x264D6, 0x264F5, 0x26514, 0x26532, 0x26551, 0x26570, 0x2658F, 0x265AE,
    0x265CC, 0x265EB, 0x26609, 0x26628, 0x26646, 0x26665, 0x26683, 0x266A2, 0x266C0, 0x266DE, 0x266FD, 0x2671B,
    0x26739, 0x26757, 0x26776, 0x26794, 0x267B2, 0x267D0, 0x267EE, 0x2680C, 0x2682A, 0x26847, 0x26865, 0x26883,
    0x268A1, 0x268BE, 0x268DC, 0x268FA, 0x26917, 0x26935, 0x26952, 0x26970, 0x2698D, 0x269AB, 0x269C8, 0x269E6,
    0x26A03, 0x26A20, 0x26A3D, 0x26A5B, 0x26A78, 0x26A95, 0x26AB2, 0x26ACF, 0x26AEC, 0x26B09, 0x26B26, 0x26B43,
    0x26B60, 0x26B7D, 0x26B99, 0x26BB6, 0x26BD3, 0x26BF0, 0x26C0C, 0x26C29, 0x26C46, 0x26C62, 0x26C7F, 0x26C9B,
    0x26CB8, 0x26CD4, 0x26CF0, 0x26D0D, 0x26D29, 0x26D45, 0x26D62, 0x26D7E, 0x26D9A, 0x26DB6, 0x26DD2, 0x26DEE,
    0x26E0A, 0x26E26, 0x26E42, 0x26E5E, 0x26E7A, 0x26E96, 0x26EB2, 0x26ECE, 0x26EEA, 0x26F05, 0x26F21, 0x26F3D,
    0x26F59, 0x26F74, 0x26F90, 0x26FAB, 0x26FC7, 0x26FE2, 0x26FFE, 0x27019, 0x27035, 0x27050, 0x2706B, 0x27087,
    0x270A2, 0x270BD, 0x270D8, 0x270F4, 0x2710F, 0x2712A, 0x27145, 0x27160, 0x2717B, 0x27196, 0x271B1, 0x271CC,
    0x271E7, 0x27202, 0x2721D, 0x27237, 0x27252, 0x2726D, 0x27288, 0x272A2, 0x272BD, 0x272D8, 0x272F2, 0x2730D,
    0x27327, 0x27342, 0x2735C, 0x27377, 0x27391, 0x273AC, 0x273C6, 0x273E0, 0x273FB, 0x27415, 0x2742F, 0x27449,
    0x27464, 0x2747E, 0x27498, 0x274B2, 0x274CC, 0x274E6, 0x27500, 0x2751A, 0x27534, 0x2754E, 0x27568, 0x27582,
    0x2759C, 0x275B6, 0x275CF, 0x275E9, 0x27603, 0x2761D, 0x27636, 0x27650, 0x27669, 0x27683, 0x2769D, 0x276B6,
    0x276D0, 0x276E9, 0x27703, 0x2771C, 0x27735, 0x2774F, 0x27768, 0x27781, 0x2779B, 0x277B4, 0x277CD, 0x277E7,
    0x27800, 0x27819, 0x27832, 0x2784B, 0x27864, 0x2787D, 0x27896, 0x278AF, 0x278C8, 0x278E1, 0x278FA, 0x27913,
    0x2792C, 0x27945, 0x2795E, 0x27976, 0x2798F, 0x279A8, 0x279C1, 0x279D9, 0x279F2, 0x27A0A, 0x27A23, 0x27A3C,
    0x27A54, 0x27A6D, 0x27A85, 0x27A9E, 0x27AB6, 0x27ACF, 0x27AE7, 0x27AFF, 0x27B18, 0x27B30, 0x27B48, 0x27B61,
    0x27B79, 0x27B91, 0x27BA9, 0x27BC2, 0x27BDA, 0x27BF2, 0x27C0A, 0x27C22, 0x27C3A, 0x27C52, 0x27C6A, 0x27C82,
    0x27C9A, 0x27CB2, 0x27CCA, 0x27CE2, 0x27CFA, 0x27D12, 0x27D29, 0x27D41, 0x27D59, 0x27D71, 0x27D88, 0x27DA0,
    0x27DB8, 0x27DCF, 0x27DE7, 0x27DFF, 0x27E16, 0x27E2E, 0x27E45, 0x27E5D, 0x27E74, 0x27E8C, 0x27EA3, 0x27EBB,
    0x27ED2, 0x27EE9, 0x27F01, 0x27F18, 0x27F2F, 0x27F47, 0x27F5E, 0x27F75, 0x27F8C, 0x27FA3, 0x27FBB, 0x27FD2,
    0x27FE9, 0x28000, 0x28017, 0x2802E, 0x28045, 0x2805C, 0x28073, 0x2808A, 0x280A1, 0x280B8, 0x280CF, 0x280E6,
    0x280FD, 0x28113, 0x2812A, 0x28141, 0x28158, 0x2816E, 0x28185, 0x2819C, 0x281B3, 0x281C9, 0x281E0, 0x281F6,
    0x2820D, 0x28224, 0x2823A, 0x28251, 0x28267, 0x2827E, 0x28294, 0x282AB, 0x282C1, 0x282D7, 0x282EE, 0x28304,
    0x2831A, 0x28331, 0x28347, 0x2835D, 0x28374, 0x2838A, 0x283A0, 0x283B6, 0x283CC, 0x283E2, 0x283F9, 0x2840F,
    0x28425, 0x2843B, 0x28451, 0x28467, 0x2847D, 0x28493, 0x284A9, 0x284BF, 0x284D5, 0x284EB, 0x28500, 0x28516,
    0x2852C, 0x28542, 0x28558, 0x2856E, 0x28583, 0x28599, 0x285AF, 0x285C4, 0x285DA, 0x285F0, 0x28605, 0x2861B,
    0x28631, 0x28646, 0x2865C, 0x28671, 0x28687, 0x2869C, 0x286B2, 0x286C7, 0x286DD, 0x286F2, 0x28707, 0x2871D,
    0x28732, 0x28748, 0x2875D, 0x28772, 0x28787, 0x2879D, 0x287B2, 0x287C7, 0x287DC, 0x287F2, 0x28807, 0x2881C,
    0x28831, 0x28846, 0x2885B, 0x28870, 0x28885, 0x2889A, 0x288AF, 0x288C4, 0x288D9, 0x288EE, 0x28903, 0x28918,
    0x2892D, 0x28942, 0x28957, 0x2896C, 0x28981, 0x28995, 0x289AA, 0x289BF, 0x289D4, 0x289E9, 0x289FD, 0x28A12,
    0x28A27, 0x28A3B, 0x28A50, 0x28A65, 0x28A79, 0x28A8E, 0x28AA2, 0x28AB7, 0x28ACC, 0x28AE0, 0x28AF5, 0x28B09,
    0x28B1E, 0x28B32, 0x28B46, 0x28B5B, 0x28B6F, 0x28B84, 0x28B98, 0x28BAC, 0x28BC1, 0x28BD5, 0x28BE9, 0x28BFE,
    0x28C12, 0x28C26, 0x28C3A, 0x28C4F, 0x28C63, 0x28C77, 0x28C8B, 0x28C9F, 0x28CB3, 0x28CC7, 0x28CDC, 0x28CF0,
    0x28D04, 0x28D18, 0x28D2C, 0x28D40, 0x28D54, 0x28D68, 0x28D7C, 0x28D90, 0x28DA3, 0x28DB7, 0x28DCB, 0x28DDF,
    0x28DF3, 0x28E07, 0x28E1B, 0x28E2E, 0x28E42, 0x28E56, 0x28E6A, 0x28E7E, 0x28E91, 0x28EA5, 0x28EB9, 0x28ECC,
    0x28EE0, 0x28EF4, 0x28F07, 0x28F1B, 0x28F2E, 0x28F42, 0x28F56, 0x28F69, 0x28F7D, 0x28F90, 0x28FA4, 0x28FB7,
    0x28FCB, 0x28FDE, 0x28FF1, 0x29005, 0x29018, 0x2902C, 0x2903F, 0x29052, 0x29066, 0x29079, 0x2908C, 0x290A0,
    0x290B3, 0x290C6, 0x290D9, 0x290ED, 0x29100, 0x29113, 0x29126, 0x29139, 0x2914D, 0x29160, 0x29173, 0x29186,
    0x29199, 0x291AC, 0x291BF, 0x291D2, 0x291E5, 0x291F8, 0x2920B, 0x2921E, 0x29231, 0x29244, 0x29257, 0x2926A,
    0x2927D, 0x29290, 0x292A3, 0x292B5, 0x292C8, 0x292DB, 0x292EE, 0x29301, 0x29313, 0x29326, 0x29339, 0x2934C,
    0x2935E, 0x29371, 0x29384, 0x29397, 0x293A9, 0x293BC, 0x293CE, 0x293E1, 0x293F4, 0x29406, 0x29419, 0x2942B,
    0x2943E, 0x29450, 0x29463, 0x29476, 0x29488, 0x2949A, 0x294AD, 0x294BF, 0x294D2, 0x294E4, 0x294F7, 0x29509,
    0x2951B, 0x2952E, 0x29540, 0x29552, 0x29565, 0x29577, 0x29589, 0x2959C, 0x295AE, 0x295C0, 0x295D2, 0x295E5,
    0x295F7, 0x29609, 0x2961B, 0x2962D, 0x2963F, 0x29652, 0x29664, 0x29676, 0x29688, 0x2969A, 0x296AC, 0x296BE,
    0x296D0, 0x296E2, 0x296F4, 0x29706, 0x29718, 0x2972A, 0x2973C, 0x2974E, 0x29760, 0x29772, 0x29784, 0x29796,
    0x297A7, 0x297B9, 0x297CB, 0x297DD, 0x297EF, 0x29801, 0x29812, 0x29824, 0x29836, 0x29848, 0x29859, 0x2986B,
    0x2987D, 0x2988F, 0x298A0, 0x298B2, 0x298C4, 0x298D5, 0x298E7, 0x298F9, 0x2990A, 0x2991C, 0x2992D, 0x2993F,
    0x29950, 0x29962, 0x29974, 0x29985, 0x29997, 0x299A8, 0x299B9, 0x299CB, 0x299DC, 0x299EE, 0x299FF, 0x29A11,
    0x29A22, 0x29A33, 0x29A45, 0x29A56, 0x29A68, 0x29A79, 0x29A8A, 0x29A9C, 0x29AAD, 0x29ABE, 0x29ACF, 0x29AE1,
    0x29AF2, 0x29B03, 0x29B14, 0x29B26, 0x29B37, 0x29B48, 0x29B59, 0x29B6A, 0x29B7B, 0x29B8D, 0x29B9E, 0x29BAF,
    0x29BC0, 0x29BD1, 0x29BE2, 0x29BF3, 0x29C04, 0x29C15, 0x29C26, 0x29C37, 0x29C48, 0x29C59, 0x29C6A, 0x29C7B,
    0x29C8C, 0x29C9D, 0x29CAE, 0x29CBF, 0x29CD0, 0x29CE1, 0x29CF2, 0x29D02, 0x29D13, 0x29D24, 0x29D35, 0x29D46,
    0x29D57, 0x29D67, 0x29D78, 0x29D89, 0x29D9A, 0x29DAA, 0x29DBB, 0x29DCC, 0x29DDD, 0x29DED, 0x29DFE, 0x29E0F,
    0x29E1F, 0x29E30, 0x29E41, 0x29E51, 0x29E62, 0x29E72, 0x29E83, 0x29E94, 0x29EA4, 0x29EB5, 0x29EC5, 0x29ED6,
    0x29EE6, 0x29EF7, 0x29F07, 0x29F18, 0x29F28, 0x29F39, 0x29F49, 0x29F5A, 0x29F6A, 0x29F7B, 0x29F8B, 0x29F9B,
    0x29FAC, 0x29FBC, 0x29FCC, 0x29FDD, 0x29FED, 0x29FFD, 0x2A00E, 0x2A01E, 0x2A02E, 0x2A03F, 0x2A04F, 0x2A05F,
    0x2A06F, 0x2A080, 0x2A090, 0x2A0A0, 0x2A0B0, 0x2A0C1, 0x2A0D1, 0x2A0E1, 0x2A0F1, 0x2A101, 0x2A111, 0x2A121,
    0x2A132, 0x2A142, 0x2A152, 0x2A162, 0x2A172, 0x2A182, 0x2A192, 0x2A1A2, 0x2A1B2, 0x2A1C2, 0x2A1D2, 0x2A1E2,
    0x2A1F2, 0x2A202, 0x2A212, 0x2A222, 0x2A232, 0x2A242, 0x2A252, 0x2A262, 0x2A272, 0x2A282, 0x2A291, 0x2A2A1,
    0x2A2B1, 0x2A2C1, 0x2A2D1, 0x2A2E1, 0x2A2F1, 0x2A300, 0x2A310, 0x2A320, 0x2A330, 0x2A33F, 0x2A34F, 0x2A35F,
    0x2A36F, 0x2A37E, 0x2A38E, 0x2A39E, 0x2A3AD, 0x2A3BD, 0x2A3CD, 0x2A3DC, 0x2A3EC, 0x2A3FC, 0x2A40B, 0x2A41B,
    0x2A42B, 0x2A43A, 0x2A44A, 0x2A459, 0x2A469, 0x2A479, 0x2A488, 0x2A498, 0x2A4A7, 0x2A4B7, 0x2A4C6, 0x2A4D6,
    0x2A4E5, 0x2A4F5, 0x2A504, 0x2A514, 0x2A523, 0x2A532, 0x2A542, 0x2A551, 0x2A561, 0x2A570, 0x2A57F, 0x2A58F,
    0x2A59E, 0x2A5AE, 0x2A5BD, 0x2A5CC, 0x2A5DC, 0x2A5EB, 0x2A5FA, 0x2A609, 0x2A619, 0x2A628, 0x2A637, 0x2A646,
    0x2A656, 0x2A665, 0x2A674, 0x2A683, 0x2A693, 0x2A6A2, 0x2A6B1, 0x2A6C0, 0x2A6CF, 0x2A6DE, 0x2A6EE, 0x2A6FD,
    0x2A70C, 0x2A71B, 0x2A72A, 0x2A739, 0x2A748, 0x2A757, 0x2A766, 0x2A776, 0x2A785, 0x2A794, 0x2A7A3, 0x2A7B2,
    0x2A7C1, 0x2A7D0, 0x2A7DF, 0x2A7EE, 0x2A7FD, 0x2A80C, 0x2A81B, 0x2A82A, 0x2A838, 0x2A847, 0x2A856, 0x2A865,
    0x2A874, 0x2A883, 0x2A892, 0x2A8A1, 0x2A8B0, 0x2A8BE, 0x2A8CD, 0x2A8DC, 0x2A8EB, 0x2A8FA, 0x2A909, 0x2A917,
    0x2A926, 0x2A935, 0x2A944, 0x2A952, 0x2A961, 0x2A970, 0x2A97F, 0x2A98D, 0x2A99C, 0x2A9AB, 0x2A9BA, 0x2A9C8,
    0x2A9D7, 0x2A9E6, 0x2A9F4, 0x2AA03, 0x2AA12, 0x2AA20, 0x2AA2F, 0x2AA3D, 0x2AA4C, 0x2AA5B, 0x2AA69, 0x2AA78,
    0x2AA86, 0x2AA95, 0x2AAA3, 0x2AAB2, 0x2AAC0, 0x2AACF, 0x2AADE, 0x2AAEC, 0x2AAFB, 0x2AB09, 0x2AB17, 0x2AB26,
    0x2AB34, 0x2AB43, 0x2AB51, 0x2AB60, 0x2AB6E, 0x2AB7D, 0x2AB8B, 0x2AB99, 0x2ABA8, 0x2ABB6, 0x2ABC5, 0x2ABD3,
    0x2ABE1, 0x2ABF0, 0x2ABFE, 0x2AC0C, 0x2AC1B, 0x2AC29, 0x2AC37, 0x2AC46, 0x2AC54, 0x2AC62, 0x2AC70, 0x2AC7F,
    0x2AC8D, 0x2AC9B, 0x2ACA9, 0x2ACB8, 0x2ACC6, 0x2ACD4, 0x2ACE2, 0x2ACF0, 0x2ACFF, 0x2AD0D, 0x2AD1B, 0x2AD29,
    0x2AD37, 0x2AD45, 0x2AD54, 0x2AD62, 0x2AD70, 0x2AD7E, 0x2AD8C, 0x2AD9A, 0x2ADA8, 0x2ADB6, 0x2ADC4, 0x2ADD2,
    0x2ADE0, 0x2ADEE, 0x2ADFC, 0x2AE0A, 0x2AE18, 0x2AE26, 0x2AE34, 0x2AE42, 0x2AE50, 0x2AE5E, 0x2AE6C, 0x2AE7A,
    0x2AE88, 0x2AE96, 0x2AEA4, 0x2AEB2, 0x2AEC0, 0x2AECE, 0x2AEDC, 0x2AEEA, 0x2AEF8, 0x2AF05, 0x2AF13, 0x2AF21,
    0x2AF2F, 0x2AF3D, 0x2AF4B, 0x2AF59, 0x2AF66, 0x2AF74, 0x2AF82, 0x2AF90, 0x2AF9E, 0x2AFAB, 0x2AFB9, 0x2AFC7,
    0x2AFD5, 0x2AFE2, 0x2AFF0, 0x2AFFE, 0x2B00C, 0x2B019, 0x2B027, 0x2B035, 0x2B042, 0x2B050, 0x2B05E, 0x2B06B,
    0x2B079, 0x2B087, 0x2B094, 0x2B0A2, 0x2B0B0, 0x2B0BD, 0x2B0CB, 0x2B0D8, 0x2B0E6, 0x2B0F4, 0x2B101, 0x2B10F,
    0x2B11C, 0x2B12A, 0x2B137, 0x2B145, 0x2B153, 0x2B160, 0x2B16E, 0x2B17B, 0x2B189, 0x2B196, 0x2B1A4, 0x2B1B1,
    0x2B1BF, 0x2B1CC, 0x2B1D9, 0x2B1E7, 0x2B1F4, 0x2B202, 0x2B20F, 0x2B21D, 0x2B22A, 0x2B237, 0x2B245, 0x2B252,
    0x2B260, 0x2B26D, 0x2B27A, 0x2B288, 0x2B295, 0x2B2A2, 0x2B2B0, 0x2B2BD, 0x2B2CA, 0x2B2D8, 0x2B2E5, 0x2B2F2,
    0x2B300, 0x2B30D, 0x2B31A, 0x2B327, 0x2B335, 0x2B342, 0x2B34F, 0x2B35C, 0x2B36A, 0x2B377, 0x2B384, 0x2B391,
    0x2B39F, 0x2B3AC, 0x2B3B9, 0x2B3C6, 0x2B3D3, 0x2B3E0, 0x2B3EE, 0x2B3FB, 0x2B408, 0x2B415, 0x2B422, 0x2B42F,
    0x2B43C, 0x2B449, 0x2B457, 0x2B464, 0x2B471, 0x2B47E, 0x2B48B, 0x2B498, 0x2B4A5, 0x2B4B2, 0x2B4BF, 0x2B4CC,
    0x2B4D9, 0x2B4E6, 0x2B4F3, 0x2B500, 0x2B50D, 0x2B51A, 0x2B527, 0x2B534, 0x2B541, 0x2B54E, 0x2B55B, 0x2B568,
    0x2B575, 0x2B582, 0x2B58F, 0x2B59C, 0x2B5A9, 0x2B5B6, 0x2B5C2, 0x2B5CF, 0x2B5DC, 0x2B5E9, 0x2B5F6, 0x2B603,
    0x2B610, 0x2B61D, 0x2B629, 0x2B636, 0x2B643, 0x2B650, 0x2B65D, 0x2B669, 0x2B676, 0x2B683, 0x2B690, 0x2B69D,
    0x2B6A9, 0x2B6B6, 0x2B6C3, 0x2B6D0, 0x2B6DC, 0x2B6E9, 0x2B6F6, 0x2B703, 0x2B70F, 0x2B71C, 0x2B729, 0x2B735,
    0x2B742, 0x2B74F, 0x2B75C, 0x2B768, 0x2B775, 0x2B781, 0x2B78E, 0x2B79B, 0x2B7A7, 0x2B7B4, 0x2B7C1, 0x2B7CD,
    0x2B7DA, 0x2B7E7, 0x2B7F3, 0x2B800, 0x2B80C, 0x2B819, 0x2B825, 0x2B832, 0x2B83F, 0x2B84B, 0x2B858, 0x2B864,
    0x2B871, 0x2B87D, 0x2B88A, 0x2B896, 0x2B8A3, 0x2B8AF, 0x2B8BC, 0x2B8C8, 0x2B8D5, 0x2B8E1, 0x2B8EE, 0x2B8FA,
    0x2B907, 0x2B913, 0x2B91F, 0x2B92C, 0x2B938, 0x2B945, 0x2B951, 0x2B95E, 0x2B96A, 0x2B976, 0x2B983, 0x2B98F,
    0x2B99B, 0x2B9A8, 0x2B9B4, 0x2B9C1, 0x2B9CD, 0x2B9D9, 0x2B9E6, 0x2B9F2, 0x2B9FE, 0x2BA0A, 0x2BA17, 0x2BA23,
    0x2BA2F, 0x2BA3C, 0x2BA48, 0x2BA54, 0x2BA61, 0x2BA6D, 0x2BA79, 0x2BA85, 0x2BA92, 0x2BA9E, 0x2BAAA, 0x2BAB6,
    0x2BAC2, 0x2BACF, 0x2BADB, 0x2BAE7, 0x2BAF3, 0x2BAFF, 0x2BB0C, 0x2BB18, 0x2BB24, 0x2BB30, 0x2BB3C, 0x2BB48,
    0x2BB55, 0x2BB61, 0x2BB6D, 0x2BB79, 0x2BB85, 0x2BB91, 0x2BB9D, 0x2BBA9, 0x2BBB6, 0x2BBC2, 0x2BBCE, 0x2BBDA,
    0x2BBE6, 0x2BBF2, 0x2BBFE, 0x2BC0A, 0x2BC16, 0x2BC22, 0x2BC2E, 0x2BC3A, 0x2BC46, 0x2BC52, 0x2BC5E, 0x2BC6A,
    0x2BC76, 0x2BC82, 0x2BC8E, 0x2BC9A, 0x2BCA6, 0x2BCB2, 0x2BCBE, 0x2BCCA, 0x2BCD6, 0x2BCE2, 0x2BCEE, 0x2BCFA,
    0x2BD06, 0x2BD12, 0x2BD1D, 0x2BD29, 0x2BD35, 0x2BD41, 0x2BD4D, 0x2BD59, 0x2BD65, 0x2BD71, 0x2BD7D, 0x2BD88,
    0x2BD94, 0x2BDA0, 0x2BDAC, 0x2BDB8, 0x2BDC4, 0x2BDCF, 0x2BDDB, 0x2BDE7, 0x2BDF3, 0x2BDFF, 0x2BE0A, 0x2BE16,
    0x2BE22, 0x2BE2E, 0x2BE3A, 0x2BE45, 0x2BE51, 0x2BE5D, 0x2BE69, 0x2BE74, 0x2BE80, 0x2BE8C, 0x2BE97, 0x2BEA3,
    0x2BEAF, 0x2BEBB, 0x2BEC6, 0x2BED2, 0x2BEDE, 0x2BEE9, 0x2BEF5, 0x2BF01, 0x2BF0C, 0x2BF18, 0x2BF24, 0x2BF2F,
    0x2BF3B, 0x2BF47, 0x2BF52, 0x2BF5E, 0x2BF69, 0x2BF75, 0x2BF81, 0x2BF8C, 0x2BF98, 0x2BFA3, 0x2BFAF, 0x2BFBB,
    0x2BFC6, 0x2BFD2, 0x2BFDD, 0x2BFE9, 0x2BFF4, 0x2C000, 0x2C00C, 0x2C017, 0x2C023, 0x2C02E, 0x2C03A, 0x2C045,
    0x2C051, 0x2C05C, 0x2C068, 0x2C073, 0x2C07F, 0x2C08A, 0x2C096, 0x2C0A1, 0x2C0AC, 0x2C0B8, 0x2C0C3, 0x2C0CF,
    0x2C0DA, 0x2C0E6, 0x2C0F1, 0x2C0FD, 0x2C108, 0x2C113, 0x2C11F, 0x2C12A, 0x2C136, 0x2C141, 0x2C14C, 0x2C158,
    0x2C163, 0x2C16E, 0x2C17A, 0x2C185, 0x2C191, 0x2C19C, 0x2C1A7, 0x2C1B3, 0x2C1BE, 0x2C1C9, 0x2C1D5, 0x2C1E0,
    0x2C1EB, 0x2C1F6, 0x2C202, 0x2C20D, 0x2C218, 0x2C224, 0x2C22F, 0x2C23A, 0x2C245, 0x2C251, 0x2C25C, 0x2C267,
    0x2C272, 0x2C27E, 0x2C289, 0x2C294, 0x2C29F, 0x2C2AB, 0x2C2B6, 0x2C2C1, 0x2C2CC, 0x2C2D7, 0x2C2E3, 0x2C2EE,
    0x2C2F9, 0x2C304, 0x2C30F, 0x2C31A, 0x2C326, 0x2C331, 0x2C33C, 0x2C347, 0x2C352, 0x2C35D, 0x2C368, 0x2C374,
    0x2C37F, 0x2C38A, 0x2C395, 0x2C3A0, 0x2C3AB, 0x2C3B6, 0x2C3C1, 0x2C3CC, 0x2C3D7, 0x2C3E2, 0x2C3EE, 0x2C3F9,
    0x2C404, 0x2C40F, 0x2C41A, 0x2C425, 0x2C430, 0x2C43B, 0x2C446, 0x2C451, 0x2C45C, 0x2C467, 0x2C472, 0x2C47D,
    0x2C488, 0x2C493, 0x2C49E, 0x2C4A9, 0x2C4B4, 0x2C4BF, 0x2C4CA, 0x2C4D5, 0x2C4E0, 0x2C4EB, 0x2C4F5, 0x2C500,
    0x2C50B, 0x2C516, 0x2C521, 0x2C52C, 0x2C537, 0x2C542, 0x2C54D, 0x2C558, 0x2C563, 0x2C56E, 0x2C578, 0x2C583,
    0x2C58E, 0x2C599, 0x2C5A4, 0x2C5AF, 0x2C5BA, 0x2C5C4, 0x2C5CF, 0x2C5DA, 0x2C5E5, 0x2C5F0, 0x2C5FB, 0x2C605,
    0x2C610, 0x2C61B, 0x2C626, 0x2C631, 0x2C63B, 0x2C646, 0x2C651, 0x2C65C, 0x2C666, 0x2C671, 0x2C67C, 0x2C687,
    0x2C692, 0x2C69C, 0x2C6A7, 0x2C6B2, 0x2C6BC, 0x2C6C7, 0x2C6D2, 0x2C6DD, 0x2C6E7, 0x2C6F2, 0x2C6FD, 0x2C707,
    0x2C712, 0x2C71D, 0x2C728, 0x2C732, 0x2C73D, 0x2C748, 0x2C752, 0x2C75D, 0x2C768, 0x2C772, 0x2C77D, 0x2C787,
    0x2C792, 0x2C79D, 0x2C7A7, 0x2C7B2, 0x2C7BD, 0x2C7C7, 0x2C7D2, 0x2C7DC, 0x2C7E7, 0x2C7F2, 0x2C7FC, 0x2C807,
    0x2C811, 0x2C81C, 0x2C826, 0x2C831, 0x2C83C, 0x2C846, 0x2C851, 0x2C85B, 0x2C866, 0x2C870, 0x2C87B, 0x2C885,
    0x2C890, 0x2C89A, 0x2C8A5, 0x2C8AF, 0x2C8BA, 0x2C8C4, 0x2C8CF, 0x2C8D9, 0x2C8E4, 0x2C8EE, 0x2C8F9, 0x2C903,
    0x2C90E, 0x2C918, 0x2C923, 0x2C92D, 0x2C938, 0x2C942, 0x2C94D, 0x2C957, 0x2C961, 0x2C96C, 0x2C976, 0x2C981,
    0x2C98B, 0x2C995, 0x2C9A0, 0x2C9AA, 0x2C9B5, 0x2C9BF, 0x2C9C9, 0x2C9D4, 0x2C9DE, 0x2C9E9, 0x2C9F3, 0x2C9FD,
    0x2CA08, 0x2CA12, 0x2CA1C, 0x2CA27, 0x2CA31, 0x2CA3B, 0x2CA46, 0x2CA50, 0x2CA5A, 0x2CA65, 0x2CA6F, 0x2CA79,
    0x2CA84, 0x2CA8E, 0x2CA98, 0x2CAA2, 0x2CAAD, 0x2CAB7, 0x2CAC1, 0x2CACC, 0x2CAD6, 0x2CAE0, 0x2CAEA, 0x2CAF5,
    0x2CAFF, 0x2CB09, 0x2CB13, 0x2CB1E, 0x2CB28, 0x2CB32, 0x2CB3C, 0x2CB46, 0x2CB51, 0x2CB5B, 0x2CB65, 0x2CB6F,
    0x2CB79, 0x2CB84, 0x2CB8E, 0x2CB98, 0x2CBA2, 0x2CBAC, 0x2CBB7, 0x2CBC1, 0x2CBCB, 0x2CBD5, 0x2CBDF, 0x2CBE9,
    0x2CBF3, 0x2CBFE, 0x2CC08, 0x2CC12, 0x2CC1C, 0x2CC26, 0x2CC30, 0x2CC3A, 0x2CC44, 0x2CC4F, 0x2CC59, 0x2CC63,
    0x2CC6D, 0x2CC77, 0x2CC81, 0x2CC8B, 0x2CC95, 0x2CC9F, 0x2CCA9, 0x2CCB3, 0x2CCBD, 0x2CCC7, 0x2CCD1, 0x2CCDC,
    0x2CCE6, 0x2CCF0, 0x2CCFA, 0x2CD04, 0x2CD0E, 0x2CD18, 0x2CD22, 0x2CD2C, 0x2CD36, 0x2CD40, 0x2CD4A, 0x2CD54,
    0x2CD5E, 0x2CD68, 0x2CD72, 0x2CD7C, 0x2CD86, 0x2CD90, 0x2CD9A, 0x2CDA3, 0x2CDAD, 0x2CDB7, 0x2CDC1, 0x2CDCB,
    0x2CDD5, 0x2CDDF, 0x2CDE9, 0x2CDF3, 0x2CDFD, 0x2CE07, 0x2CE11, 0x2CE1B, 0x2CE25, 0x2CE2E, 0x2CE38, 0x2CE42,
    0x2CE4C, 0x2CE56, 0x2CE60, 0x2CE6A, 0x2CE74, 0x2CE7E, 0x2CE87, 0x2CE91, 0x2CE9B, 0x2CEA5, 0x2CEAF, 0x2CEB9,
    0x2CEC2, 0x2CECC, 0x2CED6, 0x2CEE0, 0x2CEEA, 0x2CEF4, 0x2CEFD, 0x2CF07, 0x2CF11, 0x2CF1B, 0x2CF25, 0x2CF2E,
    0x2CF38, 0x2CF42, 0x2CF4C, 0x2CF56, 0x2CF5F, 0x2CF69, 0x2CF73, 0x2CF7D, 0x2CF86, 0x2CF90, 0x2CF9A, 0x2CFA4,
    0x2CFAD, 0x2CFB7, 0x2CFC1, 0x2CFCB, 0x2CFD4, 0x2CFDE, 0x2CFE8, 0x2CFF1, 0x2CFFB, 0x2D005, 0x2D00F, 0x2D018,
    0x2D022, 0x2D02C, 0x2D035, 0x2D03F, 0x2D049, 0x2D052, 0x2D05C, 0x2D066, 0x2D06F, 0x2D079, 0x2D083, 0x2D08C,
    0x2D096, 0x2D0A0, 0x2D0A9, 0x2D0B3, 0x2D0BD, 0x2D0C6, 0x2D0D0, 0x2D0D9, 0x2D0E3, 0x2D0ED, 0x2D0F6, 0x2D100,
    0x2D109, 0x2D113, 0x2D11D, 0x2D126, 0x2D130, 0x2D139, 0x2D143, 0x2D14D, 0x2D156, 0x2D160, 0x2D169, 0x2D173,
    0x2D17C, 0x2D186, 0x2D18F, 0x2D199, 0x2D1A2, 0x2D1AC, 0x2D1B6, 0x2D1BF, 0x2D1C9, 0x2D1D2, 0x2D1DC, 0x2D1E5,
    0x2D1EF, 0x2D1F8, 0x2D202, 0x2D20B, 0x2D215, 0x2D21E, 0x2D228, 0x2D231, 0x2D23B, 0x2D244, 0x2D24D, 0x2D257,
    0x2D260, 0x2D26A, 0x2D273, 0x2D27D, 0x2D286, 0x2D290, 0x2D299, 0x2D2A3, 0x2D2AC, 0x2D2B5, 0x2D2BF, 0x2D2C8,
    0x2D2D2, 0x2D2DB, 0x2D2E4, 0x2D2EE, 0x2D2F7, 0x2D301, 0x2D30A, 0x2D313, 0x2D31D, 0x2D326, 0x2D330, 0x2D339,
    0x2D342, 0x2D34C, 0x2D355, 0x2D35E, 0x2D368, 0x2D371, 0x2D37A, 0x2D384, 0x2D38D, 0x2D397, 0x2D3A0, 0x2D3A9,
    0x2D3B3, 0x2D3BC, 0x2D3C5, 0x2D3CE, 0x2D3D8, 0x2D3E1, 0x2D3EA, 0x2D3F4, 0x2D3FD, 0x2D406, 0x2D410, 0x2D419,
    0x2D422, 0x2D42B, 0x2D435, 0x2D43E, 0x2D447, 0x2D450, 0x2D45A, 0x2D463, 0x2D46C, 0x2D476, 0x2D47F, 0x2D488,
    0x2D491, 0x2D49A,
};

unsigned int myPow(unsigned int x, unsigned int p)
{
    int iVar1;

    iVar1 = 1;
    for (; p != 0; p = p - 1)
    {
        if (p == 1) goto LAB_0007f320;
        iVar1 = x * iVar1;
    }
    x = 1;
LAB_0007f320:
    return iVar1 * x;
}

unsigned int mylog2(unsigned int n)
{
    MS_U32 MVar1;

    MVar1 = 0;
    while (n = n >> 1, n != 0)
    {
        MVar1 = MVar1 + 1;
    }
    return MVar1;
}

unsigned int LumxBASE2Log(unsigned int LumxBASE)
{
    MS_U32 index;
    MS_U32 base;

    base = (LumxBASE >= Log2LumxBASE[900]) ? 900 : (LumxBASE >= Log2LumxBASE[800]) ? 800 : (LumxBASE >= Log2LumxBASE[700]) ? 700 : (LumxBASE >= Log2LumxBASE[600]) ? 600 : (LumxBASE >= Log2LumxBASE[500]) ? 500 : (LumxBASE >= Log2LumxBASE[400]) ? 400 : (LumxBASE >= Log2LumxBASE[300]) ? 300 : (LumxBASE >= Log2LumxBASE[200]) ? 200 : (LumxBASE >= Log2LumxBASE[100]) ? 100 : 0;
    for (index = base; index <= base + 100; index++)
    {
        if (Log2LumxBASE[index] > LumxBASE)
            break;
    }
    if (index < 1)
        index = 1;
    if (Log2LumxBASE[index] - LumxBASE <= Log2LumxBASE[index - 1] - LumxBASE)
        return index;
    return index - 1;
}

short unsigned int AVXBASE2FNX10(unsigned int AVxBASE)
{
    MS_U16 FNx10;
    MS_U32 TempAV;

    TempAV = (AVxBASE >> 1) + Log2LumxBASE[10];
    FNx10 = LumxBASE2Log(TempAV);

    return FNx10;
}

unsigned int USEC2TVXBASE(unsigned int Usec)
{
    u32 uVar1;

    if (Usec < 1000)
    {
        return 0x4fb9f - Log2LumxBASE[Usec];
    }
    uVar1 = Usec >> 1;
    if (Usec < 10000)
    {
        uVar1 = ((u32)((u32)(0xf4240 + uVar1)) / (u32)(Usec));
        return Log2LumxBASE[uVar1];
    }
    if (Usec < 100000)
    {
        uVar1 = ((u32)(uVar1 + 10000000) / (u32)(Usec));
        return Log2LumxBASE[uVar1] - 0xd49a;
    }
    uVar1 = ((u32)(uVar1 + 100000000) / (u32)(Usec));
    return Log2LumxBASE[uVar1] - 0x1a935;
}

unsigned int TV2USEC(unsigned int TVxBASE)
{
    MS_U32 Usec;
    MS_U32 TempTV;
    MS_U32 TempUsec;

    if (TVxBASE > Log2LumxBASE[1000])
    {
        TempTV = 326559 - TVxBASE;
        Usec = LumxBASE2Log(TempTV);
    }
    else if (TVxBASE > Log2LumxBASE[100])
    {
        TempTV = TVxBASE;
        TempUsec = LumxBASE2Log(TempTV);
        Usec = (1000000 + (TempUsec >> 1)) / TempUsec;
    }
    else if (TVxBASE > Log2LumxBASE[10])
    {
        TempTV = TVxBASE + Log2LumxBASE[10];
        TempUsec = LumxBASE2Log(TempTV);
        Usec = (10000000 + (TempUsec >> 1)) / TempUsec;
    }
    else
    {
        TempTV = TVxBASE + Log2LumxBASE[100];
        TempUsec = LumxBASE2Log(TempTV);
        Usec = (100000000 + (TempUsec >> 1)) / TempUsec;
    }

    return Usec;
}

unsigned int GAIN2SVXBASE(unsigned int Gain)
{
    u32 uVar1;
    u32 uVar2;

    uVar2 = Gain * 100 + 0x200;
    uVar1 = uVar2 >> 10;
    if (uVar1 < 0x3e9)
    {
        return Log2LumxBASE[uVar1] - 0x6935;
    }
    uVar2 = uVar2 >> 0xb;
    if (uVar1 < 0x2711)
    {
        uVar1 = ((u32)((u32)(0xf4240 + uVar2)) / (u32)(uVar1));
        return 0x4926a - Log2LumxBASE[uVar1];
    }
    if (uVar1 < 0x186a1)
    {
        uVar1 = ((u32)(uVar2 + 10000000) / (u32)(uVar1));
        return 0x56704 - Log2LumxBASE[uVar1];
    }
    uVar1 = ((u32)(uVar2 + 100000000) / (u32)(uVar1));
    return 0x63b9f - Log2LumxBASE[uVar1];
}

unsigned int ISO2SVXBASE(unsigned int ISO)
{
    u32 uVar1;

    if (ISO < 0x3e9)
    {
        return Log2LumxBASE[ISO] - 0x6935;
    }
    uVar1 = ISO >> 1;
    if (ISO < 0x2711)
    {
        uVar1 = ((u32)((u32)(0xf4240 + uVar1)) / (u32)(ISO));
        return 0x4926a - Log2LumxBASE[uVar1];
    }
    if (ISO < 0x186a1)
    {
        uVar1 = ((u32)(uVar1 + 10000000) / (u32)(ISO));
        return 0x56704 - Log2LumxBASE[uVar1];
    }
    uVar1 = ((u32)(uVar1 + 100000000) / (u32)(ISO));
    return 0x63b9f - Log2LumxBASE[uVar1];
}

unsigned int SV2GAIN(unsigned int SVxBASE)
{
    MS_U32 TempSV, TempISO;

    if (SVxBASE <= 136346)
    {
        TempSV = SVxBASE + 26933;
        TempISO = LumxBASE2Log(TempSV);
        return (TempISO * 1024 + 50) / 100;
    }
    if (SVxBASE <= 190773)
    {
        TempSV = 299626 - SVxBASE;
        TempISO = LumxBASE2Log(TempSV);
        return (1024000000 / TempISO + 50) / 100;
    }
    if (SVxBASE <= 245199)
    {
        TempSV = 354052 - SVxBASE;
        TempISO = LumxBASE2Log(TempSV);
        return 102400000 / TempISO;
    }
    TempSV = 408479 - SVxBASE;
    TempISO = LumxBASE2Log(TempSV);
    return 1024000000 / TempISO;
}

int DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param)
{
    AE_WIN win[2];
    MS_S32 rc;
    MS_CAM_BOOL bEnableAE;
    MS_U8 i;
    MS_U64 nRemainder = 0;
    cam_ae_handle_t *handle = (cam_ae_handle_t *)_handle;

    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    if (input_param->AvgBlkX != 32 || input_param->AvgBlkY != 32)
    {
        win[0].u4RatioX = 1024;
        win[0].u4RatioY = 1024;
        win[0].i4CenterOffsetX = 0;
        win[0].i4CenterOffsetY = 0;
        win[0].u2NumX = handle->strAEStat.strWins[0].NumX;
        win[0].u2NumY = handle->strAEStat.strWins[0].NumY;
        if (handle->bEnableRGBIRAE)
        {
            win[1].u4RatioX = 1024;
            win[1].u4RatioY = 1024;
            win[1].i4CenterOffsetX = 0;
            win[1].i4CenterOffsetY = 0;
            win[1].u2NumX = handle->strAEStat.strWins[0].NumX;
            win[1].u2NumY = handle->strAEStat.strWins[0].NumY;
        }
        else
        {
            win[1].u4RatioX = 409;
            win[1].u4RatioY = 409;
            win[1].i4CenterOffsetX = 0;
            win[1].i4CenterOffsetY = 0;
            win[1].u2NumX = handle->strAEStat.strWins[1].NumX;
            win[1].u2NumY = handle->strAEStat.strWins[1].NumY;
        }
        handle->pAE_SetNthWin(handle, 0, win[0]);
        handle->pAE_SetNthWin(handle, 1, win[1]);
    }
    handle->strExpoVal.u4ISPGain = handle->AeInputParameter->IspGain;
    handle->strExpoVal.u4SensorGain = handle->AeInputParameter->SensorGain;
    handle->strExpoVal.u4SensorUSec = handle->AeInputParameter->Shutter;
    handle->strExpoVal.u2Fnx10 = handle->AeInputParameter->FNx10;
    handle->strExpoValShort.u4ISPGain = handle->AeInputParameter->IspGainHDR;
    handle->strExpoValShort.u4SensorGain = handle->AeInputParameter->SensorGainHDR;
    handle->strExpoValShort.u4SensorUSec = handle->AeInputParameter->ShutterHDR;
    handle->strExpoValShort.u2Fnx10 = handle->AeInputParameter->FNx10;
    handle->strExpoVal.u4PrevSensorGain = handle->AeInputParameter->SensorGain;
    handle->strExpoVal.u4PrevISPGain = handle->AeInputParameter->IspGain;
    handle->strExpoVal.u4PrevSensorUSec = handle->AeInputParameter->Shutter;
    handle->strExpoVal.u2PrevFnx10 = (handle->AeInputParameter->FNx10 < 10) ? 10 : handle->AeInputParameter->FNx10;
    handle->strExpoVal.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGain * handle->AeInputParameter->IspGain * handle->AeInputParameter->Shutter, (MS_U64)handle->AeInputParameter->FNx10 * handle->AeInputParameter->FNx10, &nRemainder);
    handle->strExpoValShort.u4PrevSensorGain = handle->AeInputParameter->SensorGainHDR;
    handle->strExpoValShort.u4PrevISPGain = handle->AeInputParameter->IspGainHDR;
    handle->strExpoValShort.u4PrevSensorUSec = handle->AeInputParameter->ShutterHDR;
    handle->strExpoValShort.u2PrevFnx10 = handle->AeInputParameter->FNx10;
    handle->strExpoValShort.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGainHDR * handle->AeInputParameter->IspGainHDR * handle->AeInputParameter->ShutterHDR, (MS_U64)handle->AeInputParameter->FNx10 * handle->AeInputParameter->FNx10, &nRemainder);
    handle->u4CurFPS = (handle->AeInputParameter->CurFPS >= 3000) ? handle->AeInputParameter->CurFPS : handle->AeInputParameter->CurFPS * 1000;
    bEnableAE = handle->AeInputParameter->tAEDebug->AE_DEBUG_ENABLE_AE;
    handle->u2DbgLevel = handle->AeInputParameter->tAEDebug->AE_DEBUG_LEVEL;
    AE_ProcessAPI(handle);
    if (handle->strFlickerEx.strParam.bEnable == MS_FALSE)
    {
        if (handle->eFlickerMode == AE_FLICKER_AUTO)
            handle->bAutoFlickerFrequencyDetection = MS_TRUE;
        if (handle->bAutoFlickerFrequencyDetection)
        {
            if (handle->u4DebandFPS == 0)
            {
                CamOsPrintf("[%s] Frame Counts = %6d, FPS - (Current,Deband) = (%6d,%6d)\n", __FUNCTION__, handle->SyncFrameCnt, handle->u4CurFPS, handle->u4DebandFPS);
                if (handle->u4CurFPS > 55000)
                {
                    handle->u4DebandFPS = 55000;
                }
                else if (handle->u4CurFPS > 27500)
                {
                    handle->u4DebandFPS = 27500;
                }
                else if (handle->u4CurFPS > 13750)
                    handle->u4DebandFPS = 13750;
            }
            handle->bOneShot = MS_TRUE;
            AE_FlickerFrequencyDetect(handle);
        }
        handle->strFlickerEx.bScoreEffective = 0;
        handle->strFlickerEx.u2Score = 50;
    }
    else
    {
        handle->strFlickerEx.bShowMessage = (handle->u2DbgLevel >> 8) & 0x1;
        AE_FlickerFrequencyDetect_RunTimeMode(handle);
    }
    handle->bOneShot = MS_FALSE;
    handle->u4DebandFPS = 0;
    rc = handle->pAE_CalLumY(handle);
    handle->i4CurBV = handle->pAE_GetBV(handle, handle->strCurExpo, handle->u4AvgYx10);
    handle->u4Targetx10 = Interp_LUT(handle->strTargetLut, handle->i4CurBV);
    handle->u4CurLVx10 = (handle->i4CurBV * 10 + 8192) / 16384 + 50;
    handle->bStable = handle->pAE_isStable(handle);
    AE_MotionDetection(handle);
    if (rc != 0 && handle->state == AE_SM_CAL && handle->error_cnt < 3)
    {
        handle->error_cnt++;
        CamOsPrintf("[%s] $$$$$$$$ Unreliable stat $$$$$$$$\n", __FUNCTION__);
        return -1;
    }
    handle->error_cnt = 0;
    switch (handle->state)
    {
        case AE_SM_START:
            AE_InitBV(handle);
            handle->bStable = 0;
            handle->bReachBoundary = 0;
            handle->pAE_SetExposure(handle, handle->strCurExpo, &handle->strExpoVal);
            handle->state = AE_SM_CAL;
            break;
        case AE_SM_CAL:
            handle->bAECalDone = MS_FALSE;
            if (bEnableAE == MS_TRUE)
                handle->pAE_ProcessAE(handle);
            handle->bAECalDone = MS_TRUE;
            break;
        case AE_SM_RESUME:
            handle->state = AE_SM_CAL;
            break;
        default:
            break;
    }
    handle->SyncFrameCnt++;
    if (handle->AeInputParameter->HDRMode == 0)
    {
        handle->strExpoValShort.u4ISPGain = handle->strExpoVal.u4ISPGain;
        handle->strExpoValShort.u4SensorGain = handle->strExpoVal.u4SensorGain;
        handle->strExpoValShort.u4SensorUSec = handle->strExpoVal.u4SensorUSec;
    }
    handle->AeOutputParameter->Change = (handle->pAE_isConverged(handle) == MS_FALSE) ? 1 : (handle->bForceReCal != MS_FALSE);
    handle->AeOutputParameter->IspGain = handle->strExpoVal.u4ISPGain;
    handle->AeOutputParameter->SensorGain = handle->strExpoVal.u4SensorGain;
    handle->AeOutputParameter->Shutter = handle->strExpoVal.u4SensorUSec;
    handle->AeOutputParameter->FNx10 = handle->strExpoVal.u2Fnx10;
    handle->AeOutputParameter->IspGainHDR = handle->strExpoValShort.u4ISPGain;
    handle->AeOutputParameter->SensorGainHDR = handle->strExpoValShort.u4SensorGain;
    handle->AeOutputParameter->ShutterHDR = handle->strExpoValShort.u4SensorUSec;
    handle->AeOutputParameter->i4BVx16384 = handle->i4CurBV;
    handle->AeOutputParameter->CurYx10 = handle->u4CurYx10;
    handle->AeOutputParameter->AvgYx10 = handle->u4AvgYx10;
    handle->AeOutputParameter->CurY1x10 = handle->u4CurY1x10;
    handle->AeOutputParameter->AvgY1x10 = handle->u4AvgY1x10;
    handle->AeOutputParameter->SceneTargetx10 = handle->u4SceneTargetx10;
    handle->AeOutputParameter->IsStable = handle->bStable;
    handle->AeOutputParameter->IsReachBoundary = handle->bReachBoundary;
    handle->AeOutputParameter->HistMaxY = handle->uHistMaxY;
    handle->AeOutputParameter->DebandFPS = handle->u4DebandFPS;
    handle->AeOutputParameter->GMBlendRatio = handle->strStrategyEx.strInfo.u2GMBlendRatio + 1;
    handle->AeOutputParameter->AeHdr_Num_BV[0] = handle->strAeHdr.u2NumOfPoints;
    for (i = 1; i < 17; i++)
        handle->AeOutputParameter->AeHdr_Num_BV[i] = handle->strAeHdr.i4X[i - 1];
    if (handle->AeInputParameter->HDRMode == 0)
    {
        if (handle->u2DbgLevel & 0x40)
            CamOsPrintf("DoAE-->Change:%02u, CurYx10:%06u, CurY1x10:%06u, Targetx10:%06u, u4BVx16384:%06d, IspGain:%06u, sensor gain:%06u, Shutter:%06u, step:%06u ns\n", handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10, handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter, handle->strExpoVal.u4HWSensorShutterStepNS);
    }
    else if (handle->u2DbgLevel & 0x40)
        CamOsPrintf("DoAE-->Change:%02u, CurYx10:%06u, CurY1x10:%06u, Targetx10:%06u, u4BVx16384:%06d, IspGain:%06u, sensor gain:%06u, Shutter:%06u, step:%06u ns, IspGainHDR:%06u, SensorGainHDR:%06u, ShutterHDR:%06u, stepHDR:%06u ns\n", handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10, handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter, handle->strExpoVal.u4HWSensorShutterStepNS, handle->AeOutputParameter->IspGainHDR, handle->AeOutputParameter->SensorGainHDR, handle->AeOutputParameter->ShutterHDR, handle->strExpoValShort.u4HWSensorShutterStepNS);
    handle->bForceReCal = MS_FALSE;
    return 0;
}

static int pAE_CalLumY(cam_ae_handle_t *handle)
{
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    u8 bVar5;
    u8 bVar6;
    u8 bVar7;
    bool bVar8;
    short sVar9;
    u8 *puVar10;
    u32 uVar11;
    u32 *puVar12;
    u16 uVar13;
    u16 uVar14;
    int iVar15;
    u32 uVar16;
    u32 uVar17;
    u32 **ppuVar18;
    AE_WIN_CFG *pAVar19;
    u32 uVar20;
    u32 uVar21;
    u16 uVar22;
    u32 uVar23;
    u32 uVar24;
    u8 *local_48;

    ppuVar18 = &(handle->strAEStat).strWins[0].pBlockCnt;
    do
    {
        iVar15 = (int)(short)(u16)((AE_WIN_CFG *)(ppuVar18 + -0x14))->NumX * (int)(short)(u16)*(u8 *)((int)ppuVar18 + -0x4f);
        if (iVar15 != 0)
            __memzero(*ppuVar18,iVar15 * 4);
        iVar15 = (int)(short)(u16)((AE_WIN_CFG *)(ppuVar18 + -0x14))->NumX * (int)(short)(u16)*(u8 *)((int)ppuVar18 + -0x4f);
        if (iVar15 != 0)
            __memzero(ppuVar18[1],iVar15 * 4);
    } while ((handle->AeInputParameter->avgs1 != NULL) && (ppuVar18 = ppuVar18 + 0x18, ppuVar18 != (u32 **)((handle->strAEStat).u4Hist[0] + 0x14)));
    __memzero((handle->strAEStat).u4Hist + 1,0x200);
    puVar12 = (handle->strAEStat).u4Hist[0] + 0x7f;
    for (iVar15 = 0; iVar15 < 0x80; iVar15++)
    {
        puVar12++;
        *puVar12 = (u32)*(handle->AeInputParameter->hist1->u2HistY + iVar15);
    }
    AE_FindHistInfo(handle);
    puVar10 = (handle->strAEStat).strWins[0].StepX;
    iVar15 = 0;
    while ( true )
    {
        bVar5 = ((AE_WIN_CFG *)(puVar10 + -6))->NumX;
        sVar9 = 0;
        bVar6 = puVar10[-5];
        for (uVar14 = 0; uVar16 = uVar14, uVar16 < bVar6; uVar14 = uVar14 + 1)
        {
            local_48 = puVar10;
            for (uVar22 = 0; uVar22 < bVar5; uVar22 = uVar22 + 1)
            {
                uVar13 = uVar22 + sVar9;
                bVar2 = *local_48;
                local_48++;
                bVar7 = *local_48;
                bVar3 = (handle->strAEStat).strWins[iVar15].StepY[uVar16 + 1];
                for (bVar4 = (handle->strAEStat).strWins[iVar15].StepY[uVar16]; uVar20 = bVar2, bVar4 < bVar3; bVar4 = bVar4 + 1)
                {
                    for (; uVar20 < bVar7; uVar20 = uVar20 + 1 & 0xff)
                    {
                        uVar23 = (*(&handle->AeInputParameter))->AvgBlkX;
                        (*(u32 **)(puVar10 + 0x4a))[uVar13] = (*(u32 **)(puVar10 + 0x4a))[uVar13] + 1;
                        (*(u32 **)(puVar10 + 0x4e))[uVar13] = (*(u32 **)(puVar10 + 0x4e))[uVar13] + (u32)((iVar15 == 0) ? (*(&handle->AeInputParameter))->avgs : (*(&handle->AeInputParameter))->avgs1)[(int)(short)uVar23 * (u32)bVar4 + uVar20 & 0xffff].y;
                    }
                }
            }
            sVar9 += bVar5;
        }
        if (((*(&handle->AeInputParameter))->avgs1 == NULL) || (puVar10 = puVar10 + 0x60, iVar15 != 0))
            break;
        iVar15 = 1;
    }
    pAVar19 = (handle->strAEStat).strWins;
    bVar8 = false;
    while ( true )
    {
        bVar5 = pAVar19->NumX;
        uVar20 = 0;
        pAVar19->u4AvgYx10 = 0;
        uVar23 = 0;
        bVar6 = pAVar19->NumY;
        pAVar19->u4WghtYx10 = 0;
        for (uVar16 = 0; (uVar16 & 0xffff) < bVar6; uVar16 = uVar16 + 1)
        {
            for (uVar17 = 0; (uVar17 & 0xffff) < bVar5; uVar17 = uVar17 + 1)
            {
                uVar21 = (uVar17 & 0xffff) + uVar20 & 0xffff;
                uVar24 = bVar8 ? 1 : handle->uWghts[(handle->strAEStat).eWinWght][uVar17 + uVar16 * 0x20];
                uVar23 += uVar24;
                uVar14 = pAVar19->pBlockCnt[uVar21];
                uVar11 = uVar14;
                if (uVar11 != 0)
                {
                    uVar11 = (uVar11 == 1) ? pAVar19->pLumYSum[uVar21] * 10 : ((pAVar19->pLumYSum[uVar21] * 10 + (uVar14 >> 1)) / (uVar11));
                    uVar11 &= 0xffff;
                    pAVar19->pSortedLumYx10[uVar21] = uVar11;
                    pAVar19->u4WghtYx10 = uVar24 * uVar11 + pAVar19->u4WghtYx10;
                    pAVar19->u4AvgYx10 += uVar11;
                    pAVar19->pLumYx10[uVar21] = uVar11;
                }
            }
            uVar20 += bVar5 & 0xffff;
        }
        if (uVar23 != 0)
        {
            uVar16 = ((pAVar19->u4WghtYx10 + (uVar23 >> 1)) / (uVar23));
            pAVar19->u4WghtYx10 = uVar16;
        }
        *(u16 *)((char *)&local_48 + 0) = (u16)bVar6;
        uVar16 = (short)(bVar5) * (short)local_48;
        if (uVar16 != 0)
        {
            uVar20 = ((pAVar19->u4AvgYx10 + (uVar16 >> 1)) / (uVar16));
            pAVar19->u4AvgYx10 = uVar20;
        }
        sort(pAVar19->pSortedLumYx10,uVar16,4,compare,NULL);
        if ((handle->AeInputParameter->avgs1 == NULL) || (pAVar19 = pAVar19 + 1, bVar8))
            break;
        bVar8 = true;
    }
    handle->u4CurYx10 = (handle->strAEStat).strWins[0].u4WghtYx10;
    handle->u4AvgYx10 = (handle->strAEStat).strWins[0].u4AvgYx10;
    handle->u4CurY1x10 = (handle->strAEStat).strWins[1].u4WghtYx10;
    handle->u4AvgY1x10 = (handle->strAEStat).strWins[1].u4AvgYx10;
    uVar16 = (*handle->pAE_CalSortYByPcent)(handle,1,MS_TRUE,0x23);
    handle->u2BTofCurY1x10 = uVar16;
    return 0;
}

int pAE_GetBV(cam_ae_handle_t *handle, AE_APEX_EXPO strExpo, unsigned int u4AvgYx10)
{
    return (handle->strCaliData).i4BVOffset + ((strExpo.i4AVxBASE + strExpo.i4TVxBASE) - (strExpo.i4SSVxBASE + strExpo.i4DSVxBASE)) + Log2LumxBASE[u4AvgYx10] + -0x23819;
}

unsigned int pAE_GetLV(cam_ae_handle_t *handle, AE_APEX_EXPO expo)
{
    AE_APEX_EXPO AVar1;
    AE_APEX_EXPO AVar2;
    AE_APEX_EXPO AVar3;
    u64 uVar4;
    int iVar5;
    u32 uVar6;
    int iVar7;

    AVar1.i4SSVxBASE = expo.i4SSVxBASE;
    AVar1.i4TVxBASE = expo.i4TVxBASE;
    AVar1.i4DSVxBASE = expo.i4DSVxBASE;
    uVar4 = *(u64 *)((char *)&expo + 12);
    AVar1.i4AVxBASE = (int)uVar4;
    AVar1.i4BVxBASE = (int)((u64)uVar4 >> 0x20);
    iVar5 = (*handle->pAE_GetBV)(handle,AVar1,handle->u4AvgYx10);
    if ((iVar5 + 0x14000) * 10 + 0x2000 < 0x324000)
    {
        AVar2.i4SSVxBASE = expo.i4SSVxBASE;
        AVar2.i4TVxBASE = expo.i4TVxBASE;
        AVar2.i4DSVxBASE = expo.i4DSVxBASE;
        AVar2.i4AVxBASE = (int)uVar4;
        AVar2.i4BVxBASE = (int)((u64)uVar4 >> 0x20);
        iVar5 = (*handle->pAE_GetBV)(handle,AVar2,handle->u4AvgYx10);
        if ((iVar5 + 0x14000) * 10 + 0x2000 < -0x3fff)
        {
            uVar6 = 0;
        }
        else
        {
            AVar3.i4SSVxBASE = expo.i4SSVxBASE;
            AVar3.i4TVxBASE = expo.i4TVxBASE;
            AVar3.i4DSVxBASE = expo.i4DSVxBASE;
            AVar3.i4AVxBASE = (int)uVar4;
            AVar3.i4BVxBASE = (int)((u64)uVar4 >> 0x20);
            iVar5 = (*handle->pAE_GetBV)(handle,AVar3,handle->u4AvgYx10);
            iVar7 = (iVar5 + 0x14000) * 10;
            iVar5 = iVar7 + 0x2000;
            if (iVar5 < 0)
            {
                iVar5 = iVar7 + 0x5fff;
            }
            uVar6 = iVar5 >> 0xe;
        }
    }
    else
    {
        uVar6 = 200;
    }
    return uVar6;
}

int pAE_ProcessAE(cam_ae_handle_t *handle)
{
    INTP_LUT strLUT;
    INTP_LUT strLUT_00;
    INTP_LUT strLUT_01;
    u16 uVar2;
    u16 uVar7;
    u16 uVar12;
    MS_S32 MVar16;
    MS_S32 MVar17;
    MS_U32 MVar18;
    MS_S32 MVar20;
    u32 uVar21;
    MS_S32 MVar22;
    MS_S32 MVar23;
    MS_S32 MVar24;
    MS_S32 MVar27;
    MS_S32 MVar28;

    MVar16 = (&handle->strCurExpo)->i4TVxBASE;
    MVar22 = (handle->strCurExpo).i4SSVxBASE;
    MVar24 = (handle->strCurExpo).i4DSVxBASE;
    MVar27 = (handle->strCurExpo).i4AVxBASE;
    MVar28 = (handle->strCurExpo).i4BVxBASE;
    MVar17 = (handle->strPreExpo).i4AVxBASE;
    MVar23 = (handle->strPreExpo).i4BVxBASE;
    MVar18 = (*handle->pAE_CheckLinearity)(handle,handle->strPreExpo,*(&handle->strCurExpo),handle->AeInputParameter->PreCurYx10,handle->u4CurYx10);
    handle->u4LinearityDeltaEV = MVar18;
    if ((handle->strStrategyEx).strParam.bEnable == MS_TRUE)
    {
        (*handle->pAE_StrategyEX_GetSceneTarget)(handle);
    }
    else
    {
        *(u16 *)((char *)&strLUT + 2) = uVar7;
        MVar20 = Interp_LUT(handle->strTargetWeightingByLinearityLUT,MVar18);
        if (handle->bOneShot != MS_FALSE)
        {
            MVar18 = (*handle->pAE_GetSceneTarget)(handle);
        }
        else
        {
            MVar18 = (*handle->pAE_GetSceneTarget)(handle);
            MVar18 = MVar20 * MVar18 + (0x400 - MVar20) * handle->u4SceneTargetx10 + 0x200 >> 10;
        }
        handle->u4SceneTargetx10 = MVar18;
    }
    (*handle->pAE_StrategyEX_GetGMBlendRatio)(handle);
    handle->u4EVTargetx10 = handle->u4SceneTargetx10;
    if (handle->i4EVComp != 0)
    {
        *(u16 *)((char *)&strLUT_00 + 2) = uVar2;
        MVar16 = Interp_LUT(handle->EVLUT,((int)(handle->i4EVComp << 0xe) / (int)(handle->u4EVCompGrad)));
        handle->i4EVCompValue = MVar16;
        handle->u4EVTargetx10 = (MVar16 * handle->u4SceneTargetx10 + 0x32) / 100;
    }
    if (((*handle->pAE_CheckTimeBuffer)(handle)) == MS_TRUE)
    {
        if (((*handle->pAE_isConverged)(handle)) != MS_FALSE && handle->bForceReCal == MS_FALSE)
        {
            MVar16 = (handle->strCurExpo).i4SSVxBASE;
            MVar17 = (handle->strCurExpo).i4DSVxBASE;
            MVar22 = (handle->strCurExpo).i4AVxBASE;
            (handle->strPreExpo).i4TVxBASE = (&handle->strCurExpo)->i4TVxBASE;
            (handle->strPreExpo).i4SSVxBASE = MVar16;
            (handle->strPreExpo).i4DSVxBASE = MVar17;
            (handle->strPreExpo).i4AVxBASE = MVar22;
            (handle->strPreExpo).i4BVxBASE = (handle->strCurExpo).i4BVxBASE;
            (handle->strAETimeBuffer).u4StableY = handle->u4CurYx10;
            (handle->strAETimeBuffer).u4UnStableCount = 0;
            if (handle->bConverged == 0)
            {
                handle->bConverged = 1;
                handle->u4StableCnt = 0;
            }
            else
            {
                MVar18 = handle->u4StableCnt;
                if (MVar18 == 2)
                    memcpy((handle->strStabilizer).strInfo.strRefAEStatis,handle->AeInputParameter->avgs, handle->AeInputParameter->AvgBlkX * handle->AeInputParameter->AvgBlkY * 4);
                handle->u4StableCnt = MVar18 + 1;
            }
        }
        else
        {
            (*handle->pAE_CalPvExpo)(handle,(&handle->strCurExpo),(&handle->strNextExpo));
            MVar16 = (handle->strNextExpo).i4AVxBASE;
            MVar17 = (handle->strNextExpo).i4BVxBASE;
            (*handle->pAE_SetExposure)(handle,*(&handle->strNextExpo),&handle->strExpoVal);
            if (handle->AeInputParameter->HDRMode != 0)
            {
                (*handle->pAE_CalPvExpoShort)(handle,&handle->strNextExpoShort);
                if ((handle->eExpMode != AE_MODE_M) && (handle->AeInputParameter->HDRMode == 2))
                {
                    (handle->strExpoValShort).u4SensorGain = (handle->strExpoVal).u4SensorGain;
                    (handle->strExpoValShort).u4ISPGain = (handle->strExpoVal).u4ISPGain;
                    MVar18 = (handle->strExpoVal).u4SensorUSec;
                    *(u16 *)((char *)&strLUT_01 + 2) = uVar12;
                    uVar21 = Interp_LUT(handle->strAeHdr,(handle->strExpoVal).u4TotalGain);
                    uVar21 = ((u32)(MVar18 << 10) / (u32)(uVar21));
                    (handle->strExpoValShort).u4SensorUSec = uVar21;
                }
                (*handle->pAE_SetExposure)(handle,handle->strNextExpoShort,&handle->strExpoValShort);
            }
            if (handle->u2DbgLevel & 0x2)
                CamOsPrintf("[%s] Cur:%d/%d/%d/%d/%d, Next:%d/%d/%d/%d/%d\n", __FUNCTION__, (&handle->strCurExpo)->i4TVxBASE, (handle->strCurExpo).i4SSVxBASE,
                            handle->strCurExpo.i4DSVxBASE, handle->strCurExpo.i4AVxBASE, handle->strCurExpo.i4BVxBASE, handle->strNextExpo.i4TVxBASE,
                            handle->strNextExpo.i4SSVxBASE, handle->strNextExpo.i4DSVxBASE, handle->strNextExpo.i4AVxBASE, handle->strNextExpo.i4BVxBASE);
            MVar16 = (handle->strNextExpo).i4SSVxBASE;
            MVar17 = (handle->strNextExpo).i4DSVxBASE;
            MVar22 = (handle->strNextExpo).i4AVxBASE;
            (&handle->strCurExpo)->i4TVxBASE = (&handle->strNextExpo)->i4TVxBASE;
            (handle->strCurExpo).i4SSVxBASE = MVar16;
            (handle->strCurExpo).i4DSVxBASE = MVar17;
            (handle->strCurExpo).i4AVxBASE = MVar22;
            (handle->strCurExpo).i4BVxBASE = (handle->strNextExpo).i4BVxBASE;
            handle->bConverged = 0;
        }
    }
    else
        (handle->strAETimeBuffer).u4UnStableCount = (handle->strAETimeBuffer).u4UnStableCount + 1;
    return 0;
}

static unsigned int pAE_StrategyEX_GetToneY(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strBTPercentx10, handle->i4CurBV);

    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2BTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurBTThdY = strHistSpec->u4FinalBin;

    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4InputBins = 128;
    strHistSpec->u4OutputBins = 256;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_DARK;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strDTPercentx10, handle->i4CurBV);

    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2DTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurDTThdY = strHistSpec->u4FinalBin;

    return 0;
}

static unsigned int pAE_StrategyEX_GetCntPcntx10(cam_ae_handle_t *handle)
{
    MS_U32 *pHist = handle->strHistSpec.pHist;
    MS_U16 BTCntPcntx10 = 0, DTCntPcntx10 = 0;
    MS_U8 i;
    MS_U16 u2BTThdY = Interp_LUT(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = Interp_LUT(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);

    u2BTThdY = u2BTThdY >> 1;
    u2DTThdY = u2DTThdY >> 1;
    for (i = 127; i >= u2BTThdY; i--)
        BTCntPcntx10 += pHist[i];
    handle->strStrategyEx.strInfo.u2BTCntPcntx10 = BTCntPcntx10 * 1000 / 33909;
    for (i = 0; i <= u2DTThdY; i++)
        DTCntPcntx10 += pHist[i];
    handle->strStrategyEx.strInfo.u2DTCntPcntx10 = DTCntPcntx10 * 1000 / 33909;
    if (handle->u2DbgLevel & 0x800)
    {
        CamOsPrintf("[BTThdY, BTCntPcntx10, DTThdY, DTCntPcntx10] = [%lu, %lu, %lu, %lu]\n", u2BTThdY, handle->strStrategyEx.strInfo.u2BTCntPcntx10, u2DTThdY, handle->strStrategyEx.strInfo.u2DTCntPcntx10);
        return 0;
    }
    return 0;
}

static unsigned int pAE_StrategyEX_GetGMBlendRatio(cam_ae_handle_t *handle)
{
    MS_S32 i;

    for (i = 3; i > 0; i--)
    {
        handle->u2GMBlendRatioBuffer[i] = handle->u2GMBlendRatioBuffer[i - 1];
    }

    if (handle->strStrategyEx.strParam.bEnable == MS_TRUE)
    {
        if (handle->u4SceneTargetx10 > handle->u4Targetx10)
        {
            handle->u2GMBlendRatioBuffer[0] = 512 + ((handle->u4SceneTargetx10 - handle->u4Targetx10) * 512 + (handle->strStrategyEx.u2MaxOffsetUp >> 1))
                                                    / handle->strStrategyEx.u2MaxOffsetUp;
        }
        else if (handle->u4SceneTargetx10 < handle->u4Targetx10)
        {
            handle->u2GMBlendRatioBuffer[0] = 512 - ((handle->u4Targetx10 - handle->u4SceneTargetx10) * 512 + (handle->strStrategyEx.u2MaxOffsetDown >> 1))
                                                    / handle->strStrategyEx.u2MaxOffsetDown;
        }
        else
        {
            handle->u2GMBlendRatioBuffer[0] = 512;
        }

        if (handle->u2DbgLevel & 0x800)
        {
            CamOsPrintf("[GMRatio, SceneTarget, Target, MaxUp, MaxDown] = [%lu, %lu, %lu, %lu, %lu]\n",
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

static unsigned int pAE_StrategyEX_GetSceneTarget(cam_ae_handle_t *handle)
{
    u32 uDTtarget;
    u32 uVar31;
    u32 uVar32;
    u32 uVar33;
    u32 uVar34;
    int iVar35;
    u32 b;
    int iVar36;
    MS_S32 MVar37;
    MS_S32 MVar38;
    u32 b_00;
    u32 uVar39;
    u32 b_01;

    MVar37 = handle->i4CurBV;
    uVar31 = Interp_LUT((handle->strStrategyEx).strParam.strBTThdY,MVar37);
    MVar37 = handle->i4CurBV;
    uVar32 = Interp_LUT((handle->strStrategyEx).strParam.strDTThdY,MVar37);
    MVar37 = handle->i4CurBV;
    uVar33 = Interp_LUT((handle->strStrategyEx).strParam.strBTTargetx10,MVar37);
    MVar37 = handle->i4CurBV;
    uVar34 = Interp_LUT((handle->strStrategyEx).strParam.strDTTargetx10,MVar37);
    MVar37 = handle->i4CurBV;
    MVar37 = Interp_LUT((handle->strStrategyEx).strParam.strUpperBound,MVar37);
    MVar38 = handle->i4CurBV;
    MVar38 = Interp_LUT((handle->strStrategyEx).strParam.strLowerBound,MVar38);
    iVar36 = MVar37 + handle->u4Targetx10;
    iVar35 = handle->u4Targetx10 - MVar38;
    if (0x9f5 < iVar36)
        iVar36 = 0x9f6;
    if (iVar35 < 10)
        iVar35 = 10;
    (handle->strStrategyEx).strInfo.u2UpperLimitTargetx10 = (MS_U16)iVar36;
    (handle->strStrategyEx).strInfo.u2LowerLimitTargetx10 = (MS_U16)iVar35;
    (*handle->pAE_StrategyEX_GetToneY)(handle);
    b = (handle->strStrategyEx).strInfo.u2BTYx10;
    uVar39 = (handle->strStrategyEx).strInfo.u2DTYx10;
    b_01 = (handle->strStrategyEx).uCurBTThdY;
    b_00 = (handle->strStrategyEx).uCurDTThdY;
    (*handle->pAE_StrategyEX_GetCntPcntx10)(handle);
    if ((handle->strStrategyEx).strParam.eMode == AE_STGY_MODE_TARGET)
    {
        if (b == 0)
            b = 1;
        b_00 = uVar39;
        if (uVar39 == 0)
            b_00 = 1;
        uVar31 = ((handle->u4CurYx10 * (uVar33 & 0xffff) + (b >> 1)) / (b));
        uVar32 = handle->u4CurYx10 * (uVar34 & 0xffff) + (b_00 >> 1);
    }
    else
    {
        if (b_01 == 0)
            b_01 = 1;
        if (b_00 == 0)
            b_00 = 1;
        uVar31 = ((handle->u4CurYx10 * (uVar31 & 0xffff) + (b_01 >> 1)) / (b_01));
        uVar32 = handle->u4CurYx10 * (uVar32 & 0xffff) + (b_00 >> 1);
    }
    uVar32 = ((uVar32) / (b_00));
    uDTtarget = uVar32;
    uVar33 = handle->u4Targetx10;
    if ((handle->strStrategyEx).strParam.ePriority == AE_STGY_PRIORITY_DARKTONE)
    {
        if (uVar32 >= uVar33 || uVar32 > uVar31)
        {
            handle->u4SceneTargetx10 = uVar32;
        }
        else
            handle->u4SceneTargetx10 = (uVar33 < uVar31) ? uVar33 : uVar31;
    }
    else if (uVar33 >= uVar31 || uVar32 > uVar31)
    {
        handle->u4SceneTargetx10 = uVar31;
    }
    else
        handle->u4SceneTargetx10 = (uVar32 >= uVar33) ? uVar32 : uVar33;
    uVar33 = handle->u4SceneTargetx10;
    uVar32 = (handle->strStrategyEx).strInfo.u2UpperLimitTargetx10;
    if ((uVar33 <= uVar32) && (uVar32 = (handle->strStrategyEx).strInfo.u2LowerLimitTargetx10, uVar32 < uVar33))
        uVar32 = uVar33;
    handle->u4SceneTargetx10 = uVar32;
    if (!(handle->u2DbgLevel & 0x800))
        return 0;
    CamOsPrintf("[FinalTarget, BTtarget, DTtarget] = [%lu, %lu, %lu]\n", uVar32, uVar31, uDTtarget);
    return 0;
}

static unsigned int pAE_GetSceneTarget(cam_ae_handle_t *handle)
{
    AE_STRATEGY AVar1;
    char *pcVar2;
    char *pcVar3;
    AE_EXP_MODE AVar4;
    u32 a4;
    u32 a6;
    u32 a7;
    u32 a8;
    u32 a9;
    u32 a10;
    int iVar5;
    u32 uVar6;
    u32 uVar7;

    uVar6 = handle->u4Targetx10;
    (*handle->pAE_GetSceneDynamicRange)(handle);
    if ((handle->strStrategyParam).eStrategy == AE_STGY_AUTO)
    {
        if ((handle->strToneBalance).bEnable != MS_TRUE)
        {
            return uVar6;
        }
        (*handle->pAE_GetToneBalanceTarget)(handle);
        uVar6 = (handle->strToneBalance).u4StsFinalTarget;
        if (handle->SyncFrameCnt == 0)
        {
            return uVar6;
        }
        if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
        {
            CamOsPrintf( "================s=================================================================================\n" );
        }
        if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
        {
            AVar4 = handle->eExpMode;
            if (AVar4 == AE_MODE_A)
            {
                pcVar3 = "AUTO";
            }
            else if (AVar4 == AE_MODE_AV)
            {
                pcVar3 = "AV";
            }
            else if (AVar4 == AE_MODE_SV)
            {
                pcVar3 = "SV";
            }
            else
            {
                pcVar3 = "MANUAL";
                if (AVar4 == AE_MODE_TV)
                {
                    pcVar3 = "TV";
                }
            }
            AVar1 = (handle->strStrategyParam).eStrategy;
            if (AVar1 == AE_STGY_BRIGHTTONE)
            {
                pcVar2 = "BRIGHTTONE";
            }
            else if (AVar1 == AE_STGY_DARKTONE)
            {
                pcVar2 = "DARKTONE";
            }
            else
            {
                pcVar2 = "AUTO";
            }
            uVar7 = (handle->strSceneDR).u4DR;
            CamOsPrintf("[%24s] AEMode:%6s, Scene:%d, Stgy:%10s, AvgYx10/CurYx10/SceneTargetx10/Lnty, %4u,%4u,%4u,%4u\n%26s BV(LVx10):%6u(%2u), DR:%6u(%5u) %4u(P:%4u)(BlkY:%4u),%4u(P:%4u)(BlkY:%4u)\n%26s HistType:%d, Final:%2u\n%26s Strength:%4u, Sensitivity:%4u\n" ,__FUNCTION__,pcVar3,handle->eScene,pcVar2,handle->u4AvgYx10, handle->u4CurYx10,uVar6,handle->u4LinearityDeltaEV,"",handle->i4CurBV, handle->u4CurLVx10,uVar7,uVar7 * 1000 >> 0xe,(handle->strSceneDR).u4StsBTYx10, (handle->strSceneDR).u4StsBrightPcent,(handle->strSceneDR).u4StsBTBlockYx10, (handle->strSceneDR).u4StsDTYx10,(handle->strSceneDR).u4StsDarkPcent, (handle->strSceneDR).u4StsDTBlockYx10,"",handle->eHistType, (handle->strToneBalance).u4StsFinalTarget,"",(handle->strToneBalance).u4Strength, (handle->strToneBalance).u4Sensitivity);
        }
        if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
        {
            CamOsPrintf("%26s BT, P:%u, BVProb:%u, [BlkWght:%u,BlkY:%u,HistY:%u, WghtY:%u],Tg:%u, Final:%u\n%26s MT, HistY:%u,Tg:%u,Final:%u \n%26s DT, P:%u,[Wght:%u/BlkY:%u/HistY:%u/WghtY:%u],Tg:%u,Final:%u\n" ,"",(handle->strToneBalance).strBrightTone.u4StsPcent, (handle->strToneBalance).u4StsBTBVProb, (handle->strToneBalance).u4BTBlockYWeighting, (handle->strToneBalance).u4StsBTBlockYx10, (handle->strToneBalance).strBrightTone.u4CurYx10, (handle->strToneBalance).u4StsBTWghtYx10, (handle->strToneBalance).strBrightTone.u4StsTargetx10, (handle->strToneBalance).u4StsBTTargetx10,"", (handle->strToneBalance).strMidTone.u4CurYx10, (handle->strToneBalance).strMidTone.u4StsTargetx10, (handle->strToneBalance).u4StsMTTargetx10,"", (handle->strToneBalance).strDarkTone.u4StsPcent, (handle->strToneBalance).u4DTBlockYWeighting, (handle->strToneBalance).u4StsDTBlockYx10, (handle->strToneBalance).strDarkTone.u4CurYx10, (handle->strToneBalance).u4StsDTDarkWghtYx10 + 2 >> 2, (handle->strToneBalance).strDarkTone.u4StsTargetx10, (handle->strToneBalance).u4StsDTTargetx10);
        }
        if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
        {
            CamOsPrintf("%26s DefaulTarget/MTDTUpper/Upper/Lower:%u/%u/%u/%u\n","",handle->u4Targetx10, (handle->strToneBalance).u4StsMTDTTargetUpperx10,handle->u4UpperTargetx10, handle->u4LowerTargetx10);
        }
        goto LAB_0007d6cc;
    }
    uVar6 = (*handle->pAE_GetStrategyBTDT)(handle);
    if (handle->SyncFrameCnt == 0)
    {
        return uVar6;
    }
    if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
    {
        CamOsPrintf( "================s=================================================================================\n" );
    }
    if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
    {
        AVar4 = handle->eExpMode;
        if (AVar4 == AE_MODE_A)
        {
            pcVar3 = "AUTO";
        }
        else if (AVar4 == AE_MODE_AV)
        {
            pcVar3 = "AV";
        }
        else if (AVar4 == AE_MODE_SV)
        {
            pcVar3 = "SV";
        }
        else
        {
            pcVar3 = "MANUAL";
            if (AVar4 == AE_MODE_TV)
            {
                pcVar3 = "TV";
            }
        }
        AVar1 = (handle->strStrategyParam).eStrategy;
        if (AVar1 == AE_STGY_BRIGHTTONE)
        {
            pcVar2 = "BRIGHTTONE";
        }
        else if (AVar1 == AE_STGY_DARKTONE)
        {
            pcVar2 = "DARKTONE";
        }
        else
        {
            pcVar2 = "AUTO";
        }
        CamOsPrintf("[%24s] AEMode:%6s, Scene:%d, Stgy:%10s, AvgYx10/CurYx10/SceneTargetx10/Lnty, %u,%u,%u,%u\n%26s BV(LVx10):%6u(%2u), HistType:%d, Final:%4u,\n" ,__FUNCTION__,pcVar3,handle->eScene,pcVar2,handle->u4AvgYx10, handle->u4CurYx10,uVar6,handle->u4LinearityDeltaEV,"",handle->i4CurBV, handle->u4CurLVx10,handle->eHistType,(handle->strStrategyBTDT).u4StsFinalTarget);
    }
    AVar1 = (handle->strStrategyParam).eStrategy;
    if (AVar1 == AE_STGY_BRIGHTTONE)
    {
        if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
        {
            a4 = (handle->strStrategyParam).u4Weighting;
            pcVar3 = "%26s Strength:%4u, Sensitivity:%4u, Weighting:%4u\n%26s P:%4u, TgY:%4u, HistY:%4u, BT Tg:%4u, Final:%4u\n" ;
            a6 = (handle->strStrategyBTDT).strBrightTone.u4StsPcent;
            a7 = (handle->strStrategyBTDT).strBrightTone.u4StsTargetx10;
            a8 = (handle->strStrategyBTDT).strBrightTone.u4CurYx10;
            a9 = (handle->strStrategyBTDT).u4BTFinalTarget;
            a10 = (handle->strStrategyBTDT).u4StsFinalTarget;
            uVar7 = (handle->strStrategyBTDT).u4BTStrength;
            iVar5 = 0x2b68;
LAB_0007d6a8:
            CamOsPrintf(pcVar3,"",uVar7,*(u32 *)((int)&handle->pAE_CalLumY + iVar5),a4,"",a6,a7,a8,a9,a10 );
        }
    }
    else if ((AVar1 == AE_STGY_DARKTONE) && ((int)((u32)handle->u2DbgLevel << 0x1d) < 0))
    {
        a4 = (handle->strStrategyParam).u4Weighting;
        pcVar3 = "%26s Strength:%4u, Sensitivity:%4u, Weighting:%4u\n%26s P:%4u, TgY:%4u, HistY:%4u, Tg:%4u, Final:%4u\n" ;
        a6 = (handle->strStrategyBTDT).strDarkTone.u4StsPcent;
        a7 = (handle->strStrategyBTDT).strDarkTone.u4StsTargetx10;
        a8 = (handle->strStrategyBTDT).strDarkTone.u4CurYx10;
        a9 = (handle->strStrategyBTDT).u4DTFinalTarget;
        a10 = (handle->strStrategyBTDT).u4StsFinalTarget;
        uVar7 = (handle->strStrategyBTDT).u4DTStrength;
        iVar5 = 0x2c98;
        goto LAB_0007d6a8;
    }
    if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
    {
        CamOsPrintf("%26s DefaulTarget/Upper/Lower:%4u/%4u/%4u\n","",handle->u4Targetx10, handle->u4UpperTargetx10,handle->u4LowerTargetx10);
    }
LAB_0007d6cc:
    if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
    {
        CamOsPrintf( "================e=================================================================================\n" );
    }
    if ((int)((u32)handle->u2DbgLevel << 0x1d) < 0)
    {
        CamOsPrintf("[%24s] --e-- %u\n\n",__FUNCTION__,handle->u4SceneTargetx10);
    }
    return uVar6;
}

static int pAE_GetSceneDynamicRange(cam_ae_handle_t *handle)
{
    MS_U32 u4BrightWghtY, u4DarkWghtY;
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    strHistSpec->bSkip = MS_FALSE;
    handle->strSceneDR.u4StsBrightPcent = Interp_LUT(handle->strSceneDR.strBrightPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strSceneDR.u4StsBrightPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strSceneDR.u4StsBTYx10 = strHistSpec->u4AvgYx10;
    handle->strSceneDR.u4StsBTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_TRUE, handle->strSceneDR.u4StsBrightPcent);
    u4BrightWghtY = (handle->strSceneDR.u4BTSortBlockYWeighting * handle->strSceneDR.u4StsBTBlockYx10 + (1024 - handle->strSceneDR.u4BTSortBlockYWeighting) * handle->strSceneDR.u4StsBTYx10 + 512) >> 10;
    strHistSpec->eStartPoint = AE_TONE_DARK;
    handle->strSceneDR.u4StsDarkPcent = Interp_LUT(handle->strSceneDR.strDarkPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strSceneDR.u4StsDarkPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strSceneDR.u4StsDTYx10 = strHistSpec->u4AvgYx10;
    handle->strSceneDR.u4StsDTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_FALSE, handle->strSceneDR.u4StsDarkPcent);
    u4DarkWghtY = (handle->strSceneDR.u4DTSortBlockYWeighting * handle->strSceneDR.u4StsDTBlockYx10 + (1024 - handle->strSceneDR.u4DTSortBlockYWeighting) * handle->strSceneDR.u4StsDTYx10 + 512) >> 10;
    if (u4DarkWghtY == 0)
        u4DarkWghtY = 1;
    handle->strSceneDR.u4DR = (u4BrightWghtY << 14) / u4DarkWghtY;
    if (handle->SyncFrameCnt)
    {
        if (handle->u2DbgLevel & 0x4)
        {
            CamOsPrintf("[%24s] u4BrightWghtY:%u, u4DarkWghtY:%u\n", __FUNCTION__, u4BrightWghtY, u4DarkWghtY);
            return 0;
        }
        return 0;
    }
    return 0;
}

static unsigned int pAE_GetToneBalanceTarget(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;
    MS_S32 i;
    MS_U32 u4MinBTPcent = 10;
    MS_U32 u4MinBTTarget = handle->u4Targetx10;
    MS_U32 u4ModifyMaxBTTargetByBV;
    MS_U32 u4ModGain;
    MS_U32 u4StsBTDRTargetx10;
    INTP_LUT strModifiedBTPcent;
    MS_U32 u4MaxMTPcent = 900;
    MS_U32 u4MinMTTarget = 4;
    INTP_LUT strModifiedMTPcent;
    INTP_LUT strModifiedMTTarget;
    MS_U32 u4MaxDTPcent = 900;
    MS_U32 u4MinDTTarget = 4;
    INTP_LUT strModifiedDTPcent;
    INTP_LUT strModifiedDTTarget;
    MS_U32 u4MTTarget;
    MS_U32 u4Min;
    MS_U32 u4Max;
    MS_S32 i4OffsetLower;
    MS_S32 i4OffsetUpper;

    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strBrightTone.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strBrightTone.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strBrightTone.bSkip;
    memcpy(&strModifiedBTPcent, &handle->strToneBalance.strBrightTone.strTotalPcentByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedBTPcent.u2NumOfPoints; i++)
        strModifiedBTPcent.i4Y[i] = Interp(0, 1024, strModifiedBTPcent.i4Y[i], u4MinBTPcent, handle->strToneBalance.u4Sensitivity);
    handle->strToneBalance.strBrightTone.u4StsPcent = Interp_LUT(strModifiedBTPcent, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strBrightTone.u4StsPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strToneBalance.u4StsBTBVProb = Interp_LUT(handle->strToneBalance.strBTTargetByBV, handle->i4CurBV);
    u4ModifyMaxBTTargetByBV = Interp(0, 1024, handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints - 1], handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[0], handle->strToneBalance.u4StsBTBVProb);
    u4ModGain = (u4ModifyMaxBTTargetByBV << 10) / ((handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints - 1] < 1) ? 1 : handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints - 1]);
    if (u4ModGain > 1024)
        u4ModGain = 1024;
    u4StsBTDRTargetx10 = Interp_LUT(handle->strToneBalance.strBrightTone.strTargetByLUT, handle->strSceneDR.u4DR);
    u4StsBTDRTargetx10 = (u4StsBTDRTargetx10 * u4ModGain + 512) >> 10;
    if (u4StsBTDRTargetx10 < u4MinBTTarget)
        u4StsBTDRTargetx10 = u4MinBTTarget;
    handle->strToneBalance.u4StsBTDRTargetx10 = Interp(0, 1024, u4StsBTDRTargetx10, u4MinBTTarget, handle->strToneBalance.u4Strength);
    handle->strToneBalance.strBrightTone.u4StsTargetx10 = handle->strToneBalance.u4StsBTDRTargetx10;
    handle->strToneBalance.u4StsBTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_TRUE, handle->strToneBalance.strBrightTone.u4StsPcent);
    handle->strToneBalance.u4BTBlockYWeighting = Interp_LUT(handle->strToneBalance.strBTBYWghtLUT, handle->i4CurBV);
    handle->strToneBalance.u4StsBTWghtYx10 = (handle->strToneBalance.u4BTBlockYWeighting * handle->strToneBalance.u4StsBTBlockYx10 + (1024 - handle->strToneBalance.u4BTBlockYWeighting) * strHistSpec->u4AvgYx10 + 512) >> 10;
    if (handle->strToneBalance.u4StsBTWghtYx10 < 1)
        handle->strToneBalance.u4StsBTWghtYx10 = 1;
    handle->strToneBalance.strBrightTone.u4CurYx10 = strHistSpec->u4AvgYx10;
    handle->strToneBalance.u4StsBTTargetx10 = (handle->strToneBalance.strBrightTone.u4StsTargetx10 * handle->u4CurYx10 + (handle->strToneBalance.u4StsBTWghtYx10 >> 1)) / handle->strToneBalance.u4StsBTWghtYx10;
    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strMidTone.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strMidTone.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strMidTone.bSkip;
    memcpy(&strModifiedMTPcent, &handle->strToneBalance.strMidTone.strTotalPcentByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedMTPcent.u2NumOfPoints; i++)
        strModifiedMTPcent.i4Y[i] = Interp(0, 1024, strModifiedMTPcent.i4Y[i], u4MaxMTPcent, handle->strToneBalance.u4Sensitivity);
    handle->strToneBalance.strMidTone.u4StsPcent = Interp_LUT(strModifiedMTPcent, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strMidTone.u4StsPcent;
    strHistSpec->u4SkipPcentx10 = (1000 - handle->strToneBalance.strMidTone.u4StsPcent) >> 1;
    memcpy(&strModifiedMTTarget, &handle->strToneBalance.strMidTone.strTargetByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedMTTarget.u2NumOfPoints; i++)
        strModifiedMTTarget.i4Y[i] = Interp(0, 1024, strModifiedMTTarget.i4Y[i], u4MinMTTarget, handle->strToneBalance.u4Strength);
    handle->strToneBalance.strMidTone.u4StsTargetx10 = Interp_LUT(strModifiedMTTarget, handle->i4CurBV);
    handle->pAE_CalHistogram(handle, strHistSpec);
    if (strHistSpec->u4AvgYx10 < 1)
        strHistSpec->u4AvgYx10 = 1;
    handle->strToneBalance.strMidTone.u4SkipPcentx10 = strHistSpec->u4SkipPcentx10;
    handle->strToneBalance.strMidTone.u4CurYx10 = strHistSpec->u4AvgYx10;
    handle->strToneBalance.u4StsMTTargetx10 = (handle->strToneBalance.strMidTone.u4StsTargetx10 * handle->u4CurYx10 + (strHistSpec->u4AvgYx10 >> 1)) / strHistSpec->u4AvgYx10;
    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strDarkTone.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strDarkTone.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strDarkTone.bSkip;
    memcpy(&strModifiedDTPcent, &handle->strToneBalance.strDarkTone.strTotalPcentByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedDTPcent.u2NumOfPoints; i++)
        strModifiedDTPcent.i4Y[i] = Interp(0, 1024, strModifiedDTPcent.i4Y[i], u4MaxDTPcent, handle->strToneBalance.u4Sensitivity);
    handle->strToneBalance.strDarkTone.u4StsPcent = Interp_LUT(strModifiedDTPcent, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strDarkTone.u4StsPcent;
    memcpy(&strModifiedDTTarget, &handle->strToneBalance.strDarkTone.strTargetByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedDTTarget.u2NumOfPoints; i++)
        strModifiedDTTarget.i4Y[i] = Interp(0, 1024, strModifiedDTTarget.i4Y[i], u4MinDTTarget, handle->strToneBalance.u4Strength);
    handle->strToneBalance.strDarkTone.u4StsTargetx10 = Interp_LUT(strModifiedDTTarget, handle->i4CurBV);
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strToneBalance.u4StsDTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_FALSE, handle->strToneBalance.strDarkTone.u4StsPcent);
    handle->strToneBalance.u4StsDTDarkWghtYx10 = (handle->strToneBalance.u4DTBlockYWeighting * handle->strToneBalance.u4StsDTBlockYx10 * 4 + (1024 - handle->strToneBalance.u4DTBlockYWeighting) * strHistSpec->u4AvgYx40 + 512) >> 10;
    if (handle->strToneBalance.u4StsDTDarkWghtYx10 < 1)
        handle->strToneBalance.u4StsDTDarkWghtYx10 = 1;
    handle->strToneBalance.strDarkTone.u4CurYx10 = strHistSpec->u4AvgYx10;
    if (handle->bOneShot == MS_FALSE)
    {
        handle->strToneBalance.u4StsNotSmoothedDTTargetx10 = ((handle->u4CurYx10 * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1)) / handle->strToneBalance.u4StsDTDarkWghtYx10 > 2550) ? 2550 : (handle->u4CurYx10 * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1)) / handle->strToneBalance.u4StsDTDarkWghtYx10;
        handle->strToneBalance.u4StsDTTargetx10 = (handle->strToneBalance.u4StsDTTargetx10 * 3 + 2 + handle->strToneBalance.u4StsNotSmoothedDTTargetx10) >> 2;
    }
    else
    {
        handle->strToneBalance.u4StsDTTargetx10 = ((handle->u4CurYx10 * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1)) / handle->strToneBalance.u4StsDTDarkWghtYx10 > 2550) ? 2550 : (handle->u4CurYx10 * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1)) / handle->strToneBalance.u4StsDTDarkWghtYx10;
        handle->strToneBalance.u4StsNotSmoothedDTTargetx10 = handle->strToneBalance.u4StsDTTargetx10;
    }
    handle->strToneBalance.strMidDarkToneLimit.u4StsPcent = Interp_LUT(handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT, handle->i4CurBV);
    handle->strToneBalance.strMidDarkToneLimit.u4StsTargetx10 = Interp_LUT(handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT, handle->i4CurBV);
    strHistSpec->pHist = handle->strAEStat.u4Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strMidDarkToneLimit.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strMidDarkToneLimit.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strMidDarkToneLimit.bSkip;
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strMidDarkToneLimit.u4StsPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strToneBalance.strMidDarkToneLimit.u4CurYx10 = strHistSpec->u4AvgYx10;
    u4Max = (strHistSpec->u4AvgYx10 == 0) ? handle->u4Targetx10 : (handle->strToneBalance.strMidDarkToneLimit.u4StsTargetx10 * handle->u4CurYx10 + (strHistSpec->u4AvgYx10 >> 1)) / strHistSpec->u4AvgYx10;
    handle->strToneBalance.u4StsMTDTTargetUpperx10 = (u4Max < 100) ? 100 : ((u4Max > 2000) ? 2000 : u4Max);
    u4MTTarget = (handle->strToneBalance.u4StsDTTargetx10 > handle->strToneBalance.u4StsMTTargetx10) ? handle->strToneBalance.u4StsDTTargetx10 : handle->strToneBalance.u4StsMTTargetx10;
    u4MTTarget = (u4MTTarget > handle->strToneBalance.strDarkTone.u4StsTargetx10) ? u4MTTarget : handle->strToneBalance.strDarkTone.u4StsTargetx10;
    u4Min = (handle->strToneBalance.u4StsMTDTTargetUpperx10 > u4MTTarget) ? u4MTTarget : handle->strToneBalance.u4StsMTDTTargetUpperx10;
    handle->strToneBalance.u4StsFinalTarget = (u4Min > handle->strToneBalance.u4StsBTTargetx10) ? u4Min : handle->strToneBalance.u4StsBTTargetx10;
    i4OffsetUpper = Interp_LUT(handle->strStrategyParam.strUpperBound, handle->i4CurBV);
    i4OffsetLower = Interp_LUT(handle->strStrategyParam.strLowerBound, handle->i4CurBV);
    u4Max = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    u4Min = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);
    handle->u4UpperTargetx10 = u4Max;
    handle->u4LowerTargetx10 = u4Min;
    handle->strToneBalance.u4StsFinalTarget = (handle->strToneBalance.u4StsFinalTarget > u4Max)
    ? u4Max : ((handle->strToneBalance.u4StsFinalTarget < u4Min) ? u4Min : handle->strToneBalance.u4StsFinalTarget);
    if (handle->SyncFrameCnt)
    {
        if (handle->u2DbgLevel & 0x4)
        {
            CamOsPrintf("[%24s] Offset Upper/Lower:%4d/%4d, Max/Min:%4u/%4u \n", __FUNCTION__, i4OffsetUpper, i4OffsetLower, u4Max, u4Min);
            return 0;
        }
        return 0;
    }
    return 0;
}

static unsigned int pAE_GetStrategyBTDT(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;
    INTP_LUT strPcent, strTarget;
    MS_U32 u4MinBTPcent = 10;
    MS_U32 u4MinBTTarget = handle->u4Targetx10;
    MS_U32 u4MaxDTPcent = 900;
    MS_U32 u4MinDTTarget = 4;
    MS_U32 u4Min;
    MS_U32 u4Max;
    MS_S32 i4OffsetLower;
    MS_S32 i4OffsetUpper;

    if (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE)
    {
        memcpy(&strPcent, &handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT, sizeof(INTP_LUT));
        memcpy(&strTarget, &handle->strStrategyBTDT.strBrightTone.strTargetByLUT, sizeof(INTP_LUT));
        strHistSpec->pHist = handle->strAEStat.u4Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
        strHistSpec->u4OutputBins = 256;
        strHistSpec->u4InputBins = 128;
        strHistSpec->eHistOp = handle->strStrategyBTDT.strBrightTone.eHistOp;
        strHistSpec->eStartPoint = handle->strStrategyBTDT.strBrightTone.eStartPoint;
        strHistSpec->bSkip = handle->strStrategyBTDT.strBrightTone.bSkip;
        handle->strStrategyBTDT.strBrightTone.u4StsPcent = Interp_LUT(strPcent, handle->i4CurBV);
        handle->strStrategyBTDT.strBrightTone.u4StsPcent = Interp(0, 1024, handle->strStrategyBTDT.strBrightTone.u4StsPcent, u4MinBTPcent, handle->strStrategyBTDT.u4BTSensitivity);
        handle->strStrategyBTDT.strBrightTone.u4StsTargetx10 = Interp_LUT(strTarget, handle->strSceneDR.u4DR);
        handle->strStrategyBTDT.strBrightTone.u4StsTargetx10 = Interp(0, 1024, handle->strStrategyBTDT.strBrightTone.u4StsTargetx10, u4MinBTTarget, handle->strStrategyBTDT.u4BTStrength);
        strHistSpec->u4TotalPcentx10 = handle->strStrategyBTDT.strBrightTone.u4StsPcent;
        handle->pAE_CalHistogram(handle, strHistSpec);
        handle->strStrategyBTDT.strBrightTone.u4CurYx10 = strHistSpec->u4AvgYx10;
        handle->strStrategyBTDT.u4BTFinalTarget = (handle->strStrategyBTDT.strBrightTone.u4StsTargetx10 * handle->u4CurYx10 + (strHistSpec->u4AvgYx10 >> 1))
        / ((strHistSpec->u4AvgYx10 < 1) ? 1 : strHistSpec->u4AvgYx10);
        if (handle->strStrategyBTDT.u4BTFinalTarget < handle->u4Targetx10)
        {
            handle->strStrategyBTDT.u4StsFinalTarget = (handle->strStrategyParam.u4Weighting * handle->strStrategyBTDT.u4BTFinalTarget + (1024 - handle->strStrategyParam.u4Weighting) * handle->u4Targetx10) >> 10;
        }
        else
            handle->strStrategyBTDT.u4StsFinalTarget = handle->u4Targetx10;
    }
    else if (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE)
    {
        memcpy(&strPcent, &handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT, sizeof(INTP_LUT));
        memcpy(&strTarget, &handle->strStrategyBTDT.strDarkTone.strTargetByLUT, sizeof(INTP_LUT));
        strHistSpec->pHist = handle->strAEStat.u4Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
        strHistSpec->u4OutputBins = 256;
        strHistSpec->u4InputBins = 128;
        strHistSpec->eHistOp = handle->strStrategyBTDT.strDarkTone.eHistOp;
        strHistSpec->eStartPoint = handle->strStrategyBTDT.strDarkTone.eStartPoint;
        strHistSpec->bSkip = handle->strStrategyBTDT.strDarkTone.bSkip;
        handle->strStrategyBTDT.strDarkTone.u4StsPcent = Interp_LUT(strPcent, handle->i4CurBV);
        handle->strStrategyBTDT.strDarkTone.u4StsPcent = Interp(0, 1024, handle->strStrategyBTDT.strDarkTone.u4StsPcent, u4MaxDTPcent, handle->strStrategyBTDT.u4DTSensitivity);
        handle->strStrategyBTDT.strDarkTone.u4StsTargetx10 = Interp_LUT(strTarget, handle->i4CurBV);
        handle->strStrategyBTDT.strDarkTone.u4StsTargetx10 = Interp(0, 1024, handle->strStrategyBTDT.strDarkTone.u4StsTargetx10, u4MinDTTarget, handle->strStrategyBTDT.u4DTStrength);
        strHistSpec->u4TotalPcentx10 = handle->strStrategyBTDT.strDarkTone.u4StsPcent;
        handle->pAE_CalHistogram(handle, strHistSpec);
        handle->strStrategyBTDT.strDarkTone.u4CurYx10 = strHistSpec->u4AvgYx40;
        handle->strStrategyBTDT.u4DTFinalTarget = (handle->strStrategyBTDT.strDarkTone.u4StsTargetx10 * handle->u4CurYx10 * 4 + (strHistSpec->u4AvgYx40 >> 1))
        / ((strHistSpec->u4AvgYx40 < 1) ? 1 : strHistSpec->u4AvgYx40);
        if (handle->strStrategyBTDT.u4DTFinalTarget > handle->u4Targetx10)
        {
            handle->strStrategyBTDT.u4StsFinalTarget = (handle->strStrategyParam.u4Weighting * handle->strStrategyBTDT.u4DTFinalTarget + (1024 - handle->strStrategyParam.u4Weighting) * handle->u4Targetx10) >> 10;
        }
        else
            handle->strStrategyBTDT.u4StsFinalTarget = handle->u4Targetx10;
    }
    i4OffsetUpper = Interp_LUT(handle->strStrategyParam.strUpperBound, handle->i4CurBV);
    i4OffsetLower = Interp_LUT(handle->strStrategyParam.strLowerBound, handle->i4CurBV);
    u4Max = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    u4Min = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);
    handle->u4UpperTargetx10 = u4Max;
    handle->u4LowerTargetx10 = u4Min;
    handle->strStrategyBTDT.u4StsFinalTarget = (handle->strStrategyBTDT.u4StsFinalTarget > u4Max)
    ? u4Max : ((handle->strStrategyBTDT.u4StsFinalTarget < u4Min) ? u4Min : handle->strStrategyBTDT.u4StsFinalTarget);
    if (handle->SyncFrameCnt)
    {
        if (handle->u2DbgLevel & 0x4)
            CamOsPrintf("[%s] Wght:%u, u4Targetx10:%u, i4OffsetUpper:%d, i4OffsetLower:%d, Max/Min:%u/%u, Final:%u\n", __FUNCTION__, handle->strStrategyParam.u4Weighting, handle->u4Targetx10, i4OffsetUpper, i4OffsetLower, u4Max, u4Min, handle->strStrategyBTDT.u4StsFinalTarget);
    }
    return handle->strStrategyBTDT.u4StsFinalTarget;
}

int pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec)
{
    MS_S32 i4BinIdx;
    MS_U32 *pHist = pHistSpec->pHist;
    MS_U32 u4Unit = pHistSpec->u4OutputBins / pHistSpec->u4InputBins * 10;
    MS_U32 u4Weight = 0, u4WghtYx10 = 0, u4SkipWeight = 0, u4SkipWghtYx10 = 0;
    MS_U32 u4TotalCnt = pHistSpec->u4TotalPixelCnt;
    MS_U32 u4Pcent = pHistSpec->u4TotalPcentx10;
    MS_U32 u4TargetCnt;
    MS_U32 u4SkipCnt, u4AccCnt = 0, u4AccSkipCnt = 0;

    pHistSpec->u4MaxPcentY = 0;
    pHistSpec->u4MaxPcentx10 = 0;

    if (pHistSpec->eHistOp == AE_HIST_OP_ACC_PCENT)
    {
        u4TargetCnt = (u4Pcent * u4TotalCnt + 500) / 1000;
        u4SkipCnt = 0;
        if (pHistSpec->bSkip == MS_TRUE)
        {
            u4SkipCnt = (pHistSpec->u4SkipPcentx10 * u4TotalCnt + 500) / 1000;
        }
        if (u4SkipCnt > u4TargetCnt)
            u4SkipCnt = 0;

        if (pHistSpec->eStartPoint == AE_TONE_BRIGHT)
        {
            for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx >= 0; i4BinIdx--)
            {
                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * (i4BinIdx + 1) - 1;
                }

                if (u4AccCnt + pHist[i4BinIdx] >= u4TargetCnt)
                {
                    MS_U32 u4CurBinCnt = u4TargetCnt - u4AccCnt;

                    u4WghtYx10 += (i4BinIdx + 1) * u4CurBinCnt;
                    pHistSpec->u4FinalBin = u4Unit * i4BinIdx;
                    u4Weight += u4CurBinCnt;
                    break;
                }

                u4WghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx];

                if (u4AccSkipCnt < u4SkipCnt && u4SkipCnt < u4AccSkipCnt + pHist[i4BinIdx])
                {
                    MS_U32 u4CurBinCnt = u4SkipCnt - u4AccSkipCnt;

                    u4SkipWeight += u4CurBinCnt;
                        u4AccSkipCnt = u4SkipCnt;
                    u4SkipWghtYx10 += (i4BinIdx + 1) * u4CurBinCnt;
                }
                else if (u4AccSkipCnt + pHist[i4BinIdx] < u4SkipCnt)
                {
                    u4SkipWeight += pHist[i4BinIdx];
                        u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx];
                }

                u4Weight += pHist[i4BinIdx];
                    u4AccCnt += pHist[i4BinIdx];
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

                if (u4AccCnt + pHist[i4BinIdx] >= u4TargetCnt)
                {
                    MS_U32 u4CurBinCnt = u4TargetCnt - u4AccCnt;

                    u4WghtYx10 += i4BinIdx * u4CurBinCnt;
                    u4Weight += u4CurBinCnt;
                    pHistSpec->u4FinalBin = u4Unit * i4BinIdx;
                    if (handle->SyncFrameCnt)
                    {
                        if (handle->u2DbgLevel & 0x4)
                            CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, pHist[i4BinIdx]:%4u, u4Weight:%5u, u4WghtYx10:%6u\n",
                                        __FUNCTION__, u4Pcent, u4TotalCnt, u4TargetCnt, i4BinIdx, pHist[i4BinIdx], u4Weight, u4WghtYx10);
                    }
                    break;
                }

                u4WghtYx10 += i4BinIdx * pHist[i4BinIdx];

                if ((i4BinIdx % 10) == 0 && handle->SyncFrameCnt)
                {
                    if (handle->u2DbgLevel & 0x4)
                        CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, 0~5:%4u/%4u/%4u/%4u/%4u/%4u\n",
                                    __FUNCTION__, u4Pcent, u4TotalCnt, u4TargetCnt, i4BinIdx,
                                    pHist[(i4BinIdx < pHistSpec->u4InputBins - 1) ? i4BinIdx : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 1 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 1 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 2 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 2 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 3 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 3 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 4 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 4 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 5 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 5 : pHistSpec->u4InputBins - 1]);
                }

                if (u4AccSkipCnt < u4SkipCnt && u4SkipCnt < u4AccSkipCnt + pHist[i4BinIdx])
                {
                    MS_U32 u4CurBinCnt = u4SkipCnt - u4AccSkipCnt;

                    u4SkipWeight += u4CurBinCnt;
                        u4AccSkipCnt = u4SkipCnt;
                    u4SkipWghtYx10 += i4BinIdx * u4CurBinCnt;
                }
                else if (u4AccSkipCnt + pHist[i4BinIdx] < u4SkipCnt)
                {
                    u4SkipWeight += pHist[i4BinIdx];
                        u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += i4BinIdx * pHist[i4BinIdx];
                }

                u4Weight += pHist[i4BinIdx];
                    u4AccCnt += pHist[i4BinIdx];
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
    else if (pHistSpec->eHistOp == AE_HIST_OP_ACC_THD)
    {
        MS_U32 uTargetThd = (pHistSpec->u4TotalThd + (u4Unit >> 1)) / u4Unit;
        MS_U32 uSkipThd = (pHistSpec->u4SkipThd + (u4Unit >> 1)) / u4Unit;

        pHistSpec->u4AccPcentx10 = 0;
        u4AccCnt = 0;
        u4AccSkipCnt = 0;

        if (pHistSpec->eStartPoint == AE_TONE_BRIGHT)
        {
            if (uTargetThd >= uSkipThd)
                pHistSpec->bSkip = MS_FALSE;

            for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx > uTargetThd; i4BinIdx--)
            {
                pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];

                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * (i4BinIdx + 1) - 1;
                }

                u4AccCnt += pHist[i4BinIdx];
                u4WghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx];

                if (pHistSpec->bSkip == MS_TRUE && i4BinIdx > uSkipThd)
                {
                    u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx];
                }
            }

            u4Weight = u4AccCnt - u4AccSkipCnt;
        }
        else
        {
            if (uTargetThd <= uSkipThd)
                pHistSpec->bSkip = MS_FALSE;

            for (i4BinIdx = 0; i4BinIdx < uTargetThd; i4BinIdx++)
            {
                pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];

                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * i4BinIdx;
                }

                u4AccCnt += pHist[i4BinIdx];
                u4WghtYx10 += i4BinIdx * pHist[i4BinIdx];

                if (pHistSpec->bSkip == MS_TRUE && i4BinIdx < uSkipThd)
                {
                    u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += i4BinIdx * pHist[i4BinIdx];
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

static unsigned int pAE_CalSortYByPcent(cam_ae_handle_t *handle, unsigned char idx, MS_CAM_BOOL bFromHigh, unsigned int u4Pcent)
{
    MS_S32 u2BlockNum = handle->strAEStat.strWins[idx].NumX * handle->strAEStat.strWins[idx].NumY;
    MS_U32 u4UnitP = ((1000 / u2BlockNum) < 1) ? 1 : (1000 / u2BlockNum);
    MS_U16 u2Cnt = (u4Pcent < u4UnitP) ? 1 : u4Pcent / u4UnitP;
    MS_U32 u4Residue = u4Pcent % u4UnitP;
    MS_U32 u4AvgYx10 = 0;
    MS_S32 i;

    if (!bFromHigh)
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
    else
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
    return (u4AvgYx10 + (u4Pcent >> 1)) / ((u4Pcent < 1) ? 1 : u4Pcent);
}

static int pAE_CalPvExpo(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_APEX_EXPO *pNextExpo)
{
    u8 bVar2;
    int iVar3;
    MS_S32 MVar4;
    MS_S32 MVar5;
    u32 uVar6;
    int iVar7;
    MS_S32 MVar8;
    MS_CAM_BOOL MVar9;
    int iVar10;
    int iVar11;
    AE_CalApexAV2 p_Var12;
    MS_U64 *pMVar13;
    u64 local_28;

    local_28 = 0;
    iVar3 = (handle->bEnableRGBIRAE != MS_FALSE) ? AE_CalRGBIRTargetwithSmooth(handle) : (*handle->pAE_CalSmoothExpo)(handle);
    handle->i4DeltaEV = iVar3;
    if (((iVar3 == 0) || (handle->u4DeltaEnergyRatio == 0x400)) && (handle->bForceReCal == MS_FALSE))
    {
        MVar4 = pCurExpo->i4SSVxBASE;
        MVar5 = pCurExpo->i4DSVxBASE;
        MVar8 = pCurExpo->i4AVxBASE;
        pNextExpo->i4TVxBASE = pCurExpo->i4TVxBASE;
        pNextExpo->i4SSVxBASE = MVar4;
        pNextExpo->i4DSVxBASE = MVar5;
        pNextExpo->i4AVxBASE = MVar8;
        pNextExpo->i4BVxBASE = pCurExpo->i4BVxBASE;
        return 0;
    }
    pMVar13 = &(handle->strExpoVal).u8TargetTotalEnergy;
    if (handle->bAutoFlickerFrequencyDetection == MS_TRUE)
    {
        handle->u4DeltaEnergyRatio = 0x400;
        iVar3 = 0;
    }
    MVar4 = pCurExpo->i4SSVxBASE;
    MVar5 = pCurExpo->i4DSVxBASE;
    MVar8 = pCurExpo->i4AVxBASE;
    (handle->strPreExpo).i4TVxBASE = pCurExpo->i4TVxBASE;
    (handle->strPreExpo).i4SSVxBASE = MVar4;
    (handle->strPreExpo).i4DSVxBASE = MVar5;
    (handle->strPreExpo).i4AVxBASE = MVar8;
    (handle->strPreExpo).i4BVxBASE = pCurExpo->i4BVxBASE;
    iVar11 = pCurExpo->i4BVxBASE - iVar3;
    *pMVar13 = CamOsMathDivU64((handle->strExpoVal).u8PrevTotalEnergy * handle->u4DeltaEnergyRatio, 0x400, &local_28);
    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%s] i4TargetBV = %d, i4BVxBASE = %d, i4SmoothedDeltaEv = %d, i4EVCompValue = %d, u4DeltaEnergyRatio = %u\n", __FUNCTION__, iVar11, pCurExpo->i4BVxBASE, iVar3, handle->i4EVCompValue, handle->u4DeltaEnergyRatio);
    iVar3 = (handle->strCurExpoTbl).Points[0].i4BVxBASE;
    if (iVar3 <= iVar11)
        iVar11 = iVar3;
    bVar2 = (*handle->pAE_GetExpTblMaxIdx)(handle);
    if (iVar11 <= (handle->strCurExpoTbl).Points[bVar2 - 1].i4BVxBASE)
    {
        bVar2 = (*handle->pAE_GetExpTblMaxIdx)(handle);
        iVar11 = (handle->strCurExpoTbl).Points[bVar2 - 1].i4BVxBASE;
    }
    (*handle->pAE_CalIntpApex)(handle,iVar11,*pMVar13,&handle->strCalExpo,pNextExpo,(&handle->strExpoVal));
    if (((handle->u2DbgLevel & 0x2) != 0) && (uVar6 = *(u32 *)((int)&(handle->strExpoVal).u8TargetTotalEnergy + 4), CamOsPrintf("[%s] i4TargetBV = %d, u8TargetTotalEnergy = %llu\n",__FUNCTION__,iVar11,*pMVar13), (handle->u2DbgLevel & 0x2) != 0))
    {
        MVar4 = (handle->strNextExpo).i4BVxBASE;
        CamOsPrintf("[%s] NextExpo  i4TVxBASE: %d, i4SSVxBASE: %d, i4DSVxBASE: %d, i4AVxBASE:%d, i4BVxBASE:%d \n", __FUNCTION__, (handle->strNextExpo).i4TVxBASE, (handle->strNextExpo).i4SSVxBASE, (handle->strNextExpo).i4DSVxBASE, (handle->strNextExpo).i4AVxBASE, MVar4);
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%s] NextExpo  u4SensorUSec: %u, u4SensorGain: %u, u4ISPGain: %u, u2Fnx10:%u \n", __FUNCTION__, (handle->strExpoVal).u4SensorUSec, (handle->strExpoVal).u4SensorGain, (handle->strExpoVal).u4ISPGain, (handle->strExpoVal).u2Fnx10);
    }
    switch (handle->eExpMode)
    {
        case AE_MODE_A:
            (*handle->pAE_CalApexAuto2) (handle,(handle->strCalExpo).Lower,(handle->strCalExpo).Upper,pNextExpo,(&handle->strExpoVal));
            MVar9 = (*handle->pAE_FurtherLimitOnAperture)(handle);
            if (MVar9 == MS_FALSE)
                goto LAB_0008b3f0;
            goto LAB_0008b3d6;
        case AE_MODE_AV:
            p_Var12 = handle->pAE_CalApexAV2;
            break;
        case AE_MODE_SV:
            p_Var12 = handle->pAE_CalApexSV2;
            break;
        case AE_MODE_TV:
            p_Var12 = handle->pAE_CalApexTV;
            break;
        case AE_MODE_M:
            iVar10 = (handle->strManualExp).i4AVxBASE;
            pNextExpo->i4AVxBASE = iVar10;
            iVar3 = (handle->strManualExp).i4TVxBASE;
            pNextExpo->i4TVxBASE = iVar3;
            iVar11 = (handle->strManualExp).i4SSVxBASE;
            pNextExpo->i4SSVxBASE = iVar11;
            iVar7 = (handle->strManualExp).i4DSVxBASE;
            pNextExpo->i4DSVxBASE = iVar7;
            pNextExpo->i4BVxBASE = ((iVar10 + iVar3) - iVar11) - iVar7;
            goto LAB_0008b3d6;
        default:
            goto LAB_0008b3f0;
    }
    (*p_Var12)(handle,(handle->strCalExpo).Lower,(handle->strCalExpo).Upper,pNextExpo);
LAB_0008b3d6:
    AE_ConvertNextExpoToExpoVal(handle,handle->strNextExpo,(&handle->strExpoVal));
LAB_0008b3f0:
    (*handle->pAE_LimitMinMax)(handle,&handle->strNextExpo,(&handle->strExpoVal));
    (*handle->pAE_DoDeBanding)(handle,pNextExpo,(&handle->strExpoVal));
    if (!(handle->u2DbgLevel & 0x2))
        return 0;
    CamOsPrintf("[%s] NextExpo  i4TVxBASE: %d, i4SSVxBASE: %d, i4DSVxBASE: %d, i4AVxBASE:%d, i4BVxBASE:%d \n", __FUNCTION__, (handle->strNextExpo).i4TVxBASE, (handle->strNextExpo).i4SSVxBASE, (handle->strNextExpo).i4DSVxBASE, (handle->strNextExpo).i4AVxBASE, (handle->strNextExpo).i4BVxBASE);
    return 0;
}

static int pAE_CalPvExpoShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pNextExpoShort)
{
    MS_S32 i4TargetBVShort;
    MS_U64 u8TargetTotalEnergyShort;
    AE_EXPOVAL *pOutExpo = &handle->strExpoValShort;
    MS_U64 nRemainder = 0;

    i4TargetBVShort = handle->strNextExpo.i4BVxBASE + Log2LumxBASE[(Interp_LUT(handle->strAeHdr, handle->strExpoVal.u4TotalGain) / 1024 < 0) ? 0 : ((Interp_LUT(handle->strAeHdr, handle->strExpoVal.u4TotalGain) / 1024 > 1023) ? 1023 : Interp_LUT(handle->strAeHdr, handle->strExpoVal.u4TotalGain) / 1024)];
    u8TargetTotalEnergyShort = CamOsMathDivU64(handle->strExpoVal.u8TargetTotalEnergy << 10, Interp_LUT(handle->strAeHdr, handle->strExpoVal.u4TotalGain), &nRemainder);
    handle->pAE_CalIntpApexShort(handle, i4TargetBVShort, u8TargetTotalEnergyShort, &handle->strCalExpoShort, pNextExpoShort, pOutExpo);
    switch (handle->eExpMode)
    {
        case AE_MODE_A:
        case AE_MODE_AV:
            pNextExpoShort->i4BVxBASE = pNextExpoShort->i4AVxBASE + pNextExpoShort->i4TVxBASE - pNextExpoShort->i4SSVxBASE - pNextExpoShort->i4DSVxBASE;
            if (handle->AeInputParameter->HDRMode == 2)
                AE_CalApexSVforHDRShort(handle, pNextExpoShort, pOutExpo);
            break;
        case AE_MODE_SV:
            AE_CalApexSVforHDRShort(handle, pNextExpoShort, pOutExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextExpoShort, pOutExpo);
            break;
        case AE_MODE_TV:
            AE_CalApexTVforHDRShort(handle, pNextExpoShort);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextExpoShort, pOutExpo);
            break;
        case AE_MODE_M:
            pNextExpoShort->i4AVxBASE = handle->strManualExpShort.i4AVxBASE;
            pNextExpoShort->i4TVxBASE = handle->strManualExpShort.i4TVxBASE;
            pNextExpoShort->i4SSVxBASE = handle->strManualExpShort.i4SSVxBASE;
            pNextExpoShort->i4DSVxBASE = handle->strManualExpShort.i4DSVxBASE;
            if (handle->AeInputParameter->HDRMode == 2)
            {
                pNextExpoShort->i4SSVxBASE = handle->strNextExpo.i4SSVxBASE;
                pNextExpoShort->i4DSVxBASE = handle->strNextExpo.i4DSVxBASE;
            }
            pNextExpoShort->i4BVxBASE = pNextExpoShort->i4AVxBASE + pNextExpoShort->i4TVxBASE - pNextExpoShort->i4SSVxBASE - pNextExpoShort->i4DSVxBASE;
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextExpoShort, pOutExpo);
            break;
        default:
            break;
    }
    handle->pAE_LimitMinMax(handle, &handle->strNextExpoShort, pOutExpo);
    if (handle->bAutoFlickerFrequencyDetection == MS_FALSE)
    {
        handle->pAE_DoDeBanding(handle, pNextExpoShort, pOutExpo);
        return 0;
    }
    return 0;
}

int pAE_CalSmoothExpo(cam_ae_handle_t *handle)
{
    MS_S32 i4Diff;
    MS_U32 u4NewTargetx10;
    MS_U32 u4TargetYx10;
    MS_U32 u4CurYx10;
    MS_S32 i4RatioDiff;
    MS_S32 i4Min;
    MS_U32 u4YOffset;

    u4TargetYx10 = CAM_OS_MIN(handle->u4EVTargetx10, 2550);
    u4CurYx10 = handle->u4CurYx10;
    handle->strConvRatio.i4X[1] = u4TargetYx10;
    handle->strConvRatio.i4X[2] = u4TargetYx10;
    handle->u2CnvgRatio = CAM_OS_MAX(Interp_LUT(handle->strConvRatio, handle->u4CurYx10), 10);
    i4Min = CAM_OS_MAX(1, (handle->u2CnvgRatio * CAM_OS_MAX(handle->u2ConvIntoStableThd, handle->u2ConvOutStableThd)) >> 10);
    i4Diff = u4TargetYx10 - u4CurYx10;
    i4RatioDiff = (handle->u2CnvgRatio * i4Diff) / 1024;
    if ((abs(i4RatioDiff) < i4Min) && (abs(i4Diff) > 0))
        i4RatioDiff = ((i4Diff > 0) ? 1 : -1) * CAM_OS_MIN(abs(i4Diff), i4Min);
    if (handle->bOneShot == MS_TRUE)
    {
        u4NewTargetx10 = u4TargetYx10;
        u4YOffset = 0;
    }
    else
    {
        u4NewTargetx10 = u4CurYx10 + i4RatioDiff;
        u4YOffset = 10;
    }
    handle->u4PredYx10 = u4NewTargetx10;
    handle->u4DeltaEnergyRatio = (CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u4YOffset) + i4RatioDiff, u4NewTargetx10) << 10) / CAM_OS_MAX(u4CurYx10, u4YOffset);
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%s] i4NewTarget/Target/CurY:%u, %u, %u, i4RatioDiff:%d (%d), i4Diff:%d, i4Min:%d, i4Ratio:%d \n", __FUNCTION__, u4NewTargetx10, u4TargetYx10, u4CurYx10, i4RatioDiff, Log2LumxBASE[u4NewTargetx10] - Log2LumxBASE[u4CurYx10], i4Diff, i4Min, handle->u2CnvgRatio);
        return Log2LumxBASE[CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u4YOffset) + i4RatioDiff, u4NewTargetx10)] - Log2LumxBASE[CAM_OS_MAX(u4CurYx10, u4YOffset)];
    }
    return Log2LumxBASE[CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u4YOffset) + i4RatioDiff, u4NewTargetx10)] - Log2LumxBASE[CAM_OS_MAX(u4CurYx10, u4YOffset)];
}

int AE_CalRGBIRTargetwithSmooth(cam_ae_handle_t *handle)
{
    MS_S32 i4Min;
    MS_S32 i4Diff;
    MS_S32 i4RatioDiff;
    MS_U32 u4CurYx10;
    MS_U32 u4CurTarYx10;
    MS_U32 u4NewTarYx10;
    MS_U32 u4VriationRatio_Ori;
    MS_U32 u4NewTargetIRConsidered;
    MS_U32 u4VriationRatio_IRConsidered;
    MS_U64 u8Remainder = 0;
    MS_U32 u4YOffset;

    u4CurTarYx10 = CAM_OS_MIN(handle->u4EVTargetx10, 2550);
    u4CurYx10 = handle->u4CurYx10;
    u4VriationRatio_Ori = (u4CurTarYx10 * 10000) / CAM_OS_MAX(u4CurYx10, 1);
    u4VriationRatio_IRConsidered = CAM_OS_MIN(CamOsMathDivU64((MS_U64)u4VriationRatio_Ori * 10000, handle->u2IRFeedBakckRatioPre, &u8Remainder), ((MS_U32)handle->u2IRMaxLimit * 10000) / CAM_OS_MAX(handle->u2BTofCurY1x10, 1));
    handle->u2IRFeedBakckRatio = CAM_OS_MIN(CAM_OS_MAX(handle->u2IRFeedBakckRatioMinLimit, (CamOsMathDivU64((MS_U64)u4VriationRatio_IRConsidered * 10000, u4VriationRatio_Ori, &u8Remainder) * handle->u2IRFeedBakckRatioPre) / 10000), 10000);
    u4VriationRatio_IRConsidered = CamOsMathDivU64((MS_U64)handle->u2IRFeedBakckRatio * u4VriationRatio_Ori, handle->u2IRFeedBakckRatioPre, &u8Remainder);
    u4NewTargetIRConsidered = (u4VriationRatio_IRConsidered * CAM_OS_MAX(u4CurYx10, 1)) / 10000;
    handle->strConvRatio.i4X[1] = u4NewTargetIRConsidered;
    handle->strConvRatio.i4X[2] = u4NewTargetIRConsidered;
    handle->u2CnvgRatio = CAM_OS_MAX(Interp_LUT(handle->strConvRatio, u4CurYx10), 10);
    i4Min = CAM_OS_MAX(1, (handle->u2CnvgRatio * CAM_OS_MAX(handle->u2ConvIntoStableThd, handle->u2ConvOutStableThd)) >> 10);
    i4Diff = u4NewTargetIRConsidered - u4CurYx10;
    i4RatioDiff = (i4Diff * handle->u2CnvgRatio) / 1024;
    if ((abs(i4RatioDiff) < i4Min) && (abs(i4Diff) > 0))
        i4RatioDiff = ((i4Diff > 0) ? 1 : -1) * CAM_OS_MIN(abs(i4Diff), i4Min);
    if (handle->bOneShot == MS_TRUE)
    {
        u4NewTarYx10 = u4NewTargetIRConsidered;
        u4YOffset = 0;
    }
    else
    {
        u4NewTarYx10 = u4CurYx10 + i4RatioDiff;
        u4YOffset = 10;
    }
    handle->u4PredYx10 = u4NewTarYx10;
    handle->u2IRFeedBakckRatio = ((u4NewTarYx10 * handle->u2IRFeedBakckRatio) / u4NewTargetIRConsidered < 1) ? 1 : (((u4NewTarYx10 * handle->u2IRFeedBakckRatio) / u4NewTargetIRConsidered <= 10000) ? (u4NewTarYx10 * handle->u2IRFeedBakckRatio) / u4NewTargetIRConsidered : 10000);
    handle->u2IRFeedBakckRatio = CAM_OS_MAX(handle->u2IRFeedBakckRatio, handle->u2IRFeedBakckRatioMinLimit);
    handle->u4DeltaEnergyRatio = (CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u4YOffset) + i4RatioDiff, u4NewTarYx10) << 10) / CAM_OS_MAX(u4CurYx10, u4YOffset);
    return Log2LumxBASE[u4NewTarYx10] - Log2LumxBASE[u4CurYx10];
}

int pAE_CalIntpApex(cam_ae_handle_t *handle, int i4BVxBASE, long long unsigned int u8TargetEnergy, AE_CAL_EXPO *pCalExpo, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_S32 MVar1;
    MS_S32 X1;
    MS_S32 X2;

    pCalExpo->i4TargetBV = i4BVxBASE;
    (*handle->pAE_CalApexTblIdx)(handle,pCalExpo);
    X1 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Lower].i4BVxBASE;
    X2 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Upper].i4BVxBASE;
    MVar1 = Interp(X1,X2,((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points [pCalExpo->Lower].i4AVxBASE, ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Upper]. i4AVxBASE,i4BVxBASE);
    pOutExpoApex->i4AVxBASE = MVar1;
    MVar1 = Interp(X1,X2,(handle->strCurExpoTbl).Points[pCalExpo->Lower].i4TVxBASE, (handle->strCurExpoTbl).Points[pCalExpo->Upper].i4TVxBASE,i4BVxBASE);
    pOutExpoApex->i4TVxBASE = MVar1;
    MVar1 = Interp(X1,X2,((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points [pCalExpo->Lower].i4SSVxBASE, ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Upper]. i4SSVxBASE,i4BVxBASE);
    pOutExpoApex->i4SSVxBASE = MVar1;
    MVar1 = Interp(X1,X2,((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points [pCalExpo->Lower].i4DSVxBASE, ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Upper]. i4DSVxBASE,i4BVxBASE);
    pOutExpoApex->i4DSVxBASE = MVar1;
    pOutExpoApex->i4BVxBASE = i4BVxBASE;
    AE_ConvertNextExpoToExpoVal(handle,handle->strNextExpo,&handle->strExpoVal);
    return 0;
}

int pAE_CalIntpApexShort(cam_ae_handle_t *handle, int i4BVxBASE, long long unsigned int u8TargetEnergy, AE_CAL_EXPO *pCalExpoShort, AE_APEX_EXPO *pOutExpoShortApex, AE_EXPOVAL *pOutExpoShort)
{
    MS_S32 MVar1;
    MS_S32 X1;
    MS_S32 X2;

    pCalExpoShort->i4TargetBV = i4BVxBASE;
    (*handle->pAE_CalApexTblIdxShort)(handle,pCalExpoShort);
    X1 = (&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Lower].i4BVxBASE;
    X2 = (&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Upper].i4BVxBASE;
    MVar1 = Interp(X1,X2,(&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Lower].i4AVxBASE, (&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Upper].i4AVxBASE,i4BVxBASE);
    pOutExpoShortApex->i4AVxBASE = MVar1;
    MVar1 = Interp(X1,X2,(handle->strCurExpoTblShort).Points[pCalExpoShort->Lower].i4TVxBASE, (handle->strCurExpoTblShort).Points[pCalExpoShort->Upper].i4TVxBASE,i4BVxBASE);
    pOutExpoShortApex->i4TVxBASE = MVar1;
    MVar1 = Interp(X1,X2,(&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Lower].i4SSVxBASE, (&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Upper].i4SSVxBASE,i4BVxBASE);
    pOutExpoShortApex->i4SSVxBASE = MVar1;
    MVar1 = Interp(X1,X2,(&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Lower].i4DSVxBASE, (&handle->strCurExpoTbl)[1].Points[pCalExpoShort->Upper].i4DSVxBASE,i4BVxBASE);
    pOutExpoShortApex->i4DSVxBASE = MVar1;
    pOutExpoShortApex->i4BVxBASE = i4BVxBASE;
    AE_ConvertNextExpoToExpoVal(handle,handle->strNextExpoShort,&handle->strExpoValShort);
    return 0;
}

int pAE_CalApexTblIdx(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpo)
{
    u8 bVar1;
    cam_ae_handle_t *pcVar2;
    int iVar4;

    bVar1 = (*handle->pAE_GetExpTblMaxIdx)(handle);
    if (pCalExpo->i4TargetBV < (handle->strCurExpoTbl).Points[0].i4BVxBASE)
    {
        if ((handle->strCurExpoTbl).Points[bVar1 - 1].i4BVxBASE >= pCalExpo->i4TargetBV)
        {
            pCalExpo->Lower = bVar1 - 1;
            pCalExpo->Upper = bVar1 - 1;
        }
        else
        {
            pcVar2 = handle;
            iVar4 = 0;
            while (iVar4 < bVar1)
            {
                if ((pCalExpo->i4TargetBV < (pcVar2->strCurExpoTbl).Points[0].i4BVxBASE) && ((pcVar2->strCurExpoTbl).Points[1].i4BVxBASE <= pCalExpo->i4TargetBV))
                {
                    pCalExpo->Upper = (MS_U8)iVar4;
                    pCalExpo->Lower = (MS_U8)(iVar4 + 1);
                    break;
                }
                pcVar2 = (cam_ae_handle_t *)&pcVar2->pAE_StrategyEX_GetToneY;
                iVar4 = iVar4 + 1;
            }
        }
    }
    else
    {
        pCalExpo->Upper = 0;
        pCalExpo->Lower = 0;
    }
    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%s] i4BV:%d, Total:%u, pUpper:%d (%d), pLower:%d (%d)\n", __FUNCTION__, pCalExpo->i4TargetBV, (handle->strCurExpoTbl).u2NumPoints, (u32)pCalExpo->Upper, ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Upper]. i4BVxBASE, (u32)pCalExpo->Lower, ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[pCalExpo->Lower]. i4BVxBASE);
        return 0;
    }
    return 0;
}

int pAE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpoShort)
{
    u8 bVar1;
    int iVar2;
    u8 uVar3;
    int iVar4;

    bVar1 = (*handle->pAE_GetExpTblMaxIdxShort)(handle);
    iVar2 = pCalExpoShort->i4TargetBV;
    if (iVar2 < (handle->strCurExpoTblShort).Points[0].i4BVxBASE)
    {
        uVar3 = bVar1 - 1;
        if ((handle->strCurExpoTblShort).Points[bVar1 - 1].i4BVxBASE < iVar2)
        {
            iVar4 = 0;
            while( true )
            {
                if ((int)(u32)bVar1 <= iVar4)
                {
                    return 0;
                }
                if ((iVar2 < (handle->strCurExpoTblShort).Points[0].i4BVxBASE) && ((handle->strCurExpoTblShort).Points[1].i4BVxBASE <= iVar2)) break;
                iVar4 = iVar4 + 1;
                handle = (cam_ae_handle_t *)&handle->pAE_StrategyEX_GetToneY;
            }
            pCalExpoShort->Upper = (u8)iVar4;
            pCalExpoShort->Lower = (u8)iVar4 + 1;
            return 0;
        }
    }
    else
    {
        uVar3 = 0;
    }
    pCalExpoShort->Lower = uVar3;
    pCalExpoShort->Upper = uVar3;
    return 0;
}

static int pAE_CalApexAuto2(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    u16 uVar1;
    u16 uVar2;
    u8 bVar3;
    MS_CAM_BOOL MVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    int iVar10;
    int iVar11;
    int iVar12;
    u32 uVar13;
    u32 uVar14;
    u32 uVar15;
    u32 uVar16;
    u32 uVar17;
    int iVar18;
    int iVar19;
    int iVar20;
    int iVar21;
    u32 a15;
    u32 uVar22;
    u32 a2;
    u32 uVar23;
    u32 uVar24;
    int iVar25;
    int iVar26;
    u64 uVar27;
    u64 uVar28;
    u32 local_80;
    u64 local_30;
    u32 uStack_2c;

    local_30 = 0;
    uStack_2c = 0;
    uVar13 = (u32)(handle->strPlainExpoTbl).ExpoTbl[Lower].u2FNumx10;
    uVar6 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower].u4SensorGain;
    uVar1 = pOutExpo->u2Fnx10;
    uVar24 = pOutExpo->u4SensorUSec;
    uVar14 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower].u4USec;
    uVar27 = CamOsMathDivU64((((u64)(u32)(uVar6 >> 0x16) << 32) | (u32)(uVar6 << 10)),(u64)pOutExpo->u4SensorGain, &local_30);
    uVar6 = (u32)uVar27;
    uVar7 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower].u4TotalGain;
    uVar27 = CamOsMathDivU64((((u64)(u32)(uVar7 >> 0x16) << 32) | (u32)(uVar7 << 10)), (u64)pOutExpo->u4ISPGain * (u64) ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower].u4SensorGain ,&local_30);
    uVar15 = (u32)(handle->strPlainExpoTbl).ExpoTbl[Upper].u2FNumx10;
    uVar2 = pOutExpo->u2Fnx10;
    uVar16 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper].u4USec;
    uVar17 = pOutExpo->u4SensorUSec;
    uVar7 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper].u4SensorGain;
    uVar28 = CamOsMathDivU64((((u64)(u32)(uVar7 >> 0x16) << 32) | (u32)(uVar7 << 10)),(u64)pOutExpo->u4SensorGain, &local_30);
    uVar7 = (u32)uVar28;
    uVar8 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper].u4TotalGain;
    uVar28 = CamOsMathDivU64((((u64)(u32)(uVar8 >> 0x16) << 32) | (u32)(uVar8 << 10)), (u64)pOutExpo->u4ISPGain * (u64) ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper].u4SensorGain ,&local_30);
    MVar4 = (*handle->pAE_FurtherLimitOnAperture)(handle);
    if (MVar4 == MS_FALSE)
    {
        iVar10 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[Upper].i4AVxBASE;
        iVar11 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[Lower].i4AVxBASE;
        if (iVar10 != iVar11)
        {
            uVar8 = ((u32)(uVar14 << 10) / (u32)(uVar24));
            iVar25 = iVar10 - pOutExpoApex->i4AVxBASE;
            iVar18 = pOutExpoApex->i4TVxBASE;
            iVar12 = (handle->strCurExpoTbl).Points[Upper].i4TVxBASE - iVar18;
            iVar19 = pOutExpoApex->i4SSVxBASE;
            iVar26 = iVar19 - ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[Upper]. i4SSVxBASE;
            iVar20 = pOutExpoApex->i4DSVxBASE;
            iVar5 = iVar20 - ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[Upper]. i4DSVxBASE;
            iVar21 = pOutExpoApex->i4AVxBASE - iVar11;
            iVar9 = iVar18 - (handle->strCurExpoTbl).Points[Lower].i4TVxBASE;
            uVar24 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[Lower].i4SSVxBASE - iVar19;
            uVar14 = (((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[Lower].i4DSVxBASE - iVar20) + 0x4000;
            if ((iVar25 <= (int)(iVar9 + uVar24 + uVar14)) && (0x1fff < (int)(uVar24 + uVar14)))
            {
                uVar23 = -iVar25;
                uVar1 = (handle->strPlainExpoTbl).ExpoTbl[Upper].u2FNumx10;
                if ((int)((uVar23 ^ (int)uVar23 >> 0x1f) - ((int)uVar23 >> 0x1f)) < iVar9)
                {
                    if (iVar9 < 1)
                    {
                        uVar22 = uVar23;
                        uVar23 = 0;
                    }
                    else
                    {
                        uVar22 = 0;
                    }
                }
                else
                {
                    uVar22 = iVar9 - iVar25;
                    uVar23 = -iVar9;
                }
                uVar7 = ((int)(uVar15 * uVar15 * 0x400) / (int)((u32)uVar2 * (u32)uVar2));
                if (uVar7 < uVar8)
                {
                    if (uVar8 < 0x401)
                    {
                        local_80 = 0;
                    }
                    else
                    {
                        local_80 = pOutExpo->u4SensorUSec * uVar7 >> 10;
                        uVar7 = 0x400;
                    }
                }
                else
                {
                    local_80 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower].u4USec;
                    uVar7 = ((u32)(uVar7 << 10) / (u32)(uVar8));
                }
                if ((int)((uVar22 ^ (int)uVar22 >> 0x1f) - ((int)uVar22 >> 0x1f)) < (int)uVar24)
                {
                    if ((int)uVar24 < 1)
                    {
                        uVar8 = uVar22;
                        uVar22 = 0;
                    }
                    else
                    {
                        uVar8 = 0;
                    }
                }
                else
                {
                    uVar8 = uVar22 - uVar24;
                    uVar22 = uVar24;
                }
                if (uVar7 < uVar6)
                {
                    if (uVar6 < 0x401)
                    {
                        uVar13 = 0;
                    }
                    else
                    {
                        uVar13 = uVar7 * pOutExpo->u4SensorGain;
                        uVar7 = 0x400;
                        uVar13 = uVar13 >> 10;
                    }
                }
                else
                {
                    uVar13 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower].u4SensorGain;
                    uVar7 = ((u32)(uVar7 << 10) / (u32)(uVar6));
                }
                if ((int)((uVar8 ^ (int)uVar8 >> 0x1f) - ((int)uVar8 >> 0x1f)) < (int)uVar14)
                {
                    if ((int)uVar14 < 1)
                    {
                        uVar6 = uVar8;
                        uVar8 = 0;
                    }
                    else
                    {
                        uVar6 = 0;
                    }
                }
                else
                {
                    uVar6 = uVar8 - uVar14;
                    uVar8 = uVar14;
                }
                if (uVar7 < (u32)uVar27)
                {
                    if ((u32)uVar27 < 0x401)
                    {
                        uVar7 = 0;
                    }
                    else
                    {
                        uVar7 = pOutExpo->u4ISPGain * uVar7 >> 10;
                    }
                }
                else
                {
                    uVar7 = ((u32)(((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower]. u4TotalGain << 10) / (u32)(((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Lower]. u4SensorGain));
                }
                pOutExpoApex->i4AVxBASE = iVar10;
                pOutExpoApex->i4TVxBASE = iVar18 + uVar23;
                pOutExpoApex->i4SSVxBASE = iVar19 + uVar22;
                pOutExpoApex->i4DSVxBASE = iVar20 + uVar8;
                pOutExpo->u4SensorGain = uVar13;
                pOutExpo->u4ISPGain = uVar7;
                pOutExpo->u2Fnx10 = uVar1;
                pOutExpo->u4SensorUSec = local_80;
                iVar21 = iVar25;
                goto LAB_0007d2d6;
            }
            if ((iVar21 <= iVar12 + iVar26 + iVar5) && (0x3fff < iVar5 + iVar26))
            {
                uVar23 = -iVar21;
                uVar2 = (handle->strPlainExpoTbl).ExpoTbl[Lower].u2FNumx10;
                if ((int)((uVar23 ^ (int)uVar23 >> 0x1f) - ((int)uVar23 >> 0x1f)) < iVar12)
                {
                    if (iVar12 < 1)
                    {
                        uVar22 = uVar23;
                        uVar23 = 0;
                    }
                    else
                    {
                        uVar22 = 0;
                    }
                }
                else
                {
                    uVar22 = iVar12 - iVar21;
                    uVar23 = -iVar12;
                }
                uVar13 = ((int)(uVar13 * uVar13 * 0x400) / (int)((u32)uVar1 * (u32)uVar1));
                uVar6 = ((u32)(uVar16 << 10) / (u32)(uVar17));
                if (uVar13 < uVar6)
                {
                    if (uVar8 < 0x401)
                    {
                        uVar15 = 0;
                    }
                    else
                    {
                        uVar15 = pOutExpo->u4SensorUSec * uVar13 >> 10;
                        uVar13 = 0x400;
                    }
                }
                else
                {
                    uVar15 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper].u4USec;
                    uVar13 = ((u32)(uVar13 << 10) / (u32)(uVar6));
                }
                if ((int)((uVar22 ^ (int)uVar22 >> 0x1f) - ((int)uVar22 >> 0x1f)) < (int)uVar24)
                {
                    if ((int)uVar24 < 1)
                    {
                        uVar8 = uVar22;
                        uVar22 = 0;
                    }
                    else
                    {
                        uVar8 = 0;
                    }
                }
                else
                {
                    uVar8 = uVar22 - uVar24;
                    uVar22 = uVar24;
                }
                if (uVar13 < uVar7)
                {
                    if (uVar7 < 0x401)
                    {
                        uVar16 = 0;
                    }
                    else
                    {
                        uVar16 = uVar13 * pOutExpo->u4SensorGain;
                        uVar13 = 0x400;
                        uVar16 = uVar16 >> 10;
                    }
                }
                else
                {
                    uVar16 = ((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper].u4SensorGain;
                    uVar13 = ((u32)(uVar13 << 10) / (u32)(uVar7));
                }
                if ((int)((uVar8 ^ (int)uVar8 >> 0x1f) - ((int)uVar8 >> 0x1f)) < (int)uVar14)
                {
                    if ((int)uVar14 < 1)
                    {
                        uVar6 = uVar8;
                        uVar8 = 0;
                    }
                    else
                    {
                        uVar6 = 0;
                    }
                }
                else
                {
                    uVar6 = uVar8 - uVar14;
                    uVar8 = uVar14;
                }
                if (uVar13 < (u32)uVar28)
                {
                    if ((u32)uVar28 < 0x401)
                    {
                        uVar7 = 0;
                    }
                    else
                    {
                        uVar7 = uVar13 * pOutExpo->u4ISPGain >> 10;
                    }
                }
                else
                {
                    uVar7 = ((u32)(((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper]. u4TotalGain << 10) / (u32)(((AE_EXPO_TBL *)(&handle->strFlickerEx + 1))->ExpoTbl[Upper]. u4SensorGain));
                }
                pOutExpoApex->i4AVxBASE = iVar11;
                pOutExpoApex->i4TVxBASE = iVar18 - uVar23;
                pOutExpoApex->i4SSVxBASE = iVar19 - uVar22;
                pOutExpoApex->i4DSVxBASE = iVar20 - uVar8;
                pOutExpo->u4SensorUSec = uVar15;
                pOutExpo->u4SensorGain = uVar16;
                pOutExpo->u2Fnx10 = uVar2;
                pOutExpo->u4ISPGain = uVar7;
                goto LAB_0007d2d6;
            }
        }
    }
    else
    {
        bVar3 = (*handle->pAE_GetExpTblMaxIdx)(handle);
        uVar6 = (u32)bVar3;
        uVar17 = (handle->strCurExpoTbl).Points[0].i4TVxBASE;
        uVar23 = (handle->strCurExpoTbl).Points[0].i4SSVxBASE;
        uVar24 = (handle->strCurExpoTbl).Points[0].i4DSVxBASE;
        uVar7 = (handle->strCurExpoTbl).Points[uVar6 - 1].i4DSVxBASE;
        uVar16 = (handle->strCurExpoTbl).Points[uVar6 - 1].i4TVxBASE;
        uVar22 = (handle->strCurExpoTbl).Points[uVar6 - 1].i4SSVxBASE;
        uVar8 = (handle->strCurExpoTbl).Points[0].i4AVxBASE;
        uVar13 = (handle->strCurExpoTbl).Points[uVar6 - 1].i4AVxBASE;
        uVar6 = (*handle->pAE_FindClosestAV)(handle,pOutExpoApex->i4AVxBASE,2,0);
        uVar14 = pOutExpoApex->i4AVxBASE;
        iVar11 = pOutExpoApex->i4SSVxBASE;
        iVar21 = pOutExpoApex->i4DSVxBASE;
        uVar15 = pOutExpoApex->i4TVxBASE;
        pOutExpoApex->i4AVxBASE = uVar6;
        iVar10 = uVar15 - (uVar6 - uVar14);
        if (iVar10 < (int)uVar16)
        {
            pOutExpoApex->i4TVxBASE = uVar16;
            iVar10 -= uVar16;
        }
        else if ((int)uVar17 < iVar10)
        {
            iVar10 -= uVar17;
            pOutExpoApex->i4TVxBASE = uVar17;
        }
        else
        {
            pOutExpoApex->i4TVxBASE = iVar10;
            iVar10 = 0;
        }
        iVar10 = iVar11 - iVar10;
        if (iVar10 < (int)uVar23)
        {
            pOutExpoApex->i4SSVxBASE = uVar23;
            iVar10 -= uVar23;
        }
        else if ((int)uVar22 < iVar10)
        {
            iVar10 -= uVar22;
            pOutExpoApex->i4SSVxBASE = uVar22;
        }
        else
        {
            pOutExpoApex->i4SSVxBASE = iVar10;
            iVar10 = 0;
        }
        iVar10 += iVar21;
        if (iVar10 < (int)uVar24)
        {
            pOutExpoApex->i4DSVxBASE = uVar24;
            a2 = iVar10 - uVar24;
        }
        else
        {
            iVar5 = uVar7 + 0x4000;
            if (iVar5 < iVar10)
            {
                a2 = iVar10 - iVar5;
                pOutExpoApex->i4DSVxBASE = iVar5;
            }
            else
            {
                pOutExpoApex->i4DSVxBASE = iVar10;
                a2 = 0;
            }
        }
        a15 = pOutExpoApex->i4DSVxBASE + pOutExpoApex->i4SSVxBASE;
        pOutExpoApex->i4BVxBASE = (uVar6 + pOutExpoApex->i4TVxBASE) - a15;
        if (a2 != 0)
        {
            CamOsPrintf("MAV:%u, Max/Min TV:%u,%u, SSV:%u,%u, DSV:%u,%u, AV:%u,%u, AV/TV/SV Input:%u,%u,%u Output:%u,%u,%u\n" ,(handle->strManualExp).i4AVxBASE,uVar17,uVar16,uVar22,uVar23,uVar7,uVar24,uVar13, uVar8,uVar14,uVar15,iVar21 + iVar11,uVar6,pOutExpoApex->i4TVxBASE,a15);
            CamOsPrintf("[%s] i4AVDiff:%u\n","pAE_CalApexAuto2",a2);
        }
    }
    uVar6 = 0;
    uVar8 = 0;
    uVar22 = 0;
    uVar23 = 0;
    iVar21 = 0;
LAB_0007d2d6:
    iVar10 = (pOutExpoApex->i4TVxBASE + pOutExpoApex->i4AVxBASE) - (pOutExpoApex->i4DSVxBASE + pOutExpoApex->i4SSVxBASE);
    pOutExpoApex->i4BVxBASE = iVar10;
    if ((int)((u32)handle->u2DbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[%s] Band:%d, PredYx10/TargetYx10/CurYx10: %u,%u,%u IntpBV:%d, i4Delta:%d, ResOut:%d,%d,%d,%d\n" ,"pAE_CalApexAuto2",handle->eFlicker,handle->u4PredYx10,handle->u4SceneTargetx10, handle->u4CurYx10,iVar10,uVar6,iVar21,uVar23,uVar22,uVar8);
    }
    return 0;
}

static int pAE_CalApexAV2(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_S32 MVar3;
    int iVar4;
    int iVar5;
    int iVar6;
    int iVar7;
    int iVar8;
    int iVar9;
    int iVar10;
    int iVar11;
    int iVar12;
    int iVar13;
    int iVar14;
    int iVar15;
    int iVar16;
    int iVar17;
    u32 uVar2;

    uVar2 = ((*handle->pAE_GetExpTblMaxIdx)(handle));
    iVar12 = (handle->strCurExpoTbl).Points[0].i4TVxBASE;
    iVar16 = (handle->strCurExpoTbl).Points[0].i4SSVxBASE;
    iVar17 = (handle->strCurExpoTbl).Points[0].i4DSVxBASE;
    iVar7 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4DSVxBASE;
    iVar14 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4TVxBASE;
    iVar15 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4SSVxBASE;
    iVar8 = (handle->strCurExpoTbl).Points[0].i4AVxBASE;
    iVar9 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4AVxBASE;
    iVar4 = (handle->strManualExp).i4AVxBASE;
    iVar5 = iVar8;
    if ((iVar4 <= iVar8) && (iVar5 = iVar4, iVar4 < iVar9))
        iVar5 = iVar9;
    (handle->strManualExp).i4AVxBASE = iVar5;
    MVar3 = (*handle->pAE_FindClosestAV)(handle,iVar5,2,0);
    iVar4 = pOutExpo->i4AVxBASE;
    iVar10 = pOutExpo->i4TVxBASE;
    pOutExpo->i4AVxBASE = MVar3;
    iVar11 = pOutExpo->i4SSVxBASE;
    iVar5 = pOutExpo->i4DSVxBASE;
    iVar13 = (iVar10 + iVar4) - MVar3;
    if (iVar13 < iVar14)
    {
        iVar13 = iVar13 - iVar14;
        pOutExpo->i4TVxBASE = iVar14;
    }
    else if (iVar12 < iVar13)
    {
        iVar13 = iVar13 - iVar12;
        pOutExpo->i4TVxBASE = iVar12;
    }
    else
    {
        pOutExpo->i4TVxBASE = iVar13;
        iVar13 = 0;
    }
    iVar13 = iVar11 - iVar13;
    if (iVar13 < iVar16)
    {
        iVar13 = iVar13 - iVar16;
        pOutExpo->i4SSVxBASE = iVar16;
    }
    else if (iVar15 < iVar13)
    {
        iVar13 = iVar13 - iVar15;
        pOutExpo->i4SSVxBASE = iVar15;
    }
    else
    {
        pOutExpo->i4SSVxBASE = iVar13;
        iVar13 = 0;
    }
    iVar13 = iVar13 + iVar5;
    if (iVar13 < iVar17)
    {
        iVar13 = iVar13 - iVar17;
        pOutExpo->i4DSVxBASE = iVar17;
    }
    else
    {
        iVar6 = iVar7 + 0x4000;
        if (iVar6 < iVar13)
        {
            iVar13 = iVar13 - iVar6;
            pOutExpo->i4DSVxBASE = iVar6;
        }
        else
        {
            pOutExpo->i4DSVxBASE = iVar13;
            iVar13 = 0;
        }
    }
    iVar6 = pOutExpo->i4DSVxBASE + pOutExpo->i4SSVxBASE;
    pOutExpo->i4BVxBASE = (pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE) - iVar6;
    if (iVar13 == 0)
        return 0;
    CamOsPrintf("MAV:%u, Max/Min TV:%u,%u, SSV:%u,%u, DSV:%u,%u, AV:%u,%u, AV/TV/SV Input:%u,%u,%u Output:%u,%u,%u\n", (handle->strManualExp).i4AVxBASE, iVar12, iVar14, iVar15, iVar16, iVar7, iVar17, iVar9, iVar8, iVar4, iVar10, iVar11 + iVar5, pOutExpo->i4AVxBASE, pOutExpo->i4TVxBASE, iVar6);
    CamOsPrintf("[%s] i4AVDiff:%u\n", __FUNCTION__, iVar13);
    return 0;
}

static int pAE_CalApexSV2(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpo)
{
    u8 bVar1;
    int iVar3;
    int iVar4;
    int a6;
    int *piVar5;
    int a10;
    int a8;
    int iVar6;
    int iVar7;
    int iVar8;
    int iVar9;
    int a7;
    int a5;
    int a3;
    int a4;
    int a9;
    int iVar10;
    u32 uVar2;

    bVar1 = (*handle->pAE_GetExpTblMaxIdx)(handle);
    uVar2 = (u32)bVar1;
    a6 = (handle->strCurExpoTbl).Points[0].i4SSVxBASE;
    a3 = (handle->strCurExpoTbl).Points[0].i4TVxBASE;
    iVar10 = (handle->strCurExpoTbl).Points[0].i4BVxBASE;
    piVar5 = &(handle->strManualExp).i4SSVxBASE;
    a8 = (handle->strCurExpoTbl).Points[0].i4DSVxBASE;
    iVar6 = pOutExpo->i4TVxBASE;
    a5 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4SSVxBASE;
    a4 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4TVxBASE;
    iVar7 = *piVar5;
    a7 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4DSVxBASE;
    iVar3 = (handle->strCurExpoTbl).Points[uVar2 - 1].i4BVxBASE;
    iVar4 = a5;
    if ((iVar7 <= a5) && (iVar4 = iVar7, iVar7 < a6))
    {
        iVar4 = a6;
    }
    *piVar5 = iVar4;
    iVar8 = (handle->strManualExp).i4DSVxBASE;
    iVar7 = a7;
    if ((iVar8 <= a7) && (iVar7 = iVar8, iVar8 < a8))
    {
        iVar7 = a8;
    }
    (handle->strManualExp).i4DSVxBASE = iVar7;
    a9 = pOutExpo->i4AVxBASE;
    iVar8 = pOutExpo->i4DSVxBASE + pOutExpo->i4SSVxBASE;
    iVar9 = (iVar7 + iVar4) - iVar8;
    a10 = pOutExpo->i4TVxBASE;
    iVar7 = a5;
    if ((iVar4 <= a5) && (iVar7 = iVar4, iVar4 < a6))
    {
        iVar7 = a6;
    }
    pOutExpo->i4SSVxBASE = iVar7;
    iVar7 = (handle->strManualExp).i4DSVxBASE;
    iVar4 = a7;
    if ((iVar7 <= a7) && (iVar4 = iVar7, iVar7 < a8))
    {
        iVar4 = a8;
    }
    pOutExpo->i4DSVxBASE = iVar4;
    iVar4 = iVar3 + a5 + a7;
    iVar3 = a10 + a9;
    iVar7 = iVar10 + a6 + a8;
    if (iVar7 < iVar3 + iVar9)
    {
        iVar9 = iVar7 - iVar3;
    }
    if (iVar3 + iVar9 < iVar4)
    {
        iVar9 = iVar4 - iVar3;
    }
    iVar4 = iVar6 + iVar9;
    bVar1 = (u8)~(u8)((u32)iVar9 >> 0x18) >> 7;
    if ((iVar4 < a4) || (a3 < iVar4))
    {
        iVar4 = a9 + iVar9;
    }
    else
    {
        bVar1 = 2;
        iVar4 = a9;
    }
    iVar4 = (*handle->pAE_FindClosestAV)(handle,iVar4,bVar1,0);
    iVar3 = pOutExpo->i4AVxBASE;
    pOutExpo->i4AVxBASE = iVar4;
    iVar6 = iVar6 + (iVar4 - iVar3) + iVar9;
    if (iVar6 < a4)
    {
        pOutExpo->i4TVxBASE = a4;
        iVar6 = iVar6 - a4;
    }
    else if (a3 < iVar6)
    {
        iVar6 = iVar6 - a3;
        pOutExpo->i4TVxBASE = a3;
    }
    else
    {
        pOutExpo->i4TVxBASE = iVar6;
        iVar6 = 0;
    }
    iVar4 = pOutExpo->i4DSVxBASE + pOutExpo->i4SSVxBASE;
    pOutExpo->i4BVxBASE = (pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE) - iVar4;
    CamOsPrintf("MSV:%d, i4SVDiff:%d Max/Min TV:%d,%d, SSV:%d,%d, DSV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d \n" ,(handle->strManualExp).i4SSVxBASE + (handle->strManualExp).i4DSVxBASE,iVar6,a3,a4,a5, a6,a7,a8,a9,a10,iVar8,pOutExpo->i4AVxBASE,pOutExpo->i4TVxBASE,iVar4);
    return 0;
}

int AE_CalApexSVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    s64 lVar1;
    int iVar4;
    int iVar5;
    MS_U32 MVar6;
    int iVar7;
    u32 uVar8;
    int iVar9;
    u32 uVar10;
    int iVar11;
    int iVar13;
    int iVar14;
    int iVar15;
    bool bVar16;
    u64 uVar17;
    u64 uVar18;
    u64 local_30;
    u32 uVar3;

    uVar3 = (u32)((*handle->pAE_GetExpTblMaxIdxShort)(handle));
    uVar8 = pOutExpo->u4SensorGain;
    iVar14 = (handle->strCurExpoTblShort).Points[0].i4TVxBASE;
    iVar7 = (handle->strCurExpoTblShort).Points[0].i4SSVxBASE;
    local_30 = 0;
    iVar15 = (handle->strCurExpoTblShort).Points[uVar3 - 1].i4TVxBASE;
    iVar5 = (handle->strCurExpoTblShort).Points[uVar3 - 1].i4SSVxBASE;
    iVar11 = (handle->strCurExpoTblShort).Points[0].i4DSVxBASE;
    iVar4 = (handle->strCurExpoTblShort).Points[uVar3 - 1].i4DSVxBASE;
    iVar13 = pOutExpoApex->i4TVxBASE;
    uVar10 = pOutExpo->u4ISPGain;
    if (handle->AeInputParameter->HDRMode == 2)
    {
        iVar7 = (handle->strNextExpo).i4SSVxBASE;
        iVar5 = (handle->strNextExpo).i4DSVxBASE;
        iVar4 = pOutExpoApex->i4SSVxBASE;
        pOutExpoApex->i4SSVxBASE = iVar7;
        iVar5 = ((iVar5 + iVar7) - iVar4) - pOutExpoApex->i4DSVxBASE;
        pOutExpoApex->i4DSVxBASE = (handle->strNextExpo).i4DSVxBASE;
        MVar6 = (handle->strExpoVal).u4SensorGain;
    }
    else
    {
        iVar9 = (handle->strManualExpShort).i4SSVxBASE;
        if ((iVar9 <= iVar5) && (iVar5 = iVar9, iVar9 < iVar7))
            iVar5 = iVar7;
        (handle->strManualExpShort).i4SSVxBASE = iVar5;
        iVar9 = (handle->strManualExp).i4DSVxBASE;
        iVar7 = pOutExpoApex->i4SSVxBASE;
        pOutExpoApex->i4SSVxBASE = iVar5;
        iVar5 = ((iVar9 - iVar7) - pOutExpoApex->i4DSVxBASE) + iVar5;
        iVar7 = (handle->strNextExpo).i4DSVxBASE;
        if ((iVar7 <= iVar4) && (iVar4 = iVar7, iVar7 < iVar11))
            iVar4 = iVar11;
        pOutExpoApex->i4DSVxBASE = iVar4;
        MVar6 = (handle->user_setting).strPlainExpoShort.u4SensorGain;
    }
    pOutExpo->u4SensorGain = MVar6;
    iVar5 = iVar5 + iVar13;
    pOutExpo->u4ISPGain = (handle->strExpoVal).u4ISPGain;
    if (iVar5 < iVar15)
    {
        pOutExpoApex->i4TVxBASE = iVar15;
        MVar6 = (handle->strPlainShortExpoTbl).ExpoTbl[uVar3 - 1].u4USec;
    }
    else
    {
        if (iVar5 <= iVar14)
        {
            pOutExpoApex->i4TVxBASE = iVar5;
            uVar18 = (u64)uVar8 * (u64)pOutExpo->u4SensorUSec;
            lVar1 = (uVar18 & 0xffffffff) * (u64)uVar10;
            iVar4 = uVar10 * (int)(uVar18 >> 0x20) + (int)((u64)lVar1 >> 0x20);
            uVar18 = (u64)pOutExpo->u4SensorGain * (u64)pOutExpo->u4ISPGain;
            if ((int)(uVar18 >> 0x20) == 0 && uVar18 < 0x400)
                uVar18 = 0x400;
            uVar17 = CamOsMathDivU64((((u64)(u32)(iVar4) << 32) | (u32)((lVar1))),uVar18,&local_30);
            iVar5 = (int)(uVar17 >> 0x20);
            MVar6 = (handle->strPlainShortExpoTbl).ExpoTbl[0].u4USec;
            bVar16 = iVar5 == 0;
            if (iVar5 == 0)
                bVar16 = uVar17 <= MVar6;
            if (!bVar16)
            {
                uVar18 = CamOsMathDivU64((((u64)(u32)(iVar4) << 32) | (u32)((lVar1))),uVar18,&local_30);
                MVar6 = (MS_U32)uVar18;
            }
            pOutExpo->u4SensorUSec = MVar6;
            pOutExpoApex->i4BVxBASE = ((pOutExpoApex->i4AVxBASE + pOutExpoApex->i4TVxBASE) - pOutExpoApex->i4SSVxBASE) - pOutExpoApex->i4DSVxBASE;
            return 0;
        }
        pOutExpoApex->i4TVxBASE = iVar14;
        MVar6 = (handle->strPlainShortExpoTbl).ExpoTbl[0].u4USec;
    }
    pOutExpo->u4SensorUSec = MVar6;
    pOutExpoApex->i4BVxBASE = ((pOutExpoApex->i4AVxBASE + pOutExpoApex->i4TVxBASE) - pOutExpoApex->i4SSVxBASE) - pOutExpoApex->i4DSVxBASE;
    return 0;
}

static int pAE_CalApexTV(cam_ae_handle_t *handle, unsigned char Lower, unsigned char Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_S32 i4MinSV;
    MS_S32 i4MaxSV;
    MS_S32 i4MaxBV;
    MS_S32 i4MinBV;
    MS_S32 i4MinTV;
    MS_S32 i4TVDiff;
    MS_S32 i4SV;
    MS_S32 i4AVDiff;
    MS_S32 i4MinTotalSV;
    MS_S32 i4MaxTotalSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    i4MinSV = handle->strCurExpoTbl.Points[0].i4DSVxBASE + handle->strCurExpoTbl.Points[0].i4SSVxBASE;
    i4MaxSV = handle->strCurExpoTbl.Points[NumPoints - 1].i4DSVxBASE + handle->strCurExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    i4MaxBV = handle->strCurExpoTbl.Points[0].i4BVxBASE;
    i4MinBV = handle->strCurExpoTbl.Points[NumPoints - 1].i4BVxBASE;
    i4MinTV = handle->strCurExpoTbl.Points[NumPoints - 1].i4TVxBASE;
    if (handle->strManualExp.i4TVxBASE <= handle->strCurExpoTbl.Points[0].i4TVxBASE)
    {
        if (handle->strManualExp.i4TVxBASE < i4MinTV)
            handle->strManualExp.i4TVxBASE = i4MinTV;
    }
    else
        handle->strManualExp.i4TVxBASE = handle->strCurExpoTbl.Points[0].i4TVxBASE;
    i4MaxTotalSV = i4MaxBV + i4MinSV;
    i4MinTotalSV = i4MinBV + i4MaxSV;
    strInputExpo = *pOutExpo;
    i4SV = strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE;
    i4TVDiff = (handle->strManualExp.i4TVxBASE + strInputExpo.i4AVxBASE <= i4MaxTotalSV) ? handle->strManualExp.i4TVxBASE - strInputExpo.i4TVxBASE : i4MaxTotalSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    if (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE + i4TVDiff < i4MinTotalSV)
        i4TVDiff = i4MinTotalSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    pOutExpo->i4TVxBASE = strInputExpo.i4TVxBASE + i4TVDiff;
    if ((i4TVDiff + i4SV < i4MinSV) || (i4TVDiff + i4SV > i4MaxSV))
    {
        MS_S32 i4NewAV;
        i4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE - i4TVDiff, (i4TVDiff <= 0) ? 1 : 0, 0);
        i4AVDiff = i4TVDiff - pOutExpo->i4AVxBASE + i4NewAV;
        pOutExpo->i4AVxBASE = i4NewAV;
    }
    else
    {
        MS_S32 i4NewAV;
        i4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE, 2, 0);
        i4AVDiff = i4TVDiff - pOutExpo->i4AVxBASE + i4NewAV;
        pOutExpo->i4AVxBASE = i4NewAV;
    }
    if (i4AVDiff + i4SV < i4MinSV)
    {
        i4TVDiff = i4AVDiff + i4SV - i4MinSV;
        pOutExpo->i4DSVxBASE = handle->strCurExpoTbl.Points[0].i4DSVxBASE;
        pOutExpo->i4SSVxBASE = handle->strCurExpoTbl.Points[0].i4SSVxBASE;
    }
    else if (i4AVDiff + i4SV > i4MaxSV)
    {
        pOutExpo->i4DSVxBASE = handle->strCurExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
        pOutExpo->i4SSVxBASE = handle->strCurExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
        i4TVDiff = i4AVDiff + i4SV - i4MaxSV;
    }
    else
    {
        MS_S32 i4MinSSV;
        MS_S32 i4MaxSSV;
        MS_S32 i4SSV;
        i4MinSSV = handle->strCurExpoTbl.Points[0].i4SSVxBASE;
        i4MaxSSV = handle->strCurExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
        i4SSV = i4AVDiff + pOutExpo->i4SSVxBASE;
        if (i4SSV < i4MinSSV)
        {
            i4AVDiff = i4SSV - i4MinSSV;
            pOutExpo->i4SSVxBASE = i4MinSSV;
        }
        else if (i4SSV > i4MaxSSV)
        {
            i4AVDiff = i4SSV - i4MaxSSV;
            pOutExpo->i4SSVxBASE = i4MaxSSV;
        }
        else
        {
            pOutExpo->i4SSVxBASE = i4SSV;
            i4AVDiff = 0;
        }
        pOutExpo->i4DSVxBASE = i4AVDiff + pOutExpo->i4DSVxBASE;
        i4TVDiff = 0;
    }
    pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
    if (i4TVDiff == 0)
        return 0;
    CamOsPrintf("[%s]MTV: %d, Max/Min SV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d\n", __FUNCTION__, handle->strManualExp.i4TVxBASE, i4MaxSV, i4MinSV, strInputExpo.i4AVxBASE, strInputExpo.i4TVxBASE, i4SV, pOutExpo->i4AVxBASE, pOutExpo->i4TVxBASE, pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
    CamOsPrintf("[%s] i4TVDiff:%d\n", __FUNCTION__, i4TVDiff);
    return 0;
}

MS_S32 AE_CalApexTVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
    int iVar3;
    int iVar4;
    int iVar5;
    int iVar6;
    int iVar7;
    int iVar8;
    int iVar9;
    int iVar10;
    int iVar11;
    int iVar12;
    int iVar13;
    int iVar14;
    int iVar15;
    u32 uVar2;

    uVar2 = ((*handle->pAE_GetExpTblMaxIdx)(handle));
    iVar6 = (handle->strCurExpoTblShort).Points[0].i4DSVxBASE;
    iVar11 = (handle->strCurExpoTblShort).Points[0].i4SSVxBASE;
    iVar8 = (handle->strCurExpoTblShort).Points[0].i4BVxBASE;
    iVar13 = iVar6 + iVar11;
    iVar3 = (handle->strCurExpoTblShort).Points[uVar2 - 1].i4BVxBASE;
    iVar10 = (handle->strCurExpoTblShort).Points[uVar2 - 1].i4DSVxBASE;
    iVar5 = (handle->strCurExpoTblShort).Points[uVar2 - 1].i4SSVxBASE;
    iVar14 = (handle->strCurExpoTblShort).Points[uVar2 - 1].i4TVxBASE;
    iVar9 = (handle->strManualExpShort).i4TVxBASE;
    iVar7 = iVar10 + iVar5;
    iVar4 = (handle->strCurExpoTblShort).Points[0].i4TVxBASE;
    if ((iVar9 <= iVar4) && (iVar4 = iVar9, iVar9 < iVar14))
        iVar4 = iVar14;
    (handle->strManualExpShort).i4TVxBASE = iVar4;
    iVar8 = iVar8 + iVar13;
    iVar9 = pOutExpo->i4DSVxBASE + pOutExpo->i4SSVxBASE;
    iVar14 = pOutExpo->i4AVxBASE;
    iVar15 = pOutExpo->i4TVxBASE;
    iVar12 = iVar15 + iVar14;
    iVar4 = (iVar8 >= iVar4 + iVar14) ? iVar4 - pOutExpo->i4TVxBASE : iVar8 - iVar12;
    iVar3 = iVar3 + iVar7;
    if (iVar12 + iVar4 < iVar3)
        iVar4 = iVar3 - iVar12;
    iVar8 = iVar4 + iVar9;
    iVar3 = pOutExpo->i4TVxBASE + iVar4;
    pOutExpo->i4TVxBASE = iVar3;
    if (iVar8 < iVar13)
    {
        iVar4 = iVar8 - iVar13;
        pOutExpo->i4SSVxBASE = (handle->strCurExpoTblShort).Points[0].i4SSVxBASE;
    }
    else if (iVar7 < iVar8)
    {
        iVar4 = iVar8 - iVar7;
        pOutExpo->i4SSVxBASE = (handle->strCurExpoTblShort).Points[uVar2 - 1].i4SSVxBASE;
    }
    else
    {
        iVar8 = pOutExpo->i4SSVxBASE + iVar4;
        if (iVar8 < iVar11)
        {
            pOutExpo->i4SSVxBASE = iVar11;
        }
        else if (iVar5 < iVar8)
        {
            pOutExpo->i4SSVxBASE = iVar5;
        }
        else
        {
            iVar4 = 0;
            pOutExpo->i4SSVxBASE = iVar8;
        }
    }
    if (handle->AeInputParameter->HDRMode == 2)
    {
        iVar8 = (handle->strNextExpo).i4SSVxBASE;
        if ((iVar8 <= iVar5) && (iVar5 = iVar11, iVar11 < iVar8))
            iVar5 = iVar8;
        pOutExpo->i4SSVxBASE = iVar5;
        iVar5 = (handle->strNextExpo).i4DSVxBASE;
        if ((iVar5 <= iVar10) && (iVar10 = iVar6, iVar6 < iVar5))
            iVar10 = iVar5;
        pOutExpo->i4DSVxBASE = iVar10;
    }
    iVar5 = pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE;
    pOutExpo->i4BVxBASE = (iVar14 - iVar5) + iVar3;
    if (iVar4 != 0)
    {
        CamOsPrintf("[%s]MTV: %d, Max/Min SV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d\n", __FUNCTION__, (handle->strManualExp).i4TVxBASE, iVar7, iVar13, iVar14, iVar15, iVar9, iVar14, iVar3, iVar5);
        CamOsPrintf("[%s] i4TVDiff:%d\n", __FUNCTION__, iVar4);
        return 0;
    }
    return 0;
}

int pAE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal)
{
    s64 lVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    AE_BANDING AVar5;
    u32 uVar6;
    MS_CAM_BOOL MVar7;
    u32 a;
    u32 b;
    u32 uVar8;
    u64 uVar9;
    u64 nRemainder;

    uVar4 = strExpoVal->u4ISPGain;
    AVar5 = handle->eFlicker;
    b = 0x208d;
    a = strExpoVal->u4SensorUSec;
    uVar6 = strExpoVal->u4SensorGain;
    if (AVar5 != BANDING_60HZ)
    {
        b = 10000;
    }
    *(u32 *)&nRemainder = 0;
    *(u32 *)((char *)&nRemainder + 4) = 0;
    if (handle->eFlickerMode == AE_FLICKER_DISABLE)
    {
        return 0;
    }
    MVar7 = handle->bAutoFlickerFrequencyDetection;
    if (a < b)
    {
        uVar2 = a;
        if (MVar7 != MS_FALSE)
        {
            uVar2 = b;
        }
        uVar3 = 0x400;
        goto LAB_0007f700;
    }
    if (MVar7 == MS_FALSE)
    {
        uVar2 = ((u32)(a) / (u32)(b));
    }
    else
    {
        uVar2 = ((u32)(a) / (u32)(b));
        if (AVar5 == BANDING_60HZ)
        {
            switch(uVar2)
            {
                case 5:
                case 0xb:
                code_r0x0007f6e0: uVar2 = uVar2 - 1;
                break;
                case 6:
                case 0xc:
                uVar2 = uVar2 + 1;
            }
        }
        else if ((uVar2 - 5 < 0xb) && ((1 << (uVar2 - 5 & 0xff) & 0x421U) != 0)) goto code_r0x0007f6e0;
    }
    uVar2 = uVar2 * b;
    if (uVar2 == 0)
    {
        uVar2 = 1;
    }
    uVar3 = ((u32)(a << 10) / (u32)(uVar2));
LAB_0007f700:
    handle->u4BandingGain = uVar3;
    if (handle->bUseDgain2CompBanding == MS_FALSE)
    {
        uVar8 = uVar6 * uVar3 >> 10;
        uVar3 = uVar4;
    }
    else
    {
        uVar3 = uVar4 * uVar3 >> 10;
        uVar8 = uVar6;
    }
    if (((a < b) && (MVar7 != MS_FALSE)) && (uVar3 = ((u32)(a * uVar3) / (u32)(uVar2)), uVar3 < 0x400))
    {
        uVar4 = ((u32)(a * (uVar4 * uVar6 >> 10)) / (u32)(uVar2));
        uVar8 = (u32)strExpoVal->u2HWSensorMinGain;
        if (strExpoVal->u2HWSensorMinGain < uVar4)
        {
            uVar8 = uVar4;
        }
        uVar3 = 0x400;
    }
    uVar4 = strExpoVal->u4HWSensorMaxGain;
    uVar6 = strExpoVal->u4HWISPMaxGain;
    if ((int)((u64)uVar6 * (u64)uVar4 >> 0x20) == 0 && (u32)((u64)uVar6 * (u64)uVar4) < uVar8 * uVar3)
    {
        uVar3 = uVar6;
        if ((int)((u32)handle->u2DbgLevel << 0x18) < 0)
        {
            CamOsPrintf("[%s] Banding limited to (AGain,DGain) = (%7u,%6u); Input (AGain,DGain) = (%7u,%6u)\n" ,__FUNCTION__,uVar4,uVar6,uVar4,uVar6);
        }
    }
    else
    {
        if (uVar4 < uVar8)
        {
            uVar3 = ((u32)(uVar8 * uVar3) / (u32)(uVar4));
            uVar8 = uVar4;
        }
        uVar4 = uVar8;
        if (uVar6 < uVar3)
        {
            uVar4 = ((u32)(uVar4 * uVar3) / (u32)(uVar6));
            uVar3 = uVar6;
        }
    }
    if ((int)((u32)handle->u2DbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[%s] Before : Shtter = %lu, AGain = %lu, DGain = %lu\n",__FUNCTION__, strExpoVal->u4SensorUSec,strExpoVal->u4SensorGain,strExpoVal->u4ISPGain);
    }
    strExpoVal->u4SensorUSec = uVar2;
    strExpoVal->u4SensorGain = uVar4;
    strExpoVal->u4ISPGain = uVar3;
    lVar1 = ((u64)uVar4 * (u64)uVar3 & 0xffffffff) * (u64)uVar2;
    uVar9 = CamOsMathDivU64((((u64)(u32)(uVar2 * (int)((u64)uVar4 * (u64)uVar3 >> 0x20) + (int)((u64)lVar1 >> 0x20)) << 32) | (u32)((int)lVar1)), (u64)(u32)strExpoVal->u2Fnx10 * (u64)(u32)strExpoVal->u2Fnx10,&nRemainder);
    (handle->strExpoVal).u8TargetTotalEnergy = uVar9;
    if ((int)((u32)handle->u2DbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[%s] After  : Shtter = %lu, AGain = %lu, DGain = %lu\n",__FUNCTION__, strExpoVal->u4SensorUSec,strExpoVal->u4SensorGain,strExpoVal->u4ISPGain);
    }
    if (uVar2 != a)
    {
        uVar6 = USEC2TVXBASE(uVar2);
        pExpo->i4TVxBASE = uVar6;
    }
    uVar6 = GAIN2SVXBASE(uVar4);
    pExpo->i4SSVxBASE = uVar6;
    uVar4 = GAIN2SVXBASE(uVar4 * uVar3 >> 10);
    pExpo->i4DSVxBASE = uVar4 - uVar6;
    pExpo->i4BVxBASE = (pExpo->i4TVxBASE + pExpo->i4AVxBASE) - uVar4;
    return 0;
}

static MS_CAM_BOOL pAE_FurtherLimitOnAperture(cam_ae_handle_t *handle)
{
    u16 uVar1;
    u16 uVar2;
    u8 bVar3;

    uVar1 = (handle->strExpoVal).u2HWMinAperture;
    uVar2 = (handle->strExpoVal).u2HWMaxAperture;
    bVar3 = (*handle->pAE_GetExpTblMaxIdx)(handle);
    if ((handle->strCurExpoTbl).Points[0].i4AVxBASE == (Log2LumxBASE[uVar1] + -0xd49a) * 2)
    {
        if ((handle->strCurExpoTbl).Points[bVar3 - 1].i4AVxBASE != (Log2LumxBASE[uVar2] + -0xd49a) * 2)
            return MS_TRUE;
        return MS_FALSE;
    }
    return MS_TRUE;
}

static int pAE_FindClosestAV(cam_ae_handle_t *handle, int i4AV, unsigned char Mode, unsigned char Nth)
{
    int iVar1;
    u8 bVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;

    bVar2 = (*handle->pAE_GetExpTblMaxIdx)(handle);
    uVar5 = (u32)bVar2;
    if (Mode == 1)
    {
        bVar2 = 0;
        uVar3 = uVar5;
        do
        {
            uVar6 = uVar3 - 1;
            if ((int)uVar6 < 1)
                break;
            iVar1 = uVar3 - 1;
            uVar3 = uVar6;
        } while (((handle->strCurExpoTbl).Points[iVar1].i4AVxBASE < i4AV) || (bVar2 = bVar2 + 1, bVar2 < Nth));
    }
    else if (Mode == 2)
    {
        uVar3 = (handle->strCurExpoTbl).Points[0].i4AVxBASE;
        uVar6 = 0;
        for (uVar4 = 0; (int)uVar4 < (int)uVar5; uVar4 = uVar4 + 1)
        {
            uVar7 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[uVar4].i4AVxBASE - i4AV;
            if ((int)uVar7 < 0)
                uVar7 = -uVar7;
            if (uVar7 < uVar3)
            {
                uVar6 = uVar4 & 0xff;
                uVar3 = uVar7;
            }
        }
    }
    else if (Mode == 0)
    {
        uVar6 = 0;
        bVar2 = 0;
        while (((int)uVar6 < (int)uVar5 && ((i4AV < ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[uVar6]. i4AVxBASE || (bVar2 = bVar2 + 1, bVar2 < Nth)))))
            uVar6 = uVar6 + 1;
    }
    else
        uVar6 = 0;
    uVar5 = uVar5 - 1;
    if ((int)uVar6 <= (int)uVar5)
        uVar5 = uVar6 & ~((int)uVar6 >> 0x1f);
    uVar3 = ((AE_APEX_EXPOTBL *)(&handle->strPlainShortExpoTbl + 1))->Points[uVar5].i4AVxBASE;
    uVar5 = (Log2LumxBASE[(handle->strExpoVal).u2HWMinAperture] + -0xd49a) * 2;
    if (uVar3 <= (u32)((Log2LumxBASE[(handle->strExpoVal).u2HWMinAperture] + -0xd49a) * 2))
    {
        if (uVar5 = (Log2LumxBASE[(handle->strExpoVal).u2HWMaxAperture] + -0xd49a) * 2, uVar5 >= uVar3)
            return uVar5;
        return uVar3;
    }
    return uVar5;
}

int pAE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *strExpoVal)
{
    s64 lVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    u32 uVar13;
    MS_CAM_BOOL MVar14;
    u32 uVar15;
    u32 uVar16;
    u64 uVar17;
    u64 uVar18;
    u64 nRemainder;

    uVar4 = (u32)strExpoVal->u2MinISPGain;
    uVar16 = strExpoVal->u4SensorUSec;
    uVar5 = strExpoVal->u4MaxISPGain;
    uVar6 = (u32)strExpoVal->u2MinSensorGain;
    uVar7 = strExpoVal->u4MaxSensorGain;
    uVar8 = (u32)strExpoVal->u2MinShutter;
    uVar9 = strExpoVal->u4MaxShutter;
    uVar10 = strExpoVal->u4SensorGain;
    uVar11 = strExpoVal->u4ISPGain;
    *(u32 *)&nRemainder = 0;
    *(u32 *)((char *)&nRemainder + 4) = 0;
    uVar3 = uVar4;
    if (uVar4 < uVar11)
    {
        uVar3 = uVar11;
    }
    lVar1 = (u64)(uVar10 * uVar11 >> 10) * (u64)uVar16;
    if (uVar5 <= uVar3)
    {
        uVar3 = uVar5;
    }
    if (handle->eExpMode != AE_MODE_M)
    {
        uVar13 = uVar7;
        uVar12 = uVar9;
        uVar15 = uVar5;
        switch(handle->eExpMode)
        {
            case AE_MODE_A:
            case AE_MODE_AV:
            uVar18 = lVar1 * 0x400;
            uVar2 = uVar6;
            if (uVar6 < uVar10)
            {
                uVar2 = uVar10;
            }
            if (uVar7 <= uVar2)
            {
                uVar2 = uVar7;
            }
            uVar17 = CamOsMathDivU64(uVar18,(u64)uVar3 * (u64)uVar2,&nRemainder);
            uVar2 = (u32)uVar17;
            if ((u32)uVar17 < uVar8)
            {
                uVar2 = uVar8;
            }
            if (uVar2 <= uVar9)
            {
                uVar12 = uVar2;
            }
            uVar17 = CamOsMathDivU64(uVar18,(u64)uVar12 * (u64)uVar3,&nRemainder);
            uVar3 = (u32)uVar17;
            if ((u32)uVar17 < uVar6)
            {
                uVar3 = uVar6;
            }
            if (uVar3 <= uVar7)
            {
                uVar13 = uVar3;
            }
            uVar18 = CamOsMathDivU64(uVar18,(u64)uVar13 * (u64)uVar12,&nRemainder);
            uVar3 = (u32)uVar18;
            if ((u32)uVar18 < uVar4)
            {
                uVar3 = uVar4;
            }
            if (uVar3 <= uVar5)
            {
                uVar15 = uVar3;
            }
            break;
            case AE_MODE_SV:
            uVar18 = CamOsMathDivU64(lVar1 * 0x400,(u64)uVar11 * (u64)uVar10,&nRemainder);
            uVar3 = (u32)uVar18;
            if ((u32)uVar18 < uVar8)
            {
                uVar3 = uVar8;
            }
            uVar15 = uVar11;
            uVar13 = uVar10;
            if (uVar3 <= uVar9)
            {
                uVar12 = uVar3;
            }
            break;
            case AE_MODE_TV:
            uVar18 = CamOsMathDivU64(lVar1 * 0x400,(u64)uVar3 * (u64)uVar16,&nRemainder);
            uVar3 = (u32)uVar18;
            if ((u32)uVar18 < uVar6)
            {
                uVar3 = uVar6;
            }
            if (uVar3 <= uVar7)
            {
                uVar13 = uVar3;
            }
            uVar18 = CamOsMathDivU64(lVar1 * 0x400,(u64)uVar13 * (u64)uVar16,&nRemainder);
            uVar3 = (u32)uVar18;
            if ((u32)uVar18 < uVar4)
            {
                uVar3 = uVar4;
            }
            uVar12 = uVar16;
            if (uVar3 <= uVar5)
            {
                uVar15 = uVar3;
            }
            break;
            default:
            uVar15 = 0;
            uVar12 = 0;
            uVar13 = 0;
        }
        if ((((uVar13 == uVar6) || (uVar13 == uVar7)) || (uVar15 == uVar4)) || ((uVar15 == uVar5 || (uVar12 == uVar8))))
        {
            MVar14 = MS_TRUE;
        }
        else
        {
            MVar14 = (MS_CAM_BOOL)(uVar12 == uVar9);
        }
        strExpoVal->bLimited = MVar14;
        if (MVar14 != MS_FALSE)
        {
            strExpoVal->u4SensorUSec = uVar12;
            strExpoVal->u4SensorGain = uVar13;
            strExpoVal->u4ISPGain = uVar15;
            lVar1 = ((u64)uVar13 * (u64)uVar12 & 0xffffffff) * (u64)uVar15;
            uVar18 = CamOsMathDivU64((((u64)(u32)(uVar15 * (int)((u64)uVar13 * (u64)uVar12 >> 0x20 ) + (int)((u64)lVar1 >> 0x20)) << 32) | (u32)((int)lVar1)), (u64)(u32)strExpoVal->u2Fnx10 * (u64)(u32)strExpoVal->u2Fnx10,&nRemainder);
            (handle->strExpoVal).u8TargetTotalEnergy = uVar18;
            uVar3 = USEC2TVXBASE(uVar12);
            strCurExpo->i4TVxBASE = uVar3;
            uVar6 = GAIN2SVXBASE(uVar13);
            strCurExpo->i4SSVxBASE = uVar6;
            uVar7 = GAIN2SVXBASE(uVar15 * uVar13 >> 10);
            strCurExpo->i4DSVxBASE = uVar7 - uVar6;
            strCurExpo->i4BVxBASE = (strCurExpo->i4AVxBASE + uVar3) - uVar7;
        }
        if ((int)((u32)handle->u2DbgLevel << 0x1e) < 0)
        {
            CamOsPrintf("[%s]----Old %u/%u/%u, New:%u/%u/%u -- ISP min/max:%hu/%u\n",__FUNCTION__, uVar16,uVar10,uVar11,uVar12,uVar13,uVar15,uVar4,uVar5);
        }
    }
    return 0;
}

int AE_ConvertNextExpoToExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *strExpoVal)
{
    u16 uVar1;
    u16 uVar2;
    u32 a7;
    u32 a8;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    bool bVar6;
    u64 uVar7;
    u64 local_40;
    u32 uStack_3c;

    local_40 = 0;
    uStack_3c = 0;
    a7 = TV2USEC(strCurExpo.i4TVxBASE);
    uVar2 = AVXBASE2FNX10(strCurExpo.i4AVxBASE);
    a8 = SV2GAIN(strCurExpo.i4SSVxBASE);
    uVar3 = SV2GAIN(strCurExpo.i4SSVxBASE + strCurExpo.i4DSVxBASE);
    uVar4 = a8;
    if (a8 < 0x401)
    {
        uVar4 = 0x400;
    }
    uVar7 = CamOsMathDivU64((u64)(uVar3 << 10),(u64)uVar4,&local_40);
    iVar5 = (int)(uVar7 >> 0x20);
    bVar6 = iVar5 == 0;
    if (iVar5 == 0)
    {
        bVar6 = (u32)uVar7 < 0x401;
    }
    if (bVar6)
    {
        uVar4 = 0x400;
    }
    else
    {
        uVar7 = CamOsMathDivU64((u64)(uVar3 << 10),(u64)uVar4,&local_40);
        uVar4 = (u32)uVar7;
    }
    uVar3 = strExpoVal->u4SensorGain;
    strExpoVal->u4SensorGain = a8;
    strExpoVal->u4PrevSensorGain = uVar3;
    uVar3 = strExpoVal->u4ISPGain;
    strExpoVal->u4ISPGain = uVar4;
    strExpoVal->u4PrevISPGain = uVar3;
    strExpoVal->u4PrevSensorUSec = strExpoVal->u4SensorUSec;
    uVar1 = strExpoVal->u2Fnx10;
    strExpoVal->u2Fnx10 = uVar2;
    strExpoVal->u2PrevFnx10 = uVar1;
    strExpoVal->u4SensorUSec = a7;
    if ((int)((u32)handle->u2DbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[%s]----APEX AV/TV/SSV/DSV: %lu/%lu/%lu/%lu, FNx10/Shutter/AGain/DGain:%lu/%lu/%lu/%lu\n" ,__FUNCTION__,strCurExpo.i4AVxBASE,strCurExpo.i4TVxBASE, strCurExpo.i4SSVxBASE,strCurExpo.i4DSVxBASE,(u32)uVar2,a7,a8,uVar4);
    }
    return 0;
}

static int pAE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *strExpoVal)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    bool bVar11;
    u64 uVar12;
    u64 local_40;
    u32 uStack_3c;

    uVar9 = strExpoVal->u4HWSensorShutterStepNS;
    uVar10 = strExpoVal->u4SensorUSec;
    local_40 = 0;
    uStack_3c = 0;
    if (uVar9 == 0)
    {
        uVar9 = 1;
    }
    uVar7 = strExpoVal->u4SensorGain;
    uVar1 = ((u32)(uVar10 * 1000) / (u32)(uVar9));
    uVar8 = uVar7 * strExpoVal->u4ISPGain >> 10;
    uVar1 = uVar9 * uVar1 + 999;
    if (uVar1 < 1000)
    {
        uVar1 = 1;
    }
    else
    {
        uVar1 = uVar1 / 1000;
    }
    uVar2 = ((u32)(uVar1 * 1000) / (u32)(uVar9));
    if (uVar2 == 0)
    {
        uVar2 = 1;
    }
    uVar12 = CamOsMathDivU64((u64)uVar10 * 0xfa000,(u64)(uVar9 * uVar2),&local_40);
    strExpoVal->u4PrevTotalGain = strExpoVal->u4TotalGain;
    strExpoVal->u4ShutterStepGain = (u32)uVar12;
    uVar2 = uVar8 * (u32)uVar12 + 0x200 >> 10;
    strExpoVal->u4TotalGain = uVar2;
    if ((handle->eShutterCompGain == COMP_BY_SENSOR_GAIN) && (handle->AeInputParameter->HDRMode != 2))
    {
        if (uVar7 < 0x401)
        {
            uVar7 = 0x400;
        }
        uVar12 = CamOsMathDivU64((u64)(uVar8 << 10),(u64)uVar7,&local_40);
        iVar4 = (int)(uVar12 >> 0x20);
        bVar11 = iVar4 == 0;
        if (iVar4 == 0)
        {
            bVar11 = (u32)uVar12 < 0x401;
        }
        if (bVar11)
        {
            uVar3 = 0x400;
        }
        else
        {
            uVar12 = CamOsMathDivU64((u64)(uVar8 << 10),(u64)uVar7,&local_40);
            uVar3 = (u32)uVar12;
        }
        uVar7 = uVar3;
        if (uVar3 < 0x400)
        {
            uVar7 = 0x400;
        }
        uVar7 = ((u32)(uVar2 * 0x400 + (uVar3 >> 1)) / (u32)(uVar7));
    }
    else
    {
        uVar3 = uVar7;
        if (uVar7 < 0x400)
        {
            uVar3 = 0x400;
        }
        uVar3 = ((u32)(uVar2 * 0x400 + (uVar7 >> 1)) / (u32)(uVar3));
    }
    if ((handle->bEnableRGBIRAE != MS_FALSE) && (handle->eExpMode != AE_MODE_M))
    {
        uVar3 = AE_CalNewDGainWithIR(handle,uVar3);
    }
    uVar5 = (u32)strExpoVal->u2MinSensorGain;
    if (((handle->bAutoFlickerFrequencyDetection != MS_FALSE) || (strExpoVal->u4MaxSensorGain < uVar7) ) || (uVar6 = uVar7, uVar7 < uVar5))
    {
        uVar6 = uVar5;
        if ((uVar5 <= uVar7) && (uVar6 = strExpoVal->u4MaxSensorGain, uVar7 <= strExpoVal->u4MaxSensorGain))
        {
            uVar6 = uVar7;
        }
        uVar7 = uVar6;
        if (uVar6 < 0x400)
        {
            uVar7 = 0x400;
        }
        uVar3 = ((u32)(uVar2 * 0x400 + (uVar6 >> 1)) / (u32)(uVar7));
    }
    if ((strExpoVal->u4HWISPMaxGain < uVar3) || (uVar3 < 0x400))
    {
        if ((int)((u32)handle->u2DbgLevel << 0x1f) < 0)
        {
            CamOsPrintf("[%s] %d - DGain(>16x or <1x):%u, again:%u, StepNS:%u, u4TmpUSec:%u, usec:%u, u4TempTotalGain:%u, totalgain:%u, StepGain:%u\n" ,__FUNCTION__,0x11c3,uVar3,uVar6,uVar9,uVar10,uVar1,uVar8,uVar2, strExpoVal->u4ShutterStepGain);
        }
        uVar9 = uVar6;
        if (uVar6 < 0x400)
        {
            uVar9 = 0x400;
        }
        uVar3 = ((u32)(uVar8 * 0x400 + (uVar6 >> 1)) / (u32)(uVar9));
        if (uVar3 < 0x400)
        {
            uVar3 = 0x400;
        }
        if (strExpoVal->u4HWISPMaxGain <= uVar3)
        {
            uVar3 = strExpoVal->u4HWISPMaxGain;
        }
        uVar1 = uVar10;
        if ((handle->bEnableRGBIRAE != MS_FALSE) && (handle->eExpMode != AE_MODE_M))
        {
            uVar3 = AE_CalNewDGainWithIR(handle,uVar3);
        }
    }
    strExpoVal->u4SensorGain = uVar6;
    strExpoVal->u4ISPGain = uVar3;
    strExpoVal->u4SensorUSec = uVar1;
    strExpoVal->u4TotalGain = uVar6 * uVar3 >> 10;
    if (handle->bEnableRGBIRAE != MS_FALSE)
    {
        handle->u2IRFeedBakckRatioPre = handle->u2IRFeedBakckRatio;
    }
    if ((int)((u32)handle->u2DbgLevel << 0x1f) < 0)
    {
        CamOsPrintf("[%s] %d : sensor gain = %06d, ISP Gain = %06d, Sensor Shutter = %06d\n", __FUNCTION__,0x11d7,uVar6,uVar3,uVar1);
    }
    return 0;
}

int AE_CalNewDGainWithIR(cam_ae_handle_t *handle, unsigned int dgain)
{
    u32 b;
    u32 uVar1;

    b = ((u32)(dgain * 10000) / (u32)((u32)handle->u2IRFeedBakckRatio));
    uVar1 = (handle->strExpoVal).u4HWISPMaxGain;
    if ((uVar1 < b) || (uVar1 = (u32)(handle->strExpoVal).u2MinISPGain, b < uVar1))
    {
        b = uVar1;
        uVar1 = ((u32)(dgain * 10000) / (u32)(b));
        handle->u2IRFeedBakckRatio = (u16)uVar1;
    }
    return b;
}

static unsigned char pAE_GetExpTblMaxIdx(cam_ae_handle_t *handle)
{
    if ((handle->eScene == AE_SCENE_FIREWORKS) || (handle->eScene == AE_SCENE_NIGHT))
        return handle->strCurExpoTbl.u2NumPoints;

    return handle->strCurExpoTbl.u2NumPoints - handle->u4NightSceneExtNum;
}

static unsigned char pAE_GetExpTblMaxIdxShort(cam_ae_handle_t *handle)
{
    if ((handle->eScene == AE_SCENE_FIREWORKS) || (handle->eScene == AE_SCENE_NIGHT))
        return handle->strCurExpoTblShort.u2NumPoints;

    return handle->strCurExpoTblShort.u2NumPoints - handle->u4NightSceneExtNum;
}

static MS_CAM_BOOL pAE_isConverged(cam_ae_handle_t *handle)
{
    bool bVar2;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    MS_CAM_BOOL MVar7;

    uVar4 = handle->u4EVTargetx10;
    iVar6 = (handle->i4CurBV >= 0x24000) ? 0x1e : 0;
    if (handle->bStable == 1)
    {
        uVar5 = uVar4 + handle->u2ConvOutStableThd + iVar6;
        if (0x9f5 < uVar5)
            uVar5 = 0x9f6;
        if (handle->u4CurYx10 <= uVar5)
        {
            uVar4 = ((uVar4 & 0xffff) - (u32)handle->u2ConvOutStableThd) - iVar6;
            if ((int)uVar4 < 1)
                uVar4 = 1;
            if (uVar4 <= handle->u4CurYx10)
            {
                MVar7 = MS_TRUE;
                goto LAB_00086362;
            }
        }
        if ((handle->strStabilizer).strParam.bEnable == MS_TRUE)
        {
            MVar7 = (MS_CAM_BOOL)((handle->strStabilizer).strInfo.eMDState == eMD_LOCAL_MOTION);
            goto LAB_00086362;
        }
    }
    else
    {
        uVar5 = uVar4 + handle->u2ConvIntoStableThd + iVar6;
        if (0x9f5 < uVar5)
            uVar5 = 0x9f6;
        if (handle->u4CurYx10 <= uVar5)
        {
            uVar4 = ((uVar4 & 0xffff) - (u32)handle->u2ConvIntoStableThd) - iVar6;
            if ((int)uVar4 < 1)
                uVar4 = 1;
            MVar7 = (MS_CAM_BOOL)(uVar4 <= handle->u4CurYx10);
            goto LAB_00086362;
        }
    }
    MVar7 = MS_FALSE;
LAB_00086362:
    if (handle->bEnableRGBIRAE == MS_FALSE)
        return MVar7;
    iVar6 = (handle->bStable == 1) ? 100 : 0x32;
    if ((u32)handle->u2IRMaxLimit + iVar6 < (u32)handle->u2BTofCurY1x10)
    {
        bVar2 = false;
    }
    else if ((int)(u32)handle->u2BTofCurY1x10 >= (int)((u32)handle->u2IRMaxLimit - iVar6))
    {
        bVar2 = true;
    }
    else
        bVar2 = (handle->u2IRFeedBakckRatio < 0x251c) ? false : true;
    if (handle->u2IRFeedBakckRatioPre == handle->u2IRFeedBakckRatio && handle->u2IRFeedBakckRatioMinLimit == handle->u2IRFeedBakckRatio || bVar2)
        return MVar7;
    return MS_FALSE;
}

static MS_CAM_BOOL pAE_isReachBoundary(cam_ae_handle_t *handle)
{
    u8 bVar1;
    int iVar3;
    int iVar4;

    bVar1 = (*handle->pAE_GetExpTblMaxIdx)(handle);
    if ((handle->strPreExpo).i4AVxBASE != (handle->strCurExpo).i4AVxBASE || (handle->strPreExpo).i4TVxBASE != (handle->strCurExpo).i4TVxBASE || (handle->strPreExpo).i4DSVxBASE + (handle->strPreExpo).i4SSVxBASE != (handle->strCurExpo).i4DSVxBASE + (handle->strCurExpo).i4SSVxBASE)
        return MS_FALSE;
    iVar4 = (handle->strCurExpo).i4BVxBASE;
    iVar3 = iVar4 - (handle->strCurExpoTbl).Points[bVar1 - 1].i4BVxBASE;
    if (iVar3 < 0)
        iVar3 = -iVar3;
    if (iVar3 < 0x11)
        return MS_TRUE;
    iVar4 = iVar4 - (handle->strCurExpoTbl).MaxBV.i4BVxBASE;
    if (iVar4 < 0)
        iVar4 = -iVar4;
    if (iVar4 >= 0x11)
        return MS_FALSE;
    return MS_TRUE;
}

static MS_CAM_BOOL pAE_isStable(cam_ae_handle_t *handle)
{
    MS_CAM_BOOL MVar1;

    MVar1 = pAE_isReachBoundary(handle);
    handle->bReachBoundary = (MS_U8)MVar1;
    MVar1 = (*handle->pAE_isConverged)(handle);
    if (MVar1 == MS_FALSE)
    {
        MVar1 = MS_FALSE;
        if (handle->bReachBoundary != 0)
        {
            MVar1 = MS_TRUE;
        }
    }
    else
    {
        MVar1 = MS_TRUE;
    }
    return MVar1;
}

static int pAE_CheckLinearity(cam_ae_handle_t *handle, AE_APEX_EXPO strPreExpo, AE_APEX_EXPO strCurExpo, unsigned int u4PreYx10, unsigned int u4CurYx10)
{
    int iVar1;
    int iVar2;
    int iVar3;
    u32 uVar4;

    iVar1 = ((strPreExpo.i4AVxBASE + strPreExpo.i4TVxBASE) - strPreExpo.i4SSVxBASE) - strPreExpo.i4DSVxBASE;
    iVar2 = ((strCurExpo.i4DSVxBASE + strCurExpo.i4SSVxBASE) - (strCurExpo.i4TVxBASE + strCurExpo.i4AVxBASE)) + iVar1;
    uVar4 = (Log2LumxBASE[u4CurYx10] - Log2LumxBASE[u4PreYx10]) - iVar2;
    iVar3 = (uVar4 ^ (int)uVar4 >> 0x1f) - ((int)uVar4 >> 0x1f);
    if (uVar4 != 0 && (handle->u2DbgLevel & 2) != 0)
    {
        CamOsPrintf("[%s] %u, Non-linear (PreBV/CurBV):%d,%d, (u4PreY/u4PredY/u4CurY)/(SmoothEV/i4DeltaEV/i4YDeltaEV): (%u,%u,%u), (%d,%d,%d)\n", __FUNCTION__, iVar3, iVar1, (strCurExpo.i4TVxBASE + strCurExpo.i4AVxBASE) - (strCurExpo.i4DSVxBASE + strCurExpo.i4SSVxBASE), u4PreYx10, handle->u4PredYx10, u4CurYx10, handle->i4DeltaEV, iVar2, Log2LumxBASE[u4CurYx10] - Log2LumxBASE[u4PreYx10]) ;
        return iVar3;
    }
    return iVar3;
}

static MS_CAM_BOOL pAE_CheckTimeBuffer(cam_ae_handle_t *handle)
{
    MS_U32 u4DiffThd, u4CountThd;

    if (handle->u4CurYx10 >= handle->strAETimeBuffer.u4StableY)
    {
        u4DiffThd = handle->strAETimeBuffer.u4BrightYDiffThd;
        u4CountThd = handle->strAETimeBuffer.u4UnStableBrightCountThd;
    }
    else
    {
        u4DiffThd = handle->strAETimeBuffer.u4DarkYDiffThd;
        u4CountThd = handle->strAETimeBuffer.u4UnStableDarkCountThd;
    }
    if (handle->bForceReCal == MS_TRUE || handle->strAETimeBuffer.bEnable == MS_FALSE || abs(handle->u4CurYx10 - handle->strAETimeBuffer.u4StableY) >= u4DiffThd)
    {
        handle->strAETimeBuffer.u4UnStableCount = CAM_OS_MAX(handle->strAETimeBuffer.u4UnStableDarkCountThd, handle->strAETimeBuffer.u4UnStableBrightCountThd) + 1;
        return MS_TRUE;
    }
    return (handle->strAETimeBuffer.u4UnStableCount > u4CountThd) ? MS_TRUE : MS_FALSE;
}

int pAE_SetNthWin(cam_ae_handle_t *handle, int idx, AE_WIN win)
{
    MS_U16 i2Width, i2Height, i2Left, i2Right, i2Upper, i2Down;
    MS_S32 u4W, u4H;

    win.u4RatioX = (win.u4RatioX < 4) ? 4 : win.u4RatioX;
    win.u4RatioY = (win.u4RatioY < 4) ? 4 : win.u4RatioY;
    i2Width = (handle->AeInputParameter->AvgBlkX * ((win.u4RatioX > 1024) ? 1024 : win.u4RatioX) + 512) >> 10;
    i2Height = (handle->AeInputParameter->AvgBlkY * ((win.u4RatioY > 1024) ? 1024 : win.u4RatioY) + 512) >> 10;
    i2Width = (i2Width > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : ((i2Width < win.u2NumX) ? win.u2NumX : i2Width);
    i2Height = (i2Height > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : ((i2Height < win.u2NumY) ? win.u2NumY : i2Height);
    i2Left = ((win.i4CenterOffsetX + ((handle->AeInputParameter->AvgBlkX - i2Width) >> 1)) > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : (win.i4CenterOffsetX + ((handle->AeInputParameter->AvgBlkX - i2Width) >> 1));
    i2Right = ((i2Left + i2Width) > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : (i2Left + i2Width);
    i2Upper = ((win.i4CenterOffsetY * (MS_S16)handle->AeInputParameter->AvgBlkY / 90 + (MS_S16)((handle->AeInputParameter->AvgBlkY - i2Height) >> 1)) > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : (((win.i4CenterOffsetY * (MS_S16)handle->AeInputParameter->AvgBlkY / 90 + (MS_S16)((handle->AeInputParameter->AvgBlkY - i2Height) >> 1)) < 0) ? 0 : (win.i4CenterOffsetY * (MS_S16)handle->AeInputParameter->AvgBlkY / 90 + (MS_S16)((handle->AeInputParameter->AvgBlkY - i2Height) >> 1)));
    i2Down = ((i2Upper + i2Height) > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : (i2Upper + i2Height);
    handle->strAEStat.strWins[idx].StartX = i2Left;
    handle->strAEStat.strWins[idx].StartY = i2Upper;
    handle->strAEStat.strWins[idx].EndX = i2Right;
    handle->strAEStat.strWins[idx].EndY = i2Down;
    handle->strAEStat.strWins[idx].NumX = (win.u2NumX > 32) ? 32 : ((win.u2NumX < 1) ? 1 : win.u2NumX);
    handle->strAEStat.strWins[idx].NumY = (win.u2NumY > 32) ? 32 : ((win.u2NumY < 1) ? 1 : win.u2NumY);
    for (u4W = 0; u4W < handle->strAEStat.strWins[idx].NumX; u4W++)
        handle->strAEStat.strWins[idx].StepX[u4W] = ((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumY >> 1)) / win.u2NumX) > handle->strAEStat.strWins[idx].EndX) ? handle->strAEStat.strWins[idx].EndX : (((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumY >> 1)) / win.u2NumX) < handle->strAEStat.strWins[idx].StartX) ? handle->strAEStat.strWins[idx].StartX : (handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumY >> 1)) / win.u2NumX));
    handle->strAEStat.strWins[idx].StepX[handle->strAEStat.strWins[idx].NumX] = handle->strAEStat.strWins[idx].EndX;
    for (u4H = 0; u4H < handle->strAEStat.strWins[idx].NumY; u4H++)
        handle->strAEStat.strWins[idx].StepY[u4H] = ((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY) > handle->strAEStat.strWins[idx].EndY) ? handle->strAEStat.strWins[idx].EndY : (((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY) < handle->strAEStat.strWins[idx].StartY) ? handle->strAEStat.strWins[idx].StartY : (handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY));
    handle->strAEStat.strWins[idx].StepY[handle->strAEStat.strWins[idx].NumY] = handle->strAEStat.strWins[idx].EndY;
    return 0;
}

int pAE_SetEVComp(cam_ae_handle_t *handle, int i4EV, unsigned int u4Grad)
{
    (handle->user_setting).i4EVComp = i4EV;
    if (u4Grad < 0x15)
    {
        if (u4Grad == 0)
        {
            u4Grad = 1;
        }
    }
    else
    {
        u4Grad = 0x14;
    }
    (handle->user_setting).u4EVCompGrad = u4Grad;
    handle->user_setting_changed = MS_TRUE;
    return 0;
}

int pAE_GetEVComp(cam_ae_handle_t *handle, int *i4EV, unsigned int *u4Grad)
{
    *i4EV = (handle->user_setting).i4EVComp;
    *u4Grad = (handle->user_setting).u4EVCompGrad;
    return 0;
}

int pAE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode)
{
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] mode:%d\n",__FUNCTION__,mode);
    }
    (handle->user_setting).eExpMode = mode;
    handle->user_setting_changed = MS_TRUE;
    handle->bForceReCal = MS_TRUE;
    return 0;
}

int pAE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode)
{
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] mode:%d\n",__FUNCTION__,handle->eExpMode);
    }
    *mode = (handle->user_setting).eExpMode;
    return 0;
}

inline int pAE_SetManualExpo(cam_ae_handle_t *handle, short unsigned int u2FNx10, unsigned int u4SensorGain, unsigned int u4ISPGain, unsigned int u4US)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;

    uVar1 = (u32)(handle->strExpoVal).u2HWSensorMinGain;
    uVar2 = (u32)(handle->strExpoVal).u2HWSensorMinUS;
    uVar3 = (handle->strExpoVal).u4HWSensorMaxUS;
    if ((((u4SensorGain < uVar1) || ((handle->strExpoVal).u4HWSensorMaxGain < u4SensorGain)) || (u4US < uVar2)) || (uVar3 < u4US))
    {
        CamOsPrintf("[%s] Gain/Shutter Min-Max: %hu/%u, %hu/%u, FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__,uVar1,(handle->strExpoVal).u4HWSensorMaxGain,uVar2,uVar3, (u32)u2FNx10,u4SensorGain,u4ISPGain,u4US);
    }
    else
    {
        (handle->user_setting).strPlainExpo.u2FNx10 = u2FNx10;
        (handle->user_setting).strPlainExpo.u4ISPGain = u4ISPGain;
        (handle->user_setting).strPlainExpo.u4SensorGain = u4SensorGain;
        (handle->user_setting).strPlainExpo.u4USec = u4US;
        (handle->user_setting).strApexExpo.i4AVxBASE = (Log2LumxBASE[u2FNx10] + -0xd49a) * 2;
        uVar1 = USEC2TVXBASE(u4US);
        (handle->user_setting).strApexExpo.i4TVxBASE = uVar1;
        uVar1 = GAIN2SVXBASE(u4SensorGain);
        (handle->user_setting).strApexExpo.i4SSVxBASE = uVar1;
        uVar2 = GAIN2SVXBASE(u4ISPGain * u4SensorGain + 0x200 >> 10);
        (handle->user_setting).strApexExpo.i4DSVxBASE = uVar2 - uVar1;
        handle->user_setting_changed = MS_TRUE;
    }
    return 0;
}

int pAE_GetManualExpo(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US)
{
    *u2FNx10 = (handle->user_setting).strPlainExpo.u2FNx10;
    *u4ISPGain = (handle->user_setting).strPlainExpo.u4ISPGain;
    *u4SensorGain = (handle->user_setting).strPlainExpo.u4SensorGain;
    *u4US = (handle->user_setting).strPlainExpo.u4USec;
    return 0;
}

inline int pAE_SetManualExpoShort(cam_ae_handle_t *handle, short unsigned int u2FNx10, unsigned int u4SensorGain, unsigned int u4ISPGain, unsigned int u4US)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;

    uVar1 = (u32)(handle->strExpoValShort).u2HWSensorMinGain;
    uVar2 = (u32)(handle->strExpoValShort).u2HWSensorMinUS;
    uVar3 = (handle->strExpoValShort).u4HWSensorMaxUS;
    if ((((u4SensorGain < uVar1) || ((handle->strExpoValShort).u4HWSensorMaxGain < u4SensorGain)) || (u4US < uVar2)) || (uVar3 < u4US))
    {
        CamOsPrintf("[%s] Short exposure Gain/Shutter Min-Max: %hu/%u, %hu/%u, SG:%u, US:%u\n", __FUNCTION__,uVar1,(handle->strExpoValShort).u4HWSensorMaxGain,uVar2, uVar3,u4SensorGain,u4US);
    }
    else
    {
        (handle->user_setting).strPlainExpoShort.u2FNx10 = u2FNx10;
        (handle->user_setting).strPlainExpoShort.u4ISPGain = u4ISPGain;
        (handle->user_setting).strPlainExpoShort.u4SensorGain = u4SensorGain;
        (handle->user_setting).strPlainExpoShort.u4USec = u4US;
        (handle->user_setting).strApexExpoShort.i4AVxBASE = (Log2LumxBASE[u2FNx10] + -0xd49a) * 2;
        uVar1 = USEC2TVXBASE(u4US);
        (handle->user_setting).strApexExpoShort.i4TVxBASE = uVar1;
        uVar1 = GAIN2SVXBASE(u4SensorGain);
        (handle->user_setting).strApexExpoShort.i4SSVxBASE = uVar1;
        uVar2 = GAIN2SVXBASE(u4ISPGain * u4SensorGain + 0x200 >> 10);
        (handle->user_setting).strApexExpoShort.i4DSVxBASE = uVar2 - uVar1;
        handle->user_setting_changed = MS_TRUE;
    }
    return 0;
}

int pAE_GetManualExpoShort(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US)
{
    *u2FNx10 = (handle->user_setting).strPlainExpoShort.u2FNx10;
    *u4ISPGain = (handle->user_setting).strPlainExpoShort.u4ISPGain;
    *u4SensorGain = (handle->user_setting).strPlainExpoShort.u4SensorGain;
    *u4US = (handle->user_setting).strPlainExpoShort.u4USec;
    return 0;
}

int pAE_Pause(cam_ae_handle_t *handle)
{
    handle->state = AE_SM_PAUSE;

    return 0;
}

int pAE_Resume(cam_ae_handle_t *handle)
{
    if (handle->state == AE_SM_STOP)
        handle->state = AE_SM_START;
    else if (handle->state == AE_SM_PAUSE)
        handle->state = AE_SM_RESUME;

    return 0;
}

int pAE_GetSMState(cam_ae_handle_t *handle)
{
    return handle->state;
}

inline int pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    u32 uVar1;

    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return 0xffffffff;
    }
    memcpy(&handle->strTargetLut,target,0x84);
    uVar1 = handle->u2DbgLevel & 0x20;
    if (handle->u2DbgLevel & 0x20)
    {
        uVar1 = (u32)(handle->strTargetLut).u2NumOfPoints;
        CamOsPrintf("[%s] Num:%d, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, uVar1, (handle->strTargetLut).i4Y[0], (handle->strTargetLut).i4Y[uVar1 - 1]);
        return 0;
    }
    return uVar1;
}

inline int pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(target, &handle->strTargetLut, sizeof(INTP_LUT));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Num:%d, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
                    handle->strTargetLut.i4Y[0], handle->strTargetLut.i4Y[handle->strTargetLut.u2NumOfPoints - 1]);

    return 0;
}

int pAE_SetConvergeThd(cam_ae_handle_t *handle, unsigned int Inthd, unsigned int Outthd)
{
    if (Inthd < 0x100)
    {
        if (Inthd == 0)
        {
            Inthd = 1;
        }
    }
    else
    {
        Inthd = 0xff;
    }
    if (Outthd < 0x100)
    {
        if (Outthd == 0)
        {
            Outthd = 1;
        }
    }
    else
    {
        Outthd = 0xff;
    }
    (handle->user_setting).u2ConvIntoStableThd = (u16)Inthd;
    (handle->user_setting).u2ConvOutStableThd = (u16)Outthd;
    handle->user_setting_changed = MS_TRUE;
    if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
    {
        CamOsPrintf("[%s] ae conv In/Out thd: %u,%u\n",__FUNCTION__,Inthd,Outthd);
    }
    return 0;
}

int pAE_GetConvergeThd(cam_ae_handle_t *handle, unsigned int *Inthd, unsigned int *Outthd)
{
    *Inthd = handle->u2ConvIntoStableThd;
    *Outthd = handle->u2ConvOutStableThd;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] In/Out: %u/%u\n", __FUNCTION__, *Inthd, *Outthd);

    return 0;
}

int pAE_SetConvergeSpeed(cam_ae_handle_t *handle, unsigned int *speed_X, unsigned int *speed_Y)
{
    char *pcVar1;
    INTP_LUT strConvRatio;

    memset(&strConvRatio,0,0x84);
    strConvRatio.i4Y[0] = *speed_Y;
    strConvRatio.i4Y[1] = speed_Y[1];
    strConvRatio.i4Y[2] = speed_Y[2];
    strConvRatio.i4Y[3] = speed_Y[3];
    strConvRatio.i4X[0] = *speed_X;
    strConvRatio.i4X[1] = speed_X[1];
    strConvRatio.i4X[2] = speed_X[2];
    strConvRatio.i4X[3] = speed_X[3];
    if (strConvRatio.i4Y[0] != 0 && strConvRatio.i4Y[3] != 0 && strConvRatio.i4X[3] != 0)
    {
        if (((strConvRatio.i4Y[0] < 0x401) && (strConvRatio.i4Y[1] < 0x401)) && ((strConvRatio.i4Y[2] < 0x401 && (strConvRatio.i4Y[3] < 0x401))))
        {
            strConvRatio.u2NumOfPoints = 4;
            memcpy(&(handle->user_setting).strConvRatio,&strConvRatio,0x84);
            handle->user_setting_changed = MS_TRUE;
            if (handle->u2DbgLevel & 0x20)
            {
                CamOsPrintf("[%s] X:%u/%u/%u/%u, Y:%u/%u/%u/%u\n", __FUNCTION__, *speed_X, speed_X[1], speed_X[2], speed_X[3], *speed_Y, speed_Y[1], speed_Y[2], speed_Y[3]);
                return 0;
            }
            return handle->u2DbgLevel & 0x20;
        }
        pcVar1 = "[%s] Ratio should <= 1024!!\n";
    }
    else
        pcVar1 = "[%s] Ratio should no be zero!!\n";
    CamOsPrintf(pcVar1,__FUNCTION__);
    return -1;
}

inline int pAE_GetConvergeSpeed(cam_ae_handle_t *handle, unsigned int *speed_X, unsigned int *speed_Y)
{
    MS_S32 *pMVar1;
    MS_S32 *pMVar2;

    pMVar2 = (handle->user_setting).strConvRatio.i4X;
    do
    {
        pMVar1 = pMVar2 + 1;
        *speed_X = *pMVar2;
        speed_X = speed_X + 1;
        pMVar2 = pMVar1;
    } while (pMVar1 != (handle->user_setting).strConvRatio.i4X + 4);
    pMVar2 = (handle->user_setting).strConvRatio.i4Y;
    do
    {
        pMVar1 = pMVar2 + 1;
        *speed_Y = *pMVar2;
        speed_Y = speed_Y + 1;
        pMVar2 = pMVar1;
    } while (pMVar1 != (handle->user_setting).strConvRatio.i4Y + 4);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] \n", __FUNCTION__);
    return 0;
}

inline int pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, short unsigned int u2MinShutterUS, unsigned int u4MaxShutterUS)
{
    u16 uVar1;

    (handle->strExpoVal).u4MaxShutter = u4MaxShutterUS;
    handle->bForceReCal = MS_TRUE;
    uVar1 = handle->u2DbgLevel;
    (handle->strExpoVal).u2MinShutter = u2MinShutterUS;
    if ((int)((u32)uVar1 << 0x1a) < 0)
    {
        CamOsPrintf("[%s] Min/Max:%hu,%u\n",__FUNCTION__,u2MinShutterUS,u4MaxShutterUS);
    }
    return 0;
}

int pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, short unsigned int *u2MinShutterUS, unsigned int *u4MaxShutterUS)
{
    u32 a3;

    *u2MinShutterUS = (handle->strExpoVal).u2MinShutter;
    a3 = (handle->strExpoVal).u4MaxShutter;
    *u4MaxShutterUS = a3;
    if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
    {
        CamOsPrintf("[%s] Min/Max:%hu,%u\n",__FUNCTION__,(u32)*u2MinShutterUS,a3);
    }
    return 0;
}

int pAE_SetMinMaxAperture(cam_ae_handle_t *handle, short unsigned int u2MinAperture, short unsigned int u2MaxAperture)
{
    MS_U32 u4NumPoints;

    if (u2MinAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 10, u2MinAperture);
        u2MinAperture = 10;
    }
    else if (u2MinAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 220, u2MinAperture);
        u2MinAperture = 220;
    }

    if (u2MaxAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 10, u2MaxAperture);
        u2MaxAperture = 10;
    }
    else if (u2MaxAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 220, u2MaxAperture);
        u2MaxAperture = 220;
    }

    u4NumPoints = pAE_GetExpTblMaxIdx(handle);
    u2MinAperture = (u2MinAperture > AVXBASE2FNX10(handle->strCurExpoTbl.Points[0].i4AVxBASE)) ? AVXBASE2FNX10(handle->strCurExpoTbl.Points[0].i4AVxBASE) :
                    ((u2MinAperture < AVXBASE2FNX10(handle->strCurExpoTbl.Points[u4NumPoints - 1].i4AVxBASE)) ? AVXBASE2FNX10(handle->strCurExpoTbl.Points[u4NumPoints - 1].i4AVxBASE) : u2MinAperture);
    u2MaxAperture = (u2MaxAperture > AVXBASE2FNX10(handle->strCurExpoTbl.Points[0].i4AVxBASE)) ? AVXBASE2FNX10(handle->strCurExpoTbl.Points[0].i4AVxBASE) :
                    ((u2MaxAperture < AVXBASE2FNX10(handle->strCurExpoTbl.Points[u4NumPoints - 1].i4AVxBASE)) ? AVXBASE2FNX10(handle->strCurExpoTbl.Points[u4NumPoints - 1].i4AVxBASE) : u2MaxAperture);

    handle->strExpoVal.u2HWMinAperture = u2MinAperture;
    handle->strExpoVal.u2HWMaxAperture = u2MaxAperture;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Aperture Min/Max : %u / %u\n", __FUNCTION__, u2MinAperture, u2MaxAperture);

    return 0;
}

int pAE_GetMinMaxAperture(cam_ae_handle_t *handle, short unsigned int *u2MinAperture, short unsigned int *u2MaxAperture)
{
    *u2MinAperture = handle->strExpoVal.u2HWMinAperture;
    *u2MaxAperture = handle->strExpoVal.u2HWMaxAperture;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Aperture Min/Max : %u / %u\n", __FUNCTION__, *u2MinAperture, *u2MaxAperture);

    return 0;
}

int pAE_SetMaxGains(cam_ae_handle_t *handle, unsigned int u4MaxISPGain, unsigned int u4MaxSensorGain)
{
    if (u4MaxISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n", __FUNCTION__, 1024, u4MaxISPGain);
        u4MaxISPGain = 1024;
    }

    if (u4MaxSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n", __FUNCTION__, 1024, u4MaxSensorGain);
        u4MaxSensorGain = 1024;
    }

    if (u4MaxISPGain > handle->strExpoVal.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MaxISPGain > HW : %06d\n", __FUNCTION__, handle->strExpoVal.u4HWISPMaxGain);
        u4MaxISPGain = handle->strExpoVal.u4HWISPMaxGain;
    }

    if (u4MaxSensorGain > handle->strExpoVal.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MaxSensorGain > HW : %06d\n", __FUNCTION__, handle->strExpoVal.u4HWSensorMaxGain);
        u4MaxSensorGain = handle->strExpoVal.u4HWSensorMaxGain;
    }

    handle->strExpoVal.u4MaxISPGain = u4MaxISPGain;
    handle->strExpoVal.u4MaxSensorGain = u4MaxSensorGain;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, u4MaxISPGain, u4MaxSensorGain);

    return 0;
}

int pAE_GetMaxGains(cam_ae_handle_t *handle, unsigned int *u4MaxISPGain, unsigned int *u4MaxSensorGain)
{
    *u4MaxISPGain = handle->strExpoVal.u4MaxISPGain;
    *u4MaxSensorGain = handle->strExpoVal.u4MaxSensorGain;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, *u4MaxISPGain, *u4MaxSensorGain);

    return 0;
}

int pAE_SetMinGains(cam_ae_handle_t *handle, short unsigned int u2MinISPGain, short unsigned int u2MinSensorGain)
{
    u16 uVar1;
    u32 uVar2;
    u32 a3;
    u32 a2;

    a3 = (u32)u2MinSensorGain;
    a2 = (u32)u2MinISPGain;
    if (a2 < 0x400)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n",__FUNCTION__,0x400,a2);
        a2 = 0x400;
    }
    if (a3 < 0x400)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n",__FUNCTION__,0x400,a3);
        a3 = 0x400;
    }
    uVar2 = (handle->strExpoVal).u4HWISPMaxGain;
    if (uVar2 < a2)
    {
        CamOsPrintf("[%s] u4MinISPGain > HW : %06d\n",__FUNCTION__,uVar2);
        a2 = (u32)(u16)(handle->strExpoVal).u4HWISPMaxGain;
    }
    uVar2 = (handle->strExpoVal).u4HWSensorMaxGain;
    if (uVar2 < a3)
    {
        CamOsPrintf("[%s] u4MinSensorGain > HW : %06d\n",__FUNCTION__,uVar2);
        a3 = (u32)(u16)(handle->strExpoVal).u4HWSensorMaxGain;
    }
    handle->bForceReCal = MS_TRUE;
    uVar1 = handle->u2DbgLevel;
    (handle->strExpoVal).u2MinISPGain = (u16)a2;
    (handle->strExpoVal).u2MinSensorGain = (u16)a3;
    if ((int)((u32)uVar1 << 0x1a) < 0)
    {
        CamOsPrintf("[%s] Max ISP/Sensor : %hu / %hu\n",__FUNCTION__,a2,a3);
    }
    return 0;
}

int pAE_GetMinGains(cam_ae_handle_t *handle, short unsigned int *u2MinISPGain, short unsigned int *u2MinSensorGain)
{
    u16 uVar1;

    *u2MinISPGain = (handle->strExpoVal).u2MinISPGain;
    uVar1 = (handle->strExpoVal).u2MinSensorGain;
    *u2MinSensorGain = uVar1;
    if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
    {
        CamOsPrintf("[%s] Min ISP/Sensor : %hu / %hu\n",__FUNCTION__,(u32)*u2MinISPGain, (u32)uVar1);
    }
    return 0;
}

int pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
    u16 uVar1;
    u8 *puVar2;
    u32 uVar3;
    u32 uVar4;
    AE_EXPO_TBL *pAVar5;
    int a2;
    u32 a7;
    u8 *a5;
    u32 a6;
    u32 a9;
    u64 a7_00;
    u8 *local_44;
    u32 local_40;
    u32 local_3c;
    u32 local_38;
    u32 *local_34;
    u64 nRemainder;

    *(u32 *)&nRemainder = 0;
    *(u32 *)((char *)&nRemainder + 4) = 0;
    if ((strPlainExpoTbl == NULL) && ((*(volatile u32 *)0x0) != 0))
    {
        CamOsPrintf("[%s] --------------- NULL pointer OR EmptyExpoTbl:%hu !!\n",__FUNCTION__, (u32)(*(volatile u32 *)0x0));
    }
    else
    {
        local_34 = &strPlainExpoTbl->ExpoTbl[0xf].u4SensorGain;
        local_3c = 10;
        local_40 = 0xdc;
        a6 = 0x40000;
        a5 = NULL;
        a7 = 0;
        local_44 = 0xf4240;
        a9 = 0;
        local_38 = 0x40000;
        pAVar5 = strPlainExpoTbl;
        for (a2 = 0; a2 < (int)(u32)strPlainExpoTbl->u2NumPoints; a2 = a2 + 1)
        {
            uVar4 = pAVar5->ExpoTbl[0].u4SensorGain;
            if (uVar4 == 0)
            {
                CamOsPrintf("[%s] --------------- strPlainExpoTbl->ExpoTbl[%d].u4SensorGain = %u(0)!!\n", __FUNCTION__,a2,0);
                return -1;
            }
            uVar4 = ((u32)(pAVar5->ExpoTbl[0].u4TotalGain << 10) / (u32)(uVar4));
            puVar2 = (u8 *)pAVar5->ExpoTbl[0].u4USec;
            if (a5 < puVar2)
            {
                a5 = puVar2;
            }
            if (puVar2 <= local_44)
            {
                local_44 = puVar2;
            }
            uVar3 = (u32)pAVar5->ExpoTbl[0].u2FNumx10;
            if (uVar3 <= local_40)
            {
                local_40 = uVar3;
            }
            if (local_3c < uVar3)
            {
                local_3c = uVar3;
            }
            if (a9 < uVar4)
            {
                a9 = uVar4;
            }
            if (uVar4 <= local_38)
            {
                local_38 = uVar4;
            }
            if ((handle->strExpoVal).u4HWISPMaxGain < a9)
            {
                CamOsPrintf("[%s] u4MaxISPGain > 16x\n",__FUNCTION__);
                a9 = (handle->strExpoVal).u4HWISPMaxGain;
            }
            uVar4 = pAVar5->ExpoTbl[0].u4SensorGain;
            uVar3 = (u32)pAVar5->ExpoTbl[0].u2FNumx10;
            if (a7 < uVar4)
            {
                a7 = uVar4;
            }
            if (uVar4 <= a6)
            {
                a6 = uVar4;
            }
            a7_00 = CamOsMathDivU64((u64)pAVar5->ExpoTbl[0].u4TotalGain * (u64)pAVar5->ExpoTbl[0].u4USec * 0x400, (u64)uVar3 * (u64)uVar3,&nRemainder);
            local_34 = local_34 + 2;
            *(u64 *)local_34 = a7_00;
            if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
            {
                CamOsPrintf("[%s]--idx:%d----F#/US/TGain/AGain/TotalE:%hu/%u/%u/%u/%llu\n", __FUNCTION__,a2,(u32)pAVar5->ExpoTbl[0].u2FNumx10, pAVar5->ExpoTbl[0].u4USec,pAVar5->ExpoTbl[0].u4TotalGain, pAVar5->ExpoTbl[0].u4SensorGain,a7_00);
            }
            pAVar5 = (AE_EXPO_TBL *)&pAVar5->u4MaxUSec;
        }
        strPlainExpoTbl->u2MinSensorGain = (u16)a6;
        strPlainExpoTbl->u2MinISPGain = (u16)local_38;
        strPlainExpoTbl->u2MinUSec = (u16)local_44;
        strPlainExpoTbl->u4MaxISPGain = a9;
        strPlainExpoTbl->u4MaxSensorGain = a7;
        strPlainExpoTbl->u4MaxUSec = (u32)a5;
        uVar4 = (u32)(handle->strExpoVal).u2HWSensorMinGain;
        puVar2 = (u8 *)(u32)(handle->strExpoVal).u2HWSensorMinUS;
        if ((((uVar4 <= a6) && (a7 <= (handle->strExpoVal).u4HWSensorMaxGain)) && (puVar2 <= local_44)) && (a5 <= (u8 *)(handle->strExpoVal).u4HWSensorMaxUS))
        {
            (handle->strExpoVal).u2MinISPGain = (u16)local_38;
            (handle->strExpoVal).u4MaxISPGain = a9;
            (handle->strExpoVal).u2HWMinAperture = (u16)local_3c;
            (handle->strExpoVal).u2MinSensorGain = (u16)a6;
            (handle->strExpoVal).u4MaxSensorGain = a7;
            (handle->strExpoVal).u2HWMaxAperture = (u16)local_40;
            uVar1 = handle->u2DbgLevel;
            (handle->strExpoVal).u2MinShutter = (u16)local_44;
            (handle->strExpoVal).u4MaxShutter = (u32)a5;
            if ((int)((u32)uVar1 << 0x1a) < 0)
            {
                CamOsPrintf("[%s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %hu,%u, Min/Max AGain: %hu,%u, Min/Max DGain: %hu,%u \n" ,__FUNCTION__,local_3c,local_40,(u32)local_44 & 0xffff,(u32)a5, a6 & 0xffff,a7,local_38 & 0xffff,a9);
            }
            memcpy(&handle->strPlainExpoTbl,strPlainExpoTbl,0x198);
            memcpy(&(handle->user_setting).strPlainExpoTbl,strPlainExpoTbl,0x198);
            AE_ConversionExpoTbl(&handle->strCurExpoTbl,strPlainExpoTbl);
            handle->bForceReCal = MS_TRUE;
            return 0;
        }
        CamOsPrintf("[%s]-------------HW:%hu/%u/%hu/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n" ,__FUNCTION__,uVar4,(handle->strExpoVal).u4HWSensorMaxGain,(u32)puVar2, (handle->strExpoVal).u4HWSensorMaxUS,a6,a7,(u32)local_44,(u32)a5);
    }
    return -1;
}

int pAE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
    u16 uVar1;
    u8 *puVar2;
    u32 uVar3;
    u32 uVar4;
    AE_EXPO_TBL *pAVar5;
    int a2;
    u32 a7;
    u8 *a5;
    u32 a6;
    u32 a9;
    u64 uVar6;
    u8 *local_44;
    u32 local_40;
    u32 local_3c;
    u32 local_38;
    u32 *local_34;
    u64 nRemainder;

    *(u32 *)&nRemainder = 0;
    *(u32 *)((char *)&nRemainder + 4) = 0;
    if ((strPlainExpoTbl == NULL) && ((*(volatile u32 *)0x0) != 0))
    {
        CamOsPrintf("[%s] --------------- NULL pointer OR EmptyExpoTbl:%hu !!\n", __FUNCTION__,(u32)(*(volatile u32 *)0x0));
    }
    else
    {
        local_34 = &strPlainExpoTbl->ExpoTbl[0xf].u4SensorGain;
        local_3c = 10;
        local_40 = 0xdc;
        a6 = 0x40000;
        a5 = NULL;
        a7 = 0;
        local_44 = 0xf4240;
        a9 = 0;
        local_38 = 0x40000;
        pAVar5 = strPlainExpoTbl;
        for (a2 = 0; a2 < (int)(u32)strPlainExpoTbl->u2NumPoints; a2 = a2 + 1)
        {
            uVar4 = pAVar5->ExpoTbl[0].u4SensorGain;
            if (uVar4 == 0)
            {
                CamOsPrintf("[%s] --------------- strPlainExpoTbl->ExpoTbl[%d].u4SensorGain = %u(0)!!\n", __FUNCTION__,a2,0);
                return -1;
            }
            uVar4 = ((u32)(pAVar5->ExpoTbl[0].u4TotalGain << 10) / (u32)(uVar4));
            puVar2 = (u8 *)pAVar5->ExpoTbl[0].u4USec;
            if (a5 < puVar2)
            {
                a5 = puVar2;
            }
            if (puVar2 <= local_44)
            {
                local_44 = puVar2;
            }
            uVar3 = (u32)pAVar5->ExpoTbl[0].u2FNumx10;
            if (uVar3 <= local_40)
            {
                local_40 = uVar3;
            }
            if (local_3c < uVar3)
            {
                local_3c = uVar3;
            }
            if (a9 < uVar4)
            {
                a9 = uVar4;
            }
            if (uVar4 <= local_38)
            {
                local_38 = uVar4;
            }
            if ((handle->strExpoValShort).u4HWISPMaxGain < a9)
            {
                CamOsPrintf("[%s] u4MaxISPGain > 16x\n",__FUNCTION__);
                a9 = (handle->strExpoValShort).u4HWISPMaxGain;
            }
            uVar4 = pAVar5->ExpoTbl[0].u4SensorGain;
            uVar3 = (u32)pAVar5->ExpoTbl[0].u2FNumx10;
            if (a7 < uVar4)
            {
                a7 = uVar4;
            }
            if (uVar4 <= a6)
            {
                a6 = uVar4;
            }
            uVar6 = CamOsMathDivU64((u64)pAVar5->ExpoTbl[0].u4TotalGain * (u64)pAVar5->ExpoTbl[0].u4USec * 0x400, (u64)uVar3 * (u64)uVar3,&nRemainder);
            local_34 = local_34 + 2;
            *(u64 *)local_34 = uVar6;
            if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
            {
                CamOsPrintf("[%s]--idx:%d----F#/US/TGain/AGain:%hu/%u/%u/%u\n",__FUNCTION__,a2, (u32)pAVar5->ExpoTbl[0].u2FNumx10,pAVar5->ExpoTbl[0].u4USec, pAVar5->ExpoTbl[0].u4TotalGain,pAVar5->ExpoTbl[0].u4SensorGain);
            }
            pAVar5 = (AE_EXPO_TBL *)&pAVar5->u4MaxUSec;
        }
        strPlainExpoTbl->u2MinSensorGain = (u16)a6;
        strPlainExpoTbl->u2MinISPGain = (u16)local_38;
        strPlainExpoTbl->u2MinUSec = (u16)local_44;
        strPlainExpoTbl->u4MaxISPGain = a9;
        strPlainExpoTbl->u4MaxSensorGain = a7;
        strPlainExpoTbl->u4MaxUSec = (u32)a5;
        uVar4 = (u32)(handle->strExpoValShort).u2HWSensorMinGain;
        puVar2 = (u8 *)(u32)(handle->strExpoValShort).u2HWSensorMinUS;
        if ((((uVar4 <= a6) && (a7 <= (handle->strExpoValShort).u4HWSensorMaxGain)) && (puVar2 <= local_44)) && (a5 <= (u8 *)(handle->strExpoValShort).u4HWSensorMaxUS))
        {
            (handle->strExpoValShort).u2MinISPGain = (u16)local_38;
            (handle->strExpoValShort).u4MaxISPGain = a9;
            (handle->strExpoValShort).u2HWMinAperture = (u16)local_3c;
            (handle->strExpoValShort).u2MinSensorGain = (u16)a6;
            (handle->strExpoValShort).u4MaxSensorGain = a7;
            (handle->strExpoValShort).u2HWMaxAperture = (u16)local_40;
            uVar1 = handle->u2DbgLevel;
            (handle->strExpoValShort).u2MinShutter = (u16)local_44;
            (handle->strExpoValShort).u4MaxShutter = (u32)a5;
            if ((int)((u32)uVar1 << 0x1a) < 0)
            {
                CamOsPrintf("[%s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %hu,%u, Min/Max AGain: %hu,%u, Min/Max DGain: %hu,%u \n" ,__FUNCTION__,local_3c,local_40,(u32)local_44 & 0xffff,(u32)a5, a6 & 0xffff,a7,local_38 & 0xffff,a9);
            }
            memcpy(&handle->strPlainShortExpoTbl,strPlainExpoTbl,0x198);
            memcpy(&(handle->user_setting).strPlainShortExpoTbl,strPlainExpoTbl,0x198);
            AE_ConversionExpoTbl(&handle->strCurExpoTblShort,strPlainExpoTbl);
            handle->bForceReCal = MS_TRUE;
            return 0;
        }
        CamOsPrintf("[%s]-------------HW:%hu/%u/%hu/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n" ,__FUNCTION__,uVar4,(handle->strExpoValShort).u4HWSensorMaxGain, (u32)puVar2,(handle->strExpoValShort).u4HWSensorMaxUS,a6,a7,(u32)local_44,(u32)a5 );
    }
    return -1;
}

int pAE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
    if (strPlainExpoTbl != NULL)
    {
        memcpy(strPlainExpoTbl,&(handle->user_setting).strPlainExpoTbl,0x198);
    }
    return 0;
}

int pAE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
    if (strPlainExpoTbl != NULL)
    {
        memcpy(strPlainExpoTbl,&(handle->user_setting).strPlainShortExpoTbl,0x198);
    }
    return 0;
}

inline int pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght)
{
    AE_WIN_WGT AVar1;

    AVar1 = wght;
    if (AE_CENTER_WGHT < wght)
    {
        AVar1 = AE_SPOT;
    }
    (handle->user_setting).eWinWght = AVar1;
    handle->user_setting_changed = MS_TRUE;
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] Type:%d\n",__FUNCTION__,wght);
    }
    return 0;
}

int pAE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght)
{
    *wght = (handle->user_setting).eWinWght;
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Type:%d\n", __FUNCTION__, *wght);
    return 0;
}

int pAE_SetAEWinWgtTbl(cam_ae_handle_t *handle, unsigned char *pAverageWghtTbl, unsigned char *pCenterWghtTbl, unsigned char *pSpotWghtTbl)
{
    memcpy((handle->user_setting).uWghts,pAverageWghtTbl,0x400);
    memcpy((handle->user_setting).uWghts + 1,pCenterWghtTbl,0x400);
    memcpy((handle->user_setting).uWghts + 2,pSpotWghtTbl,0x400);
    handle->user_setting_changed = MS_TRUE;
    return 0;
}

inline int pAE_GetAEWinWgtTbl(cam_ae_handle_t *handle, unsigned char *pAverageWghtTbl, unsigned char *pCenterWghtTbl, unsigned char *pSpotWghtTbl)
{
    if (pAverageWghtTbl != NULL)
        memcpy(pAverageWghtTbl, handle->uWghts[AE_AVERAGE], sizeof(handle->uWghts[AE_AVERAGE]));

    if (pCenterWghtTbl != NULL)
        memcpy(pCenterWghtTbl, handle->uWghts[AE_CENTER_WGHT], sizeof(handle->uWghts[AE_CENTER_WGHT]));

    if (pSpotWghtTbl != NULL)
        memcpy(pSpotWghtTbl, handle->uWghts[AE_SPOT], sizeof(handle->uWghts[AE_SPOT]));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] \n", __FUNCTION__);

    return 0;
}

inline int pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs)
{
    (handle->user_setting).eFlicker = bs;
    handle->user_setting_changed = MS_TRUE;
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] BS:%d\n",__FUNCTION__,bs);
    }
    return 0;
}

int pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs)
{
    *bs = (handle->user_setting).eFlicker;
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] BS:%d\n", __FUNCTION__, *bs);
    return 0;
}

inline int pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode)
{
    AE_FLICKER_MODE AVar1;

    AVar1 = mode;
    if (AE_FLICKER_DISABLE < mode)
    {
        AVar1 = AE_FLICKER_MANUAL;
    }
    (handle->user_setting).eFlickerMode = AVar1;
    handle->user_setting_changed = MS_TRUE;
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] mode:%d\n",__FUNCTION__,mode);
    }
    return 0;
}

int pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode)
{
    *mode = (handle->user_setting).eFlickerMode;
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] mode:%d\n", __FUNCTION__, *mode);
    return 0;
}

int pAE_SetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
{
    u8 *puVar1;
    char *pcVar2;
    u8 bVar3;
    char *pcVar4;

    (handle->user_setting).strFlickerEx.bEnable = (u32)(strParam->bEnable != MS_FALSE);
    (handle->user_setting).strFlickerEx.enOpType = (u32)(strParam->enOpType != OP_TYP_AUTO);
    bVar3 = strParam->uAmpSensitivity;
    if (bVar3 < 0x65)
    {
        if (bVar3 == 0)
        {
            bVar3 = 1;
        }
    }
    else
    {
        bVar3 = 100;
    }
    (handle->user_setting).strFlickerEx.uAmpSensitivity = bVar3;
    bVar3 = strParam->uScoreThd;
    if (bVar3 < 0x65)
    {
        if (bVar3 == 0)
        {
            bVar3 = 1;
        }
    }
    else
    {
        bVar3 = 100;
    }
    (handle->user_setting).strFlickerEx.uScoreThd = bVar3;
    bVar3 = strParam->uRefreshCycles;
    if (bVar3 < 0xb)
    {
        if (bVar3 == 0)
        {
            bVar3 = 1;
        }
    }
    else
    {
        bVar3 = 10;
    }
    (handle->user_setting).strFlickerEx.uRefreshCycles = bVar3;
    bVar3 = strParam->uValidTimesThd;
    if (bVar3 < 0xb)
    {
        if (bVar3 == 0)
        {
            bVar3 = 1;
        }
    }
    else
    {
        bVar3 = 10;
    }
    (handle->user_setting).strFlickerEx.uValidTimesThd = bVar3;
    (handle->user_setting).strFlickerEx.eFlickerType = (u32)(strParam->eFlickerType != AE_FLICKER_DETECT_60HZ);
    handle->user_setting_changed = MS_TRUE;
    if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
    {
        pcVar2 = "FALSE";
        if (strParam->bEnable != MS_FALSE)
        {
            pcVar2 = "TRUE";
        }
        puVar1 = "60HZ";
        pcVar4 = "AUTO";
        if (strParam->eFlickerType == AE_FLICKER_DETECT_50HZ)
        {
            puVar1 = "50HZ";
        }
        if (strParam->enOpType != OP_TYP_AUTO)
        {
            pcVar4 = "MANUAL";
        }
        CamOsPrintf("[%s] Auto = %5s, OpType = %6s, AmpSensitivity = %3u, ScoreThd = %3u, RefreshCycles = %4u, ValidTimes = %3u, Flicker Mode = %s\n" ,__FUNCTION__,pcVar2,pcVar4,strParam->uAmpSensitivity,strParam->uScoreThd, strParam->uRefreshCycles,strParam->uValidTimesThd,puVar1);
    }
    return 0;
}

int pAE_GetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
{
    MS_U8 MVar1;
    MS_U8 MVar2;
    MS_U8 MVar3;
    MS_U8 MVar4;
    u8 *puVar5;
    OP_TYPE OVar6;
    char *pcVar7;
    char *pcVar8;
    MS_CAM_BOOL MVar9;
    AE_FLICKER_DETECT_MODE AVar10;

    MVar9 = (handle->user_setting).strFlickerEx.bEnable;
    strParam->bEnable = MVar9;
    OVar6 = (handle->user_setting).strFlickerEx.enOpType;
    strParam->enOpType = OVar6;
    MVar1 = (handle->user_setting).strFlickerEx.uAmpSensitivity;
    strParam->uAmpSensitivity = MVar1;
    MVar2 = (handle->user_setting).strFlickerEx.uScoreThd;
    strParam->uScoreThd = MVar2;
    MVar3 = (handle->user_setting).strFlickerEx.uRefreshCycles;
    strParam->uRefreshCycles = MVar3;
    MVar4 = (handle->user_setting).strFlickerEx.uValidTimesThd;
    strParam->uValidTimesThd = MVar4;
    AVar10 = (handle->user_setting).strFlickerEx.eFlickerType;
    strParam->eFlickerType = AVar10;
    if (!(handle->u2DbgLevel & 0x20))
        return 0;
    puVar5 = "50HZ";
    pcVar8 = "MANUAL";
    if (AVar10 != AE_FLICKER_DETECT_50HZ)
        puVar5 = "60HZ";
    if (OVar6 == OP_TYP_AUTO)
        pcVar8 = "AUTO";
    pcVar7 = "TRUE";
    if (MVar9 == MS_FALSE)
        pcVar7 = "FALSE";
    CamOsPrintf("[%s] Auto = %5s, OpType = %6s, AmpSensitivity = %3u, ScoreThd = %3u, RefreshCycles = %4u, ValidTimes = %3u, Flicker Mode = %s\n", __FUNCTION__, pcVar7, pcVar8, MVar1, MVar2, MVar3, MVar4, puVar5);
    return 0;
}

inline int pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    MS_S32 MVar1;

    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] %d/%u/%hu/%hu upper[0]:%d/%d, lower[0]:%d/%d\n",__FUNCTION__, strParam->eStrategy,strParam->u4Weighting,(strParam->strLowerBound).u2NumOfPoints, (strParam->strUpperBound).u2NumOfPoints,(strParam->strUpperBound).i4X[0], (strParam->strUpperBound).i4Y[0],(strParam->strLowerBound).i4X[0], (strParam->strLowerBound).i4Y[0]);
    }
    if (((strParam->strLowerBound).u2NumOfPoints == 0) || ((strParam->strUpperBound).u2NumOfPoints == 0))
    {
        CamOsPrintf("[%s] At least one value for Upper/Lower bound\n",__FUNCTION__);
        MVar1 = -1;
    }
    else
    {
        memcpy(&(handle->user_setting).strStrategyParam,strParam,0x128);
        MVar1 = 0;
        handle->user_setting_changed = MS_TRUE;
    }
    return MVar1;
}

inline int pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    void *pvVar1;

    pvVar1 = memcpy(strParam,&handle->strStrategyParam,0x128);
    *(MS_U32 *)((int)pvVar1 + 0x120) = (handle->strToneBalance).u4Strength;
    *(MS_U32 *)((int)pvVar1 + 0x124) = (handle->strToneBalance).u4Sensitivity;
    *(MS_U32 *)((int)pvVar1 + 0x110) = (handle->strStrategyBTDT).u4BTStrength;
    *(MS_U32 *)((int)pvVar1 + 0x114) = (handle->strStrategyBTDT).u4BTSensitivity;
    *(MS_U32 *)((int)pvVar1 + 0x118) = (handle->strStrategyBTDT).u4DTStrength;
    *(MS_U32 *)((int)pvVar1 + 0x11c) = (handle->strStrategyBTDT).u4DTSensitivity;
    if (!(handle->u2DbgLevel & 0x20))
        return 0;
    CamOsPrintf("[%s] Stgy:%d, Weight:%u, Up Y:%d,%d,%d,%d, Down Y:%d,%d,%d,%d\n", __FUNCTION__, (handle->user_setting).strStrategyParam.eStrategy, (handle->user_setting).strStrategyParam.u4Weighting, (handle->user_setting).strStrategyParam.strUpperBound.i4Y[0], (handle->user_setting).strStrategyParam.strUpperBound.i4Y[1], (handle->user_setting).strStrategyParam.strUpperBound.i4Y[2], (handle->user_setting).strStrategyParam.strUpperBound.i4Y[3], (handle->user_setting).strStrategyParam.strLowerBound.i4Y[0], (handle->user_setting).strStrategyParam.strLowerBound.i4Y[1], (handle->user_setting).strStrategyParam.strLowerBound.i4Y[2], (handle->user_setting).strStrategyParam.strLowerBound.i4Y[3]);
    return 0;
}

int pAE_SetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam)
{
    MS_U8 i;
    MS_U16 Max = 0;

    handle->user_setting.strStrategyExParam.bEnable = strParam->bEnable;
    handle->user_setting.strStrategyExParam.eMode = strParam->eMode;
    handle->user_setting.strStrategyExParam.ePriority = strParam->ePriority;

    handle->user_setting.strStrategyExParam.strBTThdY.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strBTThdY.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strBTThdY.i4Y, strParam->u4BT_ThdY, sizeof(strParam->u4BT_ThdY));

    handle->user_setting.strStrategyExParam.strBTPercentx10.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strBTPercentx10.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strBTPercentx10.i4Y, strParam->u4BT_Percentx10, sizeof(strParam->u4BT_Percentx10));

    handle->user_setting.strStrategyExParam.strBTTargetx10.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strBTTargetx10.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strBTTargetx10.i4Y, strParam->u4BT_TargetYx10, sizeof(strParam->u4BT_TargetYx10));

    handle->user_setting.strStrategyExParam.strLowerBound.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strLowerBound.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strLowerBound.i4Y, strParam->u4BT_MaxOffsetDown, sizeof(strParam->u4BT_MaxOffsetDown));

    handle->user_setting.strStrategyExParam.strDTThdY.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strDTThdY.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strDTThdY.i4Y, strParam->u4DT_ThdY, sizeof(strParam->u4DT_ThdY));

    handle->user_setting.strStrategyExParam.strDTPercentx10.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strDTPercentx10.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strDTPercentx10.i4Y, strParam->u4DT_Percentx10, sizeof(strParam->u4DT_Percentx10));

    handle->user_setting.strStrategyExParam.strDTTargetx10.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strDTTargetx10.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strDTTargetx10.i4Y, strParam->u4DT_TargetYx10, sizeof(strParam->u4DT_TargetYx10));

    handle->user_setting.strStrategyExParam.strUpperBound.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->user_setting.strStrategyExParam.strUpperBound.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->user_setting.strStrategyExParam.strUpperBound.i4Y, strParam->u4DT_MaxOffsetUp, sizeof(strParam->u4DT_MaxOffsetUp));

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

    handle->user_setting_changed = MS_TRUE;

    return 0;
}

int pAE_GetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam)
{
    strParam->bEnable = handle->user_setting.strStrategyExParam.bEnable;
    strParam->ePriority = handle->user_setting.strStrategyExParam.ePriority;
    strParam->eMode = handle->user_setting.strStrategyExParam.eMode;

    strParam->u2BT_NodeNum = handle->user_setting.strStrategyExParam.strBTThdY.u2NumOfPoints;
    memcpy(strParam->u4BT_NodeBV, handle->user_setting.strStrategyExParam.strBTThdY.i4X, sizeof(handle->user_setting.strStrategyExParam.strBTThdY.i4X));
    memcpy(strParam->u4BT_ThdY, handle->user_setting.strStrategyExParam.strBTThdY.i4Y, sizeof(handle->user_setting.strStrategyExParam.strBTThdY.i4Y));
    memcpy(strParam->u4BT_Percentx10, handle->user_setting.strStrategyExParam.strBTPercentx10.i4Y, sizeof(handle->user_setting.strStrategyExParam.strBTPercentx10.i4Y));
    memcpy(strParam->u4BT_TargetYx10, handle->user_setting.strStrategyExParam.strBTTargetx10.i4Y, sizeof(handle->user_setting.strStrategyExParam.strBTTargetx10.i4Y));
    memcpy(strParam->u4BT_MaxOffsetDown, handle->user_setting.strStrategyExParam.strLowerBound.i4Y, sizeof(handle->user_setting.strStrategyExParam.strLowerBound.i4Y));

    strParam->u2DT_NodeNum = handle->user_setting.strStrategyExParam.strDTThdY.u2NumOfPoints;
    memcpy(strParam->u4DT_NodeBV, handle->user_setting.strStrategyExParam.strDTThdY.i4X, sizeof(handle->user_setting.strStrategyExParam.strDTThdY.i4X));
    memcpy(strParam->u4DT_ThdY, handle->user_setting.strStrategyExParam.strDTThdY.i4Y, sizeof(handle->user_setting.strStrategyExParam.strDTThdY.i4Y));
    memcpy(strParam->u4DT_Percentx10, handle->user_setting.strStrategyExParam.strDTPercentx10.i4Y, sizeof(handle->user_setting.strStrategyExParam.strDTPercentx10.i4Y));
    memcpy(strParam->u4DT_TargetYx10, handle->user_setting.strStrategyExParam.strDTTargetx10.i4Y, sizeof(handle->user_setting.strStrategyExParam.strDTTargetx10.i4Y));
    memcpy(strParam->u4DT_MaxOffsetUp, handle->user_setting.strStrategyExParam.strUpperBound.i4Y, sizeof(handle->user_setting.strStrategyExParam.strUpperBound.i4Y));

    return 0;
}

int pAE_SetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    MS_U16 MVar1;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] enable:%d, MaxYWithIR:%u, MinISPGainCompRatio:%u\n", __FUNCTION__, strParam->bEnable, strParam->u16MaxYWithIR, strParam->u16MinISPGainCompRatio) ;
    (handle->user_setting).strRGBIRAE.bEnable = strParam->bEnable;
    MVar1 = strParam->u16MinISPGainCompRatio;
    (handle->user_setting).strRGBIRAE.u16MaxYWithIR = strParam->u16MaxYWithIR;
    (handle->user_setting).strRGBIRAE.u16MinISPGainCompRatio = MVar1;
    handle->user_setting_changed = MS_TRUE;
    return 0;
}

inline int pAE_GetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    strParam->bEnable = handle->bEnableRGBIRAE;
    strParam->u16MaxYWithIR = handle->u2IRMaxLimit;
    strParam->u16MinISPGainCompRatio = handle->u2IRFeedBakckRatioMinLimit;
    if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
    {
        CamOsPrintf("[%s] Enable:%d, u2IRMaxLimit:%u, u16MinISPGainCompRatio:%u\n",__FUNCTION__, handle->bEnableRGBIRAE,(u32)handle->u2IRMaxLimit, (u32)handle->u2IRFeedBakckRatioMinLimit);
    }
    return 0;
}

int pAE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr)
{
    INTP_LUT *pIVar1;
    int *piVar2;
    int iVar3;

    piVar2 = (handle->strAeHdr).i4Y + 0xf;
    pIVar1 = &handle->strAeHdr;
    pIVar1->u2NumOfPoints = (AeHdr->AeHdrRatio).u2NumOfPoints;
    iVar3 = 0;
    do
    {
        iVar3 = iVar3 + 4;
        piVar2 = piVar2 + 1;
        *piVar2 = *(int *)((int)AeHdr + 0x44);
        AeHdr = (AE_HDR_TYPE *)((int)AeHdr + 4);
        pIVar1 = (INTP_LUT *)pIVar1->i4Y;
        *(int *)pIVar1 = *(int *)AeHdr;
    } while (iVar3 != 0x40);
    return 0;
}

int pAE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr)
{
    MS_U8 i;

    AeHdr->AeHdrRatio.u2NumOfPoints = handle->strAeHdr.u2NumOfPoints;
    for (i = 0; i < 16; i++)
    {
        AeHdr->AeHdrRatio.i4X[i] = handle->strAeHdr.i4X[i];
        AeHdr->AeHdrRatio.i4Y[i] = handle->strAeHdr.i4Y[i];
    }

    return 0;
}

unsigned int pAE_GetLumY(cam_ae_handle_t *handle)
{
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] %u\n",__FUNCTION__,handle->u4CurYx10);
    }
    return handle->u4CurYx10;
}

unsigned int pAE_GetAvgY(cam_ae_handle_t *handle)
{
    if (handle->u2DbgLevel & 0x20)
    {
        CamOsPrintf("[%s] %u\n",__FUNCTION__,handle->u4AvgYx10);
    }
    return handle->u4AvgYx10;
}

inline unsigned int pAE_GetHist(cam_ae_handle_t *handle, unsigned int *pHist128)
{
    u32 *puVar1;
    u32 *puVar2;

    if (handle != (cam_ae_handle_t *)0xffffe438)
    {
        puVar2 = pHist128 + -1;
        puVar1 = (handle->strAEStat).u4Hist[0] + 0x7f;
        do
        {
            puVar1 = puVar1 + 1;
            puVar2 = puVar2 + 1;
            *puVar2 = *puVar1;
        } while (puVar1 != (handle->strAEStat).u4Hist[1] + 0x7f);
        if ((int)((u32)handle->u2DbgLevel << 0x1a) < 0)
        {
            CamOsPrintf("[%s] pHist128[0]:%u, pHist128[16]:%u, pHist128[32]:%u, pHist128[64]:%u\n", __FUNCTION__,*pHist128,pHist128[0x10],pHist128[0x20],pHist128[0x40]);
        }
    }
    return 0;
}

unsigned int pAE_GetCurLV(cam_ae_handle_t *handle)
{
    MS_U32 MVar1;

    MVar1 = pAE_GetLV(handle,handle->strCurExpo);
    return MVar1;
}

int pAE_GetCurBV(cam_ae_handle_t *handle)
{
    return pAE_GetBV(handle,handle->strCurExpo,handle->u4AvgYx10);
}

int pAE_GetCurExpo(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US)
{
    MS_U32 MVar1;

    *u2FNx10 = (handle->strExpoVal).u2Fnx10;
    *u4SensorGain = (handle->strExpoVal).u4SensorGain;
    *u4ISPGain = (handle->strExpoVal).u4ISPGain;
    MVar1 = (handle->strExpoVal).u4SensorUSec;
    *u4US = MVar1;
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s]  Long Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, MVar1);
    return 0;
}

int pAE_GetCurShortExpo(cam_ae_handle_t *handle, short unsigned int *u2FNx10, unsigned int *u4SensorGain, unsigned int *u4ISPGain, unsigned int *u4US)
{
    MS_U32 MVar1;

    *u2FNx10 = (handle->strExpoValShort).u2Fnx10;
    *u4SensorGain = (handle->strExpoValShort).u4SensorGain;
    *u4ISPGain = (handle->strExpoValShort).u4ISPGain;
    MVar1 = (handle->strExpoValShort).u4SensorUSec;
    *u4US = MVar1;
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%s] Short Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, MVar1);
    return 0;
}

int pAE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    handle->user_setting.strStbParam = *StrStbParam;
    handle->user_setting.strStbParam.bEnable = (handle->user_setting.strStbParam.bEnable > MS_TRUE) ? MS_TRUE : handle->user_setting.strStbParam.bEnable;
    handle->user_setting.strStbParam.u2DiffThd = (handle->user_setting.strStbParam.u2DiffThd > 20) ? 20 : handle->user_setting.strStbParam.u2DiffThd;
    handle->user_setting.strStbParam.u2Percent = (handle->user_setting.strStbParam.u2Percent > 100) ? 100 : handle->user_setting.strStbParam.u2Percent;
    handle->user_setting_changed = MS_TRUE;
    handle->bForceReCal = MS_TRUE;
    return 0;
}

int pAE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    MS_U16 MVar1;

    StrStbParam->bEnable = (handle->user_setting).strStbParam.bEnable;
    MVar1 = (handle->user_setting).strStbParam.u2Percent;
    StrStbParam->u2DiffThd = (handle->user_setting).strStbParam.u2DiffThd;
    StrStbParam->u2Percent = MVar1;
    return 0;
}

int AE_FlickerFrequencyDetect(cam_ae_handle_t *handle)
{
    static unsigned int avg60 = 0x1869F;
    static unsigned int avg50 = 0x1869F;
    static unsigned int FlickerRefreshCnt = 1;
    static unsigned int delayCnt = 1;
    AeInput_t *pAVar1;
    u32 uVar2;
    u32 uVar3;
    char *a1;
    u32 *puVar4;
    int iVar5;
    u32 a;

    u32 (*pauVar6) [32];
    u32 uVar7;
    u32 (*pauVar8) [32];
    int *piVar9;
    u32 *puVar10;
    u32 uVar11;
    bool bVar12;
    a = handle->AeInputParameter->AvgBlkY;
    CamOsPrintf("[%s] Frame Counts (Current/Delay) = (%2d,%2d), FPS - (Current,Deband) = (%6d,%6d)\n", __FUNCTION__,FlickerRefreshCnt, delayCnt,handle->u4CurFPS,handle->u4DebandFPS);
    if (delayCnt < 10)
    {
        delayCnt = delayCnt + 1;
    }
    else if (FlickerRefreshCnt == 1)
    {
        handle->eFlicker = BANDING_60HZ;
        handle->bForceReCal = MS_TRUE;
        FlickerRefreshCnt = 2;
        CamOsPrintf("[%s] Get Acc - frame counts (60Hz/50Hz) = (%2d,%2d)\n",__FUNCTION__, 5,7);
    }
    else if (FlickerRefreshCnt == 2)
    {
        FlickerRefreshCnt = 3;
    }
    else if (FlickerRefreshCnt == 3)
    {
        handle->eFlicker = BANDING_50HZ;
        handle->bForceReCal = MS_TRUE;
        FlickerRefreshCnt = 4;
    }
    else
    {
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("[%s] FlickerDetectACC[0] = \n",__FUNCTION__);
        }
        pauVar6 = (u32 (*) [32])((handle->strAEStat).u4HistTotalPixel + 2);
        pauVar8 = pauVar6;
        for (uVar7 = 0; pAVar1 = handle->AeInputParameter, uVar7 < pAVar1->AvgBlkY; uVar7 = uVar7 + 1)
        {
            pauVar8 = (u32 (*) [32])(*pauVar8 + 1);
            (*pauVar8)[0] = 0;
            for (uVar3 = 0; uVar3 < pAVar1->AvgBlkX; uVar3 = uVar3 + 1)
            {
                (*pauVar8)[0] = (*pauVar8)[0] + (u32)pAVar1->avgs[pAVar1->AvgBlkX * uVar7 + uVar3].y;
            }
            if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
            {
                CamOsPrintf(" %lu,",(*pauVar8)[0]);
            }
        }
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("\n");
        }
        puVar10 = (handle->strAEStat).u4FlickerDetectACC[1] + 0x1f;
        uVar7 = a >> 1;
        puVar4 = puVar10;
        while (puVar4 != (u32 *)((handle->strAEStat).u4FlickerDetectAmp + (uVar7 - 1)))
        {
            puVar4 = puVar4 + 1;
            *puVar4 = 0;
        }
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("[%s] FlickerDetectAmp diff mode = \n",__FUNCTION__);
        }
        pauVar8 = pauVar6;
        for (uVar3 = 0; uVar3 != a; uVar3 = uVar3 + 1)
        {
            iVar5 = (*(u32 (*) [32])(*pauVar8 + 1))[0] - pauVar8[1][1];
            if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
            {
                CamOsPrintf("diff[%02d] = %-6d\n",uVar3,iVar5);
            }
            uVar11 = 0;
            piVar9 = (handle->strAEStat).u4FlickerDetectAmp;
            while (uVar11 != uVar7)
            {
                uVar11 = uVar11 + 1;
                uVar2 = ((u32)(a) / (u32)(uVar11 * 2));
                if (uVar3 < uVar11 * 2 * uVar2)
                {
                    uVar2 = ((u32)(uVar3) / (u32)(uVar11));
                    if ((int)(uVar2 << 0x1f) < 0)
                    {
                        *piVar9 = *piVar9 - iVar5;
                        if ((FlickerRefreshCnt == 3) && ((short)handle->u2DbgLevel < 0))
                        {
                            a1 = "-";
                            goto override_prt_80ea8_386867d4;
                        }
                    }
                    else
                    {
                        *piVar9 = *piVar9 + iVar5;
                        if ((FlickerRefreshCnt == 3) && ((short)handle->u2DbgLevel < 0))
                        {
                            a1 = "+";
                            override_prt_80ea8_386867d4: CamOsPrintf(" %s,",a1);
                        }
                    }
                }
                else if ((FlickerRefreshCnt == 3) && ((short)handle->u2DbgLevel < 0))
                {
                    a1 = "x";
                    goto override_prt_80ea8_386867d4;
                }
                piVar9 = piVar9 + 1;
            }
            pauVar8 = (u32 (*) [32])(*pauVar8 + 1);
        }
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("\n");
        }
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("[%s] FlickerDetectAmp = \n",__FUNCTION__);
        }
        uVar3 = 0;
        for (uVar11 = 0; uVar11 != uVar7; uVar11 = uVar11 + 1)
        {
            puVar10 = puVar10 + 1;
            uVar2 = *puVar10;
            if ((int)uVar2 < 0)
            {
                uVar2 = -uVar2;
            }
            uVar3 = uVar3 + uVar2;
            if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
            {
                CamOsPrintf(" %lu,",uVar2);
            }
        }
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("\n");
        }
        uVar7 = (u32)handle->u2DbgLevel;
        if (FlickerRefreshCnt == 5)
        {
            if (((int)(uVar7 << 0x12) < 0) && (uVar3 == 0))
            {
                FlickerRefreshCnt = 1;
                avg60 = 99999;
                return 0;
            }
            if (uVar3 < avg60)
            {
                avg60 = uVar3;
            }
        }
        else if (FlickerRefreshCnt == 7)
        {
            if (((int)(uVar7 << 0x12) < 0) && (uVar3 == 0))
            {
                FlickerRefreshCnt = 3;
                avg50 = 99999;
                return 0;
            }
            if (uVar3 < avg50)
            {
                avg50 = uVar3;
            }
        }
        if ((int)(uVar7 << 0x11) < 0)
        {
            CamOsPrintf("[%s] FlickerDetectACC[1] = \n",__FUNCTION__);
        }
        for (uVar7 = 0; uVar7 != a; uVar7 = uVar7 + 1)
        {
            uVar11 = (*(u32 (*) [32])(*pauVar6 + 1))[0];
            pauVar6[1][1] = uVar11;
            if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
            {
                CamOsPrintf(" %lu,",uVar11);
            }
            pauVar6 = (u32 (*) [32])(*pauVar6 + 1);
        }
        if ((int)((u32)handle->u2DbgLevel << 0x11) < 0)
        {
            CamOsPrintf("\n");
        }
        CamOsPrintf("\n[%s] avg = %u, avg60 = %u, avg50 = %u, RegreshCnt = %u\n", __FUNCTION__,uVar3,avg60, avg50,FlickerRefreshCnt);
        if (FlickerRefreshCnt == 7)
        {
            bVar12 = avg60 < avg50;
            handle->eFlickerMode = AE_FLICKER_MANUAL;
            if (bVar12)
            {
                handle->eFlicker = BANDING_60HZ;
                (handle->user_setting).eFlickerMode = AE_FLICKER_MANUAL;
                (handle->user_setting).eFlicker = BANDING_60HZ;
                handle->bForceReCal = MS_TRUE;
            }
            else
            {
                handle->eFlicker = BANDING_50HZ;
                (handle->user_setting).eFlickerMode = AE_FLICKER_MANUAL;
                (handle->user_setting).eFlicker = BANDING_50HZ;
                handle->bForceReCal = MS_TRUE;
            }
            if (handle->eFlicker == BANDING_50HZ)
            {
                iVar5 = 0x32;
            }
            else
            {
                iVar5 = 0x3c;
            }
            CamOsPrintf("[%s] HZ = %d\n",__FUNCTION__,iVar5);
            handle->bAutoFlickerFrequencyDetection = MS_FALSE;
            FlickerRefreshCnt = 1;
            avg60 = 99999;
            avg50 = 99999;
        }
        else
        {
            FlickerRefreshCnt = FlickerRefreshCnt + 1;
        }
    }
    return 0;
}

int AE_FlickerFrequencyDetect_RunTimeMode(cam_ae_handle_t *handle)
{
    MS_U16 x = 0, y = 0, p = 0, k = 0;
    MS_U8 PartNum = 8;
    MS_S32 abs_diff;
    MS_U32 avg[8];

    memset(avg, 0, sizeof(avg));
    if (handle->bStable != MS_TRUE)
    {
        handle->strFlickerEx.bWaitingEffective = MS_FALSE;
        handle->strFlickerEx.bScoreEffective = MS_FALSE;
        handle->strFlickerEx.u4FlickerCnt = 0;
        return 0;
    }
    if (handle->AeInputParameter->CurFPS != handle->strFlickerEx.uPreFps)
    {
        for (p = 1; p <= 30; p++)
        {
            handle->strFlickerEx.uPeriod = p;
            if (handle->eFlicker == BANDING_60HZ)
            {
                if (((handle->strFlickerEx.uPeriod * 100) % handle->AeInputParameter->CurFPS) == 0)
                    break;
            }
            else if (((handle->strFlickerEx.uPeriod * 120) % handle->AeInputParameter->CurFPS) == 0)
                break;
        }
        handle->strFlickerEx.bWaitingEffective = MS_FALSE;
        handle->strFlickerEx.bScoreEffective = MS_FALSE;
        handle->strFlickerEx.u4FlickerCnt = 0;
        handle->strFlickerEx.uPreFps = handle->AeInputParameter->CurFPS;
    }
    if (handle->strFlickerEx.uPeriod == 1)
    {
        handle->strFlickerEx.bScoreEffective = MS_FALSE;
        return 0;
    }
    for (y = 2; y < handle->AeInputParameter->AvgBlkY; y++)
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
            abs_diff = ((abs_diff < 0) ? -abs_diff : abs_diff) - 2;
            avg[k] += (abs_diff >= 0) ? abs_diff : 0;
        }
    }
    if (handle->strFlickerEx.bWaitingEffective == MS_FALSE)
    {
        handle->strFlickerEx.u4FlickerCnt++;
        if (handle->strFlickerEx.u4FlickerCnt > 2)
        {
            handle->strFlickerEx.bWaitingEffective = MS_TRUE;
            handle->strFlickerEx.bScoreEffective = MS_FALSE;
            handle->strFlickerEx.u4FlickerCnt = 0;
            handle->strFlickerEx.uCycleCnt = 0;
            handle->strFlickerEx.u2DetectedCnt = 0;
            handle->strFlickerEx.u4ValidTimes = 0;
        }
    }
    else if (handle->strFlickerEx.u4FlickerCnt == 0)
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
            CamOsPrintf("[%lu] ", handle->strFlickerEx.u4FlickerCnt);
        for (k = 0; k < PartNum; k++)
        {
            if ((avg[k] < handle->strFlickerEx.u4CycleDiffMin[k]) && ((handle->strFlickerEx.u4CycleDiffMax[k] - avg[k]) > handle->strFlickerEx.strParam.uAmpSensitivity))
                handle->strFlickerEx.u2DetectedCnt++;
            if (handle->strFlickerEx.bShowMessage)
                CamOsPrintf("%04lu,", avg[k]);
        }
        if (handle->strFlickerEx.uCycleCnt == handle->strFlickerEx.strParam.uRefreshCycles)
        {
            if (handle->strFlickerEx.bShowMessage)
                CamOsPrintf("\n====== DetectedCnt:%u =======", handle->strFlickerEx.u2DetectedCnt);
            handle->strFlickerEx.bScoreEffective = MS_TRUE;
            handle->strFlickerEx.u2Score = 100 - (handle->strFlickerEx.u2DetectedCnt * 100 / PartNum) / handle->strFlickerEx.uCycleCnt;
            if (handle->strFlickerEx.strParam.enOpType == OP_TYP_AUTO)
            {
                if (handle->strFlickerEx.u2Score <= handle->strFlickerEx.strParam.uScoreThd)
                {
                    handle->strFlickerEx.u4ValidTimes++;
                    if (handle->strFlickerEx.u4ValidTimes >= handle->strFlickerEx.strParam.uValidTimesThd)
                    {
                        handle->eFlicker = (handle->strFlickerEx.strParam.eFlickerType == AE_FLICKER_DETECT_50HZ) ? BANDING_60HZ : BANDING_50HZ;
                        handle->strFlickerEx.strParam.eFlickerType = (handle->strFlickerEx.strParam.eFlickerType == AE_FLICKER_DETECT_50HZ) ? AE_FLICKER_DETECT_60HZ : AE_FLICKER_DETECT_50HZ;
                        handle->strFlickerEx.bWaitingEffective = MS_FALSE;
                        handle->strFlickerEx.bScoreEffective = MS_FALSE;
                        handle->strFlickerEx.u2Score = 100;
                        handle->strFlickerEx.u4ValidTimes = 0;
                        handle->strFlickerEx.uPreFps = 0;
                        handle->bForceReCal = MS_TRUE;
                        handle->user_setting.strFlickerEx.eFlickerType = handle->strFlickerEx.strParam.eFlickerType;
                    }
                }
                else
                    handle->strFlickerEx.u4ValidTimes = 0;
            }
            handle->strFlickerEx.u2DetectedCnt = 0;
            handle->strFlickerEx.uCycleCnt = 0;
        }
        handle->strFlickerEx.u4FlickerCnt = 0;
    }
    else
    {
        if (handle->strFlickerEx.bShowMessage)
            CamOsPrintf("[%lu] ", handle->strFlickerEx.u4FlickerCnt);
        if ((handle->strFlickerEx.uPeriod <= 2) || (handle->strFlickerEx.u4FlickerCnt != 1))
        {
            for (k = 0; k < PartNum; k++)
            {
                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("%04lu,", avg[k]);
                if (handle->strFlickerEx.u4CycleDiffMax[k] < avg[k])
                    handle->strFlickerEx.u4CycleDiffMax[k] = avg[k];
                if (handle->strFlickerEx.u4CycleDiffMin[k] > avg[k])
                    handle->strFlickerEx.u4CycleDiffMin[k] = avg[k];
            }
        }
        handle->strFlickerEx.u4FlickerCnt++;
    }
    if (handle->strFlickerEx.bShowMessage)
        CamOsPrintf("\n");
    return 0;
}

void AE_InitFuncPtr(cam_ae_handle_t *handle)
{
    handle->pAE_CalLumY = pAE_CalLumY;
    handle->pAE_GetBV = pAE_GetBV;
    handle->pAE_GetLV = pAE_GetLV;
    handle->pAE_ProcessAE = pAE_ProcessAE;
    handle->pAE_StrategyEX_GetSceneTarget = pAE_StrategyEX_GetSceneTarget;
    handle->pAE_StrategyEX_GetToneY = pAE_StrategyEX_GetToneY;
    handle->pAE_StrategyEX_GetCntPcntx10 = pAE_StrategyEX_GetCntPcntx10;
    handle->pAE_StrategyEX_GetGMBlendRatio = pAE_StrategyEX_GetGMBlendRatio;
    handle->pAE_GetSceneTarget = pAE_GetSceneTarget;
    handle->pAE_GetSceneDynamicRange = pAE_GetSceneDynamicRange;
    handle->pAE_GetToneBalanceTarget = pAE_GetToneBalanceTarget;
    handle->pAE_GetStrategyBTDT = pAE_GetStrategyBTDT;
    handle->pAE_CalHistogram = pAE_CalHistogram;
    handle->pAE_CalSortYByPcent = pAE_CalSortYByPcent;
    handle->pAE_CalPvExpo = pAE_CalPvExpo;
    handle->pAE_CalPvExpoShort = pAE_CalPvExpoShort;
    handle->pAE_CalSmoothExpo = pAE_CalSmoothExpo;
    handle->pAE_CalIntpApex = pAE_CalIntpApex;
    handle->pAE_CalIntpApexShort = pAE_CalIntpApexShort;
    handle->pAE_CalApexTblIdx = pAE_CalApexTblIdx;
    handle->pAE_CalApexTblIdxShort = pAE_CalApexTblIdxShort;
    handle->pAE_CalApexAuto2 = pAE_CalApexAuto2;
    handle->pAE_CalApexAV2 = pAE_CalApexAV2;
    handle->pAE_CalApexSV2 = pAE_CalApexSV2;
    handle->pAE_CalApexTV = pAE_CalApexTV;
    handle->pAE_DoDeBanding = pAE_DoDeBanding;
    handle->pAE_FurtherLimitOnAperture = pAE_FurtherLimitOnAperture;
    handle->pAE_FindClosestAV = pAE_FindClosestAV;
    handle->pAE_LimitMinMax = pAE_LimitMinMax;
    handle->pAE_SetExposure = pAE_SetExposure;
    handle->pAE_GetExpTblMaxIdx = pAE_GetExpTblMaxIdx;
    handle->pAE_GetExpTblMaxIdxShort = pAE_GetExpTblMaxIdxShort;
    handle->pAE_isConverged = pAE_isConverged;
    handle->pAE_isReachBoundary = pAE_isReachBoundary;
    handle->pAE_isStable = pAE_isStable;
    handle->pAE_CheckLinearity = pAE_CheckLinearity;
    handle->pAE_CheckTimeBuffer = pAE_CheckTimeBuffer;
    handle->pAE_SetNthWin = pAE_SetNthWin;
    handle->pAE_SetEVComp = pAE_SetEVComp;
    handle->pAE_GetEVComp = pAE_GetEVComp;
    handle->pAE_GetExpMode = pAE_GetExpMode;
    handle->pAE_SetExpMode = pAE_SetExpMode;
    handle->pAE_GetManualExpo = pAE_GetManualExpo;
    handle->pAE_SetManualExpo = pAE_SetManualExpo;
    handle->pAE_GetManualExpoShort = pAE_GetManualExpoShort;
    handle->pAE_SetManualExpoShort = pAE_SetManualExpoShort;
    handle->pAE_Pause = pAE_Pause;
    handle->pAE_Resume = pAE_Resume;
    handle->pAE_GetSMState = pAE_GetSMState;
    handle->pAE_SetTarget = pAE_SetTarget;
    handle->pAE_GetTarget = pAE_GetTarget;
    handle->pAE_SetConvergeThd = pAE_SetConvergeThd;
    handle->pAE_GetConvergeThd = pAE_GetConvergeThd;
    handle->pAE_SetConvergeSpeed = pAE_SetConvergeSpeed;
    handle->pAE_GetConvergeSpeed = pAE_GetConvergeSpeed;
    handle->pAE_SetMinMaxShutterUS = pAE_SetMinMaxShutterUS;
    handle->pAE_GetMinMaxShutterUS = pAE_GetMinMaxShutterUS;
    handle->pAE_SetMinMaxAperture = pAE_SetMinMaxAperture;
    handle->pAE_GetMinMaxAperture = pAE_GetMinMaxAperture;
    handle->pAE_SetMaxGains = pAE_SetMaxGains;
    handle->pAE_GetMaxGains = pAE_GetMaxGains;
    handle->pAE_SetMinGains = pAE_SetMinGains;
    handle->pAE_GetMinGains = pAE_GetMinGains;
    handle->pAE_SetPlainExpTbl = pAE_SetPlainExpTbl;
    handle->pAE_GetPlainExpTbl = pAE_GetPlainExpTbl;
    handle->pAE_SetPlainShortExpTbl = pAE_SetPlainShortExpTbl;
    handle->pAE_GetPlainShortExpTbl = pAE_GetPlainShortExpTbl;
    handle->pAE_SetAEWinWgtType = pAE_SetAEWinWgtType;
    handle->pAE_GetAEWinWgtType = pAE_GetAEWinWgtType;
    handle->pAE_SetAEWinWgtTbl = pAE_SetAEWinWgtTbl;
    handle->pAE_GetAEWinWgtTbl = pAE_GetAEWinWgtTbl;
    handle->pAE_SetFlicker = pAE_SetFlicker;
    handle->pAE_GetFlicker = pAE_GetFlicker;
    handle->pAE_SetFlickerMode = pAE_SetFlickerMode;
    handle->pAE_GetFlickerMode = pAE_GetFlickerMode;
    handle->pAE_SetFlickerModeEX = pAE_SetFlickerModeEX;
    handle->pAE_GetFlickerModeEX = pAE_GetFlickerModeEX;
    handle->pAE_SetAEStrategy = pAE_SetAEStrategy;
    handle->pAE_GetAEStrategy = pAE_GetAEStrategy;
    handle->pAE_SetAEStrategyEX = pAE_SetAEStrategyEX;
    handle->pAE_GetAEStrategyEX = pAE_GetAEStrategyEX;
    handle->pAE_SetRGBIRAE = pAE_SetRGBIRAE;
    handle->pAE_GetRGBIRAE = pAE_GetRGBIRAE;
    handle->pAE_SetAeHdrRatio = pAE_SetAeHdrRatio;
    handle->pAE_GetAeHdrRatio = pAE_GetAeHdrRatio;
    handle->pAE_GetLumY = pAE_GetLumY;
    handle->pAE_GetAvgY = pAE_GetAvgY;
    handle->pAE_GetHist = pAE_GetHist;
    handle->pAE_GetCurLV = pAE_GetCurLV;
    handle->pAE_GetCurBV = pAE_GetCurBV;
    handle->pAE_GetCurExpo = pAE_GetCurExpo;
    handle->pAE_GetCurShortExpo = pAE_GetCurShortExpo;
    handle->pAE_SetStabilizerParam = pAE_SetStabilizerParam;
    handle->pAE_GetStabilizerParam = pAE_GetStabilizerParam;
}

void AE_InitParameters(cam_ae_handle_t *handle)
{
    int *piVar1;
    AE_EV_CONVERSION *pConv;
    AE_EV_CONVERSION *pConv_00;
    int iVar2;
    AE_APEX_EXPO *pAVar3;
    AE_APEX_EXPO *pAVar5;
    int iVar6;
    int iVar7;
    AE_APEX_EXPO *pAVar8;
    AE_APEX_EXPO *pAVar9;

    pConv = CamOsMemCalloc(1,0x24);
    pConv_00 = CamOsMemCalloc(1,0x24);
    (handle->strStrategyParam).u4BrightToneStrength = 0;
    (handle->strStrategyParam).u4BrightToneSensitivity = 0;
    (handle->strStrategyParam).u4DarkToneStrength = 0;
    (handle->strStrategyParam).u4DarkToneSensitivity = 0;
    (handle->strStrategyParam).u4AutoStrength = 0;
    (handle->strStrategyParam).u4AutoSensitivity = 0;
    (handle->strAEStat).strWins[1].NumX = 1;
    (handle->strAEStat).strWins[1].NumY = 1;
    handle->error_cnt = 0;
    handle->eScene = AE_SCENE_NONE;
    handle->u4NightSceneExtNum = 0;
    (handle->strAETimeBuffer).bEnable = MS_FALSE;
    (handle->strAETimeBuffer).u4StableY = 0x1d6;
    (handle->strAETimeBuffer).u4UnStableCount = 9;
    (handle->strAETimeBuffer).u4BrightYDiffThd = 0x1d6;
    (handle->strAETimeBuffer).u4UnStableBrightCountThd = 6;
    (handle->strAETimeBuffer).u4DarkYDiffThd = 0x1d6;
    (handle->strAETimeBuffer).u4UnStableDarkCountThd = 8;
    (handle->strAeHdr).i4Y[5] = 0;
    (handle->strAeHdr).u2NumOfPoints = 5;
    (handle->strAeHdr).i4Y[6] = 0;
    (handle->strAeHdr).i4Y[0] = 0x2800;
    (handle->strAeHdr).i4Y[1] = 0x2800;
    (handle->strAeHdr).i4Y[2] = 0x2800;
    (handle->strAeHdr).i4Y[3] = 0x2800;
    (handle->strAeHdr).i4Y[4] = 0x2800;
    (handle->strAeHdr).i4Y[7] = 0;
    (handle->strAeHdr).i4Y[8] = 0;
    (handle->strAeHdr).i4Y[9] = 0;
    (handle->strAeHdr).i4Y[10] = 0;
    (handle->strAeHdr).i4Y[0xb] = 0;
    (handle->strAeHdr).i4Y[0xc] = 0;
    (handle->strAeHdr).i4Y[0xd] = 0;
    (handle->strAeHdr).i4Y[0xe] = 0;
    (handle->EVLUT).i4Y[0] = 1;
    (handle->EVLUT).i4Y[7] = 0x87;
    (handle->EVLUT).i4Y[8] = 0xa0;
    (handle->EVLUT).i4Y[9] = 200;
    (handle->EVLUT).i4Y[10] = 0xe8;
    (handle->EVLUT).i4Y[0xb] = 0x109;
    (handle->EVLUT).i4Y[0xc] = 300;
    (handle->strAeHdr).i4Y[0xf] = 0;
    (handle->strAeHdr).i4X[0] = 0x400;
    (handle->EVLUT).i4X[0] = -0x18000;
    (handle->EVLUT).i4X[1] = -0x14000;
    (handle->strAeHdr).i4X[1] = 0x800;
    (handle->strAeHdr).i4X[5] = 0;
    (handle->strAeHdr).i4X[2] = 0x1000;
    (handle->strAeHdr).i4X[6] = 0;
    (handle->strAeHdr).i4X[3] = 0x2000;
    (handle->strAeHdr).i4X[7] = 0;
    (handle->strAeHdr).i4X[8] = 0;
    (handle->strAeHdr).i4X[9] = 0;
    (handle->strAeHdr).i4X[10] = 0;
    (handle->strAeHdr).i4X[0xb] = 0;
    (handle->strAeHdr).i4X[0xc] = 0;
    (handle->strAeHdr).i4X[0xd] = 0;
    (handle->strAeHdr).i4X[0xe] = 0;
    (handle->strAeHdr).i4X[0xf] = 0;
    (handle->EVLUT).u2NumOfPoints = 0xd;
    (handle->strAeHdr).i4X[4] = 0x4000;
    (handle->EVLUT).i4Y[1] = 3;
    (handle->EVLUT).i4Y[2] = 6;
    (handle->EVLUT).i4Y[3] = 0xc;
    (handle->EVLUT).i4Y[4] = 0x19;
    (handle->EVLUT).i4Y[5] = 0x32;
    (handle->EVLUT).i4Y[6] = 100;
    (handle->EVLUT).i4X[2] = -0x10000;
    handle->u4EVTargetx10 = 0x1d6;
    (handle->EVLUT).i4X[3] = -0xc000;
    (handle->EVLUT).i4X[6] = 0;
    (handle->EVLUT).i4X[4] = -0x8000;
    handle->u4CurYx10 = 0;
    (handle->EVLUT).i4X[5] = -0x4000;
    (handle->EVLUT).i4X[7] = 0x4000;
    (handle->EVLUT).i4X[8] = 0x8000;
    (handle->EVLUT).i4X[9] = 0xc000;
    (handle->EVLUT).i4X[10] = 0x10000;
    (handle->EVLUT).i4X[0xb] = 0x14000;
    (handle->EVLUT).i4X[0xc] = 0x18000;
    handle->bOneShot = MS_FALSE;
    handle->bUseDgain2CompBanding = MS_FALSE;
    handle->bForceReCal = MS_FALSE;
    handle->state = AE_SM_START;
    handle->eExpMode = AE_MODE_A;
    handle->u2IRFeedBakckRatio = 10000;
    handle->u2IRFeedBakckRatioPre = 10000;
    handle->u2IRFeedBakckRatioMinLimit = 0x9c4;
    handle->u2IRMaxLimit = 1000;
    (pConv->strPlainExpo).u4StdISO = 100;
    (pConv->strPlainExpo).u2FNumx10 = 0x10;
    (pConv->strPlainExpo).u4LVx10 = 100;
    (pConv->strPlainExpo).u4ExpoUSec = 0x208d;
    AE_Plain2Apex(pConv);
    pAVar3 = &handle->strCurExpo;
    pAVar5 = &pConv->strApexExpo;
    do
    {
        piVar1 = &pAVar5->i4SSVxBASE;
        pAVar3->i4TVxBASE = pAVar5->i4TVxBASE;
        pAVar3 = (AE_APEX_EXPO *)&pAVar3->i4SSVxBASE;
        pAVar5 = (AE_APEX_EXPO *)piVar1;
    } while ((AE_EV_CONVERSION *)piVar1 != pConv + 1);
    (pConv_00->strPlainExpo).u2FNumx10 = 0x10;
    (pConv_00->strPlainExpo).u4ExpoUSec = 0x341;
    (pConv_00->strPlainExpo).u4StdISO = 100;
    (pConv_00->strPlainExpo).u4LVx10 = 100;
    AE_Plain2Apex(pConv_00);
    (handle->strTargetWeightingByLinearityLUT).u2NumOfPoints = 4;
    (handle->strTargetWeightingByLinearityLUT).i4Y[0] = 0x400;
    (handle->strTargetWeightingByLinearityLUT).i4Y[1] = 0x400;
    (handle->strTargetWeightingByLinearityLUT).i4Y[2] = 0x400;
    (handle->strTargetWeightingByLinearityLUT).i4Y[3] = 0x400;
    (handle->strTargetWeightingByLinearityLUT).i4X[0] = 0;
    (handle->strTargetWeightingByLinearityLUT).i4X[1] = 0x400;
    (handle->strTargetWeightingByLinearityLUT).i4X[2] = 0x800;
    (handle->strTargetWeightingByLinearityLUT).i4X[3] = 0x1000;
    (handle->strStrategyEx).strParam.bEnable = MS_FALSE;
    (handle->strStrategyEx).strParam.eMode = AE_STGY_MODE_TARGET;
    (handle->strStrategyEx).strParam.ePriority = AE_STGY_PRIORITY_BRIGHTTONE;
    (handle->strStrategyEx).strParam.strBTThdY.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strBTThdY.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strBTThdY.i4Y[0] = 0x8c;
    (handle->strStrategyEx).strParam.strBTPercentx10.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strBTPercentx10.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strBTPercentx10.i4Y[0] = 0x46;
    (handle->strStrategyEx).strParam.strBTTargetx10.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strBTTargetx10.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strBTTargetx10.i4Y[0] = 0x640;
    (handle->strStrategyEx).strParam.strLowerBound.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strLowerBound.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strLowerBound.i4Y[0] = 0;
    (handle->strStrategyEx).strParam.strDTThdY.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strDTThdY.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strDTThdY.i4Y[0] = 5;
    (handle->strStrategyEx).strParam.strDTPercentx10.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strDTPercentx10.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strDTPercentx10.i4Y[0] = 0x32;
    (handle->strStrategyEx).strParam.strDTTargetx10.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strDTTargetx10.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strDTTargetx10.i4Y[0] = 10;
    (handle->strStrategyEx).strParam.strUpperBound.u2NumOfPoints = 1;
    (handle->strStrategyEx).strParam.strUpperBound.i4X[0] = 0;
    (handle->strStrategyEx).strParam.strUpperBound.i4Y[0] = 0;
    (handle->strStrategyEx).strInfo.u2GMBlendRatio = 0x200;
    (handle->strStrategyEx).strInfo.u2UpperLimitTargetx10 = 0;
    (handle->strStrategyEx).strInfo.u2LowerLimitTargetx10 = 0;
    (handle->strStrategyEx).strInfo.u2BTCntPcntx10 = 0;
    (handle->strStrategyEx).strInfo.u2DTCntPcntx10 = 0;
    (handle->strStrategyEx).strInfo.u2BTYx10 = 0;
    (handle->strStrategyEx).strInfo.u2DTYx10 = 0;
    (handle->strStrategyEx).u2MaxOffsetDown = 0;
    (handle->strStrategyEx).u2MaxOffsetUp = 0;
    handle->u2GMBlendRatioBuffer[0] = 0x200;
    handle->u2GMBlendRatioBuffer[1] = 0x200;
    handle->u2GMBlendRatioBuffer[2] = 0x200;
    handle->u2GMBlendRatioBuffer[3] = 0x200;
    (handle->strStrategyBTDT).strBrightTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    (handle->strStrategyBTDT).strBrightTone.eStartPoint = AE_TONE_BRIGHT;
    (handle->strStrategyBTDT).strBrightTone.bSkip = MS_FALSE;
    (handle->strStrategyBTDT).strBrightTone.u4SkipPcentx10 = 0;
    (handle->strStrategyBTDT).u4BTStrength = 0;
    (handle->strStrategyBTDT).u4BTSensitivity = 0;
    (handle->strStrategyBTDT).strDarkTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    (handle->strStrategyBTDT).strDarkTone.eStartPoint = AE_TONE_DARK;
    (handle->strStrategyBTDT).strDarkTone.bSkip = MS_FALSE;
    (handle->strStrategyBTDT).strDarkTone.u4SkipPcentx10 = 0;
    (handle->strStrategyBTDT).u4DTStrength = 0;
    (handle->strStrategyBTDT).u4DTSensitivity = 0;
    (handle->strToneBalance).strBrightTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    (handle->strToneBalance).strBrightTone.eStartPoint = AE_TONE_BRIGHT;
    (handle->strToneBalance).strBrightTone.bSkip = MS_FALSE;
    (handle->strToneBalance).strBrightTone.u4SkipPcentx10 = 0;
    (handle->strToneBalance).strMidDarkToneLimit.eHistOp = AE_HIST_OP_ACC_PCENT;
    (handle->strToneBalance).strMidDarkToneLimit.eStartPoint = AE_TONE_BRIGHT;
    (handle->strToneBalance).strMidDarkToneLimit.bSkip = MS_FALSE;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.u2NumOfPoints = 3;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.i4Y[0] = 500;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.i4Y[1] = 500;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.i4Y[2] = 500;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.i4X[0] = -0x8000;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.i4X[1] = 0x10000;
    (handle->strToneBalance).strMidDarkToneLimit.strTotalPcentByLUT.i4X[2] = 0x1c000;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.u2NumOfPoints = 3;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.i4Y[0] = 0x5a0;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.i4Y[1] = 0x5dc;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.i4Y[2] = 0x60e;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.i4X[0] = -0x8000;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.i4X[1] = 0x10000;
    (handle->strToneBalance).strMidDarkToneLimit.strTargetByLUT.i4X[2] = 0x20000;
    (handle->strToneBalance).strMidDarkToneLimit.u4SkipPcentx10 = 0;
    (handle->strToneBalance).strMidTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    (handle->strToneBalance).strMidTone.eStartPoint = AE_TONE_BRIGHT;
    (handle->strToneBalance).strMidTone.bSkip = MS_TRUE;
    (handle->strToneBalance).strMidTone.u4SkipPcentx10 = 0;
    (handle->strToneBalance).strDarkTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    (handle->strToneBalance).strDarkTone.eStartPoint = AE_TONE_DARK;
    (handle->strToneBalance).strDarkTone.bSkip = MS_FALSE;
    (handle->strToneBalance).strDarkTone.u4SkipPcentx10 = 0;
    (handle->strExpoVal).u4HWSensorMaxGain = 0x4e2000;
    (handle->strExpoVal).u4HWISPMaxGain = 0x3ffff;
    (handle->strExpoVal).u4HWSensorMaxUS = 1000000000;
    (handle->strExpoVal).u2HWSensorMinUS = 1;
    (handle->strExpoVal).u4SensorUSec = 0x8235;
    (handle->strExpoVal).u2HWSensorMinGain = 0x400;
    (handle->strExpoVal).u4ShutterStepGain = 0x400;
    (handle->strExpoVal).u4ISPGain = 0x400;
    (handle->strExpoVal).u4SensorGain = 0x400;
    (handle->strExpoVal).u4PrevSensorGain = 0x400;
    (handle->strExpoVal).u4PrevSensorUSec = 0x8235;
    (handle->strExpoVal).u4MaxShutter = 250000;
    (handle->strExpoValShort).u4SensorUSec = 0x8235;
    (handle->strExpoValShort).u4PrevSensorUSec = 0x8235;
    (handle->strExpoVal).u4MaxISPGain = 0x3fff;
    (handle->strExpoValShort).u4HWSensorMaxUS = 1000000000;
    (handle->strExpoValShort).u4MaxISPGain = 0x3fff;
    (handle->strExpoValShort).u4MaxShutter = 250000;
    (handle->strExpoVal).u2Fnx10 = 0x10;
    (handle->strExpoVal).u2MinISPGain = 0x400;
    (handle->strExpoVal).u2MinSensorGain = 0x400;
    (handle->strExpoVal).u4MaxSensorGain = 0x100000;
    (handle->strExpoVal).u2MinShutter = 1;
    (handle->strExpoVal).u2HWMinAperture = 0x10;
    (handle->strExpoVal).u2HWMaxAperture = 0x10;
    (handle->strExpoVal).bLimited = MS_FALSE;
    (handle->strExpoValShort).u2HWSensorMinUS = 1;
    (handle->strExpoValShort).u2HWSensorMinGain = 0x400;
    (handle->strExpoValShort).u4HWSensorMaxGain = 0x4e2000;
    (handle->strExpoValShort).u4HWISPMaxGain = 0x3ffff;
    (handle->strExpoValShort).u4ShutterStepGain = 0x400;
    (handle->strExpoValShort).u4ISPGain = 0x400;
    (handle->strExpoValShort).u4SensorGain = 0x400;
    (handle->strExpoValShort).u4PrevSensorGain = 0x400;
    (handle->strExpoValShort).u2Fnx10 = 0x10;
    (handle->strExpoValShort).u2MinISPGain = 0x400;
    (handle->strExpoValShort).u2MinSensorGain = 0x400;
    (handle->strExpoValShort).u4MaxSensorGain = 0x100000;
    (handle->strExpoValShort).u2MinShutter = 1;
    (handle->strExpoValShort).u2HWMinAperture = 0x10;
    (handle->strExpoValShort).u2HWMaxAperture = 0x10;
    (handle->strExpoValShort).bLimited = MS_FALSE;
    AE_GetParamFromCfg(handle);
    (handle->strFlickerEx).strParam.uAmpSensitivity = 30;
    (handle->strFlickerEx).strParam.uScoreThd = '2';
    (handle->strFlickerEx).u2Score = 0x32;
    (handle->strFlickerEx).uPeriod = 5;
    (handle->strFlickerEx).strParam.uValidTimesThd = 2;
    (handle->strFlickerEx).strParam.bEnable = MS_FALSE;
    handle->u4SceneTargetx10 = handle->u4Targetx10;
    (handle->strFlickerEx).strParam.enOpType = OP_TYP_MANUAL;
    (handle->strFlickerEx).strParam.uRefreshCycles = 3;
    (handle->strFlickerEx).strParam.eFlickerType = AE_FLICKER_DETECT_60HZ;
    (handle->strFlickerEx).bWaitingEffective = 0;
    (handle->strFlickerEx).bScoreEffective = 0;
    (handle->strFlickerEx).bShowMessage = 0;
    (handle->strFlickerEx).u4FlickerCnt = 0;
    (handle->strFlickerEx).u4SamplingAvg = 0;
    (handle->strFlickerEx).u4ValidTimes = 0;
    (handle->strFlickerEx).uCycleCnt = 0;
    (handle->strFlickerEx).u2DetectedCnt = 0;
    (handle->strFlickerEx).uPreFps = 0;
    handle->SyncFrameCnt = 0;
    handle->bStable = 0;
    handle->u4StableCnt = 0;
    handle->bConverged = 0;
    handle->bReachBoundary = 0;
    (handle->strStabilizer).strParam.bEnable = MS_FALSE;
    (handle->strStabilizer).strParam.u2DiffThd = 2;
    (handle->strStabilizer).strParam.u2Percent = 0x19;
    (handle->strStabilizer).strInfo.eMDState = eMD_GLOBAL_MOTION;
    (handle->strStabilizer).strInfo.u2TriggerCnt = 0x400;
    for (iVar2 = 0; iVar2 < 0x400; iVar2++)
        (handle->strStabilizer).strInfo.strRefAEStatis[iVar2].uAvgY = 0;
    (handle->user_setting).u4EVCompGrad = handle->u4EVCompGrad;
    (handle->user_setting).i4EVComp = handle->i4EVComp;
    memcpy(&(handle->user_setting).strConvRatio,&handle->strConvRatio,0x84);
    (handle->user_setting).u2ConvIntoStableThd = handle->u2ConvIntoStableThd;
    (handle->user_setting).u2ConvOutStableThd = handle->u2ConvOutStableThd;
    memcpy(&(handle->user_setting).strStrategyParam,&handle->strStrategyParam,0x128);
    (handle->user_setting).eFlicker = handle->eFlicker;
    (handle->user_setting).eFlickerMode = handle->eFlickerMode;
    (handle->user_setting).strFlickerEx.bEnable = MS_FALSE;
    (handle->user_setting).strFlickerEx.enOpType = OP_TYP_MANUAL;
    (handle->user_setting).strFlickerEx.uAmpSensitivity = 'F';
    (handle->user_setting).strFlickerEx.uScoreThd = '2';
    (handle->user_setting).strFlickerEx.uRefreshCycles = 3;
    (handle->user_setting).strFlickerEx.uValidTimesThd = 2;
    (handle->user_setting).strFlickerEx.eFlickerType = AE_FLICKER_DETECT_60HZ;
    (handle->user_setting).strPlainExpo.u2FNx10 = 0x10;
    (handle->user_setting).strPlainExpo.u4SensorGain = 0x400;
    (handle->user_setting).strPlainExpo.u4ISPGain = 0x400;
    (handle->user_setting).strPlainExpo.u4USec = 10000;
    (handle->user_setting).strPlainExpoShort.u2FNx10 = 0x10;
    (handle->user_setting).strPlainExpoShort.u4SensorGain = 0x400;
    (handle->user_setting).strPlainExpoShort.u4ISPGain = 0x400;
    (handle->user_setting).strPlainExpoShort.u4USec = 10000;
    pAVar9 = &(handle->user_setting).strApexExpo;
    pAVar3 = pAVar9;
    pAVar5 = &pConv->strApexExpo;
    do
    {
        piVar1 = &pAVar5->i4SSVxBASE;
        pAVar3->i4TVxBASE = pAVar5->i4TVxBASE;
        pAVar3 = (AE_APEX_EXPO *)&pAVar3->i4SSVxBASE;
        pAVar5 = (AE_APEX_EXPO *)piVar1;
    } while ((AE_EV_CONVERSION *)piVar1 != pConv + 1);
    pAVar8 = &(handle->user_setting).strApexExpoShort;
    pAVar3 = pAVar8;
    pAVar5 = &pConv_00->strApexExpo;
    do
    {
        piVar1 = &pAVar5->i4SSVxBASE;
        pAVar3->i4TVxBASE = pAVar5->i4TVxBASE;
        pAVar3 = (AE_APEX_EXPO *)&pAVar3->i4SSVxBASE;
        pAVar5 = (AE_APEX_EXPO *)piVar1;
    } while ((AE_EV_CONVERSION *)piVar1 != pConv_00 + 1);
    AE_InitBV(handle);
    iVar2 = (handle->user_setting).strApexExpo.i4SSVxBASE;
    iVar7 = (handle->user_setting).strApexExpo.i4DSVxBASE;
    iVar6 = (handle->user_setting).strApexExpo.i4AVxBASE;
    (handle->strManualExp).i4TVxBASE = pAVar9->i4TVxBASE;
    (handle->strManualExp).i4SSVxBASE = iVar2;
    (handle->strManualExp).i4DSVxBASE = iVar7;
    (handle->strManualExp).i4AVxBASE = iVar6;
    (handle->strManualExp).i4BVxBASE = (handle->user_setting).strApexExpo.i4BVxBASE;
    iVar2 = (handle->user_setting).strApexExpoShort.i4SSVxBASE;
    iVar7 = (handle->user_setting).strApexExpoShort.i4DSVxBASE;
    iVar6 = (handle->user_setting).strApexExpoShort.i4AVxBASE;
    (handle->strManualExpShort).i4TVxBASE = pAVar8->i4TVxBASE;
    (handle->strManualExpShort).i4SSVxBASE = iVar2;
    (handle->strManualExpShort).i4DSVxBASE = iVar7;
    (handle->strManualExpShort).i4AVxBASE = iVar6;
    (handle->strManualExpShort).i4BVxBASE = (handle->user_setting).strApexExpoShort.i4BVxBASE;
    (handle->user_setting).eWinWght = (handle->strAEStat).eWinWght;
    (handle->user_setting).eChangeWinWght = AE_WGT_END;
    memcpy((handle->user_setting).uWghts,handle->uWghts,0x400);
    memcpy((handle->user_setting).uWghts + 1,handle->uWghts + 1,0x400);
    memcpy((handle->user_setting).uWghts + 2,handle->uWghts + 2,0x400);
    handle->user_setting_changed = MS_FALSE;
    (handle->user_setting).eExpMode = AE_MODE_A;
    handle->bAutoFlickerFrequencyDetection = MS_FALSE;
    (handle->user_setting).strRGBIRAE.bEnable = MS_FALSE;
    (handle->user_setting).strRGBIRAE.u16MaxYWithIR = handle->u2IRMaxLimit;
    (handle->user_setting).strRGBIRAE.u16MinISPGainCompRatio = handle->u2IRFeedBakckRatioMinLimit;
    (handle->user_setting).strStbParam.bEnable = (handle->strStabilizer).strParam.bEnable;
    (handle->user_setting).strStbParam.u2DiffThd = (handle->strStabilizer).strParam.u2DiffThd;
    (handle->user_setting).strStbParam.u2Percent = (handle->strStabilizer).strParam.u2Percent;
    memcpy(&(handle->user_setting).strStrategyExParam,&handle->strStrategyEx,0x42c);
    if (pConv != NULL)
        CamOsMemRelease(pConv);
    if (pConv_00 != NULL)
    {
        CamOsMemRelease(pConv_00);
        return;
    }
}

void AE_InitBV(cam_ae_handle_t *handle)
{
    u32 uVar1;
    u32 uVar2;
    int iVar3;

    uVar1 = GAIN2SVXBASE((handle->strExpoVal).u4SensorGain);
    (handle->strExpoVal).u4PrevSensorGain = uVar1;
    uVar2 = USEC2TVXBASE((handle->strExpoVal).u4SensorUSec);
    handle->u4CurLVx10 = 0;
    (handle->strExpoVal).u4PrevSensorUSec = uVar2;
    iVar3 = (Log2LumxBASE[(handle->strExpoVal).u2Fnx10] + -0xd49a) * 2;
    (handle->strCurExpo).i4AVxBASE = iVar3;
    (handle->strCurExpo).i4TVxBASE = uVar2;
    (handle->strCurExpo).i4SSVxBASE = uVar1;
    (handle->strCurExpo).i4DSVxBASE = 0;
    (handle->strCurExpo).i4BVxBASE = (iVar3 + uVar2) - uVar1;
}

int AE_GetParamFromCfg(cam_ae_handle_t *handle)
{
    AE_EXPO_TBL *strPlainExpoTbl;

    strPlainExpoTbl = CamOsMemCalloc(1,0x198);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_HIST_TYPE,&handle->eHistType);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CALI_AVOFFSET,&(handle->strCaliData).i4AVOffset );
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CALI_BVOFFSET,&(handle->strCaliData).i4BVOffset );
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CALI_ISO100GAIN,&handle->strCaliData);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CALI_MINISO,&(handle->strCaliData).u4MinISO);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DEFAULT_TARGET,&handle->u4Targetx10);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_TARGET_LUT_NUM,&handle->strTargetLut);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_TARGET_LUT_Y,(handle->strTargetLut).i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_TARGET_LUT_X,(handle->strTargetLut).i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_INIT_SHUTTER,&handle->u4InitShutter);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_INIT_GAIN,&handle->u4InitGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_INIT_FNUM,&handle->u4InitFNum);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MIN_FPS,&handle->u4CurFPS);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_SHUTTER_COMP_GAIN,&handle->eShutterCompGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_METERING_TYPE,&(handle->strAEStat).eWinWght);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_FLICKER_MODE,&handle->eFlickerMode);
    handle->eFlickerMode = AE_FLICKER_DISABLE;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_FLICKER,&handle->eFlicker);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_EVCOMP_GRAD,&handle->u4EVCompGrad);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_EVCOMP,&handle->i4EVComp);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CONV_RATIO_NUM,&handle->strConvRatio);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CONV_RATIO_Y,(handle->strConvRatio).i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CONV_RATIO_X,(handle->strConvRatio).i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CONV_INTO_STABLE_THD, &handle->u2ConvIntoStableThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_CONV_OUT_STABLE_THD,&handle->u2ConvOutStableThd );
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_WIN_X_NUM,(handle->strAEStat).strWins);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_WIN_Y_NUM,&(handle->strAEStat).strWins[0].NumY) ;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_EXPO_TBL_NUM,strPlainExpoTbl);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_EXPO_TBL,strPlainExpoTbl->ExpoTbl);
    pAE_SetPlainExpTbl(handle,strPlainExpoTbl);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_HDR_SHORT_EXPO_TBL_NUM,strPlainExpoTbl);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_HDR_SHORT_EXPO_TBL,strPlainExpoTbl->ExpoTbl);
    pAE_SetPlainShortExpTbl(handle,strPlainExpoTbl);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_WEIGHTING_TBL,handle->uWghts);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_BT_NUM,&handle->strSceneDR);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_BT_PCENT_Y, (handle->strSceneDR).strBrightPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_BT_PCENT_X, (handle->strSceneDR).strBrightPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_DT_NUM, &(handle->strSceneDR).strDarkPcentByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_DT_PCENT_Y, (handle->strSceneDR).strDarkPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_DT_PCENT_X, (handle->strSceneDR).strDarkPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_BT_SORTY_WT, &(handle->strSceneDR).u4BTSortBlockYWeighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_DR_DT_SORTY_WT, &(handle->strSceneDR).u4DTSortBlockYWeighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY,&handle->strStrategyParam);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_WEIGHTING, &(handle->strStrategyParam).u4Weighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_UPPER_NUM, &(handle->strStrategyParam).strUpperBound);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_UPPER_Y, (handle->strStrategyParam).strUpperBound.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_UPPER_X, (handle->strStrategyParam).strUpperBound.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_LOWER_NUM, &(handle->strStrategyParam).strLowerBound);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_LOWER_Y, (handle->strStrategyParam).strLowerBound.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STRATEGY_LOWER_X, (handle->strStrategyParam).strLowerBound.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_ENABLE_STRETCH,&handle->strToneBalance);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_BT_PCENT_NUM, &(handle->strStrategyBTDT).strBrightTone.strTotalPcentByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_BT_PCENT_Y, (handle->strStrategyBTDT).strBrightTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_BT_PCENT_X, (handle->strStrategyBTDT).strBrightTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_BT_TARGET_NUM, &(handle->strStrategyBTDT).strBrightTone.strTargetByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_BT_TARGET_Y, (handle->strStrategyBTDT).strBrightTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_BT_TARGET_X, (handle->strStrategyBTDT).strBrightTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_PCENT_NUM, &(handle->strToneBalance).strBrightTone.strTotalPcentByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_PCENT_Y, (handle->strToneBalance).strBrightTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_PCENT_X, (handle->strToneBalance).strBrightTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_TARGET_NUM, &(handle->strToneBalance).strBrightTone.strTargetByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_TARGET_Y, (handle->strToneBalance).strBrightTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_TARGET_X, (handle->strToneBalance).strBrightTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_TARGETBYBV_NUM, &(handle->strToneBalance).strBTTargetByBV);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_TARGETBYBV_Y, (handle->strToneBalance).strBTTargetByBV.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_TARGETBYBV_X, (handle->strToneBalance).strBTTargetByBV.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_BLKYWGHT_NUM, &(handle->strToneBalance).strBTBYWghtLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_BLKYWGHT_Y, (handle->strToneBalance).strBTBYWghtLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_BLKYWGHT_X, (handle->strToneBalance).strBTBYWghtLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_BT_SORTY_WT, &(handle->strToneBalance).u4BTBlockYWeighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_MT_PCENT_NUM, &(handle->strToneBalance).strMidTone.strTotalPcentByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_MT_PCENT_Y, (handle->strToneBalance).strMidTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_MT_PCENT_X, (handle->strToneBalance).strMidTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_MT_TARGET_NUM, &(handle->strToneBalance).strMidTone.strTargetByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_MT_TARGET_Y, (handle->strToneBalance).strMidTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_MT_TARGET_X, (handle->strToneBalance).strMidTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_DT_PCENT_NUM, &(handle->strStrategyBTDT).strDarkTone.strTotalPcentByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_DT_PCENT_Y, (handle->strStrategyBTDT).strDarkTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_DT_PCENT_X, (handle->strStrategyBTDT).strDarkTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_DT_TARGET_NUM, &(handle->strStrategyBTDT).strDarkTone.strTargetByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_DT_TARGET_Y, (handle->strStrategyBTDT).strDarkTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_STGY_DT_TARGET_X, (handle->strStrategyBTDT).strDarkTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_PCENT_NUM, &(handle->strToneBalance).strDarkTone.strTotalPcentByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_PCENT_Y, (handle->strToneBalance).strDarkTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_PCENT_X, (handle->strToneBalance).strDarkTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_TARGET_NUM, &(handle->strToneBalance).strDarkTone.strTargetByLUT);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_TARGET_Y, (handle->strToneBalance).strDarkTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_TARGET_X, (handle->strToneBalance).strDarkTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AE_MAIN_DT_SORTY_WT, &(handle->strToneBalance).u4DTBlockYWeighting);
    if (strPlainExpoTbl != NULL)
    {
        CamOsMemRelease(strPlainExpoTbl);
    }
    handle->bForceReCal = MS_TRUE;
    return 0;
}

int AE_Plain2Apex(AE_EV_CONVERSION *pConv)
{
    MS_U32 FNum = pConv->strPlainExpo.u2FNumx10;
    MS_U32 Usec = pConv->strPlainExpo.u4ExpoUSec;
    MS_U32 ISO = pConv->strPlainExpo.u4StdISO;
    MS_U32 LV = pConv->strPlainExpo.u4LVx10;
    MS_S32 i4AVxBASE = (Log2LumxBASE[FNum] - Log2LumxBASE[10]) * 2;
    MS_S32 i4TVxBASE = USEC2TVXBASE(Usec);
    MS_S32 i4SVxBASE = ISO2SVXBASE(ISO);
    MS_S32 i4BVxBASE = (LV * 16384 + 5) / 10 - 0x14000;

    pConv->strApexExpo.i4AVxBASE = i4AVxBASE;
    pConv->strApexExpo.i4TVxBASE = i4TVxBASE;
    pConv->strApexExpo.i4SSVxBASE = i4SVxBASE;
    pConv->strApexExpo.i4DSVxBASE = 0;
    pConv->strApexExpo.i4BVxBASE = i4BVxBASE;
    return 0;
}

int AE_Apex2Plain(AE_EV_CONV *pConv)
{
    u16 uVar1;
    int iVar2;
    int iVar3;
    u32 uVar4;

    uVar4 = (pConv->strApexExpo).i4TVxBASE;
    iVar3 = (pConv->strApexExpo).i4BVxBASE;
    uVar1 = AVXBASE2FNX10((pConv->strApexExpo).i4AVxBASE);
    (pConv->strPlainExpo).u2FNumx10 = uVar1;
    uVar4 = TV2USEC(uVar4);
    iVar3 = (iVar3 + 0x14000) * 10;
    iVar2 = iVar3 + 0x2000;
    if (iVar2 < 0)
    {
        iVar2 = iVar3 + 0x5fff;
    }
    (pConv->strPlainExpo).u4LVx10 = iVar2 >> 0xe;
    (pConv->strPlainExpo).u4ExpoUSec = uVar4;
    return 0;
}

int AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pCusTbl)
{
    MS_U32 MVar1;
    MS_U32 MVar2;
    MS_U32 MVar3;
    MS_S32 MVar4;
    MS_S32 MVar5;
    MS_S32 MVar6;
    int iVar7;
    u32 uVar8;
    AE_APEX_EXPO *pAVar9;
    AE_EXPO_POINT *pAVar10;
    int iVar11;

    uVar8 = pCusTbl->u2NumPoints;
    if (pApexTbl != NULL && pCusTbl != NULL && uVar8 != 0)
    {
        pApexTbl->u2NumPoints = pCusTbl->u2NumPoints;
        iVar11 = 0;
        pAVar9 = pApexTbl->Points;
        pAVar10 = pCusTbl->ExpoTbl;
        while ( true )
        {
            if (pCusTbl->u2NumPoints <= iVar11)
                break;
            iVar11 = iVar11 + 1;
            iVar7 = (Log2LumxBASE[pAVar10->u2FNumx10] + -0xd49a) * 2;
            pAVar9->i4AVxBASE = iVar7;
            MVar1 = USEC2TVXBASE(pAVar10->u4USec);
            pAVar9->i4TVxBASE = MVar1;
            MVar2 = GAIN2SVXBASE(pAVar10->u4SensorGain);
            pAVar9->i4SSVxBASE = MVar2;
            MVar3 = GAIN2SVXBASE(pAVar10->u4TotalGain);
            pAVar9->i4DSVxBASE = MVar3 - MVar2;
            pAVar9->i4BVxBASE = (MVar1 + iVar7) - MVar3;
            pAVar9 = pAVar9 + 1;
            pAVar10 = pAVar10 + 1;
        }
        MVar4 = pApexTbl->Points[uVar8 - 1].i4SSVxBASE;
        MVar5 = pApexTbl->Points[uVar8 - 1].i4DSVxBASE;
        MVar6 = pApexTbl->Points[uVar8 - 1].i4AVxBASE;
        (pApexTbl->MinBV).i4TVxBASE = pApexTbl->Points[uVar8 - 1].i4TVxBASE;
        (pApexTbl->MinBV).i4SSVxBASE = MVar4;
        (pApexTbl->MinBV).i4DSVxBASE = MVar5;
        (pApexTbl->MinBV).i4AVxBASE = MVar6;
        (pApexTbl->MinBV).i4BVxBASE = pApexTbl->Points[uVar8 - 1].i4BVxBASE;
        MVar4 = pApexTbl->Points[0].i4SSVxBASE;
        MVar5 = pApexTbl->Points[0].i4DSVxBASE;
        MVar6 = pApexTbl->Points[0].i4AVxBASE;
        (pApexTbl->MaxBV).i4TVxBASE = pApexTbl->Points[0].i4TVxBASE;
        (pApexTbl->MaxBV).i4SSVxBASE = MVar4;
        (pApexTbl->MaxBV).i4DSVxBASE = MVar5;
        (pApexTbl->MaxBV).i4AVxBASE = MVar6;
        MVar4 = 0;
        (pApexTbl->MaxBV).i4BVxBASE = pApexTbl->Points[0].i4BVxBASE;
        return MVar4;
    }
    CamOsPrintf("[%s] NULL pointer: Apex = 0x%08x, Cus = 0x%08x, u2NumPoints = %hu\n", __FUNCTION__, pApexTbl, pCusTbl, uVar8);
    return -1;
}

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param)
{
    int i;
    AE_WIN win0, win1;
    cam_ae_handle_t *handle = (cam_ae_handle_t *)CamOsMemCalloc(1, sizeof(cam_ae_handle_t));

    handle->AeInitParameter = init_param;
    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    handle->isp_dbg_buf_handle = CfgHandle;

    AE_InitFuncPtr(handle);
    AE_InitParameters(handle);

    handle->strExpoVal.u2HWSensorMinUS = handle->AeInitParameter->shutter_min;
    handle->strExpoVal.u4HWSensorMaxUS = handle->AeInitParameter->shutter_max;
    handle->strExpoVal.u2HWSensorMinGain = handle->AeInitParameter->sensor_gain_min;
    handle->strExpoVal.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gain_max;
    handle->strExpoVal.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strExpoVal.u4HWSensorShutterStepNS = handle->AeInitParameter->shutter_step;

    handle->strExpoValShort.u2HWSensorMinUS = handle->AeInitParameter->shutterHDRShort_min;
    handle->strExpoValShort.u4HWSensorMaxUS = handle->AeInitParameter->shutterHDRShort_max;
    handle->strExpoValShort.u2HWSensorMinGain = handle->AeInitParameter->sensor_gainHDRShort_min;
    handle->strExpoValShort.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gainHDRShort_max;
    handle->strExpoValShort.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strExpoValShort.u4HWSensorShutterStepNS = handle->AeInitParameter->shutterHDRShort_step;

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
        u16 NumTotal = handle->strAEStat.strWins[i].NumX * handle->strAEStat.strWins[i].NumY;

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
    }

    handle->pAE_SetNthWin(handle, 0, win0);
    handle->pAE_SetNthWin(handle, 1, win1);

    handle->AeOutputParameter->Change = 1;
    handle->AeOutputParameter->IspGain = 1024;
    handle->AeOutputParameter->SensorGain = 1024;
    handle->AeOutputParameter->Shutter = 25000;
    handle->AeOutputParameter->IspGainHDR = 1024;
    handle->AeOutputParameter->SensorGainHDR = 1024;
    handle->AeOutputParameter->ShutterHDR = 8333;
    handle->AeOutputParameter->i4BVx16384 = handle->i4CurBV;
    handle->AeOutputParameter->CurYx10 = handle->u4CurYx10;
    handle->AeOutputParameter->AvgYx10 = handle->u4AvgYx10;
    handle->AeOutputParameter->SceneTargetx10 = handle->u4SceneTargetx10;
    handle->AeOutputParameter->IsStable = handle->bStable;
    handle->AeOutputParameter->HistMaxY = handle->uHistMaxY;
    handle->AeOutputParameter->AeHdr_Num_BV[0] = handle->strAeHdr.u2NumOfPoints;
    for (i = 1; i < 17; i++)
    {
        handle->AeOutputParameter->AeHdr_Num_BV[i] = handle->strAeHdr.i4X[i - 1];
    }

    return handle;
}

int AeRelease(AeHandle Handle)
{
    MS_U8 i;
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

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

    if (ae_handle != NULL)
        CamOsMemRelease(ae_handle);
return 0;
}

int AE_MotionDetection(cam_ae_handle_t *handle)
{
    u16 uVar1;
    AeInput_t *pAVar2;
    int iVar3;
    u32 uVar4;
    int iVar5;
    u16 *puVar6;

    if ((handle->strStabilizer).strParam.bEnable == MS_TRUE)
    {
        (handle->strStabilizer).strInfo.u2TriggerCnt = 0;
        pAVar2 = handle->AeInputParameter;
        puVar6 = &(handle->strStabilizer).strInfo.u2TriggerCnt;
        iVar3 = 0;
        do
        {
            iVar5 = iVar3 + 4;
            uVar4 = (u32)(&pAVar2->avgs->y)[iVar3] - (u32)(&(handle->strStabilizer).strInfo.strRefAEStatis[0].uAvgY)[iVar3];
            if ((int)uVar4 < 0)
            {
                uVar4 = -uVar4;
            }
            if ((u32)(handle->strStabilizer).strParam.u2DiffThd < (uVar4 & 0xffff))
            {
                *puVar6 = *puVar6 + 1;
            }
            iVar3 = iVar5;
        } while (iVar5 != 0x1000);
        uVar1 = (handle->strStabilizer).strInfo.u2TriggerCnt;
        iVar3 = ((int)((u32)(handle->strStabilizer).strParam.u2Percent << 10) / (int)(100));
        (handle->strStabilizer).strInfo.eMDState = (u32)(iVar3 < (int)(u32)uVar1);
    }
    return 0;
}

int AE_ProcessAPI(cam_ae_handle_t *handle)
{
    AE_AUTO_FLICKER_SETTING *pAVar1;
    AE_APEX_EXPO *pAVar2;
    AE_FLICKER_DETECT_TYPE_t *pAVar3;
    int *piVar5;
    AE_APEX_EXPO *pAVar6;
    OP_TYPE *pOVar4;

    if (handle->user_setting_changed == MS_TRUE)
    {
        handle->u4EVCompGrad = (handle->user_setting).u4EVCompGrad;
        handle->i4EVComp = (handle->user_setting).i4EVComp;
        handle->eExpMode = (handle->user_setting).eExpMode;
        memcpy(&handle->strConvRatio,&(handle->user_setting).strConvRatio,0x84);
        handle->u2ConvIntoStableThd = (handle->user_setting).u2ConvIntoStableThd;
        handle->u2ConvOutStableThd = (handle->user_setting).u2ConvOutStableThd;
        pAVar1 = &handle->strFlickerEx;
        pAVar3 = &(handle->user_setting).strFlickerEx;
        do
        {
            pOVar4 = &pAVar3->enOpType;
            (pAVar1->strParam).bEnable = pAVar3->bEnable;
            pAVar1 = (AE_AUTO_FLICKER_SETTING *)&(pAVar1->strParam).enOpType;
            pAVar3 = (AE_FLICKER_DETECT_TYPE_t *)pOVar4;
        } while (pOVar4 != (OP_TYPE *)&(*((u8 *)&(handle->user_setting) + 0x5fc)));
        (handle->strFlickerEx).strParam.uAmpSensitivity = 'd' - (handle->user_setting).strFlickerEx.uAmpSensitivity;
        if ((handle->user_setting).strFlickerEx.bEnable == MS_TRUE)
        {
            handle->eFlicker = (u32)((handle->strFlickerEx).strParam.eFlickerType != AE_FLICKER_DETECT_50HZ);
            handle->eFlickerMode = AE_FLICKER_MANUAL;
            (handle->strFlickerEx).bWaitingEffective = 0;
            (handle->strFlickerEx).uPreFps = 0;
        }
        else
        {
            handle->eFlicker = (handle->user_setting).eFlicker;
            handle->eFlickerMode = (handle->user_setting).eFlickerMode;
        }
        pAVar2 = &handle->strManualExp;
        pAVar6 = &(handle->user_setting).strApexExpo;
        do
        {
            piVar5 = &pAVar6->i4SSVxBASE;
            pAVar2->i4TVxBASE = pAVar6->i4TVxBASE;
            pAVar2 = (AE_APEX_EXPO *)&pAVar2->i4SSVxBASE;
            pAVar6 = (AE_APEX_EXPO *)piVar5;
        } while ((AE_APEX_EXPO *)piVar5 != &(handle->user_setting).strApexExpoShort);
        pAVar2 = &handle->strManualExpShort;
        pAVar6 = &(handle->user_setting).strApexExpoShort;
        do
        {
            piVar5 = &pAVar6->i4SSVxBASE;
            pAVar2->i4TVxBASE = pAVar6->i4TVxBASE;
            pAVar2 = (AE_APEX_EXPO *)&pAVar2->i4SSVxBASE;
            pAVar6 = (AE_APEX_EXPO *)piVar5;
        } while ((AE_WIN_WGT *)piVar5 != &(handle->user_setting).eWinWght);
        memcpy(&handle->strStrategyParam,&(handle->user_setting).strStrategyParam,0x128);
        (handle->strToneBalance).u4Strength = (handle->strStrategyParam).u4AutoStrength;
        (handle->strToneBalance).u4Sensitivity = (handle->strStrategyParam).u4AutoSensitivity;
        (handle->strStrategyBTDT).u4BTStrength = (handle->strStrategyParam).u4BrightToneStrength;
        (handle->strStrategyBTDT).u4BTSensitivity = (handle->strStrategyParam).u4BrightToneSensitivity;
        (handle->strStrategyBTDT).u4DTStrength = (handle->strStrategyParam).u4DarkToneStrength;
        (handle->strStrategyBTDT).u4DTSensitivity = (handle->strStrategyParam).u4DarkToneSensitivity;
        memcpy(&handle->strStrategyEx,&(handle->user_setting).strStrategyExParam,0x42c);
        (handle->strAEStat).eWinWght = (handle->user_setting).eWinWght;
        memcpy(handle->uWghts,(handle->user_setting).uWghts,0x400);
        memcpy(handle->uWghts + 1,(handle->user_setting).uWghts + 1,0x400);
        memcpy(handle->uWghts + 2,(handle->user_setting).uWghts + 2,0x400);
        handle->bEnableRGBIRAE = (handle->user_setting).strRGBIRAE.bEnable;
        handle->u2IRMaxLimit = (handle->user_setting).strRGBIRAE.u16MaxYWithIR;
        handle->u2IRFeedBakckRatioMinLimit = (handle->user_setting).strRGBIRAE.u16MinISPGainCompRatio;
        (handle->strStabilizer).strParam.bEnable = (handle->user_setting).strStbParam.bEnable;
        (handle->strStabilizer).strParam.u2DiffThd = (handle->user_setting).strStbParam.u2DiffThd;
        (handle->strStabilizer).strParam.u2Percent = (handle->user_setting).strStbParam.u2Percent;
        handle->user_setting_changed = MS_FALSE;
        handle->bForceReCal = MS_TRUE;
    }
    return 0;
}

unsigned int AE_FindHistInfo(cam_ae_handle_t *handle)
{
    MS_U32 *pHist = handle->strAEStat.u4Hist[1];
    MS_U32 u4TotalCnt = 0;
    MS_U8 uMaxY = 0;
    MS_CAM_BOOL bMaxY = MS_FALSE;
    MS_S16 BinIndex;

    for (BinIndex = 127; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += pHist[BinIndex];
        if ((bMaxY == MS_FALSE) && (pHist[BinIndex] != 0))
        {
            uMaxY = (BinIndex << 1) + 1;
            bMaxY = MS_TRUE;
        }
    }
    handle->strAEStat.u4HistTotalPixel[1] = u4TotalCnt;
    handle->uHistMaxY = uMaxY;
    return 0;
}

int AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param)
{
    *(u16 *)((int)Handle + 0xa58) = init_param->shutter_min;
    *(u32 *)((int)Handle + 0xa5c) = init_param->shutter_max;
    *(u16 *)((int)Handle + 0xa5a) = init_param->sensor_gain_min;
    *(u32 *)((int)Handle + 0xa60) = init_param->sensor_gain_max;
    *(u32 *)((int)Handle + 0xa68) = init_param->isp_gain_max;
    *(u32 *)((int)Handle + 0xa64) = init_param->shutter_step;
    *(u16 *)((int)Handle + 0xac8) = init_param->shutterHDRShort_min;
    *(u32 *)((int)Handle + 0xacc) = init_param->shutterHDRShort_max;
    *(u16 *)((int)Handle + 0xaca) = init_param->sensor_gainHDRShort_min;
    *(u32 *)((int)Handle + 0xad0) = init_param->sensor_gainHDRShort_max;
    *(u32 *)((int)Handle + 0xad8) = init_param->isp_gain_max;
    *(u32 *)((int)Handle + 0xad4) = init_param->shutterHDRShort_step;
    return 0;
}
