#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ive.h"
#include "md_log.h"

#define IVE_DEVICE "/dev/mstar_ive0"
#ifdef MD_LIGHT_SWITCH
#include "ive_edges.h"
#endif

#define HEAP_NAME  "mma_heap_name0"

MI_S32 MI_SYS_MMA_Alloc(MI_U8 *pstMMAHeapName, MI_U32 u32BlkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_MMA_Free(MI_PHY phyAddr);
MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

struct ive_handle *ive_open(void)
{
    struct ive_handle *ive = calloc(1, sizeof(*ive));

    if (!ive)
        return NULL;

    ive->fd = open(IVE_DEVICE, O_RDWR);
    if (ive->fd < 0)
    {
        ALGO_ERR("Can't open HW device");
        free(ive);
        return NULL;
    }
    return ive;
}

void ive_close(struct ive_handle *ive)
{
    if (!ive)
        return;
    free(ive->work);
    close(ive->fd);
    free(ive);
}

static int alloc_mma(uint32_t size, MI_PHY *phys, uint8_t **virt)
{
    MI_PHY addr = 0;
    void * map  = NULL;
    int    ret;

    ret = MI_SYS_MMA_Alloc((MI_U8 *)HEAP_NAME, size, &addr);
    if (ret)
    {
        ALGO_ERR("can't allocate from MI SYS (size: %u, ret: %d)", size, ret);
        return IVE_ERR_MEMORY;
    }
    ret = MI_SYS_Mmap(addr, size, &map, TRUE);
    if (ret)
    {
        ALGO_ERR("can't map memory from MI SYS (phys: %llx, size: %u, ret: %d)", addr, size, ret);
        MI_SYS_MMA_Free(addr);
        return IVE_ERR_MEMORY;
    }
    *phys = addr;
    *virt = map;
    return 0;
}

static void free_mma(MI_PHY phys, uint8_t *virt, uint32_t size)
{
    int ret;

    MI_SYS_FlushInvCache(virt, size);
    ret = MI_SYS_Munmap(virt, size);
    ret |= MI_SYS_MMA_Free(phys);
    if (ret)
        ALGO_ERR("error occurs when free buffer to MI SYS");
}

static uint32_t image_size(const struct ive_image *img)
{
    return img->stride[0] * img->height * (img->type == IVE_IMAGE_U16C1 ? 2 : 1);
}

static void init_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width,
                       uint16_t height)
{
    memset(img, 0, sizeof(*img));
    img->type      = type;
    img->stride[0] = stride;
    img->width     = width;
    img->height    = height;
}

int ive_alloc_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width, uint16_t height)
{
    init_image(img, type, stride, width, height);
    return alloc_mma(image_size(img), &img->phys[0], &img->virt[0]);
}

int ive_malloc_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width, uint16_t height)
{
    init_image(img, type, stride, width, height);
    img->virt[0] = malloc(image_size(img));
    img->phys[0] = (uintptr_t)img->virt[0];
    return img->virt[0] ? 0 : IVE_ERR_MEMORY;
}

void ive_free_image(struct ive_image *img)
{
    if (img->virt[0])
    {
        if (img->phys[0] == (uintptr_t)img->virt[0])
            free(img->virt[0]);
        else
            free_mma(img->phys[0], img->virt[0], image_size(img));
    }
    memset(img, 0, sizeof(*img));
}

void ive_sync_image(struct ive_image *img, enum ive_owner user)
{
    if (img->owner != IVE_OWNER_NONE && img->owner != user)
        MI_SYS_FlushInvCache(img->virt[0], image_size(img));
}

#ifdef MD_LIGHT_SWITCH
int ive_alloc_mem(struct ive_mem *mem, uint32_t size)
{
    memset(mem, 0, sizeof(*mem));
    mem->size = size;
    return alloc_mma(size, &mem->phys, &mem->virt);
}

void ive_free_mem(struct ive_mem *mem)
{
    if (mem->virt)
        free_mma(mem->phys, mem->virt, mem->size);
    memset(mem, 0, sizeof(*mem));
}
#endif
