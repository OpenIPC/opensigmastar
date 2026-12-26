#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/device.h>
#include <linux/of.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../ispalgo/hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../ispalgo/hal/infinity6c/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../isp/hal/infinity6c/pub/hal_isp_af.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../isp/hal/infinity6c/pub/hal_isp.h"
#include "../../../isp/hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../inc/libcamera_private.h"
#include "../../inc/isp_cus3a_sync.h"

#define DEV_MAX_NUM 1
#define CH_MAX_NUM  8

#define ISP_RIU_PHYS_BASE 0x1F000000
#define ISP_RIU_MAP_SIZE  0x400000

#define CUS_AE_STAT_DUMP_SIZE   0x1000
#define CUS_AWB_STAT_DUMP_SIZE  0x8700
#define CUS_HIST_STAT_DUMP_SIZE 0x200

extern IspMidHandle_t g_tIspMidHandler[DEV_MAX_NUM];
extern unsigned int g_nIspSkipFuncFlag;
extern u32 g_u32IspmidLogFlag;
extern u32 g_u32IspmidBayerId;
extern u32 g_u32Ispmid1stFrames;

void IspMidEarlyInit(void);
void CameraFinalRelease(void);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);
int CameraAllocDmaBuffer(u32 nDevId, void *ptMemAlloc, char *pName, u32 nReqSize, ss_phys_addr_t *pPhysAddr, void **pVirtAddr, ss_miu_addr_t *pMiuAddr, u8 bCache);
int CameraFreeDmaBuffer(u32 nDevId, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nBufSize);
int CameraIsp_MaskVifInput(u32 nDevId, CameraMode_e eRunningMode, u32 nCh, u32 nMaskEn);
void CameraConfig_VIF_Pattern_Gen_Interface(u32 nDevId, MS_BOOL bVifPatModeEn, u32 u32Width, u32 u32Height, u32 nFmt);
s32 MS_CAM_EnableIspOutImage(u32 nDevId, u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data);
s32 MS_CAM_GetIspOutImageCount(u32 nDevId, u32 nChannel, MS_U32 *data);
s32 MS_CAM_CaptureHdrRawImage(u32 nDevId, u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage);
s32 MS_CAM_GetImageResolution(u32 nDevId, u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data);
void AddFeNode(void);
void RemoveFeNode(void);
void AddCusApiNode(void);
void RemoveCusApiNode(void);

typedef struct
{
    struct miscdevice ispmid_dev;
    struct device *sysfs_dev;
} ispmid_data;

static inline void Convert12BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize);
static inline void Convert10BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize);
static inline void Convert8BitsTo16Bits(unsigned char *pInbuf, short unsigned int *pOutbuf, long unsigned int *pu32InSize, long unsigned int *pu32OutSize);
static inline void ConvertOneLineTo16Bits(unsigned char *pbufin, short unsigned int *pbufout, long unsigned int ulinbufsize, long unsigned int uloutbufsize, short unsigned int usbitwidth);
static inline void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, short unsigned int u16Width, short unsigned int u16Height, CameraPixelFormat_e eBitDepth, MS_BOOL bReverse);
int CameraIspCapturePicture(u32 nDevId, u32 nCh, CameraRawStoreNode_e eNode, void *pVirAddr, ss_miu_addr_t u64MiuAddr, MS_CAM_IMAGE_RESOLUTION *pstImageReso, u32 nBufSize);
long unsigned int IspGetRiuAddrBase(void);
u32 GetMiuSelBoundry(void);
const char *_GetIspRootPath(void);
static inline int ispmid_open(struct inode *inode, struct file *fp);
static int ispmid_release(struct inode *inode, struct file *fp);
static ssize_t ispmid_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t ispmid_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int ispmid_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static ssize_t ispmid_info_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ispmid_sclen_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ispmid_sclen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t ispmid_isproot_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ispmid_isproot_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int ispmid_create_attr_file(struct device *dev);
static int mstar_ispmid_probe(struct platform_device *pdev);
static int mstar_ispmid_remove(struct platform_device *pdev);
static int ispmid_suspend(struct platform_device *pdev, pm_message_t state);
static int ispmid_resume(struct platform_device *pdev);
int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);
int IspMid_Driver_Init(void);
void IspMid_Driver_Exit(void);

static int Major;
static dev_t dev_no;
static dev_t dev;

int ispsclttl = 0;
static char g_IspRoot[128];

module_param(ispsclttl, int, 0660);
MODULE_PARM_DESC(ispsclttl, "Conig SCL 1920x1080 to TTL 800x480 by script.");

CamFsFd fIsp_UT_Report_File;
char tIsp_UT_Report_Buf[256];

static inline void Convert12BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[0] << 4) + ((pInbuf[1] & 0x0F) << 12);
    pOutbuf[1] = (pInbuf[1] & 0xF0) + (pInbuf[2] << 8);
    pOutbuf[2] = (pInbuf[3] << 4) + ((pInbuf[4] & 0x0F) << 12);
    pOutbuf[3] = (pInbuf[4] & 0xF0) + (pInbuf[5] << 8);
    *pu32InSize = 6;
    *pu32OutSize = 4;
}

