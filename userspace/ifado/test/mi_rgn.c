#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mi_rgn.h"
#include "mi_sys.h"

static int bad, steps, gap = 200000, quiet;

static int say(const char *what, MI_S32 r, MI_S32 want)
{
	int ok = r == want || (want < 0 && r);

	steps++;
	if (!ok)
		bad++;
	if (!ok || !quiet)
		printf("RGN %s %s = 0x%x\n", ok ? "ok" : "FAIL", what, r);
	return r;
}

#define T(call) say(#call, call, 0)
#define X(call) say(#call, call, -1)
#define B(call) say(#call, WAIT(call), 0)
#define S(call) try_new(#call, call)
#define WAIT(call) ({ MI_S32 _r; int _n = 25; while ((_r = (call)) == MI_ERR_RGN_BUSY && --_n) usleep(20000); _r; })

static int try_new(const char *what, MI_S32 r)
{
	if (r != MI_ERR_RGN_NOT_SUPPORT && r != MI_ERR_RGN_ILLEGAL_PARAM)
		return say(what, r, 0);
	printf("RGN not available: %s = 0x%x\n", what, r);
	return r;
}

static const struct {
	MI_ModuleId_e mod;
	const char *name;
} mods[] = {
	{ E_MI_MODULE_ID_SCL, "scl" }, { E_MI_MODULE_ID_VENC, "venc" }, { E_MI_MODULE_ID_DISP, "disp" },
};

static const struct {
	const char *name;
	int fmt, bits;
} fmts[] = {
	{ "argb1555", E_MI_RGN_PIXEL_FORMAT_ARGB1555, 16 }, { "argb4444", E_MI_RGN_PIXEL_FORMAT_ARGB4444, 16 },
	{ "i2", E_MI_RGN_PIXEL_FORMAT_I2, 2 }, { "i4", E_MI_RGN_PIXEL_FORMAT_I4, 4 },
	{ "i8", E_MI_RGN_PIXEL_FORMAT_I8, 8 }, { "rgb565", E_MI_RGN_PIXEL_FORMAT_RGB565, 16 },
	{ "argb8888", E_MI_RGN_PIXEL_FORMAT_ARGB8888, 32 },
};

static MI_RGN_PaletteTable_t pal;

static void next(void)
{
	usleep(gap);
}

static int osd_new(MI_RGN_HANDLE h, int fmt, int w, int hh, int bufs)
{
	MI_RGN_Attr_t a, b;

	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	a.eType = E_MI_RGN_TYPE_OSD;
	a.stOsdInitParam.ePixelFmt = fmt;
	a.stOsdInitParam.stSize.u32Width = w;
	a.stOsdInitParam.stSize.u32Height = hh;
	a.stOsdInitParam.u16MaxCanvasNum = bufs;
	if (T(MI_RGN_Create(0, h, &a)))
		return -1;
	T(MI_RGN_GetAttr(0, h, &b));
	printf("RGN attr %u: type %d fmt %d %ux%u canvas %u\n", h, b.eType, b.stOsdInitParam.ePixelFmt,
	       b.stOsdInitParam.stSize.u32Width, b.stOsdInitParam.stSize.u32Height, b.stOsdInitParam.u16MaxCanvasNum);
	return 0;
}

static void osd_draw(MI_RGN_HANDLE h, int step)
{
	MI_RGN_CanvasInfo_t c;
	unsigned y, x;

	memset(&c, 0, sizeof(c));
	if (B(MI_RGN_GetCanvasInfo(0, h, &c)))
		return;
	printf("RGN canvas %u: fmt %d %ux%u stride %u\n", h, c.ePixelFmt, c.stSize.u32Width, c.stSize.u32Height, c.u32Stride);
	for (y = 0; y < c.stSize.u32Height; y++)
		for (x = 0; x < c.u32Stride; x++)
			((unsigned char *)c.virtAddr)[y * c.u32Stride + x] = x * 3 + y * 5 + step * 17;
	T(MI_RGN_UpdateCanvas(0, h));
}

