#include "isp_macros.h"

unsigned long DRV_IQ_RWCFG_InitDbgBufInfo(void)
{
    int i;
    u32 uBufferOffset;
    DBG_ITEM *pG_dbgItems;

    uBufferOffset = 0;
    for (i = 0; i < 1425; i++)
    {
        pG_dbgItems = &g_dbgItems[i];
        pG_dbgItems->uBufferOffset = uBufferOffset;
        switch (pG_dbgItems->eType & 0x1f)
        {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                uBufferOffset += 16;
                break;
            case 8:
            case 9:
            case 15:
            case 16:
                uBufferOffset = (u32)pG_dbgItems->N * (u32)pG_dbgItems->M + uBufferOffset + 4;
                break;
            case 10:
            case 11:
            case 17:
            case 18:
                uBufferOffset = uBufferOffset + 4 + (u32)pG_dbgItems->N * (u32)pG_dbgItems->M * 2;
                break;
            case 12:
            case 13:
            case 19:
            case 20:
                uBufferOffset = uBufferOffset + 4 + (u32)pG_dbgItems->N * (u32)pG_dbgItems->M * 4;
        }
    }
    return uBufferOffset;
}

int IQ_PARAMETER_TYPE(int type)
{
    if (type == 2 || type == 3 || (type == 10 || type == 11) || (type == 17 || type == 18))
    {
        return 2;
    }
    if (type == 4 || type == 5 || (type == 12 || type == 13))
    {
        return 4;
    }
    if (type == 19 || type == 20)
    {
        return 4;
    }
    return 1;
}

int DRV_IQ_RWCFG_InitDbgBuf(void **hnd)
{
    dbgbuf_handle_t *pHnd;
    unsigned long bufSize;

    pHnd = CamOsMemCalloc(1, sizeof(dbgbuf_handle_t));
    *hnd = pHnd;
    if (pHnd == NULL)
    {
        return -1;
    }
    bufSize = DRV_IQ_RWCFG_InitDbgBufInfo();
    pHnd->u4DbgBufSize = bufSize;
    pHnd->pDbgBuf = CamOsMemCalloc(1, bufSize);
    if (pHnd->pDbgBuf == NULL)
    {
        CamOsMemRelease(pHnd);
        *hnd = NULL;
        return -1;
    }
    return 0;
}

int DRV_IQ_RWCFG_GetDbgBufSize(ISP_CFG_BUF_HANDLE hnd)
{
    dbgbuf_handle_t *dbgbufHandle = hnd;

    return dbgbufHandle->u4DbgBufSize;
}

int DRV_IQ_RWCFG_InitBinInfo(ISP_CFG_BUF_HANDLE hnd, void *buffer)
{
    int i;
    int checksum;
    dbgbuf_handle_t *cameraInfo = hnd;

    CamOsMemcpy(cameraInfo->pDbgBuf, (u8 *)buffer + 8, cameraInfo->u4DbgBufSize);
    checksum = 0;
    for (i = 0; i != (cameraInfo->u4DbgBufSize >> 2); i++)
    {
        checksum += *(int *)(cameraInfo->pDbgBuf + i * 4);
    }
    return checksum;
}

int DRV_IQ_RWCFG_ReleaseDBGInfo(ISP_CFG_BUF_HANDLE **hnd)
{
    dbgbuf_handle_t *pHnd = (dbgbuf_handle_t *)*hnd;

    if (pHnd == NULL)
    {
        return 0;
    }
    CamOsMemRelease(pHnd->pDbgBuf);
    pHnd->pDbgBuf = NULL;
    pHnd->u4DbgBufSize = 0;
    CamOsMemRelease(*hnd);
    *hnd = NULL;
    return 0;
}

int DRV_IQ_RWCFG_GetCfgInfoByEnum(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf, iq_cfg_info *info)
{
    u8 row;
    u16 col;
    u32 uBufferOffset;
    DBG_ITEM *pG_dbgItems;

    pG_dbgItems = &g_dbgItems[dbg_item_tag];
    row = pG_dbgItems->N;
    uBufferOffset = pG_dbgItems->uBufferOffset;
    col = pG_dbgItems->M;
    info->type = pG_dbgItems->eType;
    info->offset = uBufferOffset;
    info->col = col;
    info->row = row;
    return 0;
}

int DRV_IQ_RWCFG_SetCfgByEnum(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf)
{
    dbgbuf_handle_t *camerainfo = hnd;
    int ret;
    DBG_ITEM *pG_dbgItems;

    pG_dbgItems = &g_dbgItems[dbg_item_tag];
    ret = IQ_PARAMETER_TYPE(pG_dbgItems->eType);
    CamOsMemcpy(camerainfo->pDbgBuf + pG_dbgItems->uBufferOffset + 4, buf, ret * (u32)pG_dbgItems->N * (u32)pG_dbgItems->M);
    return 0;
}

int DRV_IQ_RWCFG_GetCfgByEnum(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf)
{
    dbgbuf_handle_t *camerainfo = hnd;
    int ret;
    DBG_ITEM *pG_dbgItems;

    pG_dbgItems = &g_dbgItems[dbg_item_tag];
    ret = IQ_PARAMETER_TYPE(pG_dbgItems->eType);
    CamOsMemcpy(buf, camerainfo->pDbgBuf + pG_dbgItems->uBufferOffset + 4, ret * (u32)pG_dbgItems->N * (u32)pG_dbgItems->M);
    return 0;
}

int DRV_IQ_RWCFG_GetCfgByEnumPtr(ISP_CFG_BUF_HANDLE hnd, DBG_TAG dbg_item_tag, void **buf)
{
    dbgbuf_handle_t *camerainfo = hnd;

    *buf = camerainfo->pDbgBuf + g_dbgItems[dbg_item_tag].uBufferOffset + 4;
    return 0;
}
