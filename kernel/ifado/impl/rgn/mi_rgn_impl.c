#include "mi_rgn_impl.h"
#include "../../interface/include/rgn/mhal_rgn_internal.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/rgn/mi_rgn_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_drv.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_sys.h"
#include "mi_sys_datatype.h"

#define MI_RGN_IMPL_CHECK_RANGE(line, para, min, max)                                                       \
    do                                                                                                      \
    {                                                                                                       \
        if ((para) < (min) || (para) > (max))                                                               \
        {                                                                                                   \
            DBG_EXIT_ERR(line, " parameter is out of range.[MIN %d MAX %d PARA %d]\n", min, max, para);     \
            return MI_ERR_RGN_ILLEGAL_PARAM;                                                                \
        }                                                                                                   \
    } while (0)

#define MI_RGN_IMPL_CHECK_HANDLE(line, hHandle)                \
    do                                                         \
    {                                                          \
        if ((hHandle) >= MI_RGN_MAX_HANDLE)                    \
        {                                                      \
            DBG_EXIT_ERR(line, "Handle num out of range.\n");  \
            return MI_ERR_RGN_INVALID_HANDLE;                  \
        }                                                      \
    } while (0)

#define MI_RGN_IMPL_CHECK_INIT(line)                                                    \
    do                                                                                  \
    {                                                                                   \
        if (!g_stRegionList.bUsrInitFlag)                                               \
        {                                                                               \
            DBG_EXIT_ERR(line, "RGN did not init\n");     \
            return MI_ERR_RGN_NOTREADY;                                                 \
        }                                                                               \
    } while (0)

#define MI_RGN_IMPL_BUF_FMT_TO_BIT(line, fmt, pixel, bit) \
    do                                                    \
    {                                                     \
        switch (fmt)                                      \
        {                                                 \
            case E_MI_RGN_BUF_FMT_ARGB1555:               \
            case E_MI_RGN_BUF_FMT_ARGB4444:               \
            case E_MI_RGN_BUF_FMT_RGB565:                 \
                bit = (pixel)*16;                         \
                break;                                    \
            case E_MI_RGN_BUF_FMT_2BPP:                   \
                bit = (pixel)*2;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_4BPP:                   \
                bit = (pixel)*4;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_8BPP:                   \
                bit = (pixel)*8;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_ARGB8888:               \
                bit = (pixel)*32;                         \
                break;                                    \
            default:                                      \
                bit = 0;                                  \
                DBG_ERR(line, "Err format!!\n");          \
                break;                                    \
        }                                                 \
    } while (0)

#define MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(buffmt, fmt) \
    do                                                \
    {                                                 \
        switch (buffmt)                               \
        {                                             \
            case E_MI_RGN_BUF_FMT_ARGB1555:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB1555; \
                break;                                \
            case E_MI_RGN_BUF_FMT_ARGB4444:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB4444; \
                break;                                \
            case E_MI_RGN_BUF_FMT_2BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I2;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_4BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I4;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_8BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I8;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_RGB565:             \
                fmt = E_MI_RGN_PIXEL_FORMAT_RGB565;   \
                break;                                \
            case E_MI_RGN_BUF_FMT_ARGB8888:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB8888; \
                break;                                \
            default:                                  \
                fmt = E_MI_RGN_PIXEL_FORMAT_MAX;      \
                break;                                \
        }                                             \
    } while (0)

#define MI_RGN_TIME_CNT_INIT(pstFifo)                              \
    do                                                             \
    {                                                              \
        CamOsMemset(pstFifo, 0, sizeof(mi_rgn_TimeCntFifo_t));     \
        (pstFifo)->u8Front = 10;                                   \
    } while (0)

struct MI_RGN_IMPL_BufCntData_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32Line;
    mi_rgn_BufType_e eType;
    MI_U32 u32Size;
    MI_PHY pAddr;
};

typedef struct MI_RGN_IMPL_BufCntData_s MI_RGN_IMPL_BufCntData_t;

