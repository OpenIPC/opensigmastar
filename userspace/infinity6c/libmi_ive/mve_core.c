#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mve_engine.h"

#define IVE_DEVICE          "/dev/mstar_ive0"
#define CHIP_ID_INFINITY6C  249
#define MMA_HEAP_PREFIX     "mma_heap_name0#"
#define MMA_NAME_SIZE       16
#define ALLOCATE_CONTIGUOUS 1

enum mve_image_type
{
    MVE_IMAGE_TYPE_16BIT = E_MI_IVE_IMAGE_TYPE_MAX,
    MVE_IMAGE_TYPE_32BIT,
    MVE_IMAGE_TYPE_64BIT,
    MVE_IMAGE_TYPE_COUNT,
};

struct plane_layout
{
    MI_U8 planes;
    MI_U8 bytes;
    MI_U8 chroma_size_shift;
    MI_U8 chroma_stride_shift;
};

static const struct plane_layout layouts[MVE_IMAGE_TYPE_COUNT] = {
    [E_MI_IVE_IMAGE_TYPE_U8C1]          = {1, 1, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_S8C1]          = {1, 1, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_YUV420SP]      = {2, 1, 1, 0},
    [E_MI_IVE_IMAGE_TYPE_YUV422SP]      = {2, 1, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_YUV420P]       = {3, 1, 2, 1},
    [E_MI_IVE_IMAGE_TYPE_YUV422P]       = {3, 1, 1, 1},
    [E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE]  = {1, 2, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR]   = {2, 1, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_S16C1]         = {1, 2, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_U16C1]         = {1, 2, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE]  = {1, 3, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR]   = {3, 1, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_S32C1]         = {1, 4, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_U32C1]         = {1, 4, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_S64C1]         = {1, 8, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_U64C1]         = {1, 8, 0, 0},
    [E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21] = {2, 1, 1, 0},
    [MVE_IMAGE_TYPE_16BIT]              = {1, 2, 0, 0},
    [MVE_IMAGE_TYPE_32BIT]              = {1, 4, 0, 0},
    [MVE_IMAGE_TYPE_64BIT]              = {1, 8, 0, 0},
};

int CamOsChipId(void);

static const struct plane_layout *find_layout(const MI_IVE_Image_t *image)
{
    MI_U32 type = image->eType;

    if (type >= MVE_IMAGE_TYPE_COUNT)
    {
        MVE_LOG("image type %u is not supported", type);
        return NULL;
    }
    return &layouts[type];
}

static MI_U32 plane_size(const struct plane_layout *layout, MI_U32 stride, MI_U32 height, int plane)
{
    if (plane)
        return stride * height >> layout->chroma_size_shift;
    return stride * height * layout->bytes;
}

int mve_image_planes(const MI_IVE_Image_t *image)
{
    const struct plane_layout *layout = find_layout(image);

    return layout ? layout->planes : 0;
}

static void flush_image(const MI_IVE_Image_t *image)
{
    const struct plane_layout *layout = find_layout(image);
    int                        i;

    if (!layout)
        return;
    for (i = 0; i < layout->planes; i++)
        MI_SYS_FlushInvCache(image->apu8VirAddr[i], plane_size(layout, image->azu16Stride[0], image->u16Height, i));
}

void mve_image_to_cpu(MI_IVE_Image_t *image)
{
    if (image && image->u16Reserved == MVE_OWNER_ENGINE)
        flush_image(image);
}

void mve_image_to_engine(MI_IVE_Image_t *image)
{
    if (image && image->u16Reserved == MVE_OWNER_CPU)
        flush_image(image);
}

static MI_S32 alloc_mma(const char *name, MI_U32 size, MI_PHY *phys, void **virt)
{
    char   heap[sizeof(MMA_HEAP_PREFIX) + MMA_NAME_SIZE] = MMA_HEAP_PREFIX;
    MI_PHY address                                       = 0;
    MI_S32 ret;

    if (!name)
        return MVE_ERR_NULL_PTR;

    strncat(heap, name, MMA_NAME_SIZE);
    ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)heap, size, &address);
    if (ret)
    {
        MVE_LOG("can't allocate %u bytes of contiguous memory: %d", size, ret);
        return MVE_ERR_NO_MEMORY;
    }
    ret = MI_SYS_Mmap(address, size, virt, TRUE);
    if (ret)
    {
        MVE_LOG("can't map %u bytes at 0x%llx: %d", size, address, ret);
        MI_SYS_MMA_Free(0, address);
        return MVE_ERR_NO_MEMORY;
    }
    *phys = address;
    return MVE_OK;
}

static MI_S32 free_mma(MI_PHY phys, void *virt, MI_U32 size)
{
    MI_S32 ret;

    MI_SYS_FlushInvCache(virt, size);
    ret = MI_SYS_Munmap(virt, size);
    ret |= MI_SYS_MMA_Free(0, phys);
    if (ret)
    {
        MVE_LOG("can't free contiguous memory");
        return MVE_ERR_NO_MEMORY;
    }
    return MVE_OK;
}