static void osd_bitmap(MI_RGN_HANDLE h, int fmt, int bits, int w, int hh)
{
	MI_RGN_Bitmap_t m;
	size_t n = (size_t)((w * bits + 7) / 8) * hh, i;
	unsigned char *p = malloc(n);

	if (!p)
		return;
	for (i = 0; i < n; i++)
		p[i] = i * 7 + 1;
	memset(&m, 0, sizeof(m));
	m.ePixelFormat = fmt;
	m.stSize.u32Width = w;
	m.stSize.u32Height = hh;
	m.pData = p;
	B(MI_RGN_SetBitMap(0, h, &m));
	free(p);
}

static void show(MI_RGN_HANDLE h, MI_RGN_ChnPort_t *cp)
{
	MI_RGN_ChnPortParam_t q;
	unsigned i;

	memset(&q, 0, sizeof(q));
	if (T(MI_RGN_GetDisplayAttr(0, h, cp, &q)))
		return;
	printf("RGN display %u:", h);
	for (i = 0; i < sizeof(q) / 4; i++)
		printf(" %x", ((unsigned *)&q)[i]);
	printf("\n");
}

static void osd_param(MI_RGN_ChnPortParam_t *p, int x, int y, int layer)
{
	memset(p, 0, sizeof(*p));
	p->bShow = TRUE;
	p->u32Layer = layer;
	p->stOsdChnPort.stPoint.u32X = x;
	p->stOsdChnPort.stPoint.u32Y = y;
}

static void t_osd(MI_RGN_ChnPort_t *cp, int f)
{
	MI_RGN_ChnPortParam_t p;
	int i;

	printf("RGN == osd %s\n", fmts[f].name);
	if (osd_new(1, fmts[f].fmt, 160, 48, 2))
		return;
	osd_param(&p, 32, 16, 0);
	if (!S(MI_RGN_AttachToChn(0, 1, cp, &p))) {
		next();
		for (i = 0; i < 3; i++) {
			osd_draw(1, i);
			next();
		}
		osd_bitmap(1, fmts[f].fmt, fmts[f].bits, 160, 48);
		next();
		p.stOsdChnPort.stPoint.u32X = 128;
		p.stOsdChnPort.stPoint.u32Y = 64;
		p.stOsdChnPort.stOsdAlphaAttr.eAlphaMode = E_MI_RGN_CONSTANT_ALPHA;
		p.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha = 0x60;
		T(MI_RGN_SetDisplayAttr(0, 1, cp, &p));
		show(1, cp);
		next();
		p.stOsdChnPort.stOsdAlphaAttr.eAlphaMode = E_MI_RGN_PIXEL_ALPHA;
		p.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha = 0x20;
		p.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = 0xd0;
		T(MI_RGN_SetDisplayAttr(0, 1, cp, &p));
		next();
		p.bShow = FALSE;
		T(MI_RGN_SetDisplayAttr(0, 1, cp, &p));
		next();
		T(MI_RGN_DetachFromChn(0, 1, cp));
		next();
	}
	T(MI_RGN_Destroy(0, 1));
}

static void t_many(MI_RGN_ChnPort_t *cp, int f)
{
	MI_RGN_ChnPortParam_t p;
	int i, n = 6;

	printf("RGN == many osd %s\n", fmts[f].name);
	for (i = 0; i < n; i++) {
		if (osd_new(10 + i, fmts[f].fmt, 64 + 16 * i, 32, 0))
			break;
		osd_draw(10 + i, i);
		osd_param(&p, 16 + 48 * i, 8 + 24 * i, i);
		S(MI_RGN_AttachToChn(0, 10 + i, cp, &p));
	}
	next();
	for (i = 0; i < n; i += 2) {
		osd_draw(10 + i, i + 3);
		osd_param(&p, 24 + 40 * i, 200 - 24 * i, n - i);
		T(MI_RGN_SetDisplayAttr(0, 10 + i, cp, &p));
	}
	next();
	for (i = n - 1; i >= 0; i--) {
		T(MI_RGN_DetachFromChn(0, 10 + i, cp));
		T(MI_RGN_Destroy(0, 10 + i));
	}
	next();
}

