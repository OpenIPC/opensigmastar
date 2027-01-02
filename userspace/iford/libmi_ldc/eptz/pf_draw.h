#ifndef _PF_DRAW_H_
#define _PF_DRAW_H_

#include "eptz.h"

void const_set_3DtoSrc(mode_const *aptconst, eptz_data *apteptzData);

void const_set_SrctoO(mode_const *aptconst, eptz_data *apteptzData);

void coordination_3DtoSrc(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst);

int pf_draw_process(pf_handle *aptpf);

#endif
