#include <stdarg.h>

#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')

int sscanf_ldc(const char *str, const char *format, ...)
{
    va_list ap;
    const char *p = str;
    int count = 0;
    int positive;
    int point;
    int digits;
    int val;
    int i;
    float fval;

    va_start(ap, format);
    for (; *format != '\0'; format++)
    {
        if (*format == '%' && *(format + 1) == 'd')
        {
            positive = 1;
            if (*p == '-')
            {
                if (IS_DIGIT(*(p + 1)))
                {
                    positive = 0;
                    p++;
                }
                else if (*(p + 1) == ' ')
                {
                    positive = 0;
                    p += 2;
                }
                else
                {
                    format += 2;
                    va_arg(ap, int *);
                    continue;
                }
            }
            else if (!IS_DIGIT(*p))
            {
                if (*p != ' ')
                    break;
                p++;
            }

            val = 0;
            do
            {
                val = val * 10 - (*p - '0');
                p++;
            } while (IS_DIGIT(*p));

            *va_arg(ap, int *) = positive ? -val : val;
            count++;
            format++;
        }
        else if (*format == '%' && *(format + 1) == 'f')
        {
            positive = 1;
            if (*p == '-')
            {
                if (IS_DIGIT(*(p + 1)))
                {
                    positive = 0;
                    p++;
                }
                else if (*(p + 1) == ' ')
                {
                    positive = 0;
                    p += 2;
                }
                else
                {
                    format += 2;
                    va_arg(ap, float *);
                    continue;
                }
            }
            else if (!IS_DIGIT(*p))
            {
                if (*p != ' ')
                    break;
                p++;
            }

            fval = 0.0f;
            point = 0;
            digits = 0;
            do
            {
                if (*p == '.')
                {
                    point = 1;
                }
                else
                {
                    fval = fval * 10.0f - (*p - '0');
                    if (point)
                        digits++;
                }
                p++;
            } while (IS_DIGIT(*p) || *p == '.');
            for (i = 0; i < digits; i++)
                fval *= 0.1f;

            *va_arg(ap, float *) = positive ? -fval : fval;
            count++;
            format++;
        }
        else if (*format == *p)
        {
            p++;
        }
        else
        {
            if (*format == '%' && *(format + 1) == 'n')
                *va_arg(ap, int *) = p - str;
            break;
        }
    }
    va_end(ap);

    return count;
}
