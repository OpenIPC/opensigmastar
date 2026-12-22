#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../../../isp/common/drv_ms_isp_general.h"
#include "../../inc/common/dbg_id.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../../../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../drv/pub/mi_isp_3a_datatype.h"
#include "../../../../drv/pub/isp_3a_if.h"
#include "../../pub/mi_isp_iq_datatype.h"
#include "../../inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/iq_api.h"
#include "../../inc/camalgo/iq_shadow.h"

#define IQ_IDX(BLK, TAG) ((TAG) - DBG_IQ_##BLK##_START - 1)
#define IQ_NUM(BLK) (DBG_IQ_##BLK##_END - DBG_IQ_##BLK##_START - 1)
#define IQ_PTR(cfg, BLK, TAG) ((cfg).data + iq_##BLK##_offset[IQ_IDX(BLK, TAG)])
#define IQ_U8(cfg, BLK, TAG) ((MS_U8 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_U16(cfg, BLK, TAG) ((MS_U16 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_ITP(handle, BLK) IQ_U8((handle)->iq_interp.interEn, ITP, DBG_IQ_ITP_##BLK)

#define IQ_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define IQ_CLIP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

#define IQ_PARSE_PARA(BLK) \
    { \
        int i; \
        for (i = 0; i < IQ_NUM(BLK); i++) \
            IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_##BLK##_START + 1 + i, handle->pCfgdata, handle->iq.IQ_##BLK[0].data + iq_##BLK##_offset[i], sizeof(IQ_##BLK##_CFG)); \
    }

#define IQ_CHECK_ITP(BLK) \
    { \
        int i; \
        MS_U8 ITP_size; \
        MS_U8 IP_size; \
        iq_cfg_info info; \
        MS_U8 *doInter; \
        cfg_getcfg_info_byenum(handle->IqDbgBuf, DBG_IQ_ITP_##BLK, NULL, &info); \
        ITP_size = info.col - 1; \
        IP_size = IQ_NUM(BLK); \
        if (ITP_size != IP_size) \
            CamOsPrintf("[%s] ITP size mismatch!! ENU ID = %d, ITP size = %d, IP size = %d \n", __FUNCTION__, ENU_##BLK, ITP_size, IP_size); \
        for (i = DBG_IQ_##BLK##_START; i <= DBG_IQ_##BLK##_END; i++) \
            handle->doIPInterp[i] = IQ_OFF; \
        doInter = IQ_ITP(handle, BLK); \
        if (doInter[0] == 1) \
            for (i = 0; i < IP_size; i++) \
                handle->doIPInterp[DBG_IQ_##BLK##_START + 1 + i] = doInter[i + 1]; \
    }

#define IQ_INTER_PARA(pData, BLK, g, gL, gR, pDataL, pDataR) \
    for (k = 0; k < ItemNo; k++) \
    { \
        cfg_getcfg_info_byenum(handle->IqDbgBuf, ItemS + k, NULL, &info); \
        for (j = 0; j < info.col; j++) \
        { \
            type = IQ_PARAMETER_TYPE(info.type); \
            offset = type * j + iq_##BLK##_offset[k]; \
            if (type == 4) \
                *(MS_U32 *)(pData + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U32 *)(pDataL + offset), *(MS_U32 *)(pDataR + offset)); \
            else if (type == 2) \
                *(MS_U16 *)(pData + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U16 *)(pDataL + offset), *(MS_U16 *)(pDataR + offset)); \
            else \
                *(MS_U8 *)(pData + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U8 *)(pDataL + offset), *(MS_U8 *)(pDataR + offset)); \
        } \
    }

#define IQ_SET_PARA_ONE(BLK, mod) \
    { \
        MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_##BLK); \
        if (mod == IQ_OP_STOP) \
            return -1; \
        if (mod == IQ_OP_TUN) \
        { \
            IQ_PARSE_PARA(BLK) \
            IQ_CHECK_ITP(BLK) \
        } \
        if (mod == IQ_OP_API20) \
            handle->iq_sub.IQ_##BLK = handle->iq_api20.IQ_##BLK[0]; \
        else \
            handle->iq_sub.IQ_##BLK = handle->iq.IQ_##BLK[0]; \
        IQ_DoEffect(handle, ENU_##BLK); \
        IQ_Patch_##BLK(handle); \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
        (void)parashow; \
    }

#define IQ_SET_PARA_ISO(BLK, isoind, mod) \
    { \
        MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_##BLK); \
        if (mod == IQ_OP_STOP) \
            return -1; \
        if (mod == IQ_OP_TUN) \
        { \
            IQ_PARSE_PARA(BLK) \
            IQ_CHECK_ITP(BLK) \
        } \
        { \
            iq_cfg_info info; \
            int ItemS = DBG_IQ_##BLK##_START + 1; \
            int ItemNo = IQ_NUM(BLK); \
            int type; \
            int j; \
            int k; \
            MS_U32 offset; \
            int indL = (isoind == 0) ? 0 : isoind - 1; \
            MS_U32 gL = handle->iq_info3a.GainTbl[indL]; \
            MS_U32 g = handle->iq_info3a.iq_step_now; \
            MS_U32 gR = handle->iq_info3a.GainTbl[isoind]; \
            MS_U8 *pDataL; \
            MS_U8 *pDataR; \
            if (mod == IQ_OP_API20) \
            { \
                pDataL = handle->iq_api20.IQ_##BLK[indL].data; \
                pDataR = handle->iq_api20.IQ_##BLK[isoind].data; \
            } \
            else \
            { \
                pDataL = handle->iq.IQ_##BLK[indL].data; \
                pDataR = handle->iq.IQ_##BLK[isoind].data; \
            } \
            IQ_INTER_PARA(handle->iq_sub.IQ_##BLK.data, BLK, g, gL, gR, pDataL, pDataR) \
        } \
        IQ_DoEffect(handle, ENU_##BLK); \
        IQ_Patch_##BLK(handle); \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
        (void)parashow; \
    }

#define IQ_SET_PARA_CCT(BLK, mod) \
    { \
        MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_##BLK); \
        if (mod == IQ_OP_STOP) \
            return -1; \
        if (mod == IQ_OP_TUN) \
        { \
            IQ_PARSE_PARA(BLK) \
            IQ_CHECK_ITP(BLK) \
        } \
        if (IQ_ITP(handle, BLK)[0] == 1) \
        { \
            iq_cfg_info info; \
            int ItemS = DBG_IQ_##BLK##_START + 1; \
            int ItemNo = IQ_NUM(BLK); \
            int type; \
            int j; \
            int k; \
            MS_U32 offset; \
            MS_U32 cct_alsc = handle->iq_info3a.cct_now; \
            MS_U8 cctind; \
            int indL; \
            MS_U32 gL; \
            MS_U32 g; \
            MS_U32 gR; \
            MS_U8 *pDataL; \
            MS_U8 *pDataR; \
            if (cct_alsc <= handle->iq_info3a.cct_thr_alsc[0]) \
                cctind = 0; \
            else if (cct_alsc <= handle->iq_info3a.cct_thr_alsc[1]) \
                cctind = 1; \
            else \
                cctind = 2; \
            indL = (cctind == 0) ? 0 : cctind - 1; \
            gL = handle->iq_info3a.cct_thr_alsc[indL]; \
            g = cct_alsc; \
            gR = handle->iq_info3a.cct_thr_alsc[cctind]; \
            if (mod == IQ_OP_API20) \
            { \
                pDataL = handle->iq_api20.IQ_##BLK[indL].data; \
                pDataR = handle->iq_api20.IQ_##BLK[cctind].data; \
            } \
            else \
            { \
                pDataL = handle->iq.IQ_##BLK[indL].data; \
                pDataR = handle->iq.IQ_##BLK[cctind].data; \
            } \
            IQ_INTER_PARA(handle->iq_sub.IQ_##BLK.data, BLK, g, gL, gR, pDataL, pDataR) \
        } \
        else if (mod == IQ_OP_API20) \
            handle->iq_sub.IQ_##BLK = handle->iq_api20.IQ_##BLK[handle->iq_info3a.cct_ind_alsc_now]; \
        else \
            handle->iq_sub.IQ_##BLK = handle->iq.IQ_##BLK[handle->iq_info3a.cct_ind_alsc_now]; \
        IQ_DoEffect(handle, ENU_##BLK); \
        IQ_Patch_##BLK(handle); \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
        (void)parashow; \
    }


inline int IQ_Get_cfgcnt(int tag)
{
    int cnt;

    if ((tag > DBG_VERSION_START && tag < DBG_VERSION_END) ||
        (tag > DBG_IQ_INIT_START && tag < DBG_IQ_INIT_END) ||
        (tag > DBG_IQ_DECOMP_START && tag < DBG_IQ_DECOMP_END) ||
        (tag > DBG_IQ_GAMA_16to12_START && tag < DBG_IQ_GAMA_16to12_END) ||
        (tag > DBG_IQ_SDC_START && tag < DBG_IQ_SDC_END) ||
        (tag > DBG_IQ_R2Y_START && tag < DBG_IQ_R2Y_END) ||
        (tag > DBG_IQ_COLORTRANS_START && tag < DBG_IQ_COLORTRANS_END) ||
        (tag > DBG_IQ_ITP_START && tag < DBG_IQ_ITP_END))
    {
        cnt = 1;
    }
    else if ((tag > DBG_IQ_LSC_START && tag < DBG_IQ_LSC_END) ||
             (tag > DBG_IQ_ALSC_START && tag < DBG_IQ_ALSC_END))
    {
        cnt = 3;
    }
    else
    {
        cnt = 16;
    }

    return cnt;
}

void IQ_Get_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, MS_U8 *src, void *dst, int offset)
{
    int i;
    int cnt;
    iq_cfg_info info;

    cfg_getcfg_info_byenum(iq_dbg, tag, src, &info);
    cfg_getcfgbyenum_ptr(iq_dbg, tag, (void **)&src);
    cnt = IQ_Get_cfgcnt(tag);

    switch (info.type)
    {
        case 0:
        case 1:
            for (i = 0; i < cnt; i++)
            {
                *(MS_U8 *)dst = *src;
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 2:
        case 3:
            for (i = 0; i < cnt; i++)
            {
                *(MS_U16 *)dst = *(MS_U16 *)src;
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 4:
        case 5:
            for (i = 0; i < cnt; i++)
            {
                *(MS_U32 *)dst = *(MS_U32 *)src;
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 8:
        case 9:
            for (i = 0; i < cnt; i++)
            {
                memcpy(dst, src, info.col);
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 10:
        case 11:
            for (i = 0; i < cnt; i++)
            {
                memcpy(dst, src, info.col * 2);
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 12:
        case 13:
            for (i = 0; i < cnt; i++)
            {
                memcpy(dst, src, info.col * 4);
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 15:
        case 16:
            for (i = 0; i < cnt; i++)
            {
                memcpy(dst, src + info.col * i, info.col);
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 17:
        case 18:
            for (i = 0; i < cnt; i++)
            {
                memcpy(dst, src + info.col * 2 * i, info.col * 2);
                dst = (MS_U8 *)dst + offset;
            }
            break;
        case 19:
        case 20:
            for (i = 0; i < cnt; i++)
            {
                memcpy(dst, src + info.col * 4 * i, info.col * 4);
                dst = (MS_U8 *)dst + offset;
            }
            break;
        default:
            break;
    }
}

void IQ_Set_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, void *src, MS_U8 *dst, int offset)
{
    int i;
    iq_cfg_info info;

    cfg_getcfg_info_byenum(iq_dbg, tag, src, &info);

    switch (info.type)
    {
        case 0:
        case 1:
            *dst = *(MS_U8 *)src;
            break;
        case 2:
        case 3:
            *(MS_U16 *)dst = *(MS_U16 *)src;
            break;
        case 4:
        case 5:
            *(MS_U32 *)dst = *(MS_U32 *)src;
            break;
        case 8:
        case 9:
            memcpy(dst, src, info.col);
            break;
        case 10:
        case 11:
            memcpy(dst, src, info.col * 2);
            break;
        case 12:
        case 13:
            memcpy(dst, src, info.col * 4);
            break;
        case 15:
        case 16:
            for (i = 0; i < 16; i++)
            {
                memcpy(dst + info.col * i, src, info.col);
                src = (MS_U8 *)src + offset;
            }
            break;
        case 17:
        case 18:
            for (i = 0; i < 16; i++)
            {
                memcpy((MS_U16 *)dst + info.col * 2 * i, src, info.col * 2);
                src = (MS_U8 *)src + offset;
            }
            break;
        case 19:
        case 20:
            for (i = 0; i < 16; i++)
            {
                memcpy((MS_U32 *)dst + info.col * 4 * i, src, info.col * 4);
                src = (MS_U8 *)src + offset;
            }
            break;
        default:
            break;
    }

    cfg_setcfgbyenum(iq_dbg, tag, dst);
}

inline int IQ_CFG_Print(iq_handle_t *handle, MS_U8 blkid, MS_U8 isoind, MS_U8 paralev, MS_U8 mode)
{
    return 0;
}

inline int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int j;
    MS_U8 u8UVbyUV;
    MS_U8 u8Level;

    if (handle->IQAPI20.EFFECT.bEnable != SS_TRUE)
        return 0;

    switch (handle->IQAPI20.EFFECT.eStyle)
    {
        case eEFFECT_Vivid:
            if (id == ENU_ADJUV)
            {
                u8Level = IQ_MIN(handle->IQAPI20.EFFECT.u8Level, 100);
                for (j = 0; j < 6; j++)
                {
                    u8UVbyUV = IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_U_BY_UV_TBL_Y)[j];
                    if (j < 3)
                        u8UVbyUV = u8UVbyUV + u8Level * (255 - u8UVbyUV) / 100;
                    else if (j == 4)
                        u8UVbyUV = u8UVbyUV + u8Level * (((u8UVbyUV + 255) >> 1) - u8UVbyUV) / 100;
                    IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_U_BY_UV_TBL_Y)[j] = u8UVbyUV;
                    IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_V_BY_UV_TBL_Y)[j] = u8UVbyUV;
                }
                IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_UV_BY_Y_EN)[0] = 1;
            }
            break;
        case eEFFECT_Pale:
            if (id == ENU_ADJUV)
            {
                u8Level = IQ_MIN(handle->IQAPI20.EFFECT.u8Level, 100);
                for (j = 0; j < 6; j++)
                {
                    u8UVbyUV = IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_U_BY_UV_TBL_Y)[j];
                    if (j > 3)
                        u8UVbyUV = u8UVbyUV + u8Level * (0 - u8UVbyUV) / 100;
                    else if (j == 3)
                        u8UVbyUV = u8UVbyUV + u8Level * ((u8UVbyUV >> 1) - u8UVbyUV) / 100;
                    IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_U_BY_UV_TBL_Y)[j] = u8UVbyUV;
                    IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_V_BY_UV_TBL_Y)[j] = u8UVbyUV;
                }
                IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_UV_BY_Y_EN)[0] = 1;
            }
            break;
        case eEFFECT_Sepia:
            if (id == ENU_YCUVM10)
            {
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[1] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[2] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_YC10_EN)[0] = 1;
            }
            else if (id == ENU_COLORTRANS)
            {
                IQ_U16(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_U_OFFSET)[0] = 1890;
                IQ_U16(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_V_OFFSET)[0] = 100;
                IQ_U8(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_MIX_EN)[0] = 1;
                IQ_U8(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_PREOFFSET)[0] = 1;
            }
            break;
        case eEFFECT_BlackWhite:
            if (id == ENU_YCUVM10)
            {
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[1] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[2] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_YC10_EN)[0] = 1;
            }
            break;
        case eEFFECT_Emboss:
            if (id == ENU_YEE)
            {
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_EE_DBG_EN)[0] = 1;
                for (j = 0; j < 9; j++)
                {
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_LABELE_WEISTR)[j] = 256;
                    IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_SCALE_P)[j] = 160;
                    IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[j] = 160;
                }
                for (j = 0; j < 3; j++)
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_HIGH_DIR)[j] = 0;
                for (j = 0; j < 16; j++)
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_MID_DIR_MOT)[j] = 0;
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_DIR_GAIN_ML)[0] = 60;
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_COR1_DIR_ML)[0] = 0;
                IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_OVERSHOOT_TH)[0] = 200;
                IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_UNDERSHOOT_TH)[0] = 200;
            }
            else if (id == ENU_COLORTRANS)
            {
                IQ_U8(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_MIX_EN)[0] = 1;
                IQ_U16(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_Y_OFFSET)[0] = 400;
            }
            break;
        case eEFFECT_Negative:
            if (id == ENU_GAMA_C2A_ISP)
            {
                for (j = 0; j < 256; j++)
                {
                    IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_R)[j] = IQ_MAX(1023 - IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_R)[j], 0);
                    IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_G)[j] = IQ_MAX(1023 - IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_G)[j], 0);
                    IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_B)[j] = IQ_MAX(1023 - IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_B)[j], 0);
                }
            }
            break;
        case eEFFECT_Sketch:
            if (id == ENU_YEE)
            {
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_EE_DBG_EN)[0] = 1;
                for (j = 0; j < 9; j++)
                {
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_LABELE_WEISTR)[j] = 0;
                    IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_SCALE_P)[j] = 160;
                    IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[j] = 160;
                }
                for (j = 0; j < 3; j++)
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_HIGH_ALL)[j] = 256;
                for (j = 0; j < 16; j++)
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_HIGH_ALL_MOT)[j] = 256;
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_ALL_GAIN_H)[0] = 80;
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_COR1_ALL_H)[0] = 0;
                IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_OVERSHOOT_TH)[0] = 200;
                IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_UNDERSHOOT_TH)[0] = 200;
            }
            else if (id == ENU_COLORTRANS)
            {
                IQ_U8(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_MIX_EN)[0] = 1;
                IQ_U16(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_Y_OFFSET)[0] = 400;
            }
            break;
        case eEFFECT_Oil:
            if (id == ENU_SpikeNR)
            {
                IQ_U8(iq_sub->IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] = 15;
                for (j = 0; j < 5; j++)
                    IQ_U16(iq_sub->IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_BLEND_OUT)[j] = 2047;
            }
            else if (id == ENU_GNR)
            {
                IQ_U16(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_NRSTR)[0] = 256;
                IQ_U16(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_NRSTR)[1] = 256;
                for (j = 0; j < 16; j++)
                    IQ_U16(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_EDGT)[j] = 0;
            }
            else if (id == ENU_YEE)
            {
                for (j = 0; j < 9; j++)
                {
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_LABELE_WEISTR)[j] = 256;
                    IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[j] = 128;
                }
                for (j = 0; j < 3; j++)
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_HIGH_DIR)[j] = 0;
                for (j = 0; j < 16; j++)
                    IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_MID_DIR_MOT)[j] = 0;
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_DIR_GAIN_ML)[0] = 127;
                IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_COR1_DIR_ML)[0] = 0;
                IQ_U16(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_UNDERSHOOT_TH)[0] = 500;
            }
            else if (id == ENU_YCUVM10)
            {
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = 64;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[1] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[2] = 0;
                IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = 64;
            }
            break;
        default:
            break;
    }

    return 0;
}