static inline void Convert10BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize)
{
    pOutbuf[0] = (pInbuf[0] << 6) + ((pInbuf[1] & 0x03) << 14);
    pOutbuf[1] = ((pInbuf[1] & 0xFC) << 4) + ((pInbuf[2] & 0x0F) << 12);
    pOutbuf[2] = ((pInbuf[2] & 0xF0) << 2) + ((pInbuf[3] & 0x3F) << 10);
    pOutbuf[3] = (pInbuf[3] & 0xC0) + (pInbuf[4] << 8);
    *pu32InSize = 5;
    *pu32OutSize = 4;
}

static inline void Convert8BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize)
{
    pOutbuf[0] = pInbuf[0] << 8;
    pOutbuf[1] = pInbuf[1] << 8;
    pOutbuf[2] = pInbuf[2] << 8;
    pOutbuf[3] = pInbuf[3] << 8;
    *pu32InSize = 4;
    *pu32OutSize = 4;
}

static inline void ConvertOneLineTo16Bits(unsigned char *pbufin, unsigned short *pbufout, unsigned long ulinbufsize, unsigned long uloutbufsize, unsigned short usbitwidth)
{
    unsigned long u32InSize, u32OutSize;
    unsigned long InCnt = 0;
    unsigned long OutCnt = 0;

    memset(pbufout, 0, uloutbufsize);

    while (InCnt < ulinbufsize && OutCnt < uloutbufsize)
    {
        if (usbitwidth == 12)
        {
            Convert12BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 10)
        {
            Convert10BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else if (usbitwidth == 8)
        {
            Convert8BitsTo16Bits(pbufin, pbufout, &u32InSize, &u32OutSize);
        }
        else
        {
            ISPMID_ERR("unsupport bit width:%d\n", usbitwidth);
            return;
        }

        pbufin += u32InSize;
        pbufout += u32OutSize;
        InCnt += u32InSize;
        OutCnt += u32OutSize;
    }
}

static inline void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned short u16Width, unsigned short u16Height, CameraPixelFormat_e eBitDepth, MS_BOOL bReverse)
{
    unsigned char *pbufin = pBufin;
    unsigned short *pbufout = pBufout;
    unsigned long buf_size_in, buf_size_out;
    unsigned long linecnt;
    unsigned short bitwidth;
    unsigned int read_offset = 0;
    unsigned int write_offset = 0;

    if (eBitDepth == eCameraPixelFormat_Bayer8BPP)
    {
        bitwidth = 8;
        buf_size_in = ((u16Width + 15) / 16) * 16;
    }
    else if (eBitDepth == eCameraPixelFormat_Bayer10BPP)
    {
        bitwidth = 10;
        buf_size_in = ((u16Width + 63) / 64) * 64 * 10 / 8;
    }
    else if (eBitDepth == eCameraPixelFormat_Bayer12BPP)
    {
        bitwidth = 12;
        buf_size_in = ((u16Width + 31) / 32) * 32 * 12 / 8;
    }
    else
    {
        ISPMID_ERR("Error! Don't need to convert image!!!eBitDepth = %d\n", eBitDepth);
        return;
    }

    buf_size_out = ((u16Width + 7) / 8) * 8;

    for (linecnt = 0; linecnt < u16Height; linecnt++)
    {
        ConvertOneLineTo16Bits(pbufin + read_offset, pbufout + write_offset, buf_size_in, buf_size_out, bitwidth);
        read_offset += buf_size_in;
        write_offset += buf_size_out;
    }
}

