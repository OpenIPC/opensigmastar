#include <sys/stat.h>
#include "mi_osd.h"
#include "mi_osd_priv.h"
#include "mi_os.h"
#include "mi_procfs.h"
#include "miniz_tinfl.h"

typedef struct
{
    U32 nFontSize;
    U8 *pData;
} MI_Font_t;

typedef enum
{
    HZ_DOT_8,
    HZ_DOT_12,
    HZ_DOT_16,
    HZ_DOT_NUM,
} MI_FontDot_e;

typedef struct
{
    U16 Signature;
    U32 Size;
    U32 Reserved;
    U32 BitsOffset;
} __attribute__((packed, aligned(2))) BITMAP_FILEHEADER;

typedef struct
{
    U32 HeaderSize;
    S32 Width;
    S32 Height;
    U16 Planes;
    U16 BitCount;
    U32 Compression;
    U32 SizeImage;
    S32 PelsPerMeterX;
    S32 PelsPerMeterY;
    U32 ClrUsed;
    U32 ClrImportant;
    U32 RedMask;
    U32 GreenMask;
    U32 BlueMask;
    U32 AlphaMask;
    U32 CsType;
    U32 Endpoints[9];
    U32 GammaRed;
    U32 GammaGreen;
    U32 GammaBlue;
} BITMAP_HEADER;

typedef struct
{
    U8 Blue;
    U8 Green;
    U8 Red;
    U8 Alpha;
} BGRA;

/* a font file is a table of 94 x 94 characters from the row 0xa1 of GB2312, bit maps of 8, 12 or 16 lines */
#define HZ_ROW 94

static MI_Font_t *gFontInfo[HZ_DOT_NUM];
static pthread_mutex_t g_font_mutex[HZ_DOT_NUM];

U32 MI_Font_Strlen(const S8 *phzstr)
{
    U8 count = 0;
    const U8 *str = (const U8 *)phzstr;
    U32 len = strlen(phzstr);

    while (len > 0)
    {
        if ((*str & 0x80) && len > 1)
        {
            str += 2;
            len -= 2;
        }
        else
        {
            str++;
            len--;
        }
        count++;
    }
    return count;
}

static inline U32 MI_Font_GetCharQW(const S8 *str, U32 *p_qu, U32 *p_wei)
{
    const U8 *pString = (const U8 *)str;
    int offset = 0;

    if (pString[0] & 0x80)
    {
        if (pString[1] & 0x80)
        {
            *p_qu = pString[0] - 0xa0;
            *p_wei = pString[1] - 0xa0;
            offset = 2;
        }
    }
    else
    {
        *p_qu = 3;
        *p_wei = pString[0] - 0x20;
        offset = 1;
    }
    return offset;
}

U32 MI_Font_Strcmp(S8 *pStr1, S8 *pStr2)
{
    U32 hzLen;
    U32 idx;
    U32 offset_1;
    U32 offset_2;
    U32 qu1 = 0;
    U32 wei1 = 0;
    U32 qu2 = 0;
    U32 wei2 = 0;

    hzLen = MI_Font_Strlen(pStr1);
    for (idx = 0; idx < hzLen; idx++)
    {
        offset_1 = MI_Font_GetCharQW(pStr1, &qu1, &wei1);
        offset_2 = MI_Font_GetCharQW(pStr2, &qu2, &wei2);
        if (qu1 != qu2 || wei1 != wei2)
            break;
        pStr1 += offset_1;
        pStr2 += offset_2;
    }
    return idx;
}

