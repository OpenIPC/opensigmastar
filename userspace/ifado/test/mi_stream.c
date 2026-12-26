#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>
#include "mi_sys.h"
#include "mi_sensor.h"
#include "mi_vif.h"
#include "mi_isp.h"
#include "mi_isp_cus3a_api.h"
#include "mi_scl.h"
#include "mi_venc.h"
#include "mi_rgn.h"
#include "mi_iqserver.h"

static int fails;

#define T(x) ({ MI_S32 _r = (x); if (_r) { printf("FAIL %s = 0x%x\n", #x, _r); fails++; } _r; })

struct stream {
	MI_VENC_ModType_e type;
	MI_U32 w, h;
	int ring, got, fd;
	size_t bytes;
	FILE *f;
};

static const char *const ext[] = { "h264", "h265", "jpg", "nv12" };
static const char *dir, *iq;
static struct stream st[4];
static int nst, frames = 30, cycles = 1, osd, tune, nr = 1, fps = 30, res;
static MI_SYS_ChnPort_t vif = { E_MI_MODULE_ID_VIF, 0, 0, 0 };
static MI_SYS_ChnPort_t isp = { E_MI_MODULE_ID_ISP, 0, 0, 0 };
static MI_U32 snr_w, snr_h;

static MI_SYS_ChnPort_t scl_port(int i) { return (MI_SYS_ChnPort_t){ E_MI_MODULE_ID_SCL, 0, 0, i }; }
static int venc_dev(int i) { return st[i].type == E_MI_VENC_MODTYPE_JPEGE ? 8 : 0; }
static MI_SYS_ChnPort_t venc_port(int i) { return (MI_SYS_ChnPort_t){ E_MI_MODULE_ID_VENC, venc_dev(i), i, 0 }; }

static int venc_start(int i)
{
	MI_VENC_ChnAttr_t ca;
	MI_VENC_InputSourceConfig_t is = { 0 };
	struct stream *s = &st[i];

	memset(&ca, 0, sizeof(ca));
	ca.stVeAttr.eType = s->type;
	if (s->type == E_MI_VENC_MODTYPE_JPEGE) {
		ca.stVeAttr.stAttrJpeg.u32MaxPicWidth = s->w;
		ca.stVeAttr.stAttrJpeg.u32MaxPicHeight = s->h;
		ca.stVeAttr.stAttrJpeg.u32PicWidth = s->w;
		ca.stVeAttr.stAttrJpeg.u32PicHeight = s->h;
		ca.stVeAttr.stAttrJpeg.bByFrame = TRUE;
		ca.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
		ca.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = fps;
		ca.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
		ca.stRcAttr.stAttrMjpegFixQp.u32Qfactor = 60;
	} else {
		ca.stVeAttr.stAttrH265e.u32MaxPicWidth = s->w;
		ca.stVeAttr.stAttrH265e.u32MaxPicHeight = s->h;
		ca.stVeAttr.stAttrH265e.u32PicWidth = s->w;
		ca.stVeAttr.stAttrH265e.u32PicHeight = s->h;
		ca.stVeAttr.stAttrH265e.bByFrame = TRUE;
		if (s->type == E_MI_VENC_MODTYPE_H265E) {
			ca.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_H265CBR;
			ca.stRcAttr.stAttrH265Cbr.u32Gop = 30;
			ca.stRcAttr.stAttrH265Cbr.u32SrcFrmRateNum = fps;
			ca.stRcAttr.stAttrH265Cbr.u32SrcFrmRateDen = 1;
			ca.stRcAttr.stAttrH265Cbr.u32BitRate = 2000000;
		} else {
			ca.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_H264CBR;
			ca.stRcAttr.stAttrH264Cbr.u32Gop = 30;
			ca.stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum = fps;
			ca.stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen = 1;
			ca.stRcAttr.stAttrH264Cbr.u32BitRate = 2000000;
		}
	}
	if (T(MI_VENC_CreateChn(venc_dev(i), i, &ca)))
		return -1;
	if (s->ring) {
		is.eInputSrcBufferMode = E_MI_VENC_INPUT_MODE_RING_ONE_FRM;
		if (T(MI_VENC_SetInputSourceConfig(venc_dev(i), i, &is)))
			return -1;
	}
	if (T(MI_VENC_StartRecvPic(venc_dev(i), i)))
		return -1;
	s->fd = MI_VENC_GetFd(venc_dev(i), i);
	if (s->fd < 0) {
		printf("FAIL MI_VENC_GetFd = 0x%x\n", s->fd);
		return -1;
	}
	MI_SYS_ChnPort_t a = scl_port(i), b = venc_port(i);
	return T(MI_SYS_BindChnPort(0, &a, &b, fps, fps,
				     s->ring ? E_MI_SYS_BIND_TYPE_HW_RING : E_MI_SYS_BIND_TYPE_FRAME_BASE,
				     s->ring ? s->h : 0));
}

