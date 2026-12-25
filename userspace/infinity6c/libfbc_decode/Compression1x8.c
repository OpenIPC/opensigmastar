#include <stdlib.h>

#include "fbc_decode.h"

#define PIXEL_MAX 4095

typedef struct
{
    int count;
    int code_bits;
    int base_shift;
    int enable_th;
    int trunc_shift[FBC_PIXELS - FBC_EDGE_MIN];
    int tag_pos;
    unsigned char tag[10];
} FBC_EdgeDesc_t;

static const int L2HA[FBC_PIXELS][FBC_PIXELS] = {
    {1, 1, 1, 1, 1, 1, 1, 1},     {1, 1, 1, 1, -1, -1, -1, -1}, {1, 1, -1, -1, -1, -1, 1, 1}, {1, 1, -1, -1, 1, 1, -1, -1},
    {1, -1, -1, 1, 1, -1, -1, 1}, {1, -1, -1, 1, -1, 1, 1, -1}, {1, -1, 1, -1, -1, 1, -1, 1}, {1, -1, 1, -1, 1, -1, 1, -1},
};

static const FBC_EdgeDesc_t stEdgeDesc[FBC_EDGES] = {
    {2, 3, 3, 63, {5, 5, 5, 5, 5, 5}, 57, {0, 1, 0, 1}},
    {3, 3, 2, 63, {5, 4, 4, 4, 5}, 57, {0, 0, 0, 1}},
    {4, 3, 2, 63, {4, 3, 3, 4}, 56, {0, 1, 1, 0, 1}},
    {5, 3, 2, 63, {2, 2, 2}, 55, {0, 1, 1, 1, 0, 1}},
    {6, 4, 2, 127, {2, 2}, 54, {0, 1, 1, 1, 1, 0, 1}},
    {7, 4, 2, 127, {2}, 53, {0, 1, 1, 1, 1, 1, 0, 1}},
};

static inline int min_int(int a, int b)
{
    return (a < b) ? a : b;
}

static inline int max_int(int a, int b)
{
    return (a > b) ? a : b;
}

static inline int clip_pixel(int val)
{
    return max_int(min_int(val, PIXEL_MAX), 0);
}

static inline int edge_pixel(int pos, int idx)
{
    return pos ? idx : FBC_PIXELS - 1 - idx;
}

static void put_bits(unsigned char *bits, int start, int count, int val)
{
    int i;

    for (i = 0; i < count; i++)
    {
        bits[start + i] = (val >> i) & 1;
    }
}

static int get_bits(const unsigned char *bits, int start, int count)
{
    int val = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        val += bits[start + i] << i;
    }

    return val;
}

static void put_step(unsigned char *bits, int start, int step)
{
    switch (step)
    {
        case 1:
            put_bits(bits, start, 2, 0);
            break;
        case 2:
            put_bits(bits, start, 2, 1);
            break;
        case 4:
            put_bits(bits, start, 2, 2);
            break;
        case 8:
            put_bits(bits, start, 2, 3);
            break;
        default:
            break;
    }
}

static inline void add_error(int *sad, int *diffmax, int err)
{
    err = abs(err);
    *sad += err;
    *diffmax = max_int(*diffmax, err);
}

static inline int truncate_error(int pixel, int shift)
{
    return (pixel & ((1 << shift) - 1)) - (1 << (shift - 1));
}

static int truncate_round(Compression1x8 *self, int val, int shift)
{
    if (self->_reg.comp_de_tr_round_md)
    {
        return val << shift;
    }

    if ((0 == val) && self->_reg.comp_de_tr_round_zero)
    {
        return 0;
    }

    return (val << shift) + (1 << (shift - 1));
}