inline MS_U32 IQ_DOINTER_TEMP(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue)
{
    MS_U32 ret;

    if (handle->IQAPI20.TEMP.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.TEMP.enOpType == SS_OP_TYP_AUTO)
        {
            ret = IQ_para_inter(0, 1, handle->IqInput->nChipTemp << 24,
                                handle->IQAPI20.TEMP.u8TemperatureLut[handle->ChipTemp_ind_L] << 24,
                                handle->IQAPI20.TEMP.u8TemperatureLut[handle->ChipTemp_ind_now] << 24,
                                AutoValL, AutoValR);
        }
        else
        {
            ret = ManualVal;
        }
    }
    else
    {
        ret = DefaultValue;
    }

    return ret;
}

MS_U32 IQ_CCM_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_S32 out;
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x1000) ? (MS_S32)(yinR - 0x2000) : (MS_S32)yinR;
    yinL2 = (yinL > 0x1000) ? (MS_S32)(yinL - 0x2000) : (MS_S32)yinL;

    if (showMSG == 1)
    {
        CamOsPrintf("\n//******[%s do: %u](S)******//\n", __FUNCTION__, doInter);
        CamOsPrintf("//** x = %u->%u->%u\n", xinL, xin, xinR);
        CamOsPrintf("//** y = %u->X->%u\n", yinL2, yinR2);
    }

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        out2 = yinR;
    }
    else if (xin < xinL)
    {
        out2 = yinL;
    }
    else
    {
        out = (MS_S32)((xin - xinL) * (yinR2 - yinL2)) / (MS_S32)(xinR - xinL) + yinL2;
        if (out < 0)
            out = out + 0x2000;
        out2 = out;
    }

    if (showMSG == 1)
    {
        CamOsPrintf("//** y = %u->%u->%u\n", yinL, out2, yinR);
        CamOsPrintf("//******[%s](E)******//\n\n", __FUNCTION__);
    }

    return out2;
}

MS_BOOL IQ_CCM_multiplier(u16 *CcmL, u16 *CcmR, u16 *CcmOut)
{
    MS_S32 CcmL2[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_S32 CcmR2[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_S32 CcmOut2[9];
    int i;

    for (i = 0; i < 9; i++)
    {
        CcmL2[i] = (CcmL[i] > 0x1000) ? (CcmL[i] - 0x2000) : CcmL[i];
        CcmR2[i] = (CcmR[i] > 0x1000) ? (CcmR[i] - 0x2000) : CcmR[i];
    }

    CcmOut2[0] = (CcmL2[0] * CcmR2[0] + CcmL2[1] * CcmR2[3] + CcmL2[2] * CcmR2[6]) / 1024;
    CcmOut2[1] = (CcmL2[0] * CcmR2[1] + CcmL2[1] * CcmR2[4] + CcmL2[2] * CcmR2[7]) / 1024;
    CcmOut2[2] = 1024 - (CcmOut2[0] + CcmOut2[1]);
    CcmOut2[3] = (CcmL2[3] * CcmR2[0] + CcmL2[4] * CcmR2[3] + CcmL2[5] * CcmR2[6]) / 1024;
    CcmOut2[4] = (CcmL2[3] * CcmR2[1] + CcmL2[4] * CcmR2[4] + CcmL2[5] * CcmR2[7]) / 1024;
    CcmOut2[5] = 1024 - (CcmOut2[3] + CcmOut2[4]);
    CcmOut2[8] = (CcmL2[6] * CcmR2[2] + CcmL2[7] * CcmR2[5] + CcmL2[8] * CcmR2[8]) / 1024;
    CcmOut2[7] = (CcmL2[6] * CcmR2[1] + CcmL2[7] * CcmR2[4] + CcmL2[8] * CcmR2[7]) / 1024;
    CcmOut2[6] = 1024 - (CcmOut2[8] + CcmOut2[7]);

    for (i = 0; i < 9; i++)
    {
        if (CcmOut2[i] < 0)
            CcmOut2[i] = CcmOut2[i] + 0x2000;
        CcmOut[i] = CcmOut2[i];
    }

    return 0;
}

int IQ_CCM_SaturctionCalc(IQ_CCM_CFG *ccm, MS_U16 *sat, MS_BOOL doCT)
{
    MS_S32 w[9] = {316, 624, 84, 316, 624, 84, 316, 624, 84};
    MS_S32 w2[9] = {316, 316, 316, 624, 624, 624, 84, 84, 84};
    MS_S32 SatW[9] = {0};
    MS_U16 sat2[3];
    MS_U16 CMNew1[9] = {0};
    MS_S16 CMNew2[9] = {0};
    MS_S16 CMNew3[9] = {0};
    MS_S32 CMinF;
    MS_U16 CheckSum;
    MS_U16 *pD;
    MS_U32 coeftemp;
    MS_U16 satin;
    MS_U32 newsat;
    MS_U16 colsum;
    MS_U32 newsat_base;
    MS_U8 i;

    pD = IQ_U16(*ccm, CCM, DBG_IQ_CCM_COEFF);
    sat2[0] = sat[0];
    sat2[1] = sat[1];
    sat2[2] = sat[2];

    coeftemp = IQ_MAX(IQ_MAX(pD[0], pD[4]), pD[8]);
    satin = IQ_MAX(IQ_MAX(sat[0], sat[1]), sat[2]);

    newsat_base = (0x800000 / coeftemp) * 256 / 2048;

    if (satin > newsat_base)
    {
        sat2[0] = sat2[1] = sat2[2] = newsat_base;
        CamOsPrintf("[IQ WARNING] CCM primary coef overflow (4095), and it will be normalized to max!!!!\n");
    }

    for (i = 0; i < 9; i++)
        CMNew1[i] = pD[i];

    if (doCT == 1)
        for (i = 0; i < 9; i++)
            w[i] = w2[i];

    for (i = 0; i < 9; i++)
    {
        if (i > 5)
        {
            newsat = (sat2[2] * 100) >> 8;
            if (i == 8)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }
        else if (i > 2)
        {
            newsat = (sat2[1] * 100) >> 8;
            if (i == 4)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }
        else
        {
            newsat = (sat2[0] * 100) >> 8;
            if (i == 0)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }

        CMNew2[i] = (CMNew1[i] > 4096) ? (CMNew1[i] - 8192) : CMNew1[i];
    }

    if (doCT == 0)
    {
        for (i = 0; i < 3; i++)
        {
            colsum = SatW[i * 3] + SatW[i * 3 + 1] + SatW[i * 3 + 2];
            if (colsum < 100)
                SatW[i * 4] = SatW[i * 4] + (100 - colsum);
            else if (colsum > 100)
                SatW[i * 4] = SatW[i * 4] - (colsum - 100);
        }
    }

    for (i = 0; i < 9; i++)
    {
        if (doCT == 0)
        {
            if (i > 5)
                CMinF = SatW[6] * CMNew2[i - 6] + SatW[7] * CMNew2[i - 3] + SatW[8] * CMNew2[i];
            else if (i > 2)
                CMinF = SatW[3] * CMNew2[i - 3] + SatW[4] * CMNew2[i] + SatW[5] * CMNew2[i + 3];
            else
                CMinF = SatW[0] * CMNew2[i] + SatW[1] * CMNew2[i + 3] + SatW[2] * CMNew2[i + 6];
        }
        else
        {
            if (i > 5)
                CMinF = SatW[2] * CMNew2[i - 6] + SatW[5] * CMNew2[i - 3] + SatW[8] * CMNew2[i];
            else if (i > 2)
                CMinF = SatW[1] * CMNew2[i - 3] + SatW[4] * CMNew2[i] + SatW[7] * CMNew2[i + 3];
            else
                CMinF = SatW[0] * CMNew2[i] + SatW[3] * CMNew2[i + 3] + SatW[6] * CMNew2[i + 6];
        }

        CMinF = CMinF / 100;
        CMNew3[i] = CMinF;
    }

    if (doCT == 0)
    {
        for (i = 0; i < 3; i++)
        {
            CheckSum = CMNew3[i * 3] + CMNew3[i * 3 + 1] + CMNew3[i * 3 + 2];
            if (CheckSum < 1024)
                CMNew3[i * 4] = CMNew3[i * 4] + (1024 - CheckSum);
            else if (CheckSum > 1024)
                CMNew3[i * 4] = CMNew3[i * 4] - (CheckSum - 1024);
        }
    }

    if (CMNew3[0] > 4095)
    {
        CMNew3[0] = 4095;
    }

    if (CMNew3[4] > 4095)
    {
        CMNew3[4] = 4095;
    }

    if (CMNew3[8] > 4095)
    {
        CMNew3[8] = 4095;
    }

    for (i = 0; i < 9; i++)
    {
        if (CMNew3[i] < 0)
            CMNew3[i] = CMNew3[i] + 8192;
        pD[i] = CMNew3[i];
    }

    return 0;
}

int IQ_PARSE_CCM(iq_handle_t *handle, MS_U8 mode)
{
    int i;
    int j;
    int offset;
    MS_U16 *pD;
    MS_U8 *src = handle->pCfgdata;
    MS_U16 sumThr = 0;
    MS_U16 default_cct_thr[16] = {2500, 3000, 5000};

    for (i = DBG_IQ_CCM_START + 1; i < DBG_IQ_CCM_END; i++)
    {
        offset = iq_CCM_offset[i - DBG_IQ_CCM_START - 1];
        IQ_Get_cfgdata(handle->IqDbgBuf, i, src, handle->iq.IQ_CCM[0].data + offset, sizeof(IQ_CCM_CFG));
    }

    pD = IQ_U16(handle->iq.IQ_CCM[0], CCM, DBG_IQ_CCM_CCT_THR);
    for (j = 0; j < 16; j++)
        sumThr += pD[j];

    if (sumThr == 0)
    {
        memcpy(pD, default_cct_thr, sizeof(default_cct_thr));
        CamOsPrintf("[%s] Parse u16CCTthr Error!!! (def: %d, %d, %d)\n", __FUNCTION__, pD[0], pD[1], pD[2]);
    }
    else
    {
        for (i = 0; i < 15; i++)
        {
            if (pD[i + 1] != 0)
            {
                if (pD[i] >= pD[i + 1])
                {
                    memcpy(pD, default_cct_thr, sizeof(default_cct_thr));
                    CamOsPrintf("[%s] Check CCT thr to be L<M<H!!! (def: %d, %d, %d)\n", __FUNCTION__, pD[0], pD[1], pD[2]);
                    break;
                }
            }
            else
            {
                for (j = i + 1; j < 16; j++)
                    pD[j] = 0;
                break;
            }
        }
    }

    return 0;
}

int IQ_INTERPA_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ *iq = &handle->iq;
    API20_IQ_CFG *iq_api = &handle->iq_api20;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 cctL = (cctind > iq3a->cct_newLow) ? cctind - 1 : iq3a->cct_newLow;
    MS_U32 cctR2 = iq3a->cct_indm[cctind];
    MS_U32 cctL2 = iq3a->cct_indm[cctL];
    MS_U8 sat_R = iq_api->IQ_CCM_CCMSat[isoind];
    MS_U8 sat_L = iq_api->IQ_CCM_CCMSat[indL];
    MS_U8 sat_inter = sat_R;
    MS_U32 gain_R = iq3a->GainTbl[isoind];
    MS_U32 gain_L = iq3a->GainTbl[indL];
    MS_U32 gain = iq3a->iq_step_now;
    int i;
    MS_U16 UCM[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    IQ_CCM_CFG CCML;
    IQ_CCM_CFG CCMR;

    if (mode == IQ_OP_API20)
    {
        if (isoind != indL)
        {
            sat_inter = sat_R - (gain_R - gain) * (sat_R - sat_L) / (gain_R - gain_L);
            if (sat_inter > 100)
                sat_inter = 100;
        }

        CCML = iq_api->IQ_CCM[cctL];
        CCMR = iq_api->IQ_CCM[cctind];

        if (sat_inter != 100)
        {
            if (sat_inter == 0)
            {
                for (i = 0; i < 9; i++)
                {
                    IQ_U16(CCML, CCM, DBG_IQ_CCM_COEFF)[i] = UCM[i];
                    IQ_U16(CCMR, CCM, DBG_IQ_CCM_COEFF)[i] = UCM[i];
                }
            }
            else
            {
                for (i = 0; i < 9; i++)
                {
                    IQ_U16(CCML, CCM, DBG_IQ_CCM_COEFF)[i] = IQ_CCM_inter(0, 1, sat_inter, 0, 100, UCM[i], IQ_U16(iq_api->IQ_CCM[cctL], CCM, DBG_IQ_CCM_COEFF)[i]);
                    IQ_U16(CCMR, CCM, DBG_IQ_CCM_COEFF)[i] = IQ_CCM_inter(0, 1, sat_inter, 0, 100, UCM[i], IQ_U16(iq_api->IQ_CCM[cctind], CCM, DBG_IQ_CCM_COEFF)[i]);
                }
            }
        }

        pInter->ccmL = CCML;
        pInter->ccmR = CCMR;
    }
    else
    {
        pInter->ccmL = iq->IQ_CCM[cctL2];
        pInter->ccmR = iq->IQ_CCM[cctR2];
        IQ_U16(pInter->ccmL, CCM, DBG_IQ_CCM_SAT_GAIN)[0] = IQ_U16(iq->IQ_CCM[indL], CCM, DBG_IQ_CCM_SAT_GAIN)[0];
        IQ_U16(pInter->ccmR, CCM, DBG_IQ_CCM_SAT_GAIN)[0] = IQ_U16(iq->IQ_CCM[isoind], CCM, DBG_IQ_CCM_SAT_GAIN)[0];
    }

    pInter->CctArr[0] = iq3a->cct_thr[cctL];
    pInter->CctArr[1] = iq3a->cct_smo;
    pInter->CctArr[2] = iq3a->cct_thr[cctind];
    pInter->GainArr[0] = gain_L;
    pInter->GainArr[1] = gain;
    pInter->GainArr[2] = gain_R;
    pInter->isoind = isoind;
    pInter->cctind = cctind;
    pInter->cctindNew = cctR2;

    return 0;
}

int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 *doInter, IQ_CCM_CFG *para, ISP_DBGBUF_HANDLE iq_dbg)
{
    int ItemS = DBG_IQ_CCM_START + 1;
    int ItemNo = IQ_NUM(CCM);
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_U32 hL;
    MS_U32 h;
    MS_U32 hR;
    iq_cfg_info info;
    MS_U16 AwbCaliCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U16 InterCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U16 FinalCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};

    hL = pInter->CctArr[0];
    h = pInter->CctArr[1];
    hR = pInter->CctArr[2];

    for (j = 0; j < 9; j++)
        AwbCaliCcm[j] = handle->IqInput->nMultiLS_CaliCCM[j];

    for (k = 0; k < ItemNo; k++)
    {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);

        if (k == IQ_IDX(CCM, DBG_IQ_CCM_COEFF))
        {
            for (j = 0; j < info.col; j++)
                InterCcm[j] = IQ_CCM_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR, IQ_U16(pInter->ccmL, CCM, DBG_IQ_CCM_COEFF)[j], IQ_U16(pInter->ccmR, CCM, DBG_IQ_CCM_COEFF)[j]);

            IQ_CCM_multiplier(AwbCaliCcm, InterCcm, FinalCcm);

            for (j = 0; j < info.col; j++)
                IQ_U16(*para, CCM, DBG_IQ_CCM_COEFF)[j] = FinalCcm[j];
        }
        else
        {
            for (j = 0; j < info.col; j++)
            {
                type = IQ_PARAMETER_TYPE(info.type);
                offset = type * j + iq_CCM_offset[k];
                if (type == 2)
                    *(MS_U16 *)(para->data + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR, *(MS_U16 *)(pInter->ccmL.data + offset), *(MS_U16 *)(pInter->ccmR.data + offset));
                else
                    para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR, pInter->ccmL.data[offset], pInter->ccmR.data[offset]);
            }
        }
    }

    hL = pInter->GainArr[0];
    h = pInter->GainArr[1];
    hR = pInter->GainArr[2];

    cfg_getcfg_info_byenum(iq_dbg, DBG_IQ_CCM_SAT_GAIN, NULL, &info);
    for (j = 0; j < info.col; j++)
    {
        type = IQ_PARAMETER_TYPE(info.type);
        offset = type * j + iq_CCM_offset[IQ_IDX(CCM, DBG_IQ_CCM_SAT_GAIN)];
        if (type == 2)
            *(MS_U16 *)(para->data + offset) = IQ_para_inter(0, handle->doIPInterp[DBG_IQ_CCM_SAT_GAIN], h, hL, hR, *(MS_U16 *)(pInter->ccmL.data + offset), *(MS_U16 *)(pInter->ccmR.data + offset));
        else
            para->data[offset] = IQ_para_inter(0, handle->doIPInterp[DBG_IQ_CCM_SAT_GAIN], h, hL, hR, pInter->ccmL.data[offset], pInter->ccmR.data[offset]);
    }

    return 0;
}

