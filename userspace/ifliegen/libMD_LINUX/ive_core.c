#include <stdlib.h>
#include <string.h>

#include "cam_os_wrapper.h"
#include "ive_mi.h"
#include "mi_ive_internal.h"

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

struct ive_handle *ive_open(void)
{
    MI_IVE_HANDLE      handle = MI_IVE_CreateEx(MI_IVE_PADDING_MODE_INPUT_REPLICATE);
    struct ive_handle *ive;

    if (handle < MI_IVE_HANDLE_MAX || handle >= 2 * MI_IVE_HANDLE_MAX)
        return NULL;
    ive = calloc(1, sizeof(*ive));
    if (!ive)
    {
        MI_IVE_DestroyEx(handle);
        return NULL;
    }
    ive->fd = handle;
    return ive;
}

void ive_close(struct ive_handle *ive)
{
    if (!ive)
        return;
    MI_IVE_DestroyEx(ive->fd);
    free(ive);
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
    MI_IVE_Image_t mi;

    init_image(img, type, stride, width, height);
    if (MI_IVE_AllocateImage(&mi, (MI_IVE_ImageType_e)type, stride, width, height, (char *)name))
        return IVE_ERR_MEMORY;
    img->phys[0] = mi.aphyPhyAddr[0];
    img->virt[0] = mi.apu8VirAddr[0];
    img->owner   = mi.u16Reserved;
    return 0;
}

int ive_malloc_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width, uint16_t height)
{
    init_image(img, type, stride, width, height);
    img->virt[0] = malloc(image_size(img));
    return img->virt[0] ? 0 : IVE_ERR_MEMORY;
}

void ive_free_image(struct ive_image *img)
{
    MI_IVE_Image_t mi = ive_mi_image(img);

    if (img->phys[0])
        MI_IVE_FreeImage(&mi);
    else
        free(img->virt[0]);
    memset(img, 0, sizeof(*img));
}

void ive_sync_image(struct ive_image *img, enum ive_owner user)
{
    uint32_t line = CamOsGetCacheLineSize();

    if (img->owner != IVE_OWNER_NONE && img->owner != user)
        MI_SYS_FlushInvCache(img->virt[0], (image_size(img) + line - 1) & -line);
}
