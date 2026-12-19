#include "../inc/MsCommon.h"
#include "../inc/njpeg_def.h"
#include "../inc/osalJPD.h"
#include "../inc/MapiJPD.h"
#include "cam_os_wrapper.h"
#include "../inc/apiJPD.h"
#include "../../mercury6/inc/mhal_jpd_reg.h"
#include "../../mercury6/pub/mhal_jpd.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define E_NJPD_DEBUG_DRV_NONE 0x00
#define E_NJPD_DEBUG_DRV_MSG  0x02
#define E_NJPD_DEBUG_DRV_ERR  0x08

#define NJPD_DEBUG_DRV_MSG(format, args...)               \
    do                                                    \
    {                                                     \
        if (u8NJPD_DrvDbgLevel & E_NJPD_DEBUG_DRV_MSG)    \
            CamOsPrintf(format, ##args);                  \
    } while (0)

#define NJPD_DEBUG_DRV_ERR(format, args...)               \
    do                                                    \
    {                                                     \
        if (u8NJPD_DrvDbgLevel & E_NJPD_DEBUG_DRV_ERR)    \
            CamOsPrintf(format, ##args);                  \
    } while (0)

#define _phy_to_miu_offset(MiuSel, Offset, PhysAddr) \
    do                                               \
    {                                                \
        MiuSel = 0;                                  \
        Offset = PhysAddr;                           \
    } while (0)

#define MSIF_TAG        {'M', 'S', 'I', 'F'}
#define MSIF_CLASS      {'0', '0'}
#define MSIF_CUS        0x0000
#define MSIF_MOD        0x0000
#define MSIF_CHIP       0x000F
#define MSIF_CPU        '1'
#define MSIF_OS         '0'
#define JPD_DRV_NAME    {'J', 'P', 'D', '_'}
#define JPD_DRV_VERSION {'0', '1'}
#define JPD_DRV_BUILD   {'0', '3'}
#define JPD_DRV_CL      {'0', '0', '6', '1', '6', '2', '3', '3'}

static void _NJPD_ISRHandler(MS_U32 IsrNum);
void _NJPD_PrintMem(MS_U32 u32Addr, MS_U32 u32Size);
void MDrv_NJPD_Rst(MS_U8 DevId);
inline NJPD_VerificationMode MDrv_NJPD_GetVerificationMode(void);
void MDrv_NJPD_SetReadBuffer0(MS_U8 DevId, MS_PHY u32BufAddr, MS_U32 u32BufSize);
void MDrv_NJPD_SetReadBuffer1(MS_U8 DevId, MS_PHY u32BufAddr, MS_U32 u32BufSize);
void MDrv_NJPD_SetMRCStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset);
MS_U32 MDrv_NJPD_GetMWCStartAddr(MS_U8 DevId);
MS_U32 MDrv_NJPD_GetWritePtrAddr(MS_U8 DevId);
MS_BOOL MDrv_NJPD_SetReadBuffer_New(MS_U8 DevId, MS_PHY u32BufAddr, MS_U32 u32BufSize, MS_PHY u32BufStartAddr);
void MDrv_NJPD_SetOutputFrameBuffer(MS_U8 DevId, MS_PHY u32BufAddr, MS_U16 u16LineNum);
MS_BOOL MDrv_NJPD_InitBuf(MS_U8 DevId, NJPD_BufCfg in, MS_PHY u32MWCBufAddr, MS_BOOL bMJPEG);
void MDrv_NJPD_SetPicDimension(MS_U8 DevId, MS_U16 u16PicWidth, MS_U16 u16PicHeight);
MS_U16 MDrv_NJPD_GetEventFlag(MS_U8 DevId);
void MDrv_NJPD_SetEventFlag(MS_U8 DevId, MS_U16 u16Value);
void MDrv_NJPD_SetROI(MS_U8 DevId, MS_U16 start_x, MS_U16 start_y, MS_U16 width, MS_U16 height);
void MDrv_NJPD_PZ1SetFlag(MS_U16 u16Value);
void MDrv_NJPD_InitRegBase(int u32DevId, MS_U64 u16Value);
void printfMEM(MS_U32 u32Addr, MS_U32 u32Size);
void MDrv_NJPD_PowerOn(void);
void MDrv_NJPD_PowerOff(void);
void MDrv_NJPD_SetRSTIntv(MS_U8 DevId, MS_U16 u16Value);
MS_U16 MDrv_NJPD_GetCurVidx(void);
void MDrv_NJPD_WriteGrpinf(MS_U8 DevId, NJPD_Grpinf in);
void MDrv_NJPD_WriteSymidx(MS_U8 DevId, NJPD_Symidx in);
void MDrv_NJPD_WriteIQTbl(MS_U8 DevId, NJPD_IQTbl in);
void MDrv_NJPD_TableRead(MS_U8 DevId);
void MDrv_NJPD_Debug(MS_U8 DevId);
void MDrv_NJPD_SetDbgLevel(MS_U8 u8DbgLevel);
void MDrv_NJPD_GetInfo(NJPD_Info *pNJPD_Info);
NJPD_Status *MDrv_NJPD_GetStatus(MS_U8 DevId);
MS_BOOL MDrv_NJPD_GetLibVer(MS_U8 DevId, const MSIF_Version **ppVersion);
MS_BOOL MDrv_NJPD_EnableISR(NJPD_IsrFuncCb IsrCb);
MS_BOOL MDrv_NJPD_DisableISR(void);
MS_U32 MDrv_NJPD_GetCurMRCAddr(MS_U8 DevId);
MS_U16 MDrv_NJPD_GetCurRow(MS_U8 DevId);
MS_U16 MDrv_NJPD_GetCurCol(MS_U8 DevId);
void MDrv_NJPD_SetAutoProtect(MS_U8 DevId, MS_BOOL enable);
void MDrv_NJPD_SetWPENEndAddr(MS_U8 DevId, MS_PHY u32ByteOffset);
void MDrv_NJPD_SetWPENStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset);
void MDrv_NJPD_SetSpare(MS_U8 DevId, MS_U16 u16Value);
MS_U16 MDrv_NJPD_GetSpare(MS_U8 DevId);
void MDrv_NJPD_SetMRC_Valid(MS_U8 DevId, MS_U16 u16Value);
void MDrv_NJPD_DecodeEnable(MS_U8 DevId);
void MDrv_NJPD_TableLoadingStart(MS_U8 DevId);
void MDrv_NJPD_ReadLastBuffer(MS_U8 DevId);
void MDrv_NJPD_SetScalingDownFactor(MS_U8 DevId, NJPD_SCALING_DOWN_FACTOR eScalingFactor);
void MDrv_NJPD_GTable_Rst(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_HTable_Reload_Enable(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_GTable_Reload_Enable(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_QTable_Reload_Enable(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_W2_IMI_Enable(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_SetSoftwareVLD(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_SetDifferentQTable(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_SetDifferentHTable(MS_U8 DevId, MS_BOOL bEnable);
void MDrv_NJPD_Set_GlobalSetting00(MS_U8 DevId, MS_U16 u16Value);
MS_U16 MDrv_NJPD_Get_GlobalSetting00(MS_U8 DevId);
void MDrv_NJPD_SetHTableStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset);
void MDrv_NJPD_SetQTableStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset);
void MDrv_NJPD_SetGTableStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset);
void MDrv_NJPD_EnablePowerSaving(MS_U8 DevId);
void MDrv_NJPD_SetNJPDInstance(JPD_Number JPDNum);
inline MS_BOOL MDrv_NJPD_IsNeedToPatch(NJPD_PATCH_INDEX eIndex);
MS_BOOL MDrv_NJPD_Get_ISR(void);
void MDrv_NJPD_Set_ISR(MS_BOOL val);
MS_U8 MDrv_NJPD_JPDCount(void);
void MDrv_NJPD_SetWRingBuf_LineNum(MS_U8 DevId, MS_U16 LineNum);
void MDrv_NJPD_SetWRingBuf_ENABLE(MS_U8 DevId, MS_U16 IsEnable);
MS_U16 MDrv_NJPD_GetWRingBuf_ENABLE(MS_U8 DevId);

MS_BOOL gbEnableTurboFWMode;

static MS_BOOL gbCallbackFlag;

static MSIF_Version _drv_jpd_version = {
    .DDI = {
        MSIF_TAG,
        MSIF_CLASS,
        MSIF_CUS,
        MSIF_MOD,
        MSIF_CHIP,
        MSIF_CPU,
        JPD_DRV_NAME,
        JPD_DRV_VERSION,
        JPD_DRV_BUILD,
        JPD_DRV_CL,
        MSIF_OS
    },
};

static NJPD_Cap _stNJPD_Cap = {TRUE, TRUE, TRUE};

static NJPD_Status _stNJPD_Status = {0, 0, 0, 0, FALSE, FALSE};

static MS_U8 u8NJPD_DrvDbgLevel = E_NJPD_DEBUG_DRV_NONE;

static NJPD_IsrFuncCb _pNJPDIsrCb __attribute__((unused)) = NULL;

static MS_U32 u32TableVirAddr[E_NJPD_NJPD_TOTAL];
static MS_U32 u32TablePhyAddr[E_NJPD_NJPD_TOTAL];
static MS_BOOL bIs3HuffTbl[E_NJPD_NJPD_TOTAL];
static MS_U8 u8DcLumaCnt[E_NJPD_NJPD_TOTAL];
static MS_U8 u8DcChromaCnt[E_NJPD_NJPD_TOTAL];
static MS_U8 u8DcChroma2Cnt[E_NJPD_NJPD_TOTAL];
static MS_U8 u8AcLumaCnt[E_NJPD_NJPD_TOTAL];
static MS_U8 u8AcChromaCnt[E_NJPD_NJPD_TOTAL];
static MS_U8 u8AcChroma2Cnt[E_NJPD_NJPD_TOTAL];

static MS_PHY u32MRC0_Start[E_NJPD_NJPD_TOTAL];
static MS_PHY u32MRC0_End[E_NJPD_NJPD_TOTAL];
static MS_PHY u32MRC1_Start[E_NJPD_NJPD_TOTAL];
static MS_PHY u32MRC1_End[E_NJPD_NJPD_TOTAL];
static MS_PHY u32READ_Start[E_NJPD_NJPD_TOTAL];

static const MS_U8 _u8Jpeg_zigzag_order[64] = {
    0, 2, 3, 9, 10, 20, 21, 35, 1, 4, 8, 11, 19, 22, 34, 36,
    5, 7, 12, 18, 23, 33, 37, 48, 6, 13, 17, 24, 32, 38, 47, 49,
    14, 16, 25, 31, 39, 46, 50, 57, 15, 26, 30, 40, 45, 51, 56, 58,
    27, 29, 41, 44, 52, 55, 59, 62, 28, 42, 43, 53, 54, 60, 61, 63
};

static const MS_U16 g16IQ_TBL_NJPD[128] = {
    0x0010, 0x000C, 0x000E, 0x000E, 0x0012, 0x0018, 0x0031, 0x0048,
    0x000B, 0x000C, 0x000D, 0x0011, 0x0016, 0x0023, 0x0040, 0x005C,
    0x000A, 0x000E, 0x0010, 0x0016, 0x0025, 0x0037, 0x004E, 0x005F,
    0x0010, 0x0013, 0x0018, 0x001D, 0x0038, 0x0040, 0x0057, 0x0062,
    0x0018, 0x001A, 0x0028, 0x0033, 0x0044, 0x0051, 0x0067, 0x0070,
    0x0028, 0x003A, 0x0039, 0x0057, 0x006D, 0x0068, 0x0079, 0x0064,
    0x0033, 0x003C, 0x0045, 0x0050, 0x0067, 0x0071, 0x0078, 0x0067,
    0x003D, 0x0037, 0x0038, 0x003E, 0x004D, 0x005C, 0x0065, 0x0063,
    0x0011, 0x0012, 0x0018, 0x002F, 0x0063, 0x0063, 0x0063, 0x0063,
    0x0012, 0x0015, 0x001A, 0x0042, 0x0063, 0x0063, 0x0063, 0x0063,
    0x0018, 0x001A, 0x0038, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063,
    0x002F, 0x0042, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063,
    0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063,
    0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063,
    0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063,
    0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063, 0x0063
};

static void _NJPD_ISRHandler(MS_U32 IsrNum)
{
    gbCallbackFlag = TRUE;
}

void _NJPD_PrintMem(MS_U32 u32Addr, MS_U32 u32Size)
{
    MS_U32 u32i;

    CamOsPrintf("===========================================================\n");
    CamOsPrintf("print memory addr=0x%tx, size=0x%tx\n", u32Addr, u32Size);
    CamOsPrintf("===========================================================\n");

    for (u32i = 0; u32i < u32Size / 8 + ((u32Size % 8) ? 1 : 0); u32i++)
    {
        CamOsPrintf("%02x %02x %02x %02x %02x %02x %02x %02x \n",
                    *((MS_U8 *)(u32Addr)), *((MS_U8 *)(u32Addr + 1)), *((MS_U8 *)(u32Addr + 2)), *((MS_U8 *)(u32Addr + 3)),
                    *((MS_U8 *)(u32Addr + 4)), *((MS_U8 *)(u32Addr + 5)), *((MS_U8 *)(u32Addr + 6)), *((MS_U8 *)(u32Addr + 7)));
        u32Addr += 8;
    }
    CamOsPrintf("===========================================================\n");
}

void MDrv_NJPD_Rst(MS_U8 DevId)
{
    HAL_NJPD_Rst(DevId);
}

inline NJPD_VerificationMode MDrv_NJPD_GetVerificationMode(void)
{
    return E_NJPD00_NONE;
}

void MDrv_NJPD_SetReadBuffer0(MS_U8 DevId, MS_PHY u32BufAddr, MS_U32 u32BufSize)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32BufAddr, u32BufAddr);
    HAL_NJPD_SetMIU(DevId, u8MiuSel);

    u32MRC0_Start[DevId] = u32BufAddr;
    HAL_NJPD_SetMRCBuf0_StartLow(DevId, (u32BufAddr & 0xffff));
    HAL_NJPD_SetMRCBuf0_StartHigh(DevId, (u32BufAddr >> 16));
    u32MRC0_End[DevId] = u32BufAddr + u32BufSize - 1;
    HAL_NJPD_SetMRCBuf0_EndLow(DevId, ((u32BufAddr + u32BufSize - 1) & 0xffff));
    HAL_NJPD_SetMRCBuf0_EndHigh(DevId, ((u32BufAddr + u32BufSize - 1) >> 16));
}

void MDrv_NJPD_SetReadBuffer1(MS_U8 DevId, MS_PHY u32BufAddr, MS_U32 u32BufSize)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32BufAddr, u32BufAddr);
    HAL_NJPD_SetMIU(DevId, u8MiuSel);

    u32MRC1_Start[DevId] = u32BufAddr;
    HAL_NJPD_SetMRCBuf1_StartLow(DevId, (u32BufAddr & 0xffff));
    HAL_NJPD_SetMRCBuf1_StartHigh(DevId, (u32BufAddr >> 16));
    u32MRC1_End[DevId] = u32BufAddr + u32BufSize - 1;
    HAL_NJPD_SetMRCBuf1_EndLow(DevId, ((u32BufAddr + u32BufSize - 1) & 0xffff));
    HAL_NJPD_SetMRCBuf1_EndHigh(DevId, ((u32BufAddr + u32BufSize - 1) >> 16));
}

