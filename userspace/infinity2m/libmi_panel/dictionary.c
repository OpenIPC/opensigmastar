/*
 * Copyright (c) 2000-2011 by Nicolas Devillard.
 * MIT License, see LICENSE.iniparser
 *
 * iniparser 3.x, with the changes the panel library relies on:
 * results go to the caller's buffers, sections can be walked by position.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "iniparser.h"

#define DICTMINSZ 128

static void *mem_double(void *ptr, int size)
{
    void *newptr = calloc(size * 2, 1);

    if (newptr == NULL)
    {
        return NULL;
    }
    memcpy(newptr, ptr, size);
    free(ptr);
    return newptr;
}

static char *xstrdup(char *s)
{
    char *t;

    if (s == NULL)
    {
        return NULL;
    }
    t = malloc(strlen(s) + 1);
    if (t != NULL)
    {
        strncpy(t, s, strlen(s));
        t[strlen(s)] = 0;
    }
    return t;
}

unsigned int dictionary_hash(char *key)
{
    int len = strlen(key);
    unsigned int hash = 0;
    int i;

    for (i = 0; i < len; i++)
    {
        hash += (unsigned int)key[i];
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

dictionary *dictionary_new(int size)
{
    dictionary *d;

    if (size < DICTMINSZ)
    {
        size = DICTMINSZ;
    }
    d = calloc(1, sizeof(dictionary));
    if (d == NULL)
    {
        return NULL;
    }
    d->n = 0;
    d->size = size;
    d->val = calloc(size, sizeof(char *));
    d->key = calloc(size, sizeof(char *));
    d->hash = calloc(size, sizeof(unsigned int));
    return d;
}

void dictionary_del(dictionary *d)
{
    int i;

    if (d == NULL)
    {
        return;
    }
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] != NULL)
        {
            free(d->key[i]);
        }
        if (d->val[i] != NULL)
        {
            free(d->val[i]);
        }
    }
    free(d->val);
    free(d->key);
    free(d->hash);
    free(d);
    return;
}

char *dictionary_get(dictionary *d, char *key, char *def)
{
    unsigned int hash = dictionary_hash(key);
    int i;

    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            continue;
        }
        if (hash == d->hash[i])
        {
            if (strcmp(key, d->key[i]) == 0)
            {
                return d->val[i];
            }
        }
    }
    return def;
}

int dictionary_set(dictionary *d, char *key, char *val)
{
    int i;
    unsigned int hash;

    if (d == NULL || key == NULL)
    {
        return -1;
    }
    hash = dictionary_hash(key);
    if (d->n > 0)
    {
        for (i = 0; i < d->size; i++)
        {
            if (d->key[i] == NULL)
            {
                continue;
            }
            if (hash == d->hash[i])
            {
                if (strcmp(key, d->key[i]) == 0)
                {
                    if (d->val[i] != NULL)
                    {
                        free(d->val[i]);
                    }
                    d->val[i] = val ? xstrdup(val) : NULL;
                    return 0;
                }
            }
        }
    }
    if (d->n == d->size)
    {
        d->val = mem_double(d->val, d->size * sizeof(char *));
        d->key = mem_double(d->key, d->size * sizeof(char *));
        d->hash = mem_double(d->hash, d->size * sizeof(char *));
        if (d->val == NULL || d->key == NULL || d->hash == NULL)
        {
            return -1;
        }
        d->size *= 2;
    }
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            break;
        }
    }
    d->key[i] = xstrdup(key);
    d->val[i] = val ? xstrdup(val) : NULL;
    d->hash[i] = hash;
    d->n++;
    return 0;
}

void dictionary_unset(dictionary *d, char *key)
{
    unsigned int hash;
    int i;

    if (key == NULL)
    {
        return;
    }
    hash = dictionary_hash(key);
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            continue;
        }
        if (hash == d->hash[i])
        {
            if (strcmp(key, d->key[i]) == 0)
            {
                break;
            }
        }
    }
    if (i >= d->size)
    {
        return;
    }
    free(d->key[i]);
    d->key[i] = NULL;
    if (d->val[i] != NULL)
    {
        free(d->val[i]);
        d->val[i] = NULL;
    }
    d->hash[i] = 0;
    d->n--;
}

void dictionary_dump(dictionary *d, FILE *out)
{
    int i;

    if (d == NULL || out == NULL)
    {
        return;
    }
    if (d->n < 1)
    {
        fprintf(out, "empty dictionary\n");
        return;
    }
    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] != NULL)
        {
            fprintf(out, "%20s\t[%s]\n", d->key[i], d->val[i] ? d->val[i] : "UNDEF");
        }
    }
}

char *dictionary_getVal(dictionary *d, char *section, int i)
{
    int a;
    int len = strlen(section);

    if (d == NULL)
    {
        return NULL;
    }
    if (d->n <= 0)
    {
        puts("empty dictionary");
        return NULL;
    }
    for (a = 0; a < d->size; a++)
    {
        if (d->key[a] == NULL)
        {
            continue;
        }
        if (strncmp(section, d->key[a], len) == 0)
        {
            return d->val[a + i];
        }
    }
    return NULL;
}

int dictionary_getNumberOfSection(dictionary *d, char *section)
{
    int i;
    int foundsec = 0;
    int len = strlen(section);

    for (i = 0; i < d->size; i++)
    {
        if (d->key[i] == NULL)
        {
            continue;
        }
        if (strncmp(section, d->key[i], len) == 0)
        {
            foundsec++;
        }
    }
    if (foundsec == 0)
    {
        return 0;
    }
    return foundsec - 1;
}
