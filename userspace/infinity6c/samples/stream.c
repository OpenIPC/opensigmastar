#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "mi_sys.h"
#include "mi_sensor.h"
#include "mi_vif.h"
#include "mi_isp.h"
#ifndef IFLIEGEN
#include "mi_isp_general.h"
#endif
#include "mi_isp_iq.h"
#include "mi_isp_ae.h"
#include "mi_isp_cus3a_api.h"
#include "mi_scl.h"
#include "mi_venc.h"
#include "mi_ai.h"
#include "mi_rgn.h"

#define SUB_W 1280
#define SUB_H 720
#define OSD_W 128
#define OSD_H 64
#define RATE  16000

#ifdef IFLIEGEN
#define RGN_POINT stOsdChnPort.stPoint
#define RGN_OSD   stOsdChnPort
#define MAIN_COMPRESS E_MI_SYS_COMPRESS_MODE_NONE
#define HDR_BIND E_MI_SYS_BIND_TYPE_FRAME_BASE
#define HDR_3DNR E_MI_ISP_3DNR_LEVEL_OFF
#ifndef RING_PART
#define RING_PART 2
#endif
#else
#define RGN_POINT stPoint
#define RGN_OSD   unPara.stOsdChnPort
#define MAIN_COMPRESS E_MI_SYS_COMPRESS_MODE_IFC
#define HDR_BIND E_MI_SYS_BIND_TYPE_REALTIME
#define HDR_3DNR E_MI_ISP_3DNR_LEVEL2
#define RING_PART 1
#endif

#define PORT(m, d, c, p) (MI_SYS_ChnPort_t){ E_MI_MODULE_ID_##m, d, c, p }
#define CALL(x) call(#x, (int)(x))

enum codec { H264, H265, JPEG };
enum { MAIN, SUB, SNAP, STREAMS };

struct stream {
	const char *name;
	int dev, chn, port, fps, kbps;
	enum codec codec;
	int fd, frames, errors, stop, on;
	long long bytes;
	pthread_t thread;
};

static struct stream streams[STREAMS] = {
	{ "main", 0, 0, 0, 25, 4000, H264 },
	{ "sub", 0, 1, 1, 25, 1000, H264 },
	{ "snap", 8, 0, 1, 1, 0, JPEG },
};

static volatile sig_atomic_t quit;
static int failed, verbose, input_first, hdr, cap_w, cap_h, fps = 25;
static int sound_fd = -1, sound_on, sound_reads;
static long long sound_bytes;
static pthread_t sound_thread;

static void on_signal(int sig)
{
	quit = 1;
}

static int call(const char *what, int ret)
{
	if (ret)
		failed++;
	if (ret || verbose)
		fprintf(stderr, "%s = 0x%x\n", what, ret);
	return ret;
}

static int save(int fd, const void *data, size_t len)
{
	const char *p = data;

	while (len) {
		ssize_t n = write(fd, p, len);

		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			return -1;
		p += n;
		len -= n;
	}
	return 0;
}

static void *pull(void *arg)
{
	struct stream *s = arg;

	while (!s->stop) {
		MI_VENC_ChnStat_t stat = { 0 };
		MI_VENC_Pack_t packs[8] = { 0 };
		MI_VENC_Stream_t es = { 0 };

		if (MI_VENC_Query(s->dev, s->chn, &stat) || !stat.u32CurPacks) {
			usleep(4000);
			continue;
		}
		es.pstPack = packs;
		es.u32PackCount = stat.u32CurPacks > 8 ? 8 : stat.u32CurPacks;
		if (MI_VENC_GetStream(s->dev, s->chn, &es, 100)) {
			s->errors++;
			continue;
		}
		for (MI_U32 i = 0; i < es.u32PackCount; i++) {
			size_t len = packs[i].u32Len - packs[i].u32Offset;

			if (save(s->fd, packs[i].pu8Addr + packs[i].u32Offset, len))
				s->errors++;
			s->bytes += len;
		}
		s->frames++;
		if (MI_VENC_ReleaseStream(s->dev, s->chn, &es))
			s->errors++;
	}
	return NULL;
}

