#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/gfp.h>
#include <linux/swap.h>
#include <linux/highmem.h>
#include <linux/shrinker.h>
#include <linux/mutex.h>
#include <linux/sched.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_cust_heap_impl.h"
#include "mi_sys_sysmem_heap_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43

#define MI_SYS_NUM_ALLOC_ORDERS 9

static gfp_t high_order_gfp_flags = (__GFP_ZERO | __GFP_NOWARN | __GFP_NORETRY);
static gfp_t low_order_gfp_flags = (__GFP_ZERO | __GFP_NOWARN);
static const unsigned int mi_sysmem_orders[MI_SYS_NUM_ALLOC_ORDERS] = {8, 7, 6, 5, 4, 3, 2, 1, 0};

struct mi_sysmem_page_pool_s
{
    struct list_head page_cache_list;
    unsigned int order;
    gfp_t gfp_mask;
    struct mutex mutex;
    int high_count;
    int low_count;
};
typedef struct mi_sysmem_page_pool_s mi_sysmem_page_pool_t;

struct mi_sysmem_heap_s
{
    mi_sysmem_page_pool_t cached_pools[MI_SYS_NUM_ALLOC_ORDERS];
    struct shrinker shrinker;
    struct list_head sgtable_used_list;
};
typedef struct mi_sysmem_heap_s mi_sysmem_heap_t;

struct kmem_cache *g_mi_sysmem_sgtable_info_cachep;
DEFINE_MUTEX(gl_global_sysmem_mutex);

void _calc_sysmem_pool_size(void *priv, unsigned long *total, unsigned long *avail)
{
    int i;
    MI_PHY phyAddr;
    struct page *page, *page_tmp;
    mi_sysmem_sgtable_info_t *sgti, *sgti_tmp;
    mi_sysmem_page_pool_t *pool;
    mi_sysmem_heap_t *heap = (mi_sysmem_heap_t *)priv;

    *avail = 0;
    for (i = 0; i < MI_SYS_NUM_ALLOC_ORDERS; i++)
    {
        pool = &heap->cached_pools[i];
        mutex_lock(&pool->mutex);
        if (!list_empty(&pool->page_cache_list))
        {
            list_for_each_entry_safe(page, page_tmp, &pool->page_cache_list, lru)
            {
                MI_SYS_BUG_ON(102, !page);
                phyAddr = mi_sys_Cpu2Miu_BusAddr(page_to_phys(page));
                *avail += PAGE_SIZE << compound_order(page);
            }
        }
        else
        {
            MI_SYS_BUG_ON(109, pool->high_count || pool->low_count);
        }
        mutex_unlock(&pool->mutex);
    }

    *total = 0;
    list_for_each_entry_safe(sgti, sgti_tmp, &heap->sgtable_used_list, stl)
    {
        *total += sgti->length;
    }
    *total += *avail;
}