int CameraIspCapturePicture(u32 nDevId, u32 nCh, CameraRawStoreNode_e eNode, void *pVirAddr, ss_miu_addr_t u64MiuAddr, MS_CAM_IMAGE_RESOLUTION *pstImageReso, u32 nBufSize)
{
    MI_U32 u32IspImageCount = 0, u32Timeout = 100;
    MS_CAM_ISP_OUT_IMAGE stIspOutImage;
    MS_CAM_HDR_RAW_IMAGE stHdrRawImage;
    CameraPixelFormat_e ePrecision;
    void *pInBuf, *pOutBuf;

    if (eNode == eRawStoreNode_P1HEAD)
    {
        CameraOS_MutexLock(nDevId);
        stHdrRawImage.u32HdrRawEnable = 1;
        stHdrRawImage.u32HdrRawImageWidth = pstImageReso->u32image_width;
        stHdrRawImage.u32HdrRawImageHeight = pstImageReso->u32image_height;
        stHdrRawImage.u32HdrRawPixelDepth = pstImageReso->u32PixelDepth;
        stHdrRawImage.u32HdrRawNode = 1;
        if (stHdrRawImage.u32HdrRawPixelDepth == ISP_DATAPRECISION_16)
            stHdrRawImage.u64HdrRawPhysicalAddress = u64MiuAddr;
        else
            stHdrRawImage.u64HdrRawPhysicalAddress = u64MiuAddr + nBufSize;
        MS_CAM_CaptureHdrRawImage(nDevId, nCh, &stHdrRawImage);
        CameraOS_MutexUnlock(nDevId);

        do
        {
            CamOsMsSleep(10);
            CameraOS_MutexLock(nDevId);
            MS_CAM_GetIspOutImageCount(nDevId, nCh, &u32IspImageCount);
            CameraOS_MutexUnlock(nDevId);
        } while (u32IspImageCount < 2 && --u32Timeout);

        ISPMID_DBG("HDR Raw Image Count: %d, time: %d ms.\n", u32IspImageCount, (100 - u32Timeout) * 10);

        CameraOS_MutexLock(nDevId);
        stHdrRawImage.u32HdrRawEnable = 0;
        MS_CAM_CaptureHdrRawImage(nDevId, nCh, &stHdrRawImage);
        CameraOS_MutexUnlock(nDevId);

        if (stHdrRawImage.u32HdrRawPixelDepth != ISP_DATAPRECISION_16)
        {
            switch (stHdrRawImage.u32HdrRawPixelDepth)
            {
                case ISP_DATAPRECISION_8:
                    ePrecision = eCameraPixelFormat_Bayer8BPP;
                    break;
                case ISP_DATAPRECISION_10:
                    ePrecision = eCameraPixelFormat_Bayer10BPP;
                    break;
                case ISP_DATAPRECISION_12:
                    ePrecision = eCameraPixelFormat_Bayer12BPP;
                    break;
                default:
                    ePrecision = eCameraPixelFormat_Bayer16BPP;
                    break;
            }

            pInBuf = pVirAddr + nBufSize;
            pOutBuf = pVirAddr;
            ConvertRawImageTo16Bits(pInBuf, pOutBuf, stHdrRawImage.u32HdrRawImageWidth, stHdrRawImage.u32HdrRawImageHeight, ePrecision, 0);
        }
    }
    else
    {
        CameraOS_MutexLock(nDevId);
        stIspOutImage.u32enable = 1;
        stIspOutImage.u32image_width = pstImageReso->u32image_width;
        stIspOutImage.u32image_height = pstImageReso->u32image_height;
        stIspOutImage.u32Node = eNode;
        stIspOutImage.u64physical_address = u64MiuAddr;
        MS_CAM_EnableIspOutImage(nDevId, nCh, &stIspOutImage);
        CameraOS_MutexUnlock(nDevId);

        do
        {
            CamOsMsSleep(10);
            CameraOS_MutexLock(nDevId);
            MS_CAM_GetIspOutImageCount(nDevId, nCh, &u32IspImageCount);
            CameraOS_MutexUnlock(nDevId);
        } while (u32IspImageCount < 2 && --u32Timeout);

        ISPMID_DBG("IspOut/RawCapture[%d] Count: %d, time: %d ms\n", eNode, u32IspImageCount, (100 - u32Timeout) * 10);

        CameraOS_MutexLock(nDevId);
        stIspOutImage.u32enable = 0;
        MS_CAM_EnableIspOutImage(nDevId, nCh, &stIspOutImage);
        CameraOS_MutexUnlock(nDevId);
    }

    return 0;
}

static void __iomem *g_pIspRiuBase;

unsigned long IspGetRiuAddrBase(void)
{
    if (!g_pIspRiuBase)
        g_pIspRiuBase = ioremap(ISP_RIU_PHYS_BASE, ISP_RIU_MAP_SIZE);

    return (unsigned long)g_pIspRiuBase;
}

u32 GetMiuSelBoundry(void)
{
    return 0x80000000;
}

const char *_GetIspRootPath(void)
{
    return g_IspRoot;
}

static const struct of_device_id mstar_ispmid_of_match[] = {
    {.compatible = "sstar,ispmid"},
    {},
};

static struct platform_device *ispmid_device;
static struct platform_driver mstar_ispmid_driver = {
    .probe   = mstar_ispmid_probe,
    .remove  = mstar_ispmid_remove,
    .suspend = ispmid_suspend,
    .resume  = ispmid_resume,
    .driver =
        {
            .name           = "sstar-ispmid",
            .of_match_table = of_match_ptr(mstar_ispmid_of_match),
        },
};

struct file_operations ispmid_fops = {
    .owner          = THIS_MODULE,
    .read           = ispmid_fread,
    .write          = ispmid_fwrite,
    .unlocked_ioctl = ispmid_ioctl,
    .open           = ispmid_open,
    .release        = ispmid_release,
};

static inline int ispmid_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int ispmid_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t ispmid_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static int _ispmid_check_ch(u32 nDevId, u32 nCh, int bNeedData)
{
    if (nDevId >= DEV_MAX_NUM || nCh >= CH_MAX_NUM || (bNeedData && !g_tIspMidHandler[nDevId].pChData[nCh]))
    {
        ISPMID_ERR("invalid device %d channel %d\n", nDevId, nCh);
        return -1;
    }

    return 0;
}

