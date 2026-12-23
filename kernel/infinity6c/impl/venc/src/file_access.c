#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/err.h>

#include "mi_sys_datatype.h"
#include "mi_common_datatype.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../inc/file_access.h"

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(MI_DBG_ERR, 1, "", ASCII_COLOR_RED, fmt, IS_PRINT_MATCH_venc, "", "", line, ##args)

void FILE_ACCESS_InitKernelEnv(void);
struct file *OpenFile(char *path, int flag, int mode);
int WriteFile(struct file *fp, char *buf, int writelen);
int CloseFile(struct file *fp);

mm_segment_t g_oldfs;

void FILE_ACCESS_InitKernelEnv(void)
{
    g_oldfs = get_fs();
    set_fs(KERNEL_DS);
}

struct file *OpenFile(char *path, int flag, int mode)
{
    struct file *fp;

    FILE_ACCESS_InitKernelEnv();
    fp = filp_open(path, flag, mode);
    return fp;
}

int WriteFile(struct file *fp, char *buf, int writelen)
{
    ssize_t writeBytes;

    writeBytes = kernel_write(fp, buf, writelen, &fp->f_pos);
    return writeBytes;
}

int CloseFile(struct file *fp)
{
    filp_close(fp, NULL);
    set_fs(g_oldfs);
    return 0;
}

MI_S32 _MI_VENC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size)
{
    struct file *fp;
    int readSize = 0;

    if (!pVir || !u32Size)
    {
        DBG_ERR(189, "phyAddr[%px] size[%u]\n", pVir, u32Size);
        return E_MI_ERR_FAILED;
    }

    fp = OpenFile(szFileName, O_RDWR | O_CREAT | O_APPEND | O_SYNC, 0644);
    if (IS_ERR(fp))
    {
        DBG_ERR(196, "file open err: %d !\n", (int)PTR_ERR(fp));
        return -1;
    }

    if (fp)
    {
        do
        {
            readSize += WriteFile(fp, (char *)pVir + readSize, u32Size - readSize);
        } while (readSize < u32Size);
        CloseFile(fp);
    }
    return 0;
}
