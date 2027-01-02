#include "mve.h"
#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"

#define BUFFER_NAME_MAX 14
#define DMEM_VERSION 0x4d530100
#define LINK_POISON ((struct buffer_link *)0x5a)
#define IMAGE_PLANES 3

/* Stands in front of every buffer from the physical memory pool. */
struct buffer_header
{
    char name[16];
    U32 used;
    U32 size;
    struct buffer_link link;
};

static const struct profile_attribute profile_attributes[] = {
    {1, "work_buffer", offsetof(struct profile_data, work_buffer)},
    {1, "call_count", offsetof(struct profile_data, call_count)},
    {1, "failed_count", offsetof(struct profile_data, failed_count)},
    {10, "last_call", offsetof(struct profile_data, last_call)},
    {10, "last_fail_call", offsetof(struct profile_data, last_fail_call)},
    {1, "last_fail_return", offsetof(struct profile_data, last_fail_return)},
    {PROFILE_ATTRIBUTE_END},
};

static const struct profile_description profile_description = {"algorithm/MVE", 0x1000, profile_attributes};

static enum mte_chip chip;

static struct buffer_header *header_of(struct buffer_link *link)
{
    return (struct buffer_header *)((U8 *)link - offsetof(struct buffer_header, link));
}

static int release_dmem(int msys, MSYS_DMEM_INFO *dmem)
{
    if (!ioctl(msys, IOCTL_MSYS_RELEASE_DMEM, dmem))
        return 0;
    ALGO_ERR("IOCTL_MSYS_RELEASE_DMEM error(%d, %s)\n", errno, strerror(errno));
    return -1;
}

static MI_RET allocate_physical(struct mve *mve, const char *name, U32 size, int plane, void **phys, U8 **virt)
{
    MSYS_DMEM_INFO dmem = {.VerChk_Version = DMEM_VERSION, .VerChk_Size = sizeof(dmem)};
    struct buffer_header *header;
    int length = name ? strlen(name) : -1;

    if (length < 0 || length > BUFFER_NAME_MAX)
    {
        ALGO_ERR("Buffer name is too long, max is %d but %d\n", BUFFER_NAME_MAX, length);
        return MI_MVE_RET_INVALID_BUFFER_NAME;
    }
    size += sizeof(*header);
    sprintf(dmem.name, "%s%d", name, plane);
    dmem.length = size;

    if (ioctl(mve->msys_fd, IOCTL_MSYS_FIND_DMEM_BY_NAME, &dmem))
        ALGO_ERR("can't query memory from /dev/msys name: %s\n", dmem.name);
    else if (dmem.phys)
    {
        ALGO_ERR("the buffer %s has been allocated\n", dmem.name);
        if (dmem.length < size)
        {
            ALGO_ERR("the allocated buffer %s is too small (%d < %d)\n", dmem.name, dmem.length, size);
            release_dmem(mve->msys_fd, &dmem);
            dmem.phys = 0;
        }
    }
    if (!dmem.phys)
    {
        memset(&dmem, 0, sizeof(dmem));
        dmem.VerChk_Version = DMEM_VERSION;
        dmem.VerChk_Size = sizeof(dmem);
        sprintf(dmem.name, "%s%d", name, plane);
        dmem.length = size;
        if (ioctl(mve->msys_fd, IOCTL_MSYS_REQUEST_DMEM, &dmem))
        {
            ALGO_ERR("can't allocate memory from /dev/msys name: %s\n", dmem.name);
            *phys = NULL;
            *virt = NULL;
            return MI_MVE_RET_MALLOC_ERROR;
        }
    }

    header = mmap(NULL, dmem.length, PROT_READ | PROT_WRITE, MAP_SHARED, mve->mem_fd, (U32)dmem.phys);
    if (header == MAP_FAILED)
    {
        release_dmem(mve->msys_fd, &dmem);
        *phys = NULL;
        *virt = NULL;
        return MI_MVE_RET_MALLOC_ERROR;
    }
    header->used = 1;
    header->size = dmem.length;
    *phys = (void *)(U32)(dmem.phys + sizeof(*header));
    *virt = (U8 *)(header + 1);
    header->link.next = mve->buffers.next;
    header->link.prev = &mve->buffers;
    header->link.next->prev = &header->link;
    mve->buffers.next = &header->link;
    strcpy(header->name, dmem.name);
    return MI_RET_SUCCESS;
}

