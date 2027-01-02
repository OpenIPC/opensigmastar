#ifndef _OMX_MST_PRIVATE_H_
#define _OMX_MST_PRIVATE_H_

typedef struct MS_MEM_INFO {
	char name[16];
	unsigned long start;
	unsigned long length;
	unsigned long flag0;
	unsigned long flag1;
} MS_MEM_INFO;

#define NUM_MST_CAMINFO (5)
enum{
	MST_CAMINFO_INDEX_BASE = 0,
	MST_CAMINFO_INDEX_MOTION = MST_CAMINFO_INDEX_BASE,
	MST_CAMINFO_INDEX_EDGE,
	MST_CAMINFO_INDEX_RESERVED_01,
	MST_CAMINFO_INDEX_RESERVED_02,

	MST_CAMINFO_INDEX_MAX = 4,
};
typedef struct MST_CAMINFO {
	void* pData;
	unsigned short nLength;
} MST_CAMINFO;

typedef struct MS_DMA_LAYOUT_INFO {
	void* pLuma;
	unsigned long nLumaSize;
	void* pChroma;
	unsigned long nChromaSize;
} MS_DMA_LAYOUT_INFO;

typedef struct {
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char y;
} OMX_AE_SAMPLE;

typedef struct {
	OMX_AE_SAMPLE ae_data[128*90];
} OMX_CAM_AE_STATIS;

typedef struct MST_KMA {
	void* pUser;
	void* pPhys;
	unsigned long mem_size;
	unsigned long offset;

	MST_CAMINFO sCameraStat[NUM_MST_CAMINFO];

	MS_DMA_LAYOUT_INFO stDMALayoutInfo;
	OMX_CAM_AE_STATIS ae_data;
	unsigned int ae_size;
	FrameRate stSourcePreciseFrameRate;
} MST_KMA;

#define NUM_OF_CAM_MOTION_DATA (25)
typedef struct {
	int i4XVector;
	unsigned int u4XConf;
	int i4YVector;
	unsigned int u4YConf;
	unsigned int u4SAD;
} OMX_CAM_MOTION;
typedef struct {
	unsigned char frame_id;
	OMX_CAM_MOTION mv[NUM_OF_CAM_MOTION_DATA];
} OMX_CAM_MOTION_STAT;

typedef struct {
	unsigned char frame_id;
	unsigned int data;
} OMX_CAM_AF_STAT;

#endif