int IQ_SET_CCM(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    INTERPA_CCM_t Inter;
    MS_U16 sat_tmp[3] = {256, 256, 256};
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_CCM);
    int retParse;
    MS_U8 i;
    MS_U8 u8ColorToneRatio[3];

    (void)parashow;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        retParse = IQ_PARSE_CCM(handle, mode);
        IQ_CHECK_ITP(CCM)
        (void)retParse;
    }

    IQ_INTERPA_CCM(handle, &Inter, isoind, cctind, mode);
    IQ_DOINTER_CCM(handle, &Inter, IQ_ITP(handle, CCM), &iq_sub->IQ_CCM, handle->IqDbgBuf);
    IQ_DoEffect(handle, ENU_CCM);

    sat_tmp[0] = (sat_tmp[0] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    sat_tmp[1] = (sat_tmp[1] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    sat_tmp[2] = (sat_tmp[2] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;

    for (i = 0; i < 3; i++)
    {
        u8ColorToneRatio[i] = IQ_DOINTER_TEMP(handle,
                                              handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8ColorToneRatio[i],
                                              handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8ColorToneRatio[i],
                                              handle->IQAPI20.TEMP.stManual.stParaAPI.u8ColorToneRatio[i], 50);

        sat_tmp[i] = sat_tmp[i] * u8ColorToneRatio[i] / 50;
    }

    IQ_CCM_SaturctionCalc(&iq_sub->IQ_CCM, sat_tmp, 0);

    IspRegSetCCM(handle, &iq_sub->IQ_CCM);

    return 0;
}

MS_U32 IQ_HSV_hue_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_S32 temp;
    MS_S32 out;
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x80) ? (MS_S32)(0x80 - yinR) : (MS_S32)yinR;
    yinL2 = (yinL > 0x80) ? (MS_S32)(0x80 - yinL) : (MS_S32)yinL;

    if (showMSG == 1)
    {
        CamOsPrintf("\n//******[%s do: %u](S)******//\n", __FUNCTION__, doInter);
        CamOsPrintf("//** x = %u->%u->%u\n", xinL, xin, xinR);
        CamOsPrintf("//** y = %u->X->%u\n", yinL2, yinR2);
    }

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        out2 = yinR;
    }
    else if (xin < xinL)
    {
        out2 = yinL;
    }
    else
    {
        temp = (MS_S32)((xin - xinL) * (yinR2 - yinL2)) / (MS_S32)(xinR - xinL);
        out = temp + yinL2;
        if (out < 0)
            out = (-out) | 0x80;
        out2 = out;
    }

    if (showMSG == 1)
    {
        CamOsPrintf("//** y = %u->%u->%u\n", yinL, out2, yinR);
        CamOsPrintf("//******[%s](E)******//\n\n", __FUNCTION__);
    }

    return out2;
}

int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ *iq = &handle->iq;
    API20_IQ_CFG *iq_api = &handle->iq_api20;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 cctL = (cctind > iq3a->cct_newLow) ? cctind - 1 : iq3a->cct_newLow;
    MS_U32 cctR2 = iq3a->cct_indm[cctind];
    MS_U32 cctL2 = iq3a->cct_indm[cctL];
    MS_U32 gain_R = iq3a->GainTbl[isoind];
    MS_U32 gain_L = iq3a->GainTbl[indL];
    MS_U32 gain = iq3a->iq_step_now;

    if (mode == IQ_OP_API20)
    {
        pInter->paraL = &iq_api->IQ_HSV[cctL];
        pInter->paraR = &iq_api->IQ_HSV[cctind];
    }
    else
    {
        pInter->paraL = &iq->IQ_HSV[cctL2];
        pInter->paraR = &iq->IQ_HSV[cctR2];
    }

    pInter->CctArr[0] = iq3a->cct_thr[cctL];
    pInter->CctArr[1] = iq3a->cct_smo;
    pInter->CctArr[2] = iq3a->cct_thr[cctind];
    pInter->GainArr[0] = gain_L;
    pInter->GainArr[1] = gain;
    pInter->GainArr[2] = gain_R;
    pInter->isoind = isoind;

    return 0;
}

int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 *doInter, IQ_HSV_CFG *para, ISP_DBGBUF_HANDLE iq_dbg)
{
    int ItemS = DBG_IQ_HSV_START + 1;
    int ItemNo = IQ_NUM(HSV);
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_U32 gL;
    MS_U32 g;
    MS_U32 gR;
    iq_cfg_info info;

    gL = pInter->CctArr[0];
    g = pInter->CctArr[1];
    gR = pInter->CctArr[2];

    for (k = 0; k < ItemNo; k++)
    {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);
        for (j = 0; j < info.col; j++)
        {
            type = IQ_PARAMETER_TYPE(info.type);
            offset = type * j + iq_HSV_offset[k];
            if (type == 2)
                *(MS_U16 *)(para->data + offset) = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, *(MS_U16 *)(pInter->paraL->data + offset), *(MS_U16 *)(pInter->paraR->data + offset));
            else if (k == IQ_IDX(HSV, DBG_IQ_HSV_HUE))
                para->data[offset] = IQ_HSV_hue_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, pInter->paraL->data[offset], pInter->paraR->data[offset]);
            else
                para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR, pInter->paraL->data[offset], pInter->paraR->data[offset]);
        }
    }

    return 0;
}

int IQ_HSV_Update_Iqsub_ByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind)
{
    int j;
    MS_U32 isoind_L;
    MS_U32 cctind_L;
    MS_U32 gL_byIso, g_byIso, gR_byIso;
    MS_U32 gL_byCct, g_byCct, gR_byCct;
    MS_U32 CCMSat_L, CCMSat_R, CCMSat;
    MS_U32 GlobalSat_L, GlobalSat_R, GlobalSat;
    MS_S32 HUEbyIso_L, HUEbyIso_R, HUEbyIso;
    MS_U32 SATbyIso_L, SATbyIso_R, SATbyIso;
    MS_S32 HUEbyCct_L, HUEbyCct_R, HUEbyCct;
    MS_U32 SATbyCct_L, SATbyCct_R, SATbyCct;
    MS_S32 HUEbyCct_L_ForUnitCCM, HUEbyCct_R_ForUnitCCM, HUEbyCct_ForUnitCCM;
    MS_U32 SATbyCct_L_ForUnitCCM, SATbyCct_R_ForUnitCCM, SATbyCct_ForUnitCCM;
    MS_S32 HUE_L, HUE_R, HUE;
    MS_S32 SAT_L, SAT_R, SAT;

    isoind_L = (isoind == 0) ? 0 : isoind - 1;
    cctind_L = (cctind > handle->iq_info3a.cct_newLow) ? cctind - 1 : handle->iq_info3a.cct_newLow;

    gL_byIso = pInter->GainArr[0];
    g_byIso = pInter->GainArr[1];
    gR_byIso = pInter->GainArr[2];

    gL_byCct = pInter->CctArr[0];
    g_byCct = pInter->CctArr[1];
    gR_byCct = pInter->CctArr[2];

    CCMSat_L = handle->iq_api20.IQ_CCM_CCMSat[isoind_L];
    CCMSat_R = handle->iq_api20.IQ_CCM_CCMSat[isoind];

    if (handle->IQAPI20.HSV.bEnable == SS_TRUE)
    {
        CCMSat = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso, CCMSat_L, CCMSat_R);

        if (handle->IQAPI20.HSV.enOpType == SS_OP_TYP_AUTO)
        {
            GlobalSat_L = handle->IQAPI20.HSV.stAuto.stParaAPI[isoind_L].u8GlobalSat;
            GlobalSat_R = handle->IQAPI20.HSV.stAuto.stParaAPI[isoind].u8GlobalSat;
            GlobalSat = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso, GlobalSat_L, GlobalSat_R);
        }
        else
        {
            GlobalSat = handle->IQAPI20.HSV.stManual.stParaAPI.u8GlobalSat;
        }

        for (j = 0; j < 24; j++)
        {
            if (handle->IQAPI20.HSV.enOpType == SS_OP_TYP_AUTO)
            {
                HUEbyIso_L = IQ_CLIP(handle->IQAPI20.HSV.stAuto.stParaAPI[isoind_L].s16HueLut_ByIso[j], -64, 64);
                HUEbyCct_L = IQ_CLIP(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind_L].s16HueLut[j], -64, 64);
                HUEbyCct_L_ForUnitCCM = IQ_CLIP(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind_L].s16HueLut_ForUnitCCM[j], -64, 64);

                HUEbyIso_R = IQ_CLIP(handle->IQAPI20.HSV.stAuto.stParaAPI[isoind].s16HueLut_ByIso[j], -64, 64);
                HUEbyCct_R = IQ_CLIP(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind].s16HueLut[j], -64, 64);
                HUEbyCct_R_ForUnitCCM = IQ_CLIP(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind].s16HueLut_ForUnitCCM[j], -64, 64);

                HUEbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso, HUEbyIso_L, HUEbyIso_R);
                HUEbyCct = IQ_para_inter(0, 1, g_byCct, gL_byCct, gR_byCct, HUEbyCct_L, HUEbyCct_R);
                HUEbyCct_ForUnitCCM = IQ_para_inter(0, 1, g_byCct, gL_byCct, gR_byCct, HUEbyCct_L_ForUnitCCM, HUEbyCct_R_ForUnitCCM);

                SATbyIso_L = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[isoind_L].u16SatLut_ByIso[j], 255);
                SATbyCct_L = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind_L].u16SatLut[j], 255);
                SATbyCct_L_ForUnitCCM = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind_L].u16SatLut_ForUnitCCM[j], 255);

                SATbyIso_R = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[isoind].u16SatLut_ByIso[j], 255);
                SATbyCct_R = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind].u16SatLut[j], 255);
                SATbyCct_R_ForUnitCCM = IQ_MIN(handle->IQAPI20.HSV.stAuto.stParaAPI[cctind].u16SatLut_ForUnitCCM[j], 255);

                SATbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso, SATbyIso_L, SATbyIso_R);
                SATbyCct = IQ_para_inter(0, 1, g_byCct, gL_byCct, gR_byCct, SATbyCct_L, SATbyCct_R);
                SATbyCct_ForUnitCCM = IQ_para_inter(0, 1, g_byCct, gL_byCct, gR_byCct, SATbyCct_L_ForUnitCCM, SATbyCct_R_ForUnitCCM);
            }
            else
            {
                HUEbyIso = IQ_CLIP(handle->IQAPI20.HSV.stManual.stParaAPI.s16HueLut_ByIso[j], -64, 64);
                HUEbyCct = IQ_CLIP(handle->IQAPI20.HSV.stManual.stParaAPI.s16HueLut[j], -64, 64);
                HUEbyCct_ForUnitCCM = IQ_CLIP(handle->IQAPI20.HSV.stManual.stParaAPI.s16HueLut_ForUnitCCM[j], -64, 64);

                SATbyIso = IQ_MIN(handle->IQAPI20.HSV.stManual.stParaAPI.u16SatLut_ByIso[j], 255);
                SATbyCct = IQ_MIN(handle->IQAPI20.HSV.stManual.stParaAPI.u16SatLut[j], 255);
                SATbyCct_ForUnitCCM = IQ_MIN(handle->IQAPI20.HSV.stManual.stParaAPI.u16SatLut_ForUnitCCM[j], 255);
            }

            HUE_L = IQ_CLIP(HUEbyIso + HUEbyCct_ForUnitCCM, -64, 64);
            HUE_R = IQ_CLIP(HUEbyIso + HUEbyCct, -64, 64);
            if (HUE_L < 0)
                HUE_L = (-HUE_L) | 0x80;
            if (HUE_R < 0)
                HUE_R = (-HUE_R) | 0x80;

            SAT_L = IQ_MIN((GlobalSat * SATbyCct_ForUnitCCM * SATbyIso) >> 12, 255);
            SAT_R = IQ_MIN((GlobalSat * SATbyCct * SATbyIso) >> 12, 255);

            HUE = IQ_HSV_hue_inter(0, 1, CCMSat, 0, 100, HUE_L, HUE_R);
            SAT = IQ_para_inter(0, 1, CCMSat, 0, 100, SAT_L, SAT_R);

            IQ_U8(handle->iq_sub.IQ_HSV, HSV, DBG_IQ_HSV_HUE)[j] = HUE;
            IQ_U8(handle->iq_sub.IQ_HSV, HSV, DBG_IQ_HSV_SAT)[j] = SAT;
        }
    }

    return 0;
}

