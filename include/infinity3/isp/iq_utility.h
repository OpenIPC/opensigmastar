#ifndef _IQ_UTILITY_H_
#define _IQ_UTILITY_H_

#include "mdrv_vip_io_i3_st.h"
#include "iq_struct.h"
#include "hal_ms_isp.h"
#include "MsTypes.h"

ST_IOCTL_VIP_NLM_SRAM_CONFIG NLM_RegionGain_Autodownload(u16 *u16GainGLut);
void GenWDRLocalTargetAndGainTbl(ISP_AE_AVGS *strAE_statis_IN, IQ_GAMA_C2A_SC_CFG *strIQGamma, IQ_DLC_CFG *strIQDLC, IQ_WDR_LOC_CFG *strIQWdrLoc);
void LOC_WDR_CopyGainAndTargetTblToHWFormat(u16 *tbl_WDR, u16 *wdr_shade_tar_In, u16 *wdr_shade_gain_In);

#endif
