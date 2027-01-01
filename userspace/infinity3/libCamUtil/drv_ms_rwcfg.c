#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include "drv_ms_ispcfg.h"
#include "drv_ms_rwcfg.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "libcamera.h"

#define MAX_LINE 256
#define FLUSH_LEN 200
#define TYPE_MASK 0x1fffffff
#define TAG_SIZE sizeof(unsigned long)

extern DBG_ITEM Dbg_Items[DBG_TAG_MAX];
extern DBG_ITEM_PARSEINFO *Dbg_Parse_Info;

static pthread_mutex_t _gtMutexDBGBuffer;
static int cur_file_ptr;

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

static int elapsed_ms(const struct timeval *t1, const struct timeval *t2)
{
	int timecost = (t2->tv_sec - t1->tv_sec) * 1000.0;

	return timecost + (t2->tv_usec - t1->tv_usec) / 1000.0;
}

int cfg_InitBinInfo(void *buffer)
{
	PCameraInfo_t CameraInfo;
	struct timeval t1, t2;

	pthread_mutex_init(&_gtMutexDBGBuffer, NULL);
	gettimeofday(&t1, NULL);
	ISP_DBG("~~~~~~~~~~~~~~ t1:%lu %lu\n", (unsigned long)t1.tv_sec, (unsigned long)t1.tv_usec);
	CameraInfo = libcamera_GetCameraInfo(0);
	memcpy(CameraInfo->pDbgBuf, (unsigned char *)buffer + sizeof(CfgBinHeader), CameraInfo->u4DbgBufSize);
	gettimeofday(&t2, NULL);
	ISP_DBG("~~~~~~~~~~~~~~ t2:%lu %lu\n", (unsigned long)t2.tv_sec, (unsigned long)t2.tv_usec);
	ISP_DBG("parsing end : %d\n", elapsed_ms(&t1, &t2));
	return 0;
}

int cfg_InitDBGInfo(const char *name, const int flag, file_t *file_handler, bool useCFG, int cfg_checksum)
{
	PCameraInfo_t CameraInfo;
	struct timeval t1, t2;
	CfgBinHeader header;
	FILE *pFile;
	int i, checksum;

	pthread_mutex_init(&_gtMutexDBGBuffer, NULL);
	gettimeofday(&t1, NULL);
	ISP_DBG("~~~~~~~~~~~~~~ t1:%lu %lu\n", (unsigned long)t1.tv_sec, (unsigned long)t1.tv_usec);
	CameraInfo = libcamera_GetCameraInfo(0);
	if (useCFG) {
		file_handler = cfg_open(name, flag);
		ISP_DBG("open cfg file :%s\n", name);
		if (!file_handler) {
			ISP_DBG("file name:%s not found!!!!!!!!!!!\r\n", name);
			return -1;
		}
		ispcfg_parse(file_handler, NULL);
		cfg_close(file_handler);
	} else {
		ISP_DBG("open bin file :%s\n", name);
		pFile = IspSysFOpen(name, "r");
		if (!pFile) {
			ISP_DBG("open dbg file error!!\n");
			return -1;
		}
		if (fread(&header, 1, sizeof(header), pFile) == 0) {
			ISP_DBG("read file error %u , 0x%x\n", CameraInfo->u4DbgBufSize, (unsigned int)CameraInfo->pDbgBuf);
			IspSysFClose(pFile);
			return -1;
		}
		fread(CameraInfo->pDbgBuf, 1, CameraInfo->u4DbgBufSize, pFile);
		checksum = 0;
		for (i = 0; i < CameraInfo->u4DbgBufSize / 4; i++)
			checksum += ((int *)CameraInfo->pDbgBuf)[i];
		if (header.checksum != checksum) {
			ISP_DBG("CFG binary checksum= %d,%d size:%dError!!\n", header.checksum, checksum,
				CameraInfo->u4DbgBufSize);
			IspSysFClose(pFile);
			return -1;
		}
		ISP_DBG("CFG binary checksum= %d,%d OK!!\n", header.checksum, checksum);
		IspSysFClose(pFile);
	}
	gettimeofday(&t2, NULL);
	ISP_DBG("~~~~~~~~~~~~~~ t2:%lu %lu\n", (unsigned long)t2.tv_sec, (unsigned long)t2.tv_usec);
	ISP_DBG("parsing end : %d\n", elapsed_ms(&t1, &t2));
	return 0;
}