int IQ_SET_HSV(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    INTERPA_HSV_t Inter;
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_HSV);

    (void)parashow;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        IQ_PARSE_PARA(HSV)
        IQ_CHECK_ITP(HSV)
    }

    IQ_INTERPA_HSV(handle, &Inter, isoind, cctind, mode);
    IQ_DOINTER_HSV(handle, &Inter, IQ_ITP(handle, HSV), &iq_sub->IQ_HSV, handle->IqDbgBuf);
    IQ_DoEffect(handle, ENU_HSV);

    IQ_HSV_Update_Iqsub_ByIso(handle, &Inter, isoind, cctind);

    IspRegSetHSV(handle, &iq_sub->IQ_HSV);

    return 0;
}

int IQ_SET_INIT(iq_handle_t *handle, MS_U8 mode)
{
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_IQINFO);

    (void)parashow;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        IQ_PARSE_PARA(INIT)
    }

    IspRegSetINIT(handle);

    return 0;
}

int IQ_PARSE_ITP(iq_handle_t *handle, MS_U8 mode)
{
    int i;

    for (i = 0; i < IQ_NUM(ITP); i++)
        IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_ITP_START + 1 + i, handle->pCfgdata, handle->iq_interp.interEn.data + iq_ITP_offset[i], sizeof(IQ_ITP_CFG));

    return 0;
}

inline int IQ_SET_ITP(iq_handle_t *handle, MS_U8 mode)
{
    unsigned int i;
    MS_U8 parashow = (handle->uIQPPen == 1 && handle->uIQPPdo_BlkId == ENU_ITP);
    int retParse;

    if (mode == IQ_OP_STOP)
    {
        return -1;
    }

    if (mode == IQ_OP_TUN)
    {
        retParse = IQ_PARSE_ITP(handle, mode);
        (void)retParse;
    }

    handle->iq_interp.inter3a = 0;
    handle->iq_interp.inter3a_step = 194;
    for (i = 0; i < IQ_NUM(ITP); i++)
        handle->iq_interp.inter3a += handle->iq_interp.interEn.data[iq_ITP_offset[i]];

    IQ_ITP(handle, CCM)[0] = 1;
    IQ_ITP(handle, CCM)[DBG_IQ_CCM_COEFF - DBG_IQ_CCM_START] = 1;

    if (parashow)
    {
        CamOsPrintf("[%s] CCM COEF is forced to do interpolation!!!\n", __FUNCTION__);
    }

    return 0;
}

inline int IQ_Patch_DECOMP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_BNR(iq_handle_t *handle)
{
    MS_U8 u8NRLumaRatio;

    u8NRLumaRatio = IQ_DOINTER_TEMP(handle,
                                    handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NRLumaRatio,
                                    handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NRLumaRatio,
                                    handle->IQAPI20.TEMP.stManual.stParaAPI.u8NRLumaRatio, 50);

    IQ_U8(handle->iq_sub.IQ_BNR, BNR, DBG_IQ_BNR_FILTER_STR)[0] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_BNR, BNR, DBG_IQ_BNR_FILTER_STR)[0] * u8NRLumaRatio / 50, 63);

    return 0;
}

int IQ_Patch_NR3D_calc_noise_profile(iq_handle_t *handle, int id)
{
    MS_U16 *blkSADMin;
    MS_U32 *sum_noiseMean;
    MS_U16 *count_noiseMean;
    MS_U32 *sum_noiseStd;
    MS_U16 *count_noiseStd;
    MS_U16 *reg_blk_sad_min;
    MS_U16 *reg_noise_mean;
    MS_U16 *reg_noise_std;
    MS_U32 noise_mean_left;
    MS_U32 noise_mean_right;
    MS_U32 noise_std_left;
    MS_U32 noise_std_right;
    int delta;
    MS_U8 i;
    MS_U8 j;
    MS_U8 color;
    MS_U8 ne_seg_num = 12;
    IQ_NR3D_CFG *pNR3D = &handle->iq_sub.IQ_NR3D;
    IQNoiseEst_t *pNE;
    ISPNoiseEst_t *para;
    MS_U32 noiseMean[12];
    MS_U32 noiseStd[12];

    if (id == 0)
    {
        pNE = handle->IqInput->pNE0;
        para = &handle->ne0;
    }
    else
    {
        return -1;
    }

    for (color = 0; color < 3; color++)
    {
        reg_blk_sad_min = para->out_reg_blk_sad_min[color];
        reg_noise_mean = para->out_reg_noise_mean[color];
        reg_noise_std = para->out_reg_noise_std[color];

        if (color == 0)
        {
            blkSADMin = pNE->r.blkSadMin;
            sum_noiseMean = pNE->r.sum_noiseMean;
            count_noiseMean = pNE->r.count_noiseMean;
            sum_noiseStd = pNE->r.sum_noiseStd;
            count_noiseStd = pNE->r.count_noiseStd;
        }
        else if (color == 1)
        {
            blkSADMin = pNE->g.blkSadMin;
            sum_noiseMean = pNE->g.sum_noiseMean;
            count_noiseMean = pNE->g.count_noiseMean;
            sum_noiseStd = pNE->g.sum_noiseStd;
            count_noiseStd = pNE->g.count_noiseStd;
        }
        else
        {
            blkSADMin = pNE->b.blkSadMin;
            sum_noiseMean = pNE->b.sum_noiseMean;
            count_noiseMean = pNE->b.count_noiseMean;
            sum_noiseStd = pNE->b.sum_noiseStd;
            count_noiseStd = pNE->b.count_noiseStd;
        }

        if (blkSADMin == NULL || sum_noiseMean == NULL || count_noiseMean == NULL || sum_noiseStd == NULL || count_noiseStd == NULL)
            return -1;

        j = 0;
        for (i = 0; i < ne_seg_num; i++)
            if (blkSADMin[i] != 0)
                j = 1;
        if (j == 0)
            return -1;

        for (i = 0; i < ne_seg_num; i++)
        {
            if (count_noiseMean[i] > para->ne_inten_blknum_lb)
                noiseMean[i] = sum_noiseMean[i] / IQ_MAX(count_noiseMean[i], 1);
            else
                noiseMean[i] = 0;

            if (count_noiseStd[i] > para->ne_inten_blknum_lb)
                noiseStd[i] = sum_noiseStd[i] / IQ_MAX(count_noiseStd[i], 1);
            else
                noiseStd[i] = 0;
        }

        if (noiseMean[0] == 0)
        {
            for (i = 1; i < ne_seg_num; i++)
            {
                if (noiseMean[i] != 0)
                {
                    noiseMean[0] = noiseMean[i];
                    break;
                }
                if (i == ne_seg_num - 1 && noiseMean[ne_seg_num - 1] == 0)
                    noiseMean[0] = para->ne_noise_mean_lb;
            }
        }

        if (noiseMean[ne_seg_num - 1] == 0)
        {
            for (i = ne_seg_num - 2; i >= 0; i--)
            {
                if (noiseMean[i] != 0)
                {
                    noiseMean[ne_seg_num - 1] = noiseMean[i];
                    break;
                }
            }
        }

        for (i = 1; i < ne_seg_num - 1; i++)
        {
            if (noiseMean[i] == 0)
            {
                for (j = i - 1; j >= 0; j--)
                {
                    noise_mean_left = noiseMean[j];
                    if (noise_mean_left != 0)
                        break;
                }
                for (j = i + 1; j < ne_seg_num; j++)
                {
                    noise_mean_right = noiseMean[j];
                    if (noise_mean_right != 0)
                        break;
                }
                noiseMean[i] = (noise_mean_left + noise_mean_right) >> 1;
            }
        }

        if (noiseStd[0] == 0)
        {
            for (i = 1; i < ne_seg_num; i++)
            {
                if (noiseStd[i] != 0)
                {
                    noiseStd[0] = noiseStd[i];
                    break;
                }
                if (i == ne_seg_num - 1 && noiseStd[ne_seg_num - 1] == 0)
                    noiseStd[0] = para->ne_noise_std_lb;
            }
        }

        if (noiseStd[ne_seg_num - 1] == 0)
        {
            for (i = ne_seg_num - 2; i >= 0; i--)
            {
                if (noiseStd[i] != 0)
                {
                    noiseStd[ne_seg_num - 1] = noiseStd[i];
                    break;
                }
            }
        }

        for (i = 1; i < ne_seg_num - 1; i++)
        {
            if (noiseStd[i] == 0)
            {
                for (j = i - 1; j >= 0; j--)
                {
                    noise_std_left = noiseStd[j];
                    if (noise_std_left != 0)
                        break;
                }
                for (j = i + 1; j < ne_seg_num; j++)
                {
                    noise_std_right = noiseStd[j];
                    if (noise_std_right != 0)
                        break;
                }
                noiseStd[i] = (noise_std_left + noise_std_right) >> 1;
            }
        }

        for (i = 0; i < ne_seg_num; i++)
        {
            delta = blkSADMin[i] - reg_blk_sad_min[i];
            if (delta < 0)
                reg_blk_sad_min[i] = reg_blk_sad_min[i] - ((-delta * para->ne_learn_rate) >> 2);
            else
                reg_blk_sad_min[i] = reg_blk_sad_min[i] + ((delta * para->ne_learn_rate) >> 2);

            delta = noiseMean[i] - reg_noise_mean[i];
            if (delta < 0)
                reg_noise_mean[i] = reg_noise_mean[i] - ((-delta * para->ne_learn_rate) >> 2);
            else
                reg_noise_mean[i] = reg_noise_mean[i] + ((delta * para->ne_learn_rate) >> 2);

            delta = noiseStd[i] - reg_noise_std[i];
            if (delta < 0)
                reg_noise_std[i] = reg_noise_std[i] - ((-delta * para->ne_learn_rate) >> 2);
            else
                reg_noise_std[i] = reg_noise_std[i] + ((delta * para->ne_learn_rate) >> 2);
        }
    }

    memcpy(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_R), para->out_reg_noise_mean[0], sizeof(para->out_reg_noise_mean[0]));
    memcpy(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_R), para->out_reg_noise_std[0], sizeof(para->out_reg_noise_std[0]));
    memcpy(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_G), para->out_reg_noise_mean[1], sizeof(para->out_reg_noise_mean[1]));
    memcpy(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_G), para->out_reg_noise_std[1], sizeof(para->out_reg_noise_std[1]));
    memcpy(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_B), para->out_reg_noise_mean[2], sizeof(para->out_reg_noise_mean[2]));
    memcpy(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_B), para->out_reg_noise_std[2], sizeof(para->out_reg_noise_std[2]));

    return 0;
}

void IQ_Patch_NR3D_calc_motion_th_gain(iq_handle_t *handle, int id, int isoind)
{
    ISPNoiseEst_t *para;
    MS_U8 i;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 sw_k1_r, sw_k1_g, sw_k1_b;
    MS_U32 sw_k2_r, sw_k2_g, sw_k2_b;
    MS_U8 md_th_by_y;
    MS_U8 md_gain_by_y;
    MS_U32 scaled_noise_mean;
    MS_U32 scaled_noise_std;
    IQNoiseEst_t *pNE;
    MS_U16 *ne_noise_mean_r, *ne_noise_mean_g, *ne_noise_mean_b;
    MS_U16 *ne_noise_std_r, *ne_noise_std_g, *ne_noise_std_b;
    MS_U16 *motion_th_r, *motion_th_g, *motion_th_b;
    MS_U16 *motion_gain_r, *motion_gain_g, *motion_gain_b;

    if (id == 0)
    {
        para = &handle->ne0;
        pNE = handle->IqInput->pNE0;

        if (handle->NR3D_CALI_NE_ENABLE != IQ_OFF)
        {
            if (handle->IqInput->nMode == IQ_MODE_HDR)
            {
                ne_noise_mean_r = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_R_HDR);
                ne_noise_mean_g = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_G_HDR);
                ne_noise_mean_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_B_HDR);
                ne_noise_std_r = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_R_HDR);
                ne_noise_std_g = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_G_HDR);
                ne_noise_std_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_B_HDR);
            }
            else
            {
                ne_noise_mean_r = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_R);
                ne_noise_mean_g = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_G);
                ne_noise_mean_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_B);
                ne_noise_std_r = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_R);
                ne_noise_std_g = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_G);
                ne_noise_std_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_B);
            }
        }
        else
        {
            ne_noise_mean_r = para->out_reg_noise_mean[0];
            ne_noise_mean_g = para->out_reg_noise_mean[1];
            ne_noise_mean_b = para->out_reg_noise_mean[2];
            ne_noise_std_r = para->out_reg_noise_std[0];
            ne_noise_std_g = para->out_reg_noise_std[1];
            ne_noise_std_b = para->out_reg_noise_std[2];
        }

        motion_th_r = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_R);
        motion_th_g = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_G);
        motion_th_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_B);
        motion_gain_r = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_R);
        motion_gain_g = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_G);
        motion_gain_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_B);

        sw_k1_r = sw_k1_g = sw_k1_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0];
        sw_k2_r = sw_k2_g = sw_k2_b = IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0];

        if (pNE->dummy0 == 0xdb01)
        {
            sw_k1_r = sw_k1_g = sw_k1_b = pNE->dummy1 >> 8;
            sw_k2_r = sw_k2_g = sw_k2_b = pNE->dummy1 & 0xff;
        }
        else if (pNE->dummy0 == 0xdb02)
        {
            CamOsPrintf("[%s] k1:%d, k2:%d\n", __FUNCTION__, sw_k1_r, sw_k2_r);
        }

        for (i = 0; i < 12; i++)
        {
            md_th_by_y = IQ_para_inter(0, 1, iq3a->iq_step_now, iq3a->GainTbl[indL], iq3a->GainTbl[isoind], para->cal_motion_th[indL][i], para->cal_motion_th[isoind][i]);
            md_gain_by_y = IQ_para_inter(0, 1, iq3a->iq_step_now, iq3a->GainTbl[indL], iq3a->GainTbl[isoind], para->cal_motion_gain[indL][i], para->cal_motion_gain[isoind][i]);

            scaled_noise_mean = (sw_k1_r * md_th_by_y * ne_noise_mean_r[i]) >> 11;
            motion_th_r[i] = IQ_MIN(scaled_noise_mean, 0x3fff);
            scaled_noise_mean = (sw_k1_g * md_th_by_y * ne_noise_mean_g[i]) >> 11;
            motion_th_g[i] = IQ_MIN(scaled_noise_mean, 0x3fff);
            scaled_noise_mean = (sw_k1_b * md_th_by_y * ne_noise_mean_b[i]) >> 11;
            motion_th_b[i] = IQ_MIN(scaled_noise_mean, 0x3fff);

            scaled_noise_std = (sw_k2_r * md_gain_by_y * ne_noise_std_r[i]) >> 11;
            motion_gain_r[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
            scaled_noise_std = (sw_k2_g * md_gain_by_y * ne_noise_std_g[i]) >> 11;
            motion_gain_g[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
            scaled_noise_std = (sw_k2_b * md_gain_by_y * ne_noise_std_b[i]) >> 11;
            motion_gain_b[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
        }
    }
}

int IQ_Patch_NR3D_bAEAccControlMdThGain(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;

    if (handle->IQAPI20.DUMMY.bEnable == SS_TRUE)
    {
        if (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO)
        {
            MS_U8 indL = (isoind == 0) ? 0 : isoind - 1;

            if (handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[1] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[2] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[3] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[0] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[1] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[2] == -1 ||
                handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[3] == -1)
            {
                return 0;
            }

            hal_IQ_Set_ALL(handle, ENU_NR3D, isoind, handle->doIPMode[ENU_NR3D]);
        }
        else
        {
            if (handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[1] == -1 ||
                handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[2] == -1 ||
                handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[3] == -1)
            {
                return 0;
            }

            hal_IQ_Set_ALL(handle, ENU_NR3D, isoind, handle->doIPMode[ENU_NR3D]);
        }
    }

    return 0;
}

int IQ_Patch_NR3D_AEAccControlMdThGain(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 *AE_Acc_Pre = handle->u8AeAccPre;
    MS_U8 AEDiff_Max;
    MS_U8 AEDiff_Th;
    MS_U8 MdTh_Ratio;
    MS_U8 MdGain_Ratio;
    MS_U8 LogEn;
    MS_U16 i;

    AEDiff_Max = 0;

    if (handle->IqInput->tAvgs != NULL)
    {
        for (i = 0; i < 1024; i++)
        {
            if (AE_Acc_Pre[i] >= handle->IqInput->tAvgs[i].y)
                AEDiff_Max = IQ_MAX(AE_Acc_Pre[i] - handle->IqInput->tAvgs[i].y, AEDiff_Max);
            else
                AEDiff_Max = IQ_MAX(handle->IqInput->tAvgs[i].y - AE_Acc_Pre[i], AEDiff_Max);

            AE_Acc_Pre[i] = handle->IqInput->tAvgs[i].y;
        }
    }

    if (handle->IQAPI20.DUMMY.bEnable != SS_TRUE)
        return 0;

    if (handle->IQAPI20.DUMMY.enOpType == SS_OP_TYP_AUTO)
    {
        MS_U8 indL = (isoind == 0) ? 0 : isoind - 1;
        MS_U32 gL, g, gR;

        if (handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[1] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[2] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[3] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[0] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[1] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[2] == -1 ||
            handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[3] == -1)
        {
            return 0;
        }

        gL = handle->iq_info3a.GainTbl[indL];
        g = handle->iq_info3a.iq_step_now;
        gR = handle->iq_info3a.GainTbl[isoind];

        AEDiff_Th = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[0], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[0]);
        MdTh_Ratio = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[1], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[1]);
        MdGain_Ratio = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[2], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[2]);
        LogEn = IQ_para_inter(0, 1, g, gL, gR, handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy0[3], handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy0[3]);
    }
    else
    {
        if (handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[0] == -1 || handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[1] == -1 ||
            handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[2] == -1 ||
            handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[3] == -1)
        {
            return 0;
        }

        AEDiff_Th = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[0];
        MdTh_Ratio = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[1];
        MdGain_Ratio = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[2];
        LogEn = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy0[3];
    }

    if (AEDiff_Max < AEDiff_Th)
    {
        IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] = IQ_MIN((IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] * MdTh_Ratio) >> 6, 255);
        IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] = IQ_MIN((IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] * MdGain_Ratio) >> 6, 10230);
    }

    if (LogEn)
    {
        CamOsPrintf("[AE Acc] AEDiff_Max = %d \n", AEDiff_Max);
        CamOsPrintf("[API] AEDiff_Th = %d, MdTh_Ratio = %d, MdGain_Ratio = %d, LogEn = %d \n", AEDiff_Th, MdTh_Ratio, MdGain_Ratio, LogEn > 0);
        CamOsPrintf("[Final] MdTh = %d, MdGain = %d \n", IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0], IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0]);
    }

    return 0;
}