static void t_shape(MI_RGN_ChnPort_t *cp, MI_RGN_Type_e type, const char *name, MI_RGN_ChnPortParam_t *p, int n)
{
	MI_RGN_Attr_t a;
	int i;

	printf("RGN == %s\n", name);
	memset(&a, 0, sizeof(a));
	a.eType = type;
	if (T(MI_RGN_Create(0, 20, &a)))
		return;
	for (i = 0; i < n; i++) {
		if (!i) {
			if (S(MI_RGN_AttachToChn(0, 20, cp, p)))
				break;
		} else {
			T(MI_RGN_SetDisplayAttr(0, 20, cp, p + i));
		}
		show(20, cp);
		next();
	}
	if (i)
		T(MI_RGN_DetachFromChn(0, 20, cp));
	next();
	T(MI_RGN_Destroy(0, 20));
}

static void t_shapes(MI_RGN_ChnPort_t *cp)
{
	static const unsigned char pts[5][2] = { { 40, 10 }, { 120, 30 }, { 140, 90 }, { 60, 110 }, { 20, 60 } };
	MI_RGN_ChnPortParam_t p[4];
	int i, j;

	memset(p, 0, sizeof(p));
	for (i = 0; i < 4; i++) {
		p[i].bShow = i != 2;
		p[i].stCoverChnPort.stRect = (MI_RGN_Rect_t){ 32 + 16 * i, 16 + 8 * i, 128, 64 };
		p[i].stCoverChnPort.stColorAttr.u32Color = i & 1 ? 0x00eb8080 : 0x00515af0;
	}
	t_shape(cp, E_MI_RGN_TYPE_COVER, "cover colour", p, 4);
	for (i = 0; i < 4; i++) {
		p[i].stCoverChnPort.eMode = E_MI_RGN_COVER_MODE_MOSAIC;
		p[i].stCoverChnPort.stMosaicAttr.eBlkSize = E_MI_RGN_BLOCK_SIZE_8 + i;
	}
	t_shape(cp, E_MI_RGN_TYPE_COVER, "cover mosaic", p, 4);
	memset(p, 0, sizeof(p));
	for (i = 0; i < 3; i++) {
		p[i].bShow = TRUE;
		p[i].stCoverChnPort.eAreaType = E_MI_RGN_AREA_TYPE_POLY;
		p[i].stCoverChnPort.stPoly.u8VertexNum = 3 + i;
		for (j = 0; j < 3 + i; j++) {
			p[i].stCoverChnPort.stPoly.astCoord[j].u32X = 2 * pts[j][0];
			p[i].stCoverChnPort.stPoly.astCoord[j].u32Y = 2 * pts[j][1];
		}
		p[i].stCoverChnPort.stColorAttr.u32Color = 0x00286df0;
	}
	t_shape(cp, E_MI_RGN_TYPE_COVER, "cover polygon", p, 3);
	memset(p, 0, sizeof(p));
	for (i = 0; i < 4; i++) {
		p[i].bShow = i != 2;
		p[i].stFrameChnPort.stRect = (MI_RGN_Rect_t){ 48 + 8 * i, 24, 200 - 16 * i, 100 };
		p[i].stFrameChnPort.u8Thickness = 2 + 2 * i;
		p[i].stFrameChnPort.u32Color = 0x00d29210;
	}
	t_shape(cp, E_MI_RGN_TYPE_FRAME, "frame", p, 4);
	memset(p, 0, sizeof(p));
	for (i = 0; i < 4; i++) {
		p[i].bShow = TRUE;
		p[i].stLineChnPort.stPointFrom.u32X = 40 + 60 * i;
		p[i].stLineChnPort.stPointFrom.u32Y = 30;
		p[i].stLineChnPort.stPointTo.u32X = 240 - 10 * i;
		p[i].stLineChnPort.stPointTo.u32Y = 30 + 50 * i;
		p[i].stLineChnPort.u32LineWidth = 4 + 2 * i;
		p[i].stLineChnPort.u32Color = 0x00aaa610;
		p[i].stLineChnPort.bHollow = i & 1;
		p[i].stLineChnPort.u8BorderThickness = 2;
	}
	t_shape(cp, E_MI_RGN_TYPE_LINE, "line", p, 4);
}

