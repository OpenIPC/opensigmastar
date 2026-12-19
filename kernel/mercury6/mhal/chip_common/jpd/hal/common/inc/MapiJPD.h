#ifndef _CHIP_COMMON_JPD_HAL_COMMON_INC_MAPIJPD_H_
#define _CHIP_COMMON_JPD_HAL_COMMON_INC_MAPIJPD_H_

#include "MsCommon.h"
#include "njpeg_def.h"

struct _DDI
{
    MS_U8 tag[4];
    MS_U8 type[2];
    MS_U16 customer;
    MS_U16 model;
    MS_U16 chip;
    MS_U8 cpu;
    MS_U8 name[4];
    MS_U8 version[2];
    MS_U8 build[2];
    MS_U8 change[8];
    MS_U8 os;
};

struct _MW
{
    MS_U8 tag[4];
    MS_U8 type[2];
    MS_U16 customer;
    MS_U16 mod;
    MS_U16 chip;
    MS_U8 cpu;
    MS_U8 name[4];
    MS_U8 version[2];
    MS_U8 build[2];
    MS_U8 changelist[8];
    MS_U8 os;
};

struct _APP
{
    MS_U8 tag[4];
    MS_U8 type[2];
    MS_U8 id[4];
    MS_U8 quality;
    MS_U8 version[4];
    MS_U8 time[6];
    MS_U8 changelist[8];
    MS_U8 reserve[3];
};

union _MSIF_Version
{
    struct _DDI DDI;
    struct _MW MW;
    struct _APP APP;
};

typedef union _MSIF_Version MSIF_Version;

typedef enum
{
    E_NJPD_EVENT_DEC_NONE = 0,
    E_NJPD_EVENT_DEC_DONE = 1,
    E_NJPD_EVENT_MINICODE_ERR = 2,
    E_NJPD_EVENT_INV_SCAN_ERR = 4,
    E_NJPD_EVENT_RES_MARKER_ERR = 8,
    E_NJPD_EVENT_RMID_ERR = 16,
    E_NJPD_EVENT_END_IMAGE_ERR = 32,
    E_NJPD_EVENT_MRC0_EMPTY = 64,
    E_NJPD_EVENT_MRC1_EMPTY = 128,
    E_NJPD_EVENT_WRITE_PROTECT = 256,
    E_NJPD_EVENT_DATA_LOSS_ERR = 512,
    E_NJPD_EVENT_IBUF_LOAD_DONE = 1024,
    E_NJPD_EVENT_HUFF_TABLE_ERR = 2048,
} NJPD_Event;

typedef enum
{
    E_SCALING_ORG = 0,
    E_SCALING_1_2 = 1,
    E_SCALING_1_4 = 2,
    E_SCALING_1_8 = 3,
} NJPD_SCALING_DOWN_FACTOR;

typedef enum
{
    E_NJPD_NJPD1 = 0,
    E_NJPD_NJPD2 = 1,
    E_NJPD_NJPD_TOTAL = 2,
    E_NJPD_MJPEG_ON = 204,
    E_NJPD_MJPEG_OFF = 221,
} JPD_Number;

typedef void (*NJPD_IsrFuncCb)(void);

typedef struct
{
    MS_PHY u32ThumbnailBufAddr;
    MS_U32 u32ThumbnailBufSize;
    MS_U32 u32ThumbnailBufOffset;
    MS_PHY u32MRCBufAddr;
    MS_U32 u32MRCBufSize;
    MS_U32 u32MRCBufOffset;
    MS_PHY u32MWCBufAddr;
    MS_PHY u32VirMWCBufAddr;
    MS_U16 u16MWCBufLineNum;
    MS_BOOL bProgressive;
    MS_BOOL bThumbnailAccessMode;
    MS_BOOL bIMIMode;
} NJPD_BufCfg;

typedef struct
{
    MS_U8 *u8DcLumaValid;
    MS_U8 *u8DcLumaSymbol;
    MS_U16 *u16DcLumaCode;
    MS_U8 *u8DcChromaValid;
    MS_U8 *u8DcChromaSymbol;
    MS_U16 *u16DcChromaCode;
    MS_U8 *u8DcChroma2Valid;
    MS_U8 *u8DcChroma2Symbol;
    MS_U16 *u16DcChroma2Code;
    MS_U8 *u8AcLumaValid;
    MS_U8 *u8AcLumaSymbol;
    MS_U16 *u16AcLumaCode;
    MS_U8 *u8AcChromaValid;
    MS_U8 *u8AcChromaSymbol;
    MS_U16 *u16AcChromaCode;
    MS_U8 *u8AcChroma2Valid;
    MS_U8 *u8AcChroma2Symbol;
    MS_U16 *u16AcChroma2Code;
    MS_BOOL DHT;
    MS_BOOL bUVHuffman;
    MS_U8 u8DcLumaCnt;
    MS_U8 u8DcChromaCnt;
    MS_U8 u8DcChroma2Cnt;
    MS_U8 u8AcLumaCnt;
    MS_U8 u8AcChromaCnt;
    MS_U8 u8AcChroma2Cnt;
} NJPD_Grpinf;

