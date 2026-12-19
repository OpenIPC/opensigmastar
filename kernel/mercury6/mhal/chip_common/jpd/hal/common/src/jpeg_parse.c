#include <linux/vmalloc.h>
#include "../inc/MsCommon.h"
#include "cam_os_wrapper.h"
#include "../inc/njpeg_def.h"
#include "../inc/MapiJPD.h"
#include "../../../drv/inc/mdrv_jpd_st.h"
#include "../inc/apiJPD.h"
#include "../inc/jpeg_memory.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define JPEG_MAXHUFFTABLES  8
#define JPEG_MAXQUANTTABLES 4
#define JPEG_MAXCOMPONENTS  4
#define JPEG_MAXCOMPSINSCAN 4
#define JPEG_MAXBLOCKSPERROW 6144
#define JPEG_MAXBLOCKS      50

#define JPEG_DEFAULT_EXIF_SIZE (64 * 1024 + 128)

#define JPEG_GRAYSCALE 0
#define JPEG_YH1V1     1
#define JPEG_YH2V1     2
#define JPEG_YH1V2     3
#define JPEG_YH2V2     4
#define JPEG_YH4V1     5

#define E_JPEG_SOF0  0xC0
#define E_JPEG_SOF1  0xC1
#define E_JPEG_SOF2  0xC2
#define E_JPEG_SOF3  0xC3
#define E_JPEG_SOF5  0xC5
#define E_JPEG_SOF6  0xC6
#define E_JPEG_SOF7  0xC7
#define E_JPEG_JPG   0xC8
#define E_JPEG_SOF9  0xC9
#define E_JPEG_SOF10 0xCA
#define E_JPEG_SOF11 0xCB
#define E_JPEG_SOF13 0xCD
#define E_JPEG_SOF14 0xCE
#define E_JPEG_SOF15 0xCF
#define E_JPEG_DHT   0xC4
#define E_JPEG_DAC   0xCC
#define E_JPEG_RST0  0xD0
#define E_JPEG_RST1  0xD1
#define E_JPEG_RST2  0xD2
#define E_JPEG_RST3  0xD3
#define E_JPEG_RST4  0xD4
#define E_JPEG_RST5  0xD5
#define E_JPEG_RST6  0xD6
#define E_JPEG_RST7  0xD7
#define E_JPEG_SOI   0xD8
#define E_JPEG_EOI   0xD9
#define E_JPEG_SOS   0xDA
#define E_JPEG_DQT   0xDB
#define E_JPEG_DNL   0xDC
#define E_JPEG_DRI   0xDD
#define E_JPEG_DHP   0xDE
#define E_JPEG_EXP   0xDF
#define E_JPEG_APP0  0xE0
#define E_JPEG_APP1  0xE1
#define E_JPEG_APP2  0xE2
#define E_JPEG_APP3  0xE3
#define E_JPEG_APP4  0xE4
#define E_JPEG_APP5  0xE5
#define E_JPEG_APP6  0xE6
#define E_JPEG_APP7  0xE7
#define E_JPEG_APP8  0xE8
#define E_JPEG_APP9  0xE9
#define E_JPEG_APP10 0xEA
#define E_JPEG_APP11 0xEB
#define E_JPEG_APP12 0xEC
#define E_JPEG_APP13 0xED
#define E_JPEG_APP14 0xEE
#define E_JPEG_APP15 0xEF
#define E_JPEG_JPG0  0xF0
#define E_JPEG_JPG1  0xF1
#define E_JPEG_JPG2  0xF2
#define E_JPEG_JPG3  0xF3
#define E_JPEG_JPG4  0xF4
#define E_JPEG_JPG5  0xF5
#define E_JPEG_JPG6  0xF6
#define E_JPEG_JPG7  0xF7
#define E_JPEG_JPG8  0xF8
#define E_JPEG_JPG9  0xF9
#define E_JPEG_JPG10 0xFA
#define E_JPEG_JPG11 0xFB
#define E_JPEG_JPG12 0xFC
#define E_JPEG_JPG13 0xFD
#define E_JPEG_COM   0xFE
#define E_JPEG_TEM   0x01

#define JPD_CHECK_POINTER(ptr, line, ret)                                                    \
    do                                                                                       \
    {                                                                                        \
        if (NULL == (ptr))                                                                   \
        {                                                                                    \
            CamOsPrintf("Fun:%s,Line:%d: Check pointer is NULL !\n", __FUNCTION__, line);  \
            return ret;                                                                      \
        }                                                                                    \
    } while (0)

#define HUFF_EXTEND_P(x, s) ((x) < extend_test[s] ? (x) + extend_offset[s] : (x))

typedef MS_BOOL (*Pdecode_block_func)(JPD_Ctx_t *, MS_U8, MS_U16, MS_U16);

static void JPEG_TraceErr(JPD_Ctx_t *pCtx, JPEG_ErrCode status);
static inline MS_U32 JPEG_rol(MS_U32 i, MS_U8 j);
static inline MS_U8 JPEG_get_char(JPD_Ctx_t *pCtx);
static void JPEG_skip_bytes(MS_U32 count, JPD_Ctx_t *pCtx);
static inline MS_U32 JPEG_next_marker(JPD_Ctx_t *pCtx);
static inline MS_S32 JPEG_locate_soi_marker(JPD_Ctx_t *pCtx);
static inline MS_BOOL JPEG_locate_eoi_marker(JPD_Ctx_t *pCtx, MS_U32 loacl);
static inline MS_BOOL JPEG_read_app0_marker(JPD_Ctx_t *pCtx);
static MS_BOOL JPEG_skip_variable_marker(JPD_Ctx_t *pCtx);
static inline MS_BOOL JPEG_read_app1_marker(JPD_Ctx_t *pCtx);
static MS_BOOL JPEG_read_default_dht(JPD_Ctx_t *pCtx);
static MS_BOOL JPEG_read_dht_marker(JPD_Ctx_t *pCtx);
static inline MS_BOOL JPEG_read_dqt_marker(JPD_Ctx_t *pCtx);
static inline MS_BOOL JPEG_read_dri_marker(JPD_Ctx_t *pCtx);
static MS_S32 JPEG_process_markers(JPD_Ctx_t *pCtx);
static inline MS_BOOL JPEG_read_sos_marker(JPD_Ctx_t *pCtx);
static void JPEG_calc_mcu_block_order(JPD_Ctx_t *pCtx);
static inline MS_U8 JPEG_get_charP(JPD_Ctx_t *pCtx, MS_BOOL *Ppadding_flag);
static inline void JPEG_stuff_char(JPD_Ctx_t *pCtx, MS_U8 q);
static MS_U8 JPEG_get_octet(JPD_Ctx_t *pCtx);
static MS_U32 JPEG_get_bits_2(JPD_Ctx_t *pCtx, MS_U8 numbits);
static inline MS_BOOL JPEG_make_huff_table(JPD_Ctx_t *pCtx, MS_U8 indextmp);
MS_BOOL JPEG_check_quant_tables(JPD_Ctx_t *pCtx);
inline MS_BOOL JPEG_check_huff_tables(JPD_Ctx_t *pCtx);
MS_BOOL JPEG_read_sof_marker(JPD_Ctx_t *pCtx);
int JPEG_calc_block(JPD_Ctx_t *pCtx);
static int JPEG_Check_table(JPD_Ctx_t *pCtx);
static inline void JPEG_GetAlignedResolution(JPD_Ctx_t *pCtx, MS_U16 *width, MS_U16 *height);
int JPEG_Get_ScaleInfo(JPD_Ctx_t *pCtx);
MS_S32 JPEG_DealHdrInfo(JPD_Ctx_t *pCtx);
MS_S32 JPEG_Init_ParseAddr(JPD_Ctx_t *pCtx);
MS_BOOL JPEG_locate_sof_marker(JPD_Ctx_t *pCtx);
inline MS_BOOL JPEG_locate_sos_marker(JPD_Ctx_t *pCtx);
inline MS_U32 JPEG_GetECS(JPD_Ctx_t *pCtx);
void JPEG_free_all_blocks(JPD_Ctx_t *pCtx);
MS_S32 JPEG_Thumbnail_Init(JPD_Ctx_t *pCtx);
static MS_S16 *JPEG_coeff_buf_getp(JPD_Ctx_t *pCtx, PJPEG_CoeffBuf cb, MS_U16 block_x, MS_U16 block_y);
static void *JPEG_alloc(JPD_Ctx_t *pCtx, MS_U32 n);
static PJPEG_CoeffBuf JPEG_coeff_buf_open(JPD_Ctx_t *pCtx, MS_U16 block_num_x, MS_U16 block_num_y, MS_U8 block_len_x, MS_U8 block_len_y);
static MS_S32 JPEG_huff_decode(JPD_Ctx_t *pCtx, JPEG_HuffTbl *Ph);
static inline MS_BOOL JPEG_process_restart(JPD_Ctx_t *pCtx);
static inline MS_BOOL JPEG_decode_block_dc_refine(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y);
static inline MS_BOOL JPEG_decode_block_dc_first(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y);
static MS_BOOL JPEG_decode_block_ac_refine(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y);
static inline MS_BOOL JPEG_decode_block_ac_first(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y);
static inline MS_BOOL JPEG_decode_scan(JPD_Ctx_t *pCtx, Pdecode_block_func decode_block_func);
MS_BOOL JPEG_init_progressive(JPD_Ctx_t *pCtx);

static const MS_U8 default_dht[418] = {
    0x01, 0xA2, 0x00, 0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x10,
    0x00, 0x02, 0x01, 0x03, 0x03, 0x02, 0x04, 0x03, 0x05, 0x05, 0x04, 0x04, 0x00, 0x00, 0x01, 0x7D,
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
    0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0,
    0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28,
    0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
    0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
    0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
    0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
    0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5,
    0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
    0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
    0xF9, 0xFA, 0x01, 0x00, 0x03, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x11,
    0x00, 0x02, 0x01, 0x02, 0x04, 0x04, 0x03, 0x04, 0x07, 0x05, 0x04, 0x04, 0x00, 0x01, 0x02, 0x77,
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
    0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0,
    0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26,
    0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
    0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
    0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
    0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5,
    0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
    0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
    0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
    0xF9, 0xFA
};

static const MS_S32 extend_offset[16] = {
    0, ((-1) << 1) + 1, ((-1) << 2) + 1, ((-1) << 3) + 1, ((-1) << 4) + 1, ((-1) << 5) + 1, ((-1) << 6) + 1, ((-1) << 7) + 1,
    ((-1) << 8) + 1, ((-1) << 9) + 1, ((-1) << 10) + 1, ((-1) << 11) + 1, ((-1) << 12) + 1, ((-1) << 13) + 1,
    ((-1) << 14) + 1, ((-1) << 15) + 1
};