static void CalculateEdgeSAD(Compression1x8 *self, const int *pixel, int edge)
{
    const FBC_EdgeDesc_t *desc = &stEdgeDesc[edge];
    int low[2];
    int range[2];
    int scale = desc->enable_th >> 6;
    int sad = 0;
    int diffmax = 0;
    int step = 1;
    int max;
    int pos;
    int code;
    int val;
    int i;

    self->SAD_edge[edge] = 32767;
    self->Diffmax_edge[edge] = PIXEL_MAX;
    self->StepSize_edge[edge] = 1;
    self->flagEdge[edge] = 0;

    for (pos = 0; pos < 2; pos++)
    {
        low[pos] = pixel[edge_pixel(pos, 0)];
        max = low[pos];
        for (i = 1; i < desc->count; i++)
        {
            low[pos] = min_int(low[pos], pixel[edge_pixel(pos, i)]);
            max = max_int(max, pixel[edge_pixel(pos, i)]);
        }
        low[pos] &= ~((1 << desc->base_shift) - 1);
        range[pos] = abs(max - low[pos]);
    }

    self->Pminmax_edge_l[edge] = range[0];
    self->Pminmax_edge_r[edge] = range[1];
    pos = (range[0] > range[1]) ? 1 : 0;
    self->edge_pos[edge] = pos;

    if (((range[0] > desc->enable_th) || (range[0] > self->_reg.edge_diffmin_th))
        && ((range[1] > desc->enable_th) || (range[1] > self->_reg.edge_diffmin_th)))
    {
        return;
    }

    self->flagEdge[edge] = 1;
    if ((range[0] > (8 << scale) - 1) && (range[1] > (8 << scale) - 1))
    {
        step = 2;
        if ((range[0] > (16 << scale) - 1) && (range[1] > (16 << scale) - 1))
        {
            step = 4;
            if ((range[0] > (32 << scale) - 1) && (range[1] > (32 << scale) - 1))
            {
                step = 8;
            }
        }
        self->StepSize_edge[edge] = step;
    }

    for (i = desc->count; i < FBC_PIXELS; i++)
    {
        add_error(&sad, &diffmax, truncate_error(pixel[edge_pixel(pos, i)], desc->trunc_shift[i - desc->count]));
    }

    for (i = 0; i < desc->count; i++)
    {
        val = pixel[edge_pixel(pos, i)];
        code = min_int((abs(val - low[pos]) + (step >> 1)) / step, (1 << desc->code_bits) - 1);
        add_error(&sad, &diffmax, val - (code * step + low[pos]));
    }

    self->SAD_edge[edge] = sad;
    self->Diffmax_edge[edge] = diffmax;
}

static void encodeEdge(Compression1x8 *self, const int *pixel, unsigned char *bits, int edge)
{
    const FBC_EdgeDesc_t *desc = &stEdgeDesc[edge];
    int pos = self->edge_pos[edge] ? 1 : 0;
    int step = self->StepSize_edge[edge];
    int out = 0;
    int low = pixel[edge_pixel(pos, 0)];
    int base;
    int code;
    int shift;
    int val;
    int i;

    for (i = 1; i < desc->count; i++)
    {
        low = min_int(low, pixel[edge_pixel(pos, i)]);
    }
    base = low & ~((1 << desc->base_shift) - 1);

    for (i = 0; i < desc->count; i++)
    {
        val = self->flagEdge[edge] ? abs(pixel[edge_pixel(pos, i)] - base) : 0;
        code = min_int((val + (step >> 1)) / step, (1 << desc->code_bits) - 1);
        put_bits(bits, out, desc->code_bits, code);
        out += desc->code_bits;
    }

    put_bits(bits, out, 12 - desc->base_shift, low >> desc->base_shift);
    out += 12 - desc->base_shift;

    for (i = desc->count; i < FBC_PIXELS; i++)
    {
        shift = desc->trunc_shift[i - desc->count];
        val = pixel[edge_pixel(pos, i)];
        if (self->_reg.comp_enc_trun_rnd)
        {
            val = clip_pixel(val + (1 << (shift - 1)));
        }
        put_bits(bits, out, 12 - shift, val >> shift);
        out += 12 - shift;
    }

    while (out < desc->tag_pos)
    {
        bits[out++] = 0;
    }

    bits[desc->tag_pos] = self->edge_pos[edge] & 1;
    put_step(bits, desc->tag_pos + 1, step);
    for (i = desc->tag_pos + 3; i < FBC_BITS; i++)
    {
        bits[i] = desc->tag[i - desc->tag_pos - 3];
    }
}

static void decodeEdge(Compression1x8 *self, const unsigned char *bits, int *pixel, int edge)
{
    const FBC_EdgeDesc_t *desc = &stEdgeDesc[edge];
    int pos = bits[desc->tag_pos] ? 1 : 0;
    int step = 1 << get_bits(bits, desc->tag_pos + 1, 2);
    int in = desc->count * desc->code_bits;
    int base = get_bits(bits, in, 12 - desc->base_shift) << desc->base_shift;
    int shift;
    int i;

    for (i = 0; i < desc->count; i++)
    {
        pixel[edge_pixel(pos, i)] = min_int(get_bits(bits, i * desc->code_bits, desc->code_bits) * step + base, PIXEL_MAX);
    }

    in += 12 - desc->base_shift;
    for (i = desc->count; i < FBC_PIXELS; i++)
    {
        shift = desc->trunc_shift[i - desc->count];
        pixel[edge_pixel(pos, i)] = truncate_round(self, get_bits(bits, in, 12 - shift), shift);
        in += 12 - shift;
    }
}