static int start(void)
{
	MI_SNR_PlaneInfo_t pi;
	MI_SNR_PADInfo_t pd;
	MI_VIF_GroupAttr_t ga;
	MI_VIF_DevAttr_t da;
	MI_VIF_OutputPortAttr_t va;
	MI_ISP_DevAttr_t ida;
	MI_ISP_ChannelAttr_t ica;
	MI_ISP_OutPortParam_t iop;
	MI_ISP_ChnParam_t icp;
	MI_SYS_WindowRect_t crop;
	MI_SCL_DevAttr_t sda;
	MI_SCL_ChannelAttr_t sca;
	int i, h26 = 0, jpg = 0;

	if (T(MI_SNR_SetPlaneMode(0, FALSE)) || T(MI_SNR_SetRes(0, res)) || T(MI_SNR_Enable(0)))
		return -1;
	MI_SNR_SetFps(0, fps);
	memset(&pi, 0, sizeof(pi));
	memset(&pd, 0, sizeof(pd));
	if (T(MI_SNR_GetPadInfo(0, &pd)) || T(MI_SNR_GetPlaneInfo(0, 0, &pi)))
		return -1;
	snr_w = pi.stCapRect.u16Width;
	snr_h = pi.stCapRect.u16Height;
	crop = (MI_SYS_WindowRect_t){ 0, 0, snr_w, snr_h };

	memset(&ga, 0, sizeof(ga));
	ga.eIntfMode = E_MI_VIF_MODE_MIPI;
	ga.eWorkMode = E_MI_VIF_WORK_MODE_1MULTIPLEX;
	ga.eHDRType = E_MI_VIF_HDR_TYPE_OFF;
	ga.eClkEdge = E_MI_VIF_CLK_EDGE_DOUBLE;
	ga.u32GroupStitchMask = E_MI_VIF_GROUPMASK_ID0;
	if (T(MI_VIF_CreateDevGroup(0, &ga)))
		return -1;
	memset(&da, 0, sizeof(da));
	da.eInputPixel = (MI_SYS_PixelFormat_e)RGB_BAYER_PIXEL(pi.ePixPrecision, pi.eBayerId);
	da.stInputRect = pi.stCapRect;
	if (T(MI_VIF_SetDevAttr(0, &da)) || T(MI_VIF_EnableDev(0)))
		return -1;
	memset(&va, 0, sizeof(va));
	va.stCapRect = pi.stCapRect;
	va.stDestSize.u16Width = snr_w;
	va.stDestSize.u16Height = snr_h;
	va.ePixFormat = da.eInputPixel;
	va.eFrameRate = E_MI_VIF_FRAMERATE_FULL;
	if (T(MI_VIF_SetOutputPortAttr(0, 0, &va)) || T(MI_VIF_EnableOutputPort(0, 0)))
		return -1;

	memset(&ida, 0, sizeof(ida));
	ida.u32DevStitchMask = E_MI_ISP_DEVICEMASK_ID0;
	if (T(MI_ISP_CreateDevice(0, &ida)))
		return -1;
	memset(&ica, 0, sizeof(ica));
	ica.u32SensorBindId = E_MI_ISP_SENSOR0;
	if (T(MI_ISP_CreateChannel(0, 0, &ica)))
		return -1;
	memset(&icp, 0, sizeof(icp));
	icp.e3DNRLevel = nr;
	if (iq)
		T(MI_ISP_ApiCmdLoadBinFile(0, 0, (char *)iq, 1234));
	if (T(MI_ISP_SetChnParam(0, 0, &icp)) || T(MI_ISP_StartChannel(0, 0)))
		return -1;
	memset(&iop, 0, sizeof(iop));
	iop.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
	if (T(MI_ISP_SetOutputPortParam(0, 0, 0, &iop)) || T(MI_ISP_EnableOutputPort(0, 0, 0)))
		return -1;
	if (T(MI_SYS_BindChnPort(0, &vif, &isp, fps, fps, E_MI_SYS_BIND_TYPE_REALTIME, 0)))
		return -1;

	memset(&sda, 0, sizeof(sda));
	for (i = 0; i < nst; i++)
		sda.u32NeedUseHWOutPortMask |= E_MI_SCL_HWSCL0 << i;
	if (T(MI_SCL_CreateDevice(0, &sda)))
		return -1;
	memset(&sca, 0, sizeof(sca));
	if (T(MI_SCL_CreateChannel(0, 0, &sca)) || T(MI_SCL_StartChannel(0, 0)))
		return -1;
	for (i = 0; i < nst; i++) {
		MI_SCL_OutPortParam_t sop;
		MI_SYS_ChnPort_t p = scl_port(i);

		if (!st[i].w) {
			st[i].w = snr_w;
			st[i].h = snr_h;
		}
		memset(&sop, 0, sizeof(sop));
		sop.stSCLOutCropRect = crop;
		sop.stSCLOutputSize.u16Width = st[i].w;
		sop.stSCLOutputSize.u16Height = st[i].h;
		sop.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
		if (T(MI_SCL_SetOutputPortParam(0, 0, i, &sop)) || T(MI_SCL_EnableOutputPort(0, 0, i)))
			return -1;
		if (st[i].type == E_MI_VENC_MODTYPE_MAX && T(MI_SYS_SetChnOutputPortDepth(0, &p, 2, 4)))
			return -1;
		h26 |= st[i].type == E_MI_VENC_MODTYPE_H264E || st[i].type == E_MI_VENC_MODTYPE_H265E;
		jpg |= st[i].type == E_MI_VENC_MODTYPE_JPEGE;
	}
	if (T(MI_SYS_BindChnPort(0, &isp, &(MI_SYS_ChnPort_t){ E_MI_MODULE_ID_SCL, 0, 0, 0 }, fps, fps,
				  E_MI_SYS_BIND_TYPE_REALTIME, 0)))
		return -1;
	if (h26) {
		MI_VENC_InitParam_t ip = { snr_w, (snr_h + 15) & ~15 };

		if (T(MI_VENC_CreateDev(0, &ip)))
			return -1;
	}
	if (jpg) {
		MI_VENC_InitParam_t ip = { snr_w, (snr_h + 15) & ~15 };

		if (T(MI_VENC_CreateDev(8, &ip)))
			return -1;
	}
	for (i = 0; i < nst; i++)
		if (st[i].type != E_MI_VENC_MODTYPE_MAX && venc_start(i))
			return -1;
	return 0;
}

