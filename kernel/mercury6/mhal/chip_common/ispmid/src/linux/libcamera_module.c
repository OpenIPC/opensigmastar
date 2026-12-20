#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/device.h>
#include <linux/of.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/ispmid_io.h"
#include "../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../ispalgo/hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../../ispalgo/hal/mercury6/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../isp/hal/mercury6/pub/hal_isp_af.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"
#include "../../../ispscl/common/drv_ispscl_general.h"
#include "../../../ispscl/drv/pub/drv_ispscl.h"
#include "cam_fs_wrapper.h"

void IspMidEarlyInit(void);
void CameraFinalRelease(void);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
u8 IspMid_IsFrameMode(CameraMode_e eMode);
int CameraAllocDmaBuffer(void *ptMemAlloc, char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pVirtAddr, u32 *pMiuAddr, u8 bCache);
int CameraISP_ImageStoreEnable(u32 u32Channel, u32 u32Enable, u32 u32PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node);
int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
u8 CameraIsp_MaskVifInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
void CameraConfig_VIF_Pattern_Gen_Interface(MS_BOOL bVifPatModeEn, u32 u32Width, u32 u32Height);
unsigned int DrvIsp_GetIrqsCnt(unsigned int nId);
int CameraIsp_CaptureRawImage(u32 u32nChannel, u32 u32Pipe, u32 u32PhysicalAddress);
void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask);
void CameraIspCmdqBufffer_IndexMode_Dump(u32 uSerialCh);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);

extern MHAL_CMDQ_Mmap_Info_t gCmdqTestMmapInfo;

typedef enum
{
    E_ISP_INIT_DEINIT = 0,
    E_ISP_INIT_BY_CREATE = 1,
    E_ISP_INIT_TYPE = 2,
} DrvIspInitType_e;

typedef struct
{
    struct miscdevice ispmid_dev;
    struct device *sysfs_dev;
} ispmid_data;

u32 IspGetRiuAddrBase(void);
u32 GetMiuSelBoundry(void);
const char *_GetIspRootPath(void);
static inline int ispmid_open(struct inode *inode, struct file *fp);
static int ispmid_release(struct inode *inode, struct file *fp);
static ssize_t ispmid_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t ispmid_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
void CameraCmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
void CameraCmdqReleaseBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);
inline int CameraCmdqGetVpeCmdqService(void);
inline void CameraCmdqReleaseVpeCmdqService(void);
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
struct file *OpenFile(char *path, int flag, int mode);
int ReadFile(struct file *fp, char *buf, int readlen);
int WriteFile(struct file *fp, char *buf, int writelen);
int CloseFile(struct file *fp);
int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);
int IspMid_Driver_Init(void);
void IspMid_Driver_Exit(void);

static int Major;
static dev_t dev_no;
static dev_t dev;

int ispsclttl = 0;
static char g_IspRoot[128];

module_param(ispsclttl, int, 0660);

CameraOpenAttr_t g_tIspFpgaOpenAttr;
CamFsFd fIsp_UT_Report_File;
char tIsp_UT_Report_Buf[128];