static void *sound(void *arg)
{
	while (sound_on) {
		MI_AI_Data_t d = { 0 };

		if (MI_AI_Read(0, 0, &d, NULL, 200))
			continue;
		sound_reads++;
		sound_bytes += d.u32Byte[0];
		save(sound_fd, d.apvBuffer[0], d.u32Byte[0]);
		MI_AI_ReleaseData(0, 0, &d, NULL);
	}
	return NULL;
}

static int bind_ports(MI_SYS_ChnPort_t src, MI_SYS_ChnPort_t dst, int out_fps, MI_SYS_BindType_e type, MI_U32 param)
{
	return MI_SYS_BindChnPort2(0, &src, &dst, fps, out_fps, type, param);
}

static int unbind_ports(MI_SYS_ChnPort_t src, MI_SYS_ChnPort_t dst)
{
	return MI_SYS_UnBindChnPort(0, &src, &dst);
}

static int camera_start(void)
{
	MI_SNR_PlaneInfo_t plane = { 0 };
	MI_SNR_PADInfo_t pad = { 0 };
	MI_VIF_GroupAttr_t group = {
		.eIntfMode = E_MI_VIF_MODE_MIPI,
		.eWorkMode = E_MI_VIF_WORK_MODE_1MULTIPLEX,
		.eClkEdge = E_MI_VIF_CLK_EDGE_DOUBLE,
		.u32GroupStitchMask = E_MI_VIF_GROUPMASK_ID0,
	};
	MI_VIF_DevAttr_t dev = { 0 };
	MI_VIF_OutputPortAttr_t vif = { 0 };
	MI_ISP_DevAttr_t isp_dev = { E_MI_ISP_DEVICEMASK_ID0 };
	MI_ISP_ChannelAttr_t isp = { .u32SensorBindId = E_MI_ISP_SENSOR0 };
	MI_ISP_ChnParam_t param = {
		.e3DNRLevel = hdr ? HDR_3DNR : E_MI_ISP_3DNR_LEVEL2,
	};
	MI_ISP_OutPortParam_t out = { .ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 };

	if (CALL(MI_SNR_SetPlaneMode(0, hdr)) || CALL(MI_SNR_SetRes(0, 0)) || CALL(MI_SNR_SetFps(0, fps)) ||
	    CALL(MI_SNR_Enable(0)) || CALL(MI_SNR_GetPlaneInfo(0, 0, &plane)) || CALL(MI_SNR_GetPadInfo(0, &pad)))
		return -1;
	if (hdr) {
		group.eHDRType = (MI_VIF_HDRType_e)pad.eHDRMode;
		param.eHDRType = (MI_ISP_HDRType_e)pad.eHDRMode;
	}
	cap_w = plane.stCapRect.u16Width;
	cap_h = plane.stCapRect.u16Height;
	dev.eInputPixel = RGB_BAYER_PIXEL(plane.ePixPrecision, plane.eBayerId);
	dev.stInputRect = plane.stCapRect;
	vif.stCapRect = plane.stCapRect;
	vif.stDestSize.u16Width = cap_w;
	vif.stDestSize.u16Height = cap_h;
	vif.ePixFormat = dev.eInputPixel;
	if (CALL(MI_VIF_CreateDevGroup(0, &group)) || CALL(MI_VIF_SetDevAttr(0, &dev)) || CALL(MI_VIF_EnableDev(0)) ||
	    CALL(MI_VIF_SetOutputPortAttr(0, 0, &vif)) || CALL(MI_VIF_EnableOutputPort(0, 0)))
		return -1;
	if (CALL(MI_ISP_CreateDevice(0, &isp_dev)) || CALL(MI_ISP_CreateChannel(0, 0, &isp)) ||
	    CALL(MI_ISP_SetChnParam(0, 0, &param)) || CALL(MI_ISP_StartChannel(0, 0)) ||
	    CALL(MI_ISP_SetOutputPortParam(0, 0, 0, &out)) || CALL(MI_ISP_EnableOutputPort(0, 0, 0)))
		return -1;
	return CALL(bind_ports(PORT(VIF, 0, 0, 0), PORT(ISP, 0, 0, 0), fps,
			       hdr ? HDR_BIND : E_MI_SYS_BIND_TYPE_REALTIME, 0));
}