Compression1x8 *Compression1x8_ctor_base(Compression1x8 *self)
{
    self->_reg.compress_enable = 1;
    self->_reg.compress_edgefisrt_enable = 1;
    self->_reg.compress_edgefisrt_finalth = 2000;
    self->_reg.compress_edgemin_th = 2000;
    self->_reg.compress_edgemin_ratio = 1;
    self->_reg.edge_diffmin_th = 200;
    self->_reg.comp_enc_trun_rnd = 0;
    self->_reg.comp_de_tr_round_md = 0;
    self->_reg.comp_de_tr_round_zero = 0;

    return self;
}

Compression1x8 *Compression1x8_dtor_base(Compression1x8 *self)
{
    return self;
}

Compression1x8 *Compression1x8_ctor(Compression1x8 *self)
{
    return Compression1x8_ctor_base(self);
}

Compression1x8 *Compression1x8_dtor(Compression1x8 *self)
{
    return Compression1x8_dtor_base(self);
}

void DecompressFrame(Compression1x8 *self, unsigned char *in, unsigned short *out, int width, int height, int reserved)
{
    unsigned char bits[FBC_BITS];
    int pixel[FBC_PIXELS];
    int x;
    int y;
    int i;

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x += FBC_PIXELS)
        {
            for (i = 0; i < FBC_PIXELS; i++)
            {
                put_bits(bits, i * 8, 8, in[y * width + x + i]);
            }

            Decode_bitstream(self, bits, pixel);

            for (i = 0; i < min_int(FBC_PIXELS, width - x); i++)
            {
                out[y * width + x + i] = pixel[i] << 4;
            }
        }
    }
}

void EncodePixel8(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    EncodeCalculateSAD(self, pixel);
    Encode_modeselect(self);
    Encode_bitstream(self, pixel, bits);
}

void Encode_bitstream(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    switch (self->mode)
    {
        case E_FBC_MODE_HADAMA:
            encodeHadama(self, pixel, bits);
            break;
        case E_FBC_MODE_MINMAX:
            encodeMinMax(self, pixel, bits);
            break;
        case E_FBC_MODE_DPCM:
            encodeDPCM(self, pixel, bits);
            break;
        case E_FBC_MODE_EDGE2:
            encodeEdge2(self, pixel, bits);
            break;
        case E_FBC_MODE_EDGE3:
            encodeEdge3(self, pixel, bits);
            break;
        case E_FBC_MODE_EDGE4:
            encodeEdge4(self, pixel, bits);
            break;
        case E_FBC_MODE_EDGE5:
            encodeEdge5(self, pixel, bits);
            break;
        case E_FBC_MODE_EDGE6:
            encodeEdge6(self, pixel, bits);
            break;
        case E_FBC_MODE_EDGE7:
            encodeEdge7(self, pixel, bits);
            break;
        case E_FBC_MODE_TRUNCATE:
        default:
            encodeTruncate(self, pixel, bits);
            break;
    }
}

void Decode_bitstream(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    if (!bits[63])
    {
        decodeHadama(self, bits, pixel);
    }
    else if (bits[62])
    {
        decodeDPCM(self, bits, pixel);
    }
    else if (!bits[61])
    {
        if (bits[60])
        {
            decodeTruncate(self, bits, pixel);
        }
        else
        {
            decodeEdge3(self, bits, pixel);
        }
    }
    else if (!bits[60])
    {
        decodeEdge2(self, bits, pixel);
    }
    else if (!bits[59])
    {
        decodeEdge4(self, bits, pixel);
    }
    else if (!bits[58])
    {
        decodeEdge5(self, bits, pixel);
    }
    else if (!bits[57])
    {
        decodeEdge6(self, bits, pixel);
    }
    else if (!bits[56])
    {
        decodeEdge7(self, bits, pixel);
    }
    else
    {
        decodeMinMax(self, bits, pixel);
    }
}

