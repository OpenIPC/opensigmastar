#ifndef _DRV_MS_RWCFG_H_
#define _DRV_MS_RWCFG_H_

typedef struct __iq_cfg_info iq_cfg_info;

#include "dbg_id.h"
#include "ispalgo_types.h"

typedef void *ISP_CFG_BUF_HANDLE;

typedef struct
{
    unsigned int u4Tag;
    union
    {
        unsigned char bValue;
        unsigned char uValue;
        short unsigned int u2Value;
        unsigned int u4Value;
        long long int d4Value;
    } Value;
} DBG_DATABUFFER_ITEM;

typedef struct
{
    short unsigned int u4Tag;
    unsigned char eType;
    short unsigned int M;
    unsigned char N;
    unsigned int uBufferOffset;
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

long unsigned int DRV_IQ_RWCFG_InitDbgBufInfo(void);
int IQ_PARAMETER_TYPE(int type);
int DRV_IQ_RWCFG_InitDbgBuf(void **hnd);
int DRV_IQ_RWCFG_GetDbgBufSize(ISP_CFG_BUF_HANDLE hnd);
int DRV_IQ_RWCFG_InitBinInfo(ISP_CFG_BUF_HANDLE hnd, void *buffer);
int DRV_IQ_RWCFG_ReleaseDBGInfo(ISP_CFG_BUF_HANDLE **hnd);
int DRV_IQ_RWCFG_GetCfgInfoByEnum(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf, iq_cfg_info *info);
int DRV_IQ_RWCFG_SetCfgByEnum(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf);
int DRV_IQ_RWCFG_GetCfgByEnum(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf);
int DRV_IQ_RWCFG_GetCfgByEnumPtr(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void **buf);

#endif
