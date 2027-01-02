#include <stdbool.h>
#include "ae_utility.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

int UInterp(int X1, int X2, int Y1, int Y2, int XX)
{
	double fX1 = X1;
	double fX2 = X2;
	double fY1 = Y1;
	double fY2 = Y2;
	double fYY;
	int i4Min = MIN(X1, X2);
	int i4Max = MAX(X1, X2);
	int i4MinY = X1 <= i4Min ? Y1 : Y2;
	int i4MaxY = X1 >= i4Max ? Y1 : Y2;

	if (X1 == X2)
		return Y1;
	if (XX <= i4Min)
		return i4MinY;
	if (XX >= i4Max)
		return i4MaxY;

	fYY = (XX - fX1) * (fY2 - fY1) / (fX2 - fX1) + fY1;
	return (int)fYY;
}

int UNInterp(INTP_LUT strLUT, int XX)
{
	/* The number can come from a tuning file. */
	int u4Max = MIN(strLUT.u2NumOfPoints, 8);
	int i;

	if (XX <= strLUT.i4X[0])
		return strLUT.i4Y[0];
	if (XX >= strLUT.i4X[u4Max - 1])
		return strLUT.i4Y[u4Max - 1];

	for (i = 0; i < u4Max - 1; i++) {
		_Bool b1 = (XX - strLUT.i4X[i]) <= 0;
		_Bool b2 = (XX - strLUT.i4X[i + 1]) < 0;

		if (b1 != b2)
			return UInterp(strLUT.i4X[i], strLUT.i4X[i + 1], strLUT.i4Y[i], strLUT.i4Y[i + 1], XX);
	}
	return strLUT.i4Y[0];
}
