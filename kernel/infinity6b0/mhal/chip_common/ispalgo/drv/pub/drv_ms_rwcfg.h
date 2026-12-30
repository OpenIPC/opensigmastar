#ifndef _MHAL_CHIP_COMMON_ISPALGO_DRV_PUB_DRV_MS_RWCFG_H_
#define _MHAL_CHIP_COMMON_ISPALGO_DRV_PUB_DRV_MS_RWCFG_H_

#include "../../hal/infinity6b0/inc/common/dbg_id.h"
#include "../common/ispalgo_types.h"

typedef void *ISP_DBGBUF_HANDLE;

typedef struct
{
    long unsigned int u4Tag;
    union
    {
        unsigned char bValue;
        unsigned char uValue;
        short unsigned int u2Value;
        long unsigned int u4Value;
        long long int d4Value;
    } Value;
} DBG_DATABUFFER_ITEM;

typedef struct
{
    short unsigned int u4Tag;
    unsigned char eType;
    short unsigned int M;
    unsigned char N;
    long unsigned int uBufferOffset;
} __attribute__((packed)) DBG_ITEM;

typedef struct
{
    DBG_ITEM *pDbgItems;
    MS_U8 *pDbgBuf;
    MS_U32 u4DbgBufSize;
} dbgbuf_handle_t;

struct __iq_cfg_info
{
    int col;
    int row;
    int type;
    int offset;
};

typedef struct __iq_cfg_info iq_cfg_info;

int IQ_PARAMETER_TYPE(int type);

int Cfg_InitDbgBuf(void **hnd);

int Cfg_GetDbgBufSize(ISP_DBGBUF_HANDLE hnd);

int cfg_InitBinInfo(ISP_DBGBUF_HANDLE hnd, void *buffer);

int cfg_ReleaseDBGInfo(ISP_DBGBUF_HANDLE **hnd);

int cfg_getcfg_info_byenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf, iq_cfg_info *info);

int cfg_setcfgbyenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf);

int cfg_getcfgbyenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf);

int cfg_getcfgbyenum_ptr(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void **buf);

#endif
