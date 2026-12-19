#include <stdarg.h>

#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')

int sscanf_ldc(const char *str, const char *format, ...)
{
    va_list ap;
    const char *p = str;
    int count = 0;
    int neg;
    int val;

    va_start(ap, format);
    for (; *format != '\0'; format++)
    {
        if (*format == '%' && *(format + 1) == 'd')
        {
            neg = 0;
            if (*p == '-')
            {
                if (IS_DIGIT(*(p + 1)))
                {
                    neg = 1;
                    p++;
                }
                else if (*(p + 1) == ' ')
                {
                    neg = 1;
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
                val = val * 10 + (*p - '0');
                p++;
            } while (IS_DIGIT(*p));

            *va_arg(ap, int *) = neg ? -val : val;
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
