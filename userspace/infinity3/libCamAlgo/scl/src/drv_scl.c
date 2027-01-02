#include <pthread.h>
#include <unistd.h>
#include "isp_sys_api.h"
#include "drv_scl.h"
#include "drv_scl_uio.h"

#define SCL_IRQ_FD_QUIT 0xfffff000

/*
 * The scaler driver of the kernel does the work of most functions of this file,
 * which are empty. Those that return their argument have no return statement in
 * SigmaStar's library.
 */
static SclIrqVar_t tSclIrqVar;
static u8 _gnRunIrqThrScldma0;
static u8 _gnRunIrqThrScldma1;
static pthread_mutex_t _gtMutexChnageBufferSCL1;
static u8 _gChangedestbuffer0;
static u8 _gChangedestbuffer1;
static pthread_cond_t _gtCondFrameDoneSCL0;
static pthread_cond_t _gtCondFrameDoneSCL1;
static pthread_mutex_t _gtMutexFrameDoneSCL0;
static pthread_mutex_t _gtMutexFrameDoneSCL1;
static int irq_fd0 = -1;
static int irq_fd1 = -1;
static scl_hal_handle_t sclsingleton;

ErrCode_e DrvSclIrqMask(SCL_IRQ_e eSclIrq);
ErrCode_e DrvSclDisable(SCL_ONOFF_OPT_e eOpt);
ErrCode_e DrvSclClkCtrl(SCL_CLK_CTRL_t *pClkCtrl, SCL_IcporMvop_e eSrcType);

void _DrvScldmaIrq_SaveVar(SCLIRQ_SAVEVAR_e eType, SclIrqVar_t *pVar)
{
	switch (eType) {
	case TYPE_THREAD_ID_SclDst0:
		tSclIrqVar.tTh_SclDstIrq0 = pVar->tTh_SclDstIrq0;
		break;
	case TYPE_THREAD_ID_SclDst1:
		tSclIrqVar.tTh_SclDstIrq1 = pVar->tTh_SclDstIrq1;
		break;
	case TYPE_SCLDST_IRQ_FD_0:
		tSclIrqVar.SCLDST_IRQ_FD_0 = pVar->SCLDST_IRQ_FD_0;
		break;
	case TYPE_SCLDST_IRQ_FD_1:
		tSclIrqVar.SCLDST_IRQ_FD_1 = pVar->SCLDST_IRQ_FD_1;
		break;
	}
}

void _DrvScldmaIrq_GetVar(SCLIRQ_SAVEVAR_e eType, SclIrqVar_t *pVar)
{
	switch (eType) {
	case TYPE_THREAD_ID_SclDst0:
		pVar->tTh_SclDstIrq0 = tSclIrqVar.tTh_SclDstIrq0;
		break;
	case TYPE_THREAD_ID_SclDst1:
		pVar->tTh_SclDstIrq1 = tSclIrqVar.tTh_SclDstIrq1;
		break;
	case TYPE_SCLDST_IRQ_FD_0:
		pVar->SCLDST_IRQ_FD_0 = tSclIrqVar.SCLDST_IRQ_FD_0;
		break;
	case TYPE_SCLDST_IRQ_FD_1:
		pVar->SCLDST_IRQ_FD_1 = tSclIrqVar.SCLDST_IRQ_FD_1;
		break;
	}
}

void _DrvScldmaIrqThrStaSet(SCL_IRQ_THR_STA_e eSta, SCL_0or1_e eScl)
{
	if (eScl == SCL_0)
		_gnRunIrqThrScldma0 = eSta;
	else
		_gnRunIrqThrScldma1 = eSta;
}

SCL_IRQ_THR_STA_e _DrvScldmaIrqThrStaGet(SCL_0or1_e eScl)
{
	if (eScl == SCL_0)
		return _gnRunIrqThrScldma0;
	else
		return _gnRunIrqThrScldma1;
}

void _DrvSclChangeBufStaSet(SCL_0or1_e eScl, u8 Set)
{
	pthread_mutex_lock(&_gtMutexChnageBufferSCL1);
	if (eScl == SCL_0)
		_gChangedestbuffer0 = Set;
	else
		_gChangedestbuffer1 = Set;
	pthread_mutex_unlock(&_gtMutexChnageBufferSCL1);
}

