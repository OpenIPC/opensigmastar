/*
 * Copyright (c) 2000-2011 by Nicolas Devillard.
 * MIT License, see LICENSE.iniparser
 *
 * iniparser 3.x, with the changes the panel library relies on:
 * results go to the caller's buffers, sections can be walked by position.
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

#include "iniparser.h"

#define ASCIILINESZ 9000
#define INI_INVALID_KEY ((char *)-1)

typedef enum
{
    LINE_UNPROCESSED,
    LINE_ERROR,
    LINE_EMPTY,
    LINE_COMMENT,
    LINE_SECTION,
    LINE_VALUE,
} line_status;

int iniparser_getnsec(dictionary *d)
{
    int i;
    int nsec;

    if (d == NULL)
    {
        return -1;
    }
    nsec = 0;
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            continue;
        }
        if (strchr(d->key[i], ':') == NULL)
        {
            nsec++;
        }
    }
    return nsec;
}

char *iniparser_getsecname(dictionary *d, int n)
{
    int i;
    int foundsec;

    if (d == NULL || n < 0)
    {
        return NULL;
    }
    foundsec = 0;
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            continue;
        }
        if (strchr(d->key[i], ':') == NULL)
        {
            foundsec++;
            if (foundsec > n)
            {
                break;
            }
        }
    }
    if (foundsec <= n)
    {
        return NULL;
    }
    return d->key[i];
}

void iniparser_dump(dictionary *d, FILE *f)
{
    int i;
    int fno;

    if (d == NULL || f == NULL)
    {
        return;
    }
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            continue;
        }
        if (d->val[i] != NULL)
        {
            fprintf(f, "[%s]=[%s]\n", d->key[i], d->val[i]);
        }
        else
        {
            fprintf(f, "[%s]=UNDEF\n", d->key[i]);
        }
    }
    fno = fileno(f);
    fsync(fno);
    return;
}

void iniparser_dump_ini(dictionary *d, FILE *f)
{
    int i;
    int j;
    char keym[ASCIILINESZ + 1];
    int nsec;
    char *secname;
    int seclen;
    int fno;

    if (d == NULL || f == NULL)
    {
        return;
    }
    fno = fileno(f);
    nsec = iniparser_getnsec(d);
    if (nsec <= 0)
    {
        for (i = 0; i < d->size; i++)
        {
            if (d->key[i] == NULL)
            {
                continue;
            }
            fprintf(f, "%s = %s\n", d->key[i], d->val[i]);
        }
        fsync(fno);
    }
    else
    {
        for (i = 0; i < nsec; i++)
        {
            secname = iniparser_getsecname(d, i);
            assert(secname);
            seclen = strlen(secname);
            fprintf(f, "\n[%s]\n", secname);
            snprintf(keym, ASCIILINESZ, "%s:", secname);
            for (j = 0; j < d->size; j++)
            {
                if (d->key[j] == NULL)
                {
                    continue;
                }
                if (strncmp(d->key[j], keym, seclen + 1) == 0)
                {
                    fprintf(f, "%-30s = %s\n", &d->key[j][seclen + 1], d->val[j] != NULL ? d->val[j] : "");
                }
            }
        }
        fprintf(f, "\n");
        fsync(fno);
    }
    return;
}

char *iniparser_getstring(dictionary *d, const char *key, char *def)
{
    char lc_key[ASCIILINESZ + 1] = {0};
    char *sval = NULL;
    char non_blank_key[ASCIILINESZ + 1] = {0};

    if (d == NULL || key == NULL)
    {
        return def;
    }
    strstrip_for_getstring(key, non_blank_key, ASCIILINESZ + 1);
    strlwc(non_blank_key, lc_key, ASCIILINESZ + 1);
    sval = dictionary_get(d, lc_key, def);
    return sval;
}

int iniparser_getint(dictionary *d, const char *key, int notfound)
{
    char *str = iniparser_getstring(d, key, INI_INVALID_KEY);

    if (str == INI_INVALID_KEY)
    {
        return notfound;
    }
    return strtol(str, 0, 0);
}

unsigned int iniparser_getunsignedint(dictionary *d, const char *key, unsigned int notfound)
{
    char *str = iniparser_getstring(d, key, INI_INVALID_KEY);

    if (str == INI_INVALID_KEY)
    {
        return notfound;
    }
    return strtoul(str, 0, 0);
}

double iniparser_getdouble(dictionary *d, char *key, double notfound)
{
    char *str = iniparser_getstring(d, key, INI_INVALID_KEY);

    if (str == INI_INVALID_KEY)
    {
        return notfound;
    }
    return atof(str);
}

int iniparser_getboolean(dictionary *d, const char *key, int notfound)
{
    char *c = iniparser_getstring(d, key, INI_INVALID_KEY);
    int ret;

    if (c == INI_INVALID_KEY)
    {
        return notfound;
    }
    if (*c == 'y' || *c == 'Y' || *c == '1' || *c == 't' || *c == 'T')
    {
        ret = 1;
    }
    else if (*c == 'n' || *c == 'N' || *c == '0' || *c == 'f' || *c == 'F')
    {
        ret = 0;
    }
    else
    {
        ret = notfound;
    }
    return ret;
}

int iniparser_find_entry(dictionary *ini, char *entry)
{
    int found = 0;

    if (iniparser_getstring(ini, entry, INI_INVALID_KEY) != INI_INVALID_KEY)
    {
        found = 1;
    }
    return found;
}

int iniparser_setstring(dictionary *ini, const char *entry, char *val)
{
    char lwc_key[ASCIILINESZ + 1] = {0};

    strlwc(entry, lwc_key, ASCIILINESZ + 1);
    return dictionary_set(ini, lwc_key, val);
}

void iniparser_unset(dictionary *ini, char *entry)
{
    char lwc_key[ASCIILINESZ + 1] = {0};

    strlwc(entry, lwc_key, ASCIILINESZ + 1);
    dictionary_unset(ini, lwc_key);
}

static line_status iniparser_line(char *input_line, char *section, char *key, char *value)
{
    line_status sta;
    char line[ASCIILINESZ + 1];
    int len;

    if (input_line != NULL)
    {
        char strip_line[ASCIILINESZ + 1] = {0};

        strstrip(input_line, strip_line, ASCIILINESZ + 1);
        strncpy(line, strip_line, ASCIILINESZ);
    }
    line[ASCIILINESZ] = 0;
    len = (int)strlen(line);
    sta = LINE_UNPROCESSED;
    if (len < 1)
    {
        sta = LINE_EMPTY;
    }
    else if (line[0] == '#')
    {
        sta = LINE_COMMENT;
    }
    else if (line[0] == '[' && line[len - 1] == ']')
    {
        sscanf(line, "[%[^]]", section);
        if (section != NULL)
        {
            char strip_section[ASCIILINESZ + 1] = {0};
            char lwc_section[ASCIILINESZ + 1] = {0};

            strstrip(section, strip_section, ASCIILINESZ + 1);
            strlwc(strip_section, lwc_section, ASCIILINESZ + 1);
            strncpy(section, lwc_section, ASCIILINESZ);
        }
        sta = LINE_SECTION;
    }
    else if (sscanf(line, "%[^=] = \"%[^\"]\"", key, value) == 2 ||
             sscanf(line, "%[^=] = '%[^']'", key, value) == 2 ||
             sscanf(line, "%[^=] = %[^;#]", key, value) == 2)
    {
        if (key != NULL)
        {
            char strip_key[ASCIILINESZ + 1] = {0};
            char lwc_key[ASCIILINESZ + 1] = {0};

            strstrip(key, strip_key, ASCIILINESZ + 1);
            strlwc(strip_key, lwc_key, ASCIILINESZ + 1);
            strncpy(key, lwc_key, ASCIILINESZ);
        }
        if (value != NULL)
        {
            char strip_value[ASCIILINESZ + 1] = {0};

            strstrip(value, strip_value, ASCIILINESZ + 1);
            strncpy(value, strip_value, ASCIILINESZ);
        }
        if (value != NULL && (!strcmp(value, "\"\"") || !strcmp(value, "''")))
        {
            value[0] = 0;
        }
        sta = LINE_VALUE;
    }
    else if (sscanf(line, "%[^=] = %[;#]", key, value) == 2 || sscanf(line, "%[^=] %[=]", key, value) == 2)
    {
        if (key != NULL)
        {
            char strip_key[ASCIILINESZ + 1] = {0};
            char lwc_key[ASCIILINESZ + 1] = {0};

            strstrip(key, strip_key, ASCIILINESZ + 1);
            strlwc(strip_key, lwc_key, ASCIILINESZ + 1);
            strncpy(key, lwc_key, ASCIILINESZ);
        }
        value[0] = 0;
        sta = LINE_VALUE;
    }
    else
    {
        sta = LINE_ERROR;
    }
    return sta;
}

dictionary *iniparser_load(const char *ininame)
{
    FILE *in;
    char line[ASCIILINESZ + 1];
    char section[ASCIILINESZ + 1];
    char key[ASCIILINESZ + 1];
    char tmp[ASCIILINESZ + 1];
    char val[ASCIILINESZ + 1];
    char *substr1 = NULL;
    char *substr2 = NULL;
    int last = 0;
    int len;
    int lineno = 0;
    int errs = 0;
    dictionary *dict;
    int end;

    if (ininame == NULL)
    {
        return NULL;
    }
    in = fopen(ininame, "r");
    if (in == NULL)
    {
        fprintf(stderr, "iniparser: cannot open %s\n", ininame);
        return NULL;
    }
    dict = dictionary_new(0);
    if (dict == NULL)
    {
        fclose(in);
        return NULL;
    }
    memset(line, 0, ASCIILINESZ + 1);
    memset(section, 0, ASCIILINESZ + 1);
    memset(key, 0, ASCIILINESZ + 1);
    memset(tmp, 0, ASCIILINESZ + 1);
    memset(val, 0, ASCIILINESZ + 1);
    last = 0;
    while (fgets(line + last, ASCIILINESZ + 1 - last, in) != 0)
    {
        end = 0;
        lineno++;
        len = strlen(line);
        end = len - 1;
        if (len == ASCIILINESZ && line[end] != '\n')
        {
            fprintf(stderr, "iniparser: input line too long in %s (%d)\n", ininame, lineno);
            dictionary_del(dict);
            fclose(in);
            return NULL;
        }
        while (len > 0 && (line[end] == '\n' || line[end] == '\r' || isspace(line[end])))
        {
            line[end] = 0;
            len--;
            end = len - 1;
        }
        if (len > 0 && line[end] == '\\')
        {
            last = end;
        }
        else
        {
            last = 0;
            switch (iniparser_line(line, section, key, val))
            {
                case LINE_SECTION:
                    errs = dictionary_set(dict, section, NULL);
                    break;
                case LINE_VALUE:
                    substr1 = section;
                    substr2 = key;
                    snprintf(tmp, ASCIILINESZ + 1, "%s:%s", substr1, substr2);
                    errs = dictionary_set(dict, tmp, val);
                    break;
                case LINE_ERROR:
                    fprintf(stderr, "iniparser: syntax error in %s (%d):\n", ininame, lineno);
                    fprintf(stderr, "-> %s\n", line);
                    errs++;
                    break;
                case LINE_EMPTY:
                case LINE_COMMENT:
                    break;
                default:
                    break;
            }
            memset(line, 0, ASCIILINESZ);
            last = 0;
            if (errs < 0)
            {
                fprintf(stderr, "iniparser: memory allocation failure\n");
                break;
            }
        }
    }
    if (errs != 0)
    {
        dictionary_del(dict);
        dict = NULL;
    }
    fclose(in);
    return dict;
}

void iniparser_freedict(dictionary *d)
{
    dictionary_del(d);
}

char *iniparser_getVal(dictionary *d, char *section, int i)
{
    if (d == NULL)
    {
        return NULL;
    }

    char lwc_section[ASCIILINESZ + 1] = {0};

    strlwc(section, lwc_section, ASCIILINESZ + 1);
    return dictionary_getVal(d, lwc_section, i);
}

int iniparser_getNumberOfSection(dictionary *d, char *section)
{
    char lwc_section[ASCIILINESZ + 1] = {0};

    strlwc(section, lwc_section, ASCIILINESZ + 1);
    return dictionary_getNumberOfSection(d, lwc_section);
}