static MI_S32 alloc_memory(const char *name, MI_U32 size, int location, MI_PHY *phys, void **virt)
{
    if (location == ALLOCATE_CONTIGUOUS)
        return alloc_mma(name, size, phys, virt);

    *virt = malloc(size);
    *phys = (uintptr_t)*virt;
    return *virt ? MVE_OK : MVE_ERR_NO_MEMORY;
}

static MI_S32 free_memory(MI_PHY phys, void *virt, MI_U32 size)
{
    if (phys != (uintptr_t)virt)
        return free_mma(phys, virt, size);
    if (!virt)
        return MVE_ERR_NOT_ALLOCATED;
    free(virt);
    return MVE_OK;
}

#ifndef CHIP_IFADO
static int is_supported_chip(void)
{
    if (CamOsChipId() == CHIP_ID_INFINITY6C)
        return 1;
    MVE_LOG("this chip is not supported");
    return 0;
}

struct mve_handle *MI_MVE_Init(void)
{
    struct mve_handle *mve;

    if (!is_supported_chip())
        return NULL;

    mve = calloc(1, sizeof(*mve));
    if (!mve)
        return NULL;

    mve->padding   = MVE_PADDING_REPLICATE;
    mve->work_size = MVE_WORK_SIZE;
    mve->fd        = open(IVE_DEVICE, O_RDWR);
    if (mve->fd < 0)
    {
        MVE_LOG("can't open " IVE_DEVICE);
        goto free_handle;
    }
    if (alloc_mma("IVEWorkBuff", mve->work_size, &mve->work_phys, &mve->work_virt))
        goto close_device;
    return mve;

close_device:
    close(mve->fd);
free_handle:
    mve_state_release(mve);
    free(mve);
    return NULL;
}

MI_S32 MI_MVE_Uninit(struct mve_handle *mve)
{
    if (!mve)
        return MVE_ERR_NULL_HANDLE;

    mve_state_release(mve);
    free_mma(mve->work_phys, mve->work_virt, mve->work_size);
    close(mve->fd);
    free(mve);
    return MVE_OK;
}

#endif

MI_S32 MI_MVE_ConfigPadding(struct mve_handle *mve, int mode)
{
    if (!mve)
        return MVE_ERR_NULL_HANDLE;

    mve->padding = mode;
    return MVE_OK;
}

MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, MI_IVE_Image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int location)
{
    const struct plane_layout *layout;
    MI_S32                     ret;
    int                        i;

    if (!mve)
        return MVE_ERR_NULL_HANDLE;
    if (!image)
        return MVE_ERR_NULL_PTR;

    memset(image, 0, sizeof(*image));
    image->eType     = type;
    image->u16Width  = width;
    image->u16Height = height;

    layout = find_layout(image);
    if (!layout)
        return MVE_ERR_ILLEGAL_PARAM;

    for (i = 0; i < layout->planes; i++)
    {
        void *virt = NULL;

        ret = alloc_memory(name, plane_size(layout, stride, height, i), location, &image->aphyPhyAddr[i], &virt);
        if (ret)
            goto free_planes;
        image->apu8VirAddr[i] = virt;
        image->azu16Stride[i] = i ? stride >> layout->chroma_stride_shift : stride;
    }
    return MVE_OK;

free_planes:
    while (i-- > 0)
        free_memory(image->aphyPhyAddr[i], image->apu8VirAddr[i], plane_size(layout, stride, height, i));
    memset(image, 0, sizeof(*image));
    return ret;
}

MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, MI_IVE_Image_t *image)
{
    const struct plane_layout *layout;
    MI_S32                     ret = MVE_OK;
    int                        i;

    if (!mve)
        return MVE_ERR_NULL_HANDLE;
    if (!image)
        return MVE_ERR_NULL_PTR;

    layout = find_layout(image);
    if (!layout)
        return MVE_ERR_ILLEGAL_PARAM;

    for (i = 0; i < layout->planes; i++)
    {
        MI_S32 plane_ret = free_memory(image->aphyPhyAddr[i], image->apu8VirAddr[i],
                                       plane_size(layout, image->azu16Stride[0], image->u16Height, i));

        if (plane_ret)
            ret = plane_ret;
    }
    return ret;
}

MI_S32 MI_MVE_AllocateBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer, MI_U32 size, const char *name,
                             int location)
{
    void  *virt = NULL;
    MI_S32 ret;

    if (!mve)
        return MVE_ERR_NULL_HANDLE;
    if (!buffer)
        return MVE_ERR_NULL_PTR;

    memset(buffer, 0, sizeof(*buffer));
    buffer->u32Size    = size;
    ret                = alloc_memory(name, size, location, &buffer->phyPhyAddr, &virt);
    buffer->pu8VirAddr = virt;
    return ret;
}

MI_S32 MI_MVE_FreeBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer)
{
    if (!mve)
        return MVE_ERR_NULL_HANDLE;
    if (!buffer)
        return MVE_ERR_NULL_PTR;

    return free_memory(buffer->phyPhyAddr, buffer->pu8VirAddr, buffer->u32Size);
}
