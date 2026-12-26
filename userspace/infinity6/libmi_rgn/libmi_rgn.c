/*
 * libmi_rgn.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_rgn.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN MI_RGN_CanvasUserAddr_t _gstCanvasUsrAddr[1024];
HIDDEN pthread_mutex_t _gstCanvasAddrMutex;
HIDDEN MI_U8 g_12064[168] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730093939";
HIDDEN MI_U8 *g_1212c;

HIDDEN extern MI_U8 g_12064[168];
HIDDEN extern MI_U8 *g_1212c;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_1212c = g_12064;
	if (midev_fd == -1)
		midev_fd = open("/dev/mi_rgn", O_RDWR);
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "rgn", "/dev/mi/rgn", strerror(errno));
	return midev_fd;
}

static void unmap_canvas(MI_U32 u32First, MI_U32 u32End)
{
	pthread_mutex_lock(&_gstCanvasAddrMutex);
	for (; u32First < u32End; u32First++) {
		if (_gstCanvasUsrAddr[u32First].pUsrAddr != NULL)
			MI_SYS_Munmap(_gstCanvasUsrAddr[u32First].pUsrAddr, _gstCanvasUsrAddr[u32First].u32Size);
		_gstCanvasUsrAddr[u32First].pUsrAddr = NULL;
		_gstCanvasUsrAddr[u32First].u32Size = 0;
	}
	pthread_mutex_unlock(&_gstCanvasAddrMutex);
}

MI_S32 MI_RGN_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
	MI_S32 s32Ret = 0xa0032012;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046900, sizeof(pstPaletteTable), &pstPaletteTable, "rgn");
	unmap_canvas(0, 1024);
	return s32Ret;
}

MI_S32 MI_RGN_DeInit(void)
{
	MI_S32 s32Ret = 0xa0032012;

	s32Ret = ({
		int __rval = ioctl(_MI_WRAPPER_DEVICE_Open(), 0x6901, 0);
		if (__rval == -1)
			printf("[%s] failed to ioctl 0x%08x!(%s)\n", "rgn", 0x6901, strerror(errno));
		__rval;
	});
	unmap_canvas(0, 1024);
	return s32Ret;
}

MI_S32 MI_RGN_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_CreatePara_t stCreate;

	memset(&stCreate, 0, sizeof(stCreate));
	stCreate.hHandle = hHandle;
	memcpy(&stCreate.stRegion, pstRegion, sizeof(MI_RGN_Attr_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40146902, sizeof(stCreate), &stCreate, "rgn");
	return s32Ret;
}

MI_S32 MI_RGN_Destroy(MI_RGN_HANDLE hHandle)
{
	MI_S32 s32Ret = 0xa0032012;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046903, sizeof(hHandle), &hHandle, "rgn");
	if (s32Ret == 0 && hHandle < 1024)
		unmap_canvas(hHandle, hHandle + 1);
	return s32Ret;
}

MI_S32 MI_RGN_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_CreatePara_t stGetAttr;

	memset(&stGetAttr, 0, sizeof(stGetAttr));
	stGetAttr.hHandle = hHandle;
	memcpy(&stGetAttr.stRegion, pstRegion, sizeof(MI_RGN_Attr_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0146904, sizeof(stGetAttr), &stGetAttr, "rgn");
	if (s32Ret == 0)
		memcpy(pstRegion, &stGetAttr.stRegion, sizeof(MI_RGN_Attr_t));
	return s32Ret;
}

MI_S32 MI_RGN_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_SetBitMapPara_t stSetBitMap;

	memset(&stSetBitMap, 0, sizeof(stSetBitMap));
	stSetBitMap.hHandle = hHandle;
	memcpy(&stSetBitMap.stBitmap, pstBitmap, sizeof(MI_RGN_Bitmap_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40146905, sizeof(stSetBitMap), &stSetBitMap, "rgn");
	return s32Ret;
}

MI_S32 MI_RGN_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_AttachToChnPara_t stAttachToChn;

	memset(&stAttachToChn, 0, sizeof(stAttachToChn));
	stAttachToChn.hHandle = hHandle;
	memcpy(&stAttachToChn.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
	memcpy(&stAttachToChn.stChnAttr, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x403c6906, sizeof(stAttachToChn), &stAttachToChn, "rgn");
	return s32Ret;
}

MI_S32 MI_RGN_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_DetachFromChnPara_t stDetachFromChn;

	memset(&stDetachFromChn, 0, sizeof(stDetachFromChn));
	stDetachFromChn.hHandle = hHandle;
	memcpy(&stDetachFromChn.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40146907, sizeof(stDetachFromChn), &stDetachFromChn, "rgn");
	return s32Ret;
}

MI_S32 MI_RGN_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_AttachToChnPara_t stSetDisplayAttr;

	memset(&stSetDisplayAttr, 0, sizeof(stSetDisplayAttr));
	stSetDisplayAttr.hHandle = hHandle;
	memcpy(&stSetDisplayAttr.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
	memcpy(&stSetDisplayAttr.stChnAttr, pstChnPortAttr, sizeof(MI_RGN_ChnPortParam_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x403c6908, sizeof(stSetDisplayAttr), &stSetDisplayAttr, "rgn");
	return s32Ret;
}

MI_S32 MI_RGN_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_AttachToChnPara_t stGetDisplayAttr;

	memset(&stGetDisplayAttr, 0, sizeof(stGetDisplayAttr));
	stGetDisplayAttr.hHandle = hHandle;
	memcpy(&stGetDisplayAttr.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc03c6909, sizeof(stGetDisplayAttr), &stGetDisplayAttr, "rgn");
	if (s32Ret == 0)
		memcpy(pstChnPortAttr, &stGetDisplayAttr.stChnAttr, sizeof(MI_RGN_ChnPortParam_t));
	return s32Ret;
}

MI_S32 MI_RGN_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_GetCanvasInfoPara_t stGetCanvasInfo;

	memset(&stGetCanvasInfo, 0, sizeof(stGetCanvasInfo));
	stGetCanvasInfo.hHandle = hHandle;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc028690a, sizeof(stGetCanvasInfo), &stGetCanvasInfo, "rgn");
	if (s32Ret == 0) {
		pthread_mutex_lock(&_gstCanvasAddrMutex);
		if (_gstCanvasUsrAddr[hHandle].pUsrAddr == NULL) {
			MI_U32 u32ApplySize;
			void *pAddr = NULL;

			u32ApplySize = stGetCanvasInfo.stCanvasInfo.u32Stride * stGetCanvasInfo.stCanvasInfo.stSize.u32Height;
			s32Ret = MI_SYS_Mmap(stGetCanvasInfo.stCanvasInfo.phyAddr, u32ApplySize, &pAddr, 1);
			if (s32Ret != 0 || pAddr == NULL) {
				pthread_mutex_unlock(&_gstCanvasAddrMutex);
				s32Ret = 0xa0032011;
				return s32Ret;
			}
			s32Ret = 0;
			_gstCanvasUsrAddr[hHandle].pUsrAddr = pAddr;
			_gstCanvasUsrAddr[hHandle].u32Size = u32ApplySize;
		}
		stGetCanvasInfo.stCanvasInfo.virtAddr = (MI_VIRT)_gstCanvasUsrAddr[hHandle].pUsrAddr;
		pthread_mutex_unlock(&_gstCanvasAddrMutex);
		memcpy(pstCanvasInfo, &stGetCanvasInfo.stCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
	}
	return s32Ret;
}

MI_S32 MI_RGN_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
	MI_S32 s32Ret = 0xa0032012;

	

	if (hHandle >= 1024)
		return 0xa0032001;
	pthread_mutex_lock(&_gstCanvasAddrMutex);
	if (_gstCanvasUsrAddr[hHandle].pUsrAddr != NULL) {
		s32Ret = MI_SYS_FlushInvCache(_gstCanvasUsrAddr[hHandle].pUsrAddr, _gstCanvasUsrAddr[hHandle].u32Size);
		if (s32Ret != 0) {
			s32Ret = 0xa0032011;
			pthread_mutex_unlock(&_gstCanvasAddrMutex);
			return s32Ret;
		}
		s32Ret = MI_SYS_Munmap(_gstCanvasUsrAddr[hHandle].pUsrAddr, _gstCanvasUsrAddr[hHandle].u32Size);
		if (s32Ret != 0) {
			s32Ret = 0xa0032011;
			pthread_mutex_unlock(&_gstCanvasAddrMutex);
			return s32Ret;
		}
		s32Ret = 0;
		_gstCanvasUsrAddr[hHandle].pUsrAddr = NULL;
		_gstCanvasUsrAddr[hHandle].u32Size = 0;
	}
	pthread_mutex_unlock(&_gstCanvasAddrMutex);
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4004690b, sizeof(hHandle), &hHandle, "rgn");
	return s32Ret;
}

MI_S32 MI_RGN_ScaleRect(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasSize, MI_RGN_Size_t *pstScreenSize)
{
	MI_S32 s32Ret = 0xa0032012;
	MI_RGN_ScaleRectPara_t stScaleRect;

	memset(&stScaleRect, 0, sizeof(stScaleRect));
	memcpy(&stScaleRect.stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
	memcpy(&stScaleRect.stCanvasSize, pstCanvasSize, sizeof(MI_RGN_Size_t));
	memcpy(&stScaleRect.stScreenSize, pstScreenSize, sizeof(MI_RGN_Size_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4020690c, sizeof(stScaleRect), &stScaleRect, "rgn");
	return s32Ret;
}