static const MS_S32 extend_test[16] = {
    0, 0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080, 0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x4000
};

static const MS_S32 extend_mask[18] = {
    0, (1 << 0), (1 << 1), (1 << 2), (1 << 3), (1 << 4), (1 << 5), (1 << 6), (1 << 7), (1 << 8),
    (1 << 9), (1 << 10), (1 << 11), (1 << 12), (1 << 13), (1 << 14), (1 << 15), (1 << 16)
};

static void JPEG_TraceErr(JPD_Ctx_t *pCtx, JPEG_ErrCode status)
{
    pCtx->Error_code = status;
    JPEG_free_all_blocks(pCtx);
    CamOsPrintf("%s:ERROR= %d\n", __FUNCTION__, pCtx->Error_code);
}

static inline MS_U32 JPEG_rol(MS_U32 i, MS_U8 j)
{
    return ((i << j) | (i >> (32 - j)));
}

static inline MS_U8 JPEG_get_char(JPD_Ctx_t *pCtx)
{
    MS_U8 c;

    if (!pCtx->u32In_buf_left_bytes)
    {
        MS_U8 t = pCtx->u8Tem_flag;

        pCtx->u8Tem_flag ^= 1;
        if (t)
        {
            return 0xD9;
        }
        else
        {
            return 0xFF;
        }
    }

    if (pCtx->u32In_buf_left_bytes > pCtx->u32In_buf2_bytes)
    {
        c = *pCtx->pu8In_buf_offset1++;
    }
    else
    {
        c = *pCtx->pu8In_buf_offset2++;
    }
    pCtx->u32In_buf_left_bytes--;

    return c;
}

static void JPEG_skip_bytes(MS_U32 count, JPD_Ctx_t *pCtx)
{
    while ((count) && (pCtx->u32In_buf_left_bytes))
    {
        if (count < pCtx->u32In_buf_left_bytes)
        {
            MS_U32 u32Buf1Left = 0;

            if (pCtx->u32In_buf_left_bytes > pCtx->u32In_buf2_bytes)
            {
                u32Buf1Left = pCtx->u32In_buf_left_bytes - pCtx->u32In_buf2_bytes;
            }

            if (count > u32Buf1Left)
            {
                pCtx->pu8In_buf_offset1 += u32Buf1Left;
                pCtx->pu8In_buf_offset2 += count - u32Buf1Left;
            }
            else
            {
                pCtx->pu8In_buf_offset1 += count;
            }
            pCtx->u32In_buf_left_bytes -= count;
            break;
        }

        count -= pCtx->u32In_buf_left_bytes;
        pCtx->u32In_buf_left_bytes = 0;
    }
}

static inline MS_U32 JPEG_next_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 c;

    do
    {
        do
        {
            c = JPEG_get_char(pCtx);
        } while (c != 0xFF);

        do
        {
            c = JPEG_get_char(pCtx);
        } while (c == 0xFF);
    } while (c == 0);

    return c;
}

static inline MS_S32 JPEG_locate_soi_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 lastchar, thischar;
    MS_U32 bytesleft;

    lastchar = JPEG_get_char(pCtx);
    thischar = JPEG_get_char(pCtx);

    if ((lastchar == 0xFF) && (thischar == E_JPEG_SOI))
    {
        return TRUE;
    }

    bytesleft = 4096;
    for (;;)
    {
        if (--bytesleft == 0)
        {
            JPEG_TraceErr(pCtx, E_JPEG_NO_ERROR);
            return FALSE;
        }

        lastchar = thischar;
        thischar = JPEG_get_char(pCtx);

        if ((lastchar == 0xFF) && (thischar == E_JPEG_SOI))
        {
            break;
        }
    }

    return TRUE;
}

static inline MS_BOOL JPEG_locate_eoi_marker(JPD_Ctx_t *pCtx, MS_U32 loacl)
{
    if (pCtx->pDev->EOI == 1)
    {
        MS_U8 c0 = pCtx->pu8In_buf_offset1[loacl - 4];
        MS_U8 c1 = pCtx->pu8In_buf_offset1[loacl - 3];

        if ((c0 != 0xFF) || (c1 != E_JPEG_EOI))
        {
            CamOsPrintf("%s: <%X %X> JPD not end with FF %X\n", __FUNCTION__, c0, c1, E_JPEG_EOI);
            JPEG_TraceErr(pCtx, E_JPEG_NOT_JPEG);
            return FALSE;
        }
    }

    return TRUE;
}

static inline MS_BOOL JPEG_read_app0_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 left;
    MS_U8 u8Xthumbnail, u8Ythumbnail;

    left = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    left -= 2;

    if (left < 8)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_APP0_MARKER);
        return FALSE;
    }

    JPEG_skip_bytes(5, pCtx);
    left -= 5;

    JPEG_skip_bytes(2, pCtx);
    left -= 2;

    pCtx->App0_Unit_Data.u8Unit = JPEG_get_char(pCtx);
    pCtx->App0_Unit_Data.u16Xdensity = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));
    pCtx->App0_Unit_Data.u16Ydensity = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));
    left -= 5;

    u8Xthumbnail = JPEG_get_char(pCtx);
    u8Ythumbnail = JPEG_get_char(pCtx);
    left -= 2;

    JPEG_skip_bytes(3 * u8Xthumbnail * u8Ythumbnail, pCtx);
    left -= 3 * u8Xthumbnail * u8Ythumbnail;

    if (left > 0)
    {
        JPEG_skip_bytes(left, pCtx);
    }

    return TRUE;
}

static MS_BOOL JPEG_skip_variable_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 left;

    left = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    if (left < 2)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_VARIABLE_MARKER);
        return FALSE;
    }

    left -= 2;

    JPEG_skip_bytes(left, pCtx);
    return TRUE;
}

static inline MS_BOOL JPEG_read_app1_marker(JPD_Ctx_t *pCtx)
{
    MS_U16 length;
    MS_U8 *exif_buffer = (MS_U8 *)pCtx->stInternalBuf.pInternalBufVA;
    MS_U16 i = 0;

    JPD_CHECK_POINTER(exif_buffer, 470, TRUE);

    length = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    if (length < 2)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_APP1_MARKER);
        return FALSE;
    }

    length -= 2;

    while (i < length)
    {
        exif_buffer[i] = JPEG_get_char(pCtx);
        i++;
    }

    return TRUE;
}

static MS_BOOL JPEG_read_default_dht(JPD_Ctx_t *pCtx)
{
    MS_U16 i, index, count;
    MS_U32 left;
    MS_U8 u8Huff_num[17];
    MS_U8 u8Huff_val[256];
    MS_U8 u8Valid[17];
    MS_U32 u32DefaultDHTIndex = 0;

    left = (MS_U16)((default_dht[u32DefaultDHTIndex] << 8) + default_dht[u32DefaultDHTIndex + 1]);
    u32DefaultDHTIndex += 2;

    if (left < 2)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_MARKER);
        return FALSE;
    }

    left -= 2;

    while (left)
    {
        memset(u8Huff_num, 0, 17);
        memset(u8Valid, 0, 17);
        memset(u8Huff_val, 0, 256);

        index = default_dht[u32DefaultDHTIndex];
        u32DefaultDHTIndex++;

        u8Huff_num[0] = 0;

        count = 0;

        for (i = 1; i <= 16; i++)
        {
            u8Huff_num[i] = default_dht[u32DefaultDHTIndex];
            u32DefaultDHTIndex++;
            count += u8Huff_num[i];
        }

        if (count > 255)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_COUNTS);
            return FALSE;
        }

        for (i = 0; i < count; i++)
        {
            u8Huff_val[i] = default_dht[u32DefaultDHTIndex];
            u32DefaultDHTIndex++;
        }

        i = 1 + 16 + count;

        if (left < (MS_U32)i)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_MARKER);
            return FALSE;
        }

        left -= i;

        index = (index & 0x0F) + ((index & 0x10) >> 4) * (JPEG_MAXHUFFTABLES >> 1);

        if (index >= JPEG_MAXHUFFTABLES)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_INDEX);
            return FALSE;
        }

        pCtx->stHeadInfo.stHuff_info[index].u8SymbolCnt = count;

        if (!pCtx->stHeadInfo.stHuff_info[index].bValid)
        {
            pCtx->stHeadInfo.stHuff_info[index].bValid = TRUE;
        }

        memcpy(pCtx->stHeadInfo.stHuff_info[index].u8Huff_num, u8Huff_num, 17);
        memcpy(pCtx->stHeadInfo.stHuff_info[index].u8Huff_val, u8Huff_val, 256);

        for (i = 16; i >= 1; i--)
        {
            if (u8Huff_num[i])
            {
                u8Valid[i] = 1;
                count -= u8Huff_num[i];
            }
            else
            {
                u8Valid[i] = 0;
            }
            u8Huff_num[i] = count;
        }

        memcpy(pCtx->stHeadInfo.stHuff_info[index].u8Symbol, u8Huff_num, 17);
        memcpy(pCtx->stHeadInfo.stHuff_info[index].u8Valid, u8Valid, 17);
    }

    return TRUE;
}