static ssize_t ispmid_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32] = "";
    char *k_buf;
    int param[6];

    memset(param, 0, sizeof(param));

    k_buf = vmalloc(size + 1);
    if (!k_buf)
        return -ENOMEM;

    if (copy_from_user(k_buf, buf, size) == 0)
    {
        k_buf[size] = '\0';
        sscanf(k_buf, "%31s", cmd);
        ISPMID_DBG("[%s] CMD : %s\n", __FUNCTION__, cmd);
    }
    else
    {
        ISPMID_ERR("[%s] copy user data failed!!!\n", __FUNCTION__);
        goto ISPMID_FWRITE_END;
    }

    if (strcmp(cmd, "open") == 0)
    {
        CameraOpen(eRealTimeModeNoHDR);
    }
    else if (strcmp(cmd, "close") == 0 || strcmp(cmd, "fpga_close") == 0)
    {
        CameraClose();
    }
    else if (strcmp(cmd, "fps") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraDebugSetSensorFPS(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "ctlflag") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(param[3], param[0], 0))
            goto ISPMID_FWRITE_END;
        CameraDebugSetControlFlag(param[3], param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "swch") == 0)
    {
        sscanf(k_buf, "%31s %d", cmd, &param[0]);
        if (_ispmid_check_ch(0, param[0], 0))
            goto ISPMID_FWRITE_END;
        CameraContextSwitch(0, param[0], 0, 0, 0);
    }
    else if (strcmp(cmd, "hdr_ring_cfg") == 0)
    {
        sscanf(k_buf, "%31s %d %d", cmd, &param[0], &param[1]);
        if (_ispmid_check_ch(param[0], 0, 0))
            goto ISPMID_FWRITE_END;
        if (param[1] <= 16)
            CameraIspSetHdrRingDivider(param[0], param[1]);
        CamOsPrintf("[hdr_mode=%d]\n", CameraIspGetHdrRingDivider(param[0]));
    }
    else if (strcmp(cmd, "pre_rot_cfg") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraIspSetRotParam(0, param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "isp_mload_read") == 0)
    {
        const u16 *pData;
        int n = 0;
        int id = param[2];
        int nNumData = param[1];
        int nDataWidthInBytes = param[0];
        int nIspCh = param[3];

        sscanf(k_buf, "%31s %d %d %d %d", cmd, &nDataWidthInBytes, &nNumData, &id, &nIspCh);

        ISPMID_DBG("isp_buf_read fmt=%dBytes, size=%d, id=%d, ch=%d\n", nDataWidthInBytes, nNumData, id, nIspCh);
        if (_ispmid_check_ch(0, 0, 1))
            goto ISPMID_FWRITE_END;
        pData = IspMLoadTableGet(CameraDebugGetMloadHandle(), id);
        if (pData)
        {
            for (n = 0; n < nNumData; n++)
            {
                switch (nDataWidthInBytes)
                {
                    case 2:
                        ISPMID_DBG("%d:0x%.4X\n", n, pData[0]);
                        pData += 1;
                        break;
                    case 4:
                        ISPMID_DBG("%d:0x%.4X,0x%.4X\n", n, pData[0], pData[1]);
                        pData += 2;
                        break;
                    case 6:
                    case 8:
                        ISPMID_DBG("%d:0x%.4X,0x%.4X,0x%.4X\n", n, pData[0], pData[1], pData[2]);
                        pData += 4;
                        break;
                }
            }
        }
    }
    else if (strcmp(cmd, "log_en") == 0)
    {
        sscanf(k_buf, "%31s %d %d", cmd, &param[0], &param[1]);
        IspLogSetEn(param[0], param[1]);
    }
    else if (strcmp(cmd, "log_ut_en") == 0)
    {
        sscanf(k_buf, "%31s %d", cmd, &param[0]);
        g_u32IspmidLogFlag = param[0];
    }
    else if (strcmp(cmd, "bayerid") == 0)
    {
        sscanf(k_buf, "%31s %d", cmd, &param[0]);
        g_u32IspmidBayerId = ((u32)param[0] < 4) ? param[0] : 0xFFFFFFFF;
        CamOsPrintf("[ISP] bayerid = 0x%d\n", g_u32IspmidBayerId);
    }
    else if (strcmp(cmd, "1stframes") == 0)
    {
        sscanf(k_buf, "%31s %d", cmd, &param[0]);
        g_u32Ispmid1stFrames = (param[0] >= 1 && param[0] <= 100) ? param[0] : 0xFFFFFFFF;
        CamOsPrintf("[ISP] 1stFrames = 0x%d\n", g_u32Ispmid1stFrames);
    }
    else if (strcmp(cmd, "isproot") == 0)
    {
        sscanf(k_buf, "%31s %127s", cmd, g_IspRoot);
        ISPMID_DBG("[ISP] Change isp root to %s\n", g_IspRoot);
    }
    else if (strcmp(cmd, "bypass_cus3a") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(param[3], param[0], 0))
            goto ISPMID_FWRITE_END;
        CameraIspSetCus3ABypass(param[3], param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "dbgae") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(param[0], param[1], 0))
            goto ISPMID_FWRITE_END;
        CameraDebugAE(param[0], param[1], param[2], param[3]);
    }
    else if (strcmp(cmd, "dbgawb") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(param[0], param[1], 0))
            goto ISPMID_FWRITE_END;
        CameraDebugAWB(param[0], param[1], param[2], param[3]);
    }
    else if (strcmp(cmd, "dbgaf") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraDebugAF(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "dbgiq") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(param[0], param[1], 0))
            goto ISPMID_FWRITE_END;
        CameraDebugIQ(param[0], param[1], param[2], param[3]);
    }
    else if (strcmp(cmd, "dbglevel") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(param[0], param[1], 0))
            goto ISPMID_FWRITE_END;
        CameraSetChDebugLevel(param[0], param[1], param[2], param[3]);
    }
    else if (strcmp(cmd, "vif_pat_on") == 0)
    {
        u32 nDevId;

        sscanf(k_buf, "%31s %d %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3], &param[4]);
        nDevId = (param[0] < DEV_MAX_NUM) ? param[0] : 0;
        CameraConfig_VIF_Pattern_Gen_Interface(nDevId, 1, param[2], param[3], param[4]);
    }
    else if (strcmp(cmd, "vif_pat_off") == 0)
    {
        u32 nDevId;

        sscanf(k_buf, "%31s %d %d", cmd, &param[0], &param[1]);
        nDevId = (param[0] < DEV_MAX_NUM) ? param[0] : 0;
        CameraConfig_VIF_Pattern_Gen_Interface(nDevId, 0, 0, 0, 0);
    }
    else if (strcmp(cmd, "vif_mask_on") == 0)
    {
        u32 nDevId, nCh;
        CameraMode_e eMode = eRealTimeModeNoHDR;

        sscanf(k_buf, "%31s %d %d", cmd, &param[0], &param[1]);
        nDevId = (param[0] < DEV_MAX_NUM) ? param[0] : 0;
        nCh = (param[1] < CH_MAX_NUM) ? param[1] : 0;
        if (g_tIspMidHandler[nDevId].pChData[nCh])
            eMode = g_tIspMidHandler[nDevId].pChData[nCh]->tIspAttr.eMode;
        CameraIsp_MaskVifInput(nDevId, eMode, nCh, 1);
    }
    else if (strcmp(cmd, "vif_mask_off") == 0)
    {
        u32 nDevId, nCh;
        CameraMode_e eMode = eRealTimeModeNoHDR;

        sscanf(k_buf, "%31s %d %d", cmd, &param[0], &param[1]);
        nDevId = (param[0] < DEV_MAX_NUM) ? param[0] : 0;
        nCh = (param[1] < CH_MAX_NUM) ? param[1] : 0;
        if (g_tIspMidHandler[nDevId].pChData[nCh])
            eMode = g_tIspMidHandler[nDevId].pChData[nCh]->tIspAttr.eMode;
        CameraIsp_MaskVifInput(nDevId, eMode, nCh, 0);
    }
    else if (strcmp(cmd, "skip_func") == 0)
    {
        sscanf(k_buf, "%31s %d", cmd, &param[0]);
        CamOsPrintf("\n[Isp Skip] 0x%x\n", param[0]);

        switch (param[0])
        {
            case 0x1:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_FUNC_SENSOR");
                break;
            case 0x2:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_FUNC_FRAME_PROC");
                break;
            case 0x4:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_ICP_ACK_TIE_ENABLE");
                break;
            case 0x8:
                CamOsPrintf("Cmd[%s]\n", "ISP_INFO_DBG_CMDQ_BUF");
                break;
            case 0x10:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_YUV2B");
                break;
            case 0x20:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_MI_ISP_ALGO_CMD");
                break;
            case 0x40:
                CamOsPrintf("Cmd[%s]\n", "ISP_UT_CHECK_MD5");
                break;
            case 0x80:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_ISP_CONFIG");
                break;
            case 0x100:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_3DNR_PV");
                break;
            case 0x200:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_DEF_3A");
                break;
            case 0x400:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_RDMA_BUF_ALOC");
                break;
            case 0x1000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_CMDQ_IDX");
                break;
            case 0x2000:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_NORMAL_BAYER");
                break;
            case 0x4000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_LOAD_IQ_FILE");
                break;
            case 0x8000:
                CamOsPrintf("Cmd[%s]\n", "ISP_SKIP_VIP_STATS");
                break;
            case 0x40000:
                CamOsPrintf("Cmd[%s]\n", "ISP_FORCE_BAYER_3A");
                break;
            default:
                CamOsPrintf("Cmd[%s]\n", "Unkonwn");
                break;
        }

        if (param[0] == 0)
            g_nIspSkipFuncFlag = param[0];
        else
            g_nIspSkipFuncFlag |= param[0];
    }
    else if (strcmp(cmd, "ae_gain") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        if (_ispmid_check_ch(0, param[0], 1))
            goto ISPMID_FWRITE_END;

        if (param[1] == 0)
            param[1] = 1024;
        g_tIspMidHandler[0].pChData[param[0]]->tAe.tAeOutput.SensorGain = param[1];

        if (param[2] == 0)
            param[2] = 1024;
        g_tIspMidHandler[0].pChData[param[0]]->tAe.tAeOutput.IspGain = param[2];

        if (param[3] == 0)
            param[3] = -81920;
        g_tIspMidHandler[0].pChData[param[0]]->tAe.tAeOutput.i4BVx16384 = param[3];

        CamOsPrintf("\n------> SensorGain=%d, IspGain=%d, i4BVx16384=%d.-", g_tIspMidHandler[0].pChData[param[0]]->tAe.tAeOutput.SensorGain,
                    g_tIspMidHandler[0].pChData[param[0]]->tAe.tAeOutput.IspGain, g_tIspMidHandler[0].pChData[param[0]]->tAe.tAeOutput.i4BVx16384);
    }
    else if (strcmp(cmd, "awb_gain") == 0)
    {
        sscanf(k_buf, "%31s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        if (_ispmid_check_ch(0, param[0], 1))
            goto ISPMID_FWRITE_END;

        if (param[1] == 0)
            param[1] = 1024;
        g_tIspMidHandler[0].pChData[param[0]]->tAwb.tAwbOutput.tGain.nRgain = param[1];

        if (param[2] == 0)
            param[2] = 1024;
        g_tIspMidHandler[0].pChData[param[0]]->tAwb.tAwbOutput.tGain.nBgain = param[2];

        CamOsPrintf("\n------> RGain=%d, BGain=%d.-", g_tIspMidHandler[0].pChData[param[0]]->tAwb.tAwbOutput.tGain.nRgain,
                    g_tIspMidHandler[0].pChData[param[0]]->tAwb.tAwbOutput.tGain.nBgain);
    }
    else if (strcmp(cmd, "dump_data") == 0)
    {
        ss_phys_addr_t nPhysAddr = 0;
        void *pVirtAddr;
        ss_miu_addr_t nMiuAddr = 0;
        u32 nCopySize, nCh, nDevId;
        CamFsFd fIsp_Bin_File = NULL;
        u32 nBufType;
        char stFileName[64];

        sscanf(k_buf, "%31s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        nDevId = param[0];
        nCh = param[1];
        nBufType = param[2];

        if (_ispmid_check_ch(nDevId, nCh, 1))
            goto ISPMID_FWRITE_END;

        switch (nBufType)
        {
            case 0:
                strcpy(stFileName, "IspAeData.bin");
                nCopySize = CUS_AE_STAT_DUMP_SIZE;
                break;
            case 1:
                strcpy(stFileName, "IspAwbData.bin");
                nCopySize = CUS_AWB_STAT_DUMP_SIZE;
                break;
            case 2:
                strcpy(stFileName, "IspHistData.bin");
                nCopySize = CUS_HIST_STAT_DUMP_SIZE;
                break;
            case 3:
                nCopySize = g_tIspMidHandler[nDevId].pChData[nCh]->t3dnr_ref_buf[0].nBufSize;
                strcpy(stFileName, "Isp3dnrRefData.bin");
                break;
            case 4:
                nCopySize = g_tIspMidHandler[nDevId].pChData[nCh]->t3dnr_hist_buf[0].nBufSize;
                strcpy(stFileName, "Isp3dnrHistData.bin");
                break;
            case 5:
                nCopySize = g_tIspMidHandler[nDevId].pChData[nCh]->t3dnr_motion_buf[0].nBufSize / 2;
                strcpy(stFileName, "IspMotionData.bin");
                break;
            case 6:
                nCopySize = g_tIspMidHandler[nDevId].pChData[nCh]->tIspWdrBuf.nBufSize;
                strcpy(stFileName, "IspWdrBigData.bin");
                break;
            case 7:
                nCopySize = g_tIspMidHandler[nDevId].pChData[nCh]->tIspWdrSmaBuf.nBufSize;
                strcpy(stFileName, "IspWdrSmallData.bin");
                break;
            default:
                ISPMID_ERR("[dump_data] Invalid Buffer type!!!! BufType = %d\n", nBufType);
                goto ISPMID_FWRITE_END;
        }

        if (CameraAllocDmaBuffer(nDevId, NULL, "isp_dump_data", nCopySize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) != 0)
            goto ISPMID_FWRITE_END;

        CameraCapture3AStatistic(nDevId, nCh, nBufType, pVirtAddr);

        CamFsOpen(&fIsp_Bin_File, stFileName, O_RDWR | O_CREAT | O_SYNC, 0644);
        if (fIsp_Bin_File)
        {
            if (pVirtAddr)
                CamFsWrite(fIsp_Bin_File, pVirtAddr, nCopySize);
            CamFsClose(fIsp_Bin_File);
            CamOsPrintf("[isp_dump_data][%d][%d][%d] Done...\n", nDevId, nCh, nBufType);
        }

        if (CameraFreeDmaBuffer(nDevId, nMiuAddr, pVirtAddr, nCopySize) != 0)
            ISPMID_ERR("[isp_dump_data] Release Memory Fail!!\n");
    }
    else if (strcmp(cmd, "isp_capture") == 0)
    {
        ss_phys_addr_t nPhysAddr = 0;
        void *pVirtAddr;
        ss_miu_addr_t nMiuAddr = 0;
        u32 u32BufSize, nCh, nDevId;
        CamFsFd fIsp_Bin_File = NULL;
        u32 u32Node;
        char stFileName[64];
        MS_CAM_IMAGE_RESOLUTION stImgReso;
        CameraRawStoreNode_e eNode;
        u32 u32TmpBufSize = 0;

        sscanf(k_buf, "%31s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        nDevId = param[0];
        nCh = param[1];
        u32Node = param[2];

        if (_ispmid_check_ch(nDevId, nCh, 1))
            goto ISPMID_FWRITE_END;

        if (u32Node == 0)
        {
            strcpy(stFileName, "CaptureIspOutYUYV.raw");
            eNode = eRawStoreNode_ISPOUT;
        }
        else if (u32Node == 1)
        {
            strcpy(stFileName, "CaptureIspPipe0Bayer16.raw");
            eNode = eRawStoreNode_P0TAIL;
        }
        else if (u32Node == 2)
        {
            strcpy(stFileName, "CaptureIspHdrPipe1Bayer16.raw");
            eNode = eRawStoreNode_P1HEAD;
        }
        else
        {
            ISPMID_ERR("[isp_capture] Invalid Node!!!! Node = %d\n", u32Node);
            goto ISPMID_FWRITE_END;
        }

        CameraOS_MutexLock(nDevId);
        stImgReso.u32Node = eNode;
        MS_CAM_GetImageResolution(nDevId, nCh, &stImgReso);
        CameraOS_MutexUnlock(nDevId);

        ISPMID_DBG("GetImageResolution (%d, %d), depth=%d, eNode = %d\n", stImgReso.u32image_width, stImgReso.u32image_height, stImgReso.u32PixelDepth, eNode);

        stImgReso.u32image_width = ALIGN(stImgReso.u32image_width, 4);
        u32BufSize = ALIGN(stImgReso.u32image_width, 8) * stImgReso.u32image_height * 2;
        if (eNode == eRawStoreNode_P1HEAD)
            u32TmpBufSize = ALIGN(stImgReso.u32image_width, 32) * 12 / 8 * stImgReso.u32image_height;

        ISPMID_DBG("Buf Sise = %d\n", u32BufSize);

        if (CameraAllocDmaBuffer(nDevId, NULL, "isp_capture_data", u32BufSize + u32TmpBufSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) != 0)
            goto ISPMID_FWRITE_END;

        CameraIspCapturePicture(nDevId, nCh, eNode, pVirtAddr, nMiuAddr, &stImgReso, u32BufSize);

        CamFsOpen(&fIsp_Bin_File, stFileName, O_RDWR | O_CREAT | O_SYNC, 0644);
        if (fIsp_Bin_File)
        {
            if (pVirtAddr)
                CamFsWrite(fIsp_Bin_File, pVirtAddr, u32BufSize);
            CamFsClose(fIsp_Bin_File);
            CamOsPrintf("[isp_dump_data][%d][%d][Node %d] Done...\n", nDevId, nCh, u32Node);
        }

        if (CameraFreeDmaBuffer(nDevId, nMiuAddr, pVirtAddr, u32BufSize + u32TmpBufSize) != 0)
            ISPMID_ERR("[isp_dump_data] Release Memory Fail!!\n");
    }
    else if (strcmp(cmd, "dbgcus3a") == 0)
    {
        u32 _dev = 0;
        u32 _ch = 0;
        u32 _ctl_id = 0;

        sscanf(k_buf, "%31s %u %u %u %u", cmd, &_dev, &_ch, &_ctl_id, &param[0]);
        ISPMID_DBG("cus3adbg %u %u %u %u", _dev, _ch, _ctl_id, param[0]);
        if (_ispmid_check_ch(_dev, 0, 0))
            goto ISPMID_FWRITE_END;
        IspmidDebugEvent(_dev, _ch, _ctl_id, param[0]);
    }
    else
    {
        ISPMID_ERR("Invalid command %s!!\n", cmd);
    }

ISPMID_FWRITE_END:
    if (k_buf)
        vfree(k_buf);

    return size;
}

static long int ispmid_ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    int ret = 0;

    return ret;
}

static ssize_t ispmid_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CameraDebugShowInfo(0, str, end - str);

    return (str - buf);
}

DEVICE_ATTR(ispmid_info, 0444, ispmid_info_show, NULL);

static ssize_t ispmid_sclen_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    str += CamOsSnprintf(str, PAGE_SIZE, "ispsclttl = %d\n", ispsclttl);

    return (str - buf);
}

