#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_SRC_API_HDMITX_HDMITX_PRIVATE_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_SRC_API_HDMITX_HDMITX_PRIVATE_H_

#include "../../../../../../../include/common/mhal_common.h"
#include "../../drv/hdmitx/include/drvHDMITx.h"

typedef struct
{
    MDrvHDMITX_PARAMETER_LIST stHDMITxInfo;
    MDrvHdcpTx_PARAMETER_LIST stHdcpTxInfo;
    MS_BOOL bEnableHDMITxTask;
    MS_BOOL bSetHPD;
    MS_BOOL bInit;
    MS_U32 u32AlignDummy;
} HDMITX_RESOURCE_PRIVATE;

typedef struct
{
    MS_U32 u32DeviceID;
    MS_BOOL bUsed;
    void *psResPri;
} HDMITX_INSTANCE_PRIVATE;

#endif