void EncodeCalculateSAD(Compression1x8 *self, int *pixel)
{
    int i;

    self->Pmin = PIXEL_MAX;
    self->Pmax = 0;
    for (i = 0; i < FBC_PIXELS; i++)
    {
        self->Pmin = min_int(self->Pmin, pixel[i]);
        self->Pmax = max_int(self->Pmax, pixel[i]);
    }

    CalculateHadama(self, pixel);
    CalculateMinMaxSAD(self, pixel);
    CalculateDPCMSAD(self, pixel);
    CalculateTruncateSAD(self, pixel);
    CalculateEdge2SAD(self, pixel);
    CalculateEdge3SAD(self, pixel);
    CalculateEdge4SAD(self, pixel);
    CalculateEdge5SAD(self, pixel);
    CalculateEdge6SAD(self, pixel);
    CalculateEdge7SAD(self, pixel);
}

void CalculateHadama(Compression1x8 *self, int *pixel)
{
    int coef[FBC_PIXELS];
    int limit;
    int shift;
    int val;
    int i;
    int j;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        coef[i] = 0;
        for (j = 0; j < FBC_PIXELS; j++)
        {
            coef[i] += L2HA[i][j] * pixel[j];
        }
    }

    self->LS = 0;
    for (i = 3; i >= 0; i--)
    {
        limit = 1 << (14 - i);
        for (j = 1; j < FBC_PIXELS; j++)
        {
            if ((coef[j] >= limit) || (coef[j] < -limit))
            {
                break;
            }
        }
        if (FBC_PIXELS == j)
        {
            self->LS = i;
            break;
        }
    }

    shift = 8 - self->LS;
    limit = 16383 >> self->LS;

    val = coef[0] + 4;
    self->phadama6B[0] = (val >= 32768) ? PIXEL_MAX : (val >> 3);
    for (i = 1; i < FBC_PIXELS; i++)
    {
        val = coef[i] + (1 << (shift - 1));
        if ((coef[i] >= 0) && (val > limit))
        {
            val = limit;
        }
        self->phadama6B[i] = val >> shift;
    }

    coef[0] = self->phadama6B[0] << 3;
    for (i = 1; i < FBC_PIXELS; i++)
    {
        coef[i] = self->phadama6B[i] * (1 << shift);
    }

    self->SAD_hadama_6B = 0;
    self->Diffmax_hadama_6B = 0;
    for (i = 0; i < FBC_PIXELS; i++)
    {
        val = 0;
        for (j = 0; j < FBC_PIXELS; j++)
        {
            val += L2HA[i][j] * coef[j];
        }
        add_error(&self->SAD_hadama_6B, &self->Diffmax_hadama_6B, pixel[i] - (val >> 3));
    }
}

void CalculateMinMaxSAD(Compression1x8 *self, int *pixel)
{
    int middle = (self->Pmin + self->Pmax) >> 1;
    int half = self->Pmax - middle;
    int ref;
    int i;

    half = (half >> 1) + half % 2;
    self->SAD_minmax = 0;
    self->Diffmax_minmax = 0;
    for (i = 0; i < FBC_PIXELS; i++)
    {
        if (abs(pixel[i] - middle) < half)
        {
            self->DiffminmaxFlag[i] = 0;
            ref = middle;
        }
        else if (pixel[i] < middle)
        {
            self->DiffminmaxFlag[i] = 1;
            ref = self->Pmin;
        }
        else
        {
            self->DiffminmaxFlag[i] = 2;
            ref = self->Pmax;
        }
        add_error(&self->SAD_minmax, &self->Diffmax_minmax, pixel[i] - ref);
    }
}

void CalculateDPCMSAD(Compression1x8 *self, int *pixel)
{
    int range = self->Pmax - self->Pmin;
    int step;
    int code;
    int i;

    self->SAD_dpcm = 32767;
    self->Diffmax_dpcm = PIXEL_MAX;
    self->StepSize = 1;
    for (i = 0; i < FBC_PIXELS; i++)
    {
        self->Diffmin[i] = abs(pixel[i] - self->Pmin);
    }

    if (range >= 512)
    {
        return;
    }

    if (range >= 256)
    {
        self->StepSize = 8;
    }
    else if (range >= 128)
    {
        self->StepSize = 4;
    }
    else if (range >= 64)
    {
        self->StepSize = 2;
    }

    step = self->StepSize;
    self->SAD_dpcm = 0;
    self->Diffmax_dpcm = 0;
    for (i = 0; i < FBC_PIXELS; i++)
    {
        code = min_int((self->Diffmin[i] + (step >> 1)) / step, 63);
        add_error(&self->SAD_dpcm, &self->Diffmax_dpcm, pixel[i] - (code * step + self->Pmin));
    }
}

