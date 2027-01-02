#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dbg_info.h"
#include "drv_ms_ispcfg.h"
#include "drv_ms_rwcfg.h"
#include "isp_sys_api.h"

#define FLUSH_LEN 200
#define TYPE_MASK (~eDBG_ITEM_TYPE_HEX)
#define TAG_SIZE sizeof(unsigned long)
#define XML_VERSION "4.5"

#define MATRIX_SIZE(num, y, x) do { \
	if ((num) >= 10000) { \
		y = (num) / 10000; \
		x = (num) % 10000; \
	} else if ((num) >= 100) { \
		y = (num) / 100; \
		x = (num) % 100; \
	} else { \
		y = (num) / 10; \
		x = (num) % 10; \
	} \
} while (0)

extern DBG_ITEM Dbg_Items[DBG_TAG_MAX];
extern DBG_ITEM_PARSEINFO *Dbg_Parse_Info;

void preparsing(file_t *handle);

file_t *ispcfg_open(const char *file_name, int state)
{
	return cfg_open(file_name, state);
}

int ispcfg_close(file_t *handle)
{
	cfg_close(handle);
	return 0;
}

static int hex_len(unsigned int v)
{
	int digits = 1;

	while (v >>= 4)
		digits++;
	return digits + 2;
}

static int dec_len(unsigned int v)
{
	int digits = 1;

	while (v /= 10)
		digits++;
	return digits;
}

static int sdec_len(short v)
{
	if (v == (short)0x8000)
		return 1;
	return v < 0 ? dec_len(-v) + 1 : dec_len(v);
}

/* Prints one element and returns the length it is taken to have. */
static int print_element(char *str, const unsigned char *data, int i, int type)
{
	switch (type) {
	case eDBG_ITEM_TYPE_U8_ARRAY:
	case eDBG_ITEM_TYPE_U8_MATRIX:
		sprintf(str, "%d", data[i]);
		return dec_len(data[i]);
	case eDBG_ITEM_TYPE_U16_ARRAY:
	case eDBG_ITEM_TYPE_U16_MATRIX:
		sprintf(str, "0x%X", ((unsigned short *)data)[i]);
		return hex_len(((unsigned short *)data)[i]);
	case eDBG_ITEM_TYPE_S16_ARRAY:
		sprintf(str, "%d", ((short *)data)[i]);
		return sdec_len(((short *)data)[i]);
	default:
		sprintf(str, "0x%X", ((unsigned int *)data)[i]);
		return hex_len(((unsigned int *)data)[i]);
	}
}

static int wrap_line(char *str, int len, FILE *fs)
{
	if (len <= FLUSH_LEN)
		return len;
	str[len] = '\\';
	str[len + 1] = '\r';
	str[len + 2] = '\n';
	fwrite(str, 1, len + 3, fs);
	return 0;
}

static int print_name(char *str, const char *name)
{
	int len = strlen(name);

	memcpy(str, name + 4, len - 4);
	str[len - 4] = '=';
	return len - 3;
}

static void dump_array(char *str, const DBG_ITEM *item, const unsigned char *data, int type, FILE *fs)
{
	int len = print_name(str, item->pName);
	int i;

	for (i = 0; i < item->uNum; i++) {
		len = wrap_line(str, len, fs);
		len += print_element(str + len, data, i, type);
		if (i + 1 == item->uNum)
			break;
		str[len++] = ',';
	}
	str[len] = '\r';
	str[len + 1] = '\n';
	fwrite(str, 1, len + 2, fs);
}

static void dump_matrix(char *str, const DBG_ITEM *item, const unsigned char *data, int type, FILE *fs)
{
	int len = print_name(str, item->pName);
	int i = 0, col = 0;
	int x, y;

	MATRIX_SIZE(item->uNum, y, x);
	while (i < x * y) {
		if (col == 0) {
			str[len++] = '{';
		} else if (col % x == 0) {
			str[len] = '}';
			str[len + 1] = ',';
			str[len + 2] = '\\';
			str[len + 3] = '\r';
			str[len + 4] = '\n';
			fwrite(str, 1, len + 5, fs);
			len = 0;
			col = 0;
			continue;
		}
		len = wrap_line(str, len, fs);
		len += print_element(str + len, data, i, type);
		i++;
		col++;
		if (i == item->uNum)
			break;
		if (col % x == 0)
			continue;
		str[len++] = ',';
	}
	str[len] = '}';
	str[len + 1] = '\r';
	str[len + 2] = '\n';
	fwrite(str, 1, len + 3, fs);
}

