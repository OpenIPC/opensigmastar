#include <linux/sched.h>
#include "mi_module.h"

void *MI_VDISP_GetCurUserMapCtx(void);

void *MI_VDISP_GetCurUserMapCtx(void)
{
    return current->mm;
}

MI_MODULE(vdisp);