static void osd_start(void)
{
	MI_RGN_PaletteTable_t pal;
	MI_RGN_Attr_t ra;
	MI_RGN_ChnPort_t cp = { E_MI_MODULE_ID_SCL, 0, 0, 0 };
	MI_RGN_ChnPortParam_t pp;
	MI_RGN_CanvasInfo_t ci;
	int x, y;

	memset(&pal, 0, sizeof(pal));
	if (T(MI_RGN_Init(0, &pal)))
		return;
	memset(&ra, 0, sizeof(ra));
	ra.eType = E_MI_RGN_TYPE_OSD;
	ra.stOsdInitParam.ePixelFmt = E_MI_RGN_PIXEL_FORMAT_ARGB1555;
	ra.stOsdInitParam.stSize.u32Width = 128;
	ra.stOsdInitParam.stSize.u32Height = 64;
	if (T(MI_RGN_Create(0, 0, &ra)))
		return;
	memset(&ci, 0, sizeof(ci));
	if (!T(MI_RGN_GetCanvasInfo(0, 0, &ci))) {
		for (y = 0; y < 64; y++)
			for (x = 0; x < 128; x++)
				((unsigned short *)((char *)(unsigned long)ci.virtAddr + y * ci.u32Stride))[x] =
					0x8000 | (x < 64 ? 0x7c00 : 0x03e0);
		T(MI_RGN_UpdateCanvas(0, 0));
	}
	memset(&pp, 0, sizeof(pp));
	pp.bShow = TRUE;
	pp.stOsdChnPort.stPoint.u32X = 64;
	pp.stOsdChnPort.stPoint.u32Y = 32;
	T(MI_RGN_AttachToChn(0, 0, &cp, &pp));
}