typedef struct
{
    MS_U8 *u8DcLumaHuffVal;
    MS_U8 *u8DcChromaHuffVal;
    MS_U8 *u8DcChroma2HuffVal;
    MS_U8 *u8AcLumaHuffVal;
    MS_U8 *u8AcChromaHuffVal;
    MS_U8 *u8AcChroma2HuffVal;
    MS_BOOL DHT;
    MS_BOOL bUVHuffman;
} NJPD_Symidx;

typedef struct
{
    MS_U16 s16Value[64];
    MS_BOOL bValid;
} NJPD_QuanTbl;

typedef struct
{
    MS_U8 *u8CompQuant;
    NJPD_QuanTbl *QuantTables;
    MS_U8 u8CompNum;
    MS_BOOL DQT;
} NJPD_IQTbl;

typedef struct
{
    MS_BOOL bBaseline;
    MS_BOOL bProgressive;
    MS_BOOL bMJPEG;
} NJPD_Cap;

typedef struct
{
    MS_U8 *pu8HalVer;
    MS_U8 *pu8FwVer;
    NJPD_Cap stCap;
} NJPD_Info;

typedef struct
{
    MS_U32 u32CurMRCAddr;
    MS_U16 u16CurVidx;
    MS_U16 u16CurRow;
    MS_U16 u16CurCol;
    MS_BOOL bIsBusy;
    MS_BOOL bIsrEnable;
} NJPD_Status;

MS_BOOL MDrv_NJPD_InitBuf(MS_U8 DevId, NJPD_BufCfg in, MS_PHY u32MWCBufAddr, MS_BOOL bMJPEG);

void MDrv_NJPD_Rst(MS_U8 DevId);

void MDrv_NJPD_SetPicDimension(MS_U8 DevId, MS_U16 u16PicWidth, MS_U16 u16PicHeight);

MS_U16 MDrv_NJPD_GetEventFlag(MS_U8 DevId);

void MDrv_NJPD_SetEventFlag(MS_U8 DevId, MS_U16 u16Value);

void MDrv_NJPD_SetROI(MS_U8 DevId, MS_U16 start_x, MS_U16 start_y, MS_U16 width, MS_U16 height);

void MDrv_NJPD_PowerOn(void);

void MDrv_NJPD_SetRSTIntv(MS_U8 DevId, MS_U16 u16Value);

void MDrv_NJPD_WriteGrpinf(MS_U8 DevId, NJPD_Grpinf in);

void MDrv_NJPD_WriteSymidx(MS_U8 DevId, NJPD_Symidx in);

void MDrv_NJPD_WriteIQTbl(MS_U8 DevId, NJPD_IQTbl in);

NJPD_Status *MDrv_NJPD_GetStatus(MS_U8 DevId);

void MDrv_NJPD_SetAutoProtect(MS_U8 DevId, MS_BOOL enable);

void MDrv_NJPD_SetWPENEndAddr(MS_U8 DevId, MS_PHY u32ByteOffset);

void MDrv_NJPD_SetWPENStartAddr(MS_U8 DevId, MS_PHY u32ByteOffset);

void MDrv_NJPD_SetMRC_Valid(MS_U8 DevId, MS_U16 u16Value);

void MDrv_NJPD_DecodeEnable(MS_U8 DevId);

void MDrv_NJPD_TableLoadingStart(MS_U8 DevId);

void MDrv_NJPD_ReadLastBuffer(MS_U8 DevId);

void MDrv_NJPD_SetScalingDownFactor(MS_U8 DevId, NJPD_SCALING_DOWN_FACTOR eScalingFactor);

void MDrv_NJPD_GTable_Rst(MS_U8 DevId, MS_BOOL bEnable);

void MDrv_NJPD_W2_IMI_Enable(MS_U8 DevId, MS_BOOL bEnable);

void MDrv_NJPD_SetSoftwareVLD(MS_U8 DevId, MS_BOOL bEnable);

void MDrv_NJPD_SetDifferentHTable(MS_U8 DevId, MS_BOOL bEnable);

void MDrv_NJPD_Set_GlobalSetting00(MS_U8 DevId, MS_U16 u16Value);

MS_U16 MDrv_NJPD_Get_GlobalSetting00(MS_U8 DevId);

void MDrv_NJPD_Debug(MS_U8 DevId);

void MDrv_NJPD_EnablePowerSaving(MS_U8 DevId);

MS_BOOL MDrv_NJPD_IsNeedToPatch(NJPD_PATCH_INDEX eIndex);

void MDrv_NJPD_SetWRingBuf_ENABLE(MS_U8 DevId, MS_U16 IsEnable);

void MDrv_NJPD_PZ1SetFlag(MS_U16 u16Value);

void MDrv_NJPD_InitRegBase(int u32DevId, MS_U64 u16Value);

#endif
