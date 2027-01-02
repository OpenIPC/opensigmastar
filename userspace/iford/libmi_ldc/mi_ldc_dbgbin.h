#ifndef _MI_LDC_DBGBIN_H_
#define _MI_LDC_DBGBIN_H_

#include "mi_common_datatype.h"

typedef enum
{
    MI_LDC_DBGBIN_LDCBIN = 0,
    MI_LDC_DBGBIN_STITCHINFO = 1,
    MI_LDC_DBGBIN_ST_CUSTOM = 2,
    MI_LDC_DBGBIN_BUTT = 255,
} MI_LDC_DbgBufType_e;

struct MI_LDC_DbgBuf_s
{
    MI_LDC_DbgBufType_e eType;
    MI_S32 as32Matrix[9];
    MI_U32 u32ConfigSize;
    char *pConfigBuf;
};

typedef struct MI_LDC_DbgBuf_s MI_LDC_DbgBuf_t;

struct MI_LDC_DbgCfg_s
{
    MI_U32 u32BufNum;
    MI_LDC_DbgBuf_t astDbgBuf[0];
};

typedef struct MI_LDC_DbgCfg_s MI_LDC_DbgCfg_t;

#endif