CamOsAtomic_t g_atInitDrvRefCnt;
static CamOsAtomic_t g_atImplInitRefCnt;
static CamOsTsem_t gp_stRgnListSem;
static CamOsTsem_t gp_stBufCntSem;
static mi_rgn_BufCntHead_t g_stBufCntHead = {.listBufCnt = CAM_OS_LIST_HEAD_INIT(g_stBufCntHead.listBufCnt)};
static mi_rgn_HandleListHead_t g_stRegionList = {.handleList = CAM_OS_LIST_HEAD_INIT(g_stRegionList.handleList)};
static mi_rgn_DrvCapability_t g_stCapablity;
static mi_rgn_ModRefOpsParam_t g_stRgnModDbgPams;

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara)
{
    MI_RGN_IMPL_CHECK_RANGE(0x48, pstOsdInitPara->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(0x4a, pstOsdInitPara->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    if (pstOsdInitPara->ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    switch (pstOsdInitPara->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            if (pstOsdInitPara->stSize.u32Width & 3)
            {
                DBG_EXIT_ERR(0x55, "Check ALIGN false!\n");
                DBG_ERR(0x56, "I2 format need to align up to 1 byte a pixel\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            if (pstOsdInitPara->stSize.u32Width & 1)
            {
                DBG_EXIT_ERR(0x5a, "Check ALIGN false!\n");
                DBG_ERR(0x5b, "I4 format need to align up to 1 byte a pixel\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdModCap(MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_ChnPort_t *pstChnPort)
{
    mi_rgn_DrvModTypeCapability_t stModTypeCap;

    CamOsMemset(&stModTypeCap, 0, sizeof(stModTypeCap));
    g_stRegionList.stWinManger.fpGetModTypeCapability(pstChnPort, &stModTypeCap);
    if (!stModTypeCap.baSupportOsdFmt[(MI_U8)ePixelFmt])
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(MI_RGN_PixelFormat_e ePixelFmt, MI_U8 u8PaletteIdx)
{
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            if (u8PaletteIdx >= MI_RGN_MAX_PALETTE_TABLE_NUM / 4)
            {
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            if (u8PaletteIdx >= MI_RGN_MAX_PALETTE_TABLE_NUM / 16)
            {
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, mi_rgn_HandleListData_t **ppHandleListData)
{
    mi_rgn_HandleListData_t *pstPos;

    *ppHandleListData = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &g_stRegionList.handleList, handleList)
    {
        if (pstPos->hHandle == hHandle)
        {
            *ppHandleListData = pstPos;
            break;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckBufAttr(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_RGN_IMPL_CHECK_RANGE(0xa3, pstBufInfo->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(0xa5, pstBufInfo->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    if (pstBufInfo->eFmt >= E_MI_RGN_BUF_FMT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    switch (pstBufInfo->eFmt)
    {
        case E_MI_RGN_BUF_FMT_2BPP:
            if (pstBufInfo->stSize.u32Width & 3)
            {
                DBG_EXIT_ERR(0xae, "Check ALIGN false!\n");
                DBG_ERR(0xae, "%s\n", "Index format need to align up to 1 byte");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_BUF_FMT_4BPP:
            if (pstBufInfo->stSize.u32Width & 1)
            {
                DBG_EXIT_ERR(0xb2, "Check ALIGN false!\n");
                DBG_ERR(0xb2, "%s\n", "Index format need to align up to 1 byte");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckMffAttr(MI_RGN_Rect_t *pstRect)
{
    MI_RGN_IMPL_CHECK_RANGE(0xbd, pstRect->u32Height, g_stCapablity.u16MffMinHeight, g_stCapablity.u16MffMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(0xbf, pstRect->u32Width, g_stCapablity.u16MffMinWidth, g_stCapablity.u16MffMaxWidth);
    MI_RGN_IMPL_CHECK_RANGE(0xc1, pstRect->s32Y, 0, g_stCapablity.u16MffMaxHeight - 1);
    MI_RGN_IMPL_CHECK_RANGE(0xc2, pstRect->s32X, 0, g_stCapablity.u16MffMaxWidth - 1);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckLineAttr(MI_RGN_LineChnPortParam_t *pstLine)
{
    MI_RGN_IMPL_CHECK_RANGE(0xc8, (MI_S32)pstLine->stPointFrom.u32X, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(0xca, (MI_S32)pstLine->stPointFrom.u32Y, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(0xcc, (MI_S32)pstLine->stPointTo.u32X, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(0xce, (MI_S32)pstLine->stPointTo.u32Y, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(0xd0, pstLine->u32LineWidth, g_stCapablity.u32LineMinWidth, g_stCapablity.u32LineMaxWidth);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckPolyAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Poly_t *pstPoly)
{
    MI_RGN_Point_t astPoint[MI_RGN_POLY_VERTEX_MAX + 2];
    mi_rgn_DrvModTypeCapability_t stModTypeCap;
    MI_BOOL bInit = FALSE;
    MI_BOOL bPositive = FALSE;
    MI_S32 s32Cross;
    MI_U8 i;

    CamOsMemset(&stModTypeCap, 0, sizeof(stModTypeCap));
    g_stRegionList.stWinManger.fpGetModTypeCapability(pstChnPort, &stModTypeCap);
    if (!stModTypeCap.bSupportCoverPoly && !stModTypeCap.bSupportMosaicPoly)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (pstPoly->u8VertexNum < 3 || pstPoly->u8VertexNum > MI_RGN_POLY_VERTEX_MAX)
    {
        DBG_ERR(0xe3, "Illegal poly vertex num.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMemcpy(astPoint, pstPoly->astCoord, pstPoly->u8VertexNum * sizeof(MI_RGN_Point_t));
    astPoint[pstPoly->u8VertexNum].u32X = pstPoly->astCoord[0].u32X;
    astPoint[pstPoly->u8VertexNum].u32Y = pstPoly->astCoord[0].u32Y;
    astPoint[pstPoly->u8VertexNum + 1].u32X = pstPoly->astCoord[1].u32X;
    astPoint[pstPoly->u8VertexNum + 1].u32Y = pstPoly->astCoord[1].u32Y;
    for (i = 0; i < pstPoly->u8VertexNum; i++)
    {
        s32Cross = (astPoint[i + 1].u32X - astPoint[i].u32X) * (astPoint[i + 2].u32Y - astPoint[i + 1].u32Y)
                   - (astPoint[i + 1].u32Y - astPoint[i].u32Y) * (astPoint[i + 2].u32X - astPoint[i + 1].u32X);
        if (s32Cross < 0)
        {
            if (!bInit)
            {
                bInit = TRUE;
                bPositive = FALSE;
            }
            else if (bPositive)
            {
                DBG_ERR(0xfa, "This polygon is not a convex polygon\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
        }
        else if (s32Cross > 0)
        {
            if (!bInit)
            {
                bInit = TRUE;
                bPositive = TRUE;
            }
            else if (!bPositive)
            {
                DBG_ERR(0x103, "This polygon is not a convex polygon\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit)
{
    MI_RGN_IMPL_CHECK_RANGE(0x115, (MI_S32)pstPonit->u32X, 0, g_stCapablity.u16OsdMaxWidth - 1);
    MI_RGN_IMPL_CHECK_RANGE(0x116, (MI_S32)pstPonit->u32Y, 0, g_stCapablity.u16OsdMaxHeight - 1);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr)
{
    if (pstAttr->eAlphaMode != E_MI_RGN_PIXEL_ALPHA && pstAttr->eAlphaMode != E_MI_RGN_CONSTANT_ALPHA)
    {
        DBG_ERR(0x122, "Alpha mode error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWindowListData(mi_rgn_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, mi_rgn_WindowHandler_t **ppstWinHandler)
{
    mi_rgn_WindowHandler_t *pstPos;
    MI_RGN_ChnPort_t stChnPort;

    *ppstWinHandler = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpGetChPort)
        {
            g_stRegionList.stWinManger.fpGetChPort(pstPos->hWinHandler, &stChnPort);
        }
        else
        {
            DBG_EXIT_ERR(0x13b, "fpGetChPort null\n");
            *ppstWinHandler = NULL;
            return MI_ERR_RGN_NOT_SUPPORT;
        }
        if (stChnPort.s32ChnId == pstChPort->s32ChnId && stChnPort.s32DevId == pstChPort->s32DevId && stChnPort.eModId == pstChPort->eModId)
        {
            if (stChnPort.eModId != E_MI_MODULE_ID_SCL || (stChnPort.s32PortId == pstChPort->s32PortId && stChnPort.bInputPort == pstChPort->bInputPort))
            {
                *ppstWinHandler = pstPos;
                break;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void)
{
    mi_rgn_HandleListData_t *pstHandlePos;
    mi_rgn_HandleListData_t *pstHandleNext;
    mi_rgn_WindowHandler_t *pstWinPos;
    mi_rgn_WindowHandler_t *pstWinNext;

    CamOsTsemDown(&gp_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandlePos, pstHandleNext, &g_stRegionList.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWinPos, pstWinNext, &pstHandlePos->handleToWinHandler, handleToWinHandler)
        {
            if (g_stRegionList.stWinManger.fpDestroy)
            {
                g_stRegionList.stWinManger.fpDestroy(pstWinPos->hWinHandler);
            }
            else
            {
                DBG_EXIT_ERR(0x160, "fpDestroy null\n");
            }
            CAM_OS_LIST_DEL(&pstWinPos->handleToWinHandler);
            CamOsPrintf("\x1b[1;31mApps need check buffer clear flow. Driver clear window handler buffer %lx.\n\x1b[0m", pstWinPos->hWinHandler);
            mi_rgn_MemFreeCnt((MI_U32)pstWinPos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstWinPos);
        }
        if (pstHandlePos->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            if (pstHandlePos->pstBufInfo)
            {
                MI_RGN_SYS_Munmap(pstHandlePos->pstBufInfo);
            }
            pstHandlePos->pstBufListHeadData->stBufListOps.fpDestroyUnusedBuf(pstHandlePos->pstBufListHeadData);
            MI_RGN_BUFQ_DestroyBufListHead(pstHandlePos->pstBufListHeadData);
        }
        CAM_OS_LIST_DEL(&pstHandlePos->handleList);
        CamOsPrintf("\x1b[1;31mApps need check buffer clear flow. Driver clear region handler %d.\n\x1b[0m", pstHandlePos->hHandle);
        mi_rgn_MemFreeCnt((MI_U32)pstHandlePos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstHandlePos);
    }
    CamOsTsemUp(&gp_stRgnListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_MemCntPrint(void)
{
    MI_RGN_IMPL_BufCntData_t *pstPos;
    MI_RGN_IMPL_BufCntData_t *pstNext;

    if (CamOsAtomicRead(&g_atImplInitRefCnt))
    {
        return MI_ERR_RGN_NOTREADY;
    }
    CamOsTsemDown(&gp_stBufCntSem);
    if (!g_stBufCntHead.u32BufferCntKmalloc && !g_stBufCntHead.u32BufferCntMma)
    {
        CamOsPrintf("\x1b[5;36mRegion Buffer Clear ready!!!!\n\x1b[0m");
    }
    else
    {
        CamOsPrintf("\x1b[1;31mOops!!!!! Region buffer not clearly!! kmalloc %d mma %d\n\x1b[0m", g_stBufCntHead.u32BufferCntKmalloc, g_stBufCntHead.u32BufferCntMma);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstNext, &g_stBufCntHead.listBufCnt, listBufCnt)
        {
            DBG_ERR(0x18c, "No free addr is %llx. Type:%d, size is %u, alloc at line[%d]\n", pstPos->pAddr, pstPos->eType, pstPos->u32Size, pstPos->u32Line);
        }
    }
    CamOsTsemUp(&gp_stBufCntSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_AccessDevice(void)
{
    if (MI_RGN_DRV_Init())
    {
        return MI_ERR_RGN_BUSY;
    }
    return MI_RGN_SYS_Init(&g_stRgnModDbgPams);
}

static MI_S32 _MI_RGN_IMPL_LeaveDevice(void)
{
    if (MI_RGN_DRV_Deinit())
    {
        return MI_ERR_RGN_BUSY;
    }
    _MI_RGN_IMPL_MemCntPrint();
    MI_RGN_SYS_Deinit();
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_RGN_PaletteTable_t *pstTmpPaletteTable;
    MI_S32 s32Ret;

    if (g_stRegionList.bUsrInitFlag)
    {
        pstTmpPaletteTable = CamOsMemAlloc(sizeof(MI_RGN_PaletteTable_t));
        mi_rgn_MemAllocCnt((MI_U32)pstTmpPaletteTable, sizeof(MI_RGN_PaletteTable_t), E_MI_RGN_BUF_TYPE_MAX, 0x1b1);
        if (!pstTmpPaletteTable)
        {
            return MI_ERR_RGN_NOMEM;
        }
        CamOsMemset(pstTmpPaletteTable, 0, sizeof(MI_RGN_PaletteTable_t));
        if (g_stRegionList.stWinManger.fpGetPalette)
        {
            g_stRegionList.stWinManger.fpGetPalette(pstTmpPaletteTable);
        }
        s32Ret = CamOsMemcmp(&pstTmpPaletteTable->astElement[1], &pstPaletteTable->astElement[1], sizeof(MI_RGN_PaletteTable_t) - sizeof(MI_RGN_PaletteElement_t));
        if (s32Ret)
        {
            DBG_ERR(0x1bc, "Multi call MI_RGN init with different param. ret:%d\n", s32Ret);
            mi_rgn_MemFreeCnt((MI_U32)pstTmpPaletteTable, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstTmpPaletteTable);
            return MI_ERR_RGN_BUSY;
        }
        mi_rgn_MemFreeCnt((MI_U32)pstTmpPaletteTable, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstTmpPaletteTable);
    }
    CamOsAtomicIncReturn(&g_stRegionList.stInitCnt);
    if (!g_stRegionList.bUsrInitFlag)
    {
        _MI_RGN_IMPL_AccessDevice();
        s32Ret = MI_RGN_DRV_InitBufWork();
        if (s32Ret)
        {
            _MI_RGN_IMPL_LeaveDevice();
            CamOsAtomicDecReturn(&g_stRegionList.stInitCnt);
            return s32Ret;
        }
        if (g_stRegionList.stWinManger.fpSetPalette)
        {
            g_stRegionList.stWinManger.fpSetPalette(pstPaletteTable);
        }
        CamOsMemset(&g_stCapablity, 0, sizeof(g_stCapablity));
        if (g_stRegionList.stWinManger.fpGetCapability)
        {
            g_stRegionList.stWinManger.fpGetCapability(&g_stCapablity);
        }
        g_stRegionList.bUsrInitFlag = TRUE;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_DeInit(void)
{
    MI_RGN_IMPL_CHECK_INIT(0x1db);
    if (CamOsAtomicDecReturn(&g_stRegionList.stInitCnt) == 0)
    {
        g_stRegionList.bUsrInitFlag = FALSE;
        _MI_RGN_IMPL_ClearRgnBuffer();
        MI_RGN_DRV_DeinitBufWork();
        _MI_RGN_IMPL_LeaveDevice();
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(0x1ee, hHandle);
    MI_RGN_CHECK_POINTER_RET(0x1ef, pstRegion, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(0x1f0);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (pstHandleListData)
    {
        DBG_EXIT_ERR(0x1f6, "Handle is exist.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    pstHandleListData = CamOsMemAlloc(sizeof(mi_rgn_HandleListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstHandleListData, sizeof(mi_rgn_HandleListData_t), E_MI_RGN_BUF_TYPE_MAX, 0x1fb);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x1fc, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 0x1fc);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstHandleListData, 0, sizeof(mi_rgn_HandleListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstHandleListData->handleToWinHandler);
    switch (pstRegion->eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdAttr(&pstRegion->stOsdInitParam);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x207, "Check osd attr error!\n");
                mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstHandleListData);
                s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstHandleListData->pstBufListHeadData = MI_RGN_BUFQ_CreateBufListHead(E_MI_RGN_BUF_TYPE_OSD, 1, pstRegion->stOsdInitParam.u16MaxCanvasNum);
            if (!pstHandleListData->pstBufListHeadData)
            {
                DBG_EXIT_ERR(0x20e, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 0x20e);
                mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstHandleListData);
                s32Ret = MI_ERR_RGN_NOMEM;
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
        case E_MI_RGN_TYPE_LINE:
            break;
        default:
            DBG_EXIT_ERR(0x21a, "Region type error!\n");
            mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstHandleListData);
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
            goto EXIT;
    }
    pstHandleListData->hHandle = hHandle;
    CamOsMemcpy(&pstHandleListData->stRegAttr, pstRegion, sizeof(MI_RGN_Attr_t));
    CAM_OS_LIST_ADD_TAIL(&pstHandleListData->handleList, &g_stRegionList.handleList);
    MI_RGN_TIME_CNT_INIT(&pstHandleListData->stUpdateCvs);
    MI_RGN_TIME_CNT_INIT(&pstHandleListData->stSetDispAttr);
    DBG_INFO(0x226, "handle %d type:%d\n", pstHandleListData->hHandle, pstHandleListData->stRegAttr.eType);

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_Destroy(MI_RGN_HANDLE hHandle)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *pstNext;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(0x233, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x234);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x23b, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstNext, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpDestroy)
        {
            g_stRegionList.stWinManger.fpDestroy(pstPos->hWinHandler);
        }
        else
        {
            DBG_EXIT_ERR(0x247, "fpDestroy null\n");
        }
        CAM_OS_LIST_DEL(&pstPos->handleToWinHandler);
        mi_rgn_MemFreeCnt((MI_U32)pstPos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstPos);
    }
    switch (pstHandleListData->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            if (pstHandleListData->pstBufInfo)
            {
                MI_RGN_SYS_Munmap(pstHandleListData->pstBufInfo);
            }
            pstHandleListData->pstBufListHeadData->stBufListOps.fpDestroyUnusedBuf(pstHandleListData->pstBufListHeadData);
            MI_RGN_BUFQ_DestroyBufListHead(pstHandleListData->pstBufListHeadData);
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
        case E_MI_RGN_TYPE_LINE:
            break;
        default:
            MI_SYS_Proc_BugOn(0x25b);
            break;
    }
    CAM_OS_LIST_DEL(&pstHandleListData->handleList);
    mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstHandleListData);
    DBG_INFO(0x260, "handle %d\n", hHandle);

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(0x26c, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x26d);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x274, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    CamOsMemcpy(pstRegion, &pstHandleListData->stRegAttr, sizeof(MI_RGN_Attr_t));

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *pstPrePos;
    mi_rgn_BufInfo_t stUserBufInfo = {0};
    mi_rgn_BufInfo_t stBufInfo = {0};
    mi_rgn_BufInitParam_t stInitPara = {0};
    MI_U8 au8Name[16] = {0};
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    mi_rgn_BufFmt_e eFmt;
    MI_U32 u32UserOffset = 0;
    MI_U32 u32Offset = 0;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Bit;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 i;

    MI_RGN_IMPL_CHECK_HANDLE(0x295, hHandle);
    MI_RGN_CHECK_POINTER_RET(0x296, pstBitmap->pData, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(0x297);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETBITMAP)
    {
        DBG_WRN(0x29b, "SetBitMap have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    CamOsGetMonotonicTime(&stStart);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x2a6, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(0x2ac, "Reg type error.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstHandleListData->pstBufInfo)
    {
        DBG_WRN(0x2b2, "Warning! GetCavas by another process, so ignore SetBitMap\n");
        goto EXIT;
    }
    MI_RGN_CONVERT_BUF_FORMAT(pstBitmap->ePixelFormat, eFmt);
    MI_RGN_IMPL_BUF_FMT_TO_BIT(0x2c0, eFmt, pstBitmap->stSize.u32Width, u32Bit);
    if (!u32Bit)
    {
        DBG_EXIT_ERR(0x2c3, "ePixelFmt not support %d!\n", pstBitmap->ePixelFormat);
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    stUserBufInfo.u32Stride = (u32Bit + 7) / 8;
    stUserBufInfo.eFmt = eFmt;
    stUserBufInfo.stSize.u32Height = pstBitmap->stSize.u32Height;
    stUserBufInfo.stSize.u32Width = pstBitmap->stSize.u32Width;
    stUserBufInfo.virtAddr = (MI_VIRT)pstBitmap->pData;
    s32Ret = _MI_RGN_IMPL_CheckBufAttr(&stUserBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2ce, "pstBitmap error!\n");
        goto EXIT;
    }
    if (!CamOsAccessOk(pstBitmap->pData, stUserBufInfo.u32Stride * stUserBufInfo.stSize.u32Height))
    {
        DBG_EXIT_ERR(0x2b9, "User data error.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    CamOsSprintf((char *)au8Name, "rgn_cvs_%d", pstHandleListData->hHandle);
    s32Ret = MI_RGN_HAL_CalOsdBufInitPara(&stInitPara, pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, &pstHandleListData->stRegAttr.stOsdInitParam.stSize);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2d6, "Unsupport OSD.\n");
        goto EXIT;
    }
    s32Ret = pstHandleListData->pstBufListHeadData->stBufListOps.fpGetBuf(pstHandleListData->pstBufListHeadData, &stInitPara, au8Name, &pstBufLd);
    if (s32Ret == MI_ERR_RGN_BUSY)
    {
        goto EXIT;
    }
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2e1, "Get canvas err, canvas has been get already.\n");
        goto EXIT;
    }
    stBufInfo = pstBufLd->stBufInfo;
    if (stBufInfo.eFmt != stUserBufInfo.eFmt)
    {
        DBG_EXIT_ERR(0x2e7, "Pix fmt not match.\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    u32Width = MI_RGN_MIN(stBufInfo.stSize.u32Width, stUserBufInfo.stSize.u32Width);
    u32Height = MI_RGN_MIN(stBufInfo.stSize.u32Height, stUserBufInfo.stSize.u32Height);
    MI_RGN_IMPL_BUF_FMT_TO_BIT(0x2ef, stBufInfo.eFmt, u32Width, u32Bit);
    if (!u32Bit)
    {
        DBG_EXIT_ERR(0x2f2, "internal ePixelFmt error!\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        MI_SYS_Proc_BugOn(0x2f5);
    }
    s32Ret = MI_RGN_SYS_Vmap(&stBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2fc, "Map data error.\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT;
    }
    if (stBufInfo.stSize.u32Height > u32Height || stBufInfo.stSize.u32Width > u32Width)
    {
        pstHandleListData->pstBufListHeadData->stBufListOps.fpSyncBuf(pstHandleListData->pstBufListHeadData);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (!g_stRegionList.stWinManger.fpHoldFrontBuffer)
        {
            DBG_EXIT_ERR(0x30e, "fpHoldFrontBuffer null\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        }
        else
        {
            s32Ret = g_stRegionList.stWinManger.fpHoldFrontBuffer(pstPos->hWinHandler);
        }
        if (s32Ret)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstPrePos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
            {
                if (pstPos == pstPrePos)
                {
                    break;
                }
                if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)
                {
                    g_stRegionList.stWinManger.fpUnholdFrontBuffer(pstPrePos->hWinHandler);
                }
                else
                {
                    DBG_EXIT_ERR(0x321, "fpUnholdFrontBuffer null\n");
                }
            }
            MI_RGN_SYS_UnVmap(&stBufInfo);
            pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
            goto EXIT;
        }
    }
    for (i = 0; i < u32Height; i++)
    {
        if (CamOsCopyFromUpperLayer((void *)(stBufInfo.virtAddr + u32Offset), (void *)(stUserBufInfo.virtAddr + u32UserOffset), (u32Bit + 7) / 8))
        {
            s32Ret = MI_ERR_RGN_BADADDR;
            break;
        }
        u32UserOffset += stUserBufInfo.u32Stride;
        u32Offset += stBufInfo.u32Stride;
    }
    MI_RGN_SYS_UnVmap(&stBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x2b9, "User data error.\n");
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
        {
            if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)
            {
                g_stRegionList.stWinManger.fpUnholdFrontBuffer(pstPos->hWinHandler);
            }
        }
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        goto EXIT;
    }
    pstHandleListData->pstBufListHeadData->stBufListOps.fpUpdateBuf(pstHandleListData->pstBufListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpBlitOsdFrontBuffer)
        {
            g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstPos->hWinHandler);
        }
        else
        {
            DBG_EXIT_ERR(0x33b, "fpBlitOsdFrontBuffer null\n");
        }
    }
    CamOsGetMonotonicTime(&stEnd);
    MI_RGN_TIME_CNT_UPDATE(&pstHandleListData->stUpdateCvs, stStart, stEnd);
    pstHandleListData->stOperateRefCnt.u32SitBitMap++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *pstPrePos;
    mi_rgn_BufInitParam_t stInitPara = {0};
    MI_U8 au8Name[16] = {0};
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(0x353, hHandle);
    MI_RGN_CHECK_POINTER_RET(0x354, pstCanvasInfo, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(0x355);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_GETCANVAS)
    {
        DBG_WRN(0x359, "GetCanvas have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x362, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(0x368, "Region is not osd.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    CamOsSprintf((char *)au8Name, "rgn_cvs_%d", pstHandleListData->hHandle);
    s32Ret = MI_RGN_HAL_CalOsdBufInitPara(&stInitPara, pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, &pstHandleListData->stRegAttr.stOsdInitParam.stSize);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x371, "Unsupport GOP.\n");
        goto EXIT;
    }
    s32Ret = pstHandleListData->pstBufListHeadData->stBufListOps.fpGetBuf(pstHandleListData->pstBufListHeadData, &stInitPara, au8Name, &pstBufLd);
    if (s32Ret == MI_ERR_RGN_BUSY)
    {
        goto EXIT;
    }
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x37c, "Get canvas err, canvas has been get already.\n");
        goto EXIT;
    }
    pstHandleListData->pstBufListHeadData->stBufListOps.fpSyncBuf(pstHandleListData->pstBufListHeadData);
    s32Ret = MI_RGN_SYS_Mmap(&pstBufLd->stBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x383, "mmap failed.\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (!g_stRegionList.stWinManger.fpHoldFrontBuffer)
        {
            DBG_EXIT_ERR(0x390, "fpHoldFrontBuffer null\n");
            s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        }
        else
        {
            s32Ret = g_stRegionList.stWinManger.fpHoldFrontBuffer(pstPos->hWinHandler);
        }
        if (s32Ret)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstPrePos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
            {
                if (pstPos == pstPrePos)
                {
                    break;
                }
                if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)
                {
                    g_stRegionList.stWinManger.fpUnholdFrontBuffer(pstPrePos->hWinHandler);
                }
                else
                {
                    DBG_EXIT_ERR(0x3a3, "fpUnholdFrontBuffer null\n");
                }
            }
            MI_RGN_SYS_Munmap(&pstBufLd->stBufInfo);
            pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
            goto EXIT;
        }
    }
    MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(pstBufLd->stBufInfo.eFmt, pstCanvasInfo->ePixelFmt);
    pstCanvasInfo->stSize = pstBufLd->stBufInfo.stSize;
    pstCanvasInfo->u32Stride = pstBufLd->stBufInfo.u32Stride;
    pstCanvasInfo->phyAddr = pstBufLd->stBufInfo.phyAddr;
    pstCanvasInfo->virtAddr = pstBufLd->stBufInfo.virtAddr;
    pstHandleListData->pstBufInfo = &pstBufLd->stBufInfo;
    CamOsGetMonotonicTime(&pstHandleListData->stTempStart);
    pstHandleListData->stOperateRefCnt.u32GetCanvasCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetCanvasVirtAddr(MI_RGN_HANDLE hHandle, MI_VIRT *pVirtAddr, MI_U32 *pu32Length)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(0x3c2, hHandle);
    MI_RGN_CHECK_POINTER_RET(0x3c3, pVirtAddr, MI_ERR_RGN_NULL_PTR);
    MI_RGN_CHECK_POINTER_RET(0x3c4, pu32Length, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(0x3c5);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x3cc, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(0x3d2, "Region is not osd.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (!pstHandleListData->pstBufInfo)
    {
        DBG_EXIT_ERR(0x3d8, "Canvas didn't get.\n");
        s32Ret = MI_ERR_RGN_NOT_PERM;
        goto EXIT;
    }
    *pVirtAddr = pstHandleListData->pstBufInfo->virtAddr;
    *pu32Length = pstHandleListData->pstBufInfo->stSize.u32Height * pstHandleListData->pstBufInfo->u32Stride;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    CamOsTimespec_t stEnd;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(0x3ec, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x3ed);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_UPDATECANVAS)
    {
        DBG_WRN(0x3f1, "UpdateCanvas have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x3fa, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(0x400, "Region is not osd.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (!pstHandleListData->pstBufInfo)
    {
        DBG_EXIT_ERR(0x406, "Canvas didn't get.\n");
        s32Ret = MI_ERR_RGN_NOT_PERM;
        goto EXIT;
    }
    MI_RGN_SYS_Munmap(pstHandleListData->pstBufInfo);
    pstHandleListData->pstBufListHeadData->stBufListOps.fpUpdateBuf(pstHandleListData->pstBufListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpBlitOsdFrontBuffer)
        {
            g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstPos->hWinHandler);
        }
        else
        {
            DBG_EXIT_ERR(0x416, "fpBlitOsdFrontBuffer null\n");
        }
    }
    pstHandleListData->pstBufInfo = NULL;
    CamOsGetMonotonicTime(&stEnd);
    MI_RGN_TIME_CNT_UPDATE(&pstHandleListData->stUpdateCvs, pstHandleListData->stTempStart, stEnd);
    pstHandleListData->stOperateRefCnt.u32UpdateCanvasCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(0x42d, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x42e);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_ATTACH)
    {
        DBG_WRN(0x432, "Attach have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x43b, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || pstWinHandler)
    {
        DBG_EXIT_ERR(0x442, "Channel port had been attached.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    switch (pstHandleListData->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32Ret = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnAttr->stOsdChnPort.stOsdAlphaAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x44e, "Osd alpha para error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnAttr->stOsdChnPort.stPoint);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x454, "Osd pos error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdModCap(pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, pstChnPort);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x45a, "Osd format not support\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, pstChnAttr->stOsdChnPort.u8PaletteIdx);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x461, "Osd palette index is too large\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            switch (pstChnAttr->stCoverChnPort.eAreaType)
            {
                case E_MI_RGN_AREA_TYPE_RECT:
                    s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnAttr->stCoverChnPort.stRect);
                    if (s32Ret)
                    {
                        DBG_EXIT_ERR(0x46f, "Cover attr error!\n");
                        goto EXIT;
                    }
                    break;
                case E_MI_RGN_AREA_TYPE_POLY:
                    s32Ret = _MI_RGN_IMPL_CheckPolyAttr(pstChnPort, &pstChnAttr->stCoverChnPort.stPoly);
                    if (s32Ret)
                    {
                        DBG_EXIT_ERR(0x479, "Poly attr error!\n");
                        goto EXIT;
                    }
                    break;
                default:
                    DBG_EXIT_ERR(0x480, "Illegal cover area mode.\n");
                    s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                    goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnAttr->stFrameChnPort.stRect);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x48c, "Rect attr error!\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_LINE:
            s32Ret = _MI_RGN_IMPL_CheckLineAttr(&pstChnAttr->stLineChnPort);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x496, "Line attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_SYS_Proc_BugOn(0x49d);
            break;
    }
    pstWinHandler = CamOsMemAlloc(sizeof(mi_rgn_WindowHandler_t));
    mi_rgn_MemAllocCnt((MI_U32)pstWinHandler, sizeof(mi_rgn_WindowHandler_t), E_MI_RGN_BUF_TYPE_MAX, 0x4a2);
    if (!pstWinHandler)
    {
        DBG_EXIT_ERR(0x4a3, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 0x4a3);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstWinHandler, 0, sizeof(mi_rgn_WindowHandler_t));
    if (g_stRegionList.stWinManger.fpCreate)
    {
        s32Ret = g_stRegionList.stWinManger.fpCreate(&pstWinHandler->hWinHandler, pstChnPort, pstChnAttr, &pstHandleListData->stRegAttr, pstHandleListData->pstBufListHeadData);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x4b0, "Window create error.\n");
            mi_rgn_MemFreeCnt((MI_U32)pstWinHandler, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstWinHandler);
            goto EXIT;
        }
    }
    else
    {
        DBG_EXIT_ERR(0x4ac, "fpCreate null\n");
    }
    CAM_OS_LIST_ADD_TAIL(&pstWinHandler->handleToWinHandler, &pstHandleListData->handleToWinHandler);
    DBG_INFO(0x4b6, "Handle %d attached to [%d-%d-%d-%d-%d] success\n", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort);
    pstHandleListData->stOperateRefCnt.u32AttachCnt++;
    s32Ret = MI_SUCCESS;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(0x4c6, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x4c7);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_DETACH)
    {
        DBG_WRN(0x4cb, "Detach have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x4d4, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || !pstWinHandler)
    {
        DBG_EXIT_ERR(0x4db, "pstChnPort and handle not matched.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    if (g_stRegionList.stWinManger.fpDestroy)
    {
        g_stRegionList.stWinManger.fpDestroy(pstWinHandler->hWinHandler);
    }
    else
    {
        DBG_EXIT_ERR(0x4e5, "fpDestroy null\n");
    }
    CAM_OS_LIST_DEL(&pstWinHandler->handleToWinHandler);
    mi_rgn_MemFreeCnt((MI_U32)pstWinHandler, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstWinHandler);
    DBG_INFO(0x4e9, "Handle %d detached success [%d-%d-%d-%d-%d]\n", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort);
    pstHandleListData->stOperateRefCnt.u32DetachCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(0x4fa, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x4fb);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETATTR)
    {
        DBG_WRN(0x4ff, "SetDisplayAttr have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    CamOsGetMonotonicTime(&stStart);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x50a, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    switch (pstHandleListData->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32Ret = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnPortAttr->stOsdChnPort.stOsdAlphaAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x515, "Osd alpha para error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnPortAttr->stOsdChnPort.stPoint);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x51b, "Osd pos error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, pstChnPortAttr->stOsdChnPort.u8PaletteIdx);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x522, "Osd palette index is too large\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            switch (pstChnPortAttr->stCoverChnPort.eAreaType)
            {
                case E_MI_RGN_AREA_TYPE_RECT:
                    s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnPortAttr->stCoverChnPort.stRect);
                    if (s32Ret)
                    {
                        DBG_EXIT_ERR(0x530, "Cover attr error!\n");
                        goto EXIT;
                    }
                    break;
                case E_MI_RGN_AREA_TYPE_POLY:
                    s32Ret = _MI_RGN_IMPL_CheckPolyAttr(pstChnPort, &pstChnPortAttr->stCoverChnPort.stPoly);
                    if (s32Ret)
                    {
                        goto EXIT;
                    }
                    break;
                default:
                    DBG_EXIT_ERR(0x540, "Illegal cover area mode.\n");
                    s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                    goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnPortAttr->stFrameChnPort.stRect);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x54c, "Rect attr error!\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_LINE:
            s32Ret = _MI_RGN_IMPL_CheckLineAttr(&pstChnPortAttr->stLineChnPort);
            if (s32Ret)
            {
                DBG_EXIT_ERR(0x556, "Line attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_SYS_Proc_BugOn(0x55d);
            break;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || !pstWinHandler)
    {
        DBG_EXIT_ERR(0x564, "pstChnPort and handle not matched.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    if (g_stRegionList.stWinManger.fpSetAttr)
    {
        s32Ret = g_stRegionList.stWinManger.fpSetAttr(pstWinHandler->hWinHandler, pstChnPortAttr);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x572, "Set chn attr error.\n");
            goto EXIT;
        }
    }
    else
    {
        DBG_EXIT_ERR(0x56e, "fpSetAttr null\n");
    }
    CamOsGetMonotonicTime(&stEnd);
    MI_RGN_TIME_CNT_UPDATE(&pstHandleListData->stSetDispAttr, stStart, stEnd);
    pstHandleListData->stOperateRefCnt.u32SetAttrCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(0x587, hHandle);
    MI_RGN_IMPL_CHECK_INIT(0x588);
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(0x58f, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || !pstWinHandler)
    {
        DBG_EXIT_ERR(0x596, "pstChnPort and handle not matched.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    if (g_stRegionList.stWinManger.fpGetAttr)
    {
        s32Ret = g_stRegionList.stWinManger.fpGetAttr(pstWinHandler->hWinHandler, pstChnPortAttr);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x5a4, "Get chn attr error.\n");
        }
    }
    else
    {
        DBG_EXIT_ERR(0x5a0, "fpGetAttr null\n");
    }

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetLumaVirtAddr(MI_RGN_ChnPort_t *pstChnPort, MI_VIRT *pvirtAddr, MI_U32 *pu32Length)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_SetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    if (pstColorInvertAttr->bEnable)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_GetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_GetLuma(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_LumaInfo_t *pstLuma)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_SetEnv(void)
{
    CamOsTsemInit(&gp_stRgnListSem, 1);
    CamOsTsemInit(&gp_stBufCntSem, 1);
    CamOsAtomicSet(&g_atImplInitRefCnt, 0);
    CamOsAtomicSet(&g_atInitDrvRefCnt, 0);
    CamOsAtomicSet(&g_stRegionList.stInitCnt, 0);
    CamOsMemset(&g_stRgnModDbgPams, 0, sizeof(g_stRgnModDbgPams));
    g_stRgnModDbgPams.pRegionList = &g_stRegionList;
    g_stRgnModDbgPams.pBufCntHead = &g_stBufCntHead;
    g_stRgnModDbgPams.pstRgnListSem = &gp_stRgnListSem;
    g_stRgnModDbgPams.pstBufCntSem = &gp_stBufCntSem;
    g_stRgnModDbgPams.pstMhalInternalApi = MHAL_RGN_GetInternalApis();
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_RGN, &g_stRgnModDbgPams);
    MI_RGN_DRV_SetEnv();
    MI_RGN_DRV_GetInstance(&g_stRegionList.stWinManger);
    return MI_SUCCESS;
}

void MI_RGN_IMPL_Rmmod(void)
{
    MI_RGN_DRV_Rmmod();
    CamOsTsemDeinit(&gp_stBufCntSem);
    CamOsTsemDeinit(&gp_stRgnListSem);
}

MI_BOOL MI_RGN_IMPL_GetInitState(void)
{
    return g_stRegionList.bUsrInitFlag;
}

MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, mi_rgn_BufType_e eType, MI_U32 u32Line)
{
    if (!pAddr)
    {
        return MI_ERR_RGN_NOMEM;
    }
    DBG_TRACE(0x686, "Alloc phy:%llx type:%d size:%d line:%d\n", pAddr, eType, u32Size, u32Line);
    return MI_SUCCESS;
}

MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, mi_rgn_BufType_e eType)
{
    DBG_TRACE(0x6ae, "Free phy:%llx type:%d\n", addr, eType);
    return MI_SUCCESS;
}

#define MI_RGN_IMPL_CHECK_INSTANCE(enType, bExist)                      \
    do                                                                  \
    {                                                                   \
        MHAL_RGN_DevType_e eDevType;                                    \
        bExist = FALSE;                                                 \
        for (eDevType = 0; eDevType < E_MHAL_RGN_DEV_TYPE_MAX; eDevType++) \
        {                                                               \
            bExist |= MI_RGN_HAL_CheckInstanceExist(enType, eDevType);  \
        }                                                               \
    } while (0)

static MI_S32 _MI_RGN_IMPL_NotifyFrameDone(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, mi_rgn_PathContext_t *pstCtx)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_BOOL bExist;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_BUG_ON(0x6ba, pstCmdInfo == NULL);
    MI_BUG_ON(0x6bb, pstCtx == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(pstCmdInfo->stChnPortAttr.enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    DBG_INFO(0x6c8, "Done > Task [ %lu ], Depth [ %u ], mod:%d dev:%d chn:%d port:%d bInputPort:%d s32ProcessSourceId:%d\n", (MI_VIRT)pstCtx->pTask, pstCtx->u8TaskDepth,
             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort,
             pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
    CamOsGetMonotonicTime(&stStart);
    if (g_stRegionList.stWinManger.fpDone)
    {
        s32Ret = g_stRegionList.stWinManger.fpDone(pstCmdInfo, pstCtx);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x6dd, "stWinManger done error.\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_EXIT_ERR(0x6d9, "fpDone null\n");
    }
    CamOsGetMonotonicTime(&stEnd);
    DBG_INFO(0x6e3, "Done < Cost [ %llu ]\n", CamOsTimeDiff(&stStart, &stEnd, CAM_OS_TIME_DIFF_US));
    return s32Ret;
}

static MI_S32 _MI_RGN_IMPL_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf, mi_rgn_PathContext_t *pstCtx)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_BOOL bExist;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_BUG_ON(0x6f0, pstCmdInfo == NULL);
    MI_BUG_ON(0x6f1, pstCtx == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(pstCmdInfo->stChnPortAttr.enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    DBG_INFO(0x6fe, "Process > Task [ %lu ], Depth [ %u ], mod:%d dev:%d chn:%d port:%d bInputPort:%d s32ProcessSourceId:%d\n", (MI_VIRT)pstCtx->pTask, pstCtx->u8TaskDepth,
             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort,
             pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
    CamOsGetMonotonicTime(&stStart);
    if (g_stRegionList.stWinManger.fpUpdate)
    {
        s32Ret = g_stRegionList.stWinManger.fpUpdate(pstCmdInfo, cmdinf, pstCtx);
        if (s32Ret)
        {
            DBG_EXIT_ERR(0x716, "Process error.\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_EXIT_ERR(0x712, "fpUpdate null\n");
    }
    CamOsGetMonotonicTime(&stEnd);
    DBG_INFO(0x71c, "Process < Cost [ %llu ]\n", CamOsTimeDiff(&stStart, &stEnd, CAM_OS_TIME_DIFF_US));
    return s32Ret;
}

static MI_S32 _MI_RGN_IMPL_Online(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_BOOL bExist;

    MI_BUG_ON(0x728, pstChnPort == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpOnline)
    {
        if (g_stRegionList.stWinManger.fpOnline(pstChnPort, enType, s32ProcessSourceId, cmdinf))
        {
            DBG_EXIT_ERR(0x73a, "Online error.\n");
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_Offline(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_BOOL bExist;

    MI_BUG_ON(0x74a, pstChnPort == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpOffline)
    {
        if (g_stRegionList.stWinManger.fpOffline(pstChnPort, enType, s32ProcessSourceId, cmdinf))
        {
            DBG_EXIT_ERR(0x75c, "Offline error.\n");
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MS_S32 _MI_RGN_IMPL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId)
{
    if (MI_RGN_HAL_Suspend(enType, s32ProcessSourceId))
    {
        DBG_EXIT_ERR(0x76b, "Suspend error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MS_S32 _MI_RGN_IMPL_Resume(mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId)
{
    if (MI_RGN_HAL_Resume(enType, s32ProcessSourceId))
    {
        DBG_EXIT_ERR(0x77a, "Rsume error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWinInstance(mi_rgn_WindowManger_t *pstWm)
{
    if (!pstWm)
    {
        return MI_ERR_RGN_BADADDR;
    }
    *pstWm = g_stRegionList.stWinManger;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_PassDeinit(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_BOOL bExist;

    MI_BUG_ON(0x794, pstCmdInfo == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(pstCmdInfo->stChnPortAttr.enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpPassDeinit)
    {
        if (g_stRegionList.stWinManger.fpPassDeinit(pstCmdInfo, pstCmdqInt))
        {
            DBG_EXIT_ERR(0x7a6, "PassDeinit error.\n");
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_RGN_IMPL_HasAnyRegion(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_BUG_ON(0x7b0, pstChnPort == NULL);
    if (g_stRegionList.stWinManger.fpHasAnyRegion)
    {
        return g_stRegionList.stWinManger.fpHasAnyRegion(pstChnPort);
    }
    DBG_ERR(0x7b3, "fpHasAnyRegion is null\n");
    return FALSE;
}

static MI_U32 _MI_RGN_IMPL_GetcmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    if (g_stRegionList.stWinManger.fpGetCmdqSize)
    {
        return g_stRegionList.stWinManger.fpGetCmdqSize(eType);
    }
    DBG_ERR(0x7bd, "fpGetCmdqSize is null\n");
    return MI_ERR_RGN_NOT_SUPPORT;
}

mi_rgn_InternalApis_t g_miRgnInternalApis = {
    .fpOnline = _MI_RGN_IMPL_Online,
    .fpOffline = _MI_RGN_IMPL_Offline,
    .fpProcess = _MI_RGN_IMPL_Process,
    .fpNotifyFrameDone = _MI_RGN_IMPL_NotifyFrameDone,
    .fpSuspend = _MI_RGN_IMPL_Suspend,
    .fpResume = _MI_RGN_IMPL_Resume,
    .fpPassDeinit = _MI_RGN_IMPL_PassDeinit,
    .fpHasAnyRegion = _MI_RGN_IMPL_HasAnyRegion,
    .fpGetCmdqSize = _MI_RGN_IMPL_GetcmdqSize,
    .fpAccessDevice = _MI_RGN_IMPL_AccessDevice,
    .fpLeaveDevice = _MI_RGN_IMPL_LeaveDevice,
    .fpGetWinInstance = _MI_RGN_IMPL_GetWinInstance,
};

void *mi_rgn_GetInternalApis(void)
{
    return &g_miRgnInternalApis;
}
