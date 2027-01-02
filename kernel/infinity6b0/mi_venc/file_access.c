#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include <linux/err.h>
#include "mi_common_datatype.h"
#include "file_access.h"
#include "mi_print.h"
#include "mi_sys_debug.h"

#define FILE_ACCESS_DBG_ON(lvl) \
    (MI_DEVICE_GetDebugLevel() >= (lvl) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) \
     || MI_DEVICE_IsDebugFileMatch(__FILE__))
#undef DBG_ERR
#define DBG_ERR(line, fmt, args...) \
    do { \
        if (FILE_ACCESS_DBG_ON(MI_DBG_ERR)) \
            MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); \
    } while (0)
#undef DBG_WRN
#define DBG_WRN(line, fmt, args...) \
    do { \
        if (FILE_ACCESS_DBG_ON(MI_DBG_WRN)) \
            MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); \
    } while (0)
#undef DBG_INFO
#define DBG_INFO(line, fmt, args...) \
    do { \
        if (FILE_ACCESS_DBG_ON(MI_DBG_INFO)) \
            MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); \
    } while (0)
#define DUMP_PRINT_LEN 64

int PrintHex(char *buf, int len, int max_print_len);
int CalcSum(char *buf, int len);
int CheckSum(struct file *fp, char *buf, int writelen);
void InitKernelEnv(void);
struct file *OpenFile(char *path, int flag, int mode);
int ReadFile(struct file *fp, char *buf, int readlen);
int WriteFile(struct file *fp, char *buf, int writelen);
int CloseFile(struct file *fp);
int GetFileAttr(struct file *fp, finfo_t *finfop);
MI_S32 _MI_VENC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size);

mm_segment_t oldfs;

int PrintHex(char *buf, int len, int max_print_len)
{
    int offset = 0;

    while (offset < len && offset < max_print_len)
    {
        int j;

        for (j = 0; j < 8; j++)
        {
            printk(KERN_CONT "%02x ", buf[offset]);
            offset++;
            if (offset >= len || offset >= max_print_len)
                break;
        }
        printk("\n");
    }
    printk("\n\n");
    return 0;
}

int CalcSum(char *buf, int len)
{
    int offset;
    int sum = 0;
    unsigned char *temp = (unsigned char *)buf;

    for (offset = 0; offset < len; offset++)
        sum += temp[offset];
    return sum;
}

int CheckSum(struct file *fp, char *buf, int writelen)
{
    int venc_output_sum;
    int file_sum;
    char *temp_buf;

    vfs_fsync(fp, 0);
    venc_output_sum = CalcSum(buf, writelen);
    fp->f_op->llseek(fp, -writelen, SEEK_END);
    temp_buf = kmalloc(writelen, GFP_KERNEL);
    memset(temp_buf, 0, writelen);
    vfs_read(fp, temp_buf, writelen, &fp->f_pos);
    file_sum = CalcSum(temp_buf, writelen);
    fp->f_op->llseek(fp, 0, SEEK_END);
    if (venc_output_sum != file_sum)
    {
        DBG_ERR(95, "venc_output_sum%d file_sum%d are not equal\n", venc_output_sum, file_sum);
        printk("dump %dbyte from venc output\n", DUMP_PRINT_LEN);
        PrintHex(buf, writelen, DUMP_PRINT_LEN);
        printk("dump %dbyte from file\n", DUMP_PRINT_LEN);
        PrintHex(temp_buf, writelen, DUMP_PRINT_LEN);
    }
    else
    {
        DBG_WRN(105, "venc_output_sum%d file_sum%d are equal\n", venc_output_sum, file_sum);
    }
    kfree(temp_buf);
    return 0;
}

void InitKernelEnv(void)
{
    oldfs = get_fs();
    set_fs(KERNEL_DS);
}

struct file *OpenFile(char *path, int flag, int mode)
{
    struct file *pfVar1;

    InitKernelEnv();
    pfVar1 = (struct file *)filp_open(path,flag,mode & 0xffff);
    if (IS_ERR(pfVar1))
        set_fs(oldfs);
    return pfVar1;
}

int ReadFile(struct file *fp, char *buf, int readlen)
{
    if (fp->f_op && fp->f_op->read)
        return fp->f_op->read(fp, buf, readlen, &fp->f_pos);
    return -1;
}

int WriteFile(struct file *fp, char *buf, int writelen)
{
    ssize_t writeBytes;

    writeBytes = vfs_write(fp, buf, writelen, &fp->f_pos);
    return writeBytes;
}

int CloseFile(struct file *fp)
{
    filp_close(fp, NULL);
    set_fs(oldfs);
    return 0;
}

int GetFileAttr(struct file *fp, finfo_t *finfop)
{
    if (!finfop || !fp || !fp->f_inode)
        return -1;
    finfop->file_size = fp->f_inode->i_size;
    return 0;
}

MI_S32 _MI_VENC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size)
{
    struct file *fp;
    MI_S32 s32Ret = 0;
    MI_U32 readSize = 0;
    int written;

    if (!pVir || !u32Size)
    {
        DBG_ERR(180, "phyAddr[%p] size[%u]\n", pVir, u32Size);
        return E_MI_ERR_FAILED;
    }

    fp = OpenFile(szFileName, O_RDWR | O_CREAT | O_APPEND | O_SYNC, 0644);
    if (IS_ERR(fp))
    {
        DBG_ERR(187, "file open err: %d !\n", (int)PTR_ERR(fp));
        return -1;
    }

    if (fp)
    {
        DBG_INFO(192, "dump sz:%d\n", u32Size);
        do
        {
            written = WriteFile(fp, (char *)pVir + readSize, u32Size - readSize);
            if (written <= 0)
            {
                DBG_ERR(195, "file write err: %d !\n", written);
                s32Ret = -1;
                break;
            }
            readSize += written;
        } while (readSize < u32Size);
        CloseFile(fp);
    }
    return s32Ret;
}
