#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include "mi_sys.h"
#include "mi_venc.h"

struct chn {
	int used, den, dev, id, type, w, h, pw, ph, fd, num, rc, slice;
	MI_U32 mode;
	FILE *f;
};

static struct chn ch[8];
static int devs[10], quiet;
static const char *dir;

static MI_U32 crc(MI_U32 c, const unsigned char *p, size_t n)
{
	static MI_U32 t[256];
	MI_U32 i, k, v;

	if (!t[1])
		for (i = 0; i < 256; i++) {
			for (v = i, k = 0; k < 8; k++)
				v = v & 1 ? v >> 1 ^ 0xedb88320 : v >> 1;
			t[i] = v;
		}
	for (c = ~c; n--; p++)
		c = c >> 8 ^ t[(c ^ *p) & 255];
	return ~c;
}

static int res(const struct chn *c, const char *name, MI_S32 r)
{
	printf("VENC c%d %s = 0x%x\n", c->id, name, r);
	return r;
}

static void words(const struct chn *c, const char *name, MI_S32 r, const void *p, size_t n)
{
	const MI_U32 *w = p;
	size_t i;

	printf("VENC c%d %s = 0x%x:", c->id, name, r);
	for (i = 0; i < n / 4; i++)
		printf(" %x", w[i]);
	printf("\n");
}

#define GET(c, fn, type) do { type _v; memset(&_v, 0, sizeof(_v)); \
	MI_S32 _r = MI_VENC_##fn((c)->dev, (c)->id, &_v); words(c, #fn, _r, &_v, sizeof(_v)); } while (0)
#define SET(c, fn, v) res(c, #fn, MI_VENC_##fn((c)->dev, (c)->id, &(v)))

static void rc_attr(struct chn *c, MI_VENC_RcAttr_t *a, int v, int gop, int fps)
{
	int base = c->type == E_MI_VENC_MODTYPE_H265E ? E_MI_VENC_RC_MODE_H265CBR : E_MI_VENC_RC_MODE_H264CBR;

	memset(a, 0, sizeof(*a));
	if (c->type == E_MI_VENC_MODTYPE_JPEGE) {
		a->eRcMode = E_MI_VENC_RC_MODE_MJPEGCBR + c->rc;
		if (c->rc == 2)
			a->stAttrMjpegFixQp = (MI_VENC_AttrMjpegFixQp_t){ fps, c->den, v };
		else
			a->stAttrMjpegCbr = (MI_VENC_AttrMjpegCbr_t){ v * 1000, fps, c->den };
		return;
	}
	a->eRcMode = c->rc == 5 ? E_MI_VENC_RC_MODE_CVBR : base + c->rc;
	switch (c->rc) {
	case 0:
		a->stAttrCbr = (MI_VENC_AttrCbr_t){ gop, 1, fps, 1, v * 1000, 0 };
		break;
	case 1:
		a->stAttrVbr = (MI_VENC_AttrVbr_t){ gop, 1, fps, 1, v * 1000, 45, 20 };
		break;
	case 2:
		a->stAttrFixQp = (MI_VENC_AttrFixQp_t){ gop, fps, 1, v, v + 3 };
		break;
	case 3:
		a->stAttrAvbr = (MI_VENC_AttrAvbr_t){ gop, 1, fps, 1, v * 1000, 45, 20 };
		break;
	case 4:
		a->stAttrUbr = (MI_VENC_AttrUbr_t){ gop, 1, fps, 1, v * 1000, 45, 20, 0 };
		break;
	default:
		a->stAttrCvbr = (MI_VENC_AttrCvbr_t){ gop, 1, fps, 1, v * 1000, 1, 4, v * 800, v * 200 };
	}
}

