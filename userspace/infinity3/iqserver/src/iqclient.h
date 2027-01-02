#ifndef _IQCLIENT_H_
#define _IQCLIENT_H_

#include "iqserver_cali_func.h"
#include "mi_isp_type.h"

typedef void *IPC_ISP_Handle;

int IPC_ISP_Init(IPC_ISP_Handle *phnd);
int IPC_ISP_Deinit(IPC_ISP_Handle hnd);
int IPC_ISP_SetExposureAttr(IPC_ISP_Handle hnd, ExpoAttr_t Attr);
int IPC_ISP_GetExposureAttr(IPC_ISP_Handle hnd, ExpoAttr_t *Attr);
int IPC_ISP_SetWhiteBalanceAttr(IPC_ISP_Handle hnd, WBAttr_t WBAttr);
int IPC_ISP_QueryWBInfo(IPC_ISP_Handle hnd, AwbInfo_t *pWBInfo);
int IPC_ISP_QueryExposureInfo(IPC_ISP_Handle hnd, ExpoInfo_t *pExpInfo);
int IPC_ISP_GetWhiteBalanceAttr(IPC_ISP_Handle hnd, WBAttr_t *WBAttr);
int IPC_ISP_SetWhiteBalanceAttrEX(IPC_ISP_Handle hnd, WBAttrEX_t WBAttr_ex);
int IPC_ISP_GetWhiteBalanceAttrEX(IPC_ISP_Handle hnd, WBAttrEX_t *WBAttr_ex);
int IPC_ISP_SetBlackLevel(IPC_ISP_Handle hnd, OBCAttr_t nBlackLevel);
int IPC_ISP_GetBlackLevel(IPC_ISP_Handle hnd, OBCAttr_t *nBlackLevel);
int IPC_ISP_SetDP(IPC_ISP_Handle hnd, DynamicDPAttr_t nDefectPixel);
int IPC_ISP_GetDP(IPC_ISP_Handle hnd, DynamicDPAttr_t *nDefectPixel);
int IPC_ISP_SetCrosstalk(IPC_ISP_Handle hnd, CrosstalkAttr_t nCrosstalk);
int IPC_ISP_GetCrosstalk(IPC_ISP_Handle hnd, CrosstalkAttr_t *nCrosstalk);
int IPC_ISP_SetAntiFalseColor(IPC_ISP_Handle hnd, FalseColorAttr_t nFalseColor);
int IPC_ISP_GetAntiFalseColor(IPC_ISP_Handle hnd, FalseColorAttr_t *nFalseColor);
int IPC_ISP_SetCCM(IPC_ISP_Handle hnd, RGBMatrixAttr_t RGBMatrix);
int IPC_ISP_GetCCM(IPC_ISP_Handle hnd, RGBMatrixAttr_t *RGBMatrix);
int IPC_ISP_SetSaturation(IPC_ISP_Handle hnd, SaturationAttr_t sSaturation);
int IPC_ISP_GetSaturation(IPC_ISP_Handle hnd, SaturationAttr_t *sSaturation);
int IPC_ISP_SetDRC(IPC_ISP_Handle hnd, DRCAttr_t DRCAttr);
int IPC_ISP_GetDRC(IPC_ISP_Handle hnd, DRCAttr_t *DRCAttr);
int IPC_ISP_SetDefog(IPC_ISP_Handle hnd, DefogAttr_t DefogAttr);
int IPC_ISP_GetDefog(IPC_ISP_Handle hnd, DefogAttr_t *DefogAttr);
int IPC_ISP_SetSharpness(IPC_ISP_Handle hnd, SharpnessAttr_t SharpnessAttr);
int IPC_ISP_GetSharpness(IPC_ISP_Handle hnd, SharpnessAttr_t *SharpnessAttr);
int IPC_ISP_SetLightness(IPC_ISP_Handle hnd, LightnessAttr_t LightnessAttr);
int IPC_ISP_GetLightness(IPC_ISP_Handle hnd, LightnessAttr_t *LightnessAttr);
int IPC_ISP_SetBrightness(IPC_ISP_Handle hnd, BrightnessAttr_t BrightnessAttr);
int IPC_ISP_GetBrightness(IPC_ISP_Handle hnd, BrightnessAttr_t *BrightnessAttr);
int IPC_ISP_GetFileID(IPC_ISP_Handle hnd, U32 *file_id);
int IPC_ISP_SetGamma(IPC_ISP_Handle hnd, GammaAttr_t GammaAttr);
int IPC_ISP_GetGamma(IPC_ISP_Handle hnd, GammaAttr_t *GammaAttr);
int IPC_ISP_SetContrast(IPC_ISP_Handle hnd, ContrastAttr_t ContrastAttr);
int IPC_ISP_GetContrast(IPC_ISP_Handle hnd, ContrastAttr_t *ContrastAttr);
int IPC_ISP_SetACM(IPC_ISP_Handle hnd, ACMAttr_t ACMAttr);
int IPC_ISP_GetACM(IPC_ISP_Handle hnd, ACMAttr_t *ACMAttr);
int IPC_ISP_GetDBPath(IPC_ISP_Handle hnd, CaliDBPath *cali_db_path);
int IPC_ISP_SetDBPath(IPC_ISP_Handle hnd, CaliDBPath cali_db_path);
int IPC_ISP_GetCaliPath(IPC_ISP_Handle hnd, CaliDataPath *cali_path);
int IPC_ISP_SetCaliPath(IPC_ISP_Handle hnd, CaliDataPath cali_path);
int IPC_ISP_CaliBVAV(IPC_ISP_Handle hnd, AeCaliCtrl_t *pCtrl);
int IPC_ISP_CaliBVAV_Apply(IPC_ISP_Handle hnd, CaliItem cali_item);
int IPC_ISP_GetCaliInfo(IPC_ISP_Handle hnd, CalibrationINFO *cali_info);
int IPC_ISP_GetCaliData(IPC_ISP_Handle hnd, CaliItem cali_item, char **pData, S32 *pDataSize);
int IPC_ISP_SetCaliData(IPC_ISP_Handle hnd, CaliItem cali_item, char *pData, S32 pDataSize);

int calibration_test(int argc, char **argv);

#endif
