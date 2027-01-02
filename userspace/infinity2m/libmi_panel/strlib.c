/*
 * Copyright (c) 2000-2011 by Nicolas Devillard.
 * MIT License, see LICENSE.iniparser
 *
 * iniparser 3.x, with the changes the panel library relies on:
 * results go to the caller's buffers, sections can be walked by position.
 */

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "iniparser.h"

#define ASCIILINESZ 1024

void strlwc(const char *s, char *result, unsigned int r_size)
{
    int i = 0;

    if (s == NULL)
    {
        return;
    }
    if (result == NULL)
    {
        return;
    }
    if (r_size == 0)
    {
        return;
    }
    memset(result, 0, r_size);
    while (s[i] && i < (int)(r_size - 1))
    {
        result[i] = (char)tolower((int)s[i]);
        i++;
    }
    result[r_size - 1] = 0;
}

void strupc(const char *s, char *result, unsigned int r_size)
{
    int i = 0;

    if (s == NULL)
    {
        return;
    }
    if (result == NULL)
    {
        return;
    }
    if (r_size == 0)
    {
        return;
    }
    memset(result, 0, r_size);
    while (s[i] && i < (int)(r_size - 1))
    {
        result[i] = (char)toupper((int)s[i]);
        i++;
    }
    result[r_size - 1] = 0;
}

char *strskp(char *s)
{
    char *skip = s;

    if (s == NULL)
    {
        return NULL;
    }
    while (isspace((int)*skip) && *skip)
    {
        skip++;
    }
    return skip;
}

void strcrop(const char *s, char *result, unsigned int r_size)
{
    char *last = NULL;

    if (s == NULL)
    {
        return;
    }
    if (result == NULL)
    {
        return;
    }
    if (r_size == 0)
    {
        return;
    }
    memset(result, 0, r_size);
    strncpy(result, s, r_size - 1);
    result[r_size - 1] = 0;
    for (last = result + strlen(result); last > result; last--)
    {
        if (!isspace((int)*(last - 1)))
        {
            break;
        }
    }
    *last = 0;
}

void strstrip(const char *s, char *result, unsigned int r_size)
{
    char *last = NULL;

    if (s == NULL)
    {
        return;
    }
    if (result == NULL)
    {
        return;
    }
    if (r_size == 0)
    {
        return;
    }
    while (isspace((int)*s) && *s)
    {
        s++;
    }
    memset(result, 0, r_size);
    strncpy(result, s, r_size - 1);
    result[r_size - 1] = 0;
    for (last = result + strlen(result); last > result; last--)
    {
        if (!isspace((int)*(last - 1)))
        {
            break;
        }
    }
    *last = 0;
}

void strstrip_for_getstring(const char *s, char *result, unsigned int r_size)
{
    if (s == NULL)
    {
        return;
    }
    if (result == NULL)
    {
        return;
    }
    if (r_size == 0)
    {
        return;
    }

    char *last = NULL;

    while (isspace((int)*s) && *s)
    {
        s++;
    }
    memset(result, 0, r_size);
    strncpy(result, s, r_size - 1);
    result[r_size - 1] = 0;
    for (last = result + strlen(result); last > result; last--)
    {
        if (!isspace((int)*(last - 1)))
        {
            break;
        }
    }
    *last = 0;

    char *pCheck = result;
    char *pBlankFound;
    char *substr = NULL;
    char l_2[ASCIILINESZ + 1] = {0};
    char l_temp[ASCIILINESZ + 1] = {0};

    memset(l_2, 0, ASCIILINESZ + 1);
    memset(l_temp, 0, ASCIILINESZ + 1);
    while (!isspace((int)*pCheck) && *pCheck)
    {
        pCheck++;
    }
    if (pCheck == last)
    {
        return;
    }
    pCheck = result;
    do
    {
        if (*pCheck == ':')
        {
            break;
        }
        pCheck++;
    } while (pCheck != last);
    if (pCheck == last)
    {
        return;
    }
    if (result != pCheck)
    {
        pBlankFound = pCheck - 1;
        while (isspace((int)*pBlankFound))
        {
            *pBlankFound = 0;
            pBlankFound--;
        }
        strcpy(l_2, result);
    }
    substr = l_2;
    snprintf(l_temp, ASCIILINESZ + 1, "%s:", substr);
    pBlankFound = pCheck + 1;
    while (isspace((int)*pBlankFound) && *pBlankFound)
    {
        pBlankFound++;
    }
    memset(l_2, 0, ASCIILINESZ + 1);
    snprintf(l_2, ASCIILINESZ + 1, "%s%s", l_temp, pBlankFound);
    strncpy(result, l_2, r_size);
}