static void get_all(struct chn *c)
{
	MI_VENC_RoiCfg_t roi;
	int i;

	GET(c, GetChnAttr, MI_VENC_ChnAttr_t);
	GET(c, GetRcParam, MI_VENC_RcParam_t);
	GET(c, GetCrop, MI_VENC_CropCfg_t);
	GET(c, GetMaxStreamCnt, MI_U32);
	GET(c, GetFrameLostStrategy, MI_VENC_ParamFrameLost_t);
	GET(c, GetSuperFrameCfg, MI_VENC_SuperFrameCfg_t);
	GET(c, GetRcPriority, MI_VENC_RcPriority_e);
	if (c->type == E_MI_VENC_MODTYPE_JPEGE) {
		GET(c, GetJpegParam, MI_VENC_ParamJpeg_t);
		return;
	}
	for (i = 0; i < 8; i++) {
		memset(&roi, 0, sizeof(roi));
		words(c, "GetRoiCfg", MI_VENC_GetRoiCfg(c->dev, c->id, i, &roi), &roi, sizeof(roi));
	}
	GET(c, GetRoiBgFrameRate, MI_VENC_RoiBgFrameRate_t);
	GET(c, GetRefParam, MI_VENC_ParamRef_t);
	GET(c, GetIntraRefresh, MI_VENC_IntraRefresh_t);
	GET(c, GetDeBreathCfg, MI_VENC_DeBreathCfg_t);
	if (c->type == E_MI_VENC_MODTYPE_H264E) {
		GET(c, GetH264SliceSplit, MI_VENC_ParamH264SliceSplit_t);
		GET(c, GetH264Trans, MI_VENC_ParamH264Trans_t);
		GET(c, GetH264Entropy, MI_VENC_ParamH264Entropy_t);
		GET(c, GetH264Dblk, MI_VENC_ParamH264Dblk_t);
		GET(c, GetH264Vui, MI_VENC_ParamH264Vui_t);
	} else {
		GET(c, GetH265SliceSplit, MI_VENC_ParamH265SliceSplit_t);
		GET(c, GetH265Trans, MI_VENC_ParamH265Trans_t);
		GET(c, GetH265Dblk, MI_VENC_ParamH265Dblk_t);
		GET(c, GetH265Vui, MI_VENC_ParamH265Vui_t);
	}
}

static int create(struct chn *c, const char *a)
{
	char k[8] = "", rc[8] = "";
	static const char *const m[] = { "cbr", "vbr", "fixqp", "avbr", "ubr", "cvbr" };
	int v = 1000, gop = 10, fps = 30, i;
	MI_VENC_ChnAttr_t at;

	c->den = 1;
	sscanf(a, "%7[^:]:%dx%d:%7[^:]:%d:%d:%d/%d", k, &c->w, &c->h, rc, &v, &gop, &fps, &c->den);
	c->type = !strcmp(k, "h265") ? E_MI_VENC_MODTYPE_H265E : !strcmp(k, "jpeg") ? E_MI_VENC_MODTYPE_JPEGE :
		  E_MI_VENC_MODTYPE_H264E;
	c->dev = c->type == E_MI_VENC_MODTYPE_JPEGE ? 8 : 0;
	c->pw = c->w;
	c->ph = c->h;
	c->num = 0;
	for (c->rc = i = 0; i < 6; i++)
		if (!strcmp(rc, m[i]))
			c->rc = i;
	if (!devs[c->dev]++) {
		MI_VENC_InitParam_t ip = { 2560, 1440 };

		res(c, "CreateDev", MI_VENC_CreateDev(c->dev, &ip));
	}
	memset(&at, 0, sizeof(at));
	at.stVeAttr.eType = c->type;
	if (c->type == E_MI_VENC_MODTYPE_JPEGE)
		at.stVeAttr.stAttrJpeg = (MI_VENC_AttrJpeg_t){ c->w, c->h, 0, TRUE, c->w, c->h, FALSE, 0 };
	else
		at.stVeAttr.stAttrH264e = (MI_VENC_AttrH264_t){ c->w, c->h, 0, 0, TRUE, c->w, c->h, 0, 1 };
	rc_attr(c, &at.stRcAttr, v, gop, fps);
	if (res(c, "CreateChn", MI_VENC_CreateChn(c->dev, c->id, &at)))
		return -1;
	c->used = 1;
	if (dir) {
		char p[128];

		snprintf(p, sizeof(p), "%s/c%d.%s", dir, c->id, k);
		c->f = fopen(p, "w");
	}
	return 0;
}

