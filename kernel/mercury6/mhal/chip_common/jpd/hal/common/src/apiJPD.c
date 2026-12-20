#include <linux/interrupt.h>
#include <linux/of.h>
#include "../inc/MsCommon.h"
#include "../inc/njpeg_def.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../../drv/inc/mdrv_jpd_st.h"
#include "../inc/apiJPD.h"
#include "../inc/MapiJPD.h"
#include "../inc/jpeg_memory.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define JPEG_MAXCOMPONENTS     4
#define JPEG_DEFAULT_EXIF_SIZE (64 * 1024 + 128)
#define JPD_WRITE_RLE_TIMEOUT  1000000

typedef struct
{
    union
    {
        struct
        {
            MS_U32 data : 12;
            MS_U32 run : 4;
            MS_U32 EOB : 1;
            MS_U32 altzz : 1;
            MS_U32 zzorder : 1;
            MS_U32 trash : 13;
        };
        struct
        {
            MS_U8 byte0;
            MS_U8 byte1;
            MS_U8 byte2;
            MS_U8 byte3;
        };
    };
} JPEG_SVLD;

static inline void JPEG_terminate(JPD_Ctx_t *pCtx, JPEG_ErrCode status);
static inline void JPEG_init_thumbnail(JPD_Ctx_t *pCtx);
u64 JpdTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);
JPD_Ctx_t *MApi_JPD_Get_GCtx(int user);
inline void MApi_JPD_Set_GCtx(JPD_Ctx_t *JPD_Ctx, int user);
static inline MS_S32 MApi_JPD_Value_Init(JPD_Ctx_t *pCtx);
void MApi_EnaleIrq(void *phDev);
void MApi_DisaleIrq(void *phDev);
void MApi_JPD_SetCbFunc(void *pstParam, bool IsEnable, int Devid);
static inline JPD_Status_e MApi_JPD_GetStatus(MS_U32 status);
static irqreturn_t _JpdDevIsr(int irq, void *priv);
MS_S32 MApi_JPD_RequestIrq(void *phDev);
static inline void MApi_JPD_GetAlignedResolution(JPD_Ctx_t *pCtx, MS_U16 *width, MS_U16 *height);
static void MApi_JPD_WriteGrpinf(JPD_Ctx_t *pCtx);
static inline void MApi_JPD_WriteSymidx(JPD_Ctx_t *pCtx);
static inline void MApi_JPD_WriteIQTbl(JPD_Ctx_t *pCtx);
static MS_S32 MApi_JPD_WriteReg(JPD_Ctx_t *pCtx);
MS_S32 MApi_JPD_DefaultConfig(JPD_Ctx_t *pCtx);
MS_S32 MApi_JPD_Init(void);
MS_S32 MApi_JPD_Rst(JPD_Dev_t *pJpdDev);
MS_S32 MApi_JPD_Exit(JPD_Ctx_t *pCtx);
MS_S32 MApi_JPD_DecodeHdr_FirstStage(MS_S32 s32Marker, JPD_Ctx_t *pCtx);
MS_S32 MApi_JPD_DecodeHdr_LastStage(MS_S32 s32Marker, JPD_Ctx_t *pCtx);
JPEG_Result MApi_JPD_Start_Decode(JPD_Ctx_t *pCtx);
static inline JPD_Status_Flag_e MApi_JPD_GetEventFlag(JPD_Ctx_t *pCtx);
JPD_Status_e MApi_JPD_GetEventStatus(JPD_Ctx_t *pCtx);
MS_S32 MApi_JPD_DealHdrInfo(JPD_Ctx_t *pCtx);
static inline MS_S16 *JPEG_coeff_buf_getp(JPD_Ctx_t *pCtx, PJPEG_CoeffBuf cb, MS_U16 block_x, MS_U16 block_y);
static inline MS_BOOL JPEG_write_RLE(JPD_Ctx_t *pCtx, JPEG_SVLD *pVld, MS_BOOL bDecodeNow);
static inline MS_BOOL JPEG_do_RLE(JPD_Ctx_t *pCtx, MS_S16 *p, MS_BOOL eop, MS_U8 comp_id, MS_BOOL BlockInRange);
MS_BOOL JPEG_load_next_row(JPD_Ctx_t *pCtx);
static inline JPEG_Result JPEG_Progressive_Decode(JPD_Ctx_t *pCtx);
inline void MAsm_CPU_Sync(void);

JPEG_FillHdrFunc pFillCBFunc[2];

volatile int g_JPDISR_STATUS;

static inline void JPEG_terminate(JPD_Ctx_t *pCtx, JPEG_ErrCode status)
{
    pCtx->Error_code = status;
    JPEG_free_all_blocks(pCtx);
}

static inline void JPEG_init_thumbnail(JPD_Ctx_t *pCtx)
{
    memset(&pCtx->stThumbnailInfo, 0, sizeof(JPEG_ThumbnailInfo_t));
    memset(&pCtx->stExifInfo, 0, sizeof(JPEG_EXIF_Info_t));
}

u64 JpdTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (u64)(stop->nSec - start->nSec) * 1000000000 + ((u64)stop->nNanoSec - start->nNanoSec);
}

JPD_Ctx_t *g_sstar_jpd_Cxt[2];

JPD_Ctx_t *MApi_JPD_Get_GCtx(int user)
{
    return g_sstar_jpd_Cxt[user];
}

inline void MApi_JPD_Set_GCtx(JPD_Ctx_t *JPD_Ctx, int user)
{
    g_sstar_jpd_Cxt[user] = JPD_Ctx;
}

static inline MS_S32 MApi_JPD_Value_Init(JPD_Ctx_t *pCtx)
{
    pCtx->JPD_Hw_Line = 32;
    pCtx->eOutputFmt = E_JPD_OUTPUT_YUV422;
    pCtx->eOutputMode = E_JPD_FRAME_MODE;

    memset(&pCtx->stHeadInfo, 0, sizeof(JPEG_Header_Info_t));
    memset(&pCtx->stDealInfo, 0, sizeof(JPEG_Deal_Info_t));

    pCtx->Error_code = E_JPEG_NO_ERROR;

    pCtx->stDealInfo.u8LumaCi = 1;
    pCtx->stDealInfo.u8ChromaCi = 2;
    pCtx->stDealInfo.u8Chroma2Ci = 3;
    pCtx->stDealInfo.bFirstRLE = TRUE;

    pCtx->bIsMjpeg = FALSE;
    pCtx->bMHEG5 = FALSE;
    pCtx->bEOF_flag = FALSE;
    pCtx->u8Tem_flag = FALSE;
    pCtx->u8FrameRdy = FALSE;

    if (pCtx->u8DecodeType == E_JPEG_TYPE_THUMBNAIL)
    {
        JPEG_init_thumbnail(pCtx);
    }

    memset(&pCtx->stProgressiveInfo, 0, sizeof(JPEG_Progressive_Info_t));

    if (pCtx->stThumbnailInfo.bThumbnailAccessMode)
    {
        if (JPEG_Init_ParseAddr(pCtx))
        {
            return TRUE;
        }
        return FALSE;
    }

    pCtx->u32Total_bytes_read = pCtx->u32In_buf_left_bytes;
    return TRUE;
}