static MI_RET free_physical(struct mve *mve, void *phys, void *virt)
{
    struct buffer_header *header = (struct buffer_header *)virt - 1;
    MSYS_DMEM_INFO dmem = {.VerChk_Version = DMEM_VERSION, .VerChk_Size = sizeof(dmem)};
    MI_RET ret = MI_RET_SUCCESS;

    header->link.next->prev = header->link.prev;
    header->link.prev->next = header->link.next;
    header->link.next = LINK_POISON;
    header->link.prev = LINK_POISON;
    strcpy(dmem.name, header->name);
    dmem.length = header->size;
    dmem.phys = (U32)phys - sizeof(*header);
    if (munmap(header, dmem.length))
    {
        ALGO_ERR("mumap %p is error(%s)\n", header, strerror(errno));
        ret = MI_MVE_RET_INVALID_ADDRESS;
    }
    return release_dmem(mve->msys_fd, &dmem) ? MI_MVE_RET_INVALID_ADDRESS : ret;
}

static MI_RET free_virtual(void *phys)
{
    if (!phys)
        return MI_MVE_RET_INVALID_ADDRESS;
    free(phys);
    return MI_RET_SUCCESS;
}

/* The sizes of an image's planes; 0 for a type that cannot be allocated. */
static int plane_sizes(MVE_IMAGE_TYPE_E type, int area, U32 size[IMAGE_PLANES])
{
    size[0] = size[1] = size[2] = area;
    switch (type)
    {
    case MVE_IMAGE_TYPE_U8C1:
    case MVE_IMAGE_TYPE_S8C1:
        return 1;
    case MVE_IMAGE_TYPE_YUV420SP:
        size[1] = area >> 1;
        return 2;
    case MVE_IMAGE_TYPE_YUV422SP:
    case MVE_IMAGE_TYPE_S8C2_PLANAR:
        return 2;
    case MVE_IMAGE_TYPE_S8C2_PACKAGE:
    case MVE_IMAGE_TYPE_S16C1:
    case MVE_IMAGE_TYPE_U16C1:
        size[0] = area * 2;
        return 1;
    case MVE_IMAGE_TYPE_U8C3_PACKAGE:
        size[0] = area * 3;
        return 1;
    case MVE_IMAGE_TYPE_U8C3_PLANAR:
        return 3;
    case MVE_IMAGE_TYPE_S32C1:
    case MVE_IMAGE_TYPE_U32C1:
        size[0] = area * 4;
        return 1;
    case MVE_IMAGE_TYPE_S64C1:
    case MVE_IMAGE_TYPE_U64C1:
        size[0] = area * 8;
        return 1;
    default:
        return 0;
    }
}

static int open_device(const char *path, const char *message)
{
    int fd = open(path, O_RDWR);

    if (fd < 1)
        ALGO_ERR("%s\n", message);
    return fd;
}

MVE_HANDLE MI_MVE_Init(MVE_IMG_INFO *pstImgInfo)
{
    struct mve *mve = calloc(1, sizeof(*mve));

    if (!mve)
        return NULL;
    mve->width = pstImgInfo->width;
    mve->height = pstImgInfo->height;
    mve->buffers.next = mve->buffers.prev = &mve->buffers;
    mve->cores = 4;
    mve->ive_fd = open_device("/dev/mstar_ive0", "Can't open HW device");
    if (mve->ive_fd < 1)
        goto no_ive;
    mve->msys_fd = open_device("/dev/msys", "Can't open physical memory manager");
    if (mve->msys_fd < 1)
        goto no_msys;
    mve->mem_fd = open_device("/dev/mem", "Can't open memory mapping");
    if (mve->mem_fd < 1)
        goto no_mem;

    if (!mte_chip_ok(&chip, 0))
        ALGO_ERR("The platform check is incorrect\n");
    else if (profile_create(&mve->profile, &profile_description))
        ALGO_ERR("AlgoProfile_Create() failed\n");
    return mve;

no_mem:
    close(mve->msys_fd);
no_msys:
    close(mve->ive_fd);
no_ive:
    free(mve);
    return NULL;
}

MI_RET MI_MVE_Uninit(MVE_HANDLE handle)
{
    struct mve *mve = handle;
    struct buffer_link *link;
    MI_RET ret = MI_RET_SUCCESS;

    if (!mve)
        return MI_MVE_RET_INVALID_ADDRESS;
    profile_destroy(&mve->profile, &profile_description);
    free(mve->work);
    free(mve->gmm);
    mve_klt_free(mve);
    for (link = mve->buffers.next; link != &mve->buffers; link = link->next)
    {
        ALGO_ERR("The buffer %s is not free while %s() is called!!\n", header_of(link)->name, __func__);
        ret = MI_MVE_RET_MALLOC_ERROR;
    }
    close(mve->ive_fd);
    close(mve->msys_fd);
    close(mve->mem_fd);
    free(mve);
    return ret;
}

