#ifndef _IQ_PARAPRINT_H_
#define _IQ_PARAPRINT_H_

#include "iq_apiset.h"
#include "drv_cam_iq.h"
#include "MsTypes.h"

int IQ_Print_IPInfo(iq_handle_t *handle, IQ2_BLK_List BlockTbl, char **IPname, char **IPen, u8 ip_ind);
int IQ_Print_IQOPMODE(u8 ip_ind, u8 mod);
int IQ_Para_Print_ALL(iq_handle_t *handle, u8 ip_id, u8 isoind, u8 Lev);
int IQ_Print_APILEV_ALL(iq_handle_t *handle, u8 isoind);
int IQ_Para_Print_API20(IQAPI20_t *handle, u8 api_id, u8 tblscl, u8 isoind);

#endif