int IQ_Patch_NR3D(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 u8NR3DRatio[2];
    MS_U8 i;

    IQ_Patch_NR3D_AEAccControlMdThGain(handle);

    for (i = 0; i < 2; i++)
    {
        u8NR3DRatio[i] = IQ_DOINTER_TEMP(handle,
                                         handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NR3DRatio[i],
                                         handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NR3DRatio[i],
                                         handle->IQAPI20.TEMP.stManual.stParaAPI.u8NR3DRatio[i], 50);
    }

    IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] = IQ_MIN(IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] * u8NR3DRatio[0] / 50, 255);
    IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] = IQ_MIN(IQ_U16(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] * u8NR3DRatio[1] / 50, 10230);

    if (handle->NR3D_CALI_NE_ENABLE)
    {
        IQ_Patch_NR3D_calc_motion_th_gain(handle, 0, isoind);
    }
    else
    {
        if (IQ_Patch_NR3D_calc_noise_profile(handle, 0) == 0)
            IQ_Patch_NR3D_calc_motion_th_gain(handle, 0, isoind);
    }

    return 0;
}

int IQ_Patch_NR3D_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FPN(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FPN_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_OBC(iq_handle_t *handle)
{
    MS_S16 s16ObcOffset;

    s16ObcOffset = IQ_DOINTER_TEMP(handle,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stManual.stParaAPI.s16ObcOffset, 0);

    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_R_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_R_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GR_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GR_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GB_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_GB_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_B_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_B_OFST)[0] + s16ObcOffset, 0, 0xffff);

    return 0;
}

int IQ_Patch_OBC_P1(iq_handle_t *handle)
{
    MS_S16 s16ObcOffset;

    s16ObcOffset = IQ_DOINTER_TEMP(handle,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].s16ObcOffset,
                                   handle->IQAPI20.TEMP.stManual.stParaAPI.s16ObcOffset, 0);

    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_R_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_R_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GR_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GR_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GB_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_GB_OFST)[0] + s16ObcOffset, 0, 0xffff);
    IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_B_OFST)[0] = IQ_CLIP(IQ_U16(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_B_OFST)[0] + s16ObcOffset, 0, 0xffff);

    return 0;
}

int IQ_Patch_GAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_LSC(iq_handle_t *handle)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;
    MS_U32 cct_alsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    MS_U8 RatioByBv;
    MS_U8 RRatioByCct;
    MS_U8 GRatioByCct;
    MS_U8 BRatioByCct;
    MS_U16 RRatioTotal;
    MS_U16 GRatioTotal;
    MS_U16 BRatioTotal;
    INTP_LUT_IQ tbl;

    if (handle->IQAPI20.LSC_CTRL.bEnable == SS_TRUE)
    {
        memcpy(&tbl, &handle->IQAPI20.LSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);

        RRatioByCct = handle->IQAPI20.LSC_CTRL.u8RRatioByCct[cct_alsc];
        GRatioByCct = handle->IQAPI20.LSC_CTRL.u8GRatioByCct[cct_alsc];
        BRatioByCct = handle->IQAPI20.LSC_CTRL.u8BRatioByCct[cct_alsc];

        RRatioTotal = (RatioByBv * RRatioByCct) >> 7;
        GRatioTotal = (RatioByBv * GRatioByCct) >> 7;
        BRatioTotal = (RatioByBv * BRatioByCct) >> 7;

        for (i = 0; i < 32; i++)
        {
            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_R_GAIN_TABLE)[i] = (RRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_R_GAIN_TABLE)[i] + 64) >> 7;

            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_G_GAIN_TABLE)[i] = (GRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_G_GAIN_TABLE)[i] + 64) >> 7;

            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_B_GAIN_TABLE)[i] = (BRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_B_GAIN_TABLE)[i] + 64) >> 7;
        }
    }

    return 0;
}

int IQ_Patch_LSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ALSC(iq_handle_t *handle)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;
    MS_U32 cct_alsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    MS_U8 RatioByBv;
    MS_U8 RRatioByCct;
    MS_U8 GRatioByCct;
    MS_U8 BRatioByCct;
    MS_U16 RRatioTotal;
    MS_U16 GRatioTotal;
    MS_U16 BRatioTotal;
    MS_U16 RGainOri;
    MS_U16 GGainOri;
    MS_U16 BGainOri;
    MS_U16 MinRGBGain;
    MS_U16 RMin;
    MS_U16 GMin;
    MS_U16 BMin;
    INTP_LUT_IQ tbl;
    MS_U8 GlobalStrength;
    MS_U16 ComplexTH;
    MS_U8 CheckRange;
    MS_U8 UniformLineTH;
    MS_U8 DebugLevel;
    MS_U8 Result;
    MS_U16 RCurr;
    MS_U16 BCurr;
    MS_U16 MaxAdjustR;
    MS_U16 MinAdjustR;
    MS_U16 MaxAdjustB;
    MS_U16 MinAdjustB;
    char *State[8] = {"SHADING_CHK", "COMPLEX_PAUSE", "COMPLEX_WATCH", "STABLE_PAUSE", "STABLE_WATCH", "NO_IMPROVE_PAUSE", "STATE_ERR", "STATE_TESTING"};

    handle->uALSCTblW = IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_WIDTH_M1)[0] + 1;
    handle->uALSCTblH = IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_HEIGHT_M1)[0] + 1;

    if (handle->IQAPI20.ALSC_CTRL.bEnable == SS_TRUE)
    {
        memcpy(&tbl, &handle->IQAPI20.ALSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);

        RRatioByCct = handle->IQAPI20.ALSC_CTRL.u8RRatioByCct[cct_alsc];
        GRatioByCct = handle->IQAPI20.ALSC_CTRL.u8GRatioByCct[cct_alsc];
        BRatioByCct = handle->IQAPI20.ALSC_CTRL.u8BRatioByCct[cct_alsc];

        RRatioTotal = (RatioByBv * RRatioByCct) >> 7;
        GRatioTotal = (RatioByBv * GRatioByCct) >> 7;
        BRatioTotal = (RatioByBv * BRatioByCct) >> 7;

        for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
        {
            RGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i];
            GGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i];
            BGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i];

            MinRGBGain = IQ_MIN(IQ_MIN(RGainOri, GGainOri), BGainOri);

            RMin = (RGainOri << 10) / MinRGBGain;
            GMin = (GGainOri << 10) / MinRGBGain;
            BMin = (BGainOri << 10) / MinRGBGain;

            if (RRatioTotal > 27)
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = RMin + ((RRatioTotal - 28) * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] - RMin) + 64) / 100;
            else
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = RRatioTotal * (RMin - 1024) / 28 + 1024;

            if (GRatioTotal > 27)
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] = GMin + ((GRatioTotal - 28) * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] - GMin) + 64) / 100;
            else
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] = GRatioTotal * (GMin - 1024) / 28 + 1024;

            if (BRatioTotal > 27)
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = BMin + ((BRatioTotal - 28) * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] - BMin) + 64) / 100;
            else
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = BRatioTotal * (BMin - 1024) / 28 + 1024;
        }
    }

    if (handle->IQAPI20.ALSC_ADJ.bEnable == SS_TRUE)
    {
        memcpy(&tbl, &handle->IQAPI20.ALSC_ADJ.GlobalStrengthByBv, sizeof(INTP_LUT_IQ));
        GlobalStrength = Interp_LUT_IQ(tbl, nBV);
        ComplexTH = handle->IQAPI20.ALSC_ADJ.u16ComplexTH;
        UniformLineTH = handle->IQAPI20.ALSC_ADJ.u8UniformLineTH;
        DebugLevel = handle->IQAPI20.ALSC_ADJ.u8DebugLevel;
        CheckRange = IQ_MAX(IQ_MIN(handle->IQAPI20.ALSC_ADJ.u8CheckRange, 16), 8);

        if (handle->ALSC_adj.ALSCInit == 0)
        {
            handle->ALSC_adj.ALSCState = SHADING_CHK;
            handle->ALSC_adj.AdjustRatioR = 256;
            handle->ALSC_adj.AdjustRatioB = 256;
            handle->ALSC_adj.ALSCInit = 1;
            Check_Shading_Init(&handle->ALSC_adj, 1);
        }

        if (handle->IqInput->tAvgs == NULL)
        {
            handle->ALSC_adj.ALSCState = STATE_ERR;
        }
        if (DebugLevel == 1)
        {
            handle->ALSC_adj.ALSCState = STATE_TESTING;
        }

        switch (handle->ALSC_adj.ALSCState)
        {
            case SHADING_CHK:
                Result = Check_Shading_Performance((ISPAESample1_t *)handle->IqInput->tAvgs, handle->R_V, handle->B_V, handle->R_H, handle->B_H, &RCurr, &BCurr, ComplexTH, CheckRange, DebugLevel, handle->frameCnt, UniformLineTH);
                if (Result == 1)
                {
                    if (handle->ALSC_adj.LastRatioR != 0xffff)
                    {
                        if (RCurr > 256)
                        {
                            if (RCurr <= handle->ALSC_adj.LastRatioR || handle->ALSC_adj.InverseR != 1)
                                handle->ALSC_adj.AdjustRatioR--;
                            handle->ALSC_adj.InverseR = 1;
                        }
                        else if (RCurr < 256)
                        {
                            if (RCurr >= handle->ALSC_adj.LastRatioR || handle->ALSC_adj.InverseR != 2)
                                handle->ALSC_adj.AdjustRatioR++;
                            handle->ALSC_adj.InverseR = 2;
                        }
                        else
                        {
                            handle->ALSC_adj.StableCount++;
                        }
                    }
                    handle->ALSC_adj.LastRatioR = RCurr;

                    if (handle->ALSC_adj.LastRatioB != 0xffff)
                    {
                        if (BCurr > 256)
                        {
                            if (BCurr <= handle->ALSC_adj.LastRatioB || handle->ALSC_adj.InverseB != 1)
                                handle->ALSC_adj.AdjustRatioB--;
                            handle->ALSC_adj.InverseB = 1;
                        }
                        else if (BCurr < 256)
                        {
                            if (BCurr >= handle->ALSC_adj.LastRatioB || handle->ALSC_adj.InverseB != 2)
                                handle->ALSC_adj.AdjustRatioB++;
                            handle->ALSC_adj.InverseB = 2;
                        }
                        else
                        {
                            handle->ALSC_adj.StableCount++;
                        }
                    }
                    handle->ALSC_adj.LastRatioB = BCurr;
                }
                else
                {
                    handle->ALSC_adj.LastRatioR = 0xffff;
                    handle->ALSC_adj.LastRatioB = 0xffff;
                    handle->ALSC_adj.InverseR = 0;
                    handle->ALSC_adj.InverseB = 0;
                    handle->ALSC_adj.AdjustRatioR = (handle->ALSC_adj.AdjustRatioR * 9 + 256) / 10U;
                    handle->ALSC_adj.AdjustRatioB = (handle->ALSC_adj.AdjustRatioB * 9 + 256) / 10U;
                    handle->ALSC_adj.ComplexCount++;
                }

                if (handle->ALSC_adj.LastStableFcount == 0)
                {
                    if (handle->ALSC_adj.StableCount > 31)
                    {
                        handle->ALSC_adj.ALSCState = STABLE_PAUSE;
                        handle->ALSC_adj.ALSCSleepCounter = 15;
                    }
                    else if (handle->ALSC_adj.ComplexCount > 14)
                    {
                        handle->ALSC_adj.ALSCState = COMPLEX_PAUSE;
                        handle->ALSC_adj.ALSCSleepCounter = 15;
                    }
                    else
                    {
                        handle->ALSC_adj.NoImproveCount++;
                        if (handle->ALSC_adj.NoImproveCount > 4)
                        {
                            handle->ALSC_adj.ALSCState = NO_IMPROVE_PAUSE;
                            handle->ALSC_adj.ALSCSleepCounter = 45;
                        }
                        else
                        {
                            Check_Shading_Init(&handle->ALSC_adj, 0);
                        }
                    }
                }
                handle->ALSC_adj.LastStableFcount--;
                break;

            case COMPLEX_PAUSE:
                handle->ALSC_adj.ALSCSleepCounter--;
                if (handle->ALSC_adj.ALSCSleepCounter == 0)
                    handle->ALSC_adj.ALSCState = COMPLEX_WATCH;
                break;

            case COMPLEX_WATCH:
                Result = Check_Shading_Performance((ISPAESample1_t *)handle->IqInput->tAvgs, handle->R_V, handle->B_V, handle->R_H, handle->B_H, &RCurr, &BCurr, ComplexTH, CheckRange, DebugLevel, handle->frameCnt, UniformLineTH);
                if (Result == 1)
                {
                    handle->ALSC_adj.ALSCState = SHADING_CHK;
                    Check_Shading_Init(&handle->ALSC_adj, 1);
                }
                else
                {
                    handle->ALSC_adj.ALSCSleepCounter = 15;
                    handle->ALSC_adj.ALSCState = COMPLEX_PAUSE;
                }
                break;

            case STABLE_PAUSE:
                handle->ALSC_adj.ALSCSleepCounter--;
                if (handle->ALSC_adj.ALSCSleepCounter == 0)
                    handle->ALSC_adj.ALSCState = STABLE_WATCH;
                break;

            case STABLE_WATCH:
                Result = Check_Shading_Performance((ISPAESample1_t *)handle->IqInput->tAvgs, handle->R_V, handle->B_V, handle->R_H, handle->B_H, &RCurr, &BCurr, ComplexTH, CheckRange, DebugLevel, handle->frameCnt, UniformLineTH);
                if (Result == 1)
                {
                    if (RCurr >= 255 && RCurr <= 257 && BCurr >= 255 && BCurr <= 257)
                    {
                        handle->ALSC_adj.ALSCSleepCounter = 15;
                        handle->ALSC_adj.ALSCState = STABLE_PAUSE;
                    }
                    else
                    {
                        handle->ALSC_adj.ALSCState = SHADING_CHK;
                        Check_Shading_Init(&handle->ALSC_adj, 1);
                    }
                }
                else
                {
                    handle->ALSC_adj.ALSCSleepCounter = 15;
                    handle->ALSC_adj.ALSCState = COMPLEX_PAUSE;
                }
                break;

            case NO_IMPROVE_PAUSE:
                handle->ALSC_adj.ALSCSleepCounter--;
                if (handle->ALSC_adj.ALSCSleepCounter == 0)
                {
                    handle->ALSC_adj.ALSCState = SHADING_CHK;
                    Check_Shading_Init(&handle->ALSC_adj, 1);
                }
                break;

            case STATE_ERR:
                if (handle->IqInput->tAvgs != NULL)
                {
                    handle->ALSC_adj.ALSCState = SHADING_CHK;
                    Check_Shading_Init(&handle->ALSC_adj, 1);
                }
                else
                {
                    handle->ALSC_adj.AdjustRatioR = (handle->ALSC_adj.AdjustRatioR * 9 + 256) / 10U;
                    handle->ALSC_adj.AdjustRatioB = (handle->ALSC_adj.AdjustRatioB * 9 + 256) / 10U;
                }
                break;

            case STATE_TESTING:
                if (DebugLevel == 1)
                {
                    Check_Shading_Performance((ISPAESample1_t *)handle->IqInput->tAvgs, handle->R_V, handle->B_V, handle->R_H, handle->B_H, &RCurr, &BCurr, ComplexTH, CheckRange, DebugLevel, handle->frameCnt, UniformLineTH);
                    handle->ALSC_adj.AdjustRatioR = 256;
                    handle->ALSC_adj.AdjustRatioB = 256;
                }
                else
                {
                    handle->ALSC_adj.ALSCState = SHADING_CHK;
                    Check_Shading_Init(&handle->ALSC_adj, 1);
                }
                break;

            default:
                break;
        }

        MaxAdjustR = (IQ_MAX(IQ_MIN(handle->IQAPI20.ALSC_ADJ.u16MaxAdjustR, 512), 256) * GlobalStrength + 256 * (100 - GlobalStrength)) / 100;
        MinAdjustR = (IQ_MAX(IQ_MIN(handle->IQAPI20.ALSC_ADJ.u16MinAdjustR, 256), 128) * GlobalStrength + 256 * (100 - GlobalStrength)) / 100;
        MaxAdjustB = (IQ_MAX(IQ_MIN(handle->IQAPI20.ALSC_ADJ.u16MaxAdjustB, 512), 256) * GlobalStrength + 256 * (100 - GlobalStrength)) / 100;
        MinAdjustB = (IQ_MAX(IQ_MIN(handle->IQAPI20.ALSC_ADJ.u16MinAdjustB, 256), 128) * GlobalStrength + 256 * (100 - GlobalStrength)) / 100;

        if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 240)
        {
            CamOsPrintf("%s  %d %d %d %d %d \n", __FUNCTION__, GlobalStrength, MaxAdjustR, MinAdjustR, MaxAdjustB, MinAdjustB);
        }

        if (handle->ALSC_adj.AdjustRatioR > MaxAdjustR)
            handle->ALSC_adj.AdjustRatioR = MaxAdjustR;
        else if (handle->ALSC_adj.AdjustRatioR < MinAdjustR)
            handle->ALSC_adj.AdjustRatioR = MinAdjustR;
        if (handle->ALSC_adj.AdjustRatioB > MaxAdjustB)
            handle->ALSC_adj.AdjustRatioB = MaxAdjustB;
        else if (handle->ALSC_adj.AdjustRatioB < MinAdjustB)
            handle->ALSC_adj.AdjustRatioB = MinAdjustB;

        if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 2)
        {
            CamOsPrintf("[%s][R]Gain= %d,Ratio= %d,[B]Gain= %d, Ratio= %d\n", State[handle->ALSC_adj.ALSCState], handle->ALSC_adj.AdjustRatioR, handle->ALSC_adj.LastRatioR, handle->ALSC_adj.AdjustRatioB, handle->ALSC_adj.LastRatioB);
        }

        for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
        {
            IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = (((IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] - 1024) * handle->ALSC_adj.AdjustRatioR) >> 8) + 1024;
            IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = (((IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] - 1024) * handle->ALSC_adj.AdjustRatioB) >> 8) + 1024;
        }
    }
    else
    {
        handle->ALSC_adj.ALSCInit = 0;
    }

    return 0;
}