void libcamera_ReleaseDBGBuffer(void);

void cfg_ReleaseDBGInfo(void)
{
	pthread_mutex_lock(&_gtMutexDBGBuffer);
	libcamera_ReleaseDBGBuffer();
	pthread_mutex_unlock(&_gtMutexDBGBuffer);
}

static int is_delimeter(const char c)
{
	switch (c) {
	case ' ':
	case '\t':
	case '\n':
	case '\r':
	case '\0':
	case '#':
	case '/':
	case '=':
	case '\\':
		return 1;
	}
	return 0;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

int readline(file_t *cfile, char **line, const int size)
{
	char *start, *end, *p1, *p2, *p3;
	int n;

	if (cfile->mmap_ptr == NULL || cfile->mmap_ptr == (void *)-1)
		return 0;
	if (cfile->offset >= cfile->mmap_size - 1)
		return -1;
	start = (char *)cfile->mmap_ptr + cfile->offset;
	if (*start == '\0')
		return -1;
	n = cfile->mmap_size - cfile->offset;
	end = start + size;
	p1 = memchr(start, '\n', MIN(n, MAX_LINE));
	if (!p1)
		p1 = end;
	p2 = memchr(start, '\r', MIN(n, MAX_LINE));
	if (!p2)
		p2 = end;
	p3 = memchr(start, '\0', MIN(n, MAX_LINE));
	if (!p3)
		p3 = end;
	if (p1 == end && p2 == end && p3 == end)
		return -1;
	if (p1 < p2)
		n = MIN(p1, p3) - start;
	else
		n = MIN(p2, p3) - start;
	if (n < MAX_LINE - 1)
		*line = start;
	(*line)[n] = '\0';
	if (p2 == (char *)cfile->mmap_ptr + cfile->offset + size)
		cfile->offset += n + 1;
	else
		cfile->offset += n + 2;
	return n;
}

static int find_section(const char *section, file_t *cfile)
{
	char *s1, *s2, *line;

	do {
		if (readline(cfile, &line, MAX_LINE) < 0)
			return -1;
		s1 = strchr(line, '[');
		if (!s1)
			continue;
		s2 = strchr(line, ']');
		if (s2)
			*s2 = '\0';
		if (strcmp(s1 + 1, section) == 0)
			return 0;
	} while (1);
}

void preparsing(file_t *cfile)
{
	char *s1, *line;
	int i;

	while (readline(cfile, &line, MAX_LINE) >= 0) {
		s1 = strchr(line, '=');
		if (!s1)
			continue;
		*s1 = '\0';
		for (i = 0; i < DBG_TAG_MAX; i++) {
			if (strcmp(Dbg_Items[i].pName + 4, line) == 0) {
				Dbg_Parse_Info[i].searched = TRUE;
				break;
			}
		}
		*s1 = '=';
	}
}

static char *key_value(char *s1, int keylen)
{
	char *s2 = strchr(s1 + keylen, '=');

	if (!s2)
		return NULL;
	s2++;
	while (*s2 == ' ')
		s2++;
	return s2;
}

static char *find_keystring(const char *keyname, file_t *cfile, char **line)
{
	static int rec_offset;
	int keylen = strlen(keyname);
	char *s1;

	rec_offset = cfile->offset;
	while (readline(cfile, line, MAX_LINE) >= 0) {
		s1 = strstr(*line, keyname);
		if (s1 && is_delimeter(s1[keylen]))
			return key_value(s1, keylen);
	}
	fseek(cfile->fs, 0, SEEK_SET);
	cfile->offset = 0;
	ISP_DBG("around!!\n");
	while (rec_offset - cfile->offset > 0) {
		readline(cfile, line, MAX_LINE);
		s1 = strstr(*line, keyname);
		if (s1 && is_delimeter(s1[keylen]))
			return key_value(s1, keylen);
	}
	return NULL;
}

void SetCurrentFilePtr(int file_ptr)
{
	cur_file_ptr = file_ptr;
}

void GetCurrentFilePtr(int *file_ptr)
{
	*file_ptr = cur_file_ptr;
}

/* The size check adds the length to the address of the string and the buffer grows once at most:
   kept from SigmaStar's library. */
void WriteFileByMMAP(char *WriteStr, int size_unit, int size, file_t *handle)
{
	int file_ptr = 0;

	GetCurrentFilePtr(&file_ptr);
	if (handle->mmap_size < (int)((unsigned int)WriteStr + size_unit * size)) {
		ISP_DBG("remap:%x\r\n", handle->mmap_size * 6 / 5);
		handle->mmap_ptr = realloc(handle->mmap_ptr, handle->mmap_size * 6 / 5);
		handle->mmap_size = handle->mmap_size * 6 / 5;
	}
	memcpy((char *)handle->mmap_ptr + file_ptr, WriteStr, size_unit * size);
	SetCurrentFilePtr(file_ptr + size_unit * size);
}

file_t *cfg_open(const char *name, const int flag)
{
	file_t *cfile = IspSysMalloc(sizeof(*cfile));
	struct stat sb;

	if (!cfile)
		return NULL;
	switch (flag) {
	case 0:
		cfile->fs = IspSysFOpen(name, "rb");
		break;
	case 1:
		cfile->fs = IspSysFOpen(name, "wb");
		break;
	case 2:
		cfile->fs = IspSysFOpen(name, "wb+");
		break;
	}
	if (!cfile->fs) {
		IspSysFree(cfile);
		return NULL;
	}
	cfile->mmap_fd = open(name, O_RDONLY);
	if (cfile->mmap_fd == -1) {
		ISP_DBG("mmap_fd error\n");
	} else {
		fstat(cfile->mmap_fd, &sb);
		cfile->mmap_size = sb.st_size;
		cfile->mmap_ptr = IspSysMalloc(cfile->mmap_size);
		if (!cfile->mmap_ptr)
			ISP_DBG("mmap_ptr:0x%x\r\n", 0);
		else
			fread(cfile->mmap_ptr, cfile->mmap_size, 1, cfile->fs);
	}
	if (cfile->fd == -1)
		ISP_DBG("mmap err\r\n");
	cfile->offset = 0;
	return cfile;
}

void cfg_close(file_t *f)
{
	if (!f)
		return;
	if (f->fs) {
		if (f->mmap_ptr)
			IspSysFree(f->mmap_ptr);
		IspSysClose(f->mmap_fd);
		IspSysFClose(f->fs);
	}
	IspSysFree(f);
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

static int sdec_len(int v)
{
	if (v == (int)0x80000000)
		return 1;
	return v < 0 ? dec_len(-v) + 1 : dec_len(v);
}

/* Prints one element and returns the length it is taken to have. */
static int print_element(char *str, const unsigned char *data, int i, int type, int hex)
{
	switch (type) {
	case eDBG_ITEM_TYPE_U8_ARRAY:
	case eDBG_ITEM_TYPE_U8_MATRIX:
		sprintf(str, hex ? "0x%X" : type == eDBG_ITEM_TYPE_U8_ARRAY ? "%d" : "%u", data[i]);
		return hex ? hex_len(data[i]) : dec_len(data[i]);
	case eDBG_ITEM_TYPE_U16_ARRAY:
	case eDBG_ITEM_TYPE_U16_MATRIX:
		sprintf(str, hex ? "0x%X" : "%u", ((unsigned short *)data)[i]);
		return hex ? hex_len(((unsigned short *)data)[i]) : dec_len(((unsigned short *)data)[i]);
	case eDBG_ITEM_TYPE_S16_ARRAY:
		sprintf(str, hex ? "0x%X" : "%d", ((short *)data)[i]);
		/* the length of a hexadecimal one is taken from a 32 bit table: kept from SigmaStar's library */
		return hex ? hex_len(((unsigned int *)data)[i] & 0xffff) : sdec_len(((short *)data)[i]);
	case eDBG_ITEM_TYPE_U32_ARRAY:
	case eDBG_ITEM_TYPE_U32_MATRIX:
		sprintf(str, hex ? "0x%lX" : "%lu", ((unsigned long *)data)[i]);
		return hex ? hex_len(((unsigned long *)data)[i]) : dec_len(((unsigned long *)data)[i]);
	default:
		sprintf(str, hex ? "0x%lX" : "%ld", ((long *)data)[i]);
		return hex ? hex_len(((unsigned long *)data)[i]) : sdec_len(((long *)data)[i]);
	}
}

static int wrap_line(char *str, int len, FILE *fs)
{
	if (len <= FLUSH_LEN)
		return len;
	str[len] = '\\';
	str[len + 1] = '\n';
	fwrite(str, 1, len + 2, fs);
	return 0;
}

static int print_name(char *str, const char *name)
{
	int len = strlen(name);

	memcpy(str, name + 4, len - 4);
	str[len - 4] = '=';
	return len - 3;
}

static void flush_array(char *str, const DBG_ITEM *item, const unsigned char *data, int type, int hex, FILE *fs)
{
	int name_len = print_name(str, item->pName);
	int len = name_len;
	int i;

	for (i = 0; i < item->uNum; i++) {
		len = wrap_line(str, len, fs);
		if (type == eDBG_ITEM_TYPE_U8_ARRAY && hex) {
			/* the first word, always behind the name: kept from SigmaStar's library */
			sprintf(str + name_len, "0x%lX", *(unsigned long *)data);
			len += hex_len(data[i]);
		} else {
			len += print_element(str + len, data, i, type, hex);
		}
		if (i + 1 == item->uNum)
			break;
		str[len++] = ',';
	}
	str[len] = '\n';
	fwrite(str, 1, len + 1, fs);
}

static void flush_matrix(char *str, const DBG_ITEM *item, const unsigned char *data, int type, int hex, FILE *fs)
{
	int len = print_name(str, item->pName);
	int x, y;
	int i = 0, col = 0;

	MATRIX_SIZE(item->uNum, y, x);
	while (i < x * y) {
		if (col == 0) {
			str[len++] = '{';
		} else if (col % x == 0) {
			str[len] = '}';
			str[len + 1] = ',';
			str[len + 2] = '\\';
			str[len + 3] = '\n';
			fwrite(str, 1, len + 4, fs);
			len = 0;
			col = 0;
			continue;
		}
		len = wrap_line(str, len, fs);
		len += print_element(str + len, data, i, type, hex);
		i++;
		col++;
		if (i == item->uNum)
			break;
		if (col % x == 0)
			continue;
		str[len++] = ',';
	}
	str[len] = '}';
	str[len + 1] = '\n';
	fwrite(str, 1, len + 2, fs);
}

void ispcfg_flush(file_t *handle)
{
	char cfg_str[256];
	int i;

	fseek(handle->fs, 0, SEEK_SET);
	handle->offset = 0;
	for (i = 0; i < DBG_TAG_MAX; i++) {
		DBG_ITEM *item = &Dbg_Items[i];
		unsigned char *data = libcamera_GetCameraInfo(0)->pDbgBuf + item->uBufferOffset + TAG_SIZE;
		int hex = (item->eType & eDBG_ITEM_TYPE_HEX) != 0;
		int type = item->eType & (TYPE_MASK | eDBG_ITEM_TYPE_TMPVALUE | eDBG_ITEM_TYPE_COMMAND);
		int len;

		switch (type) {
		case eDBG_ITEM_TYPE_U8:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, hex ? "0x%x" : "%u", *data);
			break;
		case eDBG_ITEM_TYPE_U16:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, hex ? "0x%x" : "%u", *(unsigned short *)data);
			break;
		case eDBG_ITEM_TYPE_S16:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, hex ? "0x%x" : "%d", *(short *)data);
			break;
		case eDBG_ITEM_TYPE_U32:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, hex ? "0x%lx" : "%lu", *(unsigned long *)data);
			break;
		case eDBG_ITEM_TYPE_S32:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, hex ? "0x%lx" : "%ld", *(long *)data);
			break;
		case eDBG_ITEM_TYPE_DOUBLE:
			len = print_name(cfg_str, item->pName);
			sprintf(cfg_str + len, "%f", *(double *)data);
			break;
		case eDBG_ITEM_TYPE_U8_ARRAY:
		case eDBG_ITEM_TYPE_U16_ARRAY:
		case eDBG_ITEM_TYPE_S16_ARRAY:
		case eDBG_ITEM_TYPE_U32_ARRAY:
		case eDBG_ITEM_TYPE_S32_ARRAY:
			flush_array(cfg_str, item, data, type, hex, handle->fs);
			continue;
		case eDBG_ITEM_TYPE_U8_MATRIX:
		case eDBG_ITEM_TYPE_U16_MATRIX:
		case eDBG_ITEM_TYPE_U32_MATRIX:
		case eDBG_ITEM_TYPE_S32_MATRIX:
			flush_matrix(cfg_str, item, data, type, hex, handle->fs);
			continue;
		case eDBG_ITEM_TYPE_MAX:
			if (strstr(item->pName, "_START")) {
				len = strlen(item->pName) - 10;
				cfg_str[0] = '[';
				memcpy(cfg_str + 1, item->pName + 4, len);
				cfg_str[len + 1] = ']';
				cfg_str[len + 2] = '\n';
				fwrite(cfg_str, 1, len + 3, handle->fs);
			}
			continue;
		default:
			continue;
		}
		len = strlen(cfg_str);
		cfg_str[len] = '\n';
		fwrite(cfg_str, 1, len + 1, handle->fs);
	}
}

