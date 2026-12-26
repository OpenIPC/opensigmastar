#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "ss_rc_fw_util.h"
#include "ss_rc_sw_util.h"

static int sw_util_strlen(char *str)
{
    char *s = str;

    while (*s)
    {
        s++;
    }
    return s - str;
}

char *FCONVERTItoS(int xval, char *szFloat, int max_size)
{
    FLOAT_T      x = *(FLOAT_T *)&xval;
    int          intval, decval, ndec, len;
    char *       sz;
    int          sig = abs(x.sig);
    int          exp = abs(x.exp);
    unsigned int uxval;

    if (x.exp > 0)
    {
        uxval = sig << exp;
        CamOsSnprintf(szFloat, max_size, "%d", uxval);
    }
    else if (x.exp < 0)
    {
        intval = sig >> exp;
        decval = sig - (intval << exp);
        if (x.sig < 0)
        {
            intval = -intval;
        }
        CamOsSnprintf(szFloat, max_size, "%d.", intval);
        len = sw_util_strlen(szFloat);
        sz  = szFloat + len;
        max_size -= len;
        for (ndec = max_size - 4; max_size > 1 && max_size != ndec; max_size--)
        {
            decval *= 10;
            intval = decval >> exp;
            decval -= intval << exp;
            CamOsSnprintf(sz, max_size, "%d", intval);
            sz++;
        }
    }
    return szFloat;
}
