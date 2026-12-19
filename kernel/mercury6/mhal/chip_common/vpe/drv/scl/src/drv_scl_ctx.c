#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_st.h"
#include "../inc/scl_dbg.h"
#include "../inc/drv_scl_ctx.h"
#include "../../../hal/mercury6/scl/inc/hal_utility.h"
#include "cam_os_wrapper.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DRV_SCL_CTX_INST_MAX     50
#define DRV_SCL_CTX_INQUIRE_SIZE 0xC00
#define DRV_SCL_CTX_SRAM_SIZE    0xA80

#define DRV_SCL_CTX_MSG_PREFIX "[%s] [%s @ %d] "

#define DRV_SCL_CTX_DBG(line, fmt, args...)                                                          \
    do                                                                                               \
    {                                                                                                \
        if (gbDbgMessageLv[1] & 0x01)                                                                \
        {                                                                                            \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING DRV_SCL_CTX_MSG_PREFIX fmt                  \
                                          : KERN_DEBUG DRV_SCL_CTX_MSG_PREFIX fmt,                   \
                        "DRV_SCL_CTX", __FUNCTION__, line, ##args);                                  \
        }                                                                                            \
    } while (0)

#define DRV_SCL_CTX_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m" DRV_SCL_CTX_MSG_PREFIX fmt "\033[m", "DRV_SCL_CTX", __FUNCTION__, line, ##args)

#define SCL_ERR(fmt, args...) CamOsPrintf(KERN_WARNING "\033[1;31m" fmt "\033[m", ##args)

unsigned char DrvSclCtxInit(void);
unsigned char DrvSclCtxDeInit(void);
DrvSclCtxConfig_t *DrvSclCtxAllocate(DrvSclCtxIdType_e enCtxId);
DrvSclCtxLastCtxType_e DrvSclCtxIsLastHandler(DrvSclCtxConfig_t *pstDrvCtx);
unsigned char DrvSclCtxFree(DrvSclCtxConfig_t *pstDrvCtx);
unsigned char DrvSclCtxClean(DrvSclCtxConfig_t *pstDrvCtx);
DrvSclCtxConfig_t *DrvSclCtxGetCtx(short unsigned int u16Inst);
static inline DrvSclCtxLockConfig_t *_DrvSclCtxGetLockConfig(DrvSclCtxIdType_e enCtxId);
unsigned char DrvSclCtxSetLockConfig(DrvSclCtxIdType_e enCtxId);
unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId);
void DrvSclCtxDumpInquireBuf(void *pvCtx);

DrvSclCtxConfig_t gstGeneralCtx;

DrvSclCtxConfig_t gstSclCtxTbl[50];

DrvSclCtxLockConfig_t gstSclCtxLockTbl;

static unsigned char m_bCtxInit;

