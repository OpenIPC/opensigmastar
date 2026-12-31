#ifndef _REG_PACKED_H_
#define _REG_PACKED_H_

/*
 * SigmaStar's register structures are packed. Newer compilers then write a
 * field that crosses a byte in two steps, unless they know that the registers
 * are aligned.
 */
#if __GNUC__ > 4
#define REG_PACKED __attribute__((packed, aligned(2)))
#else
#define REG_PACKED __attribute__((packed))
#endif

#endif
