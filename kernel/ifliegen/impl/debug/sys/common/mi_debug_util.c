#include <linux/string.h>
#include "mi_debug_util.h"

#define NUM_TEXT_LEN 16

static const char *const g_apcPixelName[] = {
    [E_MI_SYS_PIXEL_FRAME_YUV422_YUYV]             = "YUV422YUYV",
    [E_MI_SYS_PIXEL_FRAME_YUV422_UYVY]             = "YUV422UYVY",
    [E_MI_SYS_PIXEL_FRAME_YUV422_YVYU]             = "YUV422YVYU",
    [E_MI_SYS_PIXEL_FRAME_YUV422_VYUY]             = "YUV422VYUY",
    [E_MI_SYS_PIXEL_FRAME_ARGB8888]                = "ARGB8888",
    [E_MI_SYS_PIXEL_FRAME_ABGR8888]                = "ABGR8888",
    [E_MI_SYS_PIXEL_FRAME_BGRA8888]                = "BGRA8888",
    [E_MI_SYS_PIXEL_FRAME_RGB565]                  = "RGB565",
    [E_MI_SYS_PIXEL_FRAME_ARGB1555]                = "ARGB1555",
    [E_MI_SYS_PIXEL_FRAME_ARGB4444]                = "ARGB4444",
    [E_MI_SYS_PIXEL_FRAME_I2]                      = "I2",
    [E_MI_SYS_PIXEL_FRAME_I4]                      = "I4",
    [E_MI_SYS_PIXEL_FRAME_I8]                      = "I8",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422]      = "YUV422SP",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420]      = "YUV420SP",
    [E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21] = "NV21",
    [E_MI_SYS_PIXEL_FRAME_YUV_TILE_420]            = "TILE420",
    [E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR]           = "YUV422P",
    [E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR]           = "YUV420P",
    [E_MI_SYS_PIXEL_FRAME_FBC_420]                 = "FBC420",
    [E_MI_SYS_PIXEL_FRAME_RGB888]                  = "RGB888",
    [E_MI_SYS_PIXEL_FRAME_BGR888]                  = "BGR888",
    [E_MI_SYS_PIXEL_FRAME_GRAY8]                   = "GRAY8",
    [E_MI_SYS_PIXEL_FRAME_RGB101010]               = "RGB101010",
    [E_MI_SYS_PIXEL_FRAME_RGB888_PLANAR]           = "RGB888P",
    [E_MI_SYS_PIXEL_FRAME_FORMAT_MAX]              = "MAX",
};

void MI_DEBUG_CreateFiles(MI_DEBUG_ProcDir_t *pstProc, CamProcEntry_t *pstDir)
{
    MI_U32 i;

    if (pstProc->pstDir || !pstDir)
    {
        return;
    }
    for (i = 0; i < pstProc->u32FileNum; i++)
    {
        if (!CamProcCreate(pstProc->pstFiles[i].szName, pstDir, pstProc->pstFiles[i].pfnShow, pstProc->pstFiles[i].pfnWrite, NULL))
        {
            CamOsPrintf("[MI DEBUG] cannot create %s\n", pstProc->pstFiles[i].szName);
            while (i > 0)
            {
                CamProcRemoveEntry(pstProc->pstFiles[--i].szName, pstDir);
            }
            return;
        }
    }
    pstProc->pstDir = pstDir;
}

void MI_DEBUG_RemoveFiles(MI_DEBUG_ProcDir_t *pstProc)
{
    MI_U32 i;

    if (!pstProc->pstDir)
    {
        return;
    }
    for (i = 0; i < pstProc->u32FileNum; i++)
    {
        CamProcRemoveEntry(pstProc->pstFiles[i].szName, pstProc->pstDir);
    }
    pstProc->pstDir = NULL;
}

void MI_DEBUG_CopyLine(char *szDst, MI_U32 u32Size, const char *pBuf, MI_S32 s32Len)
{
    MI_U32 i;

    for (i = 0; (MI_S32)i < s32Len && i < u32Size - 1 && pBuf[i] != '\0' && pBuf[i] != '\n'; i++)
    {
        szDst[i] = pBuf[i];
    }
    szDst[i] = '\0';
}