unsigned char DrvSclCtxInit(void)
{
    unsigned int i;
    unsigned char bRet = TRUE;
    unsigned char u8CtxLockName[E_DRV_SCL_CTX_ID_NUM][16] = {"SCLCTXLOCK1"};

    if (m_bCtxInit == TRUE)
    {
        return bRet;
    }

    m_bCtxInit = TRUE;

    for (i = 0; i < E_DRV_SCL_CTX_ID_NUM; i++)
    {
        DrvSclOsMemset(&gstSclCtxLockTbl, 0, sizeof(DrvSclCtxLockConfig_t));

        gstSclCtxLockTbl.bLock    = FALSE;
        gstSclCtxLockTbl.s32Mutex = DrvSclOsCreateSpinlock(E_DRV_SCLOS_FIFO, u8CtxLockName[i], 1);
        gstSclCtxLockTbl.s32Sem   = DrvSclOsTsemInit(1);

        if (gstSclCtxLockTbl.s32Mutex == -1 || gstSclCtxLockTbl.s32Sem == -1)
        {
            DRV_SCL_CTX_ERR(73, "Allocate Lock Config [%d] Fail\n", i);
            DrvSclOsDeleteSpinlock(gstSclCtxLockTbl.s32Mutex);
            DrvSclOsTsemDeinit(gstSclCtxLockTbl.s32Sem);
            return FALSE;
        }
    }

    DrvSclOsMemset(&gstGeneralCtx, 0, sizeof(DrvSclCtxConfig_t));

    gstGeneralCtx.stCtx.u32TblCnt     = 0;
    gstGeneralCtx.stCtx.pvInquireTbl  = DrvSclOsMemalloc(DRV_SCL_CTX_INQUIRE_SIZE, GFP_KERNEL);
    gstGeneralCtx.stCtx.pvSclMhalCtx  = DrvSclOsMemalloc(sizeof(MhalSclHandleConfig_t), GFP_KERNEL);
    gstGeneralCtx.stCtx.pvSclHalHwCtx = DrvSclOsMemalloc(sizeof(HalSclHwCtxConfig_t), GFP_KERNEL);

    for (i = 0; i < E_HAL_SCL_CTX_CMDBUF_NUM; i++)
    {
        gstGeneralCtx.stCtx.pvSramTbl[i] = DrvSclOsMemalloc(DRV_SCL_CTX_SRAM_SIZE, GFP_KERNEL);
        if (gstGeneralCtx.stCtx.pvSramTbl[i])
            DrvSclOsMemset(gstGeneralCtx.stCtx.pvSramTbl[i], 0, DRV_SCL_CTX_SRAM_SIZE);
        gstGeneralCtx.stCtx.u32SramTblCnt[i] = 0;
    }

    if (gstGeneralCtx.stCtx.pvInquireTbl == NULL || gstGeneralCtx.stCtx.pvSclMhalCtx == NULL
        || gstGeneralCtx.stCtx.pvSclHalHwCtx == NULL)
    {
        DRV_SCL_CTX_ERR(101, "Allocate General Ctx Fail\n");
        if (gstGeneralCtx.stCtx.pvInquireTbl)
            DrvSclOsMemFree(gstGeneralCtx.stCtx.pvInquireTbl);
        if (gstGeneralCtx.stCtx.pvSclMhalCtx)
            DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSclMhalCtx);
        if (gstGeneralCtx.stCtx.pvSclHalHwCtx)
            DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSclHalHwCtx);
        for (i = 0; i < E_HAL_SCL_CTX_CMDBUF_NUM; i++)
        {
            if (gstGeneralCtx.stCtx.pvSramTbl[i])
                DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSramTbl[i]);
        }
        DrvSclOsMemset(&gstGeneralCtx, 0, sizeof(DrvSclCtxConfig_t));
        m_bCtxInit = FALSE;
        return FALSE;
    }

    DrvSclOsMemset(gstGeneralCtx.stCtx.pvInquireTbl, 0, DRV_SCL_CTX_INQUIRE_SIZE);
    DrvSclOsMemset(gstGeneralCtx.stCtx.pvSclMhalCtx, 0, sizeof(MhalSclHandleConfig_t));
    DrvSclOsMemset(gstGeneralCtx.stCtx.pvSclHalHwCtx, 0, sizeof(HalSclHwCtxConfig_t));

    for (i = 0; i < E_HAL_SCL_CTX_CMDBUF_NUM; i++)
    {
        if (gstGeneralCtx.stCtx.pvSramTbl[i])
        {
            DrvSclOsMemset(gstGeneralCtx.stCtx.pvSramTbl[i], 0, DRV_SCL_CTX_SRAM_SIZE);
        }
    }

    HalUtilitySetDefaultBuffer(gstGeneralCtx.stCtx.pvInquireTbl, &gstGeneralCtx.stCtx.u32TblCnt);

    for (i = 0; i < E_HAL_SCL_CTX_CMDBUF_NUM; i++)
    {
        if (gstGeneralCtx.stCtx.pvSramTbl[i])
        {
            HalUtilitySetDefaultSramTblBuffer(i, gstGeneralCtx.stCtx.pvSramTbl[i], &gstGeneralCtx.stCtx.u32SramTblCnt[i]);
        }
    }

    HalUtilityInit(gstSclCtxLockTbl.s32Mutex);

    DrvSclOsMemset(gstSclCtxTbl, 0, sizeof(gstSclCtxTbl));

    for (i = 0; i < DRV_SCL_CTX_INST_MAX; i++)
    {
        gstSclCtxTbl[i].bUsed     = FALSE;
        gstSclCtxTbl[i].enCtxId   = E_DRV_SCL_CTX_ID_SC_ALL;
        gstSclCtxTbl[i].u16InstId = i;
    }

    return bRet;
}