static void t_misc(MI_RGN_ChnPort_t *cp)
{
	MI_RGN_ColorInvertAttr_t ci, cg;
	MI_RGN_ChnPortParam_t p;
	MI_RGN_LumaInfo_t l;
	unsigned i;

	printf("RGN == colour inversion and luma\n");
	if (osd_new(2, E_MI_RGN_PIXEL_FORMAT_I4, 128, 32, 2))
		return;
	osd_param(&p, 0, 0, 0);
	T(MI_RGN_AttachToChn(0, 2, cp, &p));
	osd_draw(2, 1);
	next();
	memset(&ci, 0, sizeof(ci));
	ci.bEnable = TRUE;
	ci.eWorkMode = E_MI_RGN_COLOR_INVERT_WORK_MODE_AUTO;
	ci.u8ThresholdLow = 0x40;
	ci.u8ThresholdHigh = 0xa0;
	ci.eBlkSizeHori = E_MI_RGN_BLOCK_SIZE_16;
	ci.eBlkSizeVert = E_MI_RGN_BLOCK_SIZE_16;
	printf("RGN invert set 0x%x\n", MI_RGN_SetColorInvertAttr(0, cp, &ci));
	next();
	memset(&cg, 0, sizeof(cg));
	printf("RGN invert get 0x%x:", MI_RGN_GetColorInvertAttr(0, cp, &cg));
	for (i = 0; i < sizeof(cg) / 4; i++)
		printf(" %x", ((unsigned *)&cg)[i]);
	memset(&l, 0, sizeof(l));
	printf("\nRGN luma 0x%x", MI_RGN_GetLuma(0, cp, &l));
	printf(": %ux%u stride %u\n", l.stSize.u32Width, l.stSize.u32Height, l.u32Stride);
	ci.bEnable = FALSE;
	printf("RGN invert off 0x%x\n", MI_RGN_SetColorInvertAttr(0, cp, &ci));
	next();
	T(MI_RGN_DetachFromChn(0, 2, cp));
	T(MI_RGN_Destroy(0, 2));
}

static void t_errors(MI_RGN_ChnPort_t *cp)
{
	MI_RGN_ChnPort_t wrong = { E_MI_MODULE_ID_ISP, 0, 0, 0 }, far = *cp;
	MI_RGN_ChnPortParam_t p;
	MI_RGN_CanvasInfo_t c;
	MI_RGN_Attr_t a;

	printf("RGN == errors\n");
	memset(&a, 0, sizeof(a));
	osd_param(&p, 0, 0, 0);
	far.s32ChnId = 1000;
	X(MI_RGN_Destroy(0, 5));
	X(MI_RGN_GetAttr(0, 5, &a));
	X(MI_RGN_UpdateCanvas(0, 5));
	X(MI_RGN_GetCanvasInfo(0, 5, &c));
	X(MI_RGN_AttachToChn(0, 5, cp, &p));
	X(MI_RGN_DetachFromChn(0, 5, cp));
	a.eType = E_MI_RGN_TYPE_MAX;
	X(MI_RGN_Create(0, 5, &a));
	a.eType = E_MI_RGN_TYPE_OSD;
	a.stOsdInitParam.ePixelFmt = E_MI_RGN_PIXEL_FORMAT_I4;
	X(MI_RGN_Create(0, 5, &a));
	if (osd_new(5, E_MI_RGN_PIXEL_FORMAT_I4, 64, 32, 1))
		return;
	a.stOsdInitParam.stSize = (MI_RGN_Size_t){ 64, 32 };
	X(MI_RGN_Create(0, 5, &a));
	X(MI_RGN_AttachToChn(0, 5, &wrong, &p));
	T(MI_RGN_AttachToChn(0, 5, &far, &p));
	T(MI_RGN_DetachFromChn(0, 5, &far));
	X(MI_RGN_SetDisplayAttr(0, 5, cp, &p));
	T(MI_RGN_AttachToChn(0, 5, cp, &p));
	X(MI_RGN_AttachToChn(0, 5, cp, &p));
	X(MI_RGN_UpdateCanvas(0, 5));
	T(MI_RGN_DetachFromChn(0, 5, cp));
	T(MI_RGN_Destroy(0, 5));
}

