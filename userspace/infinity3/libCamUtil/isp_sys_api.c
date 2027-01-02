#include <dlfcn.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include "isp_sys_api.h"

int g_mmap_count;
int g_malloc_count;
int g_fopen_count;
int g_open_count;
int g_dlopen_count;

void *IspSysMmap(void *addr, size_t length, int prot, int flags, int fd, unsigned long offset)
{
	void *ptr = mmap(addr, length, prot, flags, fd, offset);

	if (ptr)
		g_mmap_count++;
	return ptr;
}

int IspSysMunmap(void *addr, size_t length)
{
	int ret = munmap(addr, length);

	if (ret == 0)
		g_mmap_count--;
	return ret;
}

void show_mmap_dbg_info(void)
{
	printf("mmap count = %d\n", g_mmap_count);
}

void *IspSysMalloc(size_t size)
{
	void *ptr = malloc(size);

	if (ptr)
		g_malloc_count++;
	return ptr;
}

void *IspSysCalloc(size_t num, size_t size)
{
	void *ptr = calloc(num, size);

	if (ptr)
		g_malloc_count++;
	return ptr;
}

void IspSysFree(void *ptr)
{
	g_malloc_count--;
	free(ptr);
}

void show_malloc_dbg_info(void)
{
	printf("malloc count = %d\n", g_malloc_count);
}

FILE *IspSysFOpen(const char *filename, const char *opentype)
{
	FILE *fd = fopen(filename, opentype);

	if (fd)
		g_fopen_count++;
	return fd;
}

void IspSysFClose(FILE *fd)
{
	g_fopen_count--;
	fclose(fd);
}

void show_fopen_dbg_info(void)
{
	printf("fopen count = %d\n", g_fopen_count);
}

int IspSysOpen(const char *pathname, int flag)
{
	int fd = open(pathname, flag);

	if (fd >= 0)
		g_open_count++;
	return fd;
}

void IspSysClose(int fd)
{
	g_open_count--;
	close(fd);
}

void show_open_dbg_info(void)
{
	printf("open count = %d\n", g_open_count);
}

void *IspSysDlOpen(const char *filename, int flags)
{
	void *handle = dlopen(filename, flags);

	if (!handle) {
		printf("dlopen failed, %s\n", dlerror());
		return NULL;
	}
	g_dlopen_count++;
	dlerror();
	return handle;
}

void IspSysDlClose(void *handle)
{
	g_dlopen_count--;
	dlclose(handle);
}

void show_dlopen_dbg_info(void)
{
	printf("dlopen count = %d\n", g_dlopen_count);
}
