#include "cam_os_wrapper.h"
#include "hashtable.h"

int SsHtDefaultHash(void *raw_key_reg, int key_reg_size)
{
    return *(int *)raw_key_reg;
}

int SsHtDefaultCompare(void *first_key_reg, void *second_key_reg, int key_reg_size)
{
    return CamOsMemcmp(first_key_reg, second_key_reg, key_reg_size);
}

int SsHtIsEmpty(HasSsHtable_t *table)
{
    if (table == NULL)
    {
        return SS_HT_ERROR;
    }
    return table->size == 0;
}

u8 SsHtIsInitialized(HasSsHtable_t *table)
{
    return table != NULL && table->nodes != NULL;
}

int SsHtMove(HasSsHtable_t *first, HasSsHtable_t *second)
{
    if (first == NULL || !SsHtIsInitialized(second))
    {
        return SS_HT_ERROR;
    }
    *first        = *second;
    second->nodes = NULL;
    return SS_HT_SUCCESS;
}

void SsHtIntSwap(int *first, int *second)
{
    int temp = *first;

    *first  = *second;
    *second = temp;
}

void SsHtPointerSwap(void **first, void **second)
{
    void *temp = *first;

    *first  = *second;
    *second = temp;
}

int SsHtSwap(HasSsHtable_t *first, HasSsHtable_t *second)
{
    if (!SsHtIsInitialized(first) || !SsHtIsInitialized(second))
    {
        return SS_HT_ERROR;
    }
    SsHtIntSwap(&first->key_reg_size, &second->key_reg_size);
    SsHtIntSwap(&first->value_size, &second->value_size);
    SsHtIntSwap(&first->size, &second->size);
    SsHtPointerSwap((void **)&first->hash, (void **)&second->hash);
    SsHtPointerSwap((void **)&first->compare, (void **)&second->compare);
    SsHtPointerSwap((void **)&first->nodes, (void **)&second->nodes);
    return SS_HT_SUCCESS;
}

int SsHtHash(const HasSsHtable_t *table, void *key_reg)
{
    return table->hash(key_reg, table->key_reg_size) % table->capacity;
}

u8 SsHtEqual(const HasSsHtable_t *table, void *first_key_reg, void *second_key_reg)
{
    return table->compare(first_key_reg, second_key_reg, table->key_reg_size) == 0;
}

int SsHtContains(HasSsHtable_t *table, void *key_reg)
{
    int         index;
    SsHtNode_t *node;

    if (!SsHtIsInitialized(table) || key_reg == NULL)
    {
        return SS_HT_ERROR;
    }
    index = SsHtHash(table, key_reg);
    for (node = table->nodes[index]; node; node = node->next)
    {
        if (SsHtEqual(table, key_reg, node->key_reg))
        {
            return SS_HT_FOUND;
        }
    }
    return SS_HT_NOT_FOUND;
}

void *SsHtLookup(HasSsHtable_t *table, void *key_reg)
{
    SsHtNode_t *node;
    int         index;

    if (table == NULL || key_reg == NULL)
    {
        return NULL;
    }
    index = SsHtHash(table, key_reg);
    for (node = table->nodes[index]; node; node = node->next)
    {
        if (SsHtEqual(table, key_reg, node->key_reg))
        {
            return node->value;
        }
    }
    return NULL;
}

const void *SsHtConstLookup(const HasSsHtable_t *table, void *key_reg)
{
    return SsHtLookup((HasSsHtable_t *)table, key_reg);
}

u8 SsHtShouldGrow(HasSsHtable_t *table)
{
    return table->size == table->capacity;
}

u8 SsHtShouldShrink(HasSsHtable_t *table)
{
    return table->size == 0;
}