void _dump_sysmem_pool(MI_SYS_DEBUG_HANDLE_t handle, void *priv)
{
    int i;
    MI_PHY phyAddr;
    struct page *page, *page_tmp;
    struct scatterlist *sg;
    mi_sysmem_sgtable_info_t *sgti, *sgti_tmp;
    mi_sysmem_page_pool_t *pool;
    mi_sysmem_heap_t *heap = (mi_sysmem_heap_t *)priv;

    handle.OnPrintOut(handle, "\neach page info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s\n", "phyaddr", "length", "sgtable", "used_flag", "task_name");

    mutex_lock(&gl_global_sysmem_mutex);
    list_for_each_entry_safe(sgti, sgti_tmp, &heap->sgtable_used_list, stl)
    {
        MI_SYS_BUG_ON(145, !sgti->sg_table);
        for_each_sg(sgti->sg_table->sgl, sg, sgti->sg_table->nents, i)
        {
            struct page *page = sg_page(sg);
            unsigned long len = sg->length;

            MI_SYS_BUG_ON(151, !page);
            phyAddr = mi_sys_Cpu2Miu_BusAddr(page_to_phys(page));
            MI_SYS_BUG_ON(153, len != PAGE_SIZE << compound_order(page));
            if (!sgti->buf_name || !strlen(sgti->buf_name))
            {
                handle.OnPrintOut(handle, "%20llx%20lx%20p%20x%20s\n", phyAddr, len, sgti->sg_table, sgti->used, sgti->task_comm);
            }
            else
            {
                handle.OnPrintOut(handle, "%20llx%20lx%20p%20x%20s\n", phyAddr, len, sgti->sg_table, sgti->used, sgti->buf_name);
            }
        }
    }
    mutex_unlock(&gl_global_sysmem_mutex);

    for (i = 0; i < MI_SYS_NUM_ALLOC_ORDERS; i++)
    {
        pool = &heap->cached_pools[i];
        mutex_lock(&pool->mutex);
        if (!list_empty(&pool->page_cache_list))
        {
            list_for_each_entry_safe(page, page_tmp, &pool->page_cache_list, lru)
            {
                unsigned long len = PAGE_SIZE << compound_order(page);
                phyAddr = mi_sys_Cpu2Miu_BusAddr(page_to_phys(page));
                handle.OnPrintOut(handle, "%20llx%20lx%20p%20x%20s\n", phyAddr, len, NULL, 0, "NA");
            }
        }
        else
        {
            MI_SYS_BUG_ON(185, pool->high_count || pool->low_count);
        }
        mutex_unlock(&pool->mutex);
    }

    handle.OnPrintOut(handle, "\n-----------------------------------------------------------------------------\n");
    handle.OnPrintOut(handle, "\neach sg_table info:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "sgtable", "length", "used_flag", "task_name");

    mutex_lock(&gl_global_sysmem_mutex);
    list_for_each_entry_safe(sgti, sgti_tmp, &heap->sgtable_used_list, stl)
    {
        if (!sgti->buf_name || !strlen(sgti->buf_name))
        {
            handle.OnPrintOut(handle, "%20p%20lx%20x%20s\n", sgti->sg_table, sgti->length, sgti->used, sgti->task_comm);
        }
        else
        {
            handle.OnPrintOut(handle, "%20p%20lx%20x%20s\n", sgti->sg_table, sgti->length, sgti->used, sgti->buf_name);
        }
    }
    mutex_unlock(&gl_global_sysmem_mutex);
}

MI_S32 mi_sysmem_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    unsigned long total, avail;
    mi_sys_cust_allocator_t *pst_sysmem_allocator = (mi_sys_cust_allocator_t *)private;

    handle.OnPrintOut(handle, "%30s%30s%30s\n", "cust heap name", "length", "cache_avail");

    MI_SYS_BUG_ON(223, !pst_sysmem_allocator);
    _calc_sysmem_pool_size(pst_sysmem_allocator->pCustPrivateData, &total, &avail);
    handle.OnPrintOut(handle, "%30s%30lx%30lx\n", pst_sysmem_allocator->heap_name, total, avail);
    CamOsTsemDown(&pst_sysmem_allocator->semlock);
    _dump_sysmem_pool(handle, pst_sysmem_allocator->pCustPrivateData);
    CamOsTsemUp(&pst_sysmem_allocator->semlock);
    return MI_SUCCESS;
}

MI_S32 mi_sysmem_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    return MI_ERR_SYS_FAILED;
}

static inline int add_sg_to_sg_used_list(mi_sysmem_heap_t *heap, struct sg_table *table, const char *name)
{
    int i;
    struct scatterlist *sg;
    mi_sysmem_sgtable_info_t *sgti;

    sgti = kmem_cache_alloc(g_mi_sysmem_sgtable_info_cachep, GFP_KERNEL);
    if (!sgti)
        return -ENOMEM;

    memset(sgti, 0, sizeof(mi_sysmem_sgtable_info_t));
    INIT_LIST_HEAD(&sgti->stl);
    for_each_sg(table->sgl, sg, table->nents, i)
    {
        sgti->length += sg->length;
    }
    memcpy(sgti->task_comm, current->comm, sizeof(sgti->task_comm) - 1);
    memcpy(sgti->buf_name, name, sizeof(sgti->buf_name) - 1);
    sgti->used = 1;
    sgti->sg_table = table;

    mutex_lock(&gl_global_sysmem_mutex);
    list_add_tail(&sgti->stl, &heap->sgtable_used_list);
    mutex_unlock(&gl_global_sysmem_mutex);
    DBG_INFO(269, "add sgti:%p sgtable:%p\n", sgti, sgti->sg_table);
    return 0;
}

static inline void del_sg_from_sg_used_list(mi_sysmem_heap_t *heap, struct sg_table *sgtable)
{
    mi_sysmem_sgtable_info_t *sgti, *sgti_tmp;

    list_for_each_entry_safe(sgti, sgti_tmp, &heap->sgtable_used_list, stl)
    {
        if (sgti->sg_table == sgtable)
        {
            DBG_INFO(286, "find sgti:%p sgtable:%p\n", sgti, sgtable);
            mutex_lock(&gl_global_sysmem_mutex);
            list_del(&sgti->stl);
            mutex_unlock(&gl_global_sysmem_mutex);
            kmem_cache_free(g_mi_sysmem_sgtable_info_cachep, sgti);
            return;
        }
    }
}

