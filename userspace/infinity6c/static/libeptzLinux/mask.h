#ifndef _MASK_H_
#define _MASK_H_

#include "st_stitch.h"

int resize_bilinear(const unsigned char *src, int srcstride, int srcw, int srch, unsigned char *dst, int stride, int w, int h);

int mask_stitch_generate_mask(st_stitch_layout *aptlayout, int view_total, double ln_percentage);

#endif
