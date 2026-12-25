#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ive.h"
#include "md_log.h"

#define IVE_DEVICE "/dev/mstar_ive0"

MI_S32 MI_SYS_MMA_Alloc(MI_U16 u16SocId, MI_U8 *pstMMAHeapName, MI_U32 u32BlkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_MMA_Free(MI_U16 u16SocId, MI_PHY phyAddr);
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

static int alloc_mma(const char *name, uint32_t size, MI_PHY *phys, uint8_t **virt)
{
    char   heap[32] = "mma_heap_name0#";
    MI_PHY addr     = 0;
    void * map      = NULL;
    int    ret;

    strncat(heap, name, 16);
    ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)heap, size, &addr);
    if (ret)
    {
        ALGO_ERR("can't allocate from MI SYS (size: %u, ret: %d)", size, ret);
        return IVE_ERR_MEMORY;
    }
    ret = MI_SYS_Mmap(addr, size, &map, TRUE);
    if (ret)
    {
        ALGO_ERR("can't map memory from MI SYS (phys: %llx, size: %u, ret: %d)", addr, size, ret);
        MI_SYS_MMA_Free(0, addr);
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
    ret |= MI_SYS_MMA_Free(0, phys);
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

int ive_alloc_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width, uint16_t height,
                    const char *name)
{
    init_image(img, type, stride, width, height);
    return alloc_mma(name, image_size(img), &img->phys[0], &img->virt[0]);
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

int ive_alloc_mem(struct ive_mem *mem, uint32_t size, const char *name)
{
    memset(mem, 0, sizeof(*mem));
    mem->size = size;
    return alloc_mma(name, size, &mem->phys, &mem->virt);
}

void ive_free_mem(struct ive_mem *mem)
{
    if (mem->virt)
        free_mma(mem->phys, mem->virt, mem->size);
    memset(mem, 0, sizeof(*mem));
}

void ive_sync_image(struct ive_image *img, enum ive_owner user)
{
    if (img->owner != IVE_OWNER_NONE && img->owner != user)
        MI_SYS_FlushInvCache(img->virt[0], image_size(img));
}