void MDrv_NJPD_SetMRCStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32ByteOffset, u32ByteOffset);

    u32READ_Start[DevId] = u32ByteOffset;
    HAL_NJPD_SetMRCStart_Low(DevId, (u32ByteOffset & 0xffff));
    HAL_NJPD_SetMRCStart_High(DevId, (u32ByteOffset >> 16));
}

MS_U32 MDrv_NJPD_GetMWCStartAddr(MS_U8 DevId)
{
    MS_U32 u32Addr;

    u32Addr = ((MS_U32)HAL_NJPD_GetMWCBuf_StartHigh(DevId) << 16) | HAL_NJPD_GetMWCBuf_StartLow(DevId);
    return u32Addr;
}

MS_U32 MDrv_NJPD_GetWritePtrAddr(MS_U8 DevId)
{
    MS_U32 u32Addr;

    u32Addr = ((MS_U32)HAL_NJPD_GetMWCBuf_WritePtrHigh(DevId) << 16) | HAL_NJPD_GetMWCBuf_WritePtrLow(DevId);
    return u32Addr;
}

MS_BOOL MDrv_NJPD_SetReadBuffer_New(MS_U8 DevId, MS_PHY u32BufAddr, MS_U32 u32BufSize, MS_PHY u32BufStartAddr)
{
    MS_BOOL bDifferentHL = FALSE;
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32BufAddr, u32BufAddr);
    _phy_to_miu_offset(u8MiuSel, u32BufStartAddr, u32BufStartAddr);
    HAL_NJPD_SetMIU(DevId, u8MiuSel);

    u32READ_Start[DevId] = u32BufStartAddr;
    u32MRC0_Start[DevId] = u32BufAddr;
    u32MRC0_End[DevId] = (u32BufAddr + u32BufSize / 2) - 1;
    u32MRC1_Start[DevId] = u32BufAddr + u32BufSize / 2;
    u32MRC1_End[DevId] = (u32BufAddr + u32BufSize) - 1;

    if (u32READ_Start[DevId] > u32MRC0_End[DevId])
    {
        u32MRC0_End[DevId] = u32READ_Start[DevId] | 0xf;
        u32MRC1_Start[DevId] = u32MRC0_End[DevId] + 1;
        bDifferentHL = TRUE;
    }

    MDrv_NJPD_SetMRCStartAddr(DevId, u32BufStartAddr);

    if (MDrv_NJPD_IsNeedToPatch(E_NJPD_EAGLE_SW_PATCH))
    {
        MS_U8 u8i;

        for (u8i = 0; u8i < 16; u8i++)
        {
            if (((((u32MRC0_End[DevId] >> 4) + 1) - (u32READ_Start[DevId] >> 4)) % 16 == 1)
                || ((((u32MRC0_End[DevId] >> 4) + 1) - (u32MRC0_Start[DevId] >> 4)) % 16 == 1)
                || ((((u32MRC1_End[DevId] >> 4) + 1) - (u32MRC1_Start[DevId] >> 4)) % 16 == 1))
            {
                u32MRC0_End[DevId] += 16;
                u32MRC1_Start[DevId] += 16;
                bDifferentHL = TRUE;
            }
            else
            {
                break;
            }
        }
    }

    HAL_NJPD_SetMRCBuf0_StartLow(DevId, (u32MRC0_Start[DevId] & 0xffff));
    HAL_NJPD_SetMRCBuf0_StartHigh(DevId, (u32MRC0_Start[DevId] >> 16));
    HAL_NJPD_SetMRCBuf0_EndLow(DevId, (u32MRC0_End[DevId] & 0xffff));
    HAL_NJPD_SetMRCBuf0_EndHigh(DevId, (u32MRC0_End[DevId] >> 16));
    HAL_NJPD_SetMRCBuf1_StartLow(DevId, (u32MRC1_Start[DevId] & 0xffff));
    HAL_NJPD_SetMRCBuf1_StartHigh(DevId, (u32MRC1_Start[DevId] >> 16));
    HAL_NJPD_SetMRCBuf1_EndLow(DevId, (u32MRC1_End[DevId] & 0xffff));
    HAL_NJPD_SetMRCBuf1_EndHigh(DevId, (u32MRC1_End[DevId] >> 16));

    NJPD_DEBUG_DRV_MSG("MRC0 start:%tx, MRC0 end:%tx, Offset:%tx\n", (MS_U32)u32MRC0_Start[DevId],
                       (MS_U32)u32MRC0_End[DevId], (MS_U32)u32READ_Start[DevId]);
    NJPD_DEBUG_DRV_MSG("[offset: MRC0: MRC1]=[%td, %td, %td]\n",
                       (MS_U32)((((u32READ_Start[DevId] >> 4) + 1) - (u32MRC0_Start[DevId] >> 4)) % 16),
                       (MS_U32)((((u32MRC0_End[DevId] >> 4) + 1) - (u32MRC0_Start[DevId] >> 4)) % 16),
                       (MS_U32)((((u32MRC1_End[DevId] >> 4) + 1) - (u32MRC1_Start[DevId] >> 4)) % 16));
    return bDifferentHL;
}

