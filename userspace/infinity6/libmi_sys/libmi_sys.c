/*
 * libmi_sys.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_sys.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN char g_14078[] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730094006";
HIDDEN char *g_14140;

HIDDEN extern char g_14078[];
HIDDEN extern char *g_14140;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_14140 = g_14078;
	if (midev_fd == -1) {
		midev_fd = open("/dev/mi_sys", O_RDWR);
	}
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "sys", "/dev/mi/sys", strerror(errno));
	return midev_fd;
}

MI_S32 MI_SYS_Init(void)
{
	MI_S32 s32Ret = 0x1f;
	MI_U32 u32Value = 0;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x80046900, sizeof(u32Value), &u32Value, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_Exit(void)
{
	MI_S32 s32Ret = 0x1f;
	MI_U32 u32Value = 0;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x80046901, sizeof(u32Value), &u32Value, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort,
			  MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
	MI_S32 s32Ret = 0x1f;
	struct {
		MI_SYS_ChnPort_t stSrcChnPort;
		MI_SYS_ChnPort_t stDstChnPort;
		MI_U32 u32SrcFrmrate;
		MI_U32 u32DstFrmrate;
		MI_U32 field_28;
		MI_U32 field_2c;
	} stBindChnPort;

	memcpy(&stBindChnPort.stSrcChnPort, pstSrcChnPort, sizeof(MI_SYS_ChnPort_t));
	memcpy(&stBindChnPort.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
	stBindChnPort.u32DstFrmrate = u32DstFrmrate;
	stBindChnPort.u32SrcFrmrate = u32SrcFrmrate;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40306902, sizeof(stBindChnPort),
			  &stBindChnPort, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort,
			   MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType,
			   MI_U32 u32BindParam)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnPortArg_t stChnPortArg;

	memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(MI_SYS_ChnPort_t));
	memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
	stChnPortArg.u32DstFrmrate = u32DstFrmrate;
	stChnPortArg.u32SrcFrmrate = u32SrcFrmrate;
	stChnPortArg.eBindType = eBindType;
	stChnPortArg.u32BindParam = u32BindParam;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40306903, sizeof(stChnPortArg),
			  &stChnPortArg, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnPortArg_t stChnPortArg;

	memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(MI_SYS_ChnPort_t));
	memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40306904, sizeof(stChnPortArg),
			  &stChnPortArg, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_GetVersion(MI_SYS_Version_t *pstVersion)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x80806906, sizeof(MI_SYS_Version_t),
			  pstVersion, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_GetCurPts(MI_U64 *pu64Pts)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x80086907, sizeof(MI_U64), pu64Pts, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_InitPtsBase(MI_U64 u64PtsBase)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086908, sizeof(MI_U64), &u64PtsBase, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ReadUuid(MI_U64 *u64Uuid)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x80086921, sizeof(MI_U64), u64Uuid, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_SyncPts(MI_U64 u64Pts)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086909, sizeof(MI_U64), &u64Pts, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_Mmap_t stMmap;

	stMmap.phyAddr = phyAddr;
	stMmap.u32Size = u32Size;
	stMmap.bCache = bCache;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc018690a, sizeof(stMmap),
			  &stMmap, "sys");
	

	*ppVirtualAddress = s32Ret == 0 ? stMmap.pVirtualAddress : NULL;
	return s32Ret;
}

MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_Munmap_t stMunmap;

	stMunmap.pVirtualAddress = pVirtualAddress;
	stMunmap.u32Size = u32Size;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690b, sizeof(stMunmap), &stMunmap, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_SetReg_t stSetReg;

	stSetReg.u32RegAddr = u32RegAddr;
	stSetReg.u16Value = u16Value;
	stSetReg.u16Mask = u16Mask;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690c, sizeof(stSetReg),
			  &stSetReg, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_GetReg_t stGetReg;

	

	memset(&stGetReg, 0, sizeof(stGetReg));
	stGetReg.u32RegAddr = u32RegAddr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc008690d, sizeof(stGetReg), &stGetReg, "sys");
	*pu16Value = stGetReg.u16Value;
	return s32Ret;
}

MI_S32 MI_SYS_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_SetChnPortMMAConf_t stMmaConf;

	stMmaConf.eModId = eModId;
	stMmaConf.u32DevId = u32DevId;
	stMmaConf.u32ChnId = u32ChnId;
	

	memset(stMmaConf.u8MMAHeapName, 0, sizeof(stMmaConf.u8MMAHeapName));
	strncpy((char *)stMmaConf.u8MMAHeapName, (char *)pu8MMAHeapName,
		sizeof(stMmaConf.u8MMAHeapName) - 1);
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x404c690e, sizeof(stMmaConf),
			  &stMmaConf, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId,
			    void *pu8MMAHeapName, MI_U32 u32Length)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_GetChnPortMMAConf_t stMmaConf;

	

	memset(&stMmaConf, 0, sizeof(stMmaConf));
	stMmaConf.eModId = eModId;
	stMmaConf.u32DevId = u32DevId;
	stMmaConf.u32ChnId = u32ChnId;
	stMmaConf.u32Length = u32Length;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc050690f, sizeof(stMmaConf),
			  &stMmaConf, "sys");
	memcpy(pu8MMAHeapName, stMmaConf.u8Data, ({
		MI_U32 _min1 = u32Length;
		unsigned int _min2 = sizeof(stMmaConf.u8Data);
		(void)(&_min1 == &_min2);
		_min1 < _min2 ? _min1 : _min2;
	}));
	return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf,
				 MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle,
				 MI_S32 s32TimeOutMs)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnInputPortGetBuf_t stChnPortGetBuf;

	stChnPortGetBuf.s32TimeOutMs = s32TimeOutMs;
	memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
	memcpy(&stChnPortGetBuf.stBufConf, pstBufConf, sizeof(MI_SYS_BufConf_t));
	stChnPortGetBuf.u32ExtraFlags = 0x80000000;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0c86910, sizeof(stChnPortGetBuf),
			  &stChnPortGetBuf, "sys");
	

	if (s32Ret != 0)
		return s32Ret;
	memcpy(pstBufInfo, &stChnPortGetBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
	*pBufHandle = stChnPortGetBuf.BufHandle;
	return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnInputPortPutBuf_t stChnPortPutBuf;

	stChnPortPutBuf.BufHandle = bufHandle;
	stChnPortPutBuf.stBufInfo = *pstBufInfo;
	stChnPortPutBuf.bDropBuf = bDropBuf;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40906911, sizeof(stChnPortPutBuf), &stChnPortPutBuf, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnOutputPortGetBuf_t stChnPortGetBuf;

	memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
	stChnPortGetBuf.u32ExtraFlags = 0xa0000000;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0a06912, sizeof(stChnPortGetBuf),
			  &stChnPortGetBuf, "sys");
	

	if (s32Ret != 0)
		return s32Ret;
	memcpy(pstBufInfo, &stChnPortGetBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
	*pBufHandle = stChnPortGetBuf.BufHandle;
	return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle)
{
	MI_S32 s32Ret = 0x1f;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046913, sizeof(MI_SYS_BUF_HANDLE), &bufHandle, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth,
				    MI_U32 u32BufQueueDepth)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_SetChnOutputPortDepth_t stChnPortDepth;

	memcpy(&stChnPortDepth.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
	stChnPortDepth.u32BufQueueDepth = u32BufQueueDepth;
	stChnPortDepth.u32UserFrameDepth = u32UserFrameDepth;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40186914, sizeof(stChnPortDepth),
			  &stChnPortDepth, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_GetChnOutputPortDepth_t stChnPortDepth;

	

	memset(&stChnPortDepth, 0, sizeof(stChnPortDepth));
	memcpy(&stChnPortDepth.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0186915, sizeof(stChnPortDepth),
			  &stChnPortDepth, "sys");
	if (pu32UserFrameDepth)
		*pu32UserFrameDepth = stChnPortDepth.u32UserFrameDepth;
	if (pu32BufQueueDepth)
		*pu32BufQueueDepth = stChnPortDepth.u32BufQueueDepth;
	return s32Ret;
}

MI_S32 MI_SYS_GetFd(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *ps32Fd)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnPort_Fd_t stChnPort_Fd;

	stChnPort_Fd.stChnPort = *pstChnPort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0146916, sizeof(stChnPort_Fd),
			  &stChnPort_Fd, "sys");
	

	if (s32Ret == 0)
	*ps32Fd = stChnPort_Fd.s32Fd;
	return s32Ret;
}

MI_S32 MI_SYS_CloseFd(MI_S32 s32ChnPortFd)
{
	MI_S32 s32Ret = 0;

	if (close(s32ChnPortFd) != 0)
		s32Ret = 0x1f;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046917, sizeof(s32ChnPortFd),
			  &s32ChnPortFd, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ChnPortInjectBuf(MI_SYS_BUF_HANDLE hBufHandle, MI_SYS_ChnPort_t *pstChnPort)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnPortInjectBuf_t stChnBufBlk;

	stChnBufBlk.BufHandle = hBufHandle;
	stChnBufBlk.stChnPort = *pstChnPort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40146918, sizeof(stChnBufBlk), &stChnBufBlk, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_GetBindbyDest(MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_ChnPort_t *pstSrcChnPort)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_ChnPortArg_t stChnPortArg;

	memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0306905, sizeof(stChnPortArg),
			  &stChnPortArg, "sys");
	if (s32Ret == 0)
		memcpy(pstSrcChnPort, &stChnPortArg.stSrcChnPort, sizeof(MI_SYS_ChnPort_t));
	return s32Ret;
}

MI_S32 MI_SYS_MMA_Alloc(MI_U8 *szMMAHeapName, MI_U32 blkSize, MI_PHY *pu64PhyAddr)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_Mma_Alloc_t stMmaAlloc;

	memset(stMmaAlloc.szMMAHeapName, 0, sizeof(stMmaAlloc.szMMAHeapName));
	if (szMMAHeapName != NULL) {
		if (strlen((char *)szMMAHeapName) > 31) {
			strncpy(stMmaAlloc.szMMAHeapName, (char *)szMMAHeapName, 31);
		} else {
			strncpy(stMmaAlloc.szMMAHeapName, (char *)szMMAHeapName,
				strlen((char *)szMMAHeapName));
		}
	}
	stMmaAlloc.szBufName = NULL;
	stMmaAlloc.blkSize = blkSize;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0306919, sizeof(stMmaAlloc), &stMmaAlloc, "sys");
	if (s32Ret == 0) {
		*pu64PhyAddr = stMmaAlloc.pu64PhyAddr;
	}
	return s32Ret;
}

MI_S32 MI_SYS_MMA_Free(MI_PHY phyAddr)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_Mma_Free_t stMmaFree;

	stMmaFree.phyAddr = phyAddr;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008691a, sizeof(stMmaFree), &stMmaFree, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_FlushInvCache_t stFlushInvCache;

	stFlushInvCache.pVirtualAddress = pVirtualAddress;
	stFlushInvCache.length = u32Length;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008691b, sizeof(stFlushInvCache), &stFlushInvCache, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId,
			      MI_VB_PoolListConf_t stPoolListConf)
{
	MI_S32 s32Ret = 0x1f;
	static MI_SYS_ConfDevPubPools_t stConfDevPubPools;

	stConfDevPubPools.eModule = eModule;
	stConfDevPubPools.stPoolListConf = stPoolListConf;
	stConfDevPubPools.u32DevId = u32DevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x414c691c, sizeof(stConfDevPubPools),
			  &stConfDevPubPools, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ReleaseDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId)
{
	MI_S32 s32Ret = 0x1f;
	MI_SYS_RelDevPubPools_t stRelDevPubPools;

	stRelDevPubPools.eModule = eModule;
	stRelDevPubPools.u32DevId = u32DevId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008691d, sizeof(stRelDevPubPools), &stRelDevPubPools, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ConfGloPubPools(MI_VB_PoolListConf_t stPoolListConf)
{
	static MI_SYS_ConfGloPubPools_t stConfGloPubPools;
	MI_S32 s32Ret = 0x1f;

	__builtin_memcpy(&stConfGloPubPools, &stPoolListConf, sizeof(MI_VB_PoolListConf_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4144691e, sizeof(stConfGloPubPools),
			  &stConfGloPubPools, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ReleaseGloPubPools(void)
{
	MI_S32 s32Ret = 0x1f;
	MI_U32 no_use = 0;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4004691f, sizeof(no_use), &no_use, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_Set_Vdec_UseVbPool_Flag(MI_U32 u32Value)
{
	MI_S32 s32Ret = 0x1f;

	

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046920, sizeof(MI_U32), &u32Value, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf)
{
	MI_S32 s32Ret = 0x1f;
	MI_U32 u32Length = 0;
	MI_SYS_ConfigPrivateHeap_t stConfigMMAHeap;

	memset(&stConfigMMAHeap, 0, sizeof(stConfigMMAHeap));
	stConfigMMAHeap.eInsidePrivatePoolType = pstGlobalPrivPoolConf->eConfigType;
	stConfigMMAHeap.bCreate = pstGlobalPrivPoolConf->bCreate;
	switch (stConfigMMAHeap.eInsidePrivatePoolType) {
	case E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL:
		u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName);
		if (u32Length != 0) {
			u32Length = u32Length < 31 ? u32Length : 31;
			memcpy(stConfigMMAHeap.u8MMAHeapName,
			       pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName,
			       u32Length);
		}
		stConfigMMAHeap.u32PrivateHeapSize =
			pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize;
		break;
	case E_MI_SYS_PER_CHN_PRIVATE_POOL:
		u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName);
		if (u32Length != 0) {
			u32Length = u32Length < 31 ? u32Length : 31;
			memcpy(stConfigMMAHeap.u8MMAHeapName,
			       pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName,
			       u32Length);
		}
		stConfigMMAHeap.u32PrivateHeapSize =
			pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;
		stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
		stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
		stConfigMMAHeap.u32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
		break;
	case E_MI_SYS_PER_DEV_PRIVATE_POOL:
		u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName);
		if (u32Length != 0) {
			u32Length = u32Length < 31 ? u32Length : 31;
			memcpy(stConfigMMAHeap.u8MMAHeapName,
			       pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName,
			       u32Length);
		}
		stConfigMMAHeap.u32PrivateHeapSize =
			pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize;
		stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.eModule;
		stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32Devid;
		break;
	case E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL:
		u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName);
		if (u32Length != 0) {
			

			u32Length = u32Length < 31 ? u32Length : 31;
			memcpy(stConfigMMAHeap.u8MMAHeapName,
			       pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName,
			       u32Length);
		}
		stConfigMMAHeap.u32PrivateHeapSize =
			pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize;
		stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.eModule;
		stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Devid;
		stConfigMMAHeap.u32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Channel;
		stConfigMMAHeap.u32Port = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
		break;
	default:
		return 0x1f;
	}
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x403c6922, sizeof(stConfigMMAHeap), &stConfigMMAHeap, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_MemsetPa(MI_PHY phyPa, MI_U32 u32Val, MI_U32 u32Lenth)
{
	MI_S32 s32Ret = 0xa0092012;
	MI_SYS_MemsetPaPara_t stMemsetPa;

	memset(&stMemsetPa, 0, sizeof(stMemsetPa));
	stMemsetPa.phyPa = phyPa;
	stMemsetPa.u32Val = u32Val;
	stMemsetPa.u32Lenth = u32Lenth;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106923, sizeof(stMemsetPa), &stMemsetPa, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_MemcpyPa(MI_PHY phyDst, MI_PHY phySrc, MI_U32 u32Lenth)
{
	MI_S32 s32Ret = 0xa0092012;
	MI_SYS_MemcpyPaPara_t stMemcpyPa;

	memset(&stMemcpyPa, 0, sizeof(stMemcpyPa));
	stMemcpyPa.phyDst = phyDst;
	stMemcpyPa.phySrc = phySrc;
	stMemcpyPa.u32Lenth = u32Lenth;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40186924, sizeof(stMemcpyPa),
			  &stMemcpyPa, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
	MI_S32 s32Ret = 0xa0092012;
	MI_SYS_BufFillPaPara_t stBufFillPa;

	memset(&stBufFillPa, 0, sizeof(stBufFillPa));
	memcpy(&stBufFillPa.stBuf, pstBuf, sizeof(MI_SYS_FrameData_t));
	stBufFillPa.u32Val = u32Val;
	memcpy(&stBufFillPa.stRect, pstRect, sizeof(MI_SYS_WindowRect_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40706925, sizeof(stBufFillPa),
			  &stBufFillPa, "sys");
	return s32Ret;
}

MI_S32 MI_SYS_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect,
			MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
	MI_S32 s32Ret = 0xa0092012;
	MI_SYS_BufBlitPaPara_t stBufBlitPa;

	memset(&stBufBlitPa, 0, sizeof(stBufBlitPa));
	memcpy(&stBufBlitPa.stDstBuf, pstDstBuf, sizeof(MI_SYS_FrameData_t));
	memcpy(&stBufBlitPa.stDstRect, pstDstRect, sizeof(MI_SYS_WindowRect_t));
	memcpy(&stBufBlitPa.stSrcBuf, pstSrcBuf, sizeof(MI_SYS_FrameData_t));
	memcpy(&stBufBlitPa.stSrcRect, pstSrcRect, sizeof(MI_SYS_WindowRect_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40d06926, sizeof(stBufBlitPa),
			  &stBufBlitPa, "sys");
	return s32Ret;
}

FILE_HANDLE open_yuv_file(const char *pathname, int open_for_write)
{
	FILE_HANDLE filehandle;

	filehandle = fopen(pathname, open_for_write ? "w" : "r");
	if (filehandle == 0) {
		printf("%s:%d fopen fail\n", __func__, 553);
	}
	return filehandle;
}

int read_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata)
{
	char *dst_buf;
	int i;
	int width;
	int height;

	if (filehandle == NULL) {
		printf("%s:%d filehandle is NULL invalid parameter!\n", __FUNCTION__, 571);
		return -1;
	}
	if (framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV &&
	    framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) {
		printf("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 576,
		       framedata.ePixelFormat);
		return -1;
	}
	width = framedata.u16Width;
	height = framedata.u16Height;
	switch (framedata.ePixelFormat) {
	case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
		dst_buf = framedata.pVirAddr[0];
		for (i = 0; i < height; i++) {
			if (fread(dst_buf, 1, width * 2, filehandle) != width * 2) {
				goto fail;
			}
			dst_buf += framedata.u32Stride[0];
		}
		return 0;
	case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
		dst_buf = framedata.pVirAddr[0];
		for (i = 0; i < height; i++) {
			if (fread(dst_buf, 1, width, filehandle) != width) {
				goto fail;
			}
			dst_buf += framedata.u32Stride[0];
		}
		

		dst_buf = framedata.pVirAddr[1];
		for (i = 0; i < height / 2; i++) {
			if (fread(dst_buf, 1, width, filehandle) != width) {
				goto fail;
			}
			dst_buf += framedata.u32Stride[1];
		}
		return 0;
	default:
		break;
	}
fail:
	printf("%s:%d fail\n", __FUNCTION__, 615);
	return -1;
}

int write_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata)
{
	char *dst_buf;
	int i;
	int width;
	int height;

	if (filehandle == NULL) {
		printf("%s:%d filehandle is NULL,invalid parameter!\n", __FUNCTION__, 632);
		return -1;
	}
	if (framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV &&
	    framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) {
		printf("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 637,
		       framedata.ePixelFormat);
		return -1;
	}
	width = framedata.u16Width;
	height = framedata.u16Height;
	switch (framedata.ePixelFormat) {
	case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
		dst_buf = framedata.pVirAddr[0];
		for (i = 0; i < height; i++) {
			if (fwrite(dst_buf, 1, width * 2, filehandle) != width * 2) {
				goto fail;
			}
			dst_buf += framedata.u32Stride[0];
		}
		return 0;
	case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
		dst_buf = framedata.pVirAddr[0];
		for (i = 0; i < height; i++) {
			if (fwrite(dst_buf, 1, width, filehandle) != width) {
				goto fail;
			}
			dst_buf += framedata.u32Stride[0];
		}
		

		dst_buf = framedata.pVirAddr[1];
		for (i = 0; i < height / 2; i++) {
			if (fwrite(dst_buf, 1, width, filehandle) != width) {
				goto fail;
			}
			dst_buf += framedata.u32Stride[1];
		}
		return 0;
	default:
		break;
	}
fail:
	printf("%s:%d fail\n", __FUNCTION__, 674);
	return -1;
}

void close_yuv_file(FILE_HANDLE filehandle)
{
	fclose(filehandle);
}

int reset_yuv_file(FILE_HANDLE filehandle)
{
	int res;

	res = fseek(filehandle, 0, SEEK_SET);
	return res;
}

int is_in_yuv_file_end(FILE_HANDLE filehandle)
{
	off_t res_cur;
	off_t res_end;

	

	res_cur = ftell(filehandle);
	if (res_cur < 0) {
		printf("%s:%d  fail,error", __func__, 0x2c5);
		return 0;
	}
	res_end = fseek(filehandle, 0, SEEK_END) == 0 ? ftell(filehandle) : -1;
	fseek(filehandle, res_cur, SEEK_SET);
	if (res_end < 0) {
		printf("%s:%d  fail,error", __func__, 0x2ce);
		return 0;
	}
	if (res_cur == res_end)
		return 1;
	return 0;
}

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name)
{
	char path[256];
	FILE *fp;
	

	int level = 0;

	snprintf(path, 0x100, "/proc/mi_modules/mi_%s/debug_level", name);
	fp = fopen(path, "r");
	if (fp == 0) {
		return 0;
	}
	fscanf(fp, "%d", &level);
	fclose(fp);
	return level;
}