static struct page *mi_sysmem_page_pool_alloc(mi_sysmem_page_pool_t *pool)
{
    struct page *page = NULL;

    MI_SYS_BUG_ON(300, !pool);

    mutex_lock(&pool->mutex);
    if (!list_empty(&pool->page_cache_list))
    {
        page = list_first_entry(&pool->page_cache_list, struct page, lru);
        DBG_INFO(306, "page:%p\n", page);
        list_del(&page->lru);
        MI_SYS_BUG_ON(308, compound_order(page)!= pool->order);
        MI_SYS_BUG_ON(318, !pool->low_count);
        pool->low_count--;
        DBG_INFO(320, "pool->high_count:%d\n", pool->high_count);
    }
    else
    {
        MI_SYS_BUG_ON(326, pool->high_count || pool->low_count);
    }
    mutex_unlock(&pool->mutex);

    if (!page)
        page = alloc_pages(pool->gfp_mask | __GFP_COMP, pool->order);
    DBG_INFO(332, "alloc_pages page:%p\n", page);

    return page;
}

static struct page *mi_sysmem_alloc_largest_available(mi_sysmem_heap_t *heap, unsigned long size, unsigned int max_order)
{
    struct page *page = NULL;
    mi_sysmem_page_pool_t *pool;
    int i;

    for (i = 0; i < MI_SYS_NUM_ALLOC_ORDERS; i++)
    {
        if (size < (PAGE_SIZE << mi_sysmem_orders[i]))
            continue;
        if (max_order < mi_sysmem_orders[i])
            continue;

        pool = &heap->cached_pools[i];
        DBG_INFO(352, "index=%d pool:%p\n", i, pool);
        page = mi_sysmem_page_pool_alloc(pool);
        if (!page)
            continue;
        MI_SYS_BUG_ON(357, compound_order(page)!= pool->order);
        return page;
    }
    DBG_ERR(361, "find page fial:%p\n", page);
    return NULL;
}

static void mi_sysmem_free_page(mi_sysmem_heap_t *heap, struct page *page)
{
    int i;
    mi_sysmem_page_pool_t *pool;

    if (compound_order(page) < mi_sysmem_orders[MI_SYS_NUM_ALLOC_ORDERS - 1] || compound_order(page) > mi_sysmem_orders[0])
    {
        DBG_ERR(371, "compound_order(page)=%d maxorder:%d\n", compound_order(page), mi_sysmem_orders[0]);
        MI_SYS_BUG_ON(372, 1);
    }

    for (i = 0; i < MI_SYS_NUM_ALLOC_ORDERS; i++)
    {
        if (compound_order(page) == mi_sysmem_orders[i])
            break;
    }
    MI_SYS_BUG_ON(381, i >= MI_SYS_NUM_ALLOC_ORDERS);

    pool = &heap->cached_pools[i];
    mutex_lock(&pool->mutex);
    list_add_tail(&page->lru, &pool->page_cache_list);
    pool->low_count++;
    mutex_unlock(&pool->mutex);
}

static inline unsigned long mi_sys_sysmem_calc_suit_size(unsigned long *p_size)
{
    int i;
    unsigned long tmpSize;

    MI_SYS_BUG_ON(401, !p_size);
    *p_size = PAGE_ALIGN(*p_size);

    for (i = MI_SYS_NUM_ALLOC_ORDERS - 1; i >= 0; i--)
    {
        tmpSize = PAGE_SIZE << mi_sysmem_orders[i];
        if (*p_size <= tmpSize)
            return tmpSize;
    }
    DBG_ERR(412, "size:[%lu] is larger than max alloc size:[%lu]\n", *p_size, tmpSize);
    MI_SYS_BUG_ON(413, 1);
    return 0;
}

struct sg_table *mi_sysmem_heap_alloc(unsigned long *p_size_to_alloc, void *private_data, const char *name)
{
    mi_sysmem_heap_t *sys_mem_heap = (mi_sysmem_heap_t *)private_data;
    struct sg_table *table;
    struct scatterlist *sg;
    struct list_head pages;
    struct page *page, *tmp_page;
    int i = 0;
    int ret;
    unsigned long size_remaining = mi_sys_sysmem_calc_suit_size(p_size_to_alloc);
    unsigned int max_order = mi_sysmem_orders[0];

    MI_SYS_BUG_ON(429, !private_data);
    MI_SYS_BUG_ON(430, !name);

