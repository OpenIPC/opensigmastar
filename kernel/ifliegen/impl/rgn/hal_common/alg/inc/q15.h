#ifndef _Q15_H_
#define _Q15_H_

typedef long long int Q15;

Q15 Q15_Div(Q15 a, Q15 b);

Q15 Q15_Mul(Q15 a, Q15 b);

Q15 Q15_Sub(Q15 a, Q15 b);

Q15 Q15_Add(Q15 a, Q15 b);

Q15 Q15_IntoQ15(int d);

int Q15_Q15toInt(Q15 q);

#endif