void MApi_EnaleIrq(void *phDev)
{
    JPD_Dev_t *pDev = (JPD_Dev_t *)phDev;

    enable_irq(pDev->irq);
}

void MApi_DisaleIrq(void *phDev)
{
    JPD_Dev_t *pDev = (JPD_Dev_t *)phDev;

    disable_irq(pDev->irq);
}

void MApi_JPD_SetCbFunc(void *pstParam, bool IsEnable, int Devid)
{
    if (IsEnable)
    {
        pFillCBFunc[Devid] = (JPEG_FillHdrFunc)pstParam;
    }
    else
    {
        pFillCBFunc[Devid] = NULL;
    }
}

static inline JPD_Status_e MApi_JPD_GetStatus(MS_U32 status)
{
    JPD_Status_Flag_e jpd_statusflag = E_JPD_EVENT_NONE;

    if (status & E_NJPD_EVENT_DEC_DONE)
    {
        jpd_statusflag = E_JPD_EVENT_DONE;
    }

    if (status
        & (E_NJPD_EVENT_MINICODE_ERR | E_NJPD_EVENT_INV_SCAN_ERR | E_NJPD_EVENT_RES_MARKER_ERR | E_NJPD_EVENT_RMID_ERR
           | E_NJPD_EVENT_END_IMAGE_ERR | E_NJPD_EVENT_DATA_LOSS_ERR | E_NJPD_EVENT_HUFF_TABLE_ERR))
    {
        jpd_statusflag = E_JPD_EVENT_NONE;
    }

    if (status & E_NJPD_EVENT_MINICODE_ERR)
    {
        jpd_statusflag |= E_JPD_EVENT_ECS_ERROR;
    }
    if (status & E_NJPD_EVENT_INV_SCAN_ERR)
    {
        jpd_statusflag |= E_JPD_EVENT_IS_ERROR;
    }
    if (status & E_NJPD_EVENT_RES_MARKER_ERR)
    {
        jpd_statusflag |= E_JPD_EVENT_RST_ERROR;
    }
    if (status & (E_NJPD_EVENT_RMID_ERR | E_NJPD_EVENT_END_IMAGE_ERR | E_NJPD_EVENT_DATA_LOSS_ERR | E_NJPD_EVENT_HUFF_TABLE_ERR))
    {
        jpd_statusflag |= E_JPD_EVENT_ECS_ERROR;
    }
    if (status & E_NJPD_EVENT_MRC0_EMPTY)
    {
        jpd_statusflag |= E_JPD_EVENT_MRBL_DONE;
    }
    if (status & E_NJPD_EVENT_MRC1_EMPTY)
    {
        jpd_statusflag |= E_JPD_EVENT_MRBH_DONE;
    }
    if (status & E_NJPD_EVENT_WRITE_PROTECT)
    {
        jpd_statusflag |= E_JPD_EVENT_MWB_FULL;
    }

    if (jpd_statusflag == (E_JPD_EVENT_DONE | E_JPD_EVENT_ERROR_MASK))
    {
        return E_JPD_DECODE_STATUS_FAIL;
    }
    else if (jpd_statusflag & E_JPD_EVENT_DONE)
    {
        return E_JPD_DECODE_STATUS_DONE;
    }
    else if (jpd_statusflag & E_JPD_EVENT_ERROR_MASK)
    {
        return E_JPD_DECODE_STATUS_ERROR;
    }
    else
    {
        return E_JPD_DECODE_STATUS_ING;
    }
}

static irqreturn_t _JpdDevIsr(int irq, void *priv)
{
    int intsrc;
    JPD_Status_e jpdstatus;
    JPD_Dev_t *JpdDev = (JPD_Dev_t *)priv;

    intsrc = MDrv_NJPD_GetEventFlag(JpdDev->u32DevId);
    g_JPDISR_STATUS |= intsrc;
    MDrv_NJPD_SetEventFlag(JpdDev->u32DevId, intsrc);

    jpdstatus = MApi_JPD_GetStatus(intsrc);

    if ((intsrc & E_NJPD_EVENT_DEC_DONE) && pFillCBFunc[JpdDev->u32DevId])
    {
        pFillCBFunc[JpdDev->u32DevId](JpdDev, jpdstatus);
    }

    return IRQ_HANDLED;
}

MS_S32 MApi_JPD_RequestIrq(void *phDev)
{
    int s32Ret;
    JPD_Dev_t *pDev = (JPD_Dev_t *)phDev;
    struct device_node *np;
    char compatible[16];

    if (pDev->irq == 0)
    {
        if (pDev->u32DevId == 0)
        {
            np = of_find_compatible_node(NULL, NULL, "sstar,njpd");
        }
        else
        {
            CamOsSnprintf(compatible, sizeof(compatible), "sstar,njpd%d", pDev->u32DevId);
            np = of_find_compatible_node(NULL, NULL, compatible);
        }

        if (!np)
        {
            return -1;
        }

        pDev->irq = CamIrqOfParseAndMap(np, 0);

        if (CamofPropertyReadU32(np, "EOI", &pDev->EOI))
        {
            pDev->EOI = 0;
        }
    }

    MDrv_NJPD_SetEventFlag(pDev->u32DevId, 0xFFF);
    s32Ret = request_irq(pDev->irq, _JpdDevIsr, IRQF_SHARED, "jpd", pDev);

    return (s32Ret == 0) ? TRUE : FALSE;
}

static inline void MApi_JPD_GetAlignedResolution(JPD_Ctx_t *pCtx, MS_U16 *width, MS_U16 *height)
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