u32 IspGetRiuAddrBase(void)
{
    return 0xFD000000;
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

static ssize_t ispmid_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32];
    char *k_buf;
    int param[4];

    memset(param, 0, sizeof(param));

    k_buf = vmalloc(size);

    if (copy_from_user(k_buf, buf, size) == 0)
    {
        sscanf(k_buf, "%s", cmd);
        ISPMID_DBG("[%s] CMD : %s\n", __FUNCTION__, cmd);
    }
    else
    {
        ISPMID_ERR("[%s] copy user data failed!!!\n", __FUNCTION__);
        goto ISPMID_FWRITE_END;
    }

    if (strcmp(cmd, "openex") == 0)
    {
        CameraOpenAttr_t tCtrl;

        memset(&tCtrl, 0, sizeof(tCtrl));
        tCtrl.nCropWidth = 1920;
        tCtrl.nCropHeight = 1080;
        tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
        tCtrl.nOutCropWidth = 1920;
        tCtrl.nOutCropHeight = 1080;
        tCtrl.nOutWidth = 1920;
        tCtrl.nOutHeight = 1080;
        MhalCameraOpen(&tCtrl);
    }
    else if (strcmp(cmd, "open") == 0)
    {
        CameraOpen(eRealTimeModeNoHDR);
    }
    else if (strcmp(cmd, "close") == 0 || strcmp(cmd, "fpga_close") == 0)
    {
        CameraClose();
    }
    else if (strcmp(cmd, "fps") == 0)
    {
        sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);
        CameraDebugSetSensorFPS(param[0], param[1]);
    }
    else if (strcmp(cmd, "ctlflag") == 0)
    {
        sscanf(k_buf, "%s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraDebugSetControlFlag(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "swch") == 0)
    {
        sscanf(k_buf, "%s %d", cmd, &param[0]);
        CameraContextSwitch(param[0], 0);
    }
    else if (strcmp(cmd, "isp_mload_read") == 0)
    {
        const u16 *pData;
        int n = 0;
        int id = param[2];
        int nNumData = param[1];
        int nDataWidthInBytes = param[0];
        int nIspCh = param[3];

        sscanf(k_buf, "%s %d %d %d %d", cmd, &nDataWidthInBytes, &nNumData, &id, &nIspCh);

        ISPMID_DBG("isp_buf_read fmt=%dBytes, size=%d, id=%d, ch=%d\n", nDataWidthInBytes, nNumData, id, nIspCh);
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
        sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);
        IspLogSetEn(param[0], param[1]);
    }
    else if (strcmp(cmd, "isproot") == 0)
    {
        sscanf(k_buf, "%s %s", cmd, g_IspRoot);
        ISPMID_DBG("[ISP] Change isp root to %s\n", g_IspRoot);
    }
    else if (strcmp(cmd, "bypass_cus3a") == 0)
    {
        sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);
        CameraIspSetCus3ABypass(param[0], param[1]);
    }
    else if (strcmp(cmd, "dbgae") == 0)
    {
        sscanf(k_buf, "%s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraDebugAE(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "dbgawb") == 0)
    {
        sscanf(k_buf, "%s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraDebugAWB(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "dbgaf") == 0)
    {
        sscanf(k_buf, "%s %d %d %d", cmd, &param[0], &param[1], &param[2]);
        CameraDebugAF(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "dbgiq") == 0)
    {
        sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);
        CameraDebugIQ(param[0], param[1], param[2]);
    }
    else if (strcmp(cmd, "cmdq") == 0)
    {
        ISPMID_DBG("MHAL_CMDQ_InitCmdqMmapInfo\n");
        memset(&gCmdqTestMmapInfo, 0, sizeof(gCmdqTestMmapInfo));
        CameraCmdqAllocateBuffer(&gCmdqTestMmapInfo);
        if (MHAL_CMDQ_InitCmdqMmapInfo(&gCmdqTestMmapInfo) == 0)
        {
            CamOsPrintf("\n[MHAL_CMDQ_InitCmdqMmapInfo] SUCCESS");
            CameraInit();
        }
    }
    else if (strcmp(cmd, "cmdq_id") == 0)
    {
        CameraInit();
    }
    else if (strcmp(cmd, "cmdq_riu_mode") == 0)
    {
        CameraChangeMhalCmdqIF(NULL, 0);
    }
    else if (strcmp(cmd, "cmdq_buf_mode") == 0)
    {
        CameraChangeMhalCmdqIF(NULL, 1);
    }
    else if (strcmp(cmd, "cmdq_ut") == 0)
    {
        IspMidRegWM(g_tIspMidHandler.pLocalMhalCmdQ, 0x1302, 0x68, 0x55AA, 0xFFFF);

        g_tIspMidHandler.pLocalMhalCmdQ->MHAL_CMDQ_KickOffCmdq(g_tIspMidHandler.pLocalMhalCmdQ);
    }
    else if (strcmp(cmd, "vif_pat_on") == 0 || strcmp(cmd, "fpga_vif") == 0)
    {
        sscanf(k_buf, "%s %d %d %d", cmd, &param[0], &param[1], &param[2]);

        CameraIsp_MaskVifInput(eRealTimeModeHDR, 0, 1);
        CameraConfig_VIF_Pattern_Gen_Interface(1, param[0], param[1]);
        if (param[2] == 0)
            CameraIsp_MaskVifInput(eRealTimeModeHDR, 0, 0);
    }
    else if (strcmp(cmd, "vif_pat_off") == 0)
    {
        CameraIsp_MaskVifInput(eRealTimeModeHDR, 0, 1);
        CameraConfig_VIF_Pattern_Gen_Interface(0, 0, 0);
        CameraIsp_MaskVifInput(eRealTimeModeHDR, 0, 0);
    }
    else if (strcmp(cmd, "vif_mask_on") == 0)
    {
        CameraIsp_MaskVifInput(eRealTimeModeHDR, 0, 1);
    }
    else if (strcmp(cmd, "vif_mask_off") == 0)
    {
        CameraIsp_MaskVifInput(eRealTimeModeHDR, 0, 0);
    }
    else if (strcmp(cmd, "skip_func") == 0)
    {
        sscanf(k_buf, "%s %d", cmd, &param[0]);
        CamOsPrintf("\n[Isp Skip] 0x%x\n", param[0]);

        if (param[0] == 0)
            g_nIspSkipFuncFlag = param[0];
        else
            g_nIspSkipFuncFlag |= param[0];
    }
    else if (strcmp(cmd, "ae_gain") == 0)
    {
        sscanf(k_buf, "%s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);

        if (param[1] == 0)
            param[1] = 1024;
        g_tIspMidHandler.pChData[param[0]]->tAe.tAeOutput.SensorGain = param[1];

        if (param[2] == 0)
            param[2] = 1024;
        g_tIspMidHandler.pChData[param[0]]->tAe.tAeOutput.IspGain = param[2];

        if (param[3] == 0)
            param[3] = -81920;
        g_tIspMidHandler.pChData[param[0]]->tAe.tAeOutput.i4BVx16384 = param[3];

        CamOsPrintf("\n------> SensorGain=%d, IspGain=%d, i4BVx16384=%d.-", g_tIspMidHandler.pChData[param[0]]->tAe.tAeOutput.SensorGain, g_tIspMidHandler.pChData[param[0]]->tAe.tAeOutput.IspGain, g_tIspMidHandler.pChData[param[0]]->tAe.tAeOutput.i4BVx16384);
    }
    else if (strcmp(cmd, "rdma_trigger") == 0)
    {
        sscanf(k_buf, "%s %d", cmd, &param[0]);
        CameraRawFetchTrigger(g_tIspMidHandler.nCurSerialCh, param[0] ? eRawFetchNode_P1HEAD : eRawFetchNode_P0HEAD);
    }
    else if (strcmp(cmd, "rdma_config") == 0)
    {
        sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);

        if (g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh])
        {
            CameraRawFetchCfg_t _tCtrl;

            memset(&_tCtrl, 0, sizeof(_tCtrl));

            switch (g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eIspDataPrecision)
            {
                case ISP_DATAPRECISION_8:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
                    ISPMID_DBG("HDR 8-bits\n");
                    break;
                case ISP_DATAPRECISION_10:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                    ISPMID_DBG("HDR 10-bits\n");
                    break;
                case ISP_DATAPRECISION_12:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                    ISPMID_DBG("HDR 12-bits\n");
                    break;
                default:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                    ISPMID_DBG("HDR 16-bits\n");
                    break;
            }

            _tCtrl.eBayerID = g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eSnrBayerID;
            _tCtrl.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
            _tCtrl.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
            _tCtrl.nPhysAddr = g_tIspMidHandler.tP1Buf.nMiuAddr;
            if (_tCtrl.ePixelFmt == eCameraPixelFormat_Bayer12BPP)
                _tCtrl.nPitch = g_tIspMidHandler.tP1Buf.nWidth;
            else
                _tCtrl.nPitch = g_tIspMidHandler.tP1Buf.nWidth * 2;
            _tCtrl.nStartX = 0;
            _tCtrl.nIsRawFetchAutoMode = (param[1] == 9) ? 1 : 0;
            _tCtrl.nIsRawFetchRingMode = 0;

            CameraRawFetch(g_tIspMidHandler.nCurSerialCh, param[0] ? eRawFetchNode_P1HEAD : eRawFetchNode_P0HEAD, &_tCtrl);
        }
    }
    else if (strcmp(cmd, "wdma_config") == 0)
    {
        sscanf(k_buf, "%s %d", cmd, &param[0]);

        if (g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh])
        {
            CameraRawStoreCfg_t _tCtrl;

            memset(&_tCtrl, 0, sizeof(_tCtrl));

            switch (g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eIspDataPrecision)
            {
                case ISP_DATAPRECISION_8:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
                    ISPMID_DBG("HDR 8-bits\n");
                    break;
                case ISP_DATAPRECISION_10:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                    ISPMID_DBG("HDR 10-bits\n");
                    break;
                case ISP_DATAPRECISION_12:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                    ISPMID_DBG("HDR 12-bits\n");
                    break;
                default:
                    _tCtrl.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                    ISPMID_DBG("HDR 16-bits\n");
                    break;
            }

            _tCtrl.eBayerID = g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eSnrBayerID;
            _tCtrl.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
            _tCtrl.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
            _tCtrl.nPhysAddr[0] = g_tIspMidHandler.tP1Buf.nMiuAddr;
            _tCtrl.nPhysAddr[1] = g_tIspMidHandler.tP1Buf.nMiuAddr;
            _tCtrl.nPitch[0] = _tCtrl.nWidth * 2;
            _tCtrl.nPitch[1] = _tCtrl.nWidth * 2;
            _tCtrl.nIsRawStoreAutoMode = 1;
            _tCtrl.nIsRawStoreRingMode = 0;
            _tCtrl.nWdmaPipeId = param[0];

            CameraRawStore(g_tIspMidHandler.nCurSerialCh, param[0] ? eRawStoreNode_WDMA_PIPE : eRawStoreNode_P0HEAD, &_tCtrl);
        }
    }
    else if (strcmp(cmd, "delay_100") == 0)
    {
        CamOsMsDelay(100);
    }
    else if (strcmp(cmd, "fpga_init") == 0)
    {
        memset(&g_tIspFpgaOpenAttr, 0, sizeof(g_tIspFpgaOpenAttr));
        sscanf(k_buf, "%s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);

        if (param[0] <= 3)
            g_tIspFpgaOpenAttr.nSerialCh = param[0];

        g_tIspFpgaOpenAttr.nCropWidth = (param[1] > 0 && param[1] <= 4208) ? param[1] : 1920;

        g_tIspFpgaOpenAttr.nCropHeight = (param[2] > 0 && param[2] <= 3048) ? param[2] : 1080;

        param[3] = (param[3] <= eFrameModeYUV) ? param[3] : eRealTimeModeNoHDR;

        CamOsPrintf("\nInit-> Ch=%d, Width=%d, Height=%d, eMode=%d", g_tIspFpgaOpenAttr.nSerialCh, g_tIspFpgaOpenAttr.nCropWidth, g_tIspFpgaOpenAttr.nCropHeight, param[3]);

        if (param[3] == eRealTimeModeYUV || param[3] == eFrameModeYUV)
            g_tIspFpgaOpenAttr.ePixelFmt = eCameraPixelFormat_YUYV;
        else
            g_tIspFpgaOpenAttr.ePixelFmt = eCameraPixelFormat_Bayer16BPP;

        g_tIspFpgaOpenAttr.eMode = param[3];

        if (param[3] == eRealTimeModeHDR || param[3] == eFrameModeHDR)
            g_tIspFpgaOpenAttr.eHdrType = eCameraHDRType_DOL;

        g_tIspFpgaOpenAttr.eYuvOrder = E_CAMERA_YUV422_UYVY;
        g_tIspFpgaOpenAttr.eBayerID = eCamerBayerID_RG;
        g_tIspFpgaOpenAttr.nCropX = 0;
        g_tIspFpgaOpenAttr.nCropY = 0;
        g_tIspFpgaOpenAttr.ptMemAlloc = NULL;
        g_tIspFpgaOpenAttr.nOutCropX = 0;
        g_tIspFpgaOpenAttr.nOutCropY = 0;
        g_tIspFpgaOpenAttr.nOutCropWidth = g_tIspFpgaOpenAttr.nCropWidth;
        g_tIspFpgaOpenAttr.nOutCropHeight = g_tIspFpgaOpenAttr.nCropHeight;
        g_tIspFpgaOpenAttr.nOutWidth = g_tIspFpgaOpenAttr.nCropWidth;
        g_tIspFpgaOpenAttr.nOutHeight = g_tIspFpgaOpenAttr.nCropHeight;
        g_tIspFpgaOpenAttr.nHdrBufAddrByMI = 0;
        g_tIspFpgaOpenAttr.n3DNRLevel = 0;
        g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_OFF;
        g_tIspFpgaOpenAttr.u8ForceIspSclAckEnable = 1;
    }
    else if (strcmp(cmd, "fpga_imi") == 0)
    {
        g_tIspFpgaOpenAttr.nHdrBufAddrByMI = 8;
        g_tIspFpgaOpenAttr.nEnIspHdrIMI = 1;
        g_tIspFpgaOpenAttr.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
    }
    else if (strcmp(cmd, "fpga_hdr") == 0)
    {
        g_tIspFpgaOpenAttr.eMode = eRealTimeModeHDR;
    }
    else if (strcmp(cmd, "fpga_tie1") == 0)
    {
        g_tIspFpgaOpenAttr.u8ForceIspSclAckEnable = 1;
    }
    else if (strcmp(cmd, "mhal_tie1") == 0)
    {
        sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);
        CamOsPrintf("\n[Mhal Tie1] Ch=%d, En=%d", param[0], param[1]);
        CameraIspConfigAckTie1(param[0], param[1]);
    }
    else if (strcmp(cmd, "fpga_3dnr") == 0)
    {
        g_tIspFpgaOpenAttr.n3DNRLevel = 2;
    }
    else if (strcmp(cmd, "fpga_rot") == 0)
    {
        sscanf(k_buf, "%s %d", cmd, &param[0]);
        g_tIspFpgaOpenAttr.n3DNRLevel = 1;

        if (param[0] == 90)
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_90;
        else if (param[0] == 180)
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_180;
        else if (param[0] == 270)
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_270;
        else if (param[0] == 360)
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_MIRROR;
        else if (param[0] == 720)
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_FLIP;
        else
            g_tIspFpgaOpenAttr.eRotationType = E_CAMERA_ROTATION_OFF;

        if (g_tIspFpgaOpenAttr.eRotationType == E_CAMERA_ROTATION_90 || g_tIspFpgaOpenAttr.eRotationType == E_CAMERA_ROTATION_270)
        {
            g_tIspFpgaOpenAttr.nOutWidth = g_tIspFpgaOpenAttr.nCropHeight;
            g_tIspFpgaOpenAttr.nOutHeight = g_tIspFpgaOpenAttr.nCropWidth;
        }
        else
        {
            g_tIspFpgaOpenAttr.nOutWidth = g_tIspFpgaOpenAttr.nCropWidth;
            g_tIspFpgaOpenAttr.nOutHeight = g_tIspFpgaOpenAttr.nCropHeight;
        }
    }
    else if (strcmp(cmd, "fpga_open") == 0)
    {
        if (g_tIspMidHandler.pChData[g_tIspFpgaOpenAttr.nSerialCh] == NULL)
        {
            if (MhalCameraOpen(&g_tIspFpgaOpenAttr) == 0)
                strcpy(tIsp_UT_Report_Buf, "Isp CameraOpen() Pipe PASS\n");
            else
                strcpy(tIsp_UT_Report_Buf, "Isp CameraOpen() Pipe FAIL\n");
        }
        else
        {
            g_tIspFpgaOpenAttr.ptMemAlloc = &g_tIspMidHandler.tMemAlloc;
        }
    }
    else if (strcmp(cmd, "frame_buf") == 0)
    {
        unsigned int nTempMode = g_tIspFpgaOpenAttr.eMode;

        g_tIspFpgaOpenAttr.eMode = eRealTimeModeHDR;
        g_tIspFpgaOpenAttr.nHdrBufAddrByMI = 0;

        if (CameraIsp_HdrPipeAllocateBuffer(0, &g_tIspFpgaOpenAttr, g_tIspMidHandler.pChData[0], &g_tIspMidHandler.pChData[0]->tIspAttr))
        {
            strcpy(tIsp_UT_Report_Buf, "ISP_FRAME_BUF FAIL\n");
            ISPMID_ERR("[%s] line: %d CameraIsp_HdrPipeAllocateBuffer Error!!!!!\n", __FUNCTION__, __LINE__);
        }
        else
        {
            strcpy(tIsp_UT_Report_Buf, "ISP_FRAME_BUF PASS\n");
            g_tIspFpgaOpenAttr.eMode = nTempMode;
            CamOsPrintf("\nHDR width=%d, height=%d, pitch=%d, precision=%d", g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, g_tIspMidHandler.tP1Buf.nPitch, g_tIspMidHandler.pChData[0]->tIspAttr.eIspDataPrecision);
            CamOsPrintf("\nHDR buffer vir=0x%x, miu=0x%x, phy=0x%x, size=%d", g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nMiuAddr, g_tIspMidHandler.tP1Buf.nPhysAddr, g_tIspMidHandler.tP1Buf.nBufSize);
        }
    }
    else if (strcmp(cmd, "fill_buf") == 0)
    {
        CamFsFd fIsp_Bin_File = NULL;
        char stFileName[32];

        sscanf(k_buf, "%s %s", cmd, stFileName);

        if (stFileName[0] == 0)
            strcpy(stFileName, "isp_wdma_raw.bin");

        CamOsPrintf("\n[fill_buf] to open file: %s ...\n", stFileName);

        CamFsOpen(&fIsp_Bin_File, stFileName, O_RDONLY, 0);

        if (fIsp_Bin_File)
        {
            CamFsRead(fIsp_Bin_File, (void *)g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nBufSize);
            CamFsClose(fIsp_Bin_File);
            CamOsPrintf("\n....... load file done ~~~");
        }
        else
        {
            CamOsPrintf("\n....... open file FAIL !!!");
        }
    }
    else if (strcmp(cmd, "save_raw") == 0)
    {
        CamFsFd fIsp_Bin_File = NULL;

        CamFsOpen(&fIsp_Bin_File, "IspWdmaRaw.Bin", O_RDWR | O_CREAT, 0);

        if (fIsp_Bin_File)
        {
            if (g_tIspMidHandler.tP1Buf.nVirt)
                CamFsWrite(fIsp_Bin_File, (void *)g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nBufSize);

            CamFsClose(fIsp_Bin_File);
            CamOsPrintf("\n[save_raw] Done...\n");
        }
    }
    else if (strcmp(cmd, "isp_raw") == 0)
    {
        u32 nPhysAddr = 0;
        u32 nVirtAddr = 0;
        u32 nMiuAddr = 0;

        if (CameraAllocDmaBuffer(g_tIspFpgaOpenAttr.ptMemAlloc, "isp_raw", g_tIspFpgaOpenAttr.nOutWidth * g_tIspFpgaOpenAttr.nOutHeight * 4, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == 0)
        {
            CamOsPrintf("\nIsp RAW: Phs:0x%x, Virt:0x%x, Miu:0x%x\n", nPhysAddr, nVirtAddr, nMiuAddr);

            g_tIspFpgaOpenAttr.nHdrBufAddrByMI = nVirtAddr;

            sscanf(k_buf, "%s %d", cmd, &param[0]);

            CamOsPrintf("CameraIsp_CaptureRawImage Pipe: %d Start...\n", param[0]);

            CameraIsp_CaptureRawImage(0, param[0] ? 1 : 0, nMiuAddr);
        }
    }
    else if (strcmp(cmd, "isp_dma") == 0)
    {
        u32 nPhysAddr = 0;
        u32 nVirtAddr = 0;
        u32 nMiuAddr = 0;
        u32 nNode;

        sscanf(k_buf, "%s %d", cmd, &param[0]);

        if (param[0])
        {
            CameraIsp_MaskVifInput(g_tIspFpgaOpenAttr.eMode, 0, 1);
            CamOsMsDelay(50);
        }

        if (CameraAllocDmaBuffer(g_tIspFpgaOpenAttr.ptMemAlloc, "isp_dma", g_tIspFpgaOpenAttr.nOutWidth * g_tIspFpgaOpenAttr.nOutHeight * 2, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == 0)
        {
            CamOsPrintf("Isp Dma: Phs:0x%x, Virt:0x%x, Miu:0x%x, OutW=%d, OutH=%d", nPhysAddr, nVirtAddr, nMiuAddr, g_tIspFpgaOpenAttr.nOutWidth, g_tIspFpgaOpenAttr.nOutHeight);

            g_tIspFpgaOpenAttr.nHdrBufAddrByMI = nVirtAddr;

            nNode = (g_tIspFpgaOpenAttr.nSerialCh == 2) ? eRawStoreNode_ISP1OUT : eRawStoreNode_ISPOUT;

            CameraISP_ImageStoreEnable(g_tIspFpgaOpenAttr.nSerialCh, 1, nMiuAddr, g_tIspFpgaOpenAttr.nOutWidth, g_tIspFpgaOpenAttr.nOutHeight, nNode);
        }

        if (param[0])
            CameraIsp_MaskVifInput(g_tIspFpgaOpenAttr.eMode, 0, 0);
    }
    else if (strcmp(cmd, "isp_dma_crop") == 0)
    {
        u32 nPhysAddr = 0;
        u32 nVirtAddr = 0;
        u32 nMiuAddr = 0;

        if (CameraAllocDmaBuffer(g_tIspFpgaOpenAttr.ptMemAlloc, "Isp_dma", g_tIspFpgaOpenAttr.nOutWidth * g_tIspFpgaOpenAttr.nOutHeight * 2, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == 0)
        {
            CamOsPrintf("Isp Dma: Phs:0x%x, Virt:0x%x, Miu:0x%x", nPhysAddr, nVirtAddr, nMiuAddr);

            g_tIspFpgaOpenAttr.nHdrBufAddrByMI = nVirtAddr;

            CameraISP_ImageStoreEnable(0, 1, nMiuAddr, 800, 480, eRawStoreNode_ISPOUT_CROP);
        }
    }
    else if (strcmp(cmd, "save_dma") == 0)
    {
        CamFsFd fIsp_Bin_File = NULL;

        if (g_tIspFpgaOpenAttr.eRotationType == E_CAMERA_ROTATION_90 || g_tIspFpgaOpenAttr.eRotationType == E_CAMERA_ROTATION_270)
            CamFsOpen(&fIsp_Bin_File, "IspOutput_ROT.Bin", O_RDWR | O_CREAT, 0);
        else
            CamFsOpen(&fIsp_Bin_File, "IspOutput.Bin", O_RDWR | O_CREAT, 0);

        if (fIsp_Bin_File)
        {
            if (g_tIspFpgaOpenAttr.nHdrBufAddrByMI)
                CamFsWrite(fIsp_Bin_File, (void *)g_tIspFpgaOpenAttr.nHdrBufAddrByMI, g_tIspFpgaOpenAttr.nOutWidth * g_tIspFpgaOpenAttr.nOutHeight * 2);

            CamFsClose(fIsp_Bin_File);
            CamOsPrintf("\n[save_dma] Done...\n");
        }
    }
    else if (strcmp(cmd, "auto_ut_file_open") == 0)
    {
        if (fIsp_UT_Report_File == NULL)
            CamFsOpen(&fIsp_UT_Report_File, "unittest.report", O_RDWR | O_CREAT, 0);
    }
    else if (strcmp(cmd, "auto_ut_file_close") == 0)
    {
        CamFsClose(fIsp_UT_Report_File);
        fIsp_UT_Report_File = NULL;
    }
    else if (strcmp(cmd, "fpga_check_frame_start") == 0)
    {
        int i;

        for (i = 0; i < 9; i++)
        {
            switch (i)
            {
                case 0:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "AE_DONE", DrvIsp_GetIrqsCnt(0), DrvIsp_GetIrqsCnt(0) ? "PASS" : "FAIL");
                    break;
                case 1:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "AWB_DONE", DrvIsp_GetIrqsCnt(1), DrvIsp_GetIrqsCnt(1) ? "PASS" : "FAIL");
                    break;
                case 2:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "AWB_ROW_DONE", DrvIsp_GetIrqsCnt(2), DrvIsp_GetIrqsCnt(2) ? "PASS" : "FAIL");
                    break;
                case 3:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "AF_DONE", DrvIsp_GetIrqsCnt(3), DrvIsp_GetIrqsCnt(3) ? "PASS" : "FAIL");
                    break;
                case 4:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "MENULOAD_DONE", DrvIsp_GetIrqsCnt(4), DrvIsp_GetIrqsCnt(4) ? "PASS" : "FAIL");
                    break;
                case 5:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "ISPIF_VSYNC", DrvIsp_GetIrqsCnt(5), DrvIsp_GetIrqsCnt(5) ? "PASS" : "FAIL");
                    break;
                case 6:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "SW_INT_OUTPUT_DONE", DrvIsp_GetIrqsCnt(6), DrvIsp_GetIrqsCnt(6) ? "PASS" : "FAIL");
                    break;
                case 7:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "AE_WIN0_DONE", DrvIsp_GetIrqsCnt(7), DrvIsp_GetIrqsCnt(7) ? "PASS" : "FAIL");
                    break;
                case 8:
                    sprintf(tIsp_UT_Report_Buf, "GetIsr %s, Counter = %d; %s\n", "ISP_BUSY_RISING_EDGE", DrvIsp_GetIrqsCnt(8), DrvIsp_GetIrqsCnt(8) ? "PASS" : "FAIL");
                    break;
            }

            if (fIsp_UT_Report_File)
                CamFsWrite(fIsp_UT_Report_File, tIsp_UT_Report_Buf, strlen(tIsp_UT_Report_Buf));
            memset(tIsp_UT_Report_Buf, 0, sizeof(tIsp_UT_Report_Buf));
        }

        if (g_tIspMidHandler.pChData[0]->nFrameCount)
            sprintf(tIsp_UT_Report_Buf, "Isp FrameStartProc() Counter : %d, PASS\n", g_tIspMidHandler.pChData[0]->nFrameCount);
        else
            sprintf(tIsp_UT_Report_Buf, "Isp FrameStartProc() Counter : %d, FAIL\n", g_tIspMidHandler.pChData[0]->nFrameCount);
    }
    else if (strcmp(cmd, "ispscl_y2b") == 0)
    {
        if (g_tIspFpgaOpenAttr.nCropWidth && g_tIspFpgaOpenAttr.nCropHeight)
        {
            ISPSCL_CONFIG_t tIspSclConfig;

            memset(&tIspSclConfig, 0, sizeof(tIspSclConfig));

            sscanf(k_buf, "%s %d %d", cmd, &param[0], &param[1]);
            param[1] = (param[1] < 16) ? param[1] : 0;

            CamOsPrintf("\nH_DN=%d, Uses %s, Pipe=%d", param[0], param[1] ? "scl" : "yuv2b", g_tIspFpgaOpenAttr.nSerialCh + param[1]);

            if (param[0])
            {
                DrvIspScl_Yuv2B_H_DN(NULL, g_tIspFpgaOpenAttr.nSerialCh, 1, 0);

                g_tIspFpgaOpenAttr.nCropWidth = g_tIspFpgaOpenAttr.nCropWidth / 2;
                g_tIspFpgaOpenAttr.nOutCropWidth = g_tIspFpgaOpenAttr.nCropWidth;
                g_tIspFpgaOpenAttr.nOutWidth = g_tIspFpgaOpenAttr.nCropWidth;
            }

            tIspSclConfig.eBayerId = g_tIspFpgaOpenAttr.eBayerID;
            tIspSclConfig.nInWidth = g_tIspFpgaOpenAttr.nCropWidth;
            tIspSclConfig.nInHeight = g_tIspFpgaOpenAttr.nCropHeight;
            tIspSclConfig.bYC_Swap = 0;
            tIspSclConfig.bUV_Swap = 0;

            if (param[1] >= 8 && param[1] < 16)
            {
                tIspSclConfig.nOutWidth = g_tIspFpgaOpenAttr.nCropWidth;
                tIspSclConfig.nOutHeight = g_tIspFpgaOpenAttr.nCropHeight;
                tIspSclConfig.tInCropWin.width = g_tIspFpgaOpenAttr.nCropWidth;
                tIspSclConfig.tInCropWin.height = g_tIspFpgaOpenAttr.nCropHeight;
            }

            DrvIspScl_Yuv2B_Settle(NULL, g_tIspFpgaOpenAttr.nSerialCh + param[1], &tIspSclConfig, 1);
        }
    }
    else if (strcmp(cmd, "yuv_pipe2") == 0)
    {
        DrvIspScl_YuvPipe_Settle(NULL, g_tIspFpgaOpenAttr.nCropWidth, g_tIspFpgaOpenAttr.nCropHeight, 1);
    }
    else if (strcmp(cmd, "cmdq_index_mode_dump") == 0)
    {
        sscanf(k_buf, "%s %d", cmd, &param[0]);
        CameraIspCmdqBufffer_IndexMode_Dump(param[0]);
    }
    else
    {
        ISPMID_ERR("Invalid command %s!!\n", cmd);
    }

