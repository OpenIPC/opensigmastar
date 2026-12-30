#include <linux/fs.h>
#include <linux/uaccess.h>
#include "../../inc/drv_vif_file_io.h"

VIF_FILE_HANDLE VifFileOpen(const char *path);
void VifFileClose(VIF_FILE_HANDLE fd);
int VifFileWrite(VIF_FILE_HANDLE fd, unsigned char *pData, unsigned int nLen);
int VifFileRead(VIF_FILE_HANDLE fd, unsigned char *pData, unsigned int nLen);

VIF_FILE_HANDLE VifFileOpen(const char *path)
{
    struct file *pFd;
    mm_segment_t tOld;

    tOld = get_fs();
    set_fs(KERNEL_DS);
    pFd = filp_open(path, O_RDWR | O_CREAT, 0644);
    set_fs(tOld);
    if (pFd >= 0)
        return pFd;
    return NULL;
}

void VifFileClose(VIF_FILE_HANDLE fd)
{
    struct file *pFd = (struct file *)fd;

    filp_close(pFd, NULL);
}

int VifFileWrite(VIF_FILE_HANDLE fd, unsigned char *pData, unsigned int nLen)
{
    int nRet;
    u64 nOffset = 0;
    mm_segment_t tOld;
    struct file *pFd = (struct file *)fd;

    tOld = get_fs();
    set_fs(KERNEL_DS);
    nRet = vfs_write(pFd, (const char *)pData, nLen, (loff_t *)&nOffset);
    set_fs(tOld);

    return nRet;
}

int VifFileRead(VIF_FILE_HANDLE fd, unsigned char *pData, unsigned int nLen)
{
    int nRet;
    u64 nOffset = 0;
    mm_segment_t tOld;
    struct file *pFd = (struct file *)fd;

    tOld = get_fs();
    set_fs(KERNEL_DS);
    nRet = vfs_read(pFd, (char *)pData, nLen, (loff_t *)&nOffset);
    set_fs(tOld);

    return nRet;
}