static MS_BOOL JPEG_read_dht_marker(JPD_Ctx_t *pCtx)
{
    MS_U16 i, indextmp, count;
    MS_U32 left;
    MS_U8 u8Huff_num[17];
    MS_U8 u8Huff_val[256];
    MS_U8 u8Valid[17];

    left = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    if (left < 2)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_MARKER);
        return FALSE;
    }

    left -= 2;

    while (left)
    {
        memset(u8Huff_num, 0, 17);
        memset(u8Valid, 0, 17);
        memset(u8Huff_val, 0, 256);

        indextmp = JPEG_get_char(pCtx);

        u8Huff_num[0] = 0;

        count = 0;

        for (i = 1; i <= 16; i++)
        {
            u8Huff_num[i] = JPEG_get_char(pCtx);
            count += u8Huff_num[i];
        }

        if (count > 255)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_COUNTS);
            return FALSE;
        }

        for (i = 0; i < count; i++)
        {
            u8Huff_val[i] = JPEG_get_char(pCtx);
        }

        i = 1 + 16 + count;

        if (left < (MS_U32)i)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_MARKER);
            return FALSE;
        }

        left -= i;

        indextmp = (indextmp & 0x0F) + ((indextmp & 0x10) >> 4) * (JPEG_MAXHUFFTABLES >> 1);

        if (indextmp >= JPEG_MAXHUFFTABLES)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DHT_INDEX);
            return FALSE;
        }

        pCtx->stHeadInfo.stHuff_info[indextmp].u8SymbolCnt = count;

        if (!pCtx->stHeadInfo.stHuff_info[indextmp].bValid)
        {
            pCtx->stHeadInfo.stHuff_info[indextmp].bValid = TRUE;
        }

        memcpy(pCtx->stHeadInfo.stHuff_info[indextmp].u8Huff_num, u8Huff_num, 17);
        memcpy(pCtx->stHeadInfo.stHuff_info[indextmp].u8Huff_val, u8Huff_val, 256);

        for (i = 16; i >= 1; i--)
        {
            if (u8Huff_num[i])
            {
                u8Valid[i] = 1;
                count -= u8Huff_num[i];
            }
            else
            {
                u8Valid[i] = 0;
            }
            u8Huff_num[i] = count;
        }

        memcpy(pCtx->stHeadInfo.stHuff_info[indextmp].u8Symbol, u8Huff_num, 17);
        memcpy(pCtx->stHeadInfo.stHuff_info[indextmp].u8Valid, u8Valid, 17);
    }

    return TRUE;
}

static inline MS_BOOL JPEG_read_dqt_marker(JPD_Ctx_t *pCtx)
{
    MS_U16 n, i, prec;
    MS_U32 left;
    MS_U16 temp;

    left = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    if (left < 2)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_DQT_MARKER);
        return FALSE;
    }

    left -= 2;

    while (left)
    {
        n = JPEG_get_char(pCtx);
        prec = n >> 4;
        n &= 0x0F;

        if (n >= JPEG_MAXQUANTTABLES)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DQT_TABLE);
            return FALSE;
        }

        if (!pCtx->stHeadInfo.stQuantTables[n].bValid)
        {
            pCtx->stHeadInfo.stQuantTables[n].bValid = TRUE;
        }

        for (i = 0; i < 64; i++)
        {
            temp = JPEG_get_char(pCtx);

            if (prec)
            {
                temp = (temp << 8) + JPEG_get_char(pCtx);
            }

            pCtx->stHeadInfo.stQuantTables[n].s16Value[i] = temp;
        }

        i = 64 + 1;

        if (prec)
        {
            i += 64;
        }

        if (left < (MS_U32)i)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_DQT_LENGTH);
            return FALSE;
        }

        left -= i;
    }

    return TRUE;
}

static inline MS_BOOL JPEG_read_dri_marker(JPD_Ctx_t *pCtx)
{
    if ((MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx)) != 4)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_DRI_LENGTH);
        return FALSE;
    }

    pCtx->stHeadInfo.u16Restart_interval = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));
    return TRUE;
}

static MS_S32 JPEG_process_markers(JPD_Ctx_t *pCtx)
{
    MS_U32 c;

    for (;;)
    {
        c = JPEG_next_marker(pCtx);

        switch (c)
        {
            case E_JPEG_SOF0:
            case E_JPEG_SOF1:
            case E_JPEG_SOF2:
            case E_JPEG_SOF3:
            case E_JPEG_SOF5:
            case E_JPEG_SOF6:
            case E_JPEG_SOF7:
            case E_JPEG_SOF9:
            case E_JPEG_SOF10:
            case E_JPEG_SOF11:
            case E_JPEG_SOF13:
            case E_JPEG_SOF14:
            case E_JPEG_SOF15:
            case E_JPEG_SOI:
            case E_JPEG_EOI:
            case E_JPEG_SOS:
                return c;
            case E_JPEG_DHT:
                if (!JPEG_read_dht_marker(pCtx))
                {
                    return FALSE;
                }
                pCtx->stDealInfo.HeadCheck.DHT = TRUE;
                break;
            case E_JPEG_DAC:
                JPEG_TraceErr(pCtx, E_JPEG_NO_ARITHMETIC_SUPPORT);
                return FALSE;
            case E_JPEG_DQT:
                if (!JPEG_read_dqt_marker(pCtx))
                {
                    return FALSE;
                }
                pCtx->stDealInfo.HeadCheck.DQT = TRUE;
                break;
            case E_JPEG_DRI:
                if (!JPEG_read_dri_marker(pCtx))
                {
                    return FALSE;
                }
                break;
            case E_JPEG_JPG:
            case E_JPEG_RST0:
            case E_JPEG_RST1:
            case E_JPEG_RST2:
            case E_JPEG_RST3:
            case E_JPEG_RST4:
            case E_JPEG_RST5:
            case E_JPEG_RST6:
            case E_JPEG_RST7:
            case E_JPEG_TEM:
                JPEG_TraceErr(pCtx, E_JPEG_UNEXPECTED_MARKER);
                return FALSE;
            case E_JPEG_APP0:
                if (!pCtx->bMHEG5)
                {
                    if (!JPEG_skip_variable_marker(pCtx))
                    {
                        return FALSE;
                    }
                }
                else
                {
                    if (!JPEG_read_app0_marker(pCtx))
                    {
                        return FALSE;
                    }
                }
                break;
            case E_JPEG_APP1:
                if ((pCtx->bIsMjpeg == FALSE) && (pCtx->stThumbnailInfo.bThumbnailFound == FALSE))
                {
                    if (!JPEG_read_app1_marker(pCtx))
                    {
                        return FALSE;
                    }
                }
                else
                {
                    if (!JPEG_skip_variable_marker(pCtx))
                    {
                        return FALSE;
                    }
                }
                break;
            case E_JPEG_DNL:
            case E_JPEG_DHP:
            case E_JPEG_EXP:
            case E_JPEG_APP2:
            case E_JPEG_APP3:
            case E_JPEG_APP4:
            case E_JPEG_APP5:
            case E_JPEG_APP6:
            case E_JPEG_APP7:
            case E_JPEG_APP8:
            case E_JPEG_APP9:
            case E_JPEG_APP10:
            case E_JPEG_APP11:
            case E_JPEG_APP12:
            case E_JPEG_APP13:
            case E_JPEG_APP14:
            case E_JPEG_APP15:
            case E_JPEG_JPG0:
            case E_JPEG_JPG1:
            case E_JPEG_JPG2:
            case E_JPEG_JPG3:
            case E_JPEG_JPG4:
            case E_JPEG_JPG5:
            case E_JPEG_JPG6:
            case E_JPEG_JPG7:
            case E_JPEG_JPG8:
            case E_JPEG_JPG9:
            case E_JPEG_JPG10:
            case E_JPEG_JPG11:
            case E_JPEG_JPG12:
            case E_JPEG_JPG13:
            case E_JPEG_COM:
                if (!JPEG_skip_variable_marker(pCtx))
                {
                    return FALSE;
                }
                break;
            default:
                break;
        }
    }
}

static inline MS_BOOL JPEG_read_sos_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 left;
    MS_U16 i, ci, n, c, cc;
    MS_U8 c1;

    left = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    n = JPEG_get_char(pCtx);

    pCtx->stHeadInfo.u8Comps_in_scan = n;

    left -= 3;

    if ((left != (MS_U32)(n * 2 + 3)) || (n < 1) || (n > JPEG_MAXCOMPSINSCAN))
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_LENGTH);
        CamOsPrintf("%s error \n", __FUNCTION__);
        return FALSE;
    }

    for (i = 0; i < n; i++)
    {
        cc = JPEG_get_char(pCtx);
        c = JPEG_get_char(pCtx);
        left -= 2;

        for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
        {
            if (cc == pCtx->stHeadInfo.u8Comp_ident[ci])
            {
                break;
            }
        }

        if (ci >= pCtx->stHeadInfo.u8Comps_in_frame)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_COMP_ID);
            return FALSE;
        }

        pCtx->stHeadInfo.u8Comp_list[i] = ci;
        pCtx->stHeadInfo.u8Comp_dc_tab[ci] = (c >> 4) & 15;
        pCtx->stHeadInfo.u8Comp_ac_tab[ci] = (c & 15) + (JPEG_MAXHUFFTABLES >> 1);
    }

    if ((pCtx->stHeadInfo.bProgressive_flag == FALSE) && (pCtx->stHeadInfo.u8Comps_in_frame == 3)
        && ((pCtx->stHeadInfo.u8Comp_dc_tab[1] != pCtx->stHeadInfo.u8Comp_dc_tab[2])
            || (pCtx->stHeadInfo.u8Comp_ac_tab[1] != pCtx->stHeadInfo.u8Comp_ac_tab[2])))
    {
        pCtx->stDealInfo.bIs3HuffTbl = TRUE;
    }

    pCtx->stHeadInfo.u8Spectral_start = JPEG_get_char(pCtx);
    pCtx->stHeadInfo.u8Spectral_end = JPEG_get_char(pCtx);
    c1 = JPEG_get_char(pCtx);
    pCtx->stHeadInfo.u8Successive_high = c1 >> 4;
    pCtx->stHeadInfo.u8Successive_low = c1 & 15;

    if (!pCtx->stHeadInfo.bProgressive_flag)
    {
        pCtx->stHeadInfo.u8Spectral_start = 0;
        pCtx->stHeadInfo.u8Spectral_end = 63;
    }

    left -= 3;

    JPEG_skip_bytes(left, pCtx);

    return TRUE;
}

