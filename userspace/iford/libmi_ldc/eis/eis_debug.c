#include "eis_debug.h"

int EIS_DEB_MSG_LEVL = mi_EIS_DEB_LEVL_ERR;

int get_debug_eis_flag(void)
{
    return EIS_DEB_MSG_LEVL;
}