static void MApi_JPD_WriteGrpinf(JPD_Ctx_t *pCtx)
{
    MS_U16 ci, dc_tbl_num_luma = 0, dc_tbl_num_chroma = 0;
    MS_U16 ac_tbl_num_luma = 0, ac_tbl_num_chroma = 0;
    MS_U8 luma_ci = 0, chroma_ci = 0;
    MS_U16 dc_tbl_num_chroma2 = 0;
    MS_U16 ac_tbl_num_chroma2 = 0;
    MS_U8 chroma2_ci = 0;
    NJPD_Grpinf structGrpinf;

    memset(&structGrpinf, 0, sizeof(structGrpinf));

    if (pCtx->stDealInfo.HeadCheck.DHT)
    {
        for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
        {
            if (pCtx->stDealInfo.u8LumaCi == pCtx->stHeadInfo.u8Comp_ident[ci])
            {
                luma_ci = ci;
                break;
            }
        }

        for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
        {
            if (pCtx->stDealInfo.u8ChromaCi == pCtx->stHeadInfo.u8Comp_ident[ci])
            {
                chroma_ci = ci;
                break;
            }
        }

        if (pCtx->stDealInfo.bIs3HuffTbl == TRUE)
        {
            for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
            {
                if (pCtx->stDealInfo.u8Chroma2Ci == pCtx->stHeadInfo.u8Comp_ident[ci])
                {
                    chroma2_ci = ci;
                    break;
                }
            }
        }

        dc_tbl_num_luma = pCtx->stHeadInfo.u8Comp_dc_tab[luma_ci];
        dc_tbl_num_chroma = pCtx->stHeadInfo.u8Comp_dc_tab[chroma_ci];

        ac_tbl_num_luma = pCtx->stHeadInfo.u8Comp_ac_tab[luma_ci];
        ac_tbl_num_chroma = pCtx->stHeadInfo.u8Comp_ac_tab[chroma_ci];

        if (pCtx->stDealInfo.bIs3HuffTbl == TRUE)
        {
            dc_tbl_num_chroma2 = pCtx->stHeadInfo.u8Comp_dc_tab[chroma2_ci];
            ac_tbl_num_chroma2 = pCtx->stHeadInfo.u8Comp_ac_tab[chroma2_ci];
        }
    }

    structGrpinf.DHT = pCtx->stDealInfo.HeadCheck.DHT;
    structGrpinf.bUVHuffman = pCtx->stDealInfo.bIs3HuffTbl;
    structGrpinf.u8DcLumaValid = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_luma].u8Valid;
    structGrpinf.u8DcLumaSymbol = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_luma].u8Symbol;
    structGrpinf.u16DcLumaCode = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_luma].u16Code;
    structGrpinf.u8DcChromaValid = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma].u8Valid;
    structGrpinf.u8DcChromaSymbol = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma].u8Symbol;
    structGrpinf.u16DcChromaCode = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma].u16Code;
    structGrpinf.u8AcLumaValid = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_luma].u8Valid;
    structGrpinf.u8AcLumaSymbol = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_luma].u8Symbol;
    structGrpinf.u16AcLumaCode = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_luma].u16Code;
    structGrpinf.u8AcChromaValid = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma].u8Valid;
    structGrpinf.u8AcChromaSymbol = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma].u8Symbol;
    structGrpinf.u16AcChromaCode = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma].u16Code;
    structGrpinf.u8DcLumaCnt = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_luma].u8SymbolCnt;
    structGrpinf.u8DcChromaCnt = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma].u8SymbolCnt;
    structGrpinf.u8AcLumaCnt = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_luma].u8SymbolCnt;
    structGrpinf.u8AcChromaCnt = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma].u8SymbolCnt;

    if (structGrpinf.bUVHuffman == TRUE)
    {
        structGrpinf.u8DcChroma2Valid = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma2].u8Valid;
        structGrpinf.u8DcChroma2Symbol = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma2].u8Symbol;
        structGrpinf.u16DcChroma2Code = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma2].u16Code;
        structGrpinf.u8AcChroma2Valid = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma2].u8Valid;
        structGrpinf.u8AcChroma2Symbol = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma2].u8Symbol;
        structGrpinf.u16AcChroma2Code = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma2].u16Code;
        structGrpinf.u8DcChroma2Cnt = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma2].u8SymbolCnt;
        structGrpinf.u8AcChroma2Cnt = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma2].u8SymbolCnt;
    }

    MDrv_NJPD_WriteGrpinf(pCtx->pDev->u32DevId, structGrpinf);
}

static inline void MApi_JPD_WriteSymidx(JPD_Ctx_t *pCtx)
{
    MS_U8 ci, dc_tbl_num_luma = 0, dc_tbl_num_chroma = 0;
    MS_U8 ac_tbl_num_luma = 0, ac_tbl_num_chroma = 0;
    MS_U8 luma_ci = 0, chroma_ci = 0;
    MS_U8 dc_tbl_num_chroma2 = 0;
    MS_U8 ac_tbl_num_chroma2 = 0;
    MS_U8 chroma2_ci = 0;
    NJPD_Symidx structSymidx;

    memset(&structSymidx, 0, sizeof(structSymidx));

    if (pCtx->stDealInfo.HeadCheck.DHT)
    {
        for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
        {
            if (pCtx->stDealInfo.u8LumaCi == pCtx->stHeadInfo.u8Comp_ident[ci])
            {
                luma_ci = ci;
                break;
            }
        }

        for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
        {
            if (pCtx->stDealInfo.u8ChromaCi == pCtx->stHeadInfo.u8Comp_ident[ci])
            {
                chroma_ci = ci;
                break;
            }
        }

        if (pCtx->stDealInfo.bIs3HuffTbl == TRUE)
        {
            for (ci = 0; ci < pCtx->stHeadInfo.u8Comps_in_frame; ci++)
            {
                if (pCtx->stDealInfo.u8Chroma2Ci == pCtx->stHeadInfo.u8Comp_ident[ci])
                {
                    chroma2_ci = ci;
                    break;
                }
            }
        }

        dc_tbl_num_luma = pCtx->stHeadInfo.u8Comp_dc_tab[luma_ci];
        dc_tbl_num_chroma = pCtx->stHeadInfo.u8Comp_dc_tab[chroma_ci];

        ac_tbl_num_luma = pCtx->stHeadInfo.u8Comp_ac_tab[luma_ci];
        ac_tbl_num_chroma = pCtx->stHeadInfo.u8Comp_ac_tab[chroma_ci];

        if (pCtx->stDealInfo.bIs3HuffTbl == TRUE)
        {
            dc_tbl_num_chroma2 = pCtx->stHeadInfo.u8Comp_dc_tab[chroma2_ci];
            ac_tbl_num_chroma2 = pCtx->stHeadInfo.u8Comp_ac_tab[chroma2_ci];
        }
    }

    structSymidx.DHT = pCtx->stDealInfo.HeadCheck.DHT;
    structSymidx.bUVHuffman = pCtx->stDealInfo.bIs3HuffTbl;
    structSymidx.u8DcLumaHuffVal = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_luma].u8Huff_val;
    structSymidx.u8DcChromaHuffVal = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma].u8Huff_val;
    structSymidx.u8AcLumaHuffVal = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_luma].u8Huff_val;
    structSymidx.u8AcChromaHuffVal = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma].u8Huff_val;

    if (structSymidx.bUVHuffman == TRUE)
    {
        structSymidx.u8DcChroma2HuffVal = pCtx->stHeadInfo.stHuff_info[dc_tbl_num_chroma2].u8Huff_val;
        structSymidx.u8AcChroma2HuffVal = pCtx->stHeadInfo.stHuff_info[ac_tbl_num_chroma2].u8Huff_val;
    }

    MDrv_NJPD_WriteSymidx(pCtx->pDev->u32DevId, structSymidx);
}

