#ifndef _IMPL_SYS_HAL_COMMON_HASHTABLE_H_
#define _IMPL_SYS_HAL_COMMON_HASHTABLE_H_

#include "cam_os_wrapper.h"

typedef int (*comparison_t)(void *, void *, int);

typedef int (*hash_t)(void *, int);

struct SsHtNode_s
{
    struct SsHtNode_s *next;
    unsigned int *key_reg;
    unsigned int *value;
};

typedef struct SsHtNode_s SsHtNode_t;

struct HasSsHtable_s
{
    int size;
    int threshold;
    int capacity;
    int RefCnt;
    int key_reg_size;
    int value_size;
    comparison_t compare;
    hash_t hash;
    SsHtNode_t **nodes;
};

typedef struct HasSsHtable_s HasSsHtable_t;

int SsHtSetup(HasSsHtable_t *table, int key_reg_size, int value_size, int capacity);

int SsHtDestroy(HasSsHtable_t *table);

int SsHtInsert(HasSsHtable_t *table, void *key_reg, void *value);

int SsHtContains(HasSsHtable_t *table, void *key_reg);

void *SsHtLookup(HasSsHtable_t *table, void *key_reg);

u8 SsHtIsInitialized(HasSsHtable_t *table);

#endif