static void JPEG_calc_mcu_block_order(JPD_Ctx_t *pCtx)
{
    MS_U8 component_num, component_id;
    MS_U8 max_h_samp = 0, max_v_samp = 0;

    for (component_id = 0; component_id < pCtx->stHeadInfo.u8Comps_in_frame; component_id++)
    {
        if (pCtx->stHeadInfo.u8Comp_h_samp[component_id] > max_h_samp)
        {
            max_h_samp = pCtx->stHeadInfo.u8Comp_h_samp[component_id];
        }

        if (pCtx->stHeadInfo.u8Comp_v_samp[component_id] > max_v_samp)
        {
            max_v_samp = pCtx->stHeadInfo.u8Comp_v_samp[component_id];
        }
    }

    if ((max_h_samp == 0) || (max_v_samp == 0))
    {
        JPEG_TraceErr(pCtx, E_JPEG_NOT_ENOUGH_HEADER_INFO);
        return;
    }

    for (component_id = 0; component_id < pCtx->stHeadInfo.u8Comps_in_frame; component_id++)
    {
        pCtx->stDealInfo.u16Comp_h_blocks[component_id] =
            ((((pCtx->stHeadInfo.u16Image_x_size * pCtx->stHeadInfo.u8Comp_h_samp[component_id]) + (max_h_samp - 1))
              / max_h_samp)
             + 7)
            / 8;
        pCtx->stDealInfo.u16Comp_v_blocks[component_id] =
            ((((pCtx->stHeadInfo.u16Image_y_size * pCtx->stHeadInfo.u8Comp_v_samp[component_id]) + (max_v_samp - 1))
              / max_v_samp)
             + 7)
            / 8;
    }

    if (pCtx->stHeadInfo.u8Comps_in_scan == 1)
    {
        pCtx->stDealInfo.u16Mcus_per_row = pCtx->stDealInfo.u16Comp_h_blocks[pCtx->stHeadInfo.u8Comp_list[0]];
        pCtx->stDealInfo.u16Mcus_per_col = pCtx->stDealInfo.u16Comp_v_blocks[pCtx->stHeadInfo.u8Comp_list[0]];
    }
    else
    {
        pCtx->stDealInfo.u16Mcus_per_row = (((pCtx->stHeadInfo.u16Image_x_size + 7) / 8) + (max_h_samp - 1)) / max_h_samp;
        pCtx->stDealInfo.u16Mcus_per_col = (((pCtx->stHeadInfo.u16Image_y_size + 7) / 8) + (max_v_samp - 1)) / max_v_samp;
    }

    if (pCtx->stHeadInfo.u8Comps_in_scan == 1)
    {
        pCtx->stDealInfo.u8Mcu_org[0] = pCtx->stHeadInfo.u8Comp_list[0];

        pCtx->stDealInfo.u8Blocks_per_mcu = 1;
    }
    else
    {
        pCtx->stDealInfo.u8Blocks_per_mcu = 0;

        for (component_num = 0; component_num < pCtx->stHeadInfo.u8Comps_in_scan; component_num++)
        {
            MS_U8 num_blocks;

            component_id = pCtx->stHeadInfo.u8Comp_list[component_num];

            num_blocks = pCtx->stHeadInfo.u8Comp_h_samp[component_id] * pCtx->stHeadInfo.u8Comp_v_samp[component_id];

            while (num_blocks--)
            {
                pCtx->stDealInfo.u8Mcu_org[pCtx->stDealInfo.u8Blocks_per_mcu++] = component_id;
            }
        }
    }
}

static inline MS_U8 JPEG_get_charP(JPD_Ctx_t *pCtx, MS_BOOL *Ppadding_flag)
{
    MS_U8 c;

    if (!pCtx->u32In_buf_left_bytes)
    {
        *Ppadding_flag = TRUE;
        pCtx->u8Tem_flag ^= 1;
        return 0;
    }

    *Ppadding_flag = FALSE;

    c = *pCtx->pu8In_buf_offset1++;
    pCtx->u32In_buf_left_bytes--;

    return c;
}

static inline void JPEG_stuff_char(JPD_Ctx_t *pCtx, MS_U8 q)
{
    *(--pCtx->pu8In_buf_offset1) = q;
    pCtx->u32In_buf_left_bytes++;
}

static MS_U8 JPEG_get_octet(JPD_Ctx_t *pCtx)
{
    MS_BOOL padding_flag;
    MS_U8 c = JPEG_get_charP(pCtx, &padding_flag);

    if (c == 0xFF)
    {
        if (padding_flag)
        {
            return 0xFF;
        }

        c = JPEG_get_charP(pCtx, &padding_flag);
        if (padding_flag)
        {
            JPEG_stuff_char(pCtx, 0xFF);
            return 0xFF;
        }

        if (c == 0x00)
        {
            return 0xFF;
        }
        else
        {
            JPEG_stuff_char(pCtx, c);
            JPEG_stuff_char(pCtx, 0xFF);
            return 0xFF;
        }
    }

    return c;
}

static MS_U32 JPEG_get_bits_2(JPD_Ctx_t *pCtx, MS_U8 numbits)
{
    MS_U32 i, c1, c2;

    i = (pCtx->stHeadInfo.u32Bit_buf >> (16 - numbits)) & ((1 << numbits) - 1);

    if ((pCtx->stHeadInfo.s16Bits_left -= numbits) <= 0)
    {
        pCtx->stHeadInfo.u32Bit_buf = JPEG_rol(pCtx->stHeadInfo.u32Bit_buf, numbits += pCtx->stHeadInfo.s16Bits_left);

        c1 = JPEG_get_octet(pCtx);
        c2 = JPEG_get_octet(pCtx);

        pCtx->stHeadInfo.u32Bit_buf = (pCtx->stHeadInfo.u32Bit_buf & 0xFFFF) | (c1 << 24) | (c2 << 16);

        pCtx->stHeadInfo.u32Bit_buf = JPEG_rol(pCtx->stHeadInfo.u32Bit_buf, -pCtx->stHeadInfo.s16Bits_left);

        pCtx->stHeadInfo.s16Bits_left += 16;
    }
    else
    {
        pCtx->stHeadInfo.u32Bit_buf = JPEG_rol(pCtx->stHeadInfo.u32Bit_buf, numbits);
    }

    return i;
}

static inline MS_BOOL JPEG_make_huff_table(JPD_Ctx_t *pCtx, MS_U8 indextmp)
{
    MS_U16 p, i, l, si;
    MS_U8 *huffsize;
    MS_U16 *huffcode;
    MS_U16 _code;
    MS_U16 subtree;
    MS_U16 code_size;
    MS_U16 lastp;
    MS_S16 nextfreeentry;
    MS_S16 currententry;
    JPEG_HuffTbl *hs = &pCtx->stProgressiveInfo.Huff_tbls[indextmp];

    huffsize = (MS_U8 *)vmalloc(257);
    huffcode = (MS_U16 *)vmalloc(257 * sizeof(MS_U16));
    if ((huffsize == NULL) || (huffcode == NULL))
    {
        if (huffsize)
        {
            vfree(huffsize);
        }
        if (huffcode)
        {
            vfree(huffcode);
        }
        JPEG_TraceErr(pCtx, E_JPEG_ASSERTION_ERROR);
        CamOsPrintf("%s: malloc fail!!!\n", __FUNCTION__);
        return FALSE;
    }

    memset(huffsize, 0, 257);
    memset(huffcode, 0, 257 * sizeof(MS_U16));

    p = 0;

    for (l = 1; l <= 16; l++)
    {
        for (i = 1; i <= pCtx->stHeadInfo.stHuff_info[indextmp].u8Huff_num[l]; i++)
        {
            huffsize[p++] = l;

            if (p > 256)
            {
                JPEG_TraceErr(pCtx, E_JPEG_UNDEFINED_HUFF_TABLE);
                vfree(huffsize);
                vfree(huffcode);
                return FALSE;
            }
        }
    }

    huffsize[p] = 0;

    lastp = p;

    _code = 0;
    si = huffsize[0];
    p = 0;

    while (huffsize[p])
    {
        while (huffsize[p] == si)
        {
            huffcode[p++] = _code;
            _code++;

            if (p > 256)
            {
                JPEG_TraceErr(pCtx, E_JPEG_UNDEFINED_HUFF_TABLE);
                vfree(huffsize);
                vfree(huffcode);
                return FALSE;
            }
        }

        _code <<= 1;
        si++;
    }

    for (i = 1; i <= 16; i++)
    {
        pCtx->stHeadInfo.stHuff_info[indextmp].u16Code[i] = huffcode[pCtx->stHeadInfo.stHuff_info[indextmp].u8Symbol[i]];
    }

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        memset((void *)(hs->s16Look_up), 0, sizeof(hs->s16Look_up));
        memset((void *)(hs->s16Tree), 0, sizeof(hs->s16Tree));
        memset((void *)(hs->u8Code_size), 0, sizeof(hs->u8Code_size));

        nextfreeentry = -1;

        p = 0;

        while (p < lastp)
        {
            i = pCtx->stHeadInfo.stHuff_info[indextmp].u8Huff_val[p];
            _code = huffcode[p];
            code_size = huffsize[p];

            hs->u8Code_size[i] = code_size;

            if (code_size <= 8)
            {
                _code <<= (8 - code_size);

                for (l = 1 << (8 - code_size); l > 0; l--)
                {
                    hs->s16Look_up[_code] = i;
                    _code++;
                }
            }
            else
            {
                subtree = (_code >> (code_size - 8)) & 0xFF;

                currententry = hs->s16Look_up[subtree];

                if (currententry == 0)
                {
                    hs->s16Look_up[subtree] = currententry = nextfreeentry;

                    nextfreeentry -= 2;
                }

                _code <<= (16 - (code_size - 8));

                for (l = code_size; l > 9; l--)
                {
                    if ((_code & 0x8000) == 0)
                    {
                        currententry--;
                    }

                    if (hs->s16Tree[-currententry - 1] == 0)
                    {
                        hs->s16Tree[-currententry - 1] = nextfreeentry;

                        currententry = nextfreeentry;

                        nextfreeentry -= 2;
                    }
                    else
                    {
                        currententry = hs->s16Tree[-currententry - 1];
                    }

                    _code <<= 1;
                }

                if ((_code & 0x8000) == 0)
                {
                    currententry--;
                }

                hs->s16Tree[-currententry - 1] = i;
            }

            p++;
        }
    }

    vfree(huffsize);
    vfree(huffcode);
    return TRUE;
}

MS_BOOL JPEG_check_quant_tables(JPD_Ctx_t *pCtx)
{
    MS_U8 i;

    for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_scan; i++)
    {
        if (!pCtx->stHeadInfo.stQuantTables[pCtx->stHeadInfo.u8Comp_quant[pCtx->stHeadInfo.u8Comp_list[i]]].bValid)
        {
            JPEG_TraceErr(pCtx, E_JPEG_UNDEFINED_QUANT_TABLE);
            return FALSE;
        }
    }

    return TRUE;
}

inline MS_BOOL JPEG_check_huff_tables(JPD_Ctx_t *pCtx)
{
    MS_U8 i;

    for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_scan; i++)
    {
        if ((pCtx->stHeadInfo.u8Spectral_start == 0)
            && (pCtx->stHeadInfo.stHuff_info[pCtx->stHeadInfo.u8Comp_dc_tab[pCtx->stHeadInfo.u8Comp_list[i]]].bValid == FALSE))
        {
            JPEG_TraceErr(pCtx, E_JPEG_UNDEFINED_HUFF_TABLE);
            return FALSE;
        }

        if ((pCtx->stHeadInfo.u8Spectral_end > 0)
            && (pCtx->stHeadInfo.stHuff_info[pCtx->stHeadInfo.u8Comp_ac_tab[pCtx->stHeadInfo.u8Comp_list[i]]].bValid == FALSE))
        {
            JPEG_TraceErr(pCtx, E_JPEG_UNDEFINED_HUFF_TABLE);
            return FALSE;
        }
    }

    for (i = 0; i < JPEG_MAXHUFFTABLES; i++)
    {
        if (pCtx->stHeadInfo.stHuff_info[i].bValid)
        {
            if (!JPEG_make_huff_table(pCtx, i))
            {
                return FALSE;
            }
        }
    }

    return TRUE;
}