u8 _DrvSclChangeBufStaGet(SCL_0or1_e eScl)
{
	if (eScl == SCL_0)
		return _gChangedestbuffer0;
	else
		return _gChangedestbuffer1;
}

void _DrvIcpIsrEnable(void)
{
}

ErrCode_e _DrvSclWaitInt(int fd)
{
	return ErrCode_SUCCESS;
}

void _DrvSclDmaIrqCleanUp0(void *param)
{
	SclIrqVar_t tVar;

	_DrvScldmaIrq_GetVar(TYPE_SCLDST_IRQ_FD_0, &tVar);
	if (tVar.SCLDST_IRQ_FD_0 >= 0)
		IspSysClose(tVar.SCLDST_IRQ_FD_0);
}

void _DrvSclDmaIrqCleanUp1(void *param)
{
	SclIrqVar_t tVar;

	_DrvScldmaIrq_GetVar(TYPE_SCLDST_IRQ_FD_1, &tVar);
	if (tVar.SCLDST_IRQ_FD_1 >= 0)
		IspSysClose(tVar.SCLDST_IRQ_FD_1);
}

void _DrvSclDmaSigHandler(int signo)
{
	pthread_exit(NULL);
}

void *_DrvSclDmaIsrHandler0(void *ptr)
{
	return NULL;
}

void *_DrvSclDmaIsrHandler1(void *ptr)
{
	return NULL;
}

ErrCode_e DrvSCLSCLDMADstBuf(SCL_0or1_e eSCL0or1, SCLDST_BUF_INFO_t *pDstBufInfo)
{
	return (ErrCode_e)eSCL0or1;
}

ErrCode_e _DrvSclDmaIsrEnable(SCL_0or1_e eSCL0or1)
{
	return ErrCode_SUCCESS;
}

void _DrvIcpIsrDisable(void)
{
}

void _DrvScldmaIsrDisable(SCL_0or1_e eSCL0or1)
{
	SclIrqVar_t tVar;
	int rc;
	u32 nVal = SCL_IRQ_FD_QUIT;

	if (eSCL0or1 == SCL_0) {
		_DrvScldmaIrqThrStaSet(SCL_IRQTHR_STOP, SCL_0);
		_DrvScldmaIrq_GetVar(TYPE_SCLDST_IRQ_FD_0, &tVar);
		rc = write(tVar.SCLDST_IRQ_FD_0, &nVal, sizeof(nVal));
		_DrvScldmaIrq_GetVar(TYPE_THREAD_ID_SclDst0, &tVar);
		pthread_join(tVar.tTh_SclDstIrq0, NULL);
		_DrvScldmaIrq_GetVar(TYPE_SCLDST_IRQ_FD_0, &tVar);
		if (tVar.SCLDST_IRQ_FD_0 >= 0)
			IspSysClose(tVar.SCLDST_IRQ_FD_0);
	} else {
		_DrvScldmaIrqThrStaSet(SCL_IRQTHR_STOP, SCL_1);
		_DrvScldmaIrq_GetVar(TYPE_SCLDST_IRQ_FD_1, &tVar);
		rc = write(tVar.SCLDST_IRQ_FD_1, &nVal, sizeof(nVal));
		_DrvScldmaIrq_GetVar(TYPE_THREAD_ID_SclDst1, &tVar);
		pthread_join(tVar.tTh_SclDstIrq1, NULL);
		_DrvScldmaIrq_GetVar(TYPE_SCLDST_IRQ_FD_1, &tVar);
		if (tVar.SCLDST_IRQ_FD_1 >= 0)
			IspSysClose(tVar.SCLDST_IRQ_FD_1);
	}
	(void)rc;
}

ErrCode_e DrvSclWaitFrameDone1(u16 ms)
{
	return (ErrCode_e)ms;
}

ErrCode_e DrvSclWaitFrameDone0(u16 ms)
{
	return (ErrCode_e)ms;
}

ErrCode_e _DrvSclCheckMemSize(SCL_CHECKSIZE_t *pCheckSize)
{
	return (ErrCode_e)pCheckSize;
}

