#ifndef _DRV_ISP_MLOAD_H_
#define _DRV_ISP_MLOAD_H_


#include "cam_os_wrapper.h"
#include "isp_sys_common.h"

typedef struct
{
    char *pName;
    u8 bitWidth;
    u32 realSizeMem;
    u32 offsetMem;
} ISP_MloadTableItemInfo_t;

typedef struct
{
    bool skipWaitHwNotBusy;
    u32 length;
    void *virtAddr;
    ss_miu_addr_t miuAddr;
    ss_miu_addr_t miuAddrPerSlice;
    u64 dirty;
} ISP_MloadMemCfg_t;

#endif