    INIT_LIST_HEAD(&pages);
    DBG_INFO(433, "size_remaining:%d max_order:%d\n", size_remaining, max_order);
    while (size_remaining > 0)
    {
        page = mi_sysmem_alloc_largest_available(sys_mem_heap, size_remaining, max_order);
        if (!page)
            goto free_pages;
        list_add_tail(&page->lru, &pages);
        size_remaining -= PAGE_SIZE << compound_order(page);
        max_order = compound_order(page);
        i++;
    }
    table = kmalloc(sizeof(struct sg_table), GFP_KERNEL);
    if (!table)
        goto free_pages;

    ret = sg_alloc_table(table, i, GFP_KERNEL);
    if (ret)
        goto free_table;

    sg = table->sgl;
    DBG_INFO(453, "sg_table:%p, private_data:%p\n", table, private_data);
    list_for_each_entry_safe(page, tmp_page, &pages, lru)
    {
        sg_set_page(sg, page, PAGE_SIZE << compound_order(page), 0);
        DBG_INFO(456, "sg_table->sgl:%p, sg:%p sg_table->nents:%d, sg_page(sg):%p\n", table->sgl, sg, table->nents, sg_page(sg));
        sg = sg_next(sg);
        DBG_INFO(458, "sg->next:%p\n", sg);
        list_del(&page->lru);
    }
    ret = add_sg_to_sg_used_list(sys_mem_heap, table, name);
    if (ret)
        goto free_table;
    return table;

free_table:
    DBG_ERR(467, "goto free_table\n");
    kfree(table);
free_pages:
    DBG_ERR(470, "goto free_pages\n");
    list_for_each_entry_safe(page, tmp_page, &pages, lru)
        mi_sysmem_free_page(sys_mem_heap, page);
    return NULL;
}

static void mi_sysmem_heap_free(struct sg_table *sgtable, void *private_data)
{
    struct scatterlist *sg;
    int i;
    mi_sysmem_heap_t *sys_mem_heap = (mi_sysmem_heap_t *)private_data;

    MI_SYS_BUG_ON(482, !sgtable);
    MI_SYS_BUG_ON(483, !sys_mem_heap);

    DBG_INFO(485, "sg_table:%p, private_data:%p\n", sgtable, private_data);

    if ((int)sgtable->nents <= 0)
    {
        DBG_ERR(489, "sg_table->nents:%d\n", sgtable->nents);
        MI_SYS_BUG_ON(490, 1);
    }
    for_each_sg(sgtable->sgl, sg, sgtable->nents, i)
    {
        DBG_INFO(494, "for_each_sg index = %d\n", i);
        DBG_INFO(495, "sg_table->sgl:%p, sg:%p, sg_table->nents:%d, sg_page(sg):%p\n", sgtable->sgl, sg, sgtable->nents, sg_page(sg));
        mi_sysmem_free_page(sys_mem_heap, sg_page(sg));
    }
    del_sg_from_sg_used_list(sys_mem_heap, sgtable);
    sg_free_table(sgtable);
    kfree(sgtable);
}

static int mi_sysmem_page_pool_total(mi_sysmem_page_pool_t *pool, bool high)
{
    int count = pool->low_count;

    if (high)
        count += pool->high_count;

    return count << pool->order;
}

static int mi_sysmem_page_pool_shrink(mi_sysmem_page_pool_t *pool, gfp_t gfp_mask, int nr_to_scan)
{
    struct list_head *pos, *next;
    int freed = 0;
    bool high;
    struct page *page;

    if (current_is_kswapd())
        high = true;
    else
        high = !!(gfp_mask & __GFP_HIGHMEM);

    if (nr_to_scan == 0)
        return mi_sysmem_page_pool_total(pool, high);

    mutex_lock(&pool->mutex);
    list_for_each_safe(pos, next, &pool->page_cache_list)
    {
        if (freed >= nr_to_scan)
            break;

        page = list_first_entry(&pool->page_cache_list, struct page, lru);
        MI_SYS_BUG_ON(538, compound_order(page) != pool->order);
        list_del(&page->lru);
        MI_SYS_BUG_ON(549, !pool->low_count);
        pool->low_count--;
        __free_pages(page, pool->order);
        freed += (1 << pool->order);
    }
    mutex_unlock(&pool->mutex);
    return freed;
}