static void feed(struct chn *c, int n)
{
	MI_SYS_ChnPort_t p = { E_MI_MODULE_ID_VENC, c->dev, c->id, 0 };
	MI_SYS_BufConf_t bc;
	MI_SYS_BufInfo_t bi;
	MI_SYS_BUF_HANDLE h;
	unsigned seed = n * 7919 + c->id;
	int x, y, bx = (n * 12) % (c->pw - 64), by = (n * 6) % (c->ph - 64);
	MI_S32 r;

	memset(&bc, 0, sizeof(bc));
	bc.eBufType = E_MI_SYS_BUFDATA_FRAME;
	bc.u64TargetPts = n * 33333ull;
	bc.stFrameCfg.u16Width = c->pw;
	bc.stFrameCfg.u16Height = c->ph;
	bc.stFrameCfg.eFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
	bc.stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
	memset(&bi, 0, sizeof(bi));
	r = MI_SYS_ChnInputPortGetBuf(&p, &bc, &bi, &h, 1000);
	if (r) {
		res(c, "GetBuf", r);
		return;
	}
	for (y = 0; y < c->ph; y++) {
		unsigned char *d = (unsigned char *)bi.stFrameData.pVirAddr[0] + y * bi.stFrameData.u32Stride[0];

		for (x = 0; x < c->pw; x++)
			d[x] = 40 + (x * 120 / c->pw) + ((x ^ y) & 31);
		for (x = 0; x < c->pw; x += 13) {
			seed = seed * 1103515245 + 12345;
			d[x] += seed >> 28;
		}
		if (y >= by && y < by + 64)
			memset(d + bx, 200 + (y & 15), 64);
	}
	for (y = 0; y < c->ph / 2; y++) {
		unsigned char *d = (unsigned char *)bi.stFrameData.pVirAddr[1] + y * bi.stFrameData.u32Stride[1];

		for (x = 0; x < c->pw; x++)
			d[x] = 128 + ((x & 1 ? y : x) >> 4);
	}
	bi.u64Pts = n * 33333ull;
	bi.bEndOfStream = 0;
	r = MI_SYS_ChnInputPortPutBuf(h, &bi, FALSE);
	if (r)
		res(c, "PutBuf", r);
}

static int take(struct chn *c, int ms)
{
	MI_VENC_ChnStat_t cs;
	MI_VENC_Stream_t vs;
	MI_VENC_Pack_t pk[16];
	struct pollfd p = { c->fd, POLLIN, 0 };
	MI_U32 k, j, n = 0, v = 0;
	const MI_U32 *w;
	MI_S32 r;

	if (poll(&p, 1, ms) <= 0)
		return 0;
	memset(&cs, 0, sizeof(cs));
	memset(&vs, 0, sizeof(vs));
	memset(pk, 0, sizeof(pk));
	r = MI_VENC_Query(c->dev, c->id, &cs);
	if (r || !cs.u32CurPacks) {
		res(c, "Query", r);
		return 0;
	}
	vs.pstPack = pk;
	vs.u32PackCount = cs.u32CurPacks > 16 ? 16 : cs.u32CurPacks;
	r = MI_VENC_GetStream(c->dev, c->id, &vs, 40);
	if (r) {
		res(c, "GetStream", r);
		return 0;
	}
	for (k = 0; k < vs.u32PackCount; k++) {
		n += pk[k].u32Len;
		v = crc(v, (void *)(unsigned long)pk[k].pu8Addr, pk[k].u32Len);
		if (c->f)
			fwrite((void *)(unsigned long)pk[k].pu8Addr, 1, pk[k].u32Len, c->f);
	}
	if (!quiet) {
		printf("VENC c%d frame %d: %u bytes crc %08x seq %u packs %u:", c->id, c->num, n, v, vs.u32Seq, vs.u32PackCount);
		for (k = 0; k < vs.u32PackCount; k++) {
			printf(" [t%d %u end%d qp%u poc%d n%u", pk[k].stDataType.eH264EType, pk[k].u32Len, pk[k].bFrameEnd,
			       pk[k].u8FrameQP, pk[k].s32PocNum, pk[k].u32DataNum);
			for (j = 0; j < pk[k].u32DataNum && j < 8; j++)
				printf(" %d@%u+%u", pk[k].asackInfo[j].stPackType.eH264EType, pk[k].asackInfo[j].u32PackOffset,
				       pk[k].asackInfo[j].u32PackLength);
			printf("]");
		}
		w = (const MI_U32 *)&vs.stH264Info;
		for (k = 0; k < sizeof(vs.stH264Info) / 4; k++)
			printf(" %x", w[k]);
		printf("\n");
	}
	r = MI_VENC_ReleaseStream(c->dev, c->id, &vs);
	if (r)
		res(c, "ReleaseStream", r);
	c->num++;
	return 1;
}