static void osd_stop(void)
{
	MI_RGN_ChnPort_t cp = { E_MI_MODULE_ID_SCL, 0, 0, 0 };

	T(MI_RGN_DetachFromChn(0, 0, &cp));
	T(MI_RGN_Destroy(0, 0));
	T(MI_RGN_DeInit(0));
}

static void stop(void)
{
	int i, h26 = 0, jpg = 0;

	for (i = 0; i < nst; i++) {
		MI_SYS_ChnPort_t a = scl_port(i), b = venc_port(i);

		if (st[i].type == E_MI_VENC_MODTYPE_MAX)
			continue;
		T(MI_VENC_CloseFd(venc_dev(i), i));
		T(MI_VENC_StopRecvPic(venc_dev(i), i));
		T(MI_SYS_UnBindChnPort(0, &a, &b));
		T(MI_VENC_DestroyChn(venc_dev(i), i));
		h26 |= venc_dev(i) == 0;
		jpg |= venc_dev(i) == 8;
	}
	if (h26)
		T(MI_VENC_DestroyDev(0));
	if (jpg)
		T(MI_VENC_DestroyDev(8));
	T(MI_SYS_UnBindChnPort(0, &isp, &(MI_SYS_ChnPort_t){ E_MI_MODULE_ID_SCL, 0, 0, 0 }));
	for (i = 0; i < nst; i++)
		T(MI_SCL_DisableOutputPort(0, 0, i));
	T(MI_SCL_StopChannel(0, 0));
	T(MI_SCL_DestroyChannel(0, 0));
	T(MI_SCL_DestroyDevice(0));
	T(MI_SYS_UnBindChnPort(0, &vif, &isp));
	T(MI_ISP_DisableOutputPort(0, 0, 0));
	T(MI_ISP_StopChannel(0, 0));
	T(MI_ISP_DestroyChannel(0, 0));
	T(MI_ISP_DestoryDevice(0));
	T(MI_VIF_DisableOutputPort(0, 0));
	T(MI_VIF_DisableDev(0));
	T(MI_VIF_DestroyDevGroup(0));
	T(MI_SNR_Disable(0));
}

static int ext_of(int i)
{
	switch (st[i].type) {
	case E_MI_VENC_MODTYPE_H264E: return 0;
	case E_MI_VENC_MODTYPE_H265E: return 1;
	case E_MI_VENC_MODTYPE_JPEGE: return 2;
	default: return 3;
	}
}

static int wait_any(void)
{
	struct pollfd p[4];
	int i, n = 0, yuv = 0;

	for (i = 0; i < nst; i++) {
		if (st[i].got >= frames)
			continue;
		if (st[i].type == E_MI_VENC_MODTYPE_MAX)
			yuv = 1;
		else
			p[n++] = (struct pollfd){ st[i].fd, POLLIN, 0 };
	}
	return poll(p, n, yuv ? 5 : 200);
}

static double now(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}

static int take(int i)
{
	struct stream *s = &st[i];
	MI_U32 k;

	if (s->type != E_MI_VENC_MODTYPE_MAX) {
		MI_VENC_ChnStat_t cs;
		MI_VENC_Stream_t vs;
		MI_VENC_Pack_t pk[8];

		memset(&vs, 0, sizeof(vs));
		memset(&cs, 0, sizeof(cs));
		vs.pstPack = pk;
		if (MI_VENC_Query(venc_dev(i), i, &cs) || !cs.u32CurPacks)
			return 0;
		vs.u32PackCount = cs.u32CurPacks > 8 ? 8 : cs.u32CurPacks;
		if (MI_VENC_GetStream(venc_dev(i), i, &vs, 0))
			return 0;
		for (k = 0; k < vs.u32PackCount; k++) {
			s->bytes += pk[k].u32Len;
			if (s->f)
				fwrite((void *)(unsigned long)pk[k].pu8Addr, 1, pk[k].u32Len, s->f);
		}
		T(MI_VENC_ReleaseStream(venc_dev(i), i, &vs));
	} else {
		MI_SYS_ChnPort_t p = scl_port(i);
		MI_SYS_BufInfo_t bi;
		MI_SYS_BUF_HANDLE h;
		MI_U32 y;

		if (MI_SYS_ChnOutputPortGetBuf(&p, &bi, &h))
			return 0;
		if (s->f && s->got == frames - 1) {
			for (y = 0; y < bi.stFrameData.u16Height; y++)
				fwrite((char *)bi.stFrameData.pVirAddr[0] + y * bi.stFrameData.u32Stride[0], 1,
				       bi.stFrameData.u16Width, s->f);
			for (y = 0; y < bi.stFrameData.u16Height / 2; y++)
				fwrite((char *)bi.stFrameData.pVirAddr[1] + y * bi.stFrameData.u32Stride[1], 1,
				       bi.stFrameData.u16Width, s->f);
		}
		s->bytes += bi.stFrameData.u32BufSize;
		T(MI_SYS_ChnOutputPortPutBuf(h));
	}
	s->got++;
	return 1;
}