MI_U32 MI_DEBUG_SplitLine(char *szLine, char **pszArgs, MI_U32 u32MaxArgs)
{
    MI_U32 u32Num = 0;
    char *szArg;

    while (u32Num < u32MaxArgs && (szArg = CamOsStrsep(&szLine, " \t\n")) != NULL)
    {
        if (*szArg != '\0')
        {
            pszArgs[u32Num++] = szArg;
        }
    }
    return u32Num;
}

static MI_BOOL _MI_DEBUG_ParseBase(const char *szText, MI_S32 s32Base, MI_U32 u32Max, MI_U32 *pu32Val)
{
    char *szEnd = NULL;
    unsigned long long u64Val;

    if (!szText || *szText == '-' || *szText == '\0')
    {
        return FALSE;
    }
    u64Val = CamOsStrtoull(szText, &szEnd, s32Base);
    if (szEnd == szText || *szEnd != '\0' || u64Val > u32Max)
    {
        return FALSE;
    }
    *pu32Val = u64Val;
    return TRUE;
}

MI_BOOL MI_DEBUG_ParseNum(const char *szText, MI_U32 u32Max, MI_U32 *pu32Val)
{
    MI_BOOL bHex = szText && szText[0] == '0' && (szText[1] == 'x' || szText[1] == 'X');

    return _MI_DEBUG_ParseBase(szText, bHex ? 16 : 10, u32Max, pu32Val);
}

MI_BOOL MI_DEBUG_ParseHex(const char *szText, MI_U32 u32Max, MI_U32 *pu32Val)
{
    return _MI_DEBUG_ParseBase(szText, 16, u32Max, pu32Val);
}

MI_BOOL MI_DEBUG_ParseInt(const char *szText, MI_S32 s32Min, MI_S32 s32Max, MI_S32 *ps32Val)
{
    MI_BOOL bNeg = szText && *szText == '-';
    MI_U32 u32Val;
    MI_S32 s32Val;

    if (!MI_DEBUG_ParseNum(bNeg ? szText + 1 : szText, S32_MAX, &u32Val))
    {
        return FALSE;
    }
    s32Val = bNeg ? -(MI_S32)u32Val : (MI_S32)u32Val;
    if (s32Val < s32Min || s32Val > s32Max)
    {
        return FALSE;
    }
    *ps32Val = s32Val;
    return TRUE;
}

MI_BOOL MI_DEBUG_ParseOnOff(const char *szText, MI_BOOL *pbOn)
{
    if (!strcasecmp(szText, "on") || !strcmp(szText, "1"))
    {
        *pbOn = TRUE;
        return TRUE;
    }
    if (!strcasecmp(szText, "off") || !strcmp(szText, "0"))
    {
        *pbOn = FALSE;
        return TRUE;
    }
    CamOsPrintf("[MI DEBUG] \"%s\" is neither on nor off\n", szText);
    return FALSE;
}

MI_BOOL MI_DEBUG_ReadNum(const char *pBuf, MI_S32 s32Len, MI_U32 u32Max, MI_U32 *pu32Val)
{
    char szText[NUM_TEXT_LEN];
    char *szArg = NULL;

    MI_DEBUG_CopyLine(szText, sizeof(szText), pBuf, s32Len);
    if (MI_DEBUG_SplitLine(szText, &szArg, 1) == 1 && MI_DEBUG_ParseNum(szArg, u32Max, pu32Val))
    {
        return TRUE;
    }
    CamOsPrintf("[MI DEBUG] need a number from 0 to %u\n", u32Max);
    return FALSE;
}

MI_BOOL MI_DEBUG_ParseNums(MI_U8 **argv, MI_U32 u32Num, const MI_U32 *pu32Max, MI_U32 *pu32Val)
{
    MI_U32 i;

    for (i = 0; i < u32Num; i++)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[i], pu32Max[i], &pu32Val[i]))
        {
            CamOsPrintf("[MI DEBUG] \"%s\" is not a number from 0 to %u\n", argv[i], pu32Max[i]);
            return FALSE;
        }
    }
    return TRUE;
}