static ssize_t ispmid_sclen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t assigned_value;

    assigned_value = simple_strtoul(str, &end, 10);
    ispsclttl = assigned_value ? 1 : 0;
    CameraSetSCL2TTL(ispsclttl);
    ISPMID_DBG("[ispmid_sclen_store] ispsclttl = %d\n", ispsclttl);

    return count;
}

DEVICE_ATTR(ispmid_sclen, 0600, ispmid_sclen_show, ispmid_sclen_store);

static ssize_t ispmid_isproot_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    str += CamOsSnprintf(str, PAGE_SIZE, "%s", g_IspRoot);

    return (str - buf);
}

static ssize_t ispmid_isproot_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    int n;

    strscpy(g_IspRoot, buf, sizeof(g_IspRoot));

    for (n = 0; n < sizeof(g_IspRoot); n++)
    {
        if (g_IspRoot[n] == '\0')
            break;

        if (g_IspRoot[n] == '\n' || g_IspRoot[n] == '\r')
        {
            g_IspRoot[n] = '\0';
            break;
        }
    }

    ISPMID_DBG("set isp root: %s\n", g_IspRoot);

    return count;
}

DEVICE_ATTR(isproot, 0600, ispmid_isproot_show, ispmid_isproot_store);

int ispmid_create_attr_file(struct device *dev)
{
    int error = -EINVAL;

    if (dev != NULL)
    {
        error = CamDeviceCreateFile(dev, &dev_attr_ispmid_info);
        error = CamDeviceCreateFile(dev, &dev_attr_ispmid_sclen);
        error = CamDeviceCreateFile(dev, &dev_attr_isproot);
    }

    return error;
}