static inline void MI_Font_Open(OsdFontSize_e eFontSize)
{
    U8 *data_file;
    U8 *data_bin;
    U32 bin_size;
    FILE *fd_zk;
    S8 *hz_path;
    struct stat hz_stat;
    U32 font_size;
    MI_Font_t *pFont;
    MI_FontDot_e hz_dot;
    BOOL bOpen;

    switch (eFontSize)
    {
    case FONT_SIZE_16:
        hz_dot = HZ_DOT_8;
        bin_size = 0xff90;
        hz_path = "/system/font/HZ8.mz";
        font_size = 8;
        break;
    case FONT_SIZE_24:
        hz_dot = HZ_DOT_12;
        bin_size = 0x2feb0;
        hz_path = "/system/font/HZ12.mz";
        font_size = 12;
        break;
    case FONT_SIZE_32:
    case FONT_SIZE_64:
        hz_dot = HZ_DOT_16;
        bin_size = 0x3fe40;
        hz_path = "/system/font/HZ16.mz";
        font_size = 16;
        break;
    default:
        LOG_ERROR(DBG_MODULE_OSD, "%s %d font %d exit!\n", __func__, __LINE__, eFontSize);
        return;
    }

    pthread_mutex_lock(&g_font_mutex[hz_dot]);
    if (gFontInfo[hz_dot] == NULL)
    {
        if (stat(hz_path, &hz_stat) < 0)
        {
            pthread_mutex_unlock(&g_font_mutex[hz_dot]);
            LOG_ERROR(DBG_MODULE_OSD, "%s %s file not exit !\n", __func__, hz_path);
            return;
        }
        data_file = malloc(hz_stat.st_size);
        fd_zk = fopen(hz_path, "rb");
        if (data_file == NULL || fd_zk == NULL)
        {
            if (fd_zk)
                fclose(fd_zk);
            free(data_file);
            pthread_mutex_unlock(&g_font_mutex[hz_dot]);
            LOG_ERROR(DBG_MODULE_OSD, "%s %s file not exit !\n", __func__, hz_path);
            return;
        }
        fread(data_file, hz_stat.st_size, 1, fd_zk);
        fclose(fd_zk);

        data_bin = malloc(bin_size);
        if (data_bin == NULL || tinfl_decompress_mem_to_mem(data_bin, bin_size, data_file, hz_stat.st_size, TINFL_FLAG_PARSE_ZLIB_HEADER) != bin_size)
        {
            free(data_file);
            free(data_bin);
            pthread_mutex_unlock(&g_font_mutex[hz_dot]);
            LOG_ERROR(DBG_MODULE_OSD, "%s decompress err!\n", __func__);
            return;
        }
        free(data_file);

        pFont = malloc(sizeof(MI_Font_t));
        pFont->nFontSize = font_size;
        pFont->pData = data_bin;
        gFontInfo[hz_dot] = pFont;

        bOpen = TRUE;
        if (font_size == 12)
            MI_Procfs_SendCmd(CMD_OSD_STATE_HZ12, (S8 *)&bOpen, 4);
        else if (font_size == 16)
            MI_Procfs_SendCmd(CMD_OSD_STATE_HZ16, (S8 *)&bOpen, 4);
    }
    pthread_mutex_unlock(&g_font_mutex[hz_dot]);
}

static inline MI_Font_t *MI_Font_GetHandle(OsdFontSize_e eFontSize, U32 *pMultiple)
{
    switch (eFontSize)
    {
    case FONT_SIZE_16:
        *pMultiple = 2;
        return gFontInfo[HZ_DOT_8];
    case FONT_SIZE_24:
        *pMultiple = 2;
        return gFontInfo[HZ_DOT_12];
    case FONT_SIZE_32:
        *pMultiple = 2;
        return gFontInfo[HZ_DOT_16];
    case FONT_SIZE_64:
        *pMultiple = 4;
        return gFontInfo[HZ_DOT_16];
    default:
        return NULL;
    }
}

static inline void MI_Font_Close(MI_Font_t *pFont)
{
    BOOL bOpen = FALSE;

    if (pFont->nFontSize == 12)
        MI_Procfs_SendCmd(CMD_OSD_STATE_HZ12, (S8 *)&bOpen, 4);
    else if (pFont->nFontSize == 16)
        MI_Procfs_SendCmd(CMD_OSD_STATE_HZ16, (S8 *)&bOpen, 4);
    free(pFont->pData);
    free(pFont);
}