int IQ_Patch_ALSC_P1(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_HDR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GAMA_16to12(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DPC(iq_handle_t *handle)
{
    MS_U8 u8DynamicDPRatio;

    u8DynamicDPRatio = IQ_DOINTER_TEMP(handle,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8DynamicDPRatio,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8DynamicDPRatio,
                                       handle->IQAPI20.TEMP.stManual.stParaAPI.u8DynamicDPRatio, 50);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_R)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_R)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GR)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GR)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GB)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_GB)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_B)[0] = IQ_CLIP(4095 - (4095 - IQ_U16(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_TH_B)[0]) * u8DynamicDPRatio / 50, 0, 4095);

    return 0;
}

int IQ_Patch_GE(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ANTICT(iq_handle_t *handle)
{
    MS_U8 u8CrosstalkRatio;

    u8CrosstalkRatio = IQ_DOINTER_TEMP(handle,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8CrosstalkRatio,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8CrosstalkRatio,
                                       handle->IQAPI20.TEMP.stManual.stParaAPI.u8CrosstalkRatio, 50);

    IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_SFT)[0] = IQ_CLIP(31 - (31 - IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_SFT)[0]) * u8CrosstalkRatio / 50, 0, 31);

    return 0;
}

inline int IQ_Patch_RGBIR(iq_handle_t *handle)
{
    if (handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG && IQ_U8(handle->iq_sub.IQ_RGBIR, RGBIR, DBG_IQ_RGBIR_EN)[0] != 0)
    {
        memset(IQ_PTR(handle->iq_sub.IQ_RGBIR, RGBIR, DBG_IQ_RGBIR_OFT_R_RATIO_BY_Y), 0, 36);
    }

    return 0;
}

inline int IQ_Patch_WDRLOC(iq_handle_t *handle)
{
    if (handle->IqInput->nMode == IQ_MODE_HDR && handle->doIPMode[ENU_WDRLOC] != IQ_OP_API20)
    {
        IQ_U8(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_EN)[0] = 1;
        memcpy(IQ_PTR(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V_HDR), IQ_PTR(handle->iq.IQ_WDRLOC[ISO_IND12], WDRLOC, DBG_IQ_WDRLOC_FB_V_HDR), 64);
    }

    return 0;
}

int IQ_Patch_SpikeNR(iq_handle_t *handle)
{
    MS_U8 u8NRDeSpikeRatio;

    u8NRDeSpikeRatio = IQ_DOINTER_TEMP(handle,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NRDeSpikeRatio,
                                       handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NRDeSpikeRatio,
                                       handle->IQAPI20.TEMP.stManual.stParaAPI.u8NRDeSpikeRatio, 50);

    IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] * u8NRDeSpikeRatio / 50, 15);

    return 0;
}

inline int IQ_Patch_SDC(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_DM(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_R2Y(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_NLM(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_XNR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YEE(iq_handle_t *handle)
{
    MS_U8 u8SharpnessRatio[2];
    MS_U8 i;

    for (i = 0; i < 2; i++)
    {
        u8SharpnessRatio[i] = IQ_DOINTER_TEMP(handle,
                                              handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8SharpnessRatio[i],
                                              handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8SharpnessRatio[i],
                                              handle->IQAPI20.TEMP.stManual.stParaAPI.u8SharpnessRatio[i], 50);
    }

    for (i = 0; i < 9; i++)
    {
        IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_P)[i] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_P)[i] * u8SharpnessRatio[0] / 50, 255);

        IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[i] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[i] * u8SharpnessRatio[1] / 50, 255);
    }

    return 0;
}