static int mstar_ispmid_probe(struct platform_device *pdev)
{
    int err = 0;
    int ret;
    ispmid_data *ispmid;

    ispmid = kzalloc(sizeof(ispmid_data), GFP_KERNEL);
    pdev->dev.platform_data = ispmid;

    ispmid->ispmid_dev.minor = MISC_DYNAMIC_MINOR;
    ispmid->ispmid_dev.name = "ispmid";
    ispmid->ispmid_dev.fops = &ispmid_fops;
    ispmid->ispmid_dev.parent = &pdev->dev;
    ret = misc_register(&ispmid->ispmid_dev);

    AddFeNode();
    AddCusApiNode();

    err = alloc_chrdev_region(&dev_no, 0, 1, "ispmid0");
    if (err < 0)
    {
        ISPMID_ERR("ispmid major number allocation is failed\n");
    }

    Major = MAJOR(dev_no);
    dev = MKDEV(Major, 0);
    ispmid->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, dev, NULL, "ispmid0");
    CamSysfsCreateLink(&pdev->dev.parent->kobj, &ispmid->sysfs_dev->kobj, "ispmid0");
    pdev->dev.platform_data = ispmid;
    ispmid->sysfs_dev->platform_data = ispmid;

    ispmid_create_attr_file(ispmid->sysfs_dev);

    ISPMID_INFO(KERN_WARNING "ispsclttl:%d\n", ispsclttl);
    CameraSetSCL2TTL(ispsclttl);

    return 0;
}