unsigned char DrvSclCtxDeInit(void)
{
    unsigned char i, j;
    unsigned char bRet = TRUE;

    if (m_bCtxInit == FALSE)
    {
        return bRet;
    }

    m_bCtxInit = FALSE;

    HalUtilityDeInit();

    if (gstSclCtxLockTbl.s32Mutex != -1 || gstSclCtxLockTbl.s32Sem != -1)
    {
        DrvSclOsDeleteSpinlock(gstSclCtxLockTbl.s32Mutex);
        DrvSclOsTsemDeinit(gstSclCtxLockTbl.s32Sem);
        gstSclCtxLockTbl.s32Mutex = -1;
        gstSclCtxLockTbl.s32Sem   = -1;
        gstSclCtxLockTbl.bLock    = bRet = FALSE;
    }

    gstGeneralCtx.bUsed           = FALSE;
    gstGeneralCtx.enCtxId         = E_DRV_SCL_CTX_ID_SC_ALL;
    gstGeneralCtx.stCtx.u32TblCnt = 0;

    if (gstGeneralCtx.stCtx.pvInquireTbl)
    {
        DrvSclOsMemFree(gstGeneralCtx.stCtx.pvInquireTbl);
    }
    if (gstGeneralCtx.stCtx.pvSclMhalCtx)
    {
        DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSclMhalCtx);
    }
    if (gstGeneralCtx.stCtx.pvSclHalHwCtx)
    {
        DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSclHalHwCtx);
    }
    gstGeneralCtx.stCtx.pvInquireTbl  = NULL;
    gstGeneralCtx.stCtx.pvSclMhalCtx  = NULL;
    gstGeneralCtx.stCtx.pvSclHalHwCtx = NULL;

    for (i = 0; i < E_HAL_SCL_CTX_CMDBUF_NUM; i++)
    {
        if (gstGeneralCtx.stCtx.pvSramTbl[i])
        {
            DrvSclOsMemFree(gstGeneralCtx.stCtx.pvSramTbl[i]);
            gstGeneralCtx.stCtx.pvSramTbl[i]     = NULL;
            gstGeneralCtx.stCtx.u32SramTblCnt[i] = 0;
        }
    }

    for (i = 0; i < DRV_SCL_CTX_INST_MAX; i++)
    {
        gstSclCtxTbl[i].bUsed           = FALSE;
        gstSclCtxTbl[i].enCtxId         = E_DRV_SCL_CTX_ID_NUM;
        gstSclCtxTbl[i].stCtx.u32TblCnt = 0;
        for (j = 0; j < E_HAL_SCL_CTX_CMDBUF_NUM; j++)
        {
            if (gstGeneralCtx.stCtx.pvSramTbl[j])
            {
                DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSramTbl[j]);
                gstSclCtxTbl[i].stCtx.pvSramTbl[j]     = NULL;
                gstSclCtxTbl[i].stCtx.u32SramTblCnt[j] = 0;
            }
        }
    }

    return bRet;
}