ErrCode_e DrvSclCheckSrcWH(SCL_CHECK_SRCWH_t *pCheck)
{
	return (ErrCode_e)pCheck;
}

ErrCode_e DrvSclCheckSrcPitch(SCL_CHECK_SRCPITCH_t *pCheck)
{
	return (ErrCode_e)pCheck;
}

ErrCode_e DrvSclCheckSrcAddr(SCL_CHECK_SRCADDR_t *pCheck)
{
	return (ErrCode_e)pCheck;
}

ErrCode_e DrvSclCheckDstWH(SCL_CHECK_DSTWH_t *pCheck)
{
	return (ErrCode_e)pCheck;
}

ErrCode_e DrvSclCheckDstAddr(SCL_CHECK_DSTADDR_t *pCheck)
{
	return (ErrCode_e)pCheck;
}

SCLDST_FORMAT_e DrvSclDst3To1(SCL_3To1_t *pScl)
{
	SCL_OUT_MODE_e eMode = pScl->eMode;
	SCL_TOP_ROT_e eRot = pScl->eRot;
	SCL_TOP_MIR_e eMir = pScl->eMir;
	SCLDST_FORMAT_e eFmt = SCLDST_NOT_SUPPORT;

	if (eMir == SCLTOP_MIR_OFF) {
		if (eRot == SCLTOP_ROT0) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE0;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE0;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE0;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE0;
				break;
			case SCL_OUT_HWYUV420_FRAME:
				eFmt = SCLDST_HWYUV420_FRAME_ROTATE0;
				break;
			case SCL_OUT_HWYUV420_ROW:
				eFmt = SCLDST_HWYUV420_ROW_ROTATE0;
				break;
			case SCL_OUT_JPEYUV422_FRAME:
				eFmt = SCLDST_JPEYUV422_FRAME_ROTATE0;
				break;
			case SCL_OUT_JPEYUV422_ROW:
				eFmt = SCLDST_JPEYUV422_ROW_ROTATE0;
				break;
			case SCL_OUT_SWYUV420:
				eFmt = SCLDST_SWYUV420_ROTATE0;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		} else if (eRot == SCLTOP_ROT90) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE90;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE90;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE90;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE90;
				break;
			case SCL_OUT_HWYUV420_FRAME:
				eFmt = SCLDST_HWYUV420_FRAME_ROTATE90;
				break;
			case SCL_OUT_SWYUV420:
				eFmt = SCLDST_SWYUV420_ROTATE90;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		} else if (eRot == SCLTOP_ROT180) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE180;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE180;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE180;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE180;
				break;
			case SCL_OUT_SWYUV420:
				eFmt = SCLDST_SWYUV420_ROTATE180;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		} else if (eRot == SCLTOP_ROT270) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE270;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE270;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE270;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE270;
				break;
			case SCL_OUT_HWYUV420_FRAME:
				eFmt = SCLDST_HWYUV420_FRAME_ROTATE270;
				break;
			case SCL_OUT_SWYUV420:
				eFmt = SCLDST_SWYUV420_ROTATE270;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		}
	} else if (eMir == SCLTOP_MIR_ON) {
		if (eRot == SCLTOP_ROT0) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE0_MIRROR;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE0_MIRROR;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE0_MIRROR;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE0_MIRROR;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		} else if (eRot == SCLTOP_ROT90) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE90_MIRROR;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE90_MIRROR;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE90_MIRROR;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE90_MIRROR;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		} else if (eRot == SCLTOP_ROT180) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE180_MIRROR;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE180_MIRROR;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE180_MIRROR;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE180_MIRROR;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		} else if (eRot == SCLTOP_ROT270) {
			switch (eMode) {
			case SCL_OUT_RGB565:
				eFmt = SCLDST_RGB565_ROTATE270_MIRROR;
				break;
			case SCL_OUT_RGB888:
				eFmt = SCLDST_RGB888_ROTATE270_MIRROR;
				break;
			case SCL_OUT_A8:
				eFmt = SCLDST_A8_ROTATE270_MIRROR;
				break;
			case SCL_OUT_DYUV422:
				eFmt = SCLDST_DYUV422_ROTATE270_MIRROR;
				break;
			default:
				eFmt = SCLDST_NOT_SUPPORT;
				break;
			}
		}
	}
	return eFmt;
}