ISPMID_FWRITE_END:
    if (fIsp_UT_Report_File)
        CamFsWrite(fIsp_UT_Report_File, tIsp_UT_Report_Buf, strlen(tIsp_UT_Report_Buf));
    memset(tIsp_UT_Report_Buf, 0, sizeof(tIsp_UT_Report_Buf));

    if (k_buf)
    {
        vfree(k_buf);
    }

    return size;
}

MHAL_CMDQ_Mmap_Info_t gCmdqTestMmapInfo;
struct MHAL_CMDQ_CmdqInterface_s *pVpeMhalCmdQ;
MS_S32 g_VpeMhalCmdqAvailableID = -1;
static DrvIspInitType_e gIspCmdqInit;

void CameraCmdqAllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsRet_e eRet;
    void *pVirtPtr = NULL;
    void *pMiuAddr = NULL;
    void *pPhysAddr = NULL;

    eRet = CamOsDirectMemAlloc("CMDMEM", 0x80000, &pVirtPtr, &pPhysAddr, &pMiuAddr);
    if (eRet != CAM_OS_OK)
    {
        ISPMID_ERR("[CMDQ]can't allocate cmdq memory\n");
        return;
    }

    pCmdqMmapInfo->u32CmdqMmapPhyAddr = (MS_U32)pPhysAddr;
    pCmdqMmapInfo->u32CmdqMmapVirAddr = (MS_U32)pVirtPtr;
    pCmdqMmapInfo->u32CmdqMmapSize = 0x80000;

    memset(pVirtPtr, 0, 0x80000);

    eRet = CamOsDirectMemAlloc("MLOADMEM", 0x80000, &pVirtPtr, &pPhysAddr, &pMiuAddr);
    if (eRet != CAM_OS_OK)
    {
        ISPMID_ERR("[CMDQ]can't allocate MLOAD memory\n");
        return;
    }

    pCmdqMmapInfo->u32MloadMmapPhyAddr = (MS_U32)pPhysAddr;
    pCmdqMmapInfo->u32MloadMmapVirAddr = (MS_U32)pVirtPtr;
    pCmdqMmapInfo->u32MloadMmapSize = 0x80000;

    memset(pVirtPtr, 0, 0x80000);
}

void CameraCmdqReleaseBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsDirectMemRelease((void *)pCmdqMmapInfo->u32CmdqMmapVirAddr, pCmdqMmapInfo->u32CmdqMmapSize);
    CamOsDirectMemRelease((void *)pCmdqMmapInfo->u32MloadMmapVirAddr, pCmdqMmapInfo->u32MloadMmapSize);
}

inline int CameraCmdqGetVpeCmdqService(void)
{
    int sRet = 0;

    if (pVpeMhalCmdQ == NULL)
    {
        MHAL_CMDQ_BufDescript_t tCmdqBufDesp;

        memset(&tCmdqBufDesp, 0, sizeof(tCmdqBufDesp));
        tCmdqBufDesp.u32CmdqBufSizeAlign = 32;
        tCmdqBufDesp.u32CmdqBufSize = 0x20000;

        g_VpeMhalCmdqAvailableID = MHAL_CMDQ_GetFreeId();
        pVpeMhalCmdQ = MHAL_CMDQ_GetSysCmdqService(g_VpeMhalCmdqAvailableID, &tCmdqBufDesp, 0);
        if (pVpeMhalCmdQ == NULL)
        {
            ISPMID_ERR("[%s] Error, Can't get VPE CmdQ Service!! CmdQ ID = %d\n", __FUNCTION__, g_VpeMhalCmdqAvailableID);
            return -1;
        }

        ISPMID_DBG("VPE CmdQ Free ID = %d, VpeCmdQHnd = 0x%x\n", g_VpeMhalCmdqAvailableID, (u32)pVpeMhalCmdQ);
    }

    return sRet;
}