/* Rows times columns where the columns alone belong: kept from SigmaStar's library. */
int getBufferData(void *buf, int x, int y, int num, DBG_ITEM_TYPE type)
{
	int x_num, y_num;

	switch (type & TYPE_MASK) {
	case eDBG_ITEM_TYPE_U8:
	case eDBG_ITEM_TYPE_U8_ARRAY:
		return ((unsigned char *)buf)[x];
	case eDBG_ITEM_TYPE_U16:
	case eDBG_ITEM_TYPE_U16_ARRAY:
		return ((unsigned short *)buf)[x];
	case eDBG_ITEM_TYPE_S16:
	case eDBG_ITEM_TYPE_S16_ARRAY:
		return ((short *)buf)[x];
	case eDBG_ITEM_TYPE_U32:
	case eDBG_ITEM_TYPE_S32:
	case eDBG_ITEM_TYPE_U32_ARRAY:
	case eDBG_ITEM_TYPE_S32_ARRAY:
		return ((int *)buf)[x];
	case eDBG_ITEM_TYPE_U8_MATRIX:
		MATRIX_SIZE(num, y_num, x_num);
		return ((unsigned char *)buf)[x_num * y_num * x + y];
	case eDBG_ITEM_TYPE_U16_MATRIX:
		MATRIX_SIZE(num, y_num, x_num);
		return ((unsigned short *)buf)[x_num * y_num * x + y];
	case eDBG_ITEM_TYPE_U32_MATRIX:
	case eDBG_ITEM_TYPE_S32_MATRIX:
		MATRIX_SIZE(num, y_num, x_num);
		return ((int *)buf)[x_num * y_num * x + y];
	default:
		return 0;
	}
}

