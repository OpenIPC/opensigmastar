#ifndef _MI_VAT_H_
#define _MI_VAT_H_

#include "mi_common.h"
#include "mi_sys.h"

typedef struct _VAT_CTX
{
    U32 vat_magic_key;
    U8 code[6];
} VAT_CTX;

typedef struct _AT_TimeStamp_t
{
    U16 high;
    U16 low;
} AT_TimeStamp_t;

int MI_VAT_RBSPtoEBSP(unsigned char *ebsp, unsigned char *rbsp, int rbsp_size);
MI_RET MI_VAT_GetAntiTamperBytes(U8 *pack_addr, U32 pack_len, U8 *insertData);
MI_RET MI_VAT_SetCustomID(CustomID_t pCus);
BOOL MI_VAT_CheckCustomID();

#endif