static void camera_stop(void)
{
	CALL(unbind_ports(PORT(VIF, 0, 0, 0), PORT(ISP, 0, 0, 0)));
	CALL(MI_ISP_DisableOutputPort(0, 0, 0));
	CALL(MI_ISP_StopChannel(0, 0));
	CALL(MI_ISP_DestroyChannel(0, 0));
	CALL(MI_ISP_DestoryDevice(0));
	CALL(MI_VIF_DisableOutputPort(0, 0));
	CALL(MI_VIF_DisableDev(0));
	CALL(MI_VIF_DestroyDevGroup(0));
	CALL(MI_SNR_Disable(0));
}

static void camera_tune(const char *file)
{
	MI_ISP_IQ_ParamInitInfoType_t init = { 0 };
	MI_ISP_AE_ExpoLimitType_t limit = { 0 };
	MI_U32 got = 0;
	int i;

	for (i = 0; i < 200; i++) {
		if (!MI_ISP_IQ_GetParaInitStatus(0, 0, &init) && init.stParaAPI.bFlag == 1)
			break;
		usleep(10000);
	}
	if (file)
		CALL(MI_ISP_ApiCmdLoadBinFile(0, 0, (char *)file, 1234));
	if (!CALL(MI_ISP_AE_GetExposureLimit(0, 0, &limit))) {
		limit.u32MaxShutterUS = 1000000 / fps;
		CALL(MI_ISP_AE_SetExposureLimit(0, 0, &limit));
	}
	for (i = 0; i < 40; i++) {
		if (CALL(MI_SNR_SetFps(0, fps)) || CALL(MI_SNR_GetFps(0, &got)) || got + 1 >= fps)
			break;
		usleep(50000);
	}
}

static int scaler_port(int port, int w, int h, MI_SYS_CompressMode_e compress)
{
	MI_SYS_ChnPort_t out = PORT(SCL, 0, 0, port);
	MI_SCL_OutPortParam_t param = {
		.stSCLOutputSize = { w, h },
		.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420,
		.eCompressMode = compress,
	};

	return CALL(MI_SCL_SetOutputPortParam(0, 0, port, &param)) || CALL(MI_SCL_EnableOutputPort(0, 0, port)) ||
	       CALL(MI_SYS_SetChnOutputPortDepth(0, &out, 0, 4));
}

static int scaler_start(void)
{
	MI_SCL_DevAttr_t dev = { 7 };
	MI_SCL_ChannelAttr_t chn = { 0 };

	if (CALL(MI_SCL_CreateDevice(0, &dev)) || CALL(MI_SCL_CreateChannel(0, 0, &chn)) ||
	    CALL(MI_SCL_StartChannel(0, 0)) || scaler_port(0, cap_w, cap_h, MAIN_COMPRESS) ||
	    scaler_port(1, SUB_W, SUB_H, E_MI_SYS_COMPRESS_MODE_NONE))
		return -1;
	return CALL(bind_ports(PORT(ISP, 0, 0, 0), PORT(SCL, 0, 0, 0), fps, E_MI_SYS_BIND_TYPE_REALTIME, 0));
}

static void scaler_stop(void)
{
	CALL(MI_SCL_DisableOutputPort(0, 0, 0));
	CALL(MI_SCL_DisableOutputPort(0, 0, 1));
	CALL(MI_SCL_StopChannel(0, 0));
	CALL(MI_SCL_DestroyChannel(0, 0));
	CALL(MI_SCL_DestroyDevice(0));
}