static int mstar_ispmid_remove(struct platform_device *pdev)
{
    ispmid_data *ispmid = dev_get_platdata(&pdev->dev);

    misc_deregister(&ispmid->ispmid_dev);
    CamSysfsDeleteLink(&pdev->dev.parent->kobj, &ispmid->sysfs_dev->kobj, "ispmid0");
    CamDeviceDestroy(msys_get_sysfs_class(), dev);
    unregister_chrdev_region(dev, 1);
    kfree(ispmid);
    RemoveCusApiNode();
    RemoveFeNode();

    return 0;
}

static int ispmid_suspend(struct platform_device *pdev, pm_message_t state)
{
    if (!pdev)
        return -EINVAL;

    return 0;
}

static int ispmid_resume(struct platform_device *pdev)
{
    if (!pdev)
        return -EINVAL;

    return 0;
}

int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize)
{
    int nRet = 0;
    char szFileName[64];
    CamFsFd fIsp_Bin_File = NULL;

    ISPMID_INFO(KERN_WARNING "[%s] isp root is %s, nCh = %d\n", __FUNCTION__, g_IspRoot, nCh);
    sprintf(szFileName, "%s/iqfile%d.bin", g_IspRoot, nCh);
    CamFsOpen(&fIsp_Bin_File, szFileName, O_RDONLY, 0);
    if (fIsp_Bin_File)
    {
        nRet = CamFsRead(fIsp_Bin_File, pBuf, nBufSize);
        CamFsClose(fIsp_Bin_File);
    }

    return nRet;
}