static inline void MApi_JPD_WriteIQTbl(JPD_Ctx_t *pCtx)
{
    MS_U8 i, j;
    MS_U8 com_num = 0;
    MS_U8 comp[JPEG_MAXCOMPONENTS];
    NJPD_IQTbl structIqtbl;

    memset(&structIqtbl, 0, sizeof(structIqtbl));

    if (pCtx->stDealInfo.HeadCheck.DQT)
    {
        memset(comp, 0, sizeof(comp));
        for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_frame; i++)
        {
            comp[pCtx->stHeadInfo.u8Comp_quant[i]] = 1;
        }

        for (j = 0; j < JPEG_MAXCOMPONENTS; j++)
        {
            if (comp[j] == 1)
            {
                com_num++;
            }
        }
    }

    structIqtbl.DQT = pCtx->stDealInfo.HeadCheck.DQT;
    structIqtbl.u8CompNum = com_num;
    structIqtbl.u8CompQuant = pCtx->stHeadInfo.u8Comp_quant;
    structIqtbl.QuantTables = (NJPD_QuanTbl *)pCtx->stHeadInfo.stQuantTables;

    MDrv_NJPD_WriteIQTbl(pCtx->pDev->u32DevId, structIqtbl);
}

static MS_S32 MApi_JPD_WriteReg(JPD_Ctx_t *pCtx)
{
    MS_U16 pic_width, pic_height;
    MS_U8 Y_VSF = pCtx->stHeadInfo.u8Comp_v_samp[0];
    MS_U8 Y_HSF = pCtx->stHeadInfo.u8Comp_h_samp[0];
    MS_BOOL bUV_en;
    MS_U16 reg_value;
    MS_U8 i;
    MS_U8 com_num = 0;
    MS_U8 comp[JPEG_MAXCOMPONENTS];
    NJPD_BufCfg structBuf = {0};
    MS_PHY u32MWCBufAddr = 0;
    MS_PHY u32VtrlMWCBufAddr = 0;

    g_JPDISR_STATUS = 0;
    MDrv_NJPD_Rst(pCtx->pDev->u32DevId);

    if (pCtx->stHeadInfo.u8Comps_in_frame > 1)
    {
        bUV_en = TRUE;
    }
    else
    {
        bUV_en = FALSE;
    }

    memset(comp, 0, sizeof(comp));
    for (i = 0; i < pCtx->stHeadInfo.u8Comps_in_frame; i++)
    {
        comp[pCtx->stHeadInfo.u8Comp_quant[i]] = 1;
    }
    for (i = 0; i < JPEG_MAXCOMPONENTS; i++)
    {
        if (comp[i] == 1)
        {
            com_num++;
        }
    }

    MApi_JPD_GetAlignedResolution(pCtx, &pic_width, &pic_height);

    structBuf.bProgressive = pCtx->stHeadInfo.bProgressive_flag;
    structBuf.bThumbnailAccessMode = pCtx->stThumbnailInfo.bThumbnailAccessMode;
    structBuf.u32ThumbnailBufAddr = pCtx->stInternalBuf.phyInternalBufAddr;
    structBuf.u32ThumbnailBufSize = JPEG_DEFAULT_EXIF_SIZE;
    structBuf.u32ThumbnailBufOffset = pCtx->stThumbnailInfo.u32ThumbnailBufferOffset + JPEG_GetECS(pCtx);
    structBuf.u32MRCBufAddr = pCtx->stInBufInfo.phyBufAddr1;
    structBuf.u32MRCBufSize = pCtx->stInBufInfo.u32InputBufSize1;
    structBuf.u32MRCBufOffset = JPEG_GetECS(pCtx);
    structBuf.u32MWCBufAddr = pCtx->stOutputBuf.phyOutputBufAddr[0];
    structBuf.u32VirMWCBufAddr = (MS_U32)pCtx->stOutputBuf.pOutputBufVA[0];

    MDrv_NJPD_W2_IMI_Enable(pCtx->pDev->u32DevId, FALSE);
    MDrv_NJPD_SetWRingBuf_ENABLE(pCtx->pDev->u32DevId, FALSE);
    pCtx->eOutputMode = E_JPD_FRAME_MODE;
    structBuf.u16MWCBufLineNum = 0;

    if (pCtx->JPD_MODE == E_NJPD26_IMI_RING)
    {
        pCtx->eOutputMode = E_JPD_IMI;
        u32MWCBufAddr = pCtx->stInternalBuf.phyInternalBufAddr + pCtx->stInternalBuf.u32InternalBufSize / 2;
        u32VtrlMWCBufAddr = (MS_U32)pCtx->stInternalBuf.pInternalBufVA + pCtx->stInternalBuf.u32InternalBufSize / 2;
        structBuf.u32VirMWCBufAddr = u32VtrlMWCBufAddr;
        structBuf.u16MWCBufLineNum = pCtx->JPD_Hw_Line;
        structBuf.bIMIMode = TRUE;
        structBuf.u32MWCBufAddr = pCtx->stOutputBuf.phyOutputBufAddr[0];
        MDrv_NJPD_W2_IMI_Enable(pCtx->pDev->u32DevId, TRUE);
        MDrv_NJPD_SetWRingBuf_ENABLE(pCtx->pDev->u32DevId, TRUE);
    }

    if (pCtx->JPD_MODE == E_NJPD27_EMI_RING)
    {
        pCtx->eOutputMode = E_JPD_EMI;
        structBuf.u32MWCBufAddr = pCtx->stOutputBuf.phyOutputBufAddr[0];
        structBuf.u16MWCBufLineNum = pCtx->JPD_Hw_Line;
        MDrv_NJPD_W2_IMI_Enable(pCtx->pDev->u32DevId, FALSE);
        MDrv_NJPD_SetWRingBuf_ENABLE(pCtx->pDev->u32DevId, TRUE);
    }

    pCtx->stDealInfo.u32DataOffset += JPEG_GetECS(pCtx);

    if (structBuf.u32MRCBufOffset >= structBuf.u32MRCBufSize)
    {
        JPEG_terminate(pCtx, E_JPEG_NOTENOUGHMEM);
        return FALSE;
    }

    pCtx->stDealInfo.bDifferentHL = MDrv_NJPD_InitBuf(pCtx->pDev->u32DevId, structBuf, u32MWCBufAddr, pCtx->bIsMjpeg);

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        MDrv_NJPD_SetPicDimension(pCtx->pDev->u32DevId, pCtx->stDealInfo.ROI_width, pic_height);
    }
    else
    {
        MDrv_NJPD_SetPicDimension(pCtx->pDev->u32DevId, pic_width, pic_height);
    }

    if (pCtx->stDealInfo.u8DownScaleRatio)
    {
        if ((pCtx->stDealInfo.ROI_width != pic_width) && (!pCtx->stHeadInfo.bProgressive_flag))
        {
            MDrv_NJPD_SetROI(pCtx->pDev->u32DevId, 0, 0, (pCtx->stDealInfo.ROI_width >> 3), (pic_height >> 3));
        }
        pCtx->stHeadInfo.u16Image_x_size = pCtx->stDealInfo.ROI_width / pCtx->stDealInfo.u8ScaleDownFactor;
    }

    if (!pCtx->stHeadInfo.bProgressive_flag)
    {
        MDrv_NJPD_SetDifferentHTable(pCtx->pDev->u32DevId, pCtx->stDealInfo.bIs3HuffTbl);
        MDrv_NJPD_GTable_Rst(pCtx->pDev->u32DevId, TRUE);
        MApi_JPD_WriteGrpinf(pCtx);
        MApi_JPD_WriteSymidx(pCtx);
    }

    MApi_JPD_WriteIQTbl(pCtx);

    if (pCtx->JPD_MODE != E_NJPD26_IMI_RING)
    {
        CamOsMemFlush(pCtx->stOutputBuf.pOutputBufVA[0], pCtx->stOutputBuf.OutputBufSize);
    }

    MDrv_NJPD_TableLoadingStart(pCtx->pDev->u32DevId);

    reg_value = MDrv_NJPD_Get_GlobalSetting00(pCtx->pDev->u32DevId);
    if (pCtx->stHeadInfo.u16Restart_interval)
    {
        MDrv_NJPD_SetRSTIntv(pCtx->pDev->u32DevId, pCtx->stHeadInfo.u16Restart_interval);
        reg_value = reg_value | ((MS_U8)(Y_HSF - 1)) | (bUV_en << 3) | (((MS_U8)(Y_VSF - 1)) << 2) | 0x20;
    }
    else
    {
        reg_value = reg_value | ((MS_U8)(Y_HSF - 1)) | (bUV_en << 3) | (((MS_U8)(Y_VSF - 1)) << 2);
    }
    MDrv_NJPD_SetScalingDownFactor(pCtx->pDev->u32DevId, (NJPD_SCALING_DOWN_FACTOR)pCtx->stDealInfo.u8DownScaleRatio);

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        MDrv_NJPD_SetSoftwareVLD(pCtx->pDev->u32DevId, TRUE);
    }

    MDrv_NJPD_EnablePowerSaving(pCtx->pDev->u32DevId);

    if (pCtx->JPD_MODE == E_NJPD23_WRITE_PROTECT)
    {
        MDrv_NJPD_SetAutoProtect(pCtx->pDev->u32DevId, TRUE);
        MDrv_NJPD_SetWPENStartAddr(pCtx->pDev->u32DevId, structBuf.u32MWCBufAddr);
        MDrv_NJPD_SetWPENEndAddr(pCtx->pDev->u32DevId, structBuf.u32MWCBufAddr + 0x5000);
    }

    MDrv_NJPD_Set_GlobalSetting00(pCtx->pDev->u32DevId, reg_value | 0x10);

    if (!pCtx->stHeadInfo.bProgressive_flag)
    {
        MDrv_NJPD_SetMRC_Valid(pCtx->pDev->u32DevId, 0x08);
        CamOsUsDelay(100);
        MDrv_NJPD_SetMRC_Valid(pCtx->pDev->u32DevId, 0x10);
    }

    CamOsGetMonotonicTime(&pCtx->pDev->isr_set_time);
    MDrv_NJPD_DecodeEnable(pCtx->pDev->u32DevId);

    if (pCtx->JPD_Debug == 2)
    {
        MDrv_NJPD_PZ1SetFlag(0x3333);
    }

    while (pCtx->JPD_Debug == 1)
        ;

    return TRUE;
}

