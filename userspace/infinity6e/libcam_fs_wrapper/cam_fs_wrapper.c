/*
* cam_fs_wrapper.c - Sigmastar
*
* Copyright (C) 2018 Sigmastar Technology Corp.
*
* Author: giggs.huang <giggs.huang@sigmastar.com.tw>
*
* This software is licensed under the terms of the GNU General Public
* License version 2, as published by the Free Software Foundation, and
* may be copied, distributed, and modified under those terms.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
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
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"

#define FLASH_ACCESS_UNIT   131072

typedef struct
{
    u32 magic;
    u32 ver;
    u32 size;
    u32 align_unit;
    u32 file_num;
    u8  dummy[44];
} LwFsPartitionInfo_t;

typedef struct
{
    char    name[32];
    u32     offset;
    u32     length;
    u32     padding;
    u32     crc32;
    u32     compressed;
    u8      dummy[12];
} LwFsFileInfo_t;

#define LWFS_MNT_PATH   "/mnt/"
#define LWFS_HEADER_FIRST_READ  2048

CamFsRet_e CamFsOpen(CamFsFd *ptFd, const char *szPath, u32 nFlag, u32 nMode)
{
    if ((*ptFd = (CamFsFd *)open(szPath, nFlag, nMode)) >= 0)
        return CAM_FS_OK;
    else
        return CAM_FS_FAIL;
}

CamFsRet_e CamFsClose(CamFsFd tFd)
{
    if (!close((int)tFd))
        return CAM_FS_OK;
    else
        return CAM_FS_FAIL;
}

s32 CamFsRead(CamFsFd tFd, void *pBuf, u32 nCount)
{
    return read((int)tFd, pBuf, nCount);
}

s32 CamFsWrite(CamFsFd tFd, const void *pBuf, u32 nCount)
{
    return write((int)tFd, pBuf, nCount);
}

s32 CamFsSeek(CamFsFd tFd, u32 nOffset, u32 nWhence)
{
    return lseek((int)tFd, nOffset, nWhence);
}