static void encode(unsigned mask, int n)
{
	static int no;
	int i, k;

	for (k = 0; k < n; k++, no++) {
		for (i = 0; i < 8; i++)
			if (mask & 1 << i)
				feed(&ch[i], no);
		for (i = 0; i < 8; i++)
			if ((mask & 1 << i) && !take(&ch[i], 1500))
				printf("VENC c%d input %d: no stream\n", i, no);
	}
}

static void destroy(struct chn *c)
{
	if (!c->used)
		return;
	if (c->fd > 0) {
		res(c, "CloseFd", MI_VENC_CloseFd(c->dev, c->id));
		res(c, "StopRecvPic", MI_VENC_StopRecvPic(c->dev, c->id));
	}
	c->fd = 0;
	res(c, "DestroyChn", MI_VENC_DestroyChn(c->dev, c->id));
	if (!--devs[c->dev])
		res(c, "DestroyDev", MI_VENC_DestroyDev(c->dev));
	if (c->f)
		fclose(c->f);
	c->f = NULL;
	c->used = 0;
}

struct head {
	MI_S32 dev, chn;
	MI_U64 handle;
	MI_U64 flags, pts, seq, eos, pa;
	MI_U32 len, wait;
	MI_U8 qp;
	MI_S32 poc;
	MI_U32 gradient;
};

static int raw(struct chn *c, const char *name, int fd, unsigned long nr, void *arg)
{
	struct { MI_U16 soc; MI_S32 size; MI_U64 arg; } w = { 0, nr >> 16 & 0x3fff, (unsigned long)arg };

	return res(c, name, ioctl(fd, nr, &w));
}

static void badargs(struct chn *c)
{
	static const int dev[] = { 1, 3, 9, 10, 1000, -1 };
	MI_VENC_InitParam_t ip = { 640, 480 }, huge = { 0x10000, 0x10000 };
	MI_VENC_RoiCfg_t roi = { 2, TRUE, FALSE, -8, { 0xffffffc0, 0, 128, 64 } };
	MI_VENC_CropCfg_t crop = { TRUE, { 0xffffff00, 0, 512, 480 } };
	struct head h = { c->dev, c->id, 0x1000 };
	struct { MI_S32 dev, chn; MI_U64 handle; } rel = { c->dev, c->id, 0x1000 };
	MI_VENC_ChnAttr_t at;
	MI_U32 i;
	int fd;

	for (i = 0; i < sizeof(dev) / sizeof(dev[0]); i++) {
		printf("VENC dev %d create 0x%x", dev[i], MI_VENC_CreateDev(dev[i], &ip));
		printf(" destroy 0x%x\n", MI_VENC_DestroyDev(dev[i]));
	}
	res(c, "huge CreateDev", MI_VENC_CreateDev(8, &huge));
	res(c, "crop overflow", MI_VENC_SetCrop(c->dev, c->id, &crop));
	res(c, "roi overflow", MI_VENC_SetRoiCfg(c->dev, c->id, &roi));
	res(c, "max stream 0", MI_VENC_SetMaxStreamCnt(c->dev, c->id, 0));
	if (!MI_VENC_GetChnAttr(c->dev, c->id, &at)) {
		at.stVeAttr.stAttrH264e.u32PicWidth = 0x10000;
		at.stVeAttr.stAttrH264e.u32PicHeight = 0x10000;
		res(c, "huge picture", MI_VENC_SetChnAttr(c->dev, c->id, &at));
		MI_VENC_GetChnAttr(c->dev, c->id, &at);
		at.stVeAttr.stAttrH264e.u32PicHeight = c->h * 2;
		res(c, "high picture", MI_VENC_SetChnAttr(c->dev, c->id, &at));
	}
	fd = open("/dev/mi_venc", O_RDWR);
	raw(c, "head of no pool", fd, _IOWR('i', 57, struct head), &h);
	raw(c, "release of no pool", fd, _IOW('i', 60, rel), &rel);
	raw(c, "frame of no pool", fd, _IOW('i', 69, rel), &rel);
}