MS_S32 MApi_JPD_DefaultConfig(JPD_Ctx_t *pCtx)
{
    CamOsMutexLock(&pCtx->m_Mutex);
    MApi_JPD_Value_Init(pCtx);
    JPEG_Init_ParseAddr(pCtx);
    CamOsMutexUnlock(&pCtx->m_Mutex);
    return 0;
}

MS_S32 MApi_JPD_Init(void)
{
    MDrv_NJPD_PowerOn();
    return TRUE;
}

MS_S32 MApi_JPD_Rst(JPD_Dev_t *pJpdDev)
{
    MDrv_NJPD_Rst(pJpdDev->u32DevId);
    MDrv_NJPD_W2_IMI_Enable(pJpdDev->u32DevId, FALSE);
    MDrv_NJPD_SetWRingBuf_ENABLE(pJpdDev->u32DevId, FALSE);
    return TRUE;
}

MS_S32 MApi_JPD_Exit(JPD_Ctx_t *pCtx)
{
    CamOsMutexLock(&pCtx->m_Mutex);
    pCtx->u8FrameRdy = FALSE;
    JPEG_free_all_blocks(pCtx);
    CamOsMutexUnlock(&pCtx->m_Mutex);
    return TRUE;
}

MS_S32 MApi_JPD_DecodeHdr_FirstStage(MS_S32 s32Marker, JPD_Ctx_t *pCtx)
{
    CamOsMutexLock(&pCtx->m_Mutex);

    MApi_JPD_Set_GCtx(pCtx, 0);

    if (!JPEG_locate_sof_marker(pCtx))
    {
        CamOsMutexUnlock(&pCtx->m_Mutex);
        return FALSE;
    }

    if (pCtx->bMHEG5)
    {
        if (pCtx->Error_code == E_JPEG_UNSUPPORTED_MARKER)
        {
            CamOsMutexUnlock(&pCtx->m_Mutex);
            return FALSE;
        }
    }

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        if (!JPEG_MEMORY_init_mempool((void *)((MS_U8 *)pCtx->stInternalBuf.pInternalBufVA + JPEG_DEFAULT_EXIF_SIZE),
                                      pCtx->stInternalBuf.u32InternalBufSize - JPEG_DEFAULT_EXIF_SIZE))
        {
            CamOsMutexUnlock(&pCtx->m_Mutex);
            return FALSE;
        }
    }

    if (pCtx->u8DecodeType == E_JPEG_TYPE_THUMBNAIL)
    {
        if (pCtx->stThumbnailInfo.bThumbnailFound)
        {
            pCtx->stThumbnailInfo.bThumbnailAccessMode = TRUE;
            JPEG_free_all_blocks(pCtx);

            if (!MApi_JPD_Value_Init(pCtx))
            {
                CamOsMutexUnlock(&pCtx->m_Mutex);
                return FALSE;
            }

            if (!JPEG_locate_sof_marker(pCtx))
            {
                CamOsMutexUnlock(&pCtx->m_Mutex);
                return FALSE;
            }

            if (pCtx->stHeadInfo.bProgressive_flag)
            {
                CamOsMutexUnlock(&pCtx->m_Mutex);
                return FALSE;
            }
        }
        else
        {
            CamOsMutexUnlock(&pCtx->m_Mutex);
            return FALSE;
        }
    }

    CamOsMutexUnlock(&pCtx->m_Mutex);
    return TRUE;
}