static int mi_sysmem_heap_shrink(mi_sysmem_heap_t *sys_heap, gfp_t gfp_mask, int nr_to_scan)
{
    mi_sysmem_page_pool_t *pool;
    int nr_total = 0;
    int i, nr_freed;
    int only_scan = 0;

    if (!nr_to_scan)
        only_scan = 1;

    for (i = 0; i < MI_SYS_NUM_ALLOC_ORDERS; i++)
    {
        pool = &sys_heap->cached_pools[i];

        if (only_scan)
        {
            nr_total += mi_sysmem_page_pool_shrink(pool, gfp_mask, nr_to_scan);
        }
        else
        {
            nr_freed = mi_sysmem_page_pool_shrink(pool, gfp_mask, nr_to_scan);
            nr_to_scan -= nr_freed;
            nr_total += nr_freed;
            if (nr_to_scan <= 0)
            {
                DBG_INFO(585, "nr_to_scan <= 0\n");
                break;
            }
        }
    }

    return nr_total;
}

static unsigned long mi_sysmem_heap_shrink_scan(struct shrinker *shrinker, struct shrink_control *sc)
{
    mi_sysmem_heap_t *sys_mem_heap = container_of(shrinker, mi_sysmem_heap_t, shrinker);

    return mi_sysmem_heap_shrink(sys_mem_heap, sc->gfp_mask, sc->nr_to_scan);
}

static unsigned long mi_sysmem_heap_shrink_count(struct shrinker *shrinker, struct shrink_control *sc)
{
    mi_sysmem_heap_t *sys_mem_heap = container_of(shrinker, mi_sysmem_heap_t, shrinker);

    return mi_sysmem_heap_shrink(sys_mem_heap, sc->gfp_mask, 0);
}

static mi_sys_Allocator_t *g_global_sysmem_allocator;
static mi_sysmem_heap_t g_global_system_heap;

mi_sys_Allocator_t *mi_sys_sysmem_allocator_get(void)
{
    mi_sys_cust_heap_ops_t stOps;
    int i;

    mutex_lock(&gl_global_sysmem_mutex);
    if (g_global_sysmem_allocator)
    {
        MI_SYS_BUG_ON(639, g_global_sysmem_allocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
        g_global_sysmem_allocator->ops->OnRef(g_global_sysmem_allocator);
        mutex_unlock(&gl_global_sysmem_mutex);
        return g_global_sysmem_allocator;
    }

    INIT_LIST_HEAD(&g_global_system_heap.sgtable_used_list);
    for (i = 0; i < MI_SYS_NUM_ALLOC_ORDERS; i++)
    {
        INIT_LIST_HEAD(&g_global_system_heap.cached_pools[i].page_cache_list);
        g_global_system_heap.cached_pools[i].high_count = 0;
        g_global_system_heap.cached_pools[i].low_count = 0;
        mutex_init(&g_global_system_heap.cached_pools[i].mutex);
        g_global_system_heap.cached_pools[i].order = mi_sysmem_orders[i];
        if (g_global_system_heap.cached_pools[i].order > 4)
            g_global_system_heap.cached_pools[i].gfp_mask = high_order_gfp_flags;
        else
            g_global_system_heap.cached_pools[i].gfp_mask = low_order_gfp_flags;
    }
    memset(&stOps, 0, sizeof(mi_sys_cust_heap_ops_t));
    stOps.alloc_cust_dma_sglist = mi_sysmem_heap_alloc;
    stOps.free_cust_dma_sglist = mi_sysmem_heap_free;
    stOps.procfs_dump_attr = mi_sysmem_proc_dump_attr;
    stOps.procfs_exec_cmd = mi_sysmem_proc_exec_cmd;
    g_global_sysmem_allocator = mi_sys_cust_allocator_create("sysmem_cus_heap", &stOps, &g_global_system_heap);
    if (g_global_sysmem_allocator)
    {
        g_global_sysmem_allocator->ops->OnRef(g_global_sysmem_allocator);

        g_global_system_heap.shrinker.count_objects = mi_sysmem_heap_shrink_count;
        g_global_system_heap.shrinker.scan_objects = mi_sysmem_heap_shrink_scan;
        g_global_system_heap.shrinker.seeks = DEFAULT_SEEKS;
        g_global_system_heap.shrinker.batch = 0;
        register_shrinker(&g_global_system_heap.shrinker);
    }
    mutex_unlock(&gl_global_sysmem_mutex);

    return g_global_sysmem_allocator;
}
EXPORT_SYMBOL(mi_sys_sysmem_allocator_get);

void mi_sys_sysmem_allocator_exit(void)
{
    mutex_lock(&gl_global_sysmem_mutex);
    if (g_global_sysmem_allocator)
    {
        unregister_shrinker(&g_global_system_heap.shrinker);
        g_global_sysmem_allocator = NULL;
    }
    mutex_unlock(&gl_global_sysmem_mutex);
}