void MDrv_NJPD_SetOutputFrameBuffer(MS_U8 DevId, MS_PHY u32BufAddr, MS_U16 u16LineNum)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32BufAddr, u32BufAddr);

    HAL_NJPD_SetMWCBuf_StartLow(DevId, (u32BufAddr & 0xffff));
    HAL_NJPD_SetMWCBuf_StartHigh(DevId, (u32BufAddr >> 16));
    if (u16LineNum)
    {
        MDrv_NJPD_SetWRingBuf_LineNum(DevId, u16LineNum);
    }
}

MS_BOOL MDrv_NJPD_InitBuf(MS_U8 DevId, NJPD_BufCfg in, MS_PHY u32MWCBufAddr, MS_BOOL bMJPEG)
{
    MS_BOOL bDifferentHL = FALSE;

    if (in.bThumbnailAccessMode)
    {
        bDifferentHL = MDrv_NJPD_SetReadBuffer_New(DevId, in.u32ThumbnailBufAddr, in.u32ThumbnailBufSize,
                                                   in.u32ThumbnailBufAddr + in.u32ThumbnailBufOffset);
    }
    else
    {
        if (in.bProgressive)
        {
            bDifferentHL = MDrv_NJPD_SetReadBuffer_New(DevId, in.u32MRCBufAddr, in.u32MRCBufSize, in.u32MRCBufAddr);
        }
        else
        {
            bDifferentHL = MDrv_NJPD_SetReadBuffer_New(DevId, in.u32MRCBufAddr, in.u32MRCBufSize,
                                                       in.u32MRCBufAddr + in.u32MRCBufOffset);
        }
    }

    MDrv_NJPD_SetOutputFrameBuffer(DevId, in.u32MWCBufAddr, in.u16MWCBufLineNum);

    u32TableVirAddr[DevId] = in.u32VirMWCBufAddr;
    if (in.bIMIMode == TRUE)
    {
        u32TablePhyAddr[DevId] = u32MWCBufAddr;
    }
    else
    {
        u32TablePhyAddr[DevId] = in.u32MWCBufAddr;
    }
    NJPD_DEBUG_DRV_MSG("u32TablePhyAddr[DevId]=0x%tx, VA=0x%x\n", u32TablePhyAddr[DevId], u32TableVirAddr[DevId]);

    return bDifferentHL;
}