MS_S32 MApi_JPD_DecodeHdr_LastStage(MS_S32 s32Marker, JPD_Ctx_t *pCtx)
{
    CamOsMutexLock(&pCtx->m_Mutex);

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        JPEG_Get_ScaleInfo(pCtx);

        if (!JPEG_calc_block(pCtx))
        {
            CamOsMutexUnlock(&pCtx->m_Mutex);
            return FALSE;
        }

        if (!JPEG_init_progressive(pCtx))
        {
            CamOsMutexUnlock(&pCtx->m_Mutex);
            return FALSE;
        }
    }
    else
    {
        if (!JPEG_locate_sos_marker(pCtx))
        {
            CamOsMutexUnlock(&pCtx->m_Mutex);
            return FALSE;
        }

        MApi_JPD_DealHdrInfo(pCtx);
    }

    CamOsMutexUnlock(&pCtx->m_Mutex);
    return TRUE;
}

JPEG_Result MApi_JPD_Start_Decode(JPD_Ctx_t *pCtx)
{
    JPEG_Result retVal = E_JPEG_FAILED;

    CamOsMutexLock(&pCtx->m_Mutex);

    if (pCtx->stHeadInfo.bProgressive_flag)
    {
        retVal = JPEG_Progressive_Decode(pCtx);
    }
    else
    {
        MApi_JPD_WriteReg(pCtx);
        if (pCtx->Error_code == E_JPEG_NO_ERROR)
        {
            pCtx->u8FrameRdy = TRUE;
            retVal = E_JPEG_OKAY;
        }
        else
        {
            retVal = E_JPEG_FAILED;
        }
    }

    CamOsMutexUnlock(&pCtx->m_Mutex);
    return retVal;
}

static inline JPD_Status_Flag_e MApi_JPD_GetEventFlag(JPD_Ctx_t *pCtx)
{
    NJPD_Event reg_val;
    JPD_Status_Flag_e reg_val_org = E_JPD_EVENT_NONE;

    reg_val = (NJPD_Event)MDrv_NJPD_GetEventFlag(pCtx->pDev->u32DevId);

    if (reg_val & E_NJPD_EVENT_DEC_DONE)
    {
        if (MDrv_NJPD_IsNeedToPatch(E_NJPD_MIU_LAST_Z_PATCH))
        {
            NJPD_Status *pDrvStatus = MDrv_NJPD_GetStatus(pCtx->pDev->u32DevId);

            if (pDrvStatus->bIsrEnable == FALSE)
            {
                CamOsMsDelay(1);
            }
        }
        reg_val_org = E_JPD_EVENT_DONE;
    }

    if (reg_val
        & (E_NJPD_EVENT_MINICODE_ERR | E_NJPD_EVENT_INV_SCAN_ERR | E_NJPD_EVENT_RES_MARKER_ERR | E_NJPD_EVENT_RMID_ERR
           | E_NJPD_EVENT_END_IMAGE_ERR | E_NJPD_EVENT_DATA_LOSS_ERR | E_NJPD_EVENT_HUFF_TABLE_ERR))
    {
        reg_val_org = E_JPD_EVENT_NONE;
        JPEG_terminate(pCtx, E_JPEG_DECODE_ERROR);
        MDrv_NJPD_Debug(pCtx->pDev->u32DevId);
    }

    if (reg_val & E_NJPD_EVENT_MINICODE_ERR)
    {
        reg_val_org |= E_JPD_EVENT_ECS_ERROR;
    }
    if (reg_val & E_NJPD_EVENT_INV_SCAN_ERR)
    {
        reg_val_org |= E_JPD_EVENT_IS_ERROR;
    }
    if (reg_val & E_NJPD_EVENT_RES_MARKER_ERR)
    {
        reg_val_org |= E_JPD_EVENT_RST_ERROR;
    }
    if (reg_val & (E_NJPD_EVENT_RMID_ERR | E_NJPD_EVENT_END_IMAGE_ERR | E_NJPD_EVENT_DATA_LOSS_ERR | E_NJPD_EVENT_HUFF_TABLE_ERR))
    {
        reg_val_org |= E_JPD_EVENT_ECS_ERROR;
    }
    if (reg_val & E_NJPD_EVENT_MRC0_EMPTY)
    {
        reg_val_org |= E_JPD_EVENT_MRBL_DONE;
    }
    if (reg_val & E_NJPD_EVENT_MRC1_EMPTY)
    {
        reg_val_org |= E_JPD_EVENT_MRBH_DONE;
    }
    if (reg_val & E_NJPD_EVENT_WRITE_PROTECT)
    {
        reg_val_org |= E_JPD_EVENT_MWB_FULL;
    }

    return reg_val_org;
}

