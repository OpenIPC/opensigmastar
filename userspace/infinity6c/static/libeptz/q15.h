#ifndef _Q15_H_
#define _Q15_H_

typedef int Q15;

Q15 Q15_div(Q15 a, Q15 b);

Q15 Q15_mul(Q15 a, Q15 b);

Q15 Q15_sub(Q15 a, Q15 b);

Q15 Q15_add(Q15 a, Q15 b);

Q15 FloatoQ15(float f);

Q15 IntoQ15(int d);

int Q15toInt(Q15 q);

int Q15toQn(Q15 q);

float Q15toFloat(Q15 q);

short sat16(int x);

#endif
