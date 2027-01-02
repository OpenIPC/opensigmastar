#ifndef _IMPL_DEBUG_HAL_DEBUG_H_
#define _IMPL_DEBUG_HAL_DEBUG_H_

void CmdqProcInit(void);

void CmdqProcDeInit(void);

void HalSensorProcInit(void);

void HalSensorProcDeInit(void);

void HalVifProcInit(void);

void HalVifProcDeInit(void);

void HalIspProcInit(void);

void HalIspProcDeInit(void);

void HAL_SCL_DEBUG_Init(void);

void HAL_SCL_DEBUG_DeInit(void);

struct MI_SCL_IMPL_DevRes_s;

void HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(struct MI_SCL_IMPL_DevRes_s *pstDevRes);

void HAL_AI_Debug_Init(void);

void HAL_AI_Debug_Deinit(void);

void HAL_AO_Debug_Init(void);

void HAL_AO_Debug_Deinit(void);

void HAL_RGN_Debug_Init(void);

void HAL_RGN_Debug_Deinit(void);

void HalVencProcInit(void);

void HalVencProcDeInit(void);

#endif