MI_RET MI_Font_Uninit(void)
{
    U32 i;

    for (i = 0; i < HZ_DOT_NUM; i++)
    {
        if (gFontInfo[i])
        {
            MI_Font_Close(gFontInfo[i]);
            gFontInfo[i] = NULL;
        }
    }
    return MI_RET_SUCCESS;
}

static inline MI_RET MI_Font_DrawYUV420(MI_Font_t *pFont, U32 qu, U32 wei, U32 nMultiple, ImageData_t *pYuv, U32 nIndex, YUVColor_t *pfColor, YUVColor_t *pbColor, BOOL bOutline)
{
    U32 nCharWidth = (pFont->nFontSize + 7) / 8;
    U8 *pFontBitmap = pFont->pData + ((qu - 1) * HZ_ROW + (wei - 1)) * pFont->nFontSize * nCharWidth;
    U32 i, j, ii, jj;
    U8 *yBuffer;
    U8 *uvBuffer;
    U32 bDot;
    YUVColor_t *pColor;
    U8 *_yBuffer, *_uvBuffer;
    U8 *__yBuffer, *__uvBuffer;

    yBuffer = pYuv->buffer + nIndex * pYuv->height;
    uvBuffer = pYuv->buffer + pYuv->height * pYuv->width + nIndex * pYuv->height;
    for (i = 0; i < pFont->nFontSize; i++)
    {
        _yBuffer = yBuffer;
        _uvBuffer = uvBuffer;
        for (j = 0; j < pFont->nFontSize; j++)
        {
            bDot = pFontBitmap[j / 8] & (0x80 >> (j % 8));
            pColor = bDot ? pfColor : pbColor;
            __yBuffer = _yBuffer;
            __uvBuffer = _uvBuffer;
            for (ii = 0; ii < nMultiple; ii++)
            {
                for (jj = 0; jj < nMultiple; jj++)
                {
                    __yBuffer[jj] = pColor->y;
                    if (!(ii & 1) && !(jj & 1))
                    {
                        __uvBuffer[jj] = pColor->u;
                        __uvBuffer[jj + 1] = pColor->v;
                    }
                }
                __yBuffer += pYuv->width;
                if (ii & 1)
                    __uvBuffer += pYuv->width;
            }
            _yBuffer += nMultiple;
            _uvBuffer += nMultiple;
        }
        pFontBitmap += nCharWidth;
        yBuffer += pYuv->width * nMultiple;
        uvBuffer += pYuv->width * nMultiple / 2;
    }

    if (bOutline)
    {
        yBuffer = pYuv->buffer + nIndex * pYuv->height;
        uvBuffer = pYuv->buffer + pYuv->height * pYuv->width + nIndex * pYuv->height;
        _MI_YuvDilate(yBuffer, (U16 *)uvBuffer, pYuv->width, pFont->nFontSize * nMultiple, pFont->nFontSize * nMultiple, pfColor);
    }
    return MI_RET_SUCCESS;
}

static inline MI_RET MI_Font_DrawRGB4444(MI_Font_t *pFont, U32 qu, U32 wei, U32 nMultiple, ImageData_t *pBmp, U32 nIndex, Color_t *pfColor, Color_t *pbColor, BOOL bOutline)
{
    U32 nCharWidth = (pFont->nFontSize + 7) / 8;
    U32 nFontSize = pFont->nFontSize;
    U8 *pFontBitmap = pFont->pData + ((qu - 1) * HZ_ROW + (wei - 1)) * nFontSize * nCharWidth;
    U32 i, j, ii, jj;
    U8 *pBuffer;
    U32 bDot;
    U16 *_pBuffer;
    U16 *__pBuffer;
    U16 *___pBuffer;
    U16 fcolor4444;
    U16 bcolor4444;

    fcolor4444 = (pfColor->b >> 4 << 12) | (pfColor->g >> 4 << 8) | (pfColor->r >> 4 << 4) | (pfColor->a >> 4);
    bcolor4444 = (pbColor->b >> 4 << 12) | (pbColor->g >> 4 << 8) | (pbColor->r >> 4 << 4) | (pbColor->a >> 4);

    pBuffer = pBmp->buffer + nIndex * (pBmp->height * 2);
    _pBuffer = (U16 *)pBuffer;
    for (i = 0; i < nFontSize; i++)
    {
        __pBuffer = _pBuffer;
        for (j = 0; j < nFontSize; j++)
        {
            bDot = pFontBitmap[j / 8] & (0x80 >> (j % 8));
            ___pBuffer = __pBuffer;
            for (ii = 0; ii < nMultiple; ii++)
            {
                for (jj = 0; jj < nMultiple; jj++)
                    ___pBuffer[jj] = bDot ? fcolor4444 : bcolor4444;
                ___pBuffer += pBmp->width;
            }
            __pBuffer += nMultiple;
        }
        pFontBitmap += nCharWidth;
        _pBuffer += pBmp->width * nMultiple;
    }

    if (bOutline)
        _MI_BmpDilate((U16 *)pBuffer, nFontSize * nMultiple, nFontSize * nMultiple, pBmp->width, fcolor4444);
    return MI_RET_SUCCESS;
}