void MDrv_NJPD_SetPicDimension(MS_U8 DevId, MS_U16 u16PicWidth, MS_U16 u16PicHeight)
{
    HAL_NJPD_SetPic_H(DevId, (u16PicWidth >> 3));
    HAL_NJPD_SetPic_V(DevId, (u16PicHeight >> 3));
}

MS_U16 MDrv_NJPD_GetEventFlag(MS_U8 DevId)
{
    return HAL_NJPD_GetEventFlag(DevId);
}

void MDrv_NJPD_SetEventFlag(MS_U8 DevId, MS_U16 u16Value)
{
    HAL_NJPD_ClearEventFlag(DevId, u16Value);
}

void MDrv_NJPD_SetROI(MS_U8 DevId, MS_U16 start_x, MS_U16 start_y, MS_U16 width, MS_U16 height)
{
    HAL_NJPD_SetROI_H(DevId, start_x);
    HAL_NJPD_SetROI_V(DevId, start_y);
    HAL_NJPD_SetROIWidth(DevId, width);
    HAL_NJPD_SetROIHeight(DevId, height);
}

void MDrv_NJPD_PZ1SetFlag(MS_U16 u16Value)
{
    HAL_NJPD_PZ1SetFlag(u16Value);
}

void MDrv_NJPD_InitRegBase(int u32DevId, MS_U64 u16Value)
{
    HAL_NJPD_InitRegBase(u32DevId, u16Value);
}

void printfMEM(MS_U32 u32Addr, MS_U32 u32Size)
{
}

void MDrv_NJPD_PowerOn(void)
{
    _stNJPD_Status.bIsBusy = TRUE;
}

void MDrv_NJPD_PowerOff(void)
{
    HAL_NJPD_PowerOff();
    _stNJPD_Status.bIsBusy = FALSE;
}

void MDrv_NJPD_SetRSTIntv(MS_U8 DevId, MS_U16 u16Value)
{
    HAL_NJPD_SetRSTIntv(DevId, u16Value);
}

MS_U16 MDrv_NJPD_GetCurVidx(void)
{
    NJPD_DEBUG_DRV_ERR("Error!!! Do not support %s() in NJPD!!!!!!!!!!!!!!!!\n", __FUNCTION__);
    return 0;
}

