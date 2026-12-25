#include "ispalgo_types.h"
#include "dbg_id.h"
#include "drv_ms_rwcfg.h"
#include "dbg_buf.h"
#include "cam_os_wrapper.h"

long unsigned int Cfg_InitDbgBufInfo(DBG_ITEM **pDbgItems);
int IQ_PARAMETER_TYPE(int type);
int Cfg_InitDbgBuf(void **hnd);
int Cfg_GetDbgBufSize(ISP_DBGBUF_HANDLE hnd);
int cfg_InitBinInfo(ISP_DBGBUF_HANDLE hnd, void *buffer);
int cfg_ReleaseDBGInfo(ISP_DBGBUF_HANDLE **hnd);
int cfg_getcfg_info_byenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf, iq_cfg_info *info);
int cfg_setcfgbyenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf);
int cfg_getcfgbyenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf);
int cfg_getcfgbyenum_ptr(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void **buf);

long unsigned int Cfg_InitDbgBufInfo(DBG_ITEM **pDbgItems)
{
    long unsigned int u4BufferLength = 0;
    long unsigned int u4ItemNumber = Dbg_ItemNum;
    long unsigned int u4HeaderSize = sizeof(long unsigned int);
    long unsigned int u4TagSize = sizeof(DBG_DATABUFFER_ITEM);
    int datatype;
    int i;

    for (i = 0; i < u4ItemNumber; i++)
    {
        Dbg_Items[i].uBufferOffset = u4BufferLength;

        datatype = Dbg_Items[i].eType & ~0xE0;
        switch (datatype)
        {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                u4BufferLength += u4TagSize;
                break;
            case 8:
            case 9:
            case 15:
            case 16:
                u4BufferLength += u4HeaderSize;
                u4BufferLength += Dbg_Items[i].M * Dbg_Items[i].N;
                break;
            case 10:
            case 11:
            case 17:
            case 18:
                u4BufferLength += u4HeaderSize;
                u4BufferLength += Dbg_Items[i].M * Dbg_Items[i].N * 2;
                break;
            case 12:
            case 13:
            case 19:
            case 20:
                u4BufferLength += u4HeaderSize;
                u4BufferLength += Dbg_Items[i].M * Dbg_Items[i].N * 4;
                break;
            default:
                break;
        }
    }

    return u4BufferLength;
}

int IQ_PARAMETER_TYPE(int type)
{
    if (type == 2 || type == 3 || type == 10 || type == 11 ||
        type == 17 || type == 18)
    {
        return 2;
    }
    else if (type == 4 || type == 5 || type == 12 || type == 13 ||
             type == 19 || type == 20)
    {
        return 4;
    }
    else
    {
        return 1;
    }
}

int Cfg_InitDbgBuf(void **hnd)
{
    dbgbuf_handle_t *dbgbuf_handle;

    *hnd = dbgbuf_handle = (dbgbuf_handle_t *)CamOsMemCalloc(1, sizeof(dbgbuf_handle_t));

    dbgbuf_handle->u4DbgBufSize = Cfg_InitDbgBufInfo(NULL);
    dbgbuf_handle->pDbgBuf = (MS_U8 *)CamOsMemCalloc(1, dbgbuf_handle->u4DbgBufSize);

    return 0;
}

int Cfg_GetDbgBufSize(ISP_DBGBUF_HANDLE hnd)
{
    dbgbuf_handle_t *dbgbuf_handle = (dbgbuf_handle_t *)hnd;

    return dbgbuf_handle->u4DbgBufSize;
}

int cfg_InitBinInfo(ISP_DBGBUF_HANDLE hnd, void *buffer)
{
    int i;
    int checksum = 0;
    dbgbuf_handle_t *CameraInfo = (dbgbuf_handle_t *)hnd;

    memcpy(CameraInfo->pDbgBuf, (MS_U8 *)buffer + 8, CameraInfo->u4DbgBufSize);

    for (i = 0; i < CameraInfo->u4DbgBufSize / 4; i++)
        checksum += ((int *)CameraInfo->pDbgBuf)[i];

    return checksum;
}

int cfg_ReleaseDBGInfo(ISP_DBGBUF_HANDLE **hnd)
{
    dbgbuf_handle_t *dbgbuf_handle;

    dbgbuf_handle = (dbgbuf_handle_t *)*hnd;

    CamOsMemRelease(dbgbuf_handle->pDbgBuf);
    dbgbuf_handle->pDbgBuf = NULL;
    dbgbuf_handle->u4DbgBufSize = 0;
    CamOsMemRelease(*hnd);
    *hnd = NULL;

    return 0;
}

int cfg_getcfg_info_byenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf, iq_cfg_info *info)
{
    DBG_ITEM item;

    item = Dbg_Items[dbg_item_tag];

    info->col = item.M;
    info->row = item.N;
    info->type = item.eType;
    info->offset = item.uBufferOffset;

    return 0;
}

int cfg_setcfgbyenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf)
{
    dbgbuf_handle_t *camerainfo = (dbgbuf_handle_t *)hnd;
    DBG_ITEM item;
    long unsigned int u4TagSize;
    unsigned char *pDbgData;

    item = Dbg_Items[dbg_item_tag];

    pDbgData = item.uBufferOffset + sizeof(long unsigned int) + camerainfo->pDbgBuf;
    u4TagSize = IQ_PARAMETER_TYPE(item.eType) * item.M * item.N;
    memcpy(pDbgData, buf, u4TagSize);

    return 0;
}

int cfg_getcfgbyenum(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void *buf)
{
    dbgbuf_handle_t *camerainfo = (dbgbuf_handle_t *)hnd;
    DBG_ITEM item;
    long unsigned int u4TagSize;
    unsigned char *pDbgData;

    if (camerainfo == NULL)
        return -1;

    item = Dbg_Items[dbg_item_tag];

    pDbgData = item.uBufferOffset + sizeof(long unsigned int) + camerainfo->pDbgBuf;
    u4TagSize = IQ_PARAMETER_TYPE(item.eType) * item.M * item.N;
    memcpy(buf, pDbgData, u4TagSize);

    return 0;
}

int cfg_getcfgbyenum_ptr(ISP_DBGBUF_HANDLE hnd, DBG_TAG dbg_item_tag, void **buf)
{
    dbgbuf_handle_t *camerainfo = (dbgbuf_handle_t *)hnd;
    DBG_ITEM item;

    item = Dbg_Items[dbg_item_tag];

    *buf = item.uBufferOffset + sizeof(long unsigned int) + camerainfo->pDbgBuf;

    return 0;
}
