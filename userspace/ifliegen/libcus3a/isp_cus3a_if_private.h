#ifndef _ISP_CUS3A_IF_PRIVATE_H_
#define _ISP_CUS3A_IF_PRIVATE_H_

#include "cus3a_os.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_general.h"
#include "isp_cus3a_if.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_MMA_Alloc(MI_U16 u16SocId, MI_U8 *szMMAHeapName, MI_U32 blkSize, MI_PHY *pu64PhyAddr);
MI_S32 MI_SYS_MMA_Free(MI_U16 u16SocId, MI_PHY phyAddr);
MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);

int CUS3A_RegInterfaceEX(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType, void *pAlgo);
int CUS3A_SetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType);
int CUS3A_GetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_TYPE_e eType);
unsigned int CUS3A_SetAlgoPause(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eIspCh, u8 uFlag);
int Cus3A_ProcAeCtrl(u32 nDev, u32 nCh, ISP_AE_CTRL_CMD cmd, void *param);
int Cus3A_ProcAwbCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param);
int Cus3A_ProcAfCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param);
s32 CUS3A_IspApiSet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
s32 CUS3A_IspApiGet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
int Sigma3AGetAeInterface(unsigned int nDev, unsigned int nCh, ISP_AE_INTERFACE *pAeIf);
int Sigma3AGetAwbInterface(unsigned int nDev, unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf);
int Sigma3AGetAfInterface(unsigned int nDev, unsigned int nCh, ISP_AF_INTERFACE *pAfIf);

#endif