static int is_matrix(int type)
{
	return type >= eDBG_ITEM_TYPE_U8_MATRIX && type <= eDBG_ITEM_TYPE_S32_MATRIX;
}

static unsigned int item_count(const DBG_ITEM *item)
{
	unsigned int x, y;

	if (!is_matrix(item->eType & TYPE_MASK))
		return item->uNum;
	MATRIX_SIZE(item->uNum, y, x);
	return x * y;
}

int cfg_getcfgbyenum(DBG_TAG dbg_item_tag, void *buf)
{
	DBG_ITEM *item = &Dbg_Items[dbg_item_tag];
	unsigned char *header = libcamera_GetCameraInfo(0)->pDbgBuf + item->uBufferOffset;
	unsigned int size = item_count(item) * item->uSize;

	pthread_mutex_lock(&_gtMutexDBGBuffer);
	memcpy(buf, header + TAG_SIZE, size);
	pthread_mutex_unlock(&_gtMutexDBGBuffer);
	return 0;
}

int cfg_setcfgbyenum(DBG_TAG dbg_item_tag, void *buf)
{
	DBG_ITEM *item = &Dbg_Items[dbg_item_tag];
	unsigned char *header = libcamera_GetCameraInfo(0)->pDbgBuf + item->uBufferOffset;
	unsigned int size = item_count(item) * item->uSize;

	pthread_mutex_lock(&_gtMutexDBGBuffer);
	*(unsigned long *)header = dbg_item_tag;
	memcpy(header + TAG_SIZE, buf, size);
	pthread_mutex_unlock(&_gtMutexDBGBuffer);
	return 0;
}

