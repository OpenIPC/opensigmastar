#ifndef _FILE_ACCESS_H_
#define _FILE_ACCESS_H_

#include <linux/types.h>
#include "mi_common_datatype.h"

struct finfo_s
{
    uint file_size;
};

typedef struct finfo_s finfo_t;

MI_S32 _MI_VENC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size);

#endif