MS_BOOL JPEG_read_sof_marker(JPD_Ctx_t *pCtx)
{
    MS_U8 i;
    MS_U32 left;
    MS_U16 JpegMaxWidth, JpegMaxHeight;
    MS_U8 c1;

    left = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    if (JPEG_get_char(pCtx) != 8)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_PRECISION);
        return FALSE;
    }

    pCtx->stHeadInfo.u16Image_y_size = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));
    pCtx->stHeadInfo.u16Image_x_size = (MS_U16)((JPEG_get_char(pCtx) << 8) + JPEG_get_char(pCtx));

    pCtx->stHeadInfo.u16OriImg_x_size = pCtx->stHeadInfo.u16Image_x_size;
    pCtx->stHeadInfo.u16OriImg_y_size = pCtx->stHeadInfo.u16Image_y_size;

    if ((pCtx->stHeadInfo.bProgressive_flag) && (pCtx->u8DecodeType == E_JPEG_TYPE_MAIN))
    {
        JpegMaxWidth = pCtx->stResInfo.jpeg_pro_max_width * 8;
        JpegMaxHeight = pCtx->stResInfo.jpeg_pro_max_height * 8;

        CamOsPrintf("buff_size: %x Inter:%x\n",
                    pCtx->stHeadInfo.u16Image_y_size * pCtx->stHeadInfo.u16Image_x_size * 6
                        + (pCtx->stHeadInfo.u16Image_y_size * pCtx->stHeadInfo.u16Image_x_size * 6) / 64
                        + JPEG_DEFAULT_EXIF_SIZE + 0x2000,
                    pCtx->stInternalBuf.u32InternalBufSize);

        if (pCtx->stInternalBuf.u32InternalBufSize
            < (MS_U32)(pCtx->stHeadInfo.u16Image_y_size * pCtx->stHeadInfo.u16Image_x_size * 6
                       + (pCtx->stHeadInfo.u16Image_y_size * pCtx->stHeadInfo.u16Image_x_size * 6) / 64
                       + JPEG_DEFAULT_EXIF_SIZE + 0x2000))
        {
            CamOsPrintf("Progressive image size too big... do not handle it\n");
            JPEG_TraceErr(pCtx, E_JPEG_NOTENOUGHMEM);
            return FALSE;
        }
    }
    else
    {
        JpegMaxWidth = ((pCtx->stResInfo.jpeg_max_width > 0x1FFF) ? 0x1FFF : pCtx->stResInfo.jpeg_max_width) * 8;
        JpegMaxHeight = ((pCtx->stResInfo.jpeg_max_height > 0x1FFF) ? 0x1FFF : pCtx->stResInfo.jpeg_max_height) * 8;
    }

    if ((pCtx->stHeadInfo.u16Image_y_size < 1) || (pCtx->stHeadInfo.u16Image_y_size > JpegMaxHeight))
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_HEIGHT);
        return FALSE;
    }

    if ((pCtx->stHeadInfo.u16Image_x_size < 1) || (pCtx->stHeadInfo.u16Image_x_size > JpegMaxWidth))
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_WIDTH);
        return FALSE;
    }

    pCtx->stHeadInfo.u8Comps_in_frame = JPEG_get_char(pCtx);

    if (pCtx->stHeadInfo.u8Comps_in_frame > JPEG_MAXCOMPONENTS)
    {
        JPEG_TraceErr(pCtx, E_JPEG_TOO_MANY_COMPONENTS);
        return FALSE;
    }

    if ((MS_U16)left != (MS_U16)(pCtx->stHeadInfo.u8Comps_in_frame * 3 + 8))
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_SOF_LENGTH);
        return FALSE;
    }

    for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_frame; i++)
    {
        pCtx->stHeadInfo.u8Comp_ident[i] = JPEG_get_char(pCtx);
        if (pCtx->stHeadInfo.u8Comp_ident[i] == 0)
        {
            pCtx->stDealInfo.u8LumaCi = 0;
            pCtx->stDealInfo.u8ChromaCi = 1;
            pCtx->stDealInfo.u8Chroma2Ci = 2;
        }

        c1 = JPEG_get_char(pCtx);

        pCtx->stHeadInfo.u8Comp_h_samp[i] = (c1 & 0xF0) >> 4;
        pCtx->stHeadInfo.u8Comp_v_samp[i] = (c1 & 0x0F);
        pCtx->stHeadInfo.u8Comp_quant[i] = JPEG_get_char(pCtx);

        if (pCtx->stHeadInfo.u8Comps_in_frame == 1)
        {
            pCtx->stHeadInfo.u8Comp_h_samp[0] = 1;
            pCtx->stHeadInfo.u8Comp_v_samp[0] = 1;
        }
    }

    return TRUE;
}

int JPEG_calc_block(JPD_Ctx_t *pCtx)
{
    if (pCtx->stHeadInfo.u8Comps_in_frame == 1)
    {
        pCtx->stDealInfo.u8Scan_type = JPEG_GRAYSCALE;
        pCtx->stDealInfo.u16Max_blocks_per_mcu = 1;
        pCtx->stDealInfo.gu8Max_mcu_x_size = 8;
        pCtx->stDealInfo.gu8Max_mcu_y_size = 8;
    }
    else if (pCtx->stHeadInfo.u8Comps_in_frame == 3)
    {
        if (((pCtx->stHeadInfo.u8Comp_h_samp[1] != 1) || (pCtx->stHeadInfo.u8Comp_v_samp[1] != 1))
            || ((pCtx->stHeadInfo.u8Comp_h_samp[2] != 1) || (pCtx->stHeadInfo.u8Comp_v_samp[2] != 1)))
        {
            JPEG_TraceErr(pCtx, E_JPEG_UNSUPPORTED_SAMP_FACTORS);
            return FALSE;
        }

        if ((pCtx->stHeadInfo.u8Comp_h_samp[0] == 1) && (pCtx->stHeadInfo.u8Comp_v_samp[0] == 1))
        {
            if ((pCtx->stHeadInfo.u8Comp_ident[0] == 82) || (pCtx->stHeadInfo.u8Comp_ident[0] == 71)
                || (pCtx->stHeadInfo.u8Comp_ident[0] == 66))
            {
                JPEG_TraceErr(pCtx, E_JPEG_UNSUPPORTED_SAMP_FACTORS);
                return FALSE;
            }

            pCtx->stDealInfo.u8Scan_type = JPEG_YH1V1;
            pCtx->stDealInfo.u16Max_blocks_per_mcu = 3;
            pCtx->stDealInfo.gu8Max_mcu_x_size = 8;
            pCtx->stDealInfo.gu8Max_mcu_y_size = 8;
        }
        else if ((pCtx->stHeadInfo.u8Comp_h_samp[0] == 2) && (pCtx->stHeadInfo.u8Comp_v_samp[0] == 1))
        {
            pCtx->stDealInfo.u8Scan_type = JPEG_YH2V1;
            pCtx->stDealInfo.u16Max_blocks_per_mcu = 4;
            pCtx->stDealInfo.gu8Max_mcu_x_size = 16;
            pCtx->stDealInfo.gu8Max_mcu_y_size = 8;
        }
        else if ((pCtx->stHeadInfo.u8Comp_h_samp[0] == 1) && (pCtx->stHeadInfo.u8Comp_v_samp[0] == 2))
        {
            pCtx->stDealInfo.u8Scan_type = JPEG_YH1V2;
            pCtx->stDealInfo.u16Max_blocks_per_mcu = 4;
            pCtx->stDealInfo.gu8Max_mcu_x_size = 8;
            pCtx->stDealInfo.gu8Max_mcu_y_size = 16;
        }
        else if ((pCtx->stHeadInfo.u8Comp_h_samp[0] == 2) && (pCtx->stHeadInfo.u8Comp_v_samp[0] == 2))
        {
            pCtx->stDealInfo.u8Scan_type = JPEG_YH2V2;
            pCtx->stDealInfo.u16Max_blocks_per_mcu = 6;
            pCtx->stDealInfo.gu8Max_mcu_x_size = 16;
            pCtx->stDealInfo.gu8Max_mcu_y_size = 16;
        }
        else if ((pCtx->stHeadInfo.u8Comp_h_samp[0] == 4) && (pCtx->stHeadInfo.u8Comp_v_samp[0] == 1))
        {
            pCtx->stDealInfo.u8Scan_type = JPEG_YH4V1;
            pCtx->stDealInfo.u16Max_blocks_per_mcu = 6;
            pCtx->stDealInfo.gu8Max_mcu_x_size = 32;
            pCtx->stDealInfo.gu8Max_mcu_y_size = 8;
        }
        else
        {
            JPEG_TraceErr(pCtx, E_JPEG_UNSUPPORTED_SAMP_FACTORS);
            return FALSE;
        }
    }
    else
    {
        JPEG_TraceErr(pCtx, E_JPEG_UNSUPPORTED_COLORSPACE);
        return FALSE;
    }

    pCtx->stDealInfo.gu16Max_mcus_per_row =
        (pCtx->stHeadInfo.u16Image_x_size + (pCtx->stDealInfo.gu8Max_mcu_x_size - 1)) / pCtx->stDealInfo.gu8Max_mcu_x_size;
    pCtx->stDealInfo.u16Max_mcus_per_col =
        (pCtx->stHeadInfo.u16Image_y_size + (pCtx->stDealInfo.gu8Max_mcu_y_size - 1)) / pCtx->stDealInfo.gu8Max_mcu_y_size;

    pCtx->stDealInfo.u32Max_blocks_per_row = pCtx->stDealInfo.gu16Max_mcus_per_row * pCtx->stDealInfo.u16Max_blocks_per_mcu;

    if (pCtx->stDealInfo.u32Max_blocks_per_row > JPEG_MAXBLOCKSPERROW)
    {
        JPEG_TraceErr(pCtx, E_JPEG_ASSERTION_ERROR);
        return FALSE;
    }

    pCtx->u16Total_lines_left = pCtx->stDealInfo.u16Max_mcus_per_col * pCtx->stDealInfo.gu8Max_mcu_y_size;

    return TRUE;
}

