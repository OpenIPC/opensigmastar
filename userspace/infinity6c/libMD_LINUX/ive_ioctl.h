#ifndef __IVE_IOCTL_H__
#define __IVE_IOCTL_H__

#include <stdint.h>
#include <sys/ioctl.h>

enum ive_ioc_error
{
    IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT = 0x1000,
    IVE_IOC_ERROR_IMG_TOO_SMALL,
    IVE_IOC_ERROR_PROC_CONFIG,
    IVE_IOC_ERROR_BUSY,
    IVE_IOC_ERROR_MEMORY_FAILURE,
    IVE_IOC_ERROR_CLK,
};

enum ive_ioc_op
{
    IVE_IOC_OP_MAG_AND_ANG = 0x04,
    IVE_IOC_OP_THRESH      = 0x09,
    IVE_IOC_OP_THRESH_U16  = 0x0b,
    IVE_IOC_OP_AND         = 0x0c,
    IVE_IOC_OP_OR          = 0x0d,
    IVE_IOC_OP_ADD         = 0x0f,
    IVE_IOC_OP_SUB         = 0x10,
    IVE_IOC_OP_HISTOGRAM   = 0x13,
    IVE_IOC_OP_SAD         = 0x15,
};

enum ive_ioc_format
{
    IVE_IOC_FORMAT_B8C1  = 0,
    IVE_IOC_FORMAT_B16C1 = 3,
};

struct ive_ioc_image
{
    uint32_t format;
    uint16_t width;
    uint16_t height;
    uint64_t address[3];
    uint16_t stride[3];
};

struct ive_ioc_config
{
    uint32_t             op;
    struct ive_ioc_image input;
    struct ive_ioc_image output;
    union
    {
        struct
        {
            uint32_t mode;
            int8_t   mask[25];
            uint16_t thresh;
        } mag_and_ang;
        struct
        {
            uint32_t mode;
            uint16_t low;
            uint16_t high;
            uint8_t  min;
            uint8_t  mid;
            uint8_t  max;
        } thresh;
        struct
        {
            uint32_t mode;
            uint16_t weight_x;
            uint16_t weight_y;
        } add;
        struct
        {
            uint32_t mode;
        } sub;
        struct
        {
            uint32_t block_mode;
            uint32_t out_mode;
            uint16_t thresh;
            uint8_t  min;
            uint8_t  max;
        } sad;
        uint8_t size[56];
    };
};

_Static_assert(sizeof(struct ive_ioc_image) == 40, "ive_ioc_image");
_Static_assert(sizeof(struct ive_ioc_config) == 144, "ive_ioc_config");

#define IVE_IOC_PROCESS _IOW('I', 1, struct ive_ioc_config *)

#endif