JPD_Status_e MApi_JPD_GetEventStatus(JPD_Ctx_t *pCtx)
{
    JPD_Status_Flag_e jpd_statusflag;

    CamOsMutexLock(&pCtx->m_Mutex);
    jpd_statusflag = MApi_JPD_GetEventFlag(pCtx);
    CamOsMutexUnlock(&pCtx->m_Mutex);

    if (!pCtx->u8FrameRdy)
    {
        return E_JPD_DECODE_STATUS_FAIL;
    }

    if (jpd_statusflag == (E_JPD_EVENT_DONE | E_JPD_EVENT_ERROR_MASK))
    {
        return E_JPD_DECODE_STATUS_FAIL;
    }
    else if (jpd_statusflag & E_JPD_EVENT_DONE)
    {
        return E_JPD_DECODE_STATUS_DONE;
    }
    else if (jpd_statusflag & E_JPD_EVENT_ERROR_MASK)
    {
        return E_JPD_DECODE_STATUS_ERROR;
    }
    else
    {
        return E_JPD_DECODE_STATUS_ING;
    }
}

MS_S32 MApi_JPD_DealHdrInfo(JPD_Ctx_t *pCtx)
{
    if (!JPEG_DealHdrInfo(pCtx))
    {
        return FALSE;
    }
    return TRUE;
}

static inline MS_S16 *JPEG_coeff_buf_getp(JPD_Ctx_t *pCtx, PJPEG_CoeffBuf cb, MS_U16 block_x, MS_U16 block_y)
{
    if ((block_x >= cb->u16Block_num_x) || (block_y >= cb->u16Block_num_y))
    {
        JPEG_terminate(pCtx, E_JPEG_ASSERTION_ERROR);
        return NULL;
    }

    return (MS_S16 *)(cb->pu8Data + block_x * cb->u16Block_size + block_y * (cb->u16Block_size * cb->u16Block_num_x));
}

static inline MS_BOOL JPEG_write_RLE(JPD_Ctx_t *pCtx, JPEG_SVLD *pVld, MS_BOOL bDecodeNow)
{
    MS_U8 *mrc_buffer = (MS_U8 *)pCtx->stInBufInfo.pInputBufVA1;
    MS_U16 status;
    MS_U32 start_time;

    memcpy((void *)(mrc_buffer + pCtx->stProgressiveInfo.u32RLEOffset), (void *)pVld, 4);
    g_JPDISR_STATUS = 0;
    pCtx->stProgressiveInfo.u32RLEOffset += 4;

    if ((pCtx->stInBufInfo.u32InputBufSize1 == pCtx->stProgressiveInfo.u32RLEOffset) || (TRUE == bDecodeNow))
    {
        MAsm_CPU_Sync();
        CamOsMemFlush(pCtx->stInBufInfo.pInputBufVA1, pCtx->stInBufInfo.u32InputBufSize1);

        if (pCtx->stDealInfo.bFirstRLE == TRUE)
        {
            if (!MApi_JPD_WriteReg(pCtx))
            {
                return FALSE;
            }
            pCtx->stDealInfo.bFirstRLE = FALSE;
        }

        MDrv_NJPD_SetEventFlag(pCtx->pDev->u32DevId, E_NJPD_EVENT_MRC0_EMPTY | E_NJPD_EVENT_MRC1_EMPTY);

        if (pCtx->stProgressiveInfo.u32RLEOffset <= pCtx->stInBufInfo.u32InputBufSize1 / 2)
        {
            if (TRUE == bDecodeNow)
            {
                MDrv_NJPD_ReadLastBuffer(pCtx->pDev->u32DevId);
            }
            MDrv_NJPD_SetMRC_Valid(pCtx->pDev->u32DevId, 0x08);
            CamOsUsDelay(100);
        }
        else
        {
            MDrv_NJPD_SetMRC_Valid(pCtx->pDev->u32DevId, 0x08);
            CamOsUsDelay(100);
            if (TRUE == bDecodeNow)
            {
                MDrv_NJPD_ReadLastBuffer(pCtx->pDev->u32DevId);
            }
            MDrv_NJPD_SetMRC_Valid(pCtx->pDev->u32DevId, 0x10);
        }

        if (bDecodeNow)
        {
            return TRUE;
        }

        start_time = 0;
        while (1)
        {
            status = g_JPDISR_STATUS;

            if (status & E_NJPD_EVENT_DEC_DONE)
            {
                if (MDrv_NJPD_IsNeedToPatch(E_NJPD_MIU_LAST_Z_PATCH))
                {
                    CamOsMsDelay(1);
                }
                break;
            }

            if ((status & E_NJPD_EVENT_MINICODE_ERR) || (status & E_NJPD_EVENT_INV_SCAN_ERR)
                || (status & E_NJPD_EVENT_RES_MARKER_ERR) || (status & E_NJPD_EVENT_RMID_ERR))
            {
                MDrv_NJPD_Rst(pCtx->pDev->u32DevId);
                JPEG_terminate(pCtx, E_JPEG_JPD_DECODE_ERROR);
                return FALSE;
            }

            if ((status & E_NJPD_EVENT_MRC0_EMPTY) && (status & E_NJPD_EVENT_MRC1_EMPTY))
            {
                break;
            }

            if (start_time++ > JPD_WRITE_RLE_TIMEOUT)
            {
                MDrv_NJPD_Rst(pCtx->pDev->u32DevId);
                JPEG_terminate(pCtx, E_JPEG_JPD_DECODE_ERROR);
                return FALSE;
            }
        }

        g_JPDISR_STATUS = 0;
        pCtx->stProgressiveInfo.u32RLEOffset = 0;
    }

    return TRUE;
}

