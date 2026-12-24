#include <limits.h>
#include <stdio.h>
#include <time.h>

#include "Codec.h"

#define CODE_LENGTH 10
#define CODE_BASE   62
#define CODE_FACTOR 3
#define CODE_SHIFT  17

#define ERR(fmt) printf("[%s] %s" fmt "\n", "ALGO_MSG_ERR", "")

static int char_to_value(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 36;
    return -1;
}

static int value_to_char(int value)
{
    if (value < 10)
        return value + '0';
    if (value < 36)
        return value - 10 + 'A';
    return value - 36 + 'a';
}

static char encode_char(int c)
{
    int value = char_to_value(c);

    if (value < 0)
    {
        ERR("The code is not permission...");
        return '*';
    }
    return value_to_char(value * CODE_FACTOR % CODE_BASE);
}

static int decode_char(int c)
{
    int value = char_to_value(c);
    int i = 0;

    while ((i * CODE_FACTOR - value) % CODE_BASE != 0)
        i++;
    return value_to_char(i);
}

static void convert(char *plain, char *code, int direction, int shift)
{
    int i;

    if (direction == 1)
    {
        for (i = 0; i < CODE_LENGTH; i++)
            code[i] = encode_char((unsigned char)plain[i] + shift);
        code[CODE_LENGTH] = '\0';
    }
    else if (direction == -1)
    {
        for (i = 0; i < CODE_LENGTH; i++)
            plain[i] = decode_char((unsigned char)code[i]) - shift;
        plain[CODE_LENGTH] = '\0';
    }
    else
    {
        ERR("The parameter: EN_OR_DE -- only support -1 or 1 ");
    }
}

char *get_pw(void)
{
    static char time_info[12];
    time_t now;
    struct tm *tm;
    double value;

    time(&now);
    tm = localtime(&now);
    value = (tm->tm_year - 100) * 1e8 + (tm->tm_mon + 1) * 1e6 + tm->tm_mday * 1e4 + tm->tm_hour * 1e2 + tm->tm_min;
    if (value > INT_MAX)
        value = INT_MAX;
    if (value < INT_MIN)
        value = INT_MIN;
    snprintf(time_info, sizeof(time_info), "%d", (int)value);
    return time_info;
}

void ENCODE_simple(char *plain, char *code, int EN_OR_DE)
{
    convert(plain, code, EN_OR_DE, 0);
}

void ENCODE_complex(char *plain, char *code, int EN_OR_DE)
{
    convert(plain, code, EN_OR_DE, CODE_SHIFT);
}

int Get_Encode_len(void)
{
    return CODE_LENGTH + 1;
}
