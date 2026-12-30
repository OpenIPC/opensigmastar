#ifndef _MHAL_CHIP_COMMON_VIF_DRV_PUB_MDRV_VIF_IO_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_PUB_MDRV_VIF_IO_H_

#include "../../hal/infinity6b0/pub/vif_datatype.h"
#include "mhal_vif_datatype.h"

union VIF_IOCTL_CMD
{
    struct
    {
        unsigned int u32VifDev;
        MHal_VIF_DevCfg_t pstDevAttr;
    } MCU_DevSetConfig;
    struct
    {
        unsigned int u32VifDev;
    } MCU_DevEnable;
    struct
    {
        unsigned int u32VifDev;
    } MCU_DevDisable;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_ChnCfg_t pstAttr;
    } MCU_ChnSetConfig;
    struct
    {
        unsigned int u32VifChn;
    } MCU_ChnEnable;
    struct
    {
        unsigned int u32VifChn;
    } MCU_ChnDisable;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_ChnStat_t pstStat;
    } MCU_ChnQuery;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_SubChnCfg_t pstAttr;
    } MCU_SubChnSetConfig;
    struct
    {
        unsigned int u32VifChn;
    } MCU_SubChnEnable;
    struct
    {
        unsigned int u32VifChn;
    } MCU_SubChnDisable;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_ChnStat_t pstStat;
    } MCU_SubChnQuery;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_PORT u32ChnPort;
        MHal_VIF_RingBufElm_t ptFbInfo;
    } MCU_Queue_Frame;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_PORT u32ChnPort;
        unsigned int pNumBuf;
    } MCU_Query_Frame;
    struct
    {
        unsigned int u32VifChn;
        MHal_VIF_PORT u32ChnPort;
        MHal_VIF_RingBufElm_t ptFbInfo;
    } MCU_DeQueue_Frame;
    struct
    {
        unsigned int u32VifChn;
        VIF_SENSOR_INPUT_FORMAT_e svif_sensor_in_format;
        VIF_SENSOR_FORMAT_e PixDepth;
        VIF_CLK_POL PclkPol;
        VIF_CLK_POL VsyncPol;
        VIF_CLK_POL HsyncPol;
        VIF_PIN_POL RstPol;
        unsigned int CropX;
        unsigned int CropY;
        unsigned int CropW;
        unsigned int CropH;
        unsigned int CropEnable;
        VifPclk_e Mclk;
    } ParallelCfg_t;
    struct
    {
        unsigned int u32VifChn;
        unsigned int group;
        VIF_SENSOR_INPUT_FORMAT_e svif_sensor_in_format;
        VIF_SENSOR_FORMAT_e PixDepth;
        unsigned int CropX;
        unsigned int CropY;
        unsigned int CropW;
        unsigned int CropH;
        unsigned int CropEnable;
        unsigned int HdrEn;
        unsigned int vc;
    } MipiCfg_t;
    struct
    {
        unsigned int u32VifChn;
        unsigned int ImgW;
        unsigned int ImgH;
        unsigned int BufMiuAddr;
    } RawStoreCfg_t;
    struct
    {
        unsigned int u32VifChn;
        unsigned int uEn;
    } RawDmaEnable_t;
    struct
    {
        unsigned int u32VifChn;
        unsigned int nRsePol;
        unsigned int nMclk;
    } HWReset_t;
    struct
    {
        unsigned int snrpad_id[4];
        unsigned int plane_id[4];
    } Dev2SNRPadMux_t;
};

typedef union VIF_IOCTL_CMD VIF_CMD_st;

#endif