MI_RET MI_MVE_AllocateImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage, MVE_IMAGE_TYPE_E enImageType, U16 u16Stride,
                            U16 u16Width, U16 u16Height, const char *pszName, MVE_MEM_ALLOC_TYPE_E enAllocType)
{
    U32 size[IMAGE_PLANES];
    int planes = plane_sizes(enImageType, u16Height * u16Stride, size);
    MI_RET ret = MI_RET_SUCCESS;
    int i;

    memset(pstImage, 0, sizeof(*pstImage));
    pstImage->enType = enImageType;
    pstImage->u16Width = u16Width;
    pstImage->u16Height = u16Height;
    if (!planes)
    {
        ALGO_ERR("Format is not support!!\n");
        return MI_MVE_RET_INVALID_PARAMETER;
    }
    for (i = 0; i < planes; i++)
    {
        pstImage->u16Stride[i] = u16Stride;
        if (enAllocType == MVE_MEM_ALLOC_TYPE_PHYSICAL)
            ret = allocate_physical(pMveHandle, pszName, size[i], i, &pstImage->pu32PhyAddr[i], &pstImage->pu8Addr[i]);
        else
        {
            pstImage->pu8Addr[i] = malloc(size[i]);
            pstImage->pu32PhyAddr[i] = pstImage->pu8Addr[i];
            if (!pstImage->pu8Addr[i])
                ret = MI_MVE_RET_MALLOC_ERROR;
        }
    }
    if (ret && enAllocType != MVE_MEM_ALLOC_TYPE_PHYSICAL)
    {
        for (i = 0; i < planes; i++)
            free(pstImage->pu8Addr[i]);
        memset(pstImage, 0, sizeof(*pstImage));
    }
    return ret;
}

MI_RET MI_MVE_FreeImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage)
{
    int is_virtual = pstImage->pu32PhyAddr[0] == pstImage->pu8Addr[0];
    U32 size[IMAGE_PLANES];
    int planes = plane_sizes(pstImage->enType, 0, size);
    MI_RET ret = MI_MVE_RET_INVALID_ADDRESS;
    int i;

    if (!planes)
    {
        ALGO_ERR("Format is not support!!\n");
        return MI_MVE_RET_INVALID_PARAMETER;
    }
    for (i = 0; i < planes; i++)
    {
        if (is_virtual)
            ret = free_virtual(pstImage->pu32PhyAddr[i]);
        else if (pstImage->pu8Addr[i] && pstImage->pu32PhyAddr[i])
            ret = free_physical(pMveHandle, pstImage->pu32PhyAddr[i], pstImage->pu8Addr[i]);
        else
            ret = MI_MVE_RET_INVALID_ADDRESS;
    }
    return ret;
}

MI_RET MI_MVE_AllocateBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer, S32 u32Size, const char *pszName,
                             MVE_MEM_ALLOC_TYPE_E enAllocType)
{
    pstBuffer->u32Size = u32Size;
    if (enAllocType == MVE_MEM_ALLOC_TYPE_PHYSICAL)
        return allocate_physical(pMveHandle, pszName, u32Size, 0, &pstBuffer->pu32PhyAddr, &pstBuffer->pu8VirAddr);
    pstBuffer->pu8VirAddr = malloc(u32Size);
    pstBuffer->pu32PhyAddr = pstBuffer->pu8VirAddr;
    return pstBuffer->pu8VirAddr ? MI_RET_SUCCESS : MI_MVE_RET_MALLOC_ERROR;
}

MI_RET MI_MVE_FreeBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer)
{
    if (pstBuffer->pu8VirAddr == pstBuffer->pu32PhyAddr)
        return free_virtual(pstBuffer->pu32PhyAddr);
    if (!pstBuffer->pu8VirAddr || !pstBuffer->pu32PhyAddr)
        return MI_MVE_RET_INVALID_ADDRESS;
    return free_physical(pMveHandle, pstBuffer->pu32PhyAddr, pstBuffer->pu8VirAddr);
}

MI_RET mve_fail(struct mve *mve, const char *function, MI_RET ret)
{
    struct profile_data *data = mve->profile.data;

    if (data)
    {
        data->last_fail_return = ret;
        data->failed_count++;
        strcpy(data->last_fail_call, function);
    }
    return ret;
}

int mve_enter(struct mve *mve, const char *function)
{
    struct profile_data *data;

    if (!mve || !mve->profile.root || mve->profile.magic != PROFILE_MAGIC)
    {
        ALGO_ERR("MVE handle is NULL\n");
        if (mve)
            mve_fail(mve, function, MI_MVE_RET_INIT_ERROR);
        return 1;
    }
    data = mve->profile.data;
    if (data)
    {
        data->work_buffer = mve->work_size;
        data->call_count++;
        strcpy(data->last_call, function);
    }
    return 0;
}

int mve_work_buffer(struct mve *mve, U32 size)
{
    if (mve->work_size >= size)
        return 0;
    if (mve->profile.data)
        mve->profile.data->work_buffer = size + mve->gmm_size;
    free(mve->work);
    mve->work = malloc(size);
    mve->work_size = mve->work ? size : 0;
    return mve->work ? 0 : mve_fail(mve, "MVE_Utl_CheckWorkBuffer", MI_MVE_RET_MALLOC_ERROR);
}
