#ifndef _ISP_CUS3A_IF_PRIVATE_H_
#define _ISP_CUS3A_IF_PRIVATE_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "isp_cus3a_if.h"

int Cus3A_ProcAeCtrl(int nCh, ISP_AE_CTRL_CMD cmd, void *param);

int Cus3A_ProcAwbCtrl(int nCh, ISP_AWB_CTRL_CMD cmd, void *param);

int Cus3A_ProcAfCtrl(int nCh, ISP_AWB_CTRL_CMD cmd, void *param);

int Sigma3AGetAeInterface(unsigned int nCh, ISP_AE_INTERFACE *pAeIf);
int Sigma3AGetAwbInterface(unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf);
int Sigma3AGetAfInterface(unsigned int nCh, ISP_AF_INTERFACE *pAfIf);

#ifdef __cplusplus
}
#endif

#endif