static int JPEG_Check_table(JPD_Ctx_t *pCtx)
{
    if (!pCtx->stDealInfo.HeadCheck.DHT)
    {
        JPEG_read_default_dht(pCtx);
        pCtx->stDealInfo.HeadCheck.DHT = TRUE;
    }

    if (pCtx->stDealInfo.HeadCheck.DHT)
    {
        if (!JPEG_check_huff_tables(pCtx))
        {
            return FALSE;
        }
    }

    if (pCtx->stDealInfo.HeadCheck.DQT)
    {
        if (!JPEG_check_quant_tables(pCtx))
        {
            return FALSE;
        }
    }

    memset(pCtx->stProgressiveInfo.u32Last_dc_val, 0, pCtx->stHeadInfo.u8Comps_in_frame * sizeof(MS_U32));

    pCtx->stProgressiveInfo.u32EOB_run = 0;

    if (pCtx->stHeadInfo.u16Restart_interval)
    {
        pCtx->stDealInfo.u16Restarts_left = pCtx->stHeadInfo.u16Restart_interval;
        pCtx->stDealInfo.u16Next_restart_num = 0;
    }

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        pCtx->stHeadInfo.s16Bits_left = 16;
        JPEG_get_bits_2(pCtx, 16);
        JPEG_get_bits_2(pCtx, 16);
    }

    return TRUE;
}

static inline void JPEG_GetAlignedResolution(JPD_Ctx_t *pCtx, MS_U16 *width, MS_U16 *height)
{
    MS_U8 mcu_width, mcu_height;
    MS_U8 Y_VSF = pCtx->stHeadInfo.u8Comp_v_samp[0];
    MS_U8 Y_HSF = pCtx->stHeadInfo.u8Comp_h_samp[0];

    *width = pCtx->stHeadInfo.u16OriImg_x_size;
    *height = pCtx->stHeadInfo.u16OriImg_y_size;

    mcu_width = pCtx->stHeadInfo.u16OriImg_x_size % (Y_HSF * 8);
    if (mcu_width)
    {
        *width += (Y_HSF * 8 - mcu_width);
    }

    mcu_height = pCtx->stHeadInfo.u16OriImg_y_size % (Y_VSF * 8);
    if (mcu_height)
    {
        *height += (Y_VSF * 8 - mcu_height);
    }
}

int JPEG_Get_ScaleInfo(JPD_Ctx_t *pCtx)
{
    MS_U16 pic_width, pic_height;

    JPEG_GetAlignedResolution(pCtx, &pic_width, &pic_height);

    pCtx->stDealInfo.u16AlignedImgPitch = pic_width;
    pCtx->stDealInfo.u16AlignedImgPitch_H = pic_height;
    pCtx->stDealInfo.u16AlignedImgWidth = pCtx->stHeadInfo.u16Image_x_size;
    pCtx->stDealInfo.u16AlignedImgHeight = pCtx->stHeadInfo.u16Image_y_size;

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        pCtx->stResInfo.jpeg_max_width_hd = pCtx->stResInfo.jpeg_pro_max_width;
        pCtx->stResInfo.jpeg_max_height_hd = pCtx->stResInfo.jpeg_pro_max_height;
    }
    else
    {
        pCtx->stResInfo.jpeg_max_width_hd = pCtx->stResInfo.jpeg_max_width;
        pCtx->stResInfo.jpeg_max_height_hd = pCtx->stResInfo.jpeg_max_height;
    }

    if ((pCtx->stHeadInfo.u16Image_x_size > pCtx->stResInfo.jpeg_max_width_hd * 4)
        || (pCtx->stHeadInfo.u16Image_y_size > pCtx->stResInfo.jpeg_max_height_hd * 4))
    {
        pCtx->stDealInfo.u8ScaleDownFactor = 8;
        pCtx->stDealInfo.u8DownScaleRatio = E_SCALING_1_8;
    }
    else if ((pCtx->stHeadInfo.u16Image_x_size > pCtx->stResInfo.jpeg_max_width_hd * 2)
             || (pCtx->stHeadInfo.u16Image_y_size > pCtx->stResInfo.jpeg_max_height_hd * 2))
    {
        pCtx->stDealInfo.u8ScaleDownFactor = 4;
        pCtx->stDealInfo.u8DownScaleRatio = E_SCALING_1_4;
    }
    else if ((pCtx->stHeadInfo.u16Image_x_size > pCtx->stResInfo.jpeg_max_width_hd)
             || (pCtx->stHeadInfo.u16Image_y_size > pCtx->stResInfo.jpeg_max_height_hd))
    {
        pCtx->stDealInfo.u8ScaleDownFactor = 2;
        pCtx->stDealInfo.u8DownScaleRatio = E_SCALING_1_2;
    }
    else
    {
        pCtx->stDealInfo.u8ScaleDownFactor = 1;
        pCtx->stDealInfo.u8DownScaleRatio = E_SCALING_ORG;
    }

    if (pCtx->stDealInfo.u8DownScaleRatio)
    {
        pCtx->stDealInfo.u16AlignedImgPitch = pic_width / pCtx->stDealInfo.u8ScaleDownFactor;
        pCtx->stDealInfo.u16AlignedImgPitch_H =
            ((MS_U32)(pic_height + pCtx->stDealInfo.u8ScaleDownFactor - 1) & ~(MS_U32)(pCtx->stDealInfo.u8ScaleDownFactor - 1))
            / pCtx->stDealInfo.u8ScaleDownFactor;
        pCtx->stDealInfo.u16AlignedImgWidth = pCtx->stHeadInfo.u16Image_x_size / pCtx->stDealInfo.u8ScaleDownFactor;
        pCtx->stDealInfo.u16AlignedImgHeight =
            ((MS_U32)(pCtx->stDealInfo.u16AlignedImgHeight + pCtx->stDealInfo.u8ScaleDownFactor - 1)
             & ~(MS_U32)(pCtx->stDealInfo.u8ScaleDownFactor - 1))
            / pCtx->stDealInfo.u8ScaleDownFactor;

        switch (pCtx->stDealInfo.u8DownScaleRatio)
        {
            case E_SCALING_1_2:
                pCtx->stDealInfo.ROI_width = (pic_width / 16) * 16;
                break;
            case E_SCALING_1_4:
                pCtx->stDealInfo.ROI_width = (pic_width / 32) * 32;
                break;
            case E_SCALING_1_8:
                pCtx->stDealInfo.ROI_width = (pic_width / 64) * 64;
                break;
            default:
                pCtx->stDealInfo.ROI_width = pic_width;
                break;
        }
    }
    else
    {
        pCtx->stDealInfo.ROI_width = pic_width;
    }

    if (pCtx->stDealInfo.ROI_width != pic_width)
    {
        pCtx->stDealInfo.u16AlignedImgPitch = pCtx->stDealInfo.u16AlignedImgWidth =
            pCtx->stDealInfo.ROI_width / pCtx->stDealInfo.u8DownScaleRatio;

        if (pCtx->stHeadInfo.bProgressive_flag)
        {
            pCtx->stDealInfo.Progressive_ROI_flag = TRUE;
        }
    }

    pCtx->stHeadInfo.u16Image_x_size = pic_width / pCtx->stDealInfo.u8ScaleDownFactor;
    pCtx->stHeadInfo.u16Image_y_size = pic_height / pCtx->stDealInfo.u8ScaleDownFactor;

    return TRUE;
}

MS_S32 JPEG_DealHdrInfo(JPD_Ctx_t *pCtx)
{
    JPEG_Get_ScaleInfo(pCtx);

    if (!JPEG_calc_block(pCtx))
    {
        JPEG_TraceErr(pCtx, E_JPEG_NO_ARITHMETIC_SUPPORT);
        return FALSE;
    }

    JPEG_calc_mcu_block_order(pCtx);
    JPEG_Check_table(pCtx);

    return TRUE;
}

MS_S32 JPEG_Init_ParseAddr(JPD_Ctx_t *pCtx)
{
    JPD_CHECK_POINTER(pCtx->stInBufInfo.pInputBufVA1, 1882, -1);
    JPD_CHECK_POINTER(pCtx->stInBufInfo.pInputBufVA2, 1883, -1);

    if ((pCtx->stInBufInfo.u32InputBufSize1 + pCtx->stInBufInfo.u32InputBufSize2) == 0)
    {
        return -1;
    }

    pCtx->u32In_buf1_bytes = pCtx->stInBufInfo.u32InputBufSize1;
    pCtx->u32In_buf2_bytes = pCtx->stInBufInfo.u32InputBufSize2;
    pCtx->pu8In_buf_offset1 = (MS_U8 *)pCtx->stInBufInfo.pInputBufVA1;
    pCtx->pu8In_buf_offset2 = (MS_U8 *)pCtx->stInBufInfo.pInputBufVA2;
    pCtx->u32In_buf_left_bytes = pCtx->stInBufInfo.u32InputBufSize1 + pCtx->stInBufInfo.u32InputBufSize2;

    if (pCtx->bEOF_flag && (FALSE == pCtx->stThumbnailInfo.bThumbnailAccessMode))
    {
        return TRUE;
    }

    if (pCtx->stThumbnailInfo.bThumbnailAccessMode)
    {
        if (pCtx->stThumbnailInfo.u16ThumbnailBufferSize >= pCtx->stInBufInfo.u32InputBufSize1)
        {
            memcpy(pCtx->pu8In_buf_offset1 + pCtx->u32In_buf_left_bytes,
                   (MS_U8 *)pCtx->stInternalBuf.pInternalBufVA + pCtx->stThumbnailInfo.u32ThumbnailBufferOffset,
                   pCtx->stInBufInfo.u32InputBufSize1);
            pCtx->stThumbnailInfo.u32ThumbnailBufferOffset += pCtx->stInBufInfo.u32InputBufSize1;
            pCtx->u32In_buf_left_bytes = pCtx->stInBufInfo.u32InputBufSize1;
            pCtx->stThumbnailInfo.u16ThumbnailBufferSize -= pCtx->stInBufInfo.u32InputBufSize1;
        }
        else
        {
            memcpy(pCtx->pu8In_buf_offset1 + pCtx->u32In_buf_left_bytes,
                   (MS_U8 *)pCtx->stInternalBuf.pInternalBufVA + pCtx->stThumbnailInfo.u32ThumbnailBufferOffset,
                   pCtx->stThumbnailInfo.u16ThumbnailBufferSize);
            pCtx->bEOF_flag = TRUE;
            pCtx->u32In_buf_left_bytes = pCtx->stThumbnailInfo.u16ThumbnailBufferSize;
            pCtx->stThumbnailInfo.u32ThumbnailBufferOffset += pCtx->stThumbnailInfo.u16ThumbnailBufferSize;
            pCtx->stThumbnailInfo.u16ThumbnailBufferSize = 0;
        }
    }

    return FALSE;
}

