#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mi_ive.h"
#include "mi_sys.h"

#define WIDTH 320
#define HEIGHT 240
#define SAD_BLOCK 4
#define IMAGES 5

enum { SRC1, SRC2, DST1, DST2, SRC16 };

struct picture {
    MI_IVE_Image_t image[IMAGES];
};

static const int bytes[IMAGES] = { 1, 1, 2, 2, 2 };
static struct picture engine, cpu;
static int fails;

static int check(const char *what, MI_S32 ret)
{
    if (ret != MI_SUCCESS) {
        printf("FAIL %s = 0x%x\n", what, ret);
        fails++;
    }

    return ret;
}

#define CALL(f, ...) check(#f, f(__VA_ARGS__))

static int allocate(MI_IVE_Image_t *image, int size, int contiguous)
{
    void *virt = NULL;

    if (!contiguous) {
        virt = memalign(16, size);
        image->aphyPhyAddr[0] = (uintptr_t)virt;
    } else if (CALL(MI_SYS_MMA_Alloc, 0, NULL, size, &image->aphyPhyAddr[0]) ||
               CALL(MI_SYS_Mmap, image->aphyPhyAddr[0], size, &virt, TRUE)) {
        return -1;
    }
    image->apu8VirAddr[0] = virt;

    return virt ? 0 : -1;
}

static void set_type(struct picture *p, int index, MI_IVE_ImageType_e type, int width, int height)
{
    MI_IVE_Image_t *image = &p->image[index];

    image->eType = type;
    image->u16Width = width;
    image->u16Height = height;
    image->azu16Stride[0] = width;
}

static int size_of(int index)
{
    return WIDTH * HEIGHT * bytes[index];
}

static void set_types(int index, MI_IVE_ImageType_e type, int width, int height)
{
    set_type(&engine, index, type, width, height);
    set_type(&cpu, index, type, width, height);
}