inline int IQ_Patch_SIIR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ACLUT(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_PFC(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GNR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_UVM(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRGBL(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_ADJUV(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_MXNR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_YUVGAMA(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YCUVM10(iq_handle_t *handle)
{
    MS_U8 u8SaturationRatio;

    u8SaturationRatio = IQ_DOINTER_TEMP(handle,
                                        handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8SaturationRatio,
                                        handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8SaturationRatio,
                                        handle->IQAPI20.TEMP.stManual.stParaAPI.u8SaturationRatio, 50);

    IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] * u8SaturationRatio / 50, 127);

    IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = IQ_MIN(IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] * u8SaturationRatio / 50, 127);

    if (handle->IQAPI20.CTG_Flag.uColorToGray == 1)
    {
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[0] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[1] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[2] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_UVM10_M)[3] = 0;
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_YC10_EN)[0] = 1;
    }

    return 0;
}

inline int IQ_Patch_COLORTRANS(iq_handle_t *handle)
{
    return 0;
}

#define IQ_IP_ITP_PRINT(BLK) \
    { \
        int i; \
        for (i = 0; i < IQ_NUM(BLK); i++) \
            if (IQ_Debug_Print_Flag) \
                CamOsPrintf("%s: %d \n", name##BLK[i], handle->doIPInterp[DBG_IQ_##BLK##_START + 1 + i]); \
    }

#define IQ_IP_SET_OFF(BLK, str) \
    IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK); \
    handle->doIPEn[ENU_##BLK] = IQ_OFF; \
    if (IQ_Debug_Print_Flag) \
        CamOsPrintf("%s %s \n", str, name_IP[ENU_##BLK]);

#define IQ_IP_RESET(BLK) \
    if (handle->doIPEn[ENU_##BLK] == IQ_OFF) \
    { \
        handle->doIPEn[ENU_##BLK] = IQ_ON; \
        handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ENU_##BLK); \
    } \
    if (IQ_Debug_Print_Flag) \
        CamOsPrintf("Reset %s \n", name_IP[ENU_##BLK]);

int IQ_IP_ITP_EnGet_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID)
{
    switch (ENU_ID)
    {
        case ENU_DECOMP:
            IQ_IP_ITP_PRINT(DECOMP)
            break;
        case ENU_BNR:
            IQ_IP_ITP_PRINT(BNR)
            break;
        case ENU_NR3D:
            IQ_IP_ITP_PRINT(NR3D)
            break;
        case ENU_OBC:
            IQ_IP_ITP_PRINT(OBC)
            break;
        case ENU_OBC_P1:
            IQ_IP_ITP_PRINT(OBC_P1)
            break;
        case ENU_LSC:
            IQ_IP_ITP_PRINT(LSC)
            break;
        case ENU_ALSC:
            IQ_IP_ITP_PRINT(ALSC)
            break;
        case ENU_HDR:
            IQ_IP_ITP_PRINT(HDR)
            break;
        case ENU_GAMA_16to12:
            IQ_IP_ITP_PRINT(GAMA_16to12)
            break;
        case ENU_DPC:
            IQ_IP_ITP_PRINT(DPC)
            break;
        case ENU_ANTICT:
            IQ_IP_ITP_PRINT(ANTICT)
            break;
        case ENU_RGBIR:
            IQ_IP_ITP_PRINT(RGBIR)
            break;
        case ENU_WDRLOC:
            IQ_IP_ITP_PRINT(WDRLOC)
            break;
        case ENU_SpikeNR:
            IQ_IP_ITP_PRINT(SpikeNR)
            break;
        case ENU_SDC:
            IQ_IP_ITP_PRINT(SDC)
            break;
        case ENU_DM:
            IQ_IP_ITP_PRINT(DM)
            break;
        case ENU_CCM:
            IQ_IP_ITP_PRINT(CCM)
            break;
        case ENU_HSV:
            IQ_IP_ITP_PRINT(HSV)
            break;
        case ENU_GAMA_C2A_ISP:
            IQ_IP_ITP_PRINT(GAMA_C2A_ISP)
            break;
        case ENU_R2Y:
            IQ_IP_ITP_PRINT(R2Y)
            break;
        case ENU_XNR:
            IQ_IP_ITP_PRINT(XNR)
            break;
        case ENU_YEE:
            IQ_IP_ITP_PRINT(YEE)
            break;
        case ENU_SIIR:
            IQ_IP_ITP_PRINT(SIIR)
            break;
        case ENU_PFC:
            IQ_IP_ITP_PRINT(PFC)
            break;
        case ENU_GNR:
            IQ_IP_ITP_PRINT(GNR)
            break;
        case ENU_UVM:
            IQ_IP_ITP_PRINT(UVM)
            break;
        case ENU_ADJUV:
            IQ_IP_ITP_PRINT(ADJUV)
            break;
        case ENU_MXNR:
            IQ_IP_ITP_PRINT(MXNR)
            break;
        case ENU_YUVGAMA:
            IQ_IP_ITP_PRINT(YUVGAMA)
            break;
        case ENU_YCUVM10:
            IQ_IP_ITP_PRINT(YCUVM10)
            break;
        case ENU_COLORTRANS:
            IQ_IP_ITP_PRINT(COLORTRANS)
            break;
        default:
            break;
    }

    return 0;
}

int IQ_IP_Bypass_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;

    switch (ENU_ID)
    {
        case ENU_DECOMP:
            IQ_U8(iq_sub->IQ_DECOMP, DECOMP, DBG_IQ_DECOMP_EN)[0] = 0;
            IQ_IP_SET_OFF(DECOMP, "Disable")
            break;
        case ENU_BNR:
            IQ_U8(iq_sub->IQ_BNR, BNR, DBG_IQ_BNR_EN)[0] = 0;
            IQ_IP_SET_OFF(BNR, "Disable")
            break;
        case ENU_NR3D:
            IQ_U8(iq_sub->IQ_NR3D, NR3D, DBG_IQ_NR3D_STR)[0] = 0;
            IQ_U8(iq_sub->IQ_NR3D, NR3D, DBG_IQ_NR3D_STR_FIR)[0] = 0;
            IQ_IP_SET_OFF(NR3D, "Disable")
            break;
        case ENU_OBC:
            IQ_U8(iq_sub->IQ_OBC, OBC, DBG_IQ_OBC_EN)[0] = 0;
            IQ_IP_SET_OFF(OBC, "Disable")
            break;
        case ENU_OBC_P1:
            IQ_U8(iq_sub->IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_EN)[0] = 0;
            IQ_IP_SET_OFF(OBC_P1, "Disable")
            break;
        case ENU_LSC:
            IQ_U8(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_EN)[0] = 0;
            IQ_IP_SET_OFF(LSC, "Disable")
            break;
        case ENU_ALSC:
            IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_EN)[0] = 0;
            IQ_IP_SET_OFF(ALSC, "Disable")
            break;
        case ENU_DPC:
            IQ_U8(iq_sub->IQ_DPC, DPC, DBG_IQ_DPC_EN)[0] = 0;
            IQ_IP_SET_OFF(DPC, "Disable")
            break;
        case ENU_ANTICT:
            IQ_U8(iq_sub->IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_EN)[0] = 0;
            IQ_IP_SET_OFF(ANTICT, "Disable")
            break;
        case ENU_WDRLOC:
            IQ_U8(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_EN)[0] = 0;
            IQ_IP_SET_OFF(WDRLOC, "Disable")
            break;
        case ENU_SpikeNR:
            IQ_U8(iq_sub->IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_EN)[0] = 0;
            IQ_IP_SET_OFF(SpikeNR, "Disable")
            break;
        case ENU_SDC:
            IQ_U8(iq_sub->IQ_SDC, SDC, DBG_IQ_SDC_EN)[0] = 0;
            IQ_IP_SET_OFF(SDC, "Disable")
            break;
        case ENU_DM:
            IQ_U8(iq_sub->IQ_DM, DM, DBG_IQ_DM_EN)[0] = 0;
            IQ_IP_SET_OFF(DM, "Disable")
            break;
        case ENU_CCM:
            IQ_U8(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_EN)[0] = 0;
            IQ_IP_SET_OFF(CCM, "Disable")
            break;
        case ENU_HSV:
            IQ_U8(iq_sub->IQ_HSV, HSV, DBG_IQ_HSV_EN)[0] = 0;
            IQ_IP_SET_OFF(HSV, "Disable")
            break;
        case ENU_GAMA_C2A_ISP:
            IQ_U8(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_EN)[0] = 0;
            IQ_IP_SET_OFF(GAMA_C2A_ISP, "Disable")
            break;
        case ENU_R2Y:
            IQ_U8(iq_sub->IQ_R2Y, R2Y, DBG_IQ_R2Y_EN)[0] = 0;
            IQ_IP_SET_OFF(R2Y, "Disable")
            break;
        case ENU_XNR:
            IQ_U8(iq_sub->IQ_XNR, XNR, DBG_IQ_XNR_EN)[0] = 0;
            IQ_IP_SET_OFF(XNR, "Disable")
            break;
        case ENU_YEE:
            IQ_U8(iq_sub->IQ_YEE, YEE, DBG_IQ_YEE_EE_MERGE_EN)[0] = 0;
            IQ_IP_SET_OFF(YEE, "Disable")
            break;
        case ENU_SIIR:
            IQ_U8(iq_sub->IQ_SIIR, SIIR, DBG_IQ_SIIR_EN)[0] = 0;
            IQ_IP_SET_OFF(SIIR, "Disable")
            break;
        case ENU_PFC:
            IQ_U8(iq_sub->IQ_PFC, PFC, DBG_IQ_PFC_EN)[0] = 0;
            IQ_IP_SET_OFF(PFC, "Disable")
            break;
        case ENU_GNR:
            IQ_U16(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_NRSTR)[0] = 0;
            IQ_U16(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_NRSTR)[1] = 0;
            IQ_U8(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_STR_BY_MOT_EN)[0] = 0;
            IQ_U8(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_STR_BY_HUE_EN)[0] = 0;
            IQ_U8(iq_sub->IQ_GNR, GNR, DBG_IQ_GNR_STR_BY_ROI_EN)[0] = 0;
            IQ_IP_SET_OFF(GNR, "Disable")
            break;
        case ENU_UVM:
            IQ_U8(iq_sub->IQ_UVM, UVM, DBG_IQ_UVM_STRENGTH)[0] = 0;
            IQ_U8(iq_sub->IQ_UVM, UVM, DBG_IQ_UVM_SAT_MOT_EN)[0] = 0;
            IQ_IP_SET_OFF(UVM, "Disable")
            break;
        case ENU_ADJUV:
            IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_UV_BY_Y_EN)[0] = 0;
            IQ_U8(iq_sub->IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_UV_BY_S_OPT)[0] = 0;
            IQ_IP_SET_OFF(ADJUV, "Disable")
            break;
        case ENU_MXNR:
            IQ_U8(iq_sub->IQ_MXNR, MXNR, DBG_IQ_MXNR_EN)[0] = 0;
            IQ_IP_SET_OFF(MXNR, "Disable")
            break;
        case ENU_YUVGAMA:
            IQ_U8(iq_sub->IQ_YUVGAMA, YUVGAMA, DBG_IQ_YUVGAMA_EN)[0] = 0;
            IQ_IP_SET_OFF(YUVGAMA, "Disable")
            break;
        case ENU_YCUVM10:
            IQ_U8(iq_sub->IQ_YCUVM10, YCUVM10, DBG_IQ_YC10_EN)[0] = 0;
            IQ_IP_SET_OFF(YCUVM10, "Disable")
            break;
        case ENU_COLORTRANS:
            IQ_U8(iq_sub->IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_MIX_EN)[0] = 0;
            IQ_IP_SET_OFF(COLORTRANS, "Disable")
            break;
        default:
            break;
    }

    return 0;
}

int IQ_IP_Reset_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID)
{
    switch (ENU_ID)
    {
        case ENU_DECOMP:
            IQ_IP_RESET(DECOMP)
            break;
        case ENU_BNR:
            IQ_IP_RESET(BNR)
            break;
        case ENU_NR3D:
            IQ_IP_RESET(NR3D)
            break;
        case ENU_OBC:
            IQ_IP_RESET(OBC)
            break;
        case ENU_OBC_P1:
            IQ_IP_RESET(OBC_P1)
            break;
        case ENU_LSC:
            IQ_IP_RESET(LSC)
            break;
        case ENU_ALSC:
            IQ_IP_RESET(ALSC)
            break;
        case ENU_HDR:
            IQ_IP_RESET(HDR)
            break;
        case ENU_GAMA_16to12:
            IQ_IP_RESET(GAMA_16to12)
            break;
        case ENU_DPC:
            IQ_IP_RESET(DPC)
            break;
        case ENU_ANTICT:
            IQ_IP_RESET(ANTICT)
            break;
        case ENU_RGBIR:
            IQ_IP_RESET(RGBIR)
            break;
        case ENU_WDRLOC:
            IQ_IP_RESET(WDRLOC)
            break;
        case ENU_SpikeNR:
            IQ_IP_RESET(SpikeNR)
            break;
        case ENU_SDC:
            IQ_IP_RESET(SDC)
            break;
        case ENU_DM:
            IQ_IP_RESET(DM)
            break;
        case ENU_CCM:
            IQ_IP_RESET(CCM)
            break;
        case ENU_HSV:
            IQ_IP_RESET(HSV)
            break;
        case ENU_GAMA_C2A_ISP:
            IQ_IP_RESET(GAMA_C2A_ISP)
            break;
        case ENU_R2Y:
            IQ_IP_RESET(R2Y)
            break;
        case ENU_XNR:
            IQ_IP_RESET(XNR)
            break;
        case ENU_YEE:
            IQ_IP_RESET(YEE)
            break;
        case ENU_SIIR:
            IQ_IP_RESET(SIIR)
            break;
        case ENU_PFC:
            IQ_IP_RESET(PFC)
            break;
        case ENU_GNR:
            IQ_IP_RESET(GNR)
            break;
        case ENU_UVM:
            IQ_IP_RESET(UVM)
            break;
        case ENU_ADJUV:
            IQ_IP_RESET(ADJUV)
            break;
        case ENU_MXNR:
            IQ_IP_RESET(MXNR)
            break;
        case ENU_YUVGAMA:
            IQ_IP_RESET(YUVGAMA)
            break;
        case ENU_YCUVM10:
            IQ_IP_RESET(YCUVM10)
            break;
        case ENU_COLORTRANS:
            IQ_IP_RESET(COLORTRANS)
            break;
        default:
            break;
    }

    return 0;
}

int IQ_IP_Special_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;

    switch (ENU_ID)
    {
        case ENU_ALSC:
            IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_EN)[0] = 1;
            for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
            {
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = 1024;
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] = 1024;
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = 1024;
                if (i % handle->uALSCTblW == 0)
                    IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = 0x1fff;
                if (i % handle->uALSCTblW == handle->uALSCTblW - 1)
                    IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] = 0x1fff;
                if (i < handle->uALSCTblH || i > handle->uALSCTblH * (handle->uALSCTblW - 1))
                    IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = 0x1fff;
            }
            IQ_IP_SET_OFF(ALSC, "Test Mload (outside larger):")
            break;
        case ENU_WDRLOC:
            IQ_U8(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_EN)[0] = 1;
            IQ_U16(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_STRENGTH)[0] = 255;
            for (i = 0; i < 32; i++)
            {
                if (handle->IqInput->nMode == IQ_MODE_HDR)
                    IQ_U16(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V_HDR)[i] = i * 128;
                else
                    IQ_U16(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V)[i] = i * 128;
            }
            IQ_IP_SET_OFF(WDRLOC, "Test Mload (bright image):")
            break;
        case ENU_GAMA_C2A_ISP:
            IQ_U8(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_EN)[0] = 1;
            for (i = 0; i < 256; i++)
            {
                IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_R)[i] = IQ_MIN(i * 32, 1023);
                IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_G)[i] = IQ_MIN(i * 32, 1023);
                IQ_U16(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_B)[i] = IQ_MIN(i * 32, 1023);
            }
            IQ_IP_SET_OFF(GAMA_C2A_ISP, "Test Mload (bright image):")
            break;
        case ENU_YUVGAMA:
            IQ_U8(iq_sub->IQ_YUVGAMA, YUVGAMA, DBG_IQ_YUVGAMA_EN)[0] = 1;
            for (i = 0; i < 128; i++)
            {
                IQ_U16(iq_sub->IQ_YUVGAMA, YUVGAMA, DBG_IQ_YUVGAMA_LUT_U)[i] = 0;
                IQ_U16(iq_sub->IQ_YUVGAMA, YUVGAMA, DBG_IQ_YUVGAMA_LUT_V)[i] = 0;
            }
            IQ_IP_SET_OFF(YUVGAMA, "Test Mload (gray image):")
            break;
        default:
            break;
    }

    return 0;
}

int IQ_Debug_Log(iq_handle_t *handle)
{
    MS_U16 IQ_Debug_Log_ID_Base_ITP = 0x400;
    MS_U16 IQ_Debug_Log_ID_Base_Bypass = 0x500;
    MS_U16 IQ_Debug_Log_ID_Base_Reset = 0x600;
    MS_U16 IQ_Debug_Log_ID_Base_Special = 0x700;
    MS_U16 IQ_Debug_Value;
    MS_U16 IQ_Debug_Log_Tag;
    MS_U16 IQ_Debug_Log_ID;
    MS_U8 IQ_Debug_Print_Flag = 0;
    MS_U8 i;

    IQ_Debug_Value = handle->IqInput->pNE0->dummy2;

    if (IQ_Debug_Value == 0 || IQ_Debug_Value == 0xdb)
    {
        if (handle->IQ_Debug_Log_ID != 0)
            handle->IQ_Debug_Log_ID = 0;
        if (handle->IQ_Debug_Log_ID_pre != 0)
            handle->IQ_Debug_Log_ID_pre = 0;
    }
    else
    {
        IQ_Debug_Log_ID = IQ_Debug_Value & 0xfff;
        handle->IQ_Debug_Log_ID = IQ_Debug_Log_ID;
        IQ_Debug_Log_Tag = IQ_Debug_Value >> 12;

        if (IQ_Debug_Log_Tag == 1 || handle->IQ_Debug_Log_ID_pre != IQ_Debug_Log_ID)
        {
            IQ_Debug_Print_Flag = 1;
        }

        handle->IQ_Debug_Log_ID_pre = IQ_Debug_Log_ID;

        if (IQ_Debug_Print_Flag == 1)
        {
            CamOsPrintf("[%s] Frame Count = %d, Debug Value = 0x%x \n", __FUNCTION__, handle->frameCnt, handle->IqInput->pNE0->dummy2);

            switch (IQ_Debug_Log_ID)
            {
                case 1:
                    CamOsPrintf("[%s] iso_ind_now = %d, AEGain_now = %d \n", __FUNCTION__, handle->iq_info3a.iso_ind_now, handle->iq_info3a.AEGain_now);
                    break;
                case 2:
                    CamOsPrintf("[%s] cct_ind_now = %d, cct_now = %d \n", __FUNCTION__, handle->iq_info3a.cct_ind_now, handle->iq_info3a.cct_now);
                    break;
                case 3:
                    CamOsPrintf("[%s] cct_ind_alsc_now = %d, cct_now = %d \n", __FUNCTION__, handle->iq_info3a.cct_ind_alsc_now, handle->iq_info3a.cct_now);
                    CamOsPrintf("[%s] cct_thr_alsc = (%d, %d, %d) \n", __FUNCTION__, handle->iq_info3a.cct_thr_alsc[0], handle->iq_info3a.cct_thr_alsc[1], handle->iq_info3a.cct_thr_alsc[2]);
                    break;
                case 0x102:
                    for (i = 0; i < 52; i++)
                        CamOsPrintf("[%s] doAPIen[%d] == %d \n", __FUNCTION__, i, handle->doAPIen[i]);
                    break;
                case 0x103:
                    for (i = 0; i < 50; i++)
                        CamOsPrintf("[%s] doIPMode[%d] == %d \n", __FUNCTION__, i, handle->doIPMode[i]);
                    break;
                case 0x104:
                    for (i = 0; i < 50; i++)
                        CamOsPrintf("[%s] doIPEn[%d] == %d \n", __FUNCTION__, i, handle->doIPEn[i]);
                    break;
                default:
                    break;
            }
        }

        if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_ITP && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Bypass)
        {
            IQ_IP_ITP_EnGet_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_ITP);
        }
        else if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_Bypass && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Reset)
        {
            IQ_IP_Bypass_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_Bypass);
            if (IQ_Debug_Log_ID == IQ_Debug_Log_ID_Base_Bypass + 0xff)
            {
                for (i = 0; i < ENU_BLKMAX; i++)
                {
                    if (i != ENU_DM && i != ENU_R2Y)
                        IQ_IP_Bypass_ALL(handle, IQ_Debug_Print_Flag, i);
                }
            }
        }
        else if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_Reset && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Special)
        {
            IQ_IP_Reset_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_Reset);
            if (IQ_Debug_Log_ID == IQ_Debug_Log_ID_Base_Reset + 0xff)
            {
                for (i = 0; i < ENU_BLKMAX; i++)
                    IQ_IP_Reset_ALL(handle, IQ_Debug_Print_Flag, i);
            }
        }
        else if (IQ_Debug_Log_ID >= IQ_Debug_Log_ID_Base_Special && IQ_Debug_Log_ID < IQ_Debug_Log_ID_Base_Special + 0x100)
        {
            IQ_IP_Special_ALL(handle, IQ_Debug_Print_Flag, IQ_Debug_Log_ID - IQ_Debug_Log_ID_Base_Special);
        }
    }

    return 0;
}

int IQ_Yuv2Bayer_Init(iq_handle_t *handle)
{
    MS_S32 i;

    for (i = 0; i < ENU_BLKMAX; i++)
    {
        if (i != ENU_DM && i != ENU_R2Y)
            IQ_IP_Bypass_ALL(handle, 0, i);
    }

    return 0;
}

