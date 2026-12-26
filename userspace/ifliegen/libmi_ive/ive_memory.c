#include "ive_api.h"
#include "mi_sys.h"

#define HEAP_NAME_SIZE  32
#define HW_PHYS_ALIGN   16
#define HW_SIZE_ALIGN   16
#define HW_MIN_HEIGHT   4
#define MAX_PIXELS      (256u << 20)

enum image_owner
{
    OWNER_CPU = 1,
    OWNER_HW  = 2,
};

static MI_U32 plane_stride(const MI_IVE_Image_t *image, int plane, int shift)
{
    MI_U32 stride = image->azu16Stride[plane];

    return stride ? stride : (MI_U32)image->azu16Stride[0] >> shift;
}

int ive_plane_sizes(const MI_IVE_Image_t *image, MI_U32 sizes[IVE_PLANE_COUNT])
{
    MI_U32 height = image->u16Height;
    MI_U32 luma   = height * image->azu16Stride[0];

    sizes[0] = luma;
    sizes[1] = 0;
    sizes[2] = 0;
    switch (image->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
            return 1;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21:
            sizes[1] = plane_stride(image, 1, 0) * height / 2;
            return 2;
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            sizes[1] = plane_stride(image, 1, 0) * height;
            return 2;
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
            sizes[1] = plane_stride(image, 1, 1) * height / 2;
            sizes[2] = plane_stride(image, 2, 1) * height / 2;
            return 3;
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
            sizes[1] = plane_stride(image, 1, 1) * height;
            sizes[2] = plane_stride(image, 2, 1) * height;
            return 3;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            sizes[1] = plane_stride(image, 1, 0) * height;
            sizes[2] = plane_stride(image, 2, 0) * height;
            return 3;
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
        case E_MI_IVE_IMAGE_TYPE_YUV422_YUYV:
        case E_MI_IVE_IMAGE_TYPE_FP16:
            sizes[0] = luma * 2;
            return 1;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
            sizes[0] = luma * 3;
            return 1;
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
        case E_MI_IVE_IMAGE_TYPE_FP32:
            sizes[0] = luma * 4;
            return 1;
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            sizes[0] = luma * 8;
            return 1;
        default:
            DBG_ERR("fmt(%d) is not supported\n", image->eType);
            sizes[0] = 0;
            return 0;
    }
}

MI_S32 ive_flush(void *address, MI_U32 size)
{
    unsigned long line  = CamOsGetCacheLineSize();
    unsigned long start = (unsigned long)address / line * line;
    unsigned long end   = ((unsigned long)address + size + line - 1) / line * line;

    return MI_SYS_FlushInvCache((void *)start, end - start);
}

MI_S32 ive_sync(const MI_IVE_Image_t *image, int for_hw)
{
    MI_U32 sizes[IVE_PLANE_COUNT];
    int    planes;
    int    i;

    if (image->u16Reserved != (for_hw ? OWNER_CPU : OWNER_HW))
        return MI_SUCCESS;

    planes = ive_plane_sizes(image, sizes);
    if (!planes)
        return MI_IVE_ERR_ILLEGAL_PARAM;
    for (i = 0; i < planes; i++)
    {
        if (sizes[i] && ive_flush(image->apu8VirAddr[i], sizes[i]))
        {
            DBG_ERR("flush and inv cache failed!\n");
            return MI_IVE_ERR_FAILED;
        }
    }
    return MI_SUCCESS;
}

void ive_set_owner(MI_IVE_Image_t *image, int by_hw)
{
    if (image)
        image->u16Reserved = by_hw ? OWNER_HW : OWNER_CPU;
}

int ive_output_fits_hw(const MI_IVE_Image_t *image)
{
    MI_PHY phys = image->aphyPhyAddr[0];

    if (phys && phys % HW_PHYS_ALIGN == 0 && phys != (unsigned long)image->apu8VirAddr[0]
        && image->azu16Stride[0] % HW_SIZE_ALIGN == 0 && image->u16Height >= HW_MIN_HEIGHT)
        return 1;

    DBG_INFO("pa/va=%llx/%p, h/s=%d/%d: the CPU does the work, the hardware needs pa and s aligned to 16\n",
             (unsigned long long)phys, image->apu8VirAddr[0], image->u16Height, image->azu16Stride[0]);
    return 0;
}

int ive_fits_hw(const MI_IVE_Image_t *image)
{
    if (image->u16Width % HW_SIZE_ALIGN || image->u16Height % 2)
    {
        DBG_INFO("w/h=%d/%d: the CPU does the work, the hardware needs w aligned to 16 and h to 2\n", image->u16Width,
                 image->u16Height);
        return 0;
    }
    return ive_output_fits_hw(image);
}