int cfg_getcfg_info_byenum(DBG_TAG dbg_item_tag, void *buf, iq_cfg_info *info)
{
	DBG_ITEM *item = &Dbg_Items[dbg_item_tag];
	int type = item->eType & TYPE_MASK;
	int x = item->uNum, y = 1;

	if (is_matrix(type))
		MATRIX_SIZE(item->uNum, y, x);
	info->col = x;
	info->row = y;
	info->type = type;
	info->offset = item->uBufferOffset;
	return 1;
}

static void store_element(char *buf, int i, int datatype, const char *token)
{
	switch (datatype) {
	case eDBG_ITEM_TYPE_U8_ARRAY:
	case eDBG_ITEM_TYPE_U8_MATRIX:
		buf[i] = strtoul(token, NULL, 0);
		break;
	case eDBG_ITEM_TYPE_U16_ARRAY:
	case eDBG_ITEM_TYPE_S16_ARRAY:
	case eDBG_ITEM_TYPE_U16_MATRIX:
		((unsigned short *)buf)[i] = strtoul(token, NULL, 0);
		break;
	case eDBG_ITEM_TYPE_DOUBLE_ARRAY:
		((double *)buf)[i] = atof(token);
		break;
	default:
		((unsigned long *)buf)[i] = strtoul(token, NULL, 0);
		break;
	}
}