void MDrv_NJPD_WriteGrpinf(MS_U8 DevId, NJPD_Grpinf in)
{
    MS_U16 i;

    if (in.DHT)
    {
        u8DcLumaCnt[DevId] = in.u8DcLumaCnt;
        u8DcChromaCnt[DevId] = in.u8DcChromaCnt;
        u8DcChroma2Cnt[DevId] = in.u8DcChroma2Cnt;
        u8AcLumaCnt[DevId] = in.u8AcLumaCnt;
        u8AcChromaCnt[DevId] = in.u8AcChromaCnt;
        u8AcChroma2Cnt[DevId] = in.u8AcChroma2Cnt;

        for (i = 1; i < 17; i++)
        {
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0)) = in.u8DcLumaSymbol[i];
            if (in.u8DcLumaValid[i])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 1)) = in.u16DcLumaCode[i] & 0xff;
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 2)) = (in.u16DcLumaCode[i] >> 8) & 0xff;
            }
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 3)) = in.u8DcLumaValid[i];
        }

        for (i = 1; i < 17; i++)
        {
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x40)) = in.u8AcLumaSymbol[i] + in.u8DcLumaCnt;
            if (in.u8AcLumaValid[i])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x41)) = in.u16AcLumaCode[i] & 0xff;
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x42)) = (in.u16AcLumaCode[i] >> 8) & 0xff;
            }
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x43)) = in.u8AcLumaValid[i];
        }

        for (i = 1; i < 17; i++)
        {
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x80)) = in.u8DcChromaSymbol[i];
            if (in.u8DcChromaValid[i])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x81)) = in.u16DcChromaCode[i] & 0xff;
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x82)) = (in.u16DcChromaCode[i] >> 8) & 0xff;
            }
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x83)) = in.u8DcChromaValid[i];
        }

        for (i = 1; i < 17; i++)
        {
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0xc0)) = in.u8AcChromaSymbol[i] + in.u8DcChromaCnt;
            if (in.u8AcChromaValid[i])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0xc1)) = in.u16AcChromaCode[i] & 0xff;
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0xc2)) = (in.u16AcChromaCode[i] >> 8) & 0xff;
            }
            *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0xc3)) = in.u8AcChromaValid[i];
        }

        if (bIs3HuffTbl[DevId])
        {
            for (i = 1; i < 17; i++)
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x100)) = in.u8DcChroma2Symbol[i];
                if (in.u8DcChroma2Valid[i])
                {
                    *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x101)) = in.u16DcChroma2Code[i] & 0xff;
                    *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x102)) = (in.u16DcChroma2Code[i] >> 8) & 0xff;
                }
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x103)) = in.u8DcChroma2Valid[i];
            }

            for (i = 1; i < 17; i++)
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x140)) = in.u8AcChroma2Symbol[i] + in.u8DcChroma2Cnt;
                if (in.u8AcChroma2Valid[i])
                {
                    *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x141)) = in.u16AcChroma2Code[i] & 0xff;
                    *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x142)) = (in.u16AcChroma2Code[i] >> 8) & 0xff;
                }
                *((MS_U8 *)(u32TableVirAddr[DevId] + (i - 1) * 4 + 0x143)) = in.u8AcChroma2Valid[i];
            }
        }
    }

    CamOsMemFlush((void *)u32TableVirAddr[DevId], 0x180);
    MDrv_NJPD_GTable_Reload_Enable(DevId, TRUE);
    MDrv_NJPD_SetGTableStartAddr(DevId, u32TablePhyAddr[DevId]);
}

void MDrv_NJPD_WriteSymidx(MS_U8 DevId, NJPD_Symidx in)
{
    MS_U16 i = 0;
    MS_U16 u16LumaCnt = 0;
    MS_U16 u16ChromaCnt = 0;
    MS_U16 u16Chroma2Cnt = 0;
    MS_U16 u16MaxCnt = 0;

    if (in.DHT)
    {
        for (i = 0; i < 12; i++)
        {
            if (i < u8DcLumaCnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16LumaCnt * 4 + 0)) = in.u8DcLumaHuffVal[i];
                u16LumaCnt++;
                if (i == 0 || i == 5 || i == 11)
                {
                    NJPD_DEBUG_DRV_MSG("DcLuma i=%d, Symidx =%d \n", i, in.u8DcLumaHuffVal[i]);
                }
            }
            if (i < u8DcChromaCnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16ChromaCnt * 4 + 1)) = in.u8DcChromaHuffVal[i];
                u16ChromaCnt++;
                if (i == 0 || i == 5 || i == 11)
                {
                    NJPD_DEBUG_DRV_MSG("DcChroma i=%d, Symidx =%d \n", i, in.u8DcChromaHuffVal[i]);
                }
            }
            if (bIs3HuffTbl[DevId] && i < u8DcChroma2Cnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16Chroma2Cnt * 4 + 2)) = in.u8DcChroma2HuffVal[i];
                u16Chroma2Cnt++;
                if (i == 0 || i == 5 || i == 11)
                {
                    NJPD_DEBUG_DRV_MSG("DcChroma2 i=%d, Symidx =%d \n", i, in.u8DcChroma2HuffVal[i]);
                }
            }
            else if (i < u8DcChromaCnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16Chroma2Cnt * 4 + 2)) = in.u8DcChromaHuffVal[i];
                u16Chroma2Cnt++;
                if (i == 0 || i == 5 || i == 11)
                {
                    NJPD_DEBUG_DRV_MSG("ac luma else i=%d, Symidx =%d \n", i, in.u8DcChromaHuffVal[i]);
                }
            }
        }

        for (i = 0; i < 162; i++)
        {
            if (i < u8AcLumaCnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16LumaCnt * 4 + 0)) = in.u8AcLumaHuffVal[i];
                u16LumaCnt++;
                if (i == 0 || i == 50 || i == 100)
                {
                    NJPD_DEBUG_DRV_MSG("AcLuma else i=%d, Symidx =%d \n", i, in.u8AcLumaHuffVal[i]);
                }
            }
            if (i < u8AcChromaCnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16ChromaCnt * 4 + 1)) = in.u8AcChromaHuffVal[i];
                u16ChromaCnt++;
                if (i == 0 || i == 50 || i == 100)
                {
                    NJPD_DEBUG_DRV_MSG("AcChroma else i=%d, Symidx =%d \n", i, in.u8AcLumaHuffVal[i]);
                }
            }
            if (bIs3HuffTbl[DevId] && i < u8AcChroma2Cnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16Chroma2Cnt * 4 + 2)) = in.u8AcChroma2HuffVal[i];
                u16Chroma2Cnt++;
                if (i == 0 || i == 50 || i == 100)
                {
                    NJPD_DEBUG_DRV_MSG("AcChroma2 i=%d, Symidx =%d \n", i, in.u8AcLumaHuffVal[i]);
                }
            }
            else if (i < u8AcChromaCnt[DevId])
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x400 + u16Chroma2Cnt * 4 + 2)) = in.u8AcChromaHuffVal[i];
                u16Chroma2Cnt++;
                if (i == 0 || i == 50 || i == 100)
                {
                    NJPD_DEBUG_DRV_MSG("AcLuma else i=%d, Symidx =%d \n", i, in.u8AcLumaHuffVal[i]);
                }
            }
        }
    }

    u16MaxCnt = (u16LumaCnt > u16ChromaCnt) ? u16LumaCnt : u16ChromaCnt;
    u16MaxCnt = (u16MaxCnt > u16Chroma2Cnt) ? u16MaxCnt : u16Chroma2Cnt;
    if ((u16MaxCnt % 4) < 2)
    {
        u16MaxCnt = (u16MaxCnt / 4) * 4 + 2;
    }

    CamOsMemFlush((void *)(u32TableVirAddr[DevId] + 0x400), u16MaxCnt * 4);
    MDrv_NJPD_HTable_Reload_Enable(DevId, TRUE);
    MDrv_NJPD_SetHTableStartAddr(DevId, u32TablePhyAddr[DevId] + 0x400);

    if (MDrv_NJPD_IsNeedToPatch(E_NJPD_EAGLE_SW_PATCH))
    {
        u16MaxCnt = 0xff;
    }
    HAL_NJPD_SetHTableSize(DevId, u16MaxCnt);
}

