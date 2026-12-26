/*
 * Copyright (c) [2019~2025] Sgs Technology Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License version 2 for more details.
 *
 *
 */

///////////////////////////////////////////////////////////////////////////////
/// @file      cam_fs_wrapper.c
/// @brief     Cam FS Wrapper Source File for
///            1. RTK OS
///            2. Linux User Space
///            3. Linux Kernel Space
///////////////////////////////////////////////////////////////////////////////


#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"


#define TO_STR_NATIVE(e)   #e
#define MACRO_TO_STRING(e) TO_STR_NATIVE(e)
char cam_fs_wrapper_version_string[] = MACRO_TO_STRING(SGS_MODULE_VERSION) " wrapper." CAM_FS_WRAPPER_VERSION;

#define LWFS_MNT_PATH "/mnt/"
#define MIN(a, b)     ((a) < (b) ? (a) : (b))

CamFsRet_e CamFsMount(CamFsFmt_e fmt, const char *szPartName, const char *szMntPath)
{
    return CAM_FS_OK;
}

CamFsRet_e CamFsUnmount(const char *szMntPath)
{
    return CAM_FS_OK;
}

void CamFsShowMount(void)
{
    return;
}

CamFsRet_e CamFsOpen(CamFsFd *ptFd, const char *szPath, u32 nFlag, u32 nMode)
{
    int open_ret = 0;
    int osFlags  = 0;
    if (!strlen(szPath))
    {
        CamOsPrintf("CamFsOpen with invalidate filename\n");
        return CAM_FS_FAIL;
    }

    if (nFlag == 0 || (nFlag & 0xFFFF) != (nFlag >> 16))
    {
        CamOsPrintf("CamFsOpen with invalidate flags, please use CAM_FS_O_ flag\n");
        return CAM_FS_FAIL;
    }
    else
    {
        if (nFlag & CAM_FS_O_RDONLY)
            osFlags |= O_RDONLY;

        if (nFlag & CAM_FS_O_WRONLY)
            osFlags |= O_WRONLY;

        if (nFlag & CAM_FS_O_RDWR)
            osFlags |= O_RDWR;

        if (nFlag & CAM_FS_O_CREAT)
            osFlags |= O_CREAT;

        if (nFlag & CAM_FS_O_APPEND)
            osFlags |= O_APPEND;

        if (nFlag & CAM_FS_O_TRUNC)
            osFlags |= O_TRUNC;
    }

    open_ret = open(szPath, osFlags, nMode);
    if (open_ret >= 0)
    {
        *ptFd = (CamFsFd *)(intptr_t)open_ret;
        return CAM_FS_OK;
    }
    else
    {
        return CAM_FS_FAIL;
    }
}

CamFsRet_e CamFsClose(CamFsFd tFd)
{
    if (!close((int)(intptr_t)tFd))
        return CAM_FS_OK;
    else
        return CAM_FS_FAIL;
}

s32 CamFsRead(CamFsFd tFd, void *pBuf, u32 nCount)
{
    return read((int)(intptr_t)tFd, pBuf, nCount);
}

s32 CamFsWrite(CamFsFd tFd, const void *pBuf, u32 nCount)
{
    return write((int)(intptr_t)tFd, pBuf, nCount);
}

s32 CamFsSeek(CamFsFd tFd, u32 nOffset, u32 nWhence)
{
    int osWhence = 0;

    if (nWhence == CAM_FS_SEEK_SET)
    {
        osWhence = SEEK_SET;
    }
    else if (nWhence == CAM_FS_SEEK_CUR)
    {
        osWhence = SEEK_CUR;
    }
    else if (nWhence == CAM_FS_SEEK_END)
    {
        osWhence = SEEK_END;
    }
    else
    {
        CamOsPrintf("CamFsSeek with invalidate nWhence, please use CAM_FS_SEEK_ flag\n");
        return CAM_FS_FAIL;
    }

    if (nOffset > CAM_OS_S32_MAX)
    {
        CamOsPrintf("CamFsSeek with invalidate nOffset, lseek can't handle\n");
        return CAM_FS_FAIL;
    }

    return lseek((int)(intptr_t)tFd, nOffset, osWhence);
}

CamFsRet_e CamFsFsync(CamFsFd tFd)
{
    return fsync((int)(intptr_t)tFd) ? CAM_FS_FAIL : CAM_FS_OK;
}