MS_BOOL JPEG_locate_sof_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 c;

    if (!JPEG_locate_soi_marker(pCtx))
    {
        return FALSE;
    }

    if (!JPEG_locate_eoi_marker(pCtx, pCtx->stInBufInfo.u32InputBufSize1))
    {
        return FALSE;
    }

    c = JPEG_process_markers(pCtx);

    if (c == FALSE)
    {
        return FALSE;
    }

    switch (c)
    {
        case E_JPEG_SOF2:
            pCtx->stHeadInfo.bProgressive_flag = TRUE;
            pCtx->stDealInfo.u32SOFOffset = pCtx->stDealInfo.u32DataOffset + JPEG_GetECS(pCtx) - 2;
            if (!JPEG_read_sof_marker(pCtx))
            {
                return FALSE;
            }
            break;
        case E_JPEG_SOF0:
        case E_JPEG_SOF1:
            pCtx->stDealInfo.u32SOFOffset = pCtx->stDealInfo.u32DataOffset + JPEG_GetECS(pCtx) - 2;
            if (!JPEG_read_sof_marker(pCtx))
            {
                return FALSE;
            }
            break;
        case E_JPEG_SOF9:
            JPEG_TraceErr(pCtx, E_JPEG_NO_ARITHMETIC_SUPPORT);
            return FALSE;
        default:
            JPEG_TraceErr(pCtx, E_JPEG_UNSUPPORTED_MARKER);
            return FALSE;
    }

    return TRUE;
}

inline MS_BOOL JPEG_locate_sos_marker(JPD_Ctx_t *pCtx)
{
    MS_U32 c;

    c = JPEG_process_markers(pCtx);

    if (c == E_JPEG_EOI)
    {
        return FALSE;
    }
    else if (c != E_JPEG_SOS)
    {
        JPEG_TraceErr(pCtx, E_JPEG_UNEXPECTED_MARKER);
        return FALSE;
    }

    if (!JPEG_read_sos_marker(pCtx))
    {
        return FALSE;
    }

    return TRUE;
}

inline MS_U32 JPEG_GetECS(JPD_Ctx_t *pCtx)
{
    MS_U32 data_end_addr = (MS_U32)pCtx->pu8In_buf_offset1;
    MS_U32 data_start_addr = (MS_U32)pCtx->stInBufInfo.pInputBufVA1;

    return (data_end_addr - data_start_addr);
}

void JPEG_free_all_blocks(JPD_Ctx_t *pCtx)
{
    MS_U8 i;

    for (i = 0; i < JPEG_MAXBLOCKS; i++)
    {
        if (pCtx->stHeadInfo.pBlocks[i])
        {
            JPEG_MEMORY_free(pCtx->stHeadInfo.pBlocks[i]);
        }
        pCtx->stHeadInfo.pBlocks[i] = NULL;
    }
}

MS_S32 JPEG_Thumbnail_Init(JPD_Ctx_t *pCtx)
{
    return 0;
}

static MS_S16 *JPEG_coeff_buf_getp(JPD_Ctx_t *pCtx, PJPEG_CoeffBuf cb, MS_U16 block_x, MS_U16 block_y)
{
    if ((block_x >= cb->u16Block_num_x) || (block_y >= cb->u16Block_num_y))
    {
        JPEG_TraceErr(pCtx, E_JPEG_ASSERTION_ERROR);
        return NULL;
    }

    return (MS_S16 *)(cb->pu8Data + block_x * cb->u16Block_size + block_y * (cb->u16Block_size * cb->u16Block_num_x));
}

static void *JPEG_alloc(JPD_Ctx_t *pCtx, MS_U32 n)
{
    MS_U8 i;
    void *q;

    for (i = 0; i < JPEG_MAXBLOCKS; i++)
    {
        if (pCtx->stHeadInfo.pBlocks[i] == NULL)
        {
            break;
        }
    }

    if (i >= JPEG_MAXBLOCKS)
    {
        JPEG_TraceErr(pCtx, E_JPEG_TOO_MANY_BLOCKS);
        return NULL;
    }

    q = JPEG_MEMORY_malloc(n + 8);

    if (q == NULL)
    {
        JPEG_TraceErr(pCtx, E_JPEG_NOTENOUGHMEM);
        return NULL;
    }

    memset(q, 0, n + 8);

    pCtx->stHeadInfo.pBlocks[i] = q;

    return q;
}

static PJPEG_CoeffBuf JPEG_coeff_buf_open(JPD_Ctx_t *pCtx, MS_U16 block_num_x, MS_U16 block_num_y, MS_U8 block_len_x, MS_U8 block_len_y)
{
    PJPEG_CoeffBuf cb = (PJPEG_CoeffBuf)JPEG_alloc(pCtx, sizeof(*cb));

    if (cb == NULL)
    {
        return NULL;
    }

    cb->u16Block_num_x = block_num_x;
    cb->u16Block_num_y = block_num_y;

    cb->u8Block_len_x = block_len_x;
    cb->u8Block_len_y = block_len_y;

    cb->u16Block_size = (block_len_x * block_len_y) * sizeof(MS_S16);

    cb->pu8Data = (MS_U8 *)JPEG_alloc(pCtx, cb->u16Block_size * block_num_x * block_num_y);

    if (cb->pu8Data == NULL)
    {
        return NULL;
    }

    return cb;
}

static MS_S32 JPEG_huff_decode(JPD_Ctx_t *pCtx, JPEG_HuffTbl *Ph)
{
    MS_S32 symbol;

    if ((symbol = Ph->s16Look_up[(pCtx->stHeadInfo.u32Bit_buf >> 8) & 0xFF]) < 0)
    {
        JPEG_get_bits_2(pCtx, 8);

        do
        {
            symbol = Ph->s16Tree[-(MS_S32)(symbol + JPEG_get_bits_2(pCtx, 1))];
        } while (symbol < 0);
    }
    else
    {
        JPEG_get_bits_2(pCtx, Ph->u8Code_size[symbol]);
    }

    return symbol;
}

static inline MS_BOOL JPEG_process_restart(JPD_Ctx_t *pCtx)
{
    MS_U16 i, c = 0;

    for (i = 1536; i > 0; i--)
    {
        if (JPEG_get_char(pCtx) == 0xFF)
        {
            break;
        }
    }

    if (i == 0)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_RESTART_MARKER);
        return FALSE;
    }

    for (; i > 0; i--)
    {
        if ((c = JPEG_get_char(pCtx)) != 0xFF)
        {
            break;
        }
    }

    if (i == 0)
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_RESTART_MARKER);
        return FALSE;
    }

    if (c != (pCtx->stDealInfo.u16Next_restart_num + E_JPEG_RST0))
    {
        JPEG_TraceErr(pCtx, E_JPEG_BAD_RESTART_MARKER);
        return FALSE;
    }

    memset(pCtx->stProgressiveInfo.u32Last_dc_val, 0, pCtx->stHeadInfo.u8Comps_in_frame * sizeof(MS_U32));

    pCtx->stProgressiveInfo.u32EOB_run = 0;

    pCtx->stDealInfo.u16Restarts_left = pCtx->stHeadInfo.u16Restart_interval;

    pCtx->stDealInfo.u16Next_restart_num = (pCtx->stDealInfo.u16Next_restart_num + 1) & 7;

    pCtx->stHeadInfo.s16Bits_left = 16;
    JPEG_get_bits_2(pCtx, 16);
    JPEG_get_bits_2(pCtx, 16);

    return TRUE;
}

static inline MS_BOOL JPEG_decode_block_dc_refine(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y)
{
    if (JPEG_get_bits_2(pCtx, 1))
    {
        MS_S16 *p = JPEG_coeff_buf_getp(pCtx, pCtx->stProgressiveInfo.DC_Coeffs[component_id], block_x, block_y);

        if (p == NULL)
        {
            CamOsPrintf("%s [%d]\n", __FUNCTION__, 2772);
            return FALSE;
        }

        p[0] |= (1 << pCtx->stHeadInfo.u8Successive_low);
    }

    return TRUE;
}

static inline MS_BOOL JPEG_decode_block_dc_first(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y)
{
    MS_S32 s, r;
    MS_S16 *p = JPEG_coeff_buf_getp(pCtx, pCtx->stProgressiveInfo.DC_Coeffs[component_id], block_x, block_y);

    if (p == NULL)
    {
        CamOsPrintf("%s [%d]\n", __FUNCTION__, 2791);
        return FALSE;
    }

    if ((s = JPEG_huff_decode(pCtx, &pCtx->stProgressiveInfo.Huff_tbls[pCtx->stHeadInfo.u8Comp_dc_tab[component_id]])) != 0)
    {
        r = JPEG_get_bits_2(pCtx, s);
        s = HUFF_EXTEND_P(r, s);
    }

    pCtx->stProgressiveInfo.u32Last_dc_val[component_id] = (s += pCtx->stProgressiveInfo.u32Last_dc_val[component_id]);

    p[0] = s << pCtx->stHeadInfo.u8Successive_low;

    return TRUE;
}