int __init IspMid_Driver_Init(void)
{
    int ret;

    ISPMID_INFO(KERN_WARNING "[%s]\n", __FUNCTION__);

    IspMidEarlyInit();

    strcpy(g_IspRoot, "/config/iqfile");
    ret = CamPlatformDriverRegister(&mstar_ispmid_driver);
    if (ret)
    {
        ISPMID_ERR("[%s] Driver register fail !!!\n", __FUNCTION__);
    }

    return ret;
}

void __exit IspMid_Driver_Exit(void)
{
    CameraFinalRelease();
    CamPlatformDriverUnregister(&mstar_ispmid_driver);
    if (g_pIspRiuBase)
    {
        iounmap(g_pIspRiuBase);
        g_pIspRiuBase = NULL;
    }
    ISPMID_INFO(KERN_WARNING "[%s]\n", __FUNCTION__);
}

EXPORT_SYMBOL(CameraOpen);
EXPORT_SYMBOL(CameraClose);
EXPORT_SYMBOL(CameraRawFetch);
EXPORT_SYMBOL(CameraRawFetchTrigger);
EXPORT_SYMBOL(CameraRawStore);
EXPORT_SYMBOL(MhalCameraOpen);
EXPORT_SYMBOL(CameraIsp_SetNextFramePTS);
EXPORT_SYMBOL(CameraIspAssignMetadataBuffer);
EXPORT_SYMBOL(CameraIspEnableIrq);
EXPORT_SYMBOL(CameraIspCheckIrq);
EXPORT_SYMBOL(CameraIsp_GetIrqNum);
EXPORT_SYMBOL(CameraInit);
EXPORT_SYMBOL(CameraDeInit);
EXPORT_SYMBOL(CameraIspConfigAckTie1);

EXPORT_SYMBOL(g_tIspMidHandler);