void CalculateTruncateSAD(Compression1x8 *self, int *pixel)
{
    int i;

    self->SAD_truncate_6B = 0;
    self->Diffmax_truncate_6B = 0;
    for (i = 0; i < FBC_PIXELS; i++)
    {
        add_error(&self->SAD_truncate_6B, &self->Diffmax_truncate_6B, truncate_error(pixel[i], 5));
    }
}

void CalculateEdge2SAD(Compression1x8 *self, int *pixel)
{
    CalculateEdgeSAD(self, pixel, 0);
}

void CalculateEdge3SAD(Compression1x8 *self, int *pixel)
{
    CalculateEdgeSAD(self, pixel, 1);
}

void CalculateEdge4SAD(Compression1x8 *self, int *pixel)
{
    CalculateEdgeSAD(self, pixel, 2);
}

void CalculateEdge5SAD(Compression1x8 *self, int *pixel)
{
    CalculateEdgeSAD(self, pixel, 3);
}

void CalculateEdge6SAD(Compression1x8 *self, int *pixel)
{
    CalculateEdgeSAD(self, pixel, 4);
}

void CalculateEdge7SAD(Compression1x8 *self, int *pixel)
{
    CalculateEdgeSAD(self, pixel, 5);
}

void Encode_modeselect(Compression1x8 *self)
{
    int ratio = self->_reg.compress_edgemin_ratio;
    int edgemin = self->Diffmax_edge[0];
    int diffmin;
    int left;
    int right;
    int i;

    for (i = 1; i < FBC_EDGES; i++)
    {
        edgemin = min_int(edgemin, self->Diffmax_edge[i]);
    }

    diffmin = min_int(self->Diffmax_dpcm, self->Diffmax_minmax);
    diffmin = min_int(diffmin, self->Diffmax_hadama_6B);
    diffmin = min_int(diffmin, self->Diffmax_truncate_6B);

    if (1 == self->_reg.compress_edgefisrt_enable)
    {
        if (diffmin <= self->_reg.compress_edgefisrt_finalth)
        {
            if (diffmin == self->Diffmax_dpcm)
            {
                self->mode = E_FBC_MODE_DPCM;
                return;
            }
            if (diffmin == self->Diffmax_minmax)
            {
                self->mode = E_FBC_MODE_MINMAX;
                return;
            }
            if (diffmin == self->Diffmax_hadama_6B)
            {
                self->mode = E_FBC_MODE_HADAMA;
                return;
            }
        }

        if (edgemin <= self->_reg.compress_edgemin_th)
        {
            for (i = FBC_EDGES - 1; i >= 0; i--)
            {
                left = self->Pminmax_edge_l[i];
                right = self->Pminmax_edge_r[i];
                if ((edgemin == self->Diffmax_edge[i]) && ((right > left * ratio) || (left > right * ratio)))
                {
                    self->mode = E_FBC_MODE_EDGE2 + i;
                    return;
                }
            }
        }

        if (diffmin == self->Diffmax_dpcm)
        {
            self->mode = E_FBC_MODE_DPCM;
        }
        else if (diffmin == self->Diffmax_minmax)
        {
            self->mode = E_FBC_MODE_MINMAX;
        }
        else if (diffmin == self->Diffmax_hadama_6B)
        {
            self->mode = E_FBC_MODE_HADAMA;
        }
        else
        {
            self->mode = E_FBC_MODE_TRUNCATE;
        }
        return;
    }

    if (0 == self->_reg.compress_edgefisrt_enable)
    {
        diffmin = min_int(diffmin, edgemin);
    }

    if (diffmin == self->Diffmax_dpcm)
    {
        self->mode = E_FBC_MODE_DPCM;
        return;
    }
    if (diffmin == self->Diffmax_minmax)
    {
        self->mode = E_FBC_MODE_MINMAX;
        return;
    }
    for (i = FBC_EDGES - 1; i >= 0; i--)
    {
        if (diffmin == self->Diffmax_edge[i])
        {
            self->mode = E_FBC_MODE_EDGE2 + i;
            return;
        }
    }
    self->mode = E_FBC_MODE_TRUNCATE;
}