SsHtNode_t *SsHtCreateNode(HasSsHtable_t *table, void *key_reg, void *value, SsHtNode_t *next)
{
    SsHtNode_t *node = CamOsMemAlloc(sizeof(*node));

    if (node == NULL)
    {
        return NULL;
    }
    node->key_reg = CamOsMemAlloc(table->key_reg_size);
    if (node->key_reg == NULL)
    {
        CamOsMemRelease(node);
        return NULL;
    }
    node->value = CamOsMemAlloc(table->value_size);
    if (node->value == NULL)
    {
        CamOsMemRelease(node->key_reg);
        node->key_reg = NULL;
        CamOsMemRelease(node);
        return NULL;
    }
    CamOsMemcpy(node->key_reg, key_reg, table->key_reg_size);
    CamOsMemcpy(node->value, value, table->value_size);
    node->next = next;
    return node;
}

int SsHtPushFront(HasSsHtable_t *table, int index, void *key_reg, void *value)
{
    table->nodes[index] = SsHtCreateNode(table, key_reg, value, table->nodes[index]);
    return table->nodes[index] == NULL ? SS_HT_ERROR : SS_HT_SUCCESS;
}

void SsHtDestroyNode(SsHtNode_t *node)
{
    if (node == NULL)
    {
        return;
    }
    if (node->key_reg)
    {
        CamOsMemRelease(node->key_reg);
        node->key_reg = NULL;
    }
    if (node->value)
    {
        CamOsMemRelease(node->value);
        node->value = NULL;
    }
    CamOsMemRelease(node);
}

int SsHtDestroy(HasSsHtable_t *table)
{
    SsHtNode_t *node;
    SsHtNode_t *next;
    int         chain;

    if (!SsHtIsInitialized(table))
    {
        return SS_HT_ERROR;
    }
    for (chain = 0; chain < table->capacity; ++chain)
    {
        node = table->nodes[chain];
        while (node)
        {
            next = node->next;
            SsHtDestroyNode(node);
            node = next;
        }
    }
    CamOsMemRelease(table->nodes);
    return SS_HT_SUCCESS;
}

int SsHtAllocate(HasSsHtable_t *table, int capacity)
{
    table->nodes = CamOsMemAlloc(capacity * sizeof(SsHtNode_t *));
    if (table->nodes == NULL)
    {
        return SS_HT_ERROR;
    }
    CamOsMemset(table->nodes, 0, capacity * sizeof(SsHtNode_t *));
    table->capacity  = capacity;
    table->threshold = capacity * SS_HT_LOAD_FACTOR;
    return SS_HT_SUCCESS;
}

int SsHtSetup(HasSsHtable_t *table, int key_reg_size, int value_size, int capacity)
{
    if (table == NULL)
    {
        return SS_HT_ERROR;
    }
    if (capacity < SS_HT_MINIMUM_CAPACITY)
    {
        capacity = SS_HT_MINIMUM_CAPACITY;
    }
    if (SsHtAllocate(table, capacity) == SS_HT_ERROR)
    {
        return SS_HT_ERROR;
    }
    table->key_reg_size = key_reg_size;
    table->value_size   = value_size;
    table->hash         = SsHtDefaultHash;
    table->compare      = SsHtDefaultCompare;
    table->size         = 0;
    return SS_HT_SUCCESS;
}

int SsHtCopy(HasSsHtable_t *first, HasSsHtable_t *second)
{
    int         chain;
    SsHtNode_t *node;

    if (first == NULL || !SsHtIsInitialized(second))
    {
        return SS_HT_ERROR;
    }
    if (SsHtAllocate(first, second->capacity) == SS_HT_ERROR)
    {
        return SS_HT_ERROR;
    }
    first->key_reg_size = second->key_reg_size;
    first->value_size   = second->value_size;
    first->hash         = second->hash;
    first->compare      = second->compare;
    first->size         = second->size;
    for (chain = 0; chain < second->capacity; ++chain)
    {
        for (node = second->nodes[chain]; node; node = node->next)
        {
            if (SsHtPushFront(first, chain, node->key_reg, node->value) == SS_HT_ERROR)
            {
                return SS_HT_ERROR;
            }
        }
    }
    return SS_HT_SUCCESS;
}

