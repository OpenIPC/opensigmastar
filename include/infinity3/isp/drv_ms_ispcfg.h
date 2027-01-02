#ifndef _DRV_MS_ISPCFG_H_
#define _DRV_MS_ISPCFG_H_

#include "drv_cam_iq.h"
#include "camera_info.h"

file_t *ispcfg_open(const char *, int);
int ispcfg_close(file_t *);
int ispcfg_parse(file_t *, MSTAR_IQ *);
void ispcfg_flush(file_t *);

#endif