void MDrv_NJPD_WriteIQTbl(MS_U8 DevId, NJPD_IQTbl in)
{
    MS_U8 i;

    if (in.DQT)
    {
        for (i = 0; i < 64; i++)
        {
            if (in.u8CompNum == 1)
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 0)) =
                    in.QuantTables[in.u8CompQuant[0]].s16Value[_u8Jpeg_zigzag_order[i]];
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 1)) =
                    in.QuantTables[in.u8CompQuant[0]].s16Value[_u8Jpeg_zigzag_order[i]];
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 2)) =
                    in.QuantTables[in.u8CompQuant[0]].s16Value[_u8Jpeg_zigzag_order[i]];
            }
            else if (in.u8CompNum == 2)
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 0)) =
                    in.QuantTables[in.u8CompQuant[0]].s16Value[_u8Jpeg_zigzag_order[i]];
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 1)) =
                    in.QuantTables[in.u8CompQuant[1]].s16Value[_u8Jpeg_zigzag_order[i]];
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 2)) =
                    in.QuantTables[in.u8CompQuant[1]].s16Value[_u8Jpeg_zigzag_order[i]];
            }
            else if (in.u8CompNum == 3)
            {
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 0)) =
                    in.QuantTables[in.u8CompQuant[0]].s16Value[_u8Jpeg_zigzag_order[i]];
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 1)) =
                    in.QuantTables[in.u8CompQuant[1]].s16Value[_u8Jpeg_zigzag_order[i]];
                *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 2)) =
                    in.QuantTables[in.u8CompQuant[2]].s16Value[_u8Jpeg_zigzag_order[i]];
            }
        }
    }
    else
    {
        for (i = 0; i < 64; i++)
        {
            *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 0)) = g16IQ_TBL_NJPD[i];
        }
        for (i = 0; i < 64; i++)
        {
            MS_U8 u8Value = g16IQ_TBL_NJPD[64 + i];

            *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 1)) = u8Value;
            *((MS_U8 *)(u32TableVirAddr[DevId] + 0x800 + i * 4 + 2)) = u8Value;
        }
    }

    if (in.u8CompNum == 3)
    {
        MDrv_NJPD_SetDifferentQTable(DevId, TRUE);
    }

    CamOsMemFlush((void *)(u32TableVirAddr[DevId] + 0x800), 0x100);
    MDrv_NJPD_QTable_Reload_Enable(DevId, TRUE);
    MDrv_NJPD_SetQTableStartAddr(DevId, u32TablePhyAddr[DevId] + 0x800);
}

void MDrv_NJPD_TableRead(MS_U8 DevId)
{
    MS_U16 u16Value;
    MS_U8 u8Table;
    MS_U16 u16Addr;
    MS_U8 u8TableCnt;
    MS_U16 u16RIUValue;

    u16RIUValue = HAL_NJPD_GetRIUInterface(DevId);

    u16Value = HAL_NJPD_Get_GlobalSetting02(DevId);
    HAL_NJPD_Set_GlobalSetting02(DevId, u16Value & ~0x0002);

    NJPD_DEBUG_DRV_MSG("\n%s(), read h table start================\n", __FUNCTION__);
    u8Table = 0x10;
    u8TableCnt = HAL_NJPD_GetHTableSize(DevId) & 0xff;
    for (u16Addr = 0; u16Addr < u8TableCnt; u16Addr++)
    {
        HAL_NJPD_SetRIUInterface(DevId, (u16Addr << 8) | u8Table);
        HAL_NJPD_SetWriteOneClearReg_2(DevId, 0x40);
        while ((HAL_NJPD_GetRIUInterface(DevId) & 0x10) == 0)
            ;
        NJPD_DEBUG_DRV_MSG("%02x %02x %02x %02x ", HAL_NJPD_TBCReadData_L(DevId) & 0xff,
                           HAL_NJPD_TBCReadData_L(DevId) >> 8, HAL_NJPD_TBCReadData_H(DevId) & 0xff,
                           HAL_NJPD_TBCReadData_H(DevId) >> 8);
        if (u16Addr % 2 == 1)
        {
            NJPD_DEBUG_DRV_MSG("\n");
        }
    }
    NJPD_DEBUG_DRV_MSG("%s(), read h table end  ================\n", __FUNCTION__);

    NJPD_DEBUG_DRV_MSG("\n%s(), read g table start================\n", __FUNCTION__);
    u8Table = 0x12;
    if (bIs3HuffTbl[DevId])
    {
        u8TableCnt = 0x60;
    }
    else
    {
        u8TableCnt = 0x40;
    }
    for (u16Addr = 0; u16Addr < u8TableCnt; u16Addr++)
    {
        HAL_NJPD_SetRIUInterface(DevId, (u16Addr << 8) | u8Table);
        HAL_NJPD_SetWriteOneClearReg_2(DevId, 0x40);
        while ((HAL_NJPD_GetRIUInterface(DevId) & 0x10) == 0)
            ;
        NJPD_DEBUG_DRV_MSG("%02x %02x %02x %02x ", HAL_NJPD_TBCReadData_L(DevId) & 0xff,
                           HAL_NJPD_TBCReadData_L(DevId) >> 8, HAL_NJPD_TBCReadData_H(DevId) & 0xff,
                           HAL_NJPD_TBCReadData_H(DevId) >> 8);
        if (u16Addr % 2 == 1)
        {
            NJPD_DEBUG_DRV_MSG("\n");
        }
    }
    NJPD_DEBUG_DRV_MSG("%s(), read g table end  ================\n", __FUNCTION__);

    NJPD_DEBUG_DRV_MSG("\n%s(), read q table start================\n", __FUNCTION__);
    u8Table = 0x14;
    u8TableCnt = 0x40;
    for (u16Addr = 0; u16Addr < u8TableCnt; u16Addr++)
    {
        HAL_NJPD_SetRIUInterface(DevId, (u16Addr << 8) | u8Table);
        HAL_NJPD_SetWriteOneClearReg_2(DevId, 0x40);
        while ((HAL_NJPD_GetRIUInterface(DevId) & 0x10) == 0)
            ;
        NJPD_DEBUG_DRV_MSG("%02x %02x %02x %02x ", HAL_NJPD_TBCReadData_L(DevId) & 0xff,
                           HAL_NJPD_TBCReadData_L(DevId) >> 8, HAL_NJPD_TBCReadData_H(DevId) & 0xff,
                           HAL_NJPD_TBCReadData_H(DevId) >> 8);
        if (u16Addr % 2 == 1)
        {
            NJPD_DEBUG_DRV_MSG("\n");
        }
    }
    NJPD_DEBUG_DRV_MSG("%s(), read q table end  ================\n", __FUNCTION__);

    u16Value = HAL_NJPD_Get_GlobalSetting02(DevId);
    HAL_NJPD_Set_GlobalSetting02(DevId, u16Value | 0x0002);

    HAL_NJPD_SetRIUInterface(DevId, u16RIUValue);
}