int main(int argc, char **argv)
{
	int c, i, o, done, bad = 0, n;
	double t0, t;

	setvbuf(stdout, NULL, _IOLBF, 0);
	while ((o = getopt(argc, argv, "n:c:s:d:i:of:3:r:q")) != -1) {
		switch (o) {
		case 'n': frames = atoi(optarg); break;
		case 'c': cycles = atoi(optarg); break;
		case 'd': dir = optarg; break;
		case 'i': iq = optarg; break;
		case 'o': osd = 1; break;
		case 'q': tune = 1; break;
		case 'f': fps = atoi(optarg); break;
		case '3': nr = atoi(optarg); break;
		case 'r': res = atoi(optarg); break;
		case 's': {
			char k[16] = "", m[8] = "";

			if (nst == 4)
				return 2;
			n = sscanf(optarg, "%15[^:]:%ux%u:%7s", k, &st[nst].w, &st[nst].h, m);
			st[nst].type = !strcmp(k, "h264") ? E_MI_VENC_MODTYPE_H264E :
				       !strcmp(k, "h265") ? E_MI_VENC_MODTYPE_H265E :
				       !strcmp(k, "jpeg") ? E_MI_VENC_MODTYPE_JPEGE : E_MI_VENC_MODTYPE_MAX;
			st[nst].ring = n == 4 && !strcmp(m, "ring");
			nst++;
			break;
		}
		default:
			fprintf(stderr, "mi_stream [-n frames] [-c start/stop cycles] [-f fps] [-r sensor mode]\n"
				"  [-3 3DNR level] [-o] (OSD) [-q] (server for the tuning tool) [-i ISP tuning .bin] [-d directory for the streams]\n"
				"  -s h264|h265|jpeg|yuv[:WxH[:ring]] ...\n");
			return 2;
		}
	}
	if (!nst)
		st[nst++].type = E_MI_VENC_MODTYPE_H265E;
	if (T(MI_SYS_Init(0)))
		return 1;
	for (c = 1; c <= cycles && !bad; c++) {
		fails = 0;
		for (i = 0; i < nst; i++) {
			char p[256];

			st[i].got = st[i].bytes = 0;
			st[i].fd = -1;
			st[i].f = NULL;
			if (dir && c == cycles) {
				snprintf(p, sizeof(p), "%s/s%d.%s", dir, i, ext[ext_of(i)]);
				st[i].f = fopen(p, "w");
				if (!st[i].f)
					perror(p);
			}
		}
		if (start()) {
			printf("cycle %d START-FAIL\n", c);
			bad = 1;
		} else {
			if (osd)
				osd_start();
			if (tune)
				T(MI_IQSERVER_Open());
			t0 = now();
			do {
				done = 1;
				wait_any();
				for (i = 0; i < nst; i++) {
					if (st[i].got < frames)
						take(i);
					done &= st[i].got >= frames;
				}
				t = now() - t0;
			} while (!done && t < 10 + frames / 5);
			if (tune) {
				T(MI_IQSERVER_Close());
				sleep(2);
			}
			if (osd)
				osd_stop();
			for (i = 0; i < nst; i++)
				printf("@@COUNT c%d.s%d=%d/%d,%uB,%dms\n", c, i, st[i].got, frames,
				       (unsigned)st[i].bytes, (int)(t * 1000));
			bad |= !done;
		}
		stop();
		bad |= fails;
		printf("cycle %d %ux%u %s\n", c, snr_w, snr_h, bad ? "FAIL" : "PASS");
		for (i = 0; i < nst; i++)
			if (st[i].f)
				fclose(st[i].f);
	}
	MI_SYS_Exit(0);
	return bad;
}
