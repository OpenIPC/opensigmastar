#ifndef _MI_VENC_IMPL_H_
#define _MI_VENC_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_venc_datatype.h"

#define MI_VENC_DEV_ANY (-1)

void MI_VENC_IMPL_Insmod(void);

void MI_VENC_IMPL_Init(void);

void MI_VENC_IMPL_DeInit(void);

MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam);

MI_S32 MI_VENC_IMPL_GetModParam(MI_VENC_ModParam_t *pstModParam);

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam);

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat);

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_IMPL_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);

MI_S32 MI_VENC_IMPL_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len);

MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt);

MI_S32 MI_VENC_IMPL_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt);

MI_S32 MI_VENC_IMPL_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant);

MI_S32 MI_VENC_IMPL_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr);

MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);

MI_S32 MI_VENC_IMPL_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);

MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg);

MI_S32 MI_VENC_IMPL_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg);

MI_S32 MI_VENC_IMPL_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);

MI_S32 MI_VENC_IMPL_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);

MI_S32 MI_VENC_IMPL_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);

MI_S32 MI_VENC_IMPL_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);

MI_S32 MI_VENC_IMPL_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);

MI_S32 MI_VENC_IMPL_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);

MI_S32 MI_VENC_IMPL_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);

MI_S32 MI_VENC_IMPL_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);

MI_S32 MI_VENC_IMPL_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);

MI_S32 MI_VENC_IMPL_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);

MI_S32 MI_VENC_IMPL_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);

MI_S32 MI_VENC_IMPL_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);

MI_S32 MI_VENC_IMPL_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);

MI_S32 MI_VENC_IMPL_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);

MI_S32 MI_VENC_IMPL_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);

MI_S32 MI_VENC_IMPL_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);

MI_S32 MI_VENC_IMPL_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);

MI_S32 MI_VENC_IMPL_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);

MI_S32 MI_VENC_IMPL_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);

MI_S32 MI_VENC_IMPL_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);

MI_S32 MI_VENC_IMPL_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);

MI_S32 MI_VENC_IMPL_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);

MI_S32 MI_VENC_IMPL_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);

MI_S32 MI_VENC_IMPL_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);

MI_S32 MI_VENC_IMPL_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);

MI_S32 MI_VENC_IMPL_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);

MI_S32 MI_VENC_IMPL_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);

MI_S32 MI_VENC_IMPL_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);

MI_S32 MI_VENC_IMPL_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);

MI_S32 MI_VENC_IMPL_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);

MI_S32 MI_VENC_IMPL_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);

MI_S32 MI_VENC_IMPL_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);

MI_S32 MI_VENC_IMPL_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);

MI_S32 MI_VENC_IMPL_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);

MI_S32 MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);

MI_S32 MI_VENC_IMPL_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);

MI_S32 MI_VENC_IMPL_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);

MI_S32 MI_VENC_IMPL_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);

MI_S32 MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);

MI_S32 MI_VENC_IMPL_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);

MI_S32 MI_VENC_IMPL_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);

MI_S32 MI_VENC_IMPL_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);

MI_S32 MI_VENC_IMPL_GetChnDevid(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32Devid);

MI_S32 MI_VENC_IMPL_GetRingPoolHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE *pHandle);
MI_S32 MI_VENC_IMPL_CheckRingPoolHandle(MI_HANDLE hHandle);

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate);

MI_S32 MI_VENC_IMPL_PutPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig);

MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo);

MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr);

MI_S32 MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize);

MI_S32 MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr);

MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY phyAddr);

MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo);

MI_S32 MI_VENC_IMPL_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);

MI_S32 MI_VENC_IMPL_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam);

MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev);

#endif
