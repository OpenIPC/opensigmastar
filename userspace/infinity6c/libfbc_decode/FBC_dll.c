#include <stdio.h>

#include "fbc_decode.h"

int FBD_Execute(unsigned char *in, unsigned short *out, int width, int height)
{
    Compression1x8 stFbc;

    if ((NULL == in) || (NULL == out))
    {
        return 0;
    }

    Compression1x8_ctor(&stFbc);
    puts("FBD start...");
    DecompressFrame(&stFbc, in, out, width, height, 0);
    puts("FBD end.");
    Compression1x8_dtor(&stFbc);

    return 1;
}
