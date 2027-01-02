#ifndef _ISP_SYS_API_H_
#define _ISP_SYS_API_H_

#include <sys/types.h>
#include <stdio.h>
#include <stddef.h>

void *IspSysMmap(void *addr, size_t length, int prot, int flags, int fd, unsigned long offset);
int IspSysMunmap(void *addr, size_t length);
void *IspSysMalloc(size_t size);
void *IspSysCalloc(size_t num, size_t size);
void IspSysFree(void *ptr);
void show_malloc_dbg_info(void);
FILE *IspSysFOpen(const char *filename, const char *opentype);
void IspSysFClose(FILE *fd);
void show_fopen_dbg_info(void);
int IspSysOpen(const char *pathname, int flag);
void IspSysClose(int fd);
void show_open_dbg_info(void);
void *IspSysDlOpen(const char *, int);
void IspSysDlClose(void *);
void show_dlopen_dbg_info(void);

#endif