static inline U32 MI_Font_GetSizeByType(OsdFontSize_e eFontSize)
{
    switch (eFontSize)
    {
    case FONT_SIZE_16:
        return 16;
    case FONT_SIZE_24:
        return 24;
    case FONT_SIZE_32:
        return 32;
    case FONT_SIZE_64:
        return 64;
    default:
        return 0;
    }
}

MI_RET MI_Font_DrawText(ImageData_t *pImage, const S8 *pStr, U32 idx_start, OsdFontSize_e eFontSize, U32 nSpace, Color_t *pfColor, Color_t *pbColor, BOOL bOutline)
{
    U32 hzLen;
    U32 nFontSize;
    U32 idx;
    MI_Font_t *pFont;
    U32 nMultiple = 0;
    U32 qu = 0;
    U32 wei = 0;
    YUVColor_t fColor;
    YUVColor_t bColor;

    hzLen = MI_Font_Strlen(pStr);
    nFontSize = MI_Font_GetSizeByType(eFontSize);
    if (hzLen == 0)
        return MI_RET_SUCCESS;

    pImage->height = nFontSize;
    pImage->width = nFontSize * hzLen;
    if (idx_start == 0)
    {
        free(pImage->buffer);
        pImage->buffer = malloc(pImage->width * pImage->height * _MI_GetPixelBitCount(pImage->pmt) / 8);
    }

    MI_Font_Open(eFontSize);
    pFont = MI_Font_GetHandle(eFontSize, &nMultiple);
    if (pFont == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_FAIL;
    }

    for (idx = 0; idx < hzLen; idx++)
    {
        pStr += MI_Font_GetCharQW(pStr, &qu, &wei);
        if (idx < idx_start)
            continue;

        if (pImage->pmt == COLOR_FormatYUV420SemiPlanar)
        {
            Argb2Yuv(pfColor, &fColor);
            Argb2Yuv(pbColor, &bColor);
            MI_Font_DrawYUV420(pFont, qu, wei, nMultiple, pImage, idx, &fColor, &bColor, bOutline);
        }
        else if (pImage->pmt == COLOR_Format16bitARGB4444)
            MI_Font_DrawRGB4444(pFont, qu, wei, nMultiple, pImage, idx, pfColor, pbColor, bOutline);
    }
    return MI_RET_SUCCESS;
}

#define RGBA_TO_4444(r, g, b, a) (((b) >> 4 << 12) | ((g) >> 4 << 8) | ((r) >> 4 << 4) | (a))

