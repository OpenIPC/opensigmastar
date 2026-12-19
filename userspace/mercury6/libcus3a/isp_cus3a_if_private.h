#ifndef _ISP_CUS3A_IF_PRIVATE_H_
#define _ISP_CUS3A_IF_PRIVATE_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "cam_os_wrapper.h"
#include "isp_cus3a_if.h"

int Cus3A_ProcAeCtrl(u32 nDev, u32 nCh, ISP_AE_CTRL_CMD cmd, void *param);

int Cus3A_ProcAwbCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param);

int Cus3A_ProcAfCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param);

int Sigma3AGetAeInterface(unsigned int nDev, unsigned int nCh, ISP_AE_INTERFACE *pAeIf);
int Sigma3AGetAwbInterface(unsigned int nDev, unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf);
int Sigma3AGetAfInterface(unsigned int nDev, unsigned int nCh, ISP_AF_INTERFACE *pAfIf);

#ifdef __cplusplus
}
#endif

#endif
