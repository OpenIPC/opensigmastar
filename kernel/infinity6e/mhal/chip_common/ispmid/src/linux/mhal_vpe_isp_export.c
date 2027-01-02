#include <linux/module.h>
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../pub/mhal_vpe_isp.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../pub/mhal_vpe_isp_cusaf.h"
MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
MS_S32 MHalIspCus3aGetAfStatus(MS_U32 Channel, CusAFInfo_t *data);
MS_S32 MHalIspCus3aSetAfParam(MS_U32 Channel, CusAfResult_t *data);
void *MHalIspRegisterCallback(MHalIspIrqID_e eId, MHalIspCallback_fp fp, void *pData);

MS_BOOL MHalVpeIspGetIrqNum(unsigned int *piIrqNum);
MS_BOOL MHalVpeIspEnableIrq(MHalVpeIspIrqMode_e eMode, MS_U32 u32Enable);
MS_BOOL MHalVpeIspClearIrq(MHalVpeIspIrqMode_e eMode);
MHalVpeIspIrqStatus_e MHalVpeIspCheckIrq(MHalVpeIspIrqMode_e eMode);
MS_BOOL MHalVpeIspExtDmaPortConfig(void *pCtx, const MHalVpeIspExtDmaBufferConfig_t *pstDmaCfg);
MS_BOOL MHalVpeIspRotationConfig(void *pCtx, const MHalVpeIspRotationConfig_t *pCfg);
MS_BOOL MHalVpeIspInputConfig(void *pCtx, const MHalVpeIspInputConfig_t *pCfg);
MS_BOOL MHalVpeIspDbgLevel(void *p);
MS_BOOL MHalVpeIspProcess(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, const MHalVpeIspProcessConfig_t *pstProcessCfg);
MS_BOOL MHalVpeCreateIspInstance(const MHalAllocPhyMem_t *pstAlloc, const MhalVpeIspCreate_t *pstCfg, void **pCtx);
MS_BOOL MHalVpeDestroyIspInstance(void *pCtx);
MS_BOOL MHalVpeIspGetCaps(void *pCtx, MHalVpeIspCap_t *pstCap);
MS_BOOL MHalVpeIspAssignMetadataBuffer(void *pCtx, MHalMetadataBufferInfo_t *pstMetaBuffer);
MS_S32 MHalIspApiGet(MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_S32 MHalIspApiSet(MS_U32 nChannel, MS_U32 nCtlID, MS_U32 nSize, void *pData);
MS_BOOL MHalVpeIspNextFramePTS(void *pCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHalFrameInfo_t *pstFrameInfo);
MS_BOOL MHalVpeIspSnrEarlyInitParam(void *pCtx, MhalVpeIspSensorEarlyInitParam_t *ptVpeIspSnrEarlyInitParam);
MS_BOOL MHalVpeIspInit(void);
MS_BOOL MHalVpeIspDeInit(void);
MS_S32 MHalIspCus3aGetAfStats(MS_U32 Channel, CusAFStats_t *data);
MS_S32 MHalIspCus3aSetAfWindow(MS_U32 Channel, CusAFWin_t *data);
MS_S32 MHalIspCus3aGetAfWindow(MS_U32 Channel, CusAFWin_t *data);
MS_S32 MHalIspCus3aSetAfFilter(MS_U32 Channel, CusAFFilter_t *data);
MS_S32 MHalIspCus3aGetAfFilter(MS_U32 Channel, CusAFFilter_t *data);
MS_S32 MHalIspCus3aSetAfFilterGeo(MS_U32 Channel, CusAFFilter_Geo_t *data);
MS_S32 MHalIspCus3aGetAfFilterGeo(MS_U32 Channel, CusAFFilter_Geo_t *data);
MS_S32 MHalIspCus3aSetAfFilterSq(MS_U32 Channel, CusAFFilterSq_t *data);
MS_S32 MHalIspCus3aGetAfFilterSq(MS_U32 Channel, CusAFFilterSq_t *data);
MS_S32 MHalIspCus3aSetAfRoiMode(MS_U32 Channel, CusAFRoiMode_t *data);
MS_S32 MHalIspCus3aGetAfRoiMode(MS_U32 Channel, CusAFRoiMode_t *data);
MS_S32 MHalIspCus3aGetAfStatus(MS_U32 Channel, CusAFInfo_t *data);
MS_S32 MHalIspCus3aSetAfParam(MS_U32 Channel, CusAfResult_t *data);
void *MHalIspRegisterCallback(MHalIspIrqID_e eId, MHalIspCallback_fp fp, void *pData);
void MHalIspUnRegisterCallback(void *pHnd);

EXPORT_SYMBOL(MHalVpeIspGetIrqNum);
EXPORT_SYMBOL(MHalVpeIspEnableIrq);
EXPORT_SYMBOL(MHalVpeIspClearIrq);
EXPORT_SYMBOL(MHalVpeIspCheckIrq);
EXPORT_SYMBOL(MHalVpeIspExtDmaPortConfig);
EXPORT_SYMBOL(MHalVpeIspRotationConfig);
EXPORT_SYMBOL(MHalVpeIspInputConfig);
EXPORT_SYMBOL(MHalVpeIspDbgLevel);
EXPORT_SYMBOL(MHalVpeIspProcess);
EXPORT_SYMBOL(MHalVpeCreateIspInstance);
EXPORT_SYMBOL(MHalVpeDestroyIspInstance);
EXPORT_SYMBOL(MHalVpeIspGetCaps);
EXPORT_SYMBOL(MHalVpeIspAssignMetadataBuffer);
EXPORT_SYMBOL(MHalIspApiGet);
EXPORT_SYMBOL(MHalIspApiSet);
EXPORT_SYMBOL(MHalVpeIspNextFramePTS);
EXPORT_SYMBOL(MHalVpeIspSnrEarlyInitParam);
EXPORT_SYMBOL(MHalVpeIspInit);
EXPORT_SYMBOL(MHalVpeIspDeInit);
EXPORT_SYMBOL(MHalIspCus3aGetAfStats);
EXPORT_SYMBOL(MHalIspCus3aSetAfWindow);
EXPORT_SYMBOL(MHalIspCus3aGetAfWindow);
EXPORT_SYMBOL(MHalIspCus3aSetAfFilter);
EXPORT_SYMBOL(MHalIspCus3aGetAfFilter);
EXPORT_SYMBOL(MHalIspCus3aSetAfFilterGeo);
EXPORT_SYMBOL(MHalIspCus3aGetAfFilterGeo);
EXPORT_SYMBOL(MHalIspCus3aSetAfFilterSq);
EXPORT_SYMBOL(MHalIspCus3aGetAfFilterSq);
EXPORT_SYMBOL(MHalIspCus3aSetAfRoiMode);
EXPORT_SYMBOL(MHalIspCus3aGetAfRoiMode);
EXPORT_SYMBOL(MHalIspCus3aGetAfStatus);
EXPORT_SYMBOL(MHalIspCus3aSetAfParam);
EXPORT_SYMBOL(MHalIspRegisterCallback);
EXPORT_SYMBOL(MHalIspUnRegisterCallback);