void MDrv_NJPD_Debug(MS_U8 DevId)
{
    HAL_NJPD_Debug(DevId);

    NJPD_DEBUG_DRV_MSG("[offset: MRC0: MRC1]=[%td, %td, %td]\n",
                       (MS_U32)((((u32READ_Start[DevId] >> 4) + 1) - (u32MRC0_Start[DevId] >> 4)) % 16),
                       (MS_U32)((((u32MRC0_End[DevId] >> 4) + 1) - (u32MRC0_Start[DevId] >> 4)) % 16),
                       (MS_U32)((((u32MRC1_End[DevId] >> 4) + 1) - (u32MRC1_Start[DevId] >> 4)) % 16));
}

void MDrv_NJPD_SetDbgLevel(MS_U8 u8DbgLevel)
{
    u8NJPD_DrvDbgLevel = u8DbgLevel;
    HAL_NJPD_SetDbgLevel(u8DbgLevel);
}

void MDrv_NJPD_GetInfo(NJPD_Info *pNJPD_Info)
{
    NJPD_HAL_Version HalVer;

    HAL_NJPD_GetLibVer(&HalVer);
    pNJPD_Info->pu8HalVer = HalVer.pu8HalVer;
    pNJPD_Info->pu8FwVer = HalVer.pu8FwVer;
    pNJPD_Info->stCap = _stNJPD_Cap;
}

NJPD_Status *MDrv_NJPD_GetStatus(MS_U8 DevId)
{
    _stNJPD_Status.u32CurMRCAddr = HAL_NJPD_GetCurMRCAddr(DevId);
    _stNJPD_Status.u16CurVidx = 0;
    _stNJPD_Status.u16CurRow = HAL_NJPD_GetCurRow(DevId);
    _stNJPD_Status.u16CurCol = HAL_NJPD_GetCurCol(DevId);
    return &_stNJPD_Status;
}

MS_BOOL MDrv_NJPD_GetLibVer(MS_U8 DevId, const MSIF_Version **ppVersion)
{
    if (!ppVersion)
    {
        return FALSE;
    }

    *ppVersion = &_drv_jpd_version;
    return TRUE;
}

MS_BOOL MDrv_NJPD_EnableISR(NJPD_IsrFuncCb IsrCb)
{
    if (TRUE == _stNJPD_Status.bIsrEnable)
    {
        NJPD_DEBUG_DRV_MSG("NJPD ISR has been enabled!!\n");
        return FALSE;
    }

    if (TRUE == OSAL_NJPD_ISR_Attach((OSAL_NJPD_IsrFuncCb)_NJPD_ISRHandler))
    {
        NJPD_DEBUG_DRV_MSG("Attach NJPD ISR Success!!\n");
        if (TRUE == OSAL_NJPD_ISR_Enable())
        {
            NJPD_DEBUG_DRV_MSG("MDrv_NJPD_EnableISR : Success!!\n");
            _stNJPD_Status.bIsrEnable = TRUE;
            return TRUE;
        }
    }
    NJPD_DEBUG_DRV_MSG("MDrv_NJPD_EnableISR Failed!!\n");
    return FALSE;
}

MS_BOOL MDrv_NJPD_DisableISR(void)
{
    if (FALSE == _stNJPD_Status.bIsrEnable)
    {
        NJPD_DEBUG_DRV_MSG("NJPD ISR has been disabled!!\n");
        return FALSE;
    }

    if (TRUE == OSAL_NJPD_ISR_Disable())
    {
        NJPD_DEBUG_DRV_MSG("Disable NJPD ISR Success!!\n");
        if (TRUE == OSAL_NJPD_ISR_Detach())
        {
            NJPD_DEBUG_DRV_MSG("MDrv_NJPD_DisableISR : Success!!\n");
            _stNJPD_Status.bIsrEnable = FALSE;
            return TRUE;
        }
    }
    return FALSE;
}

MS_U32 MDrv_NJPD_GetCurMRCAddr(MS_U8 DevId)
{
    return HAL_NJPD_GetCurMRCAddr(DevId);
}

MS_U16 MDrv_NJPD_GetCurRow(MS_U8 DevId)
{
    return HAL_NJPD_GetCurRow(DevId);
}

MS_U16 MDrv_NJPD_GetCurCol(MS_U8 DevId)
{
    return HAL_NJPD_GetCurCol(DevId);
}

void MDrv_NJPD_SetAutoProtect(MS_U8 DevId, MS_BOOL enable)
{
    HAL_NJPD_SetAutoProtect(DevId, enable);
}

void MDrv_NJPD_SetWPENEndAddr(MS_U8 DevId, MS_PHY u32ByteOffset)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32ByteOffset, u32ByteOffset);

    NJPD_DEBUG_DRV_MSG("MDrv_NJPD_SetWPENEndAddr=0x%tx\n", (MS_U32)u32ByteOffset);
    HAL_NJPD_SetWPENUBound_0_L(DevId, ((u32ByteOffset >> 3) & 0xffff));
    HAL_NJPD_SetWPENUBound_0_H(DevId, ((u32ByteOffset >> 3) >> 16));
}

void MDrv_NJPD_SetWPENStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32ByteOffset, u32ByteOffset);

    NJPD_DEBUG_DRV_MSG("MDrv_NJPD_SetWPENStartAddr=0x%tx\n", (MS_U32)u32ByteOffset);
    HAL_NJPD_SetWPENLBound_0_L(DevId, ((u32ByteOffset >> 3) & 0xffff));
    HAL_NJPD_SetWPENLBound_0_H(DevId, ((u32ByteOffset >> 3) >> 16));
}

void MDrv_NJPD_SetSpare(MS_U8 DevId, MS_U16 u16Value)
{
    HAL_NJPD_SetSpare00(DevId, u16Value);
}

MS_U16 MDrv_NJPD_GetSpare(MS_U8 DevId)
{
    return HAL_NJPD_GetSpare00(DevId);
}

void MDrv_NJPD_SetMRC_Valid(MS_U8 DevId, MS_U16 u16Value)
{
    HAL_NJPD_SetWriteOneClearReg(DevId, u16Value);
}

