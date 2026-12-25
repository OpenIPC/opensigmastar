#ifndef _IMPL_RGN_MI_RGN_LOCAL_H_
#define _IMPL_RGN_MI_RGN_LOCAL_H_

#include "../../interface/include/internal/kernel/mi_print.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"

MI_BOOL IS_PRINT_MATCH_rgn(int level, const char *file, const char *func);

#undef MI_PRINT_MATCH
#define MI_PRINT_MATCH IS_PRINT_MATCH_rgn

#define MI_RGN_CHECK_POINTER_BUG(line, ptr)                                                              \
    do                                                                                                   \
    {                                                                                                    \
        if (NULL == (ptr))                                                                               \
        {                                                                                                \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", MI_SYS_Proc_FuncName(), line);     \
            MI_SYS_Proc_BugOn(line);                                                                     \
        }                                                                                                \
    } while (0)

extern MHAL_RGN_ChipCapOps_t g_stMhalChipCapOps;
extern MI_U32 g_u32ColorKeyMask;

#define MI_RGN_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_RGN_MIN(a, b) ((a) < (b) ? (a) : (b))

#define MI_RGN_ALIGN_DOWN(x, a) ((x) / (a) * (a))
#define MI_RGN_ALIGN_UP(x, a)   (((x) + (a) - 1) / (a) * (a))

#define MI_RGN_SCALE_POS(pos, size) ((MI_S32)((pos) * (size)) / 8192)

#define MI_RGN_CLIP_RECT(pstRect, pstSize)                                                                               \
    do                                                                                                                   \
    {                                                                                                                    \
        (pstRect)->s32X = MI_RGN_MAX(MI_RGN_MIN((pstRect)->s32X, (MI_S32)(pstSize)->u32Width), 0);                       \
        (pstRect)->s32Y = MI_RGN_MAX(MI_RGN_MIN((pstRect)->s32Y, (MI_S32)(pstSize)->u32Height), 0);                      \
        if ((MI_S32)(pstSize)->u32Width < (MI_S32)((pstRect)->u32Width + (pstRect)->s32X))                               \
        {                                                                                                                \
            (pstRect)->u32Width = (pstSize)->u32Width - (pstRect)->s32X;                                                 \
        }                                                                                                                \
        (pstRect)->u32Width = MI_RGN_MAX((MI_S32)(pstRect)->u32Width, 0);                                                \
        if ((MI_S32)(pstSize)->u32Height < (MI_S32)((pstRect)->u32Height + (pstRect)->s32Y))                             \
        {                                                                                                                \
            (pstRect)->u32Height = (pstSize)->u32Height - (pstRect)->s32Y;                                               \
        }                                                                                                                \
        (pstRect)->u32Height = MI_RGN_MAX((MI_S32)(pstRect)->u32Height, 0);                                              \
    } while (0)

#define MI_RGN_SCALE_RECT(pstDst, pstSrc, pstSize, u32HAlign, u32VAlign)                                                 \
    do                                                                                                                   \
    {                                                                                                                    \
        (pstDst)->s32X = MI_RGN_ALIGN_DOWN(MI_RGN_SCALE_POS((pstSrc)->s32X, (pstSize)->u32Width), u32HAlign);            \
        (pstDst)->s32Y = MI_RGN_ALIGN_DOWN(MI_RGN_SCALE_POS((pstSrc)->s32Y, (pstSize)->u32Height), u32VAlign);           \
        (pstDst)->u32Width =                                                                                             \
            MI_RGN_ALIGN_UP(MI_RGN_SCALE_POS((pstSrc)->s32X + (pstSrc)->u32Width, (pstSize)->u32Width), u32HAlign)       \
            - (pstDst)->s32X;                                                                                            \
        (pstDst)->u32Height =                                                                                            \
            MI_RGN_ALIGN_UP(MI_RGN_SCALE_POS((pstSrc)->s32Y + (pstSrc)->u32Height, (pstSize)->u32Height), u32VAlign)     \
            - (pstDst)->s32Y;                                                                                            \
    } while (0)

#define MI_RGN_CONVERT_BLOCK_SIZE(line, blk, mhalblk)          \
    do                                                         \
    {                                                          \
        switch (blk)                                           \
        {                                                      \
            case E_MI_RGN_BLOCK_SIZE_4:                        \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_4;         \
                break;                                         \
            case E_MI_RGN_BLOCK_SIZE_8:                        \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_8;         \
                break;                                         \
            case E_MI_RGN_BLOCK_SIZE_16:                       \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_16;        \
                break;                                         \
            case E_MI_RGN_BLOCK_SIZE_32:                       \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_32;        \
                break;                                         \
            case E_MI_RGN_BLOCK_SIZE_64:                       \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_64;        \
                break;                                         \
            case E_MI_RGN_BLOCK_SIZE_128:                      \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_128;       \
                break;                                         \
            case E_MI_RGN_BLOCK_SIZE_256:                      \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_256;       \
                break;                                         \
            default:                                           \
                DBG_ERR(line, "Err mosaic block size!!\n");    \
                mhalblk = E_MHAL_RGN_MFF_BLOCK_SIZE_MAX;       \
                break;                                         \
        }                                                      \
    } while (0)

#define MI_RGN_CONVERT_PIXEL_FORMAT(line, fmt, mhalfmt)     \
    do                                                      \
    {                                                       \
        switch (fmt)                                        \
        {                                                   \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:            \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555; \
                break;                                      \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:            \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444; \
                break;                                      \
            case E_MI_RGN_PIXEL_FORMAT_I2:                  \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_I2;       \
                break;                                      \
            case E_MI_RGN_PIXEL_FORMAT_I4:                  \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_I4;       \
                break;                                      \
            case E_MI_RGN_PIXEL_FORMAT_I8:                  \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_I8;       \
                break;                                      \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:              \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_RGB565;   \
                break;                                      \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:            \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888; \
                break;                                      \
            default:                                        \
                MI_SYS_Proc_BugOn(line);                    \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_MAX;      \
                break;                                      \
        }                                                   \
    } while (0)

#define MI_RGN_CONVERT_BUF_FORMAT(fmt, buffmt)          \
    do                                                  \
    {                                                   \
        switch (fmt)                                    \
        {                                               \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:        \
                buffmt = E_MI_RGN_BUF_FMT_ARGB1555;     \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:        \
                buffmt = E_MI_RGN_BUF_FMT_ARGB4444;     \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_I2:              \
                buffmt = E_MI_RGN_BUF_FMT_2BPP;         \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_I4:              \
                buffmt = E_MI_RGN_BUF_FMT_4BPP;         \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_I8:              \
                buffmt = E_MI_RGN_BUF_FMT_8BPP;         \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:          \
                buffmt = E_MI_RGN_BUF_FMT_RGB565;       \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:        \
                buffmt = E_MI_RGN_BUF_FMT_ARGB8888;     \
                break;                                  \
            default:                                    \
                buffmt = E_MI_RGN_BUF_FMT_MAX;          \
                break;                                  \
        }                                               \
    } while (0)

#define MI_RGN_CONVERT_TARGET_TYPE(type, target)              \
    do                                                        \
    {                                                         \
        switch (type)                                         \
        {                                                     \
            case E_MI_RGN_SRC_TYPE_SCL:                       \
                target = E_MHAL_RGN_TARGET_TYPE_SCL;          \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_SCL_RDMA0:                 \
                target = E_MHAL_RGN_TARGET_TYPE_SCL_RDMA;     \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_SCL_ISP0:                  \
                target = E_MHAL_RGN_TARGET_TYPE_SCL_ISP;      \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_DISP_UI:                   \
                target = E_MHAL_RGN_TARGET_TYPE_DISP_UI;      \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_DISP_CUSR_0:               \
                target = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;  \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_DISP_CUSR_1:               \
                target = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1;  \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_LDC:                       \
                target = E_MHAL_RGN_TARGET_TYPE_LDC;          \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_VENC:                      \
                target = E_MHAL_RGN_TARGET_TYPE_VENC;         \
                break;                                        \
            case E_MI_RGN_SRC_TYPE_JPE:                       \
                target = E_MHAL_RGN_TARGET_TYPE_JPE;          \
                break;                                        \
            default:                                          \
                target = E_MHAL_RGN_TARGET_TYPE_MAX;          \
                break;                                        \
        }                                                     \
    } while (0)

#define MI_RGN_CONVERT_MODULE_TARGET(line, pstChnPort, target)                                                          \
    do                                                                                                                 \
    {                                                                                                                  \
        switch ((pstChnPort)->eModId)                                                                                  \
        {                                                                                                              \
            case E_MI_MODULE_ID_SCL:                                                                                   \
                target = (pstChnPort)->bInputPort ? E_MHAL_RGN_TARGET_TYPE_SCL_RDMA : E_MHAL_RGN_TARGET_TYPE_SCL;      \
                break;                                                                                                 \
            case E_MI_MODULE_ID_VENC:                                                                                  \
                target = (pstChnPort)->s32DevId > 7 ? E_MHAL_RGN_TARGET_TYPE_JPE : E_MHAL_RGN_TARGET_TYPE_VENC;        \
                break;                                                                                                 \
            case E_MI_MODULE_ID_LDC:                                                                                   \
                target = E_MHAL_RGN_TARGET_TYPE_LDC;                                                                   \
                break;                                                                                                 \
            case E_MI_MODULE_ID_DISP:                                                                                  \
                target = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;                                                            \
                break;                                                                                                 \
            default:                                                                                                   \
                DBG_ERR(line, "Err format!!\n");                                                                       \
                target = E_MHAL_RGN_TARGET_TYPE_MAX;                                                                   \
                break;                                                                                                 \
        }                                                                                                              \
    } while (0)

#define MI_RGN_HEAD_CHNPORT(pstHead) \
    (&CAM_OS_CONTAINER_OF(pstHead, MI_RGN_COMMON_HashMapHeadData_t, stChnPortHeadData)->stChnPort)

#define MI_RGN_DEV_CNT_INC(pData)                                              \
    do                                                                         \
    {                                                                          \
        MI_RGN_HAL_DevCntData_t *pstCntData = (MI_RGN_HAL_DevCntData_t *)(pData); \
        if (pstCntData && pstCntData->u32CurCnt < pstCntData->u32MaxCnt)       \
        {                                                                      \
            pstCntData->u32CurCnt++;                                           \
        }                                                                      \
    } while (0)

#define MI_RGN_DEV_CNT_DEC(pData)                                              \
    do                                                                         \
    {                                                                          \
        MI_RGN_HAL_DevCntData_t *pstCntData = (MI_RGN_HAL_DevCntData_t *)(pData); \
        if (pstCntData && pstCntData->u32CurCnt)                               \
        {                                                                      \
            pstCntData->u32CurCnt--;                                           \
        }                                                                      \
    } while (0)

#define MI_RGN_DEV_CNT_IS_FULL(pData)                                                     \
    ((pData) == NULL                                                                      \
     || ((MI_RGN_HAL_DevCntData_t *)(pData))->u32CurCnt == ((MI_RGN_HAL_DevCntData_t *)(pData))->u32MaxCnt)

#define MI_RGN_DEV_CNT_GET(pData)      ((pData) ? ((MI_RGN_HAL_DevCntData_t *)(pData))->u32CurCnt : 0)
#define MI_RGN_DEV_POLY_CNT_GET(pData) ((pData) ? ((MI_RGN_HAL_DevCntData_t *)(pData))->u32PolyCnt : 0)
#define MI_RGN_DEV_MAX_CNT_GET(pData)  ((pData) ? ((MI_RGN_HAL_DevCntData_t *)(pData))->u32MaxCnt : 0)

#define MI_RGN_TIME_CNT_UPDATE(pstFifo, stStartTime, stEndTime)                                                        \
    do                                                                                                                 \
    {                                                                                                                  \
        MI_S64 s64Diff;                                                                                                \
        if ((pstFifo)->u8Rear == (pstFifo)->u8Front)                                                                   \
        {                                                                                                              \
            (pstFifo)->u8Front = (pstFifo)->u8Rear + 1;                                                                \
        }                                                                                                              \
        if ((pstFifo)->u8Front > 9)                                                                                    \
        {                                                                                                              \
            (pstFifo)->u8Front = 0;                                                                                    \
        }                                                                                                              \
        s64Diff = CamOsTimeDiff(&(stStartTime), &(stEndTime), CAM_OS_TIME_DIFF_US);                                    \
        (pstFifo)->s64CostMax = MI_RGN_MAX((pstFifo)->s64CostMax, s64Diff);                                            \
        (pstFifo)->s64CostMin = (pstFifo)->s64CostMin ? MI_RGN_MIN((pstFifo)->s64CostMin, s64Diff) : s64Diff;          \
        (pstFifo)->astTimeCnt[(pstFifo)->u8Rear].stStart = stStartTime;                                                \
        (pstFifo)->astTimeCnt[(pstFifo)->u8Rear].stEnd = stEndTime;                                                    \
        if ((pstFifo)->u8Rear != (pstFifo)->u8Last)                                                                    \
        {                                                                                                              \
            s64Diff = CamOsTimeDiff(&(pstFifo)->astTimeCnt[(pstFifo)->u8Last].stEnd,                                   \
                                    &(pstFifo)->astTimeCnt[(pstFifo)->u8Rear].stStart, CAM_OS_TIME_DIFF_MS);           \
            (pstFifo)->s64FpsMax = MI_RGN_MAX((pstFifo)->s64FpsMax, s64Diff);                                          \
            (pstFifo)->s64FpsMin = (pstFifo)->s64FpsMin ? MI_RGN_MIN((pstFifo)->s64FpsMin, s64Diff) : s64Diff;         \
        }                                                                                                              \
        (pstFifo)->u8Last = (pstFifo)->u8Rear;                                                                         \
        (pstFifo)->u8Rear++;                                                                                           \
        if ((pstFifo)->u8Rear > 9)                                                                                     \
        {                                                                                                              \
            (pstFifo)->u8Rear = 0;                                                                                     \
        }                                                                                                              \
        (pstFifo)->u64Cnt++;                                                                                           \
    } while (0)

#define MI_RGN_CHECK_POINTER_RET(line, ptr, ret)                                                         \
    do                                                                                                   \
    {                                                                                                    \
        if (NULL == (ptr))                                                                               \
        {                                                                                                \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", MI_SYS_Proc_FuncName(), line);     \
            return ret;                                                                                  \
        }                                                                                                \
    } while (0)

#define MI_RGN_INSERT_BY_LAYER(pstLd, pstList, pstPos)                                                      \
    do                                                                                                      \
    {                                                                                                       \
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, pstList, stChnPortList)                                          \
        {                                                                                                   \
            if (pstPos->stAttachedChnPortPara.u32Layer > (pstLd)->stAttachedChnPortPara.u32Layer)           \
            {                                                                                               \
                break;                                                                                      \
            }                                                                                               \
        }                                                                                                   \
        CAM_OS_LIST_ADD_TAIL(&(pstLd)->stChnPortList, &pstPos->stChnPortList);                              \
    } while (0)

#endif
