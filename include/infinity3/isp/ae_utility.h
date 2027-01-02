#ifndef _AE_UTILITY_H_
#define _AE_UTILITY_H_

typedef struct
{
    unsigned short u2NumOfPoints;
    int i4Y[8];
    int i4X[8];
} INTP_LUT;

int UInterp(int X1, int X2, int Y1, int Y2, int XX);
int UNInterp(INTP_LUT strLUT, int XX);

#endif