inline void CameraCmdqReleaseVpeCmdqService(void)
{
    if (pVpeMhalCmdQ)
    {
        MHAL_CMDQ_ReleaseSysCmdqService(g_VpeMhalCmdqAvailableID);
        MHAL_CMDQ_ReleaseId(g_VpeMhalCmdqAvailableID);

        pVpeMhalCmdQ = NULL;
        g_VpeMhalCmdqAvailableID = -1;
    }
}

static long int ispmid_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;

    if (_IOC_TYPE(cmd) != IOCTL_ISPMID_MAGIC && _IOC_TYPE(cmd) != 'q')
        return -ENOTTY;

    switch (cmd)
    {
        case IOCTL_ISPMID_CAMERA_OPEN:
        {
            CameraCtrl_t tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                BUG();

            CameraOpen(tCtrl.eMode);
        }
        break;
        case IOCTL_ISPMID_CAMERA_OPEN_EX:
        {
            CamIoctlOpenAttr_t tIoctlCtrl;
            CameraOpenAttr_t tCtrl;

            memset(&tCtrl, 0, sizeof(tCtrl));
            if (copy_from_user(&tIoctlCtrl, (void __user *)arg, sizeof(tIoctlCtrl)))
                BUG();

            tCtrl.nCropX = tIoctlCtrl.nCropX;
            tCtrl.nCropY = tIoctlCtrl.nCropY;
            tCtrl.nCropWidth = tIoctlCtrl.nCropWidth;
            tCtrl.nCropHeight = tIoctlCtrl.nCropHeight;
            tCtrl.eBayerID = tIoctlCtrl.eBayerID;
            tCtrl.ePixelFmt = tIoctlCtrl.ePixelFmt;
            tCtrl.ptMemAlloc = NULL;
            tCtrl.nOutCropX = 0;
            tCtrl.nOutCropY = 0;
            tCtrl.nOutCropWidth = tCtrl.nCropWidth;
            tCtrl.nOutCropHeight = tCtrl.nCropHeight;
            tCtrl.nOutWidth = tCtrl.nCropWidth;
            tCtrl.nOutHeight = tCtrl.nCropHeight;
            tCtrl.nSerialCh = tIoctlCtrl.nCh;
            tCtrl.eMode = tIoctlCtrl.eMode;
            tCtrl.eHdrType = tIoctlCtrl.eHdrType;
            tCtrl.nHdrBufAddrByMI = 0;
            tCtrl.n3DNRLevel = tIoctlCtrl.n3DNRLevel;
            tCtrl.eRotationType = tIoctlCtrl.eRotationType;
            tCtrl.u8ForceIspSclAckEnable = tIoctlCtrl.u8ForceIspSclAckEnable;

            MhalCameraOpen(&tCtrl);
        }
        break;
        case IOCTL_ISPMID_CAMERA_CLOSE:
            CameraClose();
            break;
        case IOCTL_ISPMID_RAW_FETCH_CTL:
        {
            CamIoctlRawFetchCtrl_t tCtrl;
            CameraRawFetchCfg_t _tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                BUG();

            _tCtrl.ePixelFmt = tCtrl.ePixelFmt;
            _tCtrl.eBayerID = tCtrl.eBayerID;
            _tCtrl.nWidth = tCtrl.nWidth;
            _tCtrl.nHeight = tCtrl.nHeight;
            _tCtrl.nPhysAddr = tCtrl.nSrcPhysAddr;
            _tCtrl.nPitch = tCtrl.nPitch;
            _tCtrl.nStartX = 0;
            _tCtrl.nIsRawFetchAutoMode = tCtrl.nIsRawFetchAutoMode;
            _tCtrl.nIsRawFetchRingMode = tCtrl.nIsRawFetchRingMode;
            _tCtrl.eHdrType = eCameraHDRType_OFF;

            ISPMID_DBG("IOCTL_ISPMID_RAW_FETCH_CTL, Node=%d, fmt: %d\n", tCtrl.eCh, _tCtrl.ePixelFmt);
            CameraRawFetch(g_tIspMidHandler.nCurSerialCh, tCtrl.eCh, &_tCtrl);
            CameraRawFetchTrigger(g_tIspMidHandler.nCurSerialCh, tCtrl.eCh);
        }
        break;
        case IOCTL_ISPMID_RAW_STORE_CTL:
        {
            CamIoctlRawStoreCtrl_t tCtrl;
            CameraRawStoreCfg_t _tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                BUG();

            _tCtrl.ePixelFmt = tCtrl.ePixelFmt;
            _tCtrl.eBayerID = tCtrl.eBayerID;
            _tCtrl.nWidth = tCtrl.nWidth;
            _tCtrl.nHeight = tCtrl.nHeight;
            _tCtrl.nPhysAddr[0] = tCtrl.nDestPhysAddr[0];
            _tCtrl.nPhysAddr[1] = tCtrl.nDestPhysAddr[1];
            _tCtrl.nPitch[0] = tCtrl.nPitch[0];
            _tCtrl.nPitch[1] = tCtrl.nPitch[1];
            _tCtrl.nIsRawStoreAutoMode = tCtrl.nIsRawStoreAutoMode;
            _tCtrl.nIsRawStoreRingMode = tCtrl.nIsRawStoreRingMode;
            _tCtrl.u16DmaEn = tCtrl.u16DmaEn;
            _tCtrl.eExtWdmaFmtDomainMode = tCtrl.eExtWdmaFmtDomainMode;
            _tCtrl.u16CropEn = tCtrl.u16CropEn;
            memcpy(&_tCtrl.tExtWdmaCrop, &tCtrl.tExtWdmaCrop, sizeof(_tCtrl.tExtWdmaCrop));

            ISPMID_DBG("IOCTL_ISPMID_RAW_STORE_CTL, Node=%d\n", tCtrl.eCh);
            CameraRawStore(g_tIspMidHandler.nCurSerialCh, tCtrl.eCh, &_tCtrl);
        }
        break;
        case IOCTL_ISPMID_CMDQ_CTL:
        {
            CamIoctlCmdqCtrl_t tCtrl;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                BUG();

            switch (tCtrl.nCtl)
            {
                case 0:
                    if (IspMid_IsFrameMode(g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eMode))
                        CameraChangeMhalCmdqIF(NULL, 0);
                    else
                        CameraChangeMhalCmdqIF(NULL, 1);
                    CameraCmdqReleaseVpeCmdqService();
                    ISPMID_DBG("VPE CmdQ OFF\n");
                    break;
                case 1:
                    if (CameraCmdqGetVpeCmdqService() == 0)
                    {
                        if (IspMid_IsFrameMode(g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh]->tIspAttr.eMode))
                            CameraChangeMhalCmdqIF(pVpeMhalCmdQ, 0);
                        else
                            CameraChangeMhalCmdqIF(pVpeMhalCmdQ, 1);
                        ISPMID_DBG("VPE CmdQ ON\n");
                    }
                    break;
                case 2:
                    if (pVpeMhalCmdQ->MHAL_CMDQ_KickOffCmdq)
                    {
                        pVpeMhalCmdQ->MHAL_CMDQ_KickOffCmdq(pVpeMhalCmdQ);
                        ISPMID_DBG("KickOff VPE CmdQ\n");
                    }
                    else
                        ISPMID_ERR("MHAL_CMDQ_KickOffCmdq is NULL\n");
                    break;
                case 0x80:
                    if (gIspCmdqInit != E_ISP_INIT_BY_CREATE)
                    {
                        ISPMID_DBG("MHAL_CMDQ_InitCmdqMmapInfo\n");
                        memset(&gCmdqTestMmapInfo, 0, sizeof(gCmdqTestMmapInfo));
                        CameraCmdqAllocateBuffer(&gCmdqTestMmapInfo);
                        MHAL_CMDQ_InitCmdqMmapInfo(&gCmdqTestMmapInfo);
                        gIspCmdqInit = E_ISP_INIT_BY_CREATE;
                        ISPMID_DBG("===== MHAL_CMDQ_InitCmdqMmapInfo =====\n");
                    }
                    break;
                case 0x81:
                    CameraInit();
                    break;
                case 0x8F:
                    CameraDeInit();
                    break;
            }
        }
        break;
        case IOCTL_ISPMID_CAMERA_CTX_SW:
        {
            CamIoctlCtxSwCtrl_t tCtrl;
            static u64 u64MetaInfo = 0;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                BUG();

            CameraContextSwitch(tCtrl.nCh, ++u64MetaInfo);
            ISPMID_DBG("IOCTL_ISPMID_CAMERA_CTX_SW, nCh=%d, MetaInfo = %lld\n", tCtrl.nCh, u64MetaInfo);
        }
        break;
        case IOCTL_ISPMID_GET_3A_STATISTIC:
        {
            CamIoctl3AStatistic_t tCtrl;
            u32 BufType;
            u32 DestPhysAddr;
            u32 DestVirtAddr;

            if (copy_from_user(&tCtrl, (void __user *)arg, sizeof(tCtrl)))
                BUG();

            BufType = tCtrl.nBufType;
            DestPhysAddr = tCtrl.nDestPhysAddr;
            DestVirtAddr = tCtrl.nDestVirtAddr;
            ISPMID_DBG("IOCTL_ISPMID_GET_3A_STATISTIC, BufType=%d, PhyAddr = 0x%x, VirtAddr = 0x%x\n", BufType, DestPhysAddr, DestVirtAddr);
            CameraCapture3AStatistic(BufType, DestVirtAddr);
        }
        break;
        default:
            break;
    }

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

    strcpy(g_IspRoot, buf);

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

