#include <math.h>
#include <stdio.h>
#include <time.h>
#include "Codec.h"
#include "cam_os_wrapper.h"

#define ENCODE_LEN 10
#define ENCODE_BASE 62
#define ENCODE_MUL 3
#define ENCODE_SHIFT 17

static char time_info[ENCODE_LEN + 1];

char *get_pw(void)
{
    struct tm *time_now;
    int time_int;
    time_t secs_now;

    time(&secs_now);
    time_now = localtime(&secs_now);
    time_int = (time_now->tm_year - 100) * pow(10, 8) + (time_now->tm_mon + 1) * pow(10, 6) + time_now->tm_mday * pow(10, 4) + time_now->tm_hour * pow(10, 2) + time_now->tm_min;
    sprintf(time_info, "%d", time_int);

    return time_info;
}

static int AsciiToIndex(char ASCII)
{
    int index = -1;

    if (ASCII >= '0' && ASCII <= '9')
    {
        index = ASCII - '0';
    }
    else if (ASCII >= 'A' && ASCII <= 'Z')
    {
        index = ASCII - 'A' + 10;
    }
    else if (ASCII >= 'a' && ASCII <= 'z')
    {
        index = ASCII - 'a' + 36;
    }

    return index;
}

static char IndexToAscii(int index)
{
    char ASCII = '?';

    if (index >= 0 && index <= 9)
    {
        ASCII = index + '0';
    }
    else if (index >= 10 && index <= 35)
    {
        ASCII = index - 10 + 'A';
    }
    else if (index >= 36 && index <= 61)
    {
        ASCII = index - 36 + 'a';
    }

    return ASCII;
}

static char encode(char input)
{
    int local_encode_number;
    char code = '*';
    int local_number = AsciiToIndex(input);

    if (local_number == -1)
    {
        CamOsPrintf("[%s] %sThe code is not permission...\n", "ALGO_MSG_ERR", "");
    }
    else
    {
        local_encode_number = (local_number * ENCODE_MUL) % ENCODE_BASE;
        code = IndexToAscii(local_encode_number);
    }

    return code;
}

static char decode(char code)
{
    int local_number = AsciiToIndex(code);
    int i = 0;
    int temp = i * ENCODE_MUL - local_number;

    while (i < ENCODE_BASE && temp % ENCODE_BASE != 0)
    {
        i++;
        temp = i * ENCODE_MUL - local_number;
    }

    return IndexToAscii(i);
}

static char mapping(char input, int EN_OR_DE)
{
    return input + EN_OR_DE * ENCODE_SHIFT;
}

void ENCODE_simple(char *License, char *code, int EN_OR_DE)
{
    int i;

    switch (EN_OR_DE)
    {
    case 1:
        for (i = 0; i < ENCODE_LEN; i++)
        {
            code[i] = encode(License[i]);
        }
        code[ENCODE_LEN] = '\0';
        break;
    case -1:
        for (i = 0; i < ENCODE_LEN; i++)
        {
            License[i] = decode(code[i]);
        }
        License[ENCODE_LEN] = '\0';
        break;
    default:
        CamOsPrintf("[%s] %sThe parameter: EN_OR_DE -- only support -1 or 1 \n", "ALGO_MSG_ERR", "");
        break;
    }
}

void ENCODE_complex(char *License, char *code, int EN_OR_DE)
{
    int i;
    char tmp;

    switch (EN_OR_DE)
    {
    case 1:
        for (i = 0; i < ENCODE_LEN; i++)
        {
            tmp = mapping(License[i], EN_OR_DE);
            code[i] = encode(tmp);
        }
        code[ENCODE_LEN] = '\0';
        break;
    case -1:
        for (i = 0; i < ENCODE_LEN; i++)
        {
            tmp = decode(code[i]);
            License[i] = mapping(tmp, EN_OR_DE);
        }
        License[ENCODE_LEN] = '\0';
        break;
    default:
        CamOsPrintf("[%s] %sThe parameter: EN_OR_DE -- only support -1 or 1 \n", "ALGO_MSG_ERR", "");
        break;
    }
}

int Get_Encode_len(void)
{
    return ENCODE_LEN + 1;
}
