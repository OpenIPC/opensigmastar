#ifndef _IQSERVER_VISIBILITY_H_
#define _IQSERVER_VISIBILITY_H_

/* Iford's library exports its internal functions and variables, the others keep them hidden. */
#ifdef CHIP_IFORD
#define IQSERVER_LOCAL_BEGIN
#define IQSERVER_LOCAL_END
#else
#define IQSERVER_LOCAL_BEGIN _Pragma("GCC visibility push(hidden)")
#define IQSERVER_LOCAL_END _Pragma("GCC visibility pop")
#endif

#endif
