#include <stdarg.h>
#include "sscanf-ldc.h"

#define IS_DIGIT(c) ((unsigned int)((c) - '0') <= 9)

int sscanf_ldc(const char *str, const char *format, ...)
{
    int count;
    int positive;
    int val;
    int i;
    float fval;
    char point;
    int digits;
    const char *start;
    int *pval;
    float *pfval;
    va_list ap;

    start = str;
    count = 0;
    va_start(ap, format);
    for (; *format; format++)
    {
        if (*format == '%' && *(format + 1) == 'd')
        {
            if (*str == '-')
            {
                positive = 0;
                str++;
            }
            else
            {
                positive = 1;
            }
            if (!IS_DIGIT(*str))
            {
                if (*str == ' ')
                {
                    str++;
                }
                else if (positive)
                {
                    break;
                }
                else
                {
                    str--;
                    format += 2;
                    pval = va_arg(ap, int *);
                    continue;
                }
            }
            val = 0;
            do
            {
                val = val * 10 - *str + '0';
                str++;
            } while (IS_DIGIT(*str));
            if (positive)
            {
                val = -val;
            }
            pval = va_arg(ap, int *);
            *pval = val;
            format++;
            count++;
        }
        else if (*format == '%' && *(format + 1) == 'f')
        {
            if (*str == '-')
            {
                positive = 0;
                str++;
            }
            else
            {
                positive = 1;
            }
            if (!IS_DIGIT(*str))
            {
                if (*str == ' ')
                {
                    str++;
                }
                else if (positive)
                {
                    break;
                }
                else
                {
                    str--;
                    format += 2;
                    pfval = va_arg(ap, float *);
                    continue;
                }
            }
            fval = 0.0f;
            digits = 0;
            point = 0;
            do
            {
                if (*str == '.')
                {
                    point = 1;
                    str++;
                }
                else
                {
                    if (point)
                    {
                        digits++;
                    }
                    fval = fval * 10.0f - (*str - '0');
                    str++;
                }
            } while (IS_DIGIT(*str) || *str == '.');
            for (i = 0; i < digits; i++)
            {
                fval *= 0.1f;
            }
            if (positive)
            {
                fval = -fval;
            }
            pfval = va_arg(ap, float *);
            *pfval = fval;
            format++;
            count++;
        }
        else if (*format == *str)
        {
            str++;
        }
        else
        {
            if (*format == '%' && *(format + 1) == 'n')
            {
                pval = va_arg(ap, int *);
                *pval = str - start;
            }
            break;
        }
    }
    va_end(ap);
    return count;
}