DrvSclCtxConfig_t *DrvSclCtxAllocate(DrvSclCtxIdType_e enCtxId)
{
    DrvSclCtxConfig_t *pstDrvCtx = NULL;
    unsigned char      u8bRet    = FALSE;
    short unsigned int u16Start, u16End;
    unsigned int       i, j;

    u16Start = enCtxId * DRV_SCL_CTX_INST_MAX;
    u16End   = u16Start + DRV_SCL_CTX_INST_MAX;

    for (i = u16Start; i < u16End; i++)
    {
        if (gstSclCtxTbl[i].bUsed == FALSE)
        {
            pstDrvCtx = &gstSclCtxTbl[i];

            gstSclCtxTbl[i].bUsed   = TRUE;
            gstSclCtxTbl[i].enCtxId = enCtxId;

            gstSclCtxTbl[i].stCtx.u32TblCnt = 0;

            gstSclCtxTbl[i].stCtx.pvInquireTbl  = DrvSclOsMemalloc(DRV_SCL_CTX_INQUIRE_SIZE, GFP_KERNEL);
            gstSclCtxTbl[i].stCtx.pvSclMhalCtx  = DrvSclOsMemalloc(sizeof(MhalSclHandleConfig_t), GFP_KERNEL);
            gstSclCtxTbl[i].stCtx.pvSclHalHwCtx = DrvSclOsMemalloc(sizeof(HalSclHwCtxConfig_t), GFP_KERNEL);

            if (gstSclCtxTbl[i].stCtx.pvInquireTbl == NULL || gstSclCtxTbl[i].stCtx.pvSclMhalCtx == NULL
                || gstSclCtxTbl[i].stCtx.pvSclHalHwCtx == NULL)
            {
                if (gstSclCtxTbl[i].stCtx.pvInquireTbl)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvInquireTbl);
                    gstSclCtxTbl[i].stCtx.pvInquireTbl = NULL;
                }
                if (gstSclCtxTbl[i].stCtx.pvSclMhalCtx)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSclMhalCtx);
                    gstSclCtxTbl[i].stCtx.pvSclMhalCtx = NULL;
                }
                if (gstSclCtxTbl[i].stCtx.pvSclHalHwCtx)
                {
                    DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSclHalHwCtx);
                    gstSclCtxTbl[i].stCtx.pvSclHalHwCtx = NULL;
                }
                for (j = 0; j < E_HAL_SCL_CTX_CMDBUF_NUM; j++)
                {
                    if (gstSclCtxTbl[i].stCtx.pvSramTbl[j])
                    {
                        DrvSclOsMemFree(gstSclCtxTbl[i].stCtx.pvSramTbl[j]);
                        gstSclCtxTbl[i].stCtx.pvSramTbl[j] = NULL;
                    }
                }

                DRV_SCL_CTX_ERR(288, "Inst [%ld] Allocate Buffer Fail\n", i);
                return NULL;
            }

            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvInquireTbl, 0, DRV_SCL_CTX_INQUIRE_SIZE);
            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvSclMhalCtx, 0, sizeof(MhalSclHandleConfig_t));
            DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvSclHalHwCtx, 0, sizeof(HalSclHwCtxConfig_t));

            for (j = 0; j < E_HAL_SCL_CTX_CMDBUF_NUM; j++)
            {
                if (gstSclCtxTbl[i].stCtx.pvSramTbl[j])
                {
                    DrvSclOsMemset(gstSclCtxTbl[i].stCtx.pvSramTbl[j], 0, 0);
                }
            }

            u8bRet = TRUE;
            break;
        }
    }

    if (u8bRet == FALSE)
    {
        DRV_SCL_CTX_ERR(313, "Can't find empty inst\n");
        pstDrvCtx = NULL;
    }
    else
    {
        DRV_SCL_CTX_DBG(317, "InstId [%hu] DrvCtx [%x] HalCtx [%x] MhalCtx [%x] HalHwCtx [%x]\n",
                        gstSclCtxTbl[i].u16InstId, (unsigned int)pstDrvCtx, (unsigned int)&gstSclCtxTbl[i].stCtx,
                        (unsigned int)gstSclCtxTbl[i].stCtx.pvSclMhalCtx, (unsigned int)gstSclCtxTbl[i].stCtx.pvSclHalHwCtx);
    }

    return pstDrvCtx;
}