ErrCode_e DrvSclSrcSwReset(SCL_IcporMvop_e eSel, SCL_0or1_e eSCL)
{
	return (ErrCode_e)eSel;
}

ErrCode_e DrvScSwReset(SCL_0or1_e eSel)
{
	return (ErrCode_e)eSel;
}

ErrCode_e DrvSclDstSwReset(SCL_0or1_e eSel)
{
	return (ErrCode_e)eSel;
}

ErrCode_e DrvSclGetMVOPIMISize(MVOPGetBufferUsage_t *pBufferUsage, u32 *pRequestBuffSize)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclGetBufferSize(SclGetBufferUsage_t *pGetSclBufUsage, u32 *pRequestBuffSize)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclFrameDoneCallbackAttach(void *pCallbackFnAdr, SCL_0or1_e ePath)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclFrameDoneCallbackDisable(SCL_0or1_e ePath)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclSRAMInit(void)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclUIOInit(void)
{
	return ErrCode_SUCCESS;
}

void DrvSclDumpReg(u32 SclSele)
{
}

int DrvSclWaitDone(u32 SclSele, u32 WaitMs)
{
	return 0;
}

ErrCode_e DrvSclFire(SCL_CFG_t *pSclFire, u32 SclSele)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclClose_Test(u32 SclSele)
{
	SCL_CLK_CTRL_t tClkCtrl;

	DrvSclWaitDone(SclSele, 100);
	if (SclSele == 0) {
		if (irq_fd0 != -1)
			IspSysClose(irq_fd0);
		irq_fd0 = -1;
	} else {
		if (irq_fd1 != -1)
			IspSysClose(irq_fd1);
		irq_fd1 = -1;
	}
	DrvSclDisable(ONOFF_ALL);
	tClkCtrl.eOnOff = SCL_CLK_OFF;
	DrvSclClkCtrl(&tClkCtrl, SCL_MVOP);
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclConfig(SCL_CONFIG_t *pConfig)
{
	return (ErrCode_e)pConfig;
}

ErrCode_e DrvSclFirstFire(SCL_IcporMvop_e eSclSrc, SCL_0or1_e eSclBody,
			  SCL_UPDATE_TYPE_e eUpdateType, u32 *pMenu_Addr, SCL_MVOP_SRCFROM_e eSrcFrom, u8 bDirectMode)
{
	return (ErrCode_e)eSclSrc;
}

ErrCode_e DrvSclBufReadyFire(void)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclIsrRun(SCL_ISR_OPT_e eIsrOpt, SCL_0or1_e eSCL0or1)
{
	return (ErrCode_e)eIsrOpt;
}

ErrCode_e DrvSclIsrStop(SCL_ISR_OPT_e eIsrOpt, SCL_0or1_e eSCL0or1)
{
	if (eIsrOpt == SCL_SRCISR) {
		_DrvIcpIsrDisable();
	} else if (eIsrOpt == SCL_DSTISR) {
		if (eSCL0or1 == SCL_0) {
			_DrvScldmaIsrDisable(SCL_0);
			DrvSclIrqMask(SCL_IRQ_DST0_ALL);
		} else {
			_DrvScldmaIsrDisable(SCL_1);
			DrvSclIrqMask(SCL_IRQ_DST1_ALL);
		}
	}
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclIrqUnmask(SCL_IRQ_e eSclIrq)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclIrqMask(SCL_IRQ_e eSclIrq)
{
	return ErrCode_SUCCESS;
}

SCL_STATUS_e DrvSclStatusGet(SCL_STATUS_OPT_e eOpt)
{
	return (SCL_STATUS_e)eOpt;
}

u16 DrvSclSrcLineCntGet(void)
{
	return 0;
}

ErrCode_e DrvSclMemSizeGet(SclMemSizeOpt_e eRegOpt, u16 *MemSize)
{
	return ErrCode_SUCCESS;
}

u16 DrvJpdtoIcpFirstRowError(void)
{
	return 0;
}

JPD2ICP_STATUS_e DrvJpdToIcpValidGet(void)
{
	return 0;
}

ErrCode_e DrvSclClkCtrl(SCL_CLK_CTRL_t *pClkCtrl, SCL_IcporMvop_e eSrcType)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclDstBurstCfg(SCL_DST_BURSTMODE_e eMode)
{
	return ErrCode_SUCCESS;
}

ErrCode_e DrvSclDisable(SCL_ONOFF_OPT_e eOpt)
{
	return (ErrCode_e)eOpt;
}

ErrCode_e DrvSclEnable(SCL_ONOFF_OPT_e eOpt)
{
	return (ErrCode_e)eOpt;
}

void DrvSclMutexCondInit(void)
{
	pthread_cond_init(&_gtCondFrameDoneSCL0, NULL);
	pthread_cond_init(&_gtCondFrameDoneSCL1, NULL);
	pthread_mutex_init(&_gtMutexFrameDoneSCL0, NULL);
	pthread_mutex_init(&_gtMutexFrameDoneSCL1, NULL);
	pthread_mutex_init(&_gtMutexChnageBufferSCL1, NULL);
}

void DrvSclMutexCondDestroy(void)
{
	pthread_cond_destroy(&_gtCondFrameDoneSCL0);
	pthread_cond_destroy(&_gtCondFrameDoneSCL1);
	pthread_mutex_destroy(&_gtMutexFrameDoneSCL0);
	pthread_mutex_destroy(&_gtMutexFrameDoneSCL1);
	pthread_mutex_destroy(&_gtMutexChnageBufferSCL1);
}

ErrCode_e DrvScl_init(SCL_CLK_OPT_e tCLKSel, SCL_0or1_e eSCL0or1, SCL_IcporMvop_e eSrcType)
{
	return (ErrCode_e)tCLKSel;
}

ErrCode_e DrvScl_deinit(SCL_0or1_e eSCL0or1)
{
	if (eSCL0or1 == SCL_0) {
		DrvSclDisable(ONOFF_SCL0);
		DrvSclDisable(ONOFF_SCLCTRL_FF0);
		DrvSclFrameDoneCallbackDisable(SCL_0);
		pthread_cond_destroy(&_gtCondFrameDoneSCL0);
		pthread_mutex_destroy(&_gtMutexFrameDoneSCL0);
	} else {
		DrvSclDisable(ONOFF_SCL1);
		DrvSclDisable(ONOFF_SCLCTRL_FF1);
		DrvSclFrameDoneCallbackDisable(SCL_1);
		pthread_cond_destroy(&_gtCondFrameDoneSCL1);
		pthread_mutex_destroy(&_gtMutexFrameDoneSCL1);
		pthread_mutex_destroy(&_gtMutexChnageBufferSCL1);
	}
	return ErrCode_SUCCESS;
}

ErrCode_e DrvScl_CheckResource(SCL_0or1_e eSCL0or1, SCLUsage_t *pSCLUsage)
{
	return ErrCode_SUCCESS;
}

static int pHal_IQ_Scl_Init_Cfg(scl_hal_handle_t *handle)
{
	return handle->scl_drv->pVIP_IQ_Init_Cfg(handle->scl_drv);
}

static int pHal_IQ_MCNR_Cfg(scl_hal_handle_t *handle, IQ_MCNR_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_MCNR_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_XNR_Cfg(scl_hal_handle_t *handle, IQ_XNR_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_XNR_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_GAMA_A2C_SC_Cfg(scl_hal_handle_t *handle, IQ_GAMA_A2C_SC_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_GAMA_A2C_SC_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_CCM_Cfg(scl_hal_handle_t *handle, IQ_CCM_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_CCM_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_HSV_Cfg(scl_hal_handle_t *handle, IQ_HSV_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_HSV_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_GAMA_C2A_SC_Cfg(scl_hal_handle_t *handle, IQ_GAMA_C2A_SC_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_GAMA_C2A_SC_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_R2Y_Cfg(scl_hal_handle_t *handle, IQ_R2Y_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_R2Y_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_YEE_Cfg(scl_hal_handle_t *handle, IQ_YEE_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_YEE_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_ACLUT_Cfg(scl_hal_handle_t *handle, IQ_ACLUT_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_ACLUT_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_WDR_GBL_Cfg(scl_hal_handle_t *handle, IQ_WDR_GBL_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_WDR_GBL_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_WDR_LOC_Cfg(scl_hal_handle_t *handle, IQ_WDR_LOC_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_WDR_LOC_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_ADJUV_Cfg(scl_hal_handle_t *handle, IQ_ADJUV_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_ADJUV_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_MXNR_Cfg(scl_hal_handle_t *handle, IQ_MXNR_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_MXNR_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_YUVGAMA_Cfg(scl_hal_handle_t *handle, IQ_YUVGAMA_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_YUVGAMA_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_YCUVM10_Cfg(scl_hal_handle_t *handle, IQ_YCUVM10_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_YCUVM10_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_COLORTRANS_Cfg(scl_hal_handle_t *handle, IQ_COLORTRANS_CFG cfg)
{
	return handle->scl_drv->pVIP_IQ_COLORTRANS_Cfg(handle->scl_drv, cfg);
}

static int pHal_IQ_LDC_Cfg(scl_hal_handle_t *handle, IQVIP_LDC_CFG ldc)
{
	return handle->scl_drv->pVIP_IQ_LDC_Cfg(handle->scl_drv, ldc);
}

static int pHal_IQ_NLM_Cfg(scl_hal_handle_t *handle, IQVIP_NLM_CFG nlm)
{
	return handle->scl_drv->pVIP_IQ_NLM_Cfg(handle->scl_drv, nlm);
}

static int pHal_IQ_FCC_Cfg(scl_hal_handle_t *handle, IQVIP_FCC_CFG fcc)
{
	return handle->scl_drv->pVIP_IQ_FCC_Cfg(handle->scl_drv, fcc);
}

static int pHal_IQ_IHC_Cfg(scl_hal_handle_t *handle, IQVIP_IHC_CFG ihc)
{
	return handle->scl_drv->pVIP_IQ_IHC_Cfg(handle->scl_drv, ihc);
}

static int pHal_IQ_ICC_Cfg(scl_hal_handle_t *handle, IQVIP_ICC_CFG icc)
{
	return handle->scl_drv->pVIP_IQ_ICC_Cfg(handle->scl_drv, icc);
}

static int pHal_IQ_IBC_Cfg(scl_hal_handle_t *handle, IQVIP_IBC_CFG ibc)
{
	return handle->scl_drv->pVIP_IQ_IBC_Cfg(handle->scl_drv, ibc);
}

static int pHal_IQ_ACK_Cfg(scl_hal_handle_t *handle, IQVIP_ACK_CFG ack)
{
	return handle->scl_drv->pVIP_IQ_ACK_Cfg(handle->scl_drv, ack);
}

static int pHal_IQ_UVC_Cfg(scl_hal_handle_t *handle, IQVIP_UVC_CFG uvc)
{
	return handle->scl_drv->pVIP_IQ_UVC_Cfg(handle->scl_drv, uvc);
}

static int pHal_IQ_LCE_Cfg(scl_hal_handle_t *handle, IQVIP_LCE_CFG lce)
{
	return handle->scl_drv->pVIP_IQ_LCE_Cfg(handle->scl_drv, lce);
}

static int pHal_IQ_HIST_Cfg(scl_hal_handle_t *handle, IQVIP_DLC_CFG dlc)
{
	return handle->scl_drv->pVIP_IQ_HIST_Cfg(handle->scl_drv, dlc);
}

static int pHal_IQ_HIST_Get(scl_hal_handle_t *handle, ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT *rep)
{
	return handle->scl_drv->pVIP_IQ_HIST_Get(handle->scl_drv, rep);
}

static int pHal_IQ_DLC_Cfg(scl_hal_handle_t *handle, IQVIP_DLC_CFG dlc)
{
	return handle->scl_drv->pVIP_IQ_DLC_Cfg(handle->scl_drv, dlc);
}

static int pHal_IQ_TwoDPK_Cfg(scl_hal_handle_t *handle, IQVIP_TwoDPK_CFG dpk)
{
	return handle->scl_drv->pVIP_IQ_TwoDPK_Cfg(handle->scl_drv, dpk);
}

static int pHal_IQ_Get_SensorTemp(scl_hal_handle_t *handle, int *temp)
{
	return handle->scl_drv->pSYS_IQ_Get_SensorTemp(handle->scl_drv, temp);
}

static void pSCL_InitFuncPtr(scl_hal_handle_t *handle)
{
	handle->pHal_IQ_Scl_Init_Cfg = pHal_IQ_Scl_Init_Cfg;
	handle->pHal_IQ_MCNR_Cfg = pHal_IQ_MCNR_Cfg;
	handle->pHal_IQ_NLM_Cfg = pHal_IQ_NLM_Cfg;
	handle->pHal_IQ_XNR_Cfg = pHal_IQ_XNR_Cfg;
	handle->pHal_IQ_LDC_Cfg = pHal_IQ_LDC_Cfg;
	handle->pHal_IQ_GAMA_A2C_SC_Cfg = pHal_IQ_GAMA_A2C_SC_Cfg;
	handle->pHal_IQ_CCM_Cfg = pHal_IQ_CCM_Cfg;
	handle->pHal_IQ_HSV_Cfg = pHal_IQ_HSV_Cfg;
	handle->pHal_IQ_GAMA_C2A_SC_Cfg = pHal_IQ_GAMA_C2A_SC_Cfg;
	handle->pHal_IQ_R2Y_Cfg = pHal_IQ_R2Y_Cfg;
	handle->pHal_IQ_TwoDPK_Cfg = pHal_IQ_TwoDPK_Cfg;
	handle->pHal_IQ_LCE_Cfg = pHal_IQ_LCE_Cfg;
	handle->pHal_IQ_DLC_Cfg = pHal_IQ_DLC_Cfg;
	handle->pHal_IQ_UVC_Cfg = pHal_IQ_UVC_Cfg;
	handle->pHal_IQ_IHC_Cfg = pHal_IQ_IHC_Cfg;
	handle->pHal_IQ_ICC_Cfg = pHal_IQ_ICC_Cfg;
	handle->pHal_IQ_IBC_Cfg = pHal_IQ_IBC_Cfg;
	handle->pHal_IQ_FCC_Cfg = pHal_IQ_FCC_Cfg;
	handle->pHal_IQ_ACK_Cfg = pHal_IQ_ACK_Cfg;
	handle->pHal_IQ_YEE_Cfg = pHal_IQ_YEE_Cfg;
	handle->pHal_IQ_ACLUT_Cfg = pHal_IQ_ACLUT_Cfg;
	handle->pHal_IQ_WDR_GBL_Cfg = pHal_IQ_WDR_GBL_Cfg;
	handle->pHal_IQ_WDR_LOC_Cfg = pHal_IQ_WDR_LOC_Cfg;
	handle->pHal_IQ_ADJUV_Cfg = pHal_IQ_ADJUV_Cfg;
	handle->pHal_IQ_MXNR_Cfg = pHal_IQ_MXNR_Cfg;
	handle->pHal_IQ_YUVGAMA_Cfg = pHal_IQ_YUVGAMA_Cfg;
	handle->pHal_IQ_YCUVM10_Cfg = pHal_IQ_YCUVM10_Cfg;
	handle->pHal_IQ_COLORTRANS_Cfg = pHal_IQ_COLORTRANS_Cfg;
	handle->pHal_IQ_HIST_Cfg = pHal_IQ_HIST_Cfg;
	handle->pHal_IQ_HIST_Get = pHal_IQ_HIST_Get;
	handle->pHal_IQ_Get_SensorTemp = pHal_IQ_Get_SensorTemp;
}

u32 scl_handle_init(void *handle, scl_hal_handle_t *scl_hal)
{
	scl_vip_handle_init(&sclsingleton.scl_drv, NULL);
	pSCL_InitFuncPtr(&sclsingleton);
	*(scl_hal_handle_t **)handle = &sclsingleton;
	return 0;
}

u32 scl_handle_release(void *phandle)
{
	scl_hal_handle_t *handle = &sclsingleton;

	scl_vip_handle_release(&handle->scl_drv);
	return 0;
}