static int prepare(void)
{
    int i, k;

    for (i = 0; i < IMAGES; i++) {
        if (allocate(&engine.image[i], size_of(i), 1) || allocate(&cpu.image[i], size_of(i), 0))
            return -1;
        for (k = 0; k < size_of(i); k++)
            cpu.image[i].apu8VirAddr[0][k] = rand() >> 7;
        memcpy(engine.image[i].apu8VirAddr[0], cpu.image[i].apu8VirAddr[0], size_of(i));
        MI_SYS_FlushInvCache(engine.image[i].apu8VirAddr[0], size_of(i));
    }
    set_types(SRC1, E_MI_IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    set_types(SRC2, E_MI_IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    set_types(DST1, E_MI_IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    set_types(DST2, E_MI_IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);

    return 0;
}

static void compare(const char *name, MI_S32 engine_ret, MI_S32 cpu_ret, int targets, int size)
{
    int i, k, wrong = 0;

    for (i = 0; i < targets; i++) {
        MI_U8 *a = engine.image[DST1 + i].apu8VirAddr[0], *b = cpu.image[DST1 + i].apu8VirAddr[0];

        MI_SYS_FlushInvCache(a, size_of(DST1));
        for (k = 0; k < size; k++)
            wrong += a[k] != b[k];
    }
    if (engine_ret || cpu_ret || wrong)
        fails++;
    printf("%s %-10s engine 0x%x cpu 0x%x, %d of %d bytes differ\n", engine_ret || cpu_ret || wrong ? "FAIL" : "OK",
           name, engine_ret, cpu_ret, wrong, targets * size);
}

#define PIXELS (WIDTH * HEIGHT)
#define BOTH(name, targets, size, f, ...)                              \
    do {                                                               \
        struct picture *p = &engine;                                   \
        MI_S32 first = f(0, __VA_ARGS__), second;                      \
        p = &cpu;                                                      \
        second = f(0, __VA_ARGS__);                                    \
        compare(name, first, second, targets, size);                   \
    } while (0)
#define IMAGE(index) (&p->image[index])

int main(int argc, char **argv)
{
    MI_IVE_ThreshCtrl_t thresh = { E_MI_IVE_THRESH_MODE_MIN_MID_MAX, 60, 180, 1, 128, 250 };
    MI_IVE_ThreshS16Ctrl_t thresh_s16 = { .eMode = E_MI_IVE_THRESH_S16_MODE_S16_TO_U8_MIN_ORI_MAX,
                                          .s16LowThr = 20, .s16HighThr = 200 };
    MI_IVE_ThreshU16Ctrl_t thresh_u16 = { .eMode = E_MI_IVE_THRESH_U16_MODE_U16_TO_U8_MIN_MID_MAX,
                                          .u16LowThr = 9000, .u16HighThr = 50000, .u8MinVal = 3, .u8MidVal = 99,
                                          .u8MaxVal = 201 };
    MI_IVE_AddCtrl_t add = { E_MI_IVE_ADD_MODE_ROUNDING, 0x4000, 0xc000 };
    MI_IVE_SubCtrl_t sub = { E_MI_IVE_SUB_MODE_ABS };
    MI_IVE_SadCtrl_t sad = { E_MI_IVE_SAD_MODE_MB_4X4, E_MI_IVE_SAD_OUT_CTRL_16BIT_BOTH, 500, 10, 240 };
    MI_IVE_FilterCtrl_t filter = { .as8Mask = { [6] = 1, 2, 1, [11] = 2, 4, 2, [16] = 1, 2, 1 }, .u8Norm = 4 };
    int blocks = PIXELS / SAD_BLOCK / SAD_BLOCK, rounds = argc > 1 ? atoi(argv[1]) : 1;

    setbuf(stdout, NULL);
    if (CALL(MI_SYS_Init, 0) || CALL(MI_IVE_Create, 0) || prepare())
        return 1;

    while (rounds-- && !fails) {
        BOTH("thresh", 1, PIXELS, MI_IVE_Thresh, IMAGE(SRC1), IMAGE(DST1), &thresh, TRUE);
        BOTH("and", 1, PIXELS, MI_IVE_And, IMAGE(SRC1), IMAGE(SRC2), IMAGE(DST1), TRUE);
        BOTH("or", 1, PIXELS, MI_IVE_Or, IMAGE(SRC1), IMAGE(SRC2), IMAGE(DST1), TRUE);
        BOTH("xor", 1, PIXELS, MI_IVE_Xor, IMAGE(SRC1), IMAGE(SRC2), IMAGE(DST1), TRUE);
        BOTH("add", 1, PIXELS, MI_IVE_Add, IMAGE(SRC1), IMAGE(SRC2), IMAGE(DST1), &add, TRUE);
        BOTH("sub", 1, PIXELS, MI_IVE_Sub, IMAGE(SRC1), IMAGE(SRC2), IMAGE(DST1), &sub, TRUE);
        set_types(SRC16, E_MI_IVE_IMAGE_TYPE_S16C1, WIDTH, HEIGHT);
        BOTH("thresh_s16", 1, PIXELS, MI_IVE_ThreshS16, IMAGE(SRC16), IMAGE(DST1), &thresh_s16, TRUE);
        set_types(SRC16, E_MI_IVE_IMAGE_TYPE_U16C1, WIDTH, HEIGHT);
        BOTH("thresh_u16", 1, PIXELS, MI_IVE_ThreshU16, IMAGE(SRC16), IMAGE(DST1), &thresh_u16, TRUE);
        BOTH("filter", 1, PIXELS, MI_IVE_Filter, IMAGE(SRC1), IMAGE(DST1), &filter, TRUE);
        set_types(DST1, E_MI_IVE_IMAGE_TYPE_U16C1, WIDTH / SAD_BLOCK, HEIGHT / SAD_BLOCK);
        set_types(DST2, E_MI_IVE_IMAGE_TYPE_U8C1, WIDTH / SAD_BLOCK, HEIGHT / SAD_BLOCK);
        BOTH("sad", 2, blocks, MI_IVE_Sad, IMAGE(SRC1), IMAGE(SRC2), IMAGE(DST1), IMAGE(DST2), &sad, TRUE);
        set_types(DST1, E_MI_IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    }

    CALL(MI_IVE_Destroy, 0);
    CALL(MI_SYS_Exit, 0);
    puts(fails ? "FAIL" : "PASS");

    return fails != 0;
}