DrvSclCtxLastCtxType_e DrvSclCtxIsLastHandler(DrvSclCtxConfig_t *pstDrvCtx)
{
    DrvSclCtxLastCtxType_e enLastType = E_DRV_SCL_CTX_LAST_SC_NONE;
    unsigned char          bCtxExist  = FALSE;
    short unsigned int     i, u16Start, u16End;
    HalSclInputPortMode_e  enInputMode;
    short unsigned int     u16TotalCnt = 0, u16MainCnt[E_HAL_SCL_INPUT_MODE_NUM];
    DrvSclCtxIdType_e      enCtxId;
    MhalSclHandleConfig_t *pstMhalCtx;
    MhalSclHandleConfig_t *pstCurMhalCtx;

    if (pstDrvCtx == NULL)
    {
        return enLastType;
    }

    enCtxId       = pstDrvCtx->enCtxId;
    pstCurMhalCtx = (MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx;

    u16Start = enCtxId * DRV_SCL_CTX_INST_MAX;
    u16End   = u16Start + DRV_SCL_CTX_INST_MAX;
    DrvSclOsMemset(u16MainCnt, 0, sizeof(u16MainCnt));

    for (i = u16Start; i < u16End; i++)
    {
        if (gstSclCtxTbl[i].bUsed == TRUE)
        {
            u16TotalCnt++;

            if (enCtxId == E_DRV_SCL_CTX_ID_SC_ALL)
            {
                pstMhalCtx = (MhalSclHandleConfig_t *)gstSclCtxTbl[i].stCtx.pvSclMhalCtx;
                for (enInputMode = E_HAL_SCL_INPUT_MODE_ISP; enInputMode < E_HAL_SCL_INPUT_MODE_NUM; enInputMode++)
                {
                    if (pstMhalCtx->eInMode == enInputMode && pstCurMhalCtx->eInMode == enInputMode)
                    {
                        u16MainCnt[enInputMode]++;
                    }
                }
            }

            if (pstDrvCtx == &gstSclCtxTbl[i])
            {
                bCtxExist = TRUE;
            }
        }
    }

    if (bCtxExist)
    {
        enLastType = u16TotalCnt == 1                              ? E_DRV_SCL_CTX_LAST_SC_ALL
                     : u16MainCnt[E_HAL_SCL_INPUT_MODE_ISP] == 1  ? E_DRV_SCL_CTX_LAST_SC_ISP
                     : u16MainCnt[E_HAL_SCL_INPUT_MODE_RDMA] == 1 ? E_DRV_SCL_CTX_LAST_SC_RDMA
                     : u16MainCnt[E_HAL_SCL_INPUT_MODE_VIF] == 1  ? E_DRV_SCL_CTX_LAST_SC_VIF
                     : u16MainCnt[E_HAL_SCL_INPUT_MODE_DIP] == 1  ? (E_DRV_SCL_CTX_LAST_SC_RDMA | 0x1)
                     : u16MainCnt[E_HAL_SCL_INPUT_MODE_ROT] == 1  ? E_DRV_SCL_CTX_LAST_SC_ROT
                     : u16MainCnt[E_HAL_SCL_INPUT_MODE_MAP] == 1  ? E_DRV_SCL_CTX_LAST_SC_MAP
                                                                  : E_DRV_SCL_CTX_LAST_SC_NONE;
    }

    return enLastType;
}

unsigned char DrvSclCtxFree(DrvSclCtxConfig_t *pstDrvCtx)
{
    unsigned int i, j;

    if (pstDrvCtx == NULL)
    {
        return FALSE;
    }

    pstDrvCtx->bUsed   = FALSE;
    pstDrvCtx->enCtxId = E_DRV_SCL_CTX_ID_NUM;
    if (pstDrvCtx->stCtx.pvInquireTbl)
    {
        DrvSclOsMemFree(pstDrvCtx->stCtx.pvInquireTbl);
        pstDrvCtx->stCtx.pvInquireTbl = NULL;
    }
    if (pstDrvCtx->stCtx.pvSclMhalCtx)
    {
        DrvSclOsMemFree(pstDrvCtx->stCtx.pvSclMhalCtx);
        pstDrvCtx->stCtx.pvSclMhalCtx = NULL;
    }
    if (pstDrvCtx->stCtx.pvSclHalHwCtx)
    {
        DrvSclOsMemFree(pstDrvCtx->stCtx.pvSclHalHwCtx);
        pstDrvCtx->stCtx.pvSclHalHwCtx = NULL;
    }

    for (i = 0; i < E_HAL_SCL_CTX_CMDBUF_NUM; i++)
    {
        if (pstDrvCtx->stCtx.pvSramTbl[i])
        {
            SCL_ERR("[DrvSclCtxFree] %d %p\n", i, pstDrvCtx->stCtx.pvInquireTbl);
            for (j = 0; j < E_HAL_SCL_CTX_CMDBUF_NUM; j++)
            {
                SCL_ERR("[DrvSclCtxFree] pvSramTbl[%d]=%p u32SramTblCnt=%d\n", j, pstDrvCtx->stCtx.pvSramTbl[j],
                        pstDrvCtx->stCtx.u32SramTblCnt[j]);
            }
            SCL_ERR("[DrvSclCtxFree] %d %p %p %d\n", i, pstDrvCtx->stCtx.pvSclMhalCtx, pstDrvCtx->stCtx.pvSclHalHwCtx,
                    pstDrvCtx->stCtx.u32TblCnt);
            if ((unsigned int)pstDrvCtx->stCtx.pvSramTbl[i] > 0xC0000000)
            {
                DrvSclOsMemset(pstDrvCtx->stCtx.pvSramTbl[i], 0, 0);
                DrvSclOsMemFree(pstDrvCtx->stCtx.pvSramTbl[i]);
            }
            pstDrvCtx->stCtx.pvSramTbl[i]     = NULL;
            pstDrvCtx->stCtx.u32SramTblCnt[i] = 0;
        }
    }

    DRV_SCL_CTX_DBG(435, "InstId [%hu] DrvCtx [%x] HalCtx [%x] MhalCtx [%x] HalHwCtx [%x]\n", pstDrvCtx->u16InstId,
                    (unsigned int)pstDrvCtx, (unsigned int)&pstDrvCtx->stCtx, (unsigned int)pstDrvCtx->stCtx.pvSclMhalCtx,
                    (unsigned int)pstDrvCtx->stCtx.pvSclHalHwCtx);

    return TRUE;
}

unsigned char DrvSclCtxClean(DrvSclCtxConfig_t *pstDrvCtx)
{
    unsigned int      u32HalSize, u32MhalSize;
    DrvSclCtxIdType_e enCtxId;

    if (pstDrvCtx == NULL)
    {
        return FALSE;
    }

    enCtxId     = pstDrvCtx->enCtxId;
    u32HalSize  = enCtxId == E_DRV_SCL_CTX_ID_SC_ALL ? sizeof(HalSclHwCtxConfig_t) : 0;
    u32MhalSize = enCtxId == E_DRV_SCL_CTX_ID_SC_ALL ? sizeof(MhalSclHandleConfig_t) : 0;

    if (pstDrvCtx->stCtx.pvInquireTbl)
    {
        DrvSclOsMemset(pstDrvCtx->stCtx.pvInquireTbl, 0, DRV_SCL_CTX_INQUIRE_SIZE);
    }
    if (pstDrvCtx->stCtx.pvSclMhalCtx)
    {
        DrvSclOsMemset(pstDrvCtx->stCtx.pvSclMhalCtx, 0, u32MhalSize);
    }
    if (pstDrvCtx->stCtx.pvSclHalHwCtx)
    {
        DrvSclOsMemset(pstDrvCtx->stCtx.pvSclHalHwCtx, 0, u32HalSize);
    }
    pstDrvCtx->stCtx.u32TblCnt = 0;

    DRV_SCL_CTX_DBG(474, "InstId [%hu] DrvCtx [%x] HalCtx [%x] MhalCtx [%x] HalHwCtx [%x]\n", pstDrvCtx->u16InstId,
                    (unsigned int)pstDrvCtx, (unsigned int)&pstDrvCtx->stCtx, (unsigned int)pstDrvCtx->stCtx.pvSclMhalCtx,
                    (unsigned int)pstDrvCtx->stCtx.pvSclHalHwCtx);

    return TRUE;
}

DrvSclCtxConfig_t *DrvSclCtxGetCtx(short unsigned int u16Inst)
{
    return &gstSclCtxTbl[u16Inst];
}

static inline DrvSclCtxLockConfig_t *_DrvSclCtxGetLockConfig(DrvSclCtxIdType_e enCtxId)
{
    DrvSclCtxLockConfig_t *pstSclCtxLockTbl = &gstSclCtxLockTbl;

    return pstSclCtxLockTbl;
}

unsigned char DrvSclCtxSetLockConfig(DrvSclCtxIdType_e enCtxId)
{
    DrvSclCtxLockConfig_t *pstSclCtxLockTbl;

    pstSclCtxLockTbl = _DrvSclCtxGetLockConfig(enCtxId);

    DrvSclOsObtainTsem(pstSclCtxLockTbl->s32Sem);
    pstSclCtxLockTbl->bLock = TRUE;

    return FALSE;
}

unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId)
{
    unsigned char          bRet = FALSE;
    DrvSclCtxLockConfig_t *pstSclCtxLockTbl;

    pstSclCtxLockTbl = _DrvSclCtxGetLockConfig(enCtxId);

    if (pstSclCtxLockTbl->bLock)
    {
        pstSclCtxLockTbl->bLock = FALSE;
        DrvSclOsReleaseTsem(pstSclCtxLockTbl->s32Sem);
    }

    return bRet;
}

void DrvSclCtxDumpInquireBuf(void *pvCtx)
{
    HalUtilityDumpInquireBuf(pvCtx);
}