static MI_S32 allocate(const char *name, MI_U32 size, MI_PHY *phys, MI_U8 **address)
{
    char   heap[HEAP_NAME_SIZE];
    void * mapped = NULL;
    MI_S32 ret;

    if (!name || !size)
    {
        DBG_ERR("err buffer name or size=%u\n", size);
        return MI_IVE_ERR_NOMEM;
    }

    snprintf(heap, sizeof(heap), "mma_heap_name0#%s", name);
    ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)heap, size, phys);
    if (ret)
    {
        DBG_ERR("can't allocate from MI SYS (size: %u, ret: %x)\n", size, ret);
        return MI_IVE_ERR_NOMEM;
    }
    ret = MI_SYS_Mmap(*phys, size, &mapped, TRUE);
    if (ret)
    {
        DBG_ERR("can't map memory from MI SYS (phys: 0x%llx, size: %u, ret: %x)\n", (unsigned long long)*phys, size, ret);
        MI_SYS_MMA_Free(0, *phys);
        return MI_IVE_ERR_NOMEM;
    }

    memset(mapped, 0, size);
    ive_flush(mapped, size);
    *address = mapped;
    return MI_SUCCESS;
}

static void release(MI_PHY phys, MI_U8 *address, MI_U32 size)
{
    MI_S32 ret;

    ive_flush(address, size);
    ret = MI_SYS_Munmap(address, size);
    if (ret)
        DBG_ERR("can't unmap %p from MI SYS (size: %u, ret: %x)\n", address, size, ret);
    ret = MI_SYS_MMA_Free(0, phys);
    if (ret)
        DBG_ERR("can't free %llx from MI SYS, ret: %x\n", (unsigned long long)phys, ret);
}

static void release_planes(MI_IVE_Image_t *image, const MI_U32 sizes[], int planes)
{
    while (planes--)
    {
        if (image->apu8VirAddr[planes])
            release(image->aphyPhyAddr[planes], image->apu8VirAddr[planes], sizes[planes]);
    }
    memset(image, 0, sizeof(*image));
}

static int chroma_shift(MI_IVE_ImageType_e type)
{
    return type == E_MI_IVE_IMAGE_TYPE_YUV420P || type == E_MI_IVE_IMAGE_TYPE_YUV422P;
}

MI_S32 MI_IVE_AllocateImage(MI_IVE_Image_t *pstImage, MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Width,
                            MI_U16 u16Height, char *pBufName)
{
    MI_U32 sizes[IVE_PLANE_COUNT];
    MI_S32 ret;
    int    planes;
    int    i;

    if (!pstImage)
        return MI_IVE_ERR_NULL_PTR;
    memset(pstImage, 0, sizeof(*pstImage));
    if (u16Stride < u16Width || (MI_U64)u16Stride * u16Height > MAX_PIXELS)
    {
        DBG_ERR("err w/h/s=%d/%d/%d\n", u16Width, u16Height, u16Stride);
        return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    pstImage->eType          = eImageType;
    pstImage->u16Width       = u16Width;
    pstImage->u16Height      = u16Height;
    pstImage->azu16Stride[0] = u16Stride;
    planes                   = ive_plane_sizes(pstImage, sizes);
    if (!planes)
    {
        memset(pstImage, 0, sizeof(*pstImage));
        return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    for (i = 0; i < planes; i++)
    {
        if (i)
            pstImage->azu16Stride[i] = u16Stride >> chroma_shift(eImageType);
        ret = allocate(pBufName, sizes[i], &pstImage->aphyPhyAddr[i], &pstImage->apu8VirAddr[i]);
        if (ret)
        {
            release_planes(pstImage, sizes, i);
            return ret;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_IVE_FreeImage(MI_IVE_Image_t *pstImage)
{
    MI_U32 sizes[IVE_PLANE_COUNT];
    int    planes;

    if (!pstImage)
        return MI_IVE_ERR_NULL_PTR;
    planes = ive_plane_sizes(pstImage, sizes);
    release_planes(pstImage, sizes, planes);
    return planes ? MI_SUCCESS : MI_IVE_ERR_ILLEGAL_PARAM;
}

MI_S32 MI_IVE_AllocateBuffer(MI_IVE_MemInfo_t *pstBuffer, MI_U32 u32Size, char *pBufName)
{
    MI_S32 ret;

    if (!pstBuffer)
        return MI_IVE_ERR_NULL_PTR;
    memset(pstBuffer, 0, sizeof(*pstBuffer));
    ret = allocate(pBufName, u32Size, &pstBuffer->phyPhyAddr, &pstBuffer->pu8VirAddr);
    if (!ret)
        pstBuffer->u32Size = u32Size;
    return ret;
}

MI_S32 MI_IVE_FreeBuffer(MI_IVE_MemInfo_t *pstBuffer)
{
    if (!pstBuffer)
        return MI_IVE_ERR_NULL_PTR;
    if (pstBuffer->pu8VirAddr)
        release(pstBuffer->phyPhyAddr, pstBuffer->pu8VirAddr, pstBuffer->u32Size);
    memset(pstBuffer, 0, sizeof(*pstBuffer));
    return MI_SUCCESS;
}