int main(int argc, char **argv)
{
	MI_RGN_ChnPort_t cp = { E_MI_MODULE_ID_SCL, 0, 0, 0 };
	const char *what = "osd,many,shapes,misc,errors";
	int o, i, rounds = 1, leave = 0;
	unsigned long mask = 0x1f;

	while ((o = getopt(argc, argv, "m:d:c:p:g:n:f:t:lq")) != -1) {
		switch (o) {
		case 'm':
			for (i = 0; i < (int)(sizeof(mods) / sizeof(mods[0])); i++)
				if (!strcmp(optarg, mods[i].name))
					cp.eModId = mods[i].mod;
			break;
		case 'd': cp.s32DevId = atoi(optarg); break;
		case 'c': cp.s32ChnId = atoi(optarg); break;
		case 'p': cp.s32PortId = atoi(optarg); break;
		case 'g': gap = atoi(optarg) * 1000; break;
		case 'n': rounds = atoi(optarg); break;
		case 'f': mask = strtoul(optarg, NULL, 0); break;
		case 't': what = optarg; break;
		case 'l': leave = 1; break;
		case 'q': quiet = 1; break;
		default:
			fprintf(stderr, "mi_rgn: regions on a channel that already runs, for example of mi_stream\n"
				"  [-m scl|venc|disp] [-d device] [-c channel] [-p port] [-g ms between steps] [-n rounds]\n"
				"  [-f mask of OSD formats] [-t osd,many,shapes,misc,errors] [-l] (leave without cleaning up) [-q]\n");
			return 2;
		}
	}
	setvbuf(stdout, NULL, _IOLBF, 0);
	MI_SYS_Init(0);
	for (i = 0; i < 256; i++)
		pal.astElement[i] = (MI_RGN_PaletteElement_t){ 255, i, 255 - i, i ^ 0x55 };
	while (rounds-- > 0) {
		if (T(MI_RGN_Init(0, &pal)))
			break;
		if (strstr(what, "osd"))
			for (i = 0; i < (int)(sizeof(fmts) / sizeof(fmts[0])); i++)
				if (mask >> i & 1)
					t_osd(&cp, i);
		if (strstr(what, "many"))
			t_many(&cp, 3);
		if (strstr(what, "shapes"))
			t_shapes(&cp);
		if (strstr(what, "misc"))
			t_misc(&cp);
		if (strstr(what, "errors"))
			t_errors(&cp);
		if (leave) {
			MI_RGN_ChnPortParam_t p;

			osd_new(7, E_MI_RGN_PIXEL_FORMAT_ARGB1555, 64, 64, 2);
			osd_param(&p, 16, 16, 0);
			T(MI_RGN_AttachToChn(0, 7, &cp, &p));
			osd_draw(7, 1);
			break;
		}
		T(MI_RGN_DeInit(0));
	}
	printf("%s rgn: %d steps, %d bad\n", bad ? "FAIL" : "PASS", steps, bad);
	if (leave)
		_exit(!!bad);
	MI_SYS_Exit(0);
	return !!bad;
}
