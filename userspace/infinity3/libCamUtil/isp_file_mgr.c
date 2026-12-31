#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "isp_file_mgr.h"
#include "isp_sys_api.h"

#define CFG_DIR "/data/cfg"
#define UNZIP_RATIO 20

size_t tinfl_decompress_mem_to_mem(void *pOut_buf, size_t out_buf_len, const void *pSrc_buf, size_t src_buf_len, int flags);

typedef struct {
	struct list_head list;
	ISP_FILE_ID id;
	char file_name[64];
} filemgr_file_iter;

filemgr_handle g_file_mgr;

/* No return value in SigmaStar's library: the caller gets whatever the register holds. */
int filemgr_init(filemgr_handle *handle)
{
	int ret;

	__asm__("" : "=r"(ret));
	INIT_LIST_HEAD(&handle->file_list);
	strcpy(handle->file_path, CFG_DIR);
	return ret;
}

int filemgr_release(filemgr_handle *handle)
{
	while (!list_empty(&handle->file_list)) {
		filemgr_file_iter *iter = list_entry(handle->file_list.next, filemgr_file_iter, list);

		list_del(&iter->list);
		IspSysFree(iter);
	}
	return 0;
}

int filemgr_get_file_name(filemgr_handle *handle, ISP_FILE_ID id, char *file_name)
{
	struct list_head *iter;

	list_for_each(iter, &handle->file_list) {
		filemgr_file_iter *elm = list_entry(iter, filemgr_file_iter, list);

		if (elm->id == id) {
			strcpy(file_name, elm->file_name);
			return strlen(file_name);
		}
	}
	return -1;
}

const char *filemgr_get_file_name_ref(filemgr_handle *handle, ISP_FILE_ID id)
{
	struct list_head *iter;

	list_for_each(iter, &handle->file_list) {
		filemgr_file_iter *elm = list_entry(iter, filemgr_file_iter, list);

		if (elm->id == id)
			return elm->file_name;
	}
	return NULL;
}

int filemgr_get_file_path_name(filemgr_handle *handle, ISP_FILE_ID id, char *path_name)
{
	struct list_head *iter;

	list_for_each(iter, &handle->file_list) {
		filemgr_file_iter *elm = list_entry(iter, filemgr_file_iter, list);

		if (elm->id == id) {
			sprintf(path_name, "%s/%s", handle->file_path, elm->file_name);
			return strlen(path_name);
		}
	}
	return -1;
}

int filemgr_set_file(filemgr_handle *handle, ISP_FILE_ID id, const char *name)
{
	struct list_head *iter;
	filemgr_file_iter *elm;

	list_for_each(iter, &handle->file_list) {
		elm = list_entry(iter, filemgr_file_iter, list);
		if (elm->id == id) {
			snprintf(elm->file_name, sizeof(elm->file_name), name);
			return 0;
		}
	}
	elm = IspSysMalloc(sizeof(*elm));
	if (!elm)
		return -1;
	strncpy(elm->file_name, name, sizeof(elm->file_name));
	elm->id = id;
	list_add_tail(&elm->list, &handle->file_list);
	return 0;
}

int filemgr_del_file(filemgr_handle *handle, ISP_FILE_ID id)
{
	struct list_head *iter, *tmp;

	list_for_each_safe(iter, tmp, &handle->file_list) {
		filemgr_file_iter *elm = list_entry(iter, filemgr_file_iter, list);

		if (elm->id == id) {
			list_del(iter);
			return 0;
		}
	}
	return -1;
}

int filemgr_set_file_dir(filemgr_handle *handle, const char *path)
{
	strcpy(handle->file_path, path);
	return 0;
}

const char *filemgr_get_file_dir(filemgr_handle *handle)
{
	return handle->file_path;
}

int unmz(const char *src_name, const char *dest_name)
{
	int fileSize, lzmSize;
	void *outbuf, *srcbuf;
	int ret;
	FILE *dest, *src;

	printf("unmz %s to %s \n", src_name, dest_name);
	src = IspSysFOpen(src_name, "rb");
	if (!src) {
		printf("open %s file error\n", src_name);
		return -1;
	}
	fseek(src, 0, SEEK_END);
	fileSize = ftell(src);
	fseek(src, 0, SEEK_SET);
	srcbuf = IspSysMalloc(fileSize);
	lzmSize = fileSize * UNZIP_RATIO;
	outbuf = IspSysMalloc(lzmSize);
	fread(srcbuf, 1, fileSize, src);
	IspSysFClose(src);
	ret = tinfl_decompress_mem_to_mem(outbuf, lzmSize, srcbuf, fileSize, 0);
	dest = IspSysFOpen(dest_name, "wb");
	if (!dest) {
		printf("open %s fail\n", dest_name);
		if (srcbuf)
			IspSysFree(srcbuf);
		if (outbuf)
			IspSysFree(outbuf);
		return -1;
	}
	fwrite(outbuf, 1, ret, dest);
	fflush(dest);
	IspSysFClose(dest);
	IspSysFree(srcbuf);
	IspSysFree(outbuf);
	return 0;
}

int unmzGetSize(const char *src_name)
{
	FILE *fd = IspSysFOpen(src_name, "rb");
	int len;

	if (!fd)
		return 0;
	fseek(fd, 0, SEEK_END);
	len = ftell(fd);
	fseek(fd, 0, SEEK_SET);
	IspSysFClose(fd);
	return len * UNZIP_RATIO;
}

int unmzToMem(const char *src_name, void *buf)
{
	int fileSize, lzmSize;
	void *srcbuf;
	FILE *src;

	printf("unmz %s to bin buffer \n", src_name);
	src = IspSysFOpen(src_name, "rb");
	if (!src) {
		printf("open %s file error\n", src_name);
		return -1;
	}
	fseek(src, 0, SEEK_END);
	fileSize = ftell(src);
	fseek(src, 0, SEEK_SET);
	srcbuf = IspSysMalloc(fileSize);
	lzmSize = fileSize * UNZIP_RATIO;
	fread(srcbuf, 1, fileSize, src);
	IspSysFClose(src);
	tinfl_decompress_mem_to_mem(buf, lzmSize, srcbuf, fileSize, 0);
	IspSysFree(srcbuf);
	return 0;
}

int file_checksum(const char *file_name, int *result)
{
	int chk_sum = 0;
	unsigned char *buf;
	FILE *fd = IspSysFOpen(file_name, "rb");
	int n, nbytes;

	if (!fd)
		return -1;
	buf = IspSysCalloc(1, 4096);
	while (!feof(fd)) {
		nbytes = fread(buf, 1, 4096, fd);
		for (n = 0; n < nbytes / 4; n++)
			chk_sum += ((int *)buf)[n];
	}
	IspSysFree(buf);
	IspSysFClose(fd);
	*result = chk_sum;
	return 0;
}

void get_isp_cfg_path(char *cfg_path)
{
	char *cur = getenv("ISP_CFG_PATH");

	if (cur)
		strcpy(cfg_path, cur);
	else
		strcpy(cfg_path, CFG_DIR);
}
