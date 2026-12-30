#ifndef _IF_CHECK_H_
#define _IF_CHECK_H_

#include <linux/stddef.h>
#include <linux/module.h>

#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) IF_CAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) IF_CAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define CHECK_ENUM(e, n) typedef char __attribute__((unused)) IF_CAT(en_, __LINE__)[((int)(e) == (n)) ? 1 : -1]
#define IF_CAT(a, b) IF_CAT2(a, b)
#define IF_CAT2(a, b) a##b

#endif