static int ring_pool(int on)
{
	MI_SYS_GlobalPrivPoolConfig_t pool = { .eConfigType = E_MI_SYS_PER_DEV_PRIVATE_RING_POOL, .bCreate = on };

	pool.uConfig.stpreDevPrivRingPoolConfig.eModule = E_MI_MODULE_ID_SCL;
	pool.uConfig.stpreDevPrivRingPoolConfig.u16MaxWidth = cap_w;
	pool.uConfig.stpreDevPrivRingPoolConfig.u16MaxHeight = cap_h;
	pool.uConfig.stpreDevPrivRingPoolConfig.u16RingLine = cap_h / RING_PART;
	return CALL(MI_SYS_ConfigPrivateMMAPool(0, &pool));
}

static int encoder_create(struct stream *s)
{
	int w = s->port ? SUB_W : cap_w, h = s->port ? SUB_H : cap_h;
	MI_VENC_InputSourceConfig_t source = { E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA };
	MI_VENC_ChnAttr_t attr = { 0 };

	switch (s->codec) {
	case JPEG:
		attr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
		attr.stVeAttr.stAttrJpeg = (MI_VENC_AttrJpeg_t){ w, h, w * h, TRUE, w, h, FALSE, 0 };
		attr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
		attr.stRcAttr.stAttrMjpegFixQp = (MI_VENC_AttrMjpegFixQp_t){ fps, 1, 70 };
		break;
	case H265:
		attr.stVeAttr.eType = E_MI_VENC_MODTYPE_H265E;
		attr.stVeAttr.stAttrH265e = (MI_VENC_AttrH265_t){ w, h, w * h / 2, 0, TRUE, w, h, 0, 1 };
		attr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_H265CBR;
		attr.stRcAttr.stAttrH265Cbr = (MI_VENC_AttrH265Cbr_t){ fps, 1, fps, 1, s->kbps * 1000, 0 };
		break;
	default:
		attr.stVeAttr.eType = E_MI_VENC_MODTYPE_H264E;
		attr.stVeAttr.stAttrH264e = (MI_VENC_AttrH264_t){ w, h, w * h / 2, 1, TRUE, w, h, 0, 1 };
		attr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_H264CBR;
		attr.stRcAttr.stAttrH264Cbr = (MI_VENC_AttrH264Cbr_t){ fps, 1, fps, 1, s->kbps * 1000, 0 };
	}
	if (CALL(MI_VENC_CreateChn(s->dev, s->chn, &attr)))
		return -1;
	if (s->port || !CALL(MI_VENC_SetInputSourceConfig(s->dev, s->chn, &source)))
		return 0;
	CALL(MI_VENC_DestroyChn(s->dev, s->chn));
	return -1;
}

static void encoder_halt(struct stream *s)
{
	int i, ret = 0;

	for (i = 0; i < 100; i++) {
		ret = MI_VENC_StopRecvPic(s->dev, s->chn);
		if (ret != MI_ERR_VENC_BUSY)
			break;
		usleep(10000);
	}
	call("MI_VENC_StopRecvPic", ret);
}

static int encoder_start(struct stream *s)
{
	MI_SYS_ChnPort_t src = PORT(SCL, 0, 0, s->port), dst = PORT(VENC, s->dev, s->chn, 0);

	if (encoder_create(s))
		return -1;
	if (s->port ? CALL(bind_ports(src, dst, s->fps, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0))
		    : CALL(bind_ports(src, dst, s->fps, E_MI_SYS_BIND_TYPE_HW_RING, cap_h / RING_PART)))
		goto destroy;
	if (CALL(MI_VENC_StartRecvPic(s->dev, s->chn)))
		goto unbind;
	s->stop = 0;
	s->on = !pthread_create(&s->thread, NULL, pull, s);
	if (s->on)
		return 0;
	encoder_halt(s);
unbind:
	CALL(unbind_ports(src, dst));
destroy:
	CALL(MI_VENC_DestroyChn(s->dev, s->chn));
	return -1;
}

static void encoder_stop(struct stream *s)
{
	if (!s->on)
		return;
	s->stop = 1;
	pthread_join(s->thread, NULL);
	s->on = 0;
	if (!input_first)
		encoder_halt(s);
	CALL(unbind_ports(PORT(SCL, 0, 0, s->port), PORT(VENC, s->dev, s->chn, 0)));
	CALL(MI_VENC_DestroyChn(s->dev, s->chn));
}