void AddFeNode(void);
void AddCusApiNode(void);
void RemoveFeNode(void);
void RemoveCusApiNode(void);

static int mstar_ispmid_probe(struct platform_device *pdev)
{
    int err;
    int ret;
    ispmid_data *ispmid;

    ispmid = kzalloc(sizeof(ispmid_data), GFP_KERNEL);
    if (!ispmid)
        return -ENOMEM;

    pdev->dev.platform_data = ispmid;

    ispmid->ispmid_dev.minor = MISC_DYNAMIC_MINOR;
    ispmid->ispmid_dev.name = "ispmid";
    ispmid->ispmid_dev.fops = &ispmid_fops;
    ispmid->ispmid_dev.parent = &pdev->dev;
    err = misc_register(&ispmid->ispmid_dev);
    if (err)
        goto err_misc;

    AddFeNode();
    AddCusApiNode();

    ret = alloc_chrdev_region(&dev_no, 0, 1, "ispmid0");
    if (ret < 0)
    {
        ISPMID_ERR("ispmid major number allocation is failed\n");
        err = ret;
        goto err_chrdev;
    }

    Major = MAJOR(dev_no);
    dev = MKDEV(Major, 0);
    ispmid->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, dev, NULL, "ispmid0");
    if (IS_ERR_OR_NULL(ispmid->sysfs_dev))
    {
        err = ispmid->sysfs_dev ? PTR_ERR(ispmid->sysfs_dev) : -ENOMEM;
        goto err_device;
    }
    CamSysfsCreateLink(&pdev->dev.parent->kobj, &ispmid->sysfs_dev->kobj, "ispmid0");
    ispmid->sysfs_dev->platform_data = ispmid;
    pdev->dev.platform_data = ispmid;

    ispmid_create_attr_file(ispmid->sysfs_dev);

    ISPMID_DBG("ispsclttl:%d\n", ispsclttl);
    CameraSetSCL2TTL(ispsclttl);

    return 0;

