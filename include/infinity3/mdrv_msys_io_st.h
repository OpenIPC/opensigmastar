#ifndef _MDRV_MSYS_IO_ST_H_
#define _MDRV_MSYS_IO_ST_H_

typedef struct
{
    unsigned int VerChk_Version;
    char name[16];
    unsigned int length;
    unsigned long long phys;
    unsigned long long kvirt;
    unsigned int option;
    unsigned int VerChk_Size;
} MSYS_DMEM_INFO;

typedef struct
{
    unsigned int VerChk_Version;
    unsigned int VerChk_Size;
} MSYS_DUMMY_INFO;

typedef struct
{
    unsigned int VerChk_Version;
    unsigned long long addr;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(4))) MSYS_ADDR_TRANSLATION_INFO;

typedef struct
{
    unsigned int VerChk_Version;
    unsigned long long addr;
    unsigned int size;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(4))) MSYS_MMIO_INFO;

typedef struct
{
    unsigned int VerChk_Version;
    unsigned long long udid;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(4))) MSYS_UDID_INFO;

typedef struct
{
    char name[128];
    unsigned int size;
    void *handle;
    void *parentHandle;
    void *mmapPtr;
} MSYS_PROC_DEVICE;

typedef struct
{
    void *handle;
    char name[128];
    unsigned int type;
    unsigned int offset;
} MSYS_PROC_ATTRIBUTE;

#endif