static inline MS_BOOL JPEG_do_RLE(JPD_Ctx_t *pCtx, MS_S16 *p, MS_BOOL eop, MS_U8 comp_id, MS_BOOL BlockInRange)
{
    JPEG_SVLD my_vld;
    MS_U8 counter;
    MS_S16 value;
    MS_U16 run;
    MS_U8 cur_blk;
    MS_S16 predictor;

    if (comp_id == 0)
    {
        cur_blk = 1;
    }
    else if (comp_id == 1)
    {
        cur_blk = 3;
    }
    else
    {
        cur_blk = 2;
    }

    predictor = pCtx->stDealInfo.s16dc_predicotr[cur_blk - 1];

    run = 0;
    my_vld.byte0 = my_vld.byte1 = my_vld.byte2 = my_vld.byte3 = 0;

    value = p[0] - predictor;
    my_vld.data = value;
    my_vld.run = 8;

    if (JPEG_write_RLE(pCtx, &my_vld, FALSE) == FALSE)
    {
        return FALSE;
    }
    my_vld.byte0 = my_vld.byte1 = my_vld.byte2 = my_vld.byte3 = 0;

    for (counter = 1; counter < 64; counter++)
    {
        if (p[counter] == 0)
        {
            run++;
        }
        else
        {
            while (run > 15)
            {
                my_vld.data = 0;
                my_vld.run = 15;
                if (JPEG_write_RLE(pCtx, &my_vld, FALSE) == FALSE)
                {
                    return FALSE;
                }
                my_vld.byte0 = my_vld.byte1 = my_vld.byte2 = my_vld.byte3 = 0;
                run -= 16;
            }

            my_vld.data = p[counter];
            my_vld.run = run;

            if (counter == 63 && eop && p[63] != 0)
            {
                if (JPEG_write_RLE(pCtx, &my_vld, TRUE) == FALSE)
                {
                    return FALSE;
                }

                pCtx->stDealInfo.s16dc_predicotr[cur_blk - 1] = p[0];
                return TRUE;
            }
            else
            {
                if (JPEG_write_RLE(pCtx, &my_vld, FALSE) == FALSE)
                {
                    return FALSE;
                }
            }

            my_vld.byte0 = my_vld.byte1 = my_vld.byte2 = my_vld.byte3 = 0;
            run = 0;
        }
    }

    counter = 63;

    if (p[counter] == 0)
    {
        my_vld.data = 0;
        my_vld.run = 0;
        my_vld.EOB = 1;
        if (JPEG_write_RLE(pCtx, &my_vld, eop ? TRUE : FALSE) == FALSE)
        {
            return FALSE;
        }
    }

    pCtx->stDealInfo.s16dc_predicotr[cur_blk - 1] = p[0];
    return TRUE;
}

MS_BOOL JPEG_load_next_row(JPD_Ctx_t *pCtx)
{
    MS_S16 p[64];
    MS_BOOL EOF_Flag = FALSE;
    MS_U16 mcu_row, mcu_block;
    MS_U8 component_num, component_id;
    MS_U16 block_x_mcu[JPEG_MAXCOMPONENTS];

    memset(block_x_mcu, 0, sizeof(block_x_mcu));

    for (mcu_row = 0; mcu_row < pCtx->stDealInfo.u16Mcus_per_row; mcu_row++)
    {
        MS_U16 block_x_mcu_ofs = 0, block_y_mcu_ofs = 0;

        for (mcu_block = 0; mcu_block < pCtx->stDealInfo.u8Blocks_per_mcu; mcu_block++)
        {
            MS_S16 *pAC;
            MS_S16 *pDC;
            MS_U8 u8i;

            component_id = pCtx->stDealInfo.u8Mcu_org[mcu_block];

            pAC = JPEG_coeff_buf_getp(pCtx, pCtx->stProgressiveInfo.AC_Coeffs[component_id],
                                      block_x_mcu[component_id] + block_x_mcu_ofs,
                                      pCtx->stProgressiveInfo.u32Block_y_mcu[component_id] + block_y_mcu_ofs);
            if (pAC == NULL)
            {
                return FALSE;
            }

            pDC = JPEG_coeff_buf_getp(pCtx, pCtx->stProgressiveInfo.DC_Coeffs[component_id],
                                      block_x_mcu[component_id] + block_x_mcu_ofs,
                                      pCtx->stProgressiveInfo.u32Block_y_mcu[component_id] + block_y_mcu_ofs);
            if (pDC == NULL)
            {
                return FALSE;
            }

            p[0] = pDC[0];
            for (u8i = 1; u8i < 64; u8i++)
            {
                p[u8i] = pAC[u8i];
            }

            if (pCtx->stDealInfo.Progressive_ROI_flag == FALSE)
            {
                if ((mcu_block == (pCtx->stDealInfo.u8Blocks_per_mcu - 1))
                    && (mcu_row == (pCtx->stDealInfo.u16Mcus_per_row - 1))
                    && (pCtx->u16Total_lines_left == pCtx->stDealInfo.gu8Max_mcu_y_size))
                {
                    if (!JPEG_do_RLE(pCtx, p, TRUE, component_id, TRUE))
                    {
                        return FALSE;
                    }
                }
                else
                {
                    if (!JPEG_do_RLE(pCtx, p, FALSE, component_id, TRUE))
                    {
                        return FALSE;
                    }
                }
            }
            else
            {
                if (pCtx->u16Total_lines_left == pCtx->stDealInfo.gu8Max_mcu_y_size)
                {
                    if ((mcu_block == (pCtx->stDealInfo.u8Blocks_per_mcu - 1))
                        && ((mcu_row + 2) * pCtx->stDealInfo.gu8Max_mcu_x_size > pCtx->stDealInfo.ROI_width))
                    {
                        if (!EOF_Flag)
                        {
                            if (!JPEG_do_RLE(pCtx, p, TRUE, component_id, TRUE))
                            {
                                return FALSE;
                            }
                        }
                        EOF_Flag = TRUE;
                    }
                    else
                    {
                        if (!JPEG_do_RLE(pCtx, p, FALSE, component_id, TRUE))
                        {
                            return FALSE;
                        }
                    }
                }
                else
                {
                    if ((mcu_row + 1) * pCtx->stDealInfo.gu8Max_mcu_x_size > pCtx->stDealInfo.ROI_width)
                    {
                    }
                    else
                    {
                        if (!JPEG_do_RLE(pCtx, p, FALSE, component_id, TRUE))
                        {
                            return FALSE;
                        }
                    }
                }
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
    }

    if (pCtx->stHeadInfo.u8Comps_in_scan == 1)
    {
        pCtx->stProgressiveInfo.u32Block_y_mcu[pCtx->stHeadInfo.u8Comp_list[0]]++;
    }
    else
    {
        for (component_num = 0; component_num < pCtx->stHeadInfo.u8Comps_in_scan; component_num++)
        {
            component_id = pCtx->stHeadInfo.u8Comp_list[component_num];
            pCtx->stProgressiveInfo.u32Block_y_mcu[component_id] += pCtx->stHeadInfo.u8Comp_v_samp[component_id];
        }
    }

    return TRUE;
}

static inline JPEG_Result JPEG_Progressive_Decode(JPD_Ctx_t *pCtx)
{
    if (pCtx->u16Total_lines_left == 0)
    {
        return E_JPEG_OKAY;
    }

    if (JPEG_load_next_row(pCtx) == FALSE)
    {
        return E_JPEG_FAILED;
    }

    pCtx->u16Total_lines_left -= pCtx->stDealInfo.gu8Max_mcu_y_size;

    return E_JPEG_DONE;
}

inline void MAsm_CPU_Sync(void)
{
    __asm__ __volatile__("dsb sy" : : : "memory");
}
