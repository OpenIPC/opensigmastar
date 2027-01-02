/* Multi-layer perceptrons with integer weights. Values between the layers have 16 fraction bits. */
#include <math.h>
#include "mve.h"

#define WEIGHT_BYTES 3
#define FRACTION_BITS 16
#define INPUT_MAX 0x7fffff
#define OUTPUT_MAX 0x7fffffff
#define LAYERS_MAX 8

static int round_half_even(double value)
{
    double whole, rest = modf(value, &whole);

    if (fabs(rest) == 0.5 && !((int)whole & 1))
        return whole;
    return value + (value >= 0 ? 0.5 : -0.5);
}

/* Fills a table with beta * (2 / (1 + exp(-alpha * x)) - 1) for x from 0 in steps of 1 / (1 << u8TabInPreci). */
MI_RET MI_MVE_ANN_CreateTable(S16 *ps16Table, U16 u16ElemNum, U8 u8TabInPreci, U8 u8TabOutNorm, float fAlpha, float fBeta, MVE_ANN_MLP_ACTIV_FUNC_E enActivFunc)
{
    int i;

    if (enActivFunc != MVE_ANN_MLP_ACTIV_FUNC_SIGMOID_SYM)
    {
        printf("ANN table does not support this mode now.\n");
        return MI_MVE_RET_NOT_SUPPORT;
    }
    for (i = 0; i < u16ElemNum; i++)
    {
        double power = exp((float)i / (float)(1 << u8TabInPreci) * -fAlpha);
        int value = round_half_even((2 / (power + 1) - 1) * fBeta * 32768 / (1 << u8TabOutNorm));

        ps16Table[i] = value > 32767 ? 32767 : value < -32768 ? -32768 : value;
        printf("ptr[%d] = %d\n", i, ps16Table[i]);
    }
    return MI_RET_SUCCESS;
}

static inline S64 clamp(S64 value, S64 max)
{
    return value > max ? max : value < -max ? -max : value;
}

static inline int take_weight(const U8 **weight)
{
    const U8 *p = *weight;

    *weight += WEIGHT_BYTES;
    return p[0] | p[1] << 8 | (S8)p[2] * 65536;
}

static inline S64 multiply(int value, int weight)
{
    return (S64)value * weight >> FRACTION_BITS;
}

static inline S64 scale(int value, const U8 **weight)
{
    S64 result = multiply(value, take_weight(weight));

    return result + take_weight(weight);
}

static int activate(int sum, const MVE_LOOK_UP_TABLE_S *table, int symmetric)
{
    int round = 15 - table->u8TabInPreci;
    int index = (abs(sum) + (1 << (round > 0 ? round : 0))) >> (16 - table->u8TabInPreci);
    int value;

    if (index >= table->u16ElemNum)
        index = table->u16ElemNum - 1;
    else if (index < 0)
        index = 0;
    value = ((S16 *)table->stTable.pu8VirAddr)[index] << (table->u8TabOutNorm + 1);
    return symmetric && sum < 0 ? -value : value;
}

/* The weights are a scale and an offset for every input, the weights and the bias for every neuron, and a scale and an offset for every output. */
MI_RET MI_MVE_ANN_MLP_Predict(MVE_HANDLE pMveHandle, MVE_SRC_MEM_INFO_S *pstSrc, MVE_LOOK_UP_TABLE_S *pstActivFuncTab, MVE_ANN_MLP_MODEL_S *pstAnnModel, MVE_DST_MEM_INFO_S *pstDst)
{
    const S32 *src = (const S32 *)pstSrc->pu8VirAddr;
    S32 *dst = (S32 *)pstDst->pu8VirAddr;
    const U8 *weight = pstAnnModel->stWeight.pu8VirAddr;
    const U16 *count = pstAnnModel->au16LayerCount;
    int layers = pstAnnModel->u8LayerNum;
    int symmetric = (U8)pstAnnModel->enActivFunc == MVE_ANN_MLP_ACTIV_FUNC_SIGMOID_SYM;
    int sum_max = (U8)pstActivFuncTab->s32TabInUpper * 65536 - 1;
    S32 *memory, *in, *out, *swap;
    int layer, i, k;

    if (layers < 1 || layers > LAYERS_MAX)
        return MI_MVE_RET_INVALID_PARAMETER;
    for (layer = 0; layer < layers; layer++)
        if (count[layer] > pstAnnModel->u16MaxCount)
            return MI_MVE_RET_INVALID_PARAMETER;
    memory = malloc(pstAnnModel->u16MaxCount * 2 * sizeof(*memory) + 1);
    if (!memory)
        return MI_MVE_RET_MALLOC_ERROR;
    in = memory;
    out = memory + pstAnnModel->u16MaxCount;

    for (i = 0; i < count[0]; i++)
        in[i] = clamp(scale(clamp(src[i], INPUT_MAX), &weight), INPUT_MAX);

    for (layer = 1; layer < layers; layer++)
    {
        for (i = 0; i < count[layer]; i++)
        {
            S64 sum = 0;

            for (k = 0; k < count[layer - 1]; k++)
                sum += multiply(in[k], take_weight(&weight));
            sum += take_weight(&weight);
            sum = sum > sum_max ? sum_max : sum < -sum_max ? -sum_max : sum;
            out[i] = activate(sum, pstActivFuncTab, symmetric);
        }
        swap = in;
        in = out;
        out = swap;
    }

    for (i = 0; i < count[layers - 1]; i++)
        dst[i] = clamp(scale(in[i], &weight), OUTPUT_MAX);
    free(memory);
    return MI_RET_SUCCESS;
}

/* The answer is an error although the model is loaded, unless it has at most one byte of weights: SigmaStar compares the number of blocks read with the size. */
MI_RET MI_MVE_ANN_MLP_LoadModel(const char *pchFileName, MVE_ANN_MLP_MODEL_S *pstAnnModel)
{
    FILE *file = fopen(pchFileName, "rb");
    U32 size;
    int complete = 0;

    if (file && fread(pstAnnModel, 1, sizeof(*pstAnnModel), file) == sizeof(*pstAnnModel))
    {
        size = pstAnnModel->stWeight.u32Size;
        pstAnnModel->stWeight.pu8VirAddr = malloc(size);
        if (pstAnnModel->stWeight.pu8VirAddr || !size)
            complete = fread(pstAnnModel->stWeight.pu8VirAddr, size, 1, file) >= size;
    }
    if (file)
        fclose(file);
    if (complete)
        return MI_RET_SUCCESS;
    printf("Error while reading model file\n");
    return MI_MVE_RET_INVALID_PARAMETER;
}

MI_RET MI_MVE_ANN_MLP_UnloadModel(MVE_ANN_MLP_MODEL_S *pstAnnModel)
{
    free(pstAnnModel->stWeight.pu8VirAddr);
    free(pstAnnModel);
    return MI_RET_SUCCESS;
}
