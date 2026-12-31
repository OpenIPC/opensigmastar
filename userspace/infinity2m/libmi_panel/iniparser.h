/*
 * Copyright (c) 2000-2011 by Nicolas Devillard.
 * MIT License, see LICENSE.iniparser
 *
 * iniparser 3.x, with the changes the panel library relies on:
 * results go to the caller's buffers, sections can be walked by position.
 */

#ifndef _INIPARSER_H_
#define _INIPARSER_H_

#include <stdio.h>

typedef struct
{
    int n;
    int size;
    char **val;
    char **key;
    unsigned int *hash;
} dictionary;

unsigned int dictionary_hash(char *key);
dictionary *dictionary_new(int size);
void dictionary_del(dictionary *d);
char *dictionary_get(dictionary *d, char *key, char *def);
int dictionary_set(dictionary *d, char *key, char *val);
void dictionary_unset(dictionary *d, char *key);
void dictionary_dump(dictionary *d, FILE *out);
char *dictionary_getVal(dictionary *d, char *section, int i);
int dictionary_getNumberOfSection(dictionary *d, char *section);
int iniparser_getnsec(dictionary *d);
char *iniparser_getsecname(dictionary *d, int n);
void iniparser_dump(dictionary *d, FILE *f);
void iniparser_dump_ini(dictionary *d, FILE *f);
char *iniparser_getstring(dictionary *d, const char *key, char *def);
int iniparser_getint(dictionary *d, const char *key, int notfound);
unsigned int iniparser_getunsignedint(dictionary *d, const char *key, unsigned int notfound);
double iniparser_getdouble(dictionary *d, char *key, double notfound);
int iniparser_getboolean(dictionary *d, const char *key, int notfound);
int iniparser_find_entry(dictionary *ini, char *entry);
int iniparser_setstring(dictionary *ini, const char *entry, char *val);
void iniparser_unset(dictionary *ini, char *entry);
dictionary *iniparser_load(const char *ininame);
void iniparser_freedict(dictionary *d);
char *iniparser_getVal(dictionary *d, char *section, int i);
int iniparser_getNumberOfSection(dictionary *d, char *section);
void strlwc(const char *s, char *result, unsigned int r_size);
void strupc(const char *s, char *result, unsigned int r_size);
char *strskp(char *s);
void strcrop(const char *s, char *result, unsigned int r_size);
void strstrip(const char *s, char *result, unsigned int r_size);
void strstrip_for_getstring(const char *s, char *result, unsigned int r_size);

#endif
