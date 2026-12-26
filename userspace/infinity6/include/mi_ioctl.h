/* The ioctl wrapper the libraries were built with: the kernel takes the length
 * and address of the payload, not the payload itself. The names and layout of
 * __tr and __rval are those of the debug build. */
#ifndef MI_IOCTL_H
#define MI_IOCTL_H

#define MI_IOCTL(fd, command, length, argument, tag)                            \
	({                                                                       \
		struct { int __len; unsigned long long __ptr; } __tr;                \
		int __rval;                                                          \
		__tr.__len = (length);                                               \
		__tr.__ptr = (int)(argument);                                        \
		__rval = ioctl((fd), (command), &__tr);                              \
		if (__rval == -1)                                                    \
			printf("[%s] failed to ioctl 0x%08x!(%s)\n", (tag), (command),   \
			       strerror(errno));                                         \
		__rval;                                                              \
	})

#endif
