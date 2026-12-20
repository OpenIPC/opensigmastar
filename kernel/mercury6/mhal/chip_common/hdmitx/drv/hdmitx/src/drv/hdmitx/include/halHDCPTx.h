#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_SRC_DRV_HDMITX_INCLUDE_HALHDCPTX_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_SRC_DRV_HDMITX_INCLUDE_HALHDCPTX_H_

#include "../../../../../../../../include/common/mhal_common.h"

typedef struct
{
    MS_U32 m_auiBuf[5];
    MS_U32 m_auiBits[2];
    MS_U8 m_aucIn[128];
} SHA1_DATA;

void MHal_HDMITx_HdcpDebugEnable(MS_BOOL benable);

void MHal_HDMITx_GetHdcpKey(MS_BOOL useinternalkey, MS_U8 *data);

void MHal_HDMITx_HdcpKeyInit(MS_BOOL useinternalkey);

void MHal_HDMITx_HdcpInit(void);

MS_BOOL MHal_HDMITx_HdcpRxActive(void);

void MHal_HDMITx_HdcpSetEncrypt(MS_BOOL enable);

MS_BOOL MHal_HDMITx_HdcpCheckBksvLn(void);

MS_BOOL MHal_HDMITx_HdcpWriteAn(MS_U8 internal);

MS_BOOL MHal_HDMITx_HdcpWriteAksv(void);

void MHal_HDMITx_GET74(MS_U8 udata, MS_U8 *pdata);

void MHal_HDMITx_HdcpStartCipher(void);

void MHal_HDMITx_HdcpAuthPass(void);

MS_BOOL MHal_HDMITx_HdcpCheckRi(MS_U16 *ptx_ri, MS_U16 *prx_ri);

void MHal_HDMITx_HdcpSha1Init(SHA1_DATA *dig);

void MHal_HDMITx_HdcpSha1AddData(SHA1_DATA *dig, const MS_U8 *pcData, MS_U16 iDataLength);

void MHal_HDMITx_HdcpSha1FinalDigest(SHA1_DATA *dig, MS_U8 *pcDigest);

MS_BOOL MHal_HDMITx_HDCP_Get_BStatus(MS_U16 *u16bstatus);

MS_BOOL MHal_HDMITx_HDCP_Get_BKSV(MS_U8 *u8bksv);

#endif