MI_RET MI_Bmp2RGB4444(RGBA4444 *dstData, U8 *srcData, U32 srcWidth, U32 srcHeight, PixelFormat_e fmt)
{
    U16 a, r, g, b;
    U32 i, j;
    U32 Index = 0;
    U32 Color;
    U8 *LinePtr = srcData;

    switch (fmt)
    {
    case COLOR_Format16bitARGB4444:
        break;
    case COLOR_Format16bitBGR565:
        for (i = 0; i < srcHeight; i++)
        {
            for (j = 0; j < srcWidth; j++)
            {
                Color = ((U16 *)LinePtr)[j];
                b = (Color >> 1) & 0xf;
                g = Color >> 7; /* red gets into blue too */
                r = (Color >> 12) & 0xf;
                dstData[Index++] = (b << 12) | (g << 8) | (r << 4) | 0xf;
            }
            LinePtr += srcWidth * 2;
        }
        break;
    case COLOR_Format16bitARGB1555:
        for (i = 0; i < srcHeight; i++)
        {
            for (j = 0; j < srcWidth; j++)
            {
                Color = ((U16 *)LinePtr)[j];
                b = (Color >> 1) & 0xf;
                g = Color >> 6;
                r = (Color >> 11) & 0xf;
                a = (Color & 0x8000) ? 0xf : 0;
                dstData[Index++] = (b << 12) | (g << 8) | (r << 4) | a;
            }
            LinePtr += srcWidth * 2;
        }
        break;
    case COLOR_Format24bitRGB888:
        for (i = 0; i < srcHeight; i++)
        {
            for (j = 0; j < srcWidth; j++)
                dstData[Index++] = RGBA_TO_4444(LinePtr[j * 3 + 2], LinePtr[j * 3 + 1], LinePtr[j * 3], 0xf);
            LinePtr += srcWidth * 3;
        }
        break;
    case COLOR_Format32bitABGR8888:
        for (i = 0; i < srcHeight; i++)
        {
            for (j = 0; j < srcWidth; j++)
                dstData[Index++] = RGBA_TO_4444(LinePtr[j * 4 + 2], LinePtr[j * 4 + 1], LinePtr[j * 4], LinePtr[j * 4 + 3] >> 4);
            LinePtr += srcWidth * 4;
        }
        break;
    default:
        LOG_ERROR(DBG_MODULE_OSD, "[%s] not support this pixel config:%d\n", __func__, fmt);
        return MI_RET_NOT_SUPPORT;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_BmpReadFromMem(U8 *buffer, ImageData_t *pBmp)
{
    const BITMAP_FILEHEADER *fileHeader = (const BITMAP_FILEHEADER *)buffer;
    BITMAP_HEADER header;
    BGRA *ColorTable = NULL;
    BGRA c;
    RGBA4444 *data;
    U32 ColorTableSize;
    U32 TableMax = 0;
    U32 Width;
    U32 Height;
    U32 LineWidth;
    U8 *LinePtr;
    U8 *p;
    U32 Index = 0;
    U32 i, j, k;
    U32 Color;

    memcpy(&header, buffer + sizeof(BITMAP_FILEHEADER), offsetof(BITMAP_HEADER, ClrImportant));
    Width = header.Width;
    Height = header.Height;

    if (header.BitCount == 1)
        TableMax = 2;
    else if (header.BitCount == 4)
        TableMax = 16;
    else if (header.BitCount == 8)
        TableMax = 256;
    if (TableMax)
    {
        ColorTable = malloc(TableMax * sizeof(BGRA));
        ColorTableSize = header.ClrUsed;
        if (ColorTableSize == 0 || ColorTableSize > TableMax)
            ColorTableSize = TableMax;
        memcpy(ColorTable, buffer + sizeof(BITMAP_FILEHEADER) + header.HeaderSize, ColorTableSize * sizeof(BGRA));
    }

    if (pBmp->buffer == NULL)
        pBmp->buffer = malloc(Width * Height * sizeof(RGBA4444));
    else if (Width * Height != pBmp->width * pBmp->height)
        pBmp->buffer = realloc(pBmp->buffer, Width * Height * sizeof(RGBA4444));

    if (header.Compression != 0)
    {
        LOG_ERROR(DBG_MODULE_OSD, "[%s] not support Compression bmp.\n", __func__);
        free(ColorTable);
        return MI_RET_NOT_SUPPORT;
    }

    /* the lines are stored from the bottom to the top */
    data = (RGBA4444 *)pBmp->buffer;
    LineWidth = ((S32)(Width * header.BitCount) / 8 + 3) & ~3;
    LinePtr = buffer + fileHeader->BitsOffset + (Height - 1) * LineWidth;
    for (i = 0; i < Height; i++)
    {
        p = LinePtr;
        for (j = 0; j < Width; j++)
        {
            if (header.BitCount == 1)
            {
                /* always 8 pixels, also at the end of a line; not past the end of the picture */
                Color = *p++;
                for (k = 0; k < 8; k++)
                {
                    c = ColorTable[(Color & 0x80) ? 1 : 0];
                    if (Index < Width * Height)
                        data[Index++] = RGBA_TO_4444(c.Red, c.Green, c.Blue, 0xf);
                    Color <<= 1;
                }
                j += 7;
            }
            else if (header.BitCount == 4)
            {
                Color = *p++;
                c = ColorTable[Color >> 4];
                data[Index++] = RGBA_TO_4444(c.Red, c.Green, c.Blue, 0xf);
                c = ColorTable[Color & 0xf];
                if (Index < Width * Height)
                    data[Index++] = RGBA_TO_4444(c.Red, c.Green, c.Blue, 0xf);
                j++;
            }
            else if (header.BitCount == 8)
            {
                c = ColorTable[*p++];
                data[Index++] = RGBA_TO_4444(c.Red, c.Green, c.Blue, 0xf);
            }
            else if (header.BitCount == 16)
            {
                Color = *(U16 *)p;
                p += 2;
                data[Index++] = (((Color >> 1) & 0xf) << 12) | (((Color >> 6) & 0xf) << 8) | (((Color >> 11) & 0xf) << 4) | 0xf;
            }
            else if (header.BitCount == 24)
            {
                data[Index++] = RGBA_TO_4444(p[2], p[1], p[0], 0xf);
                p += 3;
            }
            else if (header.BitCount == 32)
            {
                data[Index++] = RGBA_TO_4444(p[2], p[1], p[0], p[3] >> 4);
                p += 4;
            }
        }
        LinePtr -= LineWidth;
    }

    free(ColorTable);
    pBmp->width = Width;
    pBmp->height = Height;
    pBmp->pmt = COLOR_Format16bitARGB4444;
    return MI_RET_SUCCESS;
}

void Argb2Yuv(Color_t *pRgbColor, YUVColor_t *pYuvColor)
{
    if (pRgbColor->a)
    {
        pYuvColor->transparent = 0;
        pYuvColor->y = ((66 * pRgbColor->r + 129 * pRgbColor->g + 25 * pRgbColor->b + 128) >> 8) + 16;
        pYuvColor->u = ((-38 * pRgbColor->r - 74 * pRgbColor->g + 112 * pRgbColor->b + 128) >> 8) + 128;
        pYuvColor->v = ((112 * pRgbColor->r - 94 * pRgbColor->g - 18 * pRgbColor->b + 128) >> 8) + 128;
    }
    else
    {
        pYuvColor->transparent = 1;
        pYuvColor->y = 0;
        pYuvColor->u = 0;
        pYuvColor->v = 0;
    }
}

U32 _MI_GetPixelBitCount(PixelFormat_e pixelConfig)
{
    U8 bitCount = 0;

    switch (pixelConfig)
    {
    case COLOR_FormatYUV420SemiPlanar:
        bitCount = 12;
        break;
    case COLOR_FormatL8:
        bitCount = 8;
        break;
    case COLOR_Format16bitBGR565:
    case COLOR_Format16bitARGB4444:
    case COLOR_Format16bitARGB1555:
        bitCount = 16;
        break;
    case COLOR_Format24bitRGB888:
        bitCount = 24;
        break;
    case COLOR_Format32bitABGR8888:
        bitCount = 32;
        break;
    default:
        LOG_ERROR(DBG_MODULE_OSD, "[%s] not support this pixel config:%d\n", __func__, pixelConfig);
        break;
    }
    return bitCount;
}
