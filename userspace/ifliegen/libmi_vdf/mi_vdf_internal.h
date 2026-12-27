#ifndef _MI_VDF_INTERNAL_H_
#define _MI_VDF_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_vdf_datatype.h"
#include "mi_vdf.h"
#include "mi_vdf_share_datatype.h"

#define VDF_DUMP_BUFFER_SIZE 0x8000
#define VDF_CMD_MAX_LEN      32

typedef struct MI_VDF_IMG_s
{
    MI_U64 u64PhyAddr;
    MI_U8 *pu8VirAddr;
} MI_VDF_IMG64_t;

typedef struct MI_VDF_ImgStl_s
{
    MI_VDF_IMG64_t    image;
    MI_U64            u64Pts;
    MI_SYS_BUF_HANDLE hInputBufHandle;
} MI_VDF_ImgStl_t;

typedef struct MI_VDF_CalcInfo_s
{
    MI_U32   u32CalcGetCnt;
    MI_U32   u32CalcGetFailCnt;
    MI_U32   u32CalcDropCnt;
    MI_U32   u32CalcDoneCnt;
    MI_FLOAT u32CalcFps;
    MI_U64   u64AlgoTime;
} MI_VDF_CalcCntInfo_t;

typedef struct MI_VDF_RstCntInfo_s
{
    MI_U32 u32RstGetCnt;
    MI_U32 u32RstGetFailCnt;
    MI_U32 u32RstDropCnt;
    MI_U32 u32RstPutCnt;
} MI_VDF_RstCntInfo_t;

typedef struct MI_VDF_ChnInfo_s
{
    MI_U32                       u32DevId;
    MI_U32                       u32ChnId;
    MI_VDF_ChnStauts_e           eStatus;
    void                        *phandle;
    MI_U8                        u8FrameCnt;
    MI_U8                        u8FrameInterval;
    MI_U32                       u32YImageSize;
    MI_VDF_CalcCntInfo_t         stCalcCntInfo;
    MI_VDF_RstCntInfo_t          stRstCntInfo;
    MI_VDF_PortBufRes_t         *pstPortBufRes;
    MI_VDF_ChnAttr_t             stAttr;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
} MI_VDF_ChnInfo_t;

typedef struct MI_VDF_ProcInfo_s
{
    MI_U32       u32DevId;
    MI_VDF_Mma_t stDebugShareMma;
    CamOsThread  stProcRst;
} MI_VDF_ProcInfo_t;

typedef struct MI_VDF_SrcMgr_s
{
    MI_BOOL           bInited;
    MI_BOOL           bRunMode[E_MI_VDF_WORK_MODE_MAX];
    MI_U32            u32MdVersion;
    MI_U32            u32OdVersion;
    MI_U32            u32VgVersion;
    CamOsThread       stVdfCalcRst[MI_VDF_CHANNEL_MAX];
    MI_VDF_ProcInfo_t stProcInfo;
    CamOsMutex_t      stVdfMutex;
    CamOsMutex_t      astVdfChnAttrMutex[MI_VDF_CHANNEL_MAX];
    MI_VDF_ChnInfo_t  stChnInfo[MI_VDF_CHANNEL_MAX];
    CamOsTsem_t       astChnLock[MI_VDF_CHANNEL_MAX];
    MI_S8             version[VDF_VERSION_MAXLEN];
} MI_VDF_SrcMgr_t;

typedef struct MI_VDF_ProcDebug_s
{
    MI_BOOL bEnLibsDebug;
    MI_U32  u32DumpImageNum[MI_VDF_CHANNEL_MAX];
    MI_S8   DumpImagePath[128];
} MI_VDF_ProcDebug_t;

extern MI_VDF_SrcMgr_t    g_stVdfSrcMgr;
extern MI_VDF_ProcDebug_t g_stVdfProcDebug;

void   MI_VDF_ComputeFps(MI_U32 CurCnt, MI_FLOAT *Fps, MI_U32 *LastCnt, MI_U64 *DueTime);
MI_U32 MI_VDF_SafeAppend(char *str, MI_U32 count, const char *format, ...) __attribute__((format(printf, 3, 4)));
MI_S32 MI_VDF_OnDumpVdfAllAttr(MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_OnHelp(MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_CmdWorkModeEnable(MI_U32 u32DevId, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN]);
MI_S32 MI_VDF_CmdChnEnable(MI_U32 u32DevId, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN]);
MI_S32 MI_VDF_CmdDumpImage(MI_U32 u32DevId, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN]);
MI_S32 MI_VDF_GetLibVersionInternalCall(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion);
MI_S32 MI_VDF_DropBuf(MI_U32 u32DevId, MI_U32 u32ChnId);
MI_S32 MI_VDF_MapBuf(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBufInfo,
                     MI_SYS_BufInfo_t *pstOutBufInfo);
MI_S32 MI_VDF_UnMapBuf(MI_U32 u32DevId, MI_U32 u32ChnId, MI_BOOL bDrop);
void  *MI_VDF_CalcRstTask(void *argu);

#endif