int cfg_getfieldstr(const char *section, const char *keyname, char *buf, int size, int datatype, file_t *cfile)
{
	static const char seps[] = ", ";
	char *keystr, *line, *token;
	char lastc;
	int matrix = datatype == eDBG_ITEM_TYPE_U8_MATRIX || datatype == eDBG_ITEM_TYPE_U16_MATRIX ||
		     datatype == eDBG_ITEM_TYPE_U32_MATRIX || datatype == eDBG_ITEM_TYPE_S32_MATRIX;
	int x = 0, y = 0;
	int n = 0, i = 0, j = 0;
	int LBCS = 0, RBCS = 0;
	int len;

	if (section && find_section(section, cfile) < 0) {
		ISP_DBG("section not found\n");
		return -1;
	}
	keystr = find_keystring(keyname, cfile, &line);
	if (!keystr) {
		ISP_DBG("keyname not found:%s\n", keyname);
		return -1;
	}
	if (matrix)
		MATRIX_SIZE(size, y, x);

	pthread_mutex_lock(&_gtMutexDBGBuffer);
	while (1) {
		lastc = '\0';
		for (len = (unsigned short)strlen(keystr); len > 0; len--) {
			if (keystr[len - 1] != ' ') {
				lastc = keystr[len - 1];
				break;
			}
		}
		while (keystr) {
			while (*keystr == ' ')
				keystr++;
			token = strsep(&keystr, seps);
			if (*token == '\\' || *token == '\0')
				break;
			if (matrix) {
				if (*token == '{') {
					LBCS++;
					token++;
				} else if (*token == '}') {
					RBCS++;
					token = NULL;
				} else if (token[strlen(token) - 1] == '}') {
					token[strlen(token) - 1] = '\0';
					RBCS++;
				}
				if (LBCS == 0) {
					pthread_mutex_unlock(&_gtMutexDBGBuffer);
					return 0;
				}
				if (token) {
					n++;
					store_element(buf, x * j + i, datatype, token);
				}
				if (LBCS == RBCS) {
					i = 0;
					if (++j > y)
						break;
				} else if (++i > x) {
					break;
				}
				if (!token || token[strlen(token) - 1] == '\\')
					break;
				continue;
			}
			switch (datatype) {
			case eDBG_ITEM_TYPE_U8:
				*(unsigned char *)buf = strtoul(token, NULL, 0);
				goto scalar;
			case eDBG_ITEM_TYPE_U16:
			case eDBG_ITEM_TYPE_S16:
				*(unsigned short *)buf = strtoul(token, NULL, 0);
				goto scalar;
			case eDBG_ITEM_TYPE_U32:
			case eDBG_ITEM_TYPE_S32:
				*(unsigned long *)buf = strtoul(token, NULL, 0);
				goto scalar;
			case eDBG_ITEM_TYPE_DOUBLE:
				*(double *)buf = atof(token);
				goto scalar;
			case eDBG_ITEM_TYPE_STRING:
				pthread_mutex_unlock(&_gtMutexDBGBuffer);
				strcpy(buf, token);
				return 1;
			case eDBG_ITEM_TYPE_U8_ARRAY:
			case eDBG_ITEM_TYPE_U16_ARRAY:
			case eDBG_ITEM_TYPE_S16_ARRAY:
			case eDBG_ITEM_TYPE_U32_ARRAY:
			case eDBG_ITEM_TYPE_S32_ARRAY:
			case eDBG_ITEM_TYPE_DOUBLE_ARRAY:
				if (*token == '{')
					token++;
				store_element(buf, n++, datatype, token);
				if (n == size) {
					pthread_mutex_unlock(&_gtMutexDBGBuffer);
					return size;
				}
				break;
			}
		}
		if (lastc != '\\')
			break;
		do {
			if (readline(cfile, &line, MAX_LINE) < 0)
				goto end;
		} while (*line == '\0');
		keystr = line;
	}
end:
	pthread_mutex_unlock(&_gtMutexDBGBuffer);
	return LBCS == RBCS ? n : 0;
scalar:
	pthread_mutex_unlock(&_gtMutexDBGBuffer);
	return 1;
}

