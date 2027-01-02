#ifndef _IMPL_SYS_HAL_COMMON_HASHTABLE_H_
#define _IMPL_SYS_HAL_COMMON_HASHTABLE_H_

#include "cam_os_wrapper.h"

#define SS_HT_MINIMUM_CAPACITY 8
#define SS_HT_LOAD_FACTOR      5
#define SS_HT_GROWTH_FACTOR    2

#define SS_HT_SUCCESS   0
#define SS_HT_UPDATED   1
#define SS_HT_NOT_FOUND 0
#define SS_HT_FOUND     1
#define SS_HT_ERROR     (-1)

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

int SsHtDefaultHash(void *raw_key_reg, int key_reg_size);

int SsHtDefaultCompare(void *first_key_reg, void *second_key_reg, int key_reg_size);

int SsHtIsEmpty(HasSsHtable_t *table);

u8 SsHtIsInitialized(HasSsHtable_t *table);

int SsHtMove(HasSsHtable_t *first, HasSsHtable_t *second);

void SsHtIntSwap(int *first, int *second);

void SsHtPointerSwap(void **first, void **second);

int SsHtSwap(HasSsHtable_t *first, HasSsHtable_t *second);

int SsHtHash(const HasSsHtable_t *table, void *key_reg);

u8 SsHtEqual(const HasSsHtable_t *table, void *first_key_reg, void *second_key_reg);

int SsHtContains(HasSsHtable_t *table, void *key_reg);

void *SsHtLookup(HasSsHtable_t *table, void *key_reg);

const void *SsHtConstLookup(const HasSsHtable_t *table, void *key_reg);

u8 SsHtShouldGrow(HasSsHtable_t *table);

u8 SsHtShouldShrink(HasSsHtable_t *table);

SsHtNode_t *SsHtCreateNode(HasSsHtable_t *table, void *key_reg, void *value, SsHtNode_t *next);

int SsHtPushFront(HasSsHtable_t *table, int index, void *key_reg, void *value);

void SsHtDestroyNode(SsHtNode_t *node);

int SsHtDestroy(HasSsHtable_t *table);

int SsHtAllocate(HasSsHtable_t *table, int capacity);

int SsHtSetup(HasSsHtable_t *table, int key_reg_size, int value_size, int capacity);

int SsHtCopy(HasSsHtable_t *first, HasSsHtable_t *second);

int SsHtClear(HasSsHtable_t *table);

void SsHtReHash(HasSsHtable_t *table, SsHtNode_t **old, int old_capacity);

int SsHtReSize(HasSsHtable_t *table, int new_capacity);

int SsHtReserve(HasSsHtable_t *table, int minimum_capacity);

int SsHtAdjustCapacity(HasSsHtable_t *table);

int SsHtInsert(HasSsHtable_t *table, void *key_reg, void *value);

int SsHtErase(HasSsHtable_t *table, void *key_reg);

#endif