void MDrv_NJPD_DecodeEnable(MS_U8 DevId)
{
    HAL_NJPD_SetWriteOneClearReg(DevId, 0x0001);
}

void MDrv_NJPD_TableLoadingStart(MS_U8 DevId)
{
    NJPD_DEBUG_DRV_MSG("%s().....\n", __FUNCTION__);
    HAL_NJPD_SetWriteOneClearReg(DevId, 0x0002);
}

void MDrv_NJPD_ReadLastBuffer(MS_U8 DevId)
{
    NJPD_DEBUG_DRV_MSG("%s().....\n", __FUNCTION__);
    HAL_NJPD_SetWriteOneClearReg(DevId, 0x0020);
}

void MDrv_NJPD_SetScalingDownFactor(MS_U8 DevId, NJPD_SCALING_DOWN_FACTOR eScalingFactor)
{
    MS_U16 u16Value;

    NJPD_DEBUG_DRV_MSG("[notice]MDrv_NJPD_SetScalingDownFactor\n");
    u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x0003) | eScalingFactor);
    HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
}

void MDrv_NJPD_GTable_Rst(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    if (bEnable)
    {
        u16Value = (HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x0400);
        HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
        u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x0400) | (bEnable << 10));
        HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
    }
}

void MDrv_NJPD_HTable_Reload_Enable(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x0800) | (bEnable << 11));
    HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
}

void MDrv_NJPD_GTable_Reload_Enable(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x1000) | (bEnable << 12));
    HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
}

void MDrv_NJPD_QTable_Reload_Enable(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x2000) | (bEnable << 13));
    HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
}

void MDrv_NJPD_W2_IMI_Enable(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x8000) | (bEnable << 15));
    HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);
}

void MDrv_NJPD_SetSoftwareVLD(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    u16Value = ((HAL_NJPD_Get_GlobalSetting02(DevId) & ~0x2604) | 0x2000);
    HAL_NJPD_Set_GlobalSetting02(DevId, u16Value);

    u16Value = ((HAL_NJPD_Get_GlobalSetting01(DevId) & ~0x0040) | (bEnable << 6));
    HAL_NJPD_Set_GlobalSetting01(DevId, u16Value);

    if (bEnable)
    {
        u16Value = (HAL_NJPD_GetSpare00(DevId) & 0xfffe);
        HAL_NJPD_SetSpare00(DevId, u16Value);
    }
}

void MDrv_NJPD_SetDifferentQTable(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    u16Value = ((HAL_NJPD_Get_GlobalSetting00(DevId) & ~0x0080) | (bEnable << 7));
    HAL_NJPD_Set_GlobalSetting00(DevId, u16Value);
}

void MDrv_NJPD_SetDifferentHTable(MS_U8 DevId, MS_BOOL bEnable)
{
    MS_U16 u16Value;

    NJPD_DEBUG_DRV_MSG("%s\n", __FUNCTION__);
    bIs3HuffTbl[DevId] = bEnable;
    u16Value = ((HAL_NJPD_Get_GlobalSetting00(DevId) & ~0x0100) | (bEnable << 8));
    HAL_NJPD_Set_GlobalSetting00(DevId, u16Value);
}

void MDrv_NJPD_Set_GlobalSetting00(MS_U8 DevId, MS_U16 u16Value)
{
    HAL_NJPD_Set_GlobalSetting00(DevId, u16Value);
}

MS_U16 MDrv_NJPD_Get_GlobalSetting00(MS_U8 DevId)
{
    return HAL_NJPD_Get_GlobalSetting00(DevId);
}

void MDrv_NJPD_SetHTableStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32ByteOffset, u32ByteOffset);

    HAL_NJPD_SetHTableStart_Low(DevId, (u32ByteOffset & 0xffff));
    HAL_NJPD_SetHTableStart_High(DevId, (u32ByteOffset >> 16));
}

void MDrv_NJPD_SetQTableStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32ByteOffset, u32ByteOffset);

    HAL_NJPD_SetQTableStart_Low(DevId, (u32ByteOffset & 0xffff));
    HAL_NJPD_SetQTableStart_High(DevId, (u32ByteOffset >> 16));
}

void MDrv_NJPD_SetGTableStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset)
{
    MS_U8 u8MiuSel = 0;

    _phy_to_miu_offset(u8MiuSel, u32ByteOffset, u32ByteOffset);

    HAL_NJPD_SetGTableStart_Low(DevId, (u32ByteOffset & 0xffff));
    HAL_NJPD_SetGTableStart_High(DevId, (u32ByteOffset >> 16));
}

void MDrv_NJPD_EnablePowerSaving(MS_U8 DevId)
{
    HAL_NJPD_SetClockGate(DevId, 0xFF);
}

void MDrv_NJPD_SetNJPDInstance(JPD_Number JPDNum)
{
}

inline MS_BOOL MDrv_NJPD_IsNeedToPatch(NJPD_PATCH_INDEX eIndex)
{
    return HAL_NJPD_IsNeedToPatch(eIndex);
}

MS_BOOL MDrv_NJPD_Get_ISR(void)
{
    return gbCallbackFlag;
}

void MDrv_NJPD_Set_ISR(MS_BOOL val)
{
    gbCallbackFlag = val;
}

MS_U8 MDrv_NJPD_JPDCount(void)
{
    return HAL_NJPD_JPDCount();
}

void MDrv_NJPD_SetWRingBuf_LineNum(MS_U8 DevId, MS_U16 LineNum)
{
    MS_U16 u16Value;

    NJPD_DEBUG_DRV_MSG("[notice] MDrv_NJPD_SetWbuf_LineNum =%d \n", LineNum);
    u16Value = ((HAL_NJPD_GetSpare02(DevId) & ~0x007f) | LineNum);
    HAL_NJPD_SetSpare02(DevId, u16Value);
}

void MDrv_NJPD_SetWRingBuf_ENABLE(MS_U8 DevId, MS_U16 IsEnable)
{
    MS_U16 u16Value;

    NJPD_DEBUG_DRV_MSG("[notice] MDrv_NJPD_SetWRingBuf_ENABLE =%d\n", IsEnable);
    u16Value = ((HAL_NJPD_GetSpare02(DevId) & ~0x8000) | (IsEnable << 15));
    HAL_NJPD_SetSpare02(DevId, u16Value);
}

MS_U16 MDrv_NJPD_GetWRingBuf_ENABLE(MS_U8 DevId)
{
    MS_U16 u16Value;

    u16Value = HAL_NJPD_GetSpare02(DevId);
    NJPD_DEBUG_DRV_MSG("[notice] MDrv_NJPD_GetWRingBuf_ENABLE %d\n", u16Value >> 15);
    return (u16Value >> 15);
}