static MI_RGN_ChnPort_t osd_port(struct stream *s)
{
	if (!s->port)
		return (MI_RGN_ChnPort_t){ E_MI_MODULE_ID_SCL, 0, 0, s->port };
	return (MI_RGN_ChnPort_t){ E_MI_MODULE_ID_VENC, s->dev, s->chn, 0 };
}

static void osd_start(void)
{
	static MI_U16 pixels[OSD_W * OSD_H];
	static MI_RGN_PaletteTable_t palette;
	MI_RGN_Attr_t attr = { .eType = E_MI_RGN_TYPE_OSD };
	MI_RGN_Bitmap_t bitmap = { .ePixelFormat = E_MI_RGN_PIXEL_FORMAT_ARGB1555 };
	MI_RGN_ChnPortParam_t param = { .bShow = TRUE, .RGN_POINT = { 32, 32 } };
	int i;

	for (i = 0; i < OSD_W * OSD_H; i++)
		pixels[i] = (i / OSD_W / 8 + i % OSD_W / 8) & 1 ? 0xfc00 : 0xffff;
	attr.stOsdInitParam.ePixelFmt = bitmap.ePixelFormat;
	attr.stOsdInitParam.stSize = (MI_RGN_Size_t){ OSD_W, OSD_H };
	bitmap.stSize = attr.stOsdInitParam.stSize;
	bitmap.pData = pixels;
	param.RGN_OSD.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = 255;
	CALL(MI_RGN_Init(0, &palette));
	CALL(MI_RGN_Create(0, 0, &attr));
	CALL(MI_RGN_SetBitMap(0, 0, &bitmap));
	for (i = 0; i < STREAMS; i++) {
		MI_RGN_ChnPort_t to = osd_port(&streams[i]);

		CALL(MI_RGN_AttachToChn(0, 0, &to, &param));
	}
}

static void osd_stop(void)
{
	int i;

	for (i = 0; i < STREAMS; i++) {
		MI_RGN_ChnPort_t to = osd_port(&streams[i]);

		CALL(MI_RGN_DetachFromChn(0, 0, &to));
	}
	CALL(MI_RGN_Destroy(0, 0));
	CALL(MI_RGN_DeInit(0));
}

static void sound_start(void)
{
	MI_AI_Attr_t attr = { E_MI_AUDIO_FORMAT_PCM_S16_LE, E_MI_AUDIO_SOUND_MODE_MONO, RATE, 1024, TRUE };
	MI_AI_If_e input[1] = { E_MI_AI_IF_ADC_AB };
	MI_SYS_ChnPort_t out = PORT(AI, 0, 0, 0);

	if (sound_fd < 0 || CALL(MI_AI_Open(0, &attr)))
		return;
	CALL(MI_SYS_SetChnOutputPortDepth(0, &out, 2, 4));
	CALL(MI_AI_AttachIf(0, input, 1));
	CALL(MI_AI_EnableChnGroup(0, 0));
	sound_on = 1;
	if (pthread_create(&sound_thread, NULL, sound, NULL))
		sound_on = 0;
}

static void sound_stop(void)
{
	if (!sound_on)
		return;
	sound_on = 0;
	pthread_join(sound_thread, NULL);
	CALL(MI_AI_DisableChnGroup(0, 0));
	CALL(MI_AI_Close(0));
}

static int create(const char *dir, const char *name)
{
	char path[256];
	int fd;

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	fd = open(path, O_CREAT | O_TRUNC | O_WRONLY, 0644);
	if (fd < 0)
		perror(path);
	return fd;
}

static double now(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}

static void usage(const char *name)
{
	fprintf(stderr,
		"usage: %s [options] directory\n"
		"  -t seconds   how long to run (10)\n"
		"  -c codec     main stream, h264 or h265 (h264)\n"
		"  -b kbps      main stream bit rate (4000)\n"
		"  -f fps       frame rate (25)\n"
		"  -q file      sensor tuning file\n"
		"  -H           two exposures for each frame (HDR), if the sensor has it\n"
		"  -o           write the main stream to standard output\n"
		"  -r count     close and reopen the main stream while the others run\n"
		"  -x           cut the input off before stopping the encoder\n"
		"  -v           print every call\n",
		name);
	exit(2);
}