void encodeHadama(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    int i;

    for (i = 0; i < FBC_PIXELS - 1; i++)
    {
        put_bits(bits, i * 7, 7, self->phadama6B[FBC_PIXELS - 1 - i]);
    }
    put_bits(bits, 49, 12, self->phadama6B[0]);
    put_bits(bits, 61, 2, self->LS);
    bits[63] = 0;
}

void encodeMinMax(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    int i;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        put_bits(bits, i * 2, 2, self->DiffminmaxFlag[FBC_PIXELS - 1 - i]);
    }
    put_bits(bits, 16, 12, self->Pmax);
    put_bits(bits, 28, 12, self->Pmin);
    put_bits(bits, 40, 16, 0);
    put_bits(bits, 56, 8, 0xBF);
}

void encodeDPCM(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    int step = self->StepSize;
    int i;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        put_bits(bits, i * 6, 6, min_int((self->Diffmin[FBC_PIXELS - 1 - i] + (step >> 1)) / step, 63));
    }
    put_bits(bits, 48, 12, self->Pmin);
    put_step(bits, 60, step);
    put_bits(bits, 62, 2, 3);
}

void encodeTruncate(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    int val;
    int i;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        val = pixel[FBC_PIXELS - 1 - i];
        if (self->_reg.comp_enc_trun_rnd)
        {
            val = clip_pixel(val + 16);
        }
        put_bits(bits, i ? i * 7 + 2 : 0, 7, val >> 5);
    }
    put_bits(bits, 7, 2, 0);
    put_bits(bits, 58, 6, 0x24);
}

void encodeEdge2(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    encodeEdge(self, pixel, bits, 0);
}

void encodeEdge3(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    encodeEdge(self, pixel, bits, 1);
}

void encodeEdge4(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    encodeEdge(self, pixel, bits, 2);
}

void encodeEdge5(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    encodeEdge(self, pixel, bits, 3);
}

void encodeEdge6(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    encodeEdge(self, pixel, bits, 4);
}

void encodeEdge7(Compression1x8 *self, int *pixel, unsigned char *bits)
{
    encodeEdge(self, pixel, bits, 5);
}

void decodeHadama(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    int coef[FBC_PIXELS];
    int scale = 1 << (8 - get_bits(bits, 61, 2));
    int val;
    int i;
    int j;

    coef[0] = get_bits(bits, 49, 12) << 3;
    for (i = 0; i < FBC_PIXELS - 1; i++)
    {
        val = get_bits(bits, i * 7, 6);
        if (bits[i * 7 + 6])
        {
            val -= 64;
        }
        coef[FBC_PIXELS - 1 - i] = val * scale;
    }

    for (i = 0; i < FBC_PIXELS; i++)
    {
        val = 0;
        for (j = 0; j < FBC_PIXELS; j++)
        {
            val += L2HA[i][j] * coef[j];
        }
        pixel[i] = clip_pixel(val >> 3);
    }
}

void decodeMinMax(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    int max = get_bits(bits, 16, 12);
    int min = get_bits(bits, 28, 12);
    int flag;
    int i;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        flag = get_bits(bits, i * 2, 2);
        if (0 == flag)
        {
            pixel[FBC_PIXELS - 1 - i] = (min + max) >> 1;
        }
        else
        {
            pixel[FBC_PIXELS - 1 - i] = (1 == flag) ? min : max;
        }
    }
}

void decodeDPCM(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    int min = get_bits(bits, 48, 12);
    int step = 1 << get_bits(bits, 60, 2);
    int i;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        pixel[FBC_PIXELS - 1 - i] = min_int(get_bits(bits, i * 6, 6) * step + min, PIXEL_MAX);
    }
}

void decodeTruncate(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    int i;

    for (i = 0; i < FBC_PIXELS; i++)
    {
        pixel[FBC_PIXELS - 1 - i] = truncate_round(self, get_bits(bits, i ? i * 7 + 2 : 0, 7), 5);
    }
}

void decodeEdge2(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    decodeEdge(self, bits, pixel, 0);
}

void decodeEdge3(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    decodeEdge(self, bits, pixel, 1);
}

void decodeEdge4(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    decodeEdge(self, bits, pixel, 2);
}

void decodeEdge5(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    decodeEdge(self, bits, pixel, 3);
}

void decodeEdge6(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    decodeEdge(self, bits, pixel, 4);
}

void decodeEdge7(Compression1x8 *self, unsigned char *bits, int *pixel)
{
    decodeEdge(self, bits, pixel, 5);
}
