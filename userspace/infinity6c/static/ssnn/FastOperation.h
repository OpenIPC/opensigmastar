#ifndef _FASTOPERATION_H
#define _FASTOPERATION_H

#ifdef __cplusplus
extern "C" {
#endif

void inner_product(const float *a, const float *b, float *out, int num);
void constant_mul(const float *in, float *out, int num, float value);

#ifdef __cplusplus
}
#endif

#endif