void ispcfg_DumpDBGBuffer(file_t *handle)
{
	char cfg_str[256];
	int i;

	fseek(handle->fs, 0, SEEK_SET);
	handle->offset = 0;
	for (i = 0; i < DBG_TAG_MAX; i++) {
		DBG_ITEM *item = &Dbg_Items[i];
		unsigned char *data = libcamera_GetCameraInfo(0)->pDbgBuf + item->uBufferOffset + TAG_SIZE;
		int type = item->eType & TYPE_MASK;
		int len;

		switch (type) {
		case eDBG_ITEM_TYPE_U8:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, "%d", *data);
			break;
		case eDBG_ITEM_TYPE_U16:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, "%d", *(unsigned short *)data);
			break;
		case eDBG_ITEM_TYPE_S16:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, "%d", *(short *)data);
			break;
		case eDBG_ITEM_TYPE_U32:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, item->eType & eDBG_ITEM_TYPE_HEX ? "0x%x" : "%d", *(unsigned int *)data);
			break;
		case eDBG_ITEM_TYPE_S32:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, "%d", *(int *)data);
			break;
		case eDBG_ITEM_TYPE_DOUBLE:
			/* prints one half of the number with %d: kept from SigmaStar's library */
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, "%d", ((int *)data)[0]);
			break;
		case eDBG_ITEM_TYPE_U8_ARRAY:
		case eDBG_ITEM_TYPE_U16_ARRAY:
		case eDBG_ITEM_TYPE_S16_ARRAY:
		case eDBG_ITEM_TYPE_U32_ARRAY:
		case eDBG_ITEM_TYPE_S32_ARRAY:
			dump_array(cfg_str, item, data, type, handle->fs);
			continue;
		case eDBG_ITEM_TYPE_U8_MATRIX:
		case eDBG_ITEM_TYPE_U16_MATRIX:
		case eDBG_ITEM_TYPE_S32_MATRIX:
			dump_matrix(cfg_str, item, data, type, handle->fs);
			continue;
		case eDBG_ITEM_TYPE_MAX:
			if (strstr(item->pName, "_START")) {
				len = strlen(item->pName) - 10;
				cfg_str[0] = '[';
				memcpy(cfg_str + 1, item->pName + 4, len);
				cfg_str[len + 1] = ']';
				cfg_str[len + 2] = '\r';
				cfg_str[len + 3] = '\n';
				fwrite(cfg_str, 1, len + 4, handle->fs);
			}
			continue;
		default:
			continue;
		}
		len = strlen(cfg_str);
		cfg_str[len] = '\r';
		cfg_str[len + 1] = '\n';
		fwrite(cfg_str, 1, len + 2, handle->fs);
	}
}

bool xml_iqfile_VersionCheck(int iq_file_ver)
{
	char tmp_str[] = XML_VERSION;
	char *xml_ver = strtok(tmp_str, ".");

	if (!xml_ver) {
		printf("[XML version format error] xml version is %s, should be x.x\n", tmp_str);
		return FALSE;
	}
	return iq_file_ver == atoi(xml_ver);
}

int ispcfg_parse(file_t *handle, MSTAR_IQ *piq)
{
	unsigned long u4MaxSize = 0;
	char *pcfg_buf;
	int vMajor;
	int i;

	libcamera_GetCameraInfo(&u4MaxSize);
	pcfg_buf = IspSysMalloc(u4MaxSize);
	Dbg_Parse_Info = IspSysMalloc(sizeof(DBG_ITEM_PARSEINFO) * DBG_TAG_MAX);
	for (i = 0; i < DBG_TAG_MAX; i++) {
		Dbg_Parse_Info[i].parsed = FALSE;
		Dbg_Parse_Info[i].searched = FALSE;
	}
	fseek(handle->fs, 0, SEEK_SET);
	handle->offset = 0;
	preparsing(handle);
	fseek(handle->fs, 0, SEEK_SET);
	handle->offset = 0;

	for (i = 0; i < DBG_TAG_MAX; i++) {
		DBG_ITEM *item = &Dbg_Items[i];

		if ((item->eType & TYPE_MASK) < eDBG_ITEM_TYPE_MAX && Dbg_Parse_Info[i].searched == TRUE && item->pName) {
			if (cfg_getfieldstr(NULL, item->pName + 4, pcfg_buf, item->uNum, item->eType & TYPE_MASK, handle) > 0)
				cfg_setcfgbyenum(item->u4Tag, pcfg_buf);
			if (i == DBG_VERSION_MAJOR) {
				vMajor = 0;
				cfg_getcfgbyenum(DBG_VERSION_MAJOR, &vMajor);
				if (!xml_iqfile_VersionCheck(vMajor)) {
					printf("[error!!!] Version not match!! IQ file major version=%d  XML version=%s\n",
					       vMajor, XML_VERSION);
					IspSysFree(Dbg_Parse_Info);
					IspSysFree(pcfg_buf);
					Dbg_Parse_Info = NULL;
					assert(0);
				}
			}
		}
	}
	IspSysFree(Dbg_Parse_Info);
	IspSysFree(pcfg_buf);
	Dbg_Parse_Info = NULL;
	return 0;
}
