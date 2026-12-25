#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "mi_sys.h"
#include "mi_scl.h"

#define R(x) ({ MI_S32 _r = (x); printf("SCL %s = 0x%x\n", #x, _r); _r; })

static MI_U32 crc(const unsigned char *p, MI_U32 n)
{
	MI_U32 c = ~0u;

	while (n--) {
		c ^= *p++;
		for (int i = 0; i < 8; i++)
			c = c >> 1 ^ (c & 1 ? 0xedb88320 : 0);
	}
	return ~c;
}

struct buf {
	MI_PHY pa;
	unsigned char *va;
	MI_U32 size;
};

static int get(struct buf *b, MI_U32 size)
{
	void *va = NULL;

	b->size = size;
	if (R(MI_SYS_MMA_Alloc(0, NULL, size, &b->pa)))
		return -1;
	if (R(MI_SYS_Mmap(b->pa, size, &va, FALSE)))
		return -1;
	b->va = va;
	return 0;
}

static void put(struct buf *b)
{
	R(MI_SYS_Munmap(b->va, b->size));
	R(MI_SYS_MMA_Free(0, b->pa));
}

static void stretch(void)
{
	MI_SCL_DevAttr_t da = { E_MI_SCL_HWSCL2 };
	MI_SCL_DirectBuf_t s, d;
	MI_SCL_DirectOsdBuf_t o;
	MI_SYS_WindowRect_t c = { 0, 0, 512, 256 }, bad = { 0, 0, 8, 8 };
	struct buf in, out, osd;
	MI_U32 i;

	if (get(&in, 512 * 256 * 2) || get(&out, 512 * 256 * 2) || get(&osd, 65536))
		return;
	for (i = 0; i < in.size; i++)
		in.va[i] = i * 7 + (i >> 9) * 3;
	memset(out.va, 0, out.size);
	for (i = 0; i < osd.size / 2; i++)
		((unsigned short *)osd.va)[i] = 0xfc00;

	memset(&s, 0, sizeof(s));
	s.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
	s.u32Width = 512;
	s.u32Height = 256;
	s.phyAddr[0] = in.pa;
	s.phyAddr[1] = in.pa + 512 * 256;
	s.u32Stride[0] = s.u32Stride[1] = 512;
	s.u32BuffSize = 512 * 256 * 3 / 2;
	d = s;
	d.u32Width = 256;
	d.u32Height = 128;
	d.phyAddr[0] = out.pa;
	d.phyAddr[1] = out.pa + 256 * 128;
	d.u32Stride[0] = d.u32Stride[1] = 256;
	d.u32BuffSize = 256 * 128 * 3 / 2;

	R(MI_SCL_CreateDevice(1, &da));
	R(MI_SCL_StretchBuf(&s, &c, &d, E_MI_SCL_FILTER_TYPE_AUTO));
	printf("SCL nv12 %08x\n", crc(out.va, d.u32BuffSize));

	memset(&o, 0, sizeof(o));
	o.u8OsdBufCnt = 1;
	o.ePixelFormat = E_MI_SYS_PIXEL_FRAME_ARGB1555;
	o.astOsdBuf[0] = (MI_SCL_DirectOsdInfo_t){ 16, 16, 64, 32, osd.pa, 128,
		{ E_MI_SCL_DIRECT_BUF_OSD_PIXEL_ALPHA, { .stArgb1555Alpha = { 0, 255 } } } };
	R(MI_SCL_StretchBufOsd(&s, &c, &d, &o, E_MI_SCL_FILTER_TYPE_AUTO));
	printf("SCL osd %08x\n", crc(out.va, d.u32BuffSize));
	o.astOsdBuf[0].stOsdAlphaAttr.eAlphaMode = 5;
	R(MI_SCL_StretchBufOsd(&s, &c, &d, &o, E_MI_SCL_FILTER_TYPE_AUTO));
	R(MI_SCL_StretchBuf(&s, &c, &d, E_MI_SCL_FILTER_TYPE_AUTO));
	printf("SCL nv12 %08x\n", crc(out.va, d.u32BuffSize));

	s.ePixelFormat = d.ePixelFormat = E_MI_SYS_PIXEL_FRAME_GRAY8;
	memset(out.va, 0, out.size);
	s.phyAddr[1] = 0;
	d.phyAddr[1] = 0;
	d.u32BuffSize = 256 * 128;
	R(MI_SCL_StretchBuf(&s, &c, &d, E_MI_SCL_FILTER_TYPE_AUTO));
	printf("SCL gray8 %08x\n", crc(out.va, d.u32BuffSize));
	d.phyAddr[1] = osd.pa;
	R(MI_SCL_StretchBuf(&s, &bad, &d, E_MI_SCL_FILTER_TYPE_AUTO));
	R(MI_SCL_DestroyDevice(1));
	put(&osd);
	put(&out);
	put(&in);
}

static void order(void)
{
	MI_SCL_DevAttr_t da = { E_MI_SCL_HWSCL2 };
	MI_SCL_ChannelAttr_t ca;
	MI_SCL_OutPortParam_t op;

	memset(&ca, 0, sizeof(ca));
	R(MI_SCL_CreateDevice(1, &da));
	R(MI_SCL_CreateChannel(1, 0, &ca));
	R(MI_SCL_StartChannel(1, 0));
	R(MI_SCL_EnableOutputPort(1, 0, 0));
	memset(&op, 0, sizeof(op));
	op.stSCLOutputSize.u16Width = 320;
	op.stSCLOutputSize.u16Height = 180;
	op.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
	R(MI_SCL_SetOutputPortParam(1, 0, 0, &op));
	R(MI_SCL_EnableOutputPort(1, 0, 0));
	R(MI_SCL_DestroyDevice(1));
	R(MI_SCL_DestroyChannel(1, 0));
	R(MI_SCL_DestroyDevice(1));
	R(MI_SCL_CreateDevice(1, &da));
	R(MI_SCL_DestroyDevice(1));
}

static void dup_dev(const char *mask)
{
	MI_SCL_DevAttr_t da = { mask[0] - '0' };

	R(MI_SCL_CreateDevice(0, &da));
	R(MI_SCL_DestroyDevice(0));
}

int main(int argc, char **argv)
{
	int i;

	setvbuf(stdout, NULL, _IOLBF, 0);
	R(MI_SYS_Init(0));
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "stretch"))
			stretch();
		else if (!strcmp(argv[i], "order"))
			order();
		else if (!strncmp(argv[i], "dup", 3))
			dup_dev(argv[i] + 3);
	}
	R(MI_SYS_Exit(0));
	return 0;
}
