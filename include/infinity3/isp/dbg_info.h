#ifndef _DBG_INFO_H_
#define _DBG_INFO_H_

#include "dbg_id.h"
#include "MsTypes.h"

typedef enum
{
    eDBG_ITEM_TYPE_U8 = 0,
    eDBG_ITEM_TYPE_U16 = 1,
    eDBG_ITEM_TYPE_S16 = 2,
    eDBG_ITEM_TYPE_U32 = 3,
    eDBG_ITEM_TYPE_S32 = 4,
    eDBG_ITEM_TYPE_DOUBLE = 5,
    eDBG_ITEM_TYPE_STRING = 6,
    eDBG_ITEM_TYPE_U8_ARRAY = 7,
    eDBG_ITEM_TYPE_U16_ARRAY = 8,
    eDBG_ITEM_TYPE_S16_ARRAY = 9,
    eDBG_ITEM_TYPE_U32_ARRAY = 10,
    eDBG_ITEM_TYPE_S32_ARRAY = 11,
    eDBG_ITEM_TYPE_DOUBLE_ARRAY = 12,
    eDBG_ITEM_TYPE_U8_MATRIX = 13,
    eDBG_ITEM_TYPE_S16_MATRIX = 14,
    eDBG_ITEM_TYPE_U16_MATRIX = 15,
    eDBG_ITEM_TYPE_U32_MATRIX = 16,
    eDBG_ITEM_TYPE_S32_MATRIX = 17,
    eDBG_ITEM_TYPE_DOUBLE_MATRIX = 18,
    eDBG_ITEM_TYPE_MAX = 19,
    eDBG_ITEM_TYPE_HEX = 536870912,
    eDBG_ITEM_TYPE_TMPVALUE = 1073741824,
    eDBG_ITEM_TYPE_COMMAND = 0x80000000,
} DBG_ITEM_TYPE;

typedef struct
{
    char *pName;
    int u4Tag;
    unsigned int eType;
    unsigned long uNum;
    unsigned long uSize;
    union
    {
        unsigned char bValue;
        unsigned char uValue;
        unsigned short u2Value;
        unsigned long u4Value;
        double d4Value;
    } Value;
    long i4Min;
    long i4Max;
    unsigned long uBufferOffset;
    unsigned long uItemSize;
} DBG_ITEM;

typedef struct
{
    bool parsed;
    bool searched;
} DBG_ITEM_PARSEINFO;

typedef struct
{
    unsigned long u4Tag;
    union
    {
        unsigned char bValue;
        unsigned char uValue;
        unsigned short u2Value;
        unsigned long u4Value;
        double d4Value;
    } Value;
} DBG_DATABUFFER_ITEM;

unsigned long cameraInitDebugBufferInfo(DBG_ITEM **, unsigned long *);
long cameraFillDebugBuffer(void *, DBG_TAG, void *);
long cameraParseDebugInfoByItem(void *, unsigned char, unsigned long, void *);

#endif
