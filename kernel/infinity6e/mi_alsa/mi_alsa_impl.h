#ifndef _MI_ALSA_IMPL_H_
#define _MI_ALSA_IMPL_H_

#include <linux/types.h>
#include "mi_common_datatype.h"

struct audioBuf
{
    unsigned int length;
    char *hw_ptr;
    char *appl_ptr;
    char buf[0];
};

typedef struct audioBuf audioBuf_t;

typedef struct
{
    bool bCapDevInited[5];
    bool bPlayDevInited[2];
    bool bInited;
} alsa_module_t;

MI_S32 mi_alsa_impl_init(void);

#endif