int cfg_setfield(const char *section, const char *keyname, void *Buffer, unsigned long write_cnt, DBG_ITEM_TYPE write_type,
		 file_t *cfile)
{
	char *line, *file_data_buffer, *write_buffer;
	int truncate_pos, file_size, buf_size;
	int i, n;

	fseek(cfile->fs, 0, SEEK_END);
	file_size = ftell(cfile->fs);
	fseek(cfile->fs, 0, SEEK_SET);
	cfile->offset = 0;
	if (!section)
		return 0;
	if (find_section(section, cfile) < 0)
		return -1;
	if (!find_keystring(keyname, cfile, &line))
		return -1;
	truncate_pos = ftell(cfile->fs);
	buf_size = file_size - truncate_pos;
	file_data_buffer = IspSysCalloc(1, buf_size);
	write_buffer = IspSysMalloc(write_cnt * 2);
	if (!file_data_buffer || !write_buffer) {
		if (file_data_buffer)
			IspSysFree(file_data_buffer);
		else
			IspSysFree(write_buffer);
		return -1;
	}
	fread(file_data_buffer, buf_size, 1, cfile->fs);
	fseek(cfile->fs, truncate_pos, SEEK_SET);
	n = 0;
	i = 0;
	do {
		char c = ((char *)Buffer)[i];

		if (c == '\\') {
			/* one byte of the buffer stays as it was: kept from SigmaStar's library */
			write_buffer[n++] = '\n';
		} else if (c == '\0') {
			write_buffer[n] = '\n';
			break;
		} else {
			write_buffer[n] = c;
		}
		n++;
		i++;
	} while (i < write_cnt && n < write_cnt * 2);
	fwrite(write_buffer, 1, n, cfile->fs);
	fwrite(file_data_buffer, 1, buf_size, cfile->fs);
	IspSysFree(file_data_buffer);
	IspSysFree(write_buffer);
	return 0;
}

int cfg_strtotab_u32(char *str, unsigned long *tab, unsigned long count)
{
	char *string = str, *token;
	int i = 0;

	do {
		token = strsep(&string, ", ");
		if (!token)
			break;
		if (*token)
			tab[i++] = strtol(token, NULL, 0);
	} while (i < count);
	return i;
}

int cfg_strtotab_s32(char *str, long *tab, int count)
{
	char *string = str, *token;
	int i = 0;

	do {
		token = strsep(&string, ", ");
		if (!token)
			break;
		if (*token)
			tab[i++] = strtoul(token, NULL, 0);
	} while (i < count);
	return i;
}