static void op(char *s)
{
	char *cmd = s, *arg, *val;
	struct chn *c;
	unsigned mask = 0;
	int a[8] = { 0 }, n;

	arg = strchr(s, ':');
	if (!arg)
		return;
	*arg++ = 0;
	val = strchr(arg, ':');
	if (val)
		*val++ = 0;
	else
		val = "";
	for (; *arg; arg++)
		if (*arg >= '0' && *arg < '8')
			mask |= 1 << (*arg - '0');
	if (!mask)
		return;
	c = &ch[__builtin_ctz(mask)];
	c->id = c - ch;
	n = sscanf(val, "%d,%d,%d,%d,%d,%d,%d,%d", a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6, a + 7);
	if (!strcmp(cmd, "new")) {
		if (!create(c, val)) {
			res(c, "StartRecvPic", MI_VENC_StartRecvPic(c->dev, c->id));
			c->fd = MI_VENC_GetFd(c->dev, c->id);
		}
	} else if (!strcmp(cmd, "create")) {
		create(c, val);
	} else if (!strcmp(cmd, "start")) {
		if (n > 0) {
			MI_VENC_RecvPicParam_t rp = { a[0] };

			SET(c, StartRecvPicEx, rp);
		} else {
			res(c, "StartRecvPic", MI_VENC_StartRecvPic(c->dev, c->id));
		}
		if (c->fd <= 0)
			c->fd = MI_VENC_GetFd(c->dev, c->id);
	} else if (!strcmp(cmd, "stop")) {
		res(c, "StopRecvPic", MI_VENC_StopRecvPic(c->dev, c->id));
	} else if (!strcmp(cmd, "reset")) {
		res(c, "ResetChn", MI_VENC_ResetChn(c->dev, c->id));
	} else if (!strcmp(cmd, "del")) {
		destroy(c);
	} else if (!strcmp(cmd, "enc")) {
		encode(mask, a[0]);
	} else if (!strcmp(cmd, "get")) {
		get_all(c);
	} else if (!strcmp(cmd, "idr")) {
		res(c, "RequestIdr", MI_VENC_RequestIdr(c->dev, c->id, a[0]));
	} else if (!strcmp(cmd, "size")) {
		MI_VENC_ChnAttr_t at;

		sscanf(val, "%dx%d", &c->pw, &c->ph);
		res(c, "GetChnAttr", MI_VENC_GetChnAttr(c->dev, c->id, &at));
		if (c->type == E_MI_VENC_MODTYPE_JPEGE) {
			at.stVeAttr.stAttrJpeg.u32PicWidth = c->pw;
			at.stVeAttr.stAttrJpeg.u32PicHeight = c->ph;
		} else {
			at.stVeAttr.stAttrH264e.u32PicWidth = c->pw;
			at.stVeAttr.stAttrH264e.u32PicHeight = c->ph;
		}
		SET(c, SetChnAttr, at);
	} else if (!strcmp(cmd, "rc")) {
		MI_VENC_ChnAttr_t at;

		res(c, "GetChnAttr", MI_VENC_GetChnAttr(c->dev, c->id, &at));
		c->rc = a[0];
		rc_attr(c, &at.stRcAttr, a[1], n > 2 ? a[2] : 10, n > 3 ? a[3] : 30);
		SET(c, SetChnAttr, at);
	} else if (!strcmp(cmd, "crop")) {
		MI_VENC_CropCfg_t v = { a[2] != 0, { a[0], a[1], a[2], a[3] } };

		SET(c, SetCrop, v);
	} else if (!strcmp(cmd, "roi")) {
		MI_VENC_RoiCfg_t v = { a[0], a[1], a[2], a[3], { a[4], a[5], a[6], a[7] } };

		SET(c, SetRoiCfg, v);
	} else if (!strcmp(cmd, "bg")) {
		MI_VENC_RoiBgFrameRate_t v = { a[0], a[1] };

		SET(c, SetRoiBgFrameRate, v);
	} else if (!strcmp(cmd, "slice")) {
		MI_VENC_ParamH264SliceSplit_t v = { a[0] != 0, a[0] };
		MI_VENC_ParamH265SliceSplit_t w = { a[0] != 0, a[0] };

		if (c->type == E_MI_VENC_MODTYPE_H265E)
			SET(c, SetH265SliceSplit, w);
		else
			SET(c, SetH264SliceSplit, v);
	} else if (!strcmp(cmd, "trans")) {
		MI_VENC_ParamH264Trans_t v = { a[0], a[1], a[2] };
		MI_VENC_ParamH265Trans_t w = { a[0], a[1], a[2] };

		if (c->type == E_MI_VENC_MODTYPE_H265E)
			SET(c, SetH265Trans, w);
		else
			SET(c, SetH264Trans, v);
	} else if (!strcmp(cmd, "entropy")) {
		MI_VENC_ParamH264Entropy_t v = { a[0], a[1] };

		SET(c, SetH264Entropy, v);
	} else if (!strcmp(cmd, "dblk")) {
		MI_VENC_ParamH264Dblk_t v = { a[0], a[1], a[2] };
		MI_VENC_ParamH265Dblk_t w = { a[0], a[1], a[2] };

		if (c->type == E_MI_VENC_MODTYPE_H265E)
			SET(c, SetH265Dblk, w);
		else
			SET(c, SetH264Dblk, v);
	} else if (!strcmp(cmd, "vui")) {
		static MI_VENC_ParamH264Vui_t v = { { 1, 255, 1, 1, 4, 3 }, { 1, 1, 1, 60 }, { 1, 5, 0, 1, 1, 1, 1 } };
		static MI_VENC_ParamH265Vui_t w = { { 1, 255, 1, 1, 4, 3 }, { 1, 1, 30 }, { 1, 5, 0, 1, 1, 1, 1 } };

		v.stVuiVideoSignal.u8VideoFullRangeFlag = a[0];
		w.stVuiVideoSignal.u8VideoFullRangeFlag = a[0];
		if (c->type == E_MI_VENC_MODTYPE_H265E)
			SET(c, SetH265Vui, w);
		else
			SET(c, SetH264Vui, v);
	} else if (!strcmp(cmd, "jpeg")) {
		MI_VENC_ParamJpeg_t v;

		res(c, "GetJpegParam", MI_VENC_GetJpegParam(c->dev, c->id, &v));
		v.u32Qfactor = a[0];
		v.u32McuPerEcs = a[1];
		if (a[2]) {
			memset(v.au8YQt, a[2], sizeof(v.au8YQt));
			memset(v.au8CbCrQt, a[2], sizeof(v.au8CbCrQt));
		}
		SET(c, SetJpegParam, v);
	} else if (!strcmp(cmd, "qp")) {
		MI_VENC_RcParam_t v;

		res(c, "GetRcParam", MI_VENC_GetRcParam(c->dev, c->id, &v));
		v.stParamCbr.u32MaxQp = a[0];
		v.stParamCbr.u32MinQp = a[1];
		if (c->type != E_MI_VENC_MODTYPE_JPEGE)
			v.stParamCbr.s32IPQPDelta = a[2];
		SET(c, SetRcParam, v);
	} else if (!strcmp(cmd, "ref")) {
		MI_VENC_ParamRef_t v = { a[0], a[1], a[2] };

		SET(c, SetRefParam, v);
	} else if (!strcmp(cmd, "refresh")) {
		MI_VENC_IntraRefresh_t v = { a[0], a[1], a[2] };

		SET(c, SetIntraRefresh, v);
	} else if (!strcmp(cmd, "breath")) {
		MI_VENC_DeBreathCfg_t v = { a[0], a[1], a[2] };

		SET(c, SetDeBreathCfg, v);
	} else if (!strcmp(cmd, "lost")) {
		MI_VENC_ParamFrameLost_t v = { a[0], a[1], a[2], a[3] };

		SET(c, SetFrameLostStrategy, v);
	} else if (!strcmp(cmd, "super")) {
		MI_VENC_SuperFrameCfg_t v = { a[0], a[1], a[2], a[2] };

		SET(c, SetSuperFrameCfg, v);
	} else if (!strcmp(cmd, "prio")) {
		MI_VENC_RcPriority_e v = a[0];

		SET(c, SetRcPriority, v);
	} else if (!strcmp(cmd, "maxstream")) {
		res(c, "SetMaxStreamCnt", MI_VENC_SetMaxStreamCnt(c->dev, c->id, a[0]));
	} else if (!strcmp(cmd, "user")) {
		res(c, "InsertUserData", MI_VENC_InsertUserData(c->dev, c->id, (MI_U8 *)val, strlen(val)));
	} else if (!strcmp(cmd, "adv")) {
		MI_VENC_AdvCustRcAttr_t v = { a[0], a[1], a[2], a[3] };

		SET(c, SetAdvCustRcAttr, v);
	} else if (!strcmp(cmd, "map")) {
		MI_PHY phy = 0;
		void *va = NULL;
		MI_S32 r = MI_VENC_AllocCustomMap(c->dev, c->id, &phy, &va);

		res(c, "AllocCustomMap", r);
		if (!r && va) {
			memset(va, a[0], a[1]);
			res(c, "ApplyCustomMap", MI_VENC_ApplyCustomMap(c->dev, c->id, phy));
		}
	} else if (!strcmp(cmd, "histo")) {
		MI_VENC_FrameHistoStaticInfo_t *v = NULL;
		MI_S32 r = MI_VENC_GetLastHistoStaticInfo(c->dev, c->id, &v);

		if (!r && v)
			words(c, "GetLastHistoStaticInfo", r, v, sizeof(*v));
		else
			res(c, "GetLastHistoStaticInfo", r);
		res(c, "ReleaseHistoStaticInfo", MI_VENC_ReleaseHistoStaticInfo(c->dev, c->id));
	} else if (!strcmp(cmd, "src")) {
		MI_VENC_InputSourceConfig_t v = { a[0] };

		SET(c, SetInputSourceConfig, v);
	} else if (!strcmp(cmd, "stat")) {
		MI_VENC_ChnStat_t v;

		memset(&v, 0, sizeof(v));
		res(c, "Query", MI_VENC_Query(c->dev, c->id, &v));
		printf("VENC c%d left %u %u %u packs %u\n", c->id, v.u32LeftPics, v.u32LeftStreamBytes, v.u32LeftStreamFrames,
		       v.u32CurPacks);
	} else if (!strcmp(cmd, "badargs")) {
		badargs(c);
	} else if (!strcmp(cmd, "sleep")) {
		usleep(a[0] * 1000);
	} else {
		printf("FAIL unknown command %s\n", cmd);
	}
}