static MS_BOOL JPEG_decode_block_ac_refine(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y)
{
    MS_S32 s, k, r;
    MS_S32 p1 = 1 << pCtx->stHeadInfo.u8Successive_low;
    MS_S32 m1 = (-1) << pCtx->stHeadInfo.u8Successive_low;
    MS_S16 *p = JPEG_coeff_buf_getp(pCtx, pCtx->stProgressiveInfo.AC_Coeffs[component_id], block_x, block_y);

    if (p == NULL)
    {
        CamOsPrintf("%s [%d]\n", __FUNCTION__, 2820);
        return FALSE;
    }

    k = pCtx->stHeadInfo.u8Spectral_start;

    if (pCtx->stProgressiveInfo.u32EOB_run == 0)
    {
        for (; (k <= pCtx->stHeadInfo.u8Spectral_end) && (k < 64); k++)
        {
            s = JPEG_huff_decode(pCtx, &pCtx->stProgressiveInfo.Huff_tbls[pCtx->stHeadInfo.u8Comp_ac_tab[component_id]]);

            r = s >> 4;
            s &= 15;

            if (s)
            {
                if (s != 1)
                {
                    JPEG_TraceErr(pCtx, E_JPEG_DECODE_ERROR);
                    return FALSE;
                }

                if (JPEG_get_bits_2(pCtx, 1))
                {
                    s = p1;
                }
                else
                {
                    s = m1;
                }
            }
            else
            {
                if (r != 15)
                {
                    pCtx->stProgressiveInfo.u32EOB_run = 1 << r;

                    if (r)
                    {
                        pCtx->stProgressiveInfo.u32EOB_run += JPEG_get_bits_2(pCtx, r);
                    }

                    break;
                }
            }

            do
            {
                MS_S16 *this_coef = p + k;

                if (*this_coef != 0)
                {
                    if (JPEG_get_bits_2(pCtx, 1))
                    {
                        if ((*this_coef & p1) == 0)
                        {
                            if (*this_coef >= 0)
                            {
                                *this_coef += p1;
                            }
                            else
                            {
                                *this_coef += m1;
                            }
                        }
                    }
                }
                else
                {
                    if (--r < 0)
                    {
                        break;
                    }
                }

                k++;
            } while ((k <= pCtx->stHeadInfo.u8Spectral_end) && (k < 64));

            if ((s) && (k < 64))
            {
                p[k] = s;
            }
        }
    }

    if (pCtx->stProgressiveInfo.u32EOB_run > 0)
    {
        for (; (k <= pCtx->stHeadInfo.u8Spectral_end) && (k < 64); k++)
        {
            MS_S16 *this_coef = p + k;

            if (*this_coef != 0)
            {
                if (JPEG_get_bits_2(pCtx, 1))
                {
                    if ((*this_coef & p1) == 0)
                    {
                        if (*this_coef >= 0)
                        {
                            *this_coef += p1;
                        }
                        else
                        {
                            *this_coef += m1;
                        }
                    }
                }
            }
        }

        pCtx->stProgressiveInfo.u32EOB_run--;
    }

    return TRUE;
}

static inline MS_BOOL JPEG_decode_block_ac_first(JPD_Ctx_t *pCtx, MS_U8 component_id, MS_U16 block_x, MS_U16 block_y)
{
    MS_S16 *p;
    MS_S32 k, s, r;

    if (pCtx->stProgressiveInfo.u32EOB_run)
    {
        pCtx->stProgressiveInfo.u32EOB_run--;
        return TRUE;
    }

    p = JPEG_coeff_buf_getp(pCtx, pCtx->stProgressiveInfo.AC_Coeffs[component_id], block_x, block_y);

    if (p == NULL)
    {
        CamOsPrintf("%s [%d]\n", __FUNCTION__, 2962);
        return FALSE;
    }

    for (k = pCtx->stHeadInfo.u8Spectral_start; k <= pCtx->stHeadInfo.u8Spectral_end; k++)
    {
        s = JPEG_huff_decode(pCtx, &pCtx->stProgressiveInfo.Huff_tbls[pCtx->stHeadInfo.u8Comp_ac_tab[component_id]]);

        r = s >> 4;
        s &= 15;

        if (s)
        {
            if ((k += r) > 63)
            {
                JPEG_TraceErr(pCtx, E_JPEG_DECODE_ERROR);
                return FALSE;
            }

            r = JPEG_get_bits_2(pCtx, s);
            s = HUFF_EXTEND_P(r, s);

            p[k] = s << pCtx->stHeadInfo.u8Successive_low;
        }
        else
        {
            if (r == 15)
            {
                if ((k += 15) > 63)
                {
                    JPEG_TraceErr(pCtx, E_JPEG_DECODE_ERROR);
                    return FALSE;
                }
            }
            else
            {
                pCtx->stProgressiveInfo.u32EOB_run = 1 << r;

                if (r)
                {
                    pCtx->stProgressiveInfo.u32EOB_run += JPEG_get_bits_2(pCtx, r);
                }

                pCtx->stProgressiveInfo.u32EOB_run--;

                break;
            }
        }
    }

    return TRUE;
}

static inline MS_BOOL JPEG_decode_scan(JPD_Ctx_t *pCtx, Pdecode_block_func decode_block_func)
{
    MS_U16 mcu_row, mcu_col, mcu_block;
    MS_U32 block_x_mcu[JPEG_MAXCOMPONENTS], block_y_mcu[JPEG_MAXCOMPONENTS];

    memset(block_y_mcu, 0, sizeof(block_y_mcu));

    for (mcu_col = 0; mcu_col < pCtx->stDealInfo.u16Mcus_per_col; mcu_col++)
    {
        int component_num, component_id;

        memset(block_x_mcu, 0, sizeof(block_x_mcu));

        for (mcu_row = 0; mcu_row < pCtx->stDealInfo.u16Mcus_per_row; mcu_row++)
        {
            MS_U8 block_x_mcu_ofs = 0, block_y_mcu_ofs = 0;

            if ((pCtx->stHeadInfo.u16Restart_interval) && (pCtx->stDealInfo.u16Restarts_left == 0))
            {
                if (!JPEG_process_restart(pCtx))
                {
                    return FALSE;
                }
            }

            for (mcu_block = 0; mcu_block < pCtx->stDealInfo.u8Blocks_per_mcu; mcu_block++)
            {
                component_id = pCtx->stDealInfo.u8Mcu_org[mcu_block];

                if (!decode_block_func(pCtx, component_id, block_x_mcu[component_id] + block_x_mcu_ofs,
                                       block_y_mcu[component_id] + block_y_mcu_ofs))
                {
                    return FALSE;
                }

                if (pCtx->stHeadInfo.u8Comps_in_scan == 1)
                {
                    block_x_mcu[component_id]++;
                }
                else
                {
                    if (++block_x_mcu_ofs == pCtx->stHeadInfo.u8Comp_h_samp[component_id])
                    {
                        block_x_mcu_ofs = 0;

                        if (++block_y_mcu_ofs == pCtx->stHeadInfo.u8Comp_v_samp[component_id])
                        {
                            block_y_mcu_ofs = 0;

                            block_x_mcu[component_id] += pCtx->stHeadInfo.u8Comp_h_samp[component_id];
                        }
                    }
                }
            }

            pCtx->stDealInfo.u16Restarts_left--;
        }

        if (pCtx->stHeadInfo.u8Comps_in_scan == 1)
        {
            block_y_mcu[pCtx->stHeadInfo.u8Comp_list[0]]++;
        }
        else
        {
            for (component_num = 0; component_num < pCtx->stHeadInfo.u8Comps_in_scan; component_num++)
            {
                component_id = pCtx->stHeadInfo.u8Comp_list[component_num];

                block_y_mcu[component_id] += pCtx->stHeadInfo.u8Comp_v_samp[component_id];
            }
        }
    }

    return TRUE;
}

MS_BOOL JPEG_init_progressive(JPD_Ctx_t *pCtx)
{
    MS_U8 i;

    if (pCtx->stHeadInfo.u8Comps_in_frame == 4)
    {
        JPEG_TraceErr(pCtx, E_JPEG_UNSUPPORTED_COLORSPACE);
        return FALSE;
    }

    for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_frame; i++)
    {
        pCtx->stProgressiveInfo.DC_Coeffs[i] =
            JPEG_coeff_buf_open(pCtx, ((pCtx->stDealInfo.gu16Max_mcus_per_row + 1) & (~1)) * pCtx->stHeadInfo.u8Comp_h_samp[i],
                                ((pCtx->stDealInfo.u16Max_mcus_per_col + 1) & (~1)) * pCtx->stHeadInfo.u8Comp_v_samp[i], 1, 1);
        if (pCtx->stProgressiveInfo.DC_Coeffs[i] == NULL)
        {
            return FALSE;
        }

        pCtx->stProgressiveInfo.AC_Coeffs[i] =
            JPEG_coeff_buf_open(pCtx, ((pCtx->stDealInfo.gu16Max_mcus_per_row + 1) & (~1)) * pCtx->stHeadInfo.u8Comp_h_samp[i],
                                ((pCtx->stDealInfo.u16Max_mcus_per_col + 1) & (~1)) * pCtx->stHeadInfo.u8Comp_v_samp[i], 8, 8);
        if (pCtx->stProgressiveInfo.AC_Coeffs[i] == NULL)
        {
            return FALSE;
        }
    }

    for (;;)
    {
        MS_BOOL dc_only_scan, refinement_scan;
        Pdecode_block_func decode_block_func;

        if (!JPEG_locate_sos_marker(pCtx))
        {
            break;
        }

        JPEG_calc_mcu_block_order(pCtx);

        if (!JPEG_Check_table(pCtx))
        {
            break;
        }

        dc_only_scan = (pCtx->stHeadInfo.u8Spectral_start == 0);
        refinement_scan = (pCtx->stHeadInfo.u8Successive_high != 0);

        if ((pCtx->stHeadInfo.u8Spectral_start > pCtx->stHeadInfo.u8Spectral_end) || (pCtx->stHeadInfo.u8Spectral_end > 63))
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_SPECTRAL);
            return FALSE;
        }

        if (dc_only_scan)
        {
            if (pCtx->stHeadInfo.u8Spectral_end)
            {
                JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_SPECTRAL);
                return FALSE;
            }
        }
        else if (pCtx->stHeadInfo.u8Comps_in_scan != 1)
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_SPECTRAL);
            return FALSE;
        }

        if ((refinement_scan) && (pCtx->stHeadInfo.u8Successive_low != pCtx->stHeadInfo.u8Successive_high - 1))
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_SUCCESSIVE);
            return FALSE;
        }

        if (dc_only_scan)
        {
            if (refinement_scan)
            {
                decode_block_func = JPEG_decode_block_dc_refine;
            }
            else
            {
                decode_block_func = JPEG_decode_block_dc_first;
            }
        }
        else
        {
            if (refinement_scan)
            {
                decode_block_func = JPEG_decode_block_ac_refine;
            }
            else
            {
                decode_block_func = JPEG_decode_block_ac_first;
            }
        }

        if (!JPEG_decode_scan(pCtx, decode_block_func))
        {
            JPEG_TraceErr(pCtx, E_JPEG_BAD_SOS_SPECTRAL);
            return FALSE;
        }

        pCtx->stHeadInfo.s16Bits_left = 0;
    }

    pCtx->stHeadInfo.u8Comps_in_scan = pCtx->stHeadInfo.u8Comps_in_frame;

    for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_frame; i++)
    {
        pCtx->stHeadInfo.u8Comp_list[i] = i;
    }

    JPEG_calc_mcu_block_order(pCtx);

    return TRUE;
}
