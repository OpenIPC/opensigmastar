#ifndef _LIST_H_
#define _LIST_H_

#include <stddef.h>

struct list_head
{
    struct list_head *next;
    struct list_head *prev;
};

#define LIST_HEAD_INIT(name) { &(name), &(name) }
#define INIT_LIST_HEAD(ptr) do { (ptr)->next = (ptr); (ptr)->prev = (ptr); } while (0)

#define LIST_REMOVED_NEXT ((struct list_head *)1)
#define LIST_REMOVED_PREV ((struct list_head *)2)

#define list_entry(ptr, type, member) ((type *)((char *)(ptr) - offsetof(type, member)))

#define list_for_each(pos, head) for (pos = (head)->next; pos != (head); pos = pos->next)
#define list_for_each_safe(pos, n, head) \
    for (pos = (head)->next, n = pos->next; pos != (head); pos = n, n = pos->next)

static inline void list_add_tail(struct list_head *item, struct list_head *head)
{
    struct list_head *prev = head->prev;

    head->prev = item;
    item->next = head;
    item->prev = prev;
    prev->next = item;
}

static inline void list_del(struct list_head *entry)
{
    struct list_head *prev = entry->prev;
    struct list_head *next = entry->next;

    next->prev = prev;
    prev->next = next;
    entry->next = LIST_REMOVED_NEXT;
    entry->prev = LIST_REMOVED_PREV;
}

static inline int list_empty(const struct list_head *head)
{
    return head->next == head;
}

#endif