int main(int argc, char **argv)
{
	int i, o;

	setvbuf(stdout, NULL, _IOLBF, 0);
	while ((o = getopt(argc, argv, "d:q")) != -1) {
		if (o == 'd') {
			dir = optarg;
		} else if (o == 'q') {
			quiet = 1;
		} else {
			fprintf(stderr, "mi_venc [-d directory for the streams] [-q] COMMAND:CHANNELS[:ARGUMENTS] ...\n"
				"feeds drawn pictures into the encoder and prints every result, so that two modules can be compared line by line\n"
				"  new:0:h264|h265|jpeg:WxH:cbr|vbr|fixqp|avbr|ubr|cvbr:KBIT_OR_QP:GOP:FPS/DEN   create   start   stop   reset   del\n"
				"  enc:01:N   get   idr:0:INSTANT   size:0:WxH   rc:0:MODE,KBIT_OR_QP,GOP,FPS   crop:0:X,Y,W,H\n"
				"  roi:0:IDX,ON,ABS,QP,X,Y,W,H   bg   slice   trans   entropy   dblk   vui   jpeg:0:Q,MCU,TABLE   qp:0:MAX,MIN,DELTA\n"
				"  ref   refresh   breath   lost   super   prio   maxstream   user:0:TEXT   adv   map   histo   src   stat   badargs   sleep:0:MS\n");
			return 2;
		}
	}
	if (MI_SYS_Init(0))
		return 1;
	for (i = optind; i < argc; i++) {
		char *s = strdup(argv[i]);

		printf("VENC > %s\n", argv[i]);
		op(s);
		free(s);
	}
	for (i = 0; i < 8; i++)
		destroy(&ch[i]);
	MI_SYS_Exit(0);
	return 0;
}
