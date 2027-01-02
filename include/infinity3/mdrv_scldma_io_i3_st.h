#ifndef _MDRV_SCLDMA_IO_ST_H
#define _MDRV_SCLDMA_IO_ST_H

#define IOCTL_SCLDMA_VERSION 0x0113
#define IOCTL_SCLDMA_BUFFER_QUEUE_OFFSET sizeof(ST_IOCTL_SCLDMA_FRAME_BUFFER_CONFIG)

typedef enum {
	E_IOCTL_SCLDMA_COLOR_YUV422,
	E_IOCTL_SCLDMA_COLOR_YUV420,
	E_IOCTL_SCLDMA_COLOR_YCSep422,
	E_IOCTL_SCLDMA_COLOR_YUVSep422,
	E_IOCTL_SCLDMA_COLOR_YUVSep420,
	E_IOCTL_SCLDMA_COLOR_NUM,
} EN_IOCTL_SCLDMA_COLOR_TYPE;

typedef enum {
	E_IOCTL_SCLDMA_MEM_FRM =0,
	E_IOCTL_SCLDMA_MEM_SNP =1,
	E_IOCTL_SCLDMA_MEM_FRM2 =2,
	E_IOCTL_SCLDMA_MEM_IMI =3,
	E_IOCTL_SCLDMA_MEM_NUM =4,
} EN_IOCTL_SCLDMA_MEM_TYPE;

typedef enum {
	E_IOCTL_SCLDMA_BUFFER_MD_RING,
	E_IOCTL_SCLDMA_BUFFER_MD_SINGLE,
	E_IOCTL_SCLDMA_BUFFER_MD_SWRING,
	E_IOCTL_SCLDMA_BUFFER_MD_NUM,
} EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE;

typedef enum {
	E_IOCTL_SCLDMA_ACTIVE_BUFFER_OMX = 0x10,
	E_IOCTL_SCLDMA_ACTIVE_BUFFER_OFF = 0x20,
	E_IOCTL_SCLDMA_ACTIVE_BUFFER_RINGFULL = 0x40,
} EN_IOCTL_SCLDMA_ACTIVE_BUFFER_TYPE;

typedef enum {
	EN_IOCTL_SCLDMA_BUFFER_QUEUE_TYPE_PEEKQUEUE,
	EN_IOCTL_SCLDMA_BUFFER_QUEUE_TYPE_DEQUEUE,
	EN_IOCTL_SCLDMA_BUFFER_QUEUE_TYPE_ENQUEUE,
	EN_IOCTL_SCLDMA_BUFFER_QUEUE_TYPE_NUM,
} EN_IOCTL_SCLDMA_USED_BUFFER_QUEUE_TYPE;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned int u32Version;
	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_SCLDMA_VERSION_CONFIG;

typedef struct {
	unsigned char btsBase_0 : 1;
	unsigned char btsBase_1 : 1;
	unsigned char btsBase_2 : 1;
	unsigned char btsBase_3 : 1;
	unsigned char btsReserved : 4;
} ST_IOCTL_SCLDMA_BUFFER_FLAG_BIT;

typedef struct {
	unsigned int VerChk_Version ;
	union {
		unsigned char u8Flag;
		ST_IOCTL_SCLDMA_BUFFER_FLAG_BIT bvFlag;
	};

	EN_IOCTL_SCLDMA_MEM_TYPE enMemType;
	EN_IOCTL_SCLDMA_COLOR_TYPE enColorType;
	EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE enBufMDType;

	unsigned short u16BufNum;
	unsigned long u32Base_Y[4];
	unsigned long u32Base_C[4];
	unsigned long u32Base_V[4];
	unsigned short u16Width;
	unsigned short u16Height;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_SCLDMA_BUFFER_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned char bEn;
	EN_IOCTL_SCLDMA_MEM_TYPE enMemType;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_SCLDMA_TRIGGER_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	EN_IOCTL_SCLDMA_MEM_TYPE enMemType;
	unsigned char u8ActiveBuffer;
	unsigned char u8ISPcount;
	unsigned long long u64FRMDoneTime;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__))ST_IOCTL_SCLDMA_ACTIVE_BUFFER_CONFIG;

typedef struct {
	unsigned char u8FrameAddrIdx;
	unsigned long u32FrameAddr;
	unsigned char u8ISPcount;
	unsigned short u16FrameWidth;
	unsigned short u16FrameHeight;
	unsigned long long u64FRMDoneTime;
} __attribute__ ((__packed__))ST_IOCTL_SCLDMA_FRAME_BUFFER_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	EN_IOCTL_SCLDMA_MEM_TYPE enMemType;
	EN_IOCTL_SCLDMA_USED_BUFFER_QUEUE_TYPE enUsedType;
	ST_IOCTL_SCLDMA_FRAME_BUFFER_CONFIG stRead;
	unsigned char u8InQueueCount;
	unsigned char u8EnqueueIdx;
	unsigned int VerChk_Size;
} __attribute__ ((__packed__))ST_IOCTL_SCLDMA_BUFFER_QUEUE_CONFIG;

typedef struct {
	signed long s32Id;
} ST_IOCTL_SCLDMA_PRIVATE_ID_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	signed long *ps32IdBuf;
	unsigned char u8BufSize;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_SCLDMA_LOCK_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	EN_IOCTL_SCLDMA_MEM_TYPE enMemType;
	unsigned short u16DMAH;
	unsigned short u16DMAV;
	EN_IOCTL_SCLDMA_COLOR_TYPE enColorType;
	EN_IOCTL_SCLDMA_BUFFER_MODE_TYPE enBufMDType;
	unsigned short u16BufNum;
	unsigned long u32Base_Y[4];
	unsigned long u32Base_C[4];
	unsigned long u32Base_V[4];
	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_SCLDMA_GET_INFORMATION_CONFIG;

#endif
