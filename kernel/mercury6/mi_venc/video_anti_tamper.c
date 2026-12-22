#include "mi_common_datatype.h"
#include "video_anti_tamper.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "cam_os_wrapper.h"

#define VAT_BANK_NUM 4
#define VAT_TIMESTAMP_PERIOD 900

static MI_VENC_VAT_TimeStamp_t at_tStamp;
static MI_VENC_VAT_CustomID_t g_CusID = {{0xFF, 0xFF, 0xFF, 0xFF, 0xFF}};

inline void MI_VENC_VAT_CheckSum(MI_VENC_VAT_CTX_t *ctx, MI_PHY data, int len)
{
}

MI_S32 MI_VENC_VAT_RBSPtoEBSP(unsigned char *ebsp, unsigned char *rbsp, int rbsp_size)
{
    int j = 0;
    int count = 0;
    int i;

    for (i = 0; i < rbsp_size; i++)
    {
        if (count == 2 && (rbsp[i] & 0xFC) == 0)
        {
            ebsp[j++] = 0x03;
            count = 0;
        }
        ebsp[j] = rbsp[i];
        if (rbsp[i] == 0x00)
            count++;
        else
            count = 0;
        j++;
    }
    return j;
}

MI_S32 MI_VENC_VAT_SetCustomID(MI_VENC_VAT_CustomID_t pCus)
{
    int i;

    for (i = 0; i < sizeof(g_CusID.id); i++)
        g_CusID.id[i] = pCus.id[i];
    return 0;
}

MI_U32 MI_VENC_VAT_GetCFDOffset(MI_U8 *data, MI_U32 len)
{
    MI_U32 i, parse_len;
    MI_U32 h264_type, h265_type;
    MI_U32 mask;

    if (len < 4 || !data)
        return 0;

    parse_len = len < 300 ? len - 4 : 300;
    mask = (data[0] << 16) | (data[1] << 8) | data[2];
    for (i = 0; i < parse_len; i++)
    {
        mask = (mask << 8) + data[i + 3];
        if (mask == 0x00000001)
        {
            h264_type = data[i + 4] & 0x1F;
            h265_type = (data[i + 4] & 0x7E) >> 1;
            if (h264_type == 1 || h264_type == 5)
                return i;
            if (h265_type == 1 || h265_type == 2 || h265_type == 19)
                return i;
        }
    }
    return MI_ERR_VENC_UNEXIST;
}

MI_S32 MI_VENC_VAT_GetAntiTamperBytes(MI_PHY data, MI_U32 len, MI_U8 *insert_data)
{
    int i, BSO, QBS, CFDS;
    MI_U8 tmp;
    MI_U8 version = 0;
    int BankSize;

    if (!data || !insert_data || !len)
        return 0;

    insert_data[0] = version;

    if (len < 0x1000000)
        QBS = (((g_CusID.id[2] << 16) | (g_CusID.id[3] << 8) | g_CusID.id[4]) & 0x45C409) ^ len;
    else
        QBS = 0xFFFFFF;
    insert_data[1] = QBS >> 16;
    insert_data[2] = QBS >> 8;
    insert_data[3] = QBS;

    {
        CamOsTimespec_t ts;

        CamOsGetMonotonicTime(&ts);
        if (at_tStamp.high == ts.nSec / VAT_TIMESTAMP_PERIOD)
        {
            at_tStamp.low++;
        }
        else
        {
            at_tStamp.high = ts.nSec / VAT_TIMESTAMP_PERIOD;
            at_tStamp.low = 0;
        }
        insert_data[4] = at_tStamp.high >> 8;
        insert_data[5] = at_tStamp.high;
        insert_data[6] = at_tStamp.low >> 8;
        insert_data[7] = at_tStamp.low;
    }

    if (QBS < 32 || QBS == 0xFFFFFF)
    {
        int rand_num = 0;

        memset(&insert_data[8], rand_num, VAT_BANK_NUM * sizeof(MI_VENC_VAT_CTX_t));
    }
    else
    {
        BankSize = len / VAT_BANK_NUM;
        for (i = 0; i < VAT_BANK_NUM; i++)
        {
            MI_VENC_VAT_CTX_t ctx;

            memset(&ctx, 0, sizeof(ctx));
            BSO = i * BankSize;
            CFDS = (i == VAT_BANK_NUM - 1) ? (int)len - BSO : BankSize;
            MI_VENC_VAT_CheckSum(&ctx, data + BSO, CFDS);
            memcpy(&insert_data[8 + i * sizeof(ctx)], ctx.code, sizeof(ctx.code));
        }
    }

    {
        MI_U64 uuid = 0;

        for (i = 0; i < 6; i++)
        {
            tmp = (uuid >> (i * 8)) & 0xFF;
            insert_data[32 + i] = tmp;
        }
    }
    for (i = 0; i < sizeof(g_CusID.id); i++)
        insert_data[38 + i] = g_CusID.id[i];
    insert_data[43] = 's';

    return 0;
}
