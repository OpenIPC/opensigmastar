#ifndef IVE_EDGES_H
#define IVE_EDGES_H

#include "ive.h"

struct ive_mem
{
    MI_PHY   phys;
    uint8_t *virt;
    uint32_t size;
};

enum ive_thresh_u16_mode
{
    IVE_THRESH_U16_MIN_MID_MAX,
    IVE_THRESH_U16_MIN_ORI_MAX,
};

struct ive_thresh_u16_ctrl
{
    uint32_t mode;
    uint16_t low;
    uint16_t high;
    uint8_t  min;
    uint8_t  mid;
    uint8_t  max;
};

enum ive_mag_ang_mode
{
    IVE_MAG_ONLY,
    IVE_MAG_AND_ANG,
};

struct ive_mag_ang_ctrl
{
    uint32_t mode;
    uint16_t thresh;
    int8_t   mask[25];
};

int  ive_alloc_mem(struct ive_mem *mem, uint32_t size);
void ive_free_mem(struct ive_mem *mem);

int ive_thresh_u16(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst,
                   const struct ive_thresh_u16_ctrl *ctrl);
int ive_soft_thresh_u16(const struct ive_image *src, struct ive_image *dst, const struct ive_thresh_u16_ctrl *ctrl);
int ive_mag_and_ang(struct ive_image *src, struct ive_image *mag, struct ive_image *ang,
                    const struct ive_mag_ang_ctrl *ctrl);
int ive_hist(struct ive_image *src, struct ive_mem *dst);

#endif
