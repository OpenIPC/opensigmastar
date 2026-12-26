#include "md_internal.h"

int md_light_switch(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out)
{
    (void)md;
    (void)image;
    (void)out;
    ALGO_ERR("The function %s is not support", "IvaMD_LightSwitchDetect");
    return MI_MD_RET_INIT_ERROR;
}

void lsd_free(struct md_object *md)
{
    (void)md;
}