int main(int argc, char **argv)
{
	MI_VENC_InitParam_t init = { 0 };
	const char *tuning = NULL, *dir;
	int opt, i, seconds = 10, restarts = 0, to_stdout = 0;
	double start, end, next;

	while ((opt = getopt(argc, argv, "t:c:b:f:q:Hor:xv")) != -1) {
		switch (opt) {
		case 't': seconds = atoi(optarg); break;
		case 'c': streams[MAIN].codec = !strcmp(optarg, "h265") ? H265 : H264; break;
		case 'b': streams[MAIN].kbps = atoi(optarg); break;
		case 'f': fps = atoi(optarg); break;
		case 'q': tuning = optarg; break;
		case 'H': hdr = 1; break;
		case 'o': to_stdout = 1; break;
		case 'r': restarts = atoi(optarg); break;
		case 'x': input_first = 1; break;
		case 'v': verbose = 1; break;
		default: usage(argv[0]);
		}
	}
	if (optind != argc - 1 || fps < 1 || fps > 60 || seconds < 1 || restarts < 0)
		usage(argv[0]);
	dir = argv[optind];
	streams[MAIN].fps = streams[SUB].fps = fps;
	streams[MAIN].fd = to_stdout ? 1 : create(dir, streams[MAIN].codec == H265 ? "main.265" : "main.264");
	streams[SUB].fd = create(dir, "sub.264");
	streams[SNAP].fd = create(dir, "snap.mjpg");
	sound_fd = create(dir, "sound.pcm");
	for (i = 0; i < STREAMS; i++)
		if (streams[i].fd < 0)
			return 1;
	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);
	signal(SIGPIPE, SIG_IGN);

	if (CALL(MI_SYS_Init(0)) || camera_start() || scaler_start() || ring_pool(1))
		return 1;
	init.u32MaxWidth = cap_w;
	init.u32MaxHeight = cap_h;
	CALL(MI_VENC_CreateDev(0, &init));
	CALL(MI_VENC_CreateDev(8, &init));
	for (i = 0; i < STREAMS; i++)
		encoder_start(&streams[i]);
	osd_start();
	camera_tune(tuning);
	sound_start();

	start = now();
	end = start + seconds;
	next = restarts ? start + (double)seconds / (restarts + 1) : end;
	while (!quit && now() < end) {
		usleep(50000);
		if (now() < next || next >= end)
			continue;
		next += (double)seconds / (restarts + 1);
		encoder_stop(&streams[MAIN]);
		if (encoder_start(&streams[MAIN])) {
			streams[MAIN].errors++;
			next = end;
		}
	}
	end = now();

	sound_stop();
	osd_stop();
	if (input_first) {
		for (i = 0; i < STREAMS; i++)
			streams[i].stop = 1;
		CALL(unbind_ports(PORT(ISP, 0, 0, 0), PORT(SCL, 0, 0, 0)));
	}
	for (i = 0; i < STREAMS; i++)
		encoder_stop(&streams[i]);
	ring_pool(0);
	CALL(MI_VENC_DestroyDev(8));
	CALL(MI_VENC_DestroyDev(0));
	if (!input_first)
		CALL(unbind_ports(PORT(ISP, 0, 0, 0), PORT(SCL, 0, 0, 0)));
	scaler_stop();
	camera_stop();
	CALL(MI_SYS_Exit(0));

	for (i = 0; i < STREAMS; i++) {
		struct stream *s = &streams[i];

		fprintf(stderr, "%s: %d frames, %lld bytes, %d errors, %.2f fps\n", s->name, s->frames, s->bytes, s->errors,
			s->frames / (end - start));
		if (s->errors || !s->frames)
			failed++;
	}
	fprintf(stderr, "sound: %d reads, %lld bytes\n", sound_reads, sound_bytes);
	fprintf(stderr, "failed calls and streams: %d\n", failed);
	return failed ? 1 : 0;
}
