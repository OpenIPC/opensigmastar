#ifndef _IMPL_VENC_INC_FILE_ACCESS_H_
#define _IMPL_VENC_INC_FILE_ACCESS_H_

#include "mi_common_datatype.h"
#include <linux/types.h>

struct finfo_s
{
    uint file_size;
};

typedef struct finfo_s finfo_t;

MI_S32 _MI_VENC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size);

#endif
