/*
 * cam_fs_wrapper.c- Sigmastar
 *
 * Copyright (c) [2019~2020] SigmaStar Technology.
 *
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
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"

#define TO_STR_NATIVE(e)   #e
#define MACRO_TO_STRING(e) TO_STR_NATIVE(e)
char cam_fs_wrapper_version_string[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION) " wrapper." CAM_FS_WRAPPER_VERSION;

CamFsRet_e CamFsMount(CamFsFmt_e fmt, const char *szPartName, const char *szMntPath)
{
    return CAM_FS_OK;
}

CamFsRet_e CamFsUnmount(const char *szMntPath)
{
    return CAM_FS_OK;
}

CamFsRet_e CamFsOpen(CamFsFd *ptFd, const char *szPath, u32 nFlag, u32 nMode)
{
    *ptFd = (CamFsFd)(intptr_t)open(szPath, nFlag, nMode);
    if ((intptr_t)*ptFd >= 0)
        return CAM_FS_OK;
    else
        return CAM_FS_FAIL;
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
    return lseek((int)(intptr_t)tFd, (s32)nOffset, nWhence);
}
