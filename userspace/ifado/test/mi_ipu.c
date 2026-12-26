#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include "mi_ipu.h"
#include "mi_sys.h"
#include "ipu_chip.h"
#include "sgs_img_hdr.h"

#define SIDE 32
#define CLASSES 10
#define VARIABLE 0x10000

struct made {
    sgs_img_hdr head;
    uint8_t pad[512 - sizeof(sgs_img_hdr)];
    SGS_Tensor_t in, out;
    char names[2][16];
    uint8_t data[1024] __attribute__((aligned(64)));
    uint8_t commands[1024] __attribute__((aligned(64)));
};

struct worker {
    MI_IPU_CHN chn;
    int count, stop, ok, canceled, other;
    MI_S32 last;
    volatile MI_U32 tid;
};

static struct made made;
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

static void expect(const char *what, MI_S32 ret, MI_S32 want)
{
    printf("%s: 0x%x\n", what, ret);
    if (ret != want) {
        printf("FAIL %s, 0x%x expected\n", what, want);
        fails++;
    }
}

static double now(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

static int read_made(void *dst, int offset, int size, char *ctx)
{
    if (offset < 0 || size < 0 || offset + size > (int)sizeof(struct made))
        return -1;
    memcpy(dst, ctx + offset, size);

    return 0;
}

static int read_file(void *dst, int offset, int size, char *ctx)
{
    FILE *f = fopen(ctx, "rb");
    int ret;

    if (!f)
        return -1;
    ret = fseek(f, offset, SEEK_SET) || fread(dst, 1, size, f) != (size_t)size;
    fclose(f);

    return ret ? -1 : 0;
}

static void tensor(SGS_Tensor_t *t, const int *shape, int dims, SGS_TensorType_e type, SGS_TensorDDRType_e ddr, int unit, int name)
{
    int i, size = unit;

    for (i = 0; i < dims; i++) {
        t->s32Tensorshape[10 - dims + i] = shape[i];
        size *= shape[i];
    }
    t->eTensorType = type;
    t->eDDRType = ddr;
    t->u32RootInnermostStride = shape[dims - 1];
    t->s32AlignedBufSize = (size + 63) & ~63;
    t->fScalar = 0.5;
    t->s32TensorDim = dims;
    t->u32TensorNameLength = strlen(made.names[name]);
    t->u32TensorNameOffset = offsetof(struct made, names[name]);
}

static void make_model(void)
{
    static const int in[] = { 1, SIDE, SIDE, 3 }, out[] = { 1, CLASSES };
    sgs_img_hdr *h = &made.head;

    memset(&made, 0, sizeof(made));
    memcpy(h->u8Magic, "SGSI", 4);
    strcpy((char *)h->u8Version, IPU_MODEL_VERSION);
    strcpy(made.names[0], "picture");
    strcpy(made.names[1], "classes");
    h->s32InputNum = 1;
    h->s32OutputNum = 1;
    h->u32ModelOffset = offsetof(struct made, data);
    h->u32ModelSize = sizeof(made.data);
    h->u32BufferSize = 0x4000;
    h->u32BufferSize1 = 0x8000;
    h->u32OfflineCount = 1;
    h->u32Batch[0] = 1;
    h->u32OfflineOffset[0] = offsetof(struct made, commands);
    h->u32OfflineCmdSize[0] = sizeof(made.commands);
    h->eHashAlg = SGS_HASH_UNKNOWN;
    h->u32InputOffset = offsetof(struct made, in);
    h->u32InputLength = sizeof(made.in);
    h->u32OutputOffset = offsetof(struct made, out);
    h->u32OutputLength = sizeof(made.out);
    h->u32YUV420_H_Pitch_Alignment = 16;
    h->u32YUV420_V_Pitch_Alignment = 2;
    h->u32XRGB_H_Pitch_Alignment = 16;
    h->u32ImageSize = sizeof(made);
    tensor(&made.in, in, 4, E_TENSOR_TYPE_UINT8, E_TENSOR_DDR_TYPE_RGB, 1, 0);
    tensor(&made.out, out, 2, E_TENSOR_TYPE_INT16, E_TENSOR_DDR_TYPE_IPU_S16_NHWC, 2, 1);
}

static int show(MI_IPU_CHN chn)
{
    static MI_IPU_SubNet_InputOutputDesc_t desc;
    MI_IPU_TensorDesc_t *t;
    unsigned i, j, n;

    if (CALL(MI_IPU_GetInOutTensorDesc, chn, &desc))
        return -1;
    n = desc.u32InputTensorCount;
    for (i = 0; i < n + desc.u32OutputTensorCount; i++) {
        t = i < n ? &desc.astMI_InputTensorDescs[i] : &desc.astMI_OutputTensorDescs[i - n];
        printf("%s %s format %d shape", i < n ? "in " : "out", t->name, t->eElmFormat);
        for (j = 0; j < t->u32TensorDim; j++)
            printf(" %u", t->u32TensorShape[j]);
        printf(" size %u aligned %d\n", t->u32BufSize, t->s32AlignedBufSize);
    }

    return 0;
}

static void *work(void *arg)
{
    MI_IPU_TensorVector_t in, out;
    struct worker *w = arg;
    MI_S32 ret;

    w->tid = syscall(SYS_gettid);
    while (!w->stop && w->count-- > 0) {
        if (CALL(MI_IPU_GetInputTensors, w->chn, &in))
            break;
        if (CALL(MI_IPU_GetOutputTensors, w->chn, &out)) {
            CALL(MI_IPU_PutInputTensors, w->chn, &in);
            break;
        }
        ret = MI_IPU_Invoke(w->chn, &in, &out);
        w->last = ret;
        if (!ret)
            w->ok++;
        else if (ret == E_IPU_ERR_INVOKE_CANCELED)
            w->canceled++;
        else
            w->other++;
        CALL(MI_IPU_PutOutputTensors, w->chn, &out);
        CALL(MI_IPU_PutInputTensors, w->chn, &in);
    }

    return NULL;
}

static void run(MI_IPU_CHN *chn, int channels, int count)
{
    struct worker w[4] = { 0 };
    pthread_t t[4];
    double t0 = now();
    int i, total = 0;

    for (i = 0; i < channels; i++) {
        w[i].chn = chn[i];
        w[i].count = count;
        pthread_create(&t[i], NULL, work, &w[i]);
    }
    for (i = 0; i < channels; i++) {
        pthread_join(t[i], NULL);
        total += w[i].ok;
        if (w[i].ok != count) {
            printf("FAIL channel %d: %d of %d runs, last 0x%x\n", chn[i], w[i].ok, count, w[i].last);
            fails++;
        }
    }
    printf("%d threads: %d runs in %.0f ms\n", channels, total, now() - t0);
}

static void cancel(MI_IPU_CHN chn)
{
    struct worker w = { .chn = chn, .count = 1000000 };
    pthread_t t;
    int i, done = 0;

    pthread_create(&t, NULL, work, &w);
    for (i = 0; i < 200 && w.canceled < 3; i++) {
        usleep(3000);
        if (w.tid)
            done += MI_IPU_CancelInvoke(w.tid, chn) == MI_SUCCESS;
    }
    w.stop = 1;
    pthread_join(t, NULL);
    printf("cancel: %s, other results %d\n", done && w.canceled ? "works" : "does not work", w.other);
    if (!done || !w.canceled || w.other) {
        printf("FAIL cancel: %d calls, %d canceled, %d ok, %d other, last 0x%x\n", done, w.canceled, w.ok, w.other, w.last);
        fails++;
    }
}

static void runtime(MI_IPU_CHN chn)
{
    static MI_IPU_BatchInvokeParam_t p;
    MI_IPU_RuntimeInfo_t info;

    memset(&p, 0, sizeof(p));
    memset(&info, 0, sizeof(info));
    p.u32BatchN = 1;
    if (CALL(MI_IPU_GetInputTensors2, chn, &p))
        return;
    if (!CALL(MI_IPU_GetOutputTensors2, chn, &p)) {
        CALL(MI_IPU_Invoke2, chn, &p, &info);
        printf("runtime: %llu us, read %llu, write %llu\n", info.u64IpuTime, info.u64BandWidthRead, info.u64BandWidthWrite);
        CALL(MI_IPU_PutOutputTensors2, chn, &p);
    }
    CALL(MI_IPU_PutInputTensors2, chn, &p);
}

int main(int argc, char **argv)
{
    MI_IPU_OfflineModelStaticInfo_t info;
    SerializedReadFunc reader = read_made;
    MI_IPUChnAttr_t attr = { 0 };
    MI_IPU_DevAttr_t dev = { 0 };
    MI_IPU_CHN chn[2], none = 0;
    char *model = (char *)&made;
    int count = 20, cycles = 1, c, i, n;

    while ((c = getopt(argc, argv, "m:n:C:")) != -1) {
        switch (c) {
        case 'm': model = optarg; reader = read_file; break;
        case 'n': count = atoi(optarg); break;
        case 'C': cycles = atoi(optarg); break;
        default:
            printf("usage: %s [-m model file] [-n runs] [-C cycles]\n", argv[0]);
            return 2;
        }
    }

    make_model();
    if (CALL(MI_SYS_Init, 0))
        return 1;
    attr.u32InputBufDepth = 2;
    attr.u32OutputBufDepth = 2;
    dev.u32MaxVariableBufSize = VARIABLE;
    dev.u32CoreMask = IPU_DEV_0;
    if (!CALL(MI_IPU_GetOfflineModeStaticInfo, reader, model, &info)) {
        printf("model %u bytes, variable buffer %u\n", info.u32OfflineModelSize, info.u32VariableBufferSize);
        dev.u32MaxVariableBufSize = info.u32VariableBufferSize;
    }

    for (i = 1; i <= cycles; i++) {
        c = fails;
        expect("channel without device", MI_IPU_CreateCHN(&none, &attr, reader, model), E_IPU_ERR_NO_CREATED_IPU_DEVICE);
        if (CALL(MI_IPU_CreateDevice, &dev, NULL, NULL, 0))
            break;
        made.head.u8Magic[0] ^= 1;
        expect("not a model", MI_IPU_CreateCHN(&none, &attr, read_made, (char *)&made), E_IPU_ERR_MISMATCH_MODEL);
        made.head.u8Magic[0] ^= 1;
        made.head.u8Version[0] ^= 1;
        expect("model of another chip", MI_IPU_CreateCHN(&none, &attr, read_made, (char *)&made), E_IPU_ERR_MISMATCH_MODEL);
        made.head.u8Version[0] ^= 1;

        for (n = 0; n < 2; n++)
            if (CALL(MI_IPU_CreateCHN, &chn[n], &attr, reader, model))
                break;
        if (n) {
            show(chn[0]);
            run(chn, 1, count);
            runtime(chn[0]);
            if (n > 1)
                run(chn, 2, count);
            cancel(chn[0]);
            run(chn, 1, count);
        }
        while (n--)
            CALL(MI_IPU_DestroyCHN, chn[n]);
        CALL(MI_IPU_DestroyDevice);
        printf("cycle %d %s\n", i, fails == c ? "PASS" : "FAIL");
    }
    CALL(MI_SYS_Exit, 0);
    printf("%s\n", fails ? "FAILED" : "PASSED");

    return fails != 0;
}