err_device:
    unregister_chrdev_region(dev, 1);
err_chrdev:
    RemoveCusApiNode();
    RemoveFeNode();
    misc_deregister(&ispmid->ispmid_dev);
err_misc:
    pdev->dev.platform_data = NULL;
    kfree(ispmid);
    return err;
}

static int mstar_ispmid_remove(struct platform_device *pdev)
{
    ispmid_data *ispmid = dev_get_platdata(&pdev->dev);
    struct attribute link = {.name = "ispmid0"};

    CamSysfsRemoveFile(&pdev->dev.parent->kobj, &link);
    RemoveCusApiNode();
    RemoveFeNode();
    misc_deregister(&ispmid->ispmid_dev);
    CamDeviceDestroy(msys_get_sysfs_class(), dev);
    unregister_chrdev_region(dev, 1);
    kfree(ispmid);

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

struct file *OpenFile(char *path, int flag, int mode)
{
    struct file *filp = NULL;
    mm_segment_t oldfs;

    oldfs = get_fs();
    set_fs(get_ds());
    filp = filp_open(path, flag, mode);
    set_fs(oldfs);

    if (IS_ERR(filp))
        return NULL;

    return filp;
}

int ReadFile(struct file *fp, char *buf, int readlen)
{
    mm_segment_t oldfs;
    int ret;

    oldfs = get_fs();
    set_fs(get_ds());
    ret = vfs_read(fp, buf, readlen, &fp->f_pos);
    set_fs(oldfs);

    return ret;
}

int WriteFile(struct file *fp, char *buf, int writelen)
{
    mm_segment_t oldfs;
    int ret;

    oldfs = get_fs();
    set_fs(get_ds());
    ret = vfs_write(fp, buf, writelen, &fp->f_pos);
    set_fs(oldfs);

    return ret;
}

int CloseFile(struct file *fp)
{
    filp_close(fp, NULL);
    return 0;
}

int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize)
{
    int nRet = 0;
    char szFileName[64];
    struct file *fp;

    ISPMID_DBG("[%s] isp root is %s, nCh = %d\n", __FUNCTION__, g_IspRoot, nCh);
    sprintf(szFileName, "%s/iqfile%d.bin", g_IspRoot, nCh);
    fp = OpenFile(szFileName, O_RDONLY, 0);
    if (fp)
    {
        nRet = ReadFile(fp, pBuf, nBufSize);
        CloseFile(fp);
    }

    return nRet;
}

int __init IspMid_Driver_Init(void)
{
    int ret;

    ISPMID_DBG("[%s]\n", __FUNCTION__);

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
    ISPMID_DBG("[%s]\n", __FUNCTION__);
}

subsys_initcall(IspMid_Driver_Init);
module_exit(IspMid_Driver_Exit);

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