inline int IQ_Yuv2Bayer_UpdateIPStatus(iq_handle_t *handle, MS_U8 ip_ind)
{
    if (ip_ind == ENU_BNR ||
        ip_ind == ENU_NR3D ||
        ip_ind == ENU_WDRLOC ||
        ip_ind == ENU_DM ||
        ip_ind == ENU_CCM ||
        ip_ind == ENU_HSV ||
        ip_ind == ENU_GAMA_C2A_ISP ||
        ip_ind == ENU_YEE ||
        ip_ind == ENU_GNR)
    {
        if (handle->doIPMode[ip_ind] == IQ_OP_API20)
        {
            handle->doIPEn[ip_ind] = IQ_ON;
            if (ip_ind == ENU_NR3D)
                handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ip_ind);
        }
        else
        {
            handle->doIPEn[ip_ind] = IQ_OFF;
            if (ip_ind != ENU_DM && ip_ind != ENU_R2Y)
                IQ_IP_Bypass_ALL(handle, 0, ip_ind);
        }
    }
    else
    {
        handle->doIPEn[ip_ind] = IQ_OFF;
    }

    return 0;
}

int IQ_Yuv_Init(iq_handle_t *handle)
{
    MS_S32 i;

    for (i = 0; i < ENU_BLKMAX; i++)
    {
        IQ_IP_Bypass_ALL(handle, 0, i);
    }

    return 0;
}

int IQ_Yuv_UpdateIPStatus(iq_handle_t *handle, MS_U8 ip_ind)
{
    if (ip_ind == ENU_XNR ||
        ip_ind == ENU_YEE ||
        ip_ind == ENU_SIIR ||
        ip_ind == ENU_GNR ||
        ip_ind == ENU_UVM ||
        ip_ind == ENU_ADJUV ||
        ip_ind == ENU_MXNR ||
        ip_ind == ENU_YUVGAMA ||
        ip_ind == ENU_YCUVM10 ||
        ip_ind == ENU_COLORTRANS)
    {
        if (handle->doIPMode[ip_ind] == IQ_OP_API20)
        {
            handle->doIPEn[ip_ind] = IQ_ON;
        }
        else
        {
            handle->doIPEn[ip_ind] = IQ_OFF;
            IQ_IP_Bypass_ALL(handle, 0, ip_ind);
        }
    }
    else
    {
        handle->doIPEn[ip_ind] = IQ_OFF;
    }

    return 0;
}

int hal_IQ_InitTriggerMode(iq_handle_t *handle)
{
    int i;

    handle->doISOCnt = 0;
    handle->doCCTCnt = 0;

    handle->doIP[ENU_DECOMP] = IQ_PA_ISO;
    handle->doIP[ENU_BNR] = IQ_PA_ISO;
    handle->doIP[ENU_NR3D] = IQ_PA_ISO;
    handle->doIP[ENU_OBC] = IQ_PA_ISO;
    handle->doIP[ENU_OBC_P1] = IQ_PA_ISO;
    handle->doIP[ENU_LSC] = IQ_PA_CCT;
    handle->doIP[ENU_ALSC] = IQ_PA_CCT;
    handle->doIP[ENU_HDR] = IQ_PA_ALL;
    handle->doIP[ENU_GAMA_16to12] = IQ_PA_ISO;
    handle->doIP[ENU_DPC] = IQ_PA_ISO;
    handle->doIP[ENU_ANTICT] = IQ_PA_ISO;
    handle->doIP[ENU_RGBIR] = IQ_PA_ISO;
    handle->doIP[ENU_WDRLOC] = IQ_PA_ISO;
    handle->doIP[ENU_SpikeNR] = IQ_PA_ISO;
    handle->doIP[ENU_SDC] = IQ_PA_ISO;
    handle->doIP[ENU_DM] = IQ_PA_ISO;
    handle->doIP[ENU_CCM] = IQ_PA_ALL;
    handle->doIP[ENU_HSV] = IQ_PA_ALL;
    handle->doIP[ENU_GAMA_C2A_ISP] = IQ_PA_ISO;
    handle->doIP[ENU_R2Y] = IQ_PA_ISO;
    handle->doIP[ENU_XNR] = IQ_PA_ISO;
    handle->doIP[ENU_YEE] = IQ_PA_ISO;
    handle->doIP[ENU_SIIR] = IQ_PA_ISO;
    handle->doIP[ENU_PFC] = IQ_PA_ALL;
    handle->doIP[ENU_GNR] = IQ_PA_ISO;
    handle->doIP[ENU_UVM] = IQ_PA_ISO;
    handle->doIP[ENU_ADJUV] = IQ_PA_ISO;
    handle->doIP[ENU_MXNR] = IQ_PA_ISO;
    handle->doIP[ENU_YUVGAMA] = IQ_PA_ISO;
    handle->doIP[ENU_YCUVM10] = IQ_PA_ISO;
    handle->doIP[ENU_COLORTRANS] = IQ_PA_ISO;
    handle->doIP[ENU_EFFECT] = IQ_PA_ALL;

    handle->doIP[ENU_ITP] = IQ_PA_INIT;
    handle->doIP[ENU_IQINFO] = IQ_PA_INIT;
    handle->doIP[ENU_SHOWLUT] = IQ_PA_INIT;
    handle->doIP[ENU_INDTBL] = IQ_PA_INIT;
    handle->doIP[ENU_TEMPTURE] = IQ_PA_INIT;
    handle->doIP[ENU_PARAINTER] = IQ_PA_INIT;

    for (i = 0; i < ENU_BLKMAX; i++)
    {
        if (handle->doIP[i] != IQ_PA_INIT && handle->doIP[i] != IQ_PA_KEEP)
        {
            handle->doALL[handle->doALLCnt] = i;
            handle->doALLCnt++;

            if (handle->doIP[i] == IQ_PA_ALL || handle->doIP[i] == IQ_PA_ISO)
            {
                handle->doISO[handle->doISOCnt] = i;
                handle->doISOCnt++;
            }

            if (handle->doIP[i] == IQ_PA_ALL || handle->doIP[i] == IQ_PA_CCT)
            {
                handle->doCCT[handle->doCCTCnt] = i;
                handle->doCCTCnt++;
            }
        }

        handle->doIPMode[i] = IQ_OP_TUN;
        handle->doIPTrig[i] = IQ_IP_TRIG_KEEP;
        handle->doIPStatus[i] = 255;
    }

    return 0;
}

int hal_IQ_InitIPstatus(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < ENU_BLKMAX; i++)
        handle->doIPEn[i] = IQ_ON;

    return 0;
}

int hal_IQ_InitParameters(iq_handle_t *handle)
{
    handle->ne0.ne_inten_blknum_lb = 16;
    handle->ne0.ne_noise_mean_lb = 32;
    handle->ne0.ne_noise_std_lb = 32;
    handle->ne0.ne_learn_rate = 1;
    memset(handle->ne0.cal_motion_th, 64, sizeof(handle->ne0.cal_motion_th));
    memset(handle->ne0.cal_motion_gain, 64, sizeof(handle->ne0.cal_motion_gain));
    memset(handle->ne0.out_reg_blk_sad_min, 0, sizeof(handle->ne0.out_reg_blk_sad_min));
    memset(handle->ne0.out_reg_noise_mean, 0, sizeof(handle->ne0.out_reg_noise_mean));
    memset(handle->ne0.out_reg_noise_std, 0, sizeof(handle->ne0.out_reg_noise_std));

    handle->ne1.ne_inten_blknum_lb = 16;
    handle->ne1.ne_noise_mean_lb = 32;
    handle->ne1.ne_noise_std_lb = 32;
    handle->ne1.ne_learn_rate = 1;
    memset(handle->ne1.cal_motion_th, 64, sizeof(handle->ne1.cal_motion_th));
    memset(handle->ne1.cal_motion_gain, 64, sizeof(handle->ne1.cal_motion_gain));
    memset(handle->ne1.out_reg_blk_sad_min, 0, sizeof(handle->ne1.out_reg_blk_sad_min));
    memset(handle->ne1.out_reg_noise_mean, 0, sizeof(handle->ne1.out_reg_noise_mean));
    memset(handle->ne1.out_reg_noise_std, 0, sizeof(handle->ne1.out_reg_noise_std));

    if (handle->IqInput->nMode == IQ_MODE_YUV2BAYER)
    {
        IQ_Yuv2Bayer_Init(handle);
    }
    else if (handle->IqInput->nMode == IQ_MODE_YUV)
    {
        IQ_Yuv_Init(handle);
    }

    return 0;
}

int hal_IQ_Set_INIT(iq_handle_t *handle)
{
    IQ_SET_INIT(handle, IQ_OP_TUN);
    IQ_SET_ITP(handle, IQ_OP_TUN);

    return 0;
}

int hal_IQ_Set_ALL(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod)
{
    MS_U8 cctind = handle->iq_info3a.cct_ind_now;

    if (handle->IqInput->nMode == IQ_MODE_YUV2BAYER && mod != IQ_OP_TUN)
        IQ_Yuv2Bayer_UpdateIPStatus(handle, ip_ind);
    else if (handle->IqInput->nMode == IQ_MODE_YUV && mod != IQ_OP_TUN)
        IQ_Yuv_UpdateIPStatus(handle, ip_ind);

    if (handle->doIPEn[ip_ind] == IQ_OFF)
        return 0;

    if (handle->doIPStatus[ip_ind] == handle->frameCnt && handle->doIPStatus[ip_ind] != 0)
        return 0;

    handle->doIPStatus[ip_ind] = handle->frameCnt;

    switch (ip_ind)
    {
        case ENU_DECOMP:
            IQ_SET_PARA_ONE(DECOMP, mod)
            break;
        case ENU_BNR:
            IQ_SET_PARA_ISO(BNR, isoind, mod)
            break;
        case ENU_NR3D:
            IQ_SET_PARA_ISO(NR3D, isoind, mod)
            break;
        case ENU_OBC:
            IQ_SET_PARA_ISO(OBC, isoind, mod)
            break;
        case ENU_OBC_P1:
            IQ_SET_PARA_ISO(OBC_P1, isoind, mod)
            break;
        case ENU_LSC:
            IQ_SET_PARA_CCT(LSC, mod)
            break;
        case ENU_ALSC:
            IQ_SET_PARA_CCT(ALSC, mod)
            break;
        case ENU_HDR:
            IQ_SET_PARA_ISO(HDR, isoind, mod)
            break;
        case ENU_GAMA_16to12:
            IQ_SET_PARA_ONE(GAMA_16to12, mod)
            break;
        case ENU_DPC:
            IQ_SET_PARA_ISO(DPC, isoind, mod)
            break;
        case ENU_ANTICT:
            IQ_SET_PARA_ISO(ANTICT, isoind, mod)
            break;
        case ENU_RGBIR:
            IQ_SET_PARA_ISO(RGBIR, isoind, mod)
            break;
        case ENU_WDRLOC:
            IQ_SET_PARA_ISO(WDRLOC, isoind, mod)
            break;
        case ENU_SpikeNR:
            IQ_SET_PARA_ISO(SpikeNR, isoind, mod)
            break;
        case ENU_SDC:
            IQ_SET_PARA_ONE(SDC, mod)
            break;
        case ENU_DM:
            IQ_SET_PARA_ISO(DM, isoind, mod)
            break;
        case ENU_CCM:
            IQ_SET_CCM(handle, isoind, cctind, mod);
        case ENU_HSV:
            IQ_SET_HSV(handle, isoind, cctind, mod);
            break;
        case ENU_GAMA_C2A_ISP:
            IQ_SET_PARA_ISO(GAMA_C2A_ISP, isoind, mod)
            break;
        case ENU_R2Y:
            IQ_SET_PARA_ONE(R2Y, mod)
            break;
        case ENU_XNR:
            IQ_SET_PARA_ISO(XNR, isoind, mod)
            break;
        case ENU_YEE:
            IQ_SET_PARA_ISO(YEE, isoind, mod)
            break;
        case ENU_SIIR:
            IQ_SET_PARA_ISO(SIIR, isoind, mod)
            break;
        case ENU_PFC:
            IQ_SET_PARA_ISO(PFC, isoind, mod)
            break;
        case ENU_GNR:
            IQ_SET_PARA_ISO(GNR, isoind, mod)
            break;
        case ENU_UVM:
            IQ_SET_PARA_ISO(UVM, isoind, mod)
            break;
        case ENU_ADJUV:
            IQ_SET_PARA_ISO(ADJUV, isoind, mod)
            break;
        case ENU_MXNR:
            IQ_SET_PARA_ISO(MXNR, isoind, mod)
            break;
        case ENU_YUVGAMA:
            IQ_SET_PARA_ISO(YUVGAMA, isoind, mod)
            break;
        case ENU_YCUVM10:
            IQ_SET_PARA_ISO(YCUVM10, isoind, mod)
            break;
        case ENU_COLORTRANS:
            IQ_SET_PARA_ONE(COLORTRANS, mod)
            break;
        default:
            break;
    }

    return 0;
}

int hal_DoIQ(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;

    if (handle->IqInput->nMultiLS_CaliCCMUpdate == MS_TRUE)
        hal_IQ_Set_ALL(handle, ENU_CCM, isoind, handle->doIPMode[ENU_CCM]);

    if (handle->IQAPI20.CTG_Flag.uGrayToColor == 1 || handle->IQAPI20.CTG_Flag.uColorToGray == 1)
        hal_IQ_Set_ALL(handle, ENU_YCUVM10, isoind, handle->doIPMode[ENU_YCUVM10]);

    if (handle->IqInput->nMode == IQ_MODE_HDR)
        hal_IQ_Set_ALL(handle, ENU_HDR, isoind, handle->doIPMode[ENU_HDR]);

    IQ_Patch_NR3D_bAEAccControlMdThGain(handle);

    return 0;
}

int hal_DoIQPerFrame(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;

    if (handle->IqInput->nTotalGain != handle->nTotalGain_past || handle->IqInput->nIspGain != handle->nIspGain_past ||
        handle->IqInput->nIspGainHDR != handle->nIspGainHDR_past)
    {
        handle->nTotalGain_past = handle->IqInput->nTotalGain;
        handle->nIspGain_past = handle->IqInput->nIspGain;
        handle->nIspGainHDR_past = handle->IqInput->nIspGainHDR;

        hal_IQ_Set_ALL(handle, ENU_OBC, isoind, handle->doIPMode[ENU_OBC]);
        hal_IQ_Set_ALL(handle, ENU_OBC_P1, isoind, handle->doIPMode[ENU_OBC_P1]);
    }

    hal_IQ_Set_ALL(handle, ENU_WDRLOC, isoind, handle->doIPMode[ENU_WDRLOC]);

    IQ_Patch_NR3D_bAEAccControlMdThGain(handle);

    if (handle->IQAPI20.APITrigger.APICHK[API20_CTG] == 1)
    {
        hal_IQ_API20_SET_ALL(handle, API20_CTG, isoind);
        IQ_SET_PARA_ISO(YCUVM10, isoind, handle->doIPMode[ENU_YCUVM10])
        handle->IQAPI20.APITrigger.APICHK[API20_CTG] = 0;
    }

    if (handle->IQAPI20.ADAPT_GMA.bEnable == SS_TRUE && handle->IQAPI20.GMA.bEnable == SS_TRUE)
    {
        hal_IQ_API20_SET_ALL(handle, API20_GMA, isoind);
        hal_IQ_Set_ALL(handle, ENU_GAMA_C2A_ISP, isoind, handle->doIPMode[ENU_GAMA_C2A_ISP]);
    }

    if (handle->IQAPI20.ALSC_ADJ.bEnable == SS_TRUE)
    {
        hal_IQ_Set_ALL(handle, ENU_ALSC, isoind, handle->doIPMode[ENU_ALSC]);
    }
    else
    {
        if (handle->ALSC_adj.ALSCInit == 1)
        {
            hal_IQ_Set_ALL(handle, ENU_ALSC, isoind, handle->doIPMode[ENU_ALSC]);
        }
        handle->ALSC_adj.ALSCInit = 0;
    }

    IQ_Debug_Log(handle);

    return 0;
}