int SsHtClear(HasSsHtable_t *table)
{
    if (table == NULL || table->nodes == NULL)
    {
        return SS_HT_ERROR;
    }
    SsHtDestroy(table);
    SsHtAllocate(table, SS_HT_MINIMUM_CAPACITY);
    table->size = 0;
    return SS_HT_SUCCESS;
}

void SsHtReHash(HasSsHtable_t *table, SsHtNode_t **old, int old_capacity)
{
    SsHtNode_t *node;
    SsHtNode_t *next;
    int         new_index;
    int         chain;

    for (chain = 0; chain < old_capacity; ++chain)
    {
        for (node = old[chain]; node;)
        {
            next                    = node->next;
            new_index               = SsHtHash(table, node->key_reg);
            node->next              = table->nodes[new_index];
            table->nodes[new_index] = node;
            node                    = next;
        }
    }
}

int SsHtReSize(HasSsHtable_t *table, int new_capacity)
{
    SsHtNode_t **old;
    int          old_capacity = table->capacity;

    if (new_capacity < SS_HT_MINIMUM_CAPACITY)
    {
        if (table->capacity <= SS_HT_MINIMUM_CAPACITY)
        {
            return SS_HT_SUCCESS;
        }
        new_capacity = SS_HT_MINIMUM_CAPACITY;
    }
    old = table->nodes;
    if (SsHtAllocate(table, new_capacity) == SS_HT_ERROR)
    {
        return SS_HT_ERROR;
    }
    SsHtReHash(table, old, old_capacity);
    CamOsMemRelease(old);
    return SS_HT_SUCCESS;
}

int SsHtReserve(HasSsHtable_t *table, int minimum_capacity)
{
    if (!SsHtIsInitialized(table))
    {
        return SS_HT_ERROR;
    }
    if (table->threshold < minimum_capacity)
    {
        return SsHtReSize(table, minimum_capacity / SS_HT_LOAD_FACTOR);
    }
    return SS_HT_SUCCESS;
}

int SsHtAdjustCapacity(HasSsHtable_t *table)
{
    return SsHtReSize(table, table->size * SS_HT_GROWTH_FACTOR);
}

int SsHtInsert(HasSsHtable_t *table, void *key_reg, void *value)
{
    int         index;
    SsHtNode_t *node;

    if (!SsHtIsInitialized(table) || key_reg == NULL)
    {
        return SS_HT_ERROR;
    }
    if (SsHtShouldGrow(table))
    {
        SsHtAdjustCapacity(table);
    }
    index = SsHtHash(table, key_reg);
    for (node = table->nodes[index]; node; node = node->next)
    {
        if (SsHtEqual(table, key_reg, node->key_reg))
        {
            CamOsMemcpy(node->value, value, table->value_size);
            return SS_HT_UPDATED;
        }
    }
    if (SsHtPushFront(table, index, key_reg, value) == SS_HT_ERROR)
    {
        return SS_HT_ERROR;
    }
    ++table->size;
    return SS_HT_SUCCESS;
}

int SsHtErase(HasSsHtable_t *table, void *key_reg)
{
    SsHtNode_t *node;
    SsHtNode_t *previous = NULL;
    int         index;

    if (table == NULL || key_reg == NULL)
    {
        return SS_HT_ERROR;
    }
    index = SsHtHash(table, key_reg);
    for (node = table->nodes[index]; node; node = node->next)
    {
        if (SsHtEqual(table, key_reg, node->key_reg))
        {
            if (previous)
            {
                previous->next = node->next;
            }
            else
            {
                table->nodes[index] = node->next;
            }
            SsHtDestroyNode(node);
            --table->size;
            if (SsHtShouldShrink(table) && SsHtAdjustCapacity(table) == SS_HT_ERROR)
            {
                return SS_HT_ERROR;
            }
            return SS_HT_SUCCESS;
        }
        previous = node;
    }
    return SS_HT_NOT_FOUND;
}