const char *MI_DEBUG_GetName(const char *const *apcName, MI_U32 u32Num, MI_U32 u32Val)
{
    return u32Val < u32Num && apcName[u32Val] ? apcName[u32Val] : "ERROR";
}

void MI_DEBUG_PixelName(MI_SYS_PixelFormat_e ePixel, char *szName)
{
    static const char *const apcBayer[]     = {"RG", "GR", "BG", "GB", "R0", "G0", "B0", "G1", "G2", "I0", "G3", "I1"};
    static const char *const apcPrecision[] = {"8BPP", "10BPP", "12BPP", "14BPP", "16BPP"};
    MI_U32 u32Bayer                         = ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE;

    if (ePixel >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && u32Bayer < ARRAY_SIZE(apcBayer) * ARRAY_SIZE(apcPrecision))
    {
        CamOsSnprintf(szName, MI_DEBUG_PIXEL_NAME_LEN, "%s_%s", apcBayer[u32Bayer % ARRAY_SIZE(apcBayer)],
                      apcPrecision[u32Bayer / ARRAY_SIZE(apcBayer)]);
        return;
    }
    CamOsSnprintf(szName, MI_DEBUG_PIXEL_NAME_LEN, "%s", MI_DEBUG_NAME(g_apcPixelName, ePixel));
}

const char *MI_DEBUG_BindTypeName(MI_SYS_BindType_e eBindType)
{
    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            return "Frame";
        case E_MI_SYS_BIND_TYPE_REALTIME:
            return "Real";
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            return "HWASYNC";
        case E_MI_SYS_BIND_TYPE_HW_RING:
            return "Ring";
        default:
            return "ERROR";
    }
}

MI_BOOL MI_DEBUG_CopyPath(char *szDst, MI_U32 u32Size, const char *szPath)
{
    if (szPath[0] != '/' || strlen(szPath) >= u32Size)
    {
        CamOsPrintf("[MI DEBUG] need an absolute path of up to %u characters\n", u32Size - 1);
        return FALSE;
    }
    memcpy(szDst, szPath, strlen(szPath) + 1);
    return TRUE;
}

MI_S32 MI_DEBUG_RunCmd(const MI_DEBUG_Cmd_t *pstCmds, MI_U32 u32Num, mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv,
                       void *pUsrData)
{
    MI_S32 s32Ret;
    MI_U32 i;

    for (i = 0; argc > 0 && i < u32Num; i++)
    {
        if (strcmp((char *)argv[0], pstCmds[i].szName))
        {
            continue;
        }
        if (argc > pstCmds[i].u32MinArgs)
        {
            s32Ret = pstCmds[i].pfnRun(handle, u8DevId, argc, argv, pUsrData);
            if (s32Ret)
            {
                handle.OnPrintOut(handle, "%s failed: 0x%x, arguments: %s\n", pstCmds[i].szName, s32Ret, pstCmds[i].szUsage);
            }
            return s32Ret;
        }
        handle.OnPrintOut(handle, "%s needs %u arguments: %s\n", pstCmds[i].szName, pstCmds[i].u32MinArgs, pstCmds[i].szUsage);
        return MI_SUCCESS;
    }
    handle.OnPrintOut(handle, "unknown command, these exist:\n");
    for (i = 0; i < u32Num; i++)
    {
        handle.OnPrintOut(handle, " %-20s %s\n", pstCmds[i].szName, pstCmds[i].szUsage);
    }
    return MI_SUCCESS;
}

void MI_DEBUG_RegisterModule(MI_ModuleId_e eModuleId, const char *szName, const mi_sys_ModuleDevProcfsOps_t *pstOps, void ***pppParam)
{
    mi_sys_ModuleDevProcfsOps_t stOps = *pstOps;

    if (MI_SYS_Proc_Debug_Register(eModuleId, &stOps, pppParam) != MI_SUCCESS)
    {
        CamOsPrintf("mi %s debug ops register fail\n", szName);
        return;
    }
    CamOsPrintf("mi %s debug init success\n", szName);
}
