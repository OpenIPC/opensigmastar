#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

static MI_U32 pixel_size(const MI_IVE_Image_t *image)
{
    switch (image->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
            return 3;
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
            return 2;
        default:
            return 1;
    }
}

static MI_U32 smaller(MI_U32 a, MI_U32 b)
{
    return a < b ? a : b;
}

static void copy_rows(MI_U8 *to, MI_U32 to_step, const MI_U8 *from, MI_U32 from_step, MI_U32 bytes, MI_U32 rows)
{
    for (; rows; rows--, to += to_step, from += from_step)
        memcpy(to, from, bytes);
}

MI_S32 mve_pack(struct mve_packed *packed, MI_IVE_Image_t *images[], int count)
{
    int i;

    memset(packed, 0, sizeof(*packed));
    if (!images[0])
        return MVE_OK;

    for (i = 0; i < count; i++)
    {
        struct mve_packed_image *p     = &packed->images[i];
        MI_IVE_Image_t *         image = images[i];
        MI_U32                   bytes;

        if (!image || !image->apu8VirAddr[0])
            continue;
        p->rows = smaller(image->u16Height, images[0]->u16Height);
        bytes   = smaller(image->u16Width, images[0]->u16Width) * pixel_size(image);
        p->step = image->azu16Stride[0] * pixel_size(image);
        if (p->step <= bytes || !bytes || p->rows < 2)
            continue;

        p->memory = malloc(bytes * p->rows);
        if (!p->memory)
        {
            mve_unpack(packed, count);
            return MVE_ERR_NO_MEMORY;
        }
        copy_rows(p->memory, bytes, image->apu8VirAddr[0], p->step, bytes, p->rows);
        p->bytes                = bytes;
        p->original             = image->apu8VirAddr[0];
        p->image                = *image;
        p->image.apu8VirAddr[0] = p->memory;
        p->image.azu16Stride[0] = p->image.u16Width;
        images[i]               = &p->image;
    }
    return MVE_OK;
}

void mve_unpack(struct mve_packed *packed, int first_output)
{
    int i;

    for (i = 0; i < MVE_PACKED_IMAGES; i++)
    {
        struct mve_packed_image *p = &packed->images[i];

        if (p->memory && i >= first_output)
            copy_rows(p->original, p->step, p->memory, p->bytes, p->bytes, p->rows);
        free(p->memory);
        p->memory = NULL;
    }
}
